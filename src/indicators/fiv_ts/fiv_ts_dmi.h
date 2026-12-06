#pragma once
#include <vector>

#include "fiv_ts_smoother.h"

// DMI / ADX / ADXR 动向指标。
// 输入 O/H/L/C 风格的高低价与收盘价（float），输出与输入等长的四条 float 序列：
//   pdi  = +DI
//   mdi  = -DI
//   adx  = ADX
//   adxr = ADXR
// 预热段（窗口不足 / 无有效 TR）保持 NaN。数值范围 0~100。
//
// 算法（与公式层 formula::ind::CalcDMI 同口径）：
//   1) 逐根计算 TR / +DM / -DM；
//   2) n 根滑窗求和 → +DI / -DI；
//   3) DX = |+DI - -DI| / (+DI + -DI) * 100；
//   4) DX 按 smooth_kind 平滑 m 期 → ADX（默认 MA，即 m 根等权均值）；
//      (ADX_t + ADX_{t-m}) / 2 → ADXR。
//
// smooth_kind 复用指标库的统一平滑器 fivts_smooth::Smooth（MA/EMA/IIR/ONE_EURO/JMA），
// 只作用于「DX → ADX」这一步；+DM/-DM/TR 的方向周期平滑固定为滑窗求和（经典 DMI 口径）。
// beta 仅在 IIR / ONE_EURO 下生效，phase 仅在 JMA 下生效。
struct DmiResult {
    std::vector<float> pdi;
    std::vector<float> mdi;
    std::vector<float> adx;
    std::vector<float> adxr;
};

DmiResult compute_dmi(const std::vector<float>& high,
                      const std::vector<float>& low,
                      const std::vector<float>& close,
                      int n,
                      int m,
                      fivts_smooth::Kind smooth_kind = fivts_smooth::Kind::kMa,
                      float beta = 0.05f,
                      float phase = 0.f);
