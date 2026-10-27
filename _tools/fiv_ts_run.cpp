// 通用指标驱动：通过统一策略接口跑任意指标。
//   用法：fiv_ts_run <NAME> <sample.csv> <out.csv> [key=value ...]
//         fiv_ts_run --list
// 数据一次性按列读入（Frame），指标直接吃列引用；输出按列借用写出，全程无逐行拷贝。
#include <iostream>
#include <memory>
#include <string>

#include "fiv_ts_indicator.h"
#include "ohlc.h"

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--list") {
        for (const std::string& n : fivts::Registry::instance().names()) std::cout << n << "\n";
        return 0;
    }
    if (argc < 4) {
        std::cerr << "usage: fiv_ts_run <NAME> <sample.csv> <out.csv> [key=value ...]\n"
                     "       fiv_ts_run --list\n";
        return 1;
    }
    const std::string name = argv[1];

    Frame frame;
    if (!csv::read_frame(argv[2], frame)) return 1;

    fivts::Params params;
    for (int i = 4; i < argc; ++i) {
        const std::string kv = argv[i];
        const size_t eq = kv.find('=');
        if (eq == std::string::npos) { std::cerr << "[run] 参数需为 key=value: " << kv << "\n"; return 1; }
        params.set(kv.substr(0, eq), kv.substr(eq + 1));
    }

    try {
        std::unique_ptr<fivts::Indicator> ind = fivts::Registry::instance().create(name);
        const fivts::Table t = ind->compute(frame, params);
        if (!fivts::write_table(argv[3], frame, t)) return 1;
        std::cout << "OK   " << ind->name() << " rows=" << frame.size()
                  << " cols=" << (t.num.size() + t.str.size()) << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[run] " << e.what() << "\n";
        return 2;
    }
    return 0;
}
