// hmm.h — primary Hmm<Scalar, Emission> template: model + Baum-Welch fitting
//
// Zero-dependency header-only library.  Compiles with any C++17 compiler.
//
// Emission is a *template template* parameter so the user writes, e.g.:
//   Hmm<double, GaussianEmission> model_dbl;
//   Hmm<float,   GaussianEmission> model_f;
// and Hmm<Scalar, Emission> internally instantiates Emission<Scalar>.
// Default Scalar = double on every template parameter, so existing
// single-template calls (Hmm<GaussianEmission>) remain valid via the
// defaulted second parameter.

#pragma once

#include "logspace_utils.h"
#include "emissions.h"
#include "inference.h"
#include <cmath>
#include <vector>
#include <limits>
#include <typeinfo>
#include <cstdio>

namespace hmm {

template <typename Scalar, typename Emission>
class HmmImpl {
public:
    using Scalar_t = Scalar;
    using Emission_t = Emission;
    using ObsType = typename EmissionTraits<Emission>::ObsType;

    int K;
    std::vector<Scalar> pi;
    std::vector<std::vector<Scalar>> A;
    Emission_t emission;

    HmmImpl() : K(0) {}
    explicit HmmImpl(const Emission_t& e) : emission(e) {
        K = emission.K;
        pi.assign(K, Scalar(1) / Scalar(K));
        A.assign(K, std::vector<Scalar>(K, Scalar(1) / Scalar(K)));
    }

    std::vector<std::vector<Scalar>> precompute_logb(
        const std::vector<ObsType>& Y) const {
        int T = static_cast<int>(Y.size());
        std::vector<std::vector<Scalar>> logb(T, std::vector<Scalar>(K));
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < K; ++j)
                logb[t][j] = EmissionTraits<Emission_t>::logp(emission, j, Y[t]);
        return logb;
    }

    Scalar log_likelihood(const std::vector<ObsType>& Y) const {
        auto logb  = precompute_logb(Y);
        auto logA  = log_matrix<Scalar>(A);
        auto lp    = log_pi<Scalar>(pi);
        auto alpha = log_forward<Scalar>(lp, logA, logb);
        return hmm::log_likelihood<Scalar>(alpha.back());
    }

    struct FbResult {
        Scalar logL;
        std::vector<std::vector<Scalar>> alpha;
        std::vector<std::vector<Scalar>> beta;
        std::vector<std::vector<Scalar>> gamma;
    };

    FbResult forward_backward(const std::vector<ObsType>& Y) const {
        auto logb  = precompute_logb(Y);
        auto logA  = log_matrix<Scalar>(A);
        auto lp    = log_pi<Scalar>(pi);
        auto alpha = log_forward<Scalar>(lp, logA, logb);
        auto beta  = log_backward<Scalar>(logA, logb);
        Scalar logL = hmm::log_likelihood<Scalar>(alpha.back());
        auto gamma = posterior_gamma<Scalar>(alpha, beta, logL);
        return {logL, alpha, beta, gamma};
    }

    std::vector<int> viterbi(const std::vector<ObsType>& Y) const {
        auto logb = precompute_logb(Y);
        auto logA = log_matrix<Scalar>(A);
        auto lp   = log_pi<Scalar>(pi);
        return hmm::viterbi<Scalar>(lp, logA, logb);
    }

    std::vector<int> posterior_decoding(const std::vector<ObsType>& Y) const {
        auto fb = forward_backward(Y);
        return hmm::posterior_decoding<Scalar>(fb.gamma);
    }

    // ================================================================
    // Baum-Welch EM fitting
    // ================================================================
    struct FitResult {
        int    n_iter;
        Scalar final_logL;
        std::vector<Scalar> logL_history;
        bool   converged;
    };

    FitResult fit(const std::vector<ObsType>& Y,
                  int max_iter = 100,
                  Scalar tol   = Scalar(1e-6),
                  bool   verbose = false) {
        int T = static_cast<int>(Y.size());
        std::vector<Scalar> logL_history;
        FitResult result{0, -std::numeric_limits<Scalar>::infinity(), {}, false};

        for (int it = 0; it < max_iter; ++it) {
            auto logb = precompute_logb(Y);
            auto logA = log_matrix<Scalar>(A);
            auto lp   = log_pi<Scalar>(pi);

            auto alpha = log_forward<Scalar>(lp, logA, logb);
            auto beta  = log_backward<Scalar>(logA, logb);
            Scalar logL = hmm::log_likelihood<Scalar>(alpha.back());
            auto gamma = posterior_gamma<Scalar>(alpha, beta, logL);

            logL_history.push_back(logL);
            if (verbose) printf("  iter %3d  logL = %.10f\n", it + 1, (double)logL);

            for (int j = 0; j < K; ++j) pi[j] = gamma[0][j];

            auto xi = posterior_xi<Scalar>(alpha, beta, logA, logb, logL);
            std::vector<Scalar> row_sum(K, Scalar(0));
            for (int i = 0; i < K; ++i) {
                Scalar s = Scalar(0);
                for (int j = 0; j < K; ++j) {
                    Scalar num = Scalar(0);
                    for (int t = 0; t < T - 1; ++t) num += xi[t][i][j];
                    A[i][j] = num;
                    s += num;
                }
                row_sum[i] = s;
            }
            for (int i = 0; i < K; ++i)
                for (int j = 0; j < K; ++j)
                    A[i][j] = (row_sum[i] > Scalar(0)) ? A[i][j] / row_sum[i]
                                                      : Scalar(1) / Scalar(K);

            EmissionTraits<Emission_t>::mstep(emission, Y, gamma);

            if (it > 0 &&
                std::abs(logL - logL_history[it - 1]) < tol * std::abs(logL)) {
                result.converged = true;
                result.n_iter = it + 1;
                result.final_logL = logL;
                result.logL_history = std::move(logL_history);
                return result;
            }
        }
        result.n_iter = static_cast<int>(logL_history.size());
        result.final_logL = logL_history.back();
        result.logL_history = std::move(logL_history);
        return result;
    }

    void print_model() const {
        printf("Hmm<%s>  K=%d\n", typeid(Emission_t).name(), K);
        printf("  pi = [");
        for (int j = 0; j < K; ++j)
            printf("%.4f%s", (double)pi[j], (j < K - 1 ? ", " : "}"));
        printf("]\n");
    }
};

template<typename Emission>
using Hmm = HmmImpl<double, Emission>;

template<typename Scalar, template<typename S> class EmissionT>
using HmmFor = HmmImpl<Scalar, EmissionT<Scalar>>;

} // namespace hmm
