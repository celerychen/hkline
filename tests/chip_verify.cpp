// chip_verify.cpp -- 验证从 TCalc64.dll 还原出的筹码分布算法是否数值自洽。
// 编译: gcc -O2 -std=c++17 chip_verify.cpp -o chip_verify.exe -lstdc++
//
// 注意: 分布数组 dist 必须用 double。这不是随意选择 —— 通达信原版就是 double[]，
//       且逐 bar 连乘 (1-h) 在 float 下会明显失真。

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>

struct KLine {
    float open, high, low, close, amount, volume;
};

struct ChipDistribution {
    float res = 100.f;
    int   lo = 0;
    int   n = 0;
    float minP = 0.f, maxP = 0.f;
    std::vector<double> dist;

    bool Build(const std::vector<KLine>& bars, const std::vector<float>& capital)
    {
        const int nBar = (int)bars.size();
        float loP = 1e30f, hiP = -1e30f;
        for (int i = 0; i < nBar; ++i) {
            loP = std::min(loP, bars[i].low);
            hiP = std::max(hiP, bars[i].high);
        }
        if (loP > 10000.f || hiP > 10000.f) return false;

        res = (hiP > 1000.f || (hiP > 500.f && hiP - loP > 400.f)) ? 10.f : 100.f;

        const int hi = (int)(res * hiP - 1.0 + 0.503);
        lo = (int)(res * loP + 1.0 + 0.503);
        n = hi - lo + 1;
        if (n <= 0) return false;
        minP = loP; maxP = hiP;

        int start = 0;
        if ((long long)n * nBar > 50000000LL)
            start = std::max(0, nBar - (int)(50000000LL / n));

        dist.assign(n, 0.0);
        std::vector<double> delta(n);

        auto bucket = [&](float price) {
            int b = (int)(res * price + 0.503f) - lo;
            return std::min(std::max(b, 0), n - 1);
        };

        for (int i = start; i < nBar; ++i) {
            const double cap = capital[i];
            if (cap <= 1e-5) continue;
            const double h = bars[i].volume / cap;

            for (int k = 0; k < n; ++k) dist[k] *= (1.0 - h);

            const int bLow = bucket(bars[i].low);
            const int bHigh = bucket(bars[i].high);
            const int bMid = (int)((double)(bHigh + bLow) * 0.5 + 0.503);

            std::fill(delta.begin(), delta.end(), 0.0);
            if (bMid == bLow || bMid == bHigh) {
                delta[bMid] = bars[i].volume;
            } else {
                const double half = (double)(bMid - bLow);
                const double w = bars[i].volume / (half * half);
                // 第一段 [low, mid) 不含中点，第二段 [mid, high] 含中点 —— 与反编译一致
                for (int k = bLow; k < bMid; ++k)  delta[k] += (k - bLow) * w;
                for (int k = bMid; k <= bHigh; ++k) delta[k] += (bHigh - k) * w;
            }
            for (int k = 0; k < n; ++k) dist[k] += delta[k];
        }
        return true;
    }

    double Total() const {
        double t = 0.0;
        for (int k = 0; k < n; ++k) t += dist[k];
        return t;
    }

    // 修正版：pB 用 res 而不是硬编码 100（通达信原版此处有偏差，见文档 §10.4）
    double Winner(float price) const {
        const int pb = std::min(std::max((int)(res * price + 0.503f) - lo, 0), n - 1);
        const double total = Total();
        if (total <= 1e-5) return 0.0;
        double acc = 0.0;
        for (int k = 0; k <= pb; ++k) acc += dist[k];
        return acc / total;
    }

    float Cost(double percent) const {
        const double target = percent / 100.0;
        if (target < 1e-5 || target > 1.00001) return 0.f;
        const double total = Total();
        if (total <= 1e-5) return 0.f;
        double acc = 0.0;
        for (int k = 0; k < n; ++k) {
            acc += dist[k];
            if (total * target - 1e-5 < acc)
                return (float)(minP + (maxP - minP) * k / (double)n);
        }
        return maxP;
    }

    int PeakBucket() const {
        int best = 0;
        for (int k = 1; k < n; ++k) if (dist[k] > dist[best]) best = k;
        return best;
    }
};

