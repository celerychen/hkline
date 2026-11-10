// 复权因子存储实现：nlohmann/json 解析 adjust_factors.json + 就地调价
#include "AdjustFactorStore.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include "nlohmann/json.hpp"

namespace adjust_factor_store {

// code -> 升序因子表（扁平存储，查表线性扫描；标的数 <= 6000，单次切换足够快）
static std::vector<std::pair<std::string, std::vector<Factor>>> g_store;
static bool g_ready = false;

namespace {

// "YYYY-MM-DD" / "YYYYMMDD" -> YYYYMMDD 整数（与 Bar.time 同格式，便于直接比较）
int ParseDate(const std::string& s) {
    int y = 0, m = 0, d = 0;
    if (s.size() >= 10 && s[4] == '-') {
        y = std::atoi(s.substr(0, 4).c_str());
        m = std::atoi(s.substr(5, 2).c_str());
        d = std::atoi(s.substr(8, 2).c_str());
    } else if (s.size() >= 8) {
        y = std::atoi(s.substr(0, 4).c_str());
        m = std::atoi(s.substr(4, 2).c_str());
        d = std::atoi(s.substr(6, 2).c_str());
    }
    return y * 10000 + m * 100 + d;
}

}  // namespace

void Init(const std::string& json_path) {
    g_store.clear();
    g_ready = false;

    std::ifstream f(json_path, std::ios::binary);
    if (!f) return;

    nlohmann::json doc;
    try {
        f >> doc;
    } catch (...) {
        return;   // 解析失败 -> 退化为不复权
    }

    auto it = doc.find("stocks");
    if (it == doc.end() || !it->is_object()) return;

    for (auto& item : it->items()) {
        const nlohmann::json& entry = item.value();
        auto fit = entry.find("factors");
        if (fit == entry.end() || !fit->is_array()) continue;

        std::vector<Factor> factors;
        factors.reserve(fit->size());
        for (const auto& fr : *fit) {
            auto dit = fr.find("date");
            if (dit == fr.end()) continue;
            Factor fac;
            fac.date = ParseDate(dit->get<std::string>());
            auto fo = fr.find("fore");
            if (fo != fr.end()) fac.fore = fo->get<float>();
            auto ba = fr.find("back");
            if (ba != fr.end()) fac.back = ba->get<float>();
            factors.push_back(fac);
        }
        if (factors.empty()) continue;

        // baostock 已保证按 date 升序（tdx_source.py:296 sort_values）；
        // 仅做一次 O(N) 升序校验，发现逆序才排序（避免不必要的全量排序）。
        bool sorted = true;
        for (size_t i = 1; i < factors.size(); ++i) {
            if (factors[i].date < factors[i - 1].date) { sorted = false; break; }
        }
        if (!sorted) {
            std::sort(factors.begin(), factors.end(),
                      [](const Factor& a, const Factor& b) { return a.date < b.date; });
        }
        g_store.emplace_back(item.key(), std::move(factors));
    }
    g_ready = true;
}

bool Ready() { return g_ready; }

const std::vector<Factor>* GetFactors(const std::string& code) {
    for (auto& kv : g_store)
        if (kv.first == code) return &kv.second;
    return nullptr;
}

bool ApplyAdjustment(KLineSeries& bars, int mode, const std::string& code) {
    if (mode == 0 || bars.empty()) return false;
    const std::vector<Factor>* factors = GetFactors(code);
    if (!factors || factors->empty()) return false;

    const Factor* f = factors->data();
    const size_t  n = factors->size();
    for (Bar& bar : bars) {
        // 日线 time=YYYYMMDD；分钟线 time=YYYYMMDDHHMM → 取日期部分查因子
        const int64_t tt = bar.time;
        const int d = (tt > 100000000LL) ? (int)(tt / 10000LL) : (int)tt;
        // upper_bound：第一个 > d 的位置，减 1 = 最后一个 <= d
        // 手写二分（避免为结构体引入 comparator）
        size_t lo = 0, hi = n;
        while (lo < hi) {
            const size_t mid = lo + (hi - lo) / 2;
            if (f[mid].date > d) hi = mid;
            else                lo = mid + 1;
        }
        // 对齐 apply_adjustment 的 np.clip(idx, 0, len-1)
        const size_t idx = (lo == 0) ? 0 : lo - 1;
        const float factor = (mode == 1) ? f[idx].fore : f[idx].back;   // 前/后复权
        bar.open  *= factor;
        bar.high  *= factor;
        bar.low   *= factor;
        bar.close *= factor;
    }
    return true;
}

}  // namespace adjust_factor_store
