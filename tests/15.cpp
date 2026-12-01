#include <bits/stdc++.h>
#define MAXSIZE 10000
using namespace std;

/*================ 学生函数声明 ================*/

// 基于BF算法将输入的模式串与文本进行匹配
int BF(const char *S, const char *T, int pos);
// 实体识别函数
bool EntityRecognition(const char *S, const char *T, ofstream &fout);

/**
 * 从主串 S 的 pos 位置开始，用 BF（朴素模式匹配）查找模式串 T。
 *
 * @param S            主串（非结构化文本）
 * @param T            模式串（规则中的字面文字）
 * @param pos          开始匹配的位置
 * @return 匹配成功返回起始下标；失败返回 -1。
 */
int BF(const char *S, const char *T, int pos) {
  int sLen = (int)strlen(S); // 主串长度
  int tLen = (int)strlen(T); // 模式串长度

  // 起点不能为负
  if (pos < 0)
    pos = 0;

  // 空模式串约定为在 pos 处匹配成功
  if (tLen == 0)
    return pos <= sLen ? pos : -1;

  // 从 pos 开始枚举每个可能的起始位置
  for (int start = pos; start + tLen <= sLen; start++) {

    int k = 0; // 已匹配的字符个数
    while (k < tLen && S[start + k] == T[k])
      k++;

    if (k == tLen) // 模式串全部匹配
      return start;
  }

  return -1; // 未找到
}

/**
 * 按规则 T 从文本 S 中识别出所有实体，并把实体逐行写入输出流 fout。
 *
 * @param S            非结构化文本
 * @param T            规则串，'*' 表示一个汉字的通配符
 * @param fout         （输出参数）结果输出流，函数会写入匹配到的实体
 * @return 匹配到至少一个实体返回 true；否则返回
 * false（由主函数输出「无匹配」）。
 */
bool EntityRecognition(const char *S, const char *T, ofstream &fout) {
  string textStr(S); // 非结构化文本
  string ruleStr(T); // 规则串，'*' 为匹配一个汉字的通配符

  int textLen = (int)textStr.size();
  int ruleLen = (int)ruleStr.size();

  // 规则串为空时不可能识别出实体
  if (ruleLen == 0)
    return false;

  // 规则中是否含有通配符：有通配符时输出通配符捕获的内容，
  // 没有通配符时整段匹配到的文字就是实体
  bool ruleHasWildcard = ruleStr.find('*') != string::npos;

  bool foundEntity = false; // 是否至少识别出一个实体
  int scanPos = 0;          // 本轮尝试匹配的起始字节下标

  while (scanPos < textLen) {

    int textPos = scanPos; // 文本中正在比较的字节下标
    int rulePos = 0;       // 规则中正在比较的字节下标

    vector<string> capturedGroups; // 本次匹配中所有通配符段捕获到的实体
    string currentGroup;           // 当前连续 '*' 捕获到的内容
    bool matched = true;

    while (rulePos < ruleLen) {

      if (ruleStr[rulePos] == '*') {

        // 通配符：消费文本中的一个完整 UTF-8 字符（一个汉字或符号）
        if (textPos >= textLen) {
          matched = false;
          break;
        }

        // 依据首字节判断该 UTF-8 字符占用的字节数（中文一般为 3 字节）
        unsigned char leadByte = (unsigned char)textStr[textPos];
        int charBytes;
        if (leadByte < 0x80)
          charBytes = 1; // ASCII 字符
        else if ((leadByte & 0xE0) == 0xC0)
          charBytes = 2; // 2 字节字符
        else if ((leadByte & 0xF0) == 0xE0)
          charBytes = 3; // 3 字节字符（常见汉字）
        else if ((leadByte & 0xF8) == 0xF0)
          charBytes = 4; // 4 字节字符
        else
          charBytes = 1; // 非法首字节，按 1 字节处理

        // 字符被文本末尾截断，说明本次匹配失败
        if (textPos + charBytes > textLen) {
          matched = false;
          break;
        }

        currentGroup += textStr.substr(textPos, charBytes);
        textPos += charBytes;
        rulePos++;

      } else {

        // 规则中的字面文字必须与文本逐字节相同
        if (textPos >= textLen || textStr[textPos] != ruleStr[rulePos]) {
          matched = false;
          break;
        }

        // 遇到字面文字说明一段连续的通配符已结束，把它保存为一个实体
        if (!currentGroup.empty()) {
          capturedGroups.push_back(currentGroup);
          currentGroup.clear();
        }

        textPos++;
        rulePos++;
      }
    }

    if (matched) {

      // 规则以通配符结尾时，最后一段捕获内容还没有保存
      if (!currentGroup.empty())
        capturedGroups.push_back(currentGroup);

      if (ruleHasWildcard) {
        // 通配符捕获到的内容就是识别出的实体，逐个换行输出
        for (const string &entity : capturedGroups) {
          fout << entity << endl;
          foundEntity = true;
        }
      } else {
        // 规则没有通配符：整段匹配到的文字作为实体输出
        fout << textStr.substr(scanPos, textPos - scanPos) << endl;
        foundEntity = true;
      }

      // 跳过整段匹配结果，避免同一实体被重复识别
      scanPos = textPos;

    } else {

      // 匹配失败：起点右移一个完整字符后继续尝试
      unsigned char leadByte = (unsigned char)textStr[scanPos];
      int charBytes;
      if (leadByte < 0x80)
        charBytes = 1;
      else if ((leadByte & 0xE0) == 0xC0)
        charBytes = 2;
      else if ((leadByte & 0xF0) == 0xE0)
        charBytes = 3;
      else if ((leadByte & 0xF8) == 0xF0)
        charBytes = 4;
      else
        charBytes = 1;

      scanPos += charBytes;
    }
  }

  return foundEntity;
}

int main() {
  char keyword[100];
  char text[10000];

  ifstream fin("input.txt");
  ofstream fout("result.txt");

  if (!fin.is_open() || !fout.is_open()) {
    return 1;
  }

  // 从文本文件读取包含空格的内容
  fin.getline(keyword, 100);
  fin.getline(text, 10000);

  if (!EntityRecognition(text, keyword, fout))
    fout << "无匹配" << endl;

  fin.close();
  fout.close();

  return 0;
}
