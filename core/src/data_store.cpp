#include "data_store.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#include "knowledge_graph.h"

namespace {

std::string stripCR(std::string s) {
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
    s.pop_back();
  }
  return s;
}

std::string trimCopy(const std::string &s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) {
    ++b;
  }
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) {
    --e;
  }
  return s.substr(b, e - b);
}

double toDouble(const std::string &s, double def = 0.0) {
  if (s.empty()) {
    return def;
  }
  try {
    return std::stod(s);
  } catch (...) {
    return def;
  }
}

int locateType(const std::vector<std::string> &names, const std::string &name) {
  for (size_t i = 0; i < names.size(); ++i) {
    if (names[i] == name) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

bool containsNoCase(const std::string &text, const std::string &needle) {
  if (needle.empty()) {
    return true;
  }
  auto it = std::search(text.begin(), text.end(), needle.begin(), needle.end(),
                        [](char a, char b) {
                          return std::tolower(static_cast<unsigned char>(a)) ==
                                 std::tolower(static_cast<unsigned char>(b));
                        });
  return it != text.end();
}

std::vector<std::string> splitSemicolon(const std::string &line) {
  std::vector<std::string> out;
  std::string item;
  std::istringstream ss(line);
  while (std::getline(ss, item, ';')) {
    out.push_back(item);
  }
  return out;
}

} // namespace

DataStore &DataStore::instance() {
  static DataStore store;
  return store;
}

bool DataStore::load(const std::string &dataDir) {
  std::unique_lock lock(mutex_);
  dataDir_ = dataDir;
  stocks_.clear();
  entities_.clear();
  triples_.clear();
  detailRows_ = 0;
  detailFiles_ = 0;
  loaded_ = false;

  if (!loadStocksLocked()) {
    return false;
  }
  loadEntitiesLocked();
  loadRelationsLocked();
  loaded_ = true;
  return true;
}

bool DataStore::reload() {
  std::string dir;
  {
    std::shared_lock lock(mutex_);
    dir = dataDir_;
  }
  return load(dir);
}

bool DataStore::loadStocksLocked() {
  std::ifstream fin(dataDir_ + "/stocks.txt", std::ios::binary);
  if (!fin.is_open()) {
    return false;
  }

  Stock cur;
  bool hasData = false;

  auto flush = [&]() {
    if (cur.stockCode.empty()) {
      cur = Stock();
      hasData = false;
      return;
    }
    std::ifstream df(dataDir_ + "/detail/" + cur.stockCode + ".txt",
                     std::ios::binary);
    if (df.is_open()) {
      ++detailFiles_;
      std::string line;
      while (std::getline(df, line)) {
        line = stripCR(line);
        if (line.empty()) {
          continue;
        }
        std::vector<std::string> f = splitSemicolon(line);
        if (f.size() < 10) {
          continue;
        }
        StockDetail d;
        d.date = f[0];
        d.openPrice = toDouble(f[1]);
        d.closePrice = toDouble(f[2]);
        d.highest = toDouble(f[3]);
        d.lowest = toDouble(f[4]);
        d.volume = toDouble(f[5]);
        d.turnover = toDouble(f[6]);
        d.changeRate = f[7];
        d.riseFallRate = f[8];
        d.riseFallAmount = toDouble(f[9]);
        cur.detail.push_back(std::move(d));
        ++detailRows_;
      }
    }
    stocks_.push_back(std::move(cur));
    cur = Stock();
    hasData = false;
  };

  std::string line;
  bool firstLine = true;
  while (std::getline(fin, line)) {
    line = stripCR(line);
    if (firstLine && line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
      line.erase(0, 3);
    }
    firstLine = false;

    if (line == "#") {
      flush();
      continue;
    }
    if (line.empty()) {
      continue;
    }
    size_t pos = line.find(':');
    if (pos == std::string::npos) {
      continue;
    }
    std::string key = trimCopy(line.substr(0, pos));
    std::string val = line.substr(pos + 1);

    if (key == "CODE")
      cur.stockCode = val;
    else if (key == "股票简称")
      cur.indusName = val;
    else if (key == "英文名")
      cur.sname = val;
    else if (key == "机构名称")
      cur.company = val;
    else if (key == "上市交易所")
      cur.exchange = val;
    else if (key == "行业编码")
      cur.industryCode = val;
    else if (key == "行业大类")
      cur.category = val;
    else if (key == "行业二级类")
      cur.subCategory = val;
    else if (key == "上市日期")
      cur.launchDate = val;
    else if (key == "省份")
      cur.province = val;
    else if (key == "城市")
      cur.city = val;
    else if (key == "法人")
      cur.legalPerson = val;
    else if (key == "地址")
      cur.address = val;
    else if (key == "网址")
      cur.url = val;
    else if (key == "邮箱")
      cur.email = val;
    else if (key == "电话")
      cur.phone = val;
    else if (key == "主营业务")
      cur.mainBusiness = val;
    else if (key == "经营范围")
      cur.businessScope = val;
    hasData = true;
  }
  flush();
  (void)hasData;
  return true;
}

void DataStore::loadEntitiesLocked() {
  std::ifstream fin(dataDir_ + "/entity.txt", std::ios::binary);
  if (!fin.is_open()) {
    return;
  }
  const auto &types = KnowledgeGraph::entityNames();
  std::string line;
  while (std::getline(fin, line)) {
    line = stripCR(line);
    if (line.empty()) {
      continue;
    }
    size_t p = line.find_last_of(" \t");
    if (p == std::string::npos) {
      continue;
    }
    std::string info = trimCopy(line.substr(0, p));
    std::string type = trimCopy(line.substr(p + 1));
    if (info.empty()) {
      continue;
    }
    entities_.push_back(Entity{info, locateType(types, type)});
  }
}

void DataStore::loadRelationsLocked() {
  std::ifstream fin(dataDir_ + "/relation.txt", std::ios::binary);
  if (!fin.is_open()) {
    return;
  }
  const auto &rels = KnowledgeGraph::relationshipNames();
  std::string line;
  while (std::getline(fin, line)) {
    line = stripCR(line);
    if (line.empty()) {
      continue;
    }
    size_t p1 = line.find_first_of(" \t");
    if (p1 == std::string::npos) {
      continue;
    }
    std::string head = line.substr(0, p1);
    size_t p2 = line.find_first_not_of(" \t", p1);
    if (p2 == std::string::npos) {
      continue;
    }

    int relIndex = -1;
    size_t relLen = 0;
    for (size_t i = 0; i < rels.size(); ++i) {
      if (line.compare(p2, rels[i].size(), rels[i]) == 0) {
        size_t after = p2 + rels[i].size();
        if (after >= line.size() ||
            std::isspace(static_cast<unsigned char>(line[after]))) {
          if (rels[i].size() > relLen) {
            relIndex = static_cast<int>(i);
            relLen = rels[i].size();
          }
        }
      }
    }

    Triple t;
    t.head = head;
    if (relIndex >= 0) {
      t.relation = rels[relIndex];
      size_t tailStart = line.find_first_not_of(" \t", p2 + relLen);
      t.tail = tailStart == std::string::npos ? "" : line.substr(tailStart);
    } else {
      // 退化分支：按空白拆成三段
      std::istringstream ss(line);
      std::string tail;
      ss >> t.head >> t.relation;
      std::getline(ss, tail);
      t.tail = trimCopy(tail);
    }
    t.relationIndex = relIndex;
    triples_.push_back(std::move(t));
  }
}

bool DataStore::saveStocksLocked() const {
  // 注意：本函数在持有 mutex_ 写锁时调用，不能再调用 newStocksPath()
  // （后者会再次加共享锁，造成死锁）。
  std::ofstream out(dataDir_ + "/new_stocks.txt", std::ios::binary);
  if (!out.is_open()) {
    return false;
  }
  for (size_t i = 0; i < stocks_.size(); ++i) {
    if (i > 0) {
      out << "#\n";
    }
    const Stock &s = stocks_[i];
    out << "CODE:" << s.stockCode << "\n";
    out << "股票简称:" << s.indusName << "\n";
    out << "英文名:" << s.sname << "\n";
    out << "机构名称:" << s.company << "\n";
    out << "上市交易所:" << s.exchange << "\n";
    out << "行业编码:" << s.industryCode << "\n";
    out << "行业大类:" << s.category << "\n";
    out << "行业二级类:" << s.subCategory << "\n";
    out << "上市日期:" << s.launchDate << "\n";
    out << "省份:" << s.province << "\n";
    out << "城市:" << s.city << "\n";
    out << "法人:" << s.legalPerson << "\n";
    out << "地址:" << s.address << "\n";
    out << "网址:" << s.url << "\n";
    out << "邮箱:" << s.email << "\n";
    out << "电话:" << s.phone << "\n";
    out << "主营业务:" << s.mainBusiness << "\n";
    out << "经营范围:" << s.businessScope << "\n";
  }
  return true;
}

std::string DataStore::dataDir() const {
  std::shared_lock lock(mutex_);
  return dataDir_;
}

size_t DataStore::stockCount() const {
  std::shared_lock lock(mutex_);
  return stocks_.size();
}

size_t DataStore::detailRowCount() const {
  std::shared_lock lock(mutex_);
  return detailRows_;
}

size_t DataStore::detailFileCount() const {
  std::shared_lock lock(mutex_);
  return detailFiles_;
}

std::vector<Stock> DataStore::stocks() const {
  std::shared_lock lock(mutex_);
  return stocks_;
}

std::vector<Stock> DataStore::stocksPage(size_t offset, size_t limit,
                                         const std::string &keyword,
                                         size_t *total) const {
  std::shared_lock lock(mutex_);
  std::vector<Stock> filtered;
  filtered.reserve(stocks_.size());
  for (const auto &s : stocks_) {
    if (keyword.empty() || containsNoCase(s.indusName, keyword) ||
        containsNoCase(s.sname, keyword) ||
        containsNoCase(s.stockCode, keyword) ||
        containsNoCase(s.company, keyword) ||
        containsNoCase(s.industryCode, keyword)) {
      filtered.push_back(s);
    }
  }
  if (total) {
    *total = filtered.size();
  }
  if (offset >= filtered.size()) {
    return {};
  }
  size_t end = offset + limit;
  if (limit == 0 || end > filtered.size()) {
    end = filtered.size();
  }
  return std::vector<Stock>(filtered.begin() + static_cast<long>(offset),
                            filtered.begin() + static_cast<long>(end));
}

bool DataStore::stockAt(int pos, Stock &out) const {
  std::shared_lock lock(mutex_);
  if (pos < 1 || static_cast<size_t>(pos) > stocks_.size()) {
    return false;
  }
  out = stocks_[static_cast<size_t>(pos - 1)];
  return true;
}

bool DataStore::stockByCode(const std::string &code, Stock &out) const {
  std::shared_lock lock(mutex_);
  for (const auto &s : stocks_) {
    if (s.stockCode == code) {
      out = s;
      return true;
    }
  }
  return false;
}

bool DataStore::deleteByIndusName(const std::string &indusName, Stock &deleted,
                                  std::string &message) {
  std::unique_lock lock(mutex_);
  auto it = std::find_if(stocks_.begin(), stocks_.end(), [&](const Stock &s) {
    return s.indusName == indusName;
  });
  if (it == stocks_.end()) {
    message = "删除失败：未找到股票「" + indusName + "」";
    return false;
  }
  deleted = *it;
  stocks_.erase(it);
  if (!saveStocksLocked()) {
    message = "删除成功，但写入 new_stocks.txt 失败";
    return false;
  }
  message = "删除成功，剩余 " + std::to_string(stocks_.size()) +
            " 支股票，已写入 new_stocks.txt";
  return true;
}

bool DataStore::modifyCompany(const std::string &indusName,
                              const std::string &newCompany, Stock &modified,
                              std::string &message) {
  std::unique_lock lock(mutex_);
  auto it = std::find_if(stocks_.begin(), stocks_.end(), [&](const Stock &s) {
    return s.indusName == indusName;
  });
  if (it == stocks_.end()) {
    message = "修改失败：未找到股票「" + indusName + "」";
    return false;
  }
  it->company = newCompany;
  modified = *it;
  if (!saveStocksLocked()) {
    message = "修改成功，但写入 new_stocks.txt 失败";
    return false;
  }
  message = "修改成功，已写入 new_stocks.txt";
  return true;
}

std::vector<Entity> DataStore::entities() const {
  std::shared_lock lock(mutex_);
  return entities_;
}

std::vector<Triple> DataStore::triples() const {
  std::shared_lock lock(mutex_);
  return triples_;
}

std::string DataStore::newStocksPath() const {
  std::shared_lock lock(mutex_);
  return dataDir_ + "/new_stocks.txt";
}
