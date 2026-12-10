// test_hhmm.cpp — validation suite for the two-level HHMM library.
//
// Reference values produced by r_validate/hhmm_ref.R (pure-R
// implementation: hierarchical model flattened to the exact equivalent
// product-state HMM, then forward / Viterbi / posterior in log space).

#include "hmm/hhmm.h"
#include "hmm/hmm.h"
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using namespace hmm;

static int g_tests = 0, g_passed = 0;

static bool approx(double a, double b, double tol = 1e-10) {
    if (std::isinf(a) && std::isinf(b)) return true;
    return std::abs(a - b) < tol;
}
static bool approx_vec(const std::vector<double>& a, const std::vector<double>& b,
                       double tol = 1e-10) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (!approx(a[i], b[i], tol)) return false;
    return true;
}
#define CHECK(expr, desc) do { \
    g_tests++; if (expr) g_passed++; \
    else fprintf(stderr, "  FAIL: %s\n", desc); } while (0)

// Build the reference model (identical to hhmm_ref.R)
static HHMM<DiscreteEmission<double>> make_ref_model() {
    DiscreteEmission em(5, 4);
    em.prob = {
        {0.7, 0.1, 0.1, 0.1},   // (ctx0, j0)
        {0.1, 0.7, 0.1, 0.1},   // (ctx0, j1)
        {0.1, 0.1, 0.7, 0.1},   // (ctx1, j0)
        {0.1, 0.1, 0.1, 0.7},   // (ctx1, j1)
        {0.3, 0.3, 0.2, 0.2},   // (ctx1, j2)
    };
    HHMM<DiscreteEmission<double>> h;
    h.init({2, 3}, em);
    h.pi0 = {0.7, 0.3};
    h.A   = {{0.60, 0.40}, {0.25, 0.75}};
    h.pi_v = {{0.8, 0.2}, {0.5, 0.3, 0.2}};
    h.Ah = {
        {{0.5, 0.3}, {0.1, 0.3}},
        {{0.4, 0.1, 0.2}, {0.2, 0.3, 0.2}, {0.1, 0.1, 0.4}},
    };
    h.eend = { {0.2, 0.6}, {0.3, 0.3, 0.4} };
    return h;
}

// ==============================================================
// TEST 1 — R reference: logL, alpha (logV), gamma, Viterbi, T=12
// ==============================================================
static void test1_r_reference() {
    printf("=== TEST 1: R reference values (T=12, K=2, M={2,3}) ===\n");
    auto h = make_ref_model();
    std::vector<int> y = {0, 0, 1, 3, 2, 2, 0, 3, 1, 1, 2, 3};

    auto f = h.forward(y);

    // REF_LOGL
    CHECK(approx(f.logL, -16.346077922465188), "logL vs R");

    // REF_ALPHA_T1 / T2 / LAST — flat layout n=offset[i]+j
    std::vector<double> a1 = {-0.936493439191675, -4.26869794936688,
                              -4.19970507787993, -4.71053070164592, -4.01738352108597};
    std::vector<double> a2 = {-1.77572392850112, -4.32047256257727,
                              -5.73341727978589, -6.2319577367573, -5.06226548733311};
    std::vector<double> al = {-19.1120889927474, -19.7728989657162,
                              -18.1087535583508, -17.017957153794, -17.8499652278152};
    auto flatten_v = [&](int t) {
        std::vector<double> v(h.N);
        for (int i = 0; i < h.K; ++i)
            for (int j = 0; j < h.M[i]; ++j) v[h.offset[i] + j] = f.logV[t][i][j];
        return v;
    };
    CHECK(approx_vec(flatten_v(0), a1), "alpha t=1 vs R");
    CHECK(approx_vec(flatten_v(1), a2), "alpha t=2 vs R");
    CHECK(approx_vec(flatten_v(11), al), "alpha t=12 vs R");

    // gamma
    auto p = h.posterior(y);
    std::vector<double> g1 = {0.913892153906493, 0.0253146928420813,
                              0.0187935009597898, 0.0113419771870935, 0.030657675104542};
    std::vector<double> g2 = {0.831063090254468, 0.0835202440135314,
                              0.0203941713742469, 0.0131071300893332, 0.0519153642684202};
    std::vector<double> gl = {0.0629124582637015, 0.0324900612778247,
                              0.171585149699541, 0.510747861982315, 0.222264468776618};
    CHECK(approx_vec(p.sub_post[0], g1, 1e-9), "gamma t=1 vs R");
    CHECK(approx_vec(p.sub_post[1], g2, 1e-9), "gamma t=2 vs R");
    CHECK(approx_vec(p.sub_post[11], gl, 1e-9), "gamma t=12 vs R");

    // Viterbi
    auto v = h.viterbi(y);
    std::vector<int> ref_ctx = {0,0,0,1,1,1,1,1,1,1,1,1};
    std::vector<int> ref_sub = {0,0,1,1,0,0,2,2,2,2,0,1};
    CHECK(v.ctx == ref_ctx, "viterbi ctx path vs R");
    CHECK(v.sub == ref_sub, "viterbi sub path vs R");
    CHECK(approx(v.logp, -21.670945010793947), "viterbi logp vs R");

    printf("  logL=%.12f  vit_logp=%.12f\n", f.logL, v.logp);
    printf("  ... TEST 1 done\n\n");
}

