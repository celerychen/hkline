// P2 性能验证：单遍融合（新） vs 原 indicator::*（旧） vs P1 组合（估算参照）
// 用真实上证指数日线数据跑，输出每指标的耗时与加速比。
// 计时走 std::chrono（唯一允许 double 的路径）。
// 注意：不能 include <windows.h> —— 它把 CONST 定义成 const，会打坏 stats::CONST 声明。
#include <cstdio>
#include <cmath>
#include <chrono>
#include <initializer_list>
#include <vector>
#include "Formula.h"
#include "LocalDataLoader.h"

using namespace formula;

static double NowMs() {
    using clock = std::chrono::high_resolution_clock;
    static const clock::time_point start = clock::now();
    const clock::duration span = clock::now() - start;
    return std::chrono::duration<double, std::milli>(span).count();
}

// ---- P1 组合版参照（模拟"纯组合"写法，用于量化方案 B 省下的开销）----
namespace composed {

static void Call(Series& dst, FnImpl fn, std::initializer_list<Arg> args, const FnCtx& ctx) {
    dst.Alloc(ctx.n);
    if (ctx.n <= 0) return;
    std::vector<Arg> list(args);
    fn(ctx, list.data(), (int)list.size(), dst.v.data(), ctx.n);
}

static Series Price(const FnCtx& ctx, char which) {
    Series s;
    s.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        switch (which) {
            case 'H': s[i] = ctx.High(i);   break;
            case 'L': s[i] = ctx.Low(i);    break;
            case 'V': s[i] = ctx.Volume(i); break;
            default:  s[i] = ctx.Close(i);  break;
        }
    }
    return s;
}

static void MACD(const FnCtx& ctx, Series& dif, Series& dea, Series& bar) {
    Series close = Price(ctx, 'C');
    Series ema_fast, ema_slow;
    Call(ema_fast, ma::EMA, { Arg::S(&close), Arg::C(12.f) }, ctx);
    Call(ema_slow, ma::EMA, { Arg::S(&close), Arg::C(26.f) }, ctx);
    dif.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) dif[i] = ema_fast[i] - ema_slow[i];
    Call(dea, ma::EMA, { Arg::S(&dif), Arg::C(9.f) }, ctx);
    bar.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) bar[i] = 2.f * (dif[i] - dea[i]);
}

static void KDJ(const FnCtx& ctx, Series& k, Series& d, Series& j) {
    Series high = Price(ctx, 'H'), low = Price(ctx, 'L'), close = Price(ctx, 'C');
    Series hh, ll;
    Call(hh, stats::HHV, { Arg::S(&high), Arg::C(9.f) }, ctx);
    Call(ll, stats::LLV, { Arg::S(&low),  Arg::C(9.f) }, ctx);
    Series rsv;
    rsv.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        const float span = hh[i] - ll[i];
        rsv[i] = (span != 0.f) ? (close[i] - ll[i]) / span * 100.f : 50.f;
    }
    Call(k, ma::SMA, { Arg::S(&rsv), Arg::C(3.f), Arg::C(1.f) }, ctx);
    Call(d, ma::SMA, { Arg::S(&k),   Arg::C(3.f), Arg::C(1.f) }, ctx);
    j.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) j[i] = 3.f * k[i] - 2.f * d[i];
}

static void BOLL(const FnCtx& ctx, Series& up, Series& mid, Series& dn) {
    Series close = Price(ctx, 'C');
    Series sd;
    Call(mid, ma::MA,    { Arg::S(&close), Arg::C(20.f) }, ctx);
    Call(sd,  stats::STDP, { Arg::S(&close), Arg::C(20.f) }, ctx);
    up.Alloc(ctx.n);
    dn.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        up[i] = mid[i] + 2.f * sd[i];
        dn[i] = mid[i] - 2.f * sd[i];
    }
}

static Series RSI(const FnCtx& ctx) {
    Series close = Price(ctx, 'C'), close_prev;
    Call(close_prev, ref::REF, { Arg::S(&close), Arg::C(1.f) }, ctx);
    Series up, abs_diff;
    up.Alloc(ctx.n);
    abs_diff.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        const float diff = close[i] - close_prev[i];
        up[i]       = diff > 0.f ? diff : 0.f;
        abs_diff[i] = std::fabs(diff);
    }
    Series sum_up, sum_abs;
    Call(sum_up,  ma::SMA, { Arg::S(&up),       Arg::C(14.f), Arg::C(1.f) }, ctx);
    Call(sum_abs, ma::SMA, { Arg::S(&abs_diff), Arg::C(14.f), Arg::C(1.f) }, ctx);
    Series res;
    res.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i)
        res[i] = (sum_abs[i] != 0.f) ? sum_up[i] / sum_abs[i] * 100.f : NaNf();
    return res;
}

} // namespace composed

