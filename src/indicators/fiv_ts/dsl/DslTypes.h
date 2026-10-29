#pragma once
// ============================================================
// DSL 函数底座 · 公共类型（fiv_ts 内核版）
// ------------------------------------------------------------
// 语义依据：23_DSL函数底座规范.md
//
// 设计要点：
//   1) 列式求值：每个函数一次算完整条序列（out 预分配 n 根）。
//      内部用滑窗状态机维持 O(1)/根，不做"每根重算整列"。
//   2) Arg = 常量 或 序列，统一参数模型。
//   3) NaN = 无效值；窗口统计跳过 NaN（分子分母都只计有效值）。
//   4) 名称查找大小写不敏感（通达信用 _stricmp）。
//   5) 数值一律 float，禁止 double（用户硬规则）。
// ============================================================
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "ohlc.h"     // fivts::Frame（列式行情）

namespace fivts_dsl {

using Series = std::vector<float>;

// ---------------- NaN 工具（与 KLineData.h 的 NaNf/IsValid 语义一致） ----------------
inline float Nan() { return std::nanf(""); }

inline bool IsValid(float v) { return !std::isnan(v); }

// ---------------- 参数（常量 或 序列） ----------------
struct Arg {
    bool          is_const = true;
    float         c = 0.f;
    const Series* s = nullptr;

    static Arg C(float v)         { Arg a; a.is_const = true;  a.c = v; a.s = nullptr; return a; }
    static Arg S(const Series* v) { Arg a; a.is_const = false; a.c = 0.f; a.s = v;     return a; }
};

// ---------------- 上下文 ----------------
struct DslCtx {
    const Frame* frame = nullptr;               // 行情（供 CLOSE/OPEN 等内建变量取用）
    int          n = 0;                         // = frame 行数

    // ---- 扩展数据表（宿主注入）----
    //
    // 有些通达信内建数据**不是本股行情**，必须由宿主提供：
    //   INDEXC/INDEXO/INDEXH/INDEXL/INDEXV  大盘指数的开高低收量
    //   ADVANCE/DECLINE                      上涨/下跌家数
    //   PERIOD                                周期类型（0=日线 5=5分钟 …）
    //   DATETODAY(见函数表)                   由函数处理
    // key 为大写名字，value 为与 bars 等长的序列。
    const std::map<std::string, Series>* extra = nullptr;

    // 取第 i 根的值；常量直接返回，序列越界返回 NaN
    float At(const Arg& a, int i) const {
        if (a.is_const) return a.c;
        if (a.s == nullptr || i < 0 || i >= (int)a.s->size()) return Nan();
        return (*a.s)[(size_t)i];
    }

    // 整条序列取出（常量则铺满）
    Series Materialize(const Arg& a) const {
        Series out;
        if (a.is_const) { out.assign((size_t)(n > 0 ? n : 0), a.c); return out; }
        if (a.s == nullptr) { out.assign((size_t)(n > 0 ? n : 0), Nan()); return out; }
        return *a.s;
    }

    // 从扩展数据表取序列；未提供返回 nullptr
    const Series* FindExtra(const char* key) const {
        if (extra == nullptr) return nullptr;
        auto it = extra->find(key);
        return (it == extra->end()) ? nullptr : &it->second;
    }
};

// ---------------- 函数签名与注册表 ----------------
// out 已预分配 n 根，函数只需填值
using DslFn = void (*)(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

struct DslEntry {
    const char* name;
    DslFn       impl;
    int         min_args;
    int         max_args;   // -1 = 可变
};

// 名称查找（**大小写不敏感**，通达信用 _stricmp）
const DslEntry* Lookup(const char* name);
int             RegistrySize();
const DslEntry* RegistryAt(int i);

// ---------------- 公共工具 ----------------
inline void FillNan(float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = Nan();
}

// 取整数参数：序列取第 0 根；无效或 <=0 时用默认值
inline int IntArg(const DslCtx& ctx, const Arg* a, int idx, int def_val) {
    float v = ctx.At(a[idx], 0);
    if (!IsValid(v)) return def_val;
    int iv = (int)v;
    return iv > 0 ? iv : def_val;
}

// 取浮点参数
inline float FloatArg(const DslCtx& ctx, const Arg* a, int idx, float def_val) {
    float v = ctx.At(a[idx], 0);
    return IsValid(v) ? v : def_val;
}

// 条件判定：非 NaN 且非 0 即成立
inline bool Truthy(float v) { return IsValid(v) && v != 0.f; }

}  // namespace fivts_dsl
