#include "AppMenu.h"

#import <AppKit/AppKit.h>

#include "IndicatorManager.h"
#include "InputController.h"
#include "TdxDayLoader.h"
#include "SymbolIndex.h"
#include "backtest/backtest.h"
#include "formula/host/FormulaHost.h"
#include "platform/fs_util.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

NSString* W(const std::wstring& s) {
    return [NSString stringWithUTF8String:plat::WideToUtf8(s).c_str()];
}

NSString* W(const wchar_t* s) {
    return [NSString stringWithUTF8String:plat::WideToUtf8(s ? s : L"").c_str()];
}

} // namespace

@interface KLineMenuTarget : NSObject <NSMenuDelegate> {
@public
    AppState* state;
    plat::WindowHandle window;
}
- (void)onMenu:(NSMenuItem*)item;
- (void)menuWillOpen:(NSMenu*)menu;
@end

@implementation KLineMenuTarget

- (void)onMenu:(NSMenuItem*)item {
    if (state == nullptr) return;
    input_controller::HandleMenuCommand((int)item.tag);
    // 菜单勾选/“已显示指标”依赖重建；动作结束后刷新一次。
    // Build 内部会替换 NSApp.mainMenu，旧菜单对象由 AppKit 释放。
    if (state->hwnd) {
        app_menu::Build(*state, nullptr, state->hwnd);
    }
}

- (void)menuWillOpen:(NSMenu*)menu {
    if (state == nullptr) return;
    // 回测只对股票开放：指数没有涨停/倍量口径，加载时也已强制不复权；
    // 并且只在前复权/后复权数据上有效（不复权价格不满足倍量策略口径）。
    const bool stock = !state->data_symbol.empty() &&
                       !tdx_day::IsIndexCode(state->data_symbol);
    const bool enabled = stock && state->adjust_mode != 0;
    NSMenuItem* parent = [menu itemWithTag:AppState::kIdBacktestVolumeParent];
    if (parent) parent.enabled = enabled;
    NSMenuItem* mode = [menu itemWithTag:AppState::kIdBacktestVolumeMode];
    if (mode) mode.enabled = enabled;
    NSMenuItem* sideways = [menu itemWithTag:AppState::kIdBacktestVolumeSideways];
    if (sideways) sideways.enabled = NO;   // 倍量横盘尚未实现
}

@end

namespace {

KLineMenuTarget* g_target = nil;

void AddItem(NSMenu* menu, NSString* title, NSInteger tag, BOOL enabled = YES) {
    NSMenuItem* item = [[NSMenuItem alloc] initWithTitle:title
                                                  action:@selector(onMenu:)
                                           keyEquivalent:@""];
    item.tag = tag;
    item.enabled = enabled;
    item.target = g_target;
    [menu addItem:item];
    [item release];
}

void AddSeparator(NSMenu* menu) {
    [menu addItem:[NSMenuItem separatorItem]];
}

NSMenu* NewMenu(NSString* title) {
    NSMenu* menu = [[NSMenu alloc] initWithTitle:title];
    [menu setAutoenablesItems:NO];
    return menu;
}

NSMenuItem* AddSubmenu(NSMenu* parent, NSString* title, NSMenu* sub) {
    NSMenuItem* item = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    item.submenu = sub;
    [parent addItem:item];
    [item release];
    [sub release];
    return item;
}

} // namespace

