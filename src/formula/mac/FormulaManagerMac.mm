#include "FormulaManager.h"

#import <AppKit/AppKit.h>

#include "IndicatorManager.h"
#include "formula/host/FormulaHost.h"
#include "platform/IWindow.h"
#include "platform/fs_util.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

static std::string ToStdStr(NSString* s) {
    if (s == nil) return std::string();
    const char* utf8 = s.UTF8String;
    return utf8 ? std::string(utf8) : std::string();
}

static std::string TrimStr(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

namespace {
std::vector<formula_manager::FormulaDef> g_manager_items;
NSTableView* g_manager_table = nil;
NSPopUpButton* g_manager_type = nil;
AppState* g_manager_state = nullptr;
plat::WindowHandle g_manager_owner = nullptr;
} // namespace

@interface KLineFormulaManagerTarget : NSObject <NSWindowDelegate, NSTableViewDataSource, NSTableViewDelegate>
- (void)reload:(id)sender;
- (void)applyFormula:(id)sender;
- (void)modifyFormula:(id)sender;
- (void)deleteFormula:(id)sender;
- (void)newFormula:(id)sender;
- (void)closePanel:(id)sender;
@end

@implementation KLineFormulaManagerTarget

- (void)reload:(id)sender {
    (void)sender;
    g_manager_items.clear();
    const auto type = g_manager_type.indexOfSelectedItem == 1
                          ? formula_manager::FormulaType::Select
                          : formula_manager::FormulaType::Tech;
    for (auto& d : formula_manager::ListFormulas(type)) g_manager_items.push_back(std::move(d));
    [g_manager_table reloadData];
    if (!g_manager_items.empty()) [g_manager_table selectRowIndexes:[NSIndexSet indexSetWithIndex:0]
                                               byExtendingSelection:NO];
}

// 以下四个操作逐条对齐 Windows 的 ManagerApply / ManagerModify / ManagerDelete / ManagerNew：
// 未选公式要提示、条件选股要拦截、删除要确认、应用成功要提示，且**不自动关闭管理器窗口**
// （Windows 的对话框在应用后仍然保持打开）。

- (void)applyFormula:(id)sender {
    (void)sender;
    const NSInteger row = g_manager_table.selectedRow;
    if (row < 0 || row >= (NSInteger)g_manager_items.size()) {
        plat::ShowAlert(L"公式管理器", L"请先选择一条公式");
        return;
    }
    const formula_manager::FormulaDef& d = g_manager_items[(size_t)row];
    if (d.type != formula_manager::FormulaType::Tech) {
        plat::ShowAlert(L"公式管理器", L"条件选股公式请在选股器中使用");
        return;
    }
    formula_manager::ApplyFormula(g_manager_state, d);
    if (g_manager_state && g_manager_state->hwnd) plat::InvalidateWindow(g_manager_state->hwnd);
    plat::ShowAlert(L"公式管理器", L"已应用：“" + plat::Utf8ToWide(d.name) + L"”");
}

- (void)modifyFormula:(id)sender {
    (void)sender;
    const NSInteger row = g_manager_table.selectedRow;
    if (row < 0 || row >= (NSInteger)g_manager_items.size()) {
        plat::ShowAlert(L"公式管理器", L"请先选择一条公式");
        return;
    }
    formula_manager::FormulaDef d = g_manager_items[(size_t)row];
    if (formula_manager::RunFormulaEditor(g_manager_owner, g_manager_state, d, false)) {
        [self reload:nil];
        if (d.type == formula_manager::FormulaType::Tech &&
            g_manager_state && g_manager_state->hwnd)
            plat::InvalidateWindow(g_manager_state->hwnd);
    }
}

- (void)deleteFormula:(id)sender {
    (void)sender;
    const NSInteger row = g_manager_table.selectedRow;
    if (row < 0 || row >= (NSInteger)g_manager_items.size()) {
        plat::ShowAlert(L"公式管理器", L"请先选择一条公式");
        return;
    }
    const formula_manager::FormulaDef d = g_manager_items[(size_t)row];
    if (!plat::Confirm(L"公式管理器",
                       L"确定删除公式 “" + plat::Utf8ToWide(d.name) + L"” ？"))
        return;
    if (formula_manager::DeleteFormula(d.type, d.name)) {
        [self reload:nil];
        formula_manager::RefreshUserFormulas();
    } else {
        plat::ShowAlert(L"公式管理器", L"删除失败");
    }
}

- (void)newFormula:(id)sender {
    (void)sender;
    // 与 Windows 一致：只带类型，名称/源码留空由编辑器填写
    formula_manager::FormulaDef d;
    d.type = g_manager_type.indexOfSelectedItem == 1
                 ? formula_manager::FormulaType::Select
                 : formula_manager::FormulaType::Tech;
    if (formula_manager::RunFormulaEditor(g_manager_owner, g_manager_state, d, true)) {
        [self reload:nil];
        if (d.type == formula_manager::FormulaType::Tech &&
            g_manager_state && g_manager_state->hwnd)
            plat::InvalidateWindow(g_manager_state->hwnd);
    }
}

- (void)closePanel:(id)sender {
    (void)sender;
    [NSApp stopModal];
}

- (NSInteger)numberOfRowsInTableView:(NSTableView*)tableView {
    (void)tableView;
    return (NSInteger)g_manager_items.size();
}

- (NSView*)tableView:(NSTableView*)tableView viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    (void)column;
    if (row < 0 || row >= (NSInteger)g_manager_items.size()) return nil;
    const auto& d = g_manager_items[(size_t)row];
    NSString* title = [NSString stringWithFormat:@"%@  %@",
                       d.main ? @"[主图]" : @"[副图]",
                       [NSString stringWithUTF8String:d.name.c_str()]];
    NSTextField* label = [NSTextField labelWithString:title];
    label.font = [NSFont systemFontOfSize:13];
    label.lineBreakMode = NSLineBreakByTruncatingTail;
    return label;
}

