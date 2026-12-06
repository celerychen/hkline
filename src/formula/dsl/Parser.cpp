#include "Parser.h"

#include <cstdlib>
#include <cstring>

#include "Lexer.h"

namespace dsl {

namespace {

// 保留字判定（通达信里 AND/OR/NOT 是保留字，不可用作变量名）
// 语料实证：996 条中无一例被当变量名使用（规范 §8.8）
bool IsKeyword(const std::string& s) {
    return s == "AND" || s == "OR" || s == "NOT";
}

// 归一化运算符名（"&&"→"AND"，"||"→"OR"，"=="→"="）
// 与通达信编译器内部一致（反编译 01_FUN_18009e090.c:1283~1306）
const char* NormalizeOp(TokenType t) {
    switch (t) {
        case TokenType::kAnd:        return "AND";
        case TokenType::kAndWord:    return "AND";
        case TokenType::kOr:         return "OR";
        case TokenType::kOrWord:     return "OR";
        case TokenType::kNot:        return "NOT";
        case TokenType::kNotWord:    return "NOT";
        case TokenType::kEqualEqual: return "=";
        default:                     return nullptr;
    }
}

class ParserImpl {
public:
    ParserImpl(const std::vector<Token>& toks, Formula& out, ParseError& err)
        : toks_(toks), out_(out), err_(err) {}

    bool Run() {
        while (!AtEnd()) {
            std::unique_ptr<Stmt> st = ParseStatement();
            if (!st) return false;
            out_.stmts.push_back(std::move(st));
        }
        return true;
    }

private:
    // ---------------- 记号访问 ----------------
    const Token& Cur() const { return toks_[pos_]; }
    TokenType CurType() const { return toks_[pos_].type; }
    // 向前看一个记号（末尾处返回 kEnd，不越界）
    TokenType PeekType() const {
        const size_t nx = pos_ + 1;
        return (nx < toks_.size()) ? toks_[nx].type : TokenType::kEnd;
    }
    bool AtEnd() const { return toks_[pos_].type == TokenType::kEnd; }
    void Advance() { if (!AtEnd()) ++pos_; }

    bool Accept(TokenType t) {
        if (CurType() == t) { Advance(); return true; }
        return false;
    }
    bool Expect(TokenType t, const char* what) {
        if (CurType() == t) { Advance(); return true; }
        Fail(std::string("缺少") + what);
        return false;
    }

    void Fail(const std::string& msg) {
        if (err_.ok) {
            err_.ok = false;
            err_.message = msg;
            err_.line = Cur().line;
            err_.pos = Cur().pos;
        }
    }

    // ---------------- 语句 ----------------
    std::unique_ptr<Stmt> ParseStatement() {
        if (CurType() != TokenType::kIdentifier) {
            Fail("语句应以变量名开头");
            return nullptr;
        }
        // 关键字不能作变量名
        if (IsKeyword(Cur().text)) {
            Fail("'" + Cur().text + "' 是保留字，不能作变量名");
            return nullptr;
        }

        auto st = std::make_unique<Stmt>();
        st->name = Cur().text;
        st->line = Cur().line;
        st->pos = Cur().pos;

        // ---- 绘图语句（通达信口径）：函数名(...) 直接成句，无赋值目标 ----
        // 例：`STICKLINE(D1>0, 0, D1, 2, 0), COLORRED;`
        // 判定：标识符紧跟 '(' —— 而 `A:MA(C,5)` 的标识符后是 ':'，不会误判。
        if (PeekType() == TokenType::kLParen) {
            st->type = NodeType::kDraw;
            st->expr = ParseExpr();
            if (!st->expr) return nullptr;
            if (!ParseAttrs(*st)) return nullptr;
            if (!Expect(TokenType::kSemicolon, "';'")) return nullptr;
            return st;
        }

        Advance();

        if (CurType() == TokenType::kAssign) {
            st->type = NodeType::kAssign;      // 中间变量，不输出
        } else if (CurType() == TokenType::kColon) {
            st->type = NodeType::kOutput;      // 输出线，画到界面
        } else {
            Fail("变量名后应为 ':='（中间变量）或 ':'（输出线）");
            return nullptr;
        }
        Advance();

        st->expr = ParseExpr();
        if (!st->expr) return nullptr;

        if (!ParseAttrs(*st)) return nullptr;
        if (!Expect(TokenType::kSemicolon, "';'")) return nullptr;
        return st;
    }

