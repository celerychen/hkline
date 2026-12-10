// RPS 全市场引擎：离线计算 → 落盘缓存 → 按标的按需查询。
#include "RpsEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <thread>

#include "AdjustFactorStore.h"
#include "RpsUniverse.h"
#include "RpsCache.h"
#include "TdxDayLoader.h"
#include "fiv_ts_rps.h"

namespace rps_engine {

// 结构化缓存键：取代原先 "kind|group|code|N" 字符串及其反复 substr 解析。
struct SeriesKey {
    std::string kind;
    std::string group;
    std::string code;
    int n = 0;

    bool operator<(const SeriesKey& other) const {
        if (kind  != other.kind)  return kind  < other.kind;
        if (group != other.group) return group < other.group;
        if (code  != other.code)  return code  < other.code;
        return n < other.n;
    }
};

// 三套横截面宇宙集中一处定义，缓存校验与落盘共用。
static const char* kCrossSections[] = { "stock", "industry_index", "concept_index" };
// 两套组内宇宙：每只个股只与同板块成员排名。
static const char* kGroups[] = { "industry_group", "concept_group" };

struct Engine::Impl {
    std::string root;
    std::string cache_dir;
    std::map<SeriesKey, Result> cache;   // 按需读盘后驻留的序列
    std::map<std::string, int> counts;   // kind -> 标的数量（诊断）

    // 组内宇宙重算时按板块暂存 (成员, 日期轴, 各档 RPS)，随后写 GRP1。
    struct GroupData {
        std::vector<std::string> members;
        std::vector<int> dates;
        std::vector<std::vector<std::vector<float>>> by_n;
    };
    std::map<std::string, GroupData> groups;   // key = kind + "|" + 板块名
};

namespace {

SeriesKey MakeKey(const std::string& kind, const std::string& group,
                  const std::string& code, int n) {
    return SeriesKey{kind, group, code, n};
}

int NIndex(int n) {
    for (int k = 0; k < fivts_rps::kNCount; ++k)
        if (fivts_rps::kNList[k] == n) return k;
    return -1;
}

std::string ResolveRoot(const std::string& given) {
    if (!given.empty()) return given;
    std::string root;
    tdx_day::DetectVipdocRoot(root);
    return root;
}

// 用一只票的日线末尾探测 vipdoc 数据覆盖到的最新交易日。
int ProbeVipdocEnd(const std::string& root) {
    KLineSeries probe;
    if (tdx_day::LoadByCode(root, "sh600000", probe) && !probe.empty())
        return (int)probe.back().time;
    return 0;
}

// 个股后复权、指数不复权：date(YYYYMMDD) -> close。
std::map<int, float> LoadCloseSeries(const std::string& root,
                                     const std::string& code, bool hfq) {
    std::map<int, float> out;
    KLineSeries bars;
    if (!tdx_day::LoadByCode(root, code, bars)) return out;
    if (hfq) adjust_factor_store::ApplyAdjustment(bars, 2, code);   // 2 = 后复权
    for (const auto& bar : bars) out[(int)bar.time] = bar.close;
    return out;
}

std::vector<int> CollectAllDates(const std::vector<std::map<int, float>>& series) {
    std::set<int> all;
    for (const auto& s : series)
        for (const auto& kv : s) all.insert(kv.first);
    return std::vector<int>(all.begin(), all.end());
}

// 计算一套宇宙并写入内存 cache。codes 为参与排名的标的；
// hfq=true 个股后复权，false 板块指数不复权。
void BuildUniverse(Engine::Impl& impl, const std::string& kind,
                   const std::string& group,
                   const std::vector<std::string>& codes, bool hfq) {
    if (codes.empty()) return;

    std::vector<std::map<int, float>> closes;
    closes.reserve(codes.size());
    for (const auto& code : codes)
        closes.push_back(LoadCloseSeries(impl.root, code, hfq));

    const std::vector<int> days = CollectAllDates(closes);
    if (days.empty()) return;

    // 涨幅只算一次，按 (标的, 档位) 存到公共日期轴上，无数据保持 NaN。
    std::vector<std::vector<std::vector<double>>> returns_by_symbol(codes.size());
    for (size_t s = 0; s < codes.size(); ++s) {
        std::vector<float> cl;
        cl.reserve(closes[s].size());
        for (const auto& kv : closes[s]) cl.push_back(kv.second);
        const auto returns_matrix = fivts_rps::ComputeReturns(cl);
        auto& per_symbol = returns_by_symbol[s];
        per_symbol.assign(days.size(), std::vector<double>(fivts_rps::kNCount, NAN));
        size_t i = 0;
        for (const auto& kv : closes[s]) {
            const auto it = std::lower_bound(days.begin(), days.end(), kv.first);
            if (it != days.end() && *it == kv.first && i < returns_matrix.size())
                per_symbol[(size_t)(it - days.begin())] = returns_matrix[i];
            ++i;
        }
    }

    // 组内宇宙需要按 (成员, 日期) 组织成 GRP1，先暂存一份原始排名结果。
    Engine::Impl::GroupData* group_data = nullptr;
    if (!group.empty()) {
        group_data = &impl.groups[kind + "|" + group];
        group_data->members = codes;
        group_data->dates = days;
        group_data->by_n.assign(fivts_rps::kNCount,
                                std::vector<std::vector<float>>(
                                    codes.size(), std::vector<float>(days.size(), NAN)));
    }

    // 每档 N 独立做一次横截面排名（Python: for ni in range(N_COUNT)）。
    for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
        const int n = fivts_rps::kNList[ni];
        std::vector<std::vector<double>> matrix(days.size(),
                                                std::vector<double>(codes.size(), NAN));
        for (size_t s = 0; s < codes.size(); ++s)
            for (size_t r = 0; r < days.size(); ++r)
                matrix[r][s] = returns_by_symbol[s][r][(size_t)ni];
        const auto ranked = fivts_rps::RankRowsPct(matrix);
        for (size_t s = 0; s < codes.size(); ++s) {
            Result result;
            result.dates = days;
            result.values.resize(days.size());
            for (size_t r = 0; r < days.size(); ++r)
                result.values[r] = ranked[r][s];
            result.ok = true;
            if (group_data) group_data->by_n[(size_t)ni][s] = result.values;
            impl.cache[MakeKey(kind, group, codes[s], n)] = std::move(result);
        }
    }
    impl.counts[kind] += (int)codes.size();
}

// 三套横截面落盘为 RPS1，两套组内落盘为 GRP1。
void SaveAllCaches(Engine::Impl& impl, const std::string& cache_dir, int end_date) {
    int total = 0;
    for (const char* kind : kCrossSections) {
        std::map<std::string, int> codes;
        for (const auto& kv : impl.cache)
            if (kv.first.kind == kind && kv.first.group.empty())
                codes[kv.first.code] = 0;

        for (const auto& entry : codes) {
            const std::string& code = entry.first;
            std::vector<int> dates;
            std::vector<std::vector<float>> by_n(fivts_rps::kNCount);
            bool first = true;
            for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
                const auto it = impl.cache.find(MakeKey(kind, "", code, fivts_rps::kNList[ni]));
                if (it == impl.cache.end()) continue;
                if (first) { dates = it->second.dates; first = false; }
                by_n[(size_t)ni] = it->second.values;
            }
            if (first) continue;
            if (rps_cache::SaveSeries(cache_dir, kind, code, dates, by_n)) ++total;
        }
    }
    int group_files = 0;
    for (const auto& entry : impl.groups) {
        const Engine::Impl::GroupData& data = entry.second;
        if (data.members.empty() || data.dates.empty()) continue;
        const size_t bar = entry.first.find('|');
        const std::string kind = entry.first.substr(0, bar);
        const std::string name = entry.first.substr(bar + 1);
        if (rps_cache::SaveGroup(cache_dir, kind, name, data.members,
                                 data.dates, data.by_n)) {
            ++group_files;
            total += (int)data.members.size();
        }
    }
    rps_cache::Meta meta;
    meta.end_date = end_date;
    meta.count = total;
    rps_cache::WriteMeta(cache_dir, meta);
    printf("[rps] 已缓存 %d 条序列（含 %d 个板块组）到 %s，覆盖至 %d\n",
           total, group_files, cache_dir.c_str(), end_date);
}

