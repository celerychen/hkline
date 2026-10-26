// P2 指标实现（方案 B：热点单遍融合）
// ------------------------------------------------------------
// 热点 6 个 —— MACD / KDJ / BOLL / RSI / DMI / ATR
//   全部用「单遍融合循环」实现，不调 P1 的 Call 组合：
//     * 只遍历一次全序列（原组合版要 4~7 次）
//     * 零 / 极少临时 Series 分配（原组合版要 5~8 个）
//   结果与原 indicator::* 逐点一致（自测里做交叉验证）。
//
// 其余 9 个 —— WR / CR / BRAR / WVAD / EMV / ROC / MTM / PSY / TRIX
//   低频指标，直接循环实现（只在数据加载时算一次）。
//
// 语义约定（与 P1 的基础函数保持一致）：
//   * 严格满窗：窗口不足的预热段输出 NaN（KDJ 例外，见下）
//   * KDJ 保留通达信惯例：窗口不满时用已有数据、K/D 初值 50
//     —— 与原 indicator::CalcKDJ 完全一致，避免显示层结果变化
// ------------------------------------------------------------
#include "Formula.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace formula {
namespace ind {

// ============================================================
// 内部工具
// ============================================================

// 滑窗求和（严格满窗：仅 i >= win-1 有值）
static void WindowSum(const float* src, int n, int win, float* dst) {
    for (int i = 0; i < n; ++i) dst[i] = NaNf();
    if (src == nullptr || win <= 0 || n <= 0) return;
    float acc = 0.f;
    for (int i = 0; i < n; ++i) {
        acc += src[i];
        if (i >= win) acc -= src[i - win];
        if (i >= win - 1) dst[i] = acc;
    }
}

// 对一串数值做 MA（薄封装，仅在低频指标里用）
static Series ApplyMA(const std::vector<float>& src, int win) {
    const int n = (int)src.size();
    Series input;
    input.Alloc(n);
    for (int i = 0; i < n; ++i) input[i] = src[(size_t)i];

    Series result;
    result.Alloc(n);
    if (n <= 0 || win <= 0) return result;

    Arg args[2] = { Arg::S(&input), Arg::C((float)win) };
    const FnCtx local_ctx{ nullptr, n };        // 只用序列参数，不碰 bars
    ma::MA(local_ctx, args, 2, result.v.data(), n);
    return result;
}

static void CopySeries(const Series& src, float* out, int n) {
    const int m = (n < src.Size()) ? n : src.Size();
    for (int i = 0; i < m; ++i) out[i] = src[i];
    for (int i = m; i < n; ++i) out[i] = NaNf();
}

// 单调队列（vector 实现）：比 std::deque 少一层块间跳转，热循环里快 2~3 倍
// 语义：PopFront 只前移 head，不物理删除；总 push 次数 = n，reserve(n) 后无再分配
struct MonoQueue {
    std::vector<int> slots;
    int head = 0;

