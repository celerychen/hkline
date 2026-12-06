#pragma once
#include <string>
#include <vector>

// MA_SLOPE（均线斜率/角度）—— 纯价格指标，输入 close 为 float，内部全程 float。
// 对应 Python ma_slope.py 中 ma_type="MA"（默认）分支：
//   A1  := MA(C, period)                              # period 日简单移动平均
//   A1S := (A1 - REF(A1, 2)) / REF(A1, 2) * 100       # 相对 2 日前的变化率(%)
//   A1D := ATAN(A1S) * 180/π                          # 反正切转角度(度)
// 前 period+1 个点为 NaN（均线自身前 period-1 个 NaN，再 shift(2) 多 2 个 NaN）。
// 说明：beta/phase 仅用于 IIR/ONE_EURO/JMA 分支，MA 分支不涉及。
std::vector<float> compute_ma_slope(const std::vector<float>& close, int period);

// 按 ma_type 计算斜率（补齐分支）：MA / EMA / IIR / ONE_EURO / JMA。
//   IIR / ONE_EURO 用 beta，JMA 用 phase；其余类型忽略这两个参数。
std::vector<float> compute_ma_slope_by_type(const std::vector<float>& close, int period,
                                            const std::string& ma_type,
                                            float beta, float phase);
