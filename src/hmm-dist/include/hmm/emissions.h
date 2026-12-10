// emissions.h — emission probability distributions (float/double templated)
//
// Each emission type provides:
//   - log_prob(y, theta)   : log b_j(y | theta)   (inference, returns Scalar)
//   - m_step(Y, w)         : closed-form MLE update from weighted samples
//   - n_params()           : number of free parameters (for model comparison)
//
// All numeric parameters and log-denominators are templated on `Scalar`,
// so every emission family instantiates cleanly in float or double without
// any call-site change beyond choosing the template parameter.
//
// StudentTEmission, HuberEmission and LaplaceEmission additionally take a
// dimension `D`:
//   StudentTEmission<double>     → scalar observations (D = 1, default)
//   StudentTEmission<double, 3>  → 3-D vector observations
// Other emissions are either scalar/int by nature (Gaussian, Discrete,
// Poisson) or carry a runtime dimension D (Independent/Multivariate Gaussian).

#pragma once

#define _USE_MATH_DEFINES
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <vector>
#include <cassert>
#include <limits>
#include <random>
#include <type_traits>

namespace hmm {

// ============================================================
// Discrete (categorical) emission — K states × M symbols
//   observation type = int (symbol index 0..M-1), log-density in Scalar
// ============================================================
template <typename Scalar = double>
struct DiscreteEmission {
    int K;
    int M;
    std::vector<std::vector<Scalar>> prob;

    DiscreteEmission() : K(0), M(0) {}
    DiscreteEmission(int k, int m)
        : K(k), M(m), prob(k, std::vector<Scalar>(m, Scalar(1) / Scalar(m))) {}

    inline Scalar log_prob(int j, int y) const {
        assert(y >= 0 && y < M && j >= 0 && j < K);
        Scalar p = prob[j][y];
        return (p > Scalar(0)) ? std::log(p) : -std::numeric_limits<Scalar>::infinity();
    }

    void m_step(const std::vector<int>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar pseudocount = Scalar(1e-3)) {
        int T = static_cast<int>(Y.size());
        std::vector<std::vector<Scalar>> accum(K, std::vector<Scalar>(M, pseudocount));
        std::vector<Scalar> state_sum(K, pseudocount * Scalar(M));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j) {
                accum[j][Y[t]] += w[t][j];
                state_sum[j]   += w[t][j];
            }
        for (int j = 0; j < K; ++j) {
            Scalar s = state_sum[j];
            for (int m = 0; m < M; ++m)
                prob[j][m] = accum[j][m] / s;
        }
    }

    int n_params() const { return K * (M - 1); }
};

// ============================================================
// Scalar Gaussian emission — each state: (mu_j, sigma_j^2) in Scalar
// ============================================================
template <typename Scalar = double>
struct GaussianEmission {
    int K;
    std::vector<Scalar> mu;
    std::vector<Scalar> sigma2;

    GaussianEmission() : K(0) {}
    GaussianEmission(int k)
        : K(k), mu(k, Scalar(0)), sigma2(k, Scalar(1)) {}

    inline Scalar log_prob(int j, Scalar y) const {
        Scalar s2 = sigma2[j];
        if (s2 <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
        Scalar d = y - mu[j];
        return -Scalar(0.5) * (std::log(Scalar(2) * Scalar(M_PI) * s2) + d * d / s2);
    }

    void m_step(const std::vector<Scalar>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_var = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> Nj(K, Scalar(0)), sumy(K, Scalar(0));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j) {
                Nj[j]   += w[t][j];
                sumy[j] += w[t][j] * Y[t];
            }
        for (int j = 0; j < K; ++j)
            if (Nj[j] > Scalar(0)) mu[j] = sumy[j] / Nj[j];
        for (int j = 0; j < K; ++j) {
            if (Nj[j] <= Scalar(0)) { sigma2[j] = min_var; continue; }
            Scalar sumsq = Scalar(0);
            for (int t = 0; t < T; ++t) {
                Scalar d = Y[t] - mu[j];
                sumsq += w[t][j] * d * d;
            }
            sigma2[j] = std::max(sumsq / Nj[j], min_var);
        }
    }

    int n_params() const { return 2 * K; }
};

// ============================================================
// Poisson emission — each state: rate lambda_j in Scalar
// ============================================================
template <typename Scalar = double>
struct PoissonEmission {
    int K;
    std::vector<Scalar> lambda;

    PoissonEmission() : K(0) {}
    PoissonEmission(int k)
        : K(k), lambda(k, Scalar(1)) {}

    inline Scalar log_prob(int j, int y) const {
        if (y < 0) return -std::numeric_limits<Scalar>::infinity();
        Scalar l = lambda[j];
        if (l <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
        return Scalar(y) * std::log(l) - l - std::lgamma(Scalar(y + 1));
    }

    void m_step(const std::vector<int>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_lambda = Scalar(1e-6)) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> Nj(K, Scalar(0)), sumy(K, Scalar(0));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j) {
                Nj[j]   += w[t][j];
                sumy[j] += w[t][j] * Scalar(Y[t]);
            }
        for (int j = 0; j < K; ++j)
            if (Nj[j] > Scalar(0)) lambda[j] = std::max(sumy[j] / Nj[j], min_lambda);
    }

    int n_params() const { return K; }
};

