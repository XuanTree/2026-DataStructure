#pragma once

#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

#include "ds_types.h"

// 数据仓库：负责 stocks.txt、detail、entity.txt、relation.txt 的加载与持久化。
// 使用 C++ 类封装，所有对外接口均做了读写锁保护。
class DataStore {
public:
  static DataStore &instance();

  // 加载 dataDir 下的全部数据；失败返回 false
  bool load(const std::string &dataDir);
  bool reload();

  // 数据目录
  std::string dataDir() const;

  // 股票数量与明细行数
  size_t stockCount() const;
  size_t detailRowCount() const;
  size_t detailFileCount() const;

  // 股票快照（拷贝，避免调用方持有内部引用）
  std::vector<Stock> stocks() const;
  std::vector<Stock> stocksPage(size_t offset, size_t limit,
                                const std::string &keyword,
                                size_t *total) const;

  // 1-based 位序查询
  bool stockAt(int pos, Stock &out) const;
  bool stockByCode(const std::string &code, Stock &out) const;

  // 第2关：按股票简称删除，并写入 new_stocks.txt
  bool deleteByIndusName(const std::string &indusName, Stock &deleted,
                         std::string &message);

  // 第3关：按股票简称修改公司全称，并写入 new_stocks.txt
  bool modifyCompany(const std::string &indusName,
                     const std::string &newCompany, Stock &modified,
                     std::string &message);

  // 知识图谱数据
  std::vector<Entity> entities() const;
  std::vector<Triple> triples() const;

  // new_stocks.txt 的完整路径
  std::string newStocksPath() const;

private:
  DataStore() = default;
  ~DataStore() = default;
  DataStore(const DataStore &) = delete;
  DataStore &operator=(const DataStore &) = delete;

  bool loadStocksLocked();
  void loadEntitiesLocked();
  void loadRelationsLocked();
  bool saveStocksLocked() const;

  mutable std::shared_mutex mutex_;
  std::string dataDir_;
  std::vector<Stock> stocks_;
  std::vector<Entity> entities_;
  std::vector<Triple> triples_;
  size_t detailRows_ = 0;
  size_t detailFiles_ = 0;
  bool loaded_ = false;
};
