#include "DslCond.h"

namespace fivts_dsl {

// ============================================================
// D 类 · 条件/状态
// ============================================================

// CROSS(A,B)：A 上穿 B
void CondCross(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 1; i < n; ++i) {
        const float p0 = ctx.At(args[0], i - 1), p1 = ctx.At(args[0], i);
        const float q0 = ctx.At(args[1], i - 1), q1 = ctx.At(args[1], i);
        if (!IsValid(p0) || !IsValid(p1) || !IsValid(q0) || !IsValid(q1)) {
            out[i] = 0.f;
            continue;
        }
        out[i] = (p0 <= q0 && p1 > q1) ? 1.f : 0.f;
    }
    if (n > 0) out[0] = 0.f;
}

// LONGCROSS(A,B,N)：前 N 根 A 都在 B 之下，本根 A 上穿 B
void CondLongCross(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    const int window = IntArg(ctx, args, 2, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = window; i < n; ++i) {
        bool all_below = true;
        for (int k = 1; k <= window; ++k) {
            const float p = ctx.At(args[0], i - k);
            const float q = ctx.At(args[1], i - k);
            if (!IsValid(p) || !IsValid(q) || !(p < q)) { all_below = false; break; }
        }
        const float p1 = ctx.At(args[0], i);
        const float q1 = ctx.At(args[1], i);
        if (all_below && IsValid(p1) && IsValid(q1) && p1 > q1) out[i] = 1.f;
    }
}

// IF(COND,A,B)
void CondIf(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float c = ctx.At(args[0], i);
        if (!IsValid(c)) { out[i] = Nan(); continue; }
        out[i] = (c != 0.f) ? ctx.At(args[1], i) : ctx.At(args[2], i);
    }
}

// COUNT(COND,N)：最近 N 根内条件成立的个数
void CondCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        if (Truthy(ctx.At(args[0], i))) ++cnt;
        if (i >= window && Truthy(ctx.At(args[0], i - window))) --cnt;
        out[i] = (float)cnt;
    }
}

// EVERY(COND,N)：最近 N 根全部成立；窗口未满 → NaN
void CondEvery(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = window - 1; i < n; ++i) {
        bool all = true;
        for (int k = 0; k < window; ++k) {
            if (!Truthy(ctx.At(args[0], i - k))) { all = false; break; }
        }
        out[i] = all ? 1.f : 0.f;
    }
}

// EXIST(COND,N)：最近 N 根内有成立；窗口未满 → NaN
void CondExist(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = window - 1; i < n; ++i) {
        bool any = false;
        for (int k = 0; k < window; ++k) {
            if (Truthy(ctx.At(args[0], i - k))) { any = true; break; }
        }
        out[i] = any ? 1.f : 0.f;
    }
}

// FILTER(COND,N)：条件成立输出 1，其后 N-1 根输出 0
void CondFilter(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) window = 1;

    int skip = 0;
    for (int i = 0; i < n; ++i) {
        if (skip > 0) { out[i] = 0.f; --skip; continue; }
        if (Truthy(ctx.At(args[0], i))) { out[i] = 1.f; skip = window - 1; }
        else out[i] = 0.f;
    }
}

// BARSLAST(COND)：距上一次成立的根数；从未成立 → NaN
void CondBarsLast(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;

    int last = -1;
    for (int i = 0; i < n; ++i) {
        if (Truthy(ctx.At(args[0], i))) last = i;
        if (last >= 0) out[i] = (float)(i - last);
    }
}

// BARSLASTCOUNT(COND)：连续成立的根数
void CondBarsLastCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;

    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        if (Truthy(ctx.At(args[0], i))) ++cnt; else cnt = 0;
        out[i] = (float)cnt;
    }
}

// BARSSINCE(COND)：距第一次成立的根数；从未成立 → NaN
void CondBarsSince(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;

    int first = -1;
    for (int i = 0; i < n; ++i) {
        if (first < 0 && Truthy(ctx.At(args[0], i))) first = i;
        if (first >= 0) out[i] = (float)(i - first);
    }
}

// BARSSINCEN(COND,N)：最近 N 根内距最近一次成立的根数
void CondBarsSinceN(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) {
        int start = i - window + 1;
        if (start < 0) start = 0;
        for (int k = start; k <= i; ++k) {
            if (Truthy(ctx.At(args[0], k))) { out[i] = (float)(i - k); break; }
        }
    }
}

