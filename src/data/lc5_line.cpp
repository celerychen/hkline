#include "lc5_line.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <vector>

namespace lc5_line {
namespace {

constexpr size_t kRecordBytes = 32;

void CivilFromDays(int days, int& year, int& month, int& day) {
    int z = days - 25567 + 719468;   // 1900-01-01 → 1970-01-01
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const int doe = z - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int y = yoe + era * 400;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = (5 * doy + 2) / 153;
    day = doy - (153 * mp + 2) / 5 + 1;
    month = mp + (mp < 10 ? 3 : -9);
    year = y + (month <= 2 ? 1 : 0);
}

std::string Join2(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (a.back() == '/') return a + b;
    return a + "/" + b;
}

} // namespace

bool LoadLc5(const std::string& vipdoc_root, const std::string& code, KLineSeries& out) {
    if (vipdoc_root.empty() || code.size() < 2) return false;
    const std::string market = code.substr(0, 2);
    const std::string path = Join2(Join2(Join2(vipdoc_root, market), "fzline"), code + ".lc5");
    std::ifstream stream(path, std::ios::binary);
    if (!stream.is_open()) return false;

    stream.seekg(0, std::ios::end);
    const std::streamoff file_size = stream.tellg();
    stream.seekg(0, std::ios::beg);
    if (file_size < (std::streamoff)kRecordBytes) return false;

    std::vector<char> raw((size_t)file_size);
    stream.read(raw.data(), file_size);
    if (!stream) return false;

    KLineSeries bars;
    bars.reserve(raw.size() / kRecordBytes);
    for (size_t i = 0; i + kRecordBytes <= raw.size(); i += kRecordBytes) {
        uint16_t date_days = 0, minute = 0;
        float o = 0.f, h = 0.f, l = 0.f, c = 0.f, amount = 0.f;
        uint32_t volume = 0, reserved = 0;
        std::memcpy(&date_days, raw.data() + i, 2);
        std::memcpy(&minute, raw.data() + i + 2, 2);
        std::memcpy(&o, raw.data() + i + 4, 4);
        std::memcpy(&h, raw.data() + i + 8, 4);
        std::memcpy(&l, raw.data() + i + 12, 4);
        std::memcpy(&c, raw.data() + i + 16, 4);
        std::memcpy(&amount, raw.data() + i + 20, 4);
        std::memcpy(&volume, raw.data() + i + 24, 4);
        std::memcpy(&reserved, raw.data() + i + 28, 4);
        (void)reserved;
        if (date_days == 0 || minute == 0 || o <= 0.f || h <= 0.f || l <= 0.f || c <= 0.f) continue;

        int year = 0, month = 0, day = 0;
        CivilFromDays(date_days, year, month, day);
        if (year < 1990 || year > 2099) continue;

        const int hour = minute / 60;
        const int mins = minute % 60;
        const int hm = hour * 100 + mins;
        Bar bar;
        bar.time = (int64_t)year * 100000000LL + (int64_t)month * 1000000LL +
                   (int64_t)day * 10000LL + hm;
        bar.open = o;
        bar.high = h;
        bar.low = l;
        bar.close = c;
        bar.amount = (double)amount;
        bar.volume = (double)volume;
        bars.push_back(bar);
    }
    if (bars.empty()) return false;
    std::sort(bars.begin(), bars.end(), [](const Bar& a, const Bar& b) { return a.time < b.time; });
    out.swap(bars);
    return true;
}

KLineSeries Aggregate5m(const KLineSeries& raw5m, int target_min) {
    if (target_min <= 5 || raw5m.empty()) return raw5m;
    if (target_min % 5 != 0) return raw5m;
    const int k = target_min / 5;
    KLineSeries out;
    out.reserve(raw5m.size() / (size_t)k + 1);

    const size_t n = raw5m.size();
    size_t i = 0;
    while (i < n) {
        const int64_t day = raw5m[i].time / 10000;
        Bar bar = raw5m[i];
        int taken = 1;
        size_t j = i + 1;
        while (j < n && (raw5m[j].time / 10000) == day && taken < k) {
            if (raw5m[j].high > bar.high) bar.high = raw5m[j].high;
            if (raw5m[j].low < bar.low) bar.low = raw5m[j].low;
            bar.close = raw5m[j].close;
            bar.volume += raw5m[j].volume;
            bar.amount += raw5m[j].amount;
            bar.time = raw5m[j].time;
            ++taken;
            ++j;
        }
        out.push_back(bar);
        i = j;
    }
    return out;
}

} // namespace lc5_line