int CountBinFiles(const std::string& dir) {
    int count = 0;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        const std::string name = entry.path().filename().string();
        if (name.size() > 4 && name.compare(name.size() - 4, 4, ".bin") == 0)
            ++count;
    }
    return count;
}

// 缓存有效时只做校验并统计文件数，不读任何序列内容。
bool TryUseCache(Engine::Impl& impl, const std::string& cache_dir, int vipdoc_end) {
    rps_cache::Meta meta;
    if (!rps_cache::ReadMeta(cache_dir, meta)) return false;
    if (meta.count <= 0) return false;
    if (vipdoc_end != 0 && meta.end_date < vipdoc_end) return false;

    for (const char* kind : kCrossSections) {
        const int count = CountBinFiles(cache_dir + "/" + rps_cache::SubDir(kind));
        if (count == 0) return false;
        impl.counts[kind] = count;
    }
    // 组内宇宙缺一不可：缺任一目录就重算，避免组内查询恒空。
    for (const char* kind : kGroups) {
        const int count = CountBinFiles(cache_dir + "/" + rps_cache::SubDir(kind));
        if (count == 0) return false;
        impl.counts[kind] = count;
    }
    impl.cache_dir = cache_dir;
    return true;
}

// 缓存缺失/过期：从 vipdoc 全市场重算五套宇宙并落盘。
bool RebuildFromVipdoc(Engine::Impl& impl, const std::string& root,
                       const std::string& cache_dir, int vipdoc_end) {
    if (root.empty()) return false;
    impl.root = root;
    const auto universe = rps_universe::LoadAll(root);
    if (universe.stocks.empty()) return false;

    BuildUniverse(impl, "stock", "", universe.stocks, true);

    std::vector<std::string> index_codes;
    for (const auto& g : universe.industry_indexes) index_codes.push_back(g.index_code);
    BuildUniverse(impl, "industry_index", "", index_codes, false);
    index_codes.clear();
    for (const auto& g : universe.concept_indexes) index_codes.push_back(g.index_code);
    BuildUniverse(impl, "concept_index", "", index_codes, false);

    for (const auto& g : universe.industry_groups)
        BuildUniverse(impl, "industry_group", g.name, g.members, true);
    for (const auto& g : universe.concept_groups)
        BuildUniverse(impl, "concept_group", g.name, g.members, true);

    SaveAllCaches(impl, cache_dir, vipdoc_end);
    return true;
}

}  // namespace

Engine::Engine() : impl_(new Impl) {}

Engine& Engine::Instance() {
    static Engine engine;
    return engine;
}

