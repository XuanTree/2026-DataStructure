#pragma once

#include <string>
#include <utility>
#include <vector>

#include "ds_types.h"

// 排序结果中的一条股票记录
struct SortRow {
  std::string stockCode;
  std::string indusName;
  std::string sname;
  std::string industryCode;
  std::string category;
  std::string subCategory;
  std::string company;
  std::string province;
  std::string city;
  std::string date;
  double volume = 0.0;
  double turnover = 0.0;
};

// 排序统计结果
struct SortResult {
  std::string method;
  std::string label;
  int kcn = 0; // 关键字比较次数
  int rmn = 0; // 记录移动次数
  std::string message;
  std::vector<SortRow> rows;
  std::vector<std::pair<std::string, double>> daily; // 日期-成交量（归并排序）
};

// 4 种股票成交量统计排序
class SortEngine {
public:
  static SortResult run(const std::vector<Stock> &stocks,
                        const std::string &method, const std::string &date,
                        const std::string &city, const std::string &industry,
                        int limit);

  static std::vector<std::pair<std::string, std::string>> methods();
};
