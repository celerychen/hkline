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

// ---------------- 参数（常量 / 序列 / 非拥有视图） ----------------
//
// 三种形态：
//   1) 常量       —— Arg::C(v)
//   2) 拥有型序列 —— Arg::S(&vector)，vector 归调用方所有
//   3) **非拥有视图** —— Arg::V(ptr, len)，指向别处的连续内存
//      （求值器用它把「结果 pool 里的一段」直接传给函数，零拷贝）
//
// 形态 3 是为了避免「为了传参而拷贝整列」—— 求值结果全部存放在
// 一个连续 pool 里，某变量就是 pool 的一段，用裸指针 + 长度表达即可。
struct Arg {
    // 默认是**无效**实参（求值失败时返回它）。
    // 不能默认 is_const = true —— 那会让"失败的 Arg"被当成合法常量 0，
    // 把错误静默吞掉。
    bool          is_const = false;
    float         c = 0.f;
    const Series* s = nullptr;    // 形态 2
    const float*  p = nullptr;    // 形态 3（非拥有视图）
    int           len = 0;        // 形态 3 的长度
    // 形态 4：字符串字面量（CODELIKE/NAMELIKE 的模式串）。
    // 指向 Formula AST 里的 std::string，生命周期覆盖整个求值。
    // 只在字符串类函数里读取；数值函数经 At/Materialize 读到的是 NaN，不参与运算。
    const std::string* text = nullptr;

    static Arg C(float v) {
        Arg a; a.is_const = true;  a.c = v; a.s = nullptr; a.p = nullptr; a.len = 0; return a;
    }
    static Arg S(const Series* v) {
        Arg a; a.is_const = false; a.c = 0.f; a.s = v; a.p = nullptr;
        a.len = v ? (int)v->size() : 0; return a;
    }
    // 非拥有视图：指向外部连续内存（长度由调用方保证）
    static Arg V(const float* ptr, int length) {
        Arg a; a.is_const = false; a.c = 0.f; a.s = nullptr; a.p = ptr; a.len = length; return a;
    }
    // 字符串字面量：非拥有，指向 AST 节点的 text 字段
    static Arg T(const std::string* str) {
        Arg a; a.text = str; return a;
    }
};

// ---------------- 序列连续内存视图（热路径用） ----------------
//
// 目的：把 Arg 解析成「可直接按下标取数的原始数组」，
// 避免在热循环里反复走 DslCtx::At 的多重分支判断
// （is_const / p / s 三路判断 + 越界检查）。
//
// 背景：行情数据本来就在 Frame 的 vector 里（CLOSE → &frame_.close，
//     零拷贝），函数底座应该**直接取数据**，而不是每次访问都过一遍
//     抽象层。实测把 ctx.At 换成裸指针后，增量实现比 O(N·W) 重算快
//     5~25 倍（窗口越大优势越明显）。
//
// 语义与 DslCtx::At 完全一致：
//   · 常量序列 → 恒返回该常量（不受下标越界影响）
//   · 序列/视图 → 越界返回 NaN
struct SeqView {
    const float* data = nullptr;   // 非空 → 直接 data[i]
    int    len = 0;                // data 有效长度
    float  constant = 0.f;         // is_const 时的常量值
    bool   is_const = false;

    void Bind(const Arg& a) {
        data = nullptr; len = 0; is_const = false; constant = 0.f;
        if (a.is_const) { is_const = true; constant = a.c; return; }
        if (a.p != nullptr) { data = a.p; len = a.len; return; }
        if (a.s != nullptr) { data = a.s->data(); len = (int)a.s->size(); return; }
    }
    // 是否有连续内存可直取（非常量且有数组）
    bool HasArray() const { return data != nullptr; }
    // 覆盖前 n 项？（越界处 At 返回 NaN）
    bool Covers(int n) const { return data != nullptr && len >= n; }

    inline float At(int i) const {
        if (is_const) return constant;
        if (i < 0 || i >= len) return Nan();
        return data[i];
    }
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

    // ---- 当前标的信息（宿主注入）----
    // CODELIKE('3') / NAMELIKE('ST') 用它们判断代码/名称是否匹配模式串。
    // symbol 形如 "sh600000" / "sz000001"，name 是中文证券简称（UTF-8）。
    // 指针可为空：未注入时匹配函数返回 0。
    const std::string* symbol = nullptr;
    const std::string* name   = nullptr;