// ============================================================
// IndependentGaussianEmission — diagonal-covariance multivariate
//   Per-dim Gaussian, Scalar parameters, D-dim vector observations
// ============================================================
template <typename Scalar = double>
struct IndependentGaussianEmission {
    int K;
    int D;
    std::vector<std::vector<Scalar>> mu;
    std::vector<std::vector<Scalar>> sigma2;

    IndependentGaussianEmission() : K(0), D(0) {}
    IndependentGaussianEmission(int k, int d)
        : K(k), D(d),
          mu(k, std::vector<Scalar>(d, Scalar(0))),
          sigma2(k, std::vector<Scalar>(d, Scalar(1))) {}

    inline Scalar log_prob(int j, const std::vector<Scalar>& y) const {
        Scalar lp = Scalar(0);
        for (int d = 0; d < D; ++d) {
            Scalar s2 = sigma2[j][d];
            if (s2 <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
            Scalar diff = y[d] - mu[j][d];
            lp += -Scalar(0.5) * (std::log(Scalar(2) * Scalar(M_PI) * s2)
                                  + diff * diff / s2);
        }
        return lp;
    }

    void m_step(const std::vector<std::vector<Scalar>>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_var = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> Nj(K, Scalar(0));
        std::vector<std::vector<Scalar>> sumy(K, std::vector<Scalar>(D, Scalar(0)));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j) {
                Scalar wt = w[t][j];
                Nj[j] += wt;
                for (int d = 0; d < D; ++d) sumy[j][d] += wt * Y[t][d];
            }
        for (int j = 0; j < K; ++j)
            if (Nj[j] > Scalar(0))
                for (int d = 0; d < D; ++d) mu[j][d] = sumy[j][d] / Nj[j];
        for (int j = 0; j < K; ++j) {
            if (Nj[j] <= Scalar(0)) {
                for (int d = 0; d < D; ++d) sigma2[j][d] = min_var;
                continue;
            }
            for (int d = 0; d < D; ++d) {
                Scalar sv = Scalar(0);
                for (int t = 0; t < T; ++t) {
                    Scalar diff = Y[t][d] - mu[j][d];
                    sv += w[t][j] * diff * diff;
                }
                sigma2[j][d] = std::max(sv / Nj[j], min_var);
            }
        }
    }

    int n_params() const { return K * 2 * D; }
};

// ============================================================
// MultivariateGaussianEmission — full D×D covariance per state
//   Cholesky-based log-density, Scalar throughout
// ============================================================
template <typename Scalar = double>
struct MultivariateGaussianEmission {
    int K;
    int D;
    std::vector<std::vector<Scalar>> mu;
    std::vector<std::vector<Scalar>> Sigma;

    MultivariateGaussianEmission() : K(0), D(0) {}
    MultivariateGaussianEmission(int k, int d)
        : K(k), D(d),
          mu(k, std::vector<Scalar>(d, Scalar(0))),
          Sigma(k, std::vector<Scalar>(d * d, Scalar(0))) {
        for (int j = 0; j < k; ++j) {
            for (int i = 0; i < d; ++i) Sigma[j][i * d + i] = Scalar(1);
            force_symmetric(Sigma[j], d);
        }
    }

    static void force_symmetric(std::vector<Scalar>& cov, int Dim) {
        for (int i = 0; i < Dim; ++i)
            for (int k = 0; k < i; ++k) {
                Scalar avg = Scalar(0.5) * (cov[i * Dim + k] + cov[k * Dim + i]);
                cov[i * Dim + k] = cov[k * Dim + i] = avg;
            }
    }

    static bool cholesky(const std::vector<Scalar>& A, int Dim,
                         std::vector<Scalar>& L) {
        L.assign(Dim * Dim, Scalar(0));
        for (int i = 0; i < Dim; ++i) {
            for (int j = 0; j <= i; ++j) {
                Scalar s = A[i * Dim + j];
                for (int k = 0; k < j; ++k) s -= L[i * Dim + k] * L[j * Dim + k];
                if (i == j) {
                    if (s <= Scalar(0)) return false;
                    L[i * Dim + i] = std::sqrt(s);
                } else {
                    L[i * Dim + j] = s / L[j * Dim + j];
                }
            }
        }
        return true;
    }

    static Scalar log_det_from_chol(const std::vector<Scalar>& L, int Dim) {
        Scalar ld = Scalar(0);
        for (int i = 0; i < Dim; ++i) ld += Scalar(2) * std::log(L[i * Dim + i]);
        return ld;
    }

