#pragma once
#include <vector>

// DONCHIAN（唐奇安通道）—— 对应 backend/core/indicators/donchian.py
//   上轨 = high.rolling(window).max()   （含当前 bar）
//   下轨 = low.rolling(window).min()    （含当前 bar）
//   中轨 = (上轨 + 下轨) / 2
// 前 window-1 个为 NaN。纯价格类指标：内部全程 float。
void compute_donchian(const std::vector<float>& high,
                      const std::vector<float>& low,
                      int window,
                      std::vector<float>& upper,
                      std::vector<float>& lower,
                      std::vector<float>& mid);
