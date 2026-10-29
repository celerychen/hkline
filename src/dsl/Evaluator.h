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
//
// ============================================================
// 效率约定（重要）
// ------------------------------------------------------------
// 求值器是**零拷贝**设计：
//   1) `EvalExpr` 返回 `const Series*` —— 指向「已存在的数据」或
//      「求值作用域里的中间缓冲」，调用方**不拥有、不拷贝**。
//   2) 用户变量 / 内建行情 / 扩展数据 → 直接返回既有序列的指针，
//      **零拷贝**（原先每次引用都整列拷贝 8KB）。
//   3) 需要产出的节点（一元/二元运算、函数调用）→ 从 `EvalScope`
//      的**中间序列池**取一块缓冲。池按"最大嵌套深度"复用，
//      同一深度反复求值不再分配。
//   4) 输出线与变量表用 `std::move` 转移，避免末尾再拷一次。
// ============================================================
#include <deque>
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

// ------------------------------------------------------------
// 求值作用域：中间序列池（层级栈）
// ------------------------------------------------------------
//
// 设计要点：
//   1) **层级栈**语义：Take() 取当前层（depth_++），ReleaseTo(level) 释放
//      level 以上的层。求值时「父节点先取自己的输出缓冲 → 再求值子节点」，
//      于是子节点永远在更深的层，父节点算完把子层一次性释放。
//   2) **引用稳定**：用 std::deque（push_back 不使已有元素引用失效）。
//      std::vector 扩容会让父节点已持有的 Series& 变成悬垂引用 —— 这是
//      真实存在的坑，不是理论担忧。
//   3) **跨次求值复用**：缓冲留在池里，下次求值直接用 → 稳态零分配。
//
// 典型场景 MA(MA(CLOSE,5),5)：
//   层 0 = 外层 MA 的输出，层 1 = 内层 MA 的输出，算完释放层 1。
//   下次求值复用同样两层，**不再分配**。
class EvalScope {
public:
    explicit EvalScope(int n) : n_(n) {}

    // 取当前层的缓冲（内容未定义，由调用方填）
    fivts_dsl::Series& Take() {
        if (depth_ >= (int)buffers_.size()) buffers_.emplace_back();
        fivts_dsl::Series& buf = buffers_[(size_t)depth_];
        ++depth_;
        if ((int)buf.size() != n_) buf.resize((size_t)n_);
        return buf;
    }

    // 释放 level 以上的层（保留 level 及以下）
    void ReleaseTo(int level) {
        if (level < 0) level = 0;
        if (level < depth_) depth_ = level;
    }

    int  depth() const { return depth_; }
    void Reset() { depth_ = 0; }

private:
    int                          n_ = 0;
    int                          depth_ = 0;
    std::deque<fivts_dsl::Series> buffers_;   // deque：引用稳定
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
    // 返回的指针指向：既有序列（变量/行情/扩展数据）或 scope 里的中间缓冲。
    // **调用方不得释放**，只读。
    const fivts_dsl::Series* EvalExpr(const Expr* expr);
    const fivts_dsl::Series* EvalVariable(const Expr* expr);
    const fivts_dsl::Series* EvalNumber(const Expr* expr);
    const fivts_dsl::Series* EvalString(const Expr* expr);
    const fivts_dsl::Series* EvalUnary(const Expr* expr);
    const fivts_dsl::Series* EvalBinary(const Expr* expr);
    const fivts_dsl::Series* EvalFunction(const Expr* expr);

    // ---- 内建变量（零拷贝：直接返回 frame_ / 缓存的指针）----
    bool LookupBuiltin(const std::string& name, const fivts_dsl::Series*& out);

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

    // ---- 效率：复用缓冲（避免每次求值重新分配）----
    EvalScope                 scope_;              // 中间序列池
    std::map<std::string, fivts_dsl::Series> param_buffers_;  // 标量参数展开的整列（按名分开，避免别名）
    fivts_dsl::Series         scratch_;            // 通用临时缓冲（跨调用复用）
    fivts_dsl::Series         window_buf_;         // 滑窗环形缓冲（跨调用复用）
    std::vector<char>         window_ok_;          // 滑窗有效性标记（跨调用复用）
    fivts_dsl::Series         vol_cache_;          // VOL 转 float 的缓存
    fivts_dsl::Series         amount_cache_;       // AMOUNT 转 float 的缓存
};

}  // namespace dsl
