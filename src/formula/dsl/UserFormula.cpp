// ============================================================
// 用户公式 · AST 辅助（收集引用 / 抽取输出）
// ------------------------------------------------------------
// 这些函数只依赖 dsl 自身（不依赖公式管理器），因此可被轻量测试工程复用。
// ============================================================
#include "formula/dsl/UserFormula.h"
#include "indicators/fiv_ts/dsl/DslTable.h"   // fivts_dsl::Lookup（区分系统/用户函数）

#include <functional>
#include <set>

namespace dsl {

void CollectFormulaRefs(const Formula& f, std::vector<std::string>& refs) {
    std::set<std::string> seen;
    std::function<void(const Expr*)> walk = [&](const Expr* e) {
        if (!e) return;
        if (e->type == NodeType::kFunction) {
            // 系统函数（如 MA/CLOSE 不是函数，但 MA 是）跳过；只收集用户公式名。
            // 注意：kFunction 的 name 是被调公式名；其 object（OUT 选择器）不是公式。
            if (fivts_dsl::Lookup(e->name.c_str()) == nullptr) {
                if (seen.insert(e->name).second) refs.push_back(e->name);
            }
            // 不向下钻 object（它只是 OUT 输出名选择器）
            for (const auto& a : e->args) walk(a.get());
            return;
        }
        if (e->object) walk(e->object.get());
        for (const auto& a : e->args) walk(a.get());
    };
    for (const auto& s : f.stmts) if (s) walk(s->expr.get());
}

void ExtractOutputs(const Formula& f, std::vector<std::string>& outs) {
    for (const auto& s : f.stmts)
        if (s && s->type == NodeType::kOutput) outs.push_back(s->name);
}

}  // namespace dsl
