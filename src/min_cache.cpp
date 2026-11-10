#include "min_cache.h"

#include "AdjustFactorStore.h"
#include "min_line.h"
#include "platform/fs_util.h"

namespace min_cache {

const KLineSeries* MinStore::Get(const std::string& vipdoc_root, const std::string& code,
                                 int period, int adjust) {
    if (code.size() < 2 || vipdoc_root.empty()) return nullptr;
    const std::string mkt  = code.substr(0, 2);
    const std::string path = vipdoc_root + "\\" + mkt + "\\minline\\" + code + ".lc1";

    // 源戳（用于缓存失效判断）
    uint64_t size = 0, mtime_u = 0;
    if (!plat::FileStat(path, size, mtime_u)) return nullptr;
    const int64_t mtime = (int64_t)mtime_u;

    // 命中：done_ 有且源未变 → 直接返回（0 计算）
    const std::string key = code + "|" + std::to_string(period) + "|" + std::to_string(adjust);
    auto it = done_.find(key);
    if (it != done_.end() && it->second.src_mtime == mtime && it->second.src_size == size) {
        ++hit_count;
        return &it->second.bars;
    }

    // 原始 1 分钟：每只票只解析一次（源变了则重解析）
    auto rit = raw_.find(code);
    const bool raw_valid = (rit != raw_.end()) &&
                           (raw_stamp_[code].first == mtime) &&
                           (raw_stamp_[code].second == size);
    if (!raw_valid) {
        KLineSeries raw;
        if (!min_line::LoadLc1(vipdoc_root, code, raw)) return nullptr;
        ++parse_count;
        raw_[code] = std::move(raw);
        raw_stamp_[code] = { mtime, size };
        rit = raw_.find(code);
    }

    // 合成 + 复权
    KLineSeries bars = (period == 1) ? rit->second : min_line::Aggregate1m(rit->second, period);
    if (period != 1) ++aggregate_count;
    adjust_factor_store::ApplyAdjustment(bars, adjust, code);

    Entry e;
    e.bars = std::move(bars);
    e.src_mtime = mtime;
    e.src_size  = size;
    auto it2 = done_.find(key);
    if (it2 != done_.end()) {
        it2->second = std::move(e);
    } else {
        it2 = done_.emplace(key, std::move(e)).first;
    }
    return &it2->second.bars;
}

}  // namespace min_cache
