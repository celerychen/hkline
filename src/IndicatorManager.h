#pragma once
// ============================================================
// IndicatorManager：指标的生命周期管理
//   重建 / 激活 / 取关 / 调参 / 布局 / 视图准备 / 窗口标题
// 所有函数以 AppState& 为第一参数，操作其封装的成员。
// ============================================================
#include "AppState.h"
#include <string>

namespace indicator_manager {

// 生成假数据并发布（无 CSV 时的降级路径）
void GenerateFakeData(AppState& state, int count);

// 重建单个活动指标（用 market 快照里的 fn_ctx 与 bars）
void RebuildIndicator(AppState& state, ActiveIndicator& target, const MarketData& md);

// 重建全部活动指标
void RebuildAllIndicators(AppState& state);

// 只重建某个目录索引对应的活动实例（改一个参数时调用，立即重算）
void RebuildCatalog(AppState& state, int catalog);

// 数据加载后驱动全部重建（fn_ctx 由 MarketData 携带，无需单独维护）
void UpdateIndicators(AppState& state);

// 主图 + N 个子图的矩形布局（让出顶部工具栏条带）
void LayoutPanes(AppState& state, int w, int h);

// 数据就绪后的初始视图：绑定数据、布局、显示最后 N 根、光标落在最新根
void PrepareView(AppState& state);

// 确保某指标激活并聚焦其参数面板（菜单 / 键盘精灵 / 命令行共用）
void ActivateIndicator(AppState& state, int catalog_index);

// 移除某指标（参数面板右上 × 调用）
void DeactivateIndicator(AppState& state, int catalog_index);

// 调整某指标第 pi 个参数（-1 减一档 / +1 加一档），立即重算并刷新
void AdjustParam(AppState& state, int catalog_index, int pi, int dir);

// 命令行：--indicators VOL,KDJ,MACD
void ApplyIndicatorList(AppState& state, const std::wstring& list);

// 把当前指标组合写进窗口标题（也给自动化可读状态）
void UpdateWindowTitle(AppState& state);

} // namespace indicator_manager