bool Engine::Build(const std::string& vipdoc_root) {
    if (ready_.load()) return true;

    impl_->cache.clear();
    impl_->counts.clear();
    const std::string root = ResolveRoot(vipdoc_root);
    const std::string cache_dir = rps_cache::CacheDir();
    const int vipdoc_end = ProbeVipdocEnd(root);

    // ① 缓存有效：仅校验，不预加载。查询时按标的读单个文件。
    if (TryUseCache(*impl_, cache_dir, vipdoc_end)) {
        ready_.store(true);
        loaded_.store(true);
        just_loaded_.store(true);   // 触发 UI 重绘一次，让副图取得数据
        printf("[rps] 缓存有效（覆盖至 %d），按需加载：启动不读盘\n", vipdoc_end);
        return true;
    }

    // ② 缓存缺失/过期：全市场重算并落盘（UI 下由后台线程执行）。
    if (!RebuildFromVipdoc(*impl_, root, cache_dir, vipdoc_end)) return false;
    impl_->cache_dir = cache_dir;
    ready_.store(true);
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
                     int n, const std::string& group) {
    const SeriesKey key = MakeKey(kind, group, code, n);
    const auto cached = impl_->cache.find(key);
    if (cached != impl_->cache.end()) return cached->second;
    if (impl_->cache_dir.empty() || NIndex(n) < 0) return Result{};

    Result result;
    if (kind == "industry_group" || kind == "concept_group") {
        rps_cache::Series series;
        if (!rps_cache::LoadGroup(impl_->cache_dir, kind, group, code, n, series))
            return Result{};
        result.dates = std::move(series.dates);
        result.values = std::move(series.values);
        result.ok = true;
        impl_->cache[key] = result;
        return result;
    }

    std::vector<int> dates;
    std::vector<std::vector<float>> by_n;
    if (!rps_cache::LoadSeriesAll(impl_->cache_dir, kind, code, dates, by_n))
        return Result{};

    // 一次读盘即缓存全部档位，后续同标的的其它 N 直接命中内存。
    for (int k = 0; k < fivts_rps::kNCount; ++k) {
        Result series;
        series.dates = dates;
        series.values = by_n[(size_t)k];
        series.ok = true;
        impl_->cache[MakeKey(kind, group, code, fivts_rps::kNList[k])] = std::move(series);
    }
    const auto hit = impl_->cache.find(key);
    return hit == impl_->cache.end() ? Result{} : hit->second;
}

std::string Engine::FindGroup(const std::string& code, const std::string& kind) {
    if (impl_->cache_dir.empty()) return "";
    const std::string dir = impl_->cache_dir + "/" + rps_cache::SubDir(kind);
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        std::string name = entry.path().filename().string();
        if (name.size() <= 4 || name.compare(name.size() - 4, 4, ".bin") != 0) continue;
        name.resize(name.size() - 4);
        std::vector<std::string> members;
        if (!rps_cache::LoadGroupMembers(impl_->cache_dir, kind, name, members)) continue;
        if (std::find(members.begin(), members.end(), code) != members.end())
            return name;
    }
    return "";
}

void Engine::Dump(const std::string& code) {
    printf("[rps] ready=%d root=%s\n", ready_.load() ? 1 : 0, impl_->root.c_str());
    for (const auto& kv : impl_->counts)
        printf("[rps] %-16s %d 个标的\n", kv.first.c_str(), kv.second);
    const Result stock = Query(code, "stock", 20);
    if (stock.ok) {
        printf("[rps] stock %s N=20 %zu 日 末值=", code.c_str(), stock.dates.size());
        for (size_t i = stock.dates.size() > 3 ? stock.dates.size() - 3 : 0;
             i < stock.dates.size(); ++i)
            printf("%d:%.2f ", stock.dates[i], stock.values[i]);
        printf("\n");
    }
    // 组内宇宙：找到该股票所属的第一个行业 / 概念板块。
    for (const char* kind : kGroups) {
        const std::string dir = impl_->cache_dir + "/" + rps_cache::SubDir(kind);
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (ec) break;
            std::string name = entry.path().filename().string();
            if (name.size() <= 4 || name.compare(name.size() - 4, 4, ".bin") != 0) continue;
            name.resize(name.size() - 4);
            std::vector<std::string> members;
            if (!rps_cache::LoadGroupMembers(impl_->cache_dir, kind, name, members)) continue;
            if (std::find(members.begin(), members.end(), code) == members.end()) continue;
            const Result r = Query(code, kind, 20, name);
            if (!r.ok) break;
            printf("[rps] %s[%s] %s N=20 %zu 日 末值=", kind, name.c_str(),
                   code.c_str(), r.dates.size());
            for (size_t i = r.dates.size() > 3 ? r.dates.size() - 3 : 0;
                 i < r.dates.size(); ++i)
                printf("%d:%.2f ", r.dates[i], r.values[i]);
            printf("\n");
            break;
        }
    }
}

}  // namespace rps_engine
