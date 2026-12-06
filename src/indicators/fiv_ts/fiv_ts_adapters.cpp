// 指标策略适配器：把已实现的计算内核包装成统一的 Indicator 策略。
// 新增一个指标只需两步（对应 Python 里加一个 @IndicatorRegistry.register 类）：
//   1) 写内核 compute_xxx（保持纯函数，不管参数解析/列名）；
//   2) 在本文件加一个 8~12 行的适配器类 + 一行 FIVTS_REGISTER。
// 对外接口（Registry::create(name)->compute(bars, params)）无需任何改动。

#include "fiv_ts_indicator.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "fiv_ts_atr.h"
#include "fiv_ts_boll.h"
#include "fiv_ts_chop.h"
#include "fiv_ts_dmi.h"
#include "fiv_ts_smoother.h"
#include "fiv_ts_dmx.h"
#include "fiv_ts_donchian.h"
#include "fiv_ts_ema.h"
#include "fiv_ts_iir.h"
#include "fiv_ts_jma.h"
#include "fiv_ts_kdj.h"
#include "fiv_ts_ma.h"
#include "fiv_ts_ma_inverse.h"
#include "fiv_ts_ma_slope.h"
#include "fiv_ts_macd.h"
#include "fiv_ts_one_euro.h"
#include "fiv_ts_rsi.h"
#include "fiv_ts_rsrs.h"
#include "fiv_ts_supertrend.h"
#include "fiv_ts_vol.h"
#include "fiv_ts_yz_volatility.h"
#include "fiv_ts_zigzag.h"

namespace {

// 价格文本（与 ZIGZAG 驱动一致：9 位有效数字，NaN -> 空串）
std::string fmt_price(float v) {
    if (!(v == v)) return "";
    std::ostringstream os;
    os << std::setprecision(9) << v;
    return os.str();
}
const std::vector<int>& default_periods_multi() {
    static const std::vector<int> p = {5, 10, 20, 30, 60};
    return p;
}

}  // namespace

// ===== 均线 / 通道族 =====
class MaIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "MA"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        std::vector<std::vector<float>> out;
        compute_ma(f.close, periods, out);
        for (size_t k = 0; k < periods.size(); ++k) t.add("MA" + std::to_string(periods[k]), std::move(out[k]));
        return t;
    }
};
FIVTS_REGISTER("MA", MaIndicator);

class EmaIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "EMA"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        std::vector<std::vector<float>> out;
        compute_ema(f.close, periods, out);
        for (size_t k = 0; k < periods.size(); ++k) t.add("EMA" + std::to_string(periods[k]), std::move(out[k]));
        return t;
    }
};
FIVTS_REGISTER("EMA", EmaIndicator);

class IirIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "IIR"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        const float beta = p.get_float("beta", 0.25f);
        std::vector<float> alphas;
        alphas.reserve(periods.size());
        for (int q : periods) alphas.push_back((float)(2.0 / (q + 1.0)));
        std::vector<std::vector<float>> out = compute_iir_multi(f.close, alphas, beta);
        for (size_t k = 0; k < periods.size(); ++k) t.add("IIR_" + std::to_string(periods[k]), std::move(out[k]));
        return t;
    }
};
FIVTS_REGISTER("IIR", IirIndicator);

class OneEuroIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "ONE_EURO"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        const float beta = p.get_float("beta", 0.05f);
        for (int q : periods) t.add("ONE_EURO_" + std::to_string(q), compute_one_euro(f.close, q, beta));
        return t;
    }
};
FIVTS_REGISTER("ONE_EURO", OneEuroIndicator);

class JmaIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "JMA"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", {7, 14, 28});
        const float phase = p.get_float("phase", 0.f);
        for (int q : periods) t.add("JMA_" + std::to_string(q), compute_jma(f.close, q, phase));
        return t;
    }
};
FIVTS_REGISTER("JMA", JmaIndicator);

class BollIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "BOLL"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int period = p.get_int("period", 20);
        const float std_dev = p.get_float("std_dev", 2.f);
        std::vector<float> mid, upper, lower;
        compute_boll(f.close, period, std_dev, mid, upper, lower);
        t.add("BOLL_MID", std::move(mid));
        t.add("BOLL_UPPER", std::move(upper));
        t.add("BOLL_LOWER", std::move(lower));
        return t;
    }
};
FIVTS_REGISTER("BOLL", BollIndicator);

class DonchianIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "DONCHIAN"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int w = p.get_int("window", 20);
        std::vector<float> up, low, mid;
        compute_donchian(f.high, f.low, w, up, low, mid);
        const std::string s = std::to_string(w);
        t.add("DC_UP_" + s, std::move(up));
        t.add("DC_LOW_" + s, std::move(low));
        t.add("DC_MID_" + s, std::move(mid));
        return t;
    }
};
FIVTS_REGISTER("DONCHIAN", DonchianIndicator);

// ===== 振荡 / 动量族 =====
class MacdIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "MACD"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::string ma_type = p.get_str("ma_type", "EMA");
        const bool atr_norm = p.get_bool("atr_norm", false);
        const int atr_period = p.get_int("atr_period", 14);
        const float beta = p.get_float("beta", 0.05f);
        const float phase = p.get_float("phase", 0.f);
        MacdResult r;
        if (atr_norm) {
            r = compute_macd_atr(f.high, f.low, f.close,
                                 p.get_int("fast", 12),
                                 p.get_int("slow", 26),
                                 p.get_int("signal", 9),
                                 ma_type, atr_period, beta, phase);
        } else {
            r = compute_macd_by_type(f.close,
                                     p.get_int("fast", 12),
                                     p.get_int("slow", 26),
                                     p.get_int("signal", 9),
                                     ma_type, false, atr_period, beta, phase);
        }
        t.add("DIF", std::move(r.dif));
        t.add("DEA", std::move(r.dea));
        t.add("MACD", std::move(r.bar));
        return t;
    }
};
FIVTS_REGISTER("MACD", MacdIndicator);

class RsiIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "RSI"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        std::vector<std::vector<float>> out = compute_rsi_multi(f.close, periods);
        for (size_t k = 0; k < periods.size(); ++k) t.add("RSI" + std::to_string(periods[k]), std::move(out[k]));
        return t;
    }
};
FIVTS_REGISTER("RSI", RsiIndicator);

class KdjIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "KDJ"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        KdjResult r = compute_kdj(f.high, f.low, f.close,
                                        p.get_int("period", 9));
        t.add("K", std::move(r.k));
        t.add("D", std::move(r.d));
        t.add("J", std::move(r.j));
        return t;
    }
};
FIVTS_REGISTER("KDJ", KdjIndicator);

class MaSlopeIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "MA_SLOPE"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        const std::string ma_type = p.get_str("ma_type", "MA");
        const float beta = p.get_float("beta", 0.25f);
        const float phase = p.get_float("phase", 0.f);
        // 列名前缀随 ma_type 变化（对齐 Python ma_slope.py）：
        //   prefix = ma_type if ma_type != "MA" else "SLOPE"
        std::string prefix = (ma_type == "MA") ? std::string("SLOPE") : ma_type;
        for (int q : periods) {
            t.add(prefix + "_" + std::to_string(q),
                  compute_ma_slope_by_type(f.close, q, ma_type, beta, phase));
        }
        return t;
    }
};
FIVTS_REGISTER("MA_SLOPE", MaSlopeIndicator);

class VolIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "VOL"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_volume(f);   // 成交量列用 double
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        for (int q : periods) {
            std::vector<double> ma = compute_vol_ma(f.volume, q);   // 直接吃输入列，不复制
            for (double& v : ma) if (v == v) v = std::nearbyint(v);
            t.add_vol("VOL_MA" + std::to_string(q), std::move(ma));
        }
        return t;
    }
};
FIVTS_REGISTER("VOL", VolIndicator);

