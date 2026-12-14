#include "IndicatorManager.h"
#include "AppMenu.h"
#include "TdxDayLoader.h"
#include "AdjustFactorStore.h"
#include "SymbolIndex.h"
#include "platform/fs_util.h"
#include "CostDistribution.h"
#include "CapitalStore.h"
#include "formula/host/FormulaHost.h"
#include "chan/chan_manager.h"
#include "kline_agg.h"
#include "min_cache.h"
#include "platform/IWindow.h"
#include "RpsEngine.h"
#include "BacktestController.h"     // 换股/切周期后回测编排
#include "render/BacktestPanes.h"   // 回测副图槽数
#ifdef _WIN32
#include <windows.h>
#endif
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <cstdio>

namespace indicator_manager {

// 主图最多同时叠加的指标组数（超出则挤掉最早的一组）
static constexpr int kMaxOverlays = 4;

namespace {

// 文本是否是"完整"数值：至少含一个数字，且末尾不是小数点 / 正负号。
// 用于把"退格清空到一半"的中间态文本挡在参数之外（"0." "-" "" 都不算完整）。
bool IsCompleteNumberText(const std::wstring& text) {
    if (text.empty()) return false;
    bool has_digit = false;
    for (wchar_t ch : text) {
        if (std::iswdigit((wint_t)ch)) { has_digit = true; break; }
    }
    if (!has_digit) return false;
    const wchar_t tail = text.back();
    return tail != L'.' && tail != L'-' && tail != L'+';
}

} // namespace

void EnsureParams(AppState& state) {
    const int count = indicator_catalog::Count();
    if ((int)state.indicator_params.size() != count) {
        state.indicator_params.assign((size_t)count, indicator_catalog::ParamSet{});
    }
    for (int i = 0; i < count; ++i) {
        const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(i);
        indicator_catalog::ParamSet& current = state.indicator_params[(size_t)i];
        // 槽数与 schema 不一致（首次初始化或 schema 变更）→ 重建为默认值；
        // 槽数一致则原样保留，用户改过的值不丢。
        if (current.slots.size() != schema.size()) {
            current = indicator_catalog::DefaultParams(i);
        }
    }
}

void GenerateFakeData(AppState& state, int count) {
    KLineSeries bars;
    bars.reserve((size_t)count);
    float price = 100.f;
    unsigned seed = 12345u;
    for (int i = 0; i < count; ++i) {
        seed = seed * 1103515245u + 12345u;
        float rnd = (float)((seed >> 16) & 0x7fff) / 32767.f;
        float drift = (rnd - 0.5f) * 4.f;
        Bar b;
        b.time   = 1700000000LL + (int64_t)i * 86400LL;
        b.open   = price;
        b.close  = (price + drift > 1.f) ? price + drift : 1.f;
        b.high   = ((b.open > b.close) ? b.open : b.close) + rnd * 1.5f;
        b.low    = ((b.open < b.close) ? b.open : b.close) - (1.f - rnd) * 1.5f;
        b.volume = 1000.f + rnd * 5000.f;
        bars.push_back(b);
        price = b.close;
    }

    state.daily_bars = bars;   // 兜底数据同样是日线，供周/月/季/年聚合
    kline_agg::Period p;
    KLineSeries shown = kline_agg::PeriodOfIndex(state.period, p)
                            ? kline_agg::Aggregate(bars, p) : bars;
    state.PublishMarketData(std::move(shown));
}

void RebuildIndicator(AppState& state, ActiveIndicator& target, const MarketData& md) {
    target.result = indicator_catalog::Result{};
    target.bar_colors.clear();
    if (target.catalog < 0 || md.frame.close.empty()) return;
    EnsureParams(state);   // 防御：参数表未初始化时按目录补齐默认值

    indicator_catalog::Result result;
    // 上下文：HSL 需要股本；RPS 需要全市场日线根目录。
    indicator_catalog::BuildEnv env;
    env.symbol = state.data_symbol;
    env.vipdoc_root = state.vipdoc_root;

    // RPS 缓存缺失时需全市场重算，后台预热；缓存有效时查询按标的读盘。
    // 预热完成后由窗口轮询 ConsumeJustLoaded() 触发一次重绘（见 main.cpp 绘制回调）。
    if (std::wstring(indicator_catalog::At(target.catalog).code) == L"RPS" &&
        !rps_engine::Engine::Instance().IsLoaded()) {
        rps_engine::Engine::Instance().EnsureLoadedAsync(state.vipdoc_root);
    }

    if (!indicator_catalog::Build(target.catalog, md.frame,
                                  state.indicator_params[(size_t)target.catalog],
                                  env, result)) return;

    // 柱状线的每根取色（按正负 或 按 K 线涨跌）
    target.bar_colors.resize(result.lines.size());
    for (size_t line = 0; line < result.lines.size(); ++line) {
        if (result.styles[line] == indicator_catalog::LineStyle::Line) continue;
        const std::vector<float>& values = result.lines[line];
        std::vector<uint8_t>& masks = target.bar_colors[line];
        masks.resize(values.size());
        for (size_t i = 0; i < values.size(); ++i) {
            bool positive;
            if (result.styles[line] == indicator_catalog::LineStyle::BarBySign) {
                positive = (values[i] >= 0.f);
            } else {
                positive = (i < md.bars.size()) ? (md.bars[i].close >= md.bars[i].open) : true;
            }
            masks[i] = positive ? 1 : 0;
        }
    }
    target.result = std::move(result);
}

void RebuildAllIndicators(AppState& state) {
    auto md = state.LockMarketData();
    if (!md) return;
    for (ActiveIndicator& ov : state.overlays)
        if (ov.catalog >= 0)
            RebuildIndicator(state, ov, *md);
    for (ActiveIndicator& sub : state.sub_panes)
        if (sub.catalog >= 0)
            RebuildIndicator(state, sub, *md);
    RebuildFormula(state);   // 用户公式随指标一起重建（开启且已解析才有效）
}

// 用户公式（DSL）：开启且已解析时，用当前行情重算并映射成绘制层 Result
// （每条公式独立求值，互不干扰；支持多条公式并存）
void RebuildFormula(AppState& state) {
    auto md = state.LockMarketData();
    if (!md || md->frame.close.empty()) return;
    const std::string name = plat::WideToUtf8(symbol_index::NameOf(state.data_symbol));
    for (auto& f : state.formulas) {
        if (f.enabled && f.parsed_ok)
            formula_host::RebuildFormula(f, md->frame, state.data_symbol, name);
    }
}

void RebuildCatalog(AppState& state, int catalog) {
    if (catalog < 0) return;
    auto md = state.LockMarketData();
    if (!md) return;
    for (ActiveIndicator& ov : state.overlays) {
        if (ov.catalog == catalog) {
            RebuildIndicator(state, ov, *md);
            return;
        }
    }
    for (ActiveIndicator& sub : state.sub_panes) {
        if (sub.catalog == catalog) {
            RebuildIndicator(state, sub, *md);
            return;
        }
    }
}

void UpdateIndicators(AppState& state) {
    RebuildAllIndicators(state);
}

// 筹码分布（CYQ）：以**光标所在根**为截止日重算，使筹码峰随光标/日期变动
// （原来只在切股票时算一次最后一根 → 画面被钉死，"不随时间变动"）。
// 取数路径与 HSL 完全一致（frame.date -> YYYYMMDD -> capital_store::FillShares）；
// 股本按 symbol 缓存，挪光标只重算分布、不重查股本。
void RebuildCost(AppState& state) {
    if (!state.cost.enabled) return;
    // 筹码分布只支持日线（基于逐日换手率）；非日线不计算并清空缓存
    if (state.period != AppState::kPeriodDay) {
        state.cost.cache = cost_distribution::CostResult{};
        return;
    }

    const int   want_as_of = state.cursor_index;
    const float vis_lo = state.view().PriceMin();     // 主图可见价格轴：分行分辨率跟随缩放
    const float vis_hi = state.view().PriceMax();

    // 先做无锁缓存判定：鼠标在同一条 K 线上反复移动、视图未变时直接返回（避免每次加锁重算）
    if (want_as_of >= 0 && state.cost.cache.ok &&
        state.cost.cached_symbol == state.data_symbol &&
        state.cost.cached_as_of == want_as_of &&
        state.cost.cached_vis_lo == vis_lo &&
        state.cost.cached_vis_hi == vis_hi) return;

    auto md = state.LockMarketData();
    if (!md || md->frame.close.empty()) return;

    const Frame& frame = md->frame;
    const int nBar = (int)frame.close.size();
    int as_of = state.cursor_index;
    if (as_of < 0 || as_of >= nBar) as_of = nBar - 1;

    // 通达信行为：**第一根 K 线不显示筹码分布**，从第二根开始。
    // 必须显式把缓存作废，否则面板会继续显示挪光标前的结果（陈旧数据）。
    if (as_of < 1) {
        state.cost.cache        = cost_distribution::CostResult{};   // ok=false → 面板不绘制
        state.cost.cached_as_of = as_of;
        return;
    }

    // 缓存命中：同一只票 + 同一个截止根 + 同一段可见价格轴 → 直接复用
    if (state.cost.cache.ok &&
        state.cost.cached_symbol == state.data_symbol &&
        state.cost.cached_as_of == as_of &&
        state.cost.cached_vis_lo == vis_lo &&
        state.cost.cached_vis_hi == vis_hi) return;

    // 股本：换股（或长度不匹配）才重查
    if (state.cost.cached_symbol != state.data_symbol ||
        state.cost.shares.size() != frame.date.size()) {
        std::vector<int64_t> bar_days(frame.date.size(), 0);
        for (size_t i = 0; i < frame.date.size(); ++i) {
            int year = 0, month = 0, day = 0;
            if (std::sscanf(frame.date[i].c_str(), "%d-%d-%d", &year, &month, &day) == 3)
                bar_days[i] = (int64_t)year * 10000 + month * 100 + day;
        }
        capital_store::FillShares(state.data_symbol, bar_days, state.cost.shares);
        state.cost.cached_symbol = state.data_symbol;
        state.cost.cached_as_of  = -1;
        state.cost.cache.ok      = false;      // 换股：上一只票的分布必须作废
    }

    cost_distribution::CostResult result;
    const int pane_px = (int)(state.main_pane.bottom - state.main_pane.top);
    if (state.cost.impl.Build(frame, state.cost.shares, result,
                              as_of, vis_lo, vis_hi, pane_px > 0 ? pane_px : 600)) {
        state.cost.cache         = std::move(result);
        state.cost.cached_as_of  = as_of;
        state.cost.cached_vis_lo = vis_lo;
        state.cost.cached_vis_hi = vis_hi;
    }
}

void LayoutPanes(AppState& state, int w, int h) {
    const float gap    = 4.f;
    const float usable = (float)h - AppState::kAxisBottom;
    int   sub_count = (int)state.sub_panes.size();
    // 用户公式：每条「非主图叠加」公式各占一个子图位（与指标子图共用布局/裁剪/图例）
    for (const auto& f : state.formulas)
        if (f.enabled && !f.placement_main) ++sub_count;
    // 回测：净值 + 回撤两个副图，排在现有副图之后（模块化：槽数由 BacktestPanes 决定）
    sub_count += backtest_panes::ExtraPaneCount(state);

    // 副图权重数组与数量对齐（新增/移除副图时按需扩展或截断，尽量保留已有比例；
    // 权重恒归一化为和=1，这样高度 = sub_total * weight，便于分隔条拖拽只重分配相邻两格）
    if ((int)state.sub_weights.size() != sub_count) {
        std::vector<float> old = std::move(state.sub_weights);
        state.sub_weights.assign((size_t)sub_count, 1.f);
        const int old_n = (int)old.size();
        for (int i = 0; i < sub_count && i < old_n; ++i) state.sub_weights[i] = old[i];
    }
    {   // 归一化，保证权重和=1
        float W = 0.f;
        for (float x : state.sub_weights) W += x;
        if (W <= 0.f) { for (float& x : state.sub_weights) x = 1.f; W = (float)sub_count; }
        for (float& x : state.sub_weights) x /= W;
    }

    // 副图手动量程数组与数量对齐（保留已缩放项，新增项默认未缩放）
    {
        std::vector<float> zmin = std::move(state.sub_zoom_min);
        std::vector<float> zmax = std::move(state.sub_zoom_max);
        std::vector<char>  zed  = std::move(state.sub_zoomed);
        state.sub_zoom_min.assign((size_t)sub_count, 0.f);
        state.sub_zoom_max.assign((size_t)sub_count, 1.f);
        state.sub_zoomed.assign((size_t)sub_count, 0);
        const int old_n = (int)zmin.size();
        for (int i = 0; i < sub_count && i < old_n; ++i) {
            state.sub_zoom_min[i] = zmin[i];
            state.sub_zoom_max[i] = zmax[i];
            state.sub_zoomed[i]  = zed[i];
        }
    }

    float main_frac;
    if (state.main_split_set)      main_frac = state.main_split;
    else if (sub_count == 1)       main_frac = 0.62f;
    else if (sub_count == 2)       main_frac = 0.52f;
    else if (sub_count >= 3)       main_frac = 0.42f;
    else                           main_frac = 1.f;

    state.main_pane.top    = AppState::kTopBand;   // 让出顶部工具栏条带
    state.main_pane.bottom = usable * main_frac;

    state.sub_rects.assign((size_t)sub_count, PaneRect{});
    if (sub_count > 0) {
        const float sub_total = usable - state.main_pane.bottom - gap * (float)sub_count;
        float top = state.main_pane.bottom;
        for (int i = 0; i < sub_count; ++i) {
            const float hh = sub_total * state.sub_weights[(size_t)i];   // 权重和=1 → 直接乘
            state.sub_rects[(size_t)i].top    = top + gap;
            state.sub_rects[(size_t)i].bottom = state.sub_rects[(size_t)i].top + hh;
            top = state.sub_rects[(size_t)i].bottom;
        }
    }
    backtest_panes::AssignSlots(state);   // 登记回测净值/回撤两槽下标

    // 绘图区右界随窗口宽度与筹码开关自适应（修复：不能把筹码区当成"永远预留"的绝对像素）：
    //  - 价格轴始终占最右 kAxisRight(64px)；
    //  - 仅当用户开启筹码分布(CYQ)时，才在价格轴左侧预留筹码面板——宽度按窗口 12% 比例、
    //    夹在 [90, 220] px，整条 K 线/指标绘图窗口左压；关闭筹码时绘图区顶到价格轴，不预留。
    const float axis = AppState::kAxisRight;
    float chip_w  = std::clamp((float)w * 0.12f, 90.f, 220.f);
    float plot_right = (float)w - axis;
    // 筹码面板只在「日线 + 已开启」时占位（非日线不支持筹码，绘图区顶到价格轴）
    if (state.cost.enabled && state.period == AppState::kPeriodDay) {
        plot_right -= chip_w;
        plot_right = std::max(plot_right, axis + 80.f);   // 极端窄窗下保证主图最小绘图区
    }
    state.view().SetPlotRect(0.f, state.main_pane.top, plot_right, state.main_pane.bottom);
}

// 筹码开关改变绘图区右界后：保持可见根数 + 最新一根贴右边缘，重排 K 线。
// 必须在 state.cost.enabled 已更新为「新值」后调用——本函数内部先抓旧绘图区几何
// （此时 view 仍是旧 plot_right），再 LayoutPanes 算出新右界并 Reflow 重排。
// 否则 K 线仍按旧（宽）绘图区排布，切到 CYQ 后最右若干根溢出到筹码面板区被盖住。
void ReflowKeepRightAnchor(AppState& state) {
    const float old_plot_w   = state.view().PlotWidth();
    const float old_bar_w    = state.view().BarWidth();
    const float right_anchor = state.view().XToIndex(state.view().PlotRight());
    const int   visible = (old_bar_w > 1e-6f && old_plot_w > 1e-6f)
                              ? std::max(1, (int)std::round(old_plot_w / old_bar_w))
                              : 0;
    LayoutPanes(state, state.client_w, state.client_h);   // 重算 plot_right（含筹码预留）
    if (visible > 0) state.view().Reflow(visible, right_anchor);
    state.view().RecalcPriceRange();
}

void PrepareView(AppState& state) {
    auto md = state.LockMarketData();
    state.view().SetData(md ? &md->bars : nullptr);
    state.view().SetViewport(state.client_w, state.client_h);
    LayoutPanes(state, state.client_w, state.client_h);
    state.view().ShowLastBars(120);
    state.view().RecalcPriceRange();
    // 光标默认在最新一根（与通达信一致），纵向取主图中间
    const int n = (md ? (int)md->bars.size() : 0);
    state.cursor_index = n - 1;
    state.cursor_y     = state.main_pane.top + (state.main_pane.bottom - state.main_pane.top) * 0.5f;
}

void FitViewToChan(AppState& state) {
    if (!state.chan.enabled || state.chan.cache.bi_list.empty()) return;
    auto md = state.LockMarketData();
    if (!md || md->bars.empty()) return;
    const int last_end = state.chan.cache.bi_list.back().end_klu;   // 最后一个笔端点的原始索引
    const int need = (int)md->bars.size() - last_end + 20;          // 覆盖它 + 余量
    if (need > 120) {
        state.view().ShowLastBars(need);
        state.view().RecalcPriceRange();
    }
}

namespace {
constexpr int kAutoAggUpVisible   = 3000;   // 可见根数超过 → 聚合到下一级
constexpr int kAutoAggDownVisible = 1500;   // 回落到该值以下 → 还原上一级
}

void UpdateAutoLevel(AppState& state, bool zoom_out) {
    if (state.data_symbol.empty()) return;
    if (state.period < 0 || state.period > AppState::kPeriodDay) return;   // 仅 1分~日线
    auto md = state.LockMarketData();
    if (!md || md->bars.empty()) return;
    const float bw = state.view().BarWidth();
    const float pw = state.view().PlotWidth();
    if (bw <= 1e-6f || pw <= 0.f) return;
    const int visible = (int)std::lround(pw / bw);

    auto switch_to = [&](int target) {
        auto md2 = state.LockMarketData();
        int first = state.view().FirstVisibleIndex();
        int last  = state.view().LastVisibleIndex();
        first = std::max(0, std::min(first, (int)md2->bars.size() - 1));
        last  = std::max(0, std::min(last,  (int)md2->bars.size() - 1));
        const int64_t t0 = md2->bars[(size_t)first].time;
        const int64_t t1 = md2->bars[(size_t)last].time;

        state.period = target;
        ReloadPeriod(state, target);          // 重发布数据 + 指标/缠论重算（聚合后体量更小）

        auto md3 = state.LockMarketData();
        if (!md3 || md3->bars.empty()) return;
        const auto& bars = md3->bars;
        int a = (int)(std::lower_bound(bars.begin(), bars.end(), t0,
                     [](const Bar& b, int64_t v) { return b.time < v; }) - bars.begin());
        int b = (int)(std::upper_bound(bars.begin(), bars.end(), t1,
                     [](int64_t v, const Bar& bb) { return v < bb.time; }) - bars.begin()) - 1;
        if (a < 0) a = 0;
        if (b >= (int)bars.size()) b = (int)bars.size() - 1;
        if (b < a) b = a;
        // 保持缩放前后的时间窗口基本不变
        state.view().ZoomToIndexRange((float)a - 1.f, (float)b + 1.f);
        state.view().RecalcPriceRange();
        state.cursor_index = (int)bars.size() - 1;
        if (state.view().HasCrosshair()) {
            state.view().SetCrosshair(state.view().IndexToX((float)state.cursor_index), state.cursor_y);
        }
        printf("[autolevel] period=%d visible=%d\n", target,
               (int)std::lround(state.view().PlotWidth() / std::max(state.view().BarWidth(), 1e-6f)));
        if (state.hwnd) plat::InvalidateWindow(state.hwnd);
    };

    if (zoom_out) {
        // 缩小：可见根数过多 → 升到更粗一级（只升不降，避免与还原条件来回震荡）
        if (visible > kAutoAggUpVisible && state.period < AppState::kPeriodDay) {
            switch_to(state.period + 1);
            state.auto_zoomed = true;
        }
    } else if (state.auto_zoomed) {
        // 放大：可见根数足够少 → 还原到更细一级
        if (visible < kAutoAggDownVisible && state.period > state.zoom_base_period) {
            const int target = state.period - 1;
            switch_to(target);
            if (target <= state.zoom_base_period) state.auto_zoomed = false;
        }
    }
}

void ReloadPeriod(AppState& state, int period_index) {
    // ---- 分钟周期（1/5/15/30/60）：由 1 分钟数据按需合成（min_cache 缓存）----
    if (period_index >= 0 && period_index <= 4) {
        static const int kMinPeriods[5] = { 1, 5, 15, 30, 60 };
        if (state.data_symbol.empty()) return;
        if (state.vipdoc_root.empty() && state.archive_root.empty()) return;
        const KLineSeries* bars = state.min_store.Get(state.vipdoc_root, state.archive_root,
                                                      state.data_symbol,
                                                      kMinPeriods[period_index], state.adjust_mode);
        if (bars == nullptr || bars->empty()) return;   // 无分钟数据
        state.PublishMarketData(KLineSeries(*bars));
        state.chan.cached_symbol.clear();               // 周期变了：缠论强制重算
        UpdateIndicators(state);
        PrepareView(state);
        RebuildCost(state);
        chan_manager::RebuildChan(state);
        FitViewToChan(state);                           // 分钟周期：让可见区覆盖最后的笔端点
        UpdateWindowTitle(state);
        RefreshMenuChecks(state);
        if (state.hwnd) plat::InvalidateWindow(state.hwnd);
        return;
    }

    // ---- 日线及以上：由复权日线聚合（kline_agg）----
    kline_agg::Period p;
    if (!kline_agg::PeriodOfIndex(period_index, p)) return;
    if (state.daily_bars.empty()) return;

    KLineSeries shown = (p == kline_agg::Period::Day)
                            ? state.daily_bars
                            : kline_agg::Aggregate(state.daily_bars, p);
    if (!state.PublishMarketData(std::move(shown))) return;

    state.chan.cached_symbol.clear();   // 周期变了：缠论强制重算
    UpdateIndicators(state);
    PrepareView(state);
    RebuildCost(state);                 // 内部按 period 判断是否计算筹码
    chan_manager::RebuildChan(state);
    UpdateWindowTitle(state);
    RefreshMenuChecks(state);
    if (state.hwnd) plat::InvalidateWindow(state.hwnd);
}

bool SwitchSymbol(AppState& state, const std::string& code) {
    if (state.vipdoc_root.empty() || code.empty()) return false;

    KLineSeries bars;
    if (!tdx_day::LoadByCode(state.vipdoc_root, code, bars)) return false;
    if (bars.empty()) return false;
    // 复权：指数无复权概念强制 mode=0；非指数按当前 adjust_mode 应用（仅调 OHLC 四价）
    const int eff_mode = tdx_day::IsIndexCode(code) ? 0 : state.adjust_mode;
    adjust_factor_store::ApplyAdjustment(bars, eff_mode, code);

    state.daily_bars = bars;   // 缓存复权日线（周/月/季/年线由它聚合，切周期不重读）

    // 按当前周期聚合出"显示用 bars"（日线则原样）
    kline_agg::Period p;
    KLineSeries shown = kline_agg::PeriodOfIndex(state.period, p)
                            ? kline_agg::Aggregate(bars, p) : bars;
    if (!state.PublishMarketData(std::move(shown))) return false;

    state.data_symbol     = code;
    state.data_source_tdx = true;
    state.auto_zoomed     = false;          // 换股后以当前显示周期为新基准
    state.zoom_base_period = state.period;
    ResetParamEdit(state);          // 换股后旧参数的编辑态不再有意义
    UpdateIndicators(state);
    PrepareView(state);
    RebuildCost(state);
    chan_manager::RebuildChan(state);   // 换股 / 复权切换后重算缠论（价格口径随复权变化）
    UpdateWindowTitle(state);
    RefreshMenuChecks(state);
    plat::InvalidateWindow(state.hwnd);
    // 预载该票的 1 分钟原始数据（归档 + lc1 增量）：随后切 1/5/15/30/60 分钟秒开
    state.min_store.Preload(state.vipdoc_root, state.archive_root, code);
    return true;
}

void ActivateIndicator(AppState& state, int catalog_index) {
    if (catalog_index < 0 || catalog_index >= indicator_catalog::Count()) return;

    const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);
    if (entry.placement == indicator_catalog::Placement::MainOverlay) {
        // 主图支持多组叠加：不在列表中才追加（已有则保持），不再互相替换
        bool found = false;
        for (const ActiveIndicator& ov : state.overlays)
            if (ov.catalog == catalog_index) { found = true; break; }
        if (!found) {
            if ((int)state.overlays.size() >= kMaxOverlays)
                state.overlays.erase(state.overlays.begin());
            ActiveIndicator item;
            item.catalog = catalog_index;
            state.overlays.push_back(std::move(item));
            auto md = state.LockMarketData();
            if (md) RebuildIndicator(state, state.overlays.back(), *md);
        }
    } else {
        bool found = false;
        for (const ActiveIndicator& sub : state.sub_panes) {
            if (sub.catalog == catalog_index) { found = true; break; }
        }
        if (!found) {
            if ((int)state.sub_panes.size() >= 3) state.sub_panes.erase(state.sub_panes.begin());
            ActiveIndicator item;
            item.catalog = catalog_index;
            state.sub_panes.push_back(std::move(item));
            auto md = state.LockMarketData();
            if (md) RebuildIndicator(state, state.sub_panes.back(), *md);
        }
    }

