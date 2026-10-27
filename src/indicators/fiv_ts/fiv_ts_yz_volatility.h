#pragma once
#include <vector>

// Yang-Zhang 波动率 —— 纯价格指标（只用 O/H/L/C，不用 volume），内部全程 float。
//
//   o_t = ln(O_t / C_{t-1})     隔夜跳空（t=0 无前收 -> NaN）
//   c_t = ln(C_t / O_t)         日内收盘分量
//   u_t = ln(H_t / O_t)         日内最高分量
//   d_t = ln(L_t / O_t)         日内最低分量
//   k   = 0.34 / (1.34 + (window+1)/(window-1))
//   sigma2 = var(o) + k*var(c) + (1-k)*max(0, mean(u*(u-c) + d*(d-c)))   （方差均 ddof=1）
//   vol    = sqrt(sigma2)，annualize 时再乘 sqrt(trading_days)
//
// 对齐关系（与 Python sliding_window_view 一致）：
//   去掉 o_t[0] 后取长度 window 的滑窗，第 r 个窗口覆盖 o_t[1+r .. window+r]，
//   结果落在 result[window + r]，故 result 前 window 根为 NaN。
std::vector<float> compute_yz_volatility(const std::vector<float>& open,
                                         const std::vector<float>& high,
                                         const std::vector<float>& low,
                                         const std::vector<float>& close,
                                         int window,
                                         bool annualize,
                                         int trading_days = 240);
