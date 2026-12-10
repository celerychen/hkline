#include "DslOps.h"

#include <algorithm>

// 复用 fiv_ts 的批量算子（common.hpp / fiv_ts_max.h / fiv_ts_min.h）。
// 目的：DSL 与指标面板**逐位一致**（同一份内核），且避免重复实现。
// 注意：这些算子在全局命名空间。
#include "../common.hpp"
#include "../fiv_ts_extreme_detail.hpp"
#include "../fiv_ts_max.h"
#include "../fiv_ts_min.h"

namespace fivts_dsl {

// ============================================================
// WindowSum
// ============================================================
void WindowSum::Reset(int window) {
    window_ = window > 0 ? window : 1;
    count_ = 0;
    seen_ = 0;
    invalid_ = 0;
    sum_ = 0.f;
    // resize 而非 assign：保留已申请的 capacity → 反复调用不再分配
    buf_.resize((size_t)window_);
    ok_.resize((size_t)window_);
    head_ = 0;
}

// 用外部缓冲（调用方复用 → 跨调用零分配）
void WindowSum::Reset(int window, std::vector<float>* buf, std::vector<char>* ok) {
    window_ = window > 0 ? window : 1;
    count_ = 0;
    seen_ = 0;
    invalid_ = 0;
    sum_ = 0.f;
    if (buf) buf->resize((size_t)window_);
    if (ok)  ok->resize((size_t)window_);
    // 借用外部缓冲时，成员指针指过去（避免拷贝数据）
    buf_ptr_ = buf;
    ok_ptr_  = ok;
    head_ = 0;
}

void WindowSum::Push(float x) {
    std::vector<float>& buf = buf_ptr_ ? *buf_ptr_ : buf_;
    std::vector<char>&  ok  = ok_ptr_  ? *ok_ptr_  : ok_;
    if (seen_ >= window_) {                       // 缓冲已满，淘汰最老的
        if (ok[(size_t)head_]) { sum_ -= buf[(size_t)head_]; --count_; }
        else { --invalid_; }
    }
    buf[(size_t)head_] = x;
    ok[(size_t)head_]  = IsValid(x) ? 1 : 0;
    if (IsValid(x)) { sum_ += x; ++count_; }
    else { ++invalid_; }
    head_ = (head_ + 1) % window_;
    ++seen_;
}

// ============================================================
// WindowSumSq
// ============================================================
void WindowSumSq::Reset(int window) {
    window_ = window > 0 ? window : 1;
    count_ = 0;
    seen_ = 0;
    invalid_ = 0;
    sum_ = 0.f;
    sum_sq_ = 0.f;
    // resize 而非 assign：保留 capacity → 反复调用不再分配
    buf_.resize((size_t)window_);
    ok_.resize((size_t)window_);
    head_ = 0;
}

void WindowSumSq::Push(float x) {
    if (seen_ >= window_) {
        if (ok_[(size_t)head_]) {
            const float old = buf_[(size_t)head_];
            sum_ -= old;
            sum_sq_ -= old * old;
            --count_;
        } else {
            --invalid_;
        }
    }
    buf_[(size_t)head_] = x;
    ok_[(size_t)head_]  = IsValid(x) ? 1 : 0;
    if (IsValid(x)) { sum_ += x; sum_sq_ += x * x; ++count_; }
    else { ++invalid_; }
    head_ = (head_ + 1) % window_;
    ++seen_;
}

// ============================================================
// WindowExtreme（单调队列）
// ============================================================
void WindowExtreme::Reset(int window, bool want_max) {
    window_ = window > 0 ? window : 1;
    want_max_ = want_max;
    count_ = 0;
    head_ = 0;
    cap_ = window_ + 1;
    // resize 而非 assign：保留 capacity → 反复调用不再分配
    idx_.resize((size_t)cap_);
    val_.resize((size_t)cap_);
}

float WindowExtreme::Push(float x, int i) {
    if (!IsValid(x)) {
        // 遇 NaN：清空队列（与 formula::HHV/LLV 一致）→ 队空时输出 NaN
        count_ = 0;
        head_ = 0;
        return Nan();
    }
    // 淘汰队尾不优的元素（求最大：队尾值 <= x 则淘汰）
    while (count_ > 0) {
        const int tail = (head_ + count_ - 1) % cap_;
        const float tv = val_[(size_t)tail];
        const bool worse = want_max_ ? (tv <= x) : (tv >= x);
        if (!worse) break;
        --count_;
    }
    const int slot = (head_ + count_) % cap_;
    idx_[(size_t)slot] = i;
    val_[(size_t)slot] = x;
    ++count_;

    // 淘汰超出窗口的队首（绝对下标 <= i - window_）
    while (count_ > 0 && idx_[(size_t)head_] <= i - window_) {
        head_ = (head_ + 1) % cap_;
        --count_;
    }
    if (count_ == 0) return Nan();
    return val_[(size_t)head_];
}

// ============================================================
// 窗口算子实现
// ============================================================

// 窗口预热语义（与 formula 对齐，cross-check 已验证）：
//   MA   → 预热为扩展均值（fiv_ts::sma 口径，**刻意与 formula 不同**，见规范 §2.3）
//   SUM  → 部分窗口也输出（i 从 0 起就有值）
//   其余 → 前 N-1 根输出 NaN（窗口未满不给出结果）

// MA(X,N)：窗口均值，预热为扩展均值（与 fiv_ts::sma 一致）
// NaN 策略：**窗口内含任何 NaN → 该点输出 NaN**（与 formula::MA 一致）。
// 理由：fiv_ts 面板假定输入无 NaN（sma 不做检查，NaN 会污染整条序列），
// 而 DSL 可能拿到含 NaN 的中间结果，此时"跳过 NaN 继续算"会给出用户
// 无法预期的数值。窗口污染 → 输出 NaN，语义最可预测，也便于与 oracle 交叉验证。
//
// **快路径**：输入整列无 NaN 时直接调用 fiv_ts::sma ——
//   数值与指标面板**逐位一致**（同一份内核），且快约 7 倍（实测 2000 根：
//   dsl 7.72us → fiv_ts 1.11us）。含 NaN 时退回下方状态机（sma 会污染整条序列，
//   且累积器一旦变 NaN 就再也回不来）。
void OpsMa(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    if (const Series* src = FastSeries(args[0], n)) {
        if (ctx.out_series) { sma_into(*src, window, *ctx.out_series); return; }   // 就地写，零分配
        const std::vector<float> r = sma(*src, window);
        for (int i = 0; i < n && i < (int)r.size(); ++i) out[i] = r[(size_t)i];
        return;
    }

    WindowSum acc;
    acc.Reset(window);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        acc.Push(x);
        if (acc.HasInvalid()) continue;             // 窗口内含 NaN → NaN
        if (acc.Count() > 0) out[i] = acc.Mean();   // 扩展均值（预热段也有值）
    }
}

