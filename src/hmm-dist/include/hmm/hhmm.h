// hhmm.h — two-level Hierarchical Hidden Markov Model (HHMM, Scalar-templated)
//
//   HHMM<Scalar, Emission>  e.g. HHMM<double, GaussianEmission>  or  HHMM<float, GaussianEmission>

#pragma once

#include "logspace_utils.h"
#include "emissions.h"
#include "inference.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

namespace hmm {

template <typename Scalar, typename Emission>
class HHMMImpl {
public:
    using Emission_t = Emission;
    using ObsType = typename EmissionTraits<Emission>::ObsType;

    int K = 0;
    std::vector<int> M;
    std::vector<int> offset;
    int N = 0;

    std::vector<Scalar> pi0;
    std::vector<std::vector<Scalar>> A;
    std::vector<std::vector<Scalar>> pi_v;
    std::vector<std::vector<std::vector<Scalar>>> Ah;
    std::vector<std::vector<Scalar>> eend;
    Emission_t emission;

    HHMMImpl() : K(0), N(0) {}

    void init(const std::vector<int>& substate_counts, const Emission_t& em) {
        M = substate_counts;
        K = static_cast<int>(M.size());
        emission = em;
        N = 0; offset.resize(K);
        for (int i = 0; i < K; ++i) { offset[i] = N; N += M[i]; }

        pi0.assign(K, Scalar(1) / Scalar(K));
        A.assign(K, std::vector<Scalar>(K, Scalar(1) / Scalar(K)));
        pi_v.assign(K, {}); Ah.assign(K, {}); eend.assign(K, {});
        for (int i = 0; i < K; ++i) {
            pi_v[i].assign(M[i], Scalar(1) / Scalar(M[i]));
            Scalar keep = (M[i] > 0) ? (Scalar(1) - Scalar(1) / Scalar(M[i])) / Scalar(M[i]) : Scalar(0);
            Ah[i].assign(M[i], std::vector<Scalar>(M[i], keep));
            eend[i].assign(M[i], Scalar(1) / Scalar(M[i]));
        }
    }

    struct SampleResult {
        std::vector<ObsType> y;
        std::vector<int> ctx;
        std::vector<int> sub;
    };

    SampleResult sample(int T, unsigned seed = 42) const {
        std::mt19937 rng(seed);
        auto draw = [&](const std::vector<Scalar>& w) {
            std::discrete_distribution<int> d(w.begin(), w.end());
            return d(rng);
        };
        SampleResult r;
        r.y.resize(T); r.ctx.resize(T); r.sub.resize(T);
        int cur_ctx = draw(pi0);
        int cur_sub = -1;
        for (int t = 0; t < T; ++t) {
            if (cur_sub < 0) cur_sub = draw(pi_v[cur_ctx]);
            r.ctx[t] = cur_ctx; r.sub[t] = cur_sub;
            r.y[t] = EmissionSampler<Emission_t>::draw(
                emission, offset[cur_ctx] + cur_sub, rng);
            std::vector<Scalar> step(M[cur_ctx] + 1);
            for (int j = 0; j < M[cur_ctx]; ++j) step[j] = Ah[cur_ctx][cur_sub][j];
            step[M[cur_ctx]] = eend[cur_ctx][cur_sub];
            int nxt = draw(step);
            if (nxt == M[cur_ctx]) {
                cur_ctx = draw(A[cur_ctx]);
                cur_sub = -1;
            } else {
                cur_sub = nxt;
            }
        }
        return r;
    }

    // ------------------------------------------------------------
    // Forward  V[t][i][j] = log P(y_1..y_t, active (i,j) at t)
    // ------------------------------------------------------------
    struct FwdResult {
        Scalar logL;
        std::vector<std::vector<std::vector<Scalar>>> logV, logU;
    };

