// inference.h — log-space forward, backward, Viterbi, posterior
//
// All routines operate in FULL LOG-SPACE and are templated on `Scalar`.
// Default deduction is double when callers pass std::vector<double>;
// passing std::vector<float> switches every inner scratch buffer and
// scratch call site to float automatically, without any code change.

#pragma once

#include "logspace_utils.h"
#include <algorithm>
#include <vector>

namespace hmm {

// ============================================================
// Log-space forward
//   alpha[t][j] = log P(y_1..y_t, q_t = j | lambda)
// ============================================================
template <typename Scalar>
inline std::vector<std::vector<Scalar>> log_forward(
    const std::vector<Scalar>& lp,
    const std::vector<std::vector<Scalar>>& logA,
    const std::vector<std::vector<Scalar>>& logb) {
    int K = static_cast<int>(lp.size());
    int T = static_cast<int>(logb.size());
    if (K <= 0 || T <= 0 ||
        K != static_cast<int>(logA.size()) ||
        (K > 0 && K != static_cast<int>(logA[0].size())))
        return {};

    std::vector<std::vector<Scalar>> alpha(T, std::vector<Scalar>(K));
    for (int j = 0; j < K; ++j) alpha[0][j] = lp[j] + logb[0][j];

    std::vector<Scalar> scratch(K);
    for (int t = 1; t < T; ++t) {
        for (int j = 0; j < K; ++j) {
            for (int i = 0; i < K; ++i)
                scratch[i] = alpha[t-1][i] + logA[i][j];
            alpha[t][j] = lse<Scalar>(scratch.data(), K) + logb[t][j];
        }
    }
    return alpha;
}

// ============================================================
// Log-space backward
//   beta[t][j] = log P(y_{t+1}..y_T | q_t = j, lambda)
//   beta[T-1][j] = 0  (empty-future log-prob)
// ============================================================
template <typename Scalar>
inline std::vector<std::vector<Scalar>> log_backward(
    const std::vector<std::vector<Scalar>>& logA,
    const std::vector<std::vector<Scalar>>& logb) {
    int K = static_cast<int>(logA.size());
    int T = static_cast<int>(logb.size());
    if (K <= 0 || T <= 0 || (K > 0 && K != static_cast<int>(logA[0].size())))
        return {};

    std::vector<std::vector<Scalar>> beta(T, std::vector<Scalar>(K));
    for (int j = 0; j < K; ++j) beta[T-1][j] = Scalar(0);

    std::vector<Scalar> scratch(K);
    for (int t = T - 2; t >= 0; --t) {
        for (int j = 0; j < K; ++j) {
            for (int i = 0; i < K; ++i)
                scratch[i] = logA[j][i] + logb[t+1][i] + beta[t+1][i];
            beta[t][j] = lse<Scalar>(scratch.data(), K);
        }
    }
    return beta;
}

// ============================================================
// logL from the final forward row
// ============================================================
template <typename Scalar>
inline Scalar log_likelihood(const std::vector<Scalar>& alpha_last) {
    return lse<Scalar>(alpha_last.data(),
                       static_cast<int>(alpha_last.size()));
}

// ============================================================
// Posterior (smoothed) occupancy — normalised probabilities
//   gamma[t][j] = exp( alpha[t][j] + beta[t][j] - logL )  /  row_sum
// ============================================================
template <typename Scalar>
inline std::vector<std::vector<Scalar>> posterior_gamma(
    const std::vector<std::vector<Scalar>>& alpha,
    const std::vector<std::vector<Scalar>>& beta,
    Scalar logL) {
    int T = static_cast<int>(alpha.size());
    int K = static_cast<int>(alpha[0].size());
    std::vector<std::vector<Scalar>> gamma(T, std::vector<Scalar>(K));

    for (int t = 0; t < T; ++t) {
        Scalar row_max = neg_inf<Scalar>();
        for (int j = 0; j < K; ++j) {
            Scalar v = alpha[t][j] + beta[t][j] - logL;
            gamma[t][j] = v;
            if (v > row_max) row_max = v;
        }
        Scalar s = Scalar(0);
        for (int j = 0; j < K; ++j) {
            gamma[t][j] = std::exp(gamma[t][j] - row_max);
            s += gamma[t][j];
        }
        for (int j = 0; j < K; ++j) gamma[t][j] /= s;
    }
    return gamma;
}

// ============================================================
// Pairwise posterior
//   xi[t][i][j] = P(q_t = i, q_{t+1} = j | y, lambda)
// ============================================================
template <typename Scalar>
inline std::vector<std::vector<std::vector<Scalar>>> posterior_xi(
    const std::vector<std::vector<Scalar>>& alpha,
    const std::vector<std::vector<Scalar>>& beta,
    const std::vector<std::vector<Scalar>>& logA,
    const std::vector<std::vector<Scalar>>& logb,
    Scalar logL) {
    int T = static_cast<int>(alpha.size());
    int K = static_cast<int>(alpha[0].size());
    std::vector<std::vector<std::vector<Scalar>>> xi(
        T - 1, std::vector<std::vector<Scalar>>(K, std::vector<Scalar>(K)));

    for (int t = 0; t < T - 1; ++t) {
        Scalar mat_max = neg_inf<Scalar>();
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j) {
                Scalar v = alpha[t][i] + logA[i][j]
                         + logb[t+1][j] + beta[t+1][j] - logL;
                xi[t][i][j] = v;
                if (v > mat_max) mat_max = v;
            }
        Scalar s = Scalar(0);
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j) {
                xi[t][i][j] = std::exp(xi[t][i][j] - mat_max);
                s += xi[t][i][j];
            }
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j)
                xi[t][i][j] /= s;
    }
    return xi;
}

