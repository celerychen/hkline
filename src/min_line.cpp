#include "min_line.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace min_line {

bool LoadLc1(const std::string& vipdoc_root, const std::string& code, KLineSeries& out) {
    out.clear();
    if (code.size() < 2 || vipdoc_root.empty()) return false;
    const std::string mkt  = code.substr(0, 2);
    const std::string path = vipdoc_root + "\\" + mkt + "\\minline\\" + code + ".lc1";

    FILE* fp = fopen(path.c_str(), "rb");
    if (fp == nullptr) return false;
    fseek(fp, 0, SEEK_END);
    const long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size <= 0 || (size % 32) != 0) { fclose(fp); return false; }

    std::vector<uint8_t> buf((size_t)size);
    const size_t read = fread(buf.data(), 1, (size_t)size, fp);
    fclose(fp);
    if (read != (size_t)size) return false;

    const size_t count = (size_t)size / 32;
    out.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        const uint8_t* p = buf.data() + i * 32;
        uint16_t date = 0, minute = 0;
        std::memcpy(&date,   p + 0, 2);
        std::memcpy(&minute, p + 2, 2);
        float o = 0, h = 0, l = 0, c = 0, amount = 0;
        std::memcpy(&o,      p + 4,  4);
        std::memcpy(&h,      p + 8,  4);
        std::memcpy(&l,      p + 12, 4);
        std::memcpy(&c,      p + 16, 4);
        std::memcpy(&amount, p + 20, 4);
        uint32_t volume = 0;
        std::memcpy(&volume, p + 24, 4);

        const int year  = date / 2048 + 2004;
        const int month = date % 2048 / 100;
        const int day   = date % 2048 % 100;
        const int hour  = minute / 60;
        const int mi    = minute % 60;

        Bar bar;
        bar.time   = (int64_t)year * 100000000LL + (int64_t)month * 1000000LL
                   + (int64_t)day * 10000LL + (int64_t)hour * 100LL + mi;
        bar.open   = o;
        bar.high   = h;
        bar.low    = l;
        bar.close  = c;
        bar.volume = (double)volume;
        bar.amount = (double)amount;
        out.push_back(bar);
    }
    return !out.empty();
}

KLineSeries Aggregate1m(const KLineSeries& raw1m, int target_min) {
    if (target_min <= 1 || raw1m.empty()) return raw1m;
    const int k = target_min;                 // 1 分钟 → 每 k 根合成一根
    KLineSeries out;
    out.reserve(raw1m.size() / (size_t)k + 1);

    const size_t n = raw1m.size();
    size_t i = 0;
    while (i < n) {
        const int64_t day = raw1m[i].time / 10000;      // 交易日（YYYYMMDD）
        Bar bar = raw1m[i];                             // open 取组内首根
        int taken = 1;
        size_t j = i + 1;
        while (j < n && (raw1m[j].time / 10000) == day && taken < k) {
            if (raw1m[j].high > bar.high) bar.high = raw1m[j].high;
            if (raw1m[j].low  < bar.low)  bar.low  = raw1m[j].low;
            bar.close  = raw1m[j].close;
            bar.volume += raw1m[j].volume;
            bar.amount += raw1m[j].amount;
            bar.time   = raw1m[j].time;                 // 标签 = 组内最后一根
            ++taken;
            ++j;
        }
        out.push_back(bar);
        i = j;
    }
    return out;
}

}  // namespace min_line