    FwdResult forward(const std::vector<ObsType>& y) const {
        const int T = static_cast<int>(y.size());
        auto logb  = precompute_logb(y);
        auto lpi0  = log_pi<Scalar>(pi0);
        auto logA  = log_matrix<Scalar>(A);
        std::vector<std::vector<std::vector<Scalar>>> logAh(K);
        for (int i = 0; i < K; ++i) logAh[i] = log_matrix<Scalar>(Ah[i]);

        FwdResult res;
        res.logV.resize(T); res.logU.resize(T);

        std::vector<Scalar> Urow(K), vert(K);
        for (int t = 0; t < T; ++t) {
            res.logV[t].assign(K, {}); res.logU[t].assign(K, {});
            for (int i = 0; i < K; ++i) {
                res.logV[t][i].assign(M[i], neg_inf<Scalar>());
                res.logU[t][i].assign(M[i], neg_inf<Scalar>());
            }
            for (int i = 0; i < K; ++i) {
                if (t == 0) vert[i] = lpi0[i];
                else {
                    for (int ip = 0; ip < K; ++ip)
                        Urow[ip] = lse<Scalar>(res.logU[t-1][ip].data(), M[ip]) + logA[ip][i];
                    vert[i] = lse<Scalar>(Urow.data(), K);
                }
            }
            for (int i = 0; i < K; ++i) {
                for (int j = 0; j < M[i]; ++j) {
                    Scalar h = neg_inf<Scalar>();
                    if (t > 0) {
                        std::vector<Scalar> s(M[i]);
                        for (int jp = 0; jp < M[i]; ++jp)
                            s[jp] = res.logV[t-1][i][jp] + logAh[i][jp][j];
                        h = lse<Scalar>(s.data(), M[i]);
                    }
                    Scalar v = lse2<Scalar>(vert[i] + safe_log<Scalar>(pi_v[i][j]), h);
                    res.logV[t][i][j] = v + logb[t][offset[i] + j];
                    res.logU[t][i][j] = res.logV[t][i][j] + safe_log<Scalar>(eend[i][j]);
                }
            }
        }
        res.logL = neg_inf<Scalar>();
        for (int i = 0; i < K; ++i)
            res.logL = lse2<Scalar>(res.logL, lse<Scalar>(res.logV[T-1][i].data(), M[i]));
        return res;
    }

    // ------------------------------------------------------------
    // Backward  B[t][i][j] = log P(y_{t+1}..y_T | active (i,j) at t)
    // ------------------------------------------------------------
    std::vector<std::vector<std::vector<Scalar>>> backward(
        const std::vector<ObsType>& y) const {
        const int T = static_cast<int>(y.size());
        auto logb  = precompute_logb(y);
        auto logA  = log_matrix<Scalar>(A);
        auto lpi_v = log_matrix_vec(pi_v);
        std::vector<std::vector<std::vector<Scalar>>> logAh(K);
        for (int i = 0; i < K; ++i) logAh[i] = log_matrix<Scalar>(Ah[i]);

        std::vector<std::vector<std::vector<Scalar>>> logB(T);
        logB[T-1].assign(K, {});
        for (int i = 0; i < K; ++i) logB[T-1][i].assign(M[i], Scalar(0));

        std::vector<Scalar> w(K), endterm(K);
        for (int t = T - 2; t >= 0; --t) {
            logB[t].assign(K, {});
            for (int i2 = 0; i2 < K; ++i2) {
                std::vector<Scalar> s(M[i2]);
                for (int j2 = 0; j2 < M[i2]; ++j2)
                    s[j2] = lpi_v[i2][j2] + logb[t+1][offset[i2]+j2] + logB[t+1][i2][j2];
                w[i2] = lse<Scalar>(s.data(), M[i2]);
            }
            for (int i = 0; i < K; ++i) {
                logB[t][i].assign(M[i], neg_inf<Scalar>());
                for (int ip = 0; ip < K; ++ip) endterm[ip] = logA[i][ip] + w[ip];
                Scalar end_lse = lse<Scalar>(endterm.data(), K);
                for (int j = 0; j < M[i]; ++j) {
                    std::vector<Scalar> s(M[i]);
                    for (int j2 = 0; j2 < M[i]; ++j2)
                        s[j2] = logAh[i][j][j2] + logb[t+1][offset[i]+j2] + logB[t+1][i][j2];
                    Scalar e = safe_log<Scalar>(eend[i][j]) + end_lse;
                    logB[t][i][j] = lse2<Scalar>(lse<Scalar>(s.data(), M[i]), e);
                }
            }
        }
        return logB;
    }

    struct PostResult {
        std::vector<std::vector<std::vector<Scalar>>> gamma;
        std::vector<std::vector<Scalar>> ctx_post;
        std::vector<std::vector<Scalar>> sub_post;
        Scalar logL;
    };

    PostResult posterior(const std::vector<ObsType>& y) const {
        auto f = forward(y);
        auto b = backward(y);
        PostResult r;
        r.logL = f.logL;
        fill_posterior(f, b, r);
        return r;
    }

