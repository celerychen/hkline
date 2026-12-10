// test_gsoc17_bridge.cpp — 与 gsoc17-hhmm-master 参考代码的桥接验证
//
// 参考仓库没有单元测试（hhmm/main.R 是 rstan MCMC 脚本，sim-fine1998.R
// 只采样画图），因此桥接建立在其采样器上：
// r_validate/gsoc17_bridge.R 用参考仓库原版 hhmm/R/hhmm-sim.R（ref 包引用
// 语义的递归激活）复刻 hhmm/main.R 的 2x2 高斯混合树并生成 fixture。
//
// 重要发现：参考采样器第 85 行
//     sample(get_siblings(n), 1, prob = get_parent(n)$A_d[, n$i])
// 中 get_parent(n) 返回 ref 包装对象，$A_d 取到 NULL → sample(prob=NULL)
// 退化为均匀切换，A_d 从未生效。其实际语义（对这棵树）精确推导为
//     P(next ctx) = 1/3 [均匀抽中该上下文] + 1/3 · pi_d [q2e → root 重抽]
// 与当前上下文无关 → pi0=[0.35,0.65]（首步），A=[[0.45,0.55],[0.45,0.55]]，
// eend=1，Ah=0，pi_v 同原树。实测大样本占用 0.449/0.551 与 0.45/0.55 吻合。
//
// 测试内容：
//   TEST A  forward() 在参考采样序列上的 logL == 数学闭式（1e-9）
//   TEST B  forward() logL == R fixture 记录的闭式值（1e-8）
//   TEST C  sample() 的 (ctx,sub) 频率 == 参考采样器实测频率（±0.005）
//           且 == 理论值 [.225 .225 .44 .11]（±0.005）
//   TEST D  sample() 的上下文一步转移 ≈ [[0.45,0.55],[0.45,0.55]]（±0.01）

#include "hmm/hhmm.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace hmm;

static int g_fails = 0;

static void check(bool ok, const std::string& name, const std::string& detail) {
    std::printf("  [%s] %s  (%s)\n", ok ? "PASS" : "FAIL", name.c_str(), detail.c_str());
    if (!ok) ++g_fails;
}

