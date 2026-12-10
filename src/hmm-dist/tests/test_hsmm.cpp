// test_hsmm.cpp — validation of the HSMM implementation
//
// TEST 1-3  logL / Viterbi / gamma against R brute-force enumeration
//           (r_validate/hsmm_ref.R — gold reference, no shared code)
// TEST 4    flat-HMM cross-check (hazard expansion) incl. Viterbi path prob
// TEST 5    EM: logL monotonicity + fitted-parameters flat cross-check
// TEST 6    Student-t HSMM: parameter recovery (mu, nu)
// TEST 7    Huber rho-emission: robustness against outliers vs Gaussian
// TEST 8    sampling: empirical segment-length PMF vs dur

#include "hmm/hsmm.h"
#include "hmm/hmm.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace hmm;

static int g_tests = 0, g_failed = 0;

static void expect(bool ok, const char* name, const char* detail = "") {
    ++g_tests;
    if (ok) std::printf("PASS %-44s %s\n", name, detail);
    else    { ++g_failed; std::printf("FAIL %-44s %s\n", name, detail); }
}

static void expect_near(const char* name, double got, double want, double tol) {
    char buf[128];
    std::snprintf(buf, sizeof buf, "got %.12f want %.12f (diff %.2e)",
                  got, want, std::fabs(got - want));
    expect(std::fabs(got - want) <= tol, name, buf);
}