    // ------------------------------------------------------------
    // Viterbi (max-product)
    // ------------------------------------------------------------
    struct VitResult {
        std::vector<int> ctx;
        std::vector<int> sub;
        Scalar logp;
    };

    VitResult viterbi(const std::vector<ObsType>& y) const {
        const int T = static_cast<int>(y.size());
        auto logb = precompute_logb(y);
        auto lpi0 = log_pi<Scalar>(pi0);
        auto logA = log_matrix<Scalar>(A);

        enum Src : int { SRC_INIT = 0, SRC_HORIZ = 1, SRC_VERT = 2 };
        std::vector<std::vector<std::vector<int>>> src(T), bp_i(T), bp_j(T);
        std::vector<std::vector<std::vector<Scalar>>> dV(T), dU(T);
        std::vector<Scalar> bestU(K);
        std::vector<int> bestU_j(K, 0);

        for (int t = 0; t < T; ++t) {
            dV[t].assign(K, {}); dU[t].assign(K, {});
            src[t].assign(K, {}); bp_i[t].assign(K, {}); bp_j[t].assign(K, {});
            for (int i = 0; i < K; ++i) {
                dV[t][i].assign(M[i], neg_inf<Scalar>()); dU[t][i].assign(M[i], neg_inf<Scalar>());
                src[t][i].assign(M[i], SRC_INIT);
                bp_i[t][i].assign(M[i], -1); bp_j[t][i].assign(M[i], -1);
            }
            if (t > 0)
                for (int ip = 0; ip < K; ++ip) {
                    Scalar m = neg_inf<Scalar>();
                    for (int jp = 0; jp < M[ip]; ++jp)
                        if (dU[t-1][ip][jp] > m) { m = dU[t-1][ip][jp]; bestU_j[ip] = jp; }
                    bestU[ip] = m;
                }

            for (int i = 0; i < K; ++i) {
                for (int j = 0; j < M[i]; ++j) {
                    Scalar base = logb[t][offset[i] + j];
                    Scalar w_cand = neg_inf<Scalar>(); int wj = -1;
                    if (t > 0)
                        for (int jp = 0; jp < M[i]; ++jp) {
                            Scalar edge = Ah[i][jp][j]
                                        + eend[i][jp] * A[i][i] * pi_v[i][j];
                            Scalar c = dV[t-1][i][jp] + safe_log<Scalar>(edge);
                            if (c > w_cand) { w_cand = c; wj = jp; }
                        }
                    Scalar v_cand = neg_inf<Scalar>(); int vi = -1, vj = -1;
                    if (t == 0) v_cand = lpi0[i] + safe_log<Scalar>(pi_v[i][j]);
                    else
                        for (int ip = 0; ip < K; ++ip) {
                            if (ip == i) continue;
                            Scalar c = bestU[ip] + logA[ip][i] + safe_log<Scalar>(pi_v[i][j]);
                            if (c > v_cand) { v_cand = c; vi = ip; vj = bestU_j[ip]; }
                        }
                    Scalar best; int bsrc;
                    if (t == 0 || v_cand >= w_cand) {
                        best = v_cand;
                        bsrc = (t == 0) ? SRC_INIT : SRC_VERT;
                        if (t > 0) { bp_i[t][i][j] = vi; bp_j[t][i][j] = vj; }
                    } else {
                        best = w_cand; bsrc = SRC_HORIZ;
                        bp_i[t][i][j] = i; bp_j[t][i][j] = wj;
                    }
                    dV[t][i][j] = best + base;
                    dU[t][i][j] = dV[t][i][j] + safe_log<Scalar>(eend[i][j]);
                    src[t][i][j] = bsrc;
                }
            }
        }

        VitResult r;
        r.ctx.resize(T); r.sub.resize(T);
        int bi = 0, bj = 0; Scalar m = neg_inf<Scalar>();
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < M[i]; ++j)
                if (dV[T-1][i][j] > m) { m = dV[T-1][i][j]; bi = i; bj = j; }
        r.logp = m;
        for (int t = T - 1; t >= 0; --t) {
            r.ctx[t] = bi; r.sub[t] = bj;
            if (t == 0) break;
            if (src[t][bi][bj] == SRC_HORIZ) {
                bj = bp_j[t][bi][bj];
            } else {
                bi = bp_i[t][bi][bj];
                bj = bp_j[t][bi][bj];
            }
        }
        return r;
    }

