#include "fiv_ts_zigzag.h"

#include <cmath>
#include <vector>

namespace {

bool is_high(const ZigZagPoint& p) { return p.type == ZigZagType::kHigh; }
bool is_low(const ZigZagPoint& p) { return p.type == ZigZagType::kLow; }

// Backstep 修正：相邻点索引距离 <= backstep 时保留更极端者（距离足够才追加）。
void apply_backstep(std::vector<ZigZagPoint>& pts, int backstep) {
    if (pts.size() <= 1) return;
    std::vector<ZigZagPoint> filtered;
    filtered.push_back(pts[0]);
    for (size_t i = 1; i < pts.size(); ++i) {
        const ZigZagPoint& cur = pts[i];
        ZigZagPoint& last = filtered.back();
        int distance = cur.index - last.index;
        if (distance <= backstep) {
            if (is_high(cur) && cur.price > last.price) last = cur;
            else if (is_low(cur) && cur.price < last.price) last = cur;
        } else {
            filtered.push_back(cur);
        }
    }
    pts.swap(filtered);
}

// 首个最小 / 最大值所在下标（取最靠前的一次，与 numpy argmin/argmax 一致）。
int arg_min(const std::vector<float>& x, int from, int to) {
    int best = from;
    for (int i = from + 1; i <= to; ++i) if (x[i] < x[best]) best = i;
    return best;
}

int arg_max(const std::vector<float>& x, int from, int to) {
    int best = from;
    for (int i = from + 1; i <= to; ++i) if (x[i] > x[best]) best = i;
    return best;
}

}  // namespace

ZigZagResult compute_zigzag(const std::vector<float>& high,
                            const std::vector<float>& low,
                            const std::vector<float>& close,
                            int depth,
                            float deviation,
                            int backstep) {
    const int n = (int)high.size();
    ZigZagResult res;
    res.zigzag.assign((size_t)n, (float)NAN);
    res.tentative.assign((size_t)n, 0.f);
    res.direction.assign((size_t)n, (float)NAN);
    if (n == 0 || depth < 1 || n < 2 * depth + 1) return res;

    // 1) Pivot High / Pivot Low：i in [depth, n-depth)，左右各 depth 根确认
    std::vector<ZigZagPoint> pivots;
    for (int i = depth; i < n - depth; ++i) {
        float mx = high[i - depth], mn = low[i - depth];
        for (int j = i - depth + 1; j <= i + depth; ++j) {
            if (high[j] > mx) mx = high[j];
            if (low[j] < mn) mn = low[j];
        }
        if (high[i] >= mx) pivots.push_back({i, high[i], ZigZagType::kHigh, false});
        if (low[i] <= mn) pivots.push_back({i, low[i], ZigZagType::kLow, false});
    }
    // 扫描顺序即索引升序（同一根 high 先于 low），与 sorted(key=index) 的稳定排序一致
    if (pivots.empty()) return res;

    // 2) Deviation 确认 + 同型取更极端
    std::vector<ZigZagPoint> pts;
    for (const ZigZagPoint& p : pivots) {
        if (pts.empty()) { pts.push_back(p); continue; }
        ZigZagPoint& last = pts.back();
        if (is_high(last) && is_low(p)) {
            float change = (last.price - p.price) / last.price * 100.f;
            if (change >= deviation) pts.push_back(p);
        } else if (is_low(last) && is_high(p)) {
            float change = (p.price - last.price) / last.price * 100.f;
            if (change >= deviation) pts.push_back(p);
        } else if (p.type == last.type) {
            if (is_high(p) && p.price > last.price) last = p;
            else if (is_low(p) && p.price < last.price) last = p;
        }
    }
    if (pts.empty()) return res;

    // 3) Backstep
    if (backstep > 1 && pts.size() > 1) apply_backstep(pts, backstep);

    // 4) 补起始极值点（首点为 high 取其前最低 low，反之取最高 high）
    {
        const ZigZagPoint& first = pts.front();
        int end_idx = first.index;
        if (is_high(first)) {
            int idx = arg_min(low, 0, end_idx);
            pts.insert(pts.begin(), {idx, low[idx], ZigZagType::kLow, false});
        } else if (is_low(first)) {
            int idx = arg_max(high, 0, end_idx);
            pts.insert(pts.begin(), {idx, high[idx], ZigZagType::kHigh, false});
        }
    }

    // 5) 末端暂定点：最后一根收盘价
    {
        const ZigZagPoint& last = pts.back();
        ZigZagPoint tp{(int)close.size() - 1, close.back(), ZigZagType::kTentative, true};
        if (is_high(last) && tp.price > last.price) pts.back() = tp;
        else if (is_low(last) && tp.price < last.price) pts.back() = tp;
        else pts.push_back(tp);
    }

    // 6) 展开为逐根列（后写入覆盖先写入，与 pandas .at 顺序赋值一致）
    for (size_t i = 0; i < pts.size(); ++i) {
        int idx = pts[i].index;
        if (idx < 0 || idx >= n) continue;
        res.zigzag[idx] = pts[i].price;
        if (pts[i].tentative) res.tentative[idx] = 1.f;
        if (i + 1 < pts.size()) {
            res.direction[idx] = (pts[i + 1].price > pts[i].price) ? 1.f : -1.f;
        }
    }
    res.points = pts;
    return res;
}