    // 取第 i 根的值；常量直接返回，序列越界返回 NaN
    float At(const Arg& a, int i) const {
        if (a.is_const) return a.c;
        if (a.p != nullptr) {                       // 非拥有视图
            if (i < 0 || i >= a.len) return Nan();
            return a.p[i];
        }
        if (a.s == nullptr || i < 0 || i >= (int)a.s->size()) return Nan();
        return (*a.s)[(size_t)i];
    }

    // 整条序列取出（常量则铺满；非拥有视图需要拷贝 —— 调用方应避免）
    Series Materialize(const Arg& a) const {
        Series out;
        if (a.is_const) { out.assign((size_t)(n > 0 ? n : 0), a.c); return out; }
        if (a.p != nullptr) { out.assign(a.p, a.p + (a.len > 0 ? a.len : 0)); return out; }
        if (a.s == nullptr) { out.assign((size_t)(n > 0 ? n : 0), Nan()); return out; }
        return *a.s;
    }

    // 从扩展数据表取序列；未提供返回 nullptr
    const Series* FindExtra(const char* key) const {
        if (extra == nullptr) return nullptr;
        auto it = extra->find(key);
        return (it == extra->end()) ? nullptr : &it->second;
    }

    // ---- 就地输出缓冲（可选）----
    //
    // 指向本次调用的输出 vector（求值器从缓冲池借来的那块）。
    // 快路径用它调用 fiv_ts 的 `*_into` 变体，把结果**直接写进**目标 vector，
    // 省掉「内核返回临时 vector → 再拷贝进 out」的一次分配 + 一次拷贝
    // （n=2000 时是 8KB + 8KB 的纯浪费，每次函数调用都付）。
    //
    // 为 nullptr 时表示调用方只给了裸指针，实现走普通路径。
    // **约束**：指向的 vector 长度必须已等于 n（这样 *_into 里的 resize 是 no-op，
    // 不会重分配，函数收到的裸指针 out 不会失效）。
    Series* out_series = nullptr;

    // ---- 通用 scratch（跨调用复用的临时缓冲）----
    //
    // 供那些需要额外工作数组的算法使用（如 rolling_extreme_into 的 pre 数组）。
    // 放在 ctx 里 → 跨函数调用、跨求值复用 → 稳态零分配。
    Series* scratch = nullptr;

    // ---- 滑窗环形缓冲（跨调用复用）----
    //
    // 部分函数（STD / DEVSQ / AVEDEV 的兜底路径）需要"最近 window 个原始值"
    // 的环形缓冲 + 有效性标记。原先每次调用都 new 两个 vector（8KB 级），
    // 现在放在 ctx 里复用 → 反复调用不再分配。
    std::vector<float>* window_buf = nullptr;   // 原始值
    std::vector<char>*  window_ok  = nullptr;   // 对应位置是否有效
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

// 实参是否有效（求值失败时返回的 Arg 是"空"的：三种形态都没有内容）
inline bool IsValidArg(const Arg& a) {
    return a.is_const || a.p != nullptr || a.s != nullptr || a.text != nullptr;
}

// ---------------- 快路径辅助（复用 fiv_ts 内核） ----------------
//
// DSL 求值是**列式**的：每个函数一次算完整条序列（out 已预分配 n 根）。
// 因此当输入是「长度恰为 n 的完整序列」且「整列无 NaN」时，可以直接调用
// fiv_ts 的批量算子（sma / ema / rolling_std / fiv_ts_max_strict ...）：
//   1) 数值与指标面板**逐位一致**（同一份内核，不会出现两套实现各自漂移）
//   2) 性能快 5~8 倍（实测 2000 根：MA 7.72us → 1.11us，STD 32.6us → 4.29us）
//
// **不能无条件走这条路**：fiv_ts 的算子遇 NaN 会污染后续整条序列，
// 而 DSL 很容易拿到含 NaN 的中间结果（如 REF(C,1) 在第 0 根必然是 NaN）。
// 所以含 NaN 时退回 dsl 自己的窗口状态机（NaN 隔离，窗口滑过后可恢复）。
inline const Series* FastSeries(const Arg& a, int n) {
    if (a.is_const || a.s == nullptr) return nullptr;
    if ((int)a.s->size() != n) return nullptr;
    for (size_t i = 0; i < a.s->size(); ++i)
        if (std::isnan((*a.s)[i])) return nullptr;
    return a.s;
}

}  // namespace fivts_dsl
