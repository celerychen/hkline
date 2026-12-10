// test_laplace.cpp — LaplaceEmission 向量观测维度测试
//
// 覆盖：
//   1. D=1 标量 log_prob 与解析式一致（向后兼容）
//   2. D>1 向量 log_prob == 各维独立标量 Laplace 的乘积
//   3. ObsType / n_params 静态检查
//   4. D=3 采样形状 + EM 恢复 mu / b + logL 单调
//   5. float + D=2 EM 恢复
//   6. HSMM 链路（向量发射的 sample + fit）
//   7. make_hmm 自动推断

#include "hmm/hmm.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <type_traits>
#include <vector>

using namespace hmm;

static int g_fails = 0;

static void check(bool ok, const std::string& name, const std::string& detail) {
    std::printf("  [%s] %s  (%s)\n", ok ? "PASS" : "FAIL", name.c_str(), detail.c_str());
    if (!ok) ++g_fails;
}

// 用马尔可夫链 + 发射 sampler 生成观测
template <typename Scalar, typename Emission>
static std::vector<typename EmissionTraits<Emission>::ObsType>
simulate(int T, int K, const std::vector<Scalar>& pi,
         const std::vector<std::vector<Scalar>>& A, const Emission& em, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<Scalar> U(Scalar(0), Scalar(1));
    std::vector<typename EmissionTraits<Emission>::ObsType> Y;
    Y.reserve(T);
    Scalar r = U(rng);
    int s = 0;
    for (; s < K - 1; ++s) { if (r < pi[s]) break; r -= pi[s]; }
    for (int t = 0; t < T; ++t) {
        Y.push_back(EmissionSampler<Emission>::draw(em, s, rng));
        Scalar u = U(rng);
        int ns = K - 1;
        for (int j = 0; j < K - 1; ++j) { if (u < A[s][j]) { ns = j; break; } u -= A[s][j]; }
        s = ns;
    }
    return Y;
}

// 允许状态标签互换，返回 (mu 最大绝对误差, b 最大相对误差)
template <typename Scalar>
static void label_err(const std::vector<std::vector<Scalar>>& got_mu,
                      const std::vector<std::vector<Scalar>>& got_b,
                      const std::vector<std::vector<Scalar>>& true_mu,
                      const std::vector<std::vector<Scalar>>& true_b,
                      double& mu_err, double& b_err) {
    mu_err = 1e9; b_err = 1e9;
    for (int perm = 0; perm < 2; ++perm) {
        double me = 0, be = 0;
        for (int j = 0; j < 2; ++j) {
            int ref = perm ? 1 - j : j;
            for (std::size_t d = 0; d < true_mu[0].size(); ++d) {
                me = std::max(me, (double)std::fabs(got_mu[j][d] - true_mu[ref][d]));
                be = std::max(be, (double)std::fabs(got_b[j][d] - true_b[ref][d])
                                    / (double)true_b[ref][d]);
            }
        }
        if (me + be < mu_err + b_err) { mu_err = me; b_err = be; }
    }
}

