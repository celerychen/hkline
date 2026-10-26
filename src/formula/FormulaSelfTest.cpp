// P0/P1 自测（console）：验证核心 86 个函数的关键行为
#include <cstdio>
#include <cmath>
#include <vector>
#include "Formula.h"

using namespace formula;

static int g_fail  = 0;
static int g_total = 0;

static void Check(const char* name, float got, float expect, float tol = 1e-4f) {
    ++g_total;
    bool ok;
    if (std::isnan(expect))      ok = std::isnan(got);
    else if (std::isnan(got))    ok = false;
    else                         ok = std::fabs(got - expect) <= tol;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %-30s got=%.6f expect=%.6f\n", name, got, expect); }
    else                   std::printf("  [ ok ] %-30s %.4f\n", name, got);
}

int main() {
    // 构造 20 根：close = 1..20，high = close+1，low = close-1
    KLineSeries bars;
    for (int i = 0; i < 20; ++i) {
        Bar b;
        b.time  = 20240101LL + i;
        b.open  = (float)(i + 1) - 0.5f;
        b.close = (float)(i + 1);
        b.high  = (float)(i + 1) + 1.f;
        b.low   = (float)(i + 1) - 1.f;
        b.volume = 100.f;
        bars.push_back(b);
    }
    FnCtx ctx{ &bars, (int)bars.size() };

    Series close, high, low;
    close.Alloc(ctx.n); high.Alloc(ctx.n); low.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        close[i] = ctx.Close(i);
        high[i]  = ctx.High(i);
        low[i]   = ctx.Low(i);
    }
    std::vector<float> out((size_t)ctx.n);

    std::printf("== 均线 ==\n");
    Arg ma3[2] = { Arg::S(&close), Arg::C(3.f) };
    ma::MA(ctx, ma3, 2, out.data(), ctx.n);
    Check("MA(C,3)[0]=NaN", out[0], NaNf());
    Check("MA(C,3)[2]=2", out[2], 2.f);
    ma::EMA(ctx, ma3, 2, out.data(), ctx.n);
    Check("EMA(C,3)[0]=1", out[0], 1.f);

    std::printf("== 引用 ==\n");
    Arg r1[2] = { Arg::S(&close), Arg::C(1.f) };
    ref::REF(ctx, r1, 2, out.data(), ctx.n);
    Check("REF(C,1)[0]=NaN", out[0], NaNf());
    Check("REF(C,1)[1]=1", out[1], 1.f);

    std::printf("== 极值/统计 ==\n");
    Arg h3[2] = { Arg::S(&high), Arg::C(3.f) };
    stats::HHV(ctx, h3, 2, out.data(), ctx.n);
    Check("HHV(H,3)[2]=4", out[2], 4.f);
    Arg l3[2] = { Arg::S(&low), Arg::C(3.f) };
    stats::LLV(ctx, l3, 2, out.data(), ctx.n);
    Check("LLV(L,3)[2]=0", out[2], 0.f);
    stats::HHVBARS(ctx, h3, 2, out.data(), ctx.n);
    Check("HHVBARS(H,3)[2]=0", out[2], 0.f);
    Arg st[2] = { Arg::S(&close), Arg::C(3.f) };
    stats::STD(ctx, st, 2, out.data(), ctx.n);
    Check("STD(C,3)[2]=1", out[2], 1.f);
    stats::VAR(ctx, st, 2, out.data(), ctx.n);
    Check("VAR(C,3)[2]=1", out[2], 1.f);

    std::printf("== 逻辑/条件 ==\n");
    Series cond; cond.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) cond[i] = (ctx.Close(i) > 2.f) ? 1.f : 0.f;

    Arg s3[2] = { Arg::S(&close), Arg::C(3.f) };
    logic::SUM(ctx, s3, 2, out.data(), ctx.n);
    Check("SUM(C,3)[2]=6", out[2], 6.f);

    Arg c3[2] = { Arg::S(&cond), Arg::C(3.f) };
    logic::COUNT(ctx, c3, 2, out.data(), ctx.n);
    Check("COUNT(C>2,3)[3]=2", out[3], 2.f);

    // CROSS
    Series sa, sb;
    sa.Alloc(ctx.n); sb.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) { sa[i] = (i < 10) ? 0.f : 1.f; sb[i] = 0.5f; }
    Arg cr[2] = { Arg::S(&sa), Arg::S(&sb) };
    logic::CROSS(ctx, cr, 2, out.data(), ctx.n);
    Check("CROSS[9]=0", out[9], 0.f);
    Check("CROSS[10]=1", out[10], 1.f);

    // IF
    Series si; si.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) si[i] = (float)i;
    Arg iff[3] = { Arg::S(&cond), Arg::S(&si), Arg::C(-1.f) };
    logic::IF_(ctx, iff, 3, out.data(), ctx.n);
    Check("IF(C>2,i,-1)[0]=-1", out[0], -1.f);
    Check("IF(C>2,i,-1)[3]=3", out[3], 3.f);

    // FILTER：i=2 首次成立 => out[2]=1，之后 2 根屏蔽
    Arg fl[2] = { Arg::S(&cond), Arg::C(3.f) };
    logic::FILTER(ctx, fl, 2, out.data(), ctx.n);
    Check("FILTER[2]=1", out[2], 1.f);
    Check("FILTER[3]=0", out[3], 0.f);

    // MAX / MIN
    Arg mm[2] = { Arg::S(&close), Arg::C(10.f) };
    logic::MAX_(ctx, mm, 2, out.data(), ctx.n);
    Check("MAX(C,10)[0]=10", out[0], 10.f);
    logic::MIN_(ctx, mm, 2, out.data(), ctx.n);
    Check("MIN(C,10)[19]=10", out[19], 10.f);

    // BARSLAST
    Arg bl[1] = { Arg::S(&cond) };
    ref::BARSLAST(ctx, bl, 1, out.data(), ctx.n);
    Check("BARSLAST(C>2)[2]=0", out[2], 0.f);

    std::printf("== 数学 ==\n");
    Arg nx[1] = { Arg::C(-3.7f) };
    math::ABS(ctx, nx, 1, out.data(), ctx.n);
    Check("ABS(-3.7)=3.7", out[0], 3.7f);
    math::INTPART(ctx, nx, 1, out.data(), ctx.n);
    Check("INTPART(-3.7)=-3", out[0], -3.f);
    math::ROUND(ctx, nx, 1, out.data(), ctx.n);
    Check("ROUND(-3.7)=-4", out[0], -4.f);

    std::printf("== 注册表 ==\n");
    Check("RegistrySize=86", (float)RegistrySize(), 86.f);
    Check("Lookup(MA)!=null", Lookup("MA") ? 1.f : 0.f, 1.f);
    Check("Lookup(NOTEXIST)=null", Lookup("NOTEXIST") ? 1.f : 0.f, 0.f);

    std::printf("\n==== %d / %d passed, %d failed ====\n",
                g_total - g_fail, g_total, g_fail);
    return g_fail == 0 ? 0 : 1;
}
