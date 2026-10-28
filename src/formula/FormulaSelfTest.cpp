// P0/P1 自测（console）：验证核心 86 个函数的关键行为
#include <cstdio>
#include <cmath>
#include <vector>
#include "Formula.h"
#include "DrawFunctions.h"
#include "DrawCommand.h"
#include "Renderer.h"
#include "IndicatorCatalog.h"

using namespace formula;

static int g_fail  = 0;
static int g_total = 0;

static void Check(const char* name, float got, float expect, float tol = 1e-4f) {
    ++g_total;
    bool ok;
    if (std::isnan(expect))      ok = std::isnan(got);
    else if (std::isnan(got))    ok = false;
    else                         ok = std::fabs(got - expect) <= tol;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %-30s got=%.6f expect=%.6f\n", name, got, expect); }
    else                   std::printf("  [ ok ] %-30s %.4f\n", name, got);
}

// 逐点比较：NaN 位置必须一致，数值差 <= tol
static void CheckSeries(const char* name, const std::vector<float>& fast,
                        const std::vector<float>& ref, float tol = 1e-3f) {
    ++g_total;
    const int n = (int)(fast.size() < ref.size() ? fast.size() : ref.size());
    int bad_at = -1;
    float max_diff = 0.f;
    for (int i = 0; i < n; ++i) {
        const bool fast_valid = !std::isnan(fast[(size_t)i]);
        const bool ref_valid  = !std::isnan(ref[(size_t)i]);
        if (fast_valid != ref_valid) { bad_at = i; break; }
        if (!fast_valid) continue;
        const float diff = std::fabs(fast[(size_t)i] - ref[(size_t)i]);
        if (diff > max_diff) max_diff = diff;
    }
    if (bad_at >= 0 || max_diff > tol) {
        ++g_fail;
        std::printf("  [FAIL] %-30s 首个不一致位置=%d max_diff=%.6f\n", name, bad_at, max_diff);
    } else {
        std::printf("  [ ok ] %-30s max_diff=%.6f\n", name, max_diff);
    }
}

