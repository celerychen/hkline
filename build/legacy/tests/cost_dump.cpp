// cost_dump.cpp -- 筹码分布诊断 + 可视化数据导出
//   1) 打印每个 as_of 的统计/稀疏度/ASCII 直方图（肉眼先看一眼）
//   2) 导出 build/out/cost_dump.json 供 make_cost_html.py 画图查看
// 编译：g++ -std=c++17 -O2 -static-libstdc++ -static-libgcc -I src -I src/indicators/fiv_ts \
//   tests/cost_dump.cpp src/TdxDayLoader.cpp src/CapitalStore.cpp src/Blowfish.cpp \
//   src/CostDistribution.cpp -o build/bin/cost_dump.exe
#include "TdxDayLoader.h"
#include "CapitalStore.h"
#include "CostDistribution.h"
#include "KLineData.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

static std::vector<float> MakeShares(const Frame& frame, const std::string& symbol) {
    std::vector<int64_t> days(frame.date.size(), 0);
    for (size_t i = 0; i < frame.date.size(); ++i) {
        int y = 0, m = 0, d = 0;
        if (sscanf(frame.date[i].c_str(), "%d-%d-%d", &y, &m, &d) == 3)
            days[i] = (int64_t)y * 10000 + m * 100 + d;
    }
    std::vector<float> shares;
    capital_store::FillShares(symbol, days, shares);
    return shares;
}

struct CaseOut {
    const char* tag;
    int as_of;
    cost_distribution::CostResult r;
};

static void PrintOne(const Frame& frame, const CaseOut& c) {
    const cost_distribution::CostResult& o = c.r;
    printf("\n========== %s  as_of=%d  date=%s ==========\n", c.tag, c.as_of,
           frame.date[(size_t)c.as_of].c_str());
    printf("bars_used=%d  rows=%d  display=[%.2f, %.2f]  span=%.2f  peak=%.4g\n",
           c.as_of + 1, o.rows, o.minP, o.maxP, o.maxP - o.minP, o.peak);
    printf("last_close=%.2f  avg=%.2f winner=%.3f c5=%.2f c15=%.2f c85=%.2f c95=%.2f conc90=%.3f\n",
           o.as_of_close, o.avg_cost, o.winner_now, o.cost5, o.cost15, o.cost85, o.cost95,
           o.concentration90);

    double total = 0.0;
    int tiny = 0;
    for (int r = 0; r < o.rows; ++r) {
        total += o.row_dist[(size_t)r];
        if (o.peak > 0 && o.row_dist[(size_t)r] < o.peak * 0.01) ++tiny;
    }
    std::vector<double> sorted = o.row_dist;
    std::sort(sorted.begin(), sorted.end(), std::greater<double>());
    double acc = 0; int eff = 0;
    for (double v : sorted) { acc += v; ++eff; if (acc >= total * 0.99) break; }
    printf(">> tiny_rows(<1%%peak)=%d/%d  eff_rows(99%%筹码)=%d  (占比 %.0f%% 的行承载 99%% 筹码)\n",
           tiny, o.rows, eff, 100.0 * eff / o.rows);

    printf("---- histogram (top price -> bottom) ----\n");
    for (int r = o.rows - 1; r >= 0; --r) {
        double frac = o.peak > 0 ? o.row_dist[(size_t)r] / o.peak : 0.0;
        int wbar = (int)(frac * 56.0 + 0.5);
        char bar[64]; memset(bar, '#', (size_t)wbar); bar[wbar] = 0;
        printf("%7.2f |%-56s|%s\n", o.row_price[(size_t)r], bar,
               (o.as_of_close > 0 && fabs(o.row_price[(size_t)r] - o.as_of_close) <
                (o.maxP - o.minP) / o.rows) ? " <==" : "");
    }
}

static void WriteCase(FILE* fp, const Frame& frame, const CaseOut& c) {
    const cost_distribution::CostResult& o = c.r;
    fprintf(fp, "{\"tag\":\"%s\",\"as_of\":%d,\"date\":\"%s\",\"close\":%.3f,"
                "\"avg\":%.3f,\"winner\":%.4f,\"c5\":%.3f,\"c95\":%.3f,"
                "\"c15\":%.3f,\"c85\":%.3f,\"conc90\":%.4f,\"conc70\":%.4f,"
                "\"minP\":%.3f,\"maxP\":%.3f,\"rows\":[",
            c.tag, c.as_of, frame.date[(size_t)c.as_of].c_str(), o.as_of_close,
            o.avg_cost, o.winner_now, o.cost5, o.cost95, o.cost15, o.cost85,
            o.concentration90, o.concentration70, o.minP, o.maxP);
    for (int r = 0; r < o.rows; ++r) {
        if (r) fprintf(fp, ",");
        fprintf(fp, "[%.3f,%.6g]", o.row_price[(size_t)r], o.row_dist[(size_t)r]);
    }
    fprintf(fp, "]}");
}