    static Scalar mahalanobis_from_chol(const std::vector<Scalar>& L, int Dim,
                                        const std::vector<Scalar>& delta) {
        std::vector<Scalar> z(Dim);
        for (int i = 0; i < Dim; ++i) {
            Scalar s = delta[i];
            for (int k = 0; k < i; ++k) s -= L[i * Dim + k] * z[k];
            z[i] = s / L[i * Dim + i];
        }
        Scalar m = Scalar(0);
        for (int i = 0; i < Dim; ++i) m += z[i] * z[i];
        return m;
    }

    inline Scalar log_prob(int j, const std::vector<Scalar>& y) const {
        if (j < 0 || j >= K || (int)y.size() != D || D <= 0)
            return -std::numeric_limits<Scalar>::infinity();
        std::vector<Scalar> L;
        if (!cholesky(Sigma[j], D, L))
            return -std::numeric_limits<Scalar>::infinity();
        Scalar logDet = log_det_from_chol(L, D);
        std::vector<Scalar> delta(D);
        for (int d = 0; d < D; ++d) delta[d] = y[d] - mu[j][d];
        Scalar maha = mahalanobis_from_chol(L, D, delta);
        return -Scalar(0.5) * (Scalar(D) * std::log(Scalar(2) * Scalar(M_PI)) + logDet + maha);
    }

    void m_step(const std::vector<std::vector<Scalar>>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_var = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> Nj(K, Scalar(0));
        std::vector<std::vector<Scalar>> sumy(K, std::vector<Scalar>(D, Scalar(0)));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j) {
                Scalar wt = w[t][j];
                Nj[j] += wt;
                for (int d = 0; d < D; ++d) sumy[j][d] += wt * Y[t][d];
            }
        for (int j = 0; j < K; ++j)
            if (Nj[j] > Scalar(0))
                for (int d = 0; d < D; ++d) mu[j][d] = sumy[j][d] / Nj[j];

        for (int j = 0; j < K; ++j) {
            if (Nj[j] <= Scalar(0)) {
                for (int i = 0; i < D; ++i)
                    for (int k = 0; k < D; ++k)
                        Sigma[j][i * D + k] = (i == k) ? min_var : Scalar(0);
                continue;
            }
            std::vector<Scalar> cov(D * D, Scalar(0));
            for (int t = 0; t < T; ++t) {
                Scalar wt = w[t][j];
                if (wt <= Scalar(0)) continue;
                std::vector<Scalar> delta(D);
                for (int d = 0; d < D; ++d) delta[d] = Y[t][d] - mu[j][d];
                for (int i = 0; i < D; ++i)
                    for (int k = 0; k < D; ++k)
                        cov[i * D + k] += wt * delta[i] * delta[k];
            }
            for (auto& c : cov) c /= Nj[j];
            for (int i = 0; i < D; ++i) cov[i * D + i] += min_var;
            std::vector<Scalar> Lprobe;
            Scalar regen = min_var;
            for (int attempt = 0; attempt < 5 && !cholesky(cov, D, Lprobe); ++attempt) {
                regen *= Scalar(10);
                for (int i = 0; i < D; ++i) cov[i * D + i] += regen;
            }
            Sigma[j] = std::move(cov);
            force_symmetric(Sigma[j], D);
        }
    }

    int n_params() const { return K * (D + D * (D + 1) / 2); }
};

// ============================================================
// Student-t emission — nu shared across states, ECM update
//
// 观测既可以是标量（D = 1）也可以是 D 维向量（D > 1）：
//   StudentTEmission<double>     观测类型 double
//   StudentTEmission<double, 3>  观测类型 std::vector<double>（3 维）
// D > 1 时为椭圆多元 t：共享自由度 nu + 对角尺度矩阵 Σ = diag(σ_1²..σ_D²)，
// 密度 ∝ (1 + δ²/nu)^(-(nu+D)/2)，δ² = Σ_d (y_d-μ_d)²/σ_d²。
// D = 1 时与原标量实现数值完全等价（向后兼容）。
// ============================================================
template <typename Scalar = double, int D = 1>
struct StudentTEmission {
    static_assert(D >= 1, "D must be >= 1");
    static constexpr int Dim = D;
    using ObsType = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;
    using Param   = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;

    int K;
    std::vector<Param> mu;      // 每状态的 D 维位置参数
    std::vector<Param> sigma2;  // 每状态的 D 维尺度参数
    Scalar nu;

    StudentTEmission() : K(0), nu(Scalar(10)) {}
    explicit StudentTEmission(int k) : K(k), nu(Scalar(10)) { init_params(); }

    void init_params() {
        if constexpr (D == 1) {
            mu.assign(K, Scalar(0));
            sigma2.assign(K, Scalar(1));
        } else {
            mu.assign(K, std::vector<Scalar>(D, Scalar(0)));
            sigma2.assign(K, std::vector<Scalar>(D, Scalar(1)));
        }
    }

