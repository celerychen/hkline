// ============================================================
// 流通股本库 + HSL 计算 自检
// ------------------------------------------------------------
// 覆盖文档 19_ §8 的验收项：
//   1) Blowfish 标准向量（P/S 常量与 key schedule 正确性）
//   2) gbbq 全量解密的记录数 / category 分布 / 非法记录数
//   3) sh600000 四个日期的 HSL，与 baostock turn 字段对照（1e-4 绝对值）
//   4) pack 往返：写→读→逐项相等
//   5) crc32 破坏检测
// 用法：verify_capital.exe [database_dir] [gbbq_path]
// ============================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include <windows.h>

#include "Blowfish.h"
#include "CapitalStore.h"

namespace {

int g_pass = 0;
int g_fail = 0;

void Check(bool ok, const char* what, const std::string& detail = std::string()) {
    if (ok) {
        ++g_pass;
        std::printf("  [PASS] %s\n", what);
    } else {
        ++g_fail;
        std::printf("  [FAIL] %s%s%s\n", what,
                    detail.empty() ? "" : "  -- ", detail.c_str());
    }
}

// baostock turn 字段实测值（conda env kline，baostock 0.9.4）
struct TurnCase {
    int64_t date;
    double  volume;         // 股
    double  expect_percent; // baostock turn
};

const TurnCase kTurnCases[] = {
    {20030924, 9644024.0,  1.071558},
    {20140508, 95225892.0, 0.638124},
    {20220906, 21866681.0, 0.074500},
    {20261027, 80753036.0, 0.242500},
};

}  // namespace

