// 公式宿主（FormulaHost）：DSL 求值器 -> 现有指标渲染管线
// 详见 FormulaHost.h 的职责说明（P0 接入 / P1 样式映射）。
#include "formula/host/FormulaHost.h"
#include "platform/fs_util.h"
#include "platform/Types.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include "formula/dsl/Parser.h"
#include "formula/dsl/Binder.h"
#include "formula/dsl/Ast.h"
#include "formula/dsl/UserFormula.h"              // dsl::CollectFormulaRefs / ResolveStatus
#include "FormulaManager.h"               // formula_manager::RegisterFormulaChangedCallback / FindFormulaDef
#include "formula/host/FormulaDepCache.h"  // formula_host::FormulaDepCache（用户公式解析缓存）

namespace formula_host {

using indicator_catalog::LineStyle;

namespace {
// UTF-8 字符串 -> 宽字符（转发平台层编码工具）
static std::wstring Utf8ToWide(const std::string& text) {
    return plat::Utf8ToWide(text);
}

// 用户公式解析缓存（按名编译 + 依赖图 + 环检测），被引用公式时按需查。
// 公式被保存 / 删除后由 FormulaManager 的变更回调清掉，避免引用旧版本。
static FormulaDepCache g_dep_cache;
static void ClearDepCache() { g_dep_cache.Clear(); }
}  // namespace

namespace {

// ---------------- 内建行情 / 扩展数据名（不算可调参数）----------------
const std::set<std::string>& BuiltinNames() {
    static const std::set<std::string> names = {
        // 价格（含单字母快捷键）
        "CLOSE", "OPEN", "HIGH", "LOW", "VOL", "VOLUME", "AMOUNT",
        "C", "O", "H", "L", "V",
        // 扩展数据（宿主注入，非本股行情）
        "INDEXC", "INDEXO", "INDEXH", "INDEXL", "INDEXV",
        "ADVANCE", "DECLINE", "PERIOD",
    };
    return names;
}

// 遍历 AST，收集「可调参数」候选：
//   是 kVariable、名字既非语句定义、也非内建、且不在成员/周期引用子树内。
void WalkVars(const dsl::Expr* e, bool inside_ref, std::set<std::string>& defined,
              std::set<std::string>& params) {
    if (!e) return;

    // 成员访问（KDJ.K）/ 周期后缀（CLOSE#WEEK）：子树里的标识符是复合指标 /
    // 周期引用，不是本公式的可调参数，跳过（但基础表达式仍要递归，仅不收集）。
    if (e->type == dsl::NodeType::kMember || e->type == dsl::NodeType::kPeriod) {
        if (e->object) WalkVars(e->object.get(), true, defined, params);
        return;
    }

    if (e->type == dsl::NodeType::kVariable && !inside_ref) {
        const std::string& name = e->name;
        if (!defined.count(name) && !BuiltinNames().count(name) && !params.count(name))
            params.insert(name);
    }

    if (e->object) WalkVars(e->object.get(), false, defined, params);
    for (const auto& a : e->args) WalkVars(a.get(), false, defined, params);
}

// ---------------- 参数默认值表（通达信常用口径）----------------
const std::map<std::string, float>& ParamDefaults() {
    static const std::map<std::string, float> table = {
        {"N", 20.f}, {"M", 10.f},
        {"M1", 12.f}, {"M2", 26.f}, {"M3", 9.f}, {"M4", 4.f}, {"M5", 4.f}, {"M6", 4.f},
        {"N1", 5.f}, {"N2", 10.f}, {"N3", 20.f},
        {"P1", 5.f}, {"P2", 10.f}, {"P3", 15.f}, {"P4", 20.f}, {"P5", 60.f}, {"P6", 120.f},
        {"LL", 20.f}, {"LH", 20.f},
        {"SHORT", 12.f}, {"LONG", 26.f}, {"MID", 9.f},
    };
    return table;
}

// ---------------- 颜色（TDX 经典调色板）----------------
plat::Color MakeColor(float r, float g, float b) { return plat::Color{r, g, b, 1.f}; }

plat::Color ColorByName(const std::string& name) {
    if (name == "COLORRED")     return MakeColor(1.f, 0.f, 0.f);
    if (name == "COLORGREEN")   return MakeColor(0.f, 1.f, 0.f);
    if (name == "COLORBLUE")    return MakeColor(0.f, 0.f, 1.f);
    if (name == "COLORYELLOW")  return MakeColor(1.f, 1.f, 0.f);
    if (name == "COLORWHITE")   return MakeColor(1.f, 1.f, 1.f);
    if (name == "COLORCYAN")    return MakeColor(0.f, 1.f, 1.f);
    if (name == "COLORMAGENTA") return MakeColor(1.f, 0.f, 1.f);
    if (name == "COLORGRAY")    return MakeColor(0.5f, 0.5f, 0.5f);
    if (name == "COLORBLACK")   return MakeColor(0.f, 0.f, 0.f);
    if (name == "COLORBROWN")   return MakeColor(0.65f, 0.33f, 0.16f);
    // 自定义 6 位 hex：通达信口径为 COLORBBGGRR（小端颜色，BGR 序）
    if (name.size() == 6 + 5 && name.compare(0, 5, "COLOR") == 0 &&
        std::isxdigit((unsigned char)name[5])) {
        const std::string hex = name.substr(5);
        const auto hx = [](char a, char b) -> float {
            auto v = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                return 0;
            };
            return (float)((v(a) << 4) | v(b)) / 255.f;
        };
        const float bgr_b = hx(hex[0], hex[1]);   // 字节0 -> 蓝
        const float bgr_g = hx(hex[2], hex[3]);   // 字节1 -> 绿
        const float bgr_r = hx(hex[4], hex[5]);   // 字节2 -> 红
        return MakeColor(bgr_r, bgr_g, bgr_b);
    }
    return plat::Color{};   // 调用方用默认调色板兜底
}

const plat::Color& PaletteColor(int idx) {
    static const plat::Color palette[] = {
        MakeColor(1.f, 0.45f, 0.45f),   // 红
        MakeColor(0.45f, 1.f, 0.6f),    // 绿
        MakeColor(0.45f, 0.7f, 1.f),    // 蓝
        MakeColor(1.f, 0.85f, 0.35f),   // 黄
        MakeColor(1.f, 1.f, 1.f),       // 白
        MakeColor(0.5f, 0.9f, 0.9f),    // 青
    };
    constexpr int n = (int)(sizeof(palette) / sizeof(palette[0]));
    return palette[((idx % n) + n) % n];
}

struct StyleInfo {
    plat::Color          color  = {1.f, 1.f, 1.f, 1.f};
    float                 stroke = 1.f;
    LineStyle             style  = LineStyle::Line;
    bool                  draw   = true;
    bool                  dashed = false;
};

// P1：把一条输出线的绘图属性翻译成绘制样式
StyleInfo MapAttrs(const std::vector<dsl::DrawAttr>& attrs, int color_idx) {
    StyleInfo si;
    si.color = PaletteColor(color_idx);   // 默认：调色板轮转
    bool has_color = false;

    for (const dsl::DrawAttr& a : attrs) {
        const std::string& name = a.name;
        if (name == "NODRAW") { si.draw = false; continue; }

        // 柱状类：必须在 COLOR 前缀检查之前——COLORSTICK 以 "COLOR" 开头，
        // 否则会被下面的颜色名分支误吞（ColorByName 查不到 -> 全零 -> continue 跳过）
        if (name == "VOLSTICK" || name == "STICK" || name == "LINESTICK" ||
            name == "COLORSTICK") {
            si.style = LineStyle::BarBySign;
            continue;
        }
        if (name.compare(0, 5, "COLOR") == 0) {
            const plat::Color c = ColorByName(name);
            // ColorByName 命中返回非全零（红至少 r=1）；未命中返回全零 -> 用默认
            if (!(c.r == 0.f && c.g == 0.f && c.b == 0.f)) { si.color = c; has_color = true; }
            continue;
        }
        if (name.compare(0, 9, "LINETHICK") == 0) {
            const std::string digits = name.substr(9);
            if (!digits.empty() && std::isdigit((unsigned char)digits[0])) {
                const int t = std::atoi(digits.c_str());
                si.stroke = (t <= 0) ? 1.f : (float)t;
            } else {
                si.stroke = 1.f;
            }
            continue;
        }
        if (name == "DOTLINE")   { si.dashed = true; si.stroke = 1.f; continue; }
        if (name == "POINTDOT" || name == "CIRCLEDOT") { si.stroke = 1.f; continue; }
    }
    (void)has_color;
    return si;
}

// 把求值结果映射成绘制层 Result（P0 数据产出 + P1 样式落定）
void BuildResult(FormulaState& state, const dsl::EvalResult& out) {
    indicator_catalog::Result& res = state.result;
    res = indicator_catalog::Result{};

    const std::vector<size_t> outs = out.output_slots();
    bool any_bar = false;
    int color_idx = 0;

    for (size_t k = 0; k < outs.size(); ++k) {
        const dsl::EvalSlot& slot = out.slots[outs[k]];
        // 绘图语句（STICKLINE/DRAWTEXT/DRAWICON 等）：是绘图指令，要画到界面，
        // 但不属于"数值输出线"——不进图例/数值标签（legend_flags=0）。
        // STICKLINE 额外按柱状画（自带 COLORxxx，走单色兜底），与通达信一致。
        const bool is_draw_func = (slot.name == "STICKLINE" || slot.name == "DRAWICON");
        StyleInfo si = MapAttrs(slot.attrs, color_idx);
        if (is_draw_func) { si.draw = true; si.style = LineStyle::BarBySign; }
        // NODRAW 的输出线仍是数值输出线（进图例显示数值），只是不画线。

        const float* data = out.data(outs[k]);
        const size_t n = out.length(outs[k]);
        if (data == nullptr || n == 0) continue;

        res.lines.emplace_back(data, data + n);
        res.column_names.push_back(slot.name);
        res.colors.push_back(si.color);
        res.styles.push_back(si.style);
        res.line_widths.push_back(si.stroke);
        res.draw_flags.push_back(si.draw ? 1 : 0);            // NODRAW -> 0（不画线，数值仍显示）
        res.legend_flags.push_back(slot.is_draw_stmt ? 0 : 1); // 绘图语句 -> 0（只画，不输出数值）
        // 柱体起点序列：STICKLINE 的 PRICE1（逐根），空则用统一 baseline
        res.bar_base_lines.push_back(slot.bar_base_series);
        // 空心（虚框）：STICKLINE 的 EMPTY≠0
        res.bar_hollow.push_back(slot.hollow ? 1 : 0);
        // 柱宽比例：STICKLINE 的 WIDTH/10
        res.bar_ratios.push_back(slot.has_bar_ratio ? slot.bar_ratio : 0.f);

        // 柱状线逐根取色掩码：正→1，负→0（配合 up/down 双色，红涨绿跌）。
        // STICKLINE 例外：它自带 COLORRED/COLORGREEN，不留掩码 -> 走单色兜底。
        if (si.style == LineStyle::BarBySign && !is_draw_func) {
            std::vector<uint8_t> masks(n);
            for (size_t i = 0; i < n; ++i) masks[i] = (data[i] >= 0.f) ? 1 : 0;
            state.bar_colors.push_back(std::move(masks));
        } else {
            state.bar_colors.push_back(std::vector<uint8_t>{});   // 空 -> 走单色兜底
        }

        if (si.style != LineStyle::Line) any_bar = true;
        ++color_idx;
    }

    // 副图标题显示公式名（而非硬编码"公式"）；名为空时回退到默认标签。
    res.title          = state.def_name.empty() ? std::wstring(L"公式")
                                                : Utf8ToWide(state.def_name);
    res.show_zero_line = any_bar;     // MACD 这类有柱子 -> 画 0 轴线
    res.baseline       = 0.f;
    res.axis_format    = indicator_catalog::AxisFormat::Default;
}

}  // namespace