    void Reserve(int n) { slots.reserve((size_t)(n > 0 ? n : 0)); }
    void ExpireBefore(int bound) {
        while (head < (int)slots.size() && slots[(size_t)head] < bound) ++head;
    }
    bool Empty() const { return (int)slots.size() <= head; }
    int  Front() const { return slots[(size_t)head]; }
    int  Last()  const { return slots.back(); }
    void PopBack()                { slots.pop_back(); }
    void PushBack(int index)      { slots.push_back(index); }
};

// 窗口内极值：两套策略自动切换
//   win <= 32 → 直接扫描（小窗口下比单调队列更快，缓存友好，与 TD 原实现一致）
//   win >  32 → 单调队列 O(n)（大窗口下扫描是 O(n·N)，队列优势明显）
// 注意：两个分支都把「求极值」和「指标递推」融合在同一次循环里，
//       不落中间数组 —— 否则多一次全序列遍历 + 临时分配，反而慢一倍。

// 真实波幅（单遍，无临时序列）
static float TrueRangeAt(const FnCtx& ctx, int i) {
    const float high = ctx.High(i);
    const float low  = ctx.Low(i);
    float tr = high - low;
    if (i > 0) {
        const float close_prev = ctx.Close(i - 1);
        if (IsValid(close_prev)) {
            tr = std::max(tr, std::max(std::fabs(high - close_prev),
                                       std::fabs(low  - close_prev)));
        }
    }
    return tr;
}

// ============================================================
// MACD（单遍：两条 EMA + DIF + DEA + BAR 一次算完）
// ============================================================
MACDResult CalcMACD(const FnCtx& ctx, float fast, float slow, float signal) {
    MACDResult res;
    res.dif.Alloc(ctx.n);
    res.dea.Alloc(ctx.n);
    res.bar.Alloc(ctx.n);
    if (ctx.n <= 0 || fast <= 0.f || slow <= 0.f || signal <= 0.f) return res;

    const float k_fast = 2.f / (fast   + 1.f);
    const float k_slow = 2.f / (slow   + 1.f);
    const float k_sig  = 2.f / (signal + 1.f);

    const KLineSeries& series = *ctx.bars;
    float ema_fast = NaNf();
    float ema_slow = NaNf();
    float dea_acc  = 0.f;

    for (int i = 0; i < ctx.n; ++i) {
        const float close = series[(size_t)i].close;
        if (!IsValid(close)) continue;              // 无效值：保持状态，输出 NaN

        if (!IsValid(ema_fast)) {
            ema_fast = close;                       // 首根种子
            ema_slow = close;
        } else {
            ema_fast = close * k_fast + ema_fast * (1.f - k_fast);
            ema_slow = close * k_slow + ema_slow * (1.f - k_slow);
        }

        const float dif = ema_fast - ema_slow;
        dea_acc = dif * k_sig + dea_acc * (1.f - k_sig);   // DEA 从 0 起（同原实现）

        res.dif[i] = dif;
        res.dea[i] = dea_acc;
        res.bar[i] = 2.f * (dif - dea_acc);
    }
    return res;
}

// ============================================================
// KDJ（单遍 + 单调队列求 HHV/LLV，O(n)）
// ============================================================
KDJResult CalcKDJ(const FnCtx& ctx, float n, float m1, float m2) {
    KDJResult res;
    res.k.Alloc(ctx.n);
    res.d.Alloc(ctx.n);
    res.j.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 9;
    if (m1 <= 0.f) m1 = 3.f;
    if (m2 <= 0.f) m2 = 3.f;

    const KLineSeries& series = *ctx.bars;
    float k_acc = 50.f;          // 通达信惯例：K/D 初值 50
    float d_acc = 50.f;

    // 一根 K 线的递推（lambda 会被内联，不产生调用开销）
    auto push_bar = [&](int i, float highest, float lowest) {
        const float close = series[(size_t)i].close;
        const float rsv = (highest > lowest)
                              ? (close - lowest) / (highest - lowest) * 100.f
                              : 50.f;
        k_acc = (k_acc * (m1 - 1.f) + rsv) / m1;
        d_acc = (d_acc * (m2 - 1.f) + k_acc) / m2;
        res.k[i] = k_acc;
        res.d[i] = d_acc;
        res.j[i] = 3.f * k_acc - 2.f * d_acc;
    };

    if (win <= 32) {                                  // 小窗口：直接扫描
        for (int i = 0; i < ctx.n; ++i) {
            const int from = (i - win + 1 > 0) ? i - win + 1 : 0;
            float highest = series[(size_t)from].high;
            float lowest  = series[(size_t)from].low;
            for (int t = from + 1; t <= i; ++t) {
                if (series[(size_t)t].high > highest) highest = series[(size_t)t].high;
                if (series[(size_t)t].low  < lowest)  lowest  = series[(size_t)t].low;
            }
            push_bar(i, highest, lowest);             // 窗口不满时即已有数据的极值
        }
    } else {                                          // 大窗口：单调队列
        MonoQueue high_q;
        MonoQueue low_q;
        high_q.Reserve(ctx.n);
        low_q.Reserve(ctx.n);
        for (int i = 0; i < ctx.n; ++i) {
            const float high = series[(size_t)i].high;
            const float low  = series[(size_t)i].low;

            high_q.ExpireBefore(i - win + 1);
            while (!high_q.Empty() && series[(size_t)high_q.Last()].high <= high) high_q.PopBack();
            high_q.PushBack(i);

            low_q.ExpireBefore(i - win + 1);
            while (!low_q.Empty() && series[(size_t)low_q.Last()].low >= low) low_q.PopBack();
            low_q.PushBack(i);

            push_bar(i, series[(size_t)high_q.Front()].high,
                        series[(size_t)low_q.Front()].low);
        }
    }
    return res;
}

// ============================================================
// BOLL（单遍：滑窗和 + 滑窗平方和 → 均值与标准差 O(1)）
// ============================================================
BOLLResult CalcBOLL(const FnCtx& ctx, float n, float p) {
    BOLLResult res;
    res.up.Alloc(ctx.n);
    res.mid.Alloc(ctx.n);
    res.dn.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 20;

    const KLineSeries& series = *ctx.bars;
    float sum    = 0.f;
    float sum_sq = 0.f;
    const int refresh_span = 512;      // 周期性重算，抑制浮点累计漂移

    for (int i = 0; i < ctx.n; ++i) {
        const float close = series[(size_t)i].close;
        sum    += close;
        sum_sq += close * close;
        if (i >= win) {
            const float old = series[(size_t)(i - win)].close;
            sum    -= old;
            sum_sq -= old * old;
        }
        if (i < win - 1) continue;                       // 严格满窗

        if (i % refresh_span == 0) {                     // 窗口重算（消除漂移）
            sum = 0.f;
            sum_sq = 0.f;
            for (int t = i - win + 1; t <= i; ++t) {
                const float cur = series[(size_t)t].close;
                sum    += cur;
                sum_sq += cur * cur;
            }
        }

        const float mean = sum / (float)win;
        float var = sum_sq / (float)win - mean * mean;   // 总体方差（同原实现 ÷N）
        if (var < 0.f) var = 0.f;
        const float sd = std::sqrt(var);

        res.mid[i] = mean;
        res.up[i]  = mean + p * sd;
        res.dn[i]  = mean - p * sd;
    }
    return res;
}

// ============================================================
// RSI（单遍 Wilder 平滑）
// ============================================================
Series RSI(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n < 2) return res;