    // ------------------------------------------------------------
    // Baum-Welch EM
    // ------------------------------------------------------------
    struct FitResult {
        int n_iter = 0;
        Scalar final_logL;
        std::vector<Scalar> logL_history;
        bool converged = false;
    };

    FitResult fit(const std::vector<ObsType>& y, int max_iter = 100,
                  Scalar tol = Scalar(1e-6), bool verbose = false) {
        const int T = static_cast<int>(y.size());
        FitResult out;
        for (int it = 0; it < max_iter; ++it) {
            auto f = forward(y);
            auto b = backward(y);
            PostResult g;
            g.logL = f.logL;
            fill_posterior(f, b, g);
            out.logL_history.push_back(f.logL);
            if (verbose) printf("  hhmm iter %3d  logL = %.10f\n", it + 1, (double)f.logL);

            const Scalar LL = f.logL;
            auto logb  = precompute_logb(y);
            auto logA  = log_matrix<Scalar>(A);
            auto lpi_v = log_matrix_vec(pi_v);

            std::vector<std::vector<std::vector<Scalar>>> h_cnt(K);
            std::vector<std::vector<Scalar>> end_cnt(K);
            std::vector<std::vector<Scalar>> vert_in(K);
            std::vector<Scalar> ctx_cnt(K, Scalar(0));
            std::vector<std::vector<Scalar>> ctx_end_cnt(K, std::vector<Scalar>(K, Scalar(0)));
            for (int i = 0; i < K; ++i) {
                h_cnt[i].assign(M[i], std::vector<Scalar>(M[i], Scalar(0)));
                end_cnt[i].assign(M[i], Scalar(0));
                vert_in[i].assign(M[i], Scalar(0));
            }

            for (int i = 0; i < K; ++i)
                for (int j = 0; j < M[i]; ++j) {
                    Scalar p = std::exp(f.logV[0][i][j] + b[0][i][j] - LL);
                    ctx_cnt[i]    += p;
                    vert_in[i][j] += p;
                }

            for (int t = 0; t < T - 1; ++t)
                for (int i = 0; i < K; ++i)
                    for (int j = 0; j < M[i]; ++j) {
                        Scalar from_log = f.logV[t][i][j];
                        if (from_log == neg_inf<Scalar>()) continue;
                        for (int j2 = 0; j2 < M[i]; ++j2) {
                            Scalar lp = from_log + safe_log<Scalar>(Ah[i][j][j2])
                                      + logb[t+1][offset[i]+j2] + b[t+1][i][j2] - LL;
                            h_cnt[i][j][j2] += std::exp(lp);
                        }
                        Scalar el = safe_log<Scalar>(eend[i][j]);
                        if (el == neg_inf<Scalar>()) continue;
                        Scalar end_out = Scalar(0);
                        for (int i2 = 0; i2 < K; ++i2) {
                            if (A[i][i2] <= Scalar(0)) continue;
                            for (int j2 = 0; j2 < M[i2]; ++j2) {
                                Scalar lp = from_log + el + logA[i][i2]
                                          + lpi_v[i2][j2]
                                          + logb[t+1][offset[i2]+j2] + b[t+1][i2][j2] - LL;
                                Scalar p = std::exp(lp);
                                ctx_end_cnt[i][i2] += p;
                                end_out += p;
                                vert_in[i2][j2] += p;
                            }
                        }
                        end_cnt[i][j] += end_out;
                    }

            Scalar cs = Scalar(0);
            for (int i = 0; i < K; ++i) cs += ctx_cnt[i];
            if (cs > Scalar(0)) for (int i = 0; i < K; ++i) pi0[i] = ctx_cnt[i] / cs;
            for (int i = 0; i < K; ++i) {
                Scalar s = Scalar(0);
                for (int i2 = 0; i2 < K; ++i2) s += ctx_end_cnt[i][i2];
                if (s > Scalar(0)) for (int i2 = 0; i2 < K; ++i2) A[i][i2] = ctx_end_cnt[i][i2] / s;
            }
            for (int i = 0; i < K; ++i) {
                Scalar vs = Scalar(0);
                for (int j = 0; j < M[i]; ++j) vs += vert_in[i][j];
                if (vs > Scalar(0)) for (int j = 0; j < M[i]; ++j) pi_v[i][j] = vert_in[i][j] / vs;
                for (int j = 0; j < M[i]; ++j) {
                    Scalar den = end_cnt[i][j];
                    for (int j2 = 0; j2 < M[i]; ++j2) den += h_cnt[i][j][j2];
                    if (den > Scalar(0)) {
                        for (int j2 = 0; j2 < M[i]; ++j2) Ah[i][j][j2] = h_cnt[i][j][j2] / den;
                        eend[i][j] = end_cnt[i][j] / den;
                    }
                }
            }
            EmissionTraits<Emission_t>::mstep(emission, y, g.sub_post);

            if (it > 0 && std::abs(f.logL - out.logL_history[it-1]) < tol * std::abs(f.logL)) {
                out.converged = true;
                out.n_iter = it + 1;
                out.final_logL = f.logL;
                return out;
            }
        }
        out.n_iter = static_cast<int>(out.logL_history.size());
        out.final_logL = out.logL_history.back();
        return out;
    }

