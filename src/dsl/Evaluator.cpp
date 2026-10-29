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
    : frame_(frame), formula_(formula) {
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
bool Evaluator::LookupBuiltin(const std::string& name, Series& out) const {
    const size_t n = (size_t)(n_ > 0 ? n_ : 0);

    // 价格类（float）
    if (name == "CLOSE" || name == "C") { out = frame_.close;  return true; }
    if (name == "OPEN"  || name == "O") { out = frame_.open;   return true; }
    if (name == "HIGH"  || name == "H") { out = frame_.high;   return true; }
    if (name == "LOW"   || name == "L") { out = frame_.low;    return true; }

    // 成交量/成交额（Frame 里是 double，转 float 与序列类型一致）
    if (name == "VOL" || name == "V" || name == "VOLUME") {
        out.resize(n);
        for (size_t i = 0; i < n; ++i) out[i] = (float)frame_.volume[i];
        return true;
    }
    if (name == "AMOUNT") {
        out.resize(n);
        for (size_t i = 0; i < n; ++i) out[i] = (float)frame_.amount[i];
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
bool Evaluator::EvalExpr(const Expr* expr, Series& out) {
    if (!expr) return Fail("空表达式", 0);

    switch (expr->type) {
        case NodeType::kNumber:   return EvalNumber(expr, out);
        case NodeType::kString:   return EvalString(expr, out);
        case NodeType::kVariable: return EvalVariable(expr, out);
        case NodeType::kUnary:    return EvalUnary(expr, out);
        case NodeType::kBinary:   return EvalBinary(expr, out);
        case NodeType::kFunction: return EvalFunction(expr, out);
        case NodeType::kMember:
            return Fail("暂不支持指标成员访问（" + expr->name + "）：需要复合指标支持",
                        expr->line, expr->name);
        case NodeType::kPeriod:
            return Fail("暂不支持跨周期引用（#" + expr->period + "）：需要跨周期数据",
                        expr->line, expr->period);
        default:
            return Fail("未知的表达式节点", expr->line);
    }
}

// ---- 数字：整列广播 ----
bool Evaluator::EvalNumber(const Expr* expr, Series& out) {
    out.assign((size_t)(n_ > 0 ? n_ : 0), expr->number);
    return true;
}

// ---- 字符串：整列广播（函数底座暂不支持字符串参数）----
bool Evaluator::EvalString(const Expr* expr, Series& out) {
    out.assign((size_t)(n_ > 0 ? n_ : 0), Nan());
    (void)expr;
    return true;
}

// ---- 变量引用 ----
bool Evaluator::EvalVariable(const Expr* expr, Series& out) {
    // 1) 用户变量（先查变量表，优先级高于内建——通达信允许同名覆盖）
    auto it = vars_.find(expr->name);
    if (it != vars_.end()) { out = it->second; return true; }

    // 2) 公式参数（标量，每根 K 线同值）
    auto pit = params_.find(expr->name);
    if (pit != params_.end()) {
        out.assign((size_t)(n_ > 0 ? n_ : 0), pit->second);
        return true;
    }

    // 3) 内建行情变量
    if (LookupBuiltin(expr->name, out)) return true;

    // 4) 扩展数据（宿主注入：大盘指数 / 涨跌家数 / 周期类型）
    auto eit = extra_.find(expr->name);
    if (eit != extra_.end()) { out = eit->second; return true; }

    return Fail("未定义的变量：" + expr->name, expr->line, expr->name);
}

// ---- 一元运算 ----
bool Evaluator::EvalUnary(const Expr* expr, Series& out) {
    Series operand;
    if (!EvalExpr(expr->object.get(), operand)) return false;

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    out.assign(n, Nan());

    if (expr->op == "-") {
        for (size_t i = 0; i < n; ++i)
            out[i] = IsValid(operand[i]) ? -operand[i] : Nan();
        return true;
    }
    if (expr->op == "+") {
        out = operand;
        return true;
    }
    if (expr->op == "NOT") {
        // 与 formula::NOT_ 一致：NaN 输入 → NaN 输出（非 0）
        for (size_t i = 0; i < n; ++i)
            out[i] = IsValid(operand[i]) ? (operand[i] == 0.f ? 1.f : 0.f) : Nan();
        return true;
    }
    return Fail("未支持的一元运算符：" + expr->op, expr->line);
}

// ---- 二元运算（编译器内建，不在函数库里）----
bool Evaluator::EvalBinary(const Expr* expr, Series& out) {
    if (expr->args.size() != 1) return Fail("二元运算符参数数异常", expr->line);

    Series lhs, rhs;
    if (!EvalExpr(expr->object.get(), lhs)) return false;
    if (!EvalExpr(expr->args[0].get(), rhs)) return false;

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    out.assign(n, Nan());
    const std::string& op = expr->op;

    if (op == "+" || op == "-" || op == "*" || op == "/") {
        for (size_t i = 0; i < n; ++i) {
            const float x = lhs[i], y = rhs[i];
            if (!IsValid(x) || !IsValid(y)) { out[i] = Nan(); continue; }
            if (op == "+")      out[i] = x + y;
            else if (op == "-") out[i] = x - y;
            else if (op == "*") out[i] = x * y;
            else                out[i] = (y != 0.f) ? x / y : Nan();   // 除零 → 无效值
        }
        return true;
    }
    if (op == "%") {
        for (size_t i = 0; i < n; ++i) {
            const float x = lhs[i], y = rhs[i];
            out[i] = (IsValid(x) && IsValid(y) && y != 0.f) ? std::fmod(x, y) : Nan();
        }
        return true;
    }

    // 比较运算：返回 1/0；任一侧无效 → 0（与 formula::BETWEEN 一致）
    if (op == "=" || op == "==" || op == "!=" || op == "<>" ||
        op == "<" || op == "<=" || op == ">" || op == ">=") {
        for (size_t i = 0; i < n; ++i) {
            const float x = lhs[i], y = rhs[i];
            if (!IsValid(x) || !IsValid(y)) { out[i] = 0.f; continue; }
            bool r = false;
            if (op == "=" || op == "==")      r = (x == y);
            else if (op == "!=" || op == "<>") r = (x != y);
            else if (op == "<")              r = (x < y);
            else if (op == "<=")             r = (x <= y);
            else if (op == ">")              r = (x > y);
            else                             r = (x >= y);
            out[i] = r ? 1.f : 0.f;
        }
        return true;
    }

    // 逻辑运算：AND 优先于 OR（层级已在语法层保证）
    if (op == "AND" || op == "OR") {
        for (size_t i = 0; i < n; ++i) {
            const bool x = Truthy(lhs[i]);
            const bool y = Truthy(rhs[i]);
            out[i] = (op == "AND") ? ((x && y) ? 1.f : 0.f)
                                   : ((x || y) ? 1.f : 0.f);
        }
        return true;
    }

    return Fail("未支持的二元运算符：" + op, expr->line);
}

// ---- 函数调用 ----
bool Evaluator::EvalFunction(const Expr* expr, Series& out) {
    // 被调对象（KDJ.K#WEEK(N,3,3) 这类）暂不支持
    if (expr->object) {
        return Fail("暂不支持带被调对象的函数：" + expr->name, expr->line, expr->name);
    }

    const fivts_dsl::DslEntry* entry = fivts_dsl::Lookup(expr->name.c_str());
    if (!entry) {
        return Fail("未知的函数：" + expr->name, expr->line, expr->name);
    }
    if ((int)expr->args.size() < entry->min_args) {
        return Fail("函数 " + expr->name + " 至少需要 " +
                        std::to_string(entry->min_args) + " 个参数",
                    expr->line, expr->name);
    }

    // 逐个求值实参
    const size_t nargs = expr->args.size();
    std::vector<Series> arg_series(nargs);
    std::vector<Arg>    arg_list(nargs);

    for (size_t i = 0; i < nargs; ++i) {
        const Expr* a = expr->args[i].get();
        // 常量实参：直接传 Arg::C（重要：函数底座的 IntArg 读 At(arg,0)，
        // 若传序列且第 0 项是 NaN 会取不到周期值）
        if (a->type == NodeType::kNumber) {
            arg_list[i] = Arg::C(a->number);
            continue;
        }
        if (!EvalExpr(a, arg_series[i])) return false;
        arg_list[i] = Arg::S(&arg_series[i]);
    }

    // 调用
    DslCtx ctx;
    ctx.n = n_;
    if (!extra_.empty()) ctx.extra = &extra_;
    out.assign((size_t)(n_ > 0 ? n_ : 0), Nan());
    entry->impl(ctx, arg_list.data(), (int)nargs, out.data(), n_);
    return true;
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

    for (const auto& stmt : formula_.stmts) {
        if (!stmt) continue;

        Series values;
        if (!EvalExpr(stmt->expr.get(), values)) {
            out.ok = false;
            out.message = err_msg_;
            out.line = err_line_;
            out.var_name = err_var_;
            out.outputs = outputs_;
            out.variables = vars_;
            return false;
        }

        // 写入变量表（`:=` 与 `:` 都会写）
        vars_[stmt->name] = values;

        // 只有 `:` 才登记输出线
        if (stmt->type == NodeType::kOutput) {
            OutputLine line;
            line.name = stmt->name;
            line.values = values;
            line.attrs = stmt->attrs;
            outputs_.push_back(std::move(line));
        }
    }

    out.ok = true;
    out.outputs = outputs_;
    out.variables = vars_;
    return true;
}

}  // namespace dsl
