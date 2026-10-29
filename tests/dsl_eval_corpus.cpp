// ============================================================
// DSL 求值器 · 真实语料回归
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md §9
//
// 用途：在**真实通达信公式语料**上跑完整求值链（词法 → 语法 → 求值），
// 统计能跑通多少、失败原因是什么。
//
// **关于语料组织的说明（重要）**：
//   `_tools/calc_formulas.txt` 是按**变量名字典序**排列的语句流，
//   同一个变量名会聚合来自**不同公式**的语句。例如 `BBH` 定义在行 153，
//   却在行 253/254/926~929/981 被引用 —— 相隔 100+ 行，显然不是同一个公式。
//
//   因此：
//     · 「未定义的变量」= 跨公式引用，**语料固有限制，不是求值器缺陷**
//     · 真失败 = 排除「未定义的变量」后的其余失败
//
// 用法：dsl_eval_corpus.exe [语料路径] [-v]
//   -v  打印每个失败组的原始语句与失败原因（用于逐条归因）
// ============================================================
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "dsl/Ast.h"
#include "dsl/Evaluator.h"
#include "dsl/Parser.h"
#include "indicators/fiv_ts/ohlc.h"

using namespace dsl;

namespace {

// 造一份测试行情
Frame MakeFrame(int n) {
    Frame f;
    f.date.resize((size_t)n);
    f.open.resize((size_t)n);
    f.high.resize((size_t)n);
    f.low.resize((size_t)n);
    f.close.resize((size_t)n);
    f.volume.resize((size_t)n);
    f.amount.resize((size_t)n);
    for (int i = 0; i < n; ++i) {
        char buf[32];
        snprintf(buf, sizeof(buf), "2026-01-%02d", (i % 28) + 1);
        f.date[(size_t)i] = buf;
        const float base = 10.f + (float)(i % 7) * 0.3f;
        f.open[(size_t)i]  = base;
        f.close[(size_t)i] = base + 0.2f;
        f.high[(size_t)i]  = base + 0.5f;
        f.low[(size_t)i]   = base - 0.4f;
        f.volume[(size_t)i] = 1000.0 + i;
        f.amount[(size_t)i] = (base + 0.2f) * (1000.0 + i);
    }
    return f;
}

// 取一行里的首个标识符（语句头变量名）
std::string FirstName(const std::string& s) {
    size_t p = 0;
    while (p < s.size() && !(isalpha((unsigned char)s[p]) || s[p] == '_')) ++p;
    const size_t st = p;
    while (p < s.size() && (isalnum((unsigned char)s[p]) || s[p] == '_')) ++p;
    return s.substr(st, p - st);
}

// 常见公式参数的默认值（通达信惯例）
struct ParamDef { const char* name; float value; };
const ParamDef kParams[] = {
    { "N", 5 }, { "M", 5 }, { "M1", 5 }, { "M2", 5 }, { "M3", 5 }, { "M4", 5 },
    { "M5", 5 }, { "M6", 5 }, { "N1", 5 }, { "N2", 5 }, { "N3", 5 },
    { "P1", 5 }, { "P2", 5 }, { "P3", 5 },
    { "LL", 60 }, { "LH", 60 }, { "SHORT", 5 }, { "LONG", 20 }, { "MID", 10 },
    { "ND", 5 }, { "NG", 5 },
};

// 宿主提供的扩展数据（大盘指数 / 涨跌家数 / 周期类型）
const char* kExtraNames[] = {
    "INDEXC", "INDEXO", "INDEXH", "INDEXL", "INDEXV",
    "ADVANCE", "DECLINE", "PERIOD",
};

}  // namespace

int main(int argc, char** argv) {
    const char* corpus_path = "_tools/calc_formulas.txt";
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "-v") verbose = true;
        else corpus_path = argv[i];
    }

    const int n = 60;
    const Frame frame = MakeFrame(n);

    // 扩展数据
    std::map<std::string, fivts_dsl::Series> extra;
    for (const char* name : kExtraNames) {
        fivts_dsl::Series s((size_t)n);
        for (int i = 0; i < n; ++i) s[(size_t)i] = 1.f;
        extra[name] = s;
    }

    std::ifstream fin(corpus_path);
    if (!fin.good()) {
        std::printf("[ERROR] 无法打开语料：%s\n", corpus_path);
        return 1;
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(fin, line)) {
        if (!line.empty()) lines.push_back(line);
    }

    // 按「首变量名」分组（语料按名字字典序排列，同名连续）
    std::vector<std::vector<std::string>> groups;
    for (const std::string& L : lines) {
        const std::string nm = FirstName(L);
        if (!groups.empty() && FirstName(groups.back()[0]) == nm) groups.back().push_back(L);
        else groups.push_back(std::vector<std::string>{L});
    }

    int ok = 0, failed = 0, undefined_var = 0, parse_fail = 0;
    std::map<std::string, int> reasons;

    for (const auto& g : groups) {
        std::string src;
        for (const std::string& L : g) { src += L; src += "\n"; }

        Formula fo;
        ParseError pe;
        if (!ParseSource(src, fo, pe)) {
            ++failed;
            ++parse_fail;
            reasons["语法错误: " + pe.message]++;
            if (verbose) {
                std::printf("[PARSE-FAIL] 行%d: %s\n", pe.line, pe.message.c_str());
                for (const std::string& L : g) std::printf("    %s\n", L.c_str());
            }
            continue;
        }
        Evaluator ev(frame, fo);
        for (const ParamDef& p : kParams) ev.SetParam(p.name, p.value);
        for (const auto& kv : extra) ev.SetExtra(kv.first, kv.second);

        EvalResult er;
        if (!ev.Run(er)) {
            ++failed;
            if (er.message.rfind("未定义的变量", 0) == 0) {
                ++undefined_var;          // 跨公式引用，语料固有
                if (verbose) {
                    std::printf("[UNDEF-VAR] %s\n", er.message.c_str());
                    for (const std::string& L : g) std::printf("    %s\n", L.c_str());
                }
            } else {
                reasons[er.message]++;
                if (verbose) {
                    std::printf("[EVAL-FAIL] %s\n", er.message.c_str());
                    for (const std::string& L : g) std::printf("    %s\n", L.c_str());
                }
            }
            continue;
        }
        ++ok;
    }

    std::printf("语料：%s\n", corpus_path);
    std::printf("  语句行 %zu，分组 %zu\n", lines.size(), groups.size());
    std::printf("  求值成功 %d 组\n", ok);
    std::printf("  失败 %d 组 = 未定义变量 %d（跨公式引用，语料固有）+ 语法错 %d + 其他 %d\n",
                failed, undefined_var, parse_fail, failed - undefined_var - parse_fail);
    std::printf("  => 排除语料固有因素后，真失败 %d 组\n",
                failed - undefined_var - parse_fail);

    if (!reasons.empty()) {
        std::printf("\n真失败原因分布：\n");
        int shown = 0;
        for (const auto& kv : reasons) {
            std::printf("  %-46s x%d\n", kv.first.c_str(), kv.second);
            if (++shown >= 25) break;
        }
    }
    return 0;
}
