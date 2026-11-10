#include "kline_agg.h"

#include <algorithm>

namespace kline_agg {

// Howard Hinnant days_from_civil（公历 → 自 epoch 天数，不依赖时区）
static int64_t days_from_civil(int y, int m, int d) {
    y -= (m <= 2);
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return (int64_t)era * 146097LL + (int64_t)doe - 719468LL;
}

// 周期分组键：同键的日线聚合成一根周期线
static int64_t period_key(int64_t ymd, Period p) {
    const int y = (int)(ymd / 10000);
    const int m = (int)((ymd / 100) % 100);
    const int d = (int)(ymd % 100);
    switch (p) {
        case Period::Week: {
            const int64_t days = days_from_civil(y, m, d);
            const int64_t wd = ((days + 3) % 7 + 7) % 7;   // ISO：周一=0（1970-01-01 为周四）
            return days - wd;                              // 该周"周一"的天数，作周唯一键
        }
        case Period::Month:   return (int64_t)y * 100 + m;
        case Period::Quarter: return (int64_t)y * 4 + (m - 1) / 3;
        case Period::Year:    return y;
        default:              return 0;
    }
}

KLineSeries Aggregate(const KLineSeries& daily, Period period) {
    if (daily.empty() || period == Period::Day) return daily;

    KLineSeries out;
    size_t i = 0;
    while (i < daily.size()) {
        const int64_t key = period_key(daily[i].time, period);
        Bar bar = daily[i];               // open 取首日；high/low/close/量额按组内累计
        size_t j = i + 1;
        while (j < daily.size() && period_key(daily[j].time, period) == key) {
            if (daily[j].high > bar.high) bar.high = daily[j].high;
            if (daily[j].low < bar.low)   bar.low  = daily[j].low;
            bar.close  = daily[j].close;
            bar.volume += daily[j].volume;
            bar.amount += daily[j].amount;
            bar.time   = daily[j].time;   // 标签 = 组内最后一个实际交易日
            ++j;
        }
        out.push_back(bar);
        i = j;
    }
    return out;   // 空组天然不存在（按键连续扫描，无交易日则键不存在）
}

bool PeriodOfIndex(int period_index, Period& out) {
    // 周期按钮已加「1分钟」，故日线及以上索引后移一位：5=日 6=周 7=月 8=季 9=年
    switch (period_index) {
        case 5: out = Period::Day;     return true;
        case 6: out = Period::Week;    return true;
        case 7: out = Period::Month;   return true;
        case 8: out = Period::Quarter; return true;
        case 9: out = Period::Year;    return true;
        default: return false;
    }
}

}  // namespace kline_agg
