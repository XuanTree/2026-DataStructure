#include "knowledge_graph.h"

#include <algorithm>
#include <cctype>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

struct Arc {
  int to = -1;
  int relation = -1;
};

struct Node {
  std::string name;
  int type = -1;
  std::vector<Arc> arcs; // 头插法顺序：最新的边在 begin()
};

struct RuleGroup {
  std::string relation;
  std::vector<std::string> rules;
};

const std::vector<RuleGroup> &relationRules() {
  static const std::vector<RuleGroup> groups = {
      {"属于行业大类", {"A行业类别为B", "A属于B"}},
      {"所属机构", {"A所属机构为B", "A的公司是B", "A隶属B"}},
      {"具有注册地址", {"A位于B", "A坐落于B", "A总部在B"}},
      {"主营业务为", {"A包括B", "A专注于B", "A主营业务为B"}}};
  return groups;
}

std::string replaceEntities(const std::string &rule, const std::string &e1,
                            const std::string &e2) {
  std::string out;
  out.reserve(rule.size() + e1.size() + e2.size());
  for (char c : rule) {
    if (c == 'A')
      out += e1;
    else if (c == 'B')
      out += e2;
    else
      out.push_back(c);
  }
  return out;
}

} // namespace

// 内部图数据（文件作用域，避免暴露在头文件中）
namespace {
std::vector<Node> g_nodes;
std::unordered_map<std::string, int> g_index;
bool g_loaded = false;
std::shared_mutex g_mutex;
} // namespace

const std::vector<std::string> &KnowledgeGraph::entityNames() {
  static const std::vector<std::string> names = {
      "股票简称",   "机构", "上市交易所", "行业编码", "行业大类",
      "行业二级类", "省份", "城市",       "地址",     "主营业务"};
  return names;
}

const std::vector<std::string> &KnowledgeGraph::relationshipNames() {
  static const std::vector<std::string> names = {
      "所属机构", "上市于",   "具有行业编码", "属于行业大类", "属于行业二级类",
      "位于省份", "位于城市", "具有注册地址", "主营业务为"};
  return names;
}

KnowledgeGraph &KnowledgeGraph::instance() {
  static KnowledgeGraph kg;
  return kg;
}

bool KnowledgeGraph::load(const std::vector<Entity> &entities,
                          const std::vector<Triple> &triples) {
  std::unique_lock lock(g_mutex);
  g_nodes.clear();
  g_index.clear();
  g_nodes.reserve(entities.size() + 8);
  for (const auto &e : entities) {
    if (g_index.find(e.info) != g_index.end()) {
      continue;
    }
    int id = static_cast<int>(g_nodes.size());
    g_index[e.info] = id;
    Node node;
    node.name = e.info;
    node.type = e.type;
    g_nodes.push_back(std::move(node));
  }

  const auto &rels = relationshipNames();
  auto ensureNode = [&](const std::string &name) -> int {
    auto it = g_index.find(name);
    if (it != g_index.end())
      return it->second;
    int id = static_cast<int>(g_nodes.size());
    g_index[name] = id;
    Node node;
    node.name = name;
    node.type = -1;
    g_nodes.push_back(std::move(node));
    return id;
  };

  for (const auto &t : triples) {
    int h = ensureNode(t.head);
    int v = ensureNode(t.tail);
    int rel = t.relationIndex;
    if (rel < 0) {
      auto it = std::find(rels.begin(), rels.end(), t.relation);
      if (it != rels.end()) {
        rel = static_cast<int>(std::distance(rels.begin(), it));
      }
    }
    // 正向边（头插）
    g_nodes[h].arcs.insert(g_nodes[h].arcs.begin(), Arc{v, rel});
    // 反向边（头插）
    g_nodes[v].arcs.insert(g_nodes[v].arcs.begin(), Arc{h, rel});
  }

  g_loaded = true;
  return true;
}

bool KnowledgeGraph::loaded() const {
  std::shared_lock lock(g_mutex);
  return g_loaded;
}

size_t KnowledgeGraph::nodeCount() const {
  std::shared_lock lock(g_mutex);
  return g_nodes.size();
}

size_t KnowledgeGraph::edgeCount() const {
  std::shared_lock lock(g_mutex);
  size_t sum = 0;
  for (const auto &n : g_nodes) {
    sum += n.arcs.size();
  }
  return sum;
}

bool KnowledgeGraph::containsEntity(const std::string &name) const {
  std::shared_lock lock(g_mutex);
  return g_index.find(name) != g_index.end();
}

RecommendResult KnowledgeGraph::recommend(const std::string &entity) const {
  std::shared_lock lock(g_mutex);
  RecommendResult result;
  auto it = g_index.find(entity);
  if (it == g_index.end()) {
    result.found = false;
    result.message = "Entity not found.";
    return result;
  }
  result.found = true;
  const int entityId = it->second;
  const int stockType = 0; // 股票简称
  const auto &rels = relationshipNames();

  for (size_t i = 0; i < g_nodes.size(); ++i) {
    const Node &node = g_nodes[i];
    if (node.type != stockType)
      continue;

    bool linked = false;
    for (const auto &arc : node.arcs) {
      if (arc.to == entityId) {
        linked = true;
        break;
      }
    }
    if (!linked)
      continue;

    RecommendItem item;
    item.stock = node.name;
    for (const auto &arc : node.arcs) {
      std::string relName =
          (arc.relation >= 0 && arc.relation < static_cast<int>(rels.size()))
              ? rels[arc.relation]
              : "未知关系";
      const std::string &target = g_nodes[arc.to].name;
      Triple t;
      t.head = node.name;
      t.relation = relName;
      t.tail = target;
      t.relationIndex = arc.relation;
      item.triples.push_back(std::move(t));
      item.attributes[relName] = target;
    }
    result.items.push_back(std::move(item));
  }

  if (result.items.empty()) {
    result.hasStocks = false;
    result.message = "该实体未直接连接任何股票";
  } else {
    result.hasStocks = true;
    result.message = "找到 " + std::to_string(result.items.size()) +
                     " 支与该实体直接相连的股票";
  }
  return result;
}

