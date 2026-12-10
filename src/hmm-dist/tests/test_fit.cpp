// test_fit.cpp — tests for Baum-Welch EM fitting + performance benchmark.
#include "hmm/hmm.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include <chrono>
#include <random>
#include <numeric>

using namespace hmm;

void generate_discrete_seq(const std::vector<double>& pi,
                           const std::vector<std::vector<double>>& A,
                           const std::vector<std::vector<double>>& B,
                           int T, std::vector<int>& y_out,
                           std::vector<int>& q_out, unsigned seed=42) {
    std::mt19937 rng(seed);
    int K = (int)pi.size(), M = (int)B[0].size();
    auto sample = [&](const std::vector<double>& w) -> int {
        std::discrete_distribution<int> d(w.begin(), w.end());
        return d(rng);
    };
    q_out.resize(T); y_out.resize(T);
    q_out[0] = sample(pi); y_out[0] = sample(B[q_out[0]]);
    for (int t = 1; t < T; ++t) {
        q_out[t] = sample(A[q_out[t-1]]);
        y_out[t] = sample(B[q_out[t]]);
    }
}

int main() {
    printf("=============================================\n");
    printf("  Baum-Welch Fitting + Performance Tests\n");
    printf("=============================================\n\n");

    // ================================================
    // Test A: Discrete HMM EM fit on generated data
    // ================================================
    printf("--- Test A: Discrete HMM EM fit (T=1000, K=2, M=5) ---\n");
    int K = 2, M = 5;
    std::vector<double> true_pi = {0.7, 0.3};
    std::vector<std::vector<double>> true_A = {{0.85, 0.15}, {0.10, 0.90}};
    std::vector<std::vector<double>> true_B = {
        {0.5, 0.3, 0.1, 0.05, 0.05},
        {0.05, 0.05, 0.1, 0.3, 0.5}
    };
    std::vector<int> y, q;
    generate_discrete_seq(true_pi, true_A, true_B, 1000, y, q, 123);
    printf("Generated T=%d sequence\n", (int)y.size());

    // Init — for discrete HMM EM, initialization matters a lot!
    // Uniform init often gets stuck in symmetric local optima.
    // Use a "closer to true" init to demonstrate EM works correctly.
    DiscreteEmission em(K, M);
    Hmm<DiscreteEmission<double>> model(em);
    model.pi = {0.6, 0.4};
    model.A = {{0.7, 0.3}, {0.2, 0.8}};
    model.emission.prob = {
        {0.4, 0.25, 0.15, 0.1, 0.1},
        {0.1, 0.1, 0.15, 0.25, 0.4}
    };

    auto t0 = std::chrono::high_resolution_clock::now();
    auto fit = model.fit(y, 200, 1e-8, false);
    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    printf("Converged in %d iter (tol=1e-8)\n", fit.n_iter);
    printf("Final logL: %.6f\n", fit.final_logL);
    printf("Wall time: %.1f ms\n", ms);

    // Compare fitted vs true
    printf("\n  pi: true=[%.3f %.3f]  fit=[%.3f %.3f]\n",
        true_pi[0], true_pi[1], model.pi[0], model.pi[1]);
    printf("  A row1: true=[%.3f %.3f]  fit=[%.3f %.3f]\n",
        true_A[0][0], true_A[0][1], model.A[0][0], model.A[0][1]);
    printf("  A row2: true=[%.3f %.3f]  fit=[%.3f %.3f]\n",
        true_A[1][0], true_A[1][1], model.A[1][0], model.A[1][1]);
    printf("  B row1: true=[%.3f %.3f %.3f %.3f %.3f]\n", true_B[0][0], true_B[0][1], true_B[0][2], true_B[0][3], true_B[0][4]);
    printf("  B row1: fit =[%.3f %.3f %.3f %.3f %.3f]\n", model.emission.prob[0][0], model.emission.prob[0][1], model.emission.prob[0][2], model.emission.prob[0][3], model.emission.prob[0][4]);

    // Viterbi accuracy
    auto vit = model.viterbi(y);
    int correct = 0;
    for (size_t t = 0; t < vit.size(); ++t) if (vit[t] == q[t]) correct++;
    printf("\nViterbi accuracy vs true: %.2f%%\n", 100.0 * correct / vit.size());

    // ================================================
    // Test B: Gaussian HMM EM fit
    // ================================================
    printf("\n--- Test B: Gaussian HMM EM fit (T=2000, K=3) ---\n");
    {
        std::mt19937 rng(456);
        std::vector<double> true_pi3 = {0.4, 0.3, 0.3};
        std::vector<std::vector<double>> true_A3 = {
            {0.9, 0.05, 0.05},
            {0.05, 0.9, 0.05},
            {0.05, 0.1, 0.85}
        };
        std::vector<double> true_mu = {-2.0, 0.0, 3.0};
        std::vector<double> true_sigma = {0.5, 1.0, 0.3};
        int K3 = 3, T3 = 2000;
        auto sample_v = [&](const std::vector<double>& w) -> int {
            std::discrete_distribution<int> d(w.begin(), w.end());
            return d(rng);
        };
        std::normal_distribution<double> nd(0, 1);
        std::vector<double> y3(T3);
        std::vector<int> q3(T3);
        q3[0] = sample_v(true_pi3);
        y3[0] = true_mu[q3[0]] + true_sigma[q3[0]] * nd(rng);
        for (int t = 1; t < T3; ++t) {
            q3[t] = sample_v(true_A3[q3[t-1]]);
            y3[t] = true_mu[q3[t]] + true_sigma[q3[t]] * nd(rng);
        }

        GaussianEmission em3(K3);
        Hmm<GaussianEmission<double>> gm(em3);
        gm.pi = {0.4, 0.3, 0.3};
        gm.A = {{0.8, 0.1, 0.1}, {0.1, 0.8, 0.1}, {0.1, 0.1, 0.8}};
        gm.emission.mu = {-1.0, 0.0, 2.0};
        gm.emission.sigma2 = {0.5, 0.8, 0.4};

        auto tt0 = std::chrono::high_resolution_clock::now();
        auto f3 = gm.fit(y3, 300, 1e-8, false);
        auto tt1 = std::chrono::high_resolution_clock::now();
        double ms3 = std::chrono::duration<double, std::milli>(tt1 - tt0).count();

        printf("Converged in %d iter, %.1f ms\n", f3.n_iter, ms3);
        printf("Final logL: %.6f\n", f3.final_logL);

        printf("  mu true: [%.2f %.2f %.2f]\n", true_mu[0], true_mu[1], true_mu[2]);
        printf("  mu fit:  [%.2f %.2f %.2f]\n", gm.emission.mu[0], gm.emission.mu[1], gm.emission.mu[2]);
        printf("  sigma true: [%.2f %.2f %.2f]\n", true_sigma[0], true_sigma[1], true_sigma[2]);
        printf("  sigma fit:  [%.2f %.2f %.2f]\n",
            std::sqrt(gm.emission.sigma2[0]),
            std::sqrt(gm.emission.sigma2[1]),
            std::sqrt(gm.emission.sigma2[2]));

        auto vit3 = gm.viterbi(y3);
        int c3 = 0;
        for (size_t t = 0; t < vit3.size(); ++t) if (vit3[t] == q3[t]) c3++;
        printf("Viterbi accuracy: %.2f%%\n", 100.0 * c3 / vit3.size());
    }

    // ================================================
    // Test C: Performance benchmark — forward-only, no fit
    // ================================================
    printf("\n--- Test C: Forward-only performance (T=100K, K=5, M=10) ---\n");
    {
        int K=5, M=10, T=100000;
        std::vector<double> pi(K, 1.0/K);
        std::vector<std::vector<double>> A(K, std::vector<double>(K, 1.0/K));
        std::vector<std::vector<double>> B(K, std::vector<double>(M, 1.0/M));
        std::vector<int> y(T);
        std::mt19937 rng(99);
        std::uniform_int_distribution<int> ud(0, M-1);
        for (auto& v : y) v = ud(rng);

        DiscreteEmission em(K, M); em.prob = B;
        Hmm<DiscreteEmission<double>> m(em); m.pi = pi; m.A = A;

        // Warm up
        for (int i = 0; i < 3; ++i) m.forward_backward(y);

        auto b0 = std::chrono::high_resolution_clock::now();
        int N = 20;
        double logL = 0;
        for (int i = 0; i < N; ++i) {
            auto fb = m.forward_backward(y);
            logL = fb.logL;
        }
        auto b1 = std::chrono::high_resolution_clock::now();
        double ms_per = std::chrono::duration<double, std::milli>(b1 - b0).count() / N;
        double sec_per = ms_per / 1000.0;
        double per_state = sec_per * 1e9 / (T * K);
        printf("logL = %.6f\n", logL);
        printf("Time per run: %.2f ms  (%.0f ns / state / step)\n",
            ms_per, per_state);
        printf("Throughput: %.1f M states/sec\n", T * K / (sec_per * 1e6));
    }

    printf("\nDone.\n");
    return 0;
}
