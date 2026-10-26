#pragma once
// 指标目录（对应通达信的"指标树 / 键盘精灵"）
// ------------------------------------------------------------
// 每个条目声明三件事：
//   1) code       键盘输入的名字（KDJ / MACD / MA ...）
//   2) placement  放哪里：叠在主图（均线/布林等价格类）还是占一个子图
//   3) builder    怎么算：调用 formula 库（P1/P2）得到多条线
//
// 通达信的行为约定（这里照做）：
//   * 均线、布林这类"价格同量纲"的指标 → 默认叠加到 K 线主图
//   * MACD / KDJ / RSI 这类"独立量纲"的指标 → 默认占一个子图
#include <windows.h>
#include <d2d1.h>
#include <string>
#include <vector>
#include "formula/Formula.h"

namespace indicator_catalog {

enum class Placement {
    MainOverlay,   // 叠加在主图（价格轴）
    SubPane,       // 独立子图（独立量程）
};

// 一条线的画法
enum class LineStyle {
    Line,          // 折线
    BarBySign,     // 柱：按数值正负取色（MACD 柱）
    BarByUpDown,   // 柱：按 K 线涨跌取色（成交量）
};

// STICKLINE 绘制描述：让指标可以把一段数据用 STICKLINE 画到子图
// （对齐通达信：STICKLINE(COND, PRICE1, PRICE2, WIDTH, EMPTY) 由绘图引擎负责画柱，
//   TCalc64 只把 5 段参数打包输出，真正的矩形在 TDXCtrlMore100 的 CChartBarSerie 里画）
struct StickLineSpec {
    bool            used = false;
    formula::Series cond;       // 条件：非 0 才画该根
    formula::Series price1;     // 柱起点（通常为 0）
    formula::Series price2;     // 柱终点（数值）
    float           width = 6.f;                       // 0~10（10 ≈ 满宽）
    bool            empty = false;                     // 空心
    D2D1_COLOR_F    color  { 1.f, 1.f, 1.f, 1.f };     // 主色（正 / up）
    D2D1_COLOR_F    color2 { 1.f, 1.f, 1.f, 1.f };     // 次色（负 / down）
    bool            by_sign = false;                   // 按 price2 正负取色（对应 COLORSTICK）
};

// 计算结果
struct Result {
    std::vector<std::vector<float>> lines;      // 每条线的数值序列
    std::vector<D2D1_COLOR_F>       colors;     // 与 lines 等长
    std::vector<LineStyle>          styles;     // 与 lines 等长
    std::wstring                    title;      // 子图/叠加头部文字，如 L"KDJ(9,3,3)"

    bool  fixed_range   = false;                // true → 量程固定（RSI/WR 的 0~100）
    float range_min     = 0.f;
    float range_max     = 100.f;
    bool  from_zero     = false;                // true → 量程下界强制取 0（成交量）
    float baseline      = 0.f;                  // 柱状线的基准值
    bool  show_zero_line = false;               // 是否画 0 轴线（MACD）

    StickLineSpec stick;                        // used=true → 该段数据用 STICKLINE 绘制
};

struct Entry {
    const wchar_t* code;         // 键盘输入的名字
    const wchar_t* name;         // 显示名（中文）
    Placement      placement;
};

// 单个可调参数（如 MA 的 M1/M2/M3、BOLL 的 N/P）
struct ParamSpec {
    const wchar_t* name;         // 参数名（显示用）
    float          min;          // 最小值
    float          max;          // 最大值
    float          step;         // 单步增量（点击 +/- 一次的变化量）
    float          def;          // 默认值
};

int               Count();
const Entry&      At(int index);
int               FindByCode(const std::wstring& text);   // 精确匹配（忽略大小写）
// 模糊匹配：code 包含 text（忽略大小写），返回匹配到的目录索引
std::vector<int>  Search(const std::wstring& text);

// 指标的参数表（无参数返回空 vector，如 OBV）
std::vector<ParamSpec> ParamSchema(int index);
// 参数个数是否可由用户增删（MA / EMA / VOL 这类"N 条均线"指标为 true）
bool                   ParamCountEditable(int index);
// 参数个数上限（可变长指标为 6；其余等于 schema 条数）
int                    ParamMaxCount(int index);
// 取第 i 个参数的 spec；可变长指标超出静态定义时按模板生成（M4/M5/M6）
ParamSpec              ParamSpecAt(int index, int i);
// 把当前参数值拼成标题，如 L"MA(5,10,20)"；无参数则返回 code
std::wstring           ParamTitle(int index, const std::vector<float>& params);

// 计算某个指标（失败返回 false）；params 长度需与 ParamSchema 一致
bool Build(int index, const formula::FnCtx& ctx, const std::vector<float>& params,
          Result& out);

} // namespace indicator_catalog
