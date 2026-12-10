// RPS 全市场引擎：加载日线 → N日涨幅 → 五套宇宙横截面排名 → 按标的查询。
// 口径对齐 Python hqaiquant/backend/core/{return_cache,rps_series_cache,rps_grouped_cache}.py。
#include "RpsEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "AdjustFactorStore.h"
#include "RpsUniverse.h"
#include "RpsCache.h"
#include "TdxDayLoader.h"
#include "fiv_ts_rps.h"

namespace rps_engine {

struct Engine::Impl {
    std::string root;
    std::string cache_dir;
    std::map<std::string, Result> cache;   // key = kind|group|code|N
    std::map<std::string, int> counts;     // kind -> 标的数量（诊断）
};

namespace {

std::string Key(const std::string& kind, const std::string& group,
                const std::string& code, int n) {
    return kind + "|" + group + "|" + code + "|" + std::to_string(n);
}

// 加载一只标的的收盘（个股后复权、指数不复权）：date(YYYYMMDD) -> close
std::map<int, float> LoadCloses(const std::string& root, const std::string& code, bool hfq) {
    std::map<int, float> out;
    KLineSeries bars;
    if (!tdx_day::LoadByCode(root, code, bars)) return out;
    if (hfq) adjust_factor_store::ApplyAdjustment(bars, 2, code);   // 2 = 后复权
    for (const auto& b : bars) out[(int)b.time] = b.close;
    return out;
}

std::vector<int> UnionDates(const std::vector<std::map<int, float>>& series) {
    std::set<int> all;
    for (const auto& s : series)
        for (const auto& kv : s) all.insert(kv.first);
    return std::vector<int>(all.begin(), all.end());
}

// 计算一套宇宙并把结果写入 cache。
// codes 参与排名的标的；hfq=true 个股后复权，false 板块指数不复权。
void BuildUniverse(Engine::Impl& impl, const std::string& kind, const std::string& group,
                   const std::vector<std::string>& codes, bool hfq) {
    if (codes.empty()) return;

    std::vector<std::map<int, float>> closes;
    closes.reserve(codes.size());
    for (const auto& code : codes) closes.push_back(LoadCloses(impl.root, code, hfq));

    const std::vector<int> days = UnionDates(closes);
    if (days.empty()) return;

    // 涨幅只算一次（原来每档 N 都重算一遍全市场，浪费 10 倍）。
    // per_symbol[s] = 该标的在公共日期轴上的 (day, N档) 涨幅矩阵，无数据行保持 NaN。
    std::vector<std::vector<std::vector<double>>> per_symbol(codes.size());
    for (size_t s = 0; s < codes.size(); ++s) {
        std::vector<float> cl;
        cl.reserve(closes[s].size());
        for (const auto& kv : closes[s]) cl.push_back(kv.second);
        const auto rets = fivts_rps::ComputeReturns(cl);
        auto& ps = per_symbol[s];
        ps.assign(days.size(), std::vector<double>(fivts_rps::kNCount, NAN));
        size_t i = 0;
        for (const auto& kv : closes[s]) {
            const auto it = std::lower_bound(days.begin(), days.end(), kv.first);
            if (it != days.end() && *it == kv.first && i < rets.size())
                ps[(size_t)(it - days.begin())] = rets[i];
            ++i;
        }
    }

    // 每档 N 独立一次横截面排名（Python: for ni in range(N_COUNT)）
    for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
        const int N = fivts_rps::kNList[ni];
        std::vector<std::vector<double>> M(days.size(), std::vector<double>(codes.size(), NAN));
        for (size_t s = 0; s < codes.size(); ++s)
            for (size_t r = 0; r < days.size(); ++r)
                M[r][s] = per_symbol[s][r][(size_t)ni];
        const auto R = fivts_rps::RankRowsPct(M);
        for (size_t s = 0; s < codes.size(); ++s) {
            Result res;
            res.dates = days;
            res.values.resize(days.size());
            for (size_t r = 0; r < days.size(); ++r) res.values[r] = R[r][s];
            res.ok = true;
            impl.cache[Key(kind, group, codes[s], N)] = std::move(res);
        }
    }
    impl.counts[kind] += (int)codes.size();
}

// 把内存里的五套宇宙结果写成 RPS1/GRP1 缓存。
void SaveAllCaches(const std::string& cache_dir, int end_date,
                   const std::map<std::string, Result>& cache) {
    // 横截面三套：每个标的的 10 档序列组装成 (N, date) 矩阵
    static const char* kKindDirs[] = {
        "stock|stocks", "industry_index|industries", "concept_index|concepts"
    };
    int total = 0;
    for (const char* spec : kKindDirs) {
        const std::string ss(spec);
        const size_t bar = ss.find('|');
        const std::string kind = ss.substr(0, bar);
        const std::string prefix = kind + "||";
        // 收集该宇宙的 code 与公共日期
        std::map<std::string, std::vector<int>> code_dates;
        for (const auto& kv : cache) {
            if (kv.first.rfind(prefix, 0) != 0) continue;
            const std::string rest = kv.first.substr(prefix.size());
            const size_t p = rest.find('|');
            if (p == std::string::npos) continue;
            code_dates[rest.substr(0, p)].clear();
        }
        for (const auto& kv : code_dates) {
            const std::string& code = kv.first;
            std::vector<int> dates;
            std::vector<std::vector<float>> by_n(fivts_rps::kNCount);
            bool first = true;
            for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
                const int N = fivts_rps::kNList[ni];
                const auto it = cache.find(Key(kind, "", code, N));
                if (it == cache.end()) continue;
                if (first) { dates = it->second.dates; first = false; }
                by_n[(size_t)ni] = it->second.values;
            }
            if (first) continue;
            if (rps_cache::SaveSeries(cache_dir, kind, code, dates, by_n)) ++total;
        }
    }
    rps_cache::Meta m;
    m.end_date = end_date;
    m.count = total;
    rps_cache::WriteMeta(cache_dir, m);
    printf("[rps] 已缓存 %d 条序列到 %s（覆盖至 %d）\n", total, cache_dir.c_str(), end_date);
}

}  // namespace

