#pragma once
#include <vector>

// BOLL（布林带）—— 对应 backend/core/indicators/boll.py
//   中轨   = MA(period) = close.rolling(period).mean()
//   std    = close.rolling(period).std()   （ddof=1，与 pandas 默认一致）
//   上轨   = 中轨 + std_dev * std
//   下轨   = 中轨 - std_dev * std
// 前 period-1 个为 NaN。纯价格类指标：内部全程 float。
void compute_boll(const std::vector<float>& close,
                  int period,
                  float std_dev,
                  std::vector<float>& mid,
                  std::vector<float>& upper,
                  std::vector<float>& lower);
