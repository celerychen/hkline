#pragma once
#include <vector>

// ONE_EURO（One Euro 自适应低通滤波均线）—— C++ 移植自 backend/core/indicators/one_euro.py。
// 纯价格类指标：输入 close 为 float（遵循数据类型约定），内部全程以 float 计算，返回 float 序列。
// period: 等效均线周期 N，内部换算 min_cutoff = freq / (π · (N - 1))，freq = 1.0。
// 无前导 NaN：首点直接返回原值（对应 Python self.x_prev is None 分支）。
std::vector<float> compute_one_euro(const std::vector<float>& close, int period, float beta);
