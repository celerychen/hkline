#pragma once
#include <vector>

// SuperTrend（超级趋势）—— 对齐 backend/core/indicators/supertrend.py
//   hl2   = (high + low) / 2
//   upper = hl2 + mult * ATR(atr_period)      // ATR 为 TR 的 atr_period 日简单移动平均
//   lower = hl2 - mult * ATR(atr_period)      // （与 atr.py 同款，复用已有 compute_atr）
// 棘轮递归（逐行对齐 Python）：
//   - ATR 为 NaN 的预热期：轨道/方向/信号皆为空，且重置递归状态（下根有效 bar 重新初始化）
//   - 首根有效 bar（prev_trend==0）：fu=u, fl=l, trend=1（默认初始化为多头）
//   - 其后：c_prev = close[i-1]
//          fu = (u < prev_up || c_prev > prev_up) ? u : prev_up
//          fl = (l > prev_low || c_prev < prev_low) ? l : prev_low
//          prev_trend==1 -> trend = (c > fl) ? 1 : -1
//          prev_trend==-1 -> trend = (c < fu) ? -1 : 1
//   - 翻转信号：1->-1 记 -1（卖），-1->1 记 1（买），其余为空
//   - 轨道线 st = (trend == 1) ? fl : fu
// 输入 O/H/L/C 为 float（纯价格指标），内部全程 float。
struct SuperTrendResult {
    std::vector<float> st;      // SUPERTREND
    std::vector<float> dir;     // SUPERTREND_DIR：1 多头 / -1 空头，预热期 NaN
    std::vector<float> upper;   // SUPERTREND_UPPER（final_upper）
    std::vector<float> lower;   // SUPERTREND_LOWER（final_lower）
    std::vector<float> signal;  // SUPERTREND_SIGNAL：翻转 1/-1，未翻转 NaN
};

SuperTrendResult compute_supertrend(const std::vector<float>& high,
                                    const std::vector<float>& low,
                                    const std::vector<float>& close,
                                    int atr_period,
                                    float multiplier);
