// ============================================================
// 决定性实测：fiv_ts 的 5 个窗口内核遇 NaN 的真实行为
// ------------------------------------------------------------
// 目的：核实"fiv_ts 内核遇 NaN 会污染整条序列"这个说法是否成立。
// 方法：构造 20 根序列，在第 10 根（以及第 0 根）放 NaN，
//       逐个内核输出前若干点，观察 NaN 之后是否还有有效值。
// ============================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

#include "indicators/fiv_ts/common.hpp"
#include "indicators/fiv_ts/fiv_ts_max.h"
#include "indicators/fiv_ts/fiv_ts_min.h"

static void DumpLine(const char* label, const std::vector<float>& v, size_t from, size_t to) {
    std::printf("  %-22s ", label);
    for (size_t i = from; i < to && i < v.size(); ++i) {
        if (std::isnan(v[i])) std::printf(" NaN");
        else                std::printf(" %6.3f", v[i]);
    }
    std::printf("\n");
}

static void Show(const char* title, std::vector<float> x, int p) {
    std::printf("\n=== %s（窗口 p=%d，NaN 在下标 %d）===\n", title, p,
                [&]{ for (size_t i = 0; i < x.size(); ++i) if (std::isnan(x[i])) return (int)i; return -1; }());

    std::vector<float> v;
    v = sma(x, p);              DumpLine("sma(x,p)", v, 0, 20);
    v = sma_strict(x, p);       DumpLine("sma_strict(x,p)", v, 0, 20);
    v = ema(x, p);              DumpLine("ema(x,p)", v, 0, 20);
    v = rolling_std(x, p, 1);   DumpLine("rolling_std(x,p,1)", v, 0, 20);
    v = fiv_ts_max(x, p);       DumpLine("fiv_ts_max(x,p)", v, 0, 20);
    v = fiv_ts_max_strict(x,p); DumpLine("fiv_ts_max_strict", v, 0, 20);
    v = fiv_ts_min(x, p);       DumpLine("fiv_ts_min(x,p)", v, 0, 20);
    v = fiv_ts_min_strict(x,p); DumpLine("fiv_ts_min_strict", v, 0, 20);

    // 统计：NaN 之后还有多少有效值
    auto count_valid_after = [&](const std::vector<float>& r, int nan_at) {
        int c = 0;
        for (size_t i = (size_t)nan_at + 1; i < r.size(); ++i) if (!std::isnan(r[i])) ++c;
        return c;
    };
    int nan_at = -1;
    for (size_t i = 0; i < x.size(); ++i) if (std::isnan(x[i])) { nan_at = (int)i; break; }
    std::printf("  >> NaN 之后仍有效的点数（共 %d 根待观察）：\n", (int)x.size() - nan_at - 1);
    v = sma(x, p);              std::printf("     sma              : %d\n", count_valid_after(v, nan_at));
    v = ema(x, p);              std::printf("     ema              : %d\n", count_valid_after(v, nan_at));
    v = rolling_std(x, p, 1);   std::printf("     rolling_std      : %d\n", count_valid_after(v, nan_at));
    v = fiv_ts_max(x, p);       std::printf("     fiv_ts_max       : %d\n", count_valid_after(v, nan_at));
    v = fiv_ts_max_strict(x,p); std::printf("     fiv_ts_max_strict: %d\n", count_valid_after(v, nan_at));
}

int main() {
    // 情形 A：中间有 NaN（第 10 根）
    {
        std::vector<float> x(20);
        for (int i = 0; i < 20; ++i) x[(size_t)i] = 10.f + (float)i;
        x[10] = std::nanf("");
        Show("情形A：第 10 根为 NaN", x, 5);
    }
    // 情形 B：开头有 NaN（第 0 根）—— REF(C,1) 在首根的典型形态
    {
        std::vector<float> x(20);
        for (int i = 0; i < 20; ++i) x[(size_t)i] = 10.f + (float)i;
        x[0] = std::nanf("");
        Show("情形B：第 0 根为 NaN（REF(C,1) 形态）", x, 5);
    }
    return 0;
}
