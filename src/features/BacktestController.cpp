#include "BacktestController.h"
#include "ui/PerfPanel.h"
#include "SymbolIndex.h"
#include "TdxDayLoader.h"        // IsIndexCode
#include "platform/IWindow.h"    // InvalidateWindow
#include "platform/fs_util.h"    // WideToUtf8

namespace backtest_controller {

bool CanRun(const AppState& state) {
    if (state.data_symbol.empty() || tdx_day::IsIndexCode(state.data_symbol)) return false;
    if (state.adjust_mode == 0) return false;              // 不复权不处理
    auto md = state.LockMarketData();
    return md && !md->bars.empty();
}

bool Run(AppState& state, const backtest_view::Config& cfg) {
    auto md = state.LockMarketData();
    if (!md || md->bars.empty()) return false;
    const std::string name = plat::WideToUtf8(symbol_index::NameOf(state.data_symbol));
    const bool is_index = tdx_day::IsIndexCode(state.data_symbol);

    backtest_view::Config saved = cfg;
    backtest_view::ViewData view = backtest_view::Build(
        md->bars, state.data_symbol, name, state.adjust_mode, is_index, cfg);
    if (!view.enabled) return false;

    state.backtest_view = std::move(view);
    saved.follow = true;                                   // 用户主动跑过 → 换股跟随
    state.backtest_config = std::move(saved);

    ui::perf_panel::ShowOrUpdate(state);                   // 绩效面板
    if (state.hwnd) plat::InvalidateWindow(state.hwnd);    // 主图标注 + 净值/回撤副图
    return true;
}

void Clear(AppState& state) {
    state.backtest_view = backtest_view::ViewData{};
    ui::perf_panel::Hide();
    if (state.hwnd) plat::InvalidateWindow(state.hwnd);
}

void OnSymbolChanged(AppState& state) {
    // 用户没启用过回测 → 只清理旧标的的残留（与前端换股清绩效一致）
    if (!state.backtest_config.follow) {
        Clear(state);
        return;
    }
    // 启用过：新标的若不合法（指数/不复权/无数据）→ 清掉，等切回合法标的不自动补
    if (!CanRun(state)) {
        Clear(state);
        return;
    }
    // 用持久化的参数对当前标的重跑（区间日期沿用；新标的覆盖不到则取交集）
    Run(state, state.backtest_config);
}

} // namespace backtest_controller