// ==============================================================
// TEST 2 — internal cross-check vs the validated flat HMM (T=200)
//          likelihood + Viterbi + posterior must match exactly
// ==============================================================
static void test2_flat_crosscheck() {
    printf("=== TEST 2: flat-HMM cross-check (T=200) ===\n");
    auto h = make_ref_model();

    std::mt19937 rng(99);
    std::uniform_int_distribution<int> ud(0, 3);
    std::vector<int> y(200);
    for (auto& v : y) v = ud(rng);

    // flatten and build the flat model with identical parameters
    std::vector<double> fpi;
    std::vector<std::vector<double>> fA;
    h.to_flat(fpi, fA);
    DiscreteEmission fem(5, 4); fem.prob = h.emission.prob;
    Hmm<DiscreteEmission<double>> fm(fem);
    fm.pi = fpi; fm.A = fA;

    auto ff = fm.forward_backward(y);
    auto hf = h.forward(y);
    CHECK(approx(ff.logL, hf.logL, 1e-9), "forward logL flat vs hierarchical");

    auto fv = fm.viterbi(y);
    auto hv = h.viterbi(y);
    // exact log-prob of the flat Viterbi path (independent computation)
    double flat_vit_logp = std::log(fpi[fv[0]]) + std::log(fem.prob[fv[0]][y[0]]);
    for (size_t t = 1; t < y.size(); ++t)
        flat_vit_logp += std::log(fA[fv[t-1]][fv[t]]) + std::log(fem.prob[fv[t]][y[t]]);
    CHECK(approx(hv.logp, flat_vit_logp, 1e-9), "viterbi logp flat vs hierarchical");
    // compare paths via flat viterbi mapped to ctx/sub
    bool paths_equal = true;
    for (size_t t = 0; t < y.size(); ++t) {
        int n = fv[t];
        int ci = (n < h.offset[1]) ? 0 : 1;
        int sj = n - h.offset[ci];
        if (ci != hv.ctx[t] || sj != hv.sub[t]) { paths_equal = false; break; }
    }
    CHECK(paths_equal, "viterbi path flat vs hierarchical");

    // posterior: flat gamma vs hierarchical sub_post
    CHECK(approx_vec(ff.gamma[0], h.posterior(y).sub_post[0], 1e-9), "posterior t=0");
    CHECK(approx_vec(ff.gamma[100], h.posterior(y).sub_post[100], 1e-9), "posterior t=100");
    CHECK(approx_vec(ff.gamma[199], h.posterior(y).sub_post[199], 1e-9), "posterior t=199");

    printf("  logL flat=%.12f hhmm=%.12f\n", ff.logL, hf.logL);
    printf("  ... TEST 2 done\n\n");
}

