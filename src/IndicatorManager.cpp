#include "IndicatorManager.h"
#include <algorithm>
#include <cmath>

namespace indicator_manager {

// 主图最多同时叠加的指标组数（超出则挤掉最早的一组）
static constexpr int kMaxOverlays = 4;

void EnsureParams(AppState& state) {
    const int n = indicator_catalog::Count();
    if ((int)state.indicator_params.size() != n) {
        state.indicator_params.assign((size_t)n, {});
    }
    for (int i = 0; i < n; ++i) {
        const auto schema = indicator_catalog::ParamSchema(i);
        std::vector<float>& cur = state.indicator_params[(size_t)i];
        // 可变长指标（MA/EMA/VOL）：用户增删后的条数要保留，不强制回到默认条数
        if (indicator_catalog::ParamCountEditable(i) && !cur.empty() &&
            cur.size() <= (size_t)indicator_catalog::ParamMaxCount(i)) {
            continue;
        }
        if (cur.size() == schema.size()) continue;
        cur.clear();
        for (const auto& s : schema) cur.push_back(s.def);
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

    state.PublishMarketData(std::move(bars));
}

void RebuildIndicator(AppState& state, ActiveIndicator& target, const MarketData& md) {
    target.result = indicator_catalog::Result{};
    target.bar_colors.clear();
    if (target.catalog < 0 || md.fn_ctx.n <= 0) return;
    EnsureParams(state);   // 防御：参数表未初始化时按目录补齐默认值

    indicator_catalog::Result result;
    if (!indicator_catalog::Build(target.catalog, md.fn_ctx,
                                  state.indicator_params[(size_t)target.catalog], result)) return;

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

void LayoutPanes(AppState& state, int w, int h) {
    const float gap    = 4.f;
    const float usable = (float)h - AppState::kAxisBottom;
    const int   sub_count = (int)state.sub_panes.size();

    float main_ratio = 1.f;
    if (sub_count == 1)      main_ratio = 0.62f;
    else if (sub_count == 2) main_ratio = 0.52f;
    else if (sub_count >= 3) main_ratio = 0.42f;

    state.main_pane.top    = AppState::kTopBand;   // 让出顶部工具栏条带
    state.main_pane.bottom = usable * main_ratio;

    state.sub_rects.assign((size_t)sub_count, PaneRect{});
    if (sub_count > 0) {
        const float sub_total = usable - state.main_pane.bottom - gap * (float)sub_count;
        const float each = sub_total / (float)sub_count;
        float top = state.main_pane.bottom;
        for (int i = 0; i < sub_count; ++i) {
            state.sub_rects[(size_t)i].top    = top + gap;
            state.sub_rects[(size_t)i].bottom = state.sub_rects[(size_t)i].top + each;
            top = state.sub_rects[(size_t)i].bottom;
        }
    }

    state.view().SetPlotRect(0.f, state.main_pane.top, (float)w - AppState::kAxisRight,
                             state.main_pane.bottom);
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
    ResetParamEdit(state);                       // 切换指标时退出上一个输入框的编辑态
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
        ResetParamEdit(state);
    }
    LayoutPanes(state, state.client_w, state.client_h);
    state.view().RecalcPriceRange();
    UpdateWindowTitle(state);
    RefreshMenuChecks(state);
}

void AdjustParam(AppState& state, int catalog_index, int pi, int dir) {
    if (catalog_index < 0) return;
    EnsureParams(state);
    std::vector<float>& params = state.indicator_params[(size_t)catalog_index];
    if (pi < 0 || pi >= (int)params.size()) return;

    const indicator_catalog::ParamSpec spec =
        indicator_catalog::ParamSpecAt(catalog_index, pi);   // 支持用户新增出来的参数行
    float v = params[(size_t)pi] + (float)dir * spec.step;
    if (v < spec.min) v = spec.min;
    if (v > spec.max) v = spec.max;
    v = std::round(v / spec.step) * spec.step;   // 对齐步长
    params[(size_t)pi] = v;

    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    InvalidateRect(state.hwnd, nullptr, FALSE);
}

// 新增一条均线参数（仅 MA/EMA/VOL 这类条数可变的指标）
void AddParam(AppState& state, int catalog_index) {
    if (catalog_index < 0 || !indicator_catalog::ParamCountEditable(catalog_index)) return;
    EnsureParams(state);
    std::vector<float>& params = state.indicator_params[(size_t)catalog_index];
    if ((int)params.size() >= indicator_catalog::ParamMaxCount(catalog_index)) return;

    const indicator_catalog::ParamSpec spec =
        indicator_catalog::ParamSpecAt(catalog_index, (int)params.size());
    float v = params.empty() ? spec.def : params.back() + spec.step * 5.f;
    if (v < spec.min) v = spec.min;
    if (v > spec.max) v = spec.max;
    params.push_back(v);

    ResetParamEdit(state);
    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    InvalidateRect(state.hwnd, nullptr, FALSE);
}

// 删除一条均线参数（至少保留一条）
void RemoveParam(AppState& state, int catalog_index, int pi) {
    if (catalog_index < 0 || !indicator_catalog::ParamCountEditable(catalog_index)) return;
    std::vector<float>& params = state.indicator_params[(size_t)catalog_index];
    if (pi < 0 || pi >= (int)params.size()) return;
    if (params.size() <= 1) return;

    params.erase(params.begin() + pi);

    ResetParamEdit(state);
    RebuildCatalog(state, catalog_index);
    UpdateWindowTitle(state);
    InvalidateRect(state.hwnd, nullptr, FALSE);
}

// 退出参数输入框的编辑态（切换指标 / 增删条数时调用）
void ResetParamEdit(AppState& state) {
    state.param_edit_row = -1;
    state.param_edit_catalog = -1;
    state.param_edit_text.clear();
}

void CloseParamPanel(AppState& state) {
    state.param_panel_catalog = -1;
    ResetParamEdit(state);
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
    SetWindowTextW(state.hwnd, title.c_str());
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
void RefreshMenuChecks(AppState& state) {
    if (state.menu_indicators == nullptr) return;

    const int n = indicator_catalog::Count();
    for (int i = 0; i < n; ++i) {
        const indicator_catalog::Entry& entry = indicator_catalog::At(i);
        bool on = false;
        if (entry.placement == indicator_catalog::Placement::MainOverlay) {
            for (const ActiveIndicator& ov : state.overlays) {   // 主图可叠加多组，全部勾上
                if (ov.catalog == i) { on = true; break; }
            }
        } else {
            for (const ActiveIndicator& sub : state.sub_panes) {
                if (sub.catalog == i) { on = true; break; }
            }
        }
        CheckMenuItem(state.menu_indicators, AppState::kIdIndicatorBase + i,
                      MF_BYCOMMAND | (on ? MF_CHECKED : MF_UNCHECKED));
    }
}

} // namespace indicator_manager
