#include "fiv_ts_rsi.h"
#include "common.hpp"
#include <cmath>

namespace {

// pandas ewm(span, adjust=False) 的“跳过前导 NaN”语义：
//   前导 NaN 原样保留；从首个有效观测起作为递推种子（等价于对该后缀调用 common::ema）。
// 本组数据内部无空洞 NaN，故此简化实现与 pandas 一致。
std::vector<float> ewm_skipnan(const std::vector<float>& x, int span) {
    size_t s = 0;
    while (s < x.size() && std::isnan(x[s])) ++s;
    return ema_from(x, s, span);        // 原地从首个有效点递推，不复制后缀
}

}  // namespace

// RSI：Wilder 平滑（alpha = 1/p <=> ewm(span = 2p-1)），全程 float
// 多周期版：gain/loss 与周期无关，只算一遍；每个周期只分配 3 个向量。
std::vector<std::vector<float>> compute_rsi_multi(const std::vector<float>& close,
                                                  const std::vector<int>& periods) {
    const size_t n = close.size();
    std::vector<std::vector<float>> out(periods.size());
    for (size_t k = 0; k < periods.size(); ++k) out[k].assign(n, (float)NAN);
    if (n == 0 || periods.empty()) return out;

    // delta[0] = NaN；gain/loss 直接由相邻收盘差算，不再单独materialize一份 delta
    std::vector<float> gain(n, (float)NAN), loss(n, (float)NAN);
    for (size_t i = 1; i < n; ++i) {
        const float dlt = close[i] - close[i - 1];
        gain[i] = dlt > 0.f ? dlt : 0.f;                       // delta.clip(lower=0)
        loss[i] = dlt < 0.f ? -dlt : 0.f;                      // (-delta).clip(lower=0)
    }

    for (size_t k = 0; k < periods.size(); ++k) {
        const int period = periods[k];
        if (period <= 0) continue;
        // alpha = 1/p  <=>  span = 2/alpha - 1 = 2p-1
        const int span = 2 * period - 1;
        std::vector<float> ag = ewm_skipnan(gain, span);
        std::vector<float> al = ewm_skipnan(loss, span);
        std::vector<float>& rsi = out[k];
        // 第 1 根没有前收，涨跌幅不存在 -> 取中性 50（RS 无从谈起），从第 2 根起与原来一致。
        rsi[0] = 50.f;
        for (size_t i = 1; i < n; ++i) {
            if (al[i] == 0.f) continue;                        // loss.replace(0, NaN) -> rs 为 NaN
            if (std::isnan(al[i])) continue;
            const float rs = ag[i] / al[i];
            rsi[i] = (float)100.0 - (float)100.0 / ((float)1.0 + rs);
        }
    }
    return out;
}

std::vector<float> compute_rsi(const std::vector<float>& close, int period) {
    std::vector<std::vector<float>> r = compute_rsi_multi(close, {period});
    return r.empty() ? std::vector<float>() : r[0];
}