    int win = (int)n;
    if (win <= 0) win = 14;

    const KLineSeries& series = *ctx.bars;
    float gain = 0.f;
    float loss = 0.f;
    for (int i = 1; i < ctx.n; ++i) {
        const float diff = series[(size_t)i].close - series[(size_t)(i - 1)].close;
        const float up   = (diff > 0.f) ? diff : 0.f;
        const float down = (diff < 0.f) ? -diff : 0.f;

        if (i <= win) {                       // 首个窗口：累计
            gain += up;
            loss += down;
        } else {                              // Wilder 平滑
            gain = (gain * (float)(win - 1) + up)   / (float)win;
            loss = (loss * (float)(win - 1) + down) / (float)win;
        }
        if (i >= win) {
            const float total = gain + loss;
            res[i] = (total > 0.f) ? gain / total * 100.f : 50.f;
        }
    }
    return res;
}

// ============================================================
// DMI / ADX / ADXR（单遍 + 环形缓冲滑窗和）
// ============================================================
DMIResult CalcDMI(const FnCtx& ctx, float n, float m) {
    DMIResult res;
    res.pdi.Alloc(ctx.n);
    res.mdi.Alloc(ctx.n);
    res.adx.Alloc(ctx.n);
    res.adxr.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 14;
    int smooth = (int)m;
    if (smooth <= 0) smooth = 6;

    // 最近 win 根的 TR / DMP / DMM 环形缓冲 → O(n) 滑窗和
    std::vector<float> ring_tr((size_t)win, 0.f);
    std::vector<float> ring_dp((size_t)win, 0.f);
    std::vector<float> ring_dm((size_t)win, 0.f);
    float sum_tr = 0.f;
    float sum_dp = 0.f;
    float sum_dm = 0.f;

    // DX 的滑窗均值缓冲
    std::vector<float> ring_dx((size_t)smooth, 0.f);
    float sum_dx = 0.f;
    int   dx_count = 0;

    for (int i = 0; i < ctx.n; ++i) {
        const float high = ctx.High(i);
        const float low  = ctx.Low(i);

        const float tr = TrueRangeAt(ctx, i);

        float up_move = 0.f;
        float down_move = 0.f;
        if (i > 0) {
            const float high_prev = ctx.High(i - 1);
            const float low_prev  = ctx.Low(i - 1);
            if (IsValid(high_prev)) up_move = high - high_prev;
            if (IsValid(low_prev))  down_move = low_prev - low;
        }
        const float dmp = (up_move   > 0.f && up_move   > down_move) ? up_move   : 0.f;
        const float dmm = (down_move > 0.f && down_move > up_move)   ? down_move : 0.f;

        const int slot = i % win;
        if (i >= win) {
            sum_tr -= ring_tr[(size_t)slot];
            sum_dp -= ring_dp[(size_t)slot];
            sum_dm -= ring_dm[(size_t)slot];
        }
        ring_tr[(size_t)slot] = tr;
        ring_dp[(size_t)slot] = dmp;
        ring_dm[(size_t)slot] = dmm;
        sum_tr += tr;
        sum_dp += dmp;
        sum_dm += dmm;

        if (i < win - 1) continue;                 // 严格满窗

        float pdi = NaNf();
        float mdi = NaNf();
        if (sum_tr > 0.f) {
            pdi = sum_dp * 100.f / sum_tr;
            mdi = sum_dm * 100.f / sum_tr;
        }
        res.pdi[i] = pdi;
        res.mdi[i] = mdi;

        float dx = NaNf();
        if (IsValid(pdi) && IsValid(mdi)) {
            const float total = pdi + mdi;
            dx = (total != 0.f) ? std::fabs(mdi - pdi) / total * 100.f : 0.f;
        }

        const int dx_slot = i % smooth;
        if (dx_count >= smooth) sum_dx -= ring_dx[(size_t)dx_slot];
        ring_dx[(size_t)dx_slot] = IsValid(dx) ? dx : 0.f;
        sum_dx += ring_dx[(size_t)dx_slot];
        if (dx_count < smooth) ++dx_count;

        if (dx_count >= smooth) {
            const float adx_value = sum_dx / (float)smooth;
            res.adx[i] = adx_value;
            if (i >= smooth && IsValid(res.adx[i - smooth]))
                res.adxr[i] = (adx_value + res.adx[i - smooth]) * 0.5f;
        }
    }
    return res;
}

