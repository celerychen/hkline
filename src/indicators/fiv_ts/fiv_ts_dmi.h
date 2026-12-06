#pragma once
#include <vector>

// DMI / ADX / ADXR 动向指标。
// 输入 O/H/L/C 风格的高低价与收盘价（float），输出与输入等长的四条 float 序列：
//   pdi  = +DI
//   mdi  = -DI
//   adx  = ADX
//   adxr = ADXR
// 预热段（窗口不足 / 无有效 TR）保持 NaN。数值范围 0~100。
//
// 算法与公式层 formula::ind::CalcDMI 一致：
//   1) 逐根计算 TR / +DM / -DM；
//   2) n 根滑窗求和 → +DI / -DI；
//   3) DX = |+DI - -DI| / (+DI + -DI) * 100；
//   4) m 根 DX 均值 → ADX；(ADX_t + ADX_{t-m}) / 2 → ADXR。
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
                      int m);
