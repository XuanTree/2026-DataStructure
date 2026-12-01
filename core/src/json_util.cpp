#include "json_util.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <sstream>

std::string jsonEscape(const std::string &s) {
  std::string out;
  out.reserve(s.size() + 16);
  for (unsigned char c : s) {
    switch (c) {
    case '"':
      out += "\\\"";
      break;
    case '\\':
      out += "\\\\";
      break;
    case '\b':
      out += "\\b";
      break;
    case '\f':
      out += "\\f";
      break;
    case '\n':
      out += "\\n";
      break;
    case '\r':
      out += "\\r";
      break;
    case '\t':
      out += "\\t";
      break;
    default:
      if (c < 0x20) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "\\u%04x", c);
        out += buf;
      } else {
        out.push_back(static_cast<char>(c));
      }
    }
  }
  return out;
}

std::string jnum(double v, int precision) {
  if (!std::isfinite(v)) {
    return "0";
  }
  std::ostringstream os;
  os.setf(std::ios::fixed);
  os << std::setprecision(precision) << v;
  return os.str();
}

namespace {

std::string trimCopy(const std::string &s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) {
    ++b;
  }
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) {
    --e;
  }
  return s.substr(b, e - b);
}

void appendUtf8(std::string &out, unsigned cp) {
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

// 找到 key 对应的值的起始位置
size_t findValueStart(const std::string &body, const std::string &key) {
  const std::string needle = "\"" + key + "\"";
  size_t k = body.find(needle);
  if (k == std::string::npos) {
    return std::string::npos;
  }
  size_t colon = body.find(':', k + needle.size());
  if (colon == std::string::npos) {
    return std::string::npos;
  }
  size_t v = colon + 1;
  while (v < body.size() && std::isspace(static_cast<unsigned char>(body[v]))) {
    ++v;
  }
  return v;
}

} // namespace

std::string jsonGetString(const std::string &body, const std::string &key,
                          const std::string &def) {
  size_t v = findValueStart(body, key);
  if (v == std::string::npos || v >= body.size()) {
    return def;
  }
  if (body[v] != '"') {
    // 非字符串：读到逗号/右括号为止
    size_t e = v;
    while (e < body.size() && body[e] != ',' && body[e] != '}') {
      ++e;
    }
    return trimCopy(body.substr(v, e - v));
  }
  ++v;
  std::string out;
  while (v < body.size()) {
    char c = body[v++];
    if (c == '"') {
      return out;
    }
    if (c != '\\') {
      out.push_back(c);
      continue;
    }
    if (v >= body.size()) {
      break;
    }
    char esc = body[v++];
    switch (esc) {
    case '"':
      out.push_back('"');
      break;
    case '\\':
      out.push_back('\\');
      break;
    case '/':
      out.push_back('/');
      break;
    case 'b':
      out.push_back('\b');
      break;
    case 'f':
      out.push_back('\f');
      break;
    case 'n':
      out.push_back('\n');
      break;
    case 'r':
      out.push_back('\r');
      break;
    case 't':
      out.push_back('\t');
      break;
    case 'u': {
      if (v + 4 <= body.size()) {
        unsigned cp = 0;
        for (int i = 0; i < 4; ++i) {
          char h = body[v + i];
          cp <<= 4;
          if (h >= '0' && h <= '9')
            cp |= static_cast<unsigned>(h - '0');
          else if (h >= 'a' && h <= 'f')
            cp |= static_cast<unsigned>(h - 'a' + 10);
          else if (h >= 'A' && h <= 'F')
            cp |= static_cast<unsigned>(h - 'A' + 10);
        }
        v += 4;
        appendUtf8(out, cp);
      }
      break;
    }
    default:
      out.push_back(esc);
      break;
    }
  }
  return out;
}

long long jsonGetInt(const std::string &body, const std::string &key,
                     long long def) {
  size_t v = findValueStart(body, key);
  if (v == std::string::npos || v >= body.size()) {
    return def;
  }
  if (body[v] == '"') {
    ++v;
  }
  char *end = nullptr;
  long long val = std::strtoll(body.c_str() + v, &end, 10);
  if (end == body.c_str() + v) {
    return def;
  }
  return val;
}

bool jsonGetBool(const std::string &body, const std::string &key, bool def) {
  size_t v = findValueStart(body, key);
  if (v == std::string::npos) {
    return def;
  }
  if (body.compare(v, 4, "true") == 0) {
    return true;
  }
  if (body.compare(v, 5, "false") == 0) {
    return false;
  }
  return jsonGetInt(body, key, def ? 1 : 0) != 0;
}
