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
    // 绑定期：把变量名解析成槽位号（照搬通达信「编译期绑定」）。
    // 之后求值期变量引用只是**一次数组下标**，零 map 查找、零字符串比较。
    Bind(const_cast<Formula&>(formula_), binding_);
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
// **零拷贝**：行情各列本来就在 frame_ 里，直接返回指针即可。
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
// 返回 `Arg`：能表达「常量 / 拥有型序列 / 非拥有视图」三种形态，
// 从而变量、行情、扩展数据都能**零拷贝**地传给下游。
Arg Evaluator::EvalExpr(const Expr* expr) {
    if (!expr) { Fail("空表达式", 0); return Arg(); }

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
            return Arg();
        case NodeType::kPeriod:
            Fail("暂不支持跨周期引用（#" + expr->period + "）：需要跨周期数据",
                 expr->line, expr->period);
            return Arg();
        default:
            Fail("未知的表达式节点", expr->line);
            return Arg();
    }
}

// ---- 数字：整列广播 ----
Arg Evaluator::EvalNumber(const Expr* expr) {
    Series& buf = scope_.Take();
    buf.assign((size_t)(n_ > 0 ? n_ : 0), expr->number);
    return Arg::S(&buf);
}

// ---- 字符串：整列广播（函数底座暂不支持字符串参数）----
Arg Evaluator::EvalString(const Expr* expr) {
    Series& buf = scope_.Take();
    buf.assign((size_t)(n_ > 0 ? n_ : 0), Nan());
    (void)expr;
    return Arg::S(&buf);
}

// ---- 变量引用 ----
//
// **零拷贝 + 零查表**：
//   · 用户变量 → 绑定期已解析成槽位号，这里直接算 pool 里的地址
//   · 内建行情 / 扩展数据 → 本来就存在于别处
//   两者都用**非拥有视图**（裸指针 + 长度）表达。
Arg Evaluator::EvalVariable(const Expr* expr) {
    // 1) 用户变量：槽位 → pool 的一段（一次数组下标，无 map 查找）
    if (expr->slot >= 0 && pool_base_ != nullptr) {
        const size_t offset = (size_t)expr->slot * (size_t)(n_ > 0 ? n_ : 0);
        return Arg::V(pool_base_ + offset, n_);
    }

    // 2) 内建行情变量（零拷贝）
    const Series* builtin = nullptr;
    if (LookupBuiltin(expr->name, builtin)) return Arg::S(builtin);

    // 3) 扩展数据（宿主注入：大盘指数 / 涨跌家数 / 周期类型）—— 零拷贝
    auto eit = extra_.find(expr->name);
    if (eit != extra_.end()) return Arg::S(&eit->second);

    // 4) 公式参数（标量，每根 K 线同值）—— 需要产出整列
    auto pit = params_.find(expr->name);
    if (pit != params_.end()) {
        const size_t n = (size_t)(n_ > 0 ? n_ : 0);
        // 按参数名分开的缓冲：不同参数不能共用同一块（否则两个实参会别名）
        Series& buf = param_buffers_[expr->name];
        buf.assign(n, pit->second);
        return Arg::S(&buf);
    }

    Fail("未定义的变量：" + expr->name, expr->line, expr->name);
    return Arg();
}

