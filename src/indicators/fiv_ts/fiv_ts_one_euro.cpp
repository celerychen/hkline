#include "fiv_ts_one_euro.h"
#include <cmath>

namespace {

constexpr float kPi = 3.14159265358979323846f;

// 对应 one_euro.py::OneEuroFilter（freq=1.0, d_cutoff=1.0）。
// 递归状态全部以 float 保存（纯价格类指标，数据类型跟随数据）。
struct OneEuroState {
    float x_prev = 0.0f;
    float dx_prev = 0.0f;
    bool  has_prev = false;

    float dt;
    float te;
    float min_cutoff;
    float beta;
    float alpha_d;

    OneEuroState(float in_freq, float in_min_cutoff, float in_beta, float d_cutoff) {
        min_cutoff = in_min_cutoff;
        beta = in_beta;
        dt = 1.0f / in_freq;
        te = dt;
        float tau_d = 1.0f / (2.0f * kPi * d_cutoff);
        alpha_d = 1.0f / (1.0f + tau_d / te);
    }

    float push(float x) {
        if (!has_prev) {                 // Python: if self.x_prev is None
            x_prev = x;
            dx_prev = 0.0f;
            has_prev = true;
            return x;
        }
        float dx = (x - x_prev) / dt;
        float dx_hat = alpha_d * dx + (1.0f - alpha_d) * dx_prev;
        float cutoff = min_cutoff + beta * std::fabs(dx_hat);
        float tau = 1.0f / (2.0f * kPi * cutoff);
        float alpha = 1.0f / (1.0f + tau / te);
        float x_hat = alpha * x + (1.0f - alpha) * x_prev;
        x_prev = x_hat;
        dx_prev = dx_hat;
        return x_hat;
    }
};

}  // namespace

std::vector<float> compute_one_euro(const std::vector<float>& close, int period, float beta) {
    const size_t n = close.size();
    if (n == 0) return {};

    // OneEuroFilter.filter_with_days(N, beta, freq=1.0)
    const float freq = 1.0f;
    const float min_cutoff = freq / (kPi * (float)(period - 1));
    OneEuroState st(freq, min_cutoff, beta, /*d_cutoff=*/1.0f);

    std::vector<float> out(n);
    for (size_t i = 0; i < n; ++i) out[i] = st.push(close[i]);
    return out;
}
