// 阶段 1 自检：用真实 CSV 验证列式 Frame 与行式 Bar 逐值一致。
// 编译:
//   g++ -std=c++17 -O2 -I src -I src/indicators/fiv_ts \
//       tests/verify_frame.cpp src/LocalDataLoader.cpp -o build/bin/verify_frame.exe
#include <cstdio>
#include <string>

#include "KLineData.h"
#include "LocalDataLoader.h"

int main(int argc, char** argv) {
    const std::string csv = (argc > 1) ? argv[1] : "data/sh000001_daily.csv";

    KLineSeries bars;
    if (!LoadBaostockCsv(csv, bars) || bars.empty()) {
        printf("[FAIL] load failed: %s\n", csv.c_str());
        return 1;
    }

    const Frame frame = BuildFrame(bars);

    printf("source            : %s\n", csv.c_str());
    printf("bars count        : %zu\n", bars.size());
    printf("frame.date        : %zu\n", frame.date.size());
    printf("frame.close       : %zu\n", frame.close.size());
    printf("frame.volume      : %zu\n", frame.volume.size());
    printf("VerifyFrame       : %s\n", VerifyFrame(bars, frame) ? "PASS" : "FAIL");

    // 逐列全量比对（比 VerifyFrame 的 5 点抽样更严）
    int mismatch = 0;
    for (size_t i = 0; i < bars.size(); ++i) {
        if (frame.open[i]   != bars[i].open)   ++mismatch;
        if (frame.high[i]   != bars[i].high)   ++mismatch;
        if (frame.low[i]    != bars[i].low)    ++mismatch;
        if (frame.close[i]  != bars[i].close)  ++mismatch;
        if (frame.volume[i] != (double)bars[i].volume) ++mismatch;
    }
    printf("full-scan mismatch: %d (5 columns x %zu bars)\n", mismatch, bars.size());

    // 首/尾抽样展示
    const size_t last = bars.size() - 1;
    printf("head  date=%s close=%.4f vol=%.0f\n", frame.date[0].c_str(),
           frame.close[0], frame.volume[0]);
    printf("tail  date=%s close=%.4f vol=%.0f\n", frame.date[last].c_str(),
           frame.close[last], frame.volume[last]);

    const bool ok = VerifyFrame(bars, frame) && (mismatch == 0);
    printf("RESULT            : %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