// ============================================================
// ATR（单遍 + 环形缓冲）
// ============================================================
Series ATR(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 14;

    std::vector<float> ring_tr((size_t)win, 0.f);
    float sum_tr = 0.f;

    for (int i = 0; i < ctx.n; ++i) {
        const float tr = TrueRangeAt(ctx, i);
        const int slot = i % win;
        if (i >= win) sum_tr -= ring_tr[(size_t)slot];
        ring_tr[(size_t)slot] = tr;
        sum_tr += tr;
        if (i >= win - 1) res[i] = sum_tr / (float)win;
    }
    return res;
}

// ============================================================
// BIAS（单遍滑窗均值）
// ============================================================
Series BIAS(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 6;

    float sum = 0.f;
    for (int i = 0; i < ctx.n; ++i) {
        const float close = ctx.Close(i);
        sum += close;
        if (i >= win) sum -= ctx.Close(i - win);
        if (i < win - 1) continue;
        const float mean = sum / (float)win;
        res[i] = (mean != 0.f) ? (close - mean) / mean * 100.f : NaNf();
    }
    return res;
}

// ============================================================
// OBV（单遍累计）
// ============================================================
Series OBV(const FnCtx& ctx) {
    Series res;
    res.Alloc(ctx.n);

    float acc = 0.f;
    for (int i = 0; i < ctx.n; ++i) {
        const float close = ctx.Close(i);
        const float vol   = ctx.Volume(i);
        if (!IsValid(close) || !IsValid(vol)) continue;
        if (i > 0) {
            const float close_prev = ctx.Close(i - 1);
            if (IsValid(close_prev)) {
                if (close > close_prev)      acc += vol;
                else if (close < close_prev) acc -= vol;
            }
        }
        res[i] = acc;
    }
    return res;
}

// ============================================================
// CCI（单遍滑窗均值 + 平均绝对偏差）
// ============================================================
Series CCI(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 14;

    std::vector<float> typical((size_t)ctx.n, NaNf());
    for (int i = 0; i < ctx.n; ++i)
        typical[(size_t)i] = (ctx.High(i) + ctx.Low(i) + ctx.Close(i)) / 3.f;

    float sum = 0.f;
    for (int i = 0; i < ctx.n; ++i) {
        const float tp = typical[(size_t)i];
        sum += tp;
        if (i >= win) sum -= typical[(size_t)(i - win)];
        if (i < win - 1) continue;

        const float mean = sum / (float)win;
        float dev = 0.f;
        for (int t = i - win + 1; t <= i; ++t) dev += std::fabs(typical[(size_t)t] - mean);
        dev /= (float)win;
        res[i] = (dev != 0.f) ? (tp - mean) / (0.015f * dev) : NaNf();
    }
    return res;
}

