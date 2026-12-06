#pragma once
// ============================================================
// 用户公式解析器（真实实现）
// ------------------------------------------------------------
// 实现 dsl::UserFormulaResolver：按名从公式库（磁盘）加载公式、
// 解析 + 绑定、缓存编译结果，并做依赖图与循环引用检测。
//
// 与 dsl 解耦：只暴露抽象接口给求值器，自身依赖 formula_manager 取源码。
// ============================================================
#include <map>
#include <memory>
#include <set>
#include <string>

#include "formula/dsl/UserFormula.h"   // dsl::UserFormulaResolver / CompiledFormula / ResolveStatus

namespace formula_host {

class FormulaDepCache : public dsl::UserFormulaResolver {
public:
    FormulaDepCache() = default;

    // 按大写名解析；失败时返回 nullptr，*st 指示原因。
    const dsl::CompiledFormula* Resolve(const std::string& name,
                                        dsl::ResolveStatus* st = nullptr) override;

    // 清空全部缓存（公式被保存 / 删除后调用，避免引用到旧版本）。
    void Clear();

private:
    std::map<std::string, std::unique_ptr<dsl::CompiledFormula>> cache_;
    std::set<std::string>                                        compiling_;   // 当前解析栈（环检测）
};

}  // namespace formula_host
