#include "fiv_ts_chop.h"

#include "common.hpp"
#include "fiv_ts_max.h"
#include "fiv_ts_min.h"

#include <algorithm>
#include <cmath>

namespace {

// 真实波幅 TR（与 Python pd.concat([H-L, |H-Cp|, |L-Cp|]).max(axis=1) 一致）。
std::vector<float> true_range(const std::vector<float>& high,
                              const std::vector<float>& low,
                              const std::vector<float>& close) {
    const size_t n = high.size();
    std::vector<float> tr(n, (float)NAN);
    for (size_t i = 0; i < n; ++i) {
        float hl = high[i] - low[i];
        if (i == 0) {
            tr[i] = hl;  // 前收缺失 -> pandas max 跳过 NaN
        } else {
            float hc = std::fabs(high[i] - close[i - 1]);
            float lc = std::fabs(low[i] - close[i - 1]);
            tr[i] = std::max(hl, std::max(hc, lc));
        }
    }
    return tr;
}

// 滚动和（**无 NaN**）：预热段取 sum(x[0..i])，i >= w-1 起窗口内重算（与原实现逐位一致）。
std::vector<float> rolling_sum(const std::vector<float>& x, int w) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (w <= 0 || n == 0) return out;
    const size_t ww = (size_t)w;

    const size_t warm = (ww - 1 < n) ? ww - 1 : n;
    float acc = 0.f;
    for (size_t i = 0; i < warm; ++i) {           // 预热：已有几根就累几根
        acc += x[i];
        out[i] = acc;
    }
    if (n < ww) return out;

    for (size_t i = ww - 1; i < n; ++i) {         // 正式段：窗口内重算，与旧实现一致
        float s = 0.f;
        for (size_t j = i + 1 - ww; j <= i; ++j) s += x[j];
        out[i] = s;
    }
    return out;
}

// 对含前导 NaN 的序列做 pandas rolling(p).mean()。
// pandas 的 min_periods 默认等于窗口长度，前导 NaN 不算有效观测，
// 因此等价于「从首个有限值开始的子序列上做简单移动平均」，直接复用 common.hpp 的 sma_from。
std::vector<float> rolling_mean_skip_leading_nan(const std::vector<float>& x, int p) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (p <= 0) return out;
    size_t i0 = 0;
    while (i0 < n && !(x[i0] == x[i0])) ++i0;  // 跳过前导 NaN
    if (i0 == n) return out;
    return sma_from(x, i0, p);                 // 按偏移滚动，不复制后缀
}

inline bool is_none(const std::string& s) { return s.empty() || s == "NONE"; }

}  // namespace

ChopResult compute_chop(const std::vector<float>& high,
                        const std::vector<float>& low,
                        const std::vector<float>& close,
                        int window,
                        const std::string& ma_type,
                        int ma_period) {
    const size_t n = high.size();
    ChopResult res;
    res.chop.assign(n, (float)NAN);
    res.chop_ma.assign(n, (float)NAN);
    if (window < 2 || n == 0) return res;

    // 三者均为**无 NaN**版：预热段用"已有数据"的滚动和 / 极值，
    // 因此 CHOP 从第 1 根就有值，i >= window-1 起与原实现完全一致。
    const std::vector<float> tr = true_range(high, low, close);
    const std::vector<float> atr_sum = rolling_sum(tr, window);
    const std::vector<float> hh = fiv_ts_max(high, window);
    const std::vector<float> ll = fiv_ts_min(low, window);

    const float lg_w = std::log10((float)window);
    for (size_t i = 0; i < n; ++i) {
        float denom = hh[i] - ll[i];
        if (!(atr_sum[i] == atr_sum[i]) || !(denom == denom) || denom == 0.f) continue;
        res.chop[i] = 100.f * std::log10(atr_sum[i] / denom) / lg_w;
    }

    if (is_none(ma_type) || ma_period < 1) return res;
    std::string mt = ma_type;
    for (char& c : mt) c = (char)std::toupper((unsigned char)c);
    if (mt == "MA") {
        res.chop_ma = rolling_mean_skip_leading_nan(res.chop, ma_period);
    } else if (mt == "EMA") {
        // ewm(span=p, adjust=False)：同样跳过前导 NaN 段后递归
        size_t i0 = 0;
        while (i0 < n && !(res.chop[i0] == res.chop[i0])) ++i0;
        if (i0 < n) res.chop_ma = ema_from(res.chop, i0, ma_period);   // 不复制后缀
    }
    return res;
}
