#include "sort.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

struct Rec {
  const Stock *s = nullptr;
  int detailIndex = -1;
};

double recVolume(const Rec &r) {
  if (!r.s || r.detailIndex < 0 ||
      r.detailIndex >= static_cast<int>(r.s->detail.size())) {
    return 0.0;
  }
  return r.s->detail[r.detailIndex].volume;
}

SortRow makeRow(const Rec &r) {
  SortRow row;
  if (!r.s || r.detailIndex < 0 ||
      r.detailIndex >= static_cast<int>(r.s->detail.size())) {
    return row;
  }
  const Stock &s = *r.s;
  const StockDetail &d = s.detail[r.detailIndex];
  row.stockCode = s.stockCode;
  row.indusName = s.indusName;
  row.sname = s.sname;
  row.industryCode = s.industryCode;
  row.category = s.category;
  row.subCategory = s.subCategory;
  row.company = s.company;
  row.province = s.province;
  row.city = s.city;
  row.date = d.date;
  row.volume = d.volume;
  row.turnover = d.turnover;
  return row;
}

std::vector<Rec> filterByDate(const std::vector<Stock> &stocks,
                              const std::string &date) {
  std::vector<Rec> out;
  for (const auto &s : stocks) {
    for (size_t j = 0; j < s.detail.size(); ++j) {
      if (s.detail[j].date == date) {
        out.push_back(Rec{&s, static_cast<int>(j)});
      }
    }
  }
  return out;
}

std::vector<Rec> filterByDateCity(const std::vector<Stock> &stocks,
                                  const std::string &date,
                                  const std::string &city) {
  std::vector<Rec> out;
  for (const auto &s : stocks) {
    if (s.city != city)
      continue;
    for (size_t j = 0; j < s.detail.size(); ++j) {
      if (s.detail[j].date == date) {
        out.push_back(Rec{&s, static_cast<int>(j)});
      }
    }
  }
  return out;
}

std::vector<Rec> filterByDateIndustry(const std::vector<Stock> &stocks,
                                      const std::string &date,
                                      const std::string &industry) {
  std::vector<Rec> out;
  for (const auto &s : stocks) {
    if (s.industryCode != industry)
      continue;
    for (size_t j = 0; j < s.detail.size(); ++j) {
      if (s.detail[j].date == date) {
        out.push_back(Rec{&s, static_cast<int>(j)});
      }
    }
  }
  return out;
}

// ---------------- 直接插入排序（1-based） ----------------
void insertionSort(std::vector<Rec> &a, int &kcn, int &rmn) {
  int n = static_cast<int>(a.size()) - 1;
  for (int cur = 2; cur <= n; ++cur) {
    Rec temp = a[cur];
    ++rmn;
    int empty = cur;
    for (int j = cur - 1; j > 0; --j) {
      ++kcn;
      if (recVolume(temp) < recVolume(a[j])) {
        a[empty--] = a[j];
        ++rmn;
      } else {
        break;
      }
    }
    a[empty] = temp;
  }
}

// ---------------- 快速排序（1-based，教材划分） ----------------
int partition(std::vector<Rec> &a, int low, int high, int &kcn, int &rmn) {
  a[0] = a[low];
  ++rmn;
  double pivot = recVolume(a[0]);

  while (low < high) {
    while (low < high) {
      ++kcn;
      if (recVolume(a[high]) < pivot)
        break;
      --high;
    }
    a[low] = a[high];
    ++rmn;

    while (low < high) {
      ++kcn;
      if (recVolume(a[low]) > pivot)
        break;
      ++low;
    }
    a[high] = a[low];
    ++rmn;
  }
  a[low] = a[0];
  ++rmn;
  return low;
}

void quickSortImpl(std::vector<Rec> &a, int low, int high, int &kcn, int &rmn) {
  if (low >= high)
    return;
  int pivotPos = partition(a, low, high, kcn, rmn);
  quickSortImpl(a, low, pivotPos - 1, kcn, rmn);
  quickSortImpl(a, pivotPos + 1, high, kcn, rmn);
}

// ---------------- 堆排序（1-based 大根堆） ----------------
void heapAdjust(std::vector<Rec> &a, int s, int heapSize, int &kcn, int &rmn) {
  if (2 * s > heapSize) {
    rmn += 2;
    return;
  }
  Rec temp = a[s];
  int position = 2 * s;
  if (position + 1 <= heapSize) {
    ++kcn;
    if (recVolume(a[position + 1]) > recVolume(a[position])) {
      position = position + 1;
    }
  }
  ++kcn;
  if (recVolume(a[s]) >= recVolume(a[position])) {
    rmn += 2;
    return;
  }
  a[s] = a[position];
  a[position] = temp;
  ++rmn;
  heapAdjust(a, position, heapSize, kcn, rmn);
}

void createHeap(std::vector<Rec> &a, int &kcn, int &rmn) {
  int n = static_cast<int>(a.size()) - 1;
  for (int i = n / 2; i >= 1; --i) {
    heapAdjust(a, i, n, kcn, rmn);
  }
}

// ---------------- 归并排序 ----------------
struct DailyVolume {
  std::string date;
  double volume = 0.0;
};

