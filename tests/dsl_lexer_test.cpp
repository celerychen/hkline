// ============================================================
// DSL 词法分析器 · 自测
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md
//
// 核心验证：**996 条真实通达信公式全量回归**——
// 这是最硬的证据：词法器必须能无错扫过全部真实语料。
// 语料来自 _tools/calc_formulas.txt（从通达信 TCalc64.dll 抽取的真实公式）。
// ============================================================
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "dsl/Token.h"
#include "dsl/Lexer.h"

using namespace dsl;

namespace {

int g_total = 0;
int g_fail  = 0;

void Check(const char* what, bool ok) {
    ++g_total;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

// 便捷：扫一段源码，返回记号（失败时为空）
std::vector<Token> Scan(const std::string& src, bool* ok_out = nullptr) {
    std::vector<Token> toks;
    LexError err;
    const bool ok = Tokenize(src, toks, err);
    if (ok_out) *ok_out = ok;
    if (!ok) return {};
    return toks;
}

// 取第 i 个记号的类型
TokenType TypeAt(const std::vector<Token>& toks, size_t i) {
    return i < toks.size() ? toks[i].type : TokenType::kEnd;
}
// 取第 i 个记号的文本
std::string TextAt(const std::vector<Token>& toks, size_t i) {
    return i < toks.size() ? toks[i].text : std::string("<越界>");
}

}  // namespace

// ============================================================
int main(int argc, char** argv) {
    // ---------------- 1. 记号分类 ----------------
    std::printf("=== 1. 记号分类 ===\n");
    {
        bool ok = false;
        // 注意：记号数**含末尾的 kEnd**，所以 "A1:=MA(CLOSE,5);" 是 9+1=10 个
        const std::vector<Token> t = Scan("A1:=MA(CLOSE,5);", &ok);
        Check("扫出 10 个记号（含 kEnd）", ok && t.size() == 10);
        Check("IDENT A1",   TypeAt(t, 0) == TokenType::kIdentifier && TextAt(t, 0) == "A1");
        Check("ASSIGN :=",  TypeAt(t, 1) == TokenType::kAssign);
        Check("IDENT MA",   TypeAt(t, 2) == TokenType::kIdentifier && TextAt(t, 2) == "MA");
        Check("LPAREN",     TypeAt(t, 3) == TokenType::kLParen);
        Check("IDENT CLOSE",TypeAt(t, 4) == TokenType::kIdentifier);
        Check("COMMA",      TypeAt(t, 5) == TokenType::kComma);
        Check("NUMBER 5",   TypeAt(t, 6) == TokenType::kNumber && TextAt(t, 6) == "5");
        Check("RPAREN",     TypeAt(t, 7) == TokenType::kRParen);
        Check("SEMICOLON",  TypeAt(t, 8) == TokenType::kSemicolon);
    }

    // ---------------- 2. 大小写归一化 ----------------
    std::printf("\n=== 2. 大小写归一化（通达信不敏感）===\n");
    {
        const std::vector<Token> a = Scan("ma(close,5)");
        const std::vector<Token> b = Scan("MA(CLOSE,5)");
        Check("ma -> MA",   TextAt(a, 0) == "MA");
        Check("close -> CLOSE", TextAt(a, 2) == "CLOSE");
        Check("两组记号数一致", a.size() == b.size());
        bool same = a.size() == b.size();
        for (size_t i = 0; i < a.size() && same; ++i)
            if (a[i].type != b[i].type || a[i].text != b[i].text) same = false;
        Check("ma(...) 与 MA(...) 记号流完全相同", same);
    }

    // ---------------- 3. 双字符运算符 ----------------
    std::printf("\n=== 3. 双字符运算符 ===\n");
    {
        struct Case { const char* src; TokenType t1; TokenType t2; };
        const Case cases[] = {
            { ":=",  TokenType::kAssign,        TokenType::kEnd },
            { "==",  TokenType::kEqualEqual,    TokenType::kEnd },
            { "!=",  TokenType::kNotEqual,      TokenType::kEnd },
            { "<>",  TokenType::kNotEqual,      TokenType::kEnd },
            { "<=",  TokenType::kLessEqual,     TokenType::kEnd },
            { ">=",  TokenType::kGreaterEqual,  TokenType::kEnd },
            { "&&",  TokenType::kAnd,           TokenType::kEnd },
            { "||",  TokenType::kOr,            TokenType::kEnd },
        };
        for (const Case& c : cases) {
            bool ok = false;
            const std::vector<Token> t = Scan(c.src, &ok);
            Check(c.src, ok && t.size() == 2 && t[0].type == c.t1 && t[1].type == c.t2);
        }
        // 单字符运算符（{ } 是注释，不在此列）
        const char* singles = "+-*/%^=<>!:,;()[]$";
        for (const char* p = singles; *p; ++p) {
            const std::string src(1, *p);
            bool ok = false;
            const std::vector<Token> t = Scan(src, &ok);
            Check("单字符运算符", ok && t.size() == 2 && t[0].type != TokenType::kEnd);
        }
    }

    // ---------------- 3b. 运算符归一化（反编译实证）----------------
    std::printf("\n=== 3b. 运算符归一化名 ===\n");
    {
        // 通达信编译器内部归一化（01_FUN_18009e090.c:1283~1306）：
        //     "&&"/"AND" -> "AND" ; "||"/"OR" -> "OR" ; "==" -> "="
        bool ok = false;
        std::vector<Token> t = Scan("A&&B", &ok);
        Check("&& 归一化为 AND", ok && t.size()==4 && t[1].OpName()==std::string("AND"));

        t = Scan("A AND B", &ok);
        Check("AND 关键字形态", ok && t.size()==4 && t[1].type==TokenType::kAndWord);
        Check("  AND 归一化名也是 AND", ok && t.size()==4 && t[1].OpName()==std::string("AND"));

        t = Scan("A||B", &ok);
        Check("|| 归一化为 OR", ok && t.size()==4 && t[1].OpName()==std::string("OR"));

        t = Scan("A OR B", &ok);
        Check("OR 关键字形态", ok && t.size()==4 && t[1].type==TokenType::kOrWord);
        Check("  OR 归一化名也是 OR", ok && t.size()==4 && t[1].OpName()==std::string("OR"));

        // "==" 归一化成 "="（裸 = 才是规范形式）
        t = Scan("A==B", &ok);
        Check("== 归一化为 =", ok && t.size()==4 && t[1].OpName()==std::string("="));
        t = Scan("A=B", &ok);
        Check("= 本身就是 =", ok && t.size()==4 && t[1].OpName()==std::string("="));
        {
            // 注意：不能对临时 vector 取下标（析构后是 UB），必须用中间变量
            const std::vector<Token> teq = Scan("A=B", &ok);
            const std::vector<Token> teq2 = Scan("A==B", &ok);
            Check("= 与 == 归一化后同名",
                  ok && teq.size()==4 && teq2.size()==4 &&
                  std::string(teq[1].OpName())==std::string(teq2[1].OpName()));
        }

        // NOT 是关键字形式（通达信类型表里没有它，只有 ! ）
        {
            const std::vector<Token> tnot = Scan("NOT(A)", &ok);
            Check("NOT 关键字形态", ok && tnot.size()==5 && tnot[0].type==TokenType::kNotWord);
            const std::vector<Token> tbang = Scan("!(A)", &ok);
            Check("! 是符号形态", ok && tbang.size()==5 && tbang[0].type==TokenType::kNot);
        }

        // 通达信类型号（= 优先级序），对照规范 §8.9
        Check("类型号 ':'=0",    TokenTypeIdOf(TokenType::kColon)==0);
        Check("类型号 ':='=1",   TokenTypeIdOf(TokenType::kAssign)==1);
        Check("类型号 '*'=5",    TokenTypeIdOf(TokenType::kStar)==5);
        Check("类型号 '='=12",   TokenTypeIdOf(TokenType::kEqual)==12);
        Check("类型号 '=='=13",  TokenTypeIdOf(TokenType::kEqualEqual)==13);
        Check("类型号 '&&'=28",  TokenTypeIdOf(TokenType::kAnd)==28);
        Check("类型号 'AND'=30", TokenTypeIdOf(TokenType::kAndWord)==30);
        Check("非运算符返回 -1", TokenTypeIdOf(TokenType::kIdentifier)==-1);
    }

    // ---------------- 4. 数字 / 字符串 ----------------
    std::printf("\n=== 4. 数字与字符串 ===\n");
    {
        bool ok = false;
        std::vector<Token> t = Scan("1 20 0.98 1.05 3000");
        Check("5 个数字", t.size() == 6);
        Check("整数 1",    TypeAt(t,0)==TokenType::kNumber && TextAt(t,0)=="1");
        Check("整数 20",   TextAt(t,1)=="20");
        Check("小数 0.98", TextAt(t,2)=="0.98");
        Check("小数 1.05", TextAt(t,3)=="1.05");
        Check("整数 3000", TextAt(t,4)=="3000");

        // 前导小数点 ".5"
        t = Scan(".5", &ok);
        Check("前导小数点 .5", ok && t.size()==2 && TypeAt(t,0)==TokenType::kNumber && TextAt(t,0)==".5");

        // 字符串
        t = Scan("'399001'", &ok);
        Check("字符串 '399001'", ok && t.size()==2 && TypeAt(t,0)==TokenType::kString
                                    && TextAt(t,0)=="399001");
        t = Scan("' '", &ok);
        Check("单空格字符串", ok && t.size()==2 && TypeAt(t,0)==TokenType::kString
                                 && TextAt(t,0)==" ");

        // 未闭合字符串 → 报错
        LexError err;
        std::vector<Token> bad;
        Check("未闭合字符串报错", !Tokenize("'abc", bad, err));
        Check("  错误信息非空", !err.message.empty());
    }

    // ---------------- 5. 周期后缀 # ----------------
    std::printf("\n=== 5. 周期后缀 # ===\n");
    {
        bool ok = false;
        const std::vector<Token> t = Scan("KDJ.K#WEEK", &ok);
        Check("KDJ.K#WEEK 扫出 5 个记号", ok && t.size() == 6);
        Check("  KDJ",  TypeAt(t,0)==TokenType::kIdentifier && TextAt(t,0)=="KDJ");
        Check("  .",    TypeAt(t,1)==TokenType::kDot);
        Check("  K",    TypeAt(t,2)==TokenType::kIdentifier);
        Check("  #",    TypeAt(t,3)==TokenType::kPeriodMark);
        Check("  WEEK", TypeAt(t,4)==TokenType::kIdentifier && TextAt(t,4)=="WEEK");

        const std::vector<Token> t2 = Scan("Param#2", &ok);
        Check("Param#2 扫出 4 个记号", ok && t2.size() == 4);
        Check("  #", TypeAt(t2,1)==TokenType::kPeriodMark);
        Check("  2", TypeAt(t2,2)==TokenType::kNumber);
    }

    // ---------------- 6. 花括号 = 块注释（可跨行）----------------
    std::printf("\n=== 6. 花括号为块注释 ===\n");
    {
        bool ok = false;
        // 官方语法：{ 简单均线指标 } —— 注释内容被跳过
        const std::vector<Token> t = Scan("{ 简单均线指标 } MA5:MA(C,5);", &ok);
        Check("注释被跳过", ok && t.size() == 10);
        Check("  首记号是 MA5", t.size() > 0 && t[0].type == TokenType::kIdentifier
                                   && t[0].text == "MA5");

        // 跨行注释（"A:=1;" 在第 1 行，注释占 2~4 行，"B:=2;" 在第 5 行）
        const std::vector<Token> t2 = Scan("A:=1;\n{ 多行\n注释\n}\nB:=2;", &ok);
        Check("跨行注释被跳过", ok && t2.size() == 9);
        Check("  注释后的 B 可识别", t2.size() > 4 && t2[4].text == "B");
        Check("  注释后行号正确", t2.size() > 4 && t2[4].line == 5);

        // 未闭合（语料切块产物）：吞掉剩余，不报错
        const std::vector<Token> t3 = Scan("A0:=1;{", &ok);
        Check("未闭合 '{' 不报错", ok);
        Check("  剩余被吞掉", t3.size() == 5);

        // 语料形态：';' 后紧跟 '{'（原文件里是 '{...}' 注释块）
        const std::vector<Token> t4 = Scan("A0:=((C>O*1.08));{", &ok);
        Check("语料形态正常扫过", ok && t4.size() == 13);
    }

    // ---------------- 6b. 跨品种引用 $ ----------------
    std::printf("\n=== 6b. 跨品种引用 $ ===\n");
    {
        bool ok = false;
        const std::vector<Token> t = Scan("'000001$CLOSE'", &ok);
        Check("字符串内 $ 不分词", ok && t.size() == 2 && TypeAt(t,0) == TokenType::kString);
        const std::vector<Token> t2 = Scan("$", &ok);
        Check("裸 $ 是独立记号", ok && t2.size() == 2 && TypeAt(t2,0) == TokenType::kDollar);
    }

    // ---------------- 7. 位置与行号 ----------------
    std::printf("\n=== 7. 位置与行号 ===\n");
    {
        bool ok = false;
        const std::vector<Token> t = Scan("A:=1;\nB:=2;", &ok);
        Check("8 个记号", ok && t.size() == 9);
        Check("B 在第 2 行", t.size() > 4 && t[4].line == 2);
        Check("  B 文本", t.size() > 4 && t[4].text == "B");
        Check("  偏移正确", t.size() > 4 && t[4].pos == 6);
    }

    // ---------------- 8. 错误处理 ----------------
    std::printf("\n=== 8. 错误处理 ===\n");
    {
        LexError err;
        std::vector<Token> bad;
        Check("非法字符报错", !Tokenize("A@B", bad, err));
        Check("  错误含位置", err.pos > 0);
        Check("  错误含行号", err.line >= 1);

        // 只报第一个错误
        err = LexError();
        std::vector<Token> bad2;
        Check("多个非法字符也只报一个", !Tokenize("A@B@C", bad2, err));
    }

    // ---------------- 9. 真实语料全量回归 ----------------
    std::printf("\n=== 9. 真实语料全量回归（996 条通达信公式）===\n");
    {
        std::ifstream fin("_tools/calc_formulas.txt");
        Check("语料文件可打开", fin.good());
        if (!fin.good()) {
            std::printf("  [WARN] 找不到 _tools/calc_formulas.txt，跳过语料回归\n");
        } else {
            std::string line;
            int total = 0, failed = 0, tokens = 0;
            int dirty = 0;                       // 语料脏数据（非公式内容）
            std::map<std::string, int> err_kinds;
            int first_bad_line = 0;
            std::string first_bad_text;

            while (std::getline(fin, line)) {
                if (line.empty()) continue;
                ++total;
                std::vector<Token> toks;
                LexError err;
                if (!Tokenize(line, toks, err)) {
                    // 语料脏数据：抽取时混入了非公式内容（如文件路径）。
                    // 判据：含 Windows 盘符路径特征 ":\ " 或以盘符开头。
                    // 脏数据判据：只认 Windows 路径特征 ":\"
                    // （不能用 "第 2 字符是 ':'"——那会把 "A:= ..." 这类正常公式误判）
                    const bool looks_like_path =
                        (line.find(":\\") != std::string::npos);
                    if (looks_like_path) { ++dirty; continue; }
                    ++failed;
                    err_kinds[err.message]++;
                    if (first_bad_line == 0) {
                        first_bad_line = total;
                        first_bad_text = line;
                    }
                    continue;
                }
                tokens += (int)toks.size();
            }
            std::printf("  语料 %d 条，累计记号 %d 个\n", total, tokens);
            std::printf("  扫描失败 %d 条（脏数据 %d 条已剔除）\n", failed, dirty);
            Check("全部语料无词法错误", failed == 0);
            Check("脏数据条数很小（<=5）", dirty <= 5);
            if (failed > 0) {
                std::printf("  首个失败（行 %d）: %s\n", first_bad_line, first_bad_text.c_str());
                for (const auto& kv : err_kinds)
                    std::printf("    %s x%d\n", kv.first.c_str(), kv.second);
            }
        }
    }

    // ---------------- 10. 语料记号类型分布（回归基线）----------------
    std::printf("\n=== 10. 记号类型分布（回归基线）===\n");
    {
        std::ifstream fin("_tools/calc_formulas.txt");
        if (fin.good()) {
            std::map<int, int> hist;
            std::string line;
            int ident = 0, number = 0, str = 0, period = 0;
            while (std::getline(fin, line)) {
                if (line.empty()) continue;
                std::vector<Token> toks;
                LexError err;
                if (!Tokenize(line, toks, err)) continue;
                for (const Token& t : toks) {
                    hist[(int)t.type]++;
                    if (t.type == TokenType::kIdentifier) ++ident;
                    else if (t.type == TokenType::kNumber) ++number;
                    else if (t.type == TokenType::kString) ++str;
                    else if (t.type == TokenType::kPeriodMark) ++period;
                }
            }
            std::printf("  标识符 %d, 数字 %d, 字符串 %d, 周期符# %d\n",
                        ident, number, str, period);
            Check("语料含标识符", ident > 1000);
            Check("语料含数字", number > 100);
            Check("语料含字符串", str >= 3);
            Check("语料含周期符#", period >= 3);
        }
    }

    std::printf("\n========================================\n");
    std::printf("通过 %d / %d，失败 %d\n", g_total - g_fail, g_total, g_fail);
    std::printf("========================================\n");
    (void)argc; (void)argv;
    return g_fail == 0 ? 0 : 1;
}