int main() {
    // 构造 20 根：close = 1..20，high = close+1，low = close-1
    KLineSeries bars;
    for (int i = 0; i < 20; ++i) {
        Bar b;
        b.time  = 20240101LL + i;
        b.open  = (float)(i + 1) - 0.5f;
        b.close = (float)(i + 1);
        b.high  = (float)(i + 1) + 1.f;
        b.low   = (float)(i + 1) - 1.f;
        b.volume = 100.f;
        bars.push_back(b);
    }
    FnCtx ctx{ &bars, (int)bars.size() };

    Series close, high, low;
    close.Alloc(ctx.n); high.Alloc(ctx.n); low.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) {
        close[i] = ctx.Close(i);
        high[i]  = ctx.High(i);
        low[i]   = ctx.Low(i);
    }
    std::vector<float> out((size_t)ctx.n);

    std::printf("== 均线 ==\n");
    Arg ma3[2] = { Arg::S(&close), Arg::C(3.f) };
    ma::MA(ctx, ma3, 2, out.data(), ctx.n);
    Check("MA(C,3)[0]=NaN", out[0], NaNf());
    Check("MA(C,3)[2]=2", out[2], 2.f);
    ma::EMA(ctx, ma3, 2, out.data(), ctx.n);
    Check("EMA(C,3)[0]=1", out[0], 1.f);

    std::printf("== 引用 ==\n");
    Arg r1[2] = { Arg::S(&close), Arg::C(1.f) };
    ref::REF(ctx, r1, 2, out.data(), ctx.n);
    Check("REF(C,1)[0]=NaN", out[0], NaNf());
    Check("REF(C,1)[1]=1", out[1], 1.f);

    std::printf("== 极值/统计 ==\n");
    Arg h3[2] = { Arg::S(&high), Arg::C(3.f) };
    stats::HHV(ctx, h3, 2, out.data(), ctx.n);
    Check("HHV(H,3)[2]=4", out[2], 4.f);
    Arg l3[2] = { Arg::S(&low), Arg::C(3.f) };
    stats::LLV(ctx, l3, 2, out.data(), ctx.n);
    Check("LLV(L,3)[2]=0", out[2], 0.f);
    stats::HHVBARS(ctx, h3, 2, out.data(), ctx.n);
    Check("HHVBARS(H,3)[2]=0", out[2], 0.f);
    Arg st[2] = { Arg::S(&close), Arg::C(3.f) };
    stats::STD(ctx, st, 2, out.data(), ctx.n);
    Check("STD(C,3)[2]=1", out[2], 1.f);
    stats::VAR(ctx, st, 2, out.data(), ctx.n);
    Check("VAR(C,3)[2]=1", out[2], 1.f);

    std::printf("== 逻辑/条件 ==\n");
    Series cond; cond.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) cond[i] = (ctx.Close(i) > 2.f) ? 1.f : 0.f;

    Arg s3[2] = { Arg::S(&close), Arg::C(3.f) };
    logic::SUM(ctx, s3, 2, out.data(), ctx.n);
    Check("SUM(C,3)[2]=6", out[2], 6.f);

    Arg c3[2] = { Arg::S(&cond), Arg::C(3.f) };
    logic::COUNT(ctx, c3, 2, out.data(), ctx.n);
    Check("COUNT(C>2,3)[3]=2", out[3], 2.f);

    // CROSS
    Series sa, sb;
    sa.Alloc(ctx.n); sb.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) { sa[i] = (i < 10) ? 0.f : 1.f; sb[i] = 0.5f; }
    Arg cr[2] = { Arg::S(&sa), Arg::S(&sb) };
    logic::CROSS(ctx, cr, 2, out.data(), ctx.n);
    Check("CROSS[9]=0", out[9], 0.f);
    Check("CROSS[10]=1", out[10], 1.f);

    // IF
    Series si; si.Alloc(ctx.n);
    for (int i = 0; i < ctx.n; ++i) si[i] = (float)i;
    Arg iff[3] = { Arg::S(&cond), Arg::S(&si), Arg::C(-1.f) };
    logic::IF_(ctx, iff, 3, out.data(), ctx.n);
    Check("IF(C>2,i,-1)[0]=-1", out[0], -1.f);
    Check("IF(C>2,i,-1)[3]=3", out[3], 3.f);

    // FILTER：i=2 首次成立 => out[2]=1，之后 2 根屏蔽
    Arg fl[2] = { Arg::S(&cond), Arg::C(3.f) };
    logic::FILTER(ctx, fl, 2, out.data(), ctx.n);
    Check("FILTER[2]=1", out[2], 1.f);
    Check("FILTER[3]=0", out[3], 0.f);

    // MAX / MIN
    Arg mm[2] = { Arg::S(&close), Arg::C(10.f) };
    logic::MAX_(ctx, mm, 2, out.data(), ctx.n);
    Check("MAX(C,10)[0]=10", out[0], 10.f);
    logic::MIN_(ctx, mm, 2, out.data(), ctx.n);
    Check("MIN(C,10)[19]=10", out[19], 10.f);

    // BARSLAST
    Arg bl[1] = { Arg::S(&cond) };
    ref::BARSLAST(ctx, bl, 1, out.data(), ctx.n);
    Check("BARSLAST(C>2)[2]=0", out[2], 0.f);

    std::printf("== 数学 ==\n");
    Arg nx[1] = { Arg::C(-3.7f) };
    math::ABS(ctx, nx, 1, out.data(), ctx.n);
    Check("ABS(-3.7)=3.7", out[0], 3.7f);
    math::INTPART(ctx, nx, 1, out.data(), ctx.n);
    Check("INTPART(-3.7)=-3", out[0], -3.f);
    math::ROUND(ctx, nx, 1, out.data(), ctx.n);
    Check("ROUND(-3.7)=-4", out[0], -4.f);

    std::printf("== P2 指标（单遍融合 vs 原实现交叉验证）==\n");
    {
        // 长序列：给预热期较长的指标（EMV/WVAD/CR 需要 2×N 根）用
        // 带波动，避免单调行情让 BR/CR 的分母恒为 0（那是数据退化，不是实现问题）
        KLineSeries bars_long;
        for (int i = 0; i < 60; ++i) {
            const float wave = 30.f + 8.f * std::sin((float)i * 0.4f);
            Bar bar;
            bar.time   = 20240101LL + i;
            bar.open   = wave - 0.5f;
            bar.close  = wave;
            bar.high   = wave + 1.f;
            bar.low    = wave - 1.f;
            bar.volume = 100.f + (float)(i % 7) * 10.f;
            bars_long.push_back(bar);
        }
        const FnCtx ctx_long{ &bars_long, (int)bars_long.size() };

        // MACD
        const indicator::MACDResult ref_macd = indicator::CalcMACD(bars, 12, 26, 9);
        const ind::MACDResult      fast_macd = ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
        CheckSeries("MACD.DIF", fast_macd.dif.v, ref_macd.dif);
        CheckSeries("MACD.DEA", fast_macd.dea.v, ref_macd.dea);
        CheckSeries("MACD.BAR", fast_macd.bar.v, ref_macd.macd);

        // KDJ
        const indicator::KDJResult ref_kdj = indicator::CalcKDJ(bars, 9, 3, 3);
        const ind::KDJResult      fast_kdj = ind::CalcKDJ(ctx, 9.f, 3.f, 3.f);
        CheckSeries("KDJ.K", fast_kdj.k.v, ref_kdj.k);
        CheckSeries("KDJ.D", fast_kdj.d.v, ref_kdj.d);
        CheckSeries("KDJ.J", fast_kdj.j.v, ref_kdj.j);

        // BOLL
        const indicator::BOLLResult ref_boll = indicator::CalcBOLL(bars, 20, 2.f);
        const ind::BOLLResult      fast_boll = ind::CalcBOLL(ctx, 20.f, 2.f);
        CheckSeries("BOLL.UP",  fast_boll.up.v,  ref_boll.upper);
        CheckSeries("BOLL.MID", fast_boll.mid.v, ref_boll.mid);
        CheckSeries("BOLL.DN",  fast_boll.dn.v,  ref_boll.lower);

        // RSI
        const std::vector<float> ref_rsi = indicator::RSI(bars, 14);
        const Series             fast_rsi = ind::RSI(ctx, 14.f);
        CheckSeries("RSI", fast_rsi.v, ref_rsi);

        // DMI / ATR / WR / 其他：结构性断言
        const ind::DMIResult dmi = ind::CalcDMI(ctx, 14.f, 6.f);
        Check("DMI.PDI[13] 在0~100", (dmi.pdi[13] >= 0.f && dmi.pdi[13] <= 100.f) ? 1.f : 0.f, 1.f);
        Check("DMI.MDI[13] 在0~100", (dmi.mdi[13] >= 0.f && dmi.mdi[13] <= 100.f) ? 1.f : 0.f, 1.f);
        Check("DMI.PDI[12] 预热NaN", dmi.pdi[12], NaNf());
        Check("DMI.ADX[19] 有效", IsValid(dmi.adx[19]) ? 1.f : 0.f, 1.f);

        const Series atr = ind::ATR(ctx, 14.f);
        Check("ATR[12] 预热NaN", atr[12], NaNf());
        Check("ATR[13]=2", atr[13], 2.f);          // high-low = 2，无缺口
        Check("ATR[19]=2", atr[19], 2.f);

        const Series wr = ind::WR(ctx, 10.f);
        Check("WR[19] 在0~100", (wr[19] >= 0.f && wr[19] <= 100.f) ? 1.f : 0.f, 1.f);

        const Series bias = ind::BIAS(ctx, 6.f);
        Check("BIAS[19]>0", (bias[19] > 0.f) ? 1.f : 0.f, 1.f);

        const Series obv = ind::OBV(ctx);
        Check("OBV[19]=1900", obv[19], 1900.f);    // 19 根全涨 × 成交量 100

        const ind::MTMResult mtm = ind::CalcMTM(ctx, 12.f, 6.f);
        Check("MTM[12]=12", mtm.mtm[12], 12.f);
        Check("MTM[11] 预热NaN", mtm.mtm[11], NaNf());
        Check("MTM.MA[17] 有效", IsValid(mtm.ma[17]) ? 1.f : 0.f, 1.f);

        const ind::ROCResult roc = ind::CalcROC(ctx, 12.f, 6.f);
        Check("ROC[12]=1200", roc.roc[12], 1200.f);   // (13-1)/1*100

        const ind::PSYResult psy = ind::CalcPSY(ctx, 12.f, 6.f);
        Check("PSY[12]=100", psy.psy[12], 100.f);

        const ind::TRIXResult trix = ind::CalcTRIX(ctx, 12.f, 9.f);
        Check("TRIX[19] 有效", IsValid(trix.trix[19]) ? 1.f : 0.f, 1.f);

        // BRAR：用带波动的长序列（单调行情下 BR 分母恒为 0）
        const ind::BRARResult brar = ind::CalcBRAR(ctx_long, 26.f);
        Check("AR[59] 有效", IsValid(brar.ar[59]) ? 1.f : 0.f, 1.f);
        Check("BR[59] 有效", IsValid(brar.br[59]) ? 1.f : 0.f, 1.f);
        Check("BR[24] 预热NaN", brar.br[24], NaNf());

        // 长序列指标
        const Series wvad = ind::WVAD(ctx_long, 24.f);
        Check("WVAD[59] 有效", IsValid(wvad[59]) ? 1.f : 0.f, 1.f);
        Check("WVAD[22] 预热NaN", wvad[22], NaNf());

        const Series emv = ind::EMV(ctx_long, 14.f);
        Check("EMV[59] 有效", IsValid(emv[59]) ? 1.f : 0.f, 1.f);

        const Series cr_long = ind::CR(ctx_long, 26.f);
        Check("CR[59] 有效", IsValid(cr_long[59]) ? 1.f : 0.f, 1.f);
        Check("CR[24] 预热NaN", cr_long[24], NaNf());

        const ind::DMIResult dmi_long = ind::CalcDMI(ctx_long, 14.f, 6.f);
        Check("DMI.ADXR[59] 有效", IsValid(dmi_long.adxr[59]) ? 1.f : 0.f, 1.f);

        const Series cci = ind::CCI(ctx, 14.f);
        Check("CCI[19] 有效", IsValid(cci[19]) ? 1.f : 0.f, 1.f);
    }

    std::printf("== P3 绘图函数（产出 DrawCommand 而非 Series）==\n");
    {
        Check("DrawRegistrySize=3", (float)drawfn::DrawRegistrySize(), 3.f);
        Check("LookupDraw(STICKLINE)!=null", drawfn::LookupDraw("STICKLINE") ? 1.f : 0.f, 1.f);
        Check("LookupDraw(DRAWTEXT)!=null",  drawfn::LookupDraw("DRAWTEXT")  ? 1.f : 0.f, 1.f);
        Check("LookupDraw(DRAWICON)!=null",  drawfn::LookupDraw("DRAWICON")  ? 1.f : 0.f, 1.f);
        Check("LookupDraw(NOTEXIST)=null",   drawfn::LookupDraw("NOTEXIST")  ? 1.f : 0.f, 0.f);

        // 条件：i >= 10 成立
        Series flag;
        flag.Alloc(ctx.n);
        for (int i = 0; i < ctx.n; ++i) flag[i] = (i >= 10) ? 1.f : 0.f;

        std::vector<std::vector<uint8_t>> mask_scratch;
        std::vector<std::vector<float>>   float_scratch;

        drawfn::DrawArgs args;
        args.fn            = &ctx;
        args.pane          = 0;
        args.z             = drawcmd::Z_OVERLAY;
        args.color         = D2D1::ColorF(D2D1::ColorF::Gold);
        args.label         = L"B";
        args.mask_scratch  = &mask_scratch;
        args.float_scratch = &float_scratch;

        // ---- STICKLINE(cond, close, 0, 8, 0) ----
        std::vector<drawcmd::DrawCommand> stick_commands;
        Arg stick_args[5] = { Arg::S(&flag), Arg::S(&close), Arg::C(0.f), Arg::C(8.f), Arg::C(0.f) };
        drawfn::LookupDraw("STICKLINE")->emit(args, stick_args, 5, stick_commands);

        Check("STICKLINE 产出 1 条指令", (float)stick_commands.size(), 1.f);
        if (!stick_commands.empty()) {
            const drawcmd::DrawCommand& command = stick_commands[0];
            Check("STICKLINE prim=BarV", (float)(command.prim == drawcmd::Prim::BarV), 1.f);
            Check("STICKLINE mask[9]=0（条件前）", (float)command.mask[9], 0.f);
            Check("STICKLINE mask[10]=1（条件后）", (float)command.mask[10], 1.f);
            Check("STICKLINE bar_ratio=0.8", command.style.bar_ratio, 0.8f);
            Check("STICKLINE hollow=0（实心）", command.style.hollow ? 1.f : 0.f, 0.f);
            Check("STICKLINE 序列零拷贝", (command.values.y1 == close.v.data()) ? 1.f : 0.f, 1.f);
            Check("STICKLINE 常量已物化", command.values.y2 ? 1.f : 0.f, 1.f);
        }

        // ---- STICKLINE 空心（EMPTY=1）----
        std::vector<drawcmd::DrawCommand> hollow_commands;
        Arg hollow_args[5] = { Arg::S(&flag), Arg::S(&close), Arg::C(0.f), Arg::C(3.f), Arg::C(1.f) };
        drawfn::LookupDraw("STICKLINE")->emit(args, hollow_args, 5, hollow_commands);
        Check("STICKLINE EMPTY=1 空心", hollow_commands.empty() ? 0.f : (hollow_commands[0].style.hollow ? 1.f : 0.f), 1.f);
        Check("STICKLINE WIDTH=3 → ratio 0.3", hollow_commands.empty() ? -1.f : hollow_commands[0].style.bar_ratio, 0.3f);

        // ---- DRAWTEXT(cond, close, "B") ----
        std::vector<drawcmd::DrawCommand> text_commands;
        Arg text_args[2] = { Arg::S(&flag), Arg::S(&close) };
        drawfn::LookupDraw("DRAWTEXT")->emit(args, text_args, 2, text_commands);
        Check("DRAWTEXT 产出 1 条指令", (float)text_commands.size(), 1.f);
        if (!text_commands.empty()) {
            const drawcmd::DrawCommand& command = text_commands[0];
            Check("DRAWTEXT prim=TextXY", (float)(command.prim == drawcmd::Prim::TextXY), 1.f);
            Check("DRAWTEXT 文案来自 label", (command.text != nullptr && std::wcscmp(command.text, L"B") == 0) ? 1.f : 0.f, 1.f);
            Check("DRAWTEXT 相对偏移 -14", command.text_y, -14.f);
        }

        // ---- DRAWICON(cond, close, 2) ----
        std::vector<drawcmd::DrawCommand> icon_commands;
        Arg icon_args[3] = { Arg::S(&flag), Arg::S(&close), Arg::C(2.f) };
        drawfn::LookupDraw("DRAWICON")->emit(args, icon_args, 3, icon_commands);
        Check("DRAWICON 产出 1 条指令", (float)icon_commands.size(), 1.f);
        if (!icon_commands.empty()) {
            Check("DRAWICON prim=Dot", (float)(icon_commands[0].prim == drawcmd::Prim::Dot), 1.f);
            Check("DRAWICON TYPE=2 → radius 4.5", icon_commands[0].style.radius, 4.5f);
        }

        // ---- 执行器冒烟测试（未初始化的 Renderer 所有原语空转，只验逻辑不崩）----
        drawcmd::PaneMapping panes[1];
        panes[0].x_origin    = 0.f;
        panes[0].bar_spacing = 8.f;
        panes[0].top         = 0.f;
        panes[0].bottom      = 200.f;
        panes[0].vmin        = 0.f;
        panes[0].vmax        = 25.f;
        panes[0].view        = nullptr;

        Renderer noop_renderer;
        std::vector<drawcmd::DrawCommand> all_commands;
        all_commands.insert(all_commands.end(), stick_commands.begin(), stick_commands.end());
        all_commands.insert(all_commands.end(), text_commands.begin(), text_commands.end());
        all_commands.insert(all_commands.end(), icon_commands.begin(), icon_commands.end());
        drawcmd::Execute(noop_renderer, all_commands, panes, 1, 0, ctx.n - 1);
        Check("Execute 空目标不崩", 1.f, 1.f);
    }

    std::printf("== 指标目录（键盘精灵数据源）==\n");
    {
        // 指标目录会继续加指标，所以这里的数量断言一律用 Count() 作基准，
        // 不再写死数字（写死 17 的老版本在目录扩到 20 个之后就偷偷失效了）。
        const int kTotal = indicator_catalog::Count();
        int findable = 0;
        for (int i = 0; i < kTotal; ++i) {
            if (indicator_catalog::FindByCode(indicator_catalog::At(i).code) == i) ++findable;
        }
        Check("全部指标都能按 code 反查到自己", (float)findable, (float)kTotal);
        Check("FindByCode(MA) 有效（忽略大小写）",
              (float)(indicator_catalog::FindByCode(L"ma") == indicator_catalog::FindByCode(L"MA")), 1.f);
        Check("FindByCode(NOPE)=-1", (float)indicator_catalog::FindByCode(L"NOPE"), -1.f);

        // 模糊匹配：MA → MA / EMA / MACD（包含匹配，和通达信一样是"越打越窄"）
        Check("Search(MA) 命中 >=3 个",
              (float)(indicator_catalog::Search(L"MA").size() >= 3), 1.f);
        Check("Search(MAC) 命中 1 个", (float)indicator_catalog::Search(L"MAC").size(), 1.f);
        Check("Search(KDJ) 命中 1 个", (float)indicator_catalog::Search(L"KDJ").size(), 1.f);

        Check("MA 是主图叠加", (float)(indicator_catalog::At(0).placement ==
                                      indicator_catalog::Placement::MainOverlay), 1.f);
        Check("KDJ 是子图",
              (float)(indicator_catalog::At(indicator_catalog::FindByCode(L"KDJ")).placement ==
                      indicator_catalog::Placement::SubPane), 1.f);

        // 逐个构建：全部指标都要能算出线且有标题
        // BuildEnv 只有 HSL 用得上（它要拿标的代码查逐日流通股本）；这里没有标的，
        // HSL 会整列 NaN 但仍然能"构建成功"，符合本项检查的语义。
        static const indicator_catalog::BuildEnv kNoSymbol{};
        const Frame frame = BuildFrame(bars);
        int built = 0;
        for (int i = 0; i < kTotal; ++i) {
            indicator_catalog::Result single;
            if (indicator_catalog::Build(i, frame, indicator_catalog::DefaultParams(i),
                                         kNoSymbol, single) &&
                !single.lines.empty() && !single.title.empty() &&
                single.lines.size() == single.colors.size() &&
                single.lines.size() == single.styles.size())
                ++built;
        }
        Check("所有指标都可构建（含 HSL，无标的时为 NaN 列）", (float)built, (float)kTotal);

        indicator_catalog::Result result;
        Check("Build(MA) 成功", indicator_catalog::Build(indicator_catalog::FindByCode(L"MA"), frame,
                                         indicator_catalog::DefaultParams(indicator_catalog::FindByCode(L"MA")),
                                         kNoSymbol, result) ? 1.f : 0.f, 1.f);
        // MA 默认周期是 5/10/20/30/60（与 VOL/HSL 的 periods 同款），所以是 5 条线
        Check("MA 五条线（默认 5/10/20/30/60）", (float)result.lines.size(), 5.f);
        Check("MA 末端有值", IsValid(result.lines[0][19]) ? 1.f : 0.f, 1.f);

        indicator_catalog::Build(indicator_catalog::FindByCode(L"MACD"), frame,
                                     indicator_catalog::DefaultParams(indicator_catalog::FindByCode(L"MACD")),
                                     kNoSymbol, result);   // MACD
        // 列序是 DIF / DEA / MACD：柱在最后。绘制时柱先画、线后画（commit 3f0713d），
        // 所以这里断言"末条是柱"，不是"首条是柱"（那是加 DIF/DEA 之前的布局）。
        Check("MACD 末条是柱（按正负取色）",
              (float)(!result.styles.empty() &&
                      result.styles.back() == indicator_catalog::LineStyle::BarBySign), 1.f);
        Check("MACD 画 0 轴", result.show_zero_line ? 1.f : 0.f, 1.f);

        indicator_catalog::Build(indicator_catalog::FindByCode(L"VOL"), frame,
                                     indicator_catalog::DefaultParams(indicator_catalog::FindByCode(L"VOL")),
                                     kNoSymbol, result);   // VOL
        Check("VOL 量程从 0 起", result.from_zero ? 1.f : 0.f, 1.f);
        Check("VOL 按涨跌取色",
              (float)(result.styles[0] == indicator_catalog::LineStyle::BarByUpDown), 1.f);

        indicator_catalog::Build(indicator_catalog::FindByCode(L"RSI"), frame,
                                     indicator_catalog::DefaultParams(indicator_catalog::FindByCode(L"RSI")),
                                     kNoSymbol, result);   // RSI
        Check("RSI 固定量程 0~100",
              (result.fixed_range && result.range_max == 100.f) ? 1.f : 0.f, 1.f);
    }

    std::printf("== 注册表 ==\n");
    Check("RegistrySize=118", (float)RegistrySize(), 118.f);
    Check("Lookup(MA)!=null", Lookup("MA") ? 1.f : 0.f, 1.f);
    Check("Lookup(NOTEXIST)=null", Lookup("NOTEXIST") ? 1.f : 0.f, 0.f);

    std::printf("== 指标走注册表路径 ==\n");
    {
        const FnEntry* macd_entry = Lookup("MACD_BAR");
        Check("Lookup(MACD_BAR)!=null", macd_entry ? 1.f : 0.f, 1.f);
        if (macd_entry) {
            std::vector<float> via_reg((size_t)ctx.n, NaNf());
            macd_entry->impl(ctx, nullptr, 0, via_reg.data(), ctx.n);
            const ind::MACDResult direct = ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
            CheckSeries("MACD_BAR 注册==直调", via_reg, direct.bar.v);
        }

        const FnEntry* boll_entry = Lookup("BOLL_UP");
        Check("Lookup(BOLL_UP)!=null", boll_entry ? 1.f : 0.f, 1.f);
        if (boll_entry) {
            std::vector<float> via_reg((size_t)ctx.n, NaNf());
            boll_entry->impl(ctx, nullptr, 0, via_reg.data(), ctx.n);
            const ind::BOLLResult boll_direct = ind::CalcBOLL(ctx, 20.f, 2.f);
            Check("BOLL_UP[19]>BOLL_MID[19]",
                  (via_reg[19] > boll_direct.mid[19]) ? 1.f : 0.f, 1.f);
        }
    }

    std::printf("\n==== %d / %d passed, %d failed ====\n",
                g_total - g_fail, g_total, g_fail);
    return g_fail == 0 ? 0 : 1;
}
