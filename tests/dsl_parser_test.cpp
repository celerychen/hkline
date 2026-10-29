// ============================================================
// DSL 语法分析器 · 自测
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md
//
// 核心验证：
//   1) 单元用例（各语法构造）
//   2) **996 条真实通达信公式全量解析回归**——语法器必须能解析全部真实语料
//   3) AST 结构验证（:= 与 : 的区分、优先级、绘图属性）
// ============================================================
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "dsl/Ast.h"
#include "dsl/Lexer.h"
#include "dsl/Parser.h"

using namespace dsl;

namespace {

int g_total = 0;
int g_fail  = 0;

void Check(const char* what, bool ok) {
    ++g_total;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

// 解析并返回是否成功
bool TryParse(const std::string& src, Formula& f, ParseError& e) {
    return ParseSource(src, f, e);
}

// 找到第一条指定类型的语句
const Stmt* FindStmt(const Formula& f, NodeType t) {
    for (const auto& s : f.stmts)
        if (s && s->type == t) return s.get();
    return nullptr;
}

// 判断语句是否"完整"（用于区分语料截断与真语法错误）
//   完整 = 括号平衡 且 以 ';' 或 '{' 结尾
bool IsCompleteStatement(const std::string& line) {
    std::string t = line;
    while (!t.empty() && (t.back() == ' ' || t.back() == '\r')) t.pop_back();
    int bal = 0;
    bool in_str = false;
    for (char ch : t) {
        if (ch == '\'') { in_str = !in_str; continue; }
        if (in_str) continue;
        if (ch == '(') ++bal;
        else if (ch == ')') --bal;
    }
    if (bal != 0) return false;
    return !t.empty() && (t.back() == ';' || t.back() == '{');
}

// 统计 AST 中某类型节点数
int CountNodes(const Expr* e, NodeType t) {
    if (!e) return 0;
    int n = (e->type == t) ? 1 : 0;
    n += CountNodes(e->object.get(), t);
    for (const auto& a : e->args) n += CountNodes(a.get(), t);
    return n;
}

// 找出某个二元运算符
const Expr* FindBinary(const Expr* e, const char* op) {
    if (!e) return nullptr;
    if (e->type == NodeType::kBinary && e->op == op) return e;
    const Expr* r = FindBinary(e->object.get(), op);
    if (r) return r;
    for (const auto& a : e->args) {
        r = FindBinary(a.get(), op);
        if (r) return r;
    }
    return nullptr;
}

}  // namespace

// ============================================================
int main() {
    // ---------------- 1. 基本语句 ----------------
    std::printf("=== 1. 基本语句 ===\n");
    {
        Formula f; ParseError e;
        Check("解析 A:=MA(C,5);", TryParse("A:=MA(C,5);", f, e));
        Check("  1 条语句", f.stmts.size() == 1);
        Check("  类型是 kAssign", f.stmts[0]->type == NodeType::kAssign);
        Check("  变量名 A", f.stmts[0]->name == "A");
        Check("  输出线计数 0", f.output_count() == 0);

        Check("解析 A:MA(C,5);", TryParse("A:MA(C,5);", f, e));
        Check("  类型是 kOutput", f.stmts[0]->type == NodeType::kOutput);
        Check("  输出线计数 1", f.output_count() == 1);

        // 多语句
        Check("解析多条语句", TryParse("A:=1;B:=2;C:3;", f, e));
        Check("  3 条语句", f.stmts.size() == 3);
        Check("  输出线 1 条", f.output_count() == 1);
    }

    // ---------------- 2. 表达式优先级 ----------------
    std::printf("\n=== 2. 表达式优先级 ===\n");
    {
        Formula f; ParseError e;
        // A+B*C  →  A + (B*C)  （* 优先）
        Check("解析 A+B*C", TryParse("X:=A+B*C;", f, e));
        const Expr* top = f.stmts[0]->expr.get();
        Check("  顶层是 '+'", top && top->type == NodeType::kBinary && top->op == "+");
        Check("  右子树是 '*'", top && !top->args.empty() &&
              top->args[0]->type == NodeType::kBinary && top->args[0]->op == "*");

        // A*B+C  →  (A*B) + C
        Check("解析 A*B+C", TryParse("X:=A*B+C;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是 '+'", top && top->op == "+");
        Check("  左子树是 '*'", top && top->object && top->object->op == "*");

        // 括号改变优先级：A+(B*C) 与 A+B*C 结构相同（这里验证 A*(B+C)）
        Check("解析 A*(B+C)", TryParse("X:=A*(B+C);", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是 '*'", top && top->op == "*");
        Check("  右子树是 '+'", top && !top->args.empty() && top->args[0]->op == "+");

        // AND 优先于 OR：A AND B OR C  →  (A AND B) OR C
        Check("解析 A AND B OR C", TryParse("X:=A AND B OR C;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是 OR", top && top->op == "OR");
        Check("  左子树是 AND", top && top->object && top->object->op == "AND");

        // 比较优先于 AND：A>B AND C<D  →  (A>B) AND (C<D)
        Check("解析 A>B AND C<D", TryParse("X:=A>B AND C<D;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是 AND", top && top->op == "AND");
        Check("  左子树是 '>'", top && top->object && top->object->op == ">");

        // NOT 优先于比较：NOT A=B  →  NOT(A=B)
        Check("解析 NOT A=B", TryParse("X:=NOT A=B;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是 NOT", top && top->type == NodeType::kUnary && top->op == "NOT");
        Check("  操作数是 '='", top && top->object && top->object->op == "=");

        // 一元负号
        Check("解析 -A", TryParse("X:=-A;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  顶层是一元 '-'", top && top->type == NodeType::kUnary && top->op == "-");

        // 链式比较不支持（A>B>C 解析为 (A>B)>C，与通达信一致）
        Check("解析 A>B>C（链式）", TryParse("X:=A>B>C;", f, e));
        top = f.stmts[0]->expr.get();
        Check("  是嵌套比较", top && top->op == ">" && top->object && top->object->op == ">");
    }

    // ---------------- 3. 运算符归一化 ----------------
    std::printf("\n=== 3. 运算符归一化 ===\n");
    {
        Formula f; ParseError e;
        TryParse("X:=A AND B;", f, e);
        Check("AND 关键字 → op=AND", f.stmts[0]->expr->op == "AND");
        TryParse("X:=A&&B;", f, e);
        Check("&& → op=AND", f.stmts[0]->expr->op == "AND");
        TryParse("X:=A OR B;", f, e);
        Check("OR 关键字 → op=OR", f.stmts[0]->expr->op == "OR");
        TryParse("X:=A||B;", f, e);
        Check("|| → op=OR", f.stmts[0]->expr->op == "OR");
        TryParse("X:=A==B;", f, e);
        Check("== → op==", f.stmts[0]->expr->op == "=");
        TryParse("X:=A=B;", f, e);
        Check("= → op==", f.stmts[0]->expr->op == "=");
        TryParse("X:=A<>B;", f, e);
        Check("<> 保留原样", f.stmts[0]->expr->op == "<>");
        TryParse("X:=A!=B;", f, e);
        Check("!= 保留原样", f.stmts[0]->expr->op == "!=");
    }

    // ---------------- 4. 函数调用 ----------------
    std::printf("\n=== 4. 函数调用 ===\n");
    {
        Formula f; ParseError e;
        Check("解析 MA(C,5)", TryParse("X:=MA(C,5);", f, e));
        const Expr* fn = f.stmts[0]->expr.get();
        Check("  是函数节点", fn && fn->type == NodeType::kFunction);
        Check("  函数名 MA", fn && fn->name == "MA");
        Check("  2 个参数", fn && fn->args.size() == 2);
        Check("  参数1 是变量 C", fn && fn->args[0]->type == NodeType::kVariable);
        Check("  参数2 是数字 5", fn && fn->args[1]->type == NodeType::kNumber);

        Check("解析无参函数 ISLASTBAR()", TryParse("X:=ISLASTBAR();", f, e));
        fn = f.stmts[0]->expr.get();
        Check("  0 个参数", fn && fn->args.empty());

        // 嵌套调用
        Check("解析嵌套 MA(MAX(C,1),5)", TryParse("X:=MA(MAX(C,1),5);", f, e));
        fn = f.stmts[0]->expr.get();
        Check("  内层是 MAX", fn && fn->args[0]->type == NodeType::kFunction &&
                              fn->args[0]->name == "MAX");

        // 函数名大小写归一
        TryParse("X:=ma(c,5);", f, e);
        Check("小写函数名归一为 MA", f.stmts[0]->expr->name == "MA");
    }

    // ---------------- 5. 成员访问 / 周期后缀 ----------------
    std::printf("\n=== 5. 成员访问与周期后缀 ===\n");
    {
        Formula f; ParseError e;
        Check("解析 KDJ.K", TryParse("X:=KDJ.K;", f, e));
        const Expr* m = f.stmts[0]->expr.get();
        Check("  是成员节点", m && m->type == NodeType::kMember);
        Check("  成员名 K", m && m->name == "K");
        Check("  对象是 KDJ", m && m->object && m->object->name == "KDJ");

        Check("解析 CLOSE#WEEK", TryParse("X:=CLOSE#WEEK;", f, e));
        const Expr* p = f.stmts[0]->expr.get();
        Check("  是周期节点", p && p->type == NodeType::kPeriod);
        Check("  周期名 WEEK", p && p->period == "WEEK");
        Check("  对象是 CLOSE", p && p->object && p->object->name == "CLOSE");

        // 后缀链组合：KDJ.K#WEEK(N,3,3) —— 成员访问 + 周期后缀 + 带参调用
        {
            const bool ok = TryParse("X:=KDJ.K#WEEK(N,3,3);", f, e);
            Check("解析 KDJ.K#WEEK(N,3,3)", ok);
            const Expr* fn = ok ? f.stmts[0]->expr.get() : nullptr;
            Check("  顶层是函数", fn && fn->type == NodeType::kFunction);
            Check("  3 个参数", fn && fn->args.size() == 3);
            Check("  被调对象是周期节点", fn && fn->object &&
                                        fn->object->type == NodeType::kPeriod);
            Check("  周期是 WEEK", fn && fn->object &&
                                     fn->object->period == "WEEK");
            Check("  周期对象是成员节点", fn && fn->object && fn->object->object &&
                                          fn->object->object->type == NodeType::kMember);
            Check("  成员名 K", fn && fn->object && fn->object->object &&
                                 fn->object->object->name == "K");
        }
        // Param#1（数字周期后缀）
        {
            const bool ok = TryParse("X:=N(Param#1);", f, e);
            Check("解析 Param#1", ok);
        }
        // SAR.SAR
        {
            const bool ok = TryParse("X:=C>SAR.SAR;", f, e);
            Check("解析 SAR.SAR", ok);
        }
    }

    // ---------------- 6. 绘图属性 ----------------
    std::printf("\n=== 6. 绘图属性 ===\n");
    {
        Formula f; ParseError e;
        bool ok = TryParse("A:MA(C,5),COLORRED;", f, e);
        Check("解析 A:MA(C,5),COLORRED", ok);
        Check("  1 个属性", ok && f.stmts.size() == 1 && f.stmts[0]->attrs.size() == 1);
        Check("  属性名 COLORRED", ok && f.stmts.size() == 1 &&
                                  !f.stmts[0]->attrs.empty() &&
                                  f.stmts[0]->attrs[0].name == "COLORRED");

        ok = TryParse("A:MA(C,5),COLORRED,LINETHICK2;", f, e);
        Check("解析多属性", ok);
        Check("  2 个属性", ok && f.stmts.size() == 1 && f.stmts[0]->attrs.size() == 2);
        Check("  属性2 LINETHICK2", ok && f.stmts.size() == 1 &&
                                    f.stmts[0]->attrs.size() > 1 &&
                                    f.stmts[0]->attrs[1].name == "LINETHICK2");

        // 函数参数里的逗号不应被当成属性分隔
        ok = TryParse("A:MA(C,5);", f, e);
        Check("解析 A:MA(C,5)", ok);
        Check("  无属性（括号内逗号不算）", ok && f.stmts.size() == 1 &&
                                         f.stmts[0]->attrs.empty());

        ok = TryParse("A:MA(C,5),COLORRED,PLOTLINE(1,A);", f, e);
        Check("解析 A:MA(C,5),COLORRED,PLOTLINE(1,A)", ok);
        Check("  2 个属性", ok && f.stmts.size() == 1 && f.stmts[0]->attrs.size() == 2);
        Check("  属性2 带参数", ok && f.stmts.size() == 1 &&
                              f.stmts[0]->attrs.size() > 1 &&
                              !f.stmts[0]->attrs[1].argument.empty());

        // NODRAW
        ok = TryParse("A:MA(C,5),NODRAW;", f, e);
        Check("解析 NODRAW", ok);
        Check("  属性 NODRAW", ok && f.stmts.size() == 1 &&
                              !f.stmts[0]->attrs.empty() &&
                              f.stmts[0]->attrs[0].name == "NODRAW");

        // 末尾逗号（语料实证 A:PLOYLINE(1,A),COLORBROWN,;）
        ok = TryParse("A:PLOYLINE(1,A),COLORBROWN,;", f, e);
        Check("解析尾逗号形式", ok);
        Check("  1 个属性", ok && f.stmts.size() == 1 && f.stmts[0]->attrs.size() == 1);
        Check("  属性 COLORBROWN", ok && f.stmts.size() == 1 &&
                                  !f.stmts[0]->attrs.empty() &&
                                  f.stmts[0]->attrs[0].name == "COLORBROWN");
    }

    // ---------------- 7. 错误处理 ----------------
    std::printf("\n=== 7. 错误处理 ===\n");
    {
        Formula f; ParseError e;
        Check("缺分号报错", !TryParse("A:=1", f, e));
        Check("  错误信息非空", !e.message.empty());
        Check("保留字作变量名报错", !TryParse("AND:=1;", f, e));
        Check("缺右括号报错", !TryParse("X:=MA(C,5;", f, e));
        Check("缺表达式报错", !TryParse("X:=;", f, e));
        Check("空源不崩", !TryParse("", f, e) || f.stmts.empty());
    }

    // ---------------- 8. 真实语料全量解析回归 ----------------
    std::printf("\n=== 8. 真实语料全量解析回归（996 条通达信公式）===\n");
    {
        std::ifstream fin("_tools/calc_formulas.txt");
        Check("语料文件可打开", fin.good());
        if (!fin.good()) {
            std::printf("  [WARN] 找不到语料文件，跳过\n");
        } else {
            std::string line;
            int total = 0, failed = 0, stmts = 0, outputs = 0, dirty = 0, truncated = 0;
            std::map<std::string, int> err_kinds;
            int first_bad = 0;
            std::string first_bad_text, first_bad_msg;

            while (std::getline(fin, line)) {
                if (line.empty()) continue;
                ++total;
                Formula f;
                ParseError e;
                if (!ParseSource(line, f, e)) {
                    // 脏数据：文件路径（抽取时混入）
                    // 脏数据判据：只认 Windows 路径特征 ":\"
                    // （不能用 "第 2 字符是 ':'"——那会把 "A:= ..." 这类正常公式误判）
                    const bool looks_like_path =
                        (line.find(":\\") != std::string::npos);
                    if (looks_like_path) { ++dirty; continue; }

                    // **语料截断**判据：语句本身不完整 —— 括号不平衡 或 未以 ';'/'{' 结尾。
                    // 语料是按定长切块抽取的，切断处必然留下半个公式（如 `A10:=CROSS(`）。
                    // 这类失败**不是语法器的错**，必须与真语法错误区分开。
                    if (!IsCompleteStatement(line)) { ++truncated; continue; }

                    ++failed;
                    err_kinds[e.message]++;
                    if (first_bad == 0) {
                        first_bad = total;
                        first_bad_text = line;
                        first_bad_msg = e.message;
                    }
                    continue;
                }
                stmts += (int)f.stmts.size();
                outputs += f.output_count();
            }
            std::printf("  语料 %d 条，解析出语句 %d 条（其中输出线 %d 条）\n",
                        total, stmts, outputs);
            std::printf("  解析失败 %d 条（语料截断 %d 条 + 脏数据 %d 条已剔除）\n",
                        failed, truncated, dirty);
            Check("无真语法错误（失败项全为语料截断）", failed == 0);
            Check("脏数据条数很小（<=2）", dirty <= 2);
            Check("语料截断数合理（50~70）", truncated >= 50 && truncated <= 70);
            Check("解析出足够语句", stmts > 900);
            if (failed > 0) {
                std::printf("  首个失败（行 %d）: %s\n    原因: %s\n",
                            first_bad, first_bad_text.c_str(), first_bad_msg.c_str());
                for (const auto& kv : err_kinds)
                    std::printf("    %s x%d\n", kv.first.c_str(), kv.second);
            }
        }
    }

    // ---------------- 9. 语料里的 := / : 比例 ----------------
    std::printf("\n=== 9. 语料统计（:= 中间变量 vs : 输出线）===\n");
    {
        std::ifstream fin("_tools/calc_formulas.txt");
        if (fin.good()) {
            std::string line;
            int n_assign = 0, n_output = 0;
            while (std::getline(fin, line)) {
                if (line.empty()) continue;
                Formula f;
                ParseError e;
                if (!ParseSource(line, f, e)) continue;
                for (const auto& s : f.stmts) {
                    if (s->type == NodeType::kAssign) ++n_assign;
                    else if (s->type == NodeType::kOutput) ++n_output;
                }
            }
            std::printf("  中间变量(:=) %d 条，输出线(:) %d 条\n", n_assign, n_output);
            Check("两类语句都存在", n_assign > 100 && n_output > 100);
            // 官方文档：输出线最多 50 条/公式；语料里单条语句不会有输出线超限
            Check("输出线数量合理", n_output > n_assign / 2);
        }
    }

    std::printf("\n========================================\n");
    std::printf("通过 %d / %d，失败 %d\n", g_total - g_fail, g_total, g_fail);
    std::printf("========================================\n");
    return g_fail == 0 ? 0 : 1;
}