// 成交额 AMO：与 VOL 完全同构，只是把成交量(volume, 股)换成成交额(amount, 元)。
//   · 首列 AMOUNT 借用 f.amount（double，零拷贝），样式走 StyleKind::Vol：涨红跌绿柱；
//   · 成交额均线 AMOUNT_MA* 同样用 double（成交额量级与成交量同属亿级，float 会丢精度）。
class AmoIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "AMO"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_amount(f);   // 成交额列用 double
        const std::vector<int> periods = p.get_periods("periods", default_periods_multi());
        for (int q : periods) {
            std::vector<double> ma = compute_vol_ma(f.amount, q);   // 直接吃成交额列，不复制
            for (double& v : ma) if (v == v) v = std::nearbyint(v);
            t.add_vol("AMOUNT_MA" + std::to_string(q), std::move(ma));
        }
        return t;
    }
};
FIVTS_REGISTER("AMO", AmoIndicator);

class YzVolatilityIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "YZ_VOLATILITY"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int w = p.get_int("window", 20);
        const bool annualize = p.get_bool("annualize", false);
        t.add("YZ_VOL_" + std::to_string(w),
              compute_yz_volatility(f.open, f.high, f.low, f.close, w, annualize));
        return t;
    }
};
FIVTS_REGISTER("YZ_VOLATILITY", YzVolatilityIndicator);

class ChopIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "CHOP"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int w = p.get_int("window", 14);
        const std::string ma_type = p.get_str("ma_type", "MA");
        const int ma_period = p.get_int("ma_period", 9);
        const float ma_beta = p.get_float("ma_beta", 0.25f);
        const float ma_phase = p.get_float("ma_phase", 0.f);
        ChopResult r = compute_chop(f.high, f.low, f.close, w, ma_type, ma_period, ma_beta, ma_phase);
        t.add("CHOP_" + std::to_string(w), r.chop);
        t.add("CHOP_MA_" + ma_type + "_" + std::to_string(ma_period), r.chop_ma);
        return t;
    }
};
FIVTS_REGISTER("CHOP", ChopIndicator);

class DmiIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "DMI"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int n = p.get_int("n", 14);
        const int m = p.get_int("m", 6);
        // 平滑类型决定「DX → ADX」那一步的均线口径（默认 MA，与旧行为一致）
        const std::string smooth_type = p.get_str("smooth_type", "MA");
        const float beta  = p.get_float("beta", 0.05f);
        const float phase = p.get_float("phase", 0.f);
        const DmiResult r = compute_dmi(f.high, f.low, f.close, n, m,
                                        fivts_smooth::ParseKind(smooth_type), beta, phase);
        t.add("PDI",  r.pdi);
        t.add("MDI",  r.mdi);
        t.add("ADX",  r.adx);
        t.add("ADXR", r.adxr);
        return t;
    }
};
FIVTS_REGISTER("DMI", DmiIndicator);

class DmxIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "DMX"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int w = p.get_int("window", 14);
        t.add("DMX_" + std::to_string(w),
              compute_dmx(f.high, f.low, f.close, w,
                          p.get_str("ma_type", "EMA"),
                          p.get_float("ma_beta", 0.25f),
                          p.get_float("ma_phase", 0.f)));
        return t;
    }
};
FIVTS_REGISTER("DMX", DmxIndicator);

class MaInverseIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "MA_INVERSE"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const std::string ma_type = p.get_str("ma_type", "MA");
        const int N = p.get_int("N", 20);
        const int M = p.get_int("M", 60);
        const std::string dist = p.get_str("dist", "GAUSS");
        const std::string smooth = p.get_str("smooth", "JMA");
        const float beta = p.get_float("beta", 0.25f);
        const float phase = p.get_float("phase", 0.f);

        std::vector<float> ma_line;
        size_t q_start = 0;
        std::vector<float> q = ma_inverse_quantile(f.close, ma_type, N, M,
                                                         beta, phase, dist, ma_line, &q_start);
        // smooth 的 beta 有独立默认值（Python: ONE_EURO 用 0.05，其余用 0.25）
        const float smooth_beta = (smooth == "ONE_EURO") ? 0.05f : beta;
        std::vector<float> sm = smooth_quantile(q, smooth, /*N=*/5, smooth_beta, phase, q_start);
        std::string prefix = "MAQ";
        if (dist == "LOGGAUSS") prefix = "MAQLOG";
        else if (dist == "NONPARAM") prefix = "MAQNP";
        // 列名自描述（对齐 Python）：IIR/ONE_EURO 带上 beta，JMA 带上 phase
        // Python 用 f"_b{beta:g}" 格式化 —— 需与 %g 一致（0.25 而非 0.250000）
        char numbuf[32];
        std::string suffix = ma_type;
        if (ma_type == "IIR" || ma_type == "ONE_EURO") {
            std::snprintf(numbuf, sizeof(numbuf), "_b%g", (double)beta);
            suffix += numbuf;
        } else if (ma_type == "JMA") {
            std::snprintf(numbuf, sizeof(numbuf), "_p%g", (double)phase);
            suffix += numbuf;
        }
        t.add(prefix + "_" + suffix + "_" + std::to_string(N) + "_" + std::to_string(M), std::move(q));
        t.add("MA_LINE", std::move(ma_line));
        t.add("SMOOTH_LINE", std::move(sm));
        return t;
    }
};
FIVTS_REGISTER("MA_INVERSE", MaInverseIndicator);

// ===== 回归 / 结构族 =====
class RsrsIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "RSRS"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t;   // 与基准一致：不含 close 回显列
        RsrsResult r = compute_rsrs(f.low, f.high,
                                          p.get_int("N", 18), p.get_int("M", 600));
        t.add("beta", r.beta);
        t.add("beta_r2", r.beta_r2);
        t.add("zscore", r.zscore);
        return t;
    }
};
FIVTS_REGISTER("RSRS", RsrsIndicator);

class ZigzagIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "ZIGZAG"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t;
        
        ZigZagResult r = compute_zigzag(f.high, f.low, f.close,
                                              p.get_int("depth", 12),
                                              p.get_float("deviation", 5.f),
                                              p.get_int("backstep", 3));
        std::vector<std::string> zz, tent, dir;
        zz.reserve(f.size()); tent.reserve(f.size()); dir.reserve(f.size());
        for (size_t i = 0; i < f.size(); ++i) {
            zz.push_back(fmt_price(r.zigzag[i]));
            tent.push_back((r.tentative[i] > 0.5f) ? "True" : "False");
            dir.push_back((r.direction[i] == r.direction[i])
                              ? (r.direction[i] > 0.f ? "up" : "down") : "");
        }
        t.add_str("zigzag", std::move(zz));
        t.add_str("tentative", std::move(tent));
        t.add_str("direction", std::move(dir));
        return t;
    }
};
FIVTS_REGISTER("ZIGZAG", ZigzagIndicator);

class SupertrendIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "SUPERTREND"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        SuperTrendResult r = compute_supertrend(f.high, f.low, f.close,
                                                      p.get_int("atr_period", 10),
                                                      p.get_float("multiplier", 3.f));
        t.add("SUPERTREND", std::move(r.st));
        t.add("SUPERTREND_DIR", std::move(r.dir));
        t.add("SUPERTREND_UPPER", std::move(r.upper));
        t.add("SUPERTREND_LOWER", std::move(r.lower));
        t.add("SUPERTREND_SIGNAL", std::move(r.signal));
        return t;
    }
};
FIVTS_REGISTER("SUPERTREND", SupertrendIndicator);

class AtrIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "ATR"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t; t.add_close(f);
        const int period = p.get_int("period", 14);
        t.add("ATR_" + std::to_string(period),
              compute_atr(f.high, f.low, f.close, period));
        return t;
    }
};
FIVTS_REGISTER("ATR", AtrIndicator);
