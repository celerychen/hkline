#pragma once
// ============================================================
// DSL 函数底座 · 条件/状态类函数
// ------------------------------------------------------------
// 语义依据：23_DSL函数底座规范.md §3.3 (D 类)
// 这些函数 fiv_ts 完全没有（fiv_ts 只有 sma/ema/rolling_std 这类算子
// 和 MACD/KDJ 等成品指标），属于全新实现。
//
// 语义照通达信口径（与 src/formula 的对应实现一致），但用 fiv_ts 风格重写。
// 条件判定统一：非 NaN 且非 0 即成立（Truthy）。
// ============================================================
#include "DslTypes.h"

namespace fivts_dsl {

void CondCross(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondLongCross(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondIf(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondEvery(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondExist(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondFilter(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBarsLast(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBarsLastCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBarsSince(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBarsSinceN(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondValueWhen(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBackset(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondConst(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondBetween(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondUpNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondDownNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void CondNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// ---------------- 引用/时序 ----------------
void RefRef(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void RefRefx(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void RefRefv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// ---------------- 常量/位置 ----------------
void PosCurrBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void PosTotalBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void PosIsLastBar(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void PosDrawNull(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void PosBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

}  // namespace fivts_dsl
