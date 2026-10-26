#include "IndicatorCatalog.h"
#include <algorithm>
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

// ---------------- 目录表 ----------------
const Entry kEntries[] = {
    { L"MA",   L"均线 MA(5,10,20)",       Placement::MainOverlay },
    { L"EMA",  L"指数均线 EMA(12,26)",    Placement::MainOverlay },
    { L"BOLL", L"布林带 BOLL(20,2)",      Placement::MainOverlay },
    { L"VOL",  L"成交量 VOL",             Placement::SubPane },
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

std::wstring Upper(const std::wstring& text) {
    std::wstring result = text;
    for (wchar_t& ch : result) ch = (wchar_t)std::towupper(ch);
    return result;
}

// ---------------- 各指标的计算 ----------------
bool BuildMA(const formula::FnCtx& ctx, Result& out) {
    const formula::Series close = MakeSeries(ctx, 'C');
    std::vector<float> line;
    RunMA(ctx, close, 5, line);  AddLine(out, line, kYellow);
    RunMA(ctx, close, 10, line); AddLine(out, line, kCyan);
    RunMA(ctx, close, 20, line); AddLine(out, line, kPurple);
    out.title = L"MA(5,10,20)";
    return true;
}

bool BuildEMA(const formula::FnCtx& ctx, Result& out) {
    const formula::Series close = MakeSeries(ctx, 'C');
    std::vector<float> line;
    RunEMA(ctx, close, 12, line); AddLine(out, line, kYellow);
    RunEMA(ctx, close, 26, line); AddLine(out, line, kCyan);
    out.title = L"EMA(12,26)";
    return true;
}

bool BuildBOLL(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::BOLLResult boll = formula::ind::CalcBOLL(ctx, 20.f, 2.f);
    AddLine(out, boll.up.v,  kOrange);
    AddLine(out, boll.mid.v, kWhite);
    AddLine(out, boll.dn.v,  kOrange);
    out.title = L"BOLL(20,2)";
    return true;
}

bool BuildVOL(const formula::FnCtx& ctx, Result& out) {
    const formula::Series volume = MakeSeries(ctx, 'V');
    AddLine(out, volume.v, kCyan, LineStyle::BarByUpDown);
    out.title = L"VOL";
    out.from_zero = true;          // 量程从 0 起
    out.baseline = 0.f;
    return true;
}

bool BuildMACD(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::MACDResult macd = formula::ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
    AddLine(out, macd.bar.v, kRed, LineStyle::BarBySign);   // 先画柱
    AddLine(out, macd.dif.v, kYellow);
    AddLine(out, macd.dea.v, kCyan);
    out.title = L"MACD(12,26,9)";
    out.baseline = 0.f;
    out.show_zero_line = true;
    return true;
}

bool BuildKDJ(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::KDJResult kdj = formula::ind::CalcKDJ(ctx, 9.f, 3.f, 3.f);
    AddLine(out, kdj.k.v, kYellow);
    AddLine(out, kdj.d.v, kCyan);
    AddLine(out, kdj.j.v, kPurple);
    out.title = L"KDJ(9,3,3)";
    return true;
}

bool BuildRSI(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::RSI(ctx, 6.f).v,  kYellow);
    AddLine(out, formula::ind::RSI(ctx, 12.f).v, kCyan);
    AddLine(out, formula::ind::RSI(ctx, 24.f).v, kPurple);
    out.title = L"RSI(6,12,24)";
    out.fixed_range = true;        // RSI 天然 0~100
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildDMI(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::DMIResult dmi = formula::ind::CalcDMI(ctx, 14.f, 6.f);
    AddLine(out, dmi.pdi.v,  kYellow);
    AddLine(out, dmi.mdi.v,  kCyan);
    AddLine(out, dmi.adx.v,  kPurple);
    AddLine(out, dmi.adxr.v, kGreen);
    out.title = L"DMI(14,6)";
    return true;
}

bool BuildCCI(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::CCI(ctx, 14.f).v, kYellow);
    out.title = L"CCI(14)";
    out.show_zero_line = true;
    return true;
}

bool BuildWR(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::WR(ctx, 10.f).v, kCyan);
    out.title = L"WR(10)";
    out.fixed_range = true;        // WR 天然 0~100
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildBIAS(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::BIAS(ctx, 6.f).v,  kYellow);
    AddLine(out, formula::ind::BIAS(ctx, 12.f).v, kCyan);
    AddLine(out, formula::ind::BIAS(ctx, 24.f).v, kPurple);
    out.title = L"BIAS(6,12,24)";
    out.show_zero_line = true;
    return true;
}

bool BuildOBV(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::OBV(ctx).v, kYellow);
    out.title = L"OBV";
    return true;
}

bool BuildTRIX(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::TRIXResult trix = formula::ind::CalcTRIX(ctx, 12.f, 9.f);
    AddLine(out, trix.trix.v, kYellow);
    AddLine(out, trix.ma.v,   kCyan);
    out.title = L"TRIX(12,9)";
    out.show_zero_line = true;
    return true;
}

bool BuildPSY(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::PSYResult psy = formula::ind::CalcPSY(ctx, 12.f, 6.f);
    AddLine(out, psy.psy.v, kYellow);
    AddLine(out, psy.ma.v,  kCyan);
    out.title = L"PSY(12,6)";
    out.fixed_range = true;
    out.range_min = 0.f;
    out.range_max = 100.f;
    return true;
}

bool BuildATR(const formula::FnCtx& ctx, Result& out) {
    AddLine(out, formula::ind::ATR(ctx, 14.f).v, kOrange);
    out.title = L"ATR(14)";
    out.from_zero = true;
    return true;
}

bool BuildROC(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::ROCResult roc = formula::ind::CalcROC(ctx, 12.f, 6.f);
    AddLine(out, roc.roc.v, kYellow);
    AddLine(out, roc.ma.v,  kCyan);
    out.title = L"ROC(12,6)";
    out.show_zero_line = true;
    return true;
}

bool BuildMTM(const formula::FnCtx& ctx, Result& out) {
    const formula::ind::MTMResult mtm = formula::ind::CalcMTM(ctx, 12.f, 6.f);
    AddLine(out, mtm.mtm.v, kYellow);
    AddLine(out, mtm.ma.v,  kCyan);
    out.title = L"MTM(12,6)";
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

bool Build(int index, const formula::FnCtx& ctx, Result& out) {
    out = Result{};
    if (ctx.n <= 0 || ctx.bars == nullptr) return false;

    switch (index) {
        case 0:  return BuildMA(ctx, out);
        case 1:  return BuildEMA(ctx, out);
        case 2:  return BuildBOLL(ctx, out);
        case 3:  return BuildVOL(ctx, out);
        case 4:  return BuildMACD(ctx, out);
        case 5:  return BuildKDJ(ctx, out);
        case 6:  return BuildRSI(ctx, out);
        case 7:  return BuildDMI(ctx, out);
        case 8:  return BuildCCI(ctx, out);
        case 9:  return BuildWR(ctx, out);
        case 10: return BuildBIAS(ctx, out);
        case 11: return BuildOBV(ctx, out);
        case 12: return BuildTRIX(ctx, out);
        case 13: return BuildPSY(ctx, out);
        case 14: return BuildATR(ctx, out);
        case 15: return BuildROC(ctx, out);
        case 16: return BuildMTM(ctx, out);
        default: return false;
    }
}

} // namespace indicator_catalog
