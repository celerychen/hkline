#include "Evaluator.h"

#include <cmath>

#include "indicators/fiv_ts/dsl/DslTable.h"

namespace dsl {

using fivts_dsl::Arg;
using fivts_dsl::DslCtx;
using fivts_dsl::IsValid;
using fivts_dsl::Nan;
using fivts_dsl::Series;
using fivts_dsl::Truthy;

Evaluator::Evaluator(const Frame& frame, const Formula& formula)
    : frame_(frame), formula_(formula), scope_((int)frame_.size()) {
    n_ = (int)frame_.size();
}

bool Evaluator::Fail(const std::string& msg, int line, const std::string& var) {
    if (err_msg_.empty()) {          // 只保留第一个错误
        err_msg_ = msg;
        err_line_ = line;
        err_var_ = var;
    }
    return false;
}

// ============================================================
// 内建变量
// ============================================================
//
// **零拷贝**：行情各列本来就在 frame_ 里，直接返回指针即可，
// 不必拷进 out（原先 `out = frame_.close` 每次引用都整列拷贝 8KB）。
// 调用方（EvalVariable / 算术运算）只读不写，安全。
bool Evaluator::LookupBuiltin(const std::string& name, const Series*& out) {
    const size_t n = (size_t)(n_ > 0 ? n_ : 0);

    // 价格类（float）
    if (name == "CLOSE" || name == "C") { out = &frame_.close;  return true; }
    if (name == "OPEN"  || name == "O") { out = &frame_.open;   return true; }
    if (name == "HIGH"  || name == "H") { out = &frame_.high;   return true; }
    if (name == "LOW"   || name == "L") { out = &frame_.low;    return true; }

    // 成交量/成交额：Frame 里是 double，需转成 float 序列。
    // 这一列必须转换，无法零拷贝 —— 但用**缓存**，同一根 K 线反复引用
    // VOL/AMOUNT 只转换一次（原先每次引用都重新转换 + 分配）。
    if (name == "VOL" || name == "V" || name == "VOLUME") {
        if (vol_cache_.size() != n) {
            vol_cache_.resize(n);
            for (size_t i = 0; i < n; ++i) vol_cache_[i] = (float)frame_.volume[i];
        }
        out = &vol_cache_;
        return true;
    }
    if (name == "AMOUNT") {
        if (amount_cache_.size() != n) {
            amount_cache_.resize(n);
            for (size_t i = 0; i < n; ++i) amount_cache_[i] = (float)frame_.amount[i];
        }
        out = &amount_cache_;
        return true;
    }
    return false;
}

void Evaluator::SetParam(const std::string& name, float value) {
    std::string key = name;
    for (char& ch : key) {
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);   // 转大写（与标识符一致）
    }
    params_[key] = value;
}

bool Evaluator::HasParam(const std::string& name) const {
    std::string key = name;
    for (char& ch : key) {
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    }
    return params_.find(key) != params_.end();
}

void Evaluator::SetExtra(const std::string& name, const Series& values) {
    std::string key = name;
    for (char& ch : key) {
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    }
    extra_[key] = values;
}

// ============================================================
// 表达式求值（分派）
// ============================================================
//
// **零拷贝约定**：返回的指针指向「已存在的数据」（变量/行情/扩展数据）
// 或「scope_ 池里的中间缓冲」。调用方只读，不拷贝、不释放。
const Series* Evaluator::EvalExpr(const Expr* expr) {
    if (!expr) { Fail("空表达式", 0); return nullptr; }

    switch (expr->type) {
        case NodeType::kNumber:   return EvalNumber(expr);
        case NodeType::kString:   return EvalString(expr);
        case NodeType::kVariable: return EvalVariable(expr);
        case NodeType::kUnary:    return EvalUnary(expr);
        case NodeType::kBinary:   return EvalBinary(expr);
        case NodeType::kFunction: return EvalFunction(expr);
        case NodeType::kMember:
            Fail("暂不支持指标成员访问（" + expr->name + "）：需要复合指标支持",
                 expr->line, expr->name);
            return nullptr;
        case NodeType::kPeriod:
            Fail("暂不支持跨周期引用（#" + expr->period + "）：需要跨周期数据",
                 expr->line, expr->period);
            return nullptr;
        default:
            Fail("未知的表达式节点", expr->line);
            return nullptr;
    }
}

