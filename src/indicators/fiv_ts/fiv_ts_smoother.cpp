#include "fiv_ts_smoother.h"
#include "common.hpp"
#include "fiv_ts_iir.h"
#include "fiv_ts_jma.h"
#include "fiv_ts_one_euro.h"

#include <cctype>
#include <cmath>

// ============================================================
// 统一平滑分发器
// ------------------------------------------------------------
// 与 Python 的逐条对应（backend/core/indicators/*.py）：
//   MA        rolling(period).mean()
//   EMA       ewm(span=period, adjust=False)
//   IIR       apply_iir_filter(x, alpha=2/(period+1), beta)
//   ONE_EURO  OneEuroFilter.filter_with_days(N=period, beta, freq=1.0)
//   JMA       JMAIndicator._calc_jma(x, period, phase)
//
// **起算点**（最关键）：
// Python 在递归类分支前会「跳过前导 NaN」，把首个有限值之后的子序列单独喂给
// 滤波器（`out[i0:] = f(sub)`），滤波器状态从该点重新初始化。
// C++ 侧若从序列开头递推，收敛值会与 Python 不同 —— EMA/IIR/ONE_EURO/JMA 都是
// 无限记忆滤波器，起点不同会让整条曲线**永久**不同（实测 CHOP+EMA 差 10.19）。
// 本实现用**切片**精确等价 Python 的做法：i0 = 首个有限值下标，
// body = x[i0..n)，在 body 上跑滤波器，结果写回 [i0..n)，[0,i0) 保持 NaN。
//
// **NaN 传播**：窗口不完整的位置保持 NaN（Python 口径）。
// MA 分支用 sma_strict（严格窗口：前 p-1 个 NaN），JMA 用 Python 的
// 「前 length-1 个遮蔽为 NaN」语义。
// ============================================================

namespace {

std::string ToUpper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

std::vector<float> Slice(const std::vector<float>& x, size_t from, size_t to) {
    if (from >= to || to > x.size()) return std::vector<float>();
    return std::vector<float>(x.begin() + (long)from, x.begin() + (long)to);
}

// IIR：alpha = 2/(period+1)，与 Python 的 np.float32(2.0/(N+1)) 一致
std::vector<float> IirSegment(const std::vector<float>& seg, int period, float beta) {
    if (seg.empty()) return std::vector<float>();
    const float alpha = 2.0f / ((float)period + 1.0f);
    return compute_iir(seg, alpha, beta);
}

} // namespace

namespace fivts_smooth {

Kind ParseKind(const std::string& type) {
    const std::string t = ToUpper(type);
    if (t == "NONE") return Kind::kNone;
    if (t == "EMA") return Kind::kEma;
    if (t == "IIR") return Kind::kIir;
    if (t == "ONE_EURO") return Kind::kOneEuro;
    if (t == "JMA") return Kind::kJma;
    return Kind::kMa;   // 未知类型回退到 MA（对齐 Python 的 else 分支）
}

size_t FirstFinite(const std::vector<float>& x) {
    for (size_t i = 0; i < x.size(); ++i) {
        if (x[i] == x[i]) return i;   // NaN != NaN
    }
    return x.size();
}

std::vector<float> Smooth(const std::vector<float>& x, Kind kind, int period,
                          float beta, float phase) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (n == 0 || period < 1) return out;
    if (kind == Kind::kNone) return out;

    // i0 = 首个有限值下标（Python 的 valid_idx[0]）
    const size_t i0 = FirstFinite(x);
    if (i0 >= n) return out;

    // 在子序列 x[i0..n) 上计算（等价 Python 的 sub = arr[i0:]）
    const std::vector<float> body = Slice(x, i0, n);
    std::vector<float> body_out;

    switch (kind) {
        case Kind::kMa:
            // rolling(period).mean()：严格窗口，前 p-1 个为 NaN
            body_out = sma_strict<float>(body, period);
            break;
        case Kind::kEma:
            // ewm(span=period, adjust=False)：从 body[0] 起递归，无前导 NaN
            body_out = ema<float>(body, period);
            break;
        case Kind::kIir:
            body_out = IirSegment(body, period, beta);
            break;
        case Kind::kOneEuro:
            body_out = compute_one_euro(body, period, beta);
            break;
        case Kind::kJma:
            // compute_jma 不遮蔽前 length-1（库内无 NaN 约定），
            // 这里按 Python 的 _calc_jma 语义把前 length-1 个置 NaN
            body_out = compute_jma_from(body, period, phase, 0);
            if ((size_t)period <= body_out.size()) {
                for (int k = 0; k < period - 1; ++k) body_out[(size_t)k] = (float)NAN;
            }
            break;
        default:
            return out;
    }

    for (size_t i = 0; i < body_out.size(); ++i) out[i0 + i] = body_out[i];
    return out;
}

std::vector<float> EmaFrom(const std::vector<float>& x, int period, size_t start) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (n == 0 || period < 1 || start >= n) return out;

    // 从 start 起递归：[start, n) 用 ema_from 的偏移版（等价 ewm 从该点起算）
    const std::vector<float> body = ema_from(Slice(x, start, n), 0, period);
    for (size_t i = 0; i < body.size(); ++i) out[start + i] = body[i];
    return out;
}

} // namespace fivts_smooth
