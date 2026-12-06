#include "min_cache.h"

#include <algorithm>
#include <cmath>

#include "AdjustFactorStore.h"
#include "min_line.h"
#include "min_parquet.h"
#include "lc5_line.h"
#include "platform/fs_util.h"

namespace min_cache {

namespace {

constexpr size_t kKeepRawSymbols = 3;   // raw_ 最多保留的票数（浏览大量票不撑内存）

// lc1 若出现 09:30（241 口径）折进 09:31；通达信原生 240 时 no-op
void Fold0930(KLineSeries& bars) {
    KLineSeries out;
    out.reserve(bars.size());
    for (size_t i = 0; i < bars.size(); ++i) {
        const int64_t hm  = bars[i].time % 10000;
        const int64_t day = bars[i].time / 10000;
        if (hm == 930 && i + 1 < bars.size()
            && bars[i + 1].time / 10000 == day && bars[i + 1].time % 10000 == 931) {
            Bar& nxt = bars[i + 1];
            nxt.open   = bars[i].open;
            nxt.high   = std::max(bars[i].high, nxt.high);
            nxt.low    = std::min(bars[i].low,  nxt.low);
            nxt.volume += bars[i].volume;
            nxt.amount += bars[i].amount;
            continue;
        }
        out.push_back(bars[i]);
    }
    bars.swap(out);
}

bool StatLc1(const std::string& vipdoc_root, const std::string& code, MinStore::Stamp& out) {
    if (vipdoc_root.empty() || code.size() < 2) return false;
    const std::string mkt  = code.substr(0, 2);
    const std::string path = vipdoc_root + "/" + mkt + "/minline/" + code + ".lc1";
    uint64_t sz = 0, mt = 0;
    if (!plat::FileStat(path, sz, mt)) return false;
    out.size  = sz;
    out.mtime = (int64_t)mt;
    return true;
}

bool StatLc5(const std::string& vipdoc_root, const std::string& code, MinStore::Stamp& out) {
    if (vipdoc_root.empty() || code.size() < 2) return false;
    const std::string mkt  = code.substr(0, 2);
    const std::string path = vipdoc_root + "/" + mkt + "/fzline/" + code + ".lc5";
    uint64_t sz = 0, mt = 0;
    if (!plat::FileStat(path, sz, mt)) return false;
    out.size  = sz;
    out.mtime = (int64_t)mt;
    return true;
}

}  // namespace

bool MinStore::StatStamps(const std::string& vipdoc_root, const std::string& archive_root,
                          const std::string& code, Stamp& a, Stamp& l) const {
    a = Stamp{};
    l = Stamp{};
    bool use_archive = false, has_lc1 = false;
    int64_t a_mtime = 0;
    uint64_t a_size = 0;
    if (!archive_root.empty() &&
        min_parquet::ArchiveSourceStamp(archive_root, code, a_mtime, a_size)) {
        use_archive = true;
        a.mtime = a_mtime;
        a.size  = a_size;
    }
    has_lc1 = StatLc1(vipdoc_root, code, l);
    return use_archive || has_lc1;
}

bool MinStore::LoadRawInt(const std::string& vipdoc_root, const std::string& archive_root,
                          const std::string& code, const Stamp& a, const Stamp& l,
                          KLineSeries& out) {
    out.clear();
    const bool use_archive = (a.mtime != 0 || a.size != 0);
    const bool has_lc1     = (l.mtime != 0 || l.size != 0);
    if (!use_archive && !has_lc1) return false;

    bool ok = false;
    if (use_archive) {
        ok = min_parquet::LoadArchiveMinute(archive_root, code, out);
        ++parse_count;
    }
    if (!ok) {
        if (!has_lc1) return false;
        ok = min_line::LoadLc1(vipdoc_root, code, out);
        ++parse_count;
        return ok;
    }
    if (has_lc1) {
        // 归档全历史 + lc1：重叠区以通达信为准（逐根覆盖），归档之后的新 bar 追加
        KLineSeries tail;
        if (min_line::LoadLc1(vipdoc_root, code, tail)) {
            ++parse_count;
            Fold0930(tail);
            if (!tail.empty()) {
                // 前置补齐：lc1 中早于归档首根的部分插到最前面（指数等历史较短的标的常见）
                if (!out.empty() && tail.front().time < out.front().time) {
                    size_t k = 0;
                    while (k < tail.size() && tail[k].time < out.front().time) ++k;
                    out.insert(out.begin(), tail.begin(), tail.begin() + (ptrdiff_t)k);
                    ++tail_append_count;
                }
                const int64_t first_lc1 = tail.front().time;
                auto it = std::lower_bound(out.begin(), out.end(), first_lc1,
                                           [](const Bar& b, int64_t v) { return b.time < v; });
                size_t i = 0;
                while (it != out.end() && i < tail.size()) {
                    if (it->time == tail[i].time) {
                        // 只在存在"实际差异"时用通达信值覆盖（忽略 float32 精度噪声 ~1e-7）
                        const Bar& a = *it;
                        const Bar& b = tail[i];
                        if (std::fabs(a.open - b.open) > 5e-4f || std::fabs(a.high - b.high) > 5e-4f ||
                            std::fabs(a.low - b.low) > 5e-4f || std::fabs(a.close - b.close) > 5e-4f ||
                            std::fabs(a.volume - b.volume) > 0.5 || std::fabs(a.amount - b.amount) > 1.0) {
                            *it = b;
                        }
                        ++it;
                        ++i;
                    } else if (it->time < tail[i].time) {
                        ++it;
                    } else {
                        ++i;
                    }
                }
                const int64_t last = out.empty() ? 0 : out.back().time;
                while (i < tail.size() && tail[i].time <= last) ++i;
                if (i < tail.size()) {
                    out.insert(out.end(), tail.begin() + (ptrdiff_t)i, tail.end());
                    ++tail_append_count;
                }
            }
        }
    }
    return true;
}

void MinStore::TrimCache(const std::string& keep) {
    order_.erase(std::remove(order_.begin(), order_.end(), keep), order_.end());
    order_.push_back(keep);
    while (order_.size() > kKeepRawSymbols) {
        const std::string victim = order_.front();
        order_.erase(order_.begin());
        if (victim == keep) continue;
        raw_.erase(victim);
        raw_stamp_.erase(victim);
        const std::string prefix = victim + "|";
        for (auto it = done_.begin(); it != done_.end();) {
            if (it->first.compare(0, prefix.size(), prefix) == 0) it = done_.erase(it);
            else ++it;
        }
    }
}

void MinStore::Preload(const std::string& vipdoc_root, const std::string& archive_root,
                       const std::string& code) {
    if (code.size() < 2) return;
    Stamp a, l;
    if (!StatStamps(vipdoc_root, archive_root, code, a, l)) return;
    auto rit = raw_.find(code);
    if (rit != raw_.end()) {
        const auto& st = raw_stamp_[code];
        if (st.first == a && st.second == l) {
            TrimCache(code);
            return;
        }
    }
    KLineSeries raw;
    if (!LoadRawInt(vipdoc_root, archive_root, code, a, l, raw)) return;
    raw_[code] = std::move(raw);
    raw_stamp_[code] = { a, l };
    TrimCache(code);
}

const KLineSeries* MinStore::Get(const std::string& vipdoc_root, const std::string& archive_root,
                                 const std::string& code, int period, int adjust) {
    if (code.size() < 2) return nullptr;

    // 5 分钟基线（无 1 分钟数据时）：直接读 .lc5，15/30/60 由 5 分钟合成。
    // 保留 .lc1 / Arrow 归档原链路；有这些源时仍优先走下面的原始 1 分钟路径。
    if (archive_root.empty() && period >= 5 && period <= 60) {
        Stamp lc5_stamp;
        if (StatLc5(vipdoc_root, code, lc5_stamp)) {
            const std::string lc5_key = code + "|lc5|" + std::to_string(period) + "|" + std::to_string(adjust);
            auto lc5_it = done_.find(lc5_key);
            if (lc5_it != done_.end() && lc5_it->second.a_src == lc5_stamp) {
                ++hit_count;
                return &lc5_it->second.bars;
            }
            KLineSeries raw5;
            if (!lc5_line::LoadLc5(vipdoc_root, code, raw5)) return nullptr;
            ++parse_count;
            KLineSeries bars = (period == 5) ? raw5 : lc5_line::Aggregate5m(raw5, period);
            if (period != 5) ++aggregate_count;
            adjust_factor_store::ApplyAdjustment(bars, adjust, code);
            Entry e;
            e.bars = std::move(bars);
            e.a_src = lc5_stamp;
            e.l_src = Stamp{};
            auto inserted = done_.find(lc5_key);
            if (inserted != done_.end()) inserted->second = std::move(e);
            else inserted = done_.emplace(lc5_key, std::move(e)).first;
            return &inserted->second.bars;
        }
    }

    Stamp a_stamp, l_stamp;
    if (!StatStamps(vipdoc_root, archive_root, code, a_stamp, l_stamp)) return nullptr;

    // 命中：done_ 有且双源都未变 → 直接返回（0 计算）
    const std::string key = code + "|" + std::to_string(period) + "|" + std::to_string(adjust);
    auto it = done_.find(key);
    if (it != done_.end() && it->second.a_src == a_stamp && it->second.l_src == l_stamp) {
        ++hit_count;
        TrimCache(code);
        return &it->second.bars;
    }

    // 原始 1 分钟：每只票只解析一次（任一源变了则重解析）
    auto rit = raw_.find(code);
    const bool raw_valid = (rit != raw_.end()) &&
                           raw_stamp_[code].first == a_stamp &&
                           raw_stamp_[code].second == l_stamp;
    if (!raw_valid) {
        KLineSeries raw;
        if (!LoadRawInt(vipdoc_root, archive_root, code, a_stamp, l_stamp, raw)) return nullptr;
        raw_[code] = std::move(raw);
        raw_stamp_[code] = { a_stamp, l_stamp };
        rit = raw_.find(code);
    }
    TrimCache(code);

    // 合成 + 复权
    KLineSeries bars = (period == 1) ? rit->second : min_line::Aggregate1m(rit->second, period);
    if (period != 1) ++aggregate_count;
    adjust_factor_store::ApplyAdjustment(bars, adjust, code);

    Entry e;
    e.bars  = std::move(bars);
    e.a_src = a_stamp;
    e.l_src = l_stamp;
    auto it2 = done_.find(key);
    if (it2 != done_.end()) {
        it2->second = std::move(e);
    } else {
        it2 = done_.emplace(key, std::move(e)).first;
    }
    return &it2->second.bars;
}

}  // namespace min_cache