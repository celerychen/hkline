#include "CapitalStore.h"

#include <algorithm>
#include <string>

namespace capital_store {
namespace {
Stats g_stats;
std::string g_status = "Mac 股本库待接入";
}

void Initialize(const std::string&, const std::string& gbbq_path) {
    g_stats = Stats{};
    g_stats.gbbq_available = !gbbq_path.empty();
    g_status = g_stats.gbbq_available ? "Mac 股本库待接入（gbbq 路径可用）"
                                      : "Mac 股本库待接入（未找到 gbbq）";
}

bool IsReady() { return false; }
const std::string& StatusMessage() { return g_status; }

const ShareSeries* Find(const std::string&) { return nullptr; }

void FillShares(const std::string&, const std::vector<int64_t>& bar_days,
                std::vector<float>& out_float_shares_wan) {
    out_float_shares_wan.assign(bar_days.size(), 0.f);
}

bool FlushIfDirty() { return true; }
const Stats& GetStats() { return g_stats; }

bool RebuildFromGbbq(GbbqParseReport* report) {
    if (report) report->error = "Mac 股本库尚未接入";
    return false;
}

bool WritePackFile(const std::string&, std::string& error) {
    error = "Mac 股本库尚未接入";
    return false;
}

bool ReadPackFile(const std::string&, std::string& error) {
    error = "Mac 股本库尚未接入";
    return false;
}

std::string GbbqPathFromVipdoc(const std::string& vipdoc_root) {
    if (vipdoc_root.empty()) return {};
    std::string root = vipdoc_root;
    while (!root.empty() && (root.back() == '/' || root.back() == '\\')) root.pop_back();
    const size_t slash = root.find_last_of("/\\");
    if (slash == std::string::npos) return {};
    return root.substr(0, slash) + "/T0002/hq_cache/gbbq";
}

uint32_t ComputeCrc32(const void*, size_t) { return 0; }

} // namespace capital_store
