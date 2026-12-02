// cost_compare.cpp -- 与通达信筹码统计逐项对照（次新股/任意标的）
// 编译：g++ -std=c++17 -O2 -static-libstdc++ -static-libgcc -I src -I src/indicators/fiv_ts \
//   tests/cost_compare.cpp src/TdxDayLoader.cpp src/CapitalStore.cpp src/Blowfish.cpp \
//   src/CostDistribution.cpp -o build/bin/cost_compare.exe
#include "TdxDayLoader.h"
#include "CapitalStore.h"
#include "CostDistribution.h"
#include "KLineData.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::string vipdoc = (argc > 1) ? argv[1] : "C:/new_tdx64/vipdoc";
    const std::string db     = (argc > 2) ? argv[2] : "C:/new_tdx64_reversed/database";
    const std::string gbbq   = (argc > 3) ? argv[3] : "C:/new_tdx64/T0002/hq_cache/gbbq";
    const std::string symbol = (argc > 4) ? argv[4] : "sh688836";
    const int as_of = (argc > 5) ? atoi(argv[5]) : 1;

    capital_store::Initialize(db, gbbq);
    if (!capital_store::IsReady()) { printf("[FAIL] capital store not ready\n"); return 1; }

    KLineSeries bars;
    if (!tdx_day::LoadByCode(vipdoc, symbol, bars) || bars.empty()) {
        printf("[FAIL] load %s\n", symbol.c_str()); return 1;
    }
    Frame frame = BuildFrame(bars);

    std::vector<int64_t> days(frame.date.size(), 0);
    for (size_t i = 0; i < frame.date.size(); ++i) {
        int y = 0, m = 0, d = 0;
        if (sscanf(frame.date[i].c_str(), "%d-%d-%d", &y, &m, &d) == 3)
            days[i] = (int64_t)y * 10000 + m * 100 + d;
    }
    std::vector<float> shares;
    capital_store::FillShares(symbol, days, shares);

    printf("symbol=%s bars=%d as_of=%d\n", symbol.c_str(), (int)frame.close.size(), as_of);
    printf("\n--- 逐日原始数据（前 6 根）---\n");
    printf("%-12s %8s %8s %8s %8s %16s %14s %8s\n",
           "date", "open", "high", "low", "close", "volume(股)", "流通股本(万股)", "换手%");
    for (int i = 0; i < (int)frame.close.size() && i <= as_of + 3 && i < 6; ++i) {
        const double h = (shares[(size_t)i] > 0.f)
                             ? frame.volume[(size_t)i] / ((double)shares[(size_t)i] * 10000.0) * 100.0
                             : -1.0;
        printf("%-12s %8.2f %8.2f %8.2f %8.2f %16.0f %14.2f %8.3f\n",
               frame.date[(size_t)i].c_str(), frame.open[(size_t)i], frame.high[(size_t)i],
               frame.low[(size_t)i], frame.close[(size_t)i], frame.volume[(size_t)i],
               shares[(size_t)i], h);
    }

    cost_distribution::CostDistribution cd;
    cost_distribution::CostResult out;
    if (!cd.Build(frame, shares, out, as_of)) {
        printf("\n[FAIL] Build failed\n"); return 1;
    }

    printf("\n--- 本实现 (as_of=%d) ---\n", as_of);
    printf("avg_cost   = %.2f\n", out.avg_cost);
    printf("cost5/95   = %.2f ~ %.2f   (90%% 成本区间)\n", out.cost5, out.cost95);
    printf("cost15/85  = %.2f ~ %.2f   (70%% 成本区间)\n", out.cost15, out.cost85);
    printf("conc90     = %.2f%%   conc70 = %.2f%%\n",
           out.concentration90 * 100.f, out.concentration70 * 100.f);
    printf("winner@close(%.2f) = %.2f%%   winner@714.24 = %.2f%%\n",
           out.as_of_close, out.winner_now * 100.f, cd.WinnerAt(714.24f) * 100.f);
    printf("display    = %.2f ~ %.2f  rows=%d  total_chips=%.0f 股\n",
           out.minP, out.maxP, out.rows, out.total_chips);

    printf("\n--- 通达信参考（用户提供）---\n");
    printf("平均成本   = 856.92\n");
    printf("90%%成本    = 709.29 ~ 1034.52   集中 29.6%%\n");
    printf("70%%成本    = 727.05 ~ 986.79    集中 23.6%%\n");
    printf("获利比例   = 714.24 处获利盘 7.3%%\n");

    printf("\n--- 差异 ---\n");
    printf("avg 差      = %+.2f (%.2f%%)\n", out.avg_cost - 856.92f,
           (out.avg_cost - 856.92f) / 856.92f * 100.f);
    printf("c5  差      = %+.2f   c95 差 = %+.2f\n", out.cost5 - 709.29f, out.cost95 - 1034.52f);
    printf("c15 差      = %+.2f   c85 差 = %+.2f\n", out.cost15 - 727.05f, out.cost85 - 986.79f);
    printf("winner 差   = %+.2f%% (本实现@714.24 vs 通达信 7.3%%)\n",
           cd.WinnerAt(714.24f) * 100.f - 7.3f);

    // 集中度分母两种候选，供与通达信核对（次新股两者相同，老票会差很多）
    {
        float hhv448 = 0.f, hhv_all = 0.f;
        for (int i = std::max(0, as_of - 448 + 1); i <= as_of; ++i)
            hhv448 = std::max(hhv448, frame.high[(size_t)i]);
        for (int i = 0; i <= as_of; ++i) hhv_all = std::max(hhv_all, frame.high[(size_t)i]);
        const float cost100 = out.maxP;   // 分布最高端（≈全历史最高价）
        printf("\n--- 集中度分母候选 ---\n");
        printf("HHV(H,448) = %.2f  → conc90 = %.2f%%  conc70 = %.2f%%\n", hhv448,
               (out.cost95 - out.cost5) / hhv448 * 100.f,
               (out.cost85 - out.cost15) / hhv448 * 100.f);
        printf("COST(100)  = %.2f  → conc90 = %.2f%%  conc70 = %.2f%%\n", out.maxP,
               (out.cost95 - out.cost5) / cost100 * 100.f,
               (out.cost85 - out.cost15) / cost100 * 100.f);
        printf("HHV(历史)  = %.2f  → conc90 = %.2f%%  conc70 = %.2f%%\n", hhv_all,
               (out.cost95 - out.cost5) / hhv_all * 100.f,
               (out.cost85 - out.cost15) / hhv_all * 100.f);
        printf("(U+L) 大智慧 → conc90 = %.2f%%  conc70 = %.2f%%\n",
               (out.cost95 - out.cost5) / (out.cost95 + out.cost5) * 100.f,
               (out.cost85 - out.cost15) / (out.cost85 + out.cost15) * 100.f);
    }
    return 0;
}
