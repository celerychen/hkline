#include "ohlc.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>

namespace csv {

bool read_frame(const std::string& path, Frame& out) {
    std::ifstream f(path);
    if (!f) { std::cerr << "[csv] cannot open " << path << "\n"; return false; }
    std::string line;
    if (!std::getline(f, line)) { std::cerr << "[csv] empty file " << path << "\n"; return false; }

    // 按表头定位列（顺序不固定也能读）
    int i_date = -1, i_open = -1, i_high = -1, i_low = -1, i_close = -1, i_vol = -1, i_amt = -1;
    {
        int idx = 0;
        size_t b = 0;
        while (b <= line.size()) {                     // 手写切分，避免构造 stringstream
            size_t e = line.find(',', b);
            if (e == std::string::npos) e = line.size();
            const std::string name = line.substr(b, e - b);
            if (name == "date") i_date = idx;
            else if (name == "open") i_open = idx;
            else if (name == "high") i_high = idx;
            else if (name == "low") i_low = idx;
            else if (name == "close") i_close = idx;
            else if (name == "volume") i_vol = idx;
            else if (name == "amount") i_amt = idx;
            ++idx;
            if (e == line.size()) break;
            b = e + 1;
        }
    }
    if (i_date < 0 || i_open < 0 || i_high < 0 || i_low < 0 || i_close < 0 || i_vol < 0 || i_amt < 0) {
        std::cerr << "[csv] 表头需含 date/open/high/low/close/volume/amount: " << path << "\n";
        return false;
    }
    const int last = std::max(std::max(i_date, i_close), std::max(std::max(i_open, i_high), std::max(i_low, std::max(i_vol, i_amt))));

    // 逐行按逗号切分：直接用指针 + strtod，**不构造任何 stringstream / 临时字符串**
    // （旧实现每行一个 stringstream：2 万行 = 2 万次堆分配）
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        const char* s = line.c_str();

        int ncomma = 0;                                    // 字段数不够的行整行跳过（不写一半再回退）
        for (const char* q = s; *q; ++q) if (*q == ',') ++ncomma;
        if (ncomma < last) continue;

        int col = 0;
        while (true) {
            const char* comma = std::strchr(s, ',');
            if (!comma) comma = s + std::strlen(s);
            const size_t len = (size_t)(comma - s);

            if (col == i_date)       out.date.emplace_back(s, len);                 // 短串走 SSO，不分配
            else if (col == i_open)  out.open.push_back((float)std::strtod(s, nullptr));
            else if (col == i_high)  out.high.push_back((float)std::strtod(s, nullptr));
            else if (col == i_low)   out.low.push_back((float)std::strtod(s, nullptr));
            else if (col == i_close) out.close.push_back((float)std::strtod(s, nullptr));
            else if (col == i_vol)   out.volume.push_back(std::strtod(s, nullptr));
            else if (col == i_amt)   out.amount.push_back(std::strtod(s, nullptr));
            (void)len;

            if (col >= last || *comma == '\0') break;
            s = comma + 1;
            ++col;
        }
    }
    return true;
}

bool write_csv(const std::string& path,
               const std::vector<std::string>& dates,
               const std::vector<ColumnRef>& cols) {
    std::ofstream f(path);
    if (!f) { std::cerr << "[csv] cannot write " << path << "\n"; return false; }

    f << "date";
    for (const ColumnRef& c : cols) f << ',' << c.name;
    f << '\n';

    // 按行遍历、按列取值：没有 vector<vector<...>> 之类的中间容器
    for (size_t r = 0; r < dates.size(); ++r) {
        f << dates[r];
        for (const ColumnRef& c : cols) {
            f << ',';
            if (c.s) {
                if (r < c.s->size()) f << (*c.s)[r];
            } else if (c.vol) {             // 仅成交量/成交额列
                const double v = (*c.vol)[r];
                if (v == v) f << v;            // NaN -> 空串
            } else if (c.f) {
                const float v = (*c.f)[r];
                if (v == v) f << v;
            }
        }
        f << '\n';
    }
    return true;
}

}  // namespace csv