    state.param_panel_catalog = catalog_index;   // 弹出（聚焦）该指标的参数面板
    FinishParamEdit(state);                      // 切换指标时结束上一个输入框的编辑态
    LayoutPanes(state, state.client_w, state.client_h);
    state.view().RecalcPriceRange();
    UpdateWindowTitle(state);
    RefreshMenuChecks(state);
}

void DeactivateIndicator(AppState& state, int catalog_index) {
    if (catalog_index < 0) return;
    bool removed = false;
    for (size_t i = 0; i < state.overlays.size(); ++i) {
        if (state.overlays[i].catalog == catalog_index) {
            state.overlays.erase(state.overlays.begin() + (ptrdiff_t)i);   // 整组移除，结果随之销毁
            removed = true;
            break;
        }
    }
    if (!removed) {
        for (size_t i = 0; i < state.sub_panes.size(); ++i) {
            if (state.sub_panes[i].catalog == catalog_index) {
                state.sub_panes.erase(state.sub_panes.begin() + (ptrdiff_t)i);
                break;
            }
        }
    }
    if (state.param_panel_catalog == catalog_index) {
        state.param_panel_catalog = -1;
        FinishParamEdit(state);
    }
    LayoutPanes(state, state.client_w, state.client_h);
    state.view().RecalcPriceRange();
    UpdateWindowTitle(state);
    RefreshMenuChecks(state);
}

