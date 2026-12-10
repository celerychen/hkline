// test_custom_emission.cpp — 用户自定义发射分布的扩展机制验证
//
// 库不要求继承：任何发射分布按以下三步即可接入 HHMM / Hmm：
//   1. 写一个发射结构体：数据 + log_prob(j, y) + m_step(Y, w)
//   2. 特化 hmm::EmissionTraits<E>（ObsType + logp + mstep）→ 推断/EM 可用
//   3. 需要采样时再特化 hmm::EmissionSampler<E>::draw → sample() 可用
// 本例自定义 Laplace 发射：log p(y|mu,b) = -log(2b) - |y-mu|/b
// M-step 闭式解：mu_j = 加权中位数；b_j = 加权平均绝对偏差

#include "hmm/hhmm.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <utility>
#include <vector>

using namespace hmm;

// ---------- 1. 自定义发射分布 ----------
struct CustomLaplaceEmission {
    int K = 0;
    std::vector<double> mu;   // location
    std::vector<double> b;    // scale > 0

    CustomLaplaceEmission() = default;
    explicit CustomLaplaceEmission(int k) : K(k), mu(k, 0.0), b(k, 1.0) {}

    inline double log_prob(int j, double y) const {
        return -std::log(2.0 * b[j]) - std::fabs(y - mu[j]) / b[j];
    }

    // M-step: mu_j = 加权中位数；b_j = sum w|y-mu| / sum w
    void m_step(const std::vector<double>& Y,
                const std::vector<std::vector<double>>& w,
                double min_b = 1e-3) {
        int T = static_cast<int>(Y.size());
        for (int j = 0; j < K; ++j) {
            double Nj = 0.0;
            for (int t = 0; t < T; ++t) Nj += w[t][j];
            if (Nj <= 0) continue;
            std::vector<std::pair<double, double>> pts(T);   // (y, weight)
            for (int t = 0; t < T; ++t) pts[t] = {Y[t], w[t][j]};
            std::sort(pts.begin(), pts.end());
            double half = 0.5 * Nj, acc = 0.0;
            for (int t = 0; t < T; ++t) {
                acc += pts[t].second;
                if (acc >= half) { mu[j] = pts[t].first; break; }
            }
            double mad = 0.0;
            for (int t = 0; t < T; ++t) mad += w[t][j] * std::fabs(Y[t] - mu[j]);
            b[j] = std::max(mad / Nj, min_b);
        }
    }
};

// ---------- 2. traits 特化 → forward/backward/viterbi/posterior/fit ----------
// 注意：显式特化必须写在 namespace hmm 内部
namespace hmm {

template <> struct EmissionTraits<CustomLaplaceEmission> {
    using ObsType = double;
    static double logp(const CustomLaplaceEmission& e, int j, double y) {
        return e.log_prob(j, y);
    }
    static void mstep(CustomLaplaceEmission& e, const std::vector<double>& Y,
                      const std::vector<std::vector<double>>& w) {
        e.m_step(Y, w);
    }
};

// ---------- 3. sampler 特化 → sample() ----------
template <> struct EmissionSampler<CustomLaplaceEmission> {
    template <typename RNG>
    static double draw(const CustomLaplaceEmission& e, int n, RNG& rng) {
        // Laplace(mu, b) 采样：x = mu - b*sign(u)*log(1 - 2|u|), u~U(-0.5,0.5)
        std::uniform_real_distribution<double> u(-0.5, 0.5);
        double v = u(rng);
        double mag = -e.b[n] * std::log(1.0 - 2.0 * std::fabs(v));
        return e.mu[n] + (v >= 0 ? mag : -mag);
    }
};

} // namespace hmm

static int g_fails = 0;

static void check(bool ok, const std::string& name, const std::string& detail) {
    std::printf("  [%s] %s  (%s)\n", ok ? "PASS" : "FAIL", name.c_str(), detail.c_str());
    if (!ok) ++g_fails;
}

