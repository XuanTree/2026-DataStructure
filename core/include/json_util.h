#pragma once

#include <string>

// 将普通字符串转义为 JSON 字符串内容（不含外层引号）
std::string jsonEscape(const std::string &s);

// 生成 JSON 字符串字面量（含外层引号）
inline std::string jstr(const std::string &s) {
  return "\"" + jsonEscape(s) + "\"";
}

// 生成 JSON 布尔值
inline std::string jbool(bool v) { return v ? "true" : "false"; }

// 生成 JSON 数字（默认保留 4 位小数）
std::string jnum(double v, int precision = 4);

// 生成 JSON 整数
inline std::string jint(long long v) { return std::to_string(v); }

// 从简单 JSON 对象文本中读取字符串字段，不存在时返回 def
std::string jsonGetString(const std::string &body, const std::string &key,
                          const std::string &def = "");

// 从简单 JSON 对象文本中读取整数字段，不存在时返回 def
long long jsonGetInt(const std::string &body, const std::string &key,
                     long long def = 0);

// 从简单 JSON 对象文本中读取布尔字段
bool jsonGetBool(const std::string &body, const std::string &key,
                 bool def = false);
