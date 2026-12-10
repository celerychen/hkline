#pragma once
// ============================================================
// DSL 函数底座 · 窗口算子（滑窗状态机，O(1)/根）
// ------------------------------------------------------------
// 语义依据：23_DSL函数底座规范.md §3.2 / §4.2 / §4.3
//
// 与 fiv_ts::common.hpp 的关系：
//   common.hpp 的 sma/ema/rolling_std 是"整列批处理"（输入完整序列，
//   一次算完），函数内部维护不了跨调用的状态。DSL 求值需要"逐根推进"，
//   所以这里用状态机重写，但**算法与数值口径完全对齐** common.hpp：
//     · MA  预热为扩展均值（s/cnt），与 common.hpp::sma 一致
//     · EMA 第 0 根 = X[0]，与 common.hpp::ema 一致
//     · STD 用 ddof=1（样本口径），与 fiv_ts_boll.cpp 的 rolling_std(p,1) 一致
//   差别仅在于：DSL 版**跳过窗口内的 NaN**（分子分母都只计有效值），
//   避免一个 NaN 污染后续整条序列（规范 §2.4）。
//
// 窗口不足时（i < N-1）：
//   MA  → 扩展均值（已有几根除以几）
//   其余 → NaN
// ============================================================
#include "DslTypes.h"

namespace fivts_dsl {

// ------------------------------------------------------------
// 滑窗累加器：进一个出一个，跳过 NaN
// ------------------------------------------------------------
class WindowSum {
public:
    // Reset(window)：用内部缓冲（每次调用会分配，见 WindowSum 的说明）
    void  Reset(int window);
    // Reset(window, buf, ok)：用**外部缓冲**（调用方复用 → 跨调用零分配）
    void  Reset(int window, std::vector<float>* buf, std::vector<char>* ok);
    void  Push(float x);
    float Sum() const { return sum_; }
    int   Count() const { return count_; }
    float Mean() const { return count_ > 0 ? sum_ / (float)count_ : Nan(); }
    bool  Full() const { return seen_ >= window_; }   // 已推入满窗口个原始值
    // 窗口内是否出现过无效值（NaN）——用于"含 NaN 则输出 NaN"策略
    bool  HasInvalid() const { return invalid_ > 0; }

private:
    int    window_ = 0;
    int    count_ = 0;         // 窗口内有效值个数
    int    seen_ = 0;          // 已推入的原始个数（含 NaN）
    int    invalid_ = 0;       // 窗口内无效值个数
    float  sum_ = 0.f;
    std::vector<float> buf_;   // 环形缓冲：存最近 window_ 个原始值（内部模式）
    std::vector<char>  ok_;    // 对应位置是否有效（内部模式）
    std::vector<float>* buf_ptr_ = nullptr;   // 外部缓冲（借用模式，非空时优先）
    std::vector<char>*  ok_ptr_  = nullptr;
    int    head_ = 0;
};

// ------------------------------------------------------------
// 滑窗平方和累加器（用于 STD / DEVSQ）
// ------------------------------------------------------------
class WindowSumSq {
public:
    void  Reset(int window);
    void  Push(float x);
    float Sum() const { return sum_; }
    float SumSq() const { return sum_sq_; }
    int   Count() const { return count_; }
    bool  Full() const { return seen_ >= window_; }
    // 窗口内是否出现过无效值（NaN）
    bool  HasInvalid() const { return invalid_ > 0; }

private:
    int    window_ = 0;
    int    count_ = 0;
    int    seen_ = 0;
    int    invalid_ = 0;
    float  sum_ = 0.f;
    float  sum_sq_ = 0.f;
    std::vector<float> buf_;
    std::vector<char>  ok_;
    int    head_ = 0;
};

// ------------------------------------------------------------
// 单调队列滑窗极值（HHV / LLV），总复杂度 O(N)
// 队列元素存绝对下标，值单调（求最大则递减）
// ------------------------------------------------------------
class WindowExtreme {
public:
    void  Reset(int window, bool want_max);
    // 推入第 i 根的值（i 为绝对下标）；返回当前窗口极值
    // 窗口未满（有 NaN 或不足 window_ 根有效值）返回 NaN
    float Push(float x, int i);
    // 队首绝对下标；空队列返回 -1
    int   FrontIndex() const { return count_ > 0 ? idx_[(size_t)head_] : -1; }

private:
    int    window_ = 0;
    bool   want_max_ = true;
    int    count_ = 0;              // 队列内元素个数
    int    head_ = 0;               // 环形队列头
    int    cap_ = 0;
    std::vector<int>   idx_;        // 队列内绝对下标
    std::vector<float> val_;        // 队列内值
};

// ------------------------------------------------------------
// 窗口算子实现（列式输出）
// ------------------------------------------------------------
void OpsMa(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsEma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsSma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // SMA(X,N,M)
void OpsSum(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsHhv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsLlv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsStd(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsDevsq(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void OpsAvedev(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// ---- 补充：formula 有而 dsl 原先缺的纯计算函数（语义与 formula 对齐）----
void OpsDma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // DMA(X,A)
void OpsMema(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);  // MEMA(X,N)
void OpsRoc(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // ROC(X,N)
void OpsCci(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // CCI(X,N)
void OpsStickline(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);  // STICKLINE(COND,P1,P2,WIDTH,EMPTY)
void OpsDrawIcon(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // DRAWICON(COND,PRICE[,TYPE])
void OpsPsy(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // PSY(X,N)
void OpsBarsNext(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);  // BARSNEXT(C)
void OpsExpMema(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);   // EXPMEMA(X,N)
void OpsLast(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);      // LAST(X,A,B)
void OpsRefxv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);     // REFXV(X,A)

}  // namespace fivts_dsl
