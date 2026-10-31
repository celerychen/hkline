// ============================================================
// DSL 求值器 · 自测
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md §9.6
//
// 核心验证：
//   1) 单元用例（算术/比较/逻辑/变量/输出线/错误）
//   2) **交叉验证**：DSL 求值 vs 直接调 fivts_dsl 函数底座，逐点比对
//   3) 语句语义：`:=` 不登记输出线，`: ` 登记
// ============================================================
#include <cstdio>
#include <cmath>
#include <chrono>
#include <cstring>
#include <memory>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "dsl/Ast.h"
#include "dsl/Evaluator.h"
#include "dsl/Lexer.h"
#include "dsl/Parser.h"
#include "dsl/Binder.h"
#include "dsl/UserFormula.h"
#include "indicators/fiv_ts/dsl/DslTable.h"

using namespace dsl;
using fivts_dsl::Series;

namespace {

int g_total = 0;
int g_fail  = 0;

void Check(const char* what, bool ok) {
    ++g_total;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

void CheckNear(const char* what, float got, float want, float tol = 1e-4f) {
    ++g_total;
    const bool ok = (std::isnan(got) && std::isnan(want)) ||
                    (!std::isnan(got) && !std::isnan(want) &&
                     std::fabs(got - want) <= tol * (1.f + std::fabs(want)));
    if (!ok) {
        ++g_fail;
        std::printf("  [FAIL] %s: got %.6f want %.6f\n", what, got, want);
    }
}

// 构造测试用行情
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

// 解析 + 求值
bool Eval(const std::string& src, const Frame& frame, EvalResult& out) {
    Formula f;
    ParseError pe;
    if (!ParseSource(src, f, pe)) {
        out.ok = false;
        out.message = "语法错误: " + pe.message;
        out.line = pe.line;
        return false;
    }
    Evaluator ev(frame, f);
    return ev.Run(out);
}

// 直接调函数底座（作为 oracle）
Series CallDirect(const char* name, const std::vector<Series>& args,
                  const std::vector<float>& consts, int n) {
    Series out((size_t)(n > 0 ? n : 0), fivts_dsl::Nan());
    const fivts_dsl::DslEntry* e = fivts_dsl::Lookup(name);
    if (!e) return out;

    std::vector<fivts_dsl::Arg> arg_list;
    arg_list.reserve(args.size() + consts.size());
    for (const auto& s : args) arg_list.push_back(fivts_dsl::Arg::S(&s));
    for (float c : consts) arg_list.push_back(fivts_dsl::Arg::C(c));

    fivts_dsl::DslCtx ctx;
    ctx.n = n;
    e->impl(ctx, arg_list.data(), (int)arg_list.size(), out.data(), n);
    return out;
}

// 逐点比对两条序列
// 比较两条序列（指针 + 长度形式 —— EvalResult 现在是零拷贝视图）
void CompareSeries(const char* what, const float* a, size_t a_len,
                   const float* b, size_t b_len) {
    ++g_total;
    if (a_len != b_len) {
        ++g_fail;
        std::printf("  [FAIL] %s: 长度不同 %zu vs %zu\n", what, a_len, b_len);
        return;
    }
    for (size_t i = 0; i < a_len; ++i) {
        const bool both_nan = std::isnan(a[i]) && std::isnan(b[i]);
        const bool same = both_nan ||
            (!std::isnan(a[i]) && !std::isnan(b[i]) &&
             std::fabs(a[i] - b[i]) <= 1e-4f * (1.f + std::fabs(b[i])));
        if (!same) {
            ++g_fail;
            std::printf("  [FAIL] %s: i=%zu got %.6f want %.6f\n", what, i, a[i], b[i]);
            return;
        }
    }
}

// 解析 + 求值（带用户公式解析器）
bool EvalWith(const std::string& src, const Frame& frame, EvalResult& out,
              dsl::UserFormulaResolver* res) {
    Formula f;
    ParseError pe;
    if (!ParseSource(src, f, pe)) {
        out.ok = false;
        out.message = "语法错误: " + pe.message;
        out.line = pe.line;
        return false;
    }
    Evaluator ev(frame, f);
    ev.SetResolver(res);
    return ev.Run(out);
}

// 内存 stub 解析器：用硬编码的「公式名 -> 源码 + 参数默认值」模拟公式库。
// 用于验证引用引擎（Evaluator 只依赖 dsl::UserFormulaResolver 抽象）。
class StubResolver : public dsl::UserFormulaResolver {
public:
    struct Entry { std::string source; std::vector<std::pair<std::string, float>> params; };
    std::map<std::string, Entry> reg;

    const dsl::CompiledFormula* Resolve(const std::string& name,
                                        dsl::ResolveStatus* st) override {
        std::string up = name;
        for (char& c : up) if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (st) *st = dsl::ResolveStatus::Ok;
        auto it = cache_.find(up);
        if (it != cache_.end()) return it->second.get();
        if (compiling_.count(up)) { if (st) *st = dsl::ResolveStatus::Cycle; return nullptr; }
        compiling_.insert(up);

        auto rit = reg.find(up);
        if (rit == reg.end()) { compiling_.erase(up); if (st) *st = dsl::ResolveStatus::NotFound; return nullptr; }

        dsl::ParseError pe;
        auto cf = std::make_unique<dsl::CompiledFormula>();
        cf->name = up;
        if (!ParseSource(rit->second.source, cf->formula, pe)) {
            compiling_.erase(up); if (st) *st = dsl::ResolveStatus::BadSource; return nullptr;
        }
        dsl::Bind(cf->formula, cf->binding);
        cf->param_defaults = rit->second.params;
        dsl::ExtractOutputs(cf->formula, cf->output_names);

        std::vector<std::string> refs;
        dsl::CollectFormulaRefs(cf->formula, refs);
        for (const auto& r : refs) {
            dsl::ResolveStatus ds = dsl::ResolveStatus::Ok;
            if (!Resolve(r, &ds)) { compiling_.erase(up); if (st) *st = ds; return nullptr; }
        }
        dsl::CompiledFormula* p = cf.get();
        cache_[up] = std::move(cf);
        compiling_.erase(up);
        return p;
    }
private:
    std::map<std::string, std::unique_ptr<dsl::CompiledFormula>> cache_;
    std::set<std::string> compiling_;
};

}  // namespace

// ============================================================
int main() {
    const int n = 120;
    const Frame frame = MakeFrame(n);

    // ---------------- 1. 算术与常量 ----------------
    std::printf("=== 1. 算术与常量 ===\n");
    {
        EvalResult r;
        Check("求值 1+2", Eval("X:=1+2;", frame, r));
        CheckNear("  1+2=3", r.data_of("X")[0], 3.f);

        Check("求值 10-3.5", Eval("X:=10-3.5;", frame, r));
        CheckNear("  10-3.5=6.5", r.data_of("X")[0], 6.5f);

        Check("求值 2*3", Eval("X:=2*3;", frame, r));
        CheckNear("  2*3=6", r.data_of("X")[0], 6.f);

        Check("求值 7/2", Eval("X:=7/2;", frame, r));
        CheckNear("  7/2=3.5", r.data_of("X")[0], 3.5f);

        // 除零 → 无效值（NaN）
        Check("求值 1/0", Eval("X:=1/0;", frame, r));
        Check("  1/0=NaN", std::isnan(r.data_of("X")[0]));

        // 优先级：1+2*3 = 7（不是 9）
        Check("求值 1+2*3", Eval("X:=1+2*3;", frame, r));
        CheckNear("  1+2*3=7", r.data_of("X")[0], 7.f);

        // 括号
        Check("求值 (1+2)*3", Eval("X:=(1+2)*3;", frame, r));
        CheckNear("  (1+2)*3=9", r.data_of("X")[0], 9.f);

        // 一元负号
        Check("求值 -5", Eval("X:=-5;", frame, r));
        CheckNear("  -5", r.data_of("X")[0], -5.f);
    }

    // ---------------- 2. 内建变量 ----------------
    std::printf("\n=== 2. 内建变量 ===\n");
    {
        EvalResult r;
        Check("求值 CLOSE", Eval("X:=CLOSE;", frame, r));
        CheckNear("  CLOSE 第0根", r.data_of("X")[0], frame.close[0]);
        Check("  长度正确", r.length_of("X") == (size_t)n);

        Check("求值 C（缩写）", Eval("X:=C;", frame, r));
        CheckNear("  C == CLOSE", r.data_of("X")[0], frame.close[0]);

        Check("求值 HIGH", Eval("X:=HIGH;", frame, r));
        CheckNear("  HIGH 第0根", r.data_of("X")[0], frame.high[0]);

        Check("求值 VOL", Eval("X:=VOL;", frame, r));
        CheckNear("  VOL 第0根", r.data_of("X")[0], (float)frame.volume[0]);

        Check("求值 AMOUNT", Eval("X:=AMOUNT;", frame, r));
        CheckNear("  AMOUNT 第0根", r.data_of("X")[0], (float)frame.amount[0]);
    }

    // ---------------- 3. 变量引用与中间变量 ----------------
    std::printf("\n=== 3. 变量引用与中间变量 ===\n");
    {
        EvalResult r;
        Check("求值 A:=CLOSE; B:=A*2", Eval("A:=CLOSE;B:=A*2;", frame, r));
        CheckNear("  B 第0根 = CLOSE*2", r.data_of("B")[0], frame.close[0] * 2.f);

        // 未定义变量 → 报错
        EvalResult r2;
        Check("未定义变量报错", !Eval("X:=UNDEFINED_VAR;", frame, r2));
        Check("  错误信息含变量名", r2.message.find("UNDEFINED_VAR") != std::string::npos);
    }

    // ---------------- 4. 输出线 vs 中间变量 ----------------
    std::printf("\n=== 4. 输出线 vs 中间变量 ===\n");
    {
        EvalResult r;
        Check("求值 A:=1; B:2", Eval("A:=1;B:2;", frame, r));
        Check("  输出线 1 条", r.output_slots().size() == 1);
        Check("  输出线名 B", !r.output_slots().empty() && r.slots[r.output_slots()[0]].name == "B");
        Check("  变量表有 2 个", r.slots.size() == 2);

        EvalResult r2;
        Check("求值 A:=1; B:=2", Eval("A:=1;B:=2;", frame, r2));
        Check("  输出线 0 条", r2.output_slots().empty());
        Check("  变量表有 2 个", r2.slots.size() == 2);

        // 输出顺序 = 语句顺序
        EvalResult r3;
        Eval("A:1;B:2;C:3;", frame, r3);
        Check("  3 条输出线", r3.output_slots().size() == 3);
        Check("  顺序 A,B,C", r3.output_slots().size() == 3 && r3.slots[r3.output_slots()[0]].name == "A" &&
                               r3.slots[r3.output_slots()[1]].name == "B" && r3.slots[r3.output_slots()[2]].name == "C");
    }

    // ---------------- 5. 比较与逻辑 ----------------
    std::printf("\n=== 5. 比较与逻辑 ===\n");
    {
        EvalResult r;
        Eval("X:=1=1;", frame, r);
        CheckNear("  1=1 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=1=2;", frame, r);
        CheckNear("  1=2 → 0", r.data_of("X")[0], 0.f);
        Eval("X:=1==1;", frame, r);
        CheckNear("  1==1 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=1<>2;", frame, r);
        CheckNear("  1<>2 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=1!=2;", frame, r);
        CheckNear("  1!=2 → 1", r.data_of("X")[0], 1.f);

        Eval("X:=1<2;", frame, r);
        CheckNear("  1<2 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=2<=2;", frame, r);
        CheckNear("  2<=2 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=3>2;", frame, r);
        CheckNear("  3>2 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=3>=4;", frame, r);
        CheckNear("  3>=4 → 0", r.data_of("X")[0], 0.f);

        // 逻辑
        Eval("X:=1 AND 0;", frame, r);
        CheckNear("  1 AND 0 → 0", r.data_of("X")[0], 0.f);
        Eval("X:=1 AND 1;", frame, r);
        CheckNear("  1 AND 1 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=1 OR 0;", frame, r);
        CheckNear("  1 OR 0 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=NOT 0;", frame, r);
        CheckNear("  NOT 0 → 1", r.data_of("X")[0], 1.f);
        Eval("X:=NOT 1;", frame, r);
        CheckNear("  NOT 1 → 0", r.data_of("X")[0], 0.f);

        // 符号形式 && ||
        Eval("X:=1&&0;", frame, r);
        CheckNear("  1&&0 → 0", r.data_of("X")[0], 0.f);
        Eval("X:=1||0;", frame, r);
        CheckNear("  1||0 → 1", r.data_of("X")[0], 1.f);
    }

    // ---------------- 6. 函数调用（交叉验证）----------------
    std::printf("\n=== 6. 函数调用（与函数底座交叉验证）===\n");
    {
        struct Case { const char* name; const char* formula; float period; };
        const Case cases[] = {
            { "MA",   "X:=MA(CLOSE,5);",   5.f },
            { "EMA",  "X:=EMA(CLOSE,12);",  12.f },
            { "SMA",  "X:=SMA(CLOSE,5,1);", 5.f },
            { "SUM",  "X:=SUM(CLOSE,5);",   5.f },
            { "HHV",  "X:=HHV(HIGH,10);",   10.f },
            { "LLV",  "X:=LLV(LOW,10);",    10.f },
            { "STD",  "X:=STD(CLOSE,10);",  10.f },
            { "REF",  "X:=REF(CLOSE,3);",   3.f },
            { "REFX", "X:=REFX(CLOSE,-1);",  -1.f },
        };
        for (const Case& c : cases) {
            EvalResult r;
            const bool ok = Eval(c.formula, frame, r);
            Check(c.name, ok);
            if (!ok) continue;
            // 直接调底座
            std::vector<Series> no_seq;
            std::vector<float> consts;
            consts.push_back(c.period);
            if (std::strcmp(c.name, "SMA") == 0) consts.push_back(1.f);
            if (std::strcmp(c.name, "REFX") == 0) consts[0] = -1.f;
            const Series direct = CallDirect(c.name, no_seq, consts, n);
            // SMA/REF/REFX 需要序列参数，单独处理
            if (std::strcmp(c.name, "SMA") == 0 || std::strcmp(c.name, "REF") == 0 ||
                std::strcmp(c.name, "REFX") == 0) {
                std::vector<Series> seqs;
                seqs.push_back(frame.close);
                std::vector<float> cs;
                cs.push_back(c.period);
                if (std::strcmp(c.name, "SMA") == 0) cs.push_back(1.f);
                const Series d2 = CallDirect(c.name, seqs, cs, n);
                CompareSeries(c.name, r.data_of("X"), r.length_of("X"), d2.data(), d2.size());
            } else {
                // 这些函数第一个参数是序列
                std::vector<Series> seqs;
                seqs.push_back(std::strcmp(c.name, "HHV") == 0 ? frame.high :
                              (std::strcmp(c.name, "LLV") == 0 ? frame.low : frame.close));
                std::vector<float> cs;
                cs.push_back(c.period);
                const Series d2 = CallDirect(c.name, seqs, cs, n);
                CompareSeries(c.name, r.data_of("X"), r.length_of("X"), d2.data(), d2.size());
            }
        }
    }

    // ---------------- 7. 嵌套函数 ----------------
    std::printf("\n=== 7. 嵌套函数 ===\n");
    {
        EvalResult r;
        Check("求值 MA(MAX(CLOSE,1),5)", Eval("X:=MA(MAX(CLOSE,1),5);", frame, r));
        Check("  长度正确", r.length_of("X") == (size_t)n);

        // 与手工计算比对
        EvalResult r2;
        Eval("Y:=MAX(CLOSE,1);X:=MA(Y,5);", frame, r2);
        CompareSeries("嵌套结果一致", r.data_of("X"), r.length_of("X"), r2.data_of("X"), r2.length_of("X"));

        // 嵌套 + 算术：MA(CLOSE,5)*2
        EvalResult r3;
        Eval("X:=MA(CLOSE,5)*2;", frame, r3);
        EvalResult r4;
        Eval("Y:=MA(CLOSE,5);X:=Y*2;", frame, r4);
        CompareSeries("嵌套*2 一致", r3.data_of("X"), r3.length_of("X"), r4.data_of("X"), r4.length_of("X"));
    }

    // ---------------- 8. 输出线与绘图属性 ----------------
    std::printf("\n=== 8. 输出线与绘图属性 ===\n");
    {
        EvalResult r;
        Check("求值带属性输出线", Eval("A:MA(CLOSE,5),COLORRED,LINETHICK2;", frame, r));
        Check("  1 条输出线", r.output_slots().size() == 1);
        Check("  2 个属性", !r.output_slots().empty() && r.slots[r.output_slots()[0]].attrs.size() == 2);
        Check("  属性1 COLORRED", !r.output_slots().empty() && r.slots[r.output_slots()[0]].attrs.size() > 0 &&
                                  r.slots[r.output_slots()[0]].attrs[0].name == "COLORRED");
        Check("  属性2 LINETHICK2", !r.output_slots().empty() && r.slots[r.output_slots()[0]].attrs.size() > 1 &&
                                    r.slots[r.output_slots()[0]].attrs[1].name == "LINETHICK2");
    }

    // ---------------- 9. 公式参数与扩展数据 ----------------
    std::printf("\n=== 9. 公式参数与扩展数据 ===\n");
    {
        // 参数：N 是标量参数，每根 K 线同值
        Formula f;
        ParseError pe;
        const bool parsed = ParseSource("X:=MA(CLOSE,N);", f, pe);
        Check("解析含参数的公式", parsed);
        if (parsed) {
            Evaluator ev(frame, f);
            ev.SetParam("N", 5.f);
            EvalResult r;
            Check("  求值成功", ev.Run(r));
            Check("  参数已设置", ev.HasParam("N"));
            Check("  参数名大小写不敏感", ev.HasParam("n"));
            // 与直接用常量 5 的结果一致
            EvalResult r2;
            Eval("X:=MA(CLOSE,5);", frame, r2);
            CompareSeries("  参数 N=5 与常量 5 一致", r.data_of("X"), r.length_of("X"), r2.data_of("X"), r2.length_of("X"));
        }

        // 未设置参数 → 报"未定义的变量"
        {
            Formula f2;
            ParseError pe2;
            if (ParseSource("X:=MA(CLOSE,N);", f2, pe2)) {
                Evaluator ev(frame, f2);
                EvalResult r;
                Check("未设置参数报错", !ev.Run(r));
                Check("  信息含变量名", r.message.find("N") != std::string::npos);
            }
        }

        // 扩展数据：宿主注入大盘指数
        {
            Formula f3;
            ParseError pe3;
            if (ParseSource("X:=INDEXC;", f3, pe3)) {
                Evaluator ev(frame, f3);
                Series idx;
                idx.resize((size_t)n);
                for (int i = 0; i < n; ++i) idx[(size_t)i] = 3000.f + i;
                ev.SetExtra("INDEXC", idx);
                EvalResult r;
                Check("扩展数据求值成功", ev.Run(r));
                CheckNear("  INDEXC 第0根", r.data_of("X")[0], 3000.f);
            }
        }
    }

    // ---------------- 10. 错误处理 ----------------
    std::printf("\n=== 10. 错误处理 ===\n");
    {
        EvalResult r;
        Check("未知函数报错", !Eval("X:=NOSUCHFUNC(1);", frame, r));
        Check("  错误信息含函数名", r.message.find("NOSUCHFUNC") != std::string::npos);

        Check("参数不足报错", !Eval("X:=MA(CLOSE);", frame, r));

        Check("成员访问报不支持", !Eval("X:=KDJ.K;", frame, r));
        Check("  信息含'暂不支持'", r.message.find("暂不支持") != std::string::npos);

        Check("跨周期报不支持", !Eval("X:=CLOSE#WEEK;", frame, r));
        Check("  信息含'暂不支持'", r.message.find("暂不支持") != std::string::npos);
    }

    // ---------------- 11. 新增函数（S3 补充的 9 个）----------------
    std::printf("\n=== 11. 新增函数 ===\n");
    {
        struct Case { const char* name; const char* formula; };
        const Case cases[] = {
            { "BARSNEXT", "X:=BARSNEXT(CLOSE>OPEN);" },
            { "CCI",      "X:=CCI(14);" },
            { "DMA",      "X:=DMA(CLOSE,0.3);" },
            { "MEMA",     "X:=MEMA(CLOSE,5);" },
            { "PSY",      "X:=PSY(CLOSE,12);" },
            { "ROC",      "X:=ROC(CLOSE,12);" },
            { "EXPMEMA",  "X:=EXPMEMA(CLOSE,10);" },
            { "LAST",     "X:=LAST(CLOSE>OPEN,3,1);" },
            { "REFXV",    "X:=REFXV(CLOSE,1);" },
        };
        for (const Case& c : cases) {
            EvalResult r;
            const bool ok = Eval(c.formula, frame, r);
            Check(c.name, ok);
            if (ok) {
                Check("  长度正确", r.length_of("X") == (size_t)n);
            }
        }

        // MEMA(X,N) 应等价于 SMA(X,N,1)
        EvalResult a, b;
        Eval("X:=MEMA(CLOSE,5);", frame, a);
        Eval("X:=SMA(CLOSE,5,1);", frame, b);
        CompareSeries("MEMA == SMA(X,N,1)", a.data_of("X"), a.length_of("X"), b.data_of("X"), b.length_of("X"));

        // REFXV 与 REFX 的区别：REFXV 越界不插值（留 NaN）
        EvalResult c;
        Eval("X:=REFXV(CLOSE,1);", frame, c);
        Check("REFXV 末根为 NaN（引用未来越界）",
              std::isnan(c.data_of("X")[n - 1]));
    }

    // ---------------- 12. 性能 ----------------
    std::printf("\n=== 12. 性能 ===\n");
    {
        EvalResult r;
        const char* src = "MA5:MA(CLOSE,5);MA10:MA(CLOSE,10);"
                          "MA20:MA(CLOSE,20);DIFF:MA5-MA10;DEA:MA(DIFF,9);";
        // 预热
        for (int i = 0; i < 50; ++i) (void)Eval(src, frame, r);
        const int loops = 500;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < loops; ++i) (void)Eval(src, frame, r);
        const auto t1 = std::chrono::high_resolution_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / loops;
        std::printf("  5 条输出线（%d 根）: %.4f ms/次\n", n, ms);
        Check("单次求值 < 1ms", ms < 1.0);
    }

