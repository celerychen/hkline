#include "fiv_ts_macd.h"
#include "common.hpp"
#include "fiv_ts_atr.h"
#include "fiv_ts_smoother.h"

#include <algorithm>

// MACD：全程 float（纯价格指标，数据类型跟随输入）
//
// ma_type 决定 DIF 的两条均线口径（对齐 Python macd.py）：
//   MA        rolling(fast).mean() - rolling(slow).mean()
//   EMA       ewm(span, adjust=False) 之差（默认）
//   IIR       2 阶低通滤波（alpha=2/(p+1)）之差
//   ONE_EURO  One Euro 自适应低通之差
//   JMA       Jurik 自适应均线之差
// DEA 恒为 DIF 的 EMA(signal)（Python 侧无条件如此，不随 ma_type 变）。
// atr_norm=true 时：DIF = DIF_raw / ATR(atr_period) * 50。
MacdResult compute_macd(const std::vector<float>& close, int fast, int slow, int signal) {
    return compute_macd_by_type(close, fast, slow, signal, "EMA", false, 14, 0.05f, 0.f);
}

MacdResult compute_macd_by_type(const std::vector<float>& close,
                                 int fast, int slow, int signal,
                                 const std::string& ma_type,
                                 bool atr_norm, int atr_period,
                                 float beta, float phase) {
    const size_t n = close.size();
    MacdResult r;
    r.dif.assign(n, (float)NAN);
    r.dea.assign(n, (float)NAN);
    r.bar.assign(n, (float)NAN);
    if (n == 0) return r;

    // DIF 的两条均线：按 ma_type 分派（统一 smoother）
    const fivts_smooth::Kind kind = fivts_smooth::ParseKind(ma_type);
    const std::vector<float> ef = fivts_smooth::Smooth(close, kind, fast, beta, phase);
    const std::vector<float> es = fivts_smooth::Smooth(close, kind, slow, beta, phase);

    for (size_t i = 0; i < n; ++i) r.dif[i] = ef[i] - es[i];

    // DEA 恒为 DIF 的 EMA(signal)。
    // Python 侧 dif 可能含前导 NaN（MA 分支的 rolling 窗口 / JMA 的 lookback），
    // ewm 会从 dif 的首个有效值起算 —— 必须同样处理，否则 DEA 整条曲线都不同。
    const size_t d0 = fivts_smooth::FirstFinite(r.dif);
    const std::vector<float> dea = fivts_smooth::EmaFrom(r.dif, signal, d0);
    for (size_t i = 0; i < n; ++i) {
        r.dea[i] = dea[i];
        r.bar[i] = (r.dif[i] - dea[i]) * (float)2.0;
    }
    return r;
}

namespace {

// 严格窗口的 ATR：TR 的 period 日简单移动平均，前 period-1 个为 NaN。
// 对齐 Python atr.py 的 tr.rolling(period).mean()。
std::vector<float> StrictAtr(const std::vector<float>& high,
                             const std::vector<float>& low,
                             const std::vector<float>& close,
                             int period) {
    const size_t n = close.size();
    std::vector<float> atr(n, (float)NAN);
    if (n == 0 || period < 1) return atr;

    // 真实波幅 TR（首根无前收 -> 退化为 H-L）
    std::vector<float> tr(n, 0.f);
    for (size_t i = 0; i < n; ++i) {
        const float hl = high[i] - low[i];
        if (i == 0) {
            tr[i] = hl;
        } else {
            const float hc = std::fabs(high[i] - close[i - 1]);
            const float lc = std::fabs(low[i] - close[i - 1]);
            tr[i] = std::max(hl, std::max(hc, lc));
        }
    }
    // 严格窗口均值：前 period-1 个为 NaN
    const size_t pp = (size_t)period;
    if (n < pp) return atr;
    for (size_t i = pp - 1; i < n; ++i) {
        float sum = 0.f;
        for (size_t j = i + 1 - pp; j <= i; ++j) sum += tr[j];
        atr[i] = sum / (float)pp;
    }
    return atr;
}

} // namespace

MacdResult compute_macd_atr(const std::vector<float>& high,
                             const std::vector<float>& low,
                             const std::vector<float>& close,
                             int fast, int slow, int signal,
                             const std::string& ma_type,
                             int atr_period, float beta, float phase) {
    MacdResult r = compute_macd_by_type(close, fast, slow, signal, ma_type, false, atr_period, beta, phase);
    const size_t n = r.dif.size();
    if (n == 0 || atr_period < 1) return r;

    // ATR 归一化：DIF = DIF_raw / ATR * 50（Python 的 magd 口径）
    //
    // ⚠ ATR 必须用**严格窗口**（前 atr_period-1 个为 NaN），与 Python 一致：
    //   Python 的 ATR 指标用 tr.rolling(period).mean()，窗口不完整即 NaN。
    //   库内的 compute_atr 用无 NaN 扩展窗口，前 period-1 根有值 ——
    //   归一化后 DIF 的起点不同，DEA（无限记忆）整条曲线都会偏移。
    //   这里在归一化路径上自行构造严格窗口的 ATR，不改动库内的 compute_atr
    //   （后者被 SUPERTREND 等复用，保持原样）。
    const std::vector<float> atr = StrictAtr(high, low, close, atr_period);
    for (size_t i = 0; i < n; ++i) {
        if (atr[i] == atr[i] && atr[i] != 0.f) r.dif[i] = r.dif[i] / atr[i] * 50.f;
        else                                     r.dif[i] = (float)NAN;
    }
    // DEA 需在归一化后的 DIF 上重算（同样从 DIF 首有效点起算）
    const size_t d0 = fivts_smooth::FirstFinite(r.dif);
    const std::vector<float> dea = fivts_smooth::EmaFrom(r.dif, signal, d0);
    for (size_t i = 0; i < n; ++i) {
        r.dea[i] = dea[i];
        r.bar[i] = (r.dif[i] == r.dif[i] && dea[i] == dea[i])
                     ? (r.dif[i] - dea[i]) * (float)2.0 : (float)NAN;
    }
    return r;
}
