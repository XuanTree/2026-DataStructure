#pragma once

#include <string>
#include <vector>

// 股票每日行情（对应任务书中的 stockdetail）
struct StockDetail {
  std::string date;            // 日期
  double openPrice = 0.0;      // 开盘价
  double closePrice = 0.0;     // 收盘价
  double highest = 0.0;        // 最高价
  double lowest = 0.0;         // 最低价
  double volume = 0.0;         // 成交量
  double turnover = 0.0;       // 成交额
  std::string changeRate;      // 换手率
  std::string riseFallRate;    // 涨跌幅
  double riseFallAmount = 0.0; // 涨跌额
};

// 股票基本信息（对应任务书中的 stock）
struct Stock {
  std::string stockCode;     // 股票代码（CODE）
  std::string indusName;     // 股票简称
  std::string sname;         // 英文名
  std::string industryCode;  // 行业编码
  std::string category;      // 行业大类（一级门类）
  std::string subCategory;   // 行业二级类（二级门类）
  std::string exchange;      // 上市交易所
  std::string company;       // 公司全称（机构名称）
  std::string launchDate;    // 上市日期
  std::string province;      // 省份
  std::string city;          // 城市
  std::string legalPerson;   // 法人
  std::string address;       // 地址
  std::string url;           // 网址
  std::string email;         // 邮箱
  std::string phone;         // 电话
  std::string mainBusiness;  // 主营业务
  std::string businessScope; // 经营范围

  std::vector<StockDetail> detail; // 每日行情
};

// 知识图谱实体
struct Entity {
  std::string info; // 实体内容
  int type = -1;    // 实体类型下标（EntityNames 的下标）
};

// 知识图谱三元组
struct Triple {
  std::string head;     // 头实体
  std::string relation; // 关系
  std::string tail;     // 尾实体
  int relationIndex = -1;
};
