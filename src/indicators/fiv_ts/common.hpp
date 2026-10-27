#pragma once
#include <vector>
#include <cmath>
#include <string>
#include <sstream>
#include <algorithm>

// 公共算子：模板化，float 与 double 均可实例化。
// 约定（用户规则）：数据类型跟随数据本身——
//   纯价格类指标（O/H/L/C 输入为 float）用 float 实例化，内部全程 float；
//   成交量/成交额类指标（输入为 double）用 double 实例化。
// 不做“统一升 double”。

// 简单移动平均：与 pandas rolling(p).mean() 一致，前 p-1 个为 NaN。
//
// 滑窗 O(1)/根：`s += x[i] - x[i-p]`，进一个出一个，热循环内无判断、不重扫窗口。
// **无 NaN**：不足 p 根时按"已有几根就除以几"的扩展均值递推（i >= p-1 起与原滑窗完全一致）。
// 不做"定点重算"：均值只依赖 Σx，float32 的累加漂移在 600 根量级是 1e-7，
// 而定点重算会在 MA 上引入周期跳变，被 MA_SLOPE 这类差分指标放大（实测 13 点超差）。
template <typename T>
inline std::vector<T> sma(const std::vector<T>& x, int p) {
    const size_t n = x.size();
    std::vector<T> out(n, (T)NAN);
    if (p <= 0 || n == 0) return out;
    const size_t pp = (size_t)p;
    const T inv = (T)1 / (T)p;

    // 预热段（不足 p 根）：用"已有几根就除以几"的扩展均值，不输出 NaN
    T s = 0;
    const size_t warm = (pp - 1 < n) ? pp - 1 : n;
    for (size_t i = 0; i < warm; ++i) {
        s += x[i];
        out[i] = s / (T)(i + 1);
    }
    if (n < pp) return out;                            // 数据比窗口还短：整列都是扩展均值

    s += x[pp - 1];
    out[pp - 1] = s * inv;                             // i = p-1 起与原来的滑窗结果完全一致
    for (size_t i = pp; i < n; ++i) {                   // 热循环：进一个出一个，无判断、无重扫
        s += x[i] - x[i - pp];
        out[i] = s * inv;
    }
    return out;
}

// 严格版 SMA：前 p-1 个为 NaN（与 pandas rolling(p).mean() 相同）。
// 仅供"算法本身依赖 MA 有效起点"的指标内部使用（如 MA_INVERSE 用首个非 NaN 定位 first_valid）；
// 对外展示的均值请用上面的 sma（无 NaN，预热段为扩展均值）。
template <typename T>
inline std::vector<T> sma_strict(const std::vector<T>& x, int p) {
    const size_t n = x.size();
    std::vector<T> out(n, (T)NAN);
    if (p <= 0 || (size_t)p > n) return out;
    const size_t pp = (size_t)p;
    const T inv = (T)1 / (T)p;
    T s = 0;
    for (size_t i = 0; i + 1 < pp; ++i) s += x[i];
    s += x[pp - 1];
    out[pp - 1] = s * inv;
    for (size_t i = pp; i < n; ++i) {
        s += x[i] - x[i - pp];
        out[i] = s * inv;
    }
    return out;
}

// 指数移动平均：与 pandas ewm(span=p, adjust=False) 一致，从 x[0] 起递归、无前导 NaN。
//   alpha = 2/(p+1); y[0]=x[0]; y[i]=alpha*x[i]+(1-alpha)*y[i-1]
template <typename T>
inline std::vector<T> ema(const std::vector<T>& x, int p) {
    std::vector<T> out(x.size(), (T)NAN);
    if (p <= 0 || x.empty()) return out;
    T alpha = (T)(2.0 / (p + 1.0));
    T prev = x[0];
    out[0] = prev;
    for (int i = 1; i < (int)x.size(); ++i) {
        prev = alpha * x[i] + ((T)1 - alpha) * prev;
        out[i] = prev;
    }
    return out;
}

// 滚动标准差（默认 ddof=1，与 pandas rolling(p).std() 默认一致）。
//
// 滑窗 O(1)/根（摊还），全程 float32：
//   以锚点 c 维护中心化两和 Σd、Σd²（d = x-c），var = (Σd² - (Σd)²/p)/(p-ddof)；
//   c 每 p 根重置为当前窗口首值 —— 这样 d 的量级始终是"窗口内波动"而非价格本身，
//   避免 float32 直接对 Σx² 做差的灾难性相消（那会到 1e-3 量级）。
//   重定位每 p 根一次，摊还 O(1)/根，不需要在任何地方重扫整窗。
// **无 NaN**：不足 p 根时按扩展方差（样本数 = 已有根数）递推，i >= p-1 起与原实现一致。
// 累加器类型随模板 T（纯价格指标即 float32，不做任何强转）。
// fmax(...,0) 走最大指令而不是分支，只用来抵消舍入产生的微小负值。
template <typename T>
inline std::vector<T> rolling_std(const std::vector<T>& x, int p, int ddof = 1) {
    const size_t n = x.size();
    std::vector<T> out(n, (T)NAN);
    if (p <= 0 || n == 0) return out;
    const size_t pp = (size_t)p;
    const T denom = (T)(p - ddof);
    if (denom <= (T)0) return out;
    const T inv = (T)1 / (T)p;

    // 以 c 为锚维护 Σd、Σd²（d = x-c）；c 每 p 根重置为窗口首值，避免 float32 大数相消。
    T c = x[0];
    T s = 0, s2 = 0;

    // 预热段（不足 p 根）：扩展方差（样本数 = i+1），不输出 NaN
    const size_t warm = (pp - 1 < n) ? pp - 1 : n;
    for (size_t i = 0; i < warm; ++i) {
        const T d = x[i] - c;
        s += d;
        s2 += d * d;
        const T cnt = (T)(i + 1);
        const T dn = cnt - (T)ddof;
        out[i] = (dn > (T)0) ? std::sqrt(std::fmax(s2 - s * s / cnt, (T)0) / dn) : (T)0;
    }
    if (n < pp) return out;

    { const T d = x[pp - 1] - c; s += d; s2 += d * d; }
    out[pp - 1] = std::sqrt(std::fmax(s2 - s * s * inv, (T)0) / denom);

    size_t since = 0;
    for (size_t i = pp; i < n; ++i) {                   // 热循环：无判断、无重扫
        if (++since >= pp) {                            // 锚点重定位（摊还 O(1)/根）
            c = x[i - pp + 1];
            s = 0; s2 = 0;
            for (size_t j = i - pp + 1; j <= i; ++j) { const T d = x[j] - c; s += d; s2 += d * d; }
            since = 0;
        } else {
            const T dn = x[i] - c;
            const T dold = x[i - pp] - c;
            s += dn - dold;
            s2 += dn * dn - dold * dold;
        }
        out[i] = std::sqrt(std::fmax(s2 - s * s * inv, (T)0) / denom);
    }
    return out;
}

