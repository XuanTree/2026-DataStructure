#include <cstdio>
#include <cstdlib>
#include <string>

#include "api.h"
#include "server.h"

#ifndef DS_PROJECT_ROOT
#define DS_PROJECT_ROOT "."
#endif

int main(int argc, char **argv) {
  const std::string root = DS_PROJECT_ROOT;

  const char *envData = std::getenv("DS_DATA_DIR");
  const char *envWeb = std::getenv("DS_WEB_DIR");
  const char *envPort = std::getenv("DS_PORT");
  const char *envLLM = std::getenv("DS_LLM_ENDPOINT");

  std::string dataDir = envData ? envData : (root + "/data");
  std::string webDir = envWeb ? envWeb : (root + "/web");
  int port = 8080;
  if (envPort && std::atoi(envPort) > 0) {
    port = std::atoi(envPort);
  }
  if (argc > 1) {
    int p = std::atoi(argv[1]);
    if (p > 0)
      port = p;
  }

  const char *init = ds_api_init(dataDir.c_str());
  std::printf("[init] %s\n", init);
  if (envLLM && *envLLM) {
    std::printf(
        "[llm] 已配置 DS_LLM_ENDPOINT=%s（问答默认使用本地知识图谱检索）\n",
        envLLM);
  }

  return run_server(webDir, port);
}
