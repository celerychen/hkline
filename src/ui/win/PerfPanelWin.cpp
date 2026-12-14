#include "ui/PerfPanel.h"

// Windows 端暂不提供绩效浮动窗（本项目当前以 macOS 为主）。
// 曲线副图与主图标注由 Painter 跨平台绘制，这里只需空实现保持链接。
namespace ui::perf_panel {

void ShowOrUpdate(const AppState&) {}
void Hide() {}

} // namespace ui::perf_panel