    // ---- 维度无关的取值/写值辅助 -------------------------------------
    static Scalar obs_at(const ObsType& y, int d) {
        if constexpr (D == 1) { (void)d; return y; }
        else { return y[d]; }
    }
    Scalar get_mu(int j, int d) const {
        if constexpr (D == 1) { (void)d; return mu[j]; }
        else { return mu[j][d]; }
    }
    void set_mu(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; mu[j] = v; }
        else { mu[j][d] = v; }
    }
    Scalar get_sigma2(int j, int d) const {
        if constexpr (D == 1) { (void)d; return sigma2[j]; }
        else { return sigma2[j][d]; }
    }
    void set_sigma2(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; sigma2[j] = v; }
        else { sigma2[j][d] = v; }
    }

    // δ² = Σ_d (y_d - μ_d)² / σ_d²
    inline Scalar delta2(int j, const ObsType& y) const {
        Scalar d2 = Scalar(0);
        for (int d = 0; d < D; ++d) {
            Scalar diff = obs_at(y, d) - get_mu(j, d);
            d2 += diff * diff / get_sigma2(j, d);
        }
        return d2;
    }

    inline Scalar log_prob(int j, const ObsType& y) const {
        Scalar log_scale = Scalar(0), d2 = Scalar(0);
        for (int d = 0; d < D; ++d) {
            Scalar s2 = get_sigma2(j, d);
            if (s2 <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
            Scalar diff = obs_at(y, d) - get_mu(j, d);
            d2 += diff * diff / s2;
            log_scale += Scalar(0.5) * std::log(s2);
        }
        return std::lgamma((nu + Scalar(D)) / Scalar(2)) - std::lgamma(nu / Scalar(2))
             - Scalar(0.5) * Scalar(D) * std::log(nu * Scalar(M_PI))
             - log_scale
             - Scalar(0.5) * (nu + Scalar(D)) * std::log(Scalar(1) + d2 / nu);
    }

    inline Scalar robust_weight(int j, const ObsType& y) const {
        return (nu + Scalar(D)) / (nu + delta2(j, y));
    }

    void m_step(const std::vector<ObsType>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_var = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> Nj(K, Scalar(0));
        std::vector<std::vector<Scalar>> sumy(K, std::vector<Scalar>(D, Scalar(0)));
        std::vector<std::vector<Scalar>> sumsq(K, std::vector<Scalar>(D, Scalar(0)));

        // 均值：按稳健权重 u = (nu+D)/(nu+δ²) 加权
        for (int j = 0; j < K; ++j) {
            for (int t = 0; t < T; ++t) {
                Scalar u = robust_weight(j, Y[t]) * w[t][j];
                Nj[j] += u;
                for (int d = 0; d < D; ++d) sumy[j][d] += u * obs_at(Y[t], d);
            }
            if (Nj[j] > Scalar(0))
                for (int d = 0; d < D; ++d) set_mu(j, d, sumy[j][d] / Nj[j]);
        }
        // 尺度
        for (int j = 0; j < K; ++j) {
            if (Nj[j] <= Scalar(0)) {
                for (int d = 0; d < D; ++d) set_sigma2(j, d, min_var);
                continue;
            }
            for (int t = 0; t < T; ++t) {
                Scalar u = robust_weight(j, Y[t]) * w[t][j];
                for (int d = 0; d < D; ++d) {
                    Scalar diff = obs_at(Y[t], d) - get_mu(j, d);
                    sumsq[j][d] += u * diff * diff;
                }
            }
            for (int d = 0; d < D; ++d)
                set_sigma2(j, d, std::max(sumsq[j][d] / Nj[j], min_var));
        }
        // nu: exact ECM update (Peel & McLachlan 2000)，多元形式共享 nu
        auto digamma = [](Scalar x) {
            Scalar r = Scalar(0);
            while (x < Scalar(6)) { r -= Scalar(1) / x; x += Scalar(1); }
            Scalar inv = Scalar(1) / x, inv2 = inv * inv;
            r += std::log(x) - Scalar(0.5) * inv
               - inv2 * (Scalar(1)/Scalar(12)
               - inv2 * (Scalar(1)/Scalar(120)
               - inv2 * (Scalar(1)/Scalar(252)
               - inv2 * (Scalar(1)/Scalar(240)))));
            return r;
        };
        auto Q = [&](Scalar v) {
            Scalar hp = digamma((nu + Scalar(D)) / Scalar(2));
            Scalar s = Scalar(0);
            for (int j = 0; j < K; ++j)
                for (int t = 0; t < T; ++t) {
                    Scalar z2 = delta2(j, Y[t]);
                    Scalar u  = (nu + Scalar(D)) / (nu + z2);
                    Scalar h  = hp - std::log((z2 + nu) / Scalar(2));
                    s += w[t][j] * (Scalar(0.5) * v * std::log(Scalar(0.5) * v)
                                    - std::lgamma(Scalar(0.5) * v)
                                    + (Scalar(0.5) * v - Scalar(1)) * h
                                    - Scalar(0.5) * v * u);
                }
            return s;
        };
        Scalar lo = Scalar(1.1), hi = Scalar(120);
        const Scalar gr = Scalar(0.6180339887498949);
        Scalar c = hi - gr * (hi - lo), f = hi - gr * (hi - c);
        Scalar fc = Q(c), ff = Q(f);
        for (int it = 0; it < 60; ++it) {
            if (fc > ff) { hi = c; c = f; fc = ff; f = hi - gr * (hi - lo); ff = Q(f); }
            else         { lo = f; f = c; ff = fc; c = lo + gr * (hi - lo); fc = Q(c); }
        }
        nu = Scalar(0.5) * (lo + hi);
    }

    int n_params() const { return 2 * K * D + 1; }
};

