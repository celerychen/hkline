#pragma once
// ============================================================
// 指标目录（对应通达信的"指标树 / 键盘精灵"与参考前端"因子库面板"）
// ------------------------------------------------------------
// 计算内核来自参考 C++ 指标库（src/indicators/fiv_ts/）：
//   Frame（列式行情） -> fivts::Registry::create(code)->compute(frame, Params)
//   -> fivts::Table（float 列 / double 列 / 字符串列）-> 本文件的 Result
//
// 目录组织为三级（对齐参考前端 frontend/main.js:1369 的 FACTOR_CATEGORIES）：
//   分类 Category（4 类）-> 指标组 Group（15 组）-> 指标 Entry（20 个）
//
// 参数模型为类型化（5 种）：
//   Int / Float / Bool / Enum / PeriodList
// 另有"条件显示"（visible_when_*，对齐前端 onMaTypeChange 的联动）。
// ============================================================
#include "platform/Types.h"
#include <string>
#include <vector>

#include "KLineData.h"     // Bar / KLineSeries / Frame

namespace indicator_catalog {

// ── 放置位置 ──
enum class Placement {
    MainOverlay,   // 叠加在主图（价格轴）
    SubPane,       // 独立子图（独立量程）
};

// ── 一条线的画法 ──
enum class LineStyle {
    Line,          // 折线
    BarBySign,     // 柱：按数值正负取色（MACD 柱）
    BarByUpDown,   // 柱：按 K 线涨跌取色（成交量）
};

// ── 配色方案（决定各列的颜色/线型）──
enum class StyleKind {
    Ma, MaSlope, Ema, Single, Boll, Donchian, Macd, Kdj, Vol,
    Atr, MaInverse, Rsrs, Zigzag, Supertrend, Sar,
};

// ── 参数类型 ──
enum class ParamType {
    Int,          // 整数：输入框 + [−][+]（步长 1）
    Float,        // 小数：输入框 + [−][+]
    Bool,         // 开关：复选框，点击切换
    Enum,         // 枚举：点击弹候选列表
    PeriodList,   // 周期列表：每项一行 + [x] + [+ 添加]
};

// 一个逻辑参数的描述（与 fivts::Params 的键一一对应）
struct ParamSpec {
    std::wstring name;                 // 显示名，如 L"周期"
    std::string  key;                  // fivts 键名，如 "periods"
    ParamType    type = ParamType::Int;

    float num_def = 0.f;               // Int / Float 默认值
    float num_min = 0.f;               // Int / Float 取值范围
    float num_max = 0.f;
    float num_step = 1.f;              // [−][+] 单步增量

    bool bool_def = false;             // Bool 默认值

    std::vector<std::wstring> enum_opts;   // Enum 候选（按 C++ 实际支持集过滤）
    std::wstring enum_def;                 // Enum 默认值

    std::vector<int> list_def;         // PeriodList 默认值
    int  list_max = 0;                 // PeriodList 条数上限（0 = 条数固定）

