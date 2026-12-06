#pragma once
#include <string>
#include <vector>

// DMX 双极性方向指标（Dual-Polarity Directional Movement Index）
// —— 纯价格指标，输入 O/H/L/C 为 float，内部全程 float。
//
// 1) 逐根 bar 计算原始 +DM / -DM / TR：
//      up = H_t - H_{t-1},  down = L_{t-1} - L_t
//      +DM = up   if (up > down && up > 0)   else 0
//      -DM = down if (down > up && down > 0) else 0
//      TR  = max(H_t - L_t, |H_t - C_{t-1}|, |L_t - C_{t-1}|)   （首根退化为 H_0 - L_0）
// 2) 唯一的一次平滑：对 +DM / -DM / TR 各自按 ma_type + window 平滑，并裁剪到非负。
// 3) +DI = 100 * sm(+DM) / sm(TR)，-DI = 100 * sm(-DM) / sm(TR)（sm(TR)=0 时为 NaN）
//    DMX = (+DI - -DI) / (+DI + -DI)；两侧 DI 恰为 0 时取 0；预热段保留 NaN。
//
// ma_type 取值（大写）："MA" / "EMA" / "IIR" / "ONE_EURO" / "JMA"。
//   IIR / ONE_EURO 用 ma_beta，JMA 用 ma_phase；其余类型忽略这两个参数。
std::vector<float> compute_dmx(const std::vector<float>& high,
                               const std::vector<float>& low,
                               const std::vector<float>& close,
                               int window,
                               const std::string& ma_type,
                               float ma_beta = 0.25f,
                               float ma_phase = 0.f);