// ============================================================
// Huber rho-scattered emission (tau fixed, IRLS)
//
// 观测支持标量（D = 1）与 D 维向量（D > 1）：
//   HuberEmission<double>     观测类型 double
//   HuberEmission<double, 3>  观测类型 std::vector<double>（3 维）
// D > 1 时按各维独立的 Huber 密度相乘（对角尺度），
// 每维单独做 IRLS 更新；D = 1 时与原标量实现完全一致。
// ============================================================
template <typename Scalar = double, int D = 1>
struct HuberEmission {
    static_assert(D >= 1, "D must be >= 1");
    static constexpr int Dim = D;
    using ObsType = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;
    using Param   = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;

    int K;
    std::vector<Param> mu;
    std::vector<Param> sigma2;
    Scalar tau;

    HuberEmission() : K(0), tau(Scalar(1.345)) {}
    explicit HuberEmission(int k, Scalar tau_ = Scalar(1.345))
        : K(k), tau(tau_) { init_params(); }

    void init_params() {
        if constexpr (D == 1) {
            mu.assign(K, Scalar(0));
            sigma2.assign(K, Scalar(1));
        } else {
            mu.assign(K, std::vector<Scalar>(D, Scalar(0)));
            sigma2.assign(K, std::vector<Scalar>(D, Scalar(1)));
        }
    }

    static Scalar obs_at(const ObsType& y, int d) {
        if constexpr (D == 1) { (void)d; return y; }
        else { return y[d]; }
    }
    Scalar get_mu(int j, int d) const {
        if constexpr (D == 1) { (void)d; return mu[j]; }
        else { return mu[j][d]; }
    }
    void set_mu(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; mu[j] = v; }
        else { mu[j][d] = v; }
    }
    Scalar get_sigma2(int j, int d) const {
        if constexpr (D == 1) { (void)d; return sigma2[j]; }
        else { return sigma2[j][d]; }
    }
    void set_sigma2(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; sigma2[j] = v; }
        else { sigma2[j][d] = v; }
    }

    inline Scalar rho(Scalar z) const {
        Scalar a = std::fabs(z);
        return (a <= tau) ? Scalar(0.5) * z * z : tau * a - Scalar(0.5) * tau * tau;
    }

    // 单维 Huber 密度的归一化常数（与 D 无关，故提到循环外）
    inline Scalar log_norm() const {
        Scalar phit = std::exp(-Scalar(0.5) * tau * tau) / std::sqrt(Scalar(2) * Scalar(M_PI));
        Scalar Phit = Scalar(0.5) * (Scalar(1) + std::erf(tau / std::sqrt(Scalar(2))));
        return std::log(std::sqrt(Scalar(2) * Scalar(M_PI)) * (Scalar(2) * Phit - Scalar(1))
                        + Scalar(2) * phit / tau);
    }

    inline Scalar log_prob(int j, const ObsType& y) const {
        const Scalar logC = log_norm();
        Scalar lp = Scalar(0);
        for (int d = 0; d < D; ++d) {
            Scalar s2 = get_sigma2(j, d);
            if (s2 <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
            Scalar s = std::sqrt(s2);
            lp += -rho((obs_at(y, d) - get_mu(j, d)) / s) - std::log(s) - logC;
        }
        return lp;
    }

    void m_step(const std::vector<ObsType>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_var = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        const Scalar eps = Scalar(1e-9);
        for (int j = 0; j < K; ++j) {
            for (int d = 0; d < D; ++d) {
                Scalar m = get_mu(j, d), v = std::sqrt(get_sigma2(j, d));
                for (int it = 0; it < 25; ++it) {
                    Scalar sw = Scalar(0), sy = Scalar(0);
                    for (int t = 0; t < T; ++t) {
                        Scalar z = (obs_at(Y[t], d) - m) / v;
                        Scalar wt = w[t][j] * ((std::fabs(z) <= tau) ? Scalar(1) : tau / std::fabs(z));
                        sw += wt; sy += wt * obs_at(Y[t], d);
                    }
                    if (sw <= Scalar(0)) break;
                    Scalar m_new = sy / sw;
                    Scalar sv = Scalar(0);
                    for (int t = 0; t < T; ++t) {
                        Scalar z = (obs_at(Y[t], d) - m_new) / v;
                        Scalar wt = w[t][j] * ((std::fabs(z) <= tau) ? Scalar(1) : tau / std::fabs(z));
                        Scalar diff = obs_at(Y[t], d) - m_new;
                        sv += wt * diff * diff;
                    }
                    Scalar v_new = std::sqrt(std::max(sv / sw, min_var));
                    if (std::fabs(m_new - m) < eps && std::fabs(v_new - v) < eps) {
                        m = m_new; v = v_new; break;
                    }
                    m = m_new; v = v_new;
                }
                set_mu(j, d, m);
                set_sigma2(j, d, std::max(v * v, min_var));
            }
        }
    }

    int n_params() const { return 2 * K * D; }
};

