#pragma once
#include <string>
#include <vector>

// CHOP 震荡指标（Choppiness Index）—— 纯价格指标，输入 O/H/L/C 为 float，内部全程 float。
//
//   TR_t    = max(H_t - L_t, |H_t - C_{t-1}|, |L_t - C_{t-1}|)
//             （首根无前收，pandas max(axis=1) 跳过 NaN，退化为 H_0 - L_0）
//   atr_sum = 滚动 window 根 TR 之和
//   denom   = 滚动 window 根 max(High) - min(Low)，为 0 时置 NaN
//   CHOP    = 100 * log10(atr_sum / denom) / log10(window)
//
// 另有「对 CHOP 序列再做一次均线平滑」的分支；基准参数 ma_type="MA" -> 简单移动平均。
struct ChopResult {
    std::vector<float> chop;     // 原始 CHOP，前 window-1 根为 NaN
    std::vector<float> chop_ma;  // 平滑后的 CHOP；ma_type=NONE 时全 NaN
};

// ma_type 取值（大写）："MA" / "EMA" / "IIR" / "ONE_EURO" / "JMA" / "NONE"。
//   IIR / ONE_EURO 用 ma_beta，JMA 用 ma_phase；其余类型忽略这两个参数。
// 未知类型按 MA 处理（对齐 Python 的 else 分支）。
ChopResult compute_chop(const std::vector<float>& high,
                        const std::vector<float>& low,
                        const std::vector<float>& close,
                        int window,
                        const std::string& ma_type,
                        int ma_period,
                        float ma_beta = 0.25f,
                        float ma_phase = 0.f);