// ==============================================================
// TEST 3 — posterior normalization + context/substate consistency
// ==============================================================
static void test3_posterior_consistency() {
    printf("=== TEST 3: posterior consistency ===\n");
    auto h = make_ref_model();
    std::vector<int> y = {0, 0, 1, 3, 2, 2, 0, 3, 1, 1, 2, 3};
    auto p = h.posterior(y);

    bool ok = true;
    for (int t = 0; t < 12 && ok; ++t) {
        double s_ctx = 0, s_sub = 0, s_g = 0;
        for (int i = 0; i < h.K; ++i) s_ctx += p.ctx_post[t][i];
        for (int n = 0; n < h.N; ++n) s_sub += p.sub_post[t][n];
        for (int i = 0; i < h.K; ++i)
            for (int j = 0; j < h.M[i]; ++j) s_g += p.gamma[t][i][j];
        if (!approx(s_ctx, 1.0, 1e-9) || !approx(s_sub, 1.0, 1e-9) ||
            !approx(s_g, 1.0, 1e-9)) ok = false;
        // ctx_post == sum of gamma rows
        for (int i = 0; i < h.K; ++i) {
            double s = 0;
            for (int j = 0; j < h.M[i]; ++j) s += p.gamma[t][i][j];
            if (!approx(s, p.ctx_post[t][i], 1e-9)) ok = false;
        }
    }
    CHECK(ok, "posterior rows sum to 1 and aggregate correctly");
    printf("  ... TEST 3 done\n\n");
}

// ==============================================================
// TEST 4 — EM recovery on discrete data (K=2, M={2,2}, T=3000)
// ==============================================================
static void test4_em_discrete() {
    printf("=== TEST 4: EM parameter recovery (discrete, T=3000) ===\n");
    // ground truth
    DiscreteEmission em(4, 3);
    em.prob = {
        {0.85, 0.10, 0.05},   // ctx0 sub0
        {0.10, 0.80, 0.10},   // ctx0 sub1
        {0.05, 0.10, 0.85},   // ctx1 sub0
        {0.80, 0.10, 0.10},   // ctx1 sub1
    };
    HHMM<DiscreteEmission<double>> truth;
    truth.init({2, 2}, em);
    truth.pi0 = {0.5, 0.5};
    truth.A = {{0.8, 0.2}, {0.3, 0.7}};
    truth.pi_v = {{0.6, 0.4}, {0.7, 0.3}};
    truth.Ah = { {{0.6, 0.2}, {0.3, 0.4}}, {{0.5, 0.3}, {0.2, 0.5}} };
    truth.eend = { {0.2, 0.3}, {0.2, 0.3} };

    auto data = truth.sample(3000, 7);

    // init: truth perturbed by +-0.05
    HHMM<DiscreteEmission<double>> h;
    DiscreteEmission em0(4, 3);
    em0.prob = {
        {0.80, 0.14, 0.06}, {0.14, 0.76, 0.10},
        {0.08, 0.13, 0.79}, {0.76, 0.13, 0.11},
    };
    h.init({2, 2}, em0);
    h.pi0 = {0.52, 0.48};
    h.A = {{0.76, 0.24}, {0.34, 0.66}};
    h.pi_v = {{0.62, 0.38}, {0.66, 0.34}};
    h.Ah = { {{0.58, 0.22}, {0.32, 0.38}}, {{0.48, 0.32}, {0.22, 0.48}} };
    h.eend = { {0.20, 0.30}, {0.22, 0.28} };

    double logL0 = h.forward(data.y).logL;
    auto fit = h.fit(data.y, 200, 1e-7, false);
    printf("  logL: %.2f -> %.2f in %d iters (conv=%d)\n",
           logL0, fit.final_logL, fit.n_iter, (int)fit.converged);

    // logL must not decrease
    bool mono = true;
    for (size_t k = 1; k < fit.logL_history.size(); ++k)
        if (fit.logL_history[k] < fit.logL_history[k-1] - 1e-6) mono = false;
    CHECK(mono, "EM logL monotone non-decreasing");
    CHECK(fit.final_logL >= logL0 - 1e-9, "EM improved likelihood");

    // parameter recovery
    bool A_ok = true;
    for (int i = 0; i < 2; ++i) for (int j = 0; j < 2; ++j)
        if (std::abs(h.A[i][j] - truth.A[i][j]) > 0.10) A_ok = false;
    CHECK(A_ok, "context transition A recovered");

    bool B_ok = true;
    for (int n = 0; n < 4; ++n) for (int m = 0; m < 3; ++m)
        if (std::abs(h.emission.prob[n][m] - em.prob[n][m]) > 0.10) B_ok = false;
    CHECK(B_ok, "emission B recovered");

    // decoded path agreement with true context path
    auto v = h.viterbi(data.y);
    int agree = 0;
    for (size_t t = 0; t < data.y.size(); ++t)
        if (v.ctx[t] == data.ctx[t]) ++agree;
    double acc = 100.0 * agree / data.y.size();
    printf("  context decoding accuracy: %.2f%%\n", acc);
    CHECK(acc > 70.0, "context decoding accuracy > 70%");

    printf("  ... TEST 4 done\n\n");
}