// ============================================================
// Laplace (double-exponential) emission — location mu, scale b
//
// 观测支持标量（D = 1）与 D 维向量（D > 1）：
//   LaplaceEmission<double>     观测类型 double
//   LaplaceEmission<double, 3>  观测类型 std::vector<double>（3 维）
// D > 1 时按各维独立的 Laplace 密度相乘（对角尺度）。
// M-step：位置 = 加权中位数（IRLS 迭代收敛），尺度 = 加权平均绝对偏差。
// ============================================================
template <typename Scalar = double, int D = 1>
struct LaplaceEmission {
    static_assert(D >= 1, "D must be >= 1");
    static constexpr int Dim = D;
    using ObsType = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;
    using Param   = std::conditional_t<D == 1, Scalar, std::vector<Scalar>>;

    int K;
    std::vector<Param> mu;   // 位置参数
    std::vector<Param> b;    // 尺度参数（> 0）

    LaplaceEmission() : K(0) {}
    explicit LaplaceEmission(int k) : K(k) { init_params(); }

    void init_params() {
        if constexpr (D == 1) {
            mu.assign(K, Scalar(0));
            b.assign(K, Scalar(1));
        } else {
            mu.assign(K, std::vector<Scalar>(D, Scalar(0)));
            b.assign(K, std::vector<Scalar>(D, Scalar(1)));
        }
    }

    static Scalar obs_at(const ObsType& y, int d) {
        if constexpr (D == 1) { (void)d; return y; }
        else { return y[d]; }
    }
    Scalar get_mu(int j, int d) const {
        if constexpr (D == 1) { (void)d; return mu[j]; }
        else { return mu[j][d]; }
    }
    void set_mu(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; mu[j] = v; }
        else { mu[j][d] = v; }
    }
    Scalar get_b(int j, int d) const {
        if constexpr (D == 1) { (void)d; return b[j]; }
        else { return b[j][d]; }
    }
    void set_b(int j, int d, Scalar v) {
        if constexpr (D == 1) { (void)d; b[j] = v; }
        else { b[j][d] = v; }
    }

    inline Scalar log_prob(int j, const ObsType& y) const {
        Scalar lp = Scalar(0);
        for (int d = 0; d < D; ++d) {
            Scalar bd = get_b(j, d);
            if (bd <= Scalar(0)) return -std::numeric_limits<Scalar>::infinity();
            lp += -std::log(Scalar(2) * bd)
                  - std::fabs(obs_at(y, d) - get_mu(j, d)) / bd;
        }
        return lp;
    }

    void m_step(const std::vector<ObsType>& Y,
                const std::vector<std::vector<Scalar>>& w,
                Scalar min_scale = Scalar(1e-4)) {
        int T = static_cast<int>(Y.size());
        const Scalar eps = Scalar(1e-9);
        for (int j = 0; j < K; ++j) {
            for (int d = 0; d < D; ++d) {
                // 位置：加权中位数（IRLS: 权重 ∝ 1/|y-mu|）
                Scalar m = get_mu(j, d);
                for (int it = 0; it < 60; ++it) {
                    Scalar sw = Scalar(0), sy = Scalar(0);
                    for (int t = 0; t < T; ++t) {
                        Scalar diff = obs_at(Y[t], d) - m;
                        Scalar wt = w[t][j] / std::max(std::fabs(diff), Scalar(1e-12));
                        sw += wt; sy += wt * obs_at(Y[t], d);
                    }
                    if (sw <= Scalar(0)) break;
                    Scalar m_new = sy / sw;
                    if (std::fabs(m_new - m) <= eps * (Scalar(1) + std::fabs(m))) {
                        m = m_new; break;
                    }
                    m = m_new;
                }
                set_mu(j, d, m);
                // 尺度：加权平均绝对偏差
                Scalar N = Scalar(0), S = Scalar(0);
                for (int t = 0; t < T; ++t) {
                    N += w[t][j];
                    S += w[t][j] * std::fabs(obs_at(Y[t], d) - m);
                }
                set_b(j, d, N > Scalar(0) ? std::max(S / N, min_scale) : min_scale);
            }
        }
    }

    int n_params() const { return 2 * K * D; }
};

