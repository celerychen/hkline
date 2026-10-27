#pragma once
#include <vector>

// EMA（指数移动平均线）—— 对应 backend/core/indicators/ema.py
//   EMA_p = close.ewm(span=p, adjust=False).mean()：
//   alpha = 2/(p+1)，y[0]=x[0]，y[i]=alpha*x[i]+(1-alpha)*y[i-1]；无前导 NaN。
// 纯价格类指标：输入 close 为 float，内部全程 float 计算，返回 float 序列。
// out[k] 与 periods[k] 一一对应。
void compute_ema(const std::vector<float>& close,
                 const std::vector<int>& periods,
                 std::vector<std::vector<float>>& out);
