// RPS 纯计算内核：N 日涨幅 + 横截面 average 百分位排名。
// 严格对齐 Python：rps_rank.py / return_cache.py::_compute_returns_from_closes。
#include "fiv_ts_rps.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace fivts_rps {

const int kNList[] = {1, 3, 5, 10, 20, 30, 60, 100, 120, 240};
const int kNCount = sizeof(kNList) / sizeof(kNList[0]);

std::vector<std::vector<double>> ComputeReturns(const std::vector<float>& closes) {
    const size_t n = closes.size();
    std::vector<std::vector<double>> out(n, std::vector<double>(kNCount, NAN));
    for (int k = 0; k < kNCount; ++k) {
        const int N = kNList[k];
        if (N <= 0 || (size_t)N >= n) continue;   // 历史不足整列 NaN
        for (size_t i = (size_t)N; i < n; ++i) {
            const double prev = closes[i - (size_t)N];
            if (prev == 0.0) continue;
            out[i][(size_t)k] = (double)closes[i] / prev - 1.0;
        }
    }
    return out;
}

std::vector<std::vector<float>> RankRowsPct(const std::vector<std::vector<double>>& M) {
    const size_t rows = M.size();
    if (rows == 0) return {};
    const size_t cols = M[0].size();
    std::vector<std::vector<float>> out(rows, std::vector<float>(cols, (float)NAN));

    std::vector<std::pair<double, size_t>> valid;
    valid.reserve(cols);
    std::vector<float> row_ranks;
    row_ranks.resize(cols);
    for (size_t r = 0; r < rows; ++r) {
        valid.clear();
        for (size_t c = 0; c < cols; ++c) {
            const double v = M[r][c];
            if (v == v) valid.push_back({v, c});    // NaN 剔除，不占名次不进分母
        }
        if (valid.empty()) continue;
        if (valid.size() == 1) {
            out[r][valid[0].second] = 100.0f;
            continue;
        }
        std::vector<size_t> idx(valid.size());
        std::iota(idx.begin(), idx.end(), (size_t)0);
        std::stable_sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
            return valid[a].first < valid[b].first;
        });
        size_t start = 0;
        while (start < idx.size()) {
            size_t end = start + 1;
            while (end < idx.size() && valid[idx[end]].first == valid[idx[start]].first) ++end;
            const float avg_rank = (float)(start + 1 + end) / 2.0f;
            for (size_t j = start; j < end; ++j)
                row_ranks[valid[idx[j]].second] = avg_rank;
            start = end;
        }
        // pandas rank(pct=True) = 平均名次 / 有效个数（不是 (rank-1)/(n-1)）：
        // [1,2,3] -> [1/3,2/3,3/3]；[5,5,5,5] 平均名次 2.5 -> 2.5/4=62.5%。
        const float denom = (float)valid.size();
        for (size_t c = 0; c < cols; ++c) {
            const double v = M[r][c];
            if (v == v) out[r][c] = row_ranks[c] / denom * 100.0f;
        }
    }
    return out;
}

}  // namespace fivts_rps
