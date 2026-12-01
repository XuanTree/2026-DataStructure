# 股票信息管理与智能分析系统

北京林业大学 2025 级数据结构课程设计项目。系统以任务书给定的股票数据为基础，使用 C++20 实现顺序表、查找、排序与知识图谱算法，并通过 `extern "C"` 接口与 mongoose 本地 HTTP 服务器向网页端提供 REST API。

> 华为平台并行交易分析部分（第 15-16 关）不在网页端展示；网页端覆盖第 1-14 关与第 17-21 关。

## 功能模块

| 关卡 | 功能 | 后端实现 | 页面 |
| --- | --- | --- | --- |
| 第 1-3 关 | 股票信息存储、删除、修改 | `DataStore` | `web/pages/manage.html` |
| 第 4-10 关 | 顺序、折半、二叉排序树、B 树、字典树、开放地址、链地址查找与 ASL | `SearchEngine` | `web/pages/search.html` |
| 第 11-14 关 | 直接插入、快速、堆、归并排序与 KCN / RMN | `SortEngine` | `web/pages/sort.html` |
| 第 17 关 | 基于 BF 算法的实体识别 | `entityRecognition` | `web/pages/kg.html` |
| 第 18 关 | 基于 BF 算法的关系抽取 | `relationExtraction` | `web/pages/kg.html` |
| 第 19 关 | 邻接表知识图谱构建与可视化 | `KnowledgeGraph` | `web/pages/kg.html` |
| 第 20 关 | 基于知识图谱的股票推荐 | `KnowledgeGraph::recommend` | `web/pages/recommend.html` |
| 第 21 关（选做） | 知识图谱检索增强问答 | `ds_api_qa` | `web/pages/qa.html` |

## 技术栈

- **C++20**：数据结构类、文件读写、算法实现。
- **mongoose 7.24**：单文件 HTTP 服务器，监听 `8080` 端口。
- **extern "C" API**：`core/include/api.h` 暴露稳定 C 接口，内部由 C++ 类实现。
- **原生 HTML / CSS / JavaScript**：无前端框架与外部 CDN 依赖。
- **CMake**：构建工程并生成 `bin/app`。

## 目录结构

```text
DSProj/
├── CMakeLists.txt
├── README.md
├── core/
│   ├── include/
│   │   ├── api.h
│   │   ├── data_store.h
│   │   ├── ds_types.h
│   │   ├── json_util.h
│   │   ├── knowledge_graph.h
│   │   ├── search.h
│   │   ├── server.h
│   │   └── sort.h
│   ├── src/
│   │   ├── api.cpp
│   │   ├── data_store.cpp
│   │   ├── json_util.cpp
│   │   ├── knowledge_graph.cpp
│   │   ├── search.cpp
│   │   ├── server.cpp
│   │   └── sort.cpp
│   └── main.cpp
├── third_party/
│   └── mongoose/
│       ├── mongoose.h
│       └── mongoose.c
├── data/
│   ├── stocks.txt
│   ├── detail/
│   ├── entity.txt
│   └── relation.txt
└── web/
    ├── index.html
    ├── css/
    │   ├── main.css
    │   └── kg.css
    ├── pages/
    │   ├── manage.html
    │   ├── search.html
    │   ├── sort.html
    │   ├── kg.html
    │   ├── recommend.html
    │   ├── qa.html
    │   └── about.html
    └── scripts/
        ├── api.js
        ├── layout.js
        ├── home.js
        ├── manage.js
        ├── search.js
        ├── sort.js
        ├── kg.js
        ├── recommend.js
        └── qa.js
```

## 构建与运行

在项目根目录执行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./bin/app
```

浏览器打开：

```text
http://127.0.0.1:8080
```

服务器启动时会自动加载 `data/` 下的全部数据。程序通过编译期宏 `DS_PROJECT_ROOT` 定位数据与前端目录；也可以使用环境变量覆盖：

```bash
DS_DATA_DIR=/path/to/data DS_WEB_DIR=/path/to/web DS_PORT=8080 ./bin/app
```

## 数据文件

- `data/stocks.txt`：300 支股票基本信息，记录之间以单独一行 `#` 分隔，字段格式为 `信息名:信息内容`。
- `data/detail/*.txt`：股票每日行情，每行 10 个字段，以英文分号 `;` 分隔。
- `data/entity.txt`：知识图谱实体与实体类型。
- `data/relation.txt`：知识图谱三元组，每行 `头实体 关系 尾实体`。
- `data/new_stocks.txt`：执行删除或修改后生成的新股票信息文件。

## HTTP API

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| GET | `/api/overview` | 数据总览 |
| GET | `/api/market/snapshot?date=` | 最新交易日行情快照，用于首页涨跌热力图 |
| GET | `/api/meta` | 行业、城市、省份、日期等选项 |
| GET | `/api/stocks?offset=&limit=&keyword=` | 股票分页列表 |
| GET | `/api/stock?code=&detail=1&limit=` | 单支股票与行情 |
| POST | `/api/stock/print` | 按位序输出，body：`{"pos":1}` |
| POST | `/api/stock/delete` | 删除股票，body：`{"name":"乐鑫科技"}` |
| POST | `/api/stock/modify` | 修改公司全称，body：`{"name":"乐鑫科技","company":"..."}` |
| POST | `/api/search` | 查找，body：`{"strategy":"sequential","keyword":"..."}` |
| GET | `/api/search/metrics?keyword=` | 7 种策略 ASL 对比 |
| POST | `/api/sort` | 排序统计，body：`{"method":"insert","date":"20251022"}` |
| POST | `/api/kg/recognize` | 实体识别，body：`{"rule":"****隶属于","text":"..."}` |
| POST | `/api/kg/relations` | 关系抽取，body：`{"entity1":"...","entity2":"...","text":"..."}` |
| GET | `/api/kg/stats` | 知识图谱统计 |
| GET | `/api/kg/graph?limit=` | 图谱节点与边 |
| GET | `/api/kg/entity-names` | 图谱实体名称 |
| POST | `/api/kg/recommend` | 股票推荐，body：`{"entity":"C40"}` |
| POST | `/api/kg/qa` | 知识图谱问答，body：`{"question":"北京市有哪些股票？"}` |
| GET | `/api/reload` | 重新加载原始数据 |

## 说明

- 第 21 关当前采用本地知识图谱检索增强方式生成回答，保证答案以图谱三元组为依据；未检索到内容时统一输出“知识图谱中无相关内容”。
- 所有前端 CSS 均位于 `web/css/`，所有页面均位于 `web/pages/`，主页为 `web/index.html`。
- 算法指标（ASL、KCN、RMN）的实现口径与 `docs/example_codes` 及 `tests` 中的参考实现保持一致。
