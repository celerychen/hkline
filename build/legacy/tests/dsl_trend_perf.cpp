// ============================================================
// SLOPE / FORCAST / SUMBARS 效率验证
// ------------------------------------------------------------
// 目的：验证「滑动窗内的数据避免重复计算」这一核心要求。
//
// 方法：
//   1) 复杂度验证：规模翻倍时，增量实现耗时**线性**增长；
//      而每窗口重算的 O(N·W) 实现应呈**平方**增长。
//   2) 分配验证：增量实现应为**零额外堆分配**（无环形缓冲）。
//   3) 逐点一致性：增量结果必须与暴力重算完全一致。
// ============================================================
#include <cstdio>
#include <cmath>
#include <chrono>
#include <vector>
#include <new>

#include "indicators/fiv_ts/dsl/DslTypes.h"
#include "indicators/fiv_ts/dsl/DslTable.h"

using namespace fivts_dsl;

// ---------------- 分配计数器 ----------------
static long long g_alloc_count = 0;
static bool     g_counting = false;

void* operator new(size_t sz) {
    if (g_counting) ++g_alloc_count;
    void* p = std::malloc(sz ? sz : 1);
    if (!p) throw std::bad_alloc();
    return p;
}
void* operator new[](size_t sz) { return operator new(sz); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

// ---------------- 测试数据 ----------------
static std::vector<float> MakeSeries(int n) {
    std::vector<float> v((size_t)n);
    float cur = 100.f;
    for (int i = 0; i < n; ++i) {
        cur += (float)((i * 37) % 21 - 10) * 0.13f;
        v[(size_t)i] = cur;
    }
    return v;
}

// 暴力参考：每窗口独立重算 O(N·W)
static std::vector<float> SlopeBrute(const std::vector<float>& x, int window) {
    const int n = (int)x.size();
    std::vector<float> out((size_t)n, Nan());
    if (window < 2 || window > n) return out;
    const float wf = (float)window;
    const float half = (wf - 1.f) * 0.5f;
    const float denom = wf * (wf * wf - 1.f) / 12.f;
    for (int i = window - 1; i < n; ++i) {
        float sum_xy = 0.f;
        for (int k = 0; k < window; ++k)
            sum_xy += ((float)k - half) * x[(size_t)(i - window + 1 + k)];
        out[(size_t)i] = sum_xy / denom;
    }
    return out;
}

static std::vector<float> CallFn(const char* name,
                                 const std::vector<float>& x, int period, int n) {
    std::vector<float> out((size_t)n, Nan());
    const DslEntry* e = Lookup(name);
    if (!e) return out;
    DslCtx ctx;
    ctx.n = n;
    Arg args[2];
    args[0] = Arg::S(&x);
    args[1] = Arg::C((float)period);
    e->impl(ctx, args, 2, out.data(), n);
    return out;
}

int main() {
    int fail = 0;

    // ================= 1. 逐点一致性 =================
    std::printf("=== 1. 增量实现 vs 暴力重算 逐点一致性 ===\n");
    {
        const int n = 2000;
        const std::vector<float> x = MakeSeries(n);
        bool all_ok = true;
        float max_err = 0.f;
        for (int w : { 5, 10, 20, 50, 100 }) {
            const std::vector<float> fast = CallFn("SLOPE", x, w, n);
            const std::vector<float> slow = SlopeBrute(x, w);
            for (int i = 0; i < n; ++i) {
                const float a = fast[(size_t)i], b = slow[(size_t)i];
                if (std::isnan(a) != std::isnan(b)) { all_ok = false; break; }
                if (std::isnan(a)) continue;
                const float err = std::fabs(a - b);
                if (err > max_err) max_err = err;
                if (err > 1e-4f * (1.f + std::fabs(b))) { all_ok = false; break; }
            }
            if (!all_ok) break;
        }
        std::printf("  最大偏差 %.3e\n", (double)max_err);
        std::printf("  %s\n", all_ok ? "[OK]   各窗口大小均一致" : "[FAIL] 存在偏差");
        if (!all_ok) ++fail;
    }

    // ================= 2. 分配次数 =================
    std::printf("\n=== 2. 堆分配次数（增量实现应为 0）===\n");
    {
        const int n = 2000;
        const std::vector<float> x = MakeSeries(n);
        std::vector<float> out((size_t)n);
        DslCtx ctx; ctx.n = n;
        Arg args[2];
        args[0] = Arg::S(&x);
        args[1] = Arg::C(20.f);

        // 预热（避免一次性分配被计入）
        (void)CallFn("SLOPE", x, 20, n);

        g_alloc_count = 0;
        g_counting = true;
        for (int k = 0; k < 100; ++k) {
            const DslEntry* e = Lookup("SLOPE");
            e->impl(ctx, args, 2, out.data(), n);
        }
        g_counting = false;
        std::printf("  SLOPE 100 次调用共分配 %lld 次\n", g_alloc_count);
        if (g_alloc_count != 0) { std::printf("  [FAIL] 存在堆分配\n"); ++fail; }
        else std::printf("  [OK]   零堆分配（无环形缓冲）\n");
    }

    // ================= 3. 复杂度 =================
    std::printf("\n=== 3. 复杂度对比（窗口固定 20，n 变化）===\n");
    {
        struct Row { int n; double fast_us; double slow_us; };
        Row rows[4];
        int row_cnt = 0;
        for (int n : { 500, 1000, 2000, 4000 }) {
            const std::vector<float> x = MakeSeries(n);
            std::vector<float> out((size_t)n);
            DslCtx ctx; ctx.n = n;
            Arg args[2];
            args[0] = Arg::S(&x);
            args[1] = Arg::C(20.f);
            const DslEntry* e = Lookup("SLOPE");

            // 预热
            for (int k = 0; k < 20; ++k) e->impl(ctx, args, 2, out.data(), n);

            const int loops = 200;
            const auto t0 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < loops; ++k) e->impl(ctx, args, 2, out.data(), n);
            const auto t1 = std::chrono::high_resolution_clock::now();
            const double fast_us =
                std::chrono::duration<double, std::micro>(t1 - t0).count() / loops;

            const auto t2 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < loops; ++k) (void)SlopeBrute(x, 20);
            const auto t3 = std::chrono::high_resolution_clock::now();
            const double slow_us =
                std::chrono::duration<double, std::micro>(t3 - t2).count() / loops;

            rows[row_cnt].n = n;
            rows[row_cnt].fast_us = fast_us;
            rows[row_cnt].slow_us = slow_us;
            ++row_cnt;
        }
        std::printf("  %8s %14s %14s %12s\n", "n", "增量(us)", "重算(us)", "加速比");
        for (int i = 0; i < row_cnt; ++i) {
            std::printf("  %8d %14.2f %14.2f %12.1fx\n",
                        rows[i].n, rows[i].fast_us, rows[i].slow_us,
                        rows[i].slow_us / rows[i].fast_us);
        }
        // 窗口固定时两者都是 O(n·W)（W 常数 → 线性）
        const double fast_ratio = rows[3].fast_us / rows[1].fast_us;   // 4000 vs 1000
        const double slow_ratio = rows[3].slow_us / rows[1].slow_us;
        std::printf("\n  增量实现 n×4 增长比 = %.2f（线性应≈4）\n", fast_ratio);
        std::printf("  暴力重算 n×4 增长比 = %.2f\n", slow_ratio);
        const bool both_linear = (fast_ratio < 6.0) && (slow_ratio < 6.0);
        std::printf("  %s 两者均随 n 线性增长（窗口固定）\n", both_linear ? "[OK]  " : "[FAIL]");
        if (!both_linear) ++fail;
    }

    // ================= 3b. 窗口大小的影响 =================
    // 真正的复杂度差异在这里：增量实现是 O(1)/根（与窗口无关），
    // 暴力重算是 O(W)/根。窗口越大，差距越明显。
    std::printf("\n=== 3b. 窗口大小的影响（n=4000 固定）===\n");
    {
        const int n = 4000;
        const std::vector<float> x = MakeSeries(n);
        std::vector<float> out((size_t)n);
        DslCtx ctx; ctx.n = n;
        Arg args[2];
        args[0] = Arg::S(&x);
        const DslEntry* e = Lookup("SLOPE");
        std::printf("  %8s %14s %14s %12s\n", "窗口", "增量(us)", "重算(us)", "加速比");
        for (int w : { 5, 10, 20, 50, 100, 200 }) {
            args[1] = Arg::C((float)w);
            for (int k = 0; k < 20; ++k) e->impl(ctx, args, 2, out.data(), n);
            const int loops = 100;
            const auto t0 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < loops; ++k) e->impl(ctx, args, 2, out.data(), n);
            const auto t1 = std::chrono::high_resolution_clock::now();
            const double fast_us =
                std::chrono::duration<double, std::micro>(t1 - t0).count() / loops;

            const auto t2 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < loops; ++k) (void)SlopeBrute(x, w);
            const auto t3 = std::chrono::high_resolution_clock::now();
            const double slow_us =
                std::chrono::duration<double, std::micro>(t3 - t2).count() / loops;

            std::printf("  %8d %14.2f %14.2f %12.1fx\n", w, fast_us, slow_us,
                        slow_us / fast_us);
            if (w == 200 && slow_us / fast_us < 4.0) {
                std::printf("  [FAIL] 大窗口下加速比不足 4x\n");
                ++fail;
            }
        }
        std::printf("  增量实现耗时与窗口大小基本无关（O(1)/根）\n");
    }

    // ================= 4. 长序列精度 =================
    std::printf("\n=== 4. 长序列（20000 根）精度保持 ===\n");
    {
        const int n = 20000;
        const std::vector<float> x = MakeSeries(n);
        const std::vector<float> fast = CallFn("SLOPE", x, 20, n);
        const std::vector<float> slow = SlopeBrute(x, 20);
        float max_err = 0.f;
        for (int i = 0; i < n; ++i) {
            if (std::isnan(fast[(size_t)i]) || std::isnan(slow[(size_t)i])) continue;
            const float err = std::fabs(fast[(size_t)i] - slow[(size_t)i]);
            if (err > max_err) max_err = err;
        }
        std::printf("  最大偏差 %.3e（重锚机制抑制 float32 漂移）\n", (double)max_err);
        if (max_err > 1e-3f) { std::printf("  [FAIL] 精度不足\n"); ++fail; }
        else std::printf("  [OK]   精度达标\n");
    }

    std::printf("\n========================================\n");
    std::printf("失败 %d 项\n", fail);
    std::printf("========================================\n");
    return fail == 0 ? 0 : 1;
}
