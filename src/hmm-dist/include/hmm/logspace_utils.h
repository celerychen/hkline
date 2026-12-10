// logspace_utils.h — numerically stable log-space utilities
//
// All functions are templated on `Scalar` (float / double / long double).
// Default is double — existing code compiles unchanged by writing
//   using namespace hmm;   // Scalar = double at every call site
// Specialising on float is as simple as writing float containers:
//   std::vector<float> x = ...;  lse(x.data(), K);  // deduces Scalar = float
//
// Numerical constants (log-pi, sqrt-pi, inf) are templated via
// std::numeric_limits<Scalar> so no hard-coded double literals leak.

#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace hmm {

// ---- scalar-type helpers ------------------------------------------------
template <typename Scalar>
static constexpr Scalar neg_inf() {
    return -std::numeric_limits<Scalar>::infinity();
}

template <typename Scalar>
static constexpr Scalar pos_inf() {
    return std::numeric_limits<Scalar>::infinity();
}

template <typename Scalar>
static constexpr Scalar half()        { return Scalar(0.5); }
template <typename Scalar>
static constexpr Scalar one()          { return Scalar(1); }
template <typename Scalar>
static constexpr Scalar zero()         { return Scalar(0); }
template <typename Scalar>
static constexpr Scalar two()          { return Scalar(2); }
template <typename Scalar>
static constexpr Scalar one_over_K(int K) { return Scalar(1) / Scalar(K); }

template <typename Scalar>
static Scalar pi_val() {
    // C++20 has std::numbers::pi_v<Scalar>; fall back to std::acos(-1)
    // for C++17, which is exact for float/double/long double on all
    // common targets.
    return std::acos(Scalar(-1));
}

// =========================================================================
// log-sum-exp: log( sum_i exp(x_i) ), numerically stable via max-subtract
// =========================================================================
template <typename Scalar>
inline Scalar lse(const std::vector<Scalar>& x) {
    if (x.empty()) return neg_inf<Scalar>();
    Scalar m = *std::max_element(x.begin(), x.end());
    if (m == neg_inf<Scalar>()) return m;
    Scalar s = Scalar(0);
    for (Scalar v : x) s += std::exp(v - m);
    return m + std::log(s);
}

template <typename Scalar>
inline Scalar lse(const Scalar* p, int K) {
    if (K <= 0) return neg_inf<Scalar>();
    Scalar m = p[0];
    for (int i = 1; i < K; ++i) if (p[i] > m) m = p[i];
    if (m == neg_inf<Scalar>()) return m;
    Scalar s = Scalar(0);
    for (int i = 0; i < K; ++i) s += std::exp(p[i] - m);
    return m + std::log(s);
}

// Two-argument lse — hot path in Viterbi traceback and HSMM inner loops.
template <typename Scalar>
inline Scalar lse2(Scalar a, Scalar b) {
    if (a == neg_inf<Scalar>()) return b;
    if (b == neg_inf<Scalar>()) return a;
    Scalar m = (a > b) ? a : b;
    return m + std::log(std::exp(a - m) + std::exp(b - m));
}

// Safe log: returns -inf for x <= 0
template <typename Scalar>
inline Scalar safe_log(Scalar x) {
    return (x > Scalar(0)) ? std::log(x) : neg_inf<Scalar>();
}

// Log of row-stochastic matrix A (in place semantics — allocates new)
template <typename Scalar>
inline std::vector<std::vector<Scalar>> log_matrix(
    const std::vector<std::vector<Scalar>>& A) {
    int K = static_cast<int>(A.size());
    std::vector<std::vector<Scalar>> logA(K, std::vector<Scalar>(K));
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            logA[i][j] = safe_log(A[i][j]);
    return logA;
}

// Log of initial-state vector pi
template <typename Scalar>
inline std::vector<Scalar> log_pi(const std::vector<Scalar>& pi) {
    int K = static_cast<int>(pi.size());
    std::vector<Scalar> lp(K);
    for (int i = 0; i < K; ++i) lp[i] = safe_log(pi[i]);
    return lp;
}

} // namespace hmm
