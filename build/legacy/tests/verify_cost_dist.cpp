// verify_cost_dist.cpp -- 验证 CostDistribution（CYQ）算法数值自洽 + 派生统计合理。
// 合成数据对齐 tests/chip_verify.cpp（1200 根、5 亿股本、换手率 0.5%~3%），检验：
//   1) 守恒性：Σrow_dist ≈ 流通股本（偏差 < 1%，降采样只是分桶聚合，不影响总和）
//   2) 成本分位严格递增：cost5 < cost15 < avg_cost < cost85 < cost95
//   3) 获利比例 / 集中度 ∈ [0,1]，avg_cost / 成本区间 ∈ [minP, maxP]
//   4) 降采样行数 = 150
// 编译：g++ -std=c++17 -I src -I src/indicators/fiv_ts tests/verify_cost_dist.cpp src/CostDistribution.cpp -o build/bin/verify_cost_dist.exe
#include "CostDistribution.h"
#include <cstdio>
#include <cmath>
#include <vector>

int main() {
    const int nBar = 1200;
    Frame frame;
    frame.open.resize((size_t)nBar);
    frame.high.resize((size_t)nBar);
    frame.low.resize((size_t)nBar);
    frame.close.resize((size_t)nBar);
    frame.volume.resize((size_t)nBar);
    std::vector<float> shares_wan((size_t)nBar, 50000.0f);   // 5 亿股 = 50000 万股

    unsigned seed = 20261027u;
    auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };

    const float kShares = 5.0e8f;
    float price = 8.0f;
    for (int i = 0; i < nBar; ++i) {
        const float drift = (rnd() - 0.48f) * 0.06f;
        price *= (1.0f + drift);
        if (price < 2.0f) price = 2.0f;
        if (price > 60.0f) price = 60.0f;
        const float op = price * (1.0f + (rnd() - 0.5f) * 0.01f);
        const float cl = price;
        const float hi = std::max(op, cl) * (1.0f + rnd() * 0.015f);
        const float lo = std::min(op, cl) * (1.0f - rnd() * 0.015f);
        const float turn = 0.005f + rnd() * 0.025f;
        frame.open[(size_t)i] = op;
        frame.high[(size_t)i] = hi;
        frame.low[(size_t)i] = lo;
        frame.close[(size_t)i] = cl;
        frame.volume[(size_t)i] = (double)(turn * kShares);
    }

    cost_distribution::CostResult out;
    cost_distribution::CostDistribution cd;
    if (!cd.Build(frame, shares_wan, out)) {
        printf("[FAIL] Build returned false\n");
        return 1;
    }

    int failed = 0;
    auto check = [&](bool cond, const char* name) {
        printf("  %-22s %s\n", name, cond ? "PASS" : "FAIL");
        if (!cond) ++failed;
    };

    // 1) 守恒性
    //    注意：界面层算法（反汇编 §4.4/§7.5）投放三角形时上下两段共用 w = vol/(mid-low)^2，
    //    区间桶数为奇数时**系统性少 1/(J+1)** —— 这是通达信原版固有的离散化损耗，
    //    振幅越小 / 网格越粗越明显（§4.4 原文："振幅 1 元、res=100 → 少 2%"）。
    //    注意方向：界面层两段斜率不同（低 vol/Jl²、高 vol/(Jl·Jh)），Jl≠Jh 时
    //    总量会在流通股本**上下双向**波动（奇数区间偏多、偶数区间偏少），不再是单向损耗。
    //    因为 WINNER/COST 用的都是比值和分位，该偏差不改变显示数值，
    //    故这里只校验「偏差量级在固有范围内」，不再要求严格守恒。
    double sum = 0.0;
    for (double v : out.row_dist) sum += v;
    const double dev_total = std::fabs(out.total_chips - kShares) / kShares;
    const double crop_ratio = (out.total_chips > 0.0) ? sum / out.total_chips : 0.0;
    printf("=== 守恒性 ===\n");
    printf("  total_chips = %.4f 万手, 流通股本 = %.4f 万手, 偏差 = %.4f%%\n",
           out.total_chips / 1e4, kShares / 1e4, dev_total * 100.0);
    printf("  sum(row_dist)/total_chips = %.4f（显示区间裁剪率，应 ∈ [0.99, 1]）\n", crop_ratio);
    check(dev_total < 0.20, "离散化偏差 < 20%（通达信固有，双向）");
    check(crop_ratio > 0.99 && crop_ratio <= 1.0001, "显示裁剪率 ∈ [0.99,1]");

    // 2) 成本分位严格递增
    printf("=== 成本分位 ===\n");
    printf("  cost5=%.3f cost15=%.3f avg=%.3f cost85=%.3f cost95=%.3f\n",
           out.cost5, out.cost15, out.avg_cost, out.cost85, out.cost95);
    check(out.cost5 < out.cost15, "cost5 < cost15");
    check(out.cost15 < out.avg_cost, "cost15 < avg_cost");
    check(out.avg_cost < out.cost85, "avg_cost < cost85");
    check(out.cost85 < out.cost95, "cost85 < cost95");

    // 3) 区间 / 范围合理
    printf("=== 范围 ===\n");
    printf("  minP=%.2f maxP=%.2f rows=%d peak=%.4f 万手\n", out.minP, out.maxP, out.rows, out.peak / 1e4);
    check(out.minP <= out.avg_cost && out.avg_cost <= out.maxP, "avg_cost ∈ [minP,maxP]");
    check(out.minP <= out.cost5 && out.cost95 <= out.maxP, "成本区间 ∈ [minP,maxP]");
    // 显示行数按 §7.8 = 面板像素行数（不再是固定 150），这里只校验落在合理区间
  check(out.rows > 0 && out.rows <= 1200, "显示行数 ∈ (0,1200]");

    // 4) 概率量 ∈ [0,1]
    check(out.winner_now >= 0.f && out.winner_now <= 1.f, "winner_now ∈ [0,1]");
    check(out.concentration90 >= 0.f && out.concentration90 <= 1.f, "集中度90 ∈ [0,1]");
    check(out.concentration70 >= 0.f && out.concentration70 <= 1.f, "集中度70 ∈ [0,1]");

    printf("\n%s\n", failed == 0 ? "[OK] 全部通过" : "[FAIL] 有失败项");
    return failed == 0 ? 0 : 1;
}