- (void)windowWillClose:(NSNotification*)notification {
    (void)notification;
    [NSApp stopModal];
}

@end

@interface KLineFormulaEditorTarget : NSObject <NSWindowDelegate>
- (void)onOk:(id)sender;
- (void)onCancel:(id)sender;
- (void)onTest:(id)sender;
- (void)windowWillClose:(NSNotification*)notification;
@end

namespace {
NSPanel* g_editor_panel = nil;
NSTextField* g_editor_name = nil;
NSTextField* g_editor_desc = nil;
NSPopUpButton* g_editor_type = nil;
NSPopUpButton* g_editor_place = nil;
NSMutableArray* g_editor_param_fields = nil;
NSTextView* g_editor_source = nil;
NSTextField* g_editor_result = nil;
formula_manager::FormulaDef* g_editor_def = nullptr;
AppState* g_editor_state = nullptr;
BOOL g_editor_saved = NO;
}

@implementation KLineFormulaEditorTarget

- (void)onTest:(id)sender {
    (void)sender;
    formula_host::FormulaState probe;
    const std::string src = ToStdStr(g_editor_source.string);
    if (formula_host::ParseFormula(probe, src)) {
        g_editor_result.stringValue = @"公式编译通过";
    } else {
        g_editor_result.stringValue = [@"编译失败：" stringByAppendingString:
            [NSString stringWithUTF8String:probe.parse_error.c_str()]];
    }
}