// ============================================================
// Viterbi (log-space delta/psi, traceback)
// ============================================================
template <typename Scalar>
inline std::vector<int> viterbi(
    const std::vector<Scalar>& lp,
    const std::vector<std::vector<Scalar>>& logA,
    const std::vector<std::vector<Scalar>>& logb) {
    int K = static_cast<int>(lp.size());
    int T = static_cast<int>(logb.size());
    if (K <= 0 || T <= 0) return {};

    std::vector<std::vector<Scalar>> delta(T, std::vector<Scalar>(K));
    std::vector<std::vector<int>>    psi  (T, std::vector<int>(K, 0));

    for (int j = 0; j < K; ++j) {
        delta[0][j] = lp[j] + logb[0][j];
        psi[0][j]   = -1;
    }

    for (int t = 1; t < T; ++t) {
        for (int j = 0; j < K; ++j) {
            Scalar best = neg_inf<Scalar>();
            int best_i = -1;
            for (int i = 0; i < K; ++i) {
                Scalar v = delta[t-1][i] + logA[i][j];
                if (v > best) { best = v; best_i = i; }
            }
            delta[t][j] = best + logb[t][j];
            psi[t][j]   = best_i;
        }
    }

    std::vector<int> q(T, 0);
    Scalar best_final = neg_inf<Scalar>();
    int best_q = 0;
    for (int j = 0; j < K; ++j) {
        if (delta[T-1][j] > best_final) { best_final = delta[T-1][j]; best_q = j; }
    }
    if (best_final == neg_inf<Scalar>()) return q;
    q[T-1] = best_q;
    for (int t = T - 2; t >= 0; --t) {
        int prev = psi[t+1][q[t+1]];
        if (prev < 0 || prev >= K) {
            for (int tt = t; tt >= 0; --tt) q[tt] = q[t+1];
            break;
        }
        q[t] = prev;
    }
    return q;
}

// ============================================================
// Posterior decoding: argmax_j gamma[t][j]
// ============================================================
template <typename Scalar>
inline std::vector<int> posterior_decoding(
    const std::vector<std::vector<Scalar>>& gamma) {
    int T = static_cast<int>(gamma.size());
    int K = static_cast<int>(gamma[0].size());
    std::vector<int> q(T);
    for (int t = 0; t < T; ++t) {
        int best = 0;
        for (int j = 1; j < K; ++j)
            if (gamma[t][j] > gamma[t][best]) best = j;
        q[t] = best;
    }
    return q;
}

} // namespace hmm