    // 绘图属性（顶层逗号分隔）：**在分号之前**（语料实证 `A:MA(C,5),COLORRED;`，
    // `;,` 形式 0 例）。':=' 也容忍（语料里有 `X:=REF(...),NODRAW;` 的写法）。
    // 允许**末尾逗号**（语料实证 `A:PLOYLINE(1,A),COLORBROWN,;`）。
    bool ParseAttrs(Stmt& st) {
        while (CurType() == TokenType::kComma) {
            Advance();
            if (CurType() == TokenType::kSemicolon) break;   // 尾逗号：属性列表结束
            DrawAttr attr;
            if (CurType() != TokenType::kIdentifier) {
                Fail("绘图属性应为标识符");
                return false;
            }
            attr.name = Cur().text;
            Advance();
            if (CurType() == TokenType::kLParen) {   // PLOTLINE(1,A) 这类带参数
                Advance();
                // 参数：逗号分隔的表达式，取其原文拼接
                std::string arg;
                int depth = 1;
                bool first = true;
                while (!AtEnd() && depth > 0) {
                    if (CurType() == TokenType::kLParen) ++depth;
                    else if (CurType() == TokenType::kRParen) { --depth; if (depth == 0) break; }
                    if (!first) arg += ",";
                    arg += Cur().text;
                    first = false;
                    Advance();
                }
                if (!Expect(TokenType::kRParen, "')'")) return false;
                attr.argument = arg;
            }
            st.attrs.push_back(attr);
        }
        return true;
    }

    // ---------------- 表达式（按优先级分层） ----------------
    ExprPtr ParseExpr() { return ParseOr(); }

    // OR（最低）：AND 优先于 OR
    ExprPtr ParseOr() {
        ExprPtr left = ParseAnd();
        if (!left) return nullptr;
        while (CurType() == TokenType::kOr || CurType() == TokenType::kOrWord) {
            const char* op = NormalizeOp(CurType());
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr right = ParseAnd();
            if (!right) return nullptr;
            left = MakeBinary("OR", left, right, line, at);
        }
        return left;
    }

    // AND
    ExprPtr ParseAnd() {
        ExprPtr left = ParseNot();
        if (!left) return nullptr;
        while (CurType() == TokenType::kAnd || CurType() == TokenType::kAndWord) {
            const char* op = NormalizeOp(CurType());
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr right = ParseNot();
            if (!right) return nullptr;
            left = MakeBinary("AND", left, right, line, at);
        }
        return left;
    }

    // NOT（一元）
    ExprPtr ParseNot() {
        if (CurType() == TokenType::kNot || CurType() == TokenType::kNotWord) {
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr operand = ParseNot();
            if (!operand) return nullptr;
            auto e = std::make_unique<Expr>();
            e->type = NodeType::kUnary;
            e->op = "NOT";
            e->object = std::move(operand);
            e->line = line;
            e->pos = at;
            return e;
        }
        return ParseCompare();
    }

    // 比较（**不支持链式**，与通达信一致：A>B>C 是 (A>B)>C）
    ExprPtr ParseCompare() {
        ExprPtr left = ParseAdd();
        if (!left) return nullptr;
        while (IsCompareOp(CurType())) {
            const char* op = NormalizeOp(CurType());
            const std::string op_name = op ? op : Cur().text;
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr right = ParseAdd();
            if (!right) return nullptr;
            left = MakeBinary(op_name, left, right, line, at);
        }
        return left;
    }

    static bool IsCompareOp(TokenType t) {
        return t == TokenType::kEqual || t == TokenType::kEqualEqual ||
               t == TokenType::kNotEqual || t == TokenType::kLess ||
               t == TokenType::kLessEqual || t == TokenType::kGreater ||
               t == TokenType::kGreaterEqual;
    }