// ── 偏移版（从首个子序列有效点 s0 开始）；下标 < s0 保持 NaN ──
// 用途：指标常需"跳过前导 NaN 后滚动"，原先的做法是先把后缀复制成一个新 vector
// （std::vector<float> sub(x.begin()+s, x.end())）再调用上面的算子 —— 多一次整列分配+拷贝。
// 这几个版本直接在原数组上按偏移滚动，结果一致但不复制切片。
// 预热段（s0 <= i < s0+p-1）同样用扩展均值，不输出 NaN。
template <typename T>
inline std::vector<T> sma_from(const std::vector<T>& x, size_t s0, int p) {
    const size_t n = x.size();
    std::vector<T> out(n, (T)NAN);
    if (p <= 0 || s0 >= n) return out;
    const size_t pp = (size_t)p;
    const T inv = (T)1 / (T)p;

    T s = 0;
    const size_t warm_end = (s0 + pp - 1 < n) ? s0 + pp - 1 : n;
    for (size_t i = s0; i < warm_end; ++i) {            // 预热：已有几根就除以几
        s += x[i];
        out[i] = s / (T)(i - s0 + 1);
    }
    if (s0 + pp - 1 >= n) return out;                   // 数据不足一个窗口

    s += x[s0 + pp - 1];
    out[s0 + pp - 1] = s * inv;
    for (size_t i = s0 + pp; i < n; ++i) {              // 进一个出一个，无判断
        s += x[i] - x[i - pp];
        out[i] = s * inv;
    }
    return out;
}

template <typename T>
inline std::vector<T> ema_from(const std::vector<T>& x, size_t s, int p) {
    std::vector<T> out(x.size(), (T)NAN);
    if (p <= 0 || s >= x.size()) return out;
    T alpha = (T)(2.0 / (p + 1.0));
    T prev = x[s];
    out[s] = prev;
    for (size_t i = s + 1; i < x.size(); ++i) {
        prev = alpha * x[i] + ((T)1 - alpha) * prev;
        out[i] = prev;
    }
    return out;
}

template <typename T>
inline std::vector<T> rolling_std_from(const std::vector<T>& x, size_t s0, int p, int ddof = 1) {
    const size_t n = x.size();
    std::vector<T> out(n, (T)NAN);
    if (p <= 0 || s0 >= n) return out;
    const size_t pp = (size_t)p;
    const T denom = (T)(p - ddof);
    if (denom <= (T)0) return out;
    const T inv = (T)1 / (T)p;

    T c = x[s0];
    T s = 0, s2 = 0;

    // 预热段（s0 <= i < s0+p-1）：扩展方差，样本数 = 已有根数，不输出 NaN
    const size_t warm_end = (s0 + pp - 1 < n) ? s0 + pp - 1 : n;
    for (size_t i = s0; i < warm_end; ++i) {
        const T d = x[i] - c;
        s += d;
        s2 += d * d;
        const T cnt = (T)(i - s0 + 1);
        const T dn = cnt - (T)ddof;
        out[i] = (dn > (T)0) ? std::sqrt(std::fmax(s2 - s * s / cnt, (T)0) / dn) : (T)0;
    }
    if (s0 + pp - 1 >= n) return out;

    { const T d = x[s0 + pp - 1] - c; s += d; s2 += d * d; }
    out[s0 + pp - 1] = std::sqrt(std::fmax(s2 - s * s * inv, (T)0) / denom);

    size_t since = 0;
    for (size_t i = s0 + pp; i < n; ++i) {
        if (++since >= pp) {
            c = x[i - pp + 1];
            s = 0; s2 = 0;
            for (size_t j = i - pp + 1; j <= i; ++j) { const T d = x[j] - c; s += d; s2 += d * d; }
            since = 0;
        } else {
            const T dn = x[i] - c;
            const T dold = x[i - pp] - c;
            s += dn - dold;
            s2 += dn * dn - dold * dold;
        }
        out[i] = std::sqrt(std::fmax(s2 - s * s * inv, (T)0) / denom);
    }
    return out;
}

// 解析 "5,10,20" -> {5,10,20}
inline std::vector<int> parse_periods(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        tok.erase(0, tok.find_first_not_of(" \t"));
        tok.erase(tok.find_last_not_of(" \t") + 1);
        if (!tok.empty()) out.push_back(std::stoi(tok));
    }
    return out;
}
