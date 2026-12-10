// RPS 全市场引擎：加载日线 → N日涨幅 → 五套宇宙横截面排名 → 按标的查询。
// 口径对齐 Python hqaiquant/backend/core/{return_cache,rps_series_cache,rps_grouped_cache}.py。
#include "RpsEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "AdjustFactorStore.h"
#include "RpsUniverse.h"
#include "TdxDayLoader.h"
#include "fiv_ts_rps.h"

namespace rps_engine {

struct Engine::Impl {
    std::string root;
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

}  // namespace

Engine::Engine() : impl_(new Impl) {}

Engine& Engine::Instance() {
    static Engine e;
    return e;
}

bool Engine::Build(const std::string& vipdoc_root) {
    if (ready_) return true;

    std::string root = vipdoc_root;
    if (root.empty()) {
        if (!tdx_day::DetectVipdocRoot(root)) return false;
    }
    impl_->root = root;
    impl_->cache.clear();

    // 复权因子：与行情共用同一份（路径推导同 AppState）
    {
        std::string adjust = root;
        const size_t slash = adjust.find_last_of("/\\");
        if (slash != std::string::npos) adjust = adjust.substr(0, slash);
        adjust += "/database/adjust_factors.json";
        // 尝试 exe/cwd 工程根下的 database（由调用方已 Init 过则跳过）
        if (!adjust_factor_store::Ready())
            adjust_factor_store::Init(adjust);
    }

    const auto u = rps_universe::LoadAll(root);

    // 1) 全市场个股（后复权）
    BuildUniverse(*impl_, "stock", "", u.stocks, true);

    // 2) 行业指数 / 3) 概念指数：同宇宙所有 880 指数一起排名（不是逐个自比）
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

    // 4) 行业内个股 / 5) 概念内个股（组内横截面，后复权）
    for (const auto& g : u.industry_groups)
        BuildUniverse(*impl_, "industry_group", g.name, g.members, true);
    for (const auto& g : u.concept_groups)
        BuildUniverse(*impl_, "concept_group", g.name, g.members, true);

    ready_ = !u.stocks.empty();
    loaded_.store(ready_);
    just_loaded_.store(ready_);
    return ready_;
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
    const auto it = impl_->cache.find(Key(kind, group, code, n));
    return it == impl_->cache.end() ? Result{} : it->second;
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
