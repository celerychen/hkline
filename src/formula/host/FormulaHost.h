#pragma once
// ============================================================
// 公式宿主（FormulaHost）：把 DSL 求值器接入主程序渲染路径
// ------------------------------------------------------------
// 职责（对应待办 P0 / P1）：
//   P0：解析 + 绑定 + 求值，产出可被现有指标渲染管线消费的
//       `indicator_catalog::Result`（lines / colors / styles / names）。
//   P1：把输出线的绘图属性 `EvalSlot::attrs`（COLORRED / LINETHICK2 /
//       NODRAW / DOTLINE / COLORSTICK …）翻译成 DrawCommand 样式。
//
// 设计：解析一次（AST + 绑定 + 参数扫描），求值多次（换股 / 缩放时重建），
// `EvalResult` 缓冲跨次复用（稳态零分配，照搬 Evaluator 的复用约定）。
// ============================================================
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "formula/dsl/Evaluator.h"      // dsl::Formula / dsl::Binding / dsl::EvalResult / dsl::DrawAttr
#include "IndicatorCatalog.h"   // indicator_catalog::Result

namespace formula_host {

// 公式宿主状态：解析一次，求值多次（随行情 / 换股 / 缩放重建）
struct FormulaState {
    FormulaState() = default;
    FormulaState(FormulaState&&) noexcept = default;
    FormulaState& operator=(FormulaState&&) noexcept = default;
    FormulaState(const FormulaState&) = delete;
    FormulaState& operator=(const FormulaState&) = delete;

    bool   enabled        = false;   // 是否绘制（键盘精灵 MYF 开关）
    bool   placement_main = false;   // false=子图（默认，MACD 友好），true=主图叠加
    bool   parsed_ok      = false;
    std::string parse_error;          // 解析失败原因
    std::string source;               // 公式文本
    std::string def_name;             // 来源公式名（公式库里的名字；右键「修改参数」时据此回读定义）

    // 公式用到的可调参数（非内建、非语句定义）；默认值在 Rebuild 时注入
    std::vector<std::string> param_names;
    // 用户公式编辑器里填的参数默认值（name -> value）；Rebuild 优先用这里，
    // 否则回退 DefaultParam 的硬编码表。
    std::map<std::string, float> user_params;

    dsl::Formula  formula;            // 解析后的 AST（绑定时原地填 slot）
    dsl::Binding  binding;            // 绑定的槽位
    dsl::EvalResult eval_cache;       // 求值结果缓存（多次 Run 复用，稳态零分配）
    indicator_catalog::Result result; // 映射成绘制层 Result（P1 样式在此落定）
    // 柱状线的逐根取色掩码（与 result.lines 等长；仅 BarBySign 行有内容，
    // 正→1，负→0，配合 DrawCommand 的 up/down 双色渲染成红涨绿跌柱）。
    std::vector<std::vector<uint8_t>> bar_colors;
};

// 从文本解析（词法 + 语法 + 绑定），并扫描可调参数。
// 成功返回 true，错误写入 state.parse_error。
bool ParseFormula(FormulaState& state, const std::string& src);

// 取用户公式引用解析器（供「旁路求值」路径使用，如编辑器「测试公式」）。
// ★ 任何自行构造 dsl::Evaluator 的路径都必须挂上它，否则公式里引用其他用户公式
//   （如 `MADEG(P1)`）会在求值阶段报「未知的函数」——引用功能形同失效。
dsl::UserFormulaResolver* GetDepResolver();

// 用当前行情 frame 重新求值，并把输出线映射成绘制层 Result（含 attrs -> 样式）。
// 失败（求值错 / 未定义变量）返回 false，result 清空。
// symbol/name：当前标的代码与名称，供 CODELIKE/NAMELIKE 使用（可为空）。
bool RebuildFormula(FormulaState& state, const Frame& frame,
                    const std::string& symbol = std::string(),
                    const std::string& name = std::string());

// 取参数的默认值（N/M/M1.. 等通达信通用默认值；未知参数回退 20）
float DefaultParam(const std::string& name);

}  // namespace formula_host