namespace app_menu {

plat::MenuHandle Build(AppState& state, plat::InstanceHandle, plat::WindowHandle hwnd) {
    @autoreleasepool {
        if (g_target == nil) g_target = [[KLineMenuTarget alloc] init];
        g_target->state = &state;
        g_target->window = hwnd;

        NSMenu* mainMenu = [[NSMenu alloc] initWithTitle:@"Main"];
        [mainMenu setAutoenablesItems:NO];

        // 应用菜单
        NSMenu* appMenu = NewMenu(@"KLine Engine");
        NSMenuItem* quit = [[NSMenuItem alloc] initWithTitle:@"退出 KLine Engine"
                                                      action:@selector(terminate:)
                                               keyEquivalent:@"q"];
        quit.target = NSApp;
        [appMenu addItem:quit];
        [quit release];
        AddSubmenu(mainMenu, @"KLine Engine", appMenu);

        // 窗口：对齐 Windows 标题栏的最小化 / 最大化 / 关闭。
        // selector 不设 target，走响应链交给 NSWindow 处理。
        NSMenu* windowMenu = NewMenu(@"窗口");
        struct { const char* title; SEL action; const char* key; } kWndItems[] = {
            { "最小化",   @selector(performMiniaturize:), "m" },
            { "缩放",     @selector(performZoom:),        ""  },
            { "关闭窗口", @selector(performClose:),       "w" },
        };
        for (const auto& it : kWndItems) {
            NSMenuItem* mi = [[NSMenuItem alloc]
                initWithTitle:[NSString stringWithUTF8String:it.title]
                       action:it.action
                keyEquivalent:[NSString stringWithUTF8String:it.key]];
            mi.target = nil;                       // 响应链
            [windowMenu addItem:mi];
            [mi release];
        }
        AddSubmenu(mainMenu, @"窗口", windowMenu);
        [NSApp setWindowsMenu:windowMenu];

        // 数据
        NSMenu* dataMenu = NewMenu(@"数据");
        AddItem(dataMenu, @"通达信数据源", AppState::kIdReloadData);
        AddItem(dataMenu, @"导出PNG", AppState::kIdExportPng);
        AddSubmenu(mainMenu, @"数据", dataMenu);

        // 指标（三级）
        NSMenu* indicatorMenu = NewMenu(@"指标");
        for (int ci = 0; ci < indicator_catalog::CategoryCount(); ++ci) {
            const indicator_catalog::Category& category = indicator_catalog::CategoryAt(ci);
            NSMenu* categoryMenu = NewMenu(W(category.title));
            for (int gi : category.groups) {
                const indicator_catalog::Group& group = indicator_catalog::GroupAt(gi);
                NSMenu* groupMenu = NewMenu(W(group.title));
                for (int ei : group.entries) {
                    const indicator_catalog::Entry& entry = indicator_catalog::At(ei);
                    AddItem(groupMenu, W(entry.name), AppState::kIdIndicatorBase + ei);
                    NSMenuItem* last = groupMenu.itemArray.lastObject;
                    last.state = indicator_manager::IsActive(state, ei) ? NSControlStateValueOn
                                                                       : NSControlStateValueOff;
                }
                AddSubmenu(categoryMenu, W(group.title), groupMenu);
            }
            AddSubmenu(indicatorMenu, W(category.title), categoryMenu);
        }
        AddSubmenu(mainMenu, @"指标", indicatorMenu);

        // 已显示指标 (N)
        const int shown = (int)(state.overlays.size() + state.sub_panes.size());
        NSString* addedTitle = [NSString stringWithFormat:@"已显示指标 (%d)", shown];
        NSMenu* addedMenu = NewMenu(addedTitle);
        if (shown == 0) {
            AddItem(addedMenu, @"（无）", 0, NO);
        } else {
            for (const auto& ov : state.overlays) {
                const auto& entry = indicator_catalog::At(ov.catalog);
                AddItem(addedMenu, W(entry.name), 0, NO);
            }
            for (const auto& sub : state.sub_panes) {
                const auto& entry = indicator_catalog::At(sub.catalog);
                AddItem(addedMenu, W(entry.name), 0, NO);
            }
        }
        AddSubmenu(mainMenu, addedTitle, addedMenu);

        // AI 模型占位
        NSMenu* aiMenu = NewMenu(@"AI模型");
        AddItem(aiMenu, @"（敬请期待）", 0, NO);
        AddSubmenu(mainMenu, @"AI模型", aiMenu);

        // 公式
        NSMenu* formulaMenu = NewMenu(@"公式");
        AddItem(formulaMenu, @"公式管理器...", AppState::kIdFormulaManager);
        AddSubmenu(mainMenu, @"公式", formulaMenu);

        // 策略回测 → 倍量 → 倍量模式 / 倍量横盘（指数禁用）
        const bool bt_stock = !state.data_symbol.empty() &&
                              !tdx_day::IsIndexCode(state.data_symbol);
        NSMenu* backtestMenu = NewMenu(@"策略回测");
        NSMenu* volumeMenu = NewMenu(@"倍量");
        AddItem(volumeMenu, @"倍量模式", AppState::kIdBacktestVolumeMode, bt_stock ? YES : NO);
        AddItem(volumeMenu, @"倍量横盘", AppState::kIdBacktestVolumeSideways, NO);
        NSMenuItem* volumeParent = AddSubmenu(backtestMenu, @"倍量", volumeMenu);
        volumeParent.tag = AppState::kIdBacktestVolumeParent;
        volumeParent.enabled = bt_stock ? YES : NO;
        [backtestMenu setDelegate:g_target];
        [volumeMenu setDelegate:g_target];
        AddSubmenu(mainMenu, @"策略回测", backtestMenu);

        // 调试：打印菜单树，便于和 Windows 端逐项比对
        if (std::getenv("KLINE_DUMP_MENU") != nullptr) {
            printf("[menu] 策略回测: 倍量(enabled=%d) [倍量模式, 倍量横盘(未实现)]\n",
                   bt_stock ? 1 : 0);
            for (int ci = 0; ci < indicator_catalog::CategoryCount(); ++ci) {
                const auto& category = indicator_catalog::CategoryAt(ci);
                printf("[menu] 分类 %s\n", plat::WideToUtf8(category.title).c_str());
                for (int gi : category.groups) {
                    const auto& group = indicator_catalog::GroupAt(gi);
                    printf("[menu]   组 %s :", plat::WideToUtf8(group.title).c_str());
                    for (int ei : group.entries) {
                        printf(" %s", plat::WideToUtf8(indicator_catalog::At(ei).name).c_str());
                    }
                    printf("\n");
                }
            }
        }

        [NSApp setMainMenu:mainMenu];
        state.menu = (__bridge void*)mainMenu;
        [mainMenu release];
        return state.menu;
    }
}

bool ShowIndicatorContextMenu(AppState& state, plat::WindowHandle hwnd, int catalog, int x, int y) {
    if (catalog < 0 && catalog != AppState::kHitFormula) return false;
    if (hwnd == nullptr) return false;
    @autoreleasepool {
        if (g_target == nil) g_target = [[KLineMenuTarget alloc] init];
        g_target->state = &state;
        g_target->window = hwnd;

        indicator_manager::EnsureParams(state);
        NSMenu* menu = NewMenu(@"Indicator");
        std::wstring title;
        if (catalog == AppState::kHitFormula) {
            const formula_host::FormulaState* f = nullptr;
            if (state.context_formula_index >= 0 &&
                state.context_formula_index < (int)state.formulas.size())
                f = &state.formulas[(size_t)state.context_formula_index];
            const std::string nm = f ? f->def_name : std::string();
            title = plat::Utf8ToWide(nm);
            title += title.empty() ? L"用户公式" : L"（用户公式）";
            if (f) {
                for (const auto& kv : f->user_params) {
                    title += L"  " + plat::Utf8ToWide(kv.first) + L"=" +
                             std::to_wstring((int)kv.second);
                }
            }
        } else {
            title = indicator_catalog::ParamTitle(catalog, state.indicator_params[(size_t)catalog]);
        }
        AddItem(menu, W(title), 0, NO);
        AddSeparator(menu);
        AddItem(menu, @"修改指标参数", AppState::kIdModifyParam);
        AddItem(menu, @"删除指标", AppState::kIdDeleteIndicator);

        NSView* view = (__bridge NSView*)hwnd;
        NSWindow* window = view.window;
        if (window == nil) { [menu release]; return false; }
        NSPoint client = NSMakePoint(x, view.bounds.size.height - y);
        NSPoint inWindow = [view convertPoint:client toView:nil];
        NSPoint screen = [window convertPointToScreen:inWindow];
        if (std::getenv("KLINE_UI_SMOKE") != nullptr) {
            std::fprintf(stderr, "[ctxmenu] catalog=%d title=%s items=%lu\n",
                         catalog, plat::WideToUtf8(title).c_str(),
                         (unsigned long)menu.itemArray.count);
            // 冒烟模式不真正弹出菜单，避免在用户屏幕上闪窗；
            // 但直接触发一次「删除指标」的 target/action，等价于用户点菜单项
            NSMenuItem* del = [menu itemWithTag:AppState::kIdDeleteIndicator];
            if (del != nil) {
                const int before = (int)(state.overlays.size() + state.sub_panes.size());
                [g_target onMenu:del];
                const int after = (int)(state.overlays.size() + state.sub_panes.size());
                std::fprintf(stderr, "[ctxmenu-action] delete %d -> %d\n", before, after);
            }
            [menu release];
            return true;
        }
        [menu popUpMenuPositioningItem:nil atLocation:screen inView:nil];
        [menu release];
        return true;
    }
}

namespace {

long long ParseDateField(NSTextField* field) {
    std::string s = field.stringValue.UTF8String ? field.stringValue.UTF8String : "";
    std::string digits;
    for (char ch : s) if (std::isdigit((unsigned char)ch)) digits.push_back(ch);
    return digits.empty() ? 0 : std::strtoll(digits.c_str(), nullptr, 10);
}

double ParseDoubleField(NSTextField* field, double fallback) {
    std::string s = field.stringValue.UTF8String ? field.stringValue.UTF8String : "";
    if (s.empty()) return fallback;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    return (end && end != s.c_str()) ? v : fallback;
}

void AddDialogRow(NSView* host, NSString* title, NSTextField** out, NSString* value, int row) {
    const CGFloat y = 128 - row * 28;
    NSTextField* label = [NSTextField labelWithString:title];
    label.frame = NSMakeRect(12, y, 92, 20);
    [host addSubview:label];
    NSTextField* field = [[NSTextField alloc] initWithFrame:NSMakeRect(110, y - 2, 170, 22)];
    field.stringValue = value;
    [host addSubview:field];
    *out = field;
    [field release];
}

} // namespace

bool RunBacktestVolume(AppState& state, long long start_date, long long end_date,
                       double gain_pct, double volume_ratio, double take_profit_pct) {
    if (state.adjust_mode == 0) return false;   // 不复权不标注、不处理
    auto md = state.LockMarketData();
    if (!md || md->bars.empty()) return false;
    const KLineSeries& bars = md->bars;

    const double gain = gain_pct / 100.0;
    const double tp = take_profit_pct / 100.0;
    if (start_date <= 0 || end_date <= 0 || start_date > end_date ||
        gain <= 0.0 || volume_ratio <= 0.0 || tp <= 0.0) return false;

    int first = -1, last = -1;
    for (int i = 0; i < (int)bars.size(); ++i) {
        if (first < 0 && bars[i].time >= start_date) first = i;
        if (bars[i].time <= end_date) last = i;
    }
    if (first < 0 || last < first) return false;

    KLineSeries slice(bars.begin() + first, bars.begin() + last + 1);
    backtest::BacktestConfig cfg;
    cfg.symbol = state.data_symbol;
    cfg.name = plat::WideToUtf8(symbol_index::NameOf(state.data_symbol));
    auto rr = backtest::RunWithRules(slice, {}, cfg,
                                     backtest::VolumeBreakoutBuyRule{gain, volume_ratio, 12.0},
                                     backtest::TwoDayTakeProfitExitRule{tp, 0.001});

    state.backtest_marks.trades.clear();
    for (auto tr : rr.trades) {
        tr.entry_index += first;
        tr.exit_index += first;
        state.backtest_marks.trades.push_back(tr);
    }
    state.backtest_marks.enabled = true;
    return true;
}

bool RunBacktestVolumeDialog(AppState& state) {
    @autoreleasepool {
        if (state.data_symbol.empty() || tdx_day::IsIndexCode(state.data_symbol)) {
            plat::ShowAlert(L"策略回测", L"请先打开一只股票；指数不参与倍量回测。");
            return false;
        }
        if (state.adjust_mode == 0) {
            plat::ShowAlert(L"策略回测", L"倍量回测只在前复权/后复权数据上有效；请先切换到前复权或后复权。");
            return false;
        }
        auto md = state.LockMarketData();
        if (!md || md->bars.empty()) {
            plat::ShowAlert(L"策略回测", L"当前没有可用的 K 线数据。");
            return false;
        }
        const KLineSeries& bars = md->bars;

        NSAlert* alert = [[NSAlert alloc] init];
        alert.messageText = @"倍量模式回测";
        alert.informativeText = @"仅对当前股票回测；买卖点将标注在主图，暂不展示绩效指标。";
        [alert addButtonWithTitle:@"开始回测"];
        [alert addButtonWithTitle:@"取消"];

        NSView* acc = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 300, 150)];
        NSTextField* fStart = nil, *fEnd = nil, *fGain = nil, *fVol = nil, *fTp = nil;
        AddDialogRow(acc, @"开始日期", &fStart,
                     [NSString stringWithFormat:@"%lld", (long long)bars.front().time], 0);
        AddDialogRow(acc, @"结束日期", &fEnd,
                     [NSString stringWithFormat:@"%lld", (long long)bars.back().time], 1);
        AddDialogRow(acc, @"涨幅阈值(%)", &fGain, @"3.4", 2);
        AddDialogRow(acc, @"成交量倍量", &fVol, @"1.4", 3);
        AddDialogRow(acc, @"止盈(%)", &fTp, @"3", 4);
        alert.accessoryView = acc;
        [acc release];

        const NSInteger response = [alert runModal];
        if (response != NSAlertFirstButtonReturn) {
            [alert release];
            return false;
        }
        const long long start = ParseDateField(fStart);
        const long long end = ParseDateField(fEnd);
        const double gain = ParseDoubleField(fGain, 3.4);
        const double vol = ParseDoubleField(fVol, 1.4);
        const double tp = ParseDoubleField(fTp, 3.0);
        [alert release];

        if (!RunBacktestVolume(state, start, end, gain, vol, tp)) {
            plat::ShowAlert(L"策略回测", L"参数无效或该区间内没有 K 线数据。");
            return false;
        }
        return true;
    }
}

void Refresh(AppState& state) {
    if (state.hwnd) Build(state, nullptr, state.hwnd);
}

} // namespace app_menu
