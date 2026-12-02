#pragma once
// ============================================================
// DSL 词法分析器
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md；记号集来自 TCalc64.dll 静态记号字符串池
//       （文件偏移 0xF3ECC 起）+ 996 条真实通达信公式文法统计。
//
// 覆盖的记号（全部有语料或反编译实证）：
//   运算符   + - * / % ^ = == != <> < <= > >= && || !
//   分隔符   := : , ; ( ) [ ] { }
//   周期后缀 #WEEK / #1（拆成 kPeriodMark + kIdentifier）
//   数字     整数 / 小数（无语料支持科学计数法，故不支持）
//   字符串   'xxx'（单引号，反斜杠转义）
//   标识符   字母或下划线开头，后续字母/数字/下划线
//
// 关键字（AND/OR/NOT）在词法阶段**不单独分类**，统一作为 kIdentifier，
// 由语法阶段按上下文判定（AND/OR 既可是逻辑运算，也可作为变量名）。
// 这是通达信的实际做法（记号池里 AND/OR 与普通名字混排）。
// ============================================================
#include <string>
#include <vector>

#include "Token.h"

namespace dsl {

// 词法错误
struct LexError {
    bool        ok = true;
    std::string message;
    int         pos = 0;
    int         line = 1;
};

// 扫描整个源串，产出记号序列（末尾追加 kEnd）。
// 失败时返回 false，err 里给出原因与位置。
bool Tokenize(const std::string& src, std::vector<Token>& out, LexError& err);

// 便捷版：忽略错误，失败时返回已扫出的部分（外层自行检查末尾是否为 kEnd）
std::vector<Token> TokenizeOrEmpty(const std::string& src);

}  // namespace dsl
