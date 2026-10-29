#pragma once
// ============================================================
// DSL 求值器
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md §9.6
//
// 求值模型：**列式（逐语句、整列）**
//   - 每个表达式节点一次算出**整条序列**（n 根）
//   - 变量表：name → Series
//   - 语句按源码顺序求值，后面的语句可引用前面的变量
//
// 语句语义（通达信）：
//   - `NAME := expr`  中间变量：算完写入变量表，**不登记输出线**
//   - `NAME : expr`   输出线：算完写入变量表，**并登记一条输出线**（含绘图属性）
//
// 函数调用走 S1~S3 的函数底座 `fivts_dsl::Lookup`（**已大小写不敏感**）：
//   - 序列参数 → `Arg::S(&series)`
//   - 常量参数 → `Arg::C(v)`
//
// **算术/比较/逻辑运算符是编译器内建的**（不在函数库里——
// `formula` 的函数表中没有 ADD/SUB/MUL/DIV，印证这一点），本文件实现。
// ============================================================
#include <map>
#include <string>
#include <vector>

#include "Ast.h"
#include "indicators/fiv_ts/dsl/DslTypes.h"
#include "indicators/fiv_ts/ohlc.h"     // Frame（全局结构体）

namespace dsl {

// ---------------- 输出线 ----------------
struct OutputLine {
    std::string          name;      // 变量名（已转大写）
    fivts_dsl::Series    values;    // 序列值
    std::vector<DrawAttr> attrs;    // 绘图属性
};

// ---------------- 求值结果 ----------------
struct EvalResult {
    bool                    ok = true;
    std::string             message;              // 失败原因
    int                     line = 0;             // 出错行号
    std::string             var_name;             // 出错涉及的变量名
    std::vector<OutputLine> outputs;              // 输出线（按语句顺序）
    std::map<std::string, fivts_dsl::Series> variables;  // 求值后的变量表
};

// ---------------- 求值器 ----------------
class Evaluator {
public:
    // frame: 行情（提供内建变量 CLOSE/OPEN/HIGH/LOW/VOL/...）
    Evaluator(const Frame& frame, const Formula& formula);

    // 设置公式参数（标量）。通达信里 N / M / M1..M6 / N1..N3 / P1..P3 / LL / LH
    // 等是**用户可调参数**，不是行情数据，必须由宿主提供。
    // 未提供的参数按通达信默认约定取 0（宿主应在 UI 层给出缺省值）。
    void SetParam(const std::string& name, float value);
    bool HasParam(const std::string& name) const;

    // 注入**扩展数据**（宿主提供，非本股行情）：
    //   INDEXC/INDEXO/INDEXH/INDEXL/INDEXV  大盘指数
    //   ADVANCE/DECLINE                      涨跌家数
    //   PERIOD                                周期类型
    void SetExtra(const std::string& name, const fivts_dsl::Series& values);

    // 执行求值
    bool Run(EvalResult& out);

private:
    // ---- 表达式求值 ----
    bool EvalExpr(const Expr* expr, fivts_dsl::Series& out);
    bool EvalVariable(const Expr* expr, fivts_dsl::Series& out);
    bool EvalNumber(const Expr* expr, fivts_dsl::Series& out);
    bool EvalString(const Expr* expr, fivts_dsl::Series& out);
    bool EvalUnary(const Expr* expr, fivts_dsl::Series& out);
    bool EvalBinary(const Expr* expr, fivts_dsl::Series& out);
    bool EvalFunction(const Expr* expr, fivts_dsl::Series& out);

    // ---- 内建变量 ----
    bool LookupBuiltin(const std::string& name, fivts_dsl::Series& out) const;

    // ---- 错误 ----
    bool Fail(const std::string& msg, int line, const std::string& var = std::string());

    const Frame&          frame_;    // 行情（注意：Frame 是全局结构体，不在 fivts 命名空间）
    const Formula&        formula_;
    int                  n_ = 0;                       // K 线根数
    std::map<std::string, fivts_dsl::Series> vars_;    // 变量表
    std::map<std::string, float> params_;              // 公式参数（标量）
    std::map<std::string, fivts_dsl::Series> extra_;   // 扩展数据（宿主注入）
    std::vector<OutputLine> outputs_;                  // 输出线
    std::string          err_msg_;
    int                  err_line_ = 0;
    std::string          err_var_;
};

}  // namespace dsl
