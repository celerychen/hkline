// ============================================================
// DSL 函数底座 vs fiv_ts 内核 逐点对比诊断
// ------------------------------------------------------------
// 目的：量化"DslOps 里重写了一遍 fiv_ts 已有的窗口算子"这件事：
//   1) 数值是否等价（无 NaN 输入下）
//   2) 预热段语义差异
//   3) NaN 策略差异
//   4) 性能差距
// 判据：无 NaN 输入下应当逐位相同（若不同 → 我的实现偏离了面板口径）
// ============================================================
#include <cstdio>
#include <cmath>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

#include "indicators/fiv_ts/dsl/DslTypes.h"
#include "indicators/fiv_ts/dsl/DslOps.h"
#include "indicators/fiv_ts/common.hpp"
#include "indicators/fiv_ts/fiv_ts_max.h"
#include "indicators/fiv_ts/fiv_ts_min.h"

using namespace fivts_dsl;

static int g_pass = 0, g_fail = 0;
static void Check(const char* what, bool ok) {
    if (ok) { ++g_pass; std::printf("  [OK]   %s\n", what); }
    else    { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

// 构造测试序列：与公式无关的确定性格式
static std::vector<float> MakeSeries(int n, bool with_nan, int nan_at = -1) {
    std::vector<float> x((size_t)n);
    float v = 10.f;
    for (int i = 0; i < n; ++i) {
        const float phase = (float)((i * 37) % 100) / 100.f;
        v += (phase - 0.5f) * 0.8f;
        x[(size_t)i] = v;
    }
    if (with_nan) x[(size_t)(nan_at < 0 ? n / 2 : nan_at)] = Nan();
    return x;
}

// ---- 驱动 DSL 函数：把整列塞进一个序列实参 ----
static void RunDsl(void (*fn)(const DslCtx&, const Arg*, int, float*, int),
                   const std::vector<float>& x, int window, std::vector<float>& out) {
    const int n = (int)x.size();
    out.assign((size_t)n, Nan());
    DslCtx ctx;
    ctx.n = n;
    Arg args[2];
    args[0].is_const = false;
    args[0].s = &x;
    args[0].c = 0.f;
    args[1].is_const = true;
    args[1].s = nullptr;
    args[1].c = (float)window;
    fn(ctx, args, 2, out.data(), n);
}

// ---- 逐点比较 ----
struct DiffStat {
    int    both_valid = 0;
    int    mismatch   = 0;
    int    mine_only  = 0;   // 我有值、它 NaN
    int    theirs_only = 0;  // 它有值、我 NaN
    float  max_abs    = 0.f;
    int    first_mismatch = -1;
};

static DiffStat Compare(const std::vector<float>& a, const std::vector<float>& b) {
    DiffStat st;
    const size_t n = std::min(a.size(), b.size());
    for (size_t i = 0; i < n; ++i) {
        const bool va = IsValid(a[i]), vb = IsValid(b[i]);
        if (va && vb) {
            ++st.both_valid;
            const float d = std::fabs(a[i] - b[i]);
            if (d > st.max_abs) st.max_abs = d;
            if (d > 1e-4f) {
                ++st.mismatch;
                if (st.first_mismatch < 0) st.first_mismatch = (int)i;
            }
        } else if (va && !vb) { ++st.mine_only; }
        else if (!va && vb) { ++st.theirs_only; }
    }
    return st;
}

static void Report(const char* label, const DiffStat& st) {
    std::printf("  %-28s 双方有值 %3d  数值不符 %3d  最大差 %.6g  我独有为 %d  它独有为 %d\n",
                label, st.both_valid, st.mismatch, st.max_abs, st.mine_only, st.theirs_only);
}

// ============================================================
int main() {
    const int n = 200;
    const int W = 5;

    // ---------------- 1. 无 NaN 输入：数值应完全等价 ----------------
    std::printf("\n=== 1. 无 NaN 输入：dsl 实现 vs fiv_ts 内核 ===\n");
    {
        const std::vector<float> x = MakeSeries(n, false);

        // MA
        std::vector<float> mine, theirs;
        RunDsl(OpsMa, x, W, mine);
        theirs = sma(x, W);
        DiffStat st = Compare(mine, theirs);
        Report("MA vs sma", st);
        Check("MA 无 NaN 时与 sma 等价", st.mismatch == 0 && st.mine_only == 0 && st.theirs_only == 0);

        // EMA
        RunDsl(OpsEma, x, W, mine);
        theirs = ema(x, W);
        st = Compare(mine, theirs);
        Report("EMA vs ema", st);
        Check("EMA 无 NaN 时与 ema 等价", st.mismatch == 0 && st.mine_only == 0 && st.theirs_only == 0);

        // STD
        RunDsl(OpsStd, x, W, mine);
        theirs = rolling_std(x, W, 1);
        st = Compare(mine, theirs);
        Report("STD vs rolling_std", st);
        // STD 的预热段**故意**与 rolling_std 不同：rolling_std 预热是"扩展方差"，
        // 通达信口径是前 N-1 根 NaN。故共同区间要求逐位一致，预热段允许我方为 NaN。
        Check("STD 共同区间与 fiv_ts::rolling_std 逐位一致", st.mismatch == 0);
        Check("STD 预热段为 NaN（通达信口径）", st.mine_only == 0 && st.theirs_only == W - 1);

        // HHV（fiv_ts_max_strict 预热 NaN，通达信 HHV 也是前 N-1 根 NaN）
        RunDsl(OpsHhv, x, W, mine);
        theirs = fiv_ts_max_strict(x, W);
        st = Compare(mine, theirs);
        Report("HHV vs fiv_ts_max_strict", st);
        Check("HHV 无 NaN 时与 fiv_ts_max_strict 等价", st.mismatch == 0 && st.mine_only == 0 && st.theirs_only == 0);

        // LLV
        RunDsl(OpsLlv, x, W, mine);
        theirs = fiv_ts_min_strict(x, W);
        st = Compare(mine, theirs);
        Report("LLV vs fiv_ts_min_strict", st);
        Check("LLV 无 NaN 时与 fiv_ts_min_strict 等价", st.mismatch == 0 && st.mine_only == 0 && st.theirs_only == 0);
    }

    // ---------------- 2. 预热段语义对比（MA 扩展均值 vs 严格版） ----------------
    std::printf("\n=== 2. 预热段语义：fiv_ts 有 sma(扩展) 与 sma_strict(NaN) 两版 ===\n");
    {
        const std::vector<float> x = MakeSeries(n, false);
        std::vector<float> mine, ext, strict;
        RunDsl(OpsMa, x, W, mine);
        ext    = sma(x, W);
        strict = sma_strict(x, W);
        DiffStat se = Compare(mine, ext);
        DiffStat ss = Compare(mine, strict);
        Report("MA vs sma(扩展均值)", se);
        Report("MA vs sma_strict(前N-1 NaN)", ss);
        std::printf("  -> MA 预热段判定：%s\n",
                    (se.mine_only == 0 && se.theirs_only == 0) ? "扩展均值（与面板 sma 一致）"
                    : (ss.mine_only == 0 && ss.theirs_only == 0) ? "严格版（前 N-1 根 NaN）"
                    : "两者都不等（语义另立）");
    }

    // ---------------- 3. 含 NaN 输入：策略差异 ----------------
    std::printf("\n=== 3. 含 NaN 输入（NaN 在第 100 根）===\n");
    {
        const std::vector<float> x = MakeSeries(n, true, 100);
        std::vector<float> mine, theirs;
        RunDsl(OpsMa, x, W, mine);
        theirs = sma(x, W);
        DiffStat st = Compare(mine, theirs);
        Report("MA(NaN) vs sma", st);
        std::printf("  -> sma 遇 NaN：后续全部 NaN（污染）；dsl：仅窗口内含 NaN 的点 NaN\n");

        RunDsl(OpsStd, x, W, mine);
        theirs = rolling_std(x, W, 1);
        st = Compare(mine, theirs);
        Report("STD(NaN) vs rolling_std", st);
    }

    // ---------------- 4. 性能对比 ----------------
    std::printf("\n=== 4. 性能（n=%d, W=%d，各跑 200 次取平均）===\n", n, W);
    {
        const std::vector<float> x = MakeSeries(2000, false);
        std::vector<float> mine;
        const int reps = 200;

        auto time_it = [&](const char* label, void (*fn)(const DslCtx&, const Arg*, int, float*, int)) {
            // 预热
            RunDsl(fn, x, W, mine);
            const auto t0 = std::chrono::steady_clock::now();
            for (int r = 0; r < reps; ++r) RunDsl(fn, x, W, mine);
            const auto t1 = std::chrono::steady_clock::now();
            const double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / reps;
            std::printf("  %-34s %8.2f us/次\n", label, us);
            return us;
        };

        const double t_ma  = time_it("dsl OpsMa (2000根)", OpsMa);
        const double t_std = time_it("dsl OpsStd (2000根)", OpsStd);
        const double t_hhv = time_it("dsl OpsHhv (2000根)", OpsHhv);
        const double t_ave = time_it("dsl OpsAvedev (2000根)", OpsAvedev);

        // fiv_ts 侧
        auto time_ft = [&](const char* label, std::vector<float> (*fn)(const std::vector<float>&, int)) {
            auto v = fn(x, W);
            const auto t0 = std::chrono::steady_clock::now();
            for (int r = 0; r < reps; ++r) v = fn(x, W);
            const auto t1 = std::chrono::steady_clock::now();
            const double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / reps;
            std::printf("  %-34s %8.2f us/次\n", label, us);
            return us;
        };

        const double f_ma  = time_ft("sma (2000根)", [](const std::vector<float>& v, int w) { return sma(v, w); });
        const double f_std = time_ft("rolling_std (2000根)", [](const std::vector<float>& v, int w) { return rolling_std(v, w, 1); });
        const double f_max = time_ft("fiv_ts_max_strict (2000根)", [](const std::vector<float>& v, int w) { return fiv_ts_max_strict(v, w); });

        std::printf("\n  加速比（fiv_ts / dsl，>1 表示 fiv_ts 更快）：\n");
        std::printf("    MA   : %.2fx\n", t_ma / f_ma);
        std::printf("    STD  : %.2fx\n", t_std / f_std);
        std::printf("    HHV  : %.2fx\n", t_hhv / f_max);
    }

    // ---------------- 5. STD 精度深挖（float32 相消） ----------------
    std::printf("\n=== 5. STD 精度：dsl 两遍 vs fiv_ts 锚点法（价格量级 1000~2000）===\n");
    {
        std::vector<float> px((size_t)n);
        float v = 1500.f;
        for (int i = 0; i < n; ++i) {
            v += ((float)((i * 53) % 100) / 100.f - 0.5f) * 6.f;   // 大价位小波动
            px[(size_t)i] = v;
        }
        std::vector<float> mine, theirs;
        RunDsl(OpsStd, px, W, mine);
        theirs = rolling_std(px, W, 1);

        // 用 double 算真值
        double max_rel = 0.0, max_rel_ft = 0.0;
        for (int i = W - 1; i < n; ++i) {
            double sum = 0.0;
            for (int k = 0; k < W; ++k) sum += px[(size_t)(i - k)];
            const double mean = sum / W;
            double sq = 0.0;
            for (int k = 0; k < W; ++k) { const double d = px[(size_t)(i - k)] - mean; sq += d * d; }
            const double truth = std::sqrt(sq / (W - 1));
            if (truth > 1e-9) {
                max_rel     = std::max(max_rel, std::fabs(mine[(size_t)i] - truth) / truth);
                max_rel_ft  = std::max(max_rel_ft, std::fabs(theirs[(size_t)i] - truth) / truth);
            }
        }
        std::printf("  dsl OpsStd          最大相对误差 = %.3e\n", max_rel);
        std::printf("  rolling_std  最大相对误差 = %.3e\n", max_rel_ft);
        Check("dsl STD 与 fiv_ts 精度一致（同内核）", max_rel == max_rel_ft);
    }

    std::printf("\n========================================\n");
    std::printf("通过 %d, 失败 %d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
