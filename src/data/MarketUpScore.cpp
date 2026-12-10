// MarketUpScore 实现：离线算全市场上涨得分比例，落盘 MSC1 v3。
#include "MarketUpScore.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>

#include "RpsUniverse.h"
#include "TdxDayLoader.h"
#include "nlohmann/json.hpp"

namespace market_up_score {

namespace {

constexpr char kMagic[] = "MSC1";
constexpr uint32_t kVersion = 3;

// —— 后复权因子（对齐 Python tdx_source.apply_adjustment） ——
// Python 用 double 因子、价格×因子后 round(4)。公共 AdjustFactorStore 用 float
// 且不 round（为 K 线显示服务），与本指标口径不同，故此处独立读取，互不干扰。
struct FacEntry { int date; double back; };
using FacTable = std::vector<FacEntry>;   // 按 date 升序

// code -> 因子表。仅加载本指标所需标的，避免解析整个 json 的额外结构。
class FactorStore {
public:
    void Init(const std::string& json_path) {
        std::ifstream f(json_path, std::ios::binary);
        if (!f) return;
        nlohmann::json doc;
        try { f >> doc; } catch (...) { return; }
        auto it = doc.find("stocks");
        if (it == doc.end() || !it->is_object()) return;
        for (auto& item : it->items()) {
            auto fit = item.value().find("factors");
            if (fit == item.value().end() || !fit->is_array()) continue;
            FacTable table;
            for (const auto& fr : *fit) {
                auto d = fr.find("date");
                auto b = fr.find("back");
                if (d == fr.end() || b == fr.end()) continue;
                const std::string s = d->get<std::string>();
                int date = 0;
                if (s.size() >= 10)   date = std::atoi(s.substr(0, 4).c_str()) * 10000
                                          + std::atoi(s.substr(5, 2).c_str()) * 100
                                          + std::atoi(s.substr(8, 2).c_str());
                else if (s.size() >= 8) date = std::atoi(s.c_str());
                table.push_back({date, b->get<double>()});
            }
            if (!table.empty()) store_.emplace(item.key(), std::move(table));
        }
    }

    // 返回 bar.date 对应的后复权因子；无该代码返回 1.0（不复权）。
    double BackAt(const std::string& code, int date) const {
        const auto it = store_.find(code);
        if (it == store_.end()) return 1.0;
        const FacTable& t = it->second;
        size_t lo = 0, hi = t.size();
        while (lo < hi) {
            const size_t mid = lo + (hi - lo) / 2;
            if (t[mid].date > date) hi = mid; else lo = mid + 1;
        }
        if (lo == 0) return 1.0;
        return t[lo - 1].back;
    }

private:
    std::map<std::string, FacTable> store_;
};

// 单日聚合的累加器（Python market_upscore._aggregate_day 的对应物）。
struct DayAcc {
    double up_sum = 0.0;     // 上涨票幅度分之和
    double down_sum = 0.0;   // 下跌票幅度分之和（恒取正幅度）
    int up_count = 0;
    int down_count = 0;
    int n_valid = 0;         // 当日有前收的票数（含平盘）
};

// 幅度分：|pct|<0.1 → 0；否则 min(floor(|pct|)+1, 10)，涨跌对称取正幅度。
// pct 为百分数（ret1×100），与 Python upscore_from_pct 完全一致。
double ScoreOf(double pct) {
    const double mag = std::fabs(pct);
    if (mag < 0.1) return 0.0;
    return std::min(std::floor(mag) + 1.0, 10.0);
}

std::string ResolveRoot(const std::string& given) {
    if (!given.empty()) return given;
    std::string root;
    tdx_day::DetectVipdocRoot(root);
    return root;
}

bool WriteCache(const std::string& file, const Series& s) {
    if (s.dates.empty()) return false;
    const size_t rows = s.dates.size();
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(file).parent_path(), ec);
    const std::string tmp = file + ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    const uint32_t head[3] = {
        0, kVersion, (uint32_t)rows
    };
    std::memcpy((void*)head, kMagic, 4);   // magic 4s
    out.write((const char*)head, sizeof(head));

    // 各列均 float32/int32，按 Python 缓存布局顺序落盘。
    for (int d : s.dates)            out.write((const char*)&d, 4);
    for (float v : s.up_sum)         out.write((const char*)&v, 4);
    for (float v : s.down_sum)       out.write((const char*)&v, 4);
    for (int v : s.up_count)         out.write((const char*)&v, 4);
    for (int v : s.down_count)       out.write((const char*)&v, 4);
    for (int v : s.n_valid)          out.write((const char*)&v, 4);
    for (float v : s.score_ratio)    out.write((const char*)&v, 4);
    for (float v : s.count_ratio)    out.write((const char*)&v, 4);
    out.close();
    if (!out.good()) return false;
    std::filesystem::rename(tmp, file, ec);
    return !ec;
}

}  // namespace

std::string CacheDir() {
    if (const char* p = std::getenv("KLINE_MARKET_CACHE")) return p;
    if (const char* cwd = std::getenv("PWD")) {
        const std::string dir = std::string(cwd) + "/database/market_cache";
        std::error_code ec;
        if (std::filesystem::exists(dir, ec)) return dir;
    }
    return "database/market_cache";
}

std::string CacheFile() {
    return CacheDir() + "/upscore.bin";
}

