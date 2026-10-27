#include "fiv_ts_ma_slope.h"
#include "common.hpp"
#include <cmath>

// 纯价格类指标：输入为 float，内部全程以 float 计算（数据类型跟随数据，不升级 double）。
//
// A1 = MA(close, period)（无 NaN 版，预热段是扩展均值）
// A1D = ATAN(A1S) * 180/π，A1S = (A1 - REF(A1,2)) / REF(A1,2) * 100
//
// 无 NaN 版：第 2 根起用标准的 2 根滞后；前两根没有 2 根历史，按"有多少历史用多少"填：
//   第 1 根（下标 0）没有任何历史 -> 斜率 0；
//   第 2 根（下标 1）只有 1 根历史 -> 用 1 根滞后（REF(A1,1)）。
// 下标 >= 2 的值与原来完全一致。
std::vector<float> compute_ma_slope(const std::vector<float>& close, int period) {
    const size_t n = close.size();
    std::vector<float> out(n, (float)NAN);
    if (period <= 0 || n == 0) return out;

    // A1 = MA(close, period)：复用 common.hpp 的 sma 模板（float 实例化）
    const std::vector<float> ma = sma<float>(close, period);

    const float rad2deg = (float)(180.0 / M_PI);

    // 预热：第 1 根无历史 -> 0；第 2 根用 1 根滞后
    out[0] = 0.f;
    if (n > 1 && ma[0] != 0.f && ma[0] == ma[0] && ma[1] == ma[1]) {
        out[1] = std::atan((ma[1] - ma[0]) / ma[0] * 100.0f) * rad2deg;
    }

    // 正式段：A1D = ATAN(A1S) * 180/π，A1S = (A1 - REF(A1,2)) / REF(A1,2) * 100
    for (size_t i = 2; i < n; ++i) {
        const float prev = ma[i - 2];
        if (prev != prev || ma[i] != ma[i]) continue;  // REF(A1,2) 或 A1 为 NaN -> 空
        const float a1s = (ma[i] - prev) / prev * 100.0f;
        out[i] = std::atan(a1s) * rad2deg;
    }
    return out;
}
