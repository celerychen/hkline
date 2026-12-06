#pragma once
// ============================================================
// 公式管理器 / 编辑器（通达信式）
// ------------------------------------------------------------
// 职责：
//   · 公式库：把用户公式以文本文件存到 <exe>/formulas/ 目录
//     （技术指标 tech_*.txt / 条件选股 sel_*.txt），可存很多。
//   · 公式管理器对话框：按「技术指标公式 / 条件选股公式」两类切换，
//     列出该类已存公式，支持 新建 / 修改 / 删除 / 应用。
//   · 公式编辑对话框：按通达信「指标公式编辑器」布局（简化版），
//     让用户填 名称 / 类型 / 画线方法 / 参数表 / 描述 / 源码，
//     并提供「测试公式」做编译+求值校验。
//
// 接入约定：
//   · 技术指标公式「应用」= 写入 AppState::formula（单活动槽），
//     复用现有 RebuildFormula -> 副图渲染管线。
//   · 条件选股公式「测试公式」= 对当前已加载个股跑一遍求值，
//     报告满足条件的 K 线数（全市场扫描留作后续）。
// ============================================================
#include <string>
#include <vector>

#include "AppState.h"   // AppState（formula / LockMarketData）

namespace formula_manager {

// 公式类型：技术指标 / 条件选股
enum class FormulaType { Tech, Select };

// 单个可调参数（通达信口径：参数名 / 最小 / 最大 / 缺省）
struct FormulaParam {
    std::string name;
    float       min = 0.f;
    float       max = 100.f;
    float       def = 20.f;
};

// 一条完整公式定义
struct FormulaDef {
    FormulaType           type = FormulaType::Tech;
    std::string           name;
    bool                  main = false;          // 画线方法：主图(true) / 副图(false)
    std::string           desc;
    std::vector<FormulaParam> params;             // 最多 16（4 页 x4），对话框展示 4 行
    std::string           source;                // DSL 源码
};

// ---- 公式库文件读写 ----
std::string          FormulasDir();                       // <exe>/formulas（不存在则创建）
bool                 SaveFormula(const FormulaDef& def);  // 落盘（按 type+name 命名）
bool                 LoadFormula(const std::string& path, FormulaDef& out);
bool                 DeleteFormula(FormulaType type, const std::string& name);
std::vector<FormulaDef> ListFormulas(FormulaType type);    // 扫描目录、按类型过滤

// 编辑器：def 预填；返回 true 表示用户保存（def 已更新且已落盘）
bool RunFormulaEditor(plat::WindowHandle owner, AppState* state, FormulaDef& def, bool is_new);

// 管理器：进入模态，内部处理 新建/修改/删除/应用；关闭后若应用过会触发重绘
void RunFormulaManager(plat::WindowHandle owner, AppState* state);

// 按名字在公式库里查找定义（大小写无关；先技术指标后条件选股）。
// 右键「修改参数」需要它把当前图上挂的公式回读成可编辑的 FormulaDef。
bool FindFormulaDef(const std::string& name, FormulaDef& out);

// 应用一条公式到图表（写入 AppState::formula 单活动槽，复用现有渲染管线）。
// 既被编辑器「确定」/ 管理器「应用」/ 键盘精灵调用，也被 main 的 headless
// --formula <name> 开关调用（自动化回归验证用户公式引用）。
void ApplyFormula(AppState* state, const FormulaDef& def);

// 编辑（修改参数）：按 def_name 找到定义并打开编辑器，改完即保存 + 应用。
// 找不到（例如公式已被删除）则退回打开公式管理器。
void EditCurrentFormula(plat::WindowHandle owner, AppState* state);

// 从图上移除当前公式（公式文件保留，可在管理器里重新应用）
void RemoveCurrentFormula(AppState* state);

// ---- 公式变更回调（供公式宿主清引用缓存用）----
// 公式被保存 / 删除后，引用它的其他公式必须重编译，否则会引用到旧版本。
void RegisterFormulaChangedCallback(void (*cb)());   // 由宿主注册清缓存函数
void NotifyFormulaChanged();                          // 保存/删除成功后由本模块调用

// ---- 键盘精灵接入：用户公式缓存与查询（供键盘精灵按名字调出用户写的指标）----
void          RefreshUserFormulas();          // 重新扫描 formulas 目录（保存/删除后调用）
int           FormulaCount();                 // 用户公式数量（缓存）
std::wstring  FormulaDisplayName(int index);  // 显示名（UTF-16）
bool          FormulaIsMain(int index);       // 是否主图叠加
std::vector<int> SearchFormulas(const std::wstring& text);  // 模糊匹配（大小写无关）
int           FindFormulaByName(const std::wstring& text);  // 精确匹配（大小写无关）
void          ApplyUserFormulaByIndex(AppState* state, int index);  // 应用到图表并重绘

}  // namespace formula_manager
