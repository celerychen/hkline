#include "AppMenu.h"

#import <AppKit/AppKit.h>

#include "IndicatorManager.h"
#include "InputController.h"
#include "formula/host/FormulaHost.h"
#include "platform/fs_util.h"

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

@interface KLineMenuTarget : NSObject {
@public
    AppState* state;
    plat::WindowHandle window;
}
- (void)onMenu:(NSMenuItem*)item;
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

        // 调试：打印菜单树，便于和 Windows 端逐项比对
        if (std::getenv("KLINE_DUMP_MENU") != nullptr) {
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

void Refresh(AppState& state) {
    if (state.hwnd) Build(state, nullptr, state.hwnd);
}

} // namespace app_menu
