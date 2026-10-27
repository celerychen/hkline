#pragma once
#include <vector>

// ATR（平均真实波幅）—— 基础模块，被 SuperTrend / CHOP / DMX / MACD-atr_norm 复用。
// 输入 O/H/L/C 为 float（遵循数据类型约定），内部以 float 计算，返回 float 序列。
// 返回 ATR 序列：TR 的 period 日简单移动平均（与 Python tr.rolling(period).mean() 一致），
// 前 period-1 个为 NaN。TR[0] = high[0]-low[0]（pandas max 跳过 NaN）。
std::vector<float> compute_atr(const std::vector<float>& high,
                               const std::vector<float>& low,
                               const std::vector<float>& close,
                               int period);
