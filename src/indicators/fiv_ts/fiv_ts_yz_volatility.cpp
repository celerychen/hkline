#include "fiv_ts_yz_volatility.h"

#include "common.hpp"

#include <cmath>

// Yang-Zhang 波动率。全程 float32。
//
// 无 NaN 版：第 i 根的波动率只用 [0..i] 内可得的样本（不足 window 根时用扩展窗口），
// 因此从第 1 根就有值；i >= window 起与原来的"只输出完整窗口"逐位一致。
//   原实现只输出 out[window..n-1]（前 window 个为空），现在整列都有值。
std::vector<float> compute_yz_volatility(const std::vector<float>& open,
                                         const std::vector<float>& high,
                                         const std::vector<float>& low,
                                         const std::vector<float>& close,
                                         int window,
                                         bool annualize,
                                         int trading_days) {
    const size_t n = open.size();
    std::vector<float> out(n, (float)NAN);
    if (window < 2 || n == 0) return out;

    // 隔夜跳空与日内对数分量
    std::vector<float> o_t(n, (float)NAN), c_t(n), u_t(n), d_t(n);
    for (size_t i = 1; i < n; ++i) o_t[i] = std::log(open[i] / close[i - 1]);
    for (size_t i = 0; i < n; ++i) {
        c_t[i] = std::log(close[i] / open[i]);
        u_t[i] = std::log(high[i] / open[i]);
        d_t[i] = std::log(low[i] / open[i]);
    }

    // Python 侧把 o_t[1:] / c_t[1:] / u_t[1:] / d_t[1:] 送进 sliding_window_view，
    // 这四个「valid」数组长度 n-1 且无 NaN。第 k 个元素对应原始下标 k+1。
    const size_t m = n - 1;
    std::vector<float> o_valid(m), c_valid(m), u_valid(m), d_valid(m), rs(m);
    for (size_t k = 0; k < m; ++k) {
        o_valid[k] = o_t[k + 1];
        c_valid[k] = c_t[k + 1];
        u_valid[k] = u_t[k + 1];
        d_valid[k] = d_t[k + 1];
        rs[k] = u_valid[k] * (u_valid[k] - c_valid[k]) + d_valid[k] * (d_valid[k] - c_valid[k]);
    }

    // 三个算子均为无 NaN 版：预热段是扩展窗口，i >= window-1 起是标准滚动窗。
    const std::vector<float> o_std = rolling_std(o_valid, window, 1);  // ddof=1
    const std::vector<float> c_std = rolling_std(c_valid, window, 1);
    const std::vector<float> rs_mean = sma(rs, window);

    const float k = 0.34f / (1.34f + (float)(window + 1) / (float)(window - 1));
    const float ann = annualize ? std::sqrt((float)trading_days) : 1.f;

    // out[0] 没有前一根收盘，隔夜跳空项不存在 → 单根样本方差为 0。
    out[0] = 0.f;

    // out[k+1] 用 valid[k] 处的统计量；k >= window-1 时与原实现（out[window+r]）完全一致。
    for (size_t k2 = 0; k2 < m; ++k2) {
        const float open_var = o_std[k2] * o_std[k2];
        const float close_var = c_std[k2] * c_std[k2];
        float rs_m = rs_mean[k2];
        if (!(rs_m > 0.f)) rs_m = 0.f;  // np.maximum(0, rs_mean)
        const float sigma2 = open_var + k * close_var + (1.f - k) * rs_m;
        out[k2 + 1] = std::sqrt(sigma2) * ann;
    }
    return out;
}
