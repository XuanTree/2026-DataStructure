#include <bits/stdc++.h>
#define MAXSIZE 10000
using namespace std;

/*================ 数据结构定义 ================*/

typedef struct {
  string relation; // 关系名称
  string rule[10]; // 规则数组
} Relation;

/*================ 学生函数声明 ================*/

// 字符串匹配函数
int BF(string t, string s);
// 查找实体所有匹配位置
void findAllMatches(string t, string s, int positions[], int &count);
// 关系抽取函数
bool RelationExtraction(char *text, char *entity1, char *entity2, Relation *r,
                        ofstream &fout);

/**
 *
 * typedef struct {
 *     string relation;    // 关系名称
 *     string rule[10];    // 规则数组
 * } Relation;
 */

/**
 * 用 BF（朴素模式匹配）在主串 t 中查找模式串 s。
 *
 * @param t            主串
 * @param s            模式串
 * @return 找到返回起始下标；未找到返回 -1。
 */
int BF(string t, string s) {
  int textLen = (int)t.size(); // 主串长度
  int patLen = (int)s.size();  // 模式串长度

  // 空模式串约定为在下标 0 处匹配
  if (patLen == 0)
    return 0;

  // 枚举主串中每个可能的起始位置，最右侧起始位置为 textLen - patLen
  for (int start = 0; start + patLen <= textLen; start++) {

    int k = 0; // 已匹配的字符个数
    while (k < patLen && t[start + k] == s[k])
      k++;

    if (k == patLen) // 模式串全部匹配成功
      return start;
  }

  return -1; // 未找到
}

/**
 * 找出模式串 s 在主串 t 中出现的全部位置。
 *
 * @param t            主串
 * @param s            模式串
 * @param positions    （输出参数）存放所有匹配下标的数组
 * @param count        （输出参数）匹配个数，函数会写入
 */
void findAllMatches(string t, string s, int positions[], int &count) {
  count = 0; // 输出参数先清零

  int textLen = (int)t.size();
  int patLen = (int)s.size();

  // 空模式串没有实际意义，直接返回 0 个匹配
  if (patLen == 0)
    return;

  // 逐个起始位置尝试匹配；每次只右移一位，因此允许匹配区间重叠
  for (int start = 0; start + patLen <= textLen; start++) {

    int k = 0;
    while (k < patLen && t[start + k] == s[k])
      k++;

    if (k == patLen)
      positions[count++] = start; // 记录这次匹配的起始下标
  }
}

/**
 * 判断两个实体之间是否存在规则表中定义的关系，并把三元组写入输出流 fout。
 *
 * 规则表共 relationCount 组，合法下标为 r[0] ~ r[relationCount-1]。
 * 同一对实体在文本中多次出现且都能匹配规则时，按出现顺序输出所有匹配的三元组。
 *
 * @param text          非结构化文本
 * @param entity1       实体 1
 * @param entity2       实体 2
 * @param r             关系规则表（平台已初始化）
 * @param relationCount 规则组数
 * @param fout          （输出参数）结果输出流，函数会写入三元组
 * @return 存在关系返回 true；否则返回 false。
 */
bool RelationExtraction(char *text, char *entity1, char *entity2, Relation *r,
                        int relationCount, ofstream &fout) {
  string textStr(text);         // 非结构化文本
  string firstEntity(entity1);  // 实体 1，对应规则中的占位符 A
  string secondEntity(entity2); // 实体 2，对应规则中的占位符 B

  // concreteRule[i][j] 保存把 r[i].rule[j] 中的 A、B 换成实际实体后的模式串
  // r[i].rule[j] 为空串表示该关系的规则已经结束（InitRelation 的约定）
  string concreteRule[10][10];

  for (int i = 0; i < relationCount; i++) {
    for (int j = 0; j < 10 && !r[i].rule[j].empty(); j++) {

      for (char c : r[i].rule[j]) {
        if (c == 'A')
          concreteRule[i][j] += firstEntity; // 占位符 A -> 实体 1
        else if (c == 'B')
          concreteRule[i][j] += secondEntity; // 占位符 B -> 实体 2
        else
          concreteRule[i][j] += c; // 规则中的字面文字原样保留
      }
    }
  }

  bool hasRelation = false;

  // 从文本左端向右逐位扫描：同一位置可被多条规则匹配，
  // 这样输出的顺序天然就是三元组在文本中的出现顺序
  for (int start = 0; start < (int)textStr.size(); start++) {

    for (int i = 0; i < relationCount; i++) {
      for (int j = 0; j < 10 && !r[i].rule[j].empty(); j++) {

        const string &pattern = concreteRule[i][j];

        // 判断 textStr 从 start 开始是否与 pattern 完全一致
        int k = 0;
        while (k < (int)pattern.size() && start + k < (int)textStr.size() &&
               textStr[start + k] == pattern[k])
          k++;

        if (k == (int)pattern.size()) {
          // 匹配到一次关系：按「实体1 关系 实体2」的格式输出三元组
          fout << firstEntity << "-" << r[i].relation << "-" << secondEntity
               << endl;
          hasRelation = true;
        }
      }
    }
  }

  return hasRelation;
}

/*================ 关系初始化函数 ================*/

int InitRelation(Relation *r) {
  // 关系初始化函数

  // 初始化第一个关系
  r[0].relation = "属于行业大类";
  r[0].rule[0] = "A行业类别为B";
  r[0].rule[1] = "A属于B";
  r[0].rule[2] = "";

  // 初始化第二个关系
  r[1].relation = "所属机构";
  r[1].rule[0] = "A所属机构为B";
  r[1].rule[1] = "A的公司是B";
  r[1].rule[2] = "A隶属B";
  r[1].rule[3] = "";

  // 初始化第三个关系
  r[2].relation = "具有注册地址";
  r[2].rule[0] = "A位于B";
  r[2].rule[1] = "A坐落于B";
  r[2].rule[2] = "A总部在B";
  r[2].rule[3] = "";

  // 初始化第四个关系
  r[3].relation = "主营业务为";
  r[3].rule[0] = "A包括B";
  r[3].rule[1] = "A专注于B";
  r[3].rule[2] = "A主营业务为B";
  r[3].rule[3] = "";

  // 标记结束
  r[4].relation = "";

  return 4;
}

/*================ 主函数 ================*/

int main() {
  char entity1[100];
  char entity2[100];
  char text[MAXSIZE];

  Relation r[10];
  int relationCount = InitRelation(r);

  // 打开输入输出文件
  ifstream fin("input.txt");
  ofstream fout("result.txt");

  if (!fin.is_open() || !fout.is_open()) {
    return 1;
  }

  // 从文本文件读取两个实体和待识别文本
  fin.getline(entity1, 100);
  fin.getline(entity2, 100);
  fin.getline(text, MAXSIZE);

  // 调用关系抽取函数
  if (!RelationExtraction(text, entity1, entity2, r, relationCount, fout))
    fout << "实体之间不存在关系" << endl;

  fin.close();
  fout.close();

  return 0;
}