    // 加减
    ExprPtr ParseAdd() {
        ExprPtr left = ParseMul();
        if (!left) return nullptr;
        while (CurType() == TokenType::kPlus || CurType() == TokenType::kMinus) {
            const std::string op = Cur().text;
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr right = ParseMul();
            if (!right) return nullptr;
            left = MakeBinary(op, left, right, line, at);
        }
        return left;
    }

    // 乘除模
    ExprPtr ParseMul() {
        ExprPtr left = ParseUnary();
        if (!left) return nullptr;
        while (CurType() == TokenType::kStar || CurType() == TokenType::kSlash ||
               CurType() == TokenType::kPercent) {
            const std::string op = Cur().text;
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr right = ParseUnary();
            if (!right) return nullptr;
            left = MakeBinary(op, left, right, line, at);
        }
        return left;
    }

    // 一元 + -
    ExprPtr ParseUnary() {
        if (CurType() == TokenType::kMinus || CurType() == TokenType::kPlus) {
            const std::string op = Cur().text;
            const int line = Cur().line, at = Cur().pos;
            Advance();
            ExprPtr operand = ParseUnary();
            if (!operand) return nullptr;
            auto e = std::make_unique<Expr>();
            e->type = NodeType::kUnary;
            e->op = op;
            e->object = std::move(operand);
            e->line = line;
            e->pos = at;
            return e;
        }
        return ParsePrimary();
    }

    // 基础项
    ExprPtr ParsePrimary() {
        const Token& tok = Cur();

        if (tok.type == TokenType::kNumber) {
            auto e = std::make_unique<Expr>();
            e->type = NodeType::kNumber;
            e->number = (float)std::atof(tok.text.c_str());
            e->line = tok.line;
            e->pos = tok.pos;
            Advance();
            return e;
        }
        if (tok.type == TokenType::kString) {
            auto e = std::make_unique<Expr>();
            e->type = NodeType::kString;
            e->text = tok.text;
            e->line = tok.line;
            e->pos = tok.pos;
            Advance();
            return e;
        }
        if (tok.type == TokenType::kLParen) {
            Advance();
            ExprPtr inner = ParseExpr();
            if (!inner) return nullptr;
            if (!Expect(TokenType::kRParen, "')'")) return nullptr;
            return inner;
        }
        if (tok.type == TokenType::kIdentifier) {
            if (IsKeyword(tok.text)) {
                Fail("'" + tok.text + "' 是保留字，不能在此处使用");
                return nullptr;
            }
            const std::string name = tok.text;
            const int line = tok.line, at = tok.pos;
            Advance();   // 消耗标识符

            // ---- 后缀链 ----
            //
            // 通达信允许这些后缀任意组合（语料实证）：
            //   KDJ.K#WEEK(N,3,3)   成员访问 + 周期后缀 + 带参调用
            //   KDJ.K#WEEK           成员访问 + 周期后缀
            //   Param#1               变量 + 数字周期后缀
            //   SAR.SAR               成员访问
            //   MA(C,5)               函数调用
            //
            // 用循环逐个吃掉后缀，而不是固定顺序。
            struct Suffix {
                bool is_member = false;   // '.' 成员访问
                bool is_period = false;   // '#' 周期后缀
                bool is_call   = false;   // '(' 带参调用
                std::string text;         // 成员名 / 周期名
                std::vector<ExprPtr> args;
            };
            std::vector<Suffix> suffixes;

            // 起点：变量引用
            auto base = std::make_unique<Expr>();
            base->type = NodeType::kVariable;
            base->name = name;
            base->line = line;
            base->pos = at;

            // 后缀循环（统一处理所有后缀组合）：
            //   '.' IDENT       成员访问   KDJ.K
            //   '#' IDENT|NUM   周期后缀   CLOSE#WEEK / Param#1
            //   '(' args ')'    带参调用   MA(C,5) / KDJ.K#WEEK(N,3,3)
            while (true) {
                if (CurType() == TokenType::kDot) {
                    Advance();
                    if (CurType() != TokenType::kIdentifier) {
                        Fail("'.' 后应为标识符");
                        return nullptr;
                    }
                    Suffix sfx;
                    sfx.is_member = true;
                    sfx.text = Cur().text;
                    Advance();
                    suffixes.push_back(std::move(sfx));
                    continue;
                }
                if (CurType() == TokenType::kPeriodMark) {
                    Advance();
                    Suffix sfx;
                    sfx.is_period = true;
                    if (CurType() == TokenType::kIdentifier) {
                        sfx.text = Cur().text;
                        Advance();
                    } else if (CurType() == TokenType::kNumber) {
                        sfx.text = Cur().text;
                        Advance();
                    } else {
                        Fail("'#' 后应为周期标识符");
                        return nullptr;
                    }
                    suffixes.push_back(std::move(sfx));
                    continue;
                }
                // 带参调用出现在成员/周期后缀之后：KDJ.K#WEEK(N,3,3)
                if (CurType() == TokenType::kLParen) {
                    Suffix sfx;
                    sfx.is_call = true;
                    Advance();   // '('
                    if (CurType() != TokenType::kRParen) {
                        while (true) {
                            ExprPtr arg = ParseExpr();
                            if (!arg) return nullptr;
                            sfx.args.push_back(std::move(arg));
                            if (CurType() == TokenType::kComma) { Advance(); continue; }
                            break;
                        }
                    }
                    if (!Expect(TokenType::kRParen, "')'")) return nullptr;
                    suffixes.push_back(std::move(sfx));
                    continue;
                }
                break;
            }

            // 把后缀链折叠成 AST。
            //
            // **正序**折叠（后缀按解析顺序依次向外包）：
            //   KDJ . K # WEEK ( N,3,3 )
            //     → Member(K) → Period(WEEK) → Func(KDJ)
            // 语义：先取 KDJ 的 K 线，再跨 WEEK 周期，最后以 (N,3,3) 调用。
            ExprPtr result = std::move(base);
            for (Suffix& sfx : suffixes) {
                auto e = std::make_unique<Expr>();
                e->line = line;
                e->pos = at;
                if (sfx.is_member) {
                    e->type = NodeType::kMember;
                    e->name = sfx.text;
                    e->object = std::move(result);
                } else if (sfx.is_period) {
                    e->type = NodeType::kPeriod;
                    e->period = sfx.text;
                    e->object = std::move(result);
                } else {   // is_call
                    e->type = NodeType::kFunction;
                    e->name = name;
                    e->args = std::move(sfx.args);
                    // 若函数调用**前面**还有成员/周期后缀（KDJ.K#WEEK(N,3,3)），
                    // 把该链作为隐式被调对象；否则就是普通函数（object 留空）。
                    if (result && result->type != NodeType::kVariable) {
                        e->object = std::move(result);
                    }
                }
                result = std::move(e);
            }
            return result;
        }

        Fail(std::string("无法解析的记号 '") + TokenTypeName(CurType()) + "'");
        return nullptr;
    }