// EMA(X,N)：alpha = 2/(N+1)，第 0 根 = X[0]（与 fiv_ts::ema 一致）
//
// 快路径同 MA：无 NaN 时直接用 fiv_ts::ema（逐位一致）。
// 注意 fiv_ts::ema 与 sma 一样是**直接累加**（prev = alpha*x + (1-alpha)*prev），
// 遇 NaN 会污染后续，所以含 NaN 时必须走状态机。
void OpsEma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    if (const Series* src = FastSeries(args[0], n)) {
        if (ctx.out_series) { ema_into(*src, window, *ctx.out_series); return; }
        const std::vector<float> r = ema(*src, window);
        for (int i = 0; i < n && i < (int)r.size(); ++i) out[i] = r[(size_t)i];
        return;
    }

    const float alpha = 2.f / (float)(window + 1);
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? x * alpha + prev * (1.f - alpha) : x;
        out[i] = prev;
    }
}

// SMA(X,N,M)：递归平滑 Y = (M*X + (N-M)*Y') / N
// 等价写法：alpha = M/N，Y = alpha*X + (1-alpha)*Y'
void OpsSma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    const float weight = FloatArg(ctx, args, 2, 1.f);
    if (window <= 0 || weight <= 0.f) return;

    const float alpha = weight / (float)window;
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