- (void)onOk:(id)sender {
    (void)sender;
    formula_manager::FormulaDef def = *g_editor_def;
    def.name = TrimStr(ToStdStr(g_editor_name.stringValue));
    def.desc = TrimStr(ToStdStr(g_editor_desc.stringValue));
    def.type = g_editor_type.indexOfSelectedItem == 1
                   ? formula_manager::FormulaType::Select
                   : formula_manager::FormulaType::Tech;
    def.main = g_editor_place.indexOfSelectedItem == 1;
    def.source = ToStdStr(g_editor_source.string);

    def.params.clear();
    for (NSUInteger row = 0; row < 4; ++row) {
        NSTextField* pname = (NSTextField*)[g_editor_param_fields objectAtIndex:row * 4 + 0];
        NSTextField* pmin = (NSTextField*)[g_editor_param_fields objectAtIndex:row * 4 + 1];
        NSTextField* pmax = (NSTextField*)[g_editor_param_fields objectAtIndex:row * 4 + 2];
        NSTextField* pdef = (NSTextField*)[g_editor_param_fields objectAtIndex:row * 4 + 3];
        const std::string name = ToStdStr(pname.stringValue);
        if (name.empty()) continue;
        formula_manager::FormulaParam p;
        p.name = name;
        p.min = (float)pmin.stringValue.doubleValue;
        p.max = (float)pmax.stringValue.doubleValue;
        p.def = (float)pdef.stringValue.doubleValue;
        def.params.push_back(p);
    }

    if (def.name.empty()) {
        g_editor_result.stringValue = @"公式名称不能为空";
        return;
    }
    if (def.source.empty()) {
        g_editor_result.stringValue = @"公式源码不能为空";
        return;
    }
    if (!formula_manager::SaveFormula(def)) {
        g_editor_result.stringValue = @"保存失败";
        return;
    }
    *g_editor_def = def;
    formula_manager::ApplyFormula(g_editor_state, def);
    g_editor_saved = YES;
    [NSApp stopModal];
}

- (void)onCancel:(id)sender {
    (void)sender;
    g_editor_saved = NO;
    [NSApp stopModal];
}

- (void)windowWillClose:(NSNotification*)notification {
    (void)notification;
    [NSApp stopModal];
}

@end

namespace formula_manager {
namespace {

void (*g_changed_cb)() = nullptr;
std::vector<FormulaDef> g_user_formulas;

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> Split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == sep) { out.push_back(cur); cur.clear(); }
        else cur.push_back(ch);
    }
    out.push_back(cur);
    return out;
}

std::string U2U(const std::wstring& w) { return plat::WideToUtf8(w); }
std::wstring U2W(const std::string& s) { return plat::Utf8ToWide(s); }
NSString* NS(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
NSString* NSW(const std::wstring& s) { return [NSString stringWithUTF8String:U2U(s).c_str()]; }
std::string ToStd(NSString* s) { return s ? std::string(s.UTF8String ? s.UTF8String : "") : std::string(); }

std::string SafeFileName(const std::string& name) {
    std::string s;
    for (char ch : name) {
        if (std::strchr("/\\:*?\"<>|", ch)) s += '_';
        else s += ch;
    }
    s = Trim(s);
    return s.empty() ? "formula" : s;
}

std::string FormulaFilePath(FormulaType t, const std::string& name) {
    const std::string prefix = (t == FormulaType::Tech) ? "tech_" : "sel_";
    return FormulasDir() + "/" + prefix + SafeFileName(name) + ".txt";
}

bool NameMatch(const std::string& name, const std::wstring& text) {
    if (text.empty()) return true;
    std::string un = name;
    std::wstring ut = text;
    for (char& c : un) c = (char)std::toupper((unsigned char)c);
    for (wchar_t& c : ut) c = (wchar_t)std::towupper(c);
    return U2W(un).find(ut) != std::wstring::npos;
}

void EnsureSample() {
    if (!ListFormulas(FormulaType::Tech).empty() ||
        !ListFormulas(FormulaType::Select).empty()) return;
    FormulaDef d;
    d.type = FormulaType::Tech;
    d.name = "我的动量MTM";
    d.main = false;
    d.desc = "示例：动量指标（CLOSE-REF(CLOSE,N)）";
    d.params.push_back({"N", 1.f, 100.f, 12.f});
    d.params.push_back({"M", 1.f, 50.f, 6.f});
    d.source = "MTM:CLOSE-REF(CLOSE,N),COLORSTICK;\nMTMMA:MA(MTM,M);\n";
    SaveFormula(d);
}

} // namespace

