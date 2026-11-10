// min_line_test：读 .lc1 → 1/5/15/30/60 分钟 → 输出 JSON 供对拍
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <string>

#include "min_line.h"

static void dump(std::ofstream& ofs, const char* name, const KLineSeries& bars) {
    ofs << "\"" << name << "\": [\n";
    for (size_t i = 0; i < bars.size(); ++i) {
        const Bar& b = bars[i];
        ofs << "  {\"time\": " << b.time
            << ", \"open\": " << b.open << ", \"high\": " << b.high
            << ", \"low\": " << b.low << ", \"close\": " << b.close
            << ", \"volume\": " << b.volume << ", \"amount\": " << b.amount << "}"
            << (i + 1 < bars.size() ? "," : "") << "\n";
    }
    ofs << "]";
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string root = (argc > 1) ? argv[1] : "C:\\new_tdx64\\vipdoc";
    const std::string code = (argc > 2) ? argv[2] : "sh600000";
    const std::string out  = (argc > 3) ? argv[3] : "C:\\new_tdx64_reversed\\src\\chan_test\\min_cpp.json";

    KLineSeries raw;
    if (!min_line::LoadLc1(root, code, raw)) { std::printf("load failed\n"); return 1; }
    std::printf("loaded %zu 1-min bars\n", raw.size());

    std::ofstream ofs(out);
    ofs << std::setprecision(10);
    ofs << "{\n";
    dump(ofs, "m1", raw);
    ofs << ",\n";
    dump(ofs, "m5", min_line::Aggregate1m(raw, 5));
    ofs << ",\n";
    dump(ofs, "m15", min_line::Aggregate1m(raw, 15));
    ofs << ",\n";
    dump(ofs, "m30", min_line::Aggregate1m(raw, 30));
    ofs << ",\n";
    dump(ofs, "m60", min_line::Aggregate1m(raw, 60));
    ofs << "\n}\n";
    ofs.close();
    std::printf("wrote %s\n", out.c_str());
    return 0;
}
