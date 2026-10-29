#include "Lexer.h"

#include <cctype>

namespace dsl {

namespace {

// 标识符字符：字母 / 数字 / 下划线
inline bool IsIdentStart(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
inline bool IsIdentChar(char c) {
    return IsIdentStart(c) || (c >= '0' && c <= '9');
}
inline bool IsDigit(char c) { return c >= '0' && c <= '9'; }

// 转大写（ASCII；通达信标识符均为 ASCII）
inline char ToUpper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

class Scanner {
public:
    Scanner(const std::string& src, std::vector<Token>& out, LexError& err)
        : src_(src), out_(out), err_(err) {}

    bool Run() {
        while (true) {
            SkipSpaceAndComments();
            if (pos_ >= src_.size()) break;

            const int start = pos_;
            const int start_line = line_;
            const char c = src_[pos_];

            // 数字
            if (IsDigit(c) || (c == '.' && pos_ + 1 < src_.size() && IsDigit(src_[pos_ + 1]))) {
                if (!ScanNumber(start, start_line)) return false;
                continue;
            }
            // 字符串
            if (c == '\'') {
                if (!ScanString(start, start_line)) return false;
                continue;
            }
            // 标识符 / 关键字
            if (IsIdentStart(c)) {
                ScanIdent(start, start_line);
                continue;
            }
            // 周期后缀引导符
            if (c == '#') {
                ++pos_;
                Token t;
                t.type = TokenType::kPeriodMark;
                t.text = "#";
                t.raw  = "#";
                t.pos  = start;
                t.line = start_line;
                out_.push_back(t);
                continue;
            }
            // 运算符 / 分隔符
            if (!ScanOperator(start, start_line)) return false;
        }

        Token end;
        end.type = TokenType::kEnd;
        end.pos  = (int)src_.size();
        end.line = line_;
        out_.push_back(end);
        return true;
    }

private:
    // 跳过空白与**块注释**
    //
    // `{ }` 是通达信的注释（官方语法：`{ 简单均线指标 }`），**可跨行**。
    //
    // 关于"未闭合"：996 条真实语料里 35 处 `{` **全部在行尾**、全语料 **0 个 `}`**，
    // 且第 0 行的 `{` 之后紧跟 `A10:=CROSS(`（括号未闭合）——这说明
    // **`{` 之后的原文在原文件里是被 `}` 闭合的注释内容**，只是语料按定长切块时
    // 把 `}` 切掉了。因此"缺配对"是语料抽取的产物，不是公式错误。
    //
    // 处理：遇 `{` 一直吞到 `}`（含跨行）；若到文件末尾仍未闭合，
    // **不报错**（吞掉剩余全部），避免把切块产物误判为语法错误。
    void SkipSpaceAndComments() {
        while (pos_ < src_.size()) {
            const char c = src_[pos_];
            if (c == '\n') { ++line_; ++pos_; continue; }
            if (c == ' ' || c == '\t' || c == '\r') { ++pos_; continue; }
            if (c == '{') {
                ++pos_;
                while (pos_ < src_.size() && src_[pos_] != '}') {
                    if (src_[pos_] == '\n') ++line_;
                    ++pos_;
                }
                if (pos_ < src_.size()) ++pos_;   // 跳过 '}'（若有）
                continue;                        // 未闭合则吞掉剩余，不报错
            }
            break;
        }
    }

    bool ScanNumber(int start, int start_line) {
        bool has_dot = false;
        while (pos_ < src_.size()) {
            const char c = src_[pos_];
            if (IsDigit(c)) { ++pos_; continue; }
            if (c == '.' && !has_dot) { has_dot = true; ++pos_; continue; }
            break;
        }
        Token t;
        t.type = TokenType::kNumber;
        t.text = src_.substr((size_t)start, (size_t)(pos_ - start));
        t.raw  = t.text;
        t.pos  = start;
        t.line = start_line;
        out_.push_back(t);
        return true;
    }

    bool ScanString(int start, int start_line) {
        ++pos_;   // 跳过开引号
        std::string content;
        while (pos_ < src_.size() && src_[pos_] != '\'') {
            if (src_[pos_] == '\\' && pos_ + 1 < src_.size()) {
                ++pos_;                       // 转义：取下一个字符
                content.push_back(src_[pos_]);
                ++pos_;
                continue;
            }
            if (src_[pos_] == '\n') ++line_;
            content.push_back(src_[pos_]);
            ++pos_;
        }
        if (pos_ >= src_.size()) {
            Fail("字符串字面量未闭合（缺少 '\\''）", start, start_line);
            return false;
        }
        ++pos_;   // 跳过闭引号

        Token t;
        t.type = TokenType::kString;
        t.text = content;
        t.raw  = src_.substr((size_t)start, (size_t)(pos_ - start));
        t.pos  = start;
        t.line = start_line;
        out_.push_back(t);
        return true;
    }

    void ScanIdent(int start, int start_line) {
        while (pos_ < src_.size() && IsIdentChar(src_[pos_])) ++pos_;
        Token t;
        t.type = TokenType::kIdentifier;
        t.raw  = src_.substr((size_t)start, (size_t)(pos_ - start));
        t.text = t.raw;
        for (char& ch : t.text) ch = ToUpper(ch);   // 归一化：大写

        // 保留字：AND / OR / NOT（通达信里是保留字，不可用作变量名）
        // 语料实证：996 条中无一例被当变量名使用（详见规范 §8.8）
        if (t.text == "AND")      t.type = TokenType::kAndWord;
        else if (t.text == "OR")   t.type = TokenType::kOrWord;
        else if (t.text == "NOT")  t.type = TokenType::kNotWord;

        t.pos  = start;
        t.line = start_line;
        out_.push_back(t);
    }

    bool ScanOperator(int start, int start_line) {
        const char c = src_[pos_];
        const char c1 = (pos_ + 1 < src_.size()) ? src_[pos_ + 1] : '\0';

        TokenType tt;
        int len = 1;

        if (c == ':' && c1 == '=')      { tt = TokenType::kAssign;        len = 2; }
        else if (c == '=' && c1 == '=') { tt = TokenType::kEqualEqual;    len = 2; }
        else if (c == '!' && c1 == '=') { tt = TokenType::kNotEqual;      len = 2; }
        else if (c == '<' && c1 == '=') { tt = TokenType::kLessEqual;     len = 2; }
        else if (c == '>' && c1 == '=') { tt = TokenType::kGreaterEqual;  len = 2; }
        else if (c == '<' && c1 == '>') { tt = TokenType::kNotEqual;      len = 2; }
        else if (c == '&' && c1 == '&') { tt = TokenType::kAnd;           len = 2; }
        else if (c == '|' && c1 == '|') { tt = TokenType::kOr;            len = 2; }
        else if (c == '+')              { tt = TokenType::kPlus;          }
        else if (c == '-')              { tt = TokenType::kMinus;         }
        else if (c == '*')              { tt = TokenType::kStar;          }
        else if (c == '/')              { tt = TokenType::kSlash;         }
        else if (c == '%')              { tt = TokenType::kPercent;       }
        else if (c == '^')              { tt = TokenType::kCaret;         }
        else if (c == '=')              { tt = TokenType::kEqual;         }
        else if (c == '<')              { tt = TokenType::kLess;          }
        else if (c == '>')              { tt = TokenType::kGreater;       }
        else if (c == '!')              { tt = TokenType::kNot;           }
        else if (c == ':')              { tt = TokenType::kColon;         }
        else if (c == '.')              { tt = TokenType::kDot;           }
        else if (c == ',')              { tt = TokenType::kComma;         }
        else if (c == ';')              { tt = TokenType::kSemicolon;     }
        else if (c == '(')              { tt = TokenType::kLParen;        }
        else if (c == ')')              { tt = TokenType::kRParen;        }
        else if (c == '[')              { tt = TokenType::kLBracket;      }
        else if (c == ']')              { tt = TokenType::kRBracket;      }
        else if (c == '$')              { tt = TokenType::kDollar;        }
        else {
            Fail(std::string("无法识别的字符 '") + c + "'", start, start_line);
            return false;
        }

        pos_ += len;
        Token t;
        t.type = tt;
        t.text = src_.substr((size_t)start, (size_t)len);
        t.raw  = t.text;
        t.pos  = start;
        t.line = start_line;
        out_.push_back(t);
        return true;
    }

    void Fail(const std::string& msg, int at, int at_line) {
        if (err_.ok) {                    // 只报第一个错误
            err_.ok = false;
            err_.message = msg;
            err_.pos = at;
            err_.line = at_line;
        }
    }

    const std::string& src_;
    std::vector<Token>& out_;
    LexError& err_;
    size_t pos_ = 0;
    int    line_ = 1;
};

}  // namespace

// ============================================================
// 运算符归一化名
// ============================================================
//
// 通达信编译器把几组等价写法归一化（反编译 01_FUN_18009e090.c:1283~1306）：
//     "&&" / "AND"  → "AND"
//     "||" / "OR"   → "OR"
//     "=="          → "="      ← 裸 = 才是规范形式
//
// 词法层忠实保留输入形式，语法层用 OpName() 比较。
const char* Token::OpName() const {
    switch (type) {
        case TokenType::kAnd:          return "AND";
        case TokenType::kOr:           return "OR";
        case TokenType::kAndWord:      return "AND";
        case TokenType::kOrWord:       return "OR";
        case TokenType::kEqualEqual:   return "=";
        default:                       return text.c_str();
    }
}

// 记号类型 -> 通达信类型号（= 优先级序）；非运算符记号返回 -1
int TokenTypeIdOf(TokenType t) {
    switch (t) {
        case TokenType::kColon:        return (int)TokenTypeId::kColon;
        case TokenType::kAssign:       return (int)TokenTypeId::kAssign;
        case TokenType::kPlus:         return (int)TokenTypeId::kPlus;
        case TokenType::kMinus:        return (int)TokenTypeId::kMinus;
        case TokenType::kStar:         return (int)TokenTypeId::kStar;
        case TokenType::kSlash:        return (int)TokenTypeId::kSlash;
        case TokenType::kGreater:      return (int)TokenTypeId::kGreater;
        case TokenType::kLess:         return (int)TokenTypeId::kLess;
        case TokenType::kGreaterEqual: return (int)TokenTypeId::kGreaterEqual;
        case TokenType::kLessEqual:    return (int)TokenTypeId::kLessEqual;
        case TokenType::kNotEqual:     return (int)TokenTypeId::kNotEqual;
        case TokenType::kEqual:        return (int)TokenTypeId::kEqual;
        case TokenType::kEqualEqual:   return (int)TokenTypeId::kEqualEqual;
        case TokenType::kPeriodMark:   return (int)TokenTypeId::kPeriodMark;
        case TokenType::kSemicolon:    return (int)TokenTypeId::kSemicolon;
        case TokenType::kDollar:       return (int)TokenTypeId::kDollar;
        case TokenType::kLParen:       return (int)TokenTypeId::kLParen;
        case TokenType::kRParen:       return (int)TokenTypeId::kRParen;
        case TokenType::kDot:          return (int)TokenTypeId::kDot;
        case TokenType::kComma:        return (int)TokenTypeId::kComma;
        case TokenType::kAnd:          return (int)TokenTypeId::kAnd;
        case TokenType::kOr:           return (int)TokenTypeId::kOr;
        case TokenType::kAndWord:      return (int)TokenTypeId::kAndWord;
        case TokenType::kOrWord:       return (int)TokenTypeId::kOrWord;
        default:                       return -1;
    }
}

const char* TokenTypeName(TokenType t) {    switch (t) {
        case TokenType::kEnd:          return "记号结束";
        case TokenType::kNumber:       return "数字";
        case TokenType::kString:       return "字符串";
        case TokenType::kIdentifier:   return "标识符";
        case TokenType::kPeriodMark:   return "周期符#";
        case TokenType::kDot:          return "点.";
        case TokenType::kDollar:       return "跨品种符$";
        case TokenType::kPlus:         return "+";
        case TokenType::kMinus:        return "-";
        case TokenType::kStar:         return "*";
        case TokenType::kSlash:        return "/";
        case TokenType::kPercent:      return "%";
        case TokenType::kCaret:        return "^";
        case TokenType::kAssign:       return ":=";
        case TokenType::kColon:        return ":";
        case TokenType::kEqual:        return "=";
        case TokenType::kEqualEqual:   return "==";
        case TokenType::kNotEqual:     return "!=";
        case TokenType::kLess:         return "<";
        case TokenType::kLessEqual:    return "<=";
        case TokenType::kGreater:      return ">";
        case TokenType::kGreaterEqual: return ">=";
        case TokenType::kAnd:          return "&&";
        case TokenType::kOr:           return "||";
        case TokenType::kNot:          return "!";
        case TokenType::kAndWord:      return "AND";
        case TokenType::kOrWord:       return "OR";
        case TokenType::kNotWord:      return "NOT";
        case TokenType::kComma:        return ",";
        case TokenType::kSemicolon:    return ";";
        case TokenType::kLParen:       return "(";
        case TokenType::kRParen:       return ")";
        case TokenType::kLBracket:     return "[";
        case TokenType::kRBracket:     return "]";
    }
    return "未知";
}

bool Tokenize(const std::string& src, std::vector<Token>& out, LexError& err) {
    out.clear();
    err = LexError();
    Scanner sc(src, out, err);
    if (!sc.Run()) {
        out.clear();
        return false;
    }
    return true;
}

std::vector<Token> TokenizeOrEmpty(const std::string& src) {
    std::vector<Token> out;
    LexError err;
    if (!Tokenize(src, out, err)) out.clear();
    return out;
}

}  // namespace dsl