std::string FormulasDir() {
    std::string dir = AppState::GetFormulaDir();
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

bool SaveFormula(const FormulaDef& def) {
    std::string content;
    content += "#TYPE: " + std::string(def.type == FormulaType::Tech ? "TECH" : "SELECT") + "\n";
    content += "#NAME: " + def.name + "\n";
    content += "#PLACE: " + std::string(def.main ? "MAIN" : "SUB") + "\n";
    content += "#DESC: " + def.desc + "\n";
    for (const auto& p : def.params) {
        char buf[192];
        std::snprintf(buf, sizeof(buf), "#PARAM: %s,%.6g,%.6g,%.6g\n",
                      p.name.c_str(), (double)p.min, (double)p.max, (double)p.def);
        content += buf;
    }
    content += "\n";
    content += def.source;
    if (!def.source.empty() && def.source.back() != '\n') content += "\n";

    FILE* fp = std::fopen(FormulaFilePath(def.type, def.name).c_str(), "wb");
    if (!fp) return false;
    std::fwrite(content.data(), 1, content.size(), fp);
    std::fclose(fp);
    NotifyFormulaChanged();
    return true;
}

bool LoadFormula(const std::string& path, FormulaDef& out) {
    FILE* fp = std::fopen(path.c_str(), "rb");
    if (!fp) return false;
    std::string content;
    char buf[8192];
    size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0) content.append(buf, n);
    std::fclose(fp);

    out = FormulaDef{};
    std::vector<std::string> lines;
    std::string cur;
    for (char ch : content) {
        if (ch == '\n') { lines.push_back(cur); cur.clear(); }
        else if (ch != '\r') cur += ch;
    }
    if (!cur.empty()) lines.push_back(cur);

    bool in_source = false;
    std::string source;
    for (const std::string& line : lines) {
        if (!in_source) {
            if (line.empty()) { in_source = true; continue; }
            if (line[0] == '#') {
                const size_t pos = line.find(':');
                if (pos != std::string::npos) {
                    const std::string key = Trim(line.substr(0, pos));
                    const std::string val = Trim(line.substr(pos + 1));
                    if (key == "#TYPE") out.type = (val == "SELECT") ? FormulaType::Select : FormulaType::Tech;
                    else if (key == "#NAME") out.name = val;
                    else if (key == "#PLACE") out.main = (val == "MAIN");
                    else if (key == "#DESC") out.desc = val;
                    else if (key == "#PARAM") {
                        const auto parts = Split(val, ',');
                        if (parts.size() >= 4) {
                            FormulaParam p;
                            p.name = Trim(parts[0]);
                            p.min = (float)std::atof(Trim(parts[1]).c_str());
                            p.max = (float)std::atof(Trim(parts[2]).c_str());
                            p.def = (float)std::atof(Trim(parts[3]).c_str());
                            out.params.push_back(p);
                        }
                    }
                }
                continue;
            }
            in_source = true;
        }
        source += line;
        source += '\n';
    }
    out.source = Trim(source);
    return true;
}

bool DeleteFormula(FormulaType type, const std::string& name) {
    std::error_code ec;
    const bool ok = std::filesystem::remove(FormulaFilePath(type, name), ec);
    if (ok) NotifyFormulaChanged();
    return ok;
}

std::vector<FormulaDef> ListFormulas(FormulaType type) {
    std::vector<FormulaDef> out;
    const std::string dir = FormulasDir();
    for (const std::string& fn : plat::ListFiles(dir, ".txt")) {
        FormulaDef d;
        if (LoadFormula(dir + "/" + fn, d) && d.type == type) out.push_back(std::move(d));
    }
    // 按名称排序：目录遍历顺序两端不一致，排序后列表完全对齐
    std::sort(out.begin(), out.end(),
              [](const FormulaDef& a, const FormulaDef& b) { return a.name < b.name; });
    return out;
}