static void WriteJson(const Frame& frame, const std::vector<CaseOut>& cases,
                      const CaseOut& vis_case, float vis_lo, float vis_hi, const char* path) {
    FILE* fp = fopen(path, "wb");
    if (!fp) { printf("[WARN] cannot write %s\n", path); return; }
    const int n = (int)frame.close.size();
    const int stride = std::max(1, n / 1500);
    fprintf(fp, "{\n\"bars\":%d,\n\"vis120\":[%.3f,%.3f],\n\"price\":[", n, vis_lo, vis_hi);
    bool first = true;
    for (int i = 0; i < n; i += stride) {
        if (!first) fprintf(fp, ",");
        first = false;
        fprintf(fp, "[%d,%.3f]", i, frame.close[(size_t)i]);
    }
    if ((n - 1) % stride != 0) fprintf(fp, ",[%d,%.3f]", n - 1, frame.close[(size_t)(n - 1)]);
    fprintf(fp, "],\n\"cases\":[");
    for (size_t ci = 0; ci < cases.size(); ++ci) {
        if (ci) fprintf(fp, ",");
        fprintf(fp, "\n");
        WriteCase(fp, frame, cases[ci]);
    }
    fprintf(fp, "],\n\"vis_case\":");
    WriteCase(fp, frame, vis_case);
    fprintf(fp, "\n}\n");
    fclose(fp);
    printf("\n[OK] json -> %s\n", path);
}

int main(int argc, char** argv) {
    const std::string vipdoc = (argc > 1) ? argv[1] : "C:/new_tdx64/vipdoc";
    const std::string db     = (argc > 2) ? argv[2] : "C:/new_tdx64_reversed/database";
    const std::string gbbq   = (argc > 3) ? argv[3] : "C:/new_tdx64/T0002/hq_cache/gbbq";
    const std::string symbol = (argc > 4) ? argv[4] : "sh600000";
    const std::string outjson = (argc > 5) ? argv[5] : "build/out/cost_dump.json";

    capital_store::Initialize(db, gbbq);
    if (!capital_store::IsReady()) { printf("[FAIL] capital store not ready\n"); return 1; }

    KLineSeries bars;
    if (!tdx_day::LoadByCode(vipdoc, symbol, bars) || bars.empty()) {
        printf("[FAIL] load %s\n", symbol.c_str()); return 1;
    }
    Frame frame = BuildFrame(bars);
    std::vector<float> shares = MakeShares(frame, symbol);
    printf("symbol=%s bars=%d\n", symbol.c_str(), (int)frame.close.size());

    const int n = (int)frame.close.size();
    std::vector<CaseOut> cases;
    cases.push_back({ "LAST",      n - 1,        {} });
    cases.push_back({ "70%history", (int)(n * 0.7) - 1, {} });
    cases.push_back({ "50%history", n / 2 - 1,   {} });
    cases.push_back({ "30%history", (int)(n * 0.3) - 1, {} });

    for (auto& c : cases) {
        cost_distribution::CostDistribution cd;
        if (!cd.Build(frame, shares, c.r, c.as_of)) { printf("[FAIL] build %s\n", c.tag); return 1; }
        PrintOne(frame, c);
    }

    // 复现 kline.exe 默认视图（ShowLastBars(120)）的采样：
    // 可见价格轴 = 最后 120 根 high/low 再 pad 6%（与 ChartView::kPricePadRatio 一致）
    float tlo = 1e30f, thi = -1e30f;
    for (int i = std::max(0, n - 120); i < n; ++i) {
        tlo = std::min(tlo, frame.low[(size_t)i]);
        thi = std::max(thi, frame.high[(size_t)i]);
    }
    const float pad = (thi - tlo) * 0.06f;
    const float vis_lo = tlo - pad, vis_hi = thi + pad;

    CaseOut vis_case{ "LAST_VIS", n - 1, {} };
    if (!cost_distribution::CostDistribution().Build(frame, shares, vis_case.r, n - 1, vis_lo, vis_hi)) {
        printf("[FAIL] build LAST_VIS\n"); return 1;
    }
    PrintOne(frame, vis_case);

    WriteJson(frame, cases, vis_case, vis_lo, vis_hi, outjson.c_str());

    // 重建耗时基准：筹码在鼠标移动/缩放时都会重算，必须 <1ms 才不卡
    {
        using clock = std::chrono::high_resolution_clock;
        const int iters = 60;
        auto t0 = clock::now();
        for (int k = 0; k < iters; ++k) {
            CaseOut tmp{ "bench", n - 1 - k * 5, {} };
            cost_distribution::CostDistribution().Build(frame, shares, tmp.r, tmp.as_of,
                                                        vis_lo, vis_hi);
        }
        auto t1 = clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / iters;
        printf("\n[bench] rebuild avg = %.3f ms (n_=%d bins, %d iters)\n", ms, 0, iters);
    }
    return 0;
}
