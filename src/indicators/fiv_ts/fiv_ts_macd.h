#pragma once
#include <string>
#include <vector>

// MACD（平滑异同移动平均）—— 对齐 backend/core/indicators/macd.py
//   ma_type="EMA"（默认）：
//     dif = EMA(close, fast) - EMA(close, slow)      // close.ewm(span, adjust=False).mean()
//     dea = EMA(dif, signal)
//     bar = (dif - dea) * 2
//   atr_norm=False：不做 ATR 归一化，dif 即 dif_raw（本实现不含 ATR 分支）。
// 输入 close 为 float（纯价格指标），内部全程 float。
// pandas ewm(adjust=False) 无前导 NaN，故本序列从第 0 根起即有值（dif[0]=0）。
struct MacdResult {
    std::vector<float> dif;   // DIF
    std::vector<float> dea;   // DEA（信号线）
    std::vector<float> bar;   // MACD 柱 = (DIF-DEA)*2
};

MacdResult compute_macd(const std::vector<float>& close, int fast, int slow, int signal);

// 按 ma_type 计算（补齐分支）：MA / EMA / IIR / ONE_EURO / JMA。
//   IIR / ONE_EURO 用 beta，JMA 用 phase。
MacdResult compute_macd_by_type(const std::vector<float>& close,
                                 int fast, int slow, int signal,
                                 const std::string& ma_type,
                                 bool atr_norm, int atr_period,
                                 float beta, float phase);

// ATR 归一化版本：DIF = DIF_raw / ATR(atr_period) * 50。
MacdResult compute_macd_atr(const std::vector<float>& high,
                             const std::vector<float>& low,
                             const std::vector<float>& close,
                             int fast, int slow, int signal,
                             const std::string& ma_type,
                             int atr_period, float beta, float phase);