// ---- 数字：整列广播 ----
const Series* Evaluator::EvalNumber(const Expr* expr) {
    Series& buf = scope_.Take();
    buf.assign((size_t)(n_ > 0 ? n_ : 0), expr->number);
    return &buf;
}

// 注：常量节点的缓冲**必须占一层**（不能复用调用者的层）——
// 因为调用者随后还会 Take() 自己的输出层，两者不能是同一块缓冲。

// ---- 字符串：整列广播（函数底座暂不支持字符串参数）----
const Series* Evaluator::EvalString(const Expr* expr) {
    Series& buf = scope_.Take();
    buf.assign((size_t)(n_ > 0 ? n_ : 0), Nan());
    (void)expr;
    return &buf;
}

// ---- 变量引用 ----
//
// **零拷贝**：用户变量 / 内建行情 / 扩展数据都已经在某处存着，
// 直接返回指针，不拷贝整列（原先每次引用都拷 8KB）。
// 只有**公式参数**（标量 N/M/…）需要真的产出一列 —— 用 scratch 缓冲。
const Series* Evaluator::EvalVariable(const Expr* expr) {
    // 1) 用户变量（先查变量表，优先级高于内建——通达信允许同名覆盖）
    auto it = vars_.find(expr->name);
    if (it != vars_.end()) return &it->second;

    // 2) 内建行情变量（零拷贝）
    const Series* builtin = nullptr;
    if (LookupBuiltin(expr->name, builtin)) return builtin;

    // 3) 扩展数据（宿主注入：大盘指数 / 涨跌家数 / 周期类型）—— 零拷贝
    auto eit = extra_.find(expr->name);
    if (eit != extra_.end()) return &eit->second;

    // 4) 公式参数（标量，每根 K 线同值）—— 需要产出整列
    auto pit = params_.find(expr->name);
    if (pit != params_.end()) {
        const size_t n = (size_t)(n_ > 0 ? n_ : 0);
        // 按参数名分开的缓冲：不同参数不能共用同一块（否则两个实参会别名）
        Series& buf = param_buffers_[expr->name];
        buf.assign(n, pit->second);
        return &buf;
    }

    Fail("未定义的变量：" + expr->name, expr->line, expr->name);
    return nullptr;
}

// ---- 一元运算 ----
//
// 注意：运算循环会写满 out 的每一项，**不需要预填 NaN**
// （原先 `out.assign(n, Nan())` 是一次多余的整列写入 —— 每个节点多写 8KB）。
const Series* Evaluator::EvalUnary(const Expr* expr) {
    // 先占自己的输出层，再求值子节点 —— 子节点会在更深的层
    const int my_level = scope_.depth();
    Series& out = scope_.Take();

    const Series* operand = EvalExpr(expr->object.get());
    if (!operand) { scope_.ReleaseTo(my_level); return nullptr; }

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);

    if (expr->op == "-") {
        for (size_t i = 0; i < n; ++i)
            out[i] = IsValid((*operand)[i]) ? -(*operand)[i] : Nan();
        scope_.ReleaseTo(my_level + 1);
        return &out;
    }
    if (expr->op == "+") {
        for (size_t i = 0; i < n; ++i) out[i] = (*operand)[i];
        scope_.ReleaseTo(my_level + 1);
        return &out;
    }
    if (expr->op == "NOT") {
        // 与 formula::NOT_ 一致：NaN 输入 → NaN 输出（非 0）
        for (size_t i = 0; i < n; ++i)
            out[i] = IsValid((*operand)[i]) ? ((*operand)[i] == 0.f ? 1.f : 0.f) : Nan();
        scope_.ReleaseTo(my_level + 1);
        return &out;
    }
    Fail("未支持的一元运算符：" + expr->op, expr->line);
    scope_.ReleaseTo(my_level);
    return nullptr;
}

