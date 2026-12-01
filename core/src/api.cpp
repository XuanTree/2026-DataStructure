#include "api.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "data_store.h"
#include "json_util.h"
#include "knowledge_graph.h"
#include "search.h"
#include "sort.h"

#ifndef DS_PROJECT_ROOT
#define DS_PROJECT_ROOT "."
#endif

namespace {

thread_local std::string g_result;

const char *ret(std::string s) {
  g_result = std::move(s);
  return g_result.c_str();
}

double parseDouble(const std::string &s) {
  if (s.empty()) {
    return 0.0;
  }
  char *end = nullptr;
  double value = std::strtod(s.c_str(), &end);
  return end == s.c_str() ? 0.0 : value;
}

bool containsNoCase(const std::string &text, const std::string &needle) {
  if (needle.empty())
    return true;
  auto it = std::search(text.begin(), text.end(), needle.begin(), needle.end(),
                        [](char a, char b) {
                          return std::tolower(static_cast<unsigned char>(a)) ==
                                 std::tolower(static_cast<unsigned char>(b));
                        });
  return it != text.end();
}

void writeStockJson(std::ostringstream &os, const Stock &s,
                    bool includeDetail = false, int detailLimit = 0) {
  os << "{";
  os << "\"stockCode\":" << jstr(s.stockCode) << ",";
  os << "\"indusName\":" << jstr(s.indusName) << ",";
  os << "\"sname\":" << jstr(s.sname) << ",";
  os << "\"industryCode\":" << jstr(s.industryCode) << ",";
  os << "\"category\":" << jstr(s.category) << ",";
  os << "\"subCategory\":" << jstr(s.subCategory) << ",";
  os << "\"exchange\":" << jstr(s.exchange) << ",";
  os << "\"company\":" << jstr(s.company) << ",";
  os << "\"launchDate\":" << jstr(s.launchDate) << ",";
  os << "\"province\":" << jstr(s.province) << ",";
  os << "\"city\":" << jstr(s.city) << ",";
  os << "\"legalPerson\":" << jstr(s.legalPerson) << ",";
  os << "\"address\":" << jstr(s.address) << ",";
  os << "\"url\":" << jstr(s.url) << ",";
  os << "\"email\":" << jstr(s.email) << ",";
  os << "\"phone\":" << jstr(s.phone) << ",";
  os << "\"mainBusiness\":" << jstr(s.mainBusiness) << ",";
  os << "\"businessScope\":" << jstr(s.businessScope) << ",";
  os << "\"detailCount\":" << s.detail.size();

  if (includeDetail) {
    size_t n = s.detail.size();
    if (detailLimit > 0 && n > static_cast<size_t>(detailLimit)) {
      n = static_cast<size_t>(detailLimit);
    }
    os << ",\"detail\":[";
    for (size_t i = 0; i < n; ++i) {
      if (i > 0)
        os << ",";
      const StockDetail &d = s.detail[i];
      os << "{";
      os << "\"date\":" << jstr(d.date) << ",";
      os << "\"open\":" << jnum(d.openPrice, 3) << ",";
      os << "\"close\":" << jnum(d.closePrice, 3) << ",";
      os << "\"high\":" << jnum(d.highest, 3) << ",";
      os << "\"low\":" << jnum(d.lowest, 3) << ",";
      os << "\"volume\":" << jnum(d.volume, 0) << ",";
      os << "\"turnover\":" << jnum(d.turnover, 0) << ",";
      os << "\"changeRate\":" << jstr(d.changeRate) << ",";
      os << "\"riseFallRate\":" << jstr(d.riseFallRate) << ",";
      os << "\"riseFallAmount\":" << jnum(d.riseFallAmount, 3);
      os << "}";
    }
    os << "]";
  }
  os << "}";
}

std::string stockJson(const Stock &s, bool includeDetail = false,
                      int detailLimit = 0) {
  std::ostringstream os;
  writeStockJson(os, s, includeDetail, detailLimit);
  return os.str();
}

std::string sortRowJson(const SortRow &r) {
  std::ostringstream os;
  os << "{";
  os << "\"stockCode\":" << jstr(r.stockCode) << ",";
  os << "\"indusName\":" << jstr(r.indusName) << ",";
  os << "\"sname\":" << jstr(r.sname) << ",";
  os << "\"industryCode\":" << jstr(r.industryCode) << ",";
  os << "\"category\":" << jstr(r.category) << ",";
  os << "\"subCategory\":" << jstr(r.subCategory) << ",";
  os << "\"company\":" << jstr(r.company) << ",";
  os << "\"province\":" << jstr(r.province) << ",";
  os << "\"city\":" << jstr(r.city) << ",";
  os << "\"date\":" << jstr(r.date) << ",";
  os << "\"volume\":" << jnum(r.volume, 0) << ",";
  os << "\"turnover\":" << jnum(r.turnover, 0);
  os << "}";
  return os.str();
}

std::string searchMetricsJson(const SearchMetrics &m, bool includeMatches) {
  std::ostringstream os;
  os << "{";
  os << "\"strategy\":" << jstr(m.strategy) << ",";
  os << "\"label\":" << jstr(m.label) << ",";
  os << "\"found\":" << jbool(m.found) << ",";
  os << "\"asl\":" << jnum(m.asl, 2) << ",";
  os << "\"comparisons\":" << m.comparisons << ",";
  os << "\"position\":" << m.position << ",";
  os << "\"message\":" << jstr(m.message);
  if (includeMatches) {
    os << ",\"matchCount\":" << m.matches.size() << ",\"matches\":[";
    for (size_t i = 0; i < m.matches.size(); ++i) {
      if (i > 0)
        os << ",";
      os << stockJson(m.matches[i], false);
    }
    os << "]";
  }
  os << "}";
  return os.str();
}

std::string buildQaAnswer(const std::string &question) {
  const auto &store = DataStore::instance();
  auto entities = store.entities();
  std::string matched;
  for (const auto &e : entities) {
    if (e.info.empty())
      continue;
    if (question.find(e.info) != std::string::npos) {
      if (e.info.size() > matched.size()) {
        matched = e.info;
      }
    }
  }

  std::ostringstream os;
  os << "{";
  os << "\"engine\":\"local-kg-retrieval\",";
  os << "\"question\":" << jstr(question);
  if (matched.empty()) {
    os << ",\"found\":false,\"answer\":\"知识图谱中无相关内容\","
          "\"entities\":[],\"stocks\":[]";
    os << "}";
    return os.str();
  }
  os << ",\"entity\":" << jstr(matched);
  os << ",\"found\":true";

  auto kg = KnowledgeGraph::instance().recommend(matched);
  std::vector<std::string> stocks;
  std::ostringstream detail;
  if (kg.hasStocks) {
    for (size_t i = 0; i < kg.items.size() && i < 12; ++i) {
      stocks.push_back(kg.items[i].stock);
    }
    if (!stocks.empty()) {
      detail << "根据知识图谱，与「" << matched << "」直接相连的股票共有 "
             << kg.items.size() << " 支：";
      for (size_t i = 0; i < stocks.size(); ++i) {
        if (i > 0)
          detail << "、";
        detail << stocks[i];
      }
      if (kg.items.size() > stocks.size()) {
        detail << " 等";
      }
      detail << "。";
    }
  }

  if (detail.str().empty()) {
    // 如果输入的是股票实体，直接回答该股票三元组
    auto triples = store.triples();
    std::vector<std::string> facts;
    for (const auto &t : triples) {
      if (t.head == matched) {
        facts.push_back(t.relation + "：" + t.tail);
      }
    }
    if (!facts.empty()) {
      detail << "根据知识图谱，" << matched << " 的相关信息为：";
      for (size_t i = 0; i < facts.size(); ++i) {
        if (i > 0)
          detail << "；";
        detail << facts[i];
      }
      detail << "。";
    }
  }

  std::string answer = detail.str();
  if (answer.empty()) {
    answer = "知识图谱中无相关内容";
    os << ",\"found\":false";
  }
  os << ",\"answer\":" << jstr(answer);
  os << ",\"stocks\":[";
  for (size_t i = 0; i < stocks.size(); ++i) {
    if (i > 0)
      os << ",";
    os << jstr(stocks[i]);
  }
  os << "],\"entities\":[" << jstr(matched) << "]";
  os << "}";
  return os.str();
}

} // namespace

