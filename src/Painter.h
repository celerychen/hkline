#pragma once
// ============================================================
// Painter：绘图指令构建 + 渲染入口
//   Make* 指令构造 / ComputeRange / BuildFrame / DrawChart
//   以及命中测试共用的 ComputeToolbar / ComputeParamPanel
// ============================================================
#include "AppState.h"
#include <vector>
#include <deque>

namespace painter {

// 渲染一帧（内部 Lock 市场数据快照，重设 ChartView 数据指针后构建并执行命令流）
void DrawChart(AppState& state);

// 命中测试用：工具栏按钮布局、参数面板布局（绘制与命中共用，避免状态不同步）
std::vector<ToolbarButton> ComputeToolbar(AppState& state, float w);
ParamPanelLayout          ComputeParamPanel(AppState& state);

// 离屏渲染导出 PNG/RAW（命令行 --dump 与菜单"导出PNG"共用）
int DumpFrame(AppState& state, const std::wstring& png_path);

} // namespace painter
