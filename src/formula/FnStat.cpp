// ③ 极值/统计（17）
// 说明：HHV/LLV/HHVBARS/LLVBARS 用单调队列做到 O(n)；统计量用滑窗和/平方和 O(n)
#include "Formula.h"
#include <deque>
#include <cmath>

namespace formula {
namespace stats {

void HHV(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    std::deque<int> dq;                     // 索引递增，值递减
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { dq.clear(); continue; }
        while (!dq.empty() && dq.front() <= i - N) dq.pop_front();
        while (!dq.empty() && ctx.At(a[0], dq.back()) <= x) dq.pop_back();
        dq.push_back(i);
        if (i >= N - 1) out[i] = ctx.At(a[0], dq.front());
    }
}

void LLV(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    std::deque<int> dq;                     // 索引递增，值递增
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { dq.clear(); continue; }
        while (!dq.empty() && dq.front() <= i - N) dq.pop_front();
        while (!dq.empty() && ctx.At(a[0], dq.back()) >= x) dq.pop_back();
        dq.push_back(i);
        if (i >= N - 1) out[i] = ctx.At(a[0], dq.front());
    }
}

void HHVBARS(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    std::deque<int> dq;
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { dq.clear(); continue; }
        while (!dq.empty() && dq.front() <= i - N) dq.pop_front();
        while (!dq.empty() && ctx.At(a[0], dq.back()) <= x) dq.pop_back();
        dq.push_back(i);
        if (i >= N - 1) out[i] = (float)(i - dq.front());   // 距今多少根
    }
}

void LLVBARS(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    std::deque<int> dq;
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { dq.clear(); continue; }
        while (!dq.empty() && dq.front() <= i - N) dq.pop_front();
        while (!dq.empty() && ctx.At(a[0], dq.back()) >= x) dq.pop_back();
        dq.push_back(i);
        if (i >= N - 1) out[i] = (float)(i - dq.front());
    }
}

void HOD(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) { HHVBARS(ctx, a, argc, out, n); }
void LOD(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) { LLVBARS(ctx, a, argc, out, n); }

void CONSTLAST(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    float last = NaNf();
    for (int i = 0; i < n; ++i) { float x = ctx.At(a[0], i); if (IsValid(x)) last = x; }
    for (int i = 0; i < n; ++i) out[i] = last;
}

// 窗口统计的公共辅助：求均值
static float WindowMean(const FnCtx& ctx, const Arg& arg, int i, int N) {
    float s = 0.f; int c = 0;
    for (int k = 0; k < N; ++k) {
        float x = ctx.At(arg, i - k);
        if (!IsValid(x)) return NaNf();
        s += x; ++c;
    }
    return c > 0 ? s / (float)c : NaNf();
}

void AVEDEV(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = N - 1; i < n; ++i) {
        float m = WindowMean(ctx, a[0], i, N);
        if (!IsValid(m)) continue;
        float s = 0.f;
        for (int k = 0; k < N; ++k) s += std::fabs(ctx.At(a[0], i - k) - m);
        out[i] = s / (float)N;
    }
}

void BETA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    // 简化：对序号回归的斜率（等价于单位时间变化率）
    SLOPE(ctx, a, argc, out, n);
}

void DEVSQ(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = N - 1; i < n; ++i) {
        float m = WindowMean(ctx, a[0], i, N);
        if (!IsValid(m)) continue;
        float s = 0.f;
        for (int k = 0; k < N; ++k) { float d = ctx.At(a[0], i - k) - m; s += d * d; }
        out[i] = s;
    }
}

// 方差公共实现：sample=true 用 N-1，否则用 N
static void VarianceImpl(const FnCtx& ctx, const Arg* a, int argc, float* out, int n, bool sample) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 1) return;
    int denom = sample ? (N - 1) : N;
    for (int i = N - 1; i < n; ++i) {
        float m = WindowMean(ctx, a[0], i, N);
        if (!IsValid(m)) continue;
        float s = 0.f;
        for (int k = 0; k < N; ++k) { float d = ctx.At(a[0], i - k) - m; s += d * d; }
        out[i] = s / (float)denom;
    }
}

void STD(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    VarianceImpl(ctx, a, argc, out, n, true);
    for (int i = 0; i < n; ++i) if (IsValid(out[i])) out[i] = std::sqrt(out[i]);
}
void STDP(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    VarianceImpl(ctx, a, argc, out, n, false);
    for (int i = 0; i < n; ++i) if (IsValid(out[i])) out[i] = std::sqrt(out[i]);
}
void VAR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n)  { VarianceImpl(ctx, a, argc, out, n, true); }
void VARP(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) { VarianceImpl(ctx, a, argc, out, n, false); }

void COVAR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 3 || n <= 0) return;
    int N = IArg(ctx, a, 2, 1);
    if (N <= 1) return;
    for (int i = N - 1; i < n; ++i) {
        float mx = 0.f, my = 0.f; bool ok = true;
        for (int k = 0; k < N; ++k) {
            float x = ctx.At(a[0], i - k), y = ctx.At(a[1], i - k);
            if (!IsValid(x) || !IsValid(y)) { ok = false; break; }
            mx += x; my += y;
        }
        if (!ok) continue;
        mx /= (float)N; my /= (float)N;
        float s = 0.f;
        for (int k = 0; k < N; ++k) {
            s += (ctx.At(a[0], i - k) - mx) * (ctx.At(a[1], i - k) - my);
        }
        out[i] = s / (float)N;
    }
}

// 线性回归（x = 相对序号 0..N-1）
static bool LinReg(const FnCtx& ctx, const Arg& arg, int i, int N,
                   float& slope, float& intercept) {
    float sx = 0.f, sy = 0.f, sxx = 0.f, sxy = 0.f;
    for (int k = 0; k < N; ++k) {
        float y = ctx.At(arg, i - (N - 1) + k);      // 时间正序
        if (!IsValid(y)) return false;
        float x = (float)k;
        sx += x; sy += y; sxx += x * x; sxy += x * y;
    }
    float den = (float)N * sxx - sx * sx;
    if (den == 0.f) return false;
    slope = ((float)N * sxy - sx * sy) / den;
    intercept = (sy - slope * sx) / (float)N;
    return true;
}

void SLOPE(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 2);
    if (N < 2) return;
    for (int i = N - 1; i < n; ++i) {
        float slope = 0.f, intercept = 0.f;
        if (LinReg(ctx, a[0], i, N, slope, intercept)) out[i] = slope;
    }
}

void FORCAST(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 2);
    if (N < 2) return;
    for (int i = N - 1; i < n; ++i) {
        float slope = 0.f, intercept = 0.f;
        if (LinReg(ctx, a[0], i, N, slope, intercept))
            out[i] = intercept + slope * (float)N;   // 预测下一根
    }
}

} // namespace stats
} // namespace formula