float DefaultParam(const std::string& name) {
    const auto& table = ParamDefaults();
    auto it = table.find(name);
    return (it != table.end()) ? it->second : 20.f;
}

bool ParseFormula(FormulaState& state, const std::string& src) {
    dsl::ParseError err;
    if (!dsl::ParseSource(src, state.formula, err)) {
        state.parsed_ok = false;
        state.parse_error = err.message;
        return false;
    }
    dsl::Bind(state.formula, state.binding);   // 绑定一次，供参数扫描 + 后续求值复用

    // 扫描可调参数：语句定义的名字集合
    std::set<std::string> defined;
    for (const auto& stmt : state.formula.stmts)
        if (stmt) defined.insert(stmt->name);

    std::set<std::string> params;
    for (const auto& stmt : state.formula.stmts)
        if (stmt) WalkVars(stmt->expr.get(), false, defined, params);

    state.param_names.assign(params.begin(), params.end());
    state.source    = src;

    // 引用校验：确保所有被引用的用户公式存在、且无循环引用 / 自身错误。
    // 同时注册「公式变更」回调，使缓存能在保存 / 删除后失效。
    {
        static bool hook_registered = false;
        if (!hook_registered) {
            hook_registered = true;
            formula_manager::RegisterFormulaChangedCallback(&ClearDepCache);
        }
        std::vector<std::string> refs;
        dsl::CollectFormulaRefs(state.formula, refs);
        for (const auto& r : refs) {
            dsl::ResolveStatus st = dsl::ResolveStatus::Ok;
            g_dep_cache.Resolve(r, &st);
            if (st == dsl::ResolveStatus::NotFound) {
                state.parsed_ok = false;
                state.parse_error = "引用的公式不存在：" + r;
                return false;
            }
            if (st == dsl::ResolveStatus::Cycle) {
                state.parsed_ok = false;
                state.parse_error = "公式循环引用：" + r;
                return false;
            }
            if (st == dsl::ResolveStatus::BadSource) {
                state.parsed_ok = false;
                state.parse_error = "被引用公式 " + r + " 存在错误，无法引用";
                return false;
            }
        }
    }

    state.parsed_ok = true;
    state.parse_error.clear();
    return true;
}