void AdjustSlot(AppState& state, int catalog_index, int param_index, int item_index, int dir) {
    if (catalog_index < 0 || param_index < 0) return;
    EnsureParams(state);
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog_index);
    if ((size_t)param_index >= schema.size()) return;
    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return;

    const indicator_catalog::ParamSpec& spec = schema[(size_t)param_index];
    indicator_catalog::ParamSlot& slot = set.slots[(size_t)param_index];

    switch (spec.type) {
        case indicator_catalog::ParamType::Int:
        case indicator_catalog::ParamType::Float: {
            float value = slot.num + (float)dir * spec.num_step;
            if (value < spec.num_min) value = spec.num_min;
            if (value > spec.num_max) value = spec.num_max;
            if (spec.num_step > 0.f) {
                value = std::round(value / spec.num_step) * spec.num_step;   // 对齐步长
            }
            slot.num = value;
            break;
        }
        case indicator_catalog::ParamType::Bool:
            slot.flag = !slot.flag;
            break;
        case indicator_catalog::ParamType::Enum: {
            const std::vector<std::wstring>& options = spec.enum_opts;
            if (options.empty()) return;
            int pos = -1;
            for (size_t k = 0; k < options.size(); ++k) {
                if (options[k] == slot.text) { pos = (int)k; break; }
            }
            if (pos < 0) pos = 0;
            const int count = (int)options.size();
            pos = ((pos + dir) % count + count) % count;
            slot.text = options[(size_t)pos];
            break;
        }
        case indicator_catalog::ParamType::PeriodList: {
            if (item_index < 0 || item_index >= (int)slot.list.size()) return;
            int value = slot.list[(size_t)item_index] + dir;
            if (value < 1) value = 1;
            slot.list[(size_t)item_index] = value;
            break;
        }
    }

    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
}