int main() {
    std::printf("==================================================\n");
    std::printf("  gsoc17-hhmm-master bridge validation\n");
    std::printf("  fixture from the ORIGINAL hhmm-sim.R sampler\n");
    std::printf("==================================================\n\n");

    // ---- fixture（由 r_validate/gsoc17_bridge.R 生成）----
    std::ifstream in("../r_validate/gsoc17_bridge_data.txt");
    if (!in) {
        std::printf("FAIL: cannot open gsoc17_bridge_data.txt — run gsoc17_bridge.R first\n");
        return 1;
    }
    double ref_logl = 0.0, ref_freq[4] = {0, 0, 0, 0};
    std::vector<double> y;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.rfind("# GSOC17_LOGL", 0) == 0)
            std::sscanf(line.c_str(), "# GSOC17_LOGL %lf", &ref_logl);
        else if (line.rfind("# GSOC17_FREQ", 0) == 0)
            std::sscanf(line.c_str(), "# GSOC17_FREQ %lf %lf %lf %lf",
                        &ref_freq[0], &ref_freq[1], &ref_freq[2], &ref_freq[3]);
        else if (line[0] != '#') {
            double v;
            std::sscanf(line.c_str(), "%lf", &v);
            y.push_back(v);
        }
    }
    check(y.size() == 200, "reference sequence loaded", "T=" + std::to_string(y.size()));

    // ---- 参考树 → 两层 HHMM 的精确映射（参考代码实际语义）----
    // ctx0 = q21 {mu=-50,-25} pi_v=.5/.5    ctx1 = q22 {mu=50,25} pi_v=.8/.2
    HHMM<GaussianEmission<double>> h;
    GaussianEmission em(4);
    em.mu     = {-50, -25, 50, 25};
    em.sigma2 = {1, 1, 1, 1};
    h.init({2, 2}, em);
    h.pi0  = {0.35, 0.65};                              // root pi_d（首步）
    h.A    = {{0.45, 0.55}, {0.45, 0.55}};              // 均匀切换的实际语义
    h.pi_v = {{0.5, 0.5}, {0.8, 0.2}};                  // q21/q22 的 pi_d
    h.Ah   = {{{0, 0}, {0, 0}}, {{0, 0}, {0, 0}}};      // 每步必 END
    h.eend = {{1, 1}, {1, 1}};

    // ---- TEST A/B：logL 三方对比 ----
    // flat 化：首步 flat_pi = pi0 (x) pi_v = [.175 .175 .52 .13]
    //          t>=1 flat_A 每行 = A (x) pi_v = [.225 .225 .44 .11]
    const double fpi[4]  = {0.175, 0.175, 0.52, 0.13};
    const double frow[4] = {0.225, 0.225, 0.44, 0.11};
    auto mixdens = [&](double v, const double* w) {
        double s = 0.0;
        for (int n = 0; n < 4; ++n) {
            double d = v - em.mu[n];
            s += w[n] * std::exp(-0.5 * d * d) / std::sqrt(2.0 * M_PI);
        }
        return s;
    };
    double closed = std::log(mixdens(y[0], fpi));
    for (std::size_t t = 1; t < y.size(); ++t)
        closed += std::log(mixdens(y[t], frow));

    double logl = h.forward(y).logL;
    char buf[128];
    std::snprintf(buf, sizeof(buf), "logL=%.12f closed=%.12f", logl, closed);
    check(std::fabs(logl - closed) < 1e-9, "logL vs closed form", buf);
    std::snprintf(buf, sizeof(buf), "logL=%.12f R=%.12f", logl, ref_logl);
    check(std::fabs(logl - ref_logl) < 1e-8, "logL vs R fixture value", buf);

    // ---- TEST C：采样频率 vs 参考采样器实测 ----
    auto s = h.sample(200000, 123);
    double cnt[4] = {0, 0, 0, 0};
    for (std::size_t t = 1; t < s.ctx.size(); ++t) {
        int n = (s.ctx[t] == 0) ? s.sub[t] : 2 + s.sub[t];
        cnt[n] += 1.0;
    }
    const double Tm1 = static_cast<double>(s.ctx.size() - 1);
    const double theory[4] = {0.225, 0.225, 0.44, 0.11};
    bool ok_c = true, ok_t = true;
    for (int n = 0; n < 4; ++n) {
        double f = cnt[n] / Tm1;
        if (std::fabs(f - ref_freq[n]) > 0.005) ok_c = false;
        if (std::fabs(f - theory[n])  > 0.005) ok_t = false;
    }
    std::snprintf(buf, sizeof(buf),
                  "sampled=[%.4f %.4f %.4f %.4f] ref=[%.4f %.4f %.4f %.4f]",
                  cnt[0] / Tm1, cnt[1] / Tm1, cnt[2] / Tm1, cnt[3] / Tm1,
                  ref_freq[0], ref_freq[1], ref_freq[2], ref_freq[3]);
    check(ok_c, "freq vs gsoc17 sampler", buf);
    check(ok_t, "freq vs stationary theory", buf);

    // ---- TEST D：上下文一步转移（t>=1，与当前状态无关的 0.45/0.55）----
    double keep0 = 0.0, tot0 = 0.0;
    for (std::size_t t = 1; t + 1 < s.ctx.size(); ++t) {
        if (s.ctx[t] == 0) { keep0 += (s.ctx[t + 1] == 0) ? 1.0 : 0.0; tot0 += 1.0; }
    }
    double p00 = keep0 / tot0;                 // 期望 0.45
    std::snprintf(buf, sizeof(buf), "P(0->0)=%.4f  expect 0.45", p00);
    check(std::fabs(p00 - 0.45) < 0.01, "context transition", buf);

    std::printf("\n==================================================\n");
    std::printf("  Results: %d failed\n", g_fails);
    std::printf("==================================================\n");
    return g_fails == 0 ? 0 : 1;
}