int main()
{
    // --- 合成数据：1200 根日线，价格 8 元起随机游走，换手率 0.5%~3% ---
    std::vector<KLine> bars;
    std::vector<float> capital;

    unsigned seed = 20261027u;
    auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };

    const float kShares = 5.0e8f;   // 流通股本 5 亿股
    float price = 8.0f;

    for (int i = 0; i < 1200; ++i) {
        const float drift = (rnd() - 0.48f) * 0.06f;
        price *= (1.0f + drift);
        if (price < 2.0f) price = 2.0f;
        if (price > 60.0f) price = 60.0f;

        const float open = price * (1.0f + (rnd() - 0.5f) * 0.01f);
        const float close = price;
        const float high = std::max(open, close) * (1.0f + rnd() * 0.015f);
        const float low = std::min(open, close) * (1.0f - rnd() * 0.015f);
        const float turn = 0.005f + rnd() * 0.025f;         // 换手率 0.5%~3%
        const float volume = turn * kShares;

        KLine bar;
        bar.open = open; bar.high = high; bar.low = low; bar.close = close;
        bar.amount = volume * close;
        bar.volume = volume;
        bars.push_back(bar);
        capital.push_back(kShares);
    }

    ChipDistribution cd;
    if (!cd.Build(bars, capital)) { printf("BUILD FAILED\n"); return 1; }

    const double total = cd.Total();
    const float last = bars.back().close;

    printf("=== 分布参数 ===\n");
    printf("bars            = %d\n", (int)bars.size());
    printf("price range     = %.2f ~ %.2f\n", cd.minP, cd.maxP);
    printf("resolution      = %.0f  (桶宽 %.4f 元)\n", cd.res, 1.0 / cd.res);
    printf("buckets         = %d\n", cd.n);
    printf("bucket ops      = %.2f M  (上限 50M)\n",
           (double)cd.n * bars.size() / 1e6);

    printf("\n=== 守恒性检查 ===\n");
    printf("sum(dist)       = %.4f 万手\n", total / 1e4);
    printf("流通股本        = %.4f 万手\n", kShares / 1e4);
    printf("偏差            = %.2f %%\n", (total - kShares) / kShares * 100.0);

    printf("\n=== WINNER 单调性 ===\n");
    double prev = -1.0; bool mono = true;
    for (float p = 2.0f; p < 62.0f; p += 5.0f) {
        const double w = cd.Winner(p);
        if (w < prev - 1e-9) mono = false;
        prev = w;
        printf("  WINNER(%6.2f) = %.6f\n", p, w);
    }
    printf("单调递增        = %s\n", mono ? "PASS" : "FAIL");

    const double wc = cd.Winner(last);
    printf("WINNER(close=%.2f) = %.4f   (获利盘 %.2f%%)\n", last, wc, wc * 100.0);

    printf("\n=== COST 分位 ===\n");
    printf("  COST(5)   = %.3f\n", cd.Cost(5));
    printf("  COST(50)  = %.3f\n", cd.Cost(50));
    printf("  COST(95)  = %.3f\n", cd.Cost(95));
    const float c5 = cd.Cost(5), c95 = cd.Cost(95);
    printf("  90%% 集中度 = %.2f %%\n", (c95 - c5) / (c95 + c5) * 100.0);

    printf("\n=== 筹码峰形状（左侧为低价，长度按持仓量） ===\n");
    double dmax = 0.0;
    for (int k = 0; k < cd.n; ++k) dmax = std::max(dmax, cd.dist[k]);
    const int rows = 34;
    for (int r = 0; r < rows; ++r) {
        const int k = (int)((double)r / (rows - 1) * (cd.n - 1));
        const float px = cd.minP + (cd.maxP - cd.minP) * (float)r / (rows - 1);
        const int len = (int)(cd.dist[k] / dmax * 56.0 + (cd.dist[k] > 0 ? 1 : 0));
        printf("  %7.2f |%-56s|%s\n",
               px,
               std::string(len, '#').c_str(),
               (px >= last ? "" : "  <= 获利"));
    }

    return 0;
}
