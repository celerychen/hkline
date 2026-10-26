// ② 引用/时序（22）
// 注意：REFX(负N) / BARSNEXT / BACKSET 属于"未来函数"，会引用未来数据
#include "Formula.h"
#include <cmath>
#include <ctime>

namespace formula {
namespace ref {

// ---- 时间解析辅助（兼容 baostock 的 YYYYMMDD 与假数据的 Unix 秒）----
struct TimeParts { int y, m, d, hh, mm; };

static TimeParts ParseTime(int64_t t) {
    TimeParts p{0, 0, 0, 0, 0};
    if (t > 10000000LL && t < 100000000LL) {          // YYYYMMDD
        p.y = (int)(t / 10000);
        p.m = (int)((t / 100) % 100);
        p.d = (int)(t % 100);
    } else if (t > 0) {                                // Unix 秒
        time_t tt = (time_t)t;
        struct tm tmv{};
        localtime_s(&tmv, &tt);
        p.y = tmv.tm_year + 1900;
        p.m = tmv.tm_mon + 1;
        p.d = tmv.tm_mday;
        p.hh = tmv.tm_hour;
        p.mm = tmv.tm_min;
    }
    return p;
}

static int WeekdayOf(int y, int m, int d) {
    if (m < 3) { m += 12; y -= 1; }
    int K = y % 100, J = y / 100;
    int h = (d + 13 * (m + 1) / 5 + K + K / 4 + J / 4 + 5 * J) % 7;   // 0=Sat
    int iso = ((h + 5) % 7) + 1;                     // 1=Mon .. 7=Sun
    return iso;
}

// ---- REF 家族 ----
void REF(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N < 0) N = 0;
    for (int i = N; i < n; ++i) out[i] = ctx.At(a[0], i - N);
}

void REFX(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);                       // 允许负值 => 引用未来
    for (int i = 0; i < n; ++i) {
        int j = i - N;
        if (j >= 0 && j < n) out[i] = ctx.At(a[0], j);
    }
}

void REFV(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    REF(ctx, a, argc, out, n);
}

// ---- 周期计数 ----
void BARSCOUNT(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (n <= 0) return;
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        float x = (argc >= 1) ? ctx.At(a[0], i) : 1.f;
        if (IsValid(x)) ++cnt;
        out[i] = (float)cnt;
    }
}

void BARSLAST(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 1 || n <= 0) return;
    int last = -1;
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        if (IsValid(c) && c != 0.f) last = i;
        if (last >= 0) out[i] = (float)(i - last);
    }
}

void BARSLASTCOUNT(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 1 || n <= 0) return;
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        if (IsValid(c) && c != 0.f) ++cnt; else cnt = 0;
        out[i] = (float)cnt;
    }
}

void BARSSINCE(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 1 || n <= 0) return;
    int first = -1;
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        if (first < 0 && IsValid(c) && c != 0.f) first = i;
        if (first >= 0) out[i] = (float)(i - first);
    }
}

void BARSSINCEN(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) {
        int start = i - N + 1;
        if (start < 0) start = 0;
        for (int k = start; k <= i; ++k) {
            float c = ctx.At(a[0], k);
            if (IsValid(c) && c != 0.f) { out[i] = (float)(i - k); break; }
        }
    }
}

void BARSNEXT(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 1 || n <= 0) return;
    int next = -1;
    for (int i = n - 1; i >= 0; --i) {
        float c = ctx.At(a[0], i);
        if (IsValid(c) && c != 0.f) next = i;
        if (next >= 0) out[i] = (float)(next - i);     // 未来函数
    }
}

void BACKSET(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    int N = IArg(ctx, a, 1, 1);
    if (N <= 0) return;
    for (int i = 0; i < n; ++i) out[i] = 0.f;
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        if (!IsValid(c) || c == 0.f) continue;
        for (int k = 0; k < N; ++k) {                   // 回填前 N 根
            int j = i - k;
            if (j >= 0) out[j] = 1.f;
        }
    }
}

void VALUEWHEN(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    FillNaN(out, n);
    if (argc < 2 || n <= 0) return;
    float last = NaNf();
    for (int i = 0; i < n; ++i) {
        float c = ctx.At(a[0], i);
        if (IsValid(c) && c != 0.f) last = ctx.At(a[1], i);
        out[i] = last;
    }
}

void CURRBARSCOUNT(const FnCtx&, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)(n - i);
}

void TOTALBARSCOUNT(const FnCtx&, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)n;
}

void ISLASTBAR(const FnCtx&, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (i == n - 1) ? 1.f : 0.f;
}

// ---- 时间 ----
void TIME(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        TimeParts p = ParseTime((*ctx.bars)[(size_t)i].time);
        out[i] = (float)(p.hh * 10000 + p.mm * 100);   // HHMMSS（日线为 0）
    }
}
void DATE(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        TimeParts p = ParseTime((*ctx.bars)[(size_t)i].time);
        out[i] = (float)(p.y * 10000 + p.m * 100 + p.d);
    }
}
void YEAR(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)ParseTime((*ctx.bars)[(size_t)i].time).y;
}
void MONTH(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)ParseTime((*ctx.bars)[(size_t)i].time).m;
}
void DAY(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)ParseTime((*ctx.bars)[(size_t)i].time).d;
}
void HOUR(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)ParseTime((*ctx.bars)[(size_t)i].time).hh;
}
void MINUTE(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = (float)ParseTime((*ctx.bars)[(size_t)i].time).mm;
}
void WEEKDAY(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        TimeParts p = ParseTime((*ctx.bars)[(size_t)i].time);
        out[i] = (p.y > 0) ? (float)WeekdayOf(p.y, p.m, p.d) : NaNf();
    }
}

} // namespace ref
} // namespace formula