bool RunFormulaEditor(plat::WindowHandle owner, AppState* state, FormulaDef& def, bool is_new) {
    (void)owner;
    @autoreleasepool {
        static KLineFormulaEditorTarget* target = nil;
        if (target == nil) target = [[KLineFormulaEditorTarget alloc] init];

        g_editor_def = &def;
        g_editor_state = state;
        g_editor_saved = NO;

        NSPanel* panel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, 700, 560)
                                                     styleMask:(NSWindowStyleMaskTitled |
                                                                NSWindowStyleMaskClosable |
                                                                NSWindowStyleMaskResizable)
                                                       backing:NSBackingStoreBuffered
                                                         defer:NO];
        panel.title = is_new ? @"新建公式" : @"修改公式";
        panel.delegate = target;
        panel.releasedWhenClosed = NO;
        NSView* content = panel.contentView;

        NSTextField* nameLabel = [NSTextField labelWithString:@"名称"];
        nameLabel.frame = NSMakeRect(20, 504, 50, 18);
        [content addSubview:nameLabel];
        g_editor_name = [[NSTextField alloc] initWithFrame:NSMakeRect(76, 498, 260, 24)];
        g_editor_name.stringValue = [NSString stringWithUTF8String:def.name.c_str()];
        [content addSubview:g_editor_name];

        NSTextField* typeLabel = [NSTextField labelWithString:@"类型"];
        typeLabel.frame = NSMakeRect(352, 504, 40, 18);
        [content addSubview:typeLabel];
        g_editor_type = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(396, 498, 130, 26) pullsDown:NO];
        [g_editor_type addItemsWithTitles:@[@"技术指标", @"条件选股"]];
        [g_editor_type selectItemAtIndex:def.type == FormulaType::Tech ? 0 : 1];
        [content addSubview:g_editor_type];

        NSTextField* placeLabel = [NSTextField labelWithString:@"画线"];
        placeLabel.frame = NSMakeRect(540, 504, 40, 18);
        [content addSubview:placeLabel];
        g_editor_place = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(584, 498, 96, 26) pullsDown:NO];
        [g_editor_place addItemsWithTitles:@[@"副图", @"主图"]];
        [g_editor_place selectItemAtIndex:def.main ? 1 : 0];
        [content addSubview:g_editor_place];

        NSTextField* descLabel = [NSTextField labelWithString:@"描述"];
        descLabel.frame = NSMakeRect(20, 470, 50, 18);
        [content addSubview:descLabel];
        g_editor_desc = [[NSTextField alloc] initWithFrame:NSMakeRect(76, 464, 604, 24)];
        g_editor_desc.stringValue = [NSString stringWithUTF8String:def.desc.c_str()];
        [content addSubview:g_editor_desc];

        NSTextField* paramTitle = [NSTextField labelWithString:@"参数表（参数名 / 最小 / 最大 / 默认，最多 4 组）"];
        paramTitle.frame = NSMakeRect(20, 438, 360, 18);
        [content addSubview:paramTitle];

        const char* headers[4] = { "参数名", "最小", "最大", "默认" };
        const float header_x[4] = { 76, 226, 316, 406 };
        for (int c = 0; c < 4; ++c) {
            NSTextField* h = [NSTextField labelWithString:
                [NSString stringWithUTF8String:headers[c]]];
            h.frame = NSMakeRect(header_x[c], 410, 120, 18);
            [content addSubview:h];
        }

        g_editor_param_fields = [[NSMutableArray alloc] init];
        for (int row = 0; row < 4; ++row) {
            const float y = 380.f - row * 26.f;
            const bool has = row < (int)def.params.size();
            for (int c = 0; c < 4; ++c) {
                NSTextField* f = [[NSTextField alloc] initWithFrame:NSMakeRect(header_x[c], y, 120, 22)];
                if (has) {
                    const auto& p = def.params[(size_t)row];
                    const std::string value = (c == 0) ? p.name
                                        : (c == 1) ? std::to_string(p.min)
                                        : (c == 2) ? std::to_string(p.max)
                                                    : std::to_string(p.def);
                    f.stringValue = [NSString stringWithUTF8String:value.c_str()];
                }
                [content addSubview:f];
                [g_editor_param_fields addObject:f];
                [f release];
            }
        }

        NSTextField* sourceLabel = [NSTextField labelWithString:@"公式源码"];
        sourceLabel.frame = NSMakeRect(20, 288, 80, 18);
        [content addSubview:sourceLabel];

        NSScrollView* scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(20, 48, 660, 232)];
        scroll.hasVerticalScroller = YES;
        scroll.borderType = NSBezelBorder;
        g_editor_source = [[NSTextView alloc] initWithFrame:scroll.bounds];
        g_editor_source.font = [NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular];
        g_editor_source.string = [NSString stringWithUTF8String:def.source.c_str()];
        g_editor_source.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        g_editor_source.richText = NO;
        scroll.documentView = g_editor_source;
        [content addSubview:scroll];

        g_editor_result = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 16, 420, 20)];
        g_editor_result.stringValue = @"";
        [content addSubview:g_editor_result];

        NSButton* test = [[NSButton alloc] initWithFrame:NSMakeRect(566, 10, 114, 30)];
        test.title = @"测试公式";
        test.bezelStyle = NSBezelStyleRounded;
        test.target = target;
        test.action = @selector(onTest:);
        [content addSubview:test];

        NSButton* ok = [[NSButton alloc] initWithFrame:NSMakeRect(470, 10, 88, 30)];
        ok.title = @"确定";
        ok.bezelStyle = NSBezelStyleRounded;
        ok.keyEquivalent = @"\r";
        ok.target = target;
        ok.action = @selector(onOk:);
        [content addSubview:ok];

        NSButton* cancel = [[NSButton alloc] initWithFrame:NSMakeRect(376, 10, 88, 30)];
        cancel.title = @"取消";
        cancel.bezelStyle = NSBezelStyleRounded;
        cancel.keyEquivalent = @"\033";
        cancel.target = target;
        cancel.action = @selector(onCancel:);
        [content addSubview:cancel];

        [panel center];
        if (std::getenv("KLINE_UI_SMOKE_EDITOR") != nullptr) {
            const char* delay_env = std::getenv("KLINE_UI_SMOKE_DELAY");
            const double delay = delay_env ? std::atof(delay_env) : 0.4;
            [target performSelector:@selector(onCancel:) withObject:nil afterDelay:delay];
        }
        [NSApp runModalForWindow:panel];
        [panel orderOut:nil];

        const bool saved = g_editor_saved != NO;
        [cancel release];
        [ok release];
        [test release];
        [g_editor_result release];
        g_editor_result = nil;
        [g_editor_source release];
        g_editor_source = nil;
        [scroll release];
        [g_editor_param_fields release];
        g_editor_param_fields = nil;
        [g_editor_place release];
        g_editor_place = nil;
        [g_editor_type release];
        g_editor_type = nil;
        [g_editor_desc release];
        g_editor_desc = nil;
        [g_editor_name release];
        g_editor_name = nil;
        [panel release];
        g_editor_def = nullptr;
        g_editor_state = nullptr;
        return saved;
    }
}

