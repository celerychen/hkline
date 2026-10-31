#pragma once
// ============================================================
// DSL 语法分析 · AST（抽象语法树）
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md
//
// 设计要点：
//   1) **自研 IR**（节点数组 + 索引），不照抄通达信的字节码。
//      理由：通达信编译器产物是"一段代码（有长度）"，我们用节点数组更贴近
//      现有函数库（序列进序列出）的形态，求值器可直接按节点逐层求值。
//   2) 节点用 **unique_ptr** 持有子节点（树形，便于调试与遍历）。
//   3) **语句级**区分 `:=`（中间变量）与 `:`（输出线 + 绘图属性）——
//      这是通达信的关键语义（详见规范 §8.6 的证据链）。
//   4) 运算符优先级按**通达信类型号**（= 优先级序，完整表见规范 §8.9）。
// ============================================================
#include <memory>
#include <string>
#include <vector>

namespace dsl {

// ---------------- 节点类型 ----------------
enum class NodeType {
    // ---- 表达式 ----
    kNumber,         // 数字字面量
    kString,         // 字符串字面量
    kVariable,       // 变量引用（CLOSE / OPEN / 用户变量）
    kUnary,          // 一元运算（- x、NOT x、+ x）
    kBinary,         // 二元运算（+ - * / % ^ < > <= >= = != AND OR）
    kFunction,       // 函数调用
    kMember,         // 成员访问（KDJ.K）
    kPeriod,         // 周期后缀引用（CLOSE#WEEK）

    // ---- 语句 ----
    kAssign,         // NAME := expr     （中间变量，不输出）
    kOutput,         // NAME : expr      （输出线，画到界面）
    kDraw,           // 绘图语句：FUNC(args), ATTR;（通达信 STICKLINE/DRAWTEXT 等，
                     //   无赋值目标，直接以函数调用成句）
};

// ---------------- 表达式节点 ----------------
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Expr {
    NodeType type = NodeType::kNumber;

    // kNumber：数值
    float number = 0.f;
    // kString：字符串内容
    std::string text;
    // kVariable / kFunction：名字（已转大写）
    std::string name;
    // kUnary / kBinary：运算符（归一化后的形式，如 "AND" / "="）
    std::string op;
    // kFunction：实参
    std::vector<ExprPtr> args;
    // kMember：被访问的对象（KDJ.K 的 KDJ）
    ExprPtr object;
    // kPeriod：周期后缀（如 WEEK）；object 为被引用的序列
    std::string period;

    // ---- 绑定期解析出的槽位（通达信式）----
    //
    // kVariable 专用：**变量名 → 槽位号**。
    // 通达信的做法是编译期把名字解析成索引，运行期只做 `base + index*4`
    // 的数组访问（反编译实证：`*(float *)(local_17b8 + lVar6 * 4)`）。
    // 本项目照此：绑定阶段一次解析完，求值阶段零查表、零字符串比较。
    //
    // slot >= 0：用户变量，值在结果 pool 的第 slot 段
    // slot == -1：不是用户变量（内建行情 / 公式参数），求值时另行判定
    int slot = -1;

    // 源码位置（报错用）
    int line = 1;
    int pos = 0;
};

// ---------------- 绘图属性（输出线专用） ----------------
struct DrawAttr {
    std::string name;      // COLORRED / LINETHICK2 / NODRAW / DOTLINE ...
    std::string argument;  // 参数（PLOTLINE(1,A) 这类带参数的；否则空）
};

// ---------------- 语句节点 ----------------
struct Stmt {
    NodeType type = NodeType::kAssign;

    std::string name;      // 左侧变量名（已转大写）
    ExprPtr    expr;       // 右侧表达式
    std::vector<DrawAttr> attrs;   // 绘图属性（仅 kOutput）

    // 绑定期解析出的槽位号（本语句的结果写入 pool 的第 slot 段）
    int slot = -1;

    int line = 1;
    int pos = 0;
};

// ---------------- 公式（AST 根） ----------------
struct Formula {
    std::vector<std::unique_ptr<Stmt>> stmts;

    // 输出线（仅 kOutput 语句），求值后由 S6 填充
    int output_count() const {
        int n = 0;
        for (const auto& s : stmts)
            if (s && s->type == NodeType::kOutput) ++n;
        return n;
    }
};

// ---------------- 语法错误 ----------------
struct ParseError {
    bool        ok = true;
    std::string message;
    int         line = 1;
    int         pos = 0;
};

}  // namespace dsl
