#include "chan_common.h"
#include <cstdio>

namespace chan {

// Howard Hinnant days_from_civil：公历日期 -> 自 epoch 天数（不依赖时区）
static int64_t days_from_civil(int y, int m, int d) {
    y -= (m <= 2);
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return (int64_t)era * 146097LL + (int64_t)doe - 719468LL;
}

void CTime::set_timestamp() {
    int h = hour, mi = minute;
    if (hour == 0 && minute == 0 && auto_flag) { h = 23; mi = 59; }
    ts = (double)(days_from_civil(year, month, day) * 86400LL + (int64_t)h * 3600 + (int64_t)mi * 60 + second);
}

std::string CTime::to_str() const {
    char buf[32];
    if (hour == 0 && minute == 0)
        std::snprintf(buf, sizeof(buf), "%04d/%02d/%02d", year, month, day);
    else
        std::snprintf(buf, sizeof(buf), "%04d/%02d/%02d %02d:%02d", year, month, day, hour, minute);
    return std::string(buf);
}

std::string CTime::to_date_str(const std::string& splt) const {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d%s%02d%s%02d", year, splt.c_str(), month, splt.c_str(), day);
    return std::string(buf);
}

CTime CTime::to_date() const {
    return CTime(year, month, day, 0, 0, 0, false);
}

void check_kltype_order(const std::vector<KLType>& lst) {
    if (lst.empty()) return;
    int last = (int)lst[0];
    for (size_t i = 1; i < lst.size(); ++i) {
        if (!((int)lst[i] < last))
            throw CChanException("lv_list 顺序必须从大级别到小级别", ErrCode::ParaError);
        last = (int)lst[i];
    }
}

}  // namespace chan
