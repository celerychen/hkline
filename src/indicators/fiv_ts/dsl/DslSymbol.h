#pragma once
// ============================================================
// DSL 函数底座 · 证券属性函数
// ------------------------------------------------------------
// CODELIKE / NAMELIKE / ZTPRICE：依赖「当前标的」的代码、名称做匹配的
// 通达信函数。与普通行情函数的区别：它们读取 DslCtx 里宿主注入的
// symbol / name，而不是 K 线序列。
// ============================================================
#include "DslTypes.h"

namespace fivts_dsl {

// CODELIKE('3')：证券代码（去掉 sh/sz 前缀）是否以模式串开头。
// 结果整列同值（代码不随 K 线变化）；无 symbol 时返回 0。
void CodeLike(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// NAMELIKE('ST')：证券名称是否包含模式串（子串匹配，UTF-8 字节）。
// 结果整列同值；无 name 时返回 0。
void NameLike(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// ZTPRICE(X, N)：涨停价 = round(X * (1 + N), 2)，X 为基期价序列，
// N 为涨跌幅（0.10/0.20/0.05，可为常量或序列）。四舍五入到分。
void ZtPrice(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

}  // namespace fivts_dsl
