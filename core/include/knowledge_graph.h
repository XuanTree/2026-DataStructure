#pragma once

#include <map>
#include <string>
#include <vector>

#include "ds_types.h"

// 知识图谱推荐结果中的一支股票
struct RecommendItem {
  std::string stock;
  std::vector<Triple> triples;                   // 原始三元组
  std::map<std::string, std::string> attributes; // 关系 -> 属性值
};

struct RecommendResult {
  bool found = false;     // 图中是否存在输入实体
  bool hasStocks = false; // 是否存在直接相连的股票
  std::string message;
  std::vector<RecommendItem> items;
};

// 基于邻接表（正向 + 反向边）的股票知识图谱
class KnowledgeGraph {
public:
  static KnowledgeGraph &instance();

  bool load(const std::vector<Entity> &entities,
            const std::vector<Triple> &triples);

  bool loaded() const;
  size_t nodeCount() const;
  size_t edgeCount() const;

  // 第20关：从任一实体出发推荐直接相连的股票
  RecommendResult recommend(const std::string &entity) const;

  // 供前端可视化：节点 / 边
  struct GraphNode {
    int id = 0;
    std::string name;
    int type = -1;
    int degree = 0;
  };
  struct GraphLink {
    int source = 0;
    int target = 0;
    int relation = -1;
  };
  void exportGraph(std::vector<GraphNode> &nodes, std::vector<GraphLink> &links,
                   size_t edgeLimit) const;

  // 查找实体名（用于问答/自动补全）
  bool containsEntity(const std::string &name) const;

  static const std::vector<std::string> &entityNames();
  static const std::vector<std::string> &relationshipNames();
};

// 第17关：基于 BF 算法的实体识别
std::vector<std::string> entityRecognition(const std::string &text,
                                           const std::string &rule);

// 第18关：基于 BF 算法的关系抽取
struct RelationHit {
  std::string relation;
  std::string head;
  std::string tail;
};
std::vector<RelationHit> relationExtraction(const std::string &text,
                                            const std::string &entity1,
                                            const std::string &entity2);
