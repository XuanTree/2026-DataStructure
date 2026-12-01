#pragma once

#include <string>

// 启动 mongoose HTTP 服务器。webDir 为静态文件目录，port 监听端口。
int run_server(const std::string &webDir, int port);