Engine::Engine() : impl_(new Impl) {}

Engine& Engine::Instance() {
    static Engine e;
    return e;
}

bool Engine::Build(const std::string& vipdoc_root) {
    if (ready_) return true;

    impl_->cache.clear();
    impl_->counts.clear();
    const std::string cache_dir = rps_cache::CacheDir();

    // ① 优先读本项目自己算好并落盘的缓存（~1.7s）
    //    有效性判据：meta 存在 + 覆盖到 vipdoc 最新交易日（数据更新后自动失效重算）
    int vipdoc_end = 0;
    {
        std::string root = vipdoc_root;
        if (root.empty()) tdx_day::DetectVipdocRoot(root);
        KLineSeries probe;
        if (tdx_day::LoadByCode(root, "sh600000", probe) && !probe.empty())
            vipdoc_end = (int)probe.back().time;
    }
    rps_cache::Meta meta;
    if (rps_cache::ReadMeta(cache_dir, meta) &&
        (vipdoc_end == 0 || meta.end_date >= vipdoc_end)) {
        static const char* kKindDirs[] = {
            "stock|stocks", "industry_index|industries", "concept_index|concepts"
        };
        int loaded = 0;
        for (const char* spec : kKindDirs) {
            const std::string ss(spec);
            const size_t bar = ss.find('|');
            const std::string kind = ss.substr(0, bar);
            const std::string dir = cache_dir + "/" + ss.substr(bar + 1);
            std::vector<std::string> files;
            std::error_code ec;
            for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
                if (ec) break;
                const std::string name = e.path().filename().string();
                if (name.size() > 4 && name.compare(name.size() - 4, 4, ".bin") == 0)
                    files.push_back(name.substr(0, name.size() - 4));
            }
            for (const auto& code : files) {
                for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
                    const int N = fivts_rps::kNList[ni];
                    rps_cache::Series se;
                    if (!rps_cache::LoadSeries(cache_dir, kind, code, N, se)) continue;
                    Result r;
                    r.dates = std::move(se.dates);
                    r.values = std::move(se.values);
                    r.ok = true;
                    impl_->cache[Key(kind, "", code, N)] = std::move(r);
                    ++loaded;
                }
            }
            impl_->counts[kind] = (int)files.size();
        }
        if (loaded > 0) {
            impl_->cache_dir = cache_dir;
            ready_ = true;
            loaded_.store(true);
            just_loaded_.store(true);
            printf("[rps] 从本项目缓存加载 %d 条序列，覆盖至 %d\n", loaded, meta.end_date);
            return true;
        }
    }

    // ② 缓存缺失/过期：从 vipdoc 全市场重算（后台线程执行，不阻塞 UI）
    std::string root = vipdoc_root;
    if (root.empty() && !tdx_day::DetectVipdocRoot(root)) return false;
    impl_->root = root;
    const auto u = rps_universe::LoadAll(root);
    if (u.stocks.empty()) return false;

    BuildUniverse(*impl_, "stock", "", u.stocks, true);
    {
        std::vector<std::string> codes;
        for (const auto& g : u.industry_indexes) codes.push_back(g.index_code);
        BuildUniverse(*impl_, "industry_index", "", codes, false);
    }
    {
        std::vector<std::string> codes;
        for (const auto& g : u.concept_indexes) codes.push_back(g.index_code);
        BuildUniverse(*impl_, "concept_index", "", codes, false);
    }
    for (const auto& g : u.industry_groups)
        BuildUniverse(*impl_, "industry_group", g.name, g.members, true);
    for (const auto& g : u.concept_groups)
        BuildUniverse(*impl_, "concept_group", g.name, g.members, true);

    // ③ 落盘到本项目缓存，下次启动秒开
    SaveAllCaches(cache_dir, vipdoc_end, impl_->cache);

    ready_ = true;
    impl_->cache_dir = cache_dir;
    loaded_.store(true);
    just_loaded_.store(true);
    return true;
}

