#pragma once
// ============================================================
// chan_manager：缠论结果生命周期管理（重算 / 开关）
// ============================================================
#include "../app/AppState.h"

namespace chan_manager {

// 缠论开启且缓存失效（symbol 或 K线数变化）时重算；
// 在数据发布 / 换股 / 启动时调用（与 RebuildCost 同层）。
void RebuildChan(AppState& state);

// 切换缠论显示开关
void ToggleChan(AppState& state);

}  // namespace chan_manager
