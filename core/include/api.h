#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// 初始化数据目录（NULL 或空串时使用编译期项目根目录）
const char *ds_api_init(const char *dataDir);

// 重新加载原始数据
const char *ds_api_reload(void);

// 总览信息
const char *ds_api_overview(void);

// 最新交易日行情快照（用于涨跌热力图）
const char *ds_api_market_snapshot(const char *date);

// 股票列表 / 单支股票
const char *ds_api_stocks(int offset, int limit, const char *keyword);
const char *ds_api_stock(const char *code, int includeDetail, int detailLimit);

// 第1关：按位序输出股票完整信息
const char *ds_api_print_stock(int pos);

// 第2关：删除股票
const char *ds_api_delete_stock(const char *indusName);

// 第3关：修改公司全称
const char *ds_api_modify_stock(const char *indusName, const char *newCompany);

// 第4-10关：查找
const char *ds_api_search(const char *strategy, const char *keyword);
const char *ds_api_search_metrics(const char *keyword);

// 第11-14关：排序统计
const char *ds_api_sort(const char *method, const char *date, const char *city,
                        const char *industry, int limit);

// 表单选项
const char *ds_api_meta(void);
const char *ds_api_stock_names(const char *keyword);

// 第17关：实体识别
const char *ds_api_entity_recognize(const char *rule, const char *text);

// 第18关：关系抽取
const char *ds_api_relation_extract(const char *entity1, const char *entity2,
                                    const char *text);

// 第19关：知识图谱统计与结构
const char *ds_api_kg_stats(void);
const char *ds_api_kg_graph(int limit);
const char *ds_api_kg_entity_names(void);

// 第20关：基于知识图谱的股票推荐
const char *ds_api_recommend(const char *entity);

// 第21关（选做）：基于知识图谱的股票问答
const char *ds_api_qa(const char *question);

#ifdef __cplusplus
}
#endif
