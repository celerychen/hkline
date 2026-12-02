// CostDistribution.cpp —— 筹码分布（CYQ）核心计算实现。
//
// 算法来源：10_筹码峰反汇编与算法还原.md（对本机 TdxW.exe / TCalc64.dll 的反汇编结论）。
// 要点：**界面面板与公式函数是两套实现**，本文件复刻「界面面板」那一套
// （因为要和通达信屏幕上显示的 平均成本 / 90%·70% 成本区间 / 集中度 对齐）：
//
//   §7.3.1 桶网格：lo 恒为 0，只看最高价，桶数恒定 ≈1000，桶宽 = div/res
//          （宇树科技首日最高 1100 → hi0=110000, div=111, 桶宽 1.11 元；
//            通达信显示的 856.92 / 709.29 / 1034.52 … 全是 1.11 的整数倍，这就是证据）
//   §7.4   换手率：h = vol / (流通股本万股 × 10000)；无股本兜底 0.01
//   §7.5   投放：等腰三角形，底边 = 当日 [low, high]，顶点在中点，**不做归一化**
//          （区间桶数为奇数时原版就系统性少 1/(J+1)，必须原样保留才能对上数字）
//   §7.7   指标：平均成本 = COST(50) 中位成本；集中度 = (区间跨档数)/(总档数)
//   §5.3   COST：min + (max-min)*k/n（分母是 n，不是 n-1）
#include "CostDistribution.h"
#include <cmath>
#include <algorithm>

