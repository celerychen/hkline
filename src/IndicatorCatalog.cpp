#include "IndicatorCatalog.h"
#include <algorithm>
#include <cmath>
#include <cwctype>

namespace indicator_catalog {

namespace {

D2D1_COLOR_F Col(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}

// 常用线色（与主程序保持同一套观感）
const D2D1_COLOR_F kYellow = Col(255, 220, 120);
const D2D1_COLOR_F kCyan   = Col(120, 200, 255);
const D2D1_COLOR_F kPurple = Col(220, 130, 255);
const D2D1_COLOR_F kWhite  = Col(225, 230, 240);
const D2D1_COLOR_F kPink   = Col(255, 120, 200);   // EMA 第三线（与 MA 的紫色区分）
const D2D1_COLOR_F kBlue   = Col( 60, 110, 230);   // BOLL 上下轨（深蓝，与 MA 的浅天蓝区分）
const D2D1_COLOR_F kOrange = Col(255, 160, 60);
const D2D1_COLOR_F kRed    = Col(230, 60, 60);
const D2D1_COLOR_F kGreen  = Col(0, 180, 120);

// ---------------- 小工具 ----------------
formula::Series MakeSeries(const formula::FnCtx& ctx, char which) {
    formula::Series series;
    series.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        switch (which) {
            case 'O': series[i] = ctx.Open(i);   break;
            case 'H': series[i] = ctx.High(i);   break;
            case 'L': series[i] = ctx.Low(i);    break;
            case 'V': series[i] = ctx.Volume(i); break;
            default:  series[i] = ctx.Close(i);  break;
        }
    }
    return series;
}

void RunMA(const formula::FnCtx& ctx, const formula::Series& source, int period,
           std::vector<float>& out) {
    formula::Series result;
    result.Alloc(ctx.n);
    formula::Arg args[2] = { formula::Arg::S(&source), formula::Arg::C((float)period) };
    formula::ma::MA(ctx, args, 2, result.v.data(), ctx.n);
    out = result.v;
}

void RunEMA(const formula::FnCtx& ctx, const formula::Series& source, int period,
            std::vector<float>& out) {
    formula::Series result;
    result.Alloc(ctx.n);
    formula::Arg args[2] = { formula::Arg::S(&source), formula::Arg::C((float)period) };
    formula::ma::EMA(ctx, args, 2, result.v.data(), ctx.n);
    out = result.v;
}

void AddLine(Result& result, const std::vector<float>& values, D2D1_COLOR_F color,
             LineStyle style = LineStyle::Line) {
    result.lines.push_back(values);
    result.colors.push_back(color);
    result.styles.push_back(style);
}

// 把参数值格式化成可读字符串（整数去小数，否则保留两位）
std::wstring FmtParam(float v) {
    if (std::fabs(v - std::round(v)) < 1e-4f) {
        wchar_t b[32]; swprintf_s(b, L"%d", (int)std::round(v)); return b;
    }
    wchar_t b[32]; swprintf_s(b, L"%.2f", v); return b;
}

int AsInt(float v) { return (int)std::round(v); }

// ---------------- 目录表 ----------------
const Entry kEntries[] = {
    { L"MA",   L"均线 MA(5,10,20)",       Placement::MainOverlay },
    { L"EMA",  L"指数均线 EMA(12,26)",    Placement::MainOverlay },
    { L"BOLL", L"布林带 BOLL(20,2)",      Placement::MainOverlay },
    { L"VOL",  L"成交量 VOL(5,10,20)",    Placement::SubPane },
    { L"MACD", L"MACD(12,26,9)",          Placement::SubPane },
    { L"KDJ",  L"随机指标 KDJ(9,3,3)",    Placement::SubPane },
    { L"RSI",  L"相对强弱 RSI(6,12,24)",  Placement::SubPane },
    { L"DMI",  L"趋向指标 DMI(14,6)",     Placement::SubPane },
    { L"CCI",  L"顺势指标 CCI(14)",       Placement::SubPane },
    { L"WR",   L"威廉指标 WR(10)",        Placement::SubPane },
    { L"BIAS", L"乖离率 BIAS(6,12,24)",   Placement::SubPane },
    { L"OBV",  L"能量潮 OBV",             Placement::SubPane },
    { L"TRIX", L"三重指数 TRIX(12,9)",    Placement::SubPane },
    { L"PSY",  L"心理线 PSY(12,6)",       Placement::SubPane },
    { L"ATR",  L"真实波幅 ATR(14)",       Placement::SubPane },
    { L"ROC",  L"变动率 ROC(12,6)",       Placement::SubPane },
    { L"MTM",  L"动量 MTM(12,6)",         Placement::SubPane },
};
const int kEntryCount = (int)(sizeof(kEntries) / sizeof(kEntries[0]));

// ---------------- 参数表 ----------------
// 顺序与 Build* 读取 p[0],p[1]... 一一对应
const ParamSpec* SchemaOf(int index, std::vector<ParamSpec>& storage) {
    storage.clear();
    switch (index) {
        case 0:  storage = { {L"M1",1,250,1,5}, {L"M2",1,250,1,10}, {L"M3",1,250,1,20} }; break;
        case 1:  storage = { {L"M1",1,250,1,12}, {L"M2",1,250,1,26} }; break;
        case 2:  storage = { {L"N",2,120,1,20}, {L"P",0.5f,5.f,0.5f,2.f} }; break;
        case 3:  storage = { {L"M1",1,250,1,5}, {L"M2",1,250,1,10}, {L"M3",1,250,1,20} }; break; // 成交均量线（同 MA 参数，叠加到成交量子图）
        case 4:  storage = { {L"SHORT",2,100,1,12}, {L"LONG",3,200,1,26}, {L"M",2,60,1,9} }; break;
        case 5:  storage = { {L"N",2,100,1,9}, {L"M1",2,30,1,3}, {L"M2",2,30,1,3} }; break;
        case 6:  storage = { {L"M1",2,100,1,6}, {L"M2",2,100,1,12}, {L"M3",2,100,1,24} }; break;
        case 7:  storage = { {L"N",2,60,1,14}, {L"M",2,30,1,6} }; break;
        case 8:  storage = { {L"N",2,100,1,14} }; break;
        case 9:  storage = { {L"N",2,100,1,10} }; break;
        case 10: storage = { {L"M1",2,100,1,6}, {L"M2",2,100,1,12}, {L"M3",2,100,1,24} }; break;
        case 11: break; // OBV 无参数
        case 12: storage = { {L"N",2,60,1,12}, {L"M",2,30,1,9} }; break;
        case 13: storage = { {L"N",2,60,1,12}, {L"M",2,30,1,6} }; break;
        case 14: storage = { {L"N",2,100,1,14} }; break;
        case 15: storage = { {L"N",2,100,1,12}, {L"M",2,30,1,6} }; break;
        case 16: storage = { {L"N",2,100,1,12}, {L"M",2,30,1,6} }; break;
        default: break;
    }
    return storage.data();
}

std::wstring Upper(const std::wstring& text) {
    std::wstring result = text;
    for (wchar_t& ch : result) ch = (wchar_t)std::towupper(ch);
    return result;
}

// ---------------- 各指标的计算（参数化）----------------
// 可变长均线类指标（MA/EMA/VOL）的配色：按参数顺序依次取用，超出则循环
// 最多 10 条：每组起始色不同（MA 黄起、EMA 橙起、VOL 白起），叠加时互不撞色
static const D2D1_COLOR_F kMaPalette[]  = {
    kYellow, kCyan, kPurple, Col(255,140,90), Col(140,250,180),
    Col(210,215,230), Col(255,130,200), Col(80,220,220), Col(180,220,100), Col(170,150,255)
};
static const D2D1_COLOR_F kEmaPalette[] = {
    kOrange, kPink, Col(140,250,180), Col(210,215,230), kPurple,
    Col(255,140,90), Col(80,220,220), Col(255,220,120), Col(180,220,100), Col(140,180,255)
};
static const D2D1_COLOR_F kVolPalette[] = {
    kWhite, kYellow, kPurple, Col(140,250,180), Col(255,140,90),
    Col(210,215,230), Col(255,130,200), Col(80,220,220), Col(180,220,100), Col(170,150,255)
};
template <size_t N>
static D2D1_COLOR_F PaletteAt(const D2D1_COLOR_F (&pal)[N], size_t i) { return pal[i % N]; }

// 把参数值列表拼成 "5,10,20"（支持用户增删后的可变条数）
static std::wstring FmtParams(const std::vector<float>& p) {
    std::wstring s;
    for (size_t i = 0; i < p.size(); ++i) { if (i) s += L"," ; s += FmtParam(p[i]); }
    return s;
}

bool BuildMA(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::Series close = MakeSeries(ctx, 'C');
    std::vector<float> line;
    // 均线条数由用户增删决定（默认 3 条）；p 为空时回退默认
    const std::vector<float> pv = p.empty() ? std::vector<float>{ 5.f, 10.f, 20.f } : p;
    for (size_t i = 0; i < pv.size(); ++i) {
        RunMA(ctx, close, AsInt(pv[i]), line);
        AddLine(out, line, PaletteAt(kMaPalette, i));
    }
    out.title = L"MA(" + FmtParams(pv) + L")";
    return true;
}

bool BuildEMA(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::Series close = MakeSeries(ctx, 'C');
    std::vector<float> line;
    // EMA 换一套色系（橙/粉…）；不用绿色，避免与 K 线绿混淆；条数可变
    const std::vector<float> pv = p.empty() ? std::vector<float>{ 12.f, 26.f } : p;
    for (size_t i = 0; i < pv.size(); ++i) {
        RunEMA(ctx, close, AsInt(pv[i]), line);
        AddLine(out, line, PaletteAt(kEmaPalette, i));
    }
    out.title = L"EMA(" + FmtParams(pv) + L")";
    return true;
}

bool BuildBOLL(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::BOLLResult boll = formula::ind::CalcBOLL(ctx, p[0], p[1]);
    // BOLL 用蓝/白/蓝，与 MA、EMA 叠加时可分辨
    AddLine(out, boll.up.v,  kBlue);
    AddLine(out, boll.mid.v, kWhite);
    AddLine(out, boll.dn.v,  kBlue);
    out.title = L"BOLL(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    return true;
}

bool BuildVOL(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::Series volume = MakeSeries(ctx, 'V');
    // 成交量柱（按 K 线涨跌取色：红涨绿跌）
    AddLine(out, volume.v, kCyan, LineStyle::BarByUpDown);
    // 成交均量线：用与均线相同的参数（M1/M2/M3 周期），叠加到成交量子图
    std::vector<float> line;
    // 均量线条数由用户增删决定（默认 3 条）
    const std::vector<float> pv = p.empty() ? std::vector<float>{ 5.f, 10.f, 20.f } : p;
    for (size_t i = 0; i < pv.size(); ++i) {
        RunMA(ctx, volume, AsInt(pv[i]), line);
        AddLine(out, line, PaletteAt(kVolPalette, i));
    }
    out.title = L"VOL(" + FmtParams(pv) + L")";
    out.from_zero = true;          // 量程从 0 起
    out.baseline = 0.f;
    return true;
}

bool BuildMACD(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::MACDResult macd = formula::ind::CalcMACD(ctx, p[0], p[1], p[2]);

    // MACD 柱走 STICKLINE（通达信经典画法）：0 → MACD 值，按正负双色
    // 这也是"用 STICKLINE 把特定指标画到子图"的落地样例
    const int n = ctx.n;
    out.stick.used   = true;
    out.stick.cond.Alloc(n);
    out.stick.price1.Alloc(n);
    out.stick.price2 = macd.bar;
    for (int i = 0; i < n; ++i) {
        out.stick.cond[i]   = 1.f;    // 每根都画（无效值由 STICKLINE 侧逐根过滤）
        out.stick.price1[i] = 0.f;    // 从 0 起画
    }
    out.stick.width   = 6.f;
    out.stick.empty   = false;
    out.stick.by_sign = true;
    out.stick.color   = kRed;         // 正
    out.stick.color2  = kGreen;       // 负

    AddLine(out, macd.dif.v, kYellow);
    AddLine(out, macd.dea.v, kCyan);
    out.title = L"MACD(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L"," + FmtParam(p[2]) + L")";
    out.baseline = 0.f;
    out.show_zero_line = true;
    return true;
}

