#pragma once

#include <string>
#include <vector>

#include "ds_types.h"

// 单个查找策略的执行结果
struct SearchMetrics {
  std::string strategy;       // 策略标识
  std::string label;          // 中文名称
  bool found = false;         // 是否找到
  double asl = 0.0;           // 平均查找长度
  long long comparisons = 0;  // 本次查找比较次数
  int position = -1;          // 命中位置（各策略定义不同）
  std::string message;        // 失败或附加提示
  std::vector<Stock> matches; // 命中的股票（字典树可能多个）
};

// 7 种股票信息查找策略
class SearchEngine {
public:
  static SearchMetrics run(const std::vector<Stock> &stocks,
                           const std::string &strategy,
                           const std::string &keyword);

  // 计算所有策略的 ASL，用于可视化对比
  static std::vector<SearchMetrics> allMetrics(const std::vector<Stock> &stocks,
                                               const std::string &keyword);

  static std::vector<std::pair<std::string, std::string>> strategies();
};
