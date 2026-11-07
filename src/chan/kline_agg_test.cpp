// kline_agg_test：读 data CSV，日线 → 周/月/季/年聚合，输出 JSON 供对拍
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "kline_agg.h"

using namespace kline_agg;

static KLineSeries load_csv(const std::string& path) {
    KLineSeries res;
    std::ifstream f(path);
    if (!f) { std::printf("cannot open %s\n", path.c_str()); return res; }
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> p;
        std::stringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, ',')) p.push_back(tok);
        if (p.size() < 6) continue;
        Bar b;
        const int y = std::stoi(p[0].substr(0, 4));
        const int m = std::stoi(p[0].substr(5, 2));
        const int d = std::stoi(p[0].substr(8, 2));
        b.time = (int64_t)y * 10000 + m * 100 + d;
        b.open = std::stof(p[2]);
        b.high = std::stof(p[3]);
        b.low = std::stof(p[4]);
        b.close = std::stof(p[5]);
        b.volume = (p.size() > 7) ? std::stod(p[7]) : 0.0;
        b.amount = (p.size() > 8) ? std::stod(p[8]) : 0.0;
        res.push_back(b);
    }
    return res;
}

static void dump(std::ofstream& ofs, const char* name, const KLineSeries& bars) {
    ofs << "\"" << name << "\": [\n";
    for (size_t i = 0; i < bars.size(); ++i) {
        const Bar& b = bars[i];
        char date[16];
        std::snprintf(date, sizeof(date), "%04d-%02d-%02d",
                      (int)(b.time / 10000), (int)((b.time / 100) % 100), (int)(b.time % 100));
        ofs << "  {\"date\": \"" << date << "\", \"open\": " << b.open
            << ", \"high\": " << b.high << ", \"low\": " << b.low
            << ", \"close\": " << b.close << ", \"volume\": " << b.volume
            << ", \"amount\": " << b.amount << "}"
            << (i + 1 < bars.size() ? "," : "") << "\n";
    }
    ofs << "]";
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string csv = (argc > 1) ? argv[1] : "C:\\new_tdx64_reversed\\data\\sh000001_daily.csv";
    const std::string out = (argc > 2) ? argv[2] : "C:\\new_tdx64_reversed\\src\\chan_test\\agg_cpp.json";

    KLineSeries daily = load_csv(csv);
    std::printf("loaded %zu bars\n", daily.size());

    std::ofstream ofs(out);
    ofs << std::setprecision(17);
    ofs << "{\n";
    dump(ofs, "day", daily);
    ofs << ",\n";
    dump(ofs, "week", Aggregate(daily, Period::Week));
    ofs << ",\n";
    dump(ofs, "month", Aggregate(daily, Period::Month));
    ofs << ",\n";
    dump(ofs, "quarter", Aggregate(daily, Period::Quarter));
    ofs << ",\n";
    dump(ofs, "year", Aggregate(daily, Period::Year));
    ofs << "\n}\n";
    ofs.close();
    std::printf("wrote %s\n", out.c_str());
    return 0;
}