// SUM(X,N)：窗口求和；N<=0 时从首根累计
// 预热：部分窗口也输出（i 从 0 起就有值，与 formula::SUM 一致）
// NaN 策略（与 formula::SUM 严格一致）：
//   · 当前点为 NaN        → 该点输出 NaN，但累加器 s **不清零**（继续用）
//   · 移出窗口的旧值是 NaN → **不减**（NaN 在 s 里当"占位但不计值"）
//   · N<=0 时遇 NaN       → s 归零重来（后续点也输出 NaN）
// 这一点与 MA/STD 的"窗口含 NaN → 整点 NaN"不同：SUM 的语义是
// "有效值之和"，NaN 只是不计入和、不影响其它点。
void OpsSum(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 0);
    if (window <= 0) {
        float acc = 0.f;
        bool broken = false;
        for (int i = 0; i < n; ++i) {
            const float x = ctx.At(args[0], i);
            if (!IsValid(x)) { broken = true; acc = 0.f; out[i] = Nan(); continue; }
            if (broken) { out[i] = Nan(); continue; }
            acc += x;
            out[i] = acc;
        }
        return;
    }

    // 窗口内有效值之和（NaN 不计入和，但也不清零）
    // 环形缓冲用 ctx 的复用缓冲（跨调用不再分配）；ctx 未提供时用局部缓冲
    std::vector<float> local_buf;
    std::vector<char>  local_ok;
    std::vector<float>* buf_p = ctx.window_buf;
    std::vector<char>*  ok_p  = ctx.window_ok;
    if (!buf_p || !ok_p) { buf_p = &local_buf; ok_p = &local_ok; }
    buf_p->resize((size_t)window);
    ok_p->resize((size_t)window);

    WindowSum acc;
    acc.Reset(window, buf_p, ok_p);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        acc.Push(x);
        if (!IsValid(x)) { out[i] = Nan(); continue; }   // 当前点 NaN → 输出 NaN
        out[i] = acc.Sum();                              // 部分窗口也输出
    }
}

// HHV(X,N)：窗口最高值
// 预热：前 N-1 根输出 NaN（窗口未满不给结果，与 formula::HHV 一致）
// NaN：遇 NaN 清空队列 → 队空时输出 NaN
//
// 快路径：无 NaN 时直接用 fiv_ts_max_strict（**逐位一致**，实测最大差 0）。
//   面板里 CHOP 用的正是 fiv_ts_max_strict，KDJ/Donchian 用扩展版 fiv_ts_max ——
//   通达信 HHV 是"前 N-1 根 NaN"，对应 _strict 变体。
//   复杂度 O(n)（van Herk/Gil-Werman 分块前后缀），比我的单调队列快约 5 倍。
// 含 NaN 时走状态机：_strict 版遇 NaN 会"跳过"继续算（实测 NaN 后仍有 5/9 根有效），
//   与通达信"遇 NaN 该点为 NaN"的语义不同。
void OpsHhv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    if (const Series* src = FastSeries(args[0], n)) {
        if (ctx.out_series) { fiv_ts_max_strict_into(*src, window, *ctx.out_series, *ctx.scratch); return; }
        const std::vector<float> r = fiv_ts_max_strict(*src, window);
        for (int i = 0; i < n && i < (int)r.size(); ++i) out[i] = r[(size_t)i];
        return;
    }

    WindowExtreme ext;
    ext.Reset(window, true);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float v = ext.Push(x, i);
        if (i >= window - 1) out[i] = v;             // 窗口未满 → NaN
    }
}

// LLV(X,N)：窗口最低值
// 快路径同 HHV：用 fiv_ts_min_strict（逐位一致）。
void OpsLlv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    if (const Series* src = FastSeries(args[0], n)) {
        if (ctx.out_series) { fiv_ts_min_strict_into(*src, window, *ctx.out_series, *ctx.scratch); return; }
        const std::vector<float> r = fiv_ts_min_strict(*src, window);
        for (int i = 0; i < n && i < (int)r.size(); ++i) out[i] = r[(size_t)i];
        return;
    }

    WindowExtreme ext;
    ext.Reset(window, false);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float v = ext.Push(x, i);
        if (i >= window - 1) out[i] = v;
    }
}