    void to_flat(std::vector<Scalar>& flat_pi,
                 std::vector<std::vector<Scalar>>& flat_A) const {
        flat_pi.assign(N, Scalar(0));
        flat_A.assign(N, std::vector<Scalar>(N, Scalar(0)));
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < M[i]; ++j) {
                int n = offset[i] + j;
                flat_pi[n] = pi0[i] * pi_v[i][j];
                for (int j2 = 0; j2 < M[i]; ++j2) {
                    int n2 = offset[i] + j2;
                    flat_A[n][n2] += Ah[i][j][j2] + eend[i][j] * A[i][i] * pi_v[i][j2];
                }
                for (int i2 = 0; i2 < K; ++i2) {
                    if (i2 == i) continue;
                    for (int j2 = 0; j2 < M[i2]; ++j2)
                        flat_A[n][offset[i2]+j2] += eend[i][j] * A[i][i2] * pi_v[i2][j2];
                }
            }
    }

private:
    std::vector<std::vector<Scalar>> precompute_logb(
        const std::vector<ObsType>& y) const {
        const int T = static_cast<int>(y.size());
        std::vector<std::vector<Scalar>> logb(T, std::vector<Scalar>(N));
        for (int t = 0; t < T; ++t)
            for (int n = 0; n < N; ++n)
                logb[t][n] = EmissionTraits<Emission_t>::logp(emission, n, y[t]);
        return logb;
    }

    static std::vector<std::vector<Scalar>> log_matrix_vec(
        const std::vector<std::vector<Scalar>>& rows) {
        int R = static_cast<int>(rows.size());
        std::vector<std::vector<Scalar>> out(R);
        for (int r = 0; r < R; ++r) {
            out[r].resize(rows[r].size());
            for (size_t c = 0; c < rows[r].size(); ++c) out[r][c] = safe_log<Scalar>(rows[r][c]);
        }
        return out;
    }

    void fill_posterior(const FwdResult& f,
                        const std::vector<std::vector<std::vector<Scalar>>>& b,
                        PostResult& r) const {
        const int T = static_cast<int>(f.logV.size());
        r.gamma.resize(T);
        r.ctx_post.assign(T, std::vector<Scalar>(K, Scalar(0)));
        r.sub_post.assign(T, std::vector<Scalar>(N, Scalar(0)));
        for (int t = 0; t < T; ++t) {
            r.gamma[t].assign(K, {});
            Scalar mx = neg_inf<Scalar>();
            for (int i = 0; i < K; ++i) {
                r.gamma[t][i].assign(M[i], Scalar(0));
                for (int j = 0; j < M[i]; ++j) {
                    Scalar v = f.logV[t][i][j] + b[t][i][j] - r.logL;
                    r.gamma[t][i][j] = v;
                    if (v > mx) mx = v;
                }
            }
            Scalar s = Scalar(0);
            for (int i = 0; i < K; ++i)
                for (int j = 0; j < M[i]; ++j) {
                    Scalar p = std::exp(r.gamma[t][i][j] - mx);
                    r.gamma[t][i][j] = p; s += p;
                    r.sub_post[t][offset[i]+j] += p;
                    r.ctx_post[t][i]       += p;
                }
            for (int i = 0; i < K; ++i) {
                r.ctx_post[t][i] /= s;
                for (int j = 0; j < M[i]; ++j) r.gamma[t][i][j] /= s;
            }
            for (int n = 0; n < N; ++n) r.sub_post[t][n] /= s;
        }
    }
};

template<typename Emission>
using HHMM = HHMMImpl<double, Emission>;

template<typename Scalar, template<typename S> class EmissionT>
using HHMMFor = HHMMImpl<Scalar, EmissionT<Scalar>>;

} // namespace hmm
