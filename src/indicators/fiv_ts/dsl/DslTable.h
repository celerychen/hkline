#pragma once
// ============================================================
// DSL 函数底座 · 名称注册表
// ------------------------------------------------------------
// 语义依据：23_DSL函数底座规范.md §2.5 / §3.1
//
// **名称查找大小写不敏感**（通达信用 _stricmp，已从 TCalc64.dll
// FUN_18009e090 反编译确认）。所以 ma(close,5) / MA(CLOSE,5) / Ma(...) 都能查到。
//
// 注册表是**静态表**（编译期固定），查找用二分（表按名字排序）。
// ============================================================
#include "DslTypes.h"

namespace fivts_dsl {

// 按名字查（大小写不敏感）；未找到返回 nullptr
const DslEntry* Lookup(const char* name);

int             RegistrySize();
const DslEntry* RegistryAt(int i);

}  // namespace fivts_dsl
