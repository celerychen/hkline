// ④ 逻辑/条件（20）
// 约定：条件序列非 0 为真；NaN 视为"未知"（多数返回 NaN 或 0，个别函数按注释）
#include "Formula.h"

namespace formula {
namespace logic {

static inline bool Truthy(float v) { return IsValid(v) && v != 0.f; }

void AND_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i)
        out[i] = (Truthy(ctx.At(a[0], i)) && Truthy(ctx.At(a[1], i))) ? 1.f : 0.f;
}

void OR_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i)
        out[i] = (Truthy(ctx.At(a[0], i)) || Truthy(ctx.At(a[1], i))) ? 1.f : 0.f;
}

void NOT_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        out[i] = IsValid(c) ? (c == 0.f ? 1.f : 0.f) : NaNf();
    }
}

void IF_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        out[i] = IsValid(c) ? (c != 0.f ? ctx.At(a[1], i) : ctx.At(a[2], i)) : NaNf();
    }
}

void IFC(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    IF_(ctx, a, argc, out, n);
}

void CROSS(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    FillNaN(out, n);
    for (int i = 1; i < n; ++i) {
        float p0 = ctx.At(a[0], i - 1), p1 = ctx.At(a[0], i);
        float q0 = ctx.At(a[1], i - 1), q1 = ctx.At(a[1], i);
        if (!IsValid(p0) || !IsValid(p1) || !IsValid(q0) || !IsValid(q1)) { out[i] = 0.f; continue; }
        out[i] = (p0 <= q0 && p1 > q1) ? 1.f : 0.f;     // A 上穿 B
    }
    if (n > 0) out[0] = 0.f;
}

void LONGCROSS(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 3 || n <= 0) return;
    int N = IArg(ctx, a, 2, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = N; i < n; ++i) {
        bool allBelow = true;
        for (int k = 1; k <= N; ++k) {
            float p = ctx.At(a[0], i - k), q = ctx.At(a[1], i - k);
            if (!IsValid(p) || !IsValid(q) || !(p < q)) { allBelow = false; break; }
        }
        float p1 = ctx.At(a[0], i), q1 = ctx.At(a[1], i);
        if (allBelow && IsValid(p1) && IsValid(q1) && p1 > q1) out[i] = 1.f;
    }
}

void BETWEEN(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float v = ctx.At(a[0], i), lo = ctx.At(a[1], i), hi = ctx.At(a[2], i);
        out[i] = (IsValid(v) && IsValid(lo) && IsValid(hi))
                     ? ((v >= lo && v <= hi) ? 1.f : 0.f) : 0.f;
    }
}

void RANGE(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    BETWEEN(ctx, a, argc, out, n);
}

void COUNT(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        if (Truthy(ctx.At(a[0], i))) ++cnt;
        if (N > 0 && i >= N && Truthy(ctx.At(a[0], i - N))) --cnt;   // 滑窗
        out[i] = (float)cnt;
    }
}

void SUM(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 0);            // N<=0 => 从第一根累计
    float s = 0.f;
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i);
        if (!IsValid(x)) { if (N <= 0) s = 0.f; out[i] = NaNf(); continue; }
        s += x;
        if (N > 0 && i >= N) {
            float old = ctx.At(a[0], i - N);
            if (IsValid(old)) s -= old;
        }
        out[i] = s;
    }
}

void EVERY(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = N - 1; i < n; ++i) {
        bool all = true;
        for (int k = 0; k < N; ++k)
            if (!Truthy(ctx.At(a[0], i - k))) { all = false; break; }
        out[i] = all ? 1.f : 0.f;
    }
}

void EXIST(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = N - 1; i < n; ++i) {
        bool any = false;
        for (int k = 0; k < N; ++k)
            if (Truthy(ctx.At(a[0], i - k))) { any = true; break; }
        out[i] = any ? 1.f : 0.f;
    }
}

void FILTER(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) N = 1;
    int skip = 0;
    for (int i = 0; i < n; ++i) {
        if (skip > 0) { out[i] = 0.f; --skip; continue; }
        if (Truthy(ctx.At(a[0], i))) { out[i] = 1.f; skip = N - 1; }
        else out[i] = 0.f;
    }
}

void UPNDAY(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = N; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < N; ++k) {
            float cur = ctx.At(a[0], i - k), prv = ctx.At(a[0], i - k - 1);
            if (!IsValid(cur) || !IsValid(prv) || !(cur > prv)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

void DOWNNDAY(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = N; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < N; ++k) {
            float cur = ctx.At(a[0], i - k), prv = ctx.At(a[0], i - k - 1);
            if (!IsValid(cur) || !IsValid(prv) || !(cur < prv)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

void NDAY(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 3 || n <= 0) return;
    int N = IArg(ctx, a, 2, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = N - 1; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < N; ++k) {
            float x = ctx.At(a[0], i - k), y = ctx.At(a[1], i - k);
            if (!IsValid(x) || !IsValid(y) || !(x > y)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

void DRAWNULL(const FnCtx&, const Arg*, int, float* out, int n) {
    FillNaN(out, n);
}

void MAX_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i), y = ctx.At(a[1], i);
        if (!IsValid(x)) out[i] = y;
        else if (!IsValid(y)) out[i] = x;
        else out[i] = x > y ? x : y;
    }
}

void MIN_(const FnCtx& ctx, const Arg* a, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        float x = ctx.At(a[0], i), y = ctx.At(a[1], i);
        if (!IsValid(x)) out[i] = y;
        else if (!IsValid(y)) out[i] = x;
        else out[i] = x < y ? x : y;
    }
}

} // namespace logic
} // namespace formula
