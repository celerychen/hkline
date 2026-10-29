#include "DslMath.h"

#include <cmath>

namespace fivts_dsl {

namespace {

// 单参数数学函数的通用骨架：valid 时算 fn(x)，否则 NaN
template <typename F>
inline void ApplyUnary(const DslCtx& ctx, const Arg* args, int argc, float* out, int n, F fn) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) continue;
        out[i] = fn(x);
    }
}

}  // namespace

// ============================================================
// A 类 · 纯数学
// ============================================================

void MathAbs(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::fabs(x); });
}

void MathSqrt(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return x > 0.f ? std::sqrt(x) : Nan(); });
}

void MathSin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::sin(x); });
}

void MathCos(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::cos(x); });
}

void MathTan(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::tan(x); });
}

void MathAsin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return (x >= -1.f && x <= 1.f) ? std::asin(x) : Nan(); });
}

void MathAcos(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return (x >= -1.f && x <= 1.f) ? std::acos(x) : Nan(); });
}

void MathAtan(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::atan(x); });
}

void MathLog(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return x > 0.f ? std::log(x) : Nan(); });
}

void MathExp(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::exp(x); });
}

void MathIntPart(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::trunc(x); });
}

void MathCeiling(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::ceil(x); });
}

void MathFloor(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n, [](float x) { return std::floor(x); });
}

void MathRound(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    // 通达信 ROUND 取最近整数（四舍五入）
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return x >= 0.f ? std::floor(x + 0.5f) : std::ceil(x - 0.5f); });
}

void MathSign(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    ApplyUnary(ctx, args, argc, out, n,
               [](float x) { return x > 0.f ? 1.f : (x < 0.f ? -1.f : 0.f); });
}

// MAX(X,Y) / MIN(X,Y)：逐点取大/取小；一侧 NaN 时取另一侧
void MathMax(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float y = ctx.At(args[1], i);
        if (!IsValid(x))      out[i] = y;
        else if (!IsValid(y)) out[i] = x;
        else                  out[i] = x > y ? x : y;
    }
}

void MathMin(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float y = ctx.At(args[1], i);
        if (!IsValid(x))      out[i] = y;
        else if (!IsValid(y)) out[i] = x;
        else                  out[i] = x < y ? x : y;
    }
}

// POW(X,Y)：X^Y
void MathPow(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float y = ctx.At(args[1], i);
        if (!IsValid(x) || !IsValid(y)) continue;
        out[i] = std::pow(x, y);
    }
}

// MOD(X,Y)：X 除 Y 的余数（保留 Y 的符号，与通达信一致）
void MathMod(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float y = ctx.At(args[1], i);
        if (!IsValid(x) || !IsValid(y) || y == 0.f) continue;
        out[i] = std::fmod(x, y);
    }
}

// ============================================================
// F 类 · 逻辑
// ============================================================

void LogicAnd(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        out[i] = (Truthy(ctx.At(args[0], i)) && Truthy(ctx.At(args[1], i))) ? 1.f : 0.f;
    }
}

void LogicOr(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        out[i] = (Truthy(ctx.At(args[0], i)) || Truthy(ctx.At(args[1], i))) ? 1.f : 0.f;
    }
}

void LogicNot(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float c = ctx.At(args[0], i);
        out[i] = IsValid(c) ? (c == 0.f ? 1.f : 0.f) : Nan();
    }
}

}  // namespace fivts_dsl