dsl::UserFormulaResolver* GetDepResolver() { return &g_dep_cache; }

bool RebuildFormula(FormulaState& state, const Frame& frame,
                    const std::string& symbol, const std::string& name) {
    if (frame.close.empty()) {
        state.result = indicator_catalog::Result{};
        return false;
    }
    // 参数名大小写对齐（关键）：
    //   param_names 来自解析器标识符，已归一化为大写（如 "P1"）；
    //   而 user_params 的 key 是用户在编辑器里输入的原样（如 "p1"）。
    //   直接 find 会 miss，从而静默回落到 ParamDefaults（P1 默认 5 -> 画成 5 日线）。
    std::map<std::string, float> uparams;
    for (const auto& kv : state.user_params) {
        std::string key = kv.first;
        for (char& ch : key) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        uparams[key] = kv.second;
    }

    dsl::Evaluator evaluator(frame, state.formula);
    evaluator.SetResolver(&g_dep_cache);   // 引用其他公式时按需查编译缓存
    evaluator.SetSymbol(symbol, name);     // CODELIKE/NAMELIKE 的匹配对象
    for (const std::string& name : state.param_names) {
        std::string key = name;
        for (char& ch : key) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        auto it = uparams.find(key);
        const float v = (it != uparams.end()) ? it->second : DefaultParam(key);
        evaluator.SetParam(name, v);
    }

    dsl::EvalResult& out = state.eval_cache;
    if (!evaluator.Run(out)) {
        state.result = indicator_catalog::Result{};
        return false;
    }
    BuildResult(state, out);
    return true;
}

}  // namespace formula_host