// ============================================================
// WR（威廉指标，单调队列求 HHV/LLV）
// ============================================================
Series WR(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 10;

    const KLineSeries& series = *ctx.bars;
    auto push_bar = [&](int i, float highest, float lowest) {
        const float close = series[(size_t)i].close;
        res[i] = (highest > lowest)
                     ? (highest - close) / (highest - lowest) * 100.f
                     : NaNf();
    };

    if (win <= 32) {
        for (int i = win - 1; i < ctx.n; ++i) {
            const int from = i - win + 1;
            float highest = series[(size_t)from].high;
            float lowest  = series[(size_t)from].low;
            for (int t = from + 1; t <= i; ++t) {
                if (series[(size_t)t].high > highest) highest = series[(size_t)t].high;
                if (series[(size_t)t].low  < lowest)  lowest  = series[(size_t)t].low;
            }
            push_bar(i, highest, lowest);
        }
    } else {
        MonoQueue high_q;
        MonoQueue low_q;
        high_q.Reserve(ctx.n);
        low_q.Reserve(ctx.n);
        for (int i = 0; i < ctx.n; ++i) {
            const float high = series[(size_t)i].high;
            const float low  = series[(size_t)i].low;

            high_q.ExpireBefore(i - win + 1);
            while (!high_q.Empty() && series[(size_t)high_q.Last()].high <= high) high_q.PopBack();
            high_q.PushBack(i);

            low_q.ExpireBefore(i - win + 1);
            while (!low_q.Empty() && series[(size_t)low_q.Last()].low >= low) low_q.PopBack();
            low_q.PushBack(i);

            if (i < win - 1) continue;
            push_bar(i, series[(size_t)high_q.Front()].high,
                        series[(size_t)low_q.Front()].low);
        }
    }
    return res;
}

// ============================================================
// CR（中间价动量）
// ============================================================
Series CR(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 26;

    std::vector<float> up_move((size_t)ctx.n, 0.f);
    std::vector<float> down_move((size_t)ctx.n, 0.f);
    for (int i = 1; i < ctx.n; ++i) {
        const float mid = (ctx.High(i - 1) + ctx.Low(i - 1)) * 0.5f;
        up_move[(size_t)i]   = std::max(0.f, ctx.High(i) - mid);
        down_move[(size_t)i] = std::max(0.f, mid - ctx.Low(i));
    }

    std::vector<float> sum_up((size_t)ctx.n, NaNf());
    std::vector<float> sum_down((size_t)ctx.n, NaNf());
    WindowSum(up_move.data(),   ctx.n, win, sum_up.data());
    WindowSum(down_move.data(), ctx.n, win, sum_down.data());

    for (int i = 0; i < ctx.n; ++i) {
        if (!IsValid(sum_up[(size_t)i]) || !IsValid(sum_down[(size_t)i])) continue;
        res[i] = (sum_down[(size_t)i] != 0.f)
                     ? sum_up[(size_t)i] / sum_down[(size_t)i] * 100.f
                     : NaNf();
    }
    return res;
}

// ============================================================
// BR / AR（人气/意愿）
// ============================================================
BRARResult CalcBRAR(const FnCtx& ctx, float n) {
    BRARResult res;
    res.br.Alloc(ctx.n);
    res.ar.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 26;

    std::vector<float> br_up((size_t)ctx.n, 0.f);
    std::vector<float> br_down((size_t)ctx.n, 0.f);
    std::vector<float> ar_up((size_t)ctx.n, 0.f);
    std::vector<float> ar_down((size_t)ctx.n, 0.f);

    for (int i = 0; i < ctx.n; ++i) {
        const float high  = ctx.High(i);
        const float low   = ctx.Low(i);
        const float open  = ctx.Open(i);
        const float close = ctx.Close(i);

        ar_up[(size_t)i]   = std::max(0.f, high - open);
        ar_down[(size_t)i] = std::max(0.f, open - low);

        if (i > 0) {
            const float close_prev = ctx.Close(i - 1);
            if (IsValid(close_prev)) {
                br_up[(size_t)i]   = std::max(0.f, high - close_prev);
                br_down[(size_t)i] = std::max(0.f, close_prev - low);
            }
        }
    }

    std::vector<float> sum_br_up((size_t)ctx.n), sum_br_down((size_t)ctx.n);
    std::vector<float> sum_ar_up((size_t)ctx.n), sum_ar_down((size_t)ctx.n);
    WindowSum(br_up.data(),   ctx.n, win, sum_br_up.data());
    WindowSum(br_down.data(), ctx.n, win, sum_br_down.data());
    WindowSum(ar_up.data(),   ctx.n, win, sum_ar_up.data());
    WindowSum(ar_down.data(), ctx.n, win, sum_ar_down.data());

    for (int i = 0; i < ctx.n; ++i) {
        if (IsValid(sum_br_down[(size_t)i]) && sum_br_down[(size_t)i] != 0.f)
            res.br[i] = sum_br_up[(size_t)i] / sum_br_down[(size_t)i] * 100.f;
        if (IsValid(sum_ar_down[(size_t)i]) && sum_ar_down[(size_t)i] != 0.f)
            res.ar[i] = sum_ar_up[(size_t)i] / sum_ar_down[(size_t)i] * 100.f;
    }
    return res;
}