// ---- 一元运算 ----
//
// 注意：运算循环会写满 out 的每一项，**不需要预填 NaN**
// （原先 `out.assign(n, Nan())` 是一次多余的整列写入 —— 每个节点多写 8KB）。
Arg Evaluator::EvalUnary(const Expr* expr) {
    // 先占自己的输出层，再求值子节点 —— 子节点会在更深的层
    const int my_level = scope_.depth();
    Series& out = scope_.Take();

    const Arg operand = EvalExpr(expr->object.get());
    if (!IsValidArg(operand)) { scope_.ReleaseTo(my_level); return Arg(); }

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    DslCtx ctx;
    ctx.n = n_;

    if (expr->op == "-") {
        for (size_t i = 0; i < n; ++i) {
            const float x = ctx.At(operand, (int)i);
            out[i] = IsValid(x) ? -x : Nan();
        }
        scope_.ReleaseTo(my_level + 1);
        return Arg::S(&out);
    }
    if (expr->op == "+") {
        for (size_t i = 0; i < n; ++i) out[i] = ctx.At(operand, (int)i);
        scope_.ReleaseTo(my_level + 1);
        return Arg::S(&out);
    }
    if (expr->op == "NOT") {
        // 与 formula::NOT_ 一致：NaN 输入 → NaN 输出（非 0）
        for (size_t i = 0; i < n; ++i) {
            const float x = ctx.At(operand, (int)i);
            out[i] = IsValid(x) ? (x == 0.f ? 1.f : 0.f) : Nan();
        }
        scope_.ReleaseTo(my_level + 1);
        return Arg::S(&out);
    }
    Fail("未支持的一元运算符：" + expr->op, expr->line);
    scope_.ReleaseTo(my_level);
    return Arg();
}

// ---- 二元运算（编译器内建，不在函数库里）----
//
// 效率：运算符判定**提到循环外**（原先在内层逐根做字符串比较，
// 每根 3~6 次 std::string::operator==）。改用枚举分派。
Arg Evaluator::EvalBinary(const Expr* expr) {
    if (expr->args.size() != 1) { Fail("二元运算符参数数异常", expr->line); return Arg(); }

    // 先占自己的输出层，再求值两个操作数（它们在更深的层）
    const int my_level = scope_.depth();
    Series& out = scope_.Take();

    const Arg lhs = EvalExpr(expr->object.get());
    if (!IsValidArg(lhs)) { scope_.ReleaseTo(my_level); return Arg(); }
    const Arg rhs = EvalExpr(expr->args[0].get());
    if (!IsValidArg(rhs)) { scope_.ReleaseTo(my_level); return Arg(); }

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    DslCtx ctx;
    ctx.n = n_;
    const std::string& op = expr->op;

    // 算术：字符判定（单字符比较，比字符串比较快得多）
    if (op.size() == 1) {
        const char c = op[0];
        if (c == '+' || c == '-' || c == '*' || c == '/') {
            for (size_t i = 0; i < n; ++i) {
                const float x = ctx.At(lhs, (int)i), y = ctx.At(rhs, (int)i);
                if (!IsValid(x) || !IsValid(y)) { out[i] = Nan(); continue; }
                switch (c) {
                    case '+': out[i] = x + y; break;
                    case '-': out[i] = x - y; break;
                    case '*': out[i] = x * y; break;
                    default:  out[i] = (y != 0.f) ? x / y : Nan(); break;  // 除零 → 无效值
                }
            }
            scope_.ReleaseTo(my_level + 1);
            return Arg::S(&out);
        }
        if (c == '%') {
            for (size_t i = 0; i < n; ++i) {
                const float x = ctx.At(lhs, (int)i), y = ctx.At(rhs, (int)i);
                out[i] = (IsValid(x) && IsValid(y) && y != 0.f) ? std::fmod(x, y) : Nan();
            }
            scope_.ReleaseTo(my_level + 1);
            return Arg::S(&out);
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
                const bool x = Truthy(ctx.At(lhs, (int)i));
                const bool y = Truthy(ctx.At(rhs, (int)i));
                out[i] = (is_and ? (x && y) : (x || y)) ? 1.f : 0.f;
            }
            scope_.ReleaseTo(my_level + 1);
            return Arg::S(&out);
        }
        Fail("未支持的二元运算符：" + op, expr->line);
        scope_.ReleaseTo(my_level);
        return Arg();
    }
    for (size_t i = 0; i < n; ++i) {
        const float x = ctx.At(lhs, (int)i), y = ctx.At(rhs, (int)i);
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
    return Arg::S(&out);
}

