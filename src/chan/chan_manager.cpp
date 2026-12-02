#include "chan_manager.h"

#include "chan.h"
#include "../data/TdxDayLoader.h"

namespace chan_manager {

void RebuildChan(AppState& state) {
    if (!state.chan.enabled) return;
    auto md = state.LockMarketData();
    if (!md || md->bars.empty()) return;

    // 复权模式：指数无复权概念强制 0（与数据加载口径一致）
    const int eff_mode = tdx_day::IsIndexCode(state.data_symbol) ? 0 : state.adjust_mode;

    const bool same_symbol = (state.chan.cached_symbol == state.data_symbol);
    const bool same_count  = (state.chan.cached_bar_count == (int)md->bars.size());
    const bool same_adjust = (state.chan.cached_adjust_mode == eff_mode);
    if (same_symbol && same_count && same_adjust && !state.chan.cache.bi_list.empty())
        return;   // 缓存有效

    chan::Chan chan(state.chan.cfg);
    state.chan.cache = chan.compute(md->bars);
    state.chan.cached_symbol = state.data_symbol;
    state.chan.cached_bar_count = (int)md->bars.size();
    state.chan.cached_adjust_mode = eff_mode;
}

void ToggleChan(AppState& state) {
    state.chan.enabled = !state.chan.enabled;
    if (state.chan.enabled) {
        state.chan.cached_symbol.clear();   // 强制重算
        RebuildChan(state);
    }
}

}  // namespace chan_manager