int main(int argc, char** argv) {
    const std::string database_dir = (argc > 1) ? argv[1] : "database";
    const std::string gbbq_path = (argc > 2) ? argv[2] : "C:\\new_tdx64\\T0002\\hq_cache\\gbbq";

    std::printf("=== 1. Blowfish 标准向量 ===\n");
    const std::string blowfish_error = blowfish::SelfCheck();
    Check(blowfish_error.empty(), "标准向量 + 往返一致性", blowfish_error);

    std::printf("\n=== 2. gbbq 解析与 pack 构建 ===\n");
    std::printf("  database = %s\n  gbbq     = %s\n", database_dir.c_str(), gbbq_path.c_str());
    capital_store::Initialize(database_dir, gbbq_path);

    capital_store::GbbqParseReport report;
    const bool rebuilt = capital_store::RebuildFromGbbq(&report);
    Check(rebuilt, "gbbq 全量解析", report.error);
    if (!rebuilt) {
        std::printf("\n结果：%d 通过 / %d 失败\n", g_pass, g_fail);
        return 1;
    }

    std::printf("  记录总数 %d，接受 %d，标的 %d，代码非法 %d，数值不自洽 %d\n",
                report.total_records, report.accepted_records, report.symbol_count,
                report.bad_code_records, report.bad_value_records);
    Check(report.total_records == 194384, "记录数 == 194384",
          std::to_string(report.total_records));
    Check(report.bad_code_records == 0, "无非法 market/code/date",
          std::to_string(report.bad_code_records));
    Check(report.accepted_records == 129487, "接受的股本记录 == 129487",
          std::to_string(report.accepted_records));
    Check(report.symbol_count == 5677, "有股本序列的标的 == 5677",
          std::to_string(report.symbol_count));

    std::printf("  category 分布：");
    for (size_t i = 0; i < report.category_histogram.size(); ++i) {
        if (report.category_histogram[i] == 0) continue;
        std::printf("%d:%d ", (int)i, report.category_histogram[i]);
    }
    std::printf("\n");

    std::printf("\n=== 3. sh600000 换手率对 baostock ===\n");
    for (const TurnCase& item : kTurnCases) {
        std::vector<int64_t> days{item.date};
        std::vector<float> shares;
        capital_store::FillShares("sh600000", days, shares);
        const double actual = (shares.empty() || shares[0] <= 0.f)
                                  ? 0.0
                                  : item.volume / ((double)shares[0] * 10000.0) * 100.0;
        const double delta = std::fabs(actual - item.expect_percent);
        char name[96];
        std::snprintf(name, sizeof(name), "%lld  HSL=%.6f%%  (baostock %.6f%%, 股本 %.2f 万股)",
                      (long long)item.date, actual, item.expect_percent,
                      (double)(shares.empty() ? 0.f : shares[0]));
        Check(delta < 1e-4, name, delta >= 1e-4 ? "超出容差" : std::string());
    }

    std::printf("\n=== 4. pack 往返 ===\n");
    const std::string temp_pack = database_dir + "\\_verify_roundtrip.bin";
    std::string error;
    Check(capital_store::WritePackFile(temp_pack, error), "写 pack", error);

    // 读回前先记录几个样本
    struct Sample { const char* symbol; size_t steps; uint32_t last_date; };
    const char* kSymbols[] = {"sh600000", "sz000001", "sh601398", "sz300750"};
    std::vector<Sample> before;
    for (const char* symbol : kSymbols) {
        const capital_store::ShareSeries* series = capital_store::Find(symbol);
        before.push_back({symbol, series ? series->steps.size() : 0,
                          (series && !series->steps.empty()) ? series->steps.back().date : 0});
    }

    std::fflush(stdout);
    std::string read_error;
    const bool read_back = capital_store::ReadPackFile(temp_pack, read_error);
    Check(read_back, "读 pack（含 crc/长度/magic 校验）", read_error);

    if (read_back) {
        for (const Sample& sample : before) {
            const capital_store::ShareSeries* series = capital_store::Find(sample.symbol);
            const size_t steps = series ? series->steps.size() : 0;
            const uint32_t last_date =
                (series && !series->steps.empty()) ? series->steps.back().date : 0;
            char name[128];
            std::snprintf(name, sizeof(name), "%s 往返一致（%zu 条，末条 %u）",
                          sample.symbol, steps, last_date);
            Check(steps == sample.steps && last_date == sample.last_date, name,
                  "条数或末条日期不一致");
        }
    }

    // 文件大小与头部声明的对应关系
    {
        std::ifstream stream(temp_pack, std::ios::binary | std::ios::ate);
        const std::streamoff bytes = stream.is_open() ? stream.tellg() : -1;
        capital_store::PackHeader header{};
        std::ifstream head_stream(temp_pack, std::ios::binary);
        head_stream.read(reinterpret_cast<char*>(&header), sizeof(header));
        const long long expect = (long long)header.body_offset +
                                 (long long)header.record_count * 12;
        char name[160];
        std::snprintf(name, sizeof(name), "pack 尺寸自洽（%lld 字节，%u 只 / %u 条）",
                      (long long)bytes, header.symbol_count, header.record_count);
        Check((long long)bytes == expect, name, "body_offset + n*12 != 文件长度");
        Check(header.gbbq_size != 0 && header.gbbq_mtime != 0, "pack 记录了 gbbq 指纹");
    }

    std::printf("\n=== 5. crc32 破坏检测 ===\n");
    {
        std::vector<char> bytes;
        std::ifstream stream(temp_pack, std::ios::binary | std::ios::ate);
        const std::streamoff size = stream.tellg();
        stream.seekg(0, std::ios::beg);
        bytes.resize((size_t)size);
        stream.read(bytes.data(), size);
        stream.close();
        // 翻掉记录区中间一个字节
        bytes[bytes.size() / 2] ^= 0x5A;
        const std::string broken_path = database_dir + "\\_verify_broken.bin";
        std::ofstream out(broken_path, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), (std::streamsize)bytes.size());
        out.close();
        std::string broken_error;
        const bool accepted = capital_store::ReadPackFile(broken_path, broken_error);
        Check(!accepted && !broken_error.empty(), "改 1 字节必须被 crc32 挡住", broken_error);
        DeleteFileA(broken_path.c_str());
    }

    DeleteFileA(temp_pack.c_str());

    std::printf("\n结果：%d 通过 / %d 失败\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