// ============================================================
// WVAD（威廉变异离散量）
// ============================================================
Series WVAD(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 24;

    std::vector<float> weighted((size_t)ctx.n, 0.f);
    std::vector<float> volume((size_t)ctx.n, 0.f);
    for (int i = 0; i < ctx.n; ++i) {
        const float high  = ctx.High(i);
        const float low   = ctx.Low(i);
        const float range = high - low;
        volume[(size_t)i] = ctx.Volume(i);
        if (range != 0.f)
            weighted[(size_t)i] = (ctx.Close(i) - ctx.Open(i)) / range * ctx.Volume(i);
    }

    std::vector<float> sum_weighted((size_t)ctx.n), sum_volume((size_t)ctx.n);
    WindowSum(weighted.data(), ctx.n, win, sum_weighted.data());
    WindowSum(volume.data(),   ctx.n, win, sum_volume.data());

    for (int i = 0; i < ctx.n; ++i) {
        if (!IsValid(sum_weighted[(size_t)i]) || sum_volume[(size_t)i] == 0.f) continue;
        res[i] = sum_weighted[(size_t)i] / sum_volume[(size_t)i] * 100.f;
    }
    return res;
}

// ============================================================
// EMV（简易波动指标）
// ============================================================
Series EMV(const FnCtx& ctx, float n) {
    Series res;
    res.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 14;

    std::vector<float> range((size_t)ctx.n, 0.f);
    std::vector<float> volume((size_t)ctx.n, 0.f);
    for (int i = 0; i < ctx.n; ++i) {
        range[(size_t)i]  = ctx.High(i) - ctx.Low(i);
        volume[(size_t)i] = ctx.Volume(i);
    }

    const Series avg_volume = ApplyMA(volume, win);
    const Series avg_range  = ApplyMA(range, win);

    std::vector<float> raw((size_t)ctx.n, NaNf());
    for (int i = 0; i < ctx.n; ++i) {
        const float high  = ctx.High(i);
        const float low   = ctx.Low(i);
        const float vol   = ctx.Volume(i);
        if (!IsValid(avg_volume[i]) || !IsValid(avg_range[i])) continue;
        if (avg_volume[i] == 0.f || avg_range[i] == 0.f) continue;
        if (high + low == 0.f) continue;

        float mid = 0.f;
        if (i > 0) {
            const float high_prev = ctx.High(i - 1);
            const float low_prev  = ctx.Low(i - 1);
            mid = 100.f * ((high + low) - (high_prev + low_prev)) / (high + low);
        }
        const float volume_ratio = avg_volume[i] / vol;
        raw[(size_t)i] = mid * volume_ratio * (high - low) / avg_range[i];
    }

    return ApplyMA(raw, win);
}

// ============================================================
// MTM / ROC / PSY / TRIX（直算）
// ============================================================
MTMResult CalcMTM(const FnCtx& ctx, float n, float m) {
    MTMResult res;
    res.mtm.Alloc(ctx.n);
    res.ma.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 12;
    int smooth = (int)m;
    if (smooth <= 0) smooth = 6;

    std::vector<float> values((size_t)ctx.n, NaNf());
    for (int i = win; i < ctx.n; ++i) values[(size_t)i] = ctx.Close(i) - ctx.Close(i - win);

    res.mtm.v = values;
    res.ma = ApplyMA(values, smooth);
    return res;
}

ROCResult CalcROC(const FnCtx& ctx, float n, float m) {
    ROCResult res;
    res.roc.Alloc(ctx.n);
    res.ma.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 12;
    int smooth = (int)m;
    if (smooth <= 0) smooth = 6;

    std::vector<float> values((size_t)ctx.n, NaNf());
    for (int i = win; i < ctx.n; ++i) {
        const float base = ctx.Close(i - win);
        if (base != 0.f) values[(size_t)i] = (ctx.Close(i) - base) / base * 100.f;
    }

    res.roc.v = values;
    res.ma = ApplyMA(values, smooth);
    return res;
}

