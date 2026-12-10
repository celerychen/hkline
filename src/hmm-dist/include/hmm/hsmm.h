// hsmm.h — Hidden Semi-Markov Model (HSMM) with explicit duration PMFs
//
// Template: HSMM<Scalar, Emission>  Emission is a template template param.
//   Hmm<double, GaussianEmission>  or  Hmm<float, GaussianEmission>

#pragma once

#include "hmm/logspace_utils.h"
#include "hmm/emissions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

namespace hmm {

template <typename Scalar, typename Emission>
class HSMMImpl {
public:
    using Emission_t = Emission;
    using ObsType = typename EmissionTraits<Emission>::ObsType;

    int K = 0;
    int D = 0;
    std::vector<Scalar> pi;
    std::vector<std::vector<Scalar>> A;
    std::vector<std::vector<Scalar>> dur;
    Emission_t emission;

    HSMMImpl() : K(0), D(0) {}
    explicit HSMMImpl(const Emission_t& em, int max_dur = 1) : D(max_dur), emission(em) {
        K = emission.K;
        pi.assign(K, Scalar(1) / Scalar(K));
        A.assign(K, std::vector<Scalar>(K, Scalar(0)));
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j)
                if (j != i) A[i][j] = Scalar(1) / Scalar(K - 1);
        dur.assign(K, std::vector<Scalar>(D, Scalar(1) / Scalar(D)));
    }

