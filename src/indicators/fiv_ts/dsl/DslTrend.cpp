#include "DslTrend.h"

#include <algorithm>
#include <vector>

namespace fivts_dsl {

namespace {

// ============================================================
// 线性回归滑窗（教科书解析解 · O(1)/样本 · 零缓存区）
// ============================================================
//
// ★ 教科书解（x 取窗口内 1..n 的序号）：
//
//     k = 12/(n(n²−1)) · ( Σ i·x_i − (n+1)/2 · Σ x_i )
//     b = 1/n · ( Σ x_i − k·n(n+1)/2 )
//
//   其中 Σ i·x_i 是「序号加权求和」，Σ x_i 是「窗口求和」。
//   写成中心化形式更好用：
//        k = Q / Σxc²,   xc_k = k − (n−1)/2,   Σxc² = n(n²−1)/12
//        Q = Σ xc·x  ≡  Σ i·x_i − (n+1)/2 · Σ x_i
//   （i 从 1..n 换算成 k 从 0..n−1 即得上面的 xc。）
//
// ★ 关键：两个「和」都能用 O(1) 增量维护，**每次只滑动一根**，
//   绝不重扫窗口 —— 这就是避免重复计算的关键。
//
//   设窗口内 A = 首样本值，d_j = x_j − A（j=0..n−1，k=0..n−1），
//   U = Σ d_j，R = Σ xc_k·d_k。
//
//   窗口右移一位：旧 x_0 出、新 x_{n−1} 入，新基准 A' = x_1。
//       U' = U + (x_new − A) − n·(A' − A)
//       R' = R − U + (n−1)/2·(x_new − A)
//   （R 的推导里 δ=A'−A 项**完全抵消**，因为 Σxc ≡ 0 —— 平移不变性。）
//
//   所以每根只需：读 2 个样本 + 约 6 次算术，**与窗口大小无关**。
//
// ★ 零缓存区：被移出的样本用**绝对下标**直接从源数组读
//   （src[i−window] / src[i−window+1]），不需要环形缓冲 / 窗口副本。
//
// ★ 数值稳定性：基准 A 取「窗口首样本」，d 的量级始终是**窗口内波动幅度**。
//   若改用固定基准（序列首值），价格整体高位时
//   Σ i·x_i 与 (n+1)/2·Σ x_i 会相互抵消丢精度（实测相对误差劣化 3 个数量级）。
//
// ★ NaN：窗口内出现 NaN → 该点输出 NaN。
//   用「最近 NaN 下标」判定（窗口干净 ⟺ last_nan ≤ i−window），
//   **每根只判 1 次**，不用维护计数、不用每根重扫。
//   累加器被 NaN 污染后，等窗口重新干净时从源数组重建一次（O(window)，罕见）。
class RegSlider {
public:
    void Init(int window, const float* src) {
        window_    = window;
        const float wf = (float)window;
        half_      = (wf - 1.f) * 0.5f;                    // (n−1)/2
        inv_denom_ = 12.f / (wf * (wf * wf - 1.f));         // 1/Σxc²
        anchor_    = src[0];
        sum_d_     = 0.f;
        sum_xd_    = 0.f;
        last_nan_  = -1;
        dirty_     = false;
        for (int k = 0; k < window; ++k) {
            const float v = src[k];
            if (!IsValid(v)) { last_nan_ = k; dirty_ = true; continue; }
            const float d = v - anchor_;
            sum_d_  += d;
            sum_xd_ += ((float)k - half_) * d;
        }
    }

    // 窗口右移一根（i = 新窗口末端下标）
    void Slide(const float* src, int i) {
        const float v_in = src[i];
        if (!IsValid(v_in)) { last_nan_ = i; dirty_ = true; }
        const float d_in = v_in - anchor_;

        // R' = R − U + (n−1)/2·(x_new − A)     ※ 必须用**更新前**的 U
        sum_xd_ += -sum_d_ + half_ * d_in;

        // U' = U + (x_new − A) − n·(A' − A)     ※ A' = 新窗口首样本
        const float new_anchor = src[i - window_ + 1];
        const float delta = new_anchor - anchor_;
        sum_d_ += d_in - (float)window_ * delta;
        anchor_  = new_anchor;
    }