void AddListItem(AppState& state, int catalog_index, int param_index) {
    if (catalog_index < 0 || param_index < 0) return;
    EnsureParams(state);
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog_index);
    if ((size_t)param_index >= schema.size()) return;
    const indicator_catalog::ParamSpec& spec = schema[(size_t)param_index];
    if (spec.type != indicator_catalog::ParamType::PeriodList) return;

    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return;
    std::vector<int>& list = set.slots[(size_t)param_index].list;
    if (spec.list_max > 0 && (int)list.size() >= spec.list_max) return;

    // 新周期的默认值 = 前一条均线的周期翻倍（不是 +1）：
    //   5,10,20,30,60 -> 追加得 120；空列表才回落到 schema 默认值
    int value = list.empty() ? (spec.list_def.empty() ? 5 : spec.list_def.back())
                             : list.back() * 2;
    if (value < 1) value = 1;
    if (value > 9999) value = 9999;        // 上限保护：避免连点追加时数值失控
    list.push_back(value);

    FinishParamEdit(state);        // 追加前先结束可能存在的半截编辑，避免把中间值写死
    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
}

void RemoveListItem(AppState& state, int catalog_index, int param_index, int item_index) {
    if (catalog_index < 0 || param_index < 0 || item_index < 0) return;
    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return;
    std::vector<int>& list = set.slots[(size_t)param_index].list;
    if (item_index >= (int)list.size()) return;
    if (list.size() <= 1) return;   // 至少保留一项

    list.erase(list.begin() + item_index);

    FinishParamEdit(state);
    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
}