bool Build(const std::string& vipdoc_root, const std::string& adjust_json_path) {
    const std::string root = ResolveRoot(vipdoc_root);
    if (root.empty()) {
        printf("[upscore] vipdoc 根目录未找到\n");
        return false;
    }
    FactorStore factors;
    if (!adjust_json_path.empty()) factors.Init(adjust_json_path);

    const auto universe = rps_universe::LoadAll(root);
    if (universe.stocks.empty()) {
        printf("[upscore] 未扫描到个股\n");
        return false;
    }

    // date(YYYYMMDD) -> 当日聚合。逐票算 ret1 后累加，避免存下全市场收益矩阵。
    std::map<int, DayAcc> by_day;
    size_t used = 0;
    for (const auto& code : universe.stocks) {
        KLineSeries bars;
        if (!tdx_day::LoadByCode(root, code, bars) || bars.size() < 2) continue;

        // Python tdx_source.apply_adjustment：hfq = round(bfq × back, 4)。
        // 逐 bar 取因子并 round 到 4 位小数（对齐 pandas .round(4)）。
        std::vector<double> hfq;
        hfq.reserve(bars.size());
        for (const auto& bar : bars) {
            const double f = factors.BackAt(code, (int)bar.time);
            const double v = (double)bar.close * f;
            hfq.push_back(std::round(v * 10000.0) / 10000.0);
        }

        for (size_t i = 1; i < hfq.size(); ++i) {
            if (hfq[i - 1] == 0.0 || hfq[i] == 0.0) continue;
            // Python return_cache: ret1 = (hfq[t]/hfq[t-1]-1) 存 float32，再 ×100。
            const double ret1 = (double)(float)(hfq[i] / hfq[i - 1] - 1.0);
            const double pct = ret1 * 100.0;
            const double score = ScoreOf(pct);
            DayAcc& acc = by_day[(int)bars[i].time];
            ++acc.n_valid;
            if (pct > 0.0)      { acc.up_sum += score;   ++acc.up_count; }
            else if (pct < 0.0) { acc.down_sum += score; ++acc.down_count; }
        }
        ++used;
    }
    if (by_day.empty()) {
        printf("[upscore] 无有效交易日\n");
        return false;
    }

    Series s;
    s.ok = true;
    s.dates.reserve(by_day.size());
    s.up_sum.reserve(by_day.size());
    s.down_sum.reserve(by_day.size());
    s.up_count.reserve(by_day.size());
    s.down_count.reserve(by_day.size());
    s.n_valid.reserve(by_day.size());
    s.score_ratio.reserve(by_day.size());
    s.count_ratio.reserve(by_day.size());
    for (const auto& kv : by_day) {
        const DayAcc& a = kv.second;
        const double total = a.up_sum + a.down_sum;
        s.dates.push_back(kv.first);
        s.up_sum.push_back((float)a.up_sum);
        s.down_sum.push_back((float)a.down_sum);
        s.up_count.push_back(a.up_count);
        s.down_count.push_back(a.down_count);
        s.n_valid.push_back(a.n_valid);
        s.score_ratio.push_back(total > 0.0 ? (float)(a.up_sum / total) : NaNf());
        s.count_ratio.push_back(a.n_valid > 0 ? (float)((double)a.up_count / a.n_valid) : NaNf());
    }

    const std::string file = CacheFile();
    if (!WriteCache(file, s)) {
        printf("[upscore] 写缓存失败: %s\n", file.c_str());
        return false;
    }
    printf("[upscore] 已缓存 %zu 个交易日（%zu 只个股），覆盖 %d-%d → %s\n",
           s.dates.size(), used, s.dates.front(), s.dates.back(), file.c_str());
    return true;
}

bool Load(Series& out) {
    out = Series{};
    const std::string file = CacheFile();
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;

    char head[12];
    in.read(head, sizeof(head));
    uint32_t version = 0, rows = 0;
    std::memcpy(&version, head + 4, 4);
    std::memcpy(&rows, head + 8, 4);
    if (std::memcmp(head, kMagic, 4) != 0 || version != kVersion || rows == 0) return false;

    out.dates.resize(rows);
    out.up_sum.resize(rows);
    out.down_sum.resize(rows);
    out.up_count.resize(rows);
    out.down_count.resize(rows);
    out.n_valid.resize(rows);
    out.score_ratio.resize(rows);
    out.count_ratio.resize(rows);
    in.read((char*)out.dates.data(),         4 * rows);
    in.read((char*)out.up_sum.data(),        4 * rows);
    in.read((char*)out.down_sum.data(),      4 * rows);
    in.read((char*)out.up_count.data(),      4 * rows);
    in.read((char*)out.down_count.data(),    4 * rows);
    in.read((char*)out.n_valid.data(),       4 * rows);
    in.read((char*)out.score_ratio.data(),   4 * rows);
    in.read((char*)out.count_ratio.data(),   4 * rows);
    if (!in) { out = Series{}; return false; }
    out.ok = true;
    return true;
}

bool CacheCovers(int vipdoc_end) {
    if (vipdoc_end <= 0) return false;
    Series s;
    if (!Load(s) || s.dates.empty()) return false;
    return s.dates.back() >= vipdoc_end;
}

void Probe() {
    Series s;
    if (!Load(s)) {
        printf("[upscore-probe] 缓存不存在或格式不符: %s\n", CacheFile().c_str());
        return;
    }
    printf("[upscore-probe] rows=%zu 覆盖 %d-%d\n",
           s.dates.size(), s.dates.front(), s.dates.back());
    const size_t begin = s.dates.size() > 5 ? s.dates.size() - 5 : 0;
    for (size_t i = begin; i < s.dates.size(); ++i) {
        printf("[upscore-probe] %d up=%d/%d down=%d count_ratio=%.6f score_ratio=%.6f\n",
               s.dates[i], s.up_count[i], s.n_valid[i], s.down_count[i],
               s.count_ratio[i], s.score_ratio[i]);
    }
}

}  // namespace market_up_score