    // 构造二元节点：left/right 按**引用**传入并被移走
    ExprPtr MakeBinary(const std::string& op, ExprPtr& left, ExprPtr& right,
                       int line, int pos) {
        auto e = std::make_unique<Expr>();
        e->type = NodeType::kBinary;
        e->op = op;
        e->object = std::move(left);
        e->args.push_back(std::move(right));
        e->line = line;
        e->pos = pos;
        return e;
    }

    const std::vector<Token>& toks_;
    Formula& out_;
    ParseError& err_;
    size_t pos_ = 0;
};

}  // namespace

bool Parse(const std::vector<Token>& tokens, Formula& out, ParseError& err) {
    out.stmts.clear();
    err = ParseError();
    if (tokens.empty() || tokens.back().type != TokenType::kEnd) {
        err.ok = false;
        err.message = "记号序列不完整";
        return false;
    }
    ParserImpl p(tokens, out, err);
    return p.Run();
}

bool ParseSource(const std::string& src, Formula& out, ParseError& err) {
    std::vector<Token> toks;
    LexError lex_err;
    if (!Tokenize(src, toks, lex_err)) {
        err.ok = false;
        err.message = lex_err.message;
        err.line = lex_err.line;
        err.pos = lex_err.pos;
        return false;
    }
    return Parse(toks, out, err);
}

}  // namespace dsl
