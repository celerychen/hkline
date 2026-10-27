#pragma once
#include <vector>

// KDJ（随机指标）—— 对齐 backend/core/indicators/kdj.py
//   low_min  = rolling(period).min() of low           // 前 period-1 个 NaN
//   high_max = rolling(period).max() of high
//   rsv      = (close - low_min) / (high_max - low_min) * 100   // 分母为 0 -> NaN（对应 replace(0, NA)）
//   K = rsv.ewm(alpha=1/m1, adjust=False).mean()      // 源码默认 m1=3 -> alpha=1/3
//   D = K.ewm(alpha=1/m2, adjust=False).mean()        // 源码默认 m2=3 -> alpha=1/3
//   J = 3*K - 2*D
// 权重严格按源码 K/D 各自 alpha=1/3（非 1/3、2/3 或 2/3、1/3 的口耳相传版本）。
// ewm(adjust=False) 跳过前导 NaN 并以首个有效值为种子，故前 period-1 根 K/D/J 为 NaN。
// 输入 O/H/L 为 float（纯价格指标），内部全程 float。
struct KdjResult {
    std::vector<float> k;
    std::vector<float> d;
    std::vector<float> j;
};

KdjResult compute_kdj(const std::vector<float>& high,
                      const std::vector<float>& low,
                      const std::vector<float>& close,
                      int period,
                      int m1 = 3,
                      int m2 = 3);