bool BuildKDJ(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::KDJResult kdj = formula::ind::CalcKDJ(ctx, p[0], p[1], p[2]);
    AddLine(out, kdj.k.v, kYellow);
    AddLine(out, kdj.d.v, kCyan);
    AddLine(out, kdj.j.v, kPurple);
    out.title = L"KDJ(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L"," + FmtParam(p[2]) + L")";
    return true;
}

bool BuildRSI(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    AddLine(out, formula::ind::RSI(ctx, p[0]).v,  kYellow);
    AddLine(out, formula::ind::RSI(ctx, p[1]).v,  kCyan);
    AddLine(out, formula::ind::RSI(ctx, p[2]).v,  kPurple);
    out.title = L"RSI(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L"," + FmtParam(p[2]) + L")";
    out.fixed_range = true;        // RSI 天然 0~100
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildDMI(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::DMIResult dmi = formula::ind::CalcDMI(ctx, p[0], p[1]);
    AddLine(out, dmi.pdi.v,  kYellow);
    AddLine(out, dmi.mdi.v,  kCyan);
    AddLine(out, dmi.adx.v,  kPurple);
    AddLine(out, dmi.adxr.v, kGreen);
    out.title = L"DMI(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    return true;
}

bool BuildCCI(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    AddLine(out, formula::ind::CCI(ctx, p[0]).v, kYellow);
    out.title = L"CCI(" + FmtParam(p[0]) + L")";
    out.show_zero_line = true;
    return true;
}

