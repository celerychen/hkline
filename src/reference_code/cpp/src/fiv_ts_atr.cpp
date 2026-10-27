#include "fiv_ts_atr.h"
#include "common.hpp"
#include <cmath>
#include <algorithm>

// 纯价格类指标：输入为 float，内部全程以 float 计算（数据类型跟随数据，不升级 double）。
//
// ATR = TR 的 period 日简单移动平均；复用 common.hpp 的**无 NaN** 版 sma：
//   预热段（不足 period 根）取"已有几根就除以几"的扩展均值，因此 ATR 从第 1 根就有值，
//   i >= period-1 起与原滑窗结果完全一致。
std::vector<float> compute_atr(const std::vector<float>& high,
                               const std::vector<float>& low,
                               const std::vector<float>& close,
                               int period) {
    const size_t n = high.size();
    if (n == 0 || period <= 0) return std::vector<float>(n, NAN);

    // 真实波幅 TR
    std::vector<float> tr(n, 0.f);
    for (size_t i = 0; i < n; ++i) {
        float hl = high[i] - low[i];
        if (i == 0) {
            tr[i] = hl;  // pandas max(axis=1) 跳过 NaN -> TR[0] = hl
        } else {
            float hc = std::fabs(high[i] - close[i - 1]);
            float lc = std::fabs(low[i] - close[i - 1]);
            tr[i] = std::max({hl, hc, lc});
        }
    }
    // ATR = TR 的 period 日简单移动平均（无 NaN：预热段为扩展均值）
    return sma<float>(tr, period);
}
