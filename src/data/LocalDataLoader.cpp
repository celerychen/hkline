#include "LocalDataLoader.h"
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

namespace {

std::vector<std::string> SplitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == ',') {
            out.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

int FindColumn(const std::vector<std::string>& header, const char* name) {
    for (int i = 0; i < (int)header.size(); ++i)
        if (header[i] == name) return i;
    return -1;
}

} // namespace

bool LoadBaostockCsv(const std::string& path, KLineSeries& out) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;

    std::string line;
    if (!std::getline(ifs, line)) return false;
    auto header = SplitCsv(line);

    int iDate  = FindColumn(header, "date");
    int iOpen  = FindColumn(header, "open");
    int iHigh  = FindColumn(header, "high");
    int iLow   = FindColumn(header, "low");
    int iClose = FindColumn(header, "close");
    int iVol   = FindColumn(header, "volume");
    if (iDate < 0 || iOpen < 0 || iHigh < 0 || iLow < 0 || iClose < 0) return false;

    KLineSeries bars;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        auto f = SplitCsv(line);
        int need = std::max({iDate, iOpen, iHigh, iLow, iClose});
        if ((int)f.size() <= need) continue;
        if (f[iDate].empty() || f[iOpen].empty() || f[iClose].empty()) continue;

        Bar b;
        int64_t d = 0;                          // "YYYY-MM-DD" -> YYYYMMDD
        for (char c : f[iDate]) {
            if (c >= '0' && c <= '9') d = d * 10 + (c - '0');
        }
        b.time = d;
        try {
            b.open  = std::stof(f[iOpen]);
            b.high  = std::stof(f[iHigh]);
            b.low   = std::stof(f[iLow]);
            b.close = std::stof(f[iClose]);
            b.volume = (iVol >= 0 && !f[iVol].empty()) ? std::stof(f[iVol]) : 0.f;
        } catch (...) {
            continue;
        }
        if (b.high < b.low) std::swap(b.high, b.low);
        bars.push_back(b);
    }

    if (bars.empty()) return false;
    out.swap(bars);
    return true;
}