bool BuildWR(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    AddLine(out, formula::ind::WR(ctx, p[0]).v, kCyan);
    out.title = L"WR(" + FmtParam(p[0]) + L")";
    out.fixed_range = true;        // WR 天然 0~100
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildBIAS(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    AddLine(out, formula::ind::BIAS(ctx, p[0]).v,  kYellow);
    AddLine(out, formula::ind::BIAS(ctx, p[1]).v,  kCyan);
    AddLine(out, formula::ind::BIAS(ctx, p[2]).v,  kPurple);
    out.title = L"BIAS(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L"," + FmtParam(p[2]) + L")";
    out.show_zero_line = true;
    return true;
}

bool BuildOBV(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    (void)p;
    AddLine(out, formula::ind::OBV(ctx).v, kYellow);
    out.title = L"OBV";
    return true;
}

bool BuildTRIX(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::TRIXResult trix = formula::ind::CalcTRIX(ctx, p[0], p[1]);
    AddLine(out, trix.trix.v, kYellow);
    AddLine(out, trix.ma.v,   kCyan);
    out.title = L"TRIX(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    out.show_zero_line = true;
    return true;
}

bool BuildPSY(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::PSYResult psy = formula::ind::CalcPSY(ctx, p[0], p[1]);
    AddLine(out, psy.psy.v, kYellow);
    AddLine(out, psy.ma.v,  kCyan);
    out.title = L"PSY(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    out.fixed_range = true;
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildATR(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    AddLine(out, formula::ind::ATR(ctx, p[0]).v, kOrange);
    out.title = L"ATR(" + FmtParam(p[0]) + L")";
    out.from_zero = true;
    return true;
}

bool BuildROC(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::ROCResult roc = formula::ind::CalcROC(ctx, p[0], p[1]);
    AddLine(out, roc.roc.v, kYellow);
    AddLine(out, roc.ma.v,  kCyan);
    out.title = L"ROC(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    out.show_zero_line = true;
    return true;
}

bool BuildMTM(const formula::FnCtx& ctx, const std::vector<float>& p, Result& out) {
    const formula::ind::MTMResult mtm = formula::ind::CalcMTM(ctx, p[0], p[1]);
    AddLine(out, mtm.mtm.v, kYellow);
    AddLine(out, mtm.ma.v,  kCyan);
    out.title = L"MTM(" + FmtParam(p[0]) + L"," + FmtParam(p[1]) + L")";
    out.show_zero_line = true;
    return true;
}

} // namespace