void Engine::EnsureLoadedAsync(const std::string& vipdoc_root) {
    if (loaded_.load() || loading_.exchange(true)) return;
    std::thread([this, vipdoc_root]() {
        Build(vipdoc_root);
        loading_.store(false);
    }).detach();
}

bool Engine::ConsumeJustLoaded() {
    bool expected = true;
    return just_loaded_.compare_exchange_strong(expected, false);
}

Result Engine::Query(const std::string& code, const std::string& kind,
                     int n, const std::string& group) const {
    const std::string key = Key(kind, group, code, n);
    const auto it = impl_->cache.find(key);
    if (it != impl_->cache.end()) return it->second;

    // 组内缓存懒加载（首次查询某板块成员时才读该文件）
    if (!impl_->cache_dir.empty() && !group.empty() &&
        (kind == "industry_group" || kind == "concept_group")) {
        rps_cache::Series se;
        if (rps_cache::LoadGroup(impl_->cache_dir, kind, group, code, n, se)) {
            Result r;
            r.dates = std::move(se.dates);
            r.values = std::move(se.values);
            r.ok = true;
            impl_->cache[key] = r;
            return impl_->cache[key];
        }
    }
    return Result{};
}

void Engine::Dump(const std::string& code) const {
    printf("[rps] ready=%d root=%s\n", ready_ ? 1 : 0, impl_->root.c_str());
    for (const auto& kv : impl_->counts)
        printf("[rps] %-16s %d 个标的\n", kv.first.c_str(), kv.second);
    for (const char* kind : {"stock", "industry_group", "concept_group"}) {
        const auto r = (std::string(kind) == "stock")
                           ? Query(code, kind, 20)
                           : Query(code, kind, 20, (std::string(kind) == "industry_group") ? "银行" : "通达信88");
        if (!r.ok) continue;
        printf("[rps] %s %s N=20 %zu 日 末值=", kind, code.c_str(), r.dates.size());
        for (size_t i = r.dates.size() > 3 ? r.dates.size() - 3 : 0; i < r.dates.size(); ++i)
            printf("%d:%.2f ", r.dates[i], r.values[i]);
        printf("\n");
    }
}

}  // namespace rps_engine