// STD(X,N)：窗口样本标准差（ddof=1，与 fiv_ts_boll 的 rolling_std(p,1) 一致）
// 预热：前 N-1 根 NaN；NaN：窗口内含 NaN → NaN
//
// **必须用两遍算法**（先求窗口均值，再求离差平方和），不能用
// 单遍的 E[X²]-E[X]²：后者在大均值小波动时会灾难性抵消
// （实测本票数据下单遍偏差达 0.013，而正确值应在 1e-6 量级）。
//
// 快路径：直接用 fiv_ts::rolling_std(x, p, 1)。它用**锚点重定位**
// （每 p 根重置 c = x[i-p+1]，维护 Σd / Σd² 而非 Σx²），既是 O(1)/根
// （我的两遍实现是 O(N·W)，实测慢 7.6 倍），精度也更好
// （大价位小波动时实测最大相对误差 8.7e-8 vs 1.1e-6）。
// **rolling_std 不受 NaN 污染**（实测 NaN 之后 9/9 根全部有效），
// 但预热段是"扩展方差"而非 NaN —— 故只在窗口未满处补 NaN。
void OpsStd(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    if (const Series* src = FastSeries(args[0], n)) {
        if (ctx.out_series) {
            rolling_std_into(*src, window, 1, *ctx.out_series);
            for (int i = 0; i < n && i < window - 1; ++i) (*ctx.out_series)[(size_t)i] = Nan();  // 预热段 NaN
            return;
        }
        const std::vector<float> r = rolling_std(*src, window, 1);
        for (int i = 0; i < n && i < (int)r.size(); ++i) {
            out[i] = (i >= window - 1) ? r[(size_t)i] : Nan();   // 预热段保持 NaN
        }
        return;
    }

    // 环形缓冲：用 ctx 的复用缓冲（跨调用不再分配）。
    // ctx 未提供时退化为局部缓冲（独立调用函数底座的情形，如单元测试）。
    std::vector<float> local_buf;
    std::vector<char>  local_ok;
    std::vector<float>* buf_p = ctx.window_buf;
    std::vector<char>*  ok_p  = ctx.window_ok;
    if (!buf_p || !ok_p) { buf_p = &local_buf; ok_p = &local_ok; }
    std::vector<float>& buf = *buf_p;
    std::vector<char>&  ok  = *ok_p;
    buf.resize((size_t)window);
    ok.resize((size_t)window);
    int head = 0;
    int seen = 0;

    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        buf[(size_t)head] = x;
        ok[(size_t)head]  = IsValid(x) ? 1 : 0;
        head = (head + 1) % window;
        ++seen;
        if (seen < window) continue;                 // 窗口未满 → NaN

        // 第一遍：窗口均值（遇无效值 → 整点 NaN）
        float sum = 0.f;
        int   cnt = 0;
        bool  broken = false;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;    // head 指向最老
            if (!ok[(size_t)slot]) { broken = true; break; }
            sum += buf[(size_t)slot];
            ++cnt;
        }
        if (broken || cnt < 2) continue;             // 含 NaN 或样本不足 → NaN

        // 第二遍：离差平方和
        const float mean = sum / (float)cnt;
        float sq = 0.f;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;
            const float d = buf[(size_t)slot] - mean;
            sq += d * d;
        }
        out[i] = std::sqrt(sq / (float)(cnt - 1));    // ddof=1（样本口径）
    }
}

// DEVSQ(X,N)：窗口离差平方和
void OpsDevsq(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    WindowSumSq acc;
    acc.Reset(window);
    for (int i = 0; i < n; ++i) {
        acc.Push(ctx.At(args[0], i));
        if (i < window - 1) continue;
        if (acc.HasInvalid()) continue;
        const int cnt = acc.Count();
        if (cnt < 1) continue;
        const float mean = acc.Sum() / (float)cnt;
        out[i] = acc.SumSq() - mean * mean * (float)cnt;
    }
}

// AVEDEV(X,N)：窗口平均绝对偏差
void OpsAvedev(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    // 环形缓冲：用 ctx 的复用缓冲（跨调用不再分配）。
    // ctx 未提供时退化为局部缓冲（独立调用函数底座的情形，如单元测试）。
    std::vector<float> local_buf;
    std::vector<char>  local_ok;
    std::vector<float>* buf_p = ctx.window_buf;
    std::vector<char>*  ok_p  = ctx.window_ok;
    if (!buf_p || !ok_p) { buf_p = &local_buf; ok_p = &local_ok; }
    std::vector<float>& buf = *buf_p;
    std::vector<char>&  ok  = *ok_p;
    buf.resize((size_t)window);
    ok.resize((size_t)window);
    int head = 0;
    int seen = 0;
    float win_sum = 0.f;      // 窗口内有效值之和（增量维护）
    int   valid_cnt = 0;      // 窗口内有效值个数（增量维护）
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);

        if (seen < window) {
            // 预热段：窗口未满，直接写入并累加窗口和
            buf[(size_t)head] = x;
            ok[(size_t)head]  = IsValid(x) ? 1 : 0;
            head = (head + 1) % window;
            ++seen;
            if (IsValid(x)) { win_sum += x; ++valid_cnt; }
            continue;                              // 窗口未满 → NaN
        }

        // 窗口已满：**先移出最老的一个**，再写入新的
        // （顺序不能反：head 自增后指向最老元素所在位置，写入会覆盖它）
        {
            const int oldest = head;
            if (ok[(size_t)oldest]) {
                win_sum -= buf[(size_t)oldest];
                --valid_cnt;
            }
            buf[(size_t)head] = x;
            ok[(size_t)head]  = IsValid(x) ? 1 : 0;
            head = (head + 1) % window;
            if (IsValid(x)) { win_sum += x; ++valid_cnt; }
        }

        const float mean = (valid_cnt > 0) ? win_sum / (float)valid_cnt : 0.f;

        // 窗口和**增量维护**（进一个出一个），省掉第一遍 O(W) 重扫。
        // 注：AVEDEV 的第二遍 Σ|x-mean| 无法增量 —— 绝对值不是二次型，
        //     不能像 rolling_std 那样用锚点展开。所以总复杂度仍是 O(N·W)，
        //     这是数学限制而非实现缺陷。
        float dev = 0.f;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;
            if (!ok[(size_t)slot]) continue;
            dev += std::fabs(buf[(size_t)slot] - mean);
        }
        out[i] = (valid_cnt > 0) ? dev / (float)valid_cnt : Nan();
    }
}