int main() {
    std::printf("==================================================\n");
    std::printf("  LaplaceEmission vector observation tests\n");
    std::printf("==================================================\n\n");

    // ---- 0. 静态检查 ----
    static_assert(std::is_same_v<EmissionTraits<LaplaceEmission<>>::ObsType, double>);
    static_assert(std::is_same_v<EmissionTraits<LaplaceEmission<float, 3>>::ObsType,
                                 std::vector<float>>);
    static_assert(std::is_same_v<LaplaceEmission<>, LaplaceEmission<double, 1>>);

    // ---- 1. D=1 标量：log_prob 与解析式一致 ----
    {
        LaplaceEmission<double> e(1);
        e.mu = {0.3}; e.b = {1.7};
        double y = -0.8;
        double want = -std::log(2.0 * 1.7) - std::fabs(y - 0.3) / 1.7;
        char buf[96];
        std::snprintf(buf, sizeof(buf), "log_prob=%.12f", e.log_prob(0, y));
        check(std::fabs(e.log_prob(0, y) - want) < 1e-12,
              "D=1 log_prob matches closed form", buf);
        check(e.n_params() == 2, "D=1 n_params == 2K", "K=1");
    }

    // ---- 2. D=3 向量：log_prob == 各维标量 Laplace 之和 ----
    {
        LaplaceEmission<double, 3> e3(1);
        e3.mu = {{0.3, -1.0, 2.0}};
        e3.b  = {{0.5, 1.0, 1.5}};
        std::vector<double> y = {-0.2, 0.4, 1.1};

        double vec_lp = e3.log_prob(0, y);
        double sum_lp = 0.0;
        for (int d = 0; d < 3; ++d) {
            LaplaceEmission<double> e1(1);
            e1.mu = {e3.mu[0][d]};
            e1.b  = {e3.b[0][d]};
            sum_lp += e1.log_prob(0, y[d]);
        }
        char buf[128];
        std::snprintf(buf, sizeof(buf), "vec=%.12f sum=%.12f", vec_lp, sum_lp);
        check(std::fabs(vec_lp - sum_lp) < 1e-12,
              "D=3 log_prob equals product of per-dim", buf);

        check(e3.n_params() == 2 * 1 * 3, "D=3 n_params == 2KD", "K=1 D=3");
    }

    // ---- 3. D=3：采样形状 + EM 恢复 mu / b ----
    {
        LaplaceEmission<double, 3> truth(2);
        truth.mu = {{-2.0, 0.0, 2.0}, {2.0, 0.0, -2.0}};
        truth.b  = {{0.5, 1.0, 1.5}, {1.0, 0.5, 1.0}};

        auto Y = simulate<double>(6000, 2, {0.5, 0.5},
                                  {{0.95, 0.05}, {0.05, 0.95}}, truth, 21);
        char buf[192];
        std::snprintf(buf, sizeof(buf), "T=%d D=%d", (int)Y.size(), (int)Y[0].size());
        check((int)Y.size() == 6000 && (int)Y[0].size() == 3,
              "D=3 sample shape is T x 3", buf);

        HmmImpl<double, LaplaceEmission<double, 3>> m(truth);
        m.pi = {0.5, 0.5};
        m.A  = {{0.95, 0.05}, {0.05, 0.95}};
        m.emission.mu = {{-1.0, 0.5, 1.0}, {1.0, -0.5, -1.0}};
        m.emission.b  = {{1.0, 1.0, 1.0}, {1.0, 1.0, 1.0}};

        auto fr = m.fit(Y, 80, 1e-8, false);
        double mu_err = 0, b_err = 0;
        label_err(m.emission.mu, m.emission.b, truth.mu, truth.b, mu_err, b_err);
        std::snprintf(buf, sizeof(buf),
                      "err_mu=%.3f err_b=%.1f%% iters=%d", mu_err, b_err * 100, fr.n_iter);
        check(mu_err < 0.30, "D=3 EM recovers mu (+/-0.30)", buf);
        check(b_err < 0.15, "D=3 EM recovers b (+/-15%)", buf);

        bool mono = true;
        for (std::size_t i = 1; i < fr.logL_history.size(); ++i)
            if (fr.logL_history[i] < fr.logL_history[i - 1] - 1e-8) mono = false;
        std::snprintf(buf, sizeof(buf), "logL %.2f -> %.2f in %d iters",
                      fr.logL_history.front(), fr.logL_history.back(), fr.n_iter);
        check(mono, "D=3 EM logL monotone", buf);

        auto vit = m.viterbi(Y);
        auto pd  = m.posterior_decoding(Y);
        auto fb  = m.forward_backward(Y);
        check((int)vit.size() == 6000 && (int)pd.size() == 6000
              && (int)fb.gamma.size() == 6000,
              "D=3 viterbi / posterior_decoding / forward_backward", "T=6000");
    }

    // ---- 4. float + D=2：EM 恢复 ----
    {
        LaplaceEmission<float, 2> truth(2);
        truth.mu = {{-1.5f, 1.5f}, {1.5f, -1.5f}};
        truth.b  = {{0.7f, 0.7f}, {0.7f, 0.7f}};

        auto Y = simulate<float>(8000, 2, {0.5f, 0.5f},
                                 {{0.95f, 0.05f}, {0.05f, 0.95f}}, truth, 9);

        HmmImpl<float, LaplaceEmission<float, 2>> m(truth);
        m.pi = {0.5f, 0.5f};
        m.A  = {{0.95f, 0.05f}, {0.05f, 0.95f}};
        m.emission.mu = {{-0.5f, 0.5f}, {0.5f, -0.5f}};
        auto fr = m.fit(Y, 80, 1e-6f, false);

        double mu_err = 0, b_err = 0;
        label_err(m.emission.mu, m.emission.b, truth.mu, truth.b, mu_err, b_err);
        char buf[160];
        std::snprintf(buf, sizeof(buf), "err_mu=%.3f err_b=%.1f%% iters=%d",
                      mu_err, b_err * 100, fr.n_iter);
        check(mu_err < 0.30, "float D=2 EM recovers mu (+/-0.30)", buf);
        check(b_err < 0.20, "float D=2 EM recovers b (+/-20%)", buf);
    }

    // ---- 5. HSMM 链路：向量发射的 sample + fit ----
    {
        LaplaceEmission<double, 3> em(2);
        em.mu = {{-2.0, 0.0, 2.0}, {2.0, 0.0, -2.0}};
        em.b  = {{0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}};

        HSMMImpl<double, LaplaceEmission<double, 3>> h;
        h.init(2, 3, em);
        h.pi  = {0.5, 0.5};
        h.A   = {{0.0, 1.0}, {1.0, 0.0}};
        h.dur = {{0.5, 0.3, 0.2}, {0.5, 0.3, 0.2}};

        auto s = h.sample(400, 2);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "T=%d D=%d",
                      (int)s.y.size(), (int)s.y[0].size());
        check((int)s.y.size() == 400 && (int)s.y[0].size() == 3,
              "HSMM vector sample shape", buf);

        auto fr = h.fit(s.y, 20, 1e-7, false);
        std::snprintf(buf, sizeof(buf), "logL=%.2f iters=%d", fr.logL, fr.n_iter);
        check(std::isfinite(fr.logL), "HSMM vector emission fit", buf);
    }

    // ---- 6. make_hmm 自动推断 ----
    {
        LaplaceEmission<double, 4> em(2);
        auto model = make_hmm(em);
        static_assert(std::is_same_v<decltype(model),
                                     HmmImpl<double, LaplaceEmission<double, 4>>>);
        std::vector<std::vector<double>> y(30, std::vector<double>(4, 0.0));
        double ll = model.log_likelihood(y);
        check(std::isfinite(ll), "make_hmm infers D=4 emission", "finite logL");
    }

    std::printf("\n==================================================\n");
    std::printf("  Results: %d failed\n", g_fails);
    std::printf("==================================================\n");
    return g_fails ? 1 : 0;
}