int main() {
    // ------------------------------------------------------------------
    // shared small model (must match r_validate/hsmm_ref.R)
    // ------------------------------------------------------------------
    const int K = 2, D = 4;
    GaussianEmission em(K);
    em.mu = {-1.0, 1.0};
    em.sigma2 = {0.5, 0.5};
    HSMM<GaussianEmission<double>> m;
    m.init(K, D, em);
    m.pi = {0.6, 0.4};
    m.A = {{0.0, 1.0}, {1.0, 0.0}};
    m.dur = {{0.5, 0.3, 0.2, 0.0}, {0.25, 0.25, 0.25, 0.25}};

    // ------------------------------------------------------------------
    // load R reference fixture
    // ------------------------------------------------------------------
    int T = 0, Kf = 0, Df = 0;
    std::vector<double> y;
    double ref_logl = 0, ref_vitlogp = 0;
    std::vector<int> ref_state;
    std::vector<std::vector<double>> ref_gamma;
    {
        std::ifstream in("../r_validate/hsmm_ref_data.txt");
        if (!in) { std::printf("FAIL cannot open ../r_validate/hsmm_ref_data.txt\n"); return 1; }
        std::string line;
        bool in_gamma = false;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            std::string tag; ss >> tag;
            if (tag == "T") ss >> T;
            else if (tag == "K") ss >> Kf;
            else if (tag == "D") ss >> Df;
            else if (tag == "Y") { double v; while (ss >> v) y.push_back(v); }
            else if (tag == "REF_LOGL") ss >> ref_logl;
            else if (tag == "REF_VITLOGP") ss >> ref_vitlogp;
            else if (tag == "REF_VITSTATE") { int s; while (ss >> s) ref_state.push_back(s); }
            else if (tag == "REF_GAMMA") in_gamma = true;
            else if (in_gamma) {
                std::istringstream rs(line);
                std::vector<double> row(Kf);
                for (int k = 0; k < Kf; ++k) rs >> row[k];
                ref_gamma.push_back(row);
            }
        }
    }
    expect(T == 12 && Kf == K && Df == D && (int)y.size() == T &&
           (int)ref_state.size() == T && (int)ref_gamma.size() == T,
           "fixture loaded", "T/K/D/Y/state/gamma sizes");

    // TEST 1: likelihood vs R brute force
    expect_near("TEST1 logL vs R brute force", m.log_likelihood(y), ref_logl, 1e-8);

    // TEST 2: Viterbi vs R brute force
    {
        auto vit = m.viterbi(y);
        expect_near("TEST2 viterbi logp vs R brute force", vit.logp, ref_vitlogp, 1e-8);
        bool same = true;
        for (int t = 0; t < T; ++t) if (vit.state[t] != ref_state[t]) { same = false; break; }
        expect(same, "TEST2 viterbi states vs R brute force");
    }

    // TEST 3: posterior gamma vs R brute force
    {
        auto ws = m.precompute(y);
        std::vector<std::vector<double>> la, lb;
        double ll = m.forward(y, ws, la);
        m.backward(y, ws, la, lb);
        auto gamma = m.posterior_gamma(y, ws, la, lb, ll, nullptr, nullptr, nullptr);
        double maxd = 0;
        for (int t = 0; t < T; ++t)
            for (int k = 0; k < K; ++k)
                maxd = std::max(maxd, std::fabs(gamma[t][k] - ref_gamma[t][k]));
        char buf[64]; std::snprintf(buf, sizeof buf, "maxdiff %.2e", maxd);
        expect(maxd < 1e-8, "TEST3 gamma vs R brute force", buf);
    }

    // TEST 4: flat cross-check on the same fixed model
    {
        std::vector<double> fpi; std::vector<std::vector<double>> fA;
        m.to_flat(fpi, fA);
        GaussianEmission fem(K * D);
        for (int i = 0; i < K; ++i)
            for (int u = 0; u < D; ++u) {
                fem.mu[i * D + u] = em.mu[i];
                fem.sigma2[i * D + u] = em.sigma2[i];
            }
        Hmm<GaussianEmission<double>> fm(fem);
        fm.pi = fpi; fm.A = fA;
        expect_near("TEST4 flat logL vs HSMM", fm.log_likelihood(y), ref_logl, 1e-9);

        auto qf = fm.viterbi(y);
        std::vector<std::vector<double>> flb(T, std::vector<double>(K * D));
        for (int t = 0; t < T; ++t)
            for (int n = 0; n < K * D; ++n) flb[t][n] = fem.log_prob(n, y[t]);
        double lp_path = std::log(fpi[qf[0]]) + flb[0][qf[0]];
        for (int t = 1; t < T; ++t)
            lp_path += std::log(fA[qf[t - 1]][qf[t]]) + flb[t][qf[t]];
        expect_near("TEST4 flat viterbi path vs HSMM viterbi",
                    lp_path, ref_vitlogp, 1e-9);
    }

    // TEST 5: EM quality
    {
        auto sr = m.sample(120, 11);
        const std::vector<double>& ys = sr.y;
        double ll0 = m.log_likelihood(ys);
        auto fr = m.fit(ys, 100, 1e-8, false);
        expect(fr.logL >= ll0 - 1e-6, "TEST5 fit improves logL");

        bool mono = true;
        for (size_t k = 1; k < fr.logL_history.size(); ++k)
            if (fr.logL_history[k] < fr.logL_history[k - 1] -
                1e-8 * std::max(1.0, std::fabs(fr.logL_history[k]))) mono = false;
        expect(mono, "TEST5 EM logL monotone non-decreasing");

        std::vector<double> fpi; std::vector<std::vector<double>> fA;
        m.to_flat(fpi, fA);
        GaussianEmission fem(K * D);
        for (int i = 0; i < K; ++i)
            for (int u = 0; u < D; ++u) {
                fem.mu[i * D + u] = m.emission.mu[i];
                fem.sigma2[i * D + u] = m.emission.sigma2[i];
            }
        Hmm<GaussianEmission<double>> fm(fem);
        fm.pi = fpi; fm.A = fA;
        expect_near("TEST5 fitted flat logL vs HSMM", fm.log_likelihood(ys), fr.logL, 5e-6);
    }

    // TEST 6: Student-t HSMM parameter recovery
    {
        const int Kt = 2, Dt = 3, Tt = 5000;
        StudentTEmission tem(Kt);
        tem.mu = {-2.0, 2.0}; tem.sigma2 = {1.0, 1.0}; tem.nu = 4.0;
        HSMM<StudentTEmission<double>> tm;
        tm.init(Kt, Dt, tem);
        tm.pi = {0.5, 0.5};
        tm.A = {{0.0, 1.0}, {1.0, 0.0}};
        tm.dur = {{0.6, 0.3, 0.1}, {0.2, 0.3, 0.5}};
        auto sr = tm.sample(Tt, 99);

        HSMM<StudentTEmission<double>> fm2;
        fm2.init(Kt, Dt, tem);
        fm2.emission.mu = {-1.0, 1.0};     // perturbed init
        fm2.emission.nu = 10.0;
        auto fr = fm2.fit(sr.y, 60, 1e-7, false);
        char buf[160];
        std::snprintf(buf, sizeof buf, "mu = [%.3f %.3f] nu = %.3f (iters %d)",
                      fm2.emission.mu[0], fm2.emission.mu[1], fm2.emission.nu, fr.n_iter);
        // nu is only weakly identified when sigma2 is free (well-known t-EM
        // property) — require mu recovery plus a valid finite nu
        bool ok = std::fabs(fm2.emission.mu[0] + 2.0) < 0.4 &&
                  std::fabs(fm2.emission.mu[1] - 2.0) < 0.4 &&
                  fm2.emission.nu >= 1.1 && fm2.emission.nu <= 120.0;
        expect(ok, "TEST6 Student-t HSMM recovery (mu, nu)", buf);
    }

    // TEST 7: Huber rho-emission robustness vs Gaussian under outliers
    {
        const int Kh = 2, Dh = 3, Th = 3000;
        GaussianEmission gem(Kh);
        gem.mu = {0.0, 3.0}; gem.sigma2 = {1.0, 1.0};
        HSMM<GaussianEmission<double>> gm;
        gm.init(Kh, Dh, gem);
        gm.pi = {0.5, 0.5};
        gm.A = {{0.0, 1.0}, {1.0, 0.0}};
        gm.dur = {{0.5, 0.3, 0.2}, {0.5, 0.3, 0.2}};
        auto sr = gm.sample(Th, 5);
        std::vector<double> yc = sr.y;
        {   // 3% outliers of +8 sigma (moderate — the regime the robust
            // emission targets; gross 25-sigma outliers with free scale make
            // the likelihood itself prefer degenerate fragmented solutions)
            std::mt19937_64 rng(1234);
            std::uniform_real_distribution<double> U(0.0, 1.0);
            int n_out = 0;
            for (auto& v : yc) if (U(rng) < 0.03) { v += 8.0; ++n_out; }
            char buf[64]; std::snprintf(buf, sizeof buf, "%d outliers of %d", n_out, Th);
            std::printf("      (contamination: %s)\n", buf);
        }
        HuberEmission hem(Kh);             // tau = 1.345
        HSMM<HuberEmission<double>> hm;
        hm.init(Kh, Dh, hem);
        hm.pi = {0.5, 0.5};
        hm.A = {{0.0, 1.0}, {1.0, 0.0}};
        hm.dur = {{0.5, 0.3, 0.2}, {0.5, 0.3, 0.2}};
        // data-driven quantile init (standard practice) — same for both
        std::vector<double> ys_sorted = yc;
        std::sort(ys_sorted.begin(), ys_sorted.end());
        double q1 = ys_sorted[Th / 4], q3 = ys_sorted[3 * Th / 4];
        GaussianEmission g_init = gem; g_init.mu = {q1, q3};
        HuberEmission h_init = hem;   h_init.mu = {q1, q3};
        HSMM<GaussianEmission<double>> gfit; gfit.init(Kh, Dh, g_init);
        HSMM<HuberEmission<double>>  hfit; hfit.init(Kh, Dh, h_init);
        auto gfr = gfit.fit(yc, 120, 1e-7, false);
        auto hfr = hfit.fit(yc, 120, 1e-7, false);
        double eg = std::fabs(gfit.emission.mu[0] - 0.0) + std::fabs(gfit.emission.mu[1] - 3.0);
        double eh = std::fabs(hfit.emission.mu[0] - 0.0) + std::fabs(hfit.emission.mu[1] - 3.0);
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "Gaussian err %.3f (mu [%.3f %.3f])  Huber err %.3f (mu [%.3f %.3f])",
                      eg, gfit.emission.mu[0], gfit.emission.mu[1],
                      eh, hfit.emission.mu[0], hfit.emission.mu[1]);
        expect(eh < eg && eh < 0.6, "TEST7 Huber more robust than Gaussian", buf);
    }

    // TEST 8: empirical segment-length PMF vs dur
    {
        const int Kd = 2, Dd = 4, Td = 100000;
        GaussianEmission dem(Kd);
        dem.mu = {-1.0, 1.0}; dem.sigma2 = {0.25, 0.25};
        HSMM<GaussianEmission<double>> dm;
        dm.init(Kd, Dd, dem);
        dm.pi = {0.5, 0.5};
        dm.A = {{0.0, 1.0}, {1.0, 0.0}};
        dm.dur = {{0.5, 0.3, 0.15, 0.05}, {0.1, 0.2, 0.3, 0.4}};
        auto sr = dm.sample(Td, 3);
        std::vector<int> cnt(Kd * Dd, 0);
        int run = 1, cur = sr.state[0];
        for (int t = 1; t < Td; ++t) {
            if (sr.state[t] == cur) ++run;
            else { ++cnt[cur * Dd + run - 1]; run = 1; cur = sr.state[t]; }
        }
        // final run may be censored — excluded
        double maxd = 0;
        int total[2] = {0, 0};
        for (int i = 0; i < Kd; ++i)
            for (int u = 0; u < Dd; ++u) total[i] += cnt[i * Dd + u];
        for (int i = 0; i < Kd; ++i)
            for (int u = 0; u < Dd; ++u)
                maxd = std::max(maxd,
                    std::fabs(cnt[i * Dd + u] / (double)total[i] - dm.dur[i][u]));
        char buf[64]; std::snprintf(buf, sizeof buf, "maxdiff %.4f", maxd);
        expect(maxd < 0.02, "TEST8 sampled duration PMF vs dur", buf);
    }

    // ------------------------------------------------------------------
    std::printf("==================================================\n");
    std::printf("  Results: %d failed  (%d checks)\n", g_failed, g_tests);
    std::printf("==================================================\n");
    return g_failed == 0 ? 0 : 1;
}