// ---- 函数调用 ----
//
// 效率要点：
//   1) 实参**零拷贝** —— 实参是 `Arg`（可表达非拥有视图），直接传下去，
//      不为每个实参分配一个 vector。
//   2) `arg_list` 用**固定小数组**（最多 8 个实参）—— 避免每次调用分配 vector。
//   3) 结果写入 scope 池的缓冲，**不再预填 NaN**（每个内核开头自己 FillNan）。
Arg Evaluator::EvalFunction(const Expr* expr) {
    // 被调对象（KDJ.K#WEEK(N,3,3) 这类）暂不支持
    if (expr->object) {
        Fail("暂不支持带被调对象的函数：" + expr->name, expr->line, expr->name);
        return Arg();
    }

    const fivts_dsl::DslEntry* entry = fivts_dsl::Lookup(expr->name.c_str());
    if (!entry) {
        Fail("未知的函数：" + expr->name, expr->line, expr->name);
        return Arg();
    }
    const int nargs = (int)expr->args.size();
    if (nargs < entry->min_args) {
        Fail("函数 " + expr->name + " 至少需要 " +
                 std::to_string(entry->min_args) + " 个参数",
             expr->line, expr->name);
        return Arg();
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
        arg_list[i] = EvalExpr(a);
        if (!IsValidArg(arg_list[i])) { scope_.ReleaseTo(my_level); return Arg(); }
    }

    // 调用：结果写入 scope 池缓冲
    DslCtx ctx;
    ctx.n = n_;
    if (!extra_.empty()) ctx.extra = &extra_;
    out.resize((size_t)(n_ > 0 ? n_ : 0));
    scratch_.resize((size_t)(n_ > 0 ? n_ : 0));
    ctx.out_series = &out;         // 让快路径能就地写（省一次分配 + 一次拷贝）
    ctx.scratch = &scratch_;       // 通用临时缓冲（跨调用复用）
    ctx.window_buf = &window_buf_;
    ctx.window_ok  = &window_ok_;
    entry->impl(ctx, arg_list, nargs, out.data(), n_);
    scope_.ReleaseTo(my_level + 1);       // 释放实参占用的层
    return Arg::S(&out);
}

// ============================================================
// 主流程
// ============================================================
//
// 照搬通达信的设计（反编译实证见 _tools/ccalcbase.txt）：
//   · 绑定期：变量名 → 槽位号（编译期完成，运行期零查表）
//   · 存储：一个连续 pool，**一次分配** `(K线数+1) × 每根记录字节`
//   · 变量 = pool 里的偏移，输出线 = 带 is_output 标记的槽位
bool Evaluator::Run(EvalResult& out) {
    err_msg_.clear();
    err_line_ = 0;
    err_var_.clear();
    scope_.Reset();
    out.ok = true;          // out 可能被复用（上一轮失败过）

    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    const size_t slot_count = (size_t)binding_.slot_count;

    // 一次分配：pool 容纳全部槽位（每槽位一段 n 根）。
    // **不清零**：每个槽位的那一段都会在下面被完整写入，
    // 预先填 NaN 是一次纯浪费的整列写入（n × 槽位数 个 float）。
    // 容量在多次 Run 之间保留 → 稳态零分配。
    out.pool.clear();
    out.pool.resize(n * slot_count + 1);
    out.slots.clear();
    out.slots.resize(slot_count);
    pool_base_ = out.pool.data();

    DslCtx ctx;
    ctx.n = (int)n;

    for (const auto& stmt : formula_.stmts) {
        if (!stmt) continue;

        const Arg values = EvalExpr(stmt->expr.get());
        if (!IsValidArg(values)) {
            out.ok = false;
            out.message = err_msg_;
            out.line = err_line_;
            out.var_name = err_var_;
            out.pool.clear();
            out.slots.clear();
            pool_base_ = nullptr;
            return false;
        }

        // 写入该语句对应槽位的那一段（零冗余写入：直接搬过去）
        const int slot = stmt->slot;
        if (slot >= 0) {
            float* dst = out.pool.data() + (size_t)slot * n;
            for (size_t i = 0; i < n; ++i) dst[i] = ctx.At(values, (int)i);

            EvalSlot& s = out.slots[(size_t)slot];
            s.name      = stmt->name;
            s.offset    = (size_t)slot * n;
            s.length    = n;
            s.is_output = (stmt->type == NodeType::kOutput);
            if (s.is_output) s.attrs = stmt->attrs;
        }
    }

    return true;
}

}  // namespace dsl
