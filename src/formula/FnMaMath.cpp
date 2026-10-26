// ① 均线/平滑（8） + ⑤ 数学（19）
#include "Formula.h"
#include <cmath>

namespace formula {
namespace ma {

void MA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    float sum = 0.f;
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { sum = 0.f; cnt = 0; continue; }   // 遇无效值重置窗口
        sum += x; ++cnt;
        if (cnt > N) { sum -= ctx.At(a[0], i - N); --cnt; }
        if (cnt == N) out[i] = sum / (float)N;
    }
}

void EMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    float k = 2.f / (float)(N + 1);
    float prev = NaNf();
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { prev = NaNf(); continue; }
        prev = IsValid(prev) ? x * k + prev * (1.f - k) : x;
        out[i] = prev;
    }
}

void SMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 3 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    float M = FArg(ctx, a, 2, 1.f);
    if (N <= 0 || M <= 0.f) return;
    float alpha = M / (float)N;              // SMA = (M*X + (N-M)*prev)/N
    float prev = NaNf();
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { prev = NaNf(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

void DMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    float prev = NaNf();
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        float w = ctx.At(a[1], i);           // 权重可以是序列
        if (!IsValid(x) || !IsValid(w)) { prev = NaNf(); continue; }
        prev = IsValid(prev) ? w * x + (1.f - w) * prev : x;
        out[i] = prev;
    }
}

void WMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    float denom = (float)N * (float)(N + 1) * 0.5f;
    for (int i = N - 1; i < n; ++i) {
        float sum = 0.f;
        bool ok = true;
        for (int k = 0; k < N; ++k) {
            float x = ctx.At(a[0], i - k);
            if (!IsValid(x)) { ok = false; break; }
            sum += x * (float)(N - k);       // 越近权重越大
        }
        if (ok) out[i] = sum / denom;
    }
}

void EXPMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    EMA(ctx, a, argc, out, n);               // EXPMA 与 EMA 同
}

void MEMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    // MEMA(X,N) = (X + (N-1)*prev)/N  ==  SMA(X,N,1)
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    float alpha = 1.f / (float)N;
    float prev = NaNf();
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { prev = NaNf(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

void TMA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    // TMA(X,A,N) = (A*X + (N-A)*prev)/N  ==  SMA(X,N,A)
    FillNaN(out, n);
    if (argc < 3 || n <= 0) return;
    int N = IArg(ctx, a, 2, 1);
    float A = FArg(ctx, a, 1, 1.f);
    if (N <= 0 || A <= 0.f) return;
    float alpha = A / (float)N;
    float prev = NaNf();
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { prev = NaNf(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

} // namespace ma

namespace math {

void ABS(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::fabs(x) : NaNf(); }
}
void ACOS(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        out[i] = (IsValid(x) && x >= -1.f && x <= 1.f) ? std::acos(x) : NaNf();
    }
}
void ASIN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        out[i] = (IsValid(x) && x >= -1.f && x <= 1.f) ? std::asin(x) : NaNf();
    }
}
void ATAN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::atan(x) : NaNf(); }
}
void COS(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::cos(x) : NaNf(); }
}
void SIN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::sin(x) : NaNf(); }
}
void TAN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::tan(x) : NaNf(); }
}
void EXP(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::exp(x) : NaNf(); }
}
void LOG(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        out[i] = (IsValid(x) && x > 0.f) ? std::log(x) : NaNf();
    }
}
void SQRT(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        out[i] = (IsValid(x) && x >= 0.f) ? std::sqrt(x) : NaNf();
    }
}
void POW(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        float y = ctx.At(a[1], i);
        out[i] = (IsValid(x) && IsValid(y)) ? std::pow(x, y) : NaNf();
    }
}
void MOD(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        float y = ctx.At(a[1], i);
        out[i] = (IsValid(x) && IsValid(y) && y != 0.f) ? std::fmod(x, y) : NaNf();
    }
}
void INTPART(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::trunc(x) : NaNf(); }
}
void CEILING(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::ceil(x) : NaNf(); }
}
void FLOOR(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::floor(x) : NaNf(); }
}
void SIGN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        out[i] = IsValid(x) ? (x > 0.f ? 1.f : (x < 0.f ? -1.f : 0.f)) : NaNf();
    }
}
void ROUND(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? std::round(x) : NaNf(); }
}
void REVERSE(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); out[i] = IsValid(x) ? -x : NaNf(); }
}
void SGN(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    SIGN(ctx, a, argc, out, n);
}

} // namespace math
} // namespace formula