// ==============================================================
// TEST 5 — Gaussian HHMM: EM recovery + flat likelihood cross-check
// ==============================================================
static void test5_em_gaussian() {
    printf("=== TEST 5: Gaussian HHMM (T=4000) ===\n");
    GaussianEmission em(4);
    em.mu = {-3.0, -1.0, 2.0, 4.0};
    em.sigma2 = {0.64, 0.64, 0.64, 0.64};
    HHMM<GaussianEmission<double>> truth;
    truth.init({2, 2}, em);
    truth.pi0 = {0.5, 0.5};
    truth.A = {{0.9, 0.1}, {0.15, 0.85}};
    truth.pi_v = {{0.5, 0.5}, {0.6, 0.4}};
    truth.Ah = { {{0.7, 0.2}, {0.2, 0.6}}, {{0.6, 0.25}, {0.3, 0.5}} };
    truth.eend = { {0.1, 0.2}, {0.15, 0.2} };

    auto data = truth.sample(4000, 11);

    HHMM<GaussianEmission<double>> h;
    GaussianEmission em0(4);
    em0.mu = {-2.5, -0.5, 1.5, 3.5};
    em0.sigma2 = {0.5, 0.5, 0.5, 0.5};
    h.init({2, 2}, em0);
    h.pi0 = {0.5, 0.5};
    h.A = {{0.85, 0.15}, {0.2, 0.8}};
    h.pi_v = {{0.5, 0.5}, {0.55, 0.45}};
    h.Ah = { {{0.65, 0.25}, {0.25, 0.55}}, {{0.55, 0.3}, {0.35, 0.45}} };
    h.eend = { {0.1, 0.2}, {0.15, 0.2} };

    double logL0 = h.forward(data.y).logL;
    auto fit = h.fit(data.y, 300, 1e-7, false);
    printf("  logL: %.2f -> %.2f in %d iters (conv=%d)\n",
           logL0, fit.final_logL, fit.n_iter, (int)fit.converged);

    bool mu_ok = true;
    for (int n = 0; n < 4; ++n)
        if (std::abs(h.emission.mu[n] - em.mu[n]) > 0.2) mu_ok = false;
    CHECK(mu_ok, "Gaussian means recovered");

    bool mono = true;
    for (size_t k = 1; k < fit.logL_history.size(); ++k)
        if (fit.logL_history[k] < fit.logL_history[k-1] - 1e-6) mono = false;
    CHECK(mono, "Gaussian EM logL monotone");

    // flat cross-check on the FITTED parameters (exact equality)
    std::vector<double> fpi;
    std::vector<std::vector<double>> fA;
    h.to_flat(fpi, fA);
    GaussianEmission fem(4); fem.mu = h.emission.mu; fem.sigma2 = h.emission.sigma2;
    Hmm<GaussianEmission<double>> fm(fem);
    fm.pi = fpi; fm.A = fA;
    double flat_ll = fm.log_likelihood(data.y);
    double hhmm_ll = h.forward(data.y).logL;
    CHECK(approx(flat_ll, hhmm_ll, 1e-8), "fitted Gaussian logL flat vs hierarchical");
    printf("  fitted logL: flat=%.10f hhmm=%.10f\n", flat_ll, hhmm_ll);

    // context decoding accuracy
    auto v = h.viterbi(data.y);
    int agree = 0;
    for (size_t t = 0; t < data.y.size(); ++t)
        if (v.ctx[t] == data.ctx[t]) ++agree;
    double acc = 100.0 * agree / data.y.size();
    printf("  context decoding accuracy: %.2f%%\n", acc);
    CHECK(acc > 85.0, "Gaussian context decoding accuracy > 85%");

    printf("  ... TEST 5 done\n\n");
}