// ---- 二元运算（编译器内建，不在函数库里）----
//
// 效率：运算符判定**提到循环外**（原先在内层逐根做字符串比较，
// 每根 3~6 次 std::string::operator==）。改用枚举分派。
const Series* Evaluator::EvalBinary(const Expr* expr) {
    if (expr->args.size() != 1) { Fail("二元运算符参数数异常", expr->line); return nullptr; }

    // 先占自己的输出层，再求值两个操作数（它们在更深的层）
    const int my_level = scope_.depth();
    Series& out = scope_.Take();

    const Series* lhs = EvalExpr(expr->object.get());
    if (!lhs) { scope_.ReleaseTo(my_level); return nullptr; }
    const Series* rhs = EvalExpr(expr->args[0].get());
    if (!rhs) { scope_.ReleaseTo(my_level); return nullptr; }

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    const std::string& op = expr->op;

    // 算术：字符判定（单字符比较，比字符串比较快得多）
    if (op.size() == 1) {
        const char c = op[0];
        if (c == '+' || c == '-' || c == '*' || c == '/') {
            for (size_t i = 0; i < n; ++i) {
                const float x = (*lhs)[i], y = (*rhs)[i];
                if (!IsValid(x) || !IsValid(y)) { out[i] = Nan(); continue; }
                switch (c) {
                    case '+': out[i] = x + y; break;
                    case '-': out[i] = x - y; break;
                    case '*': out[i] = x * y; break;
                    default:  out[i] = (y != 0.f) ? x / y : Nan(); break;  // 除零 → 无效值
                }
            }
            scope_.ReleaseTo(my_level + 1);
            return &out;
        }
        if (c == '%') {
            for (size_t i = 0; i < n; ++i) {
                const float x = (*lhs)[i], y = (*rhs)[i];
                out[i] = (IsValid(x) && IsValid(y) && y != 0.f) ? std::fmod(x, y) : Nan();
            }
            scope_.ReleaseTo(my_level + 1);
            return &out;
        }
    }

    // 比较运算：返回 1/0；任一侧无效 → 0（与 formula::BETWEEN 一致）
    enum CmpOp { kEq, kNe, kLt, kLe, kGt, kGe };
    CmpOp cmp;
    if      (op == "="  || op == "==") cmp = kEq;
    else if (op == "!=" || op == "<>") cmp = kNe;
    else if (op == "<")                cmp = kLt;
    else if (op == "<=")               cmp = kLe;
    else if (op == ">")                cmp = kGt;
    else if (op == ">=")               cmp = kGe;
    else {
        // 逻辑运算：AND 优先于 OR（层级已在语法层保证）
        if (op == "AND" || op == "OR") {
            const bool is_and = (op == "AND");
            for (size_t i = 0; i < n; ++i) {
                const bool x = Truthy((*lhs)[i]);
                const bool y = Truthy((*rhs)[i]);
                out[i] = (is_and ? (x && y) : (x || y)) ? 1.f : 0.f;
            }
            scope_.ReleaseTo(my_level + 1);
            return &out;
        }
        Fail("未支持的二元运算符：" + op, expr->line);
        scope_.ReleaseTo(my_level);
        return nullptr;
    }
    for (size_t i = 0; i < n; ++i) {
        const float x = (*lhs)[i], y = (*rhs)[i];
        if (!IsValid(x) || !IsValid(y)) { out[i] = 0.f; continue; }
        bool r = false;
        switch (cmp) {
            case kEq: r = (x == y); break;
            case kNe: r = (x != y); break;
            case kLt: r = (x <  y); break;
            case kLe: r = (x <= y); break;
            case kGt: r = (x >  y); break;
            default:   r = (x >= y); break;
        }
        out[i] = r ? 1.f : 0.f;
    }
    scope_.ReleaseTo(my_level + 1);
    return &out;
}