void RunFormulaManager(plat::WindowHandle owner, AppState* state) {
    EnsureSample();
    RefreshUserFormulas();
    @autoreleasepool {
        g_manager_state = state;
        g_manager_owner = owner;

        static KLineFormulaManagerTarget* target = nil;
        if (target == nil) target = [[KLineFormulaManagerTarget alloc] init];

        NSPanel* panel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, 600, 440)
                                                     styleMask:(NSWindowStyleMaskTitled |
                                                                NSWindowStyleMaskClosable |
                                                                NSWindowStyleMaskResizable)
                                                       backing:NSBackingStoreBuffered
                                                         defer:NO];
        panel.title = @"公式管理器";
        panel.delegate = target;
        panel.releasedWhenClosed = NO;
        panel.minSize = NSMakeSize(520, 360);
        NSView* content = panel.contentView;

        NSTextField* typeLabel = [NSTextField labelWithString:@"公式类别"];
        typeLabel.frame = NSMakeRect(14, 400, 80, 18);
        [content addSubview:typeLabel];

        g_manager_type = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(96, 394, 160, 26) pullsDown:NO];
        [g_manager_type addItemsWithTitles:@[@"技术指标公式", @"条件选股公式"]];
        g_manager_type.target = target;
        g_manager_type.action = @selector(reload:);
        [content addSubview:g_manager_type];

        NSScrollView* scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(14, 58, 420, 326)];
        scroll.borderType = NSBezelBorder;
        scroll.hasVerticalScroller = YES;
        g_manager_table = [[NSTableView alloc] initWithFrame:scroll.bounds];
        g_manager_table.headerView = nil;
        g_manager_table.rowHeight = 26;
        g_manager_table.allowsEmptySelection = NO;
        g_manager_table.dataSource = target;
        g_manager_table.delegate = target;
        g_manager_table.target = target;
        g_manager_table.doubleAction = @selector(applyFormula:);
        NSTableColumn* column = [[NSTableColumn alloc] initWithIdentifier:@"formula"];
        column.width = 400;
        [g_manager_table addTableColumn:column];
        [column release];
        scroll.documentView = g_manager_table;
        [content addSubview:scroll];

        NSButton* apply = [[NSButton alloc] initWithFrame:NSMakeRect(448, 340, 136, 32)];
        apply.title = @"应用";
        apply.bezelStyle = NSBezelStyleRounded;
        apply.keyEquivalent = @"\r";
        apply.target = target;
        apply.action = @selector(applyFormula:);
        [content addSubview:apply];

        NSButton* modify = [[NSButton alloc] initWithFrame:NSMakeRect(448, 300, 136, 32)];
        modify.title = @"修改";
        modify.bezelStyle = NSBezelStyleRounded;
        modify.target = target;
        modify.action = @selector(modifyFormula:);
        [content addSubview:modify];

        NSButton* del = [[NSButton alloc] initWithFrame:NSMakeRect(448, 260, 136, 32)];
        del.title = @"删除";
        del.bezelStyle = NSBezelStyleRounded;
        del.target = target;
        del.action = @selector(deleteFormula:);
        [content addSubview:del];

        NSButton* create = [[NSButton alloc] initWithFrame:NSMakeRect(448, 220, 136, 32)];
        create.title = @"新建";
        create.bezelStyle = NSBezelStyleRounded;
        create.target = target;
        create.action = @selector(newFormula:);
        [content addSubview:create];

        NSButton* close = [[NSButton alloc] initWithFrame:NSMakeRect(448, 12, 136, 32)];
        close.title = @"关闭";
        close.bezelStyle = NSBezelStyleRounded;
        close.target = target;
        close.action = @selector(closePanel:);
        [content addSubview:close];

        [target reload:nil];
        [panel center];
        if (std::getenv("KLINE_UI_SMOKE") != nullptr) {
            std::fprintf(stderr, "[ui] formula-manager window id=%d rows=%d\n",
                         (int)panel.windowNumber, (int)g_manager_items.size());
        }
        // 自动化冒烟：KLINE_UI_SMOKE=1 时自动关闭面板，用于验证界面生命周期不崩溃
        if (std::getenv("KLINE_UI_SMOKE") != nullptr) {
            const char* delay_env = std::getenv("KLINE_UI_SMOKE_DELAY");
            const double delay = delay_env ? std::atof(delay_env) : 0.4;
            [target performSelector:@selector(closePanel:) withObject:nil afterDelay:delay];
        }
        [NSApp runModalForWindow:panel];
        [panel orderOut:nil];

        [close release];
        [create release];
        [del release];
        [modify release];
        [apply release];
        [scroll release];
        [g_manager_table release];
        g_manager_table = nil;
        [g_manager_type release];
        g_manager_type = nil;
        [panel release];

        RefreshUserFormulas();
        if (state && state->hwnd) plat::InvalidateWindow(state->hwnd);
    }
}