bool SetSlotFromText(AppState& state, int catalog_index, int param_index, int item_index,
                     const std::wstring& text) {
    if (catalog_index < 0 || param_index < 0 || text.empty()) return false;
    EnsureParams(state);
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog_index);
    if ((size_t)param_index >= schema.size()) return false;
    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return false;

    const indicator_catalog::ParamSpec& spec = schema[(size_t)param_index];
    indicator_catalog::ParamSlot& slot = set.slots[(size_t)param_index];

    // 严格解析：整串必须是合法数字（double 仅作解析中间量，随即转 float）
    wchar_t* end = nullptr;
    const double parsed = std::wcstod(text.c_str(), &end);
    if (end == text.c_str() || *end != L'\0') return false;

    // 中间态文本不提交：空串 / 没有数字 / 末尾是小数点或正负号（"0." "-" "+"）。
    // 否则"退格清空再重输"的过程会把参数实时写死成 0。
    if (!IsCompleteNumberText(text)) return false;

    switch (spec.type) {
        case indicator_catalog::ParamType::Int: {
            int value = (int)std::lround(parsed);
            if (value < (int)spec.num_min) value = (int)spec.num_min;
            if (value > (int)spec.num_max) value = (int)spec.num_max;
            slot.num = (float)value;
            break;
        }
        case indicator_catalog::ParamType::Float: {
            float value = (float)parsed;
            if (value < spec.num_min) value = spec.num_min;
            if (value > spec.num_max) value = spec.num_max;
            slot.num = value;
            break;
        }
        case indicator_catalog::ParamType::PeriodList: {
            if (item_index < 0 || item_index >= (int)slot.list.size()) return false;
            int value = (int)std::lround(parsed);
            if (value < 1) value = 1;
            slot.list[(size_t)item_index] = value;
            break;
        }
        default:
            return false;
    }

    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
    return true;
}