// ============================================================
// 补充函数（formula 有而 dsl 原先缺的纯计算函数）
// 语义与 src/formula 对齐（该库是独立实现，可作交叉验证基准）
// ============================================================

// DMA(X,A)：Y = A*X + (1-A)*Y'（权重 A 可以是序列）
void OpsDma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float w = ctx.At(args[1], i);
        if (!IsValid(x) || !IsValid(w)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? w * x + (1.f - w) * prev : x;
        out[i] = prev;
    }
}

// MEMA(X,N)：= (X + (N-1)*prev)/N  ==  SMA(X,N,1)
void OpsMema(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;
    const float alpha = 1.f / (float)window;
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

// ROC(X,N)：(X - REF(X,N)) / REF(X,N) * 100
void OpsRoc(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 12);
    if (window <= 0) return;
    for (int i = window; i < n; ++i) {
        const float base = ctx.At(args[0], i - window);
        if (!IsValid(base) || base == 0.f) continue;
        const float cur = ctx.At(args[0], i);
        if (!IsValid(cur)) continue;
        out[i] = (cur - base) / base * 100.f;
    }
}

// CCI(X,N)：典型价 (H+L+C)/3 的 CCI
// 需要 OHLC 三列 → 从 ctx.frame 取（与 formula::ind::CCI 同口径）
void OpsCci(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    int win = IntArg(ctx, args, 1, 14);
    if (win <= 0) win = 14;
    if (ctx.frame == nullptr) return;

    const std::vector<float>& hi = ctx.frame->high;
    const std::vector<float>& lo = ctx.frame->low;
    const std::vector<float>& cl = ctx.frame->close;
    if ((int)hi.size() < n || (int)lo.size() < n || (int)cl.size() < n) return;

    std::vector<float> typical((size_t)n, Nan());
    for (int i = 0; i < n; ++i)
        typical[(size_t)i] = (hi[(size_t)i] + lo[(size_t)i] + cl[(size_t)i]) / 3.f;

    float sum = 0.f;
    for (int i = 0; i < n; ++i) {
        const float tp = typical[(size_t)i];
        sum += tp;
        if (i >= win) sum -= typical[(size_t)(i - win)];
        if (i < win - 1) continue;

        const float mean = sum / (float)win;
        float dev = 0.f;
        for (int t = i - win + 1; t <= i; ++t) dev += std::fabs(typical[(size_t)t] - mean);
        dev /= (float)win;
        out[i] = (dev != 0.f) ? (tp - mean) / (0.015f * dev) : Nan();
    }
}

// PSY(X,N)：N 根内上涨根数占比 * 100
void OpsPsy(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 12);
    if (window <= 0) return;

    int up = 0, valid = 0;
    for (int i = 0; i < n; ++i) {
        const float cur = ctx.At(args[0], i);
        const float prv = (i >= 1) ? ctx.At(args[0], i - 1) : Nan();
        if (IsValid(cur) && IsValid(prv)) {
            ++valid;
            if (cur > prv) ++up;
        }
        if (i >= window) {                     // 滑窗移出
            const float old_cur = ctx.At(args[0], i - window);
            const float old_prv = (i - window >= 1) ? ctx.At(args[0], i - window - 1) : Nan();
            if (IsValid(old_cur) && IsValid(old_prv)) {
                --valid;
                if (old_cur > old_prv) --up;
            }
        }
        if (i < window - 1) continue;          // 窗口未满
        out[i] = (valid > 0) ? (float)up / (float)valid * 100.f : Nan();
    }
}