// ============================================================
// EmissionTraits — static dispatch from Emission<T> → ObsType / logp / mstep
// ============================================================
template <typename Emission> struct EmissionTraits;

template <typename Scalar>
struct EmissionTraits<DiscreteEmission<Scalar>> {
    using ScalarType = Scalar;
    using ObsType = int;
    static Scalar logp(const DiscreteEmission<Scalar>& e, int j, int y) { return e.log_prob(j, y); }
    static void mstep(DiscreteEmission<Scalar>& e, const std::vector<int>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar>
struct EmissionTraits<GaussianEmission<Scalar>> {
    using ScalarType = Scalar;
    using ObsType = Scalar;
    static Scalar logp(const GaussianEmission<Scalar>& e, int j, Scalar y) { return e.log_prob(j, y); }
    static void mstep(GaussianEmission<Scalar>& e, const std::vector<Scalar>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar>
struct EmissionTraits<PoissonEmission<Scalar>> {
    using ScalarType = Scalar;
    using ObsType = int;
    static Scalar logp(const PoissonEmission<Scalar>& e, int j, int y) { return e.log_prob(j, y); }
    static void mstep(PoissonEmission<Scalar>& e, const std::vector<int>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar>
struct EmissionTraits<IndependentGaussianEmission<Scalar>> {
    using ScalarType = Scalar;
    using ObsType = std::vector<Scalar>;
    static Scalar logp(const IndependentGaussianEmission<Scalar>& e, int j,
                       const std::vector<Scalar>& y) { return e.log_prob(j, y); }
    static void mstep(IndependentGaussianEmission<Scalar>& e,
                      const std::vector<std::vector<Scalar>>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar>
struct EmissionTraits<MultivariateGaussianEmission<Scalar>> {
    using ScalarType = Scalar;
    using ObsType = std::vector<Scalar>;
    static Scalar logp(const MultivariateGaussianEmission<Scalar>& e, int j,
                       const std::vector<Scalar>& y) { return e.log_prob(j, y); }
    static void mstep(MultivariateGaussianEmission<Scalar>& e,
                      const std::vector<std::vector<Scalar>>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar, int D>
struct EmissionTraits<StudentTEmission<Scalar, D>> {
    using ScalarType = Scalar;
    using ObsType = typename StudentTEmission<Scalar, D>::ObsType;
    static Scalar logp(const StudentTEmission<Scalar, D>& e, int j, const ObsType& y) {
        return e.log_prob(j, y);
    }
    static void mstep(StudentTEmission<Scalar, D>& e, const std::vector<ObsType>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar, int D>
struct EmissionTraits<HuberEmission<Scalar, D>> {
    using ScalarType = Scalar;
    using ObsType = typename HuberEmission<Scalar, D>::ObsType;
    static Scalar logp(const HuberEmission<Scalar, D>& e, int j, const ObsType& y) {
        return e.log_prob(j, y);
    }
    static void mstep(HuberEmission<Scalar, D>& e, const std::vector<ObsType>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

template <typename Scalar, int D>
struct EmissionTraits<LaplaceEmission<Scalar, D>> {
    using ScalarType = Scalar;
    using ObsType = typename LaplaceEmission<Scalar, D>::ObsType;
    static Scalar logp(const LaplaceEmission<Scalar, D>& e, int j, const ObsType& y) {
        return e.log_prob(j, y);
    }
    static void mstep(LaplaceEmission<Scalar, D>& e, const std::vector<ObsType>& Y,
                      const std::vector<std::vector<Scalar>>& w) { e.m_step(Y, w); }
};

// ============================================================
// EmissionSampler — draws observations from a fitted emission
// ============================================================
template <typename E> struct EmissionSampler;

template <typename Scalar>
struct EmissionSampler<DiscreteEmission<Scalar>> {
    template <typename RNG>
    static int draw(const DiscreteEmission<Scalar>& e, int n, RNG& rng) {
        std::discrete_distribution<int> d(e.prob[n].begin(), e.prob[n].end());
        return d(rng);
    }
};

template <typename Scalar>
struct EmissionSampler<GaussianEmission<Scalar>> {
    template <typename RNG>
    static Scalar draw(const GaussianEmission<Scalar>& e, int n, RNG& rng) {
        std::normal_distribution<Scalar> d(e.mu[n], std::sqrt(e.sigma2[n]));
        return d(rng);
    }
};

template <typename Scalar>
struct EmissionSampler<PoissonEmission<Scalar>> {
    template <typename RNG>
    static int draw(const PoissonEmission<Scalar>& e, int n, RNG& rng) {
        std::poisson_distribution<int> d(e.lambda[n]);
        return d(rng);
    }
};

template <typename Scalar>
struct EmissionSampler<IndependentGaussianEmission<Scalar>> {
    template <typename RNG>
    static std::vector<Scalar> draw(const IndependentGaussianEmission<Scalar>& e,
                                     int n, RNG& rng) {
        int D = e.D;
        std::vector<Scalar> y(D);
        for (int d = 0; d < D; ++d) {
            std::normal_distribution<Scalar> zd(e.mu[n][d], std::sqrt(e.sigma2[n][d]));
            y[d] = zd(rng);
        }
        return y;
    }
};

template <typename Scalar>
struct EmissionSampler<MultivariateGaussianEmission<Scalar>> {
    template <typename RNG>
    static std::vector<Scalar> draw(const MultivariateGaussianEmission<Scalar>& e,
                                     int n, RNG& rng) {
        int D = e.D;
        std::vector<Scalar> L;
        MultivariateGaussianEmission<Scalar>::cholesky(e.Sigma[n], D, L);
        std::normal_distribution<Scalar> z0(Scalar(0), Scalar(1));
        std::vector<Scalar> z(D);
        for (int d = 0; d < D; ++d) z[d] = z0(rng);
        std::vector<Scalar> y(D);
        for (int i = 0; i < D; ++i) {
            Scalar v = e.mu[n][i];
            for (int k = 0; k <= i; ++k) v += L[i * D + k] * z[k];
            y[i] = v;
        }
        return y;
    }
};

template <typename Scalar, int D>
struct EmissionSampler<StudentTEmission<Scalar, D>> {
    using ObsType = typename StudentTEmission<Scalar, D>::ObsType;
    template <typename RNG>
    static ObsType draw(const StudentTEmission<Scalar, D>& e, int n, RNG& rng) {
        if constexpr (D == 1) {
            std::student_t_distribution<Scalar> d(e.nu);
            return e.mu[n] + std::sqrt(e.sigma2[n]) * d(rng);
        } else {
            // 椭圆多元 t：共享卡方混合变量 W ~ chi2(nu)
            std::chi_squared_distribution<Scalar> chi(e.nu);
            std::normal_distribution<Scalar> z0(Scalar(0), Scalar(1));
            Scalar w = chi(rng) / e.nu;
            std::vector<Scalar> y(D);
            for (int d = 0; d < D; ++d)
                y[d] = e.mu[n][d] + std::sqrt(e.sigma2[n][d] / w) * z0(rng);
            return y;
        }
    }
};

template <typename Scalar, int D>
struct EmissionSampler<HuberEmission<Scalar, D>> {
    using ObsType = typename HuberEmission<Scalar, D>::ObsType;
    template <typename RNG>
    static ObsType draw(const HuberEmission<Scalar, D>& e, int n, RNG& rng) {
        if constexpr (D == 1) return draw_one(e, n, 0, rng);
        else {
            std::vector<Scalar> y(D);
            for (int d = 0; d < D; ++d) y[d] = draw_one(e, n, d, rng);
            return y;
        }
    }
private:
    template <typename RNG>
    static Scalar draw_one(const HuberEmission<Scalar, D>& e, int n, int d, RNG& rng) {
        std::normal_distribution<Scalar> z0(Scalar(0), Scalar(1));
        std::uniform_real_distribution<Scalar> u(Scalar(0), Scalar(1));
        Scalar z = Scalar(0);
        for (int it = 0; it < 200; ++it) {
            z = z0(rng);
            if (std::log(u(rng)) <= Scalar(0.5) * z * z - e.rho(z)) break;
        }
        return e.get_mu(n, d) + std::sqrt(e.get_sigma2(n, d)) * z;
    }
};

template <typename Scalar, int D>
struct EmissionSampler<LaplaceEmission<Scalar, D>> {
    using ObsType = typename LaplaceEmission<Scalar, D>::ObsType;
    template <typename RNG>
    static ObsType draw(const LaplaceEmission<Scalar, D>& e, int n, RNG& rng) {
        if constexpr (D == 1) return draw_one(e, n, 0, rng);
        else {
            std::vector<Scalar> y(D);
            for (int d = 0; d < D; ++d) y[d] = draw_one(e, n, d, rng);
            return y;
        }
    }
private:
    // 逆 CDF 采样：u<0.5 → mu + b·ln(2u)，否则 mu - b·ln(2(1-u))
    template <typename RNG>
    static Scalar draw_one(const LaplaceEmission<Scalar, D>& e, int n, int d, RNG& rng) {
        std::uniform_real_distribution<Scalar> U(Scalar(0), Scalar(1));
        Scalar u = U(rng);
        if (u <= Scalar(0)) u = std::numeric_limits<Scalar>::min();
        Scalar bd = e.get_b(n, d);
        return (u < Scalar(0.5))
             ? e.get_mu(n, d) + bd * std::log(Scalar(2) * u)
             : e.get_mu(n, d) - bd * std::log(Scalar(2) * (Scalar(1) - u));
    }
};

} // namespace hmm
