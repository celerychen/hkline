#pragma once
#include <vector>

// RSI（相对强弱指标）—— 对齐 backend/core/indicators/rsi.py
//   delta = close.diff()                      // delta[0] 为 NaN
//   gain  = clip(delta,0).ewm(alpha=1/p, adjust=False).mean()
//   loss  = clip(-delta,0).ewm(alpha=1/p, adjust=False).mean()
//   rs    = gain / loss.replace(0, NaN)       // loss==0 时 NaN
//   RSI   = 100 - 100/(1+rs)
// 平滑为 Wilder（alpha=1/p，等价于 ewm(span=2p-1, adjust=False)），非教科书之外的其他口径。
// pandas ewm(adjust=False) 跳过前导 NaN 并以首个有效值为递推种子，故：
//   RSI[0] 为 NaN（delta[0] 为 NaN），RSI[1] 起有值。
// 输入 close 为 float（纯价格指标），内部全程 float。
std::vector<float> compute_rsi(const std::vector<float>& close, int period);

// 多周期版（RSI 的 gain/loss 与周期无关，只算一遍）
std::vector<std::vector<float>> compute_rsi_multi(const std::vector<float>& close,
                                                  const std::vector<int>& periods);
