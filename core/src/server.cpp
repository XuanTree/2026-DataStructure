#include "server.h"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "api.h"
#include "json_util.h"
#include "mongoose.h"

namespace {

std::string g_webDir;

std::string strView(const struct mg_str &s) {
  return std::string(s.buf, s.len);
}

std::string queryVar(const struct mg_http_message *hm, const char *name) {
  char buf[1024];
  int n = mg_http_get_var(&hm->query, name, buf, sizeof(buf));
  if (n <= 0)
    return {};
  return std::string(buf, static_cast<size_t>(n));
}

std::string bodyString(const struct mg_http_message *hm) {
  return std::string(hm->body.buf, hm->body.len);
}

std::string paramStr(const struct mg_http_message *hm, const std::string &body,
                     const char *key) {
  std::string v = jsonGetString(body, key, "");
  if (!v.empty())
    return v;
  return queryVar(hm, key);
}

long long paramInt(const struct mg_http_message *hm, const std::string &body,
                   const char *key, long long def) {
  long long v = jsonGetInt(body, key, LLONG_MIN);
  if (v != LLONG_MIN)
    return v;
  std::string q = queryVar(hm, key);
  if (q.empty())
    return def;
  return std::strtoll(q.c_str(), nullptr, 10);
}

void replyJson(struct mg_connection *c, int status, const char *body) {
  mg_http_reply(c, status,
                "Content-Type: application/json; charset=utf-8\r\n"
                "Access-Control-Allow-Origin: *\r\n"
                "Access-Control-Allow-Methods: GET,POST,OPTIONS\r\n"
                "Access-Control-Allow-Headers: Content-Type\r\n"
                "Cache-Control: no-store\r\n",
                "%s", body);
}

void replyOk(struct mg_connection *c, const char *body) {
  replyJson(c, 200, body);
}

void handleApi(struct mg_connection *c, struct mg_http_message *hm) {
  const std::string path = strView(hm->uri);
  const std::string method = strView(hm->method);
  const std::string body = bodyString(hm);

  if (method == "OPTIONS") {
    mg_http_reply(c, 204,
                  "Access-Control-Allow-Origin: *\r\n"
                  "Access-Control-Allow-Methods: GET,POST,OPTIONS\r\n"
                  "Access-Control-Allow-Headers: Content-Type\r\n",
                  "");
    return;
  }

  // ---- 基础信息 ----
  if (path == "/api/overview") {
    replyOk(c, ds_api_overview());
    return;
  }
  if (path == "/api/reload") {
    replyOk(c, ds_api_reload());
    return;
  }
  if (path == "/api/meta") {
    replyOk(c, ds_api_meta());
    return;
  }
  if (path == "/api/market/snapshot") {
    std::string date = paramStr(hm, body, "date");
    replyOk(c, ds_api_market_snapshot(date.c_str()));
    return;
  }
  if (path == "/api/stock-names") {
    std::string key = paramStr(hm, body, "keyword");
    replyOk(c, ds_api_stock_names(key.c_str()));
    return;
  }

  // ---- 股票管理 ----
  if (path == "/api/stocks") {
    int offset = static_cast<int>(paramInt(hm, body, "offset", 0));
    int limit = static_cast<int>(paramInt(hm, body, "limit", 20));
    std::string key = paramStr(hm, body, "keyword");
    replyOk(c, ds_api_stocks(offset, limit, key.c_str()));
    return;
  }
  if (path == "/api/stock") {
    std::string code = paramStr(hm, body, "code");
    int includeDetail = static_cast<int>(paramInt(hm, body, "detail", 0));
    int detailLimit = static_cast<int>(paramInt(hm, body, "limit", 0));
    replyOk(c, ds_api_stock(code.c_str(), includeDetail, detailLimit));
    return;
  }
  if (path == "/api/stock/print") {
    int pos = static_cast<int>(paramInt(hm, body, "pos", 0));
    replyOk(c, ds_api_print_stock(pos));
    return;
  }
  if (path == "/api/stock/delete") {
    std::string name = paramStr(hm, body, "name");
    if (name.empty()) {
      replyJson(c, 200, "{\"ok\":false,\"message\":\"请提供股票简称\"}");
      return;
    }
    replyOk(c, ds_api_delete_stock(name.c_str()));
    return;
  }
  if (path == "/api/stock/modify") {
    std::string name = paramStr(hm, body, "name");
    std::string company = paramStr(hm, body, "company");
    if (name.empty() || company.empty()) {
      replyJson(c, 200,
                "{\"ok\":false,\"message\":\"请提供股票简称与新的公司全称\"}");
      return;
    }
    replyOk(c, ds_api_modify_stock(name.c_str(), company.c_str()));
    return;
  }

  // ---- 查找 ----
  if (path == "/api/search") {
    std::string strategy = paramStr(hm, body, "strategy");
    std::string keyword = paramStr(hm, body, "keyword");
    replyOk(c, ds_api_search(strategy.c_str(), keyword.c_str()));
    return;
  }
  if (path == "/api/search/metrics") {
    std::string keyword = paramStr(hm, body, "keyword");
    replyOk(c, ds_api_search_metrics(keyword.c_str()));
    return;
  }

  // ---- 排序 ----
  if (path == "/api/sort") {
    std::string sortMethod = paramStr(hm, body, "method");
    std::string date = paramStr(hm, body, "date");
    std::string city = paramStr(hm, body, "city");
    std::string industry = paramStr(hm, body, "industry");
    int limit = static_cast<int>(paramInt(hm, body, "limit", 0));
    replyOk(c, ds_api_sort(sortMethod.c_str(), date.c_str(), city.c_str(),
                           industry.c_str(), limit));
    return;
  }

  // ---- 知识图谱 ----
  if (path == "/api/kg/stats") {
    replyOk(c, ds_api_kg_stats());
    return;
  }
  if (path == "/api/kg/graph") {
    int limit = static_cast<int>(paramInt(hm, body, "limit", 600));
    replyOk(c, ds_api_kg_graph(limit));
    return;
  }
  if (path == "/api/kg/entity-names") {
    replyOk(c, ds_api_kg_entity_names());
    return;
  }
  if (path == "/api/kg/entities" || path == "/api/kg/recognize") {
    std::string rule = paramStr(hm, body, "rule");
    std::string text = paramStr(hm, body, "text");
    replyOk(c, ds_api_entity_recognize(rule.c_str(), text.c_str()));
    return;
  }
  if (path == "/api/kg/relations" || path == "/api/kg/extract") {
    std::string e1 = paramStr(hm, body, "entity1");
    std::string e2 = paramStr(hm, body, "entity2");
    std::string text = paramStr(hm, body, "text");
    replyOk(c, ds_api_relation_extract(e1.c_str(), e2.c_str(), text.c_str()));
    return;
  }
  if (path == "/api/kg/recommend") {
    std::string entity = paramStr(hm, body, "entity");
    replyOk(c, ds_api_recommend(entity.c_str()));
    return;
  }
  if (path == "/api/kg/qa") {
    std::string question = paramStr(hm, body, "question");
    replyOk(c, ds_api_qa(question.c_str()));
    return;
  }

  replyJson(c, 404, "{\"ok\":false,\"message\":\"API 不存在\"}");
}

void serveStatic(struct mg_connection *c, struct mg_http_message *hm) {
  std::string path = strView(hm->uri);
  struct mg_http_serve_opts opts;
  std::memset(&opts, 0, sizeof(opts));
  opts.root_dir = g_webDir.c_str();
  opts.extra_headers = "Access-Control-Allow-Origin: *\r\n";
  opts.mime_types = "js=application/javascript; charset=utf-8,"
                    "css=text/css; charset=utf-8,"
                    "html=text/html; charset=utf-8,"
                    "json=application/json; charset=utf-8,"
                    "svg=image/svg+xml";

  if (path == "/") {
    std::string index = g_webDir + "/index.html";
    mg_http_serve_file(c, hm, index.c_str(), &opts);
    return;
  }
  mg_http_serve_dir(c, hm, &opts);
}

void eventHandler(struct mg_connection *c, int ev, void *ev_data) {
  if (ev == MG_EV_HTTP_MSG) {
    auto *hm = static_cast<struct mg_http_message *>(ev_data);
    if (mg_match(hm->uri, mg_str("/api/#"), nullptr)) {
      handleApi(c, hm);
    } else {
      serveStatic(c, hm);
    }
  }
}

} // namespace

int run_server(const std::string &webDir, int port) {
  g_webDir = webDir;
  struct mg_mgr mgr;
  mg_mgr_init(&mgr);
  mg_log_set(MG_LL_INFO);

  char url[128];
  std::snprintf(url, sizeof(url), "http://0.0.0.0:%d", port);
  struct mg_connection *listener =
      mg_http_listen(&mgr, url, eventHandler, nullptr);
  if (!listener) {
    std::fprintf(stderr, "无法监听 %s\n", url);
    mg_mgr_free(&mgr);
    return 1;
  }

  std::printf("股票信息管理与智能分析系统已启动\n");
  std::printf("  静态目录: %s\n", g_webDir.c_str());
  std::printf("  访问地址: http://127.0.0.1:%d\n", port);
  std::fflush(stdout);

  for (;;) {
    mg_mgr_poll(&mgr, 100);
  }
  mg_mgr_free(&mgr);
  return 0;
}
