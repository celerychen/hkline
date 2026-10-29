#pragma once
// ============================================================
// DSL 词法分析 · 记号（Token）定义
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md；记号集来自 TCalc64.dll 的静态记号字符串池
//       （文件偏移 0xF3ECC 起）+ 996 条真实通达信公式的文法统计。
//
// 设计要点：
//   1) 词法器只做**分类**，不判断名字是否合法（函数是否存在由求值阶段负责）。
//   2) 标识符一律**转大写**保存（通达信语言大小写不敏感，_stricmp 已从
//      FUN_18009e090 反编译确认）。原样文本另存一份，便于报错定位。
//   3) 周期后缀（`KDJ.K#WEEK`）拆成独立记号：PERIOD_MARK + IDENT。
//   4) 数字**不含科学计数法**（996 条语料中 0 例）。
// ============================================================
#include <cstdint>
#include <string>

namespace dsl {

enum class TokenType {
    kEnd,          // 词法结束
    kNumber,       // 数字字面量
    kString,       // 字符串字面量 'xxx'
    kIdentifier,   // 标识符（变量名 / 函数名 / 关键字 / 绘图属性）
    kPeriodMark,   // 周期后缀引导符 '#'
    kDot,          // 成员访问点 '.'（KDJ.K、SAR.SAR；小数点已归入数字）
    kDollar,       // 跨品种引用 '$'（如 "000001$CLOSE"；语料 0 例但官方语法有）

    // ---- 运算符 ----
    kPlus,         // +
    kMinus,        // -
    kStar,         // *
    kSlash,        // /
    kPercent,      // %
    kCaret,        // ^
    kAssign,       // :=
    kColon,        // :      （输出线声明）
    kEqual,        // =
    kEqualEqual,   // ==
    kNotEqual,     // !=  <>
    kLess,         // <
    kLessEqual,    // <=
    kGreater,      // >
    kGreaterEqual, // >=
    kAnd,          // &&  AND
    kOr,           // ||  OR
    kNot,          // !   NOT
    kAndWord,      // AND（关键字形式，类型号 30）
    kOrWord,       // OR （关键字形式，类型号 31）
    kNotWord,      // NOT （关键字形式，无独立类型号——通达信类型表里没有它）

    // ---- 分隔符 ----
    kComma,        // ,
    kSemicolon,    // ;
    kLParen,       // (
    kRParen,       // )
    kLBracket,     // [
    kRBracket,     // ]
};

struct Token {
    TokenType   type = TokenType::kEnd;
    std::string text;     // 归一化文本（标识符已转大写；数字为字面量；字符串为内容）
    std::string raw;      // 原始文本（未经归一化），用于报错定位
    int         pos = 0;  // 在源串中的起始偏移
    int         line = 1; // 行号（从 1 开始）

    bool Is(TokenType t) const { return type == t; }

    // ---- 运算符归一化名 ----
    //
    // 通达信编译器内部把几组等价写法**归一化**成同一形式
    // （反编译 01_FUN_18009e090.c:1283~1306）：
    //     "&&" / "AND"  → "AND"
    //     "||" / "OR"   → "OR"
    //     "=="          → "="      ← 裸 = 才是规范形式
    //
    // 词法层保留原样（忠实反映输入），语法层用本字段比较。
    // 返回的是**静态字符串**，不随 token 生命周期失效。
    const char* OpName() const;
};

// 通达信记号类型号（= 优先级序）。
// 完整表见 23_DSL函数底座规范.md §8.9；这里只列本项目词法器会产出的类型。
// 与 TCalc64.dll 的 PTR_DAT_180142c00（32 项）对应。
enum class TokenTypeId : int {
    kColon        = 0,   // :
    kAssign       = 1,   // :=
    kPlus         = 2,   // +（二元）
    kMinus        = 3,   // -
    kUnaryPlus    = 4,   // +（一元）
    kStar         = 5,   // *
    kSlash        = 6,   // /
    kGreater      = 7,   // >
    kLess         = 8,   // <
    kGreaterEqual = 9,   // >=
    kLessEqual    = 10,  // <=
    kNotEqualAlt  = 11,  // <>
    kEqual        = 12,  // =
    kEqualEqual   = 13,  // ==（= 的别名）
    kPeriodMark   = 14,  // #
    kSemicolon    = 15,  // ;
    kNotEqual     = 16,  // !=
    kDollar       = 17,  // $
    kLParen       = 22,  // (
    kRParen       = 23,  // )
    kDot          = 24,  // .
    kComma        = 25,  // ,
    kAnd          = 28,  // &&
    kOr           = 29,  // ||
    kAndWord      = 30,  // AND
    kOrWord       = 31,  // OR
};

// 取记号的通达信类型号；非运算符记号返回 -1
int TokenTypeIdOf(TokenType t);

// 记号类型 -> 人类可读名字（报错用）
const char* TokenTypeName(TokenType t);

}  // namespace dsl
