#pragma once
// ============================================================
// DSL 函数底座 · 纯数学 / 逻辑函数
// ------------------------------------------------------------
// 语义依据：23_DSL函数底座规范.md §3.1 (A / F 类)
// 全部逐点计算，O(N) 单遍，无分支预测压力。
// ============================================================
#include "DslTypes.h"

namespace fivts_dsl {

// A 类 · 纯数学（X, Y 为序列或常量）
void MathAbs(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathSqrt(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathMax(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathMin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathSin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathCos(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathTan(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathAsin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathAcos(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathAtan(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathLog(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathExp(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathPow(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathIntPart(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathRound(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathCeiling(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathFloor(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathSign(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void MathMod(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

// F 类 · 逻辑
void LogicAnd(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void LogicOr(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);
void LogicNot(const DslCtx& ctx, const Arg* args, int argc, float* out, int n);

}  // namespace fivts_dsl