    // 窗口 [i−window+1, i] 是否无 NaN
    bool Clean(int i) const { return last_nan_ <= i - window_; }

    // 窗口干净但累加器曾被污染 → 从源数组重建一次
    void RebuildIfDirty(const float* src, int i) {
        if (!dirty_) return;
        const int start = i - window_ + 1;
        anchor_ = src[start];
        sum_d_  = 0.f;
        sum_xd_ = 0.f;
        for (int k = 0; k < window_; ++k) {
            const float d = src[start + k] - anchor_;
            sum_d_  += d;
            sum_xd_ += ((float)k - half_) * d;
        }
        dirty_ = false;
    }

    float Slope() const { return sum_xd_ * inv_denom_; }
    float Mean()  const { return anchor_ + sum_d_ / (float)window_; }

private:
    int    window_ = 0;
    float  half_ = 0.f;
    float  inv_denom_ = 0.f;
    float  anchor_ = 0.f;
    float  sum_d_ = 0.f;
    float  sum_xd_ = 0.f;
    int    last_nan_ = -1;
    bool   dirty_ = false;
};

}  // namespace

// ============================================================
// SLOPE(X,N) —— 线性回归斜率
// ============================================================
//
// 官方语义（TCalc64.dll 帮助）："SLOPE(X,N) 返回线性回归斜率,N支持变量"
//
// 预热：前 N−1 根 NaN（窗口未满）
// NaN ：窗口内含 NaN → 该点 NaN
// 数值：O(1)/根，零缓存区，零堆分配
void OpsSlope(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    if (argc < 2 || n <= 0) { FillNan(out, n); return; }
    const int window = IntArg(ctx, args, 1, 2);
    if (window < 2 || window > n) { FillNan(out, n); return; }

    SeqView view;
    view.Bind(args[0]);

    // 常量序列：斜率恒为 0
    if (view.is_const) {
        for (int i = 0; i < n; ++i)
            out[i] = (i >= window - 1) ? 0.f : Nan();
        return;
    }
    // 无连续内存（理论上不会发生：Arg 只有 const / Series* / view 三态）
    if (!view.HasArray() || !view.Covers(n)) { FillNan(out, n); return; }

    const float* src = view.data;
    RegSlider slider;
    slider.Init(window, src);

    // 预热段：窗口未满 → NaN
    for (int i = 0; i < window - 1; ++i) out[i] = Nan();

    // 第一个满窗口
    if (slider.Clean(window - 1)) out[window - 1] = slider.Slope();
    else                          out[window - 1] = Nan();

    for (int i = window; i < n; ++i) {
        slider.Slide(src, i);
        if (!slider.Clean(i)) { out[i] = Nan(); continue; }
        slider.RebuildIfDirty(src, i);
        out[i] = slider.Slope();
    }
}

// ============================================================
// FORCAST(X,N) —— 线性回归预测值（下一根）
// ============================================================
//
// 官方语义："FORCAST(X,N) 返回线性回归预测值,N支持变量"
//
// 预测：ŷ(N) = a + b·N，其中 b 为斜率、a = ȳ − b·x̄、x̄ = (N−1)/2
//     化简后 ŷ(N) = ȳ + b·(N+1)/2
void OpsForcast(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    if (argc < 2 || n <= 0) { FillNan(out, n); return; }
    const int window = IntArg(ctx, args, 1, 2);
    if (window < 2 || window > n) { FillNan(out, n); return; }

    SeqView view;
    view.Bind(args[0]);

    if (view.is_const) {
        for (int i = 0; i < n; ++i)
            out[i] = (i >= window - 1) ? view.constant : Nan();
        return;
    }
    if (!view.HasArray() || !view.Covers(n)) { FillNan(out, n); return; }

    const float* src = view.data;
    const float pred_coef = ((float)window + 1.f) * 0.5f;
    RegSlider slider;
    slider.Init(window, src);

    for (int i = 0; i < window - 1; ++i) out[i] = Nan();

    if (slider.Clean(window - 1))
        out[window - 1] = slider.Mean() + slider.Slope() * pred_coef;
    else
        out[window - 1] = Nan();

    for (int i = window; i < n; ++i) {
        slider.Slide(src, i);
        if (!slider.Clean(i)) { out[i] = Nan(); continue; }
        slider.RebuildIfDirty(src, i);
        out[i] = slider.Mean() + slider.Slope() * pred_coef;
    }
}

// ============================================================
// SUMBARS(X,A) —— 向前累加到指定值所需的周期数
// ============================================================
//
// 官方语义（TCalc64.dll 帮助）：
//   "SUMBARS(X,A):将X向前累加直到大于等于A,返回这个区间的周期数,
//    若所有的数据都累加后还不能达到A,则返回此时前面的总周期数.
//    例如:SUMBARS(VOL,CAPITAL)求完全换手到现在的周期数"
//
// 语义拆解（对第 i 根）：
//   从第 i 根起**向前（往过去）**累加 X，直到累计值 >= A，
//   返回这个区间的周期数（累了几根）。
//   若一路累到序列头仍 < A，则返回"此时前面的总周期数" = i+1。
//
// 实现：
//   X 全非负时用**双指针**，O(n) 总时间、O(1) 额外内存：
//     维护窗口 [left, i] 的和 sum；sum >= A 时不断收缩左端
//     （sum − X[left] >= A 就收缩），left 单调右移 → O(n) 总推进。
//   **不做整列预扫描**：非负性在扫描过程中就地判定
//     （每个样本本来就要读，多一次比较而已）。
//     一旦发现负值/NaN，说明"和随窗口长度单调"的前提不成立，
//     该点起改用**逐根向前累加**（语义优先，慢但正确）。
//   NaN：累加路径含 NaN → 该点 NaN。
void OpsSumBars(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const float target = FloatArg(ctx, args, 1, 0.f);
    if (!IsValid(target)) return;

    SeqView view;
    view.Bind(args[0]);
    if (!view.HasArray() || !view.Covers(n)) return;
    const float* src = view.data;

    // ---- 快路径：双指针（前提：X 全非负且无 NaN）----
    // "和随窗口长度单调"这个前提一旦被破坏（出现负值或 NaN），
    // 双指针就不成立 —— 那时改用逐根向前累加。
    int   left = 0;
    float sum = 0.f;
    int   fallback_from = n;          // 从这一根起改用通用路径
    for (int i = 0; i < n; ++i) {
        const float v = src[i];
        if (!IsValid(v) || v < 0.f) { fallback_from = i; break; }
        sum += v;
        // 收缩左端：剩下的窗口仍 >= target 就继续收缩
        while (left < i && (sum - src[left]) >= target) {
            sum -= src[left];
            ++left;
        }
        if (sum >= target) out[i] = (float)(i - left + 1);
        else                out[i] = (float)(i + 1);   // 累完仍不够 → 总周期数
    }
    if (fallback_from >= n) return;                    // 全程非负 → 双指针结果即最终结果

    // ---- 通用路径：从破坏单调性那一点起，逐根往回累加 ----
    for (int i = fallback_from; i < n; ++i) {
        float acc = 0.f;
        int   cnt = 0;
        bool  broken = false;
        bool  reached = false;
        for (int j = i; j >= 0; --j) {
            const float v = src[j];
            if (!IsValid(v)) { broken = true; break; }
            acc += v;
            ++cnt;
            if (acc >= target) { reached = true; break; }
        }
        if (broken) continue;                          // 累加路径含 NaN → NaN
        out[i] = reached ? (float)cnt : (float)(i + 1);
    }
}

// ============================================================
// ZIG(X,N) —— 之字转向
// ============================================================
//
// 官方语义（TCalc64.dll 帮助）："属于未来函数,之字转向"
//   幅度参数 N 以**百分比**计（语料中配合 N/100 使用）。
//
// 算法（之字转向的标准做法）：
//   1) 定初始方向：相对起点，出现 >= N% 的移动即确立方向
//      （向上则起点视为谷，向下则起点视为峰）。
//   2) 趋势中追踪极值（上行取最高、下行取最低）；
//      当价格自极值反向回落/回升达到 N% 时，**确认**该极值为转折点，
//      方向翻转，从当前位置重新追踪新方向的极值。
//   3) 把「起点 + 各确认转折点 + 当前未确认的运行极值」作为节点，
//      相邻节点之间**线性插值**。
//
//   ★ 关键：节点序列的**末段必须连到当前运行极值**（而非保持常数），
//     否则单调序列会退化成一条水平线。单调上涨时：
//     起点 → 末点直线，恰好等于原序列。
//
// 注：ZIG 本质是未来函数（转折点要事后才能确认），
//     这里按"整列一次性算出转折点再插值"的方式实现。
void OpsZig(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int percent = IntArg(ctx, args, 1, 5);
    if (percent <= 0 || n < 2) return;
    const float thr = (float)percent * 0.01f;

    SeqView view;
    view.Bind(args[0]);
    if (!view.HasArray() || !view.Covers(n)) return;
    const float* src = view.data;
    if (!IsValid(src[0])) return;

    // ---- 1) 收集节点：起点 + 确认的转折点 ----
    std::vector<int>   node_idx;
    std::vector<float> node_val;
    node_idx.push_back(0);
    node_val.push_back(src[0]);

    bool  have_dir = false;
    bool  going_up = false;
    float ext_val = src[0];    // 当前趋势的运行极值
    int   ext_idx = 0;
    const float first = src[0];

    for (int i = 1; i < n; ++i) {
        const float v = src[i];
        if (!IsValid(v)) { have_dir = false; continue; }   // NaN 打断趋势

        if (!have_dir) {
            // 初始方向：相对起点的首次 N% 移动
            if (first > 0.f) {
                if (v >= first * (1.f + thr))      { going_up = true;  have_dir = true; }
                else if (v <= first * (1.f - thr)) { going_up = false; have_dir = true; }
                else continue;                       // 方向未确立
            } else {
                going_up = (v >= first);
                have_dir = true;
            }
            ext_val = v;
            ext_idx = i;
            continue;
        }

        if (going_up) {
            if (v > ext_val) { ext_val = v; ext_idx = i; continue; }
            // 自最高点回落 >= N% → 确认波峰
            if (ext_val > 0.f && (ext_val - v) >= thr * ext_val) {
                node_idx.push_back(ext_idx);
                node_val.push_back(ext_val);
                going_up = false;
                ext_val  = v;
                ext_idx  = i;
            }
        } else {
            if (v < ext_val) { ext_val = v; ext_idx = i; continue; }
            // 自最低点回升 >= N% → 确认波谷
            if (ext_val > 0.f && (v - ext_val) >= thr * ext_val) {
                node_idx.push_back(ext_idx);
                node_val.push_back(ext_val);
                going_up = true;
                ext_val  = v;
                ext_idx  = i;
            }
        }
    }

    // ---- 2) 追加"当前未确认的运行极值"作为末节点 ----
    // 单调序列没有确认转折点，此时运行极值就是终点 → 起点到终点直线 = 原序列
    if (ext_idx > node_idx.back()) {
        node_idx.push_back(ext_idx);
        node_val.push_back(ext_val);
    }

    // ---- 3) 相邻节点之间线性插值 ----
    for (size_t k = 0; k + 1 < node_idx.size(); ++k) {
        const int i0 = node_idx[k], i1 = node_idx[k + 1];
        const float v0 = node_val[k], v1 = node_val[k + 1];
        const float step = (i1 > i0) ? (v1 - v0) / (float)(i1 - i0) : 0.f;
        for (int i = i0; i <= i1; ++i) out[i] = v0 + step * (float)(i - i0);
    }
    // 末节点之后（NaN 打断或尾部无数据）保持末节点的值
    for (int i = node_idx.back() + 1; i < n; ++i) out[i] = node_val.back();
}

}  // namespace fivts_dsl