// ==============================================================
// TEST 6 — sampling statistics match the generative model
// ==============================================================
static void test6_sampling() {
    printf("=== TEST 6: sampler statistics (T=50000) ===\n");
    auto h = make_ref_model();
    auto s = h.sample(50000, 2024);

    // marginal emission distribution per symbol
    std::vector<double> sym(4, 0.0);
    for (auto v : s.y) sym[v] += 1.0;
    for (auto& v : sym) v /= s.y.size();

    // theoretical stationary symbol distribution — estimate by direct
    // enumeration of the flattened chain's stationary distribution
    std::vector<double> fpi;
    std::vector<std::vector<double>> fA;
    h.to_flat(fpi, fA);
    // power iteration on the flat chain
    std::vector<double> stat = fpi;
    for (int it = 0; it < 2000; ++it) {
        std::vector<double> nxt(5, 0.0);
        for (int a = 0; a < 5; ++a)
            for (int b = 0; b < 5; ++b) nxt[b] += stat[a] * fA[a][b];
        stat = nxt;
    }
    std::vector<double> sym_theory(4, 0.0);
    for (int n = 0; n < 5; ++n)
        for (int m = 0; m < 4; ++m)
            sym_theory[m] += stat[n] * h.emission.prob[n][m];

    bool ok = true;
    for (int m = 0; m < 4; ++m)
        if (std::abs(sym[m] - sym_theory[m]) > 0.01) ok = false;
    CHECK(ok, "sampled symbol frequencies match stationary distribution");

    // context occupancy vs stationary context distribution
    std::vector<double> occ(2, 0.0);
    for (auto c : s.ctx) occ[c] += 1.0;
    for (auto& v : occ) v /= s.ctx.size();
    std::vector<double> ctx_theory(2, 0.0);
    for (int n = 0; n < 5; ++n) ctx_theory[n < 2 ? 0 : 1] += stat[n];
    ok = true;
    for (int i = 0; i < 2; ++i)
        if (std::abs(occ[i] - ctx_theory[i]) > 0.01) ok = false;
    CHECK(ok, "sampled context occupancy matches stationary distribution");
    printf("  ctx occ: sampled=[%.4f %.4f] theory=[%.4f %.4f]\n",
           occ[0], occ[1], ctx_theory[0], ctx_theory[1]);
    printf("  ... TEST 6 done\n\n");
}

int main() {
    printf("\n==================================================\n");
    printf("  HHMM (two-level, Fine 1998) validation suite\n");
    printf("  R reference: r_validate/hhmm_ref.R\n");
    printf("==================================================\n\n");
    test1_r_reference();
    test2_flat_crosscheck();
    test3_posterior_consistency();
    test4_em_discrete();
    test5_em_gaussian();
    test6_sampling();
    printf("==================================================\n");
    printf("  Results: %d / %d passed\n", g_passed, g_tests);
    printf("==================================================\n\n");
    return (g_passed == g_tests) ? 0 : 1;
}
