// ============================================================
// 指标目录实现
//   * 20 个指标（来自参考 C++ 指标库，src/indicators/fiv_ts/）
//   * 三级组织：4 分类 -> 15 组 -> 20 指标（对齐参考前端 FACTOR_CATEGORIES）
//   * 类型化参数 schema（Int / Float / Bool / Enum / PeriodList）
//   * Build 走 fivts::Registry，Table -> Result
// ============================================================
#include "IndicatorCatalog.h"
#include "RpsEngine.h"
#include "platform/fs_util.h"
#include "platform/Types.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "AppState.h"
#include "CapitalStore.h"
#include "indicators/fiv_ts/fiv_ts_indicator.h"
#include "indicators/fiv_ts/fiv_ts_zigzag.h"

namespace indicator_catalog {

namespace {

plat::Color Col(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    return plat::Color{ r / 255.f, g / 255.f, b / 255.f, a };
}

const plat::Color kYellow = Col(255, 220, 120);
const plat::Color kCyan   = Col(120, 200, 255);
const plat::Color kPurple = Col(220, 130, 255);
const plat::Color kWhite  = Col(225, 230, 240);
const plat::Color kBlue   = Col( 60, 110, 230);
const plat::Color kSky    = Col( 90, 170, 255);
const plat::Color kOrange = Col(255, 160, 60);
const plat::Color kRed    = Col(230, 60, 60);
const plat::Color kGreen  = Col(  0, 180, 120);

const plat::Color kMaPalette[] = {
    Col(120, 200, 255), Col(255, 200,  60), Col(220, 130, 255), Col( 90, 230, 160),
    Col(255, 140, 100), Col(160, 160, 255), Col(240, 220, 120), Col(120, 230, 230),
    Col(230, 160, 200), Col(180, 200, 140),
};
const plat::Color kEmaPalette[] = {
    Col(255, 160,  60), Col(255, 120, 200), Col(120, 230, 180), Col(200, 160, 255),
    Col(255, 220, 120), Col(140, 200, 255), Col(230, 130, 130), Col(170, 230, 160),
    Col(220, 200, 140), Col(150, 180, 240),
};
const plat::Color kVolPalette[] = {
    Col(255, 200,  80), Col(120, 200, 255), Col(220, 130, 255), Col(160, 230, 160),
    Col(255, 150, 120), Col(170, 170, 255), Col(230, 210, 130), Col(130, 220, 220),
    Col(230, 160, 200), Col(190, 210, 150),
};

template <size_t N>
plat::Color PaletteAt(const plat::Color (&pal)[N], size_t idx) {
    return pal[idx % N];
}

// ── 目录表：20 个指标 ──
const Entry kEntries[] = {
    // code          name                    placement           style
    { L"MA",         L"普通MA均线",          Placement::MainOverlay, StyleKind::Ma },
    { L"EMA",        L"指数EMA均线",         Placement::MainOverlay, StyleKind::Ema },
    { L"IIR",        L"低通IIR滤波",         Placement::MainOverlay, StyleKind::Ema },
    { L"ONE_EURO",   L"OneEuro自适应",       Placement::MainOverlay, StyleKind::Ema },
    { L"JMA",        L"JMA 自适应均线",      Placement::MainOverlay, StyleKind::Ema },
    { L"MA_SLOPE",   L"均线斜率",            Placement::SubPane,     StyleKind::MaSlope },
    { L"SUPERTREND", L"超级趋势",            Placement::MainOverlay, StyleKind::Supertrend },

    { L"MACD",       L"MACD 因子",           Placement::SubPane, StyleKind::Macd },
    { L"RSI",        L"RSI动量",             Placement::SubPane, StyleKind::Ma },
    { L"KDJ",        L"KDJ因子",             Placement::SubPane, StyleKind::Kdj },
    { L"DMX",        L"DMX 双极性方向指标",  Placement::SubPane, StyleKind::Single },

    { L"BOLL",       L"BOLL带",              Placement::MainOverlay, StyleKind::Boll },
    { L"DONCHIAN",   L"唐奇安通道",          Placement::MainOverlay, StyleKind::Donchian },
    { L"VOL",        L"成交量VOL",           Placement::SubPane, StyleKind::Vol },
    { L"YZ_VOLATILITY", L"YZ波动率",          Placement::SubPane, StyleKind::Single },
    { L"CHOP",       L"CHOP 震荡指标",       Placement::SubPane, StyleKind::Single },

    { L"MA_INVERSE", L"均值回归",            Placement::SubPane,     StyleKind::MaInverse },
    { L"RSRS",       L"RSRS因子",            Placement::SubPane, StyleKind::Rsrs },
    { L"ZIGZAG",     L"ZigZag 之字转向",     Placement::MainOverlay, StyleKind::Zigzag },

    { L"ATR",        L"ATR 波动率",          Placement::SubPane, StyleKind::Atr },

    // 换手率：不走 fivts::Registry（那里只吃 OHLCV，不含股本），
    // 由 Build() 里特判调 capital_store 查逐日流通股本后自己算。设计见文档 19_。
    { L"HSL",        L"换手率HSL",            Placement::SubPane, StyleKind::Vol },

    // SAR 抛物转向：反汇编还原（文档 24_）。不走 fivts::Registry，由 BuildSar 直接吃
    // frame 的 HIGH/LOW 实现 float 精度 + 容差反转，主图叠加红/绿小圆圈。
    { L"SAR",        L"SAR抛物转向",           Placement::MainOverlay, StyleKind::Sar },

    // 成交额 AMO：与 VOL 同构（StyleKind::Vol），首列涨红跌绿柱 + 涨柱空心，
    // 仅数据源从成交量(volume)换成成交额(amount)。键盘精灵敲 "AMO" 即可加载（与通达信一致）。
    { L"AMO",        L"成交额AMO",             Placement::SubPane, StyleKind::Vol },

    // DMI 动向指标：+DI / -DI / ADX / ADXR 四条线，固定 0~100 量程（追加，不重排已有索引）
    { L"DMI",        L"DMI动向指标",           Placement::SubPane, StyleKind::Ma },

    // RPS 相对强弱：横截面百分位排名（0~100），默认 3 条线（20/60/120）。
    // 不走 fivts::Registry（需全市场数据），由 Build() 特判从 RpsEngine 取值。
    { L"RPS",        L"RPS相对强弱",           Placement::SubPane, StyleKind::Ma },
};
const int kEntryCount = (int)(sizeof(kEntries) / sizeof(kEntries[0]));

// ── 指标组表（内含 Entry 索引）──
const Group kGroups[] = {
    { L"avg",           L"均线类因子",         { 0, 1, 2, 3, 4 } },  // MA EMA IIR ONE_EURO JMA
    { L"MA_SLOPE",      L"均线斜率",           { 5 } },
    { L"SUPERTREND",    L"超级趋势",           { 6 } },
    { L"macd",          L"MACD 因子",          { 7 } },
    { L"RSI",           L"RSI动量",            { 8 } },
    { L"KDJ",           L"KDJ因子",            { 9 } },
    { L"DMX",           L"DMX 双极性方向指标", { 10 } },
    { L"BOLL",          L"BOLL带",             { 11 } },
    { L"DONCHIAN",      L"唐奇安通道",         { 12 } },
    { L"VOL",           L"成交量VOL",          { 13 } },
    { L"YZ_VOLATILITY", L"YZ波动率",           { 14 } },
    { L"CHOP",          L"CHOP 震荡指标",      { 15 } },
    { L"MA_INVERSE",    L"均值回归",           { 16 } },
    { L"RSRS",          L"RSRS因子",           { 17 } },
    { L"ZIGZAG",        L"ZigZag 之字转向",    { 18 } },
    { L"HSL",           L"换手率HSL",          { 20 } },
    { L"SAR",           L"SAR抛物转向",        { 21 } },
    { L"AMO",           L"成交额AMO",          { 22 } },
    { L"DMI",           L"DMI动向指标",        { 23 } },
    { L"RPS",           L"RPS相对强弱",        { 24 } },
};
const int kGroupCount = (int)(sizeof(kGroups) / sizeof(kGroups[0]));

// ── 分类表（4 类，对齐 frontend/main.js:1369）──
const Category kCategories[] = {
    { L"trend",    L"均线与趋势类", { 0, 1, 2, 16 } },
    { L"momentum", L"动量与摆动类", { 3, 4, 5, 6, 18 } },
    { L"channel",  L"通道与波动类", { 7, 8, 9, 15, 10, 11 } },   // 15=HSL 紧跟 VOL
    // 注意：这里原来写的是 { 12, 13, 14, 22 }，而 Group 只有 0..18 ——
    // 22 越界后被 GroupAt() 静默夹到最后一个组，导致最后追加的那个指标在菜单里出现两次
    // （DMI 就是被这样重复挂到"形态与统计类"下的）。越界索引不许再出现。
    { L"pattern",  L"形态与统计类", { 12, 13, 14, 19 } },   // 19=RPS 相对强弱
};
const int kCategoryCount = (int)(sizeof(kCategories) / sizeof(kCategories[0]));

// ── 参数 schema ──
// 默认值来源：src/indicators/fiv_ts/fiv_ts_adapters.cpp 的 p.get_xxx(key, def)
// 枚举候选只列 C++ 实际支持的取值（缺失分支见文档 13_ §1.4 / 14_ §4）。
std::vector<ParamSpec> MakeSchema(int index) {
    const std::wstring code = kEntries[index].code;
    std::vector<ParamSpec> schema;

    if (code == L"RPS") {
        // RPS 的周期 = 横截面排名的回看交易日数（20/60/120），默认 3 条线。
        // 与 VOL 的均线参数同款交互：参数面板可增删，键盘精灵敲 RPS 直接激活。
        schema.push_back(MakePeriodList(L"周期", "periods", {20, 60, 120}, 10));
        // 排名范围：个股=全市场；行业=仅在所属行业内比；概念=仅在所属概念内比。
        schema.push_back(MakeEnum(L"范围", "universe",
                                  {L"个股", L"行业", L"概念"}, L"个股"));
    } else if (code == L"VOL" || code == L"HSL" || code == L"AMO") {
        // VOL / HSL / AMO 都是「柱状副图 + 均线」的同构指标，默认只要 3 根（5 / 60 / 120）：
        // 原来 5 根会把副图挤满，且 10/20/30 与 5/60 的区间高度重叠，信息冗余。
        schema.push_back(MakePeriodList(L"周期", "periods", {5, 60, 120}, 10));
    } else if (code == L"MA" || code == L"EMA" || code == L"RSI") {
        schema.push_back(MakePeriodList(L"周期", "periods", {5, 10, 20, 30, 60}, 10));
    } else if (code == L"IIR") {
        schema.push_back(MakePeriodList(L"周期", "periods", {5, 10, 20, 30, 60}, 10));
        schema.push_back(MakeFloat(L"beta", "beta", 0.25f, 0.f, 0.99f, 0.05f));
    } else if (code == L"ONE_EURO") {
        schema.push_back(MakePeriodList(L"周期", "periods", {5, 10, 20, 30, 60}, 10));
        schema.push_back(MakeFloat(L"beta", "beta", 0.05f, 0.f, 0.99f, 0.01f));
    } else if (code == L"JMA") {
        schema.push_back(MakePeriodList(L"周期", "periods", {7, 14, 28}, 10));
        schema.push_back(MakeFloat(L"phase", "phase", 0.f, -100.f, 100.f, 1.f));
    } else if (code == L"BOLL") {
        schema.push_back(MakeInt(L"周期", "period", 20.f, 2.f, 500.f));
        schema.push_back(MakeFloat(L"标准差倍数", "std_dev", 2.f, 0.1f, 5.f, 0.1f));
    } else if (code == L"DONCHIAN") {
        schema.push_back(MakeInt(L"周期", "window", 20.f, 2.f, 500.f));
    } else if (code == L"DMI") {
        schema.push_back(MakeInt(L"方向周期", "n", 14.f, 2.f, 500.f));
        schema.push_back(MakeInt(L"平滑周期", "m", 6.f, 2.f, 500.f));
        // 平滑类型：只作用于「DX → ADX」这一步，候选与指标库的均线因子一致
        // （默认 MA = m 根等权均值，与旧行为完全一致；EMA 起算点更早，ADX 会更早出现）
        schema.push_back(MakeEnum(L"平滑类型", "smooth_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}, L"MA"));
        // beta 只在 IIR / ONE_EURO 下生效，phase 只在 JMA 下生效（与 MACD 同一套条件显示）
        schema.push_back(MakeFloat(L"beta", "beta", 0.05f, 0.f, 0.99f, 0.01f));
        schema.back().visible_when_key = "smooth_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "smooth_type";
        schema.back().visible_when_values = {L"JMA"};
    } else if (code == L"MACD") {
        schema.push_back(MakeInt(L"快线", "fast", 12.f, 1.f, 500.f));
        schema.push_back(MakeInt(L"慢线", "slow", 26.f, 1.f, 500.f));
        schema.push_back(MakeInt(L"信号", "signal", 9.f, 1.f, 500.f));
        // ma_type 决定 DIF 两条均线的口径（对齐前端 MACD 的 radio 组）
        schema.push_back(MakeEnum(L"均线类型", "ma_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}, L"EMA"));
        // beta 只在 IIR / ONE_EURO 下生效，phase 只在 JMA 下生效（条件显示）
        schema.push_back(MakeFloat(L"beta", "beta", 0.05f, 0.f, 0.99f, 0.01f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"JMA"};
        // ATR 归一化：DIF = DIF_raw / ATR(atr_period) * 50
        schema.push_back(MakeBool(L"ATR归一化", "atr_norm", false));
        schema.push_back(MakeInt(L"ATR周期", "atr_period", 14.f, 1.f, 500.f));
        schema.back().visible_when_key = "atr_norm";
        schema.back().visible_when_values = {L"true"};
    } else if (code == L"KDJ") {
        schema.push_back(MakeInt(L"N周期", "period", 9.f, 2.f, 500.f));
    } else if (code == L"YZ_VOLATILITY") {
        schema.push_back(MakeInt(L"窗口周期", "window", 20.f, 2.f, 500.f));
        schema.push_back(MakeBool(L"年化", "annualize", false));
    } else if (code == L"CHOP") {
        schema.push_back(MakeInt(L"窗口周期", "window", 14.f, 2.f, 500.f));
        schema.push_back(MakeEnum(L"均线类型", "ma_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", L"NONE"}, L"MA"));
        schema.push_back(MakeInt(L"均线周期", "ma_period", 9.f, 1.f, 500.f));
        // CHOP/DMX 的 beta/phase 键名带 ma_ 前缀（对齐前端 main.js:1539-1551）
        schema.push_back(MakeFloat(L"beta", "ma_beta", 0.25f, 0.f, 0.99f, 0.05f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "ma_phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"JMA"};
    } else if (code == L"DMX") {
        schema.push_back(MakeInt(L"窗口周期", "window", 14.f, 2.f, 500.f));
        schema.push_back(MakeEnum(L"平滑类型", "ma_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}, L"EMA"));
        schema.push_back(MakeFloat(L"beta", "ma_beta", 0.25f, 0.f, 0.99f, 0.05f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "ma_phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"JMA"};
    } else if (code == L"MA_SLOPE") {
        // MA_SLOPE 自成一组：周期列表 + ma_type（对齐前端 index.html:204-219）
        schema.push_back(MakePeriodList(L"周期", "periods", {5, 10, 20, 30, 60}, 10));
        schema.push_back(MakeEnum(L"均线类型", "ma_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}, L"MA"));
        schema.push_back(MakeFloat(L"beta", "beta", 0.25f, 0.f, 0.99f, 0.05f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"JMA"};
    } else if (code == L"MA_INVERSE") {
        schema.push_back(MakeEnum(L"均线类型", "ma_type",
                                  {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}, L"MA"));
        schema.push_back(MakeInt(L"均线周期 N", "N", 20.f, 1.f, 500.f));
        schema.push_back(MakeInt(L"统计窗口 M", "M", 60.f, 2.f, 1000.f));
        schema.push_back(MakeEnum(L"分布假设", "dist",
                                  {L"GAUSS", L"LOGGAUSS", L"NONPARAM"}, L"GAUSS"));
        schema.push_back(MakeEnum(L"平滑方式", "smooth",
                                  {L"JMA", L"ONE_EURO", L"IIR", L"NONE"}, L"JMA"));
        schema.push_back(MakeFloat(L"beta", "beta", 0.25f, 0.f, 0.99f, 0.05f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"IIR", L"ONE_EURO"};
        schema.push_back(MakeFloat(L"phase", "phase", 0.f, -100.f, 100.f, 1.f));
        schema.back().visible_when_key = "ma_type";
        schema.back().visible_when_values = {L"JMA"};
    } else if (code == L"RSRS") {
        schema.push_back(MakeInt(L"回归窗口 N", "N", 18.f, 3.f, 500.f));
        schema.push_back(MakeInt(L"标准化窗口 M", "M", 600.f, 10.f, 2000.f));
    } else if (code == L"ZIGZAG") {
        schema.push_back(MakeInt(L"深度", "depth", 12.f, 1.f, 500.f));
        schema.push_back(MakeFloat(L"偏离百分比", "deviation", 5.f, 0.1f, 100.f, 0.5f));
        schema.push_back(MakeInt(L"回退根数", "backstep", 3.f, 1.f, 100.f));
    } else if (code == L"SUPERTREND") {
        schema.push_back(MakeInt(L"ATR周期", "atr_period", 10.f, 1.f, 500.f));
        schema.push_back(MakeFloat(L"倍数", "multiplier", 3.f, 0.1f, 10.f, 0.1f));
    } else if (code == L"ATR") {
        schema.push_back(MakeInt(L"周期", "period", 14.f, 1.f, 500.f));
    } else if (code == L"SAR") {
        // 4 参数，对齐通达信 SAR 界面（文档 24_）：
        //   起始统计周期(N, fd3c) / 加速因子参数(反转后AF起点, fd40)
        // / 加速因子增量(每创新高/低 AF+=它, fd44) / 反向临界参数(AF封顶上限, fd48)
        // 四个槽均以百分点传入，内部 /100。
        schema.push_back(MakeInt(L"起始统计周期", "n", 4.f, 1.f, 500.f));
        schema.push_back(MakeFloat(L"加速因子参数", "af_init", 2.f, 1.f, 100.f, 1.f));
        schema.push_back(MakeFloat(L"加速因子增量", "af_step", 2.f, 1.f, 100.f, 1.f));
        schema.push_back(MakeFloat(L"反向临界参数", "af_max", 20.f, 1.f, 100.f, 1.f));
    }
    return schema;
}

const std::vector<ParamSpec>& SchemaRef(int index) {
    static std::vector<std::vector<ParamSpec>> cache;
    static bool built = false;
    if (!built) {
        cache.resize((size_t)kEntryCount);
        for (int i = 0; i < kEntryCount; ++i) cache[(size_t)i] = MakeSchema(i);
        built = true;
    }
    return cache[(size_t)index];
}

// ── 宽字符 → UTF-8（fivts::Params 用 std::string）──
std::string NarrowUtf8(const std::wstring& text) {
    return text.empty() ? std::string() : plat::WideToUtf8(text);
}

// ASCII 窄串 -> 宽串（转发平台层编码工具）
std::wstring AsciiToWide(const char* text) {
    return text ? plat::Utf8ToWide(std::string(text)) : std::wstring();
}

std::wstring Upper(const std::wstring& text) {
    std::wstring out = text;
    for (wchar_t& ch : out) {
        if (ch >= L'a' && ch <= L'z') ch = (wchar_t)(ch - L'a' + L'A');
    }
    return out;
}

// 把一个参数槽序列化成 kv 字符串（自检与 fivts 序列化共用同一套规则）
std::string SerializeSlot(const ParamSpec& spec, const ParamSlot& slot) {
    char buf[64];
    switch (spec.type) {
        case ParamType::Int:
            std::snprintf(buf, sizeof(buf), "%d", (int)std::lround(slot.num));
            return std::string(buf);
        case ParamType::Float:
            std::snprintf(buf, sizeof(buf), "%g", (double)slot.num);
            return std::string(buf);
        case ParamType::Bool:
            return slot.flag ? std::string("true") : std::string("false");
        case ParamType::Enum:
            return NarrowUtf8(slot.text);
        case ParamType::PeriodList: {
            std::string joined;
            for (size_t k = 0; k < slot.list.size(); ++k) {
                if (k) joined += ",";
                joined += std::to_string(slot.list[k]);
            }
            return joined;
        }
    }
    return std::string();
}

} // namespace

// ============================================================
// ParamSpec 工厂
// ============================================================
ParamSpec MakeInt(std::wstring name, std::string key, float def,
                  float min_val, float max_val, float step) {
    ParamSpec spec;
    spec.name = std::move(name);
    spec.key = std::move(key);
    spec.type = ParamType::Int;
    spec.num_def = def; spec.num_min = min_val; spec.num_max = max_val; spec.num_step = step;
    return spec;
}

ParamSpec MakeFloat(std::wstring name, std::string key, float def,
                    float min_val, float max_val, float step) {
    ParamSpec spec;
    spec.name = std::move(name);
    spec.key = std::move(key);
    spec.type = ParamType::Float;
    spec.num_def = def; spec.num_min = min_val; spec.num_max = max_val; spec.num_step = step;
    return spec;
}

ParamSpec MakeBool(std::wstring name, std::string key, bool def) {
    ParamSpec spec;
    spec.name = std::move(name);
    spec.key = std::move(key);
    spec.type = ParamType::Bool;
    spec.bool_def = def;
    return spec;
}

ParamSpec MakeEnum(std::wstring name, std::string key,
                   std::vector<std::wstring> options, std::wstring def) {
    ParamSpec spec;
    spec.name = std::move(name);
    spec.key = std::move(key);
    spec.type = ParamType::Enum;
    spec.enum_opts = std::move(options);
    spec.enum_def = std::move(def);
    return spec;
}

ParamSpec MakePeriodList(std::wstring name, std::string key,
                         std::vector<int> defaults, int max_count) {
    ParamSpec spec;
    spec.name = std::move(name);
    spec.key = std::move(key);
    spec.type = ParamType::PeriodList;
    spec.list_def = std::move(defaults);
    spec.list_max = max_count;
    return spec;
}

// ============================================================
// 目录查询
// ============================================================
int Count() { return kEntryCount; }

const Entry& At(int index) {
    const int clamped = (index < 0) ? 0 : (index >= kEntryCount ? kEntryCount - 1 : index);
    return kEntries[clamped];
}

int FindByCode(const std::wstring& text) {
    const std::wstring key = Upper(text);
    for (int i = 0; i < kEntryCount; ++i) {
        if (Upper(kEntries[i].code) == key) return i;
    }
    return -1;
}

std::vector<int> Search(const std::wstring& text) {
    std::vector<int> hits;
    if (text.empty()) return hits;
    const std::wstring key = Upper(text);
    for (int i = 0; i < kEntryCount; ++i) {
        const std::wstring code = Upper(kEntries[i].code);
        const std::wstring name = kEntries[i].name;
        if (code.find(key) != std::wstring::npos || name.find(text) != std::wstring::npos) {
            hits.push_back(i);
        }
    }
    return hits;
}

int CategoryCount() { return kCategoryCount; }
const Category& CategoryAt(int index) {
    const int clamped = (index < 0) ? 0 : (index >= kCategoryCount ? kCategoryCount - 1 : index);
    return kCategories[clamped];
}
int GroupCount() { return kGroupCount; }
const Group& GroupAt(int index) {
    const int clamped = (index < 0) ? 0 : (index >= kGroupCount ? kGroupCount - 1 : index);
    return kGroups[clamped];
}

// ============================================================
// 参数
// ============================================================
const std::vector<ParamSpec>& ParamSchema(int index) { return SchemaRef(index); }

ParamSet DefaultParams(int index) {
    const std::vector<ParamSpec>& schema = SchemaRef(index);
    ParamSet set;
    set.slots.resize(schema.size());
    for (size_t i = 0; i < schema.size(); ++i) {
        const ParamSpec& spec = schema[i];
        ParamSlot& slot = set.slots[i];
        switch (spec.type) {
            case ParamType::Int:
            case ParamType::Float: slot.num = spec.num_def; break;
            case ParamType::Bool:  slot.flag = spec.bool_def; break;
            case ParamType::Enum:  slot.text = spec.enum_def; break;
            case ParamType::PeriodList: slot.list = spec.list_def; break;
        }
    }
    return set;
}

fivts::Params ToFivtsParams(const std::vector<ParamSpec>& schema, const ParamSet& set) {
    fivts::Params params;
    for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
        params.set(schema[i].key, SerializeSlot(schema[i], set.slots[i]));
    }
    return params;
}

bool ParamVisible(int index, const ParamSet& set, size_t param_index) {
    const std::vector<ParamSpec>& schema = SchemaRef(index);
    if (param_index >= schema.size() || param_index >= set.slots.size()) return true;
    const ParamSpec& spec = schema[param_index];
    if (spec.visible_when_key.empty() || spec.visible_when_values.empty()) return true;

    for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
        if (schema[i].key != spec.visible_when_key) continue;
        std::wstring value;
        switch (schema[i].type) {
            case ParamType::Enum: value = set.slots[i].text; break;
            case ParamType::Bool: value = set.slots[i].flag ? L"true" : L"false"; break;
            default: break;
        }
        for (const std::wstring& option : spec.visible_when_values) {
            if (option == value) return true;
        }
        return false;
    }
    return true;
}

std::wstring ParamTitle(int index, const ParamSet& set) {
    const std::vector<ParamSpec>& schema = SchemaRef(index);
    std::wstring body;
    for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
        // 当前不生效的条件参数不进标题（如 MACD 的 beta 只在 ONE_EURO/IIR 下有意义）
        if (!ParamVisible(index, set, i)) continue;
        const ParamSpec& spec = schema[i];
        const ParamSlot& slot = set.slots[i];

        std::wstring field;
        switch (spec.type) {
            case ParamType::Int: {
                wchar_t buf[32];
                std::swprintf(buf, 32, L"%d", (int)std::lround(slot.num));
                field = buf;
                break;
            }
            case ParamType::Float: {
                wchar_t buf[32];
                std::swprintf(buf, 32, L"%g", (double)slot.num);
                field = buf;
                break;
            }
            case ParamType::Bool:
                // 布尔参数只在为真时以"参数名"作标记，为假直接省略 ——
                // 原来写死成"年化/不年化"，害得 MACD 的"ATR归一化"也显示成年化
                if (slot.flag) field = spec.name;
                break;
            case ParamType::Enum:
                field = slot.text;
                break;
            case ParamType::PeriodList:
                for (size_t k = 0; k < slot.list.size(); ++k) {
                    if (k) field += L",";
                    field += std::to_wstring(slot.list[k]);
                }
                break;
        }
        if (field.empty()) continue;
        if (!body.empty()) body += L",";
        body += field;
    }
    return std::wstring(kEntries[index].code) + L"(" + body + L")";
}

// ============================================================
// 计算
// ============================================================
namespace {

// ZIGZAG：适配器只输出了字符串列，结构化转折点在 ZigZagResult::points 里，
// 这里直接调内核，把点序列展开成一条连续折线（段内线性插值）。
bool BuildZigzag(const Frame& frame, const ParamSet& set, Result& out) {
    if (set.slots.size() < 3) return false;

    const int depth    = (int)std::lround(set.slots[0].num);
    const float dev    = set.slots[1].num;
    const int backstep = (int)std::lround(set.slots[2].num);

    const ZigZagResult res = compute_zigzag(frame.high, frame.low, frame.close,
                                             depth, dev, backstep);
    const size_t count = frame.close.size();
    std::vector<float> line(count, (float)NAN);

    for (size_t i = 0; i + 1 < res.points.size(); ++i) {
        const ZigZagPoint& from = res.points[i];
        const ZigZagPoint& to   = res.points[i + 1];
        if (from.index < 0 || to.index < 0) continue;
        if ((size_t)from.index >= count || (size_t)to.index >= count) continue;
        if (to.index == from.index) {
            line[(size_t)from.index] = from.price;
            continue;
        }
        const float span = (float)(to.index - from.index);
        for (int k = from.index; k <= to.index; ++k) {
            const float t = (float)(k - from.index) / span;
            line[(size_t)k] = from.price + (to.price - from.price) * t;
        }
    }

    out.lines.push_back(std::move(line));
    out.colors.push_back(kYellow);
    out.styles.push_back(LineStyle::Line);
    out.column_names.push_back("zigzag");
    out.zigzag_points.reserve(res.points.size());
    for (const ZigZagPoint& point : res.points) {
        out.zigzag_points.emplace_back(point.index, point.price);
    }
    return true;
}

// 前置声明：BuildHsl 比 ApplyStyle 先出现
void ApplyStyle(StyleKind style, size_t idx, plat::Color& color, LineStyle& line_style);

// 简单移动平均，跳过 NaN：窗口里只要有一个无效值，该点就留空。
// 换手率序列在"上市前 / 无股本"的段落是 NaN，不能让它污染整条均线。
std::vector<float> SmaSkipNan(const std::vector<float>& values, int period) {
    std::vector<float> out(values.size(), (float)NAN);
    if (period <= 0 || values.empty()) return out;

    const size_t span = (size_t)period;
    float sum = 0.f;
    size_t valid = 0;
    for (size_t i = 0; i < values.size(); ++i) {
        if (values[i] == values[i]) { sum += values[i]; ++valid; }
        if (i >= span) {
            const float dropped = values[i - span];
            if (dropped == dropped) { sum -= dropped; --valid; }
        }
        if (i + 1 >= span && valid == span) out[i] = sum / (float)span;
    }
    return out;
}

// 换手率：HSL[i] = volume[i](股) / (流通股本[i](万股) × 10000)
//   逐日股本来自 capital_store（主包 → baostock 补录包）；查不到就整列 NaN。
//   **内部一律存比例而不是百分数** —— Painter 的 AxisFormat::Percent 会 ×100 显示。
//   样式完全复用 StyleKind::Vol：首列涨红跌绿柱 + 其余列走成交量调色板的均线。
// RPS 横截面指标：从 RpsEngine 取 (当前标的, 指定宇宙, N) 的 RPS 序列。
// 范围=个股：全市场排名；=行业：仅所属行业成员内排名；=概念：仅所属概念成员内排名。
// 缓存有效时引擎按标的按需读盘；缓存缺失、后台重算期间返回空线。
bool BuildRps(const Frame& frame, const BuildEnv& env, const ParamSet& set, Result& out) {
    const size_t count = frame.close.size();
    if (count == 0 || set.slots.empty() || !rps_engine::Engine::Instance().IsLoaded())
        return false;

    // frame.date 是 "YYYY-MM-DD"
    std::vector<int> days(count, 0);
    for (size_t i = 0; i < count; ++i) {
        int y = 0, m = 0, d = 0;
        if (std::sscanf(frame.date[i].c_str(), "%d-%d-%d", &y, &m, &d) == 3)
            days[i] = y * 10000 + m * 100 + d;
    }

    // 第 0 槽 = 周期列表，第 1 槽 = 范围枚举（个股 / 行业 / 概念）。
    const std::wstring scope = set.slots.size() > 1 ? set.slots[1].text : L"个股";
    std::string kind = "stock";
    std::string group;
    if (scope == L"行业" || scope == L"概念") {
        kind = (scope == L"行业") ? "industry_group" : "concept_group";
        group = rps_engine::Engine::Instance().FindGroup(env.symbol, kind);
        if (group.empty()) return false;   // 该股不属于任何行业 / 概念板块
    }

    out.style_kind = StyleKind::Ma;
    out.fixed_range = true;
    out.range_min = 0.f;
    out.range_max = 100.f;                     // RPS 固定 0~100

    for (int period : set.slots[0].list) {
        if (period <= 0) continue;
        const auto r = rps_engine::Engine::Instance().Query(env.symbol, kind, period, group);
        if (!r.ok) continue;
        std::vector<float> line(count, (float)NAN);
        size_t j = 0;
        for (size_t i = 0; i < count; ++i) {
            while (j < r.dates.size() && r.dates[j] < days[i]) ++j;
            if (j < r.dates.size() && r.dates[j] == days[i]) line[i] = r.values[j];
        }
        plat::Color color = kCyan;
        LineStyle line_style = LineStyle::Line;
        ApplyStyle(StyleKind::Ma, out.lines.size(), color, line_style);
        out.lines.push_back(std::move(line));
        out.colors.push_back(color);
        out.styles.push_back(line_style);
        const char* tag = (kind == "stock") ? "" : (kind == "industry_group") ? "H" : "C";
        out.column_names.push_back(std::string("RPS") + tag + std::to_string(period));
    }
    return !out.lines.empty();
}

bool BuildHsl(const Frame& frame, const BuildEnv& env, const ParamSet& set, Result& out) {
    const size_t count = frame.close.size();
    if (count == 0) return false;

    // frame.date 是 "YYYY-MM-DD"，转 YYYYMMDD 供股本查表
    std::vector<int64_t> bar_days(count, 0);
    for (size_t i = 0; i < count; ++i) {
        int year = 0, month = 0, day = 0;
        if (std::sscanf(frame.date[i].c_str(), "%d-%d-%d", &year, &month, &day) == 3) {
            bar_days[i] = (int64_t)year * 10000 + month * 100 + day;
        }
    }

    std::vector<float> float_shares_wan;
    capital_store::FillShares(env.symbol, bar_days, float_shares_wan);

    std::vector<float> hsl_values(count, (float)NAN);
    for (size_t i = 0; i < count; ++i) {
        if (float_shares_wan[i] <= 0.f) continue;                 // 上市前 / 无股本
        const float volume = (float)frame.volume[i];              // 股
        const float shares = float_shares_wan[i] * 10000.f;       // 万股 -> 股
        if (!(volume > 0.f) || !(shares > 0.f)) continue;         // 停牌日 volume=0 -> 0 不是 NaN
        hsl_values[i] = volume / shares;
    }

    std::vector<std::vector<float>> columns;
    std::vector<std::string> names;
    columns.push_back(hsl_values);
    names.push_back("HSL");
    if (!set.slots.empty()) {
        for (int period : set.slots[0].list) {
            if (period <= 0) continue;
            columns.push_back(SmaSkipNan(hsl_values, period));
            names.push_back("HSLMA" + std::to_string(period));
        }
    }

    out.style_kind = StyleKind::Vol;
    for (size_t column = 0; column < columns.size(); ++column) {
        plat::Color color = kCyan;
        LineStyle line_style = LineStyle::Line;
        ApplyStyle(StyleKind::Vol, column, color, line_style);
        out.lines.push_back(std::move(columns[column]));
        out.colors.push_back(color);
        out.styles.push_back(line_style);
        out.column_names.push_back(names[column]);
    }

    out.from_zero = true;                          // 柱从 0 起（同 VOL）
    out.axis_format = AxisFormat::Percent;         // 0.0024 -> "0.24%"

    // 整列都没有股本数据（指数 / ETF / 未上市）时，给一个正常的 0~2% 空量程。
    // 否则 Painter 会退回 0~1 的默认量程，Percent 格式下显示成 0~100%，很怪。
    bool has_value = false;
    for (float value : out.lines[0]) {
        if (value == value) { has_value = true; break; }
    }
    if (!has_value) {
        out.fixed_range = true;
        out.range_min = 0.f;
        out.range_max = 0.02f;
    }
    return true;
}

// SAR 抛物转向：反汇编还原（文档 24_）。
//   严格按 TCalc64.dll @0x180034020 的语义实现：
//   - 全程 float；4 参数（起始统计周期 N / 加速因子参数 / 加速因子增量 / 反向临界参数）均以百分点传入，内部 /100
//   - 初始化窗口 N：前 N 根求极值 EP、据首末收盘定初始趋势，SAR 从第 N 根起有值（前 N-1 根空）
//   - 反转判定用 prev_sar（递推前旧 SAR）配合容差 tol(P)=|P|*1e-7+1e-5，避免临界反复反转
//   - 同向仅创新高/低才加速（af += 加速因子增量，封顶于 反向临界参数）；new_sar = prev_sar + af*(EP-prev_sar)
//   - 钳制：上升段 sar<=min(LOW[i-1],LOW[i])（始终在价下）；下降段 sar<=max(HIGH[i-1],HIGH[i])（始终在价上）
//   - 反转 SAR 取反转棒极值（up→down: max(HIGH[i-1],HIGH[i])；down→up: min(LOW[i-1],LOW[i])）
//   输出：SAR 单行（NaN 前缀）+ dir_series（1 升 / -1 降）+ dot_color_index（1 红 / 0 绿）。
bool BuildSar(const Frame& frame, const ParamSet& set, Result& out) {
    if (set.slots.size() < 4) return false;
    const int   n        = std::max(1, (int)std::lround(set.slots[0].num));
    const float af_init  = set.slots[1].num;   // 加速因子参数（反转后 AF 起点, fd40）
    const float af_step  = set.slots[2].num;   // 加速因子增量（每创新高/低 AF += 它, fd44）
    const float af_max   = set.slots[3].num;   // 反向临界参数（AF 封顶上限, fd48）
    const float af_init_v = af_init / 100.f;   // 百分点 -> 小数
    const float af_step_v = af_step / 100.f;
    const float af_max_v  = af_max  / 100.f;
    if (!(af_init > 0.f) || !(af_step > 0.f) || af_max < af_init) return false;

    const size_t count = frame.close.size();
    if (count == 0) return false;

    const std::vector<float>& high = frame.high;
    const std::vector<float>& low  = frame.low;
    const std::vector<float>& close = frame.close;

    std::vector<float>  sar(count, (float)NAN);
    std::vector<int>    dir(count, 0);      // +1 上升 / -1 下降
    std::vector<uint8_t> color_index(count, 0);

    // 容差：抵消浮点误差，避免临界处反复反转（文档 3.4 注 2）
    auto tol = [](float p) -> float { return std::fabs(p) * 1e-7f + 1e-5f; };

    if ((size_t)n >= count) {
        // 数据不足一个初始化窗口：整列空（仍给出一致结构，避免绘制层空指针）
        out.lines.push_back(std::move(sar));
        out.colors.push_back(AppState::Col(248, 81, 73, 1.f));
        out.styles.push_back(LineStyle::Line);
        out.column_names.push_back("SAR");
        out.dir_series = std::move(dir);
        out.dot_color_index = std::move(color_index);
        out.style_kind = StyleKind::Sar;
        return true;
    }

    // ---- 初始化：前 N 根求极值 EP 与初始趋势（esi: 0=上升 / 1=下降）----
    const int init_n = n;
    const bool up_init = (close[(size_t)(init_n - 1)] >= close[0]);   // 据首末价格相对位置
    float ep = up_init ? high[0] : low[0];
    for (int i = 1; i < init_n; ++i) {
        if (up_init) { if (high[(size_t)i] > ep) ep = high[(size_t)i]; }
        else         { if (low[(size_t)i]  < ep) ep = low[(size_t)i]; }
    }
    int   trend    = up_init ? 0 : 1;   // 0=上升, 1=下降
    float af       = af_init_v;
    float prev_sar = ep;                // 初始 SAR = 初始极值，落在第 N-1 位
    sar[(size_t)(init_n - 1)] = prev_sar;
    dir[(size_t)(init_n - 1)] = up_init ? 1 : -1;

    for (int i = init_n; i < (int)count; ++i) {
        const float hi      = high[(size_t)i];
        const float lo      = low[(size_t)i];
        const float hi_prev = high[(size_t)(i - 1)];
        const float lo_prev = low[(size_t)(i - 1)];

        if (trend == 0) {   // 上升趋势（SAR 在价下，EP=最高 HIGH）
            // 反转判定：prev_sar >= LOW[i] + tol(LOW[i]) → 价格跌破 SAR → 转下降
            if (prev_sar >= lo + tol(lo)) {
                trend = 1;
                af = af_init_v;
                prev_sar = std::max(hi_prev, hi);   // 反转 SAR = 反转处最高价（=新下降段起步 EP）
                sar[(size_t)i] = prev_sar;
                dir[(size_t)i] = -1;
                ep = lo;                            // 新下降段 EP 从本棒 LOW 起算
            } else {
                // 同向：仅创新高才加速
                if (hi >= ep - tol(ep)) {
                    ep = hi;
                    af = std::min(af + af_step_v, af_max_v);
                }
                float new_sar = prev_sar + af * (ep - prev_sar);
                new_sar = std::min(new_sar, std::min(lo_prev, lo));  // 钳制：始终在价下
                prev_sar = new_sar;
                sar[(size_t)i] = prev_sar;
                dir[(size_t)i] = 1;
            }
        } else {            // 下降趋势（SAR 在价上，EP=最低 LOW）
            // 反转判定：prev_sar <= HIGH[i] - tol(HIGH[i])（等价 HIGH[i] >= prev_sar + tol(HIGH[i])）
            //           → 价格涨破 SAR → 转上升
            if (prev_sar <= hi - tol(hi)) {
                trend = 0;
                af = af_init_v;
                prev_sar = std::min(lo_prev, lo);   // 反转 SAR = 反转处最低价（=新上升段起步 EP）
                sar[(size_t)i] = prev_sar;
                dir[(size_t)i] = 1;
                ep = hi;                            // 新上升段 EP 从本棒 HIGH 起算
            } else {
                if (lo <= ep + tol(ep)) {
                    ep = lo;
                    af = std::min(af + af_step_v, af_max_v);
                }
                float new_sar = prev_sar + af * (ep - prev_sar);
                new_sar = std::min(new_sar, std::max(hi_prev, hi));  // 钳制：始终在价上
                prev_sar = new_sar;
                sar[(size_t)i] = prev_sar;
                dir[(size_t)i] = -1;
            }
        }
    }

    for (size_t i = 0; i < count; ++i) {
        color_index[i] = (dir[i] == 1) ? 1 : 0;    // 1=红(涨/价下) 0=绿(跌/价上)
    }

    out.lines.push_back(std::move(sar));
    out.colors.push_back(AppState::Col(248, 81, 73, 1.f));
    out.styles.push_back(LineStyle::Line);
    out.column_names.push_back("SAR");
    out.dir_series = std::move(dir);
    out.dot_color_index = std::move(color_index);
    out.style_kind = StyleKind::Sar;
    return true;
}

// 某列是否需要跳过（不绘制）
bool SkipColumn(const std::string& name) {
    // 绘图时不需要：它是 K 线本身，且量纲是价格，会把副图量程拉爆
    // （例如均线斜率的 ±90° 会被 close 的几千点价格压成一条平线）。
    if (name == "close") return true;
    return false;
}

// 按 StyleKind 决定第 idx 列的颜色与线型
void ApplyStyle(StyleKind style, size_t idx, plat::Color& color, LineStyle& line_style) {
    switch (style) {
        case StyleKind::Ma:
        case StyleKind::MaSlope:
            color = PaletteAt(kMaPalette, idx);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Ema:
            color = PaletteAt(kEmaPalette, idx);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Single:
        case StyleKind::Atr:
            color = kCyan;
            line_style = LineStyle::Line;
            break;
        case StyleKind::Boll:
            color = (idx == 0) ? kWhite : (idx == 1 ? kBlue : kSky);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Donchian:
            color = (idx == 0) ? kGreen : (idx == 1 ? kWhite : kRed);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Macd:
            if (idx == 0)      { color = kYellow; line_style = LineStyle::Line; }
            else if (idx == 1) { color = kWhite;  line_style = LineStyle::Line; }
            else               { color = kRed;    line_style = LineStyle::BarBySign; }
            break;
        case StyleKind::Kdj:
            color = (idx == 0) ? kYellow : (idx == 1 ? kCyan : kPurple);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Vol:
            if (idx == 0) { color = kCyan; line_style = LineStyle::BarByUpDown; }
            else          { color = PaletteAt(kVolPalette, idx - 1); line_style = LineStyle::Line; }
            break;
        case StyleKind::MaInverse:
            color = (idx == 0) ? kPurple : (idx == 1 ? kWhite : kOrange);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Rsrs:
            color = (idx == 0) ? kYellow : (idx == 1 ? kCyan : kPurple);
            line_style = LineStyle::Line;
            break;
        case StyleKind::Zigzag:
            color = kYellow;
            line_style = LineStyle::Line;
            break;
        case StyleKind::Supertrend:
            if (idx == 0)      { color = kYellow; line_style = LineStyle::Line; }
            else if (idx == 1) { color = kWhite;  line_style = LineStyle::Line; }
            else if (idx == 2) { color = kGreen;  line_style = LineStyle::Line; }
            else if (idx == 3) { color = kRed;    line_style = LineStyle::Line; }
            else               { color = kOrange; line_style = LineStyle::Line; }
            break;
        case StyleKind::Sar:
            color = kRed;   // 主色（涨/红圆点）；实际逐根红绿由 DrawSar 经 dot_color_index 决定
            line_style = LineStyle::Line;
            break;
    }
}

} // namespace

bool Build(int index, const Frame& frame, const ParamSet& set,
           const BuildEnv& env, Result& out) {
    if (index < 0 || index >= kEntryCount) return false;
    const Entry& entry = At(index);
    const std::wstring code = entry.code;

    out = Result{};
    out.title = ParamTitle(index, set);

    // ZIGZAG 特判：需要结构化转折点，适配器不提供
    if (code == L"ZIGZAG") {
        if (!BuildZigzag(frame, set, out)) return false;
        return true;
    }

    // RPS 特判：横截面指标，需全市场数据，不走 fivts::Registry
    if (code == L"RPS") {
        if (!BuildRps(frame, env, set, out)) return false;
        return true;
    }

    // HSL 特判：需要逐日流通股本，fivts 的 Frame 里没有
    if (code == L"HSL") {
        if (!BuildHsl(frame, env, set, out)) return false;
        return true;
    }

    // SAR 特判：反汇编还原（文档 24_），直接吃 frame 的 HIGH/LOW 做 float 精度 + 容差反转，
    // 不走 fivts::Registry（那里无 SAR）。主图叠加红/绿小圆圈。
    if (code == L"SAR") {
        if (!BuildSar(frame, set, out)) return false;
        return true;
    }

    std::unique_ptr<fivts::Indicator> indicator;
    try {
        indicator = fivts::Registry::instance().create(NarrowUtf8(code));
    } catch (...) {
        return false;
    }
    if (!indicator) return false;

    const fivts::Params params = ToFivtsParams(SchemaRef(index), set);
    const fivts::Table table = indicator->compute(frame, params);

    out.style_kind = entry.style;

    // float 列
    for (const fivts::Column& column : table.num) {
        // 方向列单独处理：存进 dir_series 供 SuperTrend 的填充带分段着色，不画折线
        if (column.name == "SUPERTREND_DIR") {
            const std::vector<float>& values = (column.ref != nullptr) ? *column.ref : column.values;
            out.dir_series.resize(values.size());
            for (size_t i = 0; i < values.size(); ++i) {
                out.dir_series[i] = (int)std::lround(values[i]);
            }
            continue;
        }
        if (SkipColumn(column.name)) continue;
        // SuperTrend：前端只画 ST 阶梯虚线 + 填充带，UPPER/LOWER/SIGNAL 不画
        if (entry.style == StyleKind::Supertrend && column.name != "SUPERTREND") continue;
        const std::vector<float>& values = (column.ref != nullptr) ? *column.ref : column.values;
        plat::Color color = kCyan;
        LineStyle line_style = LineStyle::Line;
        ApplyStyle(entry.style, out.lines.size(), color, line_style);
        out.lines.push_back(values);
        out.colors.push_back(color);
        out.styles.push_back(line_style);
        out.column_names.push_back(column.name);
    }

    // double 列（仅 VOL）：原始值存 vol_lines，同时拷一份 float 供绘制
    for (const fivts::VolColumn& column : table.vol) {
        if (SkipColumn(column.name)) continue;
        const std::vector<double>& values = (column.ref != nullptr) ? *column.ref : column.values;
        out.vol_lines.push_back(values);
        std::vector<float> as_float(values.size());
        for (size_t i = 0; i < values.size(); ++i) as_float[i] = (float)values[i];
        plat::Color color = kCyan;
        LineStyle line_style = LineStyle::Line;
        ApplyStyle(entry.style, out.lines.size(), color, line_style);
        out.lines.push_back(std::move(as_float));
        out.colors.push_back(color);
        out.styles.push_back(line_style);
        out.column_names.push_back(column.name);
    }

    // 量程与基线的约定（对齐参考前端 INDICATOR_WINDOWS 的 yAxis 配置）
    if (code == L"RSI" || code == L"CHOP" || code == L"DMI") {
        out.fixed_range = true;          // 前端 min:0 max:100
        out.range_min = 0.f;
        out.range_max = 100.f;
    } else if (code == L"MA_INVERSE") {
        out.fixed_range = true;          // 前端 min:0 max:1（分位值）
        out.range_min = 0.f;
        out.range_max = 1.f;
    } else if (code == L"VOL" || code == L"AMO") {
        out.from_zero = true;
    } else if (code == L"MACD") {
        out.show_zero_line = true;
        out.baseline = 0.f;
    }

    // 副图 Y 轴刻度格式（对齐参考前端的 formatter）
    if (code == L"MA_SLOPE") {
        out.axis_format = AxisFormat::Degree;      // 前端 v.toFixed(1)+'°'
    } else if (code == L"YZ_VOLATILITY") {
        out.axis_format = AxisFormat::Percent;     // 前端 (v*100).toFixed(2)+'%'
    } else if (code == L"VOL" || code == L"AMO") {
        out.axis_format = AxisFormat::Volume;       // 前端 亿/万（成交额=元，量纲同样适合 亿/万 显示）
    }
    return true;
}

// ============================================================
// 一致性自检：schema 默认值 vs 参考库适配器默认值
// 两份数据独立来源（手抄自 fiv_ts_adapters.cpp），不一致即报错。
// ============================================================
std::string SelfCheck() {
    // ── 目录索引一致性 ──
    // GroupAt()/CategoryAt() 用 clamp 保护越界访问，但会把错误索引静默映射到首/尾元素，
    // 表现为「某个指标在菜单里出现两次」。这里把这类结构错误直接报出来。
    {
        std::vector<int> menu_hits((size_t)kEntryCount, 0);
        for (int ci = 0; ci < kCategoryCount; ++ci) {
            for (size_t k = 0; k < kCategories[ci].groups.size(); ++k) {
                const int gi = kCategories[ci].groups[k];
                if (gi < 0 || gi >= kGroupCount) {
                    return "catalog: 分类 " +
                           plat::WideToUtf8(kCategories[ci].title) + " 引用了越界的组索引 " +
                           std::to_string(gi) + "（有效范围 0.." +
                           std::to_string(kGroupCount - 1) + "）";
                }
                for (int ei : kGroups[gi].entries) {
                    if (ei < 0 || ei >= kEntryCount) {
                        return "catalog: 组 " + plat::WideToUtf8(kGroups[gi].title) +
                               " 引用了越界的指标索引 " + std::to_string(ei) +
                               "（有效范围 0.." + std::to_string(kEntryCount - 1) + "）";
                    }
                    if (++menu_hits[(size_t)ei] > 1) {
                        return "catalog: 指标 " + plat::WideToUtf8(kEntries[ei].code) +
                               " 在菜单里出现了 " + std::to_string(menu_hits[(size_t)ei]) +
                               " 次（每个指标只能挂在一个组下）";
                    }
                }
            }
        }
    }

    struct RefDefault { const char* code; const char* key; const char* value; };
    static const RefDefault kRefDefaults[] = {
        { "ATR",           "period",        "14" },
        { "MA",            "periods",       "5,10,20,30,60" },
        { "EMA",           "periods",       "5,10,20,30,60" },
        { "IIR",           "periods",       "5,10,20,30,60" },
        { "IIR",           "beta",          "0.25" },
        { "ONE_EURO",      "periods",       "5,10,20,30,60" },
        { "ONE_EURO",      "beta",          "0.05" },
        { "JMA",           "periods",       "7,14,28" },
        { "JMA",           "phase",         "0" },
        { "BOLL",          "period",        "20" },
        { "BOLL",          "std_dev",       "2" },
        { "DONCHIAN",      "window",        "20" },
        { "DMI",           "n",             "14" },
        { "DMI",           "m",             "6" },
        { "DMI",           "smooth_type",   "MA" },
        { "DMI",           "beta",          "0.05" },
        { "DMI",           "phase",         "0" },
        { "RPS",           "periods",       "20,60,120" },
        { "RPS",           "universe",      "个股" },
        { "MACD",          "fast",          "12" },
        { "MACD",          "slow",          "26" },
        { "MACD",          "signal",        "9" },
        { "MACD",          "ma_type",       "EMA" },
        { "MACD",          "beta",          "0.05" },
        { "MACD",          "phase",         "0" },
        { "MACD",          "atr_norm",      "false" },
        { "MACD",          "atr_period",    "14" },
        { "RSI",           "periods",       "5,10,20,30,60" },
        { "KDJ",           "period",        "9" },
        { "MA_SLOPE",      "periods",       "5,10,20,30,60" },
        { "MA_SLOPE",      "ma_type",       "MA" },
        { "MA_SLOPE",      "beta",          "0.25" },
        { "MA_SLOPE",      "phase",         "0" },
        { "VOL",           "periods",       "5,60,120" },
        { "HSL",           "periods",       "5,60,120" },
        { "AMO",           "periods",       "5,60,120" },
        { "YZ_VOLATILITY", "window",        "20" },
        { "YZ_VOLATILITY", "annualize",     "false" },
        { "CHOP",          "window",        "14" },
        { "CHOP",          "ma_type",       "MA" },
        { "CHOP",          "ma_period",     "9" },
        { "CHOP",          "ma_beta",       "0.25" },
        { "CHOP",          "ma_phase",      "0" },
        { "DMX",           "window",        "14" },
        { "DMX",           "ma_type",       "EMA" },
        { "DMX",           "ma_beta",       "0.25" },
        { "DMX",           "ma_phase",      "0" },
        { "MA_INVERSE",    "ma_type",       "MA" },
        { "MA_INVERSE",    "N",             "20" },
        { "MA_INVERSE",    "M",             "60" },
        { "MA_INVERSE",    "dist",          "GAUSS" },
        { "MA_INVERSE",    "smooth",        "JMA" },
        { "MA_INVERSE",    "beta",          "0.25" },
        { "MA_INVERSE",    "phase",         "0" },
        { "RSRS",          "N",             "18" },
        { "RSRS",          "M",             "600" },
        { "ZIGZAG",        "depth",         "12" },
        { "ZIGZAG",        "deviation",     "5" },
        { "ZIGZAG",        "backstep",      "3" },
        { "SUPERTREND",    "atr_period",    "10" },
        { "SUPERTREND",    "multiplier",    "3" },
        { "SAR",           "n",             "4" },
        { "SAR",           "af_init",       "2" },
        { "SAR",           "af_step",       "2" },
        { "SAR",           "af_max",        "20" },
    };
    const int ref_count = (int)(sizeof(kRefDefaults) / sizeof(kRefDefaults[0]));

    // 1) 参考表里的每一项都必须在 schema 中存在且默认值相同
    for (int i = 0; i < ref_count; ++i) {
        const RefDefault& ref = kRefDefaults[i];
        const int index = FindByCode(AsciiToWide(ref.code));
        if (index < 0) return std::string("unknown indicator: ") + ref.code;

        const std::vector<ParamSpec>& schema = SchemaRef(index);
        const ParamSet defaults = DefaultParams(index);
        bool found = false;
        for (size_t k = 0; k < schema.size(); ++k) {
            if (schema[k].key != ref.key) continue;
            found = true;
            const std::string actual = SerializeSlot(schema[k], defaults.slots[k]);
            if (actual != ref.value) {
                return std::string(ref.code) + "." + ref.key + ": schema=" + actual +
                       " reference=" + ref.value;
            }
        }
        if (!found) return std::string(ref.code) + ": missing key " + ref.key;
    }

    // 2) schema 里不应有参考表之外的键
    for (int i = 0; i < kEntryCount; ++i) {
        const std::vector<ParamSpec>& schema = SchemaRef(i);
        const std::string code = NarrowUtf8(kEntries[i].code);   // 宽字符 -> UTF-8
        for (const ParamSpec& spec : schema) {
            bool found = false;
            for (int k = 0; k < ref_count; ++k) {
                if (code == kRefDefaults[k].code && spec.key == kRefDefaults[k].key) { found = true; break; }
            }
            if (!found) return code + ": extra key not in reference: " + spec.key;
        }
    }
    return std::string();
}

} // namespace indicator_catalog