// VALUEWHEN(COND,X)：上一次条件成立时的 X 值
void CondValueWhen(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;

    float last = Nan();
    for (int i = 0; i < n; ++i) {
        if (Truthy(ctx.At(args[0], i))) last = ctx.At(args[1], i);
        out[i] = last;
    }
}

// BACKSET(COND,N)：**未来函数**，条件成立处向前回填 N 根
void CondBackset(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = 0; i < n; ++i) {
        if (!Truthy(ctx.At(args[0], i))) continue;
        for (int k = 0; k < window; ++k) {
            const int j = i - k;
            if (j >= 0) out[j] = 1.f;
        }
    }
}

// CONST(X)：最后一个有效值常量成序列
void CondConst(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;

    float last = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (IsValid(x)) last = x;
    }
    for (int i = 0; i < n; ++i) out[i] = last;
}

// BETWEEN(V,A,B)
void CondBetween(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float v = ctx.At(args[0], i);
        const float lo = ctx.At(args[1], i);
        const float hi = ctx.At(args[2], i);
        out[i] = (IsValid(v) && IsValid(lo) && IsValid(hi) && v >= lo && v <= hi) ? 1.f : 0.f;
    }
}

// UPNDAY(X,N)：连续 N 根上涨
void CondUpNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = window; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < window; ++k) {
            const float cur = ctx.At(args[0], i - k);
            const float prv = ctx.At(args[0], i - k - 1);
            if (!IsValid(cur) || !IsValid(prv) || !(cur > prv)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

// DOWNNDAY(X,N)：连续 N 根下跌
void CondDownNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = window; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < window; ++k) {
            const float cur = ctx.At(args[0], i - k);
            const float prv = ctx.At(args[0], i - k - 1);
            if (!IsValid(cur) || !IsValid(prv) || !(cur < prv)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

// NDAY(A,B,N)：连续 N 根 A > B
void CondNDay(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    const int window = IntArg(ctx, args, 2, 1);
    if (window <= 0) return;

    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = window - 1; i < n; ++i) {
        bool ok = true;
        for (int k = 0; k < window; ++k) {
            const float x = ctx.At(args[0], i - k);
            const float y = ctx.At(args[1], i - k);
            if (!IsValid(x) || !IsValid(y) || !(x > y)) { ok = false; break; }
        }
        if (ok) out[i] = 1.f;
    }
}

// ============================================================
// C 类 · 引用/时序
// ============================================================

// REF(X,N)：第 i 根取 X[i-N]
void RefRef(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    int window = IntArg(ctx, args, 1, 1);
    if (window < 0) window = 0;
    for (int i = window; i < n; ++i) out[i] = ctx.At(args[0], i - window);
}

// REFX(X,N)：N 可负（引用未来）
void RefRefx(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int shift = IntArg(ctx, args, 1, 1);
    for (int i = 0; i < n; ++i) {
        const int j = i - shift;
        if (j >= 0 && j < n) out[i] = ctx.At(args[0], j);
    }
}

// REFV(X,N)：同 REF
void RefRefv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    RefRef(ctx, args, argc, out, n);
}

// ============================================================
// E 类 · 常量/位置
// ============================================================

// CURRBARSCOUNT：距最后一根的根数
void PosCurrBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    (void)ctx; (void)args; (void)argc;
    for (int i = 0; i < n; ++i) out[i] = (float)(n - i);
}

// TOTALBARSCOUNT：总根数
void PosTotalBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    (void)ctx; (void)args; (void)argc;
    for (int i = 0; i < n; ++i) out[i] = (float)n;
}

// ISLASTBAR：是否最后一根
void PosIsLastBar(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    (void)ctx; (void)args; (void)argc;
    for (int i = 0; i < n; ++i) out[i] = (i == n - 1) ? 1.f : 0.f;
}

// DRAWNULL：恒为 NaN
void PosDrawNull(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    (void)ctx; (void)args; (void)argc;
    FillNan(out, n);
}

// BARSCOUNT(X)：有效值累计个数
void PosBarsCount(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (n <= 0) return;
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        const float x = (argc >= 1) ? ctx.At(args[0], i) : 1.f;
        if (IsValid(x)) ++cnt;
        out[i] = (float)cnt;
    }
}

}  // namespace fivts_dsl
