#include "fiv_ts_kdj.h"
#include "common.hpp"
#include "fiv_ts_max.h"
#include "fiv_ts_min.h"
#include <cmath>

namespace {

// pandas ewm(span, adjust=False)：跳过前导 NaN，首个有效值作递推种子
std::vector<float> ewm_skipnan(const std::vector<float>& x, int span, size_t from) {
    size_t s = from;
    while (s < x.size() && std::isnan(x[s])) ++s;
    return ema_from(x, s, span);        // 原地递推，不复制后缀
}

}  // namespace

// KDJ：全程 float。
//
// 无 NaN 版：RSV 的滚动极值改用**扩展窗口**（预热段取"已有数据"的极值），所以 RSV 从第 1 根就有值。
// 但 K/D 是递推量——递推种子一变，后面所有值都会变，那样就不能满足"第 period 根之后与原值一致"。
// 因此分两段：
//   · 正式段（下标 >= period-1，即 Python 的 lookback 之后）：照原样从该处递推，值完全不变；
//   · 预热段（下标 < period-1）：用同样的递推但只喂"当时已有的数据"独立算一遍，仅用于填空。
static void kdj_core(const std::vector<float>& high,
                     const std::vector<float>& low,
                     const std::vector<float>& close,
                     int period, int m1, int m2,
                     std::vector<float>& rk,
                     std::vector<float>& rd,
                     std::vector<float>& rj) {
    const size_t n = close.size();
    rk.assign(n, (float)NAN);
    rd.assign(n, (float)NAN);
    rj.assign(n, (float)NAN);
    if (n == 0 || period <= 0) return;

    // 扩展窗口极值：下标 0..period-2 取"已有数据"的极值（不是 NaN）
    const std::vector<float> low_min = fiv_ts_min(low, period);
    const std::vector<float> high_max = fiv_ts_max(high, period);

    std::vector<float> rsv(n, (float)NAN);
    for (size_t i = 0; i < n; ++i) {
        if (std::isnan(low_min[i]) || std::isnan(high_max[i])) continue;
        float denom = high_max[i] - low_min[i];
        if (denom == 0.f) continue;                 // 全平盘：replace(0, NA) -> RSV 为空
        rsv[i] = (close[i] - low_min[i]) / denom * (float)100.0;
    }

    // 首个有效 RSV
    size_t fv = 0;
    while (fv < n && std::isnan(rsv[fv])) ++fv;
    if (fv >= n) return;

    // 正式段起点 = Python 的 lookback（period-1）；数据不足一个窗口时不存在正式段
    size_t s = ((size_t)period - 1 < n) ? (size_t)period - 1 : n;
    while (s < n && std::isnan(rsv[s])) ++s;

    // alpha = 1/m  <=>  ewm(span = 2m-1, adjust=False)
    if (s < n) {
        rk = ewm_skipnan(rsv, 2 * m1 - 1, s);
        rd = ewm_skipnan(rk, 2 * m2 - 1, s);
    }

    // 预热段 [0, s)：独立递推，只用于填空（不会影响 s 起的值）
    if (s > 0) {
        const std::vector<float> k2 = ewm_skipnan(rsv, 2 * m1 - 1, fv);
        const std::vector<float> d2 = ewm_skipnan(k2, 2 * m2 - 1, fv);
        for (size_t i = 0; i < s; ++i) {
            rk[i] = k2[i];
            rd[i] = d2[i];
        }
    }

    for (size_t i = 0; i < n; ++i) {
        if (std::isnan(rk[i]) || std::isnan(rd[i])) continue;
        rj[i] = (float)3.0 * rk[i] - (float)2.0 * rd[i];
    }
}

KdjResult compute_kdj(const std::vector<float>& high,
                      const std::vector<float>& low,
                      const std::vector<float>& close,
                      int period, int m1, int m2) {
    KdjResult r;
    kdj_core(high, low, close, period, m1, m2, r.k, r.d, r.j);
    return r;
}