namespace cost_distribution {

bool CostDistribution::Build(const Frame& frame, const std::vector<float>& float_shares_wan,
                             CostResult& out, int as_of, float vis_lo, float vis_hi,
                             int panel_px, const CostParams& params) {
    const int nBarAll = (int)frame.close.size();
    if (nBarAll == 0) return false;
    if ((int)float_shares_wan.size() < nBarAll) return false;
    if (as_of < 0 || as_of >= nBarAll) as_of = nBarAll - 1;
    const int nBar = as_of + 1;                  // 只用 [0, as_of]

    // ---- 最高价 / 最低价（只用 [0,as_of]）----
    float loP = 1e30f, hiP = -1e30f;
    for (int i = 0; i < nBar; ++i) {
        loP = std::min(loP, frame.low[(size_t)i]);
        hiP = std::max(hiP, frame.high[(size_t)i]);
    }
    if (!(loP > 0.f) || loP > 10000.f || hiP > 10000.f) return false;   // 防异常数据

    // ---- 桶网格：复刻界面层 §7.3.1 ----
    //   hi0 = (int)(High*100 + 0.503)      ← 0.01 元为单位的最高价
    //   若 hi0+1 < 面板像素高 → 换 0.001 元精度（低价股），hi0 *= 10
    //   div = ceil((hi0 - lo + 1) / 1000)  ← 桶数压到 ≈1000
    //   桶宽 = div / pscale，桶轴 lo 恒为 0
    pscale_ = 100;
    hi0_ = (int)((float)hiP * 100.0f + 0.503f);
    if (hi0_ + 1 < panel_px) { pscale_ = 1000; hi0_ *= 10; }
    div_ = 1;
    if (hi0_ + 1 > 1000) div_ = (int)std::ceil((double)(hi0_ + 1) / 1000.0);
    if (div_ < 1) div_ = 1;
    n_ = hi0_ / div_ + 1;
    if (n_ < 2) { n_ = 2; hi0_ = div_; }
    bucket_w_ = (double)div_ / (double)pscale_;
    maxP_ = hiP;

    auto price_of = [&](int k) -> float { return PriceOfBin(k); };
    auto bucket   = [&](float price) { return BucketOf(price); };

    // 单日换手率（§7.4）：h = vol * 衰减系数 / 流通股本；无股本 → 0.01 兜底；夹到 (0,1]
    auto turnover_of = [&](int i) -> double {
        const double cap = (double)float_shares_wan[(size_t)i] * 10000.0;
        if (cap <= 0.001) return 0.01;                   // 反汇编的 0.001 判据 + 0.01 兜底
        double h = frame.volume[(size_t)i] * (double)params.decay_coef / cap;
        if (h <= 0.0) h = 0.01;                          // 停牌/无成交
        if (h > 1.0) h = 1.0;                            // §7.4: (h > 1.0) ? 1.0 : h
        return h;
    };

    // ---- 回溯窗口：衰减权重 < 1e-8 的旧单丢弃（等价全历史，代价与窗口成正比）----
    int start = 0;
    {
        double w = 1.0;
        int i = as_of;
        for (; i >= 0; --i) {
            if (w < 1e-8) { start = i + 1; break; }
            start = i;
            w *= (1.0 - turnover_of(i));
        }
        if (i < 0) start = 0;
    }
    {
        // §4.3 同量级的操作上限，防超长历史爆带宽
        const long long ops = (long long)(as_of - start + 1) * (long long)n_;
        const long long kMaxOps = 60000000LL;
        if (ops > kMaxOps) {
            const int maxBars = (int)(kMaxOps / std::max(1, n_));
            start = std::max(0, as_of - maxBars + 1);
        }
    }

    // ---- 累加：dist[k] = raw[k] * scale（衰减全天同比例，用一个标量即可）----
    std::vector<double> raw((size_t)n_, 0.0);
    double scale = 1.0;
    bool any_cap = false;
    int  used_bars = 0;

    for (int i = start; i <= as_of; ++i) {
        const double cap = (double)float_shares_wan[(size_t)i] * 10000.0;
        any_cap = any_cap || (cap > 0.001);
        ++used_bars;

        const double h = turnover_of(i);
        scale *= (1.0 - h);

        const double vol = frame.volume[(size_t)i];
        if (vol <= 0.0) continue;

        const int bLow  = bucket(frame.low[(size_t)i]);
        const int bHigh = bucket(frame.high[(size_t)i]);
        // §7.5：界面层用**整数截断除法** mid = (bHigh + bLow) / 2
        // （不是公式层 §4.4 的 (int)(x*0.5+0.503) 四舍五入）。奇数区间时顶点低 1 桶，
        //  低价端质量更多 —— 抄错这一处会让中位成本偏高 2~3 个桶。
        const int bMid  = (bHigh + bLow) / 2;

        if (params.dist_type == 0) {
            // ---- 平均(矩形)分布（§7.5 distType==0）----
            // p = vol / (bHigh - bLow + 1)，区间内每桶等量
            const int cnt = bHigh - bLow + 1;
            const double each = (vol / scale) / (double)cnt;
            for (int k = bLow; k <= bHigh; ++k) raw[(size_t)k] += each;
            continue;
        }

        if (bMid == bLow || bMid == bHigh) {           // 一字板：全砸中点桶
            raw[(size_t)bMid] += vol / scale;
            continue;
        }

        // §7.5（界面层）：p = vol / (mid - bLow)
        //   低段权重 = (k - bLow) * p / (mid - bLow)      = vol/Jl²
        //   高段权重 = (bHigh - k) * p / (bHigh - mid)     = vol/(Jl·Jh)   ← 两段斜率不同
        // Jl != Jh 时与公式层（两段都用 vol/Jl²）不同，必须按界面层抄，否则对不上面板数字。
        const double p  = (vol / scale) / (double)(bMid - bLow);
        const double wl = p / (double)(bMid - bLow);                 // vol / Jl²
        const double wh = p / (double)(bHigh - bMid);                 // vol / (Jl·Jh)
        for (int k = bLow; k < bMid; ++k)
            raw[(size_t)k] += (double)(k - bLow) * wl;        // 上升段（不含中点）
        for (int k = bMid; k <= bHigh; ++k)
            raw[(size_t)k] += (double)(bHigh - k) * wh;       // 下降段（含中点）
    }

    if (!any_cap || used_bars == 0) return false;

    dist_.assign((size_t)n_, 0.0);
    for (int k = 0; k < n_; ++k) dist_[(size_t)k] = raw[(size_t)k] * scale;

    const double total = Total();
    if (total <= 1e-9) return false;
    out.total_chips = total;

    // ---- 指标（§7.7）：一趟遍历拿到全部分位 ----
    //   平均成本：|cum - 0.5*total| 最小的那一档（= COST(50) 中位成本，不是加权均值）
    //   90%：cum/total 首次 >= 5% / 95%；70%：>= 15% / 85%
    const double t50 = total * 0.5;
    int b5 = 0, b95 = n_ - 1, b15 = 0, b85 = n_ - 1, b50 = 0;
    {
        double cum = 0.0, best = 1e300;
        bool got5 = false, got15 = false, got95 = false, got85 = false;
        for (int k = 0; k < n_; ++k) {
            cum += dist_[(size_t)k];
            const double frac = cum / total;
            if (!got5  && frac >= 0.05) { b5  = k; got5  = true; }
            if (!got15 && frac >= 0.15) { b15 = k; got15 = true; }
            const double d = std::fabs(cum - t50);
            if (d < best) { best = d; b50 = k; }
            if (!got95 && frac >= 0.95) { b95 = k; got95 = true; }
            if (!got85 && frac >= 0.85) { b85 = k; got85 = true; }
        }
    }
    out.cost5     = price_of(b5);
    out.cost95    = price_of(b95);
    out.cost15    = price_of(b15);
    out.cost85    = price_of(b85);
    out.avg_cost  = price_of(b50);

    // 集中度 = (区间跨档数)/(总档数)　←→　数学上等于 (上限-下限)/maxPrice
    out.concentration90 = (float)((double)(b95 - b5) / (double)n_);
    out.concentration70 = (float)((double)(b85 - b15) / (double)n_);

    out.as_of       = as_of;
    out.as_of_close = frame.close[(size_t)as_of];
    out.winner_now  = (float)Winner(out.as_of_close);

    // ---- 显示采样：真实筹码支撑 ∩ 可见价格轴，最多 150 行 ----
    const double thr = total * 0.001;
    int k_lo = 0, k_hi = n_ - 1;
    {
        double acc = 0.0;
        for (int k = 0; k < n_; ++k)       { acc += dist_[(size_t)k]; if (acc >= thr) { k_lo = k; break; } }
        acc = 0.0;
        for (int k = n_ - 1; k >= 0; --k)  { acc += dist_[(size_t)k]; if (acc >= thr) { k_hi = k; break; } }
        if (k_hi <= k_lo) { k_lo = 0; k_hi = n_ - 1; }
    }
    if (vis_hi > vis_lo && vis_lo > 0.f) {
        const int v_lo = bucket(vis_lo);
        const int v_hi = bucket(vis_hi);
        const int ilo = std::max(k_lo, v_lo);
        const int ihi = std::min(k_hi, v_hi);
        if (ihi > ilo) { k_lo = ilo; k_hi = ihi; }
    }

    const int span = k_hi - k_lo + 1;
    // §7.8：显示行数 = (面板底 - 面板顶) / mergeStep + 2，mergeStep=1 时就是**面板像素行数**，
    // 每个价格档一条 1 像素横线。原来固定 150 行，在 368px 高的窗格里每行 2.45px，
    // 轮廓比通达信粗一倍 → 残余锯齿。这里按面板像素行数出（并夹到 [64, 1200]）。
    int want_rows = panel_px + 2;
    if (want_rows < 64)  want_rows = 64;
    if (want_rows > 1200) want_rows = 1200;
    const int rows_out = std::min(want_rows, span);
    out.row_dist.assign((size_t)rows_out, 0.0);
    out.row_price.assign((size_t)rows_out, 0.f);
    // ★ 面积重采样（按桶在行上的分数位置分摊），而不是"按整数边界整桶求和"。
    //   后者在 span 略大于 rows_out 时会让相邻行分别合并 1 个和 2 个桶，
    //   长度差 100%（span 介于 151~300 时最严重）→ 画面出现密集毛刺。
    //   （宇树科技 10-26 起支撑变宽到 248 桶 > 150 行，毛刺就是这么来的。）
    for (int k = k_lo; k <= k_hi; ++k) {
        const double v = dist_[(size_t)k];
        if (v <= 0.0) continue;
        const double pos = (double)(k - k_lo) * (double)rows_out / (double)span;
        const int r0 = (int)std::floor(pos);
        const double frac = pos - (double)r0;
        if (r0 >= 0 && r0 < rows_out)             out.row_dist[(size_t)r0]     += v * (1.0 - frac);
        if (r0 + 1 >= 0 && r0 + 1 < rows_out)     out.row_dist[(size_t)(r0 + 1)] += v * frac;
    }
    for (int r = 0; r < rows_out; ++r) {
        const int ka = k_lo + (int)((long long)r * span / rows_out);
        int kb = k_lo + (int)((long long)(r + 1) * span / rows_out);
        if (kb <= ka) kb = ka + 1;
        out.row_price[(size_t)r] = price_of((ka + kb - 1) / 2);
    }
    out.rows = rows_out;
    out.minP = price_of(k_lo);
    out.maxP = price_of(k_hi);

    out.peak = 0.0;
    for (int k = 0; k < rows_out; ++k) out.peak = std::max(out.peak, out.row_dist[(size_t)k]);

    out.ok = true;
    return true;
}

double CostDistribution::Total() const {
    double t = 0.0;
    for (int k = 0; k < n_; ++k) t += dist_[(size_t)k];
    return t;
}

double CostDistribution::Winner(float price) const {
    const int pb = BucketOf(price);
    const double total = Total();
    if (total <= 1e-5) return 0.0;
    double acc = 0.0;
    for (int k = 0; k <= pb; ++k) acc += dist_[(size_t)k];
    return acc / total;
}

float CostDistribution::Cost(double percent) const {
    const double target = percent / 100.0;
    if (target < 1e-5 || target > 1.00001) return 0.f;
    const double total = Total();
    if (total <= 1e-5) return 0.f;
    double acc = 0.0;
    for (int k = 0; k < n_; ++k) {
        acc += dist_[(size_t)k];
        if (total * target - 1e-5 < acc) return PriceOfBin(k);    // §5.3：分母 n，不是 n-1
    }
    return PriceOfBin(n_ - 1);
}

// ============================================================
// 移动筹码分布：6 条历史序列（反汇编 §7.6）
//   mode 1「N 周期前成本」：C_n 减去最近 N 根的贡献 → C_{n-N}（减法回退，夹 0）
//   mode 2「N 周期内成本」：只把最近 N 根按衰减权重累加 → 最近 N 根新堆的筹码
// 两组用到的都是同一个三角形/矩形投放原语，只是符号相反。
// 减的是「已乘过全部后续衰减」的量（decay = Π_{j>i}(1-h_j)），
// 所以 mode 1 与"从零正推到第 n-N 根"严格等价。
// ============================================================
bool CostDistribution::BuildSeries(const Frame& frame, const std::vector<float>& float_shares_wan,
                                   int as_of, int period, int mode,
                                   const CostParams& params, CostSeries& out) {
    out = CostSeries{};
    if (n_ <= 0 || dist_.empty()) return false;            // 必须先成功 Build
    const int nBarAll = (int)frame.close.size();
    if (nBarAll == 0 || period <= 0) return false;
    if ((int)float_shares_wan.size() < nBarAll) return false;
    if (as_of < 0 || as_of >= nBarAll) as_of = nBarAll - 1;
    if (mode != 1 && mode != 2) return false;

    const double main_total = Total();
    if (main_total <= 1e-9) return false;

    out.period = period;
    out.mode   = mode;
    out.dist.assign((size_t)n_, 0.0);
    if (mode == 1) out.dist = dist_;                       // 从当前分布往前倒扣

    // 当日投放形状（三角形 / 矩形），输出到 delta
    std::vector<double> delta((size_t)n_, 0.0);
    auto build_delta = [&](double mass, int bLow, int bHigh) {
        std::fill(delta.begin(), delta.end(), 0.0);
        if (mass <= 0.0 || bHigh < bLow) return;
        if (params.dist_type == 0) {                       // 平均(矩形)分布
            const double each = mass / (double)(bHigh - bLow + 1);
            for (int k = bLow; k <= bHigh; ++k) delta[(size_t)k] = each;
            return;
        }
        const int bMid = (bHigh + bLow) / 2;                   // §7.5 整数截断
        if (bMid == bLow || bMid == bHigh) { delta[(size_t)bMid] = mass; return; }
        const double p  = mass / (double)(bMid - bLow);
        const double wl = p / (double)(bMid - bLow);
        const double wh = p / (double)(bHigh - bMid);
        for (int k = bLow; k < bMid; ++k)   delta[(size_t)k] = (double)(k - bLow) * wl;
        for (int k = bMid; k <= bHigh; ++k) delta[(size_t)k] = (double)(bHigh - k) * wh;
    };

    // 从 cursor 往回走 N 根；decay = Π_{j>i}(1-h_j)
    double decay = 1.0;
    const int steps = std::min(as_of, period - 1);
    for (int s = 0; s <= steps; ++s) {
        const int i = as_of - s;
        const double cap = (double)float_shares_wan[(size_t)i] * 10000.0;
        double h = (cap > 0.001)
                       ? frame.volume[(size_t)i] * (double)params.decay_coef / cap : 0.01;
        if (h <= 0.0) h = 0.01;
        if (h > 1.0) h = 1.0;

        const double mass = frame.volume[(size_t)i] * decay;
        const int bLow  = BucketOf(frame.low[(size_t)i]);
        const int bHigh = BucketOf(frame.high[(size_t)i]);
        build_delta(mass, bLow, bHigh);

        const double sgn = (mode == 1) ? -1.0 : 1.0;
        for (int k = bLow; k <= bHigh; ++k) {
            const double v = delta[(size_t)k];
            if (v != 0.0) out.dist[(size_t)k] += sgn * v;
        }
        decay *= (1.0 - h);
    }

    if (mode == 1) {                                       // 减法路径：必须显式夹 0，
        for (int k = 0; k < n_; ++k)                       // 否则浮点残渣会让绘制多边形自交
            if (out.dist[(size_t)k] < 0.0) out.dist[(size_t)k] = 0.0;
    }

    double s = 0.0;
    for (int k = 0; k < n_; ++k) s += out.dist[(size_t)k];
    out.ratio = (main_total > 1e-9) ? s / main_total : 0.0;
    out.ok = true;
    return true;
}

} // namespace cost_distribution