void SetSlotBool(AppState& state, int catalog_index, int param_index, bool value) {
    if (catalog_index < 0 || param_index < 0) return;
    EnsureParams(state);
    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return;
    set.slots[(size_t)param_index].flag = value;

    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
}

void SetSlotEnum(AppState& state, int catalog_index, int param_index, const std::wstring& value) {
    if (catalog_index < 0 || param_index < 0) return;
    EnsureParams(state);
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog_index);
    if ((size_t)param_index >= schema.size()) return;
    const indicator_catalog::ParamSpec& spec = schema[(size_t)param_index];
    if (spec.type != indicator_catalog::ParamType::Enum) return;

    // 候选集之外的取值一律忽略（fivts::Params::get_str 不校验，靠这里保证）
    bool allowed = false;
    for (const std::wstring& option : spec.enum_opts) {
        if (option == value) { allowed = true; break; }
    }
    if (!allowed) return;

    indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog_index];
    if ((size_t)param_index >= set.slots.size()) return;
    set.slots[(size_t)param_index].text = value;

    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    plat::InvalidateWindow(state.hwnd);
}

void ResetParamEdit(AppState& state) {
    state.param_edit_row = -1;
    state.param_edit_catalog = -1;
    state.param_edit_text.clear();
    state.param_edit_any = false;
    state.param_edit_digit = false;
}