int main(int argc, char** argv) {
    const char* csv_path = (argc > 1) ? argv[1] : "data\\sh000001_daily.csv";

    KLineSeries bars;
    if (!LoadBaostockCsv(csv_path, bars)) {
        std::printf("[ERROR] 无法加载 %s\n", csv_path);
        return 1;
    }
    const FnCtx ctx{ &bars, (int)bars.size() };
    std::printf("数据: %d 根 K 线, 文件 %s\n\n", ctx.n, csv_path);

    const int rounds = 50;
    std::printf("%-14s %14s %14s %14s %12s\n",
                "指标", "单遍融合(ms)", "原实现(ms)", "P1组合(ms)", "加速比(组合/单遍)");
    std::printf("%s\n", "------------------------------------------------------------------------------");

    // ---- MACD ----
    {
        double t_fast = 0.0, t_old = 0.0, t_comp = 0.0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const ind::MACDResult fast = ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
            t_fast += NowMs() - t0; (void)fast;
        }
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const indicator::MACDResult old = indicator::CalcMACD(bars, 12, 26, 9);
            t_old += NowMs() - t0; (void)old;
        }
        for (int r = 0; r < rounds; ++r) {
            Series dif, dea, bar;
            double t0 = NowMs();
            composed::MACD(ctx, dif, dea, bar);
            t_comp += NowMs() - t0;
        }
        std::printf("%-14s %14.3f %14.3f %14.3f %12.2fx\n", "MACD",
                    t_fast / rounds, t_old / rounds, t_comp / rounds,
                    (t_fast > 0.0 ? t_comp / t_fast : 0.0));
    }

    // ---- KDJ ----
    {
        double t_fast = 0.0, t_old = 0.0, t_comp = 0.0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const ind::KDJResult fast = ind::CalcKDJ(ctx, 9.f, 3.f, 3.f);
            t_fast += NowMs() - t0; (void)fast;
        }
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const indicator::KDJResult old = indicator::CalcKDJ(bars, 9, 3, 3);
            t_old += NowMs() - t0; (void)old;
        }
        for (int r = 0; r < rounds; ++r) {
            Series k, d, j;
            double t0 = NowMs();
            composed::KDJ(ctx, k, d, j);
            t_comp += NowMs() - t0;
        }
        std::printf("%-14s %14.3f %14.3f %14.3f %12.2fx\n", "KDJ",
                    t_fast / rounds, t_old / rounds, t_comp / rounds,
                    (t_fast > 0.0 ? t_comp / t_fast : 0.0));
    }

    // ---- BOLL ----
    {
        double t_fast = 0.0, t_old = 0.0, t_comp = 0.0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const ind::BOLLResult fast = ind::CalcBOLL(ctx, 20.f, 2.f);
            t_fast += NowMs() - t0; (void)fast;
        }
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const indicator::BOLLResult old = indicator::CalcBOLL(bars, 20, 2.f);
            t_old += NowMs() - t0; (void)old;
        }
        for (int r = 0; r < rounds; ++r) {
            Series up, mid, dn;
            double t0 = NowMs();
            composed::BOLL(ctx, up, mid, dn);
            t_comp += NowMs() - t0;
        }
        std::printf("%-14s %14.3f %14.3f %14.3f %12.2fx\n", "BOLL",
                    t_fast / rounds, t_old / rounds, t_comp / rounds,
                    (t_fast > 0.0 ? t_comp / t_fast : 0.0));
    }

    // ---- RSI ----
    {
        double t_fast = 0.0, t_old = 0.0, t_comp = 0.0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const Series fast = ind::RSI(ctx, 14.f);
            t_fast += NowMs() - t0; (void)fast;
        }
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const std::vector<float> old = indicator::RSI(bars, 14);
            t_old += NowMs() - t0; (void)old;
        }
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            const Series comp = composed::RSI(ctx);
            t_comp += NowMs() - t0; (void)comp;
        }
        std::printf("%-14s %14.3f %14.3f %14.3f %12.2fx\n", "RSI",
                    t_fast / rounds, t_old / rounds, t_comp / rounds,
                    (t_fast > 0.0 ? t_comp / t_fast : 0.0));
    }

    // ---- 其余 P2 指标（只有单遍/直算实现，看绝对耗时）----
    std::printf("\n%-14s %14s\n", "其余指标", "耗时(ms)");
    std::printf("%s\n", "-----------------------------");
    struct Row { const char* name; double ms; };
    Row rows[9] = {};
    int row_count = 0;

    auto time_it = [&](const char* name, auto&& fn) {
        double total = 0.0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = NowMs();
            fn();
            total += NowMs() - t0;
        }
        rows[row_count].name = name;
        rows[row_count].ms = total / rounds;
        ++row_count;
    };

    time_it("DMI",  [&] { (void)ind::CalcDMI(ctx, 14.f, 6.f); });
    time_it("ATR",  [&] { (void)ind::ATR(ctx, 14.f); });
    time_it("CCI",  [&] { (void)ind::CCI(ctx, 14.f); });
    time_it("WR",   [&] { (void)ind::WR(ctx, 10.f); });
    time_it("CR",   [&] { (void)ind::CR(ctx, 26.f); });
    time_it("BRAR", [&] { (void)ind::CalcBRAR(ctx, 26.f); });
    time_it("WVAD", [&] { (void)ind::WVAD(ctx, 24.f); });
    time_it("EMV",  [&] { (void)ind::EMV(ctx, 14.f); });
    time_it("TRIX", [&] { (void)ind::CalcTRIX(ctx, 12.f, 9.f); });

    for (int i = 0; i < row_count; ++i)
        std::printf("%-14s %14.3f\n", rows[i].name, rows[i].ms);

    // ---- 全指标总耗时 ----
    {
        double t0 = NowMs();
        const int total_rounds = 10;
        for (int r = 0; r < total_rounds; ++r) {
            (void)ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
            (void)ind::CalcKDJ(ctx, 9.f, 3.f, 3.f);
            (void)ind::CalcBOLL(ctx, 20.f, 2.f);
            (void)ind::RSI(ctx, 14.f);
            (void)ind::CalcDMI(ctx, 14.f, 6.f);
            (void)ind::ATR(ctx, 14.f);
            (void)ind::CCI(ctx, 14.f);
            (void)ind::WR(ctx, 10.f);
            (void)ind::CalcBRAR(ctx, 26.f);
            (void)ind::WVAD(ctx, 24.f);
            (void)ind::EMV(ctx, 14.f);
            (void)ind::CalcTRIX(ctx, 12.f, 9.f);
        }
        std::printf("\n12 个指标全跑一遍: %.3f ms\n", (NowMs() - t0) / total_rounds);
    }
    return 0;
}