void KnowledgeGraph::exportGraph(std::vector<GraphNode> &nodes,
                                 std::vector<GraphLink> &links,
                                 size_t edgeLimit) const {
  std::shared_lock lock(g_mutex);
  nodes.clear();
  links.clear();

  std::vector<char> used(g_nodes.size(), 0);
  size_t count = 0;
  for (size_t i = 0; i < g_nodes.size(); ++i) {
    for (const auto &arc : g_nodes[i].arcs) {
      if (edgeLimit > 0 && count >= edgeLimit) {
        break;
      }
      GraphLink link;
      link.source = static_cast<int>(i);
      link.target = arc.to;
      link.relation = arc.relation;
      links.push_back(link);
      used[i] = 1;
      used[arc.to] = 1;
      ++count;
    }
    if (edgeLimit > 0 && count >= edgeLimit) {
      break;
    }
  }

  for (size_t i = 0; i < g_nodes.size(); ++i) {
    if (!used[i])
      continue;
    GraphNode node;
    node.id = static_cast<int>(i);
    node.name = g_nodes[i].name;
    node.type = g_nodes[i].type;
    node.degree = static_cast<int>(g_nodes[i].arcs.size());
    nodes.push_back(std::move(node));
  }
}

// ---------------- 第17关：实体识别 ----------------
std::vector<std::string> entityRecognition(const std::string &text,
                                           const std::string &rule) {
  std::vector<std::string> out;
  if (rule.empty()) {
    return out;
  }

  const bool hasWildcard = rule.find('*') != std::string::npos;
  int textLen = static_cast<int>(text.size());
  int ruleLen = static_cast<int>(rule.size());
  int scanPos = 0;

  while (scanPos < textLen) {
    int textPos = scanPos;
    int rulePos = 0;
    std::vector<std::string> groups;
    std::string current;
    bool matched = true;

    while (rulePos < ruleLen) {
      if (rule[rulePos] == '*') {
        if (textPos >= textLen) {
          matched = false;
          break;
        }
        unsigned char lead = static_cast<unsigned char>(text[textPos]);
        int charBytes = 1;
        if (lead < 0x80)
          charBytes = 1;
        else if ((lead & 0xE0) == 0xC0)
          charBytes = 2;
        else if ((lead & 0xF0) == 0xE0)
          charBytes = 3;
        else if ((lead & 0xF8) == 0xF0)
          charBytes = 4;
        if (textPos + charBytes > textLen) {
          matched = false;
          break;
        }
        current += text.substr(static_cast<size_t>(textPos),
                               static_cast<size_t>(charBytes));
        textPos += charBytes;
        ++rulePos;
      } else {
        if (textPos >= textLen || text[textPos] != rule[rulePos]) {
          matched = false;
          break;
        }
        if (!current.empty()) {
          groups.push_back(current);
          current.clear();
        }
        ++textPos;
        ++rulePos;
      }
    }

    if (matched) {
      if (!current.empty()) {
        groups.push_back(current);
      }
      if (hasWildcard) {
        for (const auto &g : groups) {
          if (!g.empty()) {
            out.push_back(g);
          }
        }
      } else {
        out.push_back(text.substr(static_cast<size_t>(scanPos),
                                  static_cast<size_t>(textPos - scanPos)));
      }
      scanPos = textPos;
    } else {
      unsigned char lead = static_cast<unsigned char>(text[scanPos]);
      int charBytes = 1;
      if (lead < 0x80)
        charBytes = 1;
      else if ((lead & 0xE0) == 0xC0)
        charBytes = 2;
      else if ((lead & 0xF0) == 0xE0)
        charBytes = 3;
      else if ((lead & 0xF8) == 0xF0)
        charBytes = 4;
      scanPos += charBytes;
    }
  }
  return out;
}

// ---------------- 第18关：关系抽取 ----------------
std::vector<RelationHit> relationExtraction(const std::string &text,
                                            const std::string &entity1,
                                            const std::string &entity2) {
  std::vector<RelationHit> hits;
  if (entity1.empty() || entity2.empty()) {
    return hits;
  }

  for (const auto &group : relationRules()) {
    for (const auto &rule : group.rules) {
      std::string pattern = replaceEntities(rule, entity1, entity2);
      if (pattern.empty())
        continue;
      for (size_t start = 0; start + pattern.size() <= text.size(); ++start) {
        if (text.compare(start, pattern.size(), pattern) == 0) {
          RelationHit hit;
          hit.relation = group.relation;
          hit.head = entity1;
          hit.tail = entity2;
          hits.push_back(std::move(hit));
        }
      }
    }
  }
  return hits;
}