int Count() { return kEntryCount; }

const Entry& At(int index) {
    if (index < 0 || index >= kEntryCount) return kEntries[0];
    return kEntries[index];
}

int FindByCode(const std::wstring& text) {
    const std::wstring upper = Upper(text);
    for (int i = 0; i < kEntryCount; ++i) {
        if (upper == kEntries[i].code) return i;
    }
    return -1;
}

std::vector<int> Search(const std::wstring& text) {
    std::vector<int> matched;
    const std::wstring upper = Upper(text);
    for (int i = 0; i < kEntryCount; ++i) {
        const std::wstring code = Upper(kEntries[i].code);
        if (upper.empty() || code.find(upper) != std::wstring::npos)
            matched.push_back(i);
    }
    return matched;
}

std::vector<ParamSpec> ParamSchema(int index) {
    std::vector<ParamSpec> storage;
    SchemaOf(index, storage);
    return storage;
}

bool ParamCountEditable(int index) {
    // MA(0) / EMA(1) / VOL(3)：本质都是"N 条均线"，条数由用户增删
    return index == 0 || index == 1 || index == 3;
}

int ParamMaxCount(int index) {
    if (!ParamCountEditable(index)) return (int)ParamSchema(index).size();
    return 10;                       // 均线最多 10 根
}