// ---- 函数调用 ----
//
// 效率要点：
//   1) 实参**零拷贝** —— `EvalExpr` 返回指针，直接 `Arg::S(ptr)`，
//      不再为每个实参分配一个 vector（原先 `std::vector<Series> arg_series(nargs)`）。
//   2) `arg_list` 用**固定小数组**（最多 8 个实参）—— 避免每次调用分配 vector。
//      超过 8 个才退化到堆分配。
//   3) 结果写入 scope 池的缓冲，**不再预填 NaN**（每个内核开头自己 FillNan）。
const Series* Evaluator::EvalFunction(const Expr* expr) {
    // 被调对象（KDJ.K#WEEK(N,3,3) 这类）暂不支持
    if (expr->object) {
        Fail("暂不支持带被调对象的函数：" + expr->name, expr->line, expr->name);
        return nullptr;
    }


    const fivts_dsl::DslEntry* entry = fivts_dsl::Lookup(expr->name.c_str());
    if (!entry) {
        Fail("未知的函数：" + expr->name, expr->line, expr->name);
        return nullptr;
    }
    const int nargs = (int)expr->args.size();
    if (nargs < entry->min_args) {
        Fail("函数 " + expr->name + " 至少需要 " +
                 std::to_string(entry->min_args) + " 个参数",
             expr->line, expr->name);
        return nullptr;
    }

    // 先占自己的输出层，再求值实参（实参在更深的层）
    const int my_level = scope_.depth();
    Series& out = scope_.Take();

    // 实参表：固定小数组（避免每次调用分配 vector）
    constexpr int kMaxFixedArgs = 8;
    Arg        fixed_args[kMaxFixedArgs];
    std::vector<Arg> heap_args;
    Arg* arg_list = fixed_args;
    if (nargs > kMaxFixedArgs) {
        heap_args.resize((size_t)nargs);
        arg_list = heap_args.data();
    }

    for (int i = 0; i < nargs; ++i) {
        const Expr* a = expr->args[(size_t)i].get();
        // 常量实参：直接传 Arg::C（重要：函数底座的 IntArg 读 At(arg,0)，
        // 若传序列且第 0 项是 NaN 会取不到周期值）
        if (a->type == NodeType::kNumber) {
            arg_list[i] = Arg::C(a->number);
            continue;
        }
        const Series* series = EvalExpr(a);
        if (!series) { scope_.ReleaseTo(my_level); return nullptr; }
        arg_list[i] = Arg::S(series);
    }

    // 调用：结果写入 scope 池缓冲
    DslCtx ctx;
    ctx.n = n_;
    if (!extra_.empty()) ctx.extra = &extra_;
    out.resize((size_t)(n_ > 0 ? n_ : 0));
    ctx.out_series = &out;         // 让快路径能就地写（省一次分配 + 一次拷贝）
    ctx.scratch = &scratch_;       // 通用临时缓冲（跨调用复用）
    ctx.window_buf = &window_buf_;
    ctx.window_ok  = &window_ok_;
    entry->impl(ctx, arg_list, nargs, out.data(), n_);
    scope_.ReleaseTo(my_level + 1);       // 释放实参占用的层
    return &out;
}

// ============================================================
// 主流程
// ============================================================
bool Evaluator::Run(EvalResult& out) {
    err_msg_.clear();
    err_line_ = 0;
    err_var_.clear();
    vars_.clear();
    outputs_.clear();
    scope_.Reset();

    for (const auto& stmt : formula_.stmts) {
        if (!stmt) continue;

        // 每条语句从同一层开始：语句结束后把池恢复到语句起始深度，
        // 这样下一条语句复用同样的缓冲（否则深度单调上升 → 每次都新分配）
        const int stmt_level = scope_.depth();

        const Series* values = EvalExpr(stmt->expr.get());
        if (!values) {
            scope_.ReleaseTo(stmt_level);
            out.ok = false;
            out.message = err_msg_;
            out.line = err_line_;
            out.var_name = err_var_;
            out.outputs = outputs_;
            out.variables = vars_;
            return false;
        }

        // 写入变量表（`:=` 与 `:` 都会写）。
        // 值可能指向 scope 池里的缓冲（下一条语句会复用那块缓冲），
        // 所以必须**拷贝一份**存进变量表 —— 这是必要的拷贝，不是浪费。
        vars_[stmt->name] = *values;

        // 只有 `:` 才登记输出线
        if (stmt->type == NodeType::kOutput) {
            OutputLine line;
            line.name = stmt->name;
            line.values = *values;          // 与变量表共享内容（各自一份）
            line.attrs = stmt->attrs;
            outputs_.push_back(std::move(line));
        }

        // 语句结束：释放本语句占用的层（缓冲留在池里复用）
        scope_.ReleaseTo(stmt_level);
    }

    out.ok = true;
    out.outputs = outputs_;
    out.variables = vars_;
    return true;
}

}  // namespace dsl
