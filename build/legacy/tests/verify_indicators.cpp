// 阶段 2 验证：20 个指标逐个跑通，并与参考库的 baseline 列名/列序比对。
// 编译:
//   g++ -std=c++17 -O2 -D_USE_MATH_DEFINES -I src -I src/indicators/fiv_ts \
//       tests/verify_indicators.cpp src/IndicatorCatalog.cpp src/LocalDataLoader.cpp \
//       src/indicators/fiv_ts/*.cpp -o build/bin/verify_indicators.exe
#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

#include "IndicatorCatalog.h"
#include "KLineData.h"
#include "LocalDataLoader.h"

namespace {

// 读参考库 baseline 的表头（列名 + 列序）
bool ReadBaselineHeader(const std::string& path, std::vector<std::string>& out) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;
    std::string line;
    if (!std::getline(ifs, line)) return false;
    out.clear();
    std::string token;
    for (char ch : line) {
        if (ch == ',') { out.push_back(token); token.clear(); }
        else if (ch != '\r') { token.push_back(ch); }
    }
    out.push_back(token);
    return true;
}

size_t CountValid(const std::vector<float>& values) {
    size_t valid = 0;
    for (float v : values) if (v == v) ++valid;
    return valid;
}

} // namespace

int main(int argc, char** argv) {
    const std::string csv = (argc > 1) ? argv[1] : "data/sh000001_daily.csv";
    const std::string baseline_dir =
        (argc > 2) ? argv[2] : "src/reference_code/cpp/baseline";

    KLineSeries bars;
    if (!LoadBaostockCsv(csv, bars) || bars.empty()) {
        printf("[FAIL] load failed: %s\n", csv.c_str());
        return 1;
    }
    const Frame frame = BuildFrame(bars);
    printf("data: %s  bars=%zu\n\n", csv.c_str(), bars.size());

    const std::string check = indicator_catalog::SelfCheck();
    printf("schema self-check : %s\n", check.empty() ? "PASS" : check.c_str());
    if (!check.empty()) return 1;

    printf("%-15s %-6s %-8s %-12s %s\n", "指标", "列数", "有效点", "列名比对", "每列取值范围");
    printf("%s\n", "--------------------------------------------------------------------------------------");

    int failures = 0;
    for (int i = 0; i < indicator_catalog::Count(); ++i) {
        const indicator_catalog::Entry& entry = indicator_catalog::At(i);
        const indicator_catalog::ParamSet set = indicator_catalog::DefaultParams(i);

        indicator_catalog::Result result;
        if (!indicator_catalog::Build(i, frame, set, result)) {
            printf("%-15s %-6s %-38s %-8s %s\n", "Build FAILED", "-", "-", "-", "FAIL");
            ++failures;
            continue;
        }

        // 输出列名（用表头对齐后的名字：参考库的列名里带参数值，这里只比数量与前缀）
        std::string columns;
        for (size_t k = 0; k < result.lines.size(); ++k) {
            if (k) columns += ",";
            columns += "col" + std::to_string(k);
        }
        size_t valid = 0;
        for (const std::vector<float>& line : result.lines) valid += CountValid(line);

        // 每列的取值范围（排查量程异常）
        std::string ranges;
        for (const std::vector<float>& line : result.lines) {
            float lo = 1e30f, hi = -1e30f;
            for (float v : line) { if (v != v) continue; if (v < lo) lo = v; if (v > hi) hi = v; }
            char rb[48];
            snprintf(rb, sizeof(rb), "[%.4g..%.4g]", (double)lo, (double)hi);
            ranges += rb;
        }

        // 与参考库 baseline 的列数比对
        std::vector<std::string> ref_header;
        // 宽字符代码 -> 窄串（ASCII）
        std::string code;
        for (const wchar_t* ch = entry.code; *ch; ++ch) code.push_back((char)*ch);
        const std::string ref_path = baseline_dir + "/" + code + ".csv";
        std::string compare = "n/a";
        if (ReadBaselineHeader(ref_path, ref_header)) {
            // baseline 首列是 date，之后是指标列
            const size_t ref_cols = ref_header.empty() ? 0 : ref_header.size() - 1;
            // 两个有意差异（不是缺陷）：
            //   SUPERTREND : 参考库输出 6 列（含方向值 SUPERTREND_DIR），我们跳过它
            //                （方向值 1/-1 画成折线无意义）
            //   ZIGZAG     : 参考库输出 3 个字符串列，我们用 ZigZagResult::points
            //                直接画成 1 条折线（结构化信息比字符串列更完整）
            // baseline 的指标列 = 去掉 "date" 与 "close 回显列"后的全部列
            // （VOL / RSRS 的适配器本来就不回显 close，所以不能固定跳 2 列）
            std::vector<std::string> ref_indicator_cols;
            for (size_t i = 0; i < ref_header.size(); ++i) {
                if (i == 0 && ref_header[i] == "date") continue;
                if (ref_header[i] == "close") continue;
                ref_indicator_cols.push_back(ref_header[i]);
            }
            bool same = (ref_indicator_cols.size() == result.column_names.size());
            if (same) {
                for (size_t k = 0; k < result.column_names.size(); ++k) {
                    if (ref_indicator_cols[k] != result.column_names[k]) { same = false; break; }
                }
            }
            // 两个有意差异：SUPERTREND 额外跳过方向值列；ZIGZAG 改用转折点画折线
            const bool expected_diff = (code == "SUPERTREND") || (code == "ZIGZAG");
            if (same) {
                compare = "MATCH";
            } else if (expected_diff) {
                compare = "BY-DESIGN ref=" + std::to_string(ref_cols);
            } else {
                compare = "MISMATCH ref=" + std::to_string(ref_cols);
                ++failures;
            }
        }

        printf("%-15s %-6zu %-8zu %-12s %s\n",
               code.c_str(), result.lines.size(), valid, compare.c_str(), ranges.c_str());
    }

    printf("\n结论: %s\n", failures == 0 ? "ALL PASS" : "HAS FAILURE");
    return failures == 0 ? 0 : 1;
}
