#include "search.h"

#include <algorithm>
#include <numeric>
#include <queue>
#include <string>
#include <vector>

namespace {

const char *kStrategyLabel(const std::string &id) {
  if (id == "sequential")
    return "顺序查找";
  if (id == "binary")
    return "折半查找";
  if (id == "bst")
    return "二叉排序树";
  if (id == "btree")
    return "3阶B树";
  if (id == "trie")
    return "字典树（前缀）";
  if (id == "hash_open")
    return "开放地址散列";
  if (id == "hash_chain")
    return "链地址散列";
  return "未知策略";
}

SearchMetrics makeBase(const std::string &id) {
  SearchMetrics m;
  m.strategy = id;
  m.label = kStrategyLabel(id);
  return m;
}

// ---------------- 顺序查找 ----------------
SearchMetrics sequentialSearch(const std::vector<Stock> &stocks,
                               const std::string &key) {
  SearchMetrics m = makeBase("sequential");
  for (size_t i = 0; i < stocks.size(); ++i) {
    ++m.comparisons;
    if (stocks[i].sname == key) {
      m.found = true;
      m.position = static_cast<int>(i + 1);
      m.matches.push_back(stocks[i]);
      break;
    }
  }
  m.asl = stocks.empty() ? 0.0 : (stocks.size() + 1) / 2.0;
  if (!m.found) {
    m.message = "查找失败";
  }
  return m;
}

// ---------------- 折半查找 ----------------
double binarySearchASL(size_t n) {
  if (n == 0) {
    return 0.0;
  }
  long long total = 0;
  for (size_t target = 1; target <= n; ++target) {
    size_t left = 1, right = n;
    int cnt = 0;
    while (left <= right) {
      size_t mid = (left + right) / 2;
      ++cnt;
      if (mid == target) {
        break;
      } else if (target < mid) {
        right = mid - 1;
      } else {
        left = mid + 1;
      }
    }
    total += cnt;
  }
  return static_cast<double>(total) / static_cast<double>(n);
}

SearchMetrics binarySearch(const std::vector<Stock> &stocks,
                           const std::string &key) {
  SearchMetrics m = makeBase("binary");
  const size_t n = stocks.size();
  std::vector<size_t> order(n);
  std::iota(order.begin(), order.end(), 0);

  // 冒泡排序（按英文名升序），与任务书要求一致
  for (size_t i = 0; i + 1 < n; ++i) {
    for (size_t j = 0; j + 1 < n - i; ++j) {
      if (stocks[order[j]].sname > stocks[order[j + 1]].sname) {
        std::swap(order[j], order[j + 1]);
      }
    }
  }

  size_t left = 0, right = n;
  bool found = false;
  if (n > 0) {
    size_t l = 1, r = n;
    while (l <= r) {
      size_t mid = (l + r) / 2;
      ++m.comparisons;
      const std::string &name = stocks[order[mid - 1]].sname;
      if (name == key) {
        m.found = true;
        m.position = static_cast<int>(mid);
        m.matches.push_back(stocks[order[mid - 1]]);
        found = true;
        break;
      } else if (name > key) {
        r = mid - 1;
      } else {
        l = mid + 1;
      }
    }
  }
  (void)left;
  (void)right;
  m.asl = binarySearchASL(n);
  if (!found) {
    m.message = "查找失败";
  }
  return m;
}

// ---------------- 二叉排序树 ----------------
struct BSTNode {
  const Stock *data = nullptr;
  BSTNode *left = nullptr;
  BSTNode *right = nullptr;
};

void bstInsert(BSTNode *&root, const Stock *s) {
  if (root == nullptr) {
    root = new BSTNode();
    root->data = s;
    return;
  }
  if (s->sname < root->data->sname) {
    bstInsert(root->left, s);
  } else {
    bstInsert(root->right, s);
  }
}

void bstFree(BSTNode *root) {
  if (!root)
    return;
  bstFree(root->left);
  bstFree(root->right);
  delete root;
}

SearchMetrics bstSearch(const std::vector<Stock> &stocks,
                        const std::string &key) {
  SearchMetrics m = makeBase("bst");
  BSTNode *root = nullptr;
  for (const auto &s : stocks) {
    if (!s.sname.empty()) {
      bstInsert(root, &s);
    }
  }

  BSTNode *cur = root;
  while (cur) {
    ++m.comparisons;
    if (cur->data->sname == key) {
      m.found = true;
      m.matches.push_back(*cur->data);
      break;
    } else if (key < cur->data->sname) {
      cur = cur->left;
    } else {
      cur = cur->right;
    }
  }

  long long sum = 0;
  int count = 0;
  std::queue<BSTNode *> q;
  if (root)
    q.push(root);
  int level = 0;
  while (!q.empty()) {
    ++level;
    int sz = static_cast<int>(q.size());
    for (int i = 0; i < sz; ++i) {
      BSTNode *node = q.front();
      q.pop();
      sum += level;
      ++count;
      if (node->left)
        q.push(node->left);
      if (node->right)
        q.push(node->right);
    }
  }
  m.asl = count == 0 ? 0.0 : static_cast<double>(sum) / count;
  if (!m.found) {
    m.message = "查找失败";
  }
  bstFree(root);
  return m;
}

// ---------------- 3阶B树 ----------------
constexpr int kM = 3;

struct BTNode {
  int keynum = 0;
  BTNode *parent = nullptr;
  std::string K[kM + 1];
  BTNode *ptr[kM + 1] = {};
  const Stock *recptr[kM + 1] = {};
};

struct BResult {
  BTNode *pt = nullptr;
  int i = 0;
  int tag = 0;
};

BTNode *btCreate() { return new BTNode(); }

void btFree(BTNode *p) {
  if (!p)
    return;
  for (int i = 0; i <= p->keynum; ++i) {
    btFree(p->ptr[i]);
  }
  delete p;
}

BResult btSearch(BTNode *T, const std::string &key,
                 long long *comps = nullptr) {
  if (!T || key.empty()) {
    return BResult{nullptr, 0, 0};
  }
  int i = 0;
  bool found = false;
  BTNode *cur = T;
  BTNode *last = nullptr;

  while (cur && !found) {
    i = 1;
    while (i <= cur->keynum) {
      if (comps) {
        ++*comps;
      }
      if (cur->K[i] < key) {
        ++i;
      } else {
        break;
      }
    }
    if (i <= cur->keynum) {
      if (comps) {
        ++*comps;
      }
      if (cur->K[i] == key) {
        found = true;
      }
    }
    if (!found) {
      last = cur;
      cur = cur->ptr[i - 1];
    }
  }
  if (found) {
    return BResult{cur, i, 1};
  }
  return BResult{last, i, 0};
}

void btInsertKey(BTNode *q, int i, const std::string &x, const Stock *rec,
                 BTNode *ap) {
  for (int j = q->keynum; j >= i; --j) {
    q->K[j + 1] = q->K[j];
    q->recptr[j + 1] = q->recptr[j];
    q->ptr[j + 1] = q->ptr[j];
  }
  q->K[i] = x;
  q->recptr[i] = rec;
  q->ptr[i] = ap;
  if (ap) {
    ap->parent = q;
  }
  ++q->keynum;
}

void btSplit(BTNode *q, std::string &x, const Stock *&rec, BTNode *&ap) {
  int mid = (kM + 1) / 2;
  ap = btCreate();
  ap->parent = q->parent;
  for (int j = mid + 1; j <= kM; ++j) {
    ap->K[j - mid] = q->K[j];
    ap->recptr[j - mid] = q->recptr[j];
  }
  for (int j = mid; j <= kM; ++j) {
    ap->ptr[j - mid] = q->ptr[j];
    if (ap->ptr[j - mid]) {
      ap->ptr[j - mid]->parent = ap;
    }
  }
  ap->keynum = kM - mid;
  q->keynum = mid - 1;
  x = q->K[mid];
  rec = q->recptr[mid];
}

void btNewRoot(BTNode *&T, const std::string &x, const Stock *rec, BTNode *ap) {
  BTNode *root = btCreate();
  root->keynum = 1;
  root->K[1] = x;
  root->recptr[1] = rec;
  root->ptr[0] = T;
  root->ptr[1] = ap;
  if (T)
    T->parent = root;
  if (ap)
    ap->parent = root;
  T = root;
}

bool btInsert(BTNode *&T, const std::string &key, const Stock *rec) {
  if (key.empty() || !rec)
    return false;
  if (!T) {
    btNewRoot(T, key, rec, nullptr);
    return true;
  }
  BResult r = btSearch(T, key);
  if (r.tag == 1)
    return false;

  BTNode *q = r.pt;
  int position = r.i;
  BTNode *ap = nullptr;
  std::string curKey = key;
  const Stock *curRec = rec;

  while (true) {
    btInsertKey(q, position, curKey, curRec, ap);
    if (q->keynum < kM)
      return true;

    btSplit(q, curKey, curRec, ap);
    BTNode *parent = q->parent;
    if (!parent) {
      btNewRoot(T, curKey, curRec, ap);
      return true;
    }
    int pos = 0;
    while (pos <= parent->keynum && parent->ptr[pos] != q) {
      ++pos;
    }
    position = pos + 1;
    q = parent;
  }
}

long long btCollectDepth(BTNode *p, int depth) {
  if (!p)
    return 0;
  long long sum = 1LL * depth * p->keynum;
  for (int i = 0; i <= p->keynum; ++i) {
    sum += btCollectDepth(p->ptr[i], depth + 1);
  }
  return sum;
}

int btCountKeys(BTNode *p) {
  if (!p)
    return 0;
  int sum = p->keynum;
  for (int i = 0; i <= p->keynum; ++i) {
    sum += btCountKeys(p->ptr[i]);
  }
  return sum;
}

SearchMetrics btreeSearch(const std::vector<Stock> &stocks,
                          const std::string &key) {
  SearchMetrics m = makeBase("btree");
  BTNode *root = nullptr;
  for (const auto &s : stocks) {
    if (!s.sname.empty()) {
      btInsert(root, s.sname, &s);
    }
  }

  m.comparisons = 0;
  BResult r = btSearch(root, key, &m.comparisons);
  if (r.tag == 1 && r.pt && r.pt->recptr[r.i]) {
    m.found = true;
    m.position = r.i;
    m.matches.push_back(*r.pt->recptr[r.i]);
  }
  int n = btCountKeys(root);
  long long sum = btCollectDepth(root, 1);
  m.asl = n == 0 ? 0.0 : static_cast<double>(sum) / n;
  if (!m.found) {
    m.message = "查找失败";
  }
  btFree(root);
  return m;
}

// ---------------- 字典树 ----------------
struct TNode {
  const Stock *stockPtr = nullptr;
  TNode *child[128] = {};
};

TNode *trieCreate() { return new TNode(); }

void trieFree(TNode *root) {
  if (!root)
    return;
  for (int i = 0; i < 128; ++i) {
    trieFree(root->child[i]);
  }
  delete root;
}

void trieCollect(TNode *node, std::vector<const Stock *> &out) {
  if (!node)
    return;
  if (node->stockPtr) {
    out.push_back(node->stockPtr);
  }
  for (int i = 0; i < 128; ++i) {
    if (node->child[i]) {
      trieCollect(node->child[i], out);
    }
  }
}

SearchMetrics trieSearch(const std::vector<Stock> &stocks,
                         const std::string &prefix) {
  SearchMetrics m = makeBase("trie");
  TNode *root = trieCreate();
  for (const auto &s : stocks) {
    if (s.sname.empty())
      continue;
    TNode *cur = root;
    for (unsigned char ch : s.sname) {
      int idx = static_cast<int>(ch);
      if (idx < 0 || idx >= 128)
        idx = 0;
      if (!cur->child[idx]) {
        cur->child[idx] = trieCreate();
      }
      cur = cur->child[idx];
    }
    cur->stockPtr = &s;
  }

  TNode *node = root;
  m.comparisons = static_cast<long long>(prefix.size());
  for (unsigned char ch : prefix) {
    int idx = static_cast<int>(ch);
    if (idx < 0 || idx >= 128)
      idx = 0;
    if (!node->child[idx]) {
      node = nullptr;
      break;
    }
    node = node->child[idx];
  }

  if (node) {
    std::vector<const Stock *> matched;
    trieCollect(node, matched);
    for (const Stock *s : matched) {
      m.matches.push_back(*s);
    }
  }
  m.found = !m.matches.empty();
  if (m.found) {
    m.position = static_cast<int>(m.matches.size());
  } else {
    m.message = "查找失败";
  }

  long long sum = 0;
  for (const auto &s : stocks) {
    sum += static_cast<long long>(s.sname.size());
  }
  m.asl = stocks.empty() ? 0.0 : static_cast<double>(sum) / stocks.size();
  trieFree(root);
  return m;
}

// ---------------- 散列 ----------------
int hashFunc(const std::string &sname) {
  long long total = 0;
  for (size_t i = 0; i < sname.size(); ++i) {
    total +=
        static_cast<long long>(i * i) * static_cast<unsigned char>(sname[i]);
  }
  return static_cast<int>(total % 397);
}

SearchMetrics openHashSearch(const std::vector<Stock> &stocks,
                             const std::string &key) {
  SearchMetrics m = makeBase("hash_open");
  constexpr int tableSize = 400;
  std::vector<const Stock *> table(tableSize, nullptr);
  for (const auto &s : stocks) {
    if (s.sname.empty())
      continue;
    int pos = hashFunc(s.sname);
    int guard = 0;
    while (table[pos] && guard++ < tableSize) {
      pos = (pos + 1) % tableSize;
    }
    if (!table[pos]) {
      table[pos] = &s;
    }
  }

  int pos = hashFunc(key);
  int guard = 0;
  while (table[pos] && guard++ < tableSize) {
    ++m.comparisons;
    if (table[pos]->sname == key) {
      m.found = true;
      m.position = pos;
      m.matches.push_back(*table[pos]);
      break;
    }
    pos = (pos + 1) % tableSize;
  }

  long long sum = 0;
  long long n = 0;
  for (int i = 0; i < tableSize; ++i) {
    if (!table[i])
      continue;
    int home = hashFunc(table[i]->sname);
    int probes = (i - home + tableSize) % tableSize + 1;
    sum += probes;
    ++n;
  }
  m.asl = n == 0 ? 0.0 : static_cast<double>(sum) / n;
  if (!m.found) {
    m.message = "查找失败";
  }
  return m;
}

SearchMetrics chainHashSearch(const std::vector<Stock> &stocks,
                              const std::string &key) {
  SearchMetrics m = makeBase("hash_chain");
  constexpr int bucketCount = 397;
  std::vector<std::vector<const Stock *>> buckets(bucketCount);
  for (const auto &s : stocks) {
    if (s.sname.empty())
      continue;
    buckets[hashFunc(s.sname)].push_back(&s);
  }

  int bucket = hashFunc(key);
  const auto &chain = buckets[bucket];
  for (size_t i = 0; i < chain.size(); ++i) {
    ++m.comparisons;
    if (chain[i]->sname == key) {
      m.found = true;
      m.position = bucket;
      m.matches.push_back(*chain[i]);
      break;
    }
  }

  long long sum = 0;
  long long n = 0;
  for (const auto &chain2 : buckets) {
    int k = 0;
    for (size_t i = 0; i < chain2.size(); ++i) {
      ++k;
      sum += k;
      ++n;
    }
  }
  m.asl = n == 0 ? 0.0 : static_cast<double>(sum) / n;
  if (!m.found) {
    m.message = "查找失败";
  }
  return m;
}

} // namespace