bool FindFormulaDef(const std::string& name, FormulaDef& out) {
    if (name.empty()) return false;
    std::string key = name;
    for (char& c : key) c = (char)std::toupper((unsigned char)c);
    for (int t = 0; t < 2; ++t) {
        const FormulaType type = t == 0 ? FormulaType::Tech : FormulaType::Select;
        for (const FormulaDef& d : ListFormulas(type)) {
            std::string cur = d.name;
            for (char& c : cur) c = (char)std::toupper((unsigned char)c);
            if (cur == key) { out = d; return true; }
        }
    }
    return false;
}

void ApplyFormula(AppState* state, const FormulaDef& def) {
    if (!state || Trim(def.source).empty()) return;
    formula_host::FormulaState f;
    if (!formula_host::ParseFormula(f, def.source)) {
        plat::ShowAlert(L"公式管理器", L"应用失败：" + U2W(f.parse_error));
        return;
    }
    f.enabled = f.parsed_ok;
    f.placement_main = def.main;
    f.def_name = def.name;
    f.user_params.clear();
    for (const auto& p : def.params) f.user_params[p.name] = p.def;

    for (auto& existing : state->formulas) {
        if (existing.def_name == def.name) {
            existing = std::move(f);
            indicator_manager::RebuildFormula(*state);
            indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
            if (state->hwnd) plat::InvalidateWindow(state->hwnd);
            return;
        }
    }
    state->formulas.push_back(std::move(f));
    indicator_manager::RebuildFormula(*state);
    indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
    if (state->hwnd) plat::InvalidateWindow(state->hwnd);
}