extern "C" const char *ds_api_init(const char *dataDir) {
  std::string root = DS_PROJECT_ROOT;
  std::string dir;
  if (dataDir && *dataDir) {
    dir = dataDir;
  } else {
    dir = root + "/data";
  }
  bool ok = DataStore::instance().load(dir);
  if (ok) {
    KnowledgeGraph::instance().load(DataStore::instance().entities(),
                                    DataStore::instance().triples());
  }
  std::ostringstream os;
  os << "{";
  os << "\"ok\":" << jbool(ok) << ",";
  os << "\"dataDir\":" << jstr(DataStore::instance().dataDir()) << ",";
  os << "\"stockCount\":" << DataStore::instance().stockCount() << ",";
  os << "\"entityCount\":" << DataStore::instance().entities().size() << ",";
  os << "\"tripleCount\":" << DataStore::instance().triples().size();
  if (!ok) {
    os << ",\"message\":\"数据加载失败，请检查 data 目录\"";
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_reload(void) {
  bool ok = DataStore::instance().reload();
  if (ok) {
    KnowledgeGraph::instance().load(DataStore::instance().entities(),
                                    DataStore::instance().triples());
  }
  std::ostringstream os;
  os << "{";
  os << "\"ok\":" << jbool(ok) << ",";
  os << "\"stockCount\":" << DataStore::instance().stockCount() << ",";
  os << "\"entityCount\":" << DataStore::instance().entities().size() << ",";
  os << "\"tripleCount\":" << DataStore::instance().triples().size();
  if (!ok) {
    os << ",\"message\":\"重新加载失败\"";
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_overview(void) {
  const auto &store = DataStore::instance();
  auto stocks = store.stocks();
  auto entities = store.entities();
  auto triples = store.triples();

  std::string minDate, maxDate;
  size_t days = 0;
  for (const auto &s : stocks) {
    for (const auto &d : s.detail) {
      if (minDate.empty() || d.date < minDate)
        minDate = d.date;
      if (maxDate.empty() || d.date > maxDate)
        maxDate = d.date;
      ++days;
    }
  }
  (void)days;

  std::ostringstream os;
  os << "{";
  os << "\"ok\":" << jbool(store.stockCount() > 0) << ",";
  os << "\"dataDir\":" << jstr(store.dataDir()) << ",";
  os << "\"stockCount\":" << store.stockCount() << ",";
  os << "\"detailFileCount\":" << store.detailFileCount() << ",";
  os << "\"detailRowCount\":" << store.detailRowCount() << ",";
  os << "\"entityCount\":" << entities.size() << ",";
  os << "\"tripleCount\":" << triples.size() << ",";
  os << "\"kgNodeCount\":" << KnowledgeGraph::instance().nodeCount() << ",";
  os << "\"kgEdgeCount\":" << KnowledgeGraph::instance().edgeCount() << ",";
  os << "\"dateRange\":{\"min\":" << jstr(minDate)
     << ",\"max\":" << jstr(maxDate) << "}";
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_market_snapshot(const char *date) {
  auto stocks = DataStore::instance().stocks();
  std::string target = date ? date : "";
  if (target.empty()) {
    for (const auto &s : stocks) {
      for (const auto &d : s.detail) {
        if (d.date > target) {
          target = d.date;
        }
      }
    }
  }

  struct Item {
    const Stock *stock;
    const StockDetail *detail;
    double rate;
  };
  std::vector<Item> items;
  for (const auto &s : stocks) {
    for (const auto &d : s.detail) {
      if (d.date == target) {
        items.push_back(Item{&s, &d, parseDouble(d.riseFallRate)});
        break;
      }
    }
  }

  std::sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
    return a.detail->volume > b.detail->volume;
  });

  int up = 0, down = 0, flat = 0;
  double totalVolume = 0.0, totalTurnover = 0.0;
  struct IndustryStat {
    std::string category;
    int count = 0;
    int up = 0;
    int down = 0;
    double volume = 0.0;
    double rateSum = 0.0;
  };
  std::map<std::string, IndustryStat> industries;

  for (const auto &it : items) {
    if (it.rate > 0) {
      ++up;
    } else if (it.rate < 0) {
      ++down;
    } else {
      ++flat;
    }
    totalVolume += it.detail->volume;
    totalTurnover += it.detail->turnover;
    IndustryStat &stat = industries[it.stock->industryCode];
    stat.category = it.stock->category;
    ++stat.count;
    if (it.rate > 0) {
      ++stat.up;
    } else if (it.rate < 0) {
      ++stat.down;
    }
    stat.volume += it.detail->volume;
    stat.rateSum += it.rate;
  }

  std::vector<std::pair<std::string, IndustryStat>> industryList(
      industries.begin(), industries.end());
  std::sort(industryList.begin(), industryList.end(),
            [](const auto &a, const auto &b) {
              return a.second.volume > b.second.volume;
            });

  std::ostringstream os;
  os << "{";
  os << "\"ok\":true,";
  os << "\"date\":" << jstr(target) << ",";
  os << "\"total\":" << items.size() << ",";
  os << "\"up\":" << up << ",\"down\":" << down << ",\"flat\":" << flat << ",";
  os << "\"totalVolume\":" << jnum(totalVolume, 0) << ",";
  os << "\"totalTurnover\":" << jnum(totalTurnover, 0) << ",";
  os << "\"items\":[";
  for (size_t i = 0; i < items.size(); ++i) {
    if (i > 0)
      os << ",";
    const Stock &s = *items[i].stock;
    const StockDetail &d = *items[i].detail;
    os << "{";
    os << "\"stockCode\":" << jstr(s.stockCode) << ",";
    os << "\"indusName\":" << jstr(s.indusName) << ",";
    os << "\"sname\":" << jstr(s.sname) << ",";
    os << "\"industryCode\":" << jstr(s.industryCode) << ",";
    os << "\"category\":" << jstr(s.category) << ",";
    os << "\"province\":" << jstr(s.province) << ",";
    os << "\"city\":" << jstr(s.city) << ",";
    os << "\"date\":" << jstr(d.date) << ",";
    os << "\"riseFallRate\":" << jstr(d.riseFallRate) << ",";
    os << "\"rate\":" << jnum(items[i].rate, 2) << ",";
    os << "\"riseFallAmount\":" << jnum(d.riseFallAmount, 3) << ",";
    os << "\"volume\":" << jnum(d.volume, 0) << ",";
    os << "\"turnover\":" << jnum(d.turnover, 0);
    os << "}";
  }
  os << "],\"industries\":[";
  for (size_t i = 0; i < industryList.size(); ++i) {
    if (i > 0)
      os << ",";
    const auto &code = industryList[i].first;
    const auto &stat = industryList[i].second;
    os << "{";
    os << "\"code\":" << jstr(code) << ",";
    os << "\"category\":" << jstr(stat.category) << ",";
    os << "\"count\":" << stat.count << ",";
    os << "\"up\":" << stat.up << ",";
    os << "\"down\":" << stat.down << ",";
    os << "\"avgRate\":"
       << jnum(stat.count == 0 ? 0.0 : stat.rateSum / stat.count, 2) << ",";
    os << "\"volume\":" << jnum(stat.volume, 0);
    os << "}";
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_stocks(int offset, int limit,
                                     const char *keyword) {
  if (offset < 0)
    offset = 0;
  if (limit <= 0)
    limit = 20;
  if (limit > 500)
    limit = 500;
  size_t total = 0;
  auto items = DataStore::instance().stocksPage(static_cast<size_t>(offset),
                                                static_cast<size_t>(limit),
                                                keyword ? keyword : "", &total);
  std::ostringstream os;
  os << "{";
  os << "\"ok\":true,";
  os << "\"total\":" << total << ",";
  os << "\"offset\":" << offset << ",";
  os << "\"limit\":" << limit << ",";
  os << "\"items\":[";
  for (size_t i = 0; i < items.size(); ++i) {
    if (i > 0)
      os << ",";
    os << stockJson(items[i], false);
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_stock(const char *code, int includeDetail,
                                    int detailLimit) {
  Stock s;
  if (!code || !DataStore::instance().stockByCode(code, s)) {
    return ret("{\"ok\":false,\"message\":\"未找到该股票\"}");
  }
  std::ostringstream os;
  os << "{\"ok\":true,\"stock\":"
     << stockJson(s, includeDetail != 0, detailLimit) << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_print_stock(int pos) {
  Stock s;
  if (!DataStore::instance().stockAt(pos, s)) {
    return ret("{\"ok\":false,\"message\":\"位置非法，请输入 1~" +
               std::to_string(DataStore::instance().stockCount()) + "\"}");
  }
  std::ostringstream os;
  os << "{\"ok\":true,\"position\":" << pos
     << ",\"stock\":" << stockJson(s, true, 0) << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_delete_stock(const char *indusName) {
  Stock deleted;
  std::string message;
  bool ok = DataStore::instance().deleteByIndusName(indusName ? indusName : "",
                                                    deleted, message);
  std::ostringstream os;
  os << "{\"ok\":" << jbool(ok) << ",\"message\":" << jstr(message)
     << ",\"remaining\":" << DataStore::instance().stockCount()
     << ",\"newStocksPath\":" << jstr(DataStore::instance().newStocksPath());
  if (ok) {
    os << ",\"deleted\":" << stockJson(deleted, true, 0);
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_modify_stock(const char *indusName,
                                           const char *newCompany) {
  Stock modified;
  std::string message;
  bool ok = DataStore::instance().modifyCompany(indusName ? indusName : "",
                                                newCompany ? newCompany : "",
                                                modified, message);
  std::ostringstream os;
  os << "{\"ok\":" << jbool(ok) << ",\"message\":" << jstr(message)
     << ",\"newStocksPath\":" << jstr(DataStore::instance().newStocksPath());
  if (ok) {
    os << ",\"modified\":" << stockJson(modified, true, 0);
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_search(const char *strategy,
                                     const char *keyword) {
  auto stocks = DataStore::instance().stocks();
  SearchMetrics m = SearchEngine::run(stocks, strategy ? strategy : "",
                                      keyword ? keyword : "");
  return ret(searchMetricsJson(m, true));
}

extern "C" const char *ds_api_search_metrics(const char *keyword) {
  auto stocks = DataStore::instance().stocks();
  auto metrics = SearchEngine::allMetrics(stocks, keyword ? keyword : "");
  std::ostringstream os;
  os << "{\"items\":[";
  for (size_t i = 0; i < metrics.size(); ++i) {
    if (i > 0)
      os << ",";
    os << searchMetricsJson(metrics[i], false);
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_sort(const char *method, const char *date,
                                   const char *city, const char *industry,
                                   int limit) {
  auto stocks = DataStore::instance().stocks();
  SortResult r =
      SortEngine::run(stocks, method ? method : "", date ? date : "",
                      city ? city : "", industry ? industry : "", limit);
  std::ostringstream os;
  os << "{";
  os << "\"ok\":true,";
  os << "\"method\":" << jstr(r.method) << ",";
  os << "\"label\":" << jstr(r.label) << ",";
  os << "\"kcn\":" << r.kcn << ",";
  os << "\"rmn\":" << r.rmn << ",";
  os << "\"message\":" << jstr(r.message) << ",";
  os << "\"count\":" << r.rows.size() << ",";
  os << "\"rows\":[";
  for (size_t i = 0; i < r.rows.size(); ++i) {
    if (i > 0)
      os << ",";
    os << sortRowJson(r.rows[i]);
  }
  os << "],\"daily\":[";
  for (size_t i = 0; i < r.daily.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"date\":" << jstr(r.daily[i].first)
       << ",\"volume\":" << jnum(r.daily[i].second, 0) << "}";
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_meta(void) {
  auto stocks = DataStore::instance().stocks();
  std::map<std::string, std::pair<std::string, std::string>> industries;
  std::set<std::string> cities;
  std::set<std::string> provinces;
  std::set<std::string, std::greater<std::string>> dates;
  std::map<std::string, int> industryCount;

  for (const auto &s : stocks) {
    if (!s.industryCode.empty()) {
      industries[s.industryCode] = {s.category, s.subCategory};
      ++industryCount[s.industryCode];
    }
    if (!s.city.empty())
      cities.insert(s.city);
    if (!s.province.empty())
      provinces.insert(s.province);
    for (const auto &d : s.detail) {
      dates.insert(d.date);
    }
  }

  std::ostringstream os;
  os << "{";
  os << "\"industries\":[";
  bool first = true;
  for (const auto &kv : industries) {
    if (!first)
      os << ",";
    first = false;
    os << "{\"code\":" << jstr(kv.first)
       << ",\"category\":" << jstr(kv.second.first)
       << ",\"subCategory\":" << jstr(kv.second.second)
       << ",\"count\":" << industryCount[kv.first] << "}";
  }
  os << "],\"cities\":[";
  first = true;
  for (const auto &c : cities) {
    if (!first)
      os << ",";
    first = false;
    os << jstr(c);
  }
  os << "],\"provinces\":[";
  first = true;
  for (const auto &p : provinces) {
    if (!first)
      os << ",";
    first = false;
    os << jstr(p);
  }
  os << "],\"dates\":[";
  size_t dateCount = 0;
  first = true;
  for (const auto &d : dates) {
    if (dateCount++ >= 800)
      break;
    if (!first)
      os << ",";
    first = false;
    os << jstr(d);
  }
  os << "],\"sortMethods\":[";
  {
    auto methods = SortEngine::methods();
    for (size_t i = 0; i < methods.size(); ++i) {
      if (i > 0)
        os << ",";
      os << "{\"id\":" << jstr(methods[i].first)
         << ",\"label\":" << jstr(methods[i].second) << "}";
    }
  }
  os << "],\"searchStrategies\":[";
  {
    auto strategies = SearchEngine::strategies();
    for (size_t i = 0; i < strategies.size(); ++i) {
      if (i > 0)
        os << ",";
      os << "{\"id\":" << jstr(strategies[i].first)
         << ",\"label\":" << jstr(strategies[i].second) << "}";
    }
  }
  os << "],\"entityTypes\":[";
  {
    const auto &names = KnowledgeGraph::entityNames();
    for (size_t i = 0; i < names.size(); ++i) {
      if (i > 0)
        os << ",";
      os << jstr(names[i]);
    }
  }
  os << "],\"relationshipTypes\":[";
  {
    const auto &names = KnowledgeGraph::relationshipNames();
    for (size_t i = 0; i < names.size(); ++i) {
      if (i > 0)
        os << ",";
      os << jstr(names[i]);
    }
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_stock_names(const char *keyword) {
  auto stocks = DataStore::instance().stocks();
  std::string key = keyword ? keyword : "";
  std::ostringstream os;
  os << "{\"items\":[";
  int count = 0;
  for (const auto &s : stocks) {
    if (count >= 30)
      break;
    if (!key.empty() && !containsNoCase(s.sname, key) &&
        !containsNoCase(s.indusName, key)) {
      continue;
    }
    if (count > 0)
      os << ",";
    os << "{\"sname\":" << jstr(s.sname)
       << ",\"indusName\":" << jstr(s.indusName)
       << ",\"stockCode\":" << jstr(s.stockCode) << "}";
    ++count;
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_entity_recognize(const char *rule,
                                               const char *text) {
  std::vector<std::string> matches =
      entityRecognition(text ? text : "", rule ? rule : "");
  std::ostringstream os;
  os << "{\"ok\":true,\"rule\":" << jstr(rule ? rule : "")
     << ",\"text\":" << jstr(text ? text : "")
     << ",\"count\":" << matches.size() << ",\"entities\":[";
  for (size_t i = 0; i < matches.size(); ++i) {
    if (i > 0)
      os << ",";
    os << jstr(matches[i]);
  }
  os << "]";
  if (matches.empty()) {
    os << ",\"message\":\"无匹配\"";
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_relation_extract(const char *entity1,
                                               const char *entity2,
                                               const char *text) {
  std::vector<RelationHit> hits = relationExtraction(
      text ? text : "", entity1 ? entity1 : "", entity2 ? entity2 : "");
  std::ostringstream os;
  os << "{\"ok\":true,\"found\":" << jbool(!hits.empty())
     << ",\"count\":" << hits.size() << ",\"hits\":[";
  for (size_t i = 0; i < hits.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"relation\":" << jstr(hits[i].relation)
       << ",\"head\":" << jstr(hits[i].head)
       << ",\"tail\":" << jstr(hits[i].tail) << ",\"triple\":"
       << jstr(hits[i].head + "-" + hits[i].relation + "-" + hits[i].tail)
       << "}";
  }
  os << "]";
  if (hits.empty()) {
    os << ",\"message\":\"实体之间不存在关系\"";
  }
  os << "}";
  return ret(os.str());
}

extern "C" const char *ds_api_kg_stats(void) {
  const auto &store = DataStore::instance();
  auto entities = store.entities();
  auto triples = store.triples();
  const auto &entityTypes = KnowledgeGraph::entityNames();
  const auto &relationshipTypes = KnowledgeGraph::relationshipNames();
  std::vector<int> entityCounts(entityTypes.size(), 0);
  std::vector<int> relationCounts(relationshipTypes.size(), 0);

  for (const auto &e : entities) {
    if (e.type >= 0 && e.type < static_cast<int>(entityCounts.size())) {
      ++entityCounts[e.type];
    }
  }
  for (const auto &t : triples) {
    if (t.relationIndex >= 0 &&
        t.relationIndex < static_cast<int>(relationCounts.size())) {
      ++relationCounts[t.relationIndex];
    }
  }

  std::vector<KnowledgeGraph::GraphNode> nodes;
  std::vector<KnowledgeGraph::GraphLink> links;
  KnowledgeGraph::instance().exportGraph(nodes, links, 0);
  std::vector<KnowledgeGraph::GraphNode> top = nodes;
  std::sort(
      top.begin(), top.end(),
      [](const KnowledgeGraph::GraphNode &a,
         const KnowledgeGraph::GraphNode &b) { return a.degree > b.degree; });

  std::ostringstream os;
  os << "{\"ok\":true";
  os << ",\"nodeCount\":" << KnowledgeGraph::instance().nodeCount();
  os << ",\"edgeCount\":" << KnowledgeGraph::instance().edgeCount();
  os << ",\"entityCount\":" << entities.size();
  os << ",\"tripleCount\":" << triples.size();
  os << ",\"entityTypes\":[";
  for (size_t i = 0; i < entityTypes.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"name\":" << jstr(entityTypes[i])
       << ",\"count\":" << entityCounts[i] << "}";
  }
  os << "],\"relationshipTypes\":[";
  for (size_t i = 0; i < relationshipTypes.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"name\":" << jstr(relationshipTypes[i])
       << ",\"count\":" << relationCounts[i] << "}";
  }
  os << "],\"topEntities\":[";
  size_t topN = std::min<size_t>(top.size(), 12);
  for (size_t i = 0; i < topN; ++i) {
    if (i > 0)
      os << ",";
    os << "{\"name\":" << jstr(top[i].name) << ",\"degree\":" << top[i].degree
       << ",\"type\":" << top[i].type;
    if (top[i].type >= 0 &&
        top[i].type < static_cast<int>(entityTypes.size())) {
      os << ",\"typeName\":" << jstr(entityTypes[top[i].type]);
    } else {
      os << ",\"typeName\":\"未知\"";
    }
    os << "}";
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_kg_graph(int limit) {
  if (limit < 0)
    limit = 0;
  if (limit == 0)
    limit = 600;
  std::vector<KnowledgeGraph::GraphNode> nodes;
  std::vector<KnowledgeGraph::GraphLink> links;
  KnowledgeGraph::instance().exportGraph(nodes, links,
                                         static_cast<size_t>(limit));
  const auto &entityTypes = KnowledgeGraph::entityNames();
  const auto &relations = KnowledgeGraph::relationshipNames();

  std::ostringstream os;
  os << "{\"ok\":true,\"nodeCount\":" << nodes.size()
     << ",\"linkCount\":" << links.size() << ",\"nodes\":[";
  for (size_t i = 0; i < nodes.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"id\":" << nodes[i].id << ",\"name\":" << jstr(nodes[i].name)
       << ",\"type\":" << nodes[i].type << ",\"degree\":" << nodes[i].degree;
    if (nodes[i].type >= 0 &&
        nodes[i].type < static_cast<int>(entityTypes.size())) {
      os << ",\"typeName\":" << jstr(entityTypes[nodes[i].type]);
    } else {
      os << ",\"typeName\":\"未知\"";
    }
    os << "}";
  }
  os << "],\"links\":[";
  for (size_t i = 0; i < links.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"source\":" << links[i].source << ",\"target\":" << links[i].target
       << ",\"relation\":" << links[i].relation;
    if (links[i].relation >= 0 &&
        links[i].relation < static_cast<int>(relations.size())) {
      os << ",\"relationName\":" << jstr(relations[links[i].relation]);
    } else {
      os << ",\"relationName\":\"未知关系\"";
    }
    os << "}";
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_kg_entity_names(void) {
  auto entities = DataStore::instance().entities();
  const auto &types = KnowledgeGraph::entityNames();
  std::ostringstream os;
  os << "{\"count\":" << entities.size() << ",\"items\":[";
  for (size_t i = 0; i < entities.size(); ++i) {
    if (i > 0)
      os << ",";
    os << "{\"name\":" << jstr(entities[i].info)
       << ",\"type\":" << entities[i].type;
    if (entities[i].type >= 0 &&
        entities[i].type < static_cast<int>(types.size())) {
      os << ",\"typeName\":" << jstr(types[entities[i].type]);
    } else {
      os << ",\"typeName\":\"未知\"";
    }
    os << "}";
  }
  os << "]}";
  return ret(os.str());
}

extern "C" const char *ds_api_recommend(const char *entity) {
  std::string name = entity ? entity : "";
  RecommendResult r = KnowledgeGraph::instance().recommend(name);
  const auto &rels = KnowledgeGraph::relationshipNames();
  std::ostringstream os;
  os << "{\"ok\":true,\"entity\":" << jstr(name)
     << ",\"found\":" << jbool(r.found)
     << ",\"hasStocks\":" << jbool(r.hasStocks)
     << ",\"message\":" << jstr(r.message) << ",\"count\":" << r.items.size()
     << ",\"items\":[";
  for (size_t i = 0; i < r.items.size(); ++i) {
    if (i > 0)
      os << ",";
    const auto &item = r.items[i];
    os << "{\"stock\":" << jstr(item.stock) << ",\"triples\":[";
    for (size_t j = 0; j < item.triples.size(); ++j) {
      if (j > 0)
        os << ",";
      os << "{\"head\":" << jstr(item.triples[j].head)
         << ",\"relation\":" << jstr(item.triples[j].relation)
         << ",\"tail\":" << jstr(item.triples[j].tail) << "}";
    }
    os << "],\"attributes\":{";
    bool firstAttr = true;
    for (const auto &t : item.triples) {
      if (!firstAttr)
        os << ",";
      firstAttr = false;
      os << jstr(t.relation) << ":" << jstr(t.tail);
    }
    os << "}}";
  }
  os << "]}";
  (void)rels;
  return ret(os.str());
}

extern "C" const char *ds_api_qa(const char *question) {
  return ret(buildQaAnswer(question ? question : ""));
}