SearchMetrics SearchEngine::run(const std::vector<Stock> &stocks,
                                const std::string &strategy,
                                const std::string &keyword) {
  if (keyword.empty()) {
    SearchMetrics m = makeBase(strategy);
    m.message = "请输入股票英文名或英文名前缀";
    return m;
  }
  if (strategy == "sequential")
    return sequentialSearch(stocks, keyword);
  if (strategy == "binary")
    return binarySearch(stocks, keyword);
  if (strategy == "bst")
    return bstSearch(stocks, keyword);
  if (strategy == "btree")
    return btreeSearch(stocks, keyword);
  if (strategy == "trie")
    return trieSearch(stocks, keyword);
  if (strategy == "hash_open")
    return openHashSearch(stocks, keyword);
  if (strategy == "hash_chain")
    return chainHashSearch(stocks, keyword);

  SearchMetrics m = makeBase(strategy);
  m.message = "未知查找策略";
  return m;
}

std::vector<SearchMetrics>
SearchEngine::allMetrics(const std::vector<Stock> &stocks,
                         const std::string &keyword) {
  std::string key = keyword;
  if (key.empty()) {
    for (const auto &s : stocks) {
      if (!s.sname.empty()) {
        key = s.sname;
        break;
      }
    }
  }
  std::vector<std::string> ids = {"sequential", "binary", "bst",
                                  "btree",      "trie",   "hash_open",
                                  "hash_chain"};
  std::vector<SearchMetrics> out;
  for (const auto &id : ids) {
    SearchMetrics m = run(stocks, id, key);
    out.push_back(std::move(m));
  }
  return out;
}

std::vector<std::pair<std::string, std::string>> SearchEngine::strategies() {
  return {{"sequential", "顺序查找"},  {"binary", "折半查找"},
          {"bst", "二叉排序树"},       {"btree", "3阶B树"},
          {"trie", "字典树（前缀）"},  {"hash_open", "开放地址散列"},
          {"hash_chain", "链地址散列"}};
}
