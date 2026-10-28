// 文档 11_ §8.1：C++ 解析结果导出成 CSV，与参考 Python tdx_source.parse_day_file 对拍
#include <cstdio>
#include <string>
#include <vector>
#include "TdxDayLoader.h"

int main(int argc, char** argv) {
    std::string root;
    if (!tdx_day::DetectVipdocRoot(root)) { printf("vipdoc 未找到\n"); return 1; }
    printf("root=%s\n", root.c_str());

    std::vector<std::string> codes = { "sh600000", "sh000001", "sz000001", "sz399001", "sh510300" };
    if (argc > 1) codes.assign(argv + 1, argv + argc);

    for (const std::string& code : codes) {
        KLineSeries bars;
        if (!tdx_day::LoadByCode(root, code, bars)) { printf("%s 加载失败\n", code.c_str()); continue; }
        std::string out = "_tools/tdx_dump_" + code + ".csv";
        FILE* fp = fopen(out.c_str(), "w");
        fprintf(fp, "date,open,high,low,close,amount,volume\n");
        for (const Bar& bar : bars) {
            fprintf(fp, "%lld,%.4f,%.4f,%.4f,%.4f,%.0f,%.0f\n",
                    (long long)bar.time, (double)bar.open, (double)bar.high,
                    (double)bar.low, (double)bar.close, bar.amount, bar.volume);
        }
        fclose(fp);
        const Bar& first = bars.front();
        const Bar& last  = bars.back();
        printf("%-10s %6zu 条  %lld..%lld  末: c=%.2f vol=%.0f amt=%.0f  %s\n",
               code.c_str(), bars.size(), (long long)first.time, (long long)last.time,
               (double)last.close, last.volume, last.amount,
               tdx_day::IsIndexCode(code) ? "[指数]" : "[个股]");
    }
    return 0;
}
