#pragma once
// ============================================================
// DSL 语法分析器（递归下降 → AST）
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md
//
// 文法（依据通达信记号类型表 §8.9 与官方语法）：
//
//   formula    := statement* EOF
//   statement  := IDENT ':=' expr ';' [attrs]        -- 中间变量，不输出
//               | IDENT ':'  expr ';' [attrs]        -- 输出线，画到界面
//   attrs      := (',' attr)*                        -- 仅输出线有效（:= 也容忍）
//   attr       := IDENT [ '(' expr ')' ]
//
//   expr       := or_expr
//   or_expr    := and_expr ( ('OR' | '||') and_expr )*      -- AND 优先于 OR
//   and_expr   := not_expr ( ('AND' | '&&') not_expr )*
//   not_expr   := ('NOT' | '!') not_expr | cmp_expr
//   cmp_expr   := add_expr ( ('=' | '==' | '!=' | '<>' | '<' | '<=' | '>' | '>=') add_expr )*
//   add_expr   := mul_expr ( ('+' | '-') mul_expr )*
//   mul_expr   := unary ( ('*' | '/' | '%') unary )*
//   unary      := ('-' | '+') unary | primary
//   primary    := NUMBER | STRING
//               | IDENT '(' [ expr (',' expr)* ] ')'     -- 函数调用
//               | IDENT '.' IDENT                        -- 成员访问 KDJ.K
//               | IDENT '#' IDENT                        -- 周期后缀 CLOSE#WEEK
//               | IDENT                                   -- 变量
//               | '(' expr ')'
//
// **链式比较不支持**（通达信语法错误）：`A>B>C` 会被解析成 `(A>B)>C`，
// 与通达信行为一致（官方明确要求写成 `A>B AND B>C`）。
//
// **优先级依据**：通达信记号类型号（= 优先级序）。本实现按层级写成递归函数，
// 与类型号表一致：括号 > NOT > * / % > + - > 比较 > AND > OR。
// ============================================================
#include <string>
#include <vector>

#include "Ast.h"
#include "Token.h"

namespace dsl {

// 解析记号序列为 AST
// 失败返回 false，err 里给出原因与位置
bool Parse(const std::vector<Token>& tokens, Formula& out, ParseError& err);

// 便捷版：直接词法 + 语法
bool ParseSource(const std::string& src, Formula& out, ParseError& err);

}  // namespace dsl
