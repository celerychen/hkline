#include "Evaluator.h"

#include <cmath>
#include <map>

#include "formula/dsl/UserFormula.h"                              // dsl::UserFormulaResolver / CompiledFormula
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

void Evaluator::SetSeriesParam(const std::string& name, const fivts_dsl::Arg& a) {
    std::string key = name;
    for (char& ch : key) {
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);   // 转大写（与标识符一致）
    }
    series_params_[key] = a;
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

// ---- 字符串字面量：作为 Arg::T 传给 CODELIKE/NAMELIKE 等字符串函数 ----
// 字符串内容在 Formula AST 的 Expr::text 里（生命周期覆盖求值），零拷贝传引用。
// 若被误用于数值上下文，At/Materialize 读到 NaN，不会污染计算。
Arg Evaluator::EvalString(const Expr* expr) {
    return Arg::T(&expr->text);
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

    // 3.5) 序列型参数（被引用公式时，外层把序列实参按名绑给 P1.. 等）
    auto sit = series_params_.find(expr->name);
    if (sit != series_params_.end()) return sit->second;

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
// ---- 用户公式引用（USERFORMULA[.OUT](...)）----
//
// 流程：
//   1) 经 resolver_ 解析成已编译公式（缓存 + 依赖图 + 环检测由实现负责）。
//   2) 实参位置映射到子公式参数 P1/P2/…，标量或序列皆可。
//   3) 建一个独立子求值器（复用同一 frame）求值，取指定输出线拷回。
//   4) 子结果写入 cf->result（缓存持有，稳定存储），再拷进本层缓冲，
//      避免同一公式被多次引用时互相别名。
Arg Evaluator::EvalUserCall(const CompiledFormula* cf, const Expr* expr) {
    const int my_level = scope_.depth();
    const size_t n = (size_t)(n_ > 0 ? n_ : 0);
    const std::string& name = expr->name;

    // 1) 确定目标输出线：OUT 选择器优先，否则取主输出（首条输出线）
    std::string target;
    if (expr->object && expr->object->type == NodeType::kMember)
        target = expr->object->name;
    else if (!cf->output_names.empty())
        target = cf->output_names.front();

    if (!target.empty()) {
        bool found = false;
        for (const auto& o : cf->output_names) if (o == target) { found = true; break; }
        if (!found) {
            Fail("公式 " + name + " 无输出 " + target, expr->line, name);
            scope_.ReleaseTo(my_level);
            return Arg();
        }
    }
    if (target.empty()) {
        Fail("公式 " + name + " 没有可引用的输出线", expr->line, name);
        scope_.ReleaseTo(my_level);
        return Arg();
    }

    // 2) 实参个数校验
    const int nargs = (int)expr->args.size();
    const int nparams = (int)cf->param_defaults.size();
    if (nargs > nparams) {
        Fail("公式 " + name + " 参数过多（最多 " + std::to_string(nparams) + " 个）",
             expr->line, name);
        scope_.ReleaseTo(my_level);
        return Arg();
    }

    // 3) 先占输出缓冲（与 EvalFunction 同层管理）
    Series& dst = scope_.Take();

    // 4) 求值各实参（可能占用更深层）
    std::vector<Arg> argvals;
    argvals.reserve((size_t)nargs);
    for (int i = 0; i < nargs; ++i) {
        const Expr* a = expr->args[(size_t)i].get();
        if (a->type == NodeType::kNumber) { argvals.push_back(Arg::C(a->number)); continue; }
        Arg v = EvalExpr(a);
        if (!IsValidArg(v)) { scope_.ReleaseTo(my_level); return Arg(); }
        argvals.push_back(v);
    }

    // 5) 构建子求值器（复用同一 frame），注入参数
    Evaluator sub(frame_, cf->formula);
    sub.SetResolver(resolver_);
    for (const auto& pd : cf->param_defaults) sub.SetParam(pd.first, pd.second);  // 默认值
    // 序列实参统一转成「拥有型」Arg::S 再注入：FastSeries 只认 Arg::S（视图 Arg::V
    // 会被迫退回慢速窗口累加器 —— 数值等价但浮点顺序不同、且慢 5~8 倍）。
    // 一次复制成本远低于快路径收益；缓冲存活到本函数返回（晚于 sub.Run）。
    std::vector<std::vector<float>> series_copies;
    for (int i = 0; i < nargs; ++i) {
        const std::string& pname = cf->param_defaults[(size_t)i].first;
        if (expr->args[(size_t)i]->type == NodeType::kNumber) {
            sub.SetParam(pname, expr->args[(size_t)i]->number);   // 字面量覆盖默认值
        } else {
            const Arg& av = argvals[(size_t)i];
            if (av.is_const || av.s == nullptr) {
                const float* p = (av.s != nullptr) ? av.s->data() : av.p;
                const int   len = (av.s != nullptr) ? (int)av.s->size() : (int)n;
                series_copies.emplace_back();
                auto& buf = series_copies.back();
                const int take = (len > (int)n) ? (int)n : len;
                buf.assign(p, p + take);
                sub.SetSeriesParam(pname, Arg::S(&buf));
            } else {
                sub.SetSeriesParam(pname, av);                     // 已是拥有型，零拷贝
            }
        }
    }

    // 6) 求值子公式（结果写入 cf->result，稳定存储）
    //    cf 是 const 指针，但 result 是求值器的复用缓冲（可写），这里 const_cast 是安全的：
    //    缓存实际持有的是非 const 对象，const 只是接口层的只读契约。
    dsl::CompiledFormula* cf_nc = const_cast<dsl::CompiledFormula*>(cf);
    if (!sub.Run(cf_nc->result)) {
        Fail("引用公式 " + name + " 求值失败：" + cf_nc->result.message, expr->line, name);
        scope_.ReleaseTo(my_level);
        return Arg();
    }

    // 7) 取目标输出列，拷进 dst（避免多次引用互相别名）
    const int slot = cf_nc->result.find(target);
    if (slot < 0) {
        Fail("公式 " + name + " 输出 " + target + " 未找到", expr->line, name);
        scope_.ReleaseTo(my_level);
        return Arg();
    }
    const float* src = cf_nc->result.data((size_t)slot);
    const size_t len = cf_nc->result.length((size_t)slot);
    dst.resize(n);
    for (size_t i = 0; i < n; ++i) dst[i] = (src && i < len) ? src[i] : Nan();

    scope_.ReleaseTo(my_level + 1);   // 释放实参占用的层，保留 dst
    return Arg::S(&dst);
}

// ---- 函数调用 ----
//
// 效率要点：
//   1) 实参**零拷贝** —— 实参是 `Arg`（可表达非拥有视图），直接传下去，
//      不为每个实参分配一个 vector。
//   2) `arg_list` 用**固定小数组**（最多 8 个实参）—— 避免每次调用分配 vector。
//   3) 结果写入 scope 池的缓冲，**不再预填 NaN**（每个内核开头自己 FillNan）。
Arg Evaluator::EvalFunction(const Expr* expr) {
    const fivts_dsl::DslEntry* entry = fivts_dsl::Lookup(expr->name.c_str());
    if (!entry) {
        // 非系统函数：尝试用户公式引用
        if (resolver_ == nullptr) {
            Fail("未知的函数：" + expr->name, expr->line, expr->name);
            return Arg();
        }
        ResolveStatus st;
        const CompiledFormula* cf = resolver_->Resolve(expr->name, &st);
        if (!cf) {
            if (st == ResolveStatus::Cycle)
                Fail("公式循环引用：" + expr->name, expr->line, expr->name);
            else if (st == ResolveStatus::BadSource)
                Fail("被引用公式 " + expr->name + " 自身存在错误", expr->line, expr->name);
            else
                Fail("引用的公式不存在：" + expr->name, expr->line, expr->name);
            return Arg();
        }
        return EvalUserCall(cf, expr);
    }

    // 系统函数不支持带被调对象（如 KDJ.K#WEEK(N,3,3)）
    if (expr->object) {
        Fail("暂不支持带被调对象的函数：" + expr->name, expr->line, expr->name);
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
    if (!symbol_.empty()) ctx.symbol = &symbol_;
    if (!name_.empty())   ctx.name = &name_;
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
// 照搬通达信的设计（反编译实证见 tools/ccalcbase.txt）：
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
            // 绘图语句（STICKLINE 等）无赋值目标，但同样要画到界面 -> 按输出处理
            s.is_output = (stmt->type == NodeType::kOutput ||
                           stmt->type == NodeType::kDraw);
            if (stmt->type == NodeType::kDraw) s.is_draw_stmt = true;
            if (s.is_output) s.attrs = stmt->attrs;
            // STICKLINE(COND, PRICE1, PRICE2, ...)：柱子从 PRICE1 画到 PRICE2。
            // 记下起点坐标 PRICE1，让绘制层按「每条柱子线各自的基线」画；
            // 否则所有柱子共用一条基线（默认 0），多组柱子会糊成一片。
            if (stmt->type == NodeType::kDraw && stmt->expr &&
                stmt->expr->type == NodeType::kFunction &&
                stmt->expr->name == "STICKLINE" &&
                stmt->expr->args.size() >= 2) {
                const fivts_dsl::Arg base = EvalExpr(stmt->expr->args[1].get());
                // PRICE1 → 柱体**起点序列**（逐根）。常量与序列统一成序列存：
                // 通达信就是逐根从 PRICE1 画到 PRICE2（CChartBarSerie::GetBarRectangle），
                // 只存标量的话 PRICE1 一旦是序列就全错。
                s.bar_base_series.clear();
                if (base.is_const) {
                    s.bar_base_series.assign((size_t)n_, base.c);
                } else {
                    const float* bp   = base.s ? base.s->data() : base.p;
                    const int    blen = base.s ? (int)base.s->size() : base.len;
                    if (bp && blen > 0) {
                        const int take = (blen < n_) ? blen : n_;
                        s.bar_base_series.assign(bp, bp + take);
                        if (take < n_) s.bar_base_series.resize((size_t)n_, Nan());
                    }
                }
                // STICKLINE(COND,PRICE1,PRICE2,WIDTH,EMPTY)：EMPTY≠0 → 空心柱（虚框，只描边）
                if (stmt->expr->args.size() >= 5) {
                    const fivts_dsl::Arg empty = EvalExpr(stmt->expr->args[4].get());
                    float ev = 0.f;
                    if (empty.is_const) ev = empty.c;
                    else if (empty.s && !empty.s->empty()) ev = (*empty.s)[0];
                    else if (empty.p && empty.len > 0)   ev = empty.p[0];
                    s.hollow = (ev != 0.f);
                }
                // WIDTH：柱宽比例 = WIDTH/10（10 视为满宽），钳到 [0,1]
                if (stmt->expr->args.size() >= 4) {
                    const fivts_dsl::Arg w = EvalExpr(stmt->expr->args[3].get());
                    float wv = 0.f;
                    if (w.is_const) wv = w.c;
                    else if (w.s && !w.s->empty()) wv = (*w.s)[0];
                    else if (w.p && w.len > 0)    wv = w.p[0];
                    if (wv == wv) {                       // 非 NaN
                        if (wv < 0.f) wv = 0.f;
                        if (wv > 10.f) wv = 10.f;
                        s.has_bar_ratio = true;
                        s.bar_ratio = wv / 10.f;
                    }
                }
            }
        }
    }

    return true;
}

}  // namespace dsl