PSYResult CalcPSY(const FnCtx& ctx, float n, float m) {
    PSYResult res;
    res.psy.Alloc(ctx.n);
    res.ma.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 12;
    int smooth = (int)m;
    if (smooth <= 0) smooth = 6;

    std::vector<float> up_flag((size_t)ctx.n, 0.f);
    for (int i = 1; i < ctx.n; ++i)
        up_flag[(size_t)i] = (ctx.Close(i) > ctx.Close(i - 1)) ? 1.f : 0.f;

    std::vector<float> count_up((size_t)ctx.n, NaNf());
    WindowSum(up_flag.data(), ctx.n, win, count_up.data());

    std::vector<float> values((size_t)ctx.n, NaNf());
    for (int i = 0; i < ctx.n; ++i) {
        if (!IsValid(count_up[(size_t)i])) continue;
        values[(size_t)i] = count_up[(size_t)i] / (float)win * 100.f;
    }

    res.psy.v = values;
    res.ma = ApplyMA(values, smooth);
    return res;
}

TRIXResult CalcTRIX(const FnCtx& ctx, float n, float m) {
    TRIXResult res;
    res.trix.Alloc(ctx.n);
    res.ma.Alloc(ctx.n);
    if (ctx.n <= 0) return res;

    int win = (int)n;
    if (win <= 0) win = 12;
    int smooth = (int)m;
    if (smooth <= 0) smooth = 9;

    // 三次 EMA：直接用 EMA 的递推式手算（单遍，零额外分配）
    const float k = 2.f / (float)(win + 1);
    float ema1 = NaNf();
    float ema2 = NaNf();
    float ema3 = NaNf();
    float trix_prev = NaNf();

    std::vector<float> values((size_t)ctx.n, NaNf());
    for (int i = 0; i < ctx.n; ++i) {
        const float close = ctx.Close(i);
        if (!IsValid(close)) continue;

        ema1 = IsValid(ema1) ? close * k + ema1 * (1.f - k) : close;
        ema2 = IsValid(ema2) ? ema1  * k + ema2 * (1.f - k) : ema1;
        ema3 = IsValid(ema3) ? ema2  * k + ema3 * (1.f - k) : ema2;

        if (IsValid(trix_prev) && trix_prev != 0.f)
            values[(size_t)i] = (ema3 - trix_prev) / trix_prev * 100.f;

        trix_prev = ema3;
    }

    res.trix.v = values;
    res.ma = ApplyMA(values, smooth);
    return res;
}

// ============================================================
// 32 个子线 FnImpl（注册到函数表用）
// ============================================================
namespace fn {

static float Param(const FnCtx& ctx, const Arg* args, int argc, int index, float default_value) {
    if (args == nullptr || index >= argc) return default_value;
    const float value = ctx.At(args[index], 0);
    if (!IsValid(value) || value <= 0.f) return default_value;
    return value;
}

// ---------------- MACD ----------------
void MACD_DIF(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const MACDResult r = CalcMACD(ctx, Param(ctx, a, argc, 0, 12.f),
                                       Param(ctx, a, argc, 1, 26.f),
                                       Param(ctx, a, argc, 2, 9.f));
    CopySeries(r.dif, out, n);
}
void MACD_DEA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const MACDResult r = CalcMACD(ctx, Param(ctx, a, argc, 0, 12.f),
                                       Param(ctx, a, argc, 1, 26.f),
                                       Param(ctx, a, argc, 2, 9.f));
    CopySeries(r.dea, out, n);
}
void MACD_BAR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const MACDResult r = CalcMACD(ctx, Param(ctx, a, argc, 0, 12.f),
                                       Param(ctx, a, argc, 1, 26.f),
                                       Param(ctx, a, argc, 2, 9.f));
    CopySeries(r.bar, out, n);
}

// ---------------- KDJ ----------------
void KDJ_K(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const KDJResult r = CalcKDJ(ctx, Param(ctx, a, argc, 0, 9.f),
                                     Param(ctx, a, argc, 1, 3.f),
                                     Param(ctx, a, argc, 2, 3.f));
    CopySeries(r.k, out, n);
}
void KDJ_D(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const KDJResult r = CalcKDJ(ctx, Param(ctx, a, argc, 0, 9.f),
                                     Param(ctx, a, argc, 1, 3.f),
                                     Param(ctx, a, argc, 2, 3.f));
    CopySeries(r.d, out, n);
}
void KDJ_J(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const KDJResult r = CalcKDJ(ctx, Param(ctx, a, argc, 0, 9.f),
                                     Param(ctx, a, argc, 1, 3.f),
                                     Param(ctx, a, argc, 2, 3.f));
    CopySeries(r.j, out, n);
}