    void init(int k, int max_dur, const Emission_t& em) {
        K = k; D = max_dur;
        pi.assign(K, Scalar(1) / Scalar(K));
        A.assign(K, std::vector<Scalar>(K, Scalar(0)));
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j)
                if (j != i) A[i][j] = Scalar(1) / Scalar(K - 1);
        dur.assign(K, std::vector<Scalar>(D, Scalar(1) / Scalar(D)));
        emission = em;
    }

    struct FitResult {
        Scalar logL;
        int n_iter;
        bool converged;
        std::vector<Scalar> logL_history;
    };

    struct Workspace {
        std::vector<std::vector<Scalar>> logb;
        std::vector<std::vector<Scalar>> lbp;
        std::vector<std::vector<Scalar>> logdur;
        std::vector<std::vector<Scalar>> logS;
        std::vector<std::vector<Scalar>> logA;
        std::vector<Scalar> logpi;
    };

    Workspace precompute(const std::vector<ObsType>& y) const {
        int T = static_cast<int>(y.size());
        Workspace ws;
        ws.logb.assign(T, std::vector<Scalar>(K));
        for (int t = 0; t < T; ++t)
            for (int i = 0; i < K; ++i)
                ws.logb[t][i] = EmissionTraits<Emission_t>::logp(emission, i, y[t]);
        ws.lbp.assign(K, std::vector<Scalar>(T + 1, Scalar(0)));
        for (int i = 0; i < K; ++i)
            for (int t = 1; t <= T; ++t)
                ws.lbp[i][t] = ws.lbp[i][t - 1] + ws.logb[t - 1][i];
        ws.logdur.assign(K, std::vector<Scalar>(D));
        ws.logS.assign(K, std::vector<Scalar>(D));
        for (int i = 0; i < K; ++i) {
            for (int u = 0; u < D; ++u) ws.logdur[i][u] = safe_log<Scalar>(dur[i][u]);
            Scalar run = neg_inf<Scalar>();
            for (int u = D - 1; u >= 0; --u) {
                run = lse2<Scalar>(run, ws.logdur[i][u]);
                ws.logS[i][u] = run;
            }
        }
        ws.logA = log_matrix<Scalar>(A);
        ws.logpi = log_pi<Scalar>(pi);
        return ws;
    }

    inline Scalar LB(const Workspace& ws, int i, int s, int e) const {
        return ws.lbp[i][e] - ws.lbp[i][s - 1];
    }

    inline Scalar seg_start_prior(const Workspace& ws,
                                  const std::vector<std::vector<Scalar>>& logalpha,
                                  int t_prev, int i, bool use_max = false) const {
        if (t_prev == 0) return ws.logpi[i];
        Scalar best = neg_inf<Scalar>();
        for (int j = 0; j < K; ++j) {
            if (j == i) continue;
            Scalar c = logalpha[t_prev - 1][j] + ws.logA[j][i];
            best = use_max ? std::max(best, c) : lse2<Scalar>(best, c);
        }
        return best;
    }

    Scalar forward(const std::vector<ObsType>& y, Workspace& ws,
                   std::vector<std::vector<Scalar>>& logalpha) const {
        int T = static_cast<int>(y.size());
        logalpha.assign(T, std::vector<Scalar>(K, neg_inf<Scalar>()));
        for (int t = 1; t <= T; ++t) {
            for (int i = 0; i < K; ++i) {
                Scalar v = neg_inf<Scalar>();
                if (t <= D)
                    v = ws.logpi[i] + ws.logdur[i][t - 1] + LB(ws, i, 1, t);
                int dmax = std::min(D, t - 1);
                for (int d = 1; d <= dmax; ++d) {
                    Scalar c = neg_inf<Scalar>();
                    for (int j = 0; j < K; ++j) {
                        if (j == i) continue;
                        c = lse2<Scalar>(c, logalpha[t - d - 1][j] + ws.logA[j][i]);
                    }
                    Scalar cand = c + ws.logdur[i][d - 1] + LB(ws, i, t - d + 1, t);
                    v = lse2<Scalar>(v, cand);
                }
                logalpha[t - 1][i] = v;
            }
        }
        Scalar ll = neg_inf<Scalar>();
        for (int i = 0; i < K; ++i)
            for (int tp = 0; tp < T; ++tp) {
                Scalar surv = (T - tp <= D) ? ws.logS[i][T - tp - 1]
                                            : neg_inf<Scalar>();
                Scalar c = seg_start_prior(ws, logalpha, tp, i)
                         + LB(ws, i, tp + 1, T) + surv;
                ll = lse2<Scalar>(ll, c);
            }
        return ll;
    }

    void backward(const std::vector<ObsType>& y, Workspace& ws,
                  const std::vector<std::vector<Scalar>>& logalpha,
                  std::vector<std::vector<Scalar>>& logbeta) const {
        int T = static_cast<int>(y.size());
        logbeta.assign(T + 1, std::vector<Scalar>(K, neg_inf<Scalar>()));
        for (int i = 0; i < K; ++i) logbeta[T][i] = Scalar(0);
        for (int t = T - 1; t >= 0; --t) {
            int dmax = std::min(D, T - t - 1);
            for (int i = 0; i < K; ++i) {
                Scalar v = neg_inf<Scalar>();
                for (int j = 0; j < K; ++j) {
                    if (j == i) continue;
                    Scalar comp = neg_inf<Scalar>();
                    for (int d = 1; d <= dmax; ++d) {
                        Scalar cand = ws.logdur[j][d - 1] + LB(ws, j, t + 1, t + d)
                                    + logbeta[t + d][j];
                        comp = lse2<Scalar>(comp, cand);
                    }
                    Scalar cens = neg_inf<Scalar>();
                    if (T - t <= D)
                        cens = ws.logS[j][T - t - 1] + LB(ws, j, t + 1, T);
                    v = lse2<Scalar>(v, ws.logA[i][j] + lse2<Scalar>(comp, cens));
                }
                logbeta[t][i] = v;
            }
        }
        (void)logalpha;
    }

    Scalar log_likelihood(const std::vector<ObsType>& y) const {
        Workspace ws = precompute(y);
        std::vector<std::vector<Scalar>> la;
        return forward(y, ws, la);
    }

    std::vector<std::vector<Scalar>> posterior_gamma(
            const std::vector<ObsType>& y, Workspace& ws,
            const std::vector<std::vector<Scalar>>& logalpha,
            const std::vector<std::vector<Scalar>>& logbeta,
            Scalar logL,
            std::vector<std::vector<Scalar>>* dcnt,
            std::vector<std::vector<Scalar>>* acnt,
            std::vector<Scalar>* picnt) const {
        int T = static_cast<int>(y.size());
        std::vector<std::vector<Scalar>> gamma(T, std::vector<Scalar>(K, Scalar(0)));
        if (dcnt) dcnt->assign(K, std::vector<Scalar>(D, Scalar(0)));
        if (acnt) acnt->assign(K, std::vector<Scalar>(K, Scalar(0)));
        if (picnt) picnt->assign(K, Scalar(0));

        for (int i = 0; i < K; ++i) {
            for (int s = 0; s < T; ++s) {
                Scalar prior = seg_start_prior(ws, logalpha, s, i);
                if (prior == neg_inf<Scalar>()) continue;
                int dmax = std::min(D, T - s - 1);
                for (int u = 1; u <= dmax; ++u) {
                    Scalar lw = prior + ws.logdur[i][u - 1]
                              + LB(ws, i, s + 1, s + u)
                              + logbeta[s + u][i] - logL;
                    if (lw == neg_inf<Scalar>()) continue;
                    Scalar w = std::exp(lw);
                    if (dcnt) (*dcnt)[i][u - 1] += w;
                    if (s == 0 && picnt) (*picnt)[i] += w;
                    for (int t = s + 1; t <= s + u; ++t) gamma[t - 1][i] += w;
                }
                if (T - s <= D) {
                    Scalar lS = ws.logS[i][T - s - 1];
                    Scalar lw = prior + LB(ws, i, s + 1, T) + lS - logL;
                    if (lw != neg_inf<Scalar>()) {
                        Scalar w = std::exp(lw);
                        for (int t = s + 1; t <= T; ++t) gamma[t - 1][i] += w;
                        if (s == 0 && picnt) (*picnt)[i] += w;
                        if (dcnt && w > Scalar(0))
                            for (int u = T - s; u <= D; ++u)
                                (*dcnt)[i][u - 1] += w * dur[i][u - 1] / std::exp(lS);
                    }
                }
            }
        }
        if (acnt) {
            for (int i = 0; i < K; ++i)
                for (int s = 1; s < T; ++s) {
                    Scalar tot = neg_inf<Scalar>();
                    int dmax = std::min(D, T - s - 1);
                    for (int u = 1; u <= dmax; ++u)
                        tot = lse2<Scalar>(tot, ws.logdur[i][u - 1]
                                                 + LB(ws, i, s + 1, s + u)
                                                 + logbeta[s + u][i]);
                    if (T - s <= D)
                        tot = lse2<Scalar>(tot, ws.logS[i][T - s - 1]
                                                 + LB(ws, i, s + 1, T));
                    if (tot == neg_inf<Scalar>()) continue;
                    for (int j = 0; j < K; ++j) {
                        if (j == i) continue;
                        Scalar lwj = logalpha[s - 1][j] + ws.logA[j][i] + tot - logL;
                        if (lwj != neg_inf<Scalar>())
                            (*acnt)[j][i] += std::exp(lwj);
                    }
                }
        }
        return gamma;
    }

    FitResult fit(const std::vector<ObsType>& y, int max_iter = 100,
                  Scalar tol = Scalar(1e-6), bool verbose = false) {
        FitResult res{neg_inf<Scalar>(), 0, false, {}};
        for (int it = 0; it < max_iter; ++it) {
            Workspace ws = precompute(y);
            std::vector<std::vector<Scalar>> la, lb;
            Scalar ll = forward(y, ws, la);
            backward(y, ws, la, lb);
            std::vector<std::vector<Scalar>> dcnt, acnt;
            std::vector<Scalar> picnt;
            auto gamma = posterior_gamma(y, ws, la, lb, ll, &dcnt, &acnt, &picnt);

            Scalar s0 = Scalar(0);
            for (int i = 0; i < K; ++i) s0 += picnt[i];
            for (int i = 0; i < K; ++i) pi[i] = (s0 > Scalar(0)) ? picnt[i] / s0
                                                                  : Scalar(1) / Scalar(K);
            for (int i = 0; i < K; ++i) {
                Scalar s = Scalar(0);
                for (int j = 0; j < K; ++j) if (j != i) s += acnt[i][j];
                for (int j = 0; j < K; ++j)
                    A[i][j] = (j != i) ? ((s > Scalar(0)) ? acnt[i][j] / s
                                                           : Scalar(1) / Scalar(K - 1))
                                       : Scalar(0);
            }
            for (int i = 0; i < K; ++i) {
                Scalar s = Scalar(0);
                for (int u = 0; u < D; ++u) s += dcnt[i][u];
                for (int u = 0; u < D; ++u)
                    dur[i][u] = (s > Scalar(0)) ? dcnt[i][u] / s
                                                : Scalar(1) / Scalar(D);
            }
            EmissionTraits<Emission_t>::mstep(emission, y, gamma);
            res.logL_history.push_back(ll);
            if (verbose) printf("  [hsmm] iter %d  logL = %.6f\n", it + 1, (double)ll);
            if (it > 0 &&
                std::abs(ll - res.logL_history[it - 1]) <
                    tol * std::abs(ll)) {
                res.converged = true;
                break;
            }
        }
        if (!res.logL_history.empty()) {
            res.logL = res.logL_history.back();
            res.n_iter = static_cast<int>(res.logL_history.size());
        }
        return res;
    }

    struct VitResult {
        std::vector<int> state;
        Scalar logp;
    };

    VitResult viterbi(const std::vector<ObsType>& y) const {
        int T = static_cast<int>(y.size());
        Workspace ws = precompute(y);
        std::vector<std::vector<Scalar>> V(T, std::vector<Scalar>(K, neg_inf<Scalar>()));
        std::vector<std::vector<std::pair<int, int>>> back(
            T, std::vector<std::pair<int, int>>(K, {0, -1}));
        for (int t = 1; t <= T; ++t) {
            for (int i = 0; i < K; ++i) {
                if (t <= D)
                    V[t - 1][i] = ws.logpi[i] + ws.logdur[i][t - 1] + LB(ws, i, 1, t);
                for (int j = 0; j < K; ++j) {
                    if (j == i) continue;
                    for (int d = 1; d <= std::min(D, t - 1); ++d) {
                        Scalar c = V[t - d - 1][j] + ws.logA[j][i]
                                 + ws.logdur[i][d - 1] + LB(ws, i, t - d + 1, t);
                        if (c > V[t - 1][i]) {
                            V[t - 1][i] = c;
                            back[t - 1][i] = {t - d, j};
                        }
                    }
                }
            }
        }
        Scalar best = neg_inf<Scalar>();
        int best_i = -1, best_tp = -1;
        for (int i = 0; i < K; ++i)
            for (int tp = 0; tp < T; ++tp) {
                Scalar surv = (T - tp <= D) ? ws.logS[i][T - tp - 1]
                                            : neg_inf<Scalar>();
                Scalar c = seg_start_prior(ws, V, tp, i, true)
                         + LB(ws, i, tp + 1, T) + surv;
                if (c > best) { best = c; best_i = i; best_tp = tp; }
            }
        std::vector<int> state(T, -1);
        for (int k = best_tp + 1; k <= T; ++k) state[k - 1] = best_i;
        if (best_tp > 0) {
            int j = -1; Scalar bv = neg_inf<Scalar>();
            for (int q = 0; q < K; ++q) {
                if (q == best_i) continue;
                Scalar c = V[best_tp - 1][q] + ws.logA[q][best_i];
                if (c > bv) { bv = c; j = q; }
            }
            int t = best_tp, cur_i = j;
            while (t > 0) {
                auto [pt, pq] = back[t - 1][cur_i];
                for (int k = pt + 1; k <= t; ++k) state[k - 1] = cur_i;
                if (pt == 0) break;
                t = pt; cur_i = pq;
            }
        }
        return {state, best};
    }

    struct SampleResult {
        std::vector<ObsType> y;
        std::vector<int> state;
    };
    SampleResult sample(int T, unsigned seed) const {
        std::mt19937_64 rng(seed);
        SampleResult r;
        r.y.reserve(T); r.state.reserve(T);
        std::discrete_distribution<int> d_pi(pi.begin(), pi.end());
        int i = d_pi(rng);
        while (static_cast<int>(r.y.size()) < T) {
            std::discrete_distribution<int> d_u(dur[i].begin(), dur[i].end());
            int u = d_u(rng) + 1;
            for (int k = 0; k < u && static_cast<int>(r.y.size()) < T; ++k) {
                r.y.push_back(EmissionSampler<Emission_t>::draw(emission, i, rng));
                r.state.push_back(i);
            }
            if (static_cast<int>(r.y.size()) >= T) break;
            std::discrete_distribution<int> d_a(A[i].begin(), A[i].end());
            i = d_a(rng);
        }
        return r;
    }

    void to_flat(std::vector<Scalar>& fpi,
                 std::vector<std::vector<Scalar>>& fA) const {
        int N = K * D;
        fpi.assign(N, Scalar(0));
        for (int i = 0; i < K; ++i) fpi[i * D] = pi[i];
        fA.assign(N, std::vector<Scalar>(N, Scalar(0)));
        for (int i = 0; i < K; ++i) {
            Scalar S = Scalar(0);
            std::vector<Scalar> Sv(D);
            for (int u = D - 1; u >= 0; --u) { S += dur[i][u]; Sv[u] = S; }
            for (int u = 0; u < D; ++u) {
                Scalar h = (u == D - 1) ? Scalar(1)
                         : (Sv[u] > Scalar(0) ? dur[i][u] / Sv[u] : Scalar(0));
                int src = i * D + u;
                if (u + 1 < D) fA[src][i * D + u + 1] = Scalar(1) - h;
                if (h > Scalar(0))
                    for (int j = 0; j < K; ++j) {
                        if (j == i) continue;
                        fA[src][j * D] = h * A[i][j];
                    }
            }
        }
    }
};

template<typename Emission>
using HSMM = HSMMImpl<double, Emission>;

template<typename Scalar, template<typename S> class EmissionT>
using HSMMFor = HSMMImpl<Scalar, EmissionT<Scalar>>;

} // namespace hmm