ParamSpec ParamSpecAt(int index, int i) {
    static const wchar_t* kNames[] = { L"M1", L"M2", L"M3", L"M4",  L"M5",
                                       L"M6", L"M7", L"M8", L"M9", L"M10" };
    std::vector<ParamSpec> schema;
    SchemaOf(index, schema);
    if (schema.empty()) return ParamSpec{ L"", 0.f, 0.f, 0.f, 0.f };
    if (i >= 0 && i < (int)schema.size()) return schema[(size_t)i];
    // 超出静态定义的部分（用户新增的均线）：按模板生成名称与取值范围
    const ParamSpec& tpl = schema.back();
    const wchar_t* nm = (i >= 0 && i < 10) ? kNames[i] : L"M?";
    return ParamSpec{ nm, tpl.min, tpl.max, tpl.step, tpl.def };
}

std::wstring ParamTitle(int index, const std::vector<float>& params) {
    const Entry& e = At(index);
    std::vector<ParamSpec> schema;
    SchemaOf(index, schema);
    if (schema.empty()) return std::wstring(e.code);
    // 条数以用户当前参数个数为准（MA/EMA/VOL 可增删均线条数）
    const size_t count = params.empty() ? schema.size()
                       : (std::max)(schema.size(), params.size());
    std::wstring s = std::wstring(e.code) + L"(";
    for (size_t i = 0; i < count; ++i) {
        if (i) s += L",";
        s += (i < params.size()) ? FmtParam(params[i]) : FmtParam(schema[i].def);
    }
    s += L")";
    return s;
}

bool Build(int index, const formula::FnCtx& ctx, const std::vector<float>& params,
          Result& out) {
    out = Result{};
    if (ctx.n <= 0 || ctx.bars == nullptr) return false;

    switch (index) {
        case 0:  return BuildMA(ctx, params, out);
        case 1:  return BuildEMA(ctx, params, out);
        case 2:  return BuildBOLL(ctx, params, out);
        case 3:  return BuildVOL(ctx, params, out);
        case 4:  return BuildMACD(ctx, params, out);
        case 5:  return BuildKDJ(ctx, params, out);
        case 6:  return BuildRSI(ctx, params, out);
        case 7:  return BuildDMI(ctx, params, out);
        case 8:  return BuildCCI(ctx, params, out);
        case 9:  return BuildWR(ctx, params, out);
        case 10: return BuildBIAS(ctx, params, out);
        case 11: return BuildOBV(ctx, params, out);
        case 12: return BuildTRIX(ctx, params, out);
        case 13: return BuildPSY(ctx, params, out);
        case 14: return BuildATR(ctx, params, out);
        case 15: return BuildROC(ctx, params, out);
        case 16: return BuildMTM(ctx, params, out);
        default: return false;
    }
}

} // namespace indicator_catalog