void RevertParamEdit(AppState& state) {
    const int catalog = state.param_edit_catalog;
    const int row     = state.param_edit_row;
    if (catalog >= 0 && row >= 0 && row < (int)state.param_row_bindings.size()) {
        const AppState::ParamRowBinding& binding = state.param_row_bindings[(size_t)row];
        if (catalog < (int)state.indicator_params.size()) {
            indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog];
            if ((size_t)binding.param_index < set.slots.size()) {
                indicator_catalog::ParamSlot& slot = set.slots[(size_t)binding.param_index];
                if (binding.kind == (int)indicator_catalog::ParamType::PeriodList) {
                    if (binding.item_index >= 0 &&
                        binding.item_index < (int)slot.list.size()) {
                        slot.list[(size_t)binding.item_index] = state.param_edit_prev_item;
                    }
                } else {
                    slot.num = state.param_edit_prev_num;
                }
                RebuildCatalog(state, catalog);
                UpdateWindowTitle(state);
                plat::InvalidateWindow(state.hwnd);
            }
        }
    }
    ResetParamEdit(state);
}

// 结束输入框编辑：文本完整就保留（回车 / 点到别处正常提交），
// 半截文本（清空到一半）则回滚到进入编辑前的值。
void FinishParamEdit(AppState& state) {
    if (state.param_edit_row < 0) return;
    // 只有"键入过数字 + 文本完整"才算有效提交。
    // 纯退格把输入框清成 "0" / "0.0" / "" 这类中间态一律回滚 ——
    // 这正是"点开 beta 清空后去点添加均线，beta 被清零"的根因。
    if (!state.param_edit_digit || !IsCompleteNumberText(state.param_edit_text)) {
        RevertParamEdit(state);        // 内部会 ResetParamEdit
        return;
    }
    ResetParamEdit(state);
}

void CloseParamPanel(AppState& state) {
    state.param_panel_catalog = -1;
    FinishParamEdit(state);
}

void ApplyIndicatorList(AppState& state, const std::wstring& list) {
    // 主图叠加：列表里显式给了主图类指标才重建（否则保留默认 MA）；支持多组同时叠加
    bool has_main = false;
    {
        size_t s = 0;
        while (s <= list.size()) {
            size_t comma = list.find(L',', s);
            if (comma == std::wstring::npos) comma = list.size();
            const int idx = indicator_catalog::FindByCode(list.substr(s, comma - s));
            if (idx >= 0 &&
                indicator_catalog::At(idx).placement == indicator_catalog::Placement::MainOverlay) {
                has_main = true;
                break;
            }
            if (comma >= list.size()) break;
            s = comma + 1;
        }
    }
    if (has_main) state.overlays.clear();
    state.sub_panes.clear();

    size_t start = 0;
    while (start <= list.size()) {
        size_t comma = list.find(L',', start);
        if (comma == std::wstring::npos) comma = list.size();
        std::wstring token = list.substr(start, comma - start);
        while (!token.empty() && (token.front() == L' ' || token.front() == L'\t')) token.erase(token.begin());
        while (!token.empty() && (token.back() == L' ' || token.back() == L'\t')) token.pop_back();

        const int index = indicator_catalog::FindByCode(token);
        if (index >= 0) {
            if (indicator_catalog::At(index).placement == indicator_catalog::Placement::MainOverlay) {
                bool dup = false;
                for (const ActiveIndicator& ov : state.overlays)
                    if (ov.catalog == index) { dup = true; break; }
                if (!dup && (int)state.overlays.size() < kMaxOverlays) {
                    ActiveIndicator item;
                    item.catalog = index;
                    state.overlays.push_back(std::move(item));
                }
            } else if ((int)state.sub_panes.size() < 3) {
                ActiveIndicator item;
                item.catalog = index;
                state.sub_panes.push_back(std::move(item));
            }
        }
        if (comma >= list.size()) break;
        start = comma + 1;
    }

    RebuildAllIndicators(state);
    LayoutPanes(state, state.client_w, state.client_h);
    state.view().RecalcPriceRange();
}

