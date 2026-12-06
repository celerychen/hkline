// ============================================================
// 用户公式解析器（真实实现）
// ------------------------------------------------------------
// 依赖 formula_manager 读取磁盘公式；依赖 dsl 解析 / 绑定 / AST 辅助。
// ============================================================
#include "FormulaDepCache.h"

#include <cctype>

#include "FormulaManager.h"        // formula_manager::FindFormulaDef / FormulaDef
#include "formula/dsl/Parser.h"            // dsl::ParseSource
#include "formula/dsl/Binder.h"            // dsl::Bind

namespace formula_host {

namespace {
std::string ToUpper(std::string s) {
    for (char& ch : s)
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    return s;
}
}  // namespace

void FormulaDepCache::Clear() {
    cache_.clear();
    compiling_.clear();
}

const dsl::CompiledFormula* FormulaDepCache::Resolve(const std::string& name,
                                                    dsl::ResolveStatus* st) {
    const std::string up = ToUpper(name);
    if (st) *st = dsl::ResolveStatus::Ok;

    auto it = cache_.find(up);
    if (it != cache_.end()) return it->second.get();

    // 环检测：若在「当前解析栈」里，说明 A→B→…→A 循环引用。
    if (compiling_.count(up)) {
        if (st) *st = dsl::ResolveStatus::Cycle;
        return nullptr;
    }
    compiling_.insert(up);

    // 从公式库加载源码
    formula_manager::FormulaDef def;
    if (!formula_manager::FindFormulaDef(up, def)) {
        compiling_.erase(up);
        if (st) *st = dsl::ResolveStatus::NotFound;
        return nullptr;
    }

    // 解析 + 绑定
    auto cf = std::make_unique<dsl::CompiledFormula>();
    cf->name = up;
    dsl::ParseError pe;
    if (!dsl::ParseSource(def.source, cf->formula, pe)) {
        compiling_.erase(up);
        if (st) *st = dsl::ResolveStatus::BadSource;
        return nullptr;
    }
    dsl::Bind(cf->formula, cf->binding);

    // 参数默认值：直接取自公式定义表（作者声明的参数，权威）
    for (const auto& p : def.params)
        cf->param_defaults.push_back({ToUpper(p.name), p.def});
    // 输出线名：从 AST 抽取（语句顺序）
    dsl::ExtractOutputs(cf->formula, cf->output_names);

    // 递归解析依赖（子公式的循环 / 缺失会在这里暴露）
    std::vector<std::string> refs;
    dsl::CollectFormulaRefs(cf->formula, refs);
    for (const auto& r : refs) {
        dsl::ResolveStatus ds = dsl::ResolveStatus::Ok;
        const dsl::CompiledFormula* d = Resolve(r, &ds);
        if (!d) {
            compiling_.erase(up);
            if (st) *st = ds;
            return nullptr;
        }
    }

    dsl::CompiledFormula* ptr = cf.get();
    cache_[up] = std::move(cf);
    compiling_.erase(up);
    return ptr;
}

}  // namespace formula_host
