#pragma once
#include <vector>

// MA（简单移动平均线）—— 对应 backend/core/indicators/ma.py
//   MA_p = close.rolling(p).mean()，前 p-1 个为 NaN。
// 纯价格类指标：输入 close 为 float，内部全程 float 计算，返回 float 序列。
// out[k] 与 periods[k] 一一对应。
void compute_ma(const std::vector<float>& close,
                const std::vector<int>& periods,
                std::vector<std::vector<float>>& out);
