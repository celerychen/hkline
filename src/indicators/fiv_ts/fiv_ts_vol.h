#pragma once
#include <vector>

// VOL（成交量及其均线）—— 全指标库中唯一使用 volume 的指标，
// 因此输入 volume 为 double、内部全程以 double 计算（数据类型跟随数据）。
// 返回 volume 的 period 日简单移动平均（与 Python volume.rolling(p).mean() 一致），
// 前 p-1 个为 NaN。
std::vector<double> compute_vol_ma(const std::vector<double>& volume, int period);