// BARSNEXT(COND)：距下一次 COND 成立的根数（**未来函数**）
void OpsBarsNext(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 1 || n <= 0) return;
    int next = -1;
    for (int i = n - 1; i >= 0; --i) {
        const float c = ctx.At(args[0], i);
        if (IsValid(c) && c != 0.f) next = i;
        if (next >= 0) out[i] = (float)(next - i);
    }
}

// EXPMEMA(X,N)：指数平滑移动平均
// 与 EMA(EXPMA) 的差别在**起始值为一平滑值**（不是直接取 X[0]）。
// 实现：先算 EXPMA（加权移动平均），再对结果做 EMA 平滑。
void OpsExpMema(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    // 第一步：EXPMA(X,N) = (X*(2*alpha) + prev*(1-2*alpha))，alpha = 1/N
    // 通达信 EXPMA 的权重为 2/N（等价于 EMA 的 alpha=2/(N+1) 的常见实现）。
    const float alpha = 2.f / (float)window;
    std::vector<float> expma((size_t)n, Nan());
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        expma[(size_t)i] = prev;
    }
    // 第二步：对 EXPMA 结果做 EMA 平滑（起始值为第一个有效 EXPMA）
    const float ema_alpha = 2.f / (float)(window + 1);
    float smooth = Nan();
    for (int i = 0; i < n; ++i) {
        const float v = expma[(size_t)i];
        if (!IsValid(v)) { smooth = Nan(); continue; }
        smooth = IsValid(smooth) ? ema_alpha * v + (1.f - ema_alpha) * smooth : v;
        out[i] = smooth;
    }
}

// LAST(X,A,B)：从前 A 日到前 B 日一直满足 X 条件则返回 1
// A=0 表示从第一天开始，B=0 表示到最后一日止。
void OpsLast(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    const int a = IntArg(ctx, args, 1, 0);
    const int b = IntArg(ctx, args, 2, 0);

    for (int i = 0; i < n; ++i) {
        // 区间：前 a 日 到 前 b 日（相对当前根往回）
        int start = i - (a > 0 ? a : 0);
        int end   = i - (b > 0 ? b : 0);
        if (a <= 0) start = 0;
        if (b <= 0) end = i;
        if (start < 0) start = 0;
        if (end >= i) end = i - 1;
        if (start > end) { out[i] = 0.f; continue; }

        bool all = true;
        for (int k = start; k <= end; ++k) {
            const float c = ctx.At(args[0], k);
            if (!Truthy(c)) { all = false; break; }
        }
        out[i] = all ? 1.f : 0.f;
    }
}

// REFXV(X,A)：引用 A 周期后的 X 值（**未来函数**，未作平滑处理）
// 与 REFX 的区别：越界时 REFXV **不插值**，直接留空。
void OpsRefxv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int shift = IntArg(ctx, args, 1, 1);
    for (int i = 0; i < n; ++i) {
        const int j = i + shift;          // 引用未来
        if (j >= 0 && j < n) out[i] = ctx.At(args[0], j);
    }
}

// STICKLINE(COND, PRICE1, PRICE2, WIDTH, EMPTY)：条件柱线
//
// 通达信语义：COND 为真时，在 PRICE1..PRICE2 之间画一根柱（WIDTH 控制粗细，
// EMPTY=0 实心 / 1 空心）。本引擎的绘制层是「基线 + 数值」的柱状线，
// 故这里产出：COND 为真 -> 取 PRICE2（基线取 0，与通达信里 P1 恒为 0 的
// 主流写法一致），为假 -> NaN（该根不画，柱子自然断开）。
void OpsStickline(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float cond = ctx.At(args[0], i);
        if (cond == cond && cond != 0.f) out[i] = ctx.At(args[2], i);
    }
}

// DRAWICON(COND, PRICE[, TYPE])：条件成立处在 PRICE 位置画标记。
// 复用柱状绘制通路：条件成立输出 PRICE，否则 NaN（该根不画）。
void OpsDrawIcon(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    for (int i = 0; i < n; ++i) {
        const float cond = ctx.At(args[0], i);
        if (cond == cond && cond != 0.f) out[i] = ctx.At(args[1], i);
    }
}

}  // namespace fivts_dsl
