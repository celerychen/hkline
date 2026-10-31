#pragma once
// ============================================================
// 用户公式解析接口（求值器引用其他公式用）
// ------------------------------------------------------------
// 设计：求值器只依赖这个抽象接口，不直接依赖公式管理器 / 文件系统。
// 真实实现（加载磁盘公式、编译、缓存、环检测）放在 formula_host 层。
//
// 引用语义（通达信式）：
//   · USERFORMULA(arg1, ...)           —— 引用该公式的「主输出」
//   · USERFORMULA.OUTNAME(arg1, ...)   —— 引用指定输出线
//   · 实参位置映射到被引用公式的参数 P1/P2/…，可传标量或序列
//   · 被引用公式自身通过 CLOSE 等内建变量取行情，不重放其绘图语句
// ============================================================
#include <string>
#include <vector>
#include "Evaluator.h"   // dsl::EvalResult

namespace dsl {

struct CompiledFormula;   // 前向声明（EvalUserCall 用）

// 解析状态
enum class ResolveStatus { Ok, NotFound, Cycle, BadSource };

// 被引用公式（已编译）的快照。求值器据此独立求值一条子公式，
// 把结果写入 `result`（稳定存储，生命周期由缓存持有）。
struct CompiledFormula {
    std::string name;                                       // 公式名（大写）
    Formula     formula;                                    // 已解析的 AST
    Binding     binding;                                    // 绑定的槽位（Evaluator 构造时会内部重绑，此字段备用）
    std::vector<std::pair<std::string, float>> param_defaults;  // (参数名大写, 默认值)
    std::vector<std::string> output_names;                  // 输出线名（语句顺序）
    EvalResult  result;                                     // 复用的求值缓冲（稳定存储）
};

// 用户公式解析接口：把「公式名」解析成「已编译公式」。
// 求值器只认这个抽象（不认公式管理器 / 磁盘）。
class UserFormulaResolver {
public:
    virtual ~UserFormulaResolver() = default;
    // 按大写名解析；失败时返回 nullptr，*st 指示原因（可传 nullptr）。
    virtual const CompiledFormula* Resolve(const std::string& name,
                                          ResolveStatus* st = nullptr) = 0;
};

// ---- 辅助：从 AST 抽取信息（供解析器 / 校验用）----
// 收集公式里直接引用的「用户公式名」（跳过系统函数；去重）。
void CollectFormulaRefs(const Formula& f, std::vector<std::string>& refs);
// 抽取输出线名（按语句顺序）。
void ExtractOutputs(const Formula& f, std::vector<std::string>& outs);

}  // namespace dsl