// ---------------- BOLL ----------------
void BOLL_UP(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const BOLLResult r = CalcBOLL(ctx, Param(ctx, a, argc, 0, 20.f),
                                       Param(ctx, a, argc, 1, 2.f));
    CopySeries(r.up, out, n);
}
void BOLL_MID(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const BOLLResult r = CalcBOLL(ctx, Param(ctx, a, argc, 0, 20.f),
                                       Param(ctx, a, argc, 1, 2.f));
    CopySeries(r.mid, out, n);
}
void BOLL_DN(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const BOLLResult r = CalcBOLL(ctx, Param(ctx, a, argc, 0, 20.f),
                                       Param(ctx, a, argc, 1, 2.f));
    CopySeries(r.dn, out, n);
}

// ---------------- DMI ----------------
void DMI_PDI(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const DMIResult r = CalcDMI(ctx, Param(ctx, a, argc, 0, 14.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.pdi, out, n);
}
void DMI_MDI(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const DMIResult r = CalcDMI(ctx, Param(ctx, a, argc, 0, 14.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.mdi, out, n);
}
void DMI_ADX(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const DMIResult r = CalcDMI(ctx, Param(ctx, a, argc, 0, 14.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.adx, out, n);
}
void DMI_ADXR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const DMIResult r = CalcDMI(ctx, Param(ctx, a, argc, 0, 14.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.adxr, out, n);
}

// ---------------- 单线指标 ----------------
void RSI(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::RSI(ctx, Param(ctx, a, argc, 0, 14.f)), out, n);
}
void BIAS(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::BIAS(ctx, Param(ctx, a, argc, 0, 6.f)), out, n);
}
void OBV(const FnCtx& ctx, const Arg*, int, float* out, int n) {
    CopySeries(::formula::ind::OBV(ctx), out, n);
}
void CCI(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::CCI(ctx, Param(ctx, a, argc, 0, 14.f)), out, n);
}
void ATR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::ATR(ctx, Param(ctx, a, argc, 0, 14.f)), out, n);
}
void WR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::WR(ctx, Param(ctx, a, argc, 0, 10.f)), out, n);
}
void CR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::CR(ctx, Param(ctx, a, argc, 0, 26.f)), out, n);
}
void WVAD(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::WVAD(ctx, Param(ctx, a, argc, 0, 24.f)), out, n);
}
void EMV(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(::formula::ind::EMV(ctx, Param(ctx, a, argc, 0, 14.f)), out, n);
}

// ---------------- 双线指标 ----------------
void TRIX_TRIX(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const TRIXResult r = CalcTRIX(ctx, Param(ctx, a, argc, 0, 12.f),
                                       Param(ctx, a, argc, 1, 9.f));
    CopySeries(r.trix, out, n);
}
void TRIX_MA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const TRIXResult r = CalcTRIX(ctx, Param(ctx, a, argc, 0, 12.f),
                                       Param(ctx, a, argc, 1, 9.f));
    CopySeries(r.ma, out, n);
}
void ROC(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const ROCResult r = CalcROC(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.roc, out, n);
}
void ROC_MA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const ROCResult r = CalcROC(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.ma, out, n);
}
void MTM(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const MTMResult r = CalcMTM(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.mtm, out, n);
}
void MTM_MA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const MTMResult r = CalcMTM(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.ma, out, n);
}
void PSY(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const PSYResult r = CalcPSY(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.psy, out, n);
}
void PSY_MA(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    const PSYResult r = CalcPSY(ctx, Param(ctx, a, argc, 0, 12.f),
                                     Param(ctx, a, argc, 1, 6.f));
    CopySeries(r.ma, out, n);
}
void BR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(CalcBRAR(ctx, Param(ctx, a, argc, 0, 26.f)).br, out, n);
}
void AR(const FnCtx& ctx, const Arg* a, int argc, float* out, int n) {
    CopySeries(CalcBRAR(ctx, Param(ctx, a, argc, 0, 26.f)).ar, out, n);
}

} // namespace fn

} // namespace ind
} // namespace formula
