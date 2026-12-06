#pragma once

#import <AppKit/NSView.h>
#import <CoreGraphics/CoreGraphics.h>

#include <functional>

// ============================================================
// macOS 渲染桥接
// ------------------------------------------------------------
// 直绘模式（窗口路径）：
//   视图 drawRect: 里把当前 CGContext 交给渲染后端，后端直接画进窗口，
//   不再走「离屏位图 → CGImage → 全屏贴图」，省掉两次全屏拷贝。
// 离屏模式（--dump / 导出 PNG）：
//   后端仍用 CGBitmapContext，与原来完全一致。
// ============================================================

// 离屏/兼容路径：渲染后端把一帧 CGImage 交给 NSView，由窗口层在 drawRect: 中绘制。
void MacViewPresent(NSView* view, CGImageRef image);

// 直绘目标：设置后，渲染后端的 Begin/End 会直接画进这个上下文（nullptr = 回到离屏位图）。
void MacSetDirectContext(CGContextRef ctx);
CGContextRef MacGetDirectContext();

// 直绘/离屏像素等价校验（诊断工具，headless 可跑）：
// 同一帧分别走两条路径渲染到等大缓冲区，逐字节比较。
// 返回 0 = 完全一致；非 0 = 不一致或出错。
struct AppState;
int MacVerifyDirectRender(AppState& state, unsigned int width, unsigned int height);

// 走真实 KLineMacView.drawRect 路径渲染一帧到指定上下文（诊断用，不显示窗口）。
void MacRenderViaView(CGContextRef ctx, int width, int height,
                      const std::function<void()>& drawFn);

// 在主线程延迟执行一段代码（诊断用：验证「运行时事件 → 重绘 → 画面更新」链路）。
void MacRunAfter(std::function<void()> fn, double seconds);

// 诊断/自动化：关闭主窗口。
void MacCloseMainWindow();

// 诊断：核对窗口级配置（app delegate / 关窗退出 / 鼠标移动事件 / 跟踪区）。窗口创建后调用。
int MacProbeWindowConfig();

// 诊断：验证重绘入口链路（不显示窗口）。
// 返回 0 = 通过；非 0 = 失败（bit0: InvalidateWindow 没出帧，bit1: 系统主动重绘没出帧）。
// 这条链路一旦断掉，表现是"切股 / 激活指标后画面不动"，且 headless 出图完全看不出来。
int MacProbeRepaintPath();

// 读取真实 AppKit 视图上下文的 CTM（诊断用，不显示窗口）。
int MacProbeAppKitCTM();

// 直绘 vs 旧路径（离屏→CGImage→全屏贴图）的每帧耗时对比。
int MacBenchDirectRender(AppState& state, unsigned int width, unsigned int height, int frames);