void UpdateWindowTitle(AppState& state) {
    if (state.hwnd == nullptr) return;
    std::wstring title = L"KLine Engine";

    // 标的 + 名称（.tnf 自带中文名）+ 数据源标识（.day 恒为不复权）
    if (!state.data_symbol.empty()) {
        std::wstring wide_symbol(state.data_symbol.begin(), state.data_symbol.end());
        title += L" | " + wide_symbol;
        for (const symbol_index::SymbolEntry& entry : symbol_index::Entries()) {
            std::wstring wide_code(entry.code.begin(), entry.code.end());
            if (wide_code == wide_symbol) {
                title += L" " + entry.name;
                break;
            }
        }
        if (state.data_source_tdx) {
            // 指数强制不复权；其余按实际 adjust_mode 显示
            const int shown = tdx_day::IsIndexCode(state.data_symbol) ? 0 : state.adjust_mode;
            const wchar_t* adj = (shown == 1) ? L"前复权" : (shown == 2) ? L"后复权" : L"不复权";
            title += L" · 通达信" + std::wstring(adj);
        } else {
            title += L" · baostock";
        }
    }

    title += L" | 主图: ";
    if (state.overlays.empty()) {
        title += L"无";
    } else {
        for (size_t i = 0; i < state.overlays.size(); ++i) {
            if (i > 0) title += L",";
            title += indicator_catalog::At(state.overlays[i].catalog).code;
        }
    }
    title += L" | 子图: ";
    if (state.sub_panes.empty()) {
        title += L"无";
    } else {
        for (size_t i = 0; i < state.sub_panes.size(); ++i) {
            if (i > 0) title += L",";
            title += indicator_catalog::At(state.sub_panes[i].catalog).code;
        }
    }
    // 追加当前聚焦指标的参数串
    if (state.param_panel_catalog >= 0 &&
        (size_t)state.param_panel_catalog < state.indicator_params.size()) {
        title += L" | 参数: ";
        title += indicator_catalog::ParamTitle(state.param_panel_catalog,
                                              state.indicator_params[(size_t)state.param_panel_catalog]);
    }
    plat::SetWindowTitle(state.hwnd, title);
}

// 切换某指标：已激活则移除（菜单再点一次即取消显示），未激活则激活
void ToggleIndicator(AppState& state, int catalog_index) {
    if (catalog_index < 0 || catalog_index >= indicator_catalog::Count()) return;
    const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);

    // 主图类与子图类同样处理：已显示则移除，否则添加（主图可同时叠加多组，不再互斥）
    bool found = false;
    if (entry.placement == indicator_catalog::Placement::MainOverlay) {
        for (const ActiveIndicator& ov : state.overlays)
            if (ov.catalog == catalog_index) { found = true; break; }
    } else {
        for (const ActiveIndicator& sub : state.sub_panes)
            if (sub.catalog == catalog_index) { found = true; break; }
    }
    if (found) DeactivateIndicator(state, catalog_index);
    else       ActivateIndicator(state, catalog_index);
}

// 同步"指标"菜单勾选状态：反映当前实际显示的指标
bool IsActive(AppState& state, int catalog_index) {
    for (const ActiveIndicator& ov : state.overlays) {
        if (ov.catalog == catalog_index) return true;
    }
    for (const ActiveIndicator& sub : state.sub_panes) {
        if (sub.catalog == catalog_index) return true;
    }
    return false;
}

void RefreshMenuChecks(AppState& state) {
#ifndef _WIN32
    // macOS：NSMenu 没有 CheckMenuItem，直接重建菜单以同步勾选/计数
    app_menu::Refresh(state);
    return;
#endif
#ifdef _WIN32
    // 各指标组里的指标项：勾选 = 当前已显示
    for (plat::MenuHandle handle : state.menu_indicator_groups) {
        HMENU group = static_cast<HMENU>(handle);
        const int count = GetMenuItemCount(group);
        for (int i = 0; i < count; ++i) {
            const UINT id = GetMenuItemID(group, i);
            if (id == 0 || id == (UINT)-1) continue;
            const int catalog = (int)id - AppState::kIdIndicatorBase;
            if (catalog < 0 || catalog >= indicator_catalog::Count()) continue;
            CheckMenuItem(group, (int)id, MF_BYCOMMAND |
                          (IsActive(state, catalog) ? MF_CHECKED : MF_UNCHECKED));
        }
    }

    // "已显示指标 (N)" 子菜单：重建内容
    if (state.menu_added == nullptr) return;
    HMENU added_menu = static_cast<HMENU>(state.menu_added);
    while (GetMenuItemCount(added_menu) > 0) {
        DeleteMenu(added_menu, 0, MF_BYPOSITION);
    }
    int shown = 0;
    for (const ActiveIndicator& ov : state.overlays) {
        const indicator_catalog::Entry& entry = indicator_catalog::At(ov.catalog);
        AppendMenuW(added_menu, MF_STRING | MF_CHECKED,
                    AppState::kIdIndicatorBase + ov.catalog, entry.name);
        ++shown;
    }
    for (const ActiveIndicator& sub : state.sub_panes) {
        const indicator_catalog::Entry& entry = indicator_catalog::At(sub.catalog);
        AppendMenuW(added_menu, MF_STRING | MF_CHECKED,
                    AppState::kIdIndicatorBase + sub.catalog, entry.name);
        ++shown;
    }
    if (shown == 0) {
        AppendMenuW(added_menu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（无）");
    }

    // 顶层菜单项标题带计数
    if (state.menu != nullptr && state.menu_added_pos >= 0) {
        wchar_t title[64];
        swprintf_s(title, L"已显示指标 (%d)", shown);
        HMENU main_menu = static_cast<HMENU>(state.menu);
        HMENU sub = GetSubMenu(main_menu, state.menu_added_pos);
        if (sub != nullptr) {
            ModifyMenuW(main_menu, state.menu_added_pos, MF_BYPOSITION | MF_POPUP,
                        (UINT_PTR)sub, title);
        }
    }
#else
    (void)state;   // Mac 菜单后端尚未接入；P3 用 NSMenu 实现
#endif
}

} // namespace indicator_manager
