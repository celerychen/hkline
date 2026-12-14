#include "ui/PerfPanel.h"
#include "platform/fs_util.h"
#include <cstdio>
#include <string>

#import <AppKit/AppKit.h>

// ============================================================
// 绩效指标浮动面板（macOS / NSPanel）
// ------------------------------------------------------------
// 非模态、可拖动、可关闭；只展示 AppState::backtest_view.perf 的汇总值。
// 与筹码峰一样是"挤出来"的小窗，不遮挡主图操作。
// ============================================================

// 绩效窗只做信息展示，绝不能抢主图的键盘焦点：一旦它成为 key window，
// 主图收不到 Char 事件，敲拼音时键盘精灵就完全不弹。
@interface KLinePerfPanel : NSPanel
@end
@implementation KLinePerfPanel
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

namespace {

KLinePerfPanel* g_panel   = nil;
NSMutableArray* g_labels  = nil;   // 数值 NSTextField，按固定顺序刷新

NSString* NW(const std::wstring& s) {
    return [NSString stringWithUTF8String:plat::WideToUtf8(s).c_str()];
}

// 面板行：标题（左）+ 数值（右）。返回数值控件供后续刷新。
NSTextField* AddRow(NSView* host, CGFloat y, NSString* title) {
    NSTextField* label = [[NSTextField alloc] initWithFrame:NSMakeRect(16, y, 96, 20)];
    label.stringValue = title;
    label.bezeled = NO;
    label.drawsBackground = NO;
    label.editable = NO;
    label.selectable = NO;
    label.font = [NSFont systemFontOfSize:12];
    label.textColor = [NSColor secondaryLabelColor];
    [host addSubview:label];
    [label release];

    NSTextField* value = [[NSTextField alloc] initWithFrame:NSMakeRect(112, y - 2, 210, 22)];
    value.stringValue = @"--";
    value.bezeled = NO;
    value.drawsBackground = NO;
    value.editable = NO;
    value.selectable = NO;
    value.font = [NSFont boldSystemFontOfSize:12];
    value.alignment = NSTextAlignmentRight;
    [host addSubview:value];
    return value;
}

void EnsurePanel() {
    if (g_panel != nil) return;
    const CGFloat width = 356.f, height = 232.f;
    KLinePerfPanel* panel = [[KLinePerfPanel alloc]
        initWithContentRect:NSMakeRect(80, 120, width, height)
                  styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                             NSWindowStyleMaskUtilityWindow)
                    backing:NSBackingStoreBuffered
                      defer:NO];
    panel.title = @"回测绩效";
    panel.floatingPanel = YES;          // 浮在主窗之上但不抢焦点
    panel.becomesKeyOnlyIfNeeded = YES;
    panel.hidesOnDeactivate = NO;
    [panel setLevel:NSFloatingWindowLevel];

    NSView* host = panel.contentView;
    CGFloat y = height - 34.f;
    const CGFloat step = 26.f;
    NSMutableArray* labels = [NSMutableArray arrayWithCapacity:7];
    [labels addObject:AddRow(host, y, @"回测区间")]; y -= step;
    [labels addObject:AddRow(host, y, @"交易次数")]; y -= step;
    [labels addObject:AddRow(host, y, @"胜率")];     y -= step;
    [labels addObject:AddRow(host, y, @"终值")];     y -= step;
    [labels addObject:AddRow(host, y, @"最大回撤")]; y -= step;
    [labels addObject:AddRow(host, y, @"夏普比率")]; y -= step;
    [labels addObject:AddRow(host, y, @"卡玛比率")];

    g_labels = [labels retain];
    g_panel  = [panel retain];
    [panel release];
}

NSString* Pct(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%+.2f%%", v * 100.0);
    return @(buf);
}
NSString* Num(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.3f", v);
    return @(buf);
}
NSString* DateRange(long long d) {
    if (d <= 0) return @"--";
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld", d);
    return @(buf);
}

} // namespace

namespace ui::perf_panel {

void ShowOrUpdate(const AppState& state) {
    const auto& view = state.backtest_view;
    if (!view.enabled) { Hide(); return; }
    EnsurePanel();

    const auto& p = view.perf;
    NSString* vals[7] = {
        [NSString stringWithFormat:@"%@ ~ %@", DateRange(view.first_time), DateRange(view.last_time)],
        [NSString stringWithFormat:@"%d 笔", p.n_trades],
        Pct(p.win_rate),
        [NSString stringWithFormat:@"%.4f", p.terminal_nav],
        Pct(p.max_drawdown),
        Num(p.sharpe),
        Num(p.calmar),
    };
    // 红涨绿跌口径：胜率/终值为正偏高用红系，回撤为负向用绿系
    NSColor* red   = [NSColor colorWithCalibratedRed:0.90 green:0.24 blue:0.24 alpha:1.0];
    NSColor* green = [NSColor colorWithCalibratedRed:0.00 green:0.70 blue:0.47 alpha:1.0];
    for (int i = 0; i < 7; ++i) {
        NSTextField* f = [g_labels objectAtIndex:(NSUInteger)i];
        f.stringValue = vals[i];
        f.textColor = (i == 4) ? green : ((i == 1 || i == 2 || i == 3) ? red : [NSColor labelColor]);
    }

    [g_panel orderFront:nil];
    // 显示绩效窗后把键盘焦点还给主图：否则用户敲股票拼音时事件被小窗吃掉，
    // 键盘精灵不弹（回测/模态对话框之后尤其容易复现）。
    if (state.hwnd) {
        NSView* view = (__bridge NSView*)state.hwnd;
        [view.window makeKeyAndOrderFront:nil];
    }
}

void Hide() {
    if (g_panel == nil) return;
    [g_panel orderOut:nil];
}

} // namespace ui::perf_panel