void EditCurrentFormula(plat::WindowHandle owner, AppState* state) {
    if (!state) return;
    const int idx = state->context_formula_index;
    if (idx < 0 || idx >= (int)state->formulas.size()) return;
    FormulaDef d;
    if (!FindFormulaDef(state->formulas[(size_t)idx].def_name, d)) {
        RunFormulaManager(owner, state);
        return;
    }
    RunFormulaEditor(owner, state, d, false);
}

void RemoveCurrentFormula(AppState* state) {
    if (!state) return;
    const int idx = state->context_formula_index;
    if (idx < 0 || idx >= (int)state->formulas.size()) return;
    state->formulas.erase(state->formulas.begin() + idx);
    if (state->context_formula_index >= (int)state->formulas.size())
        state->context_formula_index = -1;
    indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
    if (state->hwnd) plat::InvalidateWindow(state->hwnd);
}

void RegisterFormulaChangedCallback(void (*cb)()) { g_changed_cb = cb; }
void NotifyFormulaChanged() { if (g_changed_cb) g_changed_cb(); }

void RefreshUserFormulas() {
    g_user_formulas.clear();
    auto tech = ListFormulas(FormulaType::Tech);
    auto sel = ListFormulas(FormulaType::Select);
    g_user_formulas.insert(g_user_formulas.end(), tech.begin(), tech.end());
    g_user_formulas.insert(g_user_formulas.end(), sel.begin(), sel.end());
}

int FormulaCount() { return (int)g_user_formulas.size(); }

std::wstring FormulaDisplayName(int index) {
    if (index < 0 || index >= (int)g_user_formulas.size()) return {};
    return U2W(g_user_formulas[(size_t)index].name);
}

bool FormulaIsMain(int index) {
    if (index < 0 || index >= (int)g_user_formulas.size()) return false;
    return g_user_formulas[(size_t)index].main;
}

std::vector<int> SearchFormulas(const std::wstring& text) {
    std::vector<int> out;
    for (int i = 0; i < (int)g_user_formulas.size(); ++i) {
        if (NameMatch(g_user_formulas[(size_t)i].name, text)) out.push_back(i);
    }
    return out;
}

int FindFormulaByName(const std::wstring& text) {
    std::wstring ut = text;
    for (wchar_t& c : ut) c = (wchar_t)std::towupper(c);
    for (int i = 0; i < (int)g_user_formulas.size(); ++i) {
        std::string n = g_user_formulas[(size_t)i].name;
        for (char& c : n) c = (char)std::toupper((unsigned char)c);
        if (U2W(n) == ut) return i;
    }
    return -1;
}

void ApplyUserFormulaByIndex(AppState* state, int index) {
    if (!state || index < 0 || index >= (int)g_user_formulas.size()) return;
    ApplyFormula(state, g_user_formulas[(size_t)index]);
    if (state->hwnd) plat::InvalidateWindow(state->hwnd);
}

} // namespace formula_manager
