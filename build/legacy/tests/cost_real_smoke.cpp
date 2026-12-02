// cost_real_smoke.cpp -- 真实数据端到端冒烟：加载 sh600000 真实日线 + database/capital.bin，
// 跑 CostDistribution，确认真实逐日流通股本被吃进算法、派生统计合理。
// 编译：g++ -std=c++17 -O2 -static-libstdc++ -static-libgcc -I src -I src/indicators/fiv_ts \
//   tests/cost_real_smoke.cpp src/TdxDayLoader.cpp src/CapitalStore.cpp src/Blowfish.cpp \
//   src/CostDistribution.cpp -o build/bin/cost_real_smoke.exe
#include "TdxDayLoader.h"
#include "CapitalStore.h"
#include "CostDistribution.h"
#include "KLineData.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::string vipdoc = (argc > 1) ? argv[1] : "C:/new_tdx64/vipdoc";
    const std::string db     = (argc > 2) ? argv[2] : "C:/new_tdx64_reversed/database";
    const std::string gbbq   = (argc > 3) ? argv[3] : "C:/new_tdx64/T0002/hq_cache/gbbq";
    const std::string symbol = (argc > 4) ? argv[4] : "sh600000";

    capital_store::Initialize(db, gbbq);
    if (!capital_store::IsReady()) { printf("[FAIL] capital store not ready\n"); return 1; }
    printf("capital message: %s\n", capital_store::GetStats().message.c_str());

    KLineSeries bars;
    if (!tdx_day::LoadByCode(vipdoc, symbol, bars)) { printf("[FAIL] load %s failed\n", symbol.c_str()); return 1; }
    if (bars.empty()) { printf("[FAIL] empty bars\n"); return 1; }
    printf("symbol=%s bars=%d\n", symbol.c_str(), (int)bars.size());

    Frame frame = BuildFrame(bars);

    std::vector<int64_t> days(frame.date.size(), 0);
    for (size_t i = 0; i < frame.date.size(); ++i) {
        int y = 0, m = 0, d = 0;
        if (sscanf(frame.date[i].c_str(), "%d-%d-%d", &y, &m, &d) == 3)
            days[i] = (int64_t)y * 10000 + m * 100 + d;
    }
    std::vector<float> shares;
    capital_store::FillShares(symbol, days, shares);
    int npos = 0;
    for (float s : shares) if (s > 0) ++npos;
    printf("shares nonzero = %d / %d (%.1f%%)\n", npos, (int)shares.size(),
           100.0 * npos / (shares.empty() ? 1 : shares.size()));

    cost_distribution::CostResult out;
    cost_distribution::CostDistribution cd;
    if (!cd.Build(frame, shares, out)) { printf("[FAIL] build failed\n"); return 1; }

    int failed = 0;
    auto chk = [&](bool c, const char* n) { printf("  %-18s %s\n", n, c ? "PASS" : "FAIL"); if (!c) ++failed; };
    printf("=== 真实股本接入检查 ===\n");
    chk(npos > 0, "股本数据非空");
    chk(out.avg_cost > 0.f && out.avg_cost < 10000.f, "avg_cost 合理");
    chk(out.winner_now >= 0.f && out.winner_now <= 1.f, "winner ∈ [0,1]");
    chk(out.cost5 <= out.cost15 && out.cost15 <= out.avg_cost &&
        out.avg_cost <= out.cost85 && out.cost85 <= out.cost95, "成本分位递增");
    chk(out.cost5 >= out.minP - 1e-3f && out.cost95 <= out.maxP + 1e-3f, "成本区间覆盖 [minP,maxP]");
    printf("  avg=%.2f winner=%.3f c5=%.2f c15=%.2f c85=%.2f c95=%.2f conc90=%.3f conc70=%.3f\n",
           out.avg_cost, out.winner_now, out.cost5, out.cost15, out.cost85, out.cost95,
           out.concentration90, out.concentration70);
    printf("\n%s\n", failed == 0 ? "[OK] 真实股本接入冒烟通过" : "[FAIL] 有失败项");
    return failed == 0 ? 0 : 1;
}