int main() {
    std::printf("==================================================\n");
    std::printf("  custom emission (Laplace) on two-level HHMM\n");
    std::printf("==================================================\n\n");

    // 真值模型：K=2, M={2,2}, mu={-3,-1,2,4}, b=0.5
    HHMM<CustomLaplaceEmission> truth;
    CustomLaplaceEmission em(4);
    em.mu = {-3, -1, 2, 4};
    em.b  = {0.5, 0.5, 0.5, 0.5};
    truth.init({2, 2}, em);
    truth.pi0  = {0.6, 0.4};
    truth.A    = {{0.7, 0.3}, {0.25, 0.75}};
    truth.pi_v = {{0.7, 0.3}, {0.4, 0.6}};
    truth.eend = {{0.3, 0.4}, {0.35, 0.35}};          // Ah 默认与 eend 联合归一（init 内保证）
    for (int i = 0; i < truth.K; ++i) {
        double rest = 1.0;
        for (int j = 0; j < truth.M[i]; ++j) rest -= truth.eend[i][j];
        for (int j = 0; j < truth.M[i]; ++j) truth.Ah[i][j].assign(truth.M[i], rest / truth.M[i]);
    }

    const int T = 4000;
    auto s = truth.sample(T, 11);

    // 扰动初值 + EM 拟合
    CustomLaplaceEmission em0(4);
    em0.mu = {-2.5, -1.5, 2.5, 3.5};
    em0.b  = {1, 1, 1, 1};
    HHMM<CustomLaplaceEmission> h;
    h.init({2, 2}, em0);
    h.pi0 = {0.5, 0.5};
    h.A   = {{0.6, 0.4}, {0.4, 0.6}};
    h.pi_v = {{0.6, 0.4}, {0.5, 0.5}};

    auto fr = h.fit(s.y, 200, 1e-6);
    char buf[160];

    // logL 单调不减（允许 1e-8 数值抖动）
    bool mono = true;
    for (std::size_t it = 1; it < fr.logL_history.size(); ++it)
        if (fr.logL_history[it] < fr.logL_history[it - 1] - 1e-8) mono = false;
    std::snprintf(buf, sizeof(buf), "logL %.2f -> %.2f in %d iters",
                  fr.logL_history.front(), fr.logL_history.back(), fr.n_iter);
    check(mono, "EM logL monotone", buf);

    // mu 恢复 ±0.3，b 恢复 ±0.2
    bool ok_mu = true, ok_b = true;
    for (int n = 0; n < 4; ++n) {
        if (std::fabs(h.emission.mu[n] - em.mu[n]) > 0.3) ok_mu = false;
        if (std::fabs(h.emission.b[n]  - em.b[n])  > 0.2) ok_b = false;
    }
    std::snprintf(buf, sizeof(buf), "mu=[%.2f %.2f %.2f %.2f] b=[%.2f %.2f %.2f %.2f]",
                  h.emission.mu[0], h.emission.mu[1], h.emission.mu[2], h.emission.mu[3],
                  h.emission.b[0], h.emission.b[1], h.emission.b[2], h.emission.b[3]);
    check(ok_mu, "mu recovered (+/-0.3)", buf);
    check(ok_b, "b recovered (+/-0.2)", buf);

    // 上下文解码准确率
    auto post = h.posterior(s.y);
    int hit = 0;
    for (int t = 0; t < T; ++t) {
        int best = 0;
        for (int i = 1; i < h.K; ++i)
            if (post.ctx_post[t][i] > post.ctx_post[t][best]) best = i;
        hit += (best == s.ctx[t]);
    }
    double acc = static_cast<double>(hit) / T;
    std::snprintf(buf, sizeof(buf), "context decoding accuracy = %.2f%%", 100.0 * acc);
    check(acc > 0.85, "context decoding > 85%", buf);

    // 拟合后的模型上自定义 sampler 正常工作
    auto s2 = h.sample(1000, 77);
    bool finite_sample = true;
    for (double v : s2.y) if (!std::isfinite(v)) finite_sample = false;
    check(finite_sample, "custom sampler (sample()) works", "T=1000 drawn");

    std::printf("\n==================================================\n");
    std::printf("  Results: %d failed\n", g_fails);
    std::printf("==================================================\n");
    return g_fails == 0 ? 0 : 1;
}