    // 条件显示：依赖另一个参数取特定值时才显示（空 = 恒显示）
    std::string              visible_when_key;
    std::vector<std::wstring> visible_when_values;
};

// 参数工厂（避免聚合初始化的字段顺序陷阱）
ParamSpec MakeInt(std::wstring name, std::string key, float def,
                  float min_val, float max_val, float step = 1.f);
ParamSpec MakeFloat(std::wstring name, std::string key, float def,
                    float min_val, float max_val, float step = 0.01f);
ParamSpec MakeBool(std::wstring name, std::string key, bool def);
ParamSpec MakeEnum(std::wstring name, std::string key,
                   std::vector<std::wstring> options, std::wstring def);
ParamSpec MakePeriodList(std::wstring name, std::string key,
                         std::vector<int> defaults, int max_count);

// 一个逻辑参数的当前值
struct ParamSlot {
    float            num  = 0.f;       // Int / Float
    bool             flag = false;     // Bool
    std::wstring     text;             // Enum
    std::vector<int> list;             // PeriodList
};

struct ParamSet {
    std::vector<ParamSlot> slots;      // 与 schema 一一对应
};

// ── 目录 / 分类 / 组 ──
struct Entry {
    const wchar_t* code;        // 键盘输入名 & fivts 注册名，如 L"MA"
    const wchar_t* name;        // 显示名（取自参考前端原文）
    Placement      placement;
    StyleKind      style;
};

struct Group {
    const wchar_t* id;          // 如 L"avg"
    const wchar_t* title;       // 如 L"均线类因子"
    std::vector<int> entries;   // Entry 索引
};

struct Category {
    const wchar_t* id;          // 如 L"trend"
    const wchar_t* title;       // 如 L"均线与趋势类"
    std::vector<int> groups;    // Group 索引
};

// 副图 Y 轴刻度的数值格式（对齐参考前端 INDICATOR_WINDOWS 的 formatter）
enum class AxisFormat {
    Default,    // 通用数字
    Degree,     // 角度（°）—— 均线斜率
    Percent,    // 百分比（%）—— YZ 波动率
    Volume,     // 成交量（万 / 亿）
};

// ── 计算结果 ──
struct Result {
    std::vector<std::string>          column_names;  // 各列名（与 lines 等长）
    std::vector<std::vector<float>>  lines;      // 供绘制的 float 列
    std::vector<std::vector<double>> vol_lines;  // 原始 double 列（VOL 专属，保留精度）
    std::vector<plat::Color>        colors;     // 与 lines 等长
    std::vector<LineStyle>           styles;     // 与 lines 等长
    std::vector<float>               line_widths; // 与 lines 等长（LINETHICK 等线宽；默认 1）
    std::vector<uint8_t>            draw_flags; // 与 lines 等长：1=画线，0=不画（NODRAW 仅输出数值、不画线）
    std::vector<uint8_t>            legend_flags;// 与 lines 等长：1=显示数值标签，0=不显示（STICKLINE 等绘图语句只画柱、不输出数值）
    std::vector<std::vector<float>>  bar_base_lines; // 与 lines 等长：柱体起点序列（STICKLINE 的 PRICE1，逐根）
    std::vector<uint8_t>            bar_hollow; // 与 lines 等长：1=空心柱（虚框，STICKLINE 的 EMPTY≠0）
    std::vector<float>              bar_ratios; // 与 lines 等长：柱宽比例（STICKLINE 的 WIDTH/10；0=用默认 bar_width）
    std::wstring                    title;      // 头部文字，如 L"MA(5,10,20)"

    bool  fixed_range    = false;  // true → 量程固定（RSI 的 0~100）
    float range_min      = 0.f;
    float range_max      = 100.f;
    bool  from_zero      = false;  // true → 量程下界强制取 0（成交量）
    float baseline       = 0.f;    // 柱状线的基准值
    bool  show_zero_line = false;  // 是否画 0 轴线（MACD）

    std::vector<std::pair<int, float>> zigzag_points;  // ZIGZAG 转折点（画折线用）

    AxisFormat axis_format = AxisFormat::Default;      // 副图 Y 轴刻度格式

    std::vector<int> dir_series;      // 趋势方向（SUPERTREND：1=多头 / -1=空头）
    std::vector<uint8_t> dot_color_index;   // 逐根圆点选色（SAR：1=涨红 / 0=跌绿），供 DrawDotSeries
    StyleKind  style_kind = StyleKind::Ma;   // 配色方案（绘制时特判用）
};

// ── 目录查询 ──
int                Count();
const Entry&       At(int index);
int                FindByCode(const std::wstring& text);      // 精确匹配（忽略大小写）
std::vector<int>   Search(const std::wstring& text);          // code 或中文名模糊匹配
int                CategoryCount();
const Category&    CategoryAt(int index);
int                GroupCount();
const Group&       GroupAt(int index);

// ── 参数 ──
const std::vector<ParamSpec>& ParamSchema(int index);
ParamSet                       DefaultParams(int index);       // 按 schema 建默认参数集
std::wstring                   ParamTitle(int index, const ParamSet& set);
// 条件显示判定：该参数在当前参数组合下是否生效（visible_when_* 不成立即隐藏）
bool                           ParamVisible(int index, const ParamSet& set, size_t param_index);

// 计算上下文：Frame 里没有标的代码，而 HSL 这类指标要去查该标的的逐日流通股本。
// 只有 Build 需要它；调用点唯一（IndicatorManager::RebuildIndicator）。
struct BuildEnv {
    std::string symbol;       // "sh600000"；为空时 HSL 整列为 NaN
    std::string vipdoc_root;  // RPS 用：全市场日线根目录（为空则自动探测）
};

// 计算某个指标；失败返回 false
bool Build(int index, const Frame& frame, const ParamSet& set,
           const BuildEnv& env, Result& out);

// 一致性自检：schema 的默认值是否与参考库适配器一致（阶段 2 验收用）
// 返回空串表示全部通过；否则返回首个不一致项的描述。
std::string SelfCheck();

} // namespace indicator_catalog