void mergeSortImpl(std::vector<DailyVolume> &a, std::vector<DailyVolume> &tmp,
                   int left, int right, int &kcn, int &rmn) {
  if (left >= right)
    return;
  int mid = left + (right - left) / 2;
  mergeSortImpl(a, tmp, left, mid, kcn, rmn);
  mergeSortImpl(a, tmp, mid + 1, right, kcn, rmn);

  int i = left;
  int j = mid + 1;
  int k = left;
  while (i <= mid && j <= right) {
    ++kcn;
    if (a[i].volume <= a[j].volume) {
      tmp[k++] = a[i++];
    } else {
      tmp[k++] = a[j++];
    }
    ++rmn;
  }
  while (i <= mid) {
    tmp[k++] = a[i++];
    ++rmn;
  }
  while (j <= right) {
    tmp[k++] = a[j++];
    ++rmn;
  }
  for (int t = left; t <= right; ++t) {
    a[t] = tmp[t];
  }
}

std::vector<std::pair<std::string, double>>
aggregateIndustryDaily(const std::vector<Stock> &stocks,
                       const std::string &industry) {
  std::vector<std::pair<std::string, double>> out;
  for (const auto &s : stocks) {
    if (s.industryCode != industry)
      continue;
    for (const auto &d : s.detail) {
      bool found = false;
      for (auto &item : out) {
        if (item.first == d.date) {
          item.second += d.volume;
          found = true;
          break;
        }
      }
      if (!found) {
        out.emplace_back(d.date, d.volume);
      }
    }
  }
  return out;
}

} // namespace

SortResult SortEngine::run(const std::vector<Stock> &stocks,
                           const std::string &method, const std::string &date,
                           const std::string &city, const std::string &industry,
                           int limit) {
  SortResult result;
  result.method = method;

  if (method == "insert") {
    result.label = "直接插入排序";
    if (date.empty()) {
      result.message = "请输入指定日期（格式 YYYYMMDD）";
      return result;
    }
    std::vector<Rec> recs = filterByDate(stocks, date);
    if (recs.empty()) {
      result.message = "指定日期没有成交量记录";
      return result;
    }
    std::vector<Rec> a(recs.size() + 1);
    for (size_t i = 0; i < recs.size(); ++i) {
      a[i + 1] = recs[i];
    }
    insertionSort(a, result.kcn, result.rmn);
    for (size_t i = 1; i < a.size(); ++i) {
      result.rows.push_back(makeRow(a[i]));
    }
    if (limit > 0 && static_cast<int>(result.rows.size()) > limit) {
      result.rows.resize(static_cast<size_t>(limit));
    }
    result.message = "按成交量从小到大排序";
    return result;
  }

  if (method == "quick") {
    result.label = "快速排序";
    if (date.empty() || city.empty()) {
      result.message = "请输入指定日期与城市";
      return result;
    }
    std::vector<Rec> recs = filterByDateCity(stocks, date, city);
    if (recs.empty()) {
      result.message = "指定城市在该日期没有成交量记录";
      return result;
    }
    std::vector<Rec> a(recs.size() + 1);
    for (size_t i = 0; i < recs.size(); ++i) {
      a[i + 1] = recs[i];
    }
    quickSortImpl(a, 1, static_cast<int>(a.size()) - 1, result.kcn, result.rmn);
    for (size_t i = 1; i < a.size(); ++i) {
      result.rows.push_back(makeRow(a[i]));
    }
    if (limit > 0 && static_cast<int>(result.rows.size()) > limit) {
      result.rows.resize(static_cast<size_t>(limit));
    }
    result.message = "按成交量从小到大排序";
    return result;
  }

  if (method == "heap") {
    result.label = "堆排序";
    if (date.empty() || industry.empty()) {
      result.message = "请输入指定日期与行业编码";
      return result;
    }
    std::vector<Rec> recs = filterByDateIndustry(stocks, date, industry);
    if (recs.empty()) {
      result.message = "指定行业在该日期没有成交量记录";
      return result;
    }
    int topN = limit > 0 ? limit : 3;
    std::vector<Rec> a(recs.size() + 1);
    for (size_t i = 0; i < recs.size(); ++i) {
      a[i + 1] = recs[i];
    }
    createHeap(a, result.kcn, result.rmn);
    int n = static_cast<int>(a.size()) - 1;
    int picked = 0;
    while (n > 0 && picked < topN) {
      result.rows.push_back(makeRow(a[1]));
      a[1] = a[n--];
      heapAdjust(a, 1, n, result.kcn, result.rmn);
      ++picked;
    }
    result.message = "按成交量从大到小输出 Top" + std::to_string(topN);
    return result;
  }

  if (method == "merge") {
    result.label = "归并排序";
    if (industry.empty()) {
      result.message = "请输入指定行业编码";
      return result;
    }
    auto daily = aggregateIndustryDaily(stocks, industry);
    if (daily.empty()) {
      result.message = "该行业没有成交量记录";
      return result;
    }
    std::vector<DailyVolume> a(daily.size() + 1);
    for (size_t i = 0; i < daily.size(); ++i) {
      a[i + 1] = DailyVolume{daily[i].first, daily[i].second};
    }
    std::vector<DailyVolume> tmp(a.size());
    mergeSortImpl(a, tmp, 1, static_cast<int>(a.size()) - 1, result.kcn,
                  result.rmn);
    for (size_t i = 1; i < a.size(); ++i) {
      result.daily.emplace_back(a[i].date, a[i].volume);
    }
    result.message = "指定行业按日期的成交量已从小到大排序";
    return result;
  }

  result.label = "未知排序";
  result.message = "未知排序方法";
  return result;
}

std::vector<std::pair<std::string, std::string>> SortEngine::methods() {
  return {{"insert", "直接插入排序"},
          {"quick", "快速排序"},
          {"heap", "堆排序"},
          {"merge", "归并排序"}};
}