    // ---------------- 13. 公式引用（引用其他公式）----------------
    std::printf("\n=== 13. 公式引用（引用其他公式）===\n");
    {
        StubResolver res;
        // MYMA: 序列参数 P1（数据）+ 标量周期 P2；P2 默认 10
        res.reg["MYMA"]  = { "OUT:MA(P1,P2);", {{"P1", 0.f}, {"P2", 10.f}} };
        // MYMA2: 通达信式 —— 数据来自内部 CLOSE，只暴露周期参数 P1（默认 10）
        res.reg["MYMA2"] = { "OUT:MA(CLOSE,P1);", {{"P1", 10.f}} };
        // MYKDJ: 多输出，无参数（数据来自内部 CLOSE）
        res.reg["MYKDJ"] = { "K:MA(C,9); D:MA(C,3);", {} };
        // 循环引用 A<->B
        res.reg["AREF"]  = { "X:=BREF();", {} };
        res.reg["BREF"]  = { "Y:=AREF();", {} };

        EvalResult r, oracle;

        // 13.1 序列参数 + 显式周期
        Check("MYMA(CLOSE,5) 解析", EvalWith("X:=MYMA(CLOSE,5);", frame, r, &res));
        Eval("X:=MA(CLOSE,5);", frame, oracle);
        CompareSeries("  MYMA(CLOSE,5)==MA(CLOSE,5)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.2 指定输出线 MYMA.OUT(...)
        Check("MYMA.OUT(CLOSE,5) 解析", EvalWith("X:=MYMA.OUT(CLOSE,5);", frame, r, &res));
        CompareSeries("  MYMA.OUT==MA(CLOSE,5)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.3 省略周期 -> 用默认参数（P2=10）
        Check("MYMA(CLOSE) 解析（默认 P2=10）", EvalWith("X:=MYMA(CLOSE);", frame, r, &res));
        Eval("X:=MA(CLOSE,10);", frame, oracle);
        CompareSeries("  MYMA(CLOSE)==MA(CLOSE,10)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.4 序列参数本身也是表达式
        Check("MYMA(MA(C,2),5) 解析", EvalWith("X:=MYMA(MA(C,2),5);", frame, r, &res));
        Eval("X:=MA(MA(C,2),5);", frame, oracle);
        CompareSeries("  MYMA(MA(C,2),5)==MA(MA(C,2),5)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.5 通达信式：数据来自内部 CLOSE，只传周期
        Check("MYMA2(5) 解析", EvalWith("X:=MYMA2(5);", frame, r, &res));
        Eval("X:=MA(CLOSE,5);", frame, oracle);
        CompareSeries("  MYMA2(5)==MA(CLOSE,5)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));
        Check("MYMA2(20) 解析", EvalWith("X:=MYMA2(20);", frame, r, &res));
        Eval("X:=MA(CLOSE,20);", frame, oracle);
        CompareSeries("  MYMA2(20)==MA(CLOSE,20)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.6 多输出选择
        Check("MYKDJ.K() 解析", EvalWith("X:=MYKDJ.K();", frame, r, &res));
        Eval("X:=MA(C,9);", frame, oracle);
        CompareSeries("  MYKDJ.K()==MA(C,9)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));
        Check("MYKDJ.D() 解析", EvalWith("X:=MYKDJ.D();", frame, r, &res));
        Eval("X:=MA(C,3);", frame, oracle);
        CompareSeries("  MYKDJ.D()==MA(C,3)",
                      r.data_of("X"), r.length_of("X"),
                      oracle.data_of("X"), oracle.length_of("X"));

        // 13.7 循环引用：直接解析应返回 Cycle
        {
            dsl::ResolveStatus st = dsl::ResolveStatus::Ok;
            const dsl::CompiledFormula* cf = res.Resolve("AREF", &st);
            Check("AREF 循环引用 -> null", cf == nullptr);
            Check("  status==Cycle", st == dsl::ResolveStatus::Cycle);
        }
        // 13.8 循环引用：求值报错
        EvalResult rcyc;
        Check("AREF() 求值报循环引用", !EvalWith("X:=AREF();", frame, rcyc, &res));
        Check("  信息含'循环引用'", rcyc.message.find("循环引用") != std::string::npos);

        // 13.9 引用不存在的公式：求值报错
        EvalResult rmiss;
        Check("NOPE() 求值报不存在", !EvalWith("X:=NOPE();", frame, rmiss, &res));
        Check("  信息含'不存在'", rmiss.message.find("不存在") != std::string::npos);

        // 13.10 引用不存在的输出线：求值报错
        EvalResult rbad;
        Check("MYMA.ZZZ(CLOSE,5) 报错", !EvalWith("X:=MYMA.ZZZ(CLOSE,5);", frame, rbad, &res));
        Check("  信息含'无输出'", rbad.message.find("无输出") != std::string::npos);
    }

    std::printf("\n========================================\n");
    std::printf("通过 %d / %d，失败 %d\n", g_total - g_fail, g_total, g_fail);
    std::printf("========================================\n");
    return g_fail == 0 ? 0 : 1;
}
