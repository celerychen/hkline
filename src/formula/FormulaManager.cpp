// 公式管理器 / 编辑器（通达信式）—— 原生 Win32 控件模态对话框实现
#include "FormulaManager.h"

#include <algorithm>
#include "platform/fs_util.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cwctype>
#include <map>
#include <set>
#include <vector>
#include <windows.h>

#include "SymbolIndex.h"                 // symbol_index::NameOf（CODELIKE/NAMELIKE 的匹配对象）
#include "formula/host/FormulaHost.h"   // formula_host::ParseFormula / FormulaState
#include "formula/dsl/Evaluator.h"               // dsl::Evaluator / EvalResult / Formula
#include "formula/dsl/Parser.h"                  // dsl::ParseSource（插入函数列表抽输出线）
#include "formula/dsl/UserFormula.h"             // dsl::ExtractOutputs（用户公式输出线名）
#include "IndicatorManager.h"            // indicator_manager::RebuildFormula（应用后立刻求值）
#include "indicators/fiv_ts/dsl/DslTypes.h"  // fivts_dsl::RegistrySize/RegistryAt（插入函数列表）

namespace formula_manager {

// ---- 公式变更回调（宿主注册清引用缓存）----
static void (*g_formula_changed_cb)() = nullptr;
void RegisterFormulaChangedCallback(void (*cb)()) { g_formula_changed_cb = cb; }
void NotifyFormulaChanged() { if (g_formula_changed_cb) g_formula_changed_cb(); }

// 前向声明（定义位于文件末尾，供 RunFormula* 调用）
void RegisterEditorClass();
void RegisterManagerClass();
void RegisterFnListClass();
// 「插入函数」对话框：选中返回 true，并回填函数名与参数个数
bool RunFunctionPicker(HWND owner, std::string& out_name, int& out_nargs);
// 把函数插到源码编辑框光标处（定义在插入函数对话框段）
static void InsertFunctionAtCaret(HWND hEdit, const std::string& name, int nargs);

static const wchar_t* g_editor_class  = L"FMEditorCls";
static const wchar_t* g_manager_class = L"FMManagerCls";
static const wchar_t* g_fnlist_class  = L"FMFnListCls";
static bool g_editor_reg  = false;
static bool g_manager_reg = false;
static bool g_fnlist_reg  = false;

// ============================================================
// 小工具：文本 / 控件
// ============================================================
std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> Split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == sep) { out.push_back(cur); cur.clear(); }
        else cur += ch;
    }
    out.push_back(cur);
    return out;
}

std::string W2U(const wchar_t* w) {
    if (!w) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string s(n - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring U2W(const std::string& u) {
    return plat::Utf8ToWide(u);
}

// 换行归一化：内部统一用 LF(\n)，但 Windows 多行 EDIT 控件只认 CRLF(\r\n) 换行，
// 孤立 \n 会被当成普通字符 → 源码在编辑框里挤成一行。故进出编辑框时互转。
static std::string ToCRLF(const std::string& s) {
    std::string o; o.reserve(s.size() + 16);
    for (size_t i = 0; i < s.size(); ) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') { o += "\r\n"; i += 2; }
        else if (s[i] == '\n') { o += "\r\n"; ++i; }
        else if (s[i] == '\r') { o += "\r\n"; ++i; }
        else { o += s[i]; ++i; }
    }
    return o;
}
static std::string ToLF(const std::string& s) {
    std::string o; o.reserve(s.size());
    for (size_t i = 0; i < s.size(); ) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') { o += '\n'; i += 2; }
        else if (s[i] == '\r') { o += '\n'; ++i; }
        else { o += s[i]; ++i; }
    }
    return o;
}

HINSTANCE GetInst(HWND h) { return (HINSTANCE)GetWindowLongPtrW(h, GWLP_HINSTANCE); }

// ============================================================
// 配色（现代浅色主题）：窗口背景 / 卡片 / 文字 / 主色
// ============================================================
static const COLORREF kClrBg       = RGB(237, 242, 248);   // 窗体底色（浅蓝灰）
static const COLORREF kClrCard     = RGB(255, 255, 255);   // 输入区/按钮底色（白）
static const COLORREF kClrText     = RGB(33,  47,  68);    // 主文字（深蓝灰）
static const COLORREF kClrTextDim  = RGB(122, 136, 156);   // 次要/禁用文字
static const COLORREF kClrAccent   = RGB(41, 110, 190);    // 主色（实心按钮）
static const COLORREF kClrAccentHi = RGB(58, 134, 221);    // 主色（按下）
static const COLORREF kClrBorder   = RGB(198, 209, 224);   // 次要按钮描边

static const COLORREF kClrCardEdge = RGB(214, 223, 234);   // 卡片描边

static HBRUSH g_br_bg   = nullptr;
static HBRUSH g_br_card = nullptr;
HBRUSH BgBrush()   { if (!g_br_bg)   g_br_bg   = CreateSolidBrush(kClrBg);   return g_br_bg; }
HBRUSH CardBrush() { if (!g_br_card) g_br_card = CreateSolidBrush(kClrCard); return g_br_card; }

// 自绘（BS_OWNERDRAW）按钮的 ID 集合：主按钮 = 实心主色，其余 = 白底描边
static std::set<int> g_primary_btns;
static HWND g_hover_btn = nullptr;      // 当前鼠标悬停的按钮（自绘用）

// 圆角矩形填充 + 描边（卡片 / 按钮共用）
static void FillRound(HDC dc, const RECT& r, COLORREF fill, COLORREF edge, int radius) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN   pn = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ old_br = SelectObject(dc, br);
    HGDIOBJ old_pn = SelectObject(dc, pn);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, old_pn); DeleteObject(pn);
    SelectObject(dc, old_br); DeleteObject(br);
}

// ---- 白色分区卡片：窗口背景上按区域画（每个对话框创建控件前登记）----
// 按窗口句柄分开存：管理器打开编辑器时两者会同时存在，
// 若共用一份列表，后开的对话框会覆写卡片，导致先开的那个重绘时画错。
struct CardRect { int x = 0, y = 0, w = 0, h = 0; };
static std::map<HWND, std::vector<CardRect>> g_cards;
static void ClearCards(HWND owner) { g_cards[owner].clear(); }
static void AddCard(HWND owner, int x, int y, int w, int ht) {
    g_cards[owner].push_back(CardRect{x, y, w, ht});
}

// 鼠标悬停跟踪：让自绘按钮有 hover 态（比系统灰按钮更像现代 UI）
static void UpdateHover(HWND parent, int x, int y) {
    POINT pt{ (LONG)x, (LONG)y };
    HWND under = ChildWindowFromPoint(parent, pt);
    if (under == parent) under = nullptr;
    if (under == g_hover_btn) return;
    HWND old = g_hover_btn;
    g_hover_btn = under;
    if (old)   InvalidateRect(old, nullptr, TRUE);
    if (under) InvalidateRect(under, nullptr, TRUE);
}

HFONT g_font = nullptr;
void InitFont() {
    if (g_font) return;
    // 用 Segoe UI / 微软雅黑 代替系统默认 GUI 字体，观感更现代
    g_font = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    if (!g_font) g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}

void SetCtrlFont(HWND h) { SendMessageW(h, WM_SETFONT, (WPARAM)g_font, TRUE); }

// 自绘按钮：圆角 + 主色实心（primary）/ 白底描边（普通），带按下与悬停态
void DrawOwnerButton(const DRAWITEMSTRUCT* dis) {
    if (!dis || dis->CtlType != ODT_BUTTON) return;
    const bool primary  = g_primary_btns.count(dis->CtlID) > 0;
    const bool pressed  = (dis->itemState & ODS_SELECTED) != 0;
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    const bool hover    = (dis->hwndItem == g_hover_btn) && !pressed && !disabled;

    HDC  dc = dis->hDC;
    RECT r  = dis->rcItem;

    COLORREF fill = kClrCard, edge = kClrBorder, text = kClrText;
    if (disabled) {
        fill = RGB(230, 234, 240); edge = kClrBorder; text = kClrTextDim;
    } else if (primary) {
        if (pressed)     { fill = kClrAccentHi; edge = fill; }
        else if (hover)  { fill = kClrAccentHi; edge = fill; }
        else             { fill = kClrAccent;   edge = fill; }
        text = RGB(255, 255, 255);
    } else {
        if (pressed)     { fill = RGB(222, 233, 247); edge = kClrAccent; text = kClrAccent; }
        else if (hover)  { fill = RGB(240, 246, 253); edge = kClrAccent; text = kClrAccent; }
        else             { fill = kClrCard;           edge = kClrBorder; }
    }

    FillRound(dc, r, fill, edge, 6);

    // 主按钮加一道细的内高光，观感更立体
    if (primary && !disabled) {
        RECT hi{ r.left + 1, r.top + 1, r.right - 1, r.top + (r.bottom - r.top) / 2 };
        FillRound(dc, hi, RGB(255, 255, 255), fill, 5);
        // 上半淡光：用半透明不可行，改为浅一档的主色实色
        HBRUSH hb = CreateSolidBrush(RGB(72, 140, 220));
        HBRUSH hb2 = CreateSolidBrush(fill);
        HGDIOBJ o1 = SelectObject(dc, hb);
        HPEN hp = CreatePen(PS_NULL, 1, fill);
        HGDIOBJ o2 = SelectObject(dc, hp);
        RoundRect(dc, hi.left, hi.top, hi.right, hi.bottom, 5, 5);
        SelectObject(dc, o2); DeleteObject(hp);
        SelectObject(dc, o1); DeleteObject(hb); DeleteObject(hb2);
    }

    wchar_t buf[128] = {0};
    GetWindowTextW(dis->hwndItem, buf, 128);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, text);
    DrawTextW(dc, buf, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// 对话框共用的绘制/配色消息处理；返回 -1 表示未处理（调用方继续走 DefWindowProc）。
// 注意：WM_CTLCOLOR* 的返回值本身就是画刷句柄，故不能用 bool 承接。
LRESULT HandleThemeMessage(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ERASEBKGND) {
        // 底色 + 顶部主色装饰条（3px）+ 各分区白色圆角卡片
        HDC dc = (HDC)w;
        RECT r; GetClientRect(h, &r);
        FillRect(dc, &r, BgBrush());
        RECT top{ r.left, r.top, r.right, r.top + 3 };
        HBRUSH ab = CreateSolidBrush(kClrAccent);
        FillRect(dc, &top, ab);
        DeleteObject(ab);
        auto it = g_cards.find(h);
        if (it != g_cards.end()) for (const CardRect& c : it->second) {
            RECT cr{ c.x, c.y, c.x + c.w, c.y + c.h };
            FillRound(dc, cr, kClrCard, kClrCardEdge, 8);
        }
        return 1;
    }
    if (m == WM_MOUSEMOVE) {
        POINT pt; GetCursorPos(&pt); ScreenToClient(h, &pt);
        UpdateHover(h, (int)pt.x, (int)pt.y);
        return 0;
    }
    if (m == WM_CTLCOLORSTATIC) {
        // 静态文字/单选按钮/分组框：返回**空画刷** + 透明模式，由控件直接透出底层
        // （白卡片或窗口底色）。返回实色刷会在卡片上糊出一块背景色方块。
        HDC dc = (HDC)w;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, kClrText);
        return (LRESULT)GetStockObject(NULL_BRUSH);
    }
    if (m == WM_CTLCOLOREDIT || m == WM_CTLCOLORLISTBOX) {
        HDC dc = (HDC)w;
        SetBkColor(dc, kClrCard);
        SetTextColor(dc, kClrText);
        return (LRESULT)CardBrush();
    }
    if (m == WM_DRAWITEM) {
        DrawOwnerButton((const DRAWITEMSTRUCT*)l);
        return TRUE;
    }
    return -1;
}

HWND MakeStatic(HWND parent, int id, const wchar_t* text, int x, int y, int w, int ht) {
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
                           x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
HWND MakeEdit(HWND parent, int id, const wchar_t* text, int x, int y, int w, int ht, bool multi = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL;
    if (multi) style |= ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL | WS_HSCROLL;
    HWND h = CreateWindowW(L"EDIT", text, style, x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
// 所有按钮统一走 BS_OWNERDRAW（系统灰按钮是界面显旧的主因）：
// primary=true 实心主色，其余白底描边 + 悬停态
HWND MakeButton(HWND parent, int id, const wchar_t* text, int x, int y, int w, int ht,
                bool primary = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW;
    if (primary) g_primary_btns.insert(id);
    HWND h = CreateWindowW(L"BUTTON", text, style,
                           x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
HWND MakeCombo(HWND parent, int id, int x, int y, int w, int ht) {
    HWND h = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                           x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
HWND MakeGroup(HWND parent, int id, const wchar_t* text, int x, int y, int w, int ht) {
    HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                           x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
HWND MakeRadio(HWND parent, int id, const wchar_t* text, int x, int y, int w, int ht, bool first) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON;
    if (first) style |= WS_GROUP;
    HWND h = CreateWindowW(L"BUTTON", text, style, x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}
HWND MakeList(HWND parent, int id, int x, int y, int w, int ht) {
    HWND h = CreateWindowW(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | LBS_NOTIFY | LBS_HASSTRINGS,
                           x, y, w, ht, parent, (HMENU)(INT_PTR)id, GetInst(parent), nullptr);
    SetCtrlFont(h); return h;
}

std::string GetEdit(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring w(n + 1, 0);
    GetWindowTextW(h, &w[0], n + 1);
    return ToLF(W2U(w.c_str()));
}
void SetEdit(HWND h, const std::string& u) { SetWindowTextW(h, U2W(ToCRLF(u)).c_str()); }

// ============================================================
// 公式库文件读写
// ============================================================
std::string FormulasDir() {
    std::string dir = AppState::GetFormulaDir();
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir;
}

std::string SafeFileName(const std::string& name) {
    std::string s;
    for (char ch : name) {
        if (strchr("/\\:*?\"<>|", ch)) s += '_';
        else s += ch;
    }
    s = Trim(s);
    if (s.empty()) s = "formula";
    return s;
}

std::string FormulaFilePath(FormulaType t, const std::string& name) {
    std::string prefix = (t == FormulaType::Tech) ? "tech_" : "sel_";
    return FormulasDir() + "\\" + prefix + SafeFileName(name) + ".txt";
}

bool SaveFormula(const FormulaDef& def) {
    std::string path = FormulaFilePath(def.type, def.name);
    std::string content;
    content += "#TYPE: " + std::string(def.type == FormulaType::Tech ? "TECH" : "SELECT") + "\n";
    content += "#NAME: " + def.name + "\n";
    content += "#PLACE: " + std::string(def.main ? "MAIN" : "SUB") + "\n";
    content += "#DESC: " + def.desc + "\n";
    for (const auto& p : def.params) {
        char buf[160];
        snprintf(buf, sizeof(buf), "#PARAM: %s,%.6g,%.6g,%.6g\n",
                 p.name.c_str(), (double)p.min, (double)p.max, (double)p.def);
        content += buf;
    }
    content += "\n";
    content += def.source;
    if (!def.source.empty() && def.source.back() != '\n') content += "\n";
    content = ToCRLF(content);   // 落盘统一 CRLF（记事本/其他编辑器友好）

    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    fwrite(content.data(), 1, content.size(), f);
    fclose(f);
    NotifyFormulaChanged();   // 源码变化 → 通知宿主清引用缓存
    return true;
}

bool LoadFormula(const std::string& path, FormulaDef& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::string content;
    char buf[8192];
    size_t r;
    while ((r = fread(buf, 1, sizeof(buf), f)) > 0) content.append(buf, r);
    fclose(f);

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
    for (auto& line : lines) {
        if (!in_source) {
            if (line.empty()) { in_source = true; continue; }
            if (!line.empty() && line[0] == '#') {
                size_t pos = line.find(':');
                if (pos != std::string::npos) {
                    std::string key = Trim(line.substr(0, pos));
                    std::string val = Trim(line.substr(pos + 1));
                    if (key == "#TYPE")        out.type = (val == "SELECT") ? FormulaType::Select : FormulaType::Tech;
                    else if (key == "#NAME")   out.name = val;
                    else if (key == "#PLACE")  out.main = (val == "MAIN");
                    else if (key == "#DESC")   out.desc = val;
                    else if (key == "#PARAM") {
                        std::vector<std::string> parts = Split(val, ',');
                        if (parts.size() >= 4) {
                            FormulaParam p;
                            p.name = Trim(parts[0]);
                            p.min  = (float)atof(Trim(parts[1]).c_str());
                            p.max  = (float)atof(Trim(parts[2]).c_str());
                            p.def  = (float)atof(Trim(parts[3]).c_str());
                            out.params.push_back(p);
                        }
                    }
                }
                continue;
            }
            in_source = true;
            source += line; source += '\n';
            continue;
        }
        source += line; source += '\n';
    }
    out.source = Trim(source);
    return true;
}

bool DeleteFormula(FormulaType type, const std::string& name) {
    std::string path = FormulaFilePath(type, name);
    const bool ok = DeleteFileA(path.c_str()) != 0;
    if (ok) NotifyFormulaChanged();   // 公式消失 → 通知宿主清引用缓存
    return ok;
}

std::vector<FormulaDef> ListFormulas(FormulaType type) {
    std::vector<FormulaDef> res;
    const std::string dir = FormulasDir();
    for (const std::string& fn : plat::ListFiles(dir, ".txt")) {
        FormulaDef d;
        if (LoadFormula(dir + "\\" + fn, d) && d.type == type) res.push_back(std::move(d));
    }
    // 按名称排序：目录遍历顺序在 Windows/macOS 上不一致，排序后两端列表完全对齐
    std::sort(res.begin(), res.end(),
              [](const FormulaDef& a, const FormulaDef& b) { return a.name < b.name; });
    return res;
}

void EnsureSample() {
    if (!ListFormulas(FormulaType::Tech).empty() || !ListFormulas(FormulaType::Select).empty())
        return;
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

// ============================================================
// 编译 / 求值校验（编辑器「测试公式」+ 应用前校验）
// ============================================================
void TestAndReport(AppState* state, const FormulaDef& def, std::wstring& out_msg) {
    if (Trim(def.source).empty()) {
        out_msg = L"编译失败：公式内容为空";
        return;
    }
    formula_host::FormulaState tmp;
    if (!formula_host::ParseFormula(tmp, def.source)) {
        out_msg = L"编译失败：" + U2W(tmp.parse_error);
        return;
    }
    auto md = state->LockMarketData();
    if (!md || md->frame.close.empty()) {
        out_msg = L"语法校验通过（当前无行情，未执行求值）";
        return;
    }
    dsl::Evaluator ev(md->frame, tmp.formula);
    ev.SetResolver(formula_host::GetDepResolver());   // 引用其他用户公式（如 MADEG(P1)）必需，否则报「未知的函数」
    ev.SetSymbol(state->data_symbol, plat::WideToUtf8(symbol_index::NameOf(state->data_symbol)));
    for (const auto& p : def.params) ev.SetParam(p.name, p.def);
    dsl::EvalResult res;
    if (!ev.Run(res)) {
        out_msg = L"求值失败：第" + std::to_wstring(res.line) + L"行 " + U2W(res.message);
        return;
    }
    if (res.output_slots().empty()) {
        out_msg = L"编译失败：公式没有任何输出（请至少写一个输出语句，例如 NAME:EXPR;）";
        return;
    }
    const int out_n = (int)res.output_slots().size();
    if (def.type == FormulaType::Select) {
        int slot = res.output_slots().empty() ? -1 : (int)res.output_slots()[0];
        int triggered = 0;
        if (slot >= 0) {
            const float* d = res.data((size_t)slot);
            const size_t n = res.length((size_t)slot);
            for (size_t i = 0; i < n; ++i) if (d[i] >= 0.5f) ++triggered;
        }
        out_msg = L"编译成功：条件输出 " + std::to_wstring(out_n) + L" 条；当前个股满足条件 K 线 "
                + std::to_wstring(triggered) + L" / " + std::to_wstring((int)md->frame.close.size());
    } else {
        out_msg = L"编译成功：输出线 " + std::to_wstring(out_n) + L" 条";
    }
}

// ============================================================
// 应用公式到图表（单活动槽，复用现有渲染管线）
// ============================================================
void ApplyFormula(AppState* state, const FormulaDef& def) {   // 公开接口（headless --formula 复用）
    if (Trim(def.source).empty()) {
        MessageBoxW(nullptr, L"应用失败：公式内容为空", L"公式管理器", MB_ICONWARNING);
        return;
    }
    formula_host::FormulaState f;
    if (!formula_host::ParseFormula(f, def.source)) {
        MessageBoxW(nullptr, U2W("应用失败：" + f.parse_error).c_str(),
                    L"公式管理器", MB_ICONWARNING);
        return;
    }
    f.enabled         = f.parsed_ok;
    f.placement_main  = def.main;
    f.def_name        = def.name;      // 右键「修改参数」据此回读定义
    f.user_params.clear();
    for (const auto& p : def.params) f.user_params[p.name] = p.def;
    // 同名公式已应用则原地更新（避免重复开副图），否则追加一条 → 各自独立副图（任务 #80）
    for (auto& existing : state->formulas) {
        if (existing.def_name == def.name) {
            existing = std::move(f);
            indicator_manager::RebuildFormula(*state);
            indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
            if (state->hwnd) InvalidateRect(static_cast<HWND>(state->hwnd), nullptr, FALSE);
            return;
        }
    }
    state->formulas.push_back(std::move(f));
    // 应用后立刻用当前行情求值，否则 result 为空 -> 图上不画线
    indicator_manager::RebuildFormula(*state);
    // 重新分配子图矩形：公式作为新子图需要独立的一格（否则 BuildFrame 读
    // state.sub_rects 越界，会把线画到成交量等已有子图上）。在 BuildFrame 顶部
    // 也做了防御性 LayoutPanes，这里先算好，保证本帧即可正确分格。
    indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
    // 通知主窗口重绘（布局会按 formula.enabled 重新分配副图区）
    if (state->hwnd) InvalidateRect(static_cast<HWND>(state->hwnd), nullptr, FALSE);
}

// ============================================================
// 图上公式的右键操作：修改参数 / 删除指标
// ============================================================
bool FindFormulaDef(const std::string& name, FormulaDef& out) {
    if (name.empty()) return false;
    std::string key = name;
    for (char& ch : key) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    for (int t = 0; t < 2; ++t) {
        const FormulaType type = (t == 0) ? FormulaType::Tech : FormulaType::Select;
        for (const FormulaDef& d : ListFormulas(type)) {
            std::string cur = d.name;
            for (char& ch : cur) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
            if (cur == key) { out = d; return true; }
        }
    }
    return false;
}

void EditCurrentFormula(plat::WindowHandle owner, AppState* state) {
    if (!state) return;
    const int idx = state->context_formula_index;
    if (idx < 0 || idx >= (int)state->formulas.size()) return;
    FormulaDef d;
    if (!FindFormulaDef(state->formulas[(size_t)idx].def_name, d)) {
        // 图上挂的公式在库里找不到了（被删），退回管理器让用户重新挑一个
        RunFormulaManager(owner, state);
        return;
    }
    if (RunFormulaEditor(owner, state, d, false)) {
        // 编辑器「确定」内部已 SaveFormula + ApplyFormula；这里只需保证重绘
        if (state->hwnd) InvalidateRect(static_cast<HWND>(state->hwnd), nullptr, FALSE);
    }
}

void RemoveCurrentFormula(AppState* state) {
    if (!state) return;
    const int idx = state->context_formula_index;
    if (idx < 0 || idx >= (int)state->formulas.size()) return;
    state->formulas.erase(state->formulas.begin() + idx);   // 公式文件保留，可在管理器里重新应用
    if (state->context_formula_index >= (int)state->formulas.size())
        state->context_formula_index = -1;
    indicator_manager::LayoutPanes(*state, state->client_w, state->client_h);
    if (state->hwnd) InvalidateRect(static_cast<HWND>(state->hwnd), nullptr, FALSE);
}

// ============================================================
// 用户公式缓存（供键盘精灵按名字调出用户写的指标）
// ============================================================
static std::vector<FormulaDef> g_user_formulas;

void RefreshUserFormulas() {
    g_user_formulas.clear();
    auto tech = ListFormulas(FormulaType::Tech);
    auto sel  = ListFormulas(FormulaType::Select);
    g_user_formulas.insert(g_user_formulas.end(), tech.begin(), tech.end());
    g_user_formulas.insert(g_user_formulas.end(), sel.begin(), sel.end());
}

int FormulaCount() { return (int)g_user_formulas.size(); }

std::wstring FormulaDisplayName(int index) {
    if (index < 0 || index >= (int)g_user_formulas.size()) return L"";
    return U2W(g_user_formulas[(size_t)index].name);
}

bool FormulaIsMain(int index) {
    if (index < 0 || index >= (int)g_user_formulas.size()) return false;
    return g_user_formulas[(size_t)index].main;
}

static bool NameMatch(const std::string& name, const std::wstring& text) {
    if (text.empty()) return true;
    std::string un = name;
    std::wstring ut = text;
    for (auto& c : un) c = (char)std::toupper((unsigned char)c);
    for (auto& c : ut) c = (wchar_t)std::towupper(c);
    return U2W(un).find(ut) != std::wstring::npos;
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
    for (auto& c : ut) c = (wchar_t)std::towupper(c);
    for (int i = 0; i < (int)g_user_formulas.size(); ++i) {
        std::string n = g_user_formulas[(size_t)i].name;
        for (auto& c : n) c = (char)std::toupper((unsigned char)c);
        if (U2W(n) == ut) return i;
    }
    return -1;
}

void ApplyUserFormulaByIndex(AppState* state, int index) {
    if (!state || index < 0 || index >= (int)g_user_formulas.size()) return;
    ApplyFormula(state, g_user_formulas[(size_t)index]);
    if (state->hwnd) InvalidateRect(static_cast<HWND>(state->hwnd), nullptr, FALSE);
}

// ============================================================
// 【公式编辑】对话框
// ============================================================
enum {
    EID_NAME = 100,
    EID_TYPE_TECH, EID_TYPE_SEL,          // 公式类型：单选按钮组 1（技术指标 / 条件选股）
    EID_PLACE_SUB, EID_PLACE_MAIN,        // 画线方法：单选按钮组 2（副图 / 主图）
    EID_DESC, EID_SOURCE, EID_RESULT,
    EID_TEST, EID_OK, EID_CANCEL, EID_INSERT_FN,
    EID_PNAME0, EID_PMIN0, EID_PMAX0, EID_PDEF0,
    EID_PNAME1, EID_PMIN1, EID_PMAX1, EID_PDEF1,
    EID_PNAME2, EID_PMIN2, EID_PMAX2, EID_PDEF2,
    EID_PNAME3, EID_PMIN3, EID_PMAX3, EID_PDEF3,
};

struct EditorCtx {
    AppState*  state;
    FormulaDef* def;
    bool       is_new;
    bool       saved = false;
    HWND owner;
    HWND hName, hDesc, hSource, hResult, hTest, hOk, hCancel, hInsertFn;
    HWND hTypeTech, hTypeSel;             // 公式类型单选组
    HWND hPlaceSub, hPlaceMain;           // 画线方法单选组
    HWND hPName[4], hPMin[4], hPMax[4], hPDef[4];
};

void FillEditor(EditorCtx* c, const FormulaDef& def) {
    const bool is_sel = (def.type == FormulaType::Select);
    SendMessageW(c->hTypeTech, BM_SETCHECK, is_sel ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(c->hTypeSel,  BM_SETCHECK, is_sel ? BST_CHECKED   : BST_UNCHECKED, 0);

    SendMessageW(c->hPlaceSub,  BM_SETCHECK, def.main ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(c->hPlaceMain, BM_SETCHECK, def.main ? BST_CHECKED   : BST_UNCHECKED, 0);
    // 选股公式不涉及画线位置，禁用画线方法组
    EnableWindow(c->hPlaceSub,  is_sel ? FALSE : TRUE);
    EnableWindow(c->hPlaceMain, is_sel ? FALSE : TRUE);

    SetEdit(c->hName, def.name);
    SetEdit(c->hDesc, def.desc);
    SetEdit(c->hSource, def.source);

    for (int i = 0; i < 4; ++i) {
        if (i < (int)def.params.size()) {
            const FormulaParam& p = def.params[(size_t)i];
            char b1[32], b2[32], b3[32];
            snprintf(b1, sizeof(b1), "%.6g", (double)p.min);
            snprintf(b2, sizeof(b2), "%.6g", (double)p.max);
            snprintf(b3, sizeof(b3), "%.6g", (double)p.def);
            SetEdit(c->hPName[i], p.name);
            SetEdit(c->hPMin[i], b1);
            SetEdit(c->hPMax[i], b2);
            SetEdit(c->hPDef[i], b3);
        } else {
            SetEdit(c->hPName[i], "");
            SetEdit(c->hPMin[i], "");
            SetEdit(c->hPMax[i], "");
            SetEdit(c->hPDef[i], "");
        }
    }
}

void ReadEditor(EditorCtx* c, FormulaDef& def) {
    const bool is_sel = (SendMessageW(c->hTypeSel, BM_GETCHECK, 0, 0) == BST_CHECKED);
    def.type = is_sel ? FormulaType::Select : FormulaType::Tech;
    def.main = (SendMessageW(c->hPlaceMain, BM_GETCHECK, 0, 0) == BST_CHECKED);
    def.name = Trim(GetEdit(c->hName));
    def.desc = Trim(GetEdit(c->hDesc));
    def.source = GetEdit(c->hSource);
    def.params.clear();
    for (int i = 0; i < 4; ++i) {
        std::string nm = Trim(GetEdit(c->hPName[i]));
        if (nm.empty()) continue;
        FormulaParam p;
        p.name = nm;
        p.min = (float)atof(GetEdit(c->hPMin[i]).c_str());
        p.max = (float)atof(GetEdit(c->hPMax[i]).c_str());
        p.def = (float)atof(GetEdit(c->hPDef[i]).c_str());
        def.params.push_back(p);
    }
}

LRESULT CALLBACK EditorProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    EditorCtx* c = (EditorCtx*)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!c) return DefWindowProcW(h, m, w, l);
    if (m == WM_COMMAND) {
        int id = (int)LOWORD(w);
        if (id == EID_TEST) {
            FormulaDef d; ReadEditor(c, d);
            std::wstring msg; TestAndReport(c->state, d, msg);
            SetWindowTextW(c->hResult, msg.c_str());
        } else if (id == EID_OK) {
            FormulaDef d; ReadEditor(c, d);
            if (d.name.empty()) { MessageBoxW(h, L"请填写公式名称", L"公式编辑器", MB_ICONWARNING); return 0; }
            if (d.source.empty()) { MessageBoxW(h, L"公式内容为空", L"公式编辑器", MB_ICONWARNING); return 0; }
            std::wstring probe;
            TestAndReport(c->state, d, probe);   // 先校验，不通过给提示但仍允许保存
            if (probe.rfind(L"编译失败", 0) == 0 || probe.rfind(L"求值失败", 0) == 0) {
                int r = MessageBoxW(h, (probe + L"\n\n仍有错误，仍要保存吗？").c_str(),
                                    L"公式编辑器", MB_YESNO | MB_ICONQUESTION);
                if (r != IDYES) return 0;
            }
            if (!SaveFormula(d)) { MessageBoxW(h, L"保存失败", L"公式编辑器", MB_ICONWARNING); return 0; }
            RefreshUserFormulas();   // 让键盘精灵立即能搜到新公式
            if (d.type == FormulaType::Tech) ApplyFormula(c->state, d);
            c->saved = true;
            DestroyWindow(h);
            return 0;
        } else if (id == EID_CANCEL || id == IDCANCEL) {
            DestroyWindow(h); return 0;
        } else if ((id == EID_TYPE_TECH || id == EID_TYPE_SEL) && HIWORD(w) == BN_CLICKED) {
            // 切到「条件选股」时画线方法无意义，禁用；切回「技术指标」时启用
            const bool is_sel = (id == EID_TYPE_SEL);
            EnableWindow(c->hPlaceSub,  is_sel ? FALSE : TRUE);
            EnableWindow(c->hPlaceMain, is_sel ? FALSE : TRUE);
        } else if (id == EID_INSERT_FN) {
            // 插入函数：弹出系统支持的函数列表，选中后插到源码光标处
            std::string fn; int nargs = 0;
            if (RunFunctionPicker(h, fn, nargs)) InsertFunctionAtCaret(c->hSource, fn, nargs);
            return 0;
        }
    } else if (m == WM_CLOSE) {
        DestroyWindow(h); return 0;
    }
    const LRESULT theme = HandleThemeMessage(h, m, w, l);
    if (theme != -1) return theme;
    return DefWindowProcW(h, m, w, l);
}

bool RunFormulaEditor(plat::WindowHandle owner, AppState* state, FormulaDef& def, bool is_new) {
    HWND native_owner = static_cast<HWND>(owner);
    InitFont();
    RegisterEditorClass();
    HWND h = CreateWindowExW(WS_EX_CONTROLPARENT, g_editor_class, L"指标公式编辑器",
                             WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
                             CW_USEDEFAULT, 0, 900, 620, native_owner, nullptr, GetInst(native_owner), nullptr);
    if (!h) return false;

    EditorCtx c;
    c.state = state; c.def = &def; c.is_new = is_new; c.owner = native_owner;

    ClearCards(h);   // 每个对话框独占一份分区布局

    // ---- 头部：名称 / 类型 / 画线方法 / 测试公式 ----
    AddCard(h, 10, 8, 880, 42);
    MakeStatic(h, 0, L"公式名称:", 22, 20, 70, 20);
    c.hName = MakeEdit(h, EID_NAME, L"", 92, 18, 196, 24);
    MakeStatic(h, 0, L"公式类型:", 300, 20, 66, 20);
    c.hTypeTech = MakeRadio(h, EID_TYPE_TECH, L"技术指标", 366, 20, 108, 22, true);
    c.hTypeSel  = MakeRadio(h, EID_TYPE_SEL,  L"条件选股", 480, 20, 108, 22, false);
    MakeStatic(h, 0, L"画线方法:", 600, 20, 66, 20);
    c.hPlaceSub  = MakeRadio(h, EID_PLACE_SUB,  L"副图", 666, 20, 58, 22, true);
    c.hPlaceMain = MakeRadio(h, EID_PLACE_MAIN, L"主图", 730, 20, 58, 22, false);
    c.hTest = MakeButton(h, EID_TEST, L"测试公式", 800, 18, 80, 26);

    // ---- 参数表（左卡片）----
    AddCard(h, 10, 58, 418, 156);
    MakeStatic(h, 0, L"参数  （参数名 / 最小 / 最大 / 缺省）", 26, 68, 260, 18);
    MakeStatic(h, 0, L"参数", 26, 94, 140, 18);
    MakeStatic(h, 0, L"最小", 178, 94, 60, 18);
    MakeStatic(h, 0, L"最大", 248, 94, 60, 18);
    MakeStatic(h, 0, L"缺省", 326, 94, 60, 18);
    const int row_y[4] = { 116, 140, 164, 188 };
    for (int i = 0; i < 4; ++i) {
        c.hPName[i] = MakeEdit(h, EID_PNAME0 + i, L"", 26, row_y[i], 140, 22);
        c.hPMin[i]  = MakeEdit(h, EID_PMIN0 + i, L"", 178, row_y[i], 60, 22);
        c.hPMax[i]  = MakeEdit(h, EID_PMAX0 + i, L"", 248, row_y[i], 60, 22);
        c.hPDef[i]  = MakeEdit(h, EID_PDEF0 + i, L"", 326, row_y[i], 60, 22);
    }

    // ---- 公式描述（右卡片）----
    AddCard(h, 436, 58, 454, 156);
    MakeStatic(h, 0, L"公式描述", 452, 68, 100, 18);
    c.hDesc = MakeEdit(h, EID_DESC, L"", 452, 92, 422, 24);

    // ---- 源码（大编辑区）----
    AddCard(h, 10, 222, 880, 300);
    MakeStatic(h, 0, L"公式源码", 26, 232, 100, 18);
    c.hInsertFn = MakeButton(h, EID_INSERT_FN, L"插入函数...", 762, 228, 110, 26, true);
    c.hSource = MakeEdit(h, EID_SOURCE, L"", 26, 258, 848, 250, true);

    // ---- 编译结果 + 确定/取消 ----
    c.hResult = MakeStatic(h, EID_RESULT, L"", 14, 530, 700, 22);
    c.hOk = MakeButton(h, EID_OK, L"确定", 738, 556, 72, 34, true);
    c.hCancel = MakeButton(h, EID_CANCEL, L"取消", 818, 556, 72, 34);

    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)&c);
    FillEditor(&c, def);

    // 居中到 owner
    RECT r; GetWindowRect(native_owner, &r);
    int ox = r.left + (r.right - r.left - 900) / 2;
    int oy = r.top + (r.bottom - r.top - 620) / 2;
    SetWindowPos(h, nullptr, ox < 0 ? 50 : ox, oy < 0 ? 50 : oy, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

    ShowWindow(h, SW_SHOW);

    MSG msg;
    while (IsWindow(h)) {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0) break;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    SetForegroundWindow(native_owner);
    return c.saved;
}

// ============================================================
// 【插入函数】对话框：列出 DSL 当前支持的全部函数，选中即插入源码光标处
// ============================================================
enum { FID_SEARCH = 300, FID_LIST, FID_INSERT, FID_CANCEL };

struct FnInfo {
    std::string name;
    int         min_args = 0;
    int         max_args = 0;
    const char* cat      = "其他";
    std::string detail;   // 附加说明（用户公式：输出线名 / 参数名等）
};

static bool NameEq(const char* a, const char* b) {
    while (*a && *b) {
        int ca = *a, cb = *b;
        if (ca >= 'a' && ca <= 'z') ca -= 32;
        if (cb >= 'a' && cb <= 'z') cb -= 32;
        if (ca != cb) return false;
        ++a; ++b;
    }
    return (*a == '\0') && (*b == '\0');
}
template <size_t N>
static bool InSet(const char* const (&arr)[N], const char* n) {
    for (size_t i = 0; i < N; ++i) if (arr[i] && NameEq(arr[i], n)) return true;
    return false;
}

// 函数分类（与 DslTable 里的语义分组一致，仅用于列表展示/检索）
static const char* FnCategory(const char* n) {
    static const char* const kMath[]  = {"ABS","ACOS","ASIN","ATAN","CEILING","COS","EXP","FLOOR","INTPART","LOG","MAX","MIN","MOD","POW","ROUND","SIGN","SIN","SQRT","TAN"};
    static const char* const kStat[]  = {"AVEDEV","CCI","DEVSQ","DMA","EMA","EXPMEMA","FORCAST","HHV","LAST","LLV","MA","MEMA","PSY","REFXV","ROC","SLOPE","SMA","STD","SUM","SUMBARS","ZIG"};
    static const char* const kRef[]   = {"REF","REFV","REFX"};
    static const char* const kCond[]  = {"BACKSET","BARSLAST","BARSLASTCOUNT","BARSSINCE","BARSSINCEN","BETWEEN","CONST","COUNT","CROSS","DOWNNDAY","EVERY","EXIST","FILTER","IF","IFC","LONGCROSS","NDAY","UPNDAY","VALUEWHEN"};
    static const char* const kPos[]   = {"BARSCOUNT","CURRBARSCOUNT","DRAWNULL","ISLASTBAR","TOTALBARSCOUNT"};
    static const char* const kLogic[] = {"AND","OR","NOT"};
    if (InSet(kMath,  n)) return "数学运算";
    if (InSet(kStat,  n)) return "统计/均线";
    if (InSet(kRef,   n)) return "引用/时序";
    if (InSet(kCond,  n)) return "条件/逻辑";
    if (InSet(kPos,   n)) return "位置/常量";
    if (InSet(kLogic, n)) return "条件/逻辑";
    return "其他";
}

static int FnArity(const fivts_dsl::DslEntry& e) {
    return (e.max_args > e.min_args) ? e.max_args : e.min_args;
}

// 列表行：`MYMA(?,?)    用户公式  (2参)  输出:OUT  参数:P1,P2`
static std::wstring FnRow(const FnInfo& f) {
    const int n = (f.max_args > f.min_args) ? f.max_args : f.min_args;
    std::string s = f.name + "(";
    for (int i = 0; i < n; ++i) { if (i) s += ","; s += "?"; }
    s += ")    " + std::string(f.cat) + "  (" + std::to_string(f.min_args);
    if (f.max_args != f.min_args) s += "-" + std::to_string(f.max_args);
    s += "参)";
    if (!f.detail.empty()) s += "    " + f.detail;
    return U2W(s);
}

struct FnListCtx {
    std::vector<FnInfo> all;
    std::vector<int>    shown;      // 当前列表行 -> all 的下标
    std::string picked;
    int  picked_nargs = 0;
    bool ok = false;
    HWND hSearch = nullptr, hList = nullptr;
};

static void RefillFnList(FnListCtx* c) {
    wchar_t buf[128] = {0};
    GetWindowTextW(c->hSearch, buf, 128);
    std::string key = W2U(buf);
    for (char& ch : key) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);

    SendMessageW(c->hList, LB_RESETCONTENT, 0, 0);
    c->shown.clear();
    for (size_t i = 0; i < c->all.size(); ++i) {
        if (!key.empty()) {
            std::string nm = c->all[i].name;
            for (char& ch : nm) if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
            if (nm.find(key) == std::string::npos) continue;
        }
        c->shown.push_back((int)i);
        const std::wstring row = FnRow(c->all[i]);
        SendMessageW(c->hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
    }
    if (!c->shown.empty()) SendMessageW(c->hList, LB_SETCURSEL, 0, 0);
}

static void PickCurrent(FnListCtx* c) {
    const int sel = (int)SendMessageW(c->hList, LB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= (int)c->shown.size()) return;
    const FnInfo& f = c->all[(size_t)c->shown[(size_t)sel]];
    c->picked       = f.name;
    c->picked_nargs = (f.max_args > f.min_args) ? f.max_args : f.min_args;
    c->ok           = true;
}

static LRESULT CALLBACK FnListProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    FnListCtx* c = (FnListCtx*)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!c) return DefWindowProcW(h, m, w, l);
    if (m == WM_COMMAND) {
        const int id   = (int)LOWORD(w);
        const int code = (int)HIWORD(w);
        if (id == FID_SEARCH && code == EN_CHANGE) { RefillFnList(c); return 0; }
        if (id == FID_LIST && code == LBN_DBLCLK)  { PickCurrent(c); DestroyWindow(h); return 0; }
        if (id == FID_INSERT)                      { PickCurrent(c); DestroyWindow(h); return 0; }
        if (id == FID_CANCEL || id == IDCANCEL)    { DestroyWindow(h); return 0; }
    } else if (m == WM_CLOSE) {
        DestroyWindow(h); return 0;
    }
    const LRESULT theme = HandleThemeMessage(h, m, w, l);
    if (theme != -1) return theme;
    return DefWindowProcW(h, m, w, l);
}

bool RunFunctionPicker(HWND owner, std::string& out_name, int& out_nargs) {
    InitFont();
    RegisterFnListClass();

    FnListCtx c;
    const int n = fivts_dsl::RegistrySize();
    c.all.reserve((size_t)n);
    for (int i = 0; i < n; ++i) {
        const fivts_dsl::DslEntry* e = fivts_dsl::RegistryAt(i);
        if (!e || !e->name) continue;
        FnInfo f;
        f.name     = e->name;
        f.min_args = e->min_args;
        f.max_args = e->max_args;
        f.cat      = FnCategory(e->name);
        c.all.push_back(std::move(f));
    }

    // 用户公式（DSL）：把自己写过的公式也列进来，便于在源码里引用。
    auto add_user = [&](FormulaType ft) {
        for (const auto& d : ListFormulas(ft)) {
            FnInfo f;
            f.name      = d.name;
            f.min_args  = f.max_args = (int)d.params.size();
            f.cat       = "用户公式";
            dsl::Formula af; dsl::ParseError pe;
            if (dsl::ParseSource(d.source, af, pe)) {
                std::vector<std::string> outs;
                dsl::ExtractOutputs(af, outs);
                if (!outs.empty()) {
                    std::string o = "输出:";
                    for (size_t k = 0; k < outs.size(); ++k) { if (k) o += ","; o += outs[k]; }
                    f.detail = o;
                }
            }
            if (!d.params.empty()) {
                std::string p = f.detail.empty() ? "" : "  ";
                p += "参数:";
                for (size_t k = 0; k < d.params.size(); ++k) { if (k) p += ","; p += d.params[k].name; }
                f.detail += p;
            }
            c.all.push_back(std::move(f));
        }
    };
    add_user(FormulaType::Tech);
    add_user(FormulaType::Select);

    if (c.all.empty()) {
        MessageBoxW(owner, L"当前没有可插入的函数", L"插入函数", MB_ICONINFORMATION);
        return false;
    }

    HWND h = CreateWindowExW(WS_EX_CONTROLPARENT, g_fnlist_class, L"插入函数",
                             WS_POPUP | WS_CAPTION | WS_SYSMENU,
                             CW_USEDEFAULT, 0, 460, 520, owner, nullptr, GetInst(owner), nullptr);
    if (!h) return false;

    ClearCards(h);
    AddCard(h, 10, 8, 440, 44);
    MakeStatic(h, 0, L"搜索:", 22, 20, 40, 20);
    c.hSearch = MakeEdit(h, FID_SEARCH, L"", 66, 18, 372, 26);

    AddCard(h, 10, 58, 440, 402);
    MakeStatic(h, 0, L"双击函数，或选中后点「插入」", 22, 68, 300, 18);
    c.hList = MakeList(h, FID_LIST, 22, 90, 416, 356);

    MakeButton(h, FID_INSERT, L"插入", 254, 472, 90, 34, true);
    MakeButton(h, FID_CANCEL, L"取消", 354, 472, 90, 34);

    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)&c);
    RefillFnList(&c);

    RECT r; GetWindowRect(owner, &r);
    const int ox = r.left + (r.right - r.left - 460) / 2;
    const int oy = r.top  + (r.bottom - r.top  - 520) / 2;
    SetWindowPos(h, nullptr, ox < 0 ? 50 : ox, oy < 0 ? 50 : oy, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(h, SW_SHOW);
    SetFocus(c.hSearch);

    MSG msg;
    while (IsWindow(h)) {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0) break;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    SetForegroundWindow(owner);
    if (!c.ok) return false;
    out_name   = c.picked;
    out_nargs  = c.picked_nargs;
    return true;
}

// 把函数插到源码编辑框当前光标处：`NAME(?,?)`，并选中第一个 ? 便于直接改写
static void InsertFunctionAtCaret(HWND hEdit, const std::string& name, int nargs) {
    std::wstring text = U2W(name) + L"(";
    int q_pos = -1;
    for (int i = 0; i < nargs; ++i) {
        if (i) text += L",";
        if (q_pos < 0) q_pos = (int)text.size();
        text += L"?";
    }
    text += L")";

    SetFocus(hEdit);
    const DWORD sel   = (DWORD)SendMessageW(hEdit, EM_GETSEL, 0, 0);
    const DWORD start = LOWORD(sel);
    SendMessageW(hEdit, EM_REPLACESEL, TRUE, (LPARAM)text.c_str());
    if (q_pos >= 0) {
        const DWORD a = start + (DWORD)q_pos;   // 选中第一个 '?'，用户直接输入即可替换
        SendMessageW(hEdit, EM_SETSEL, (WPARAM)a, (LPARAM)(a + 1));
    }
}

// ============================================================
// 【公式管理器】对话框
// ============================================================
enum {
    MID_RADIO_TECH = 200, MID_RADIO_SEL, MID_LIST,
    MID_NEW, MID_EDIT, MID_DEL, MID_APPLY, MID_CLOSE,
};

struct ManagerCtx {
    AppState*  state;
    FormulaType type = FormulaType::Tech;
    HWND owner;
    HWND hList, hRadioTech, hRadioSel, hNew, hEdit, hDel, hApply, hClose;
    std::vector<FormulaDef> list;
    bool applied = false;
};

void RefreshManagerList(ManagerCtx* c) {
    SendMessageW(c->hList, LB_RESETCONTENT, 0, 0);
    c->list = ListFormulas(c->type);
    if (c->list.empty()) {
        SendMessageW(c->hList, LB_ADDSTRING, 0, (LPARAM)L"（暂无公式，点“新建”）");
    } else {
        for (const auto& d : c->list)
            SendMessageW(c->hList, LB_ADDSTRING, 0, (LPARAM)U2W(d.name).c_str());
    }
}

void ManagerNew(ManagerCtx* c, HWND h) {
    FormulaDef d; d.type = c->type;
    if (RunFormulaEditor(h, c->state, d, true)) {
        RefreshManagerList(c);
        if (d.type == FormulaType::Tech) { c->applied = true; InvalidateRect(c->owner, nullptr, FALSE); }
    }
}
void ManagerModify(ManagerCtx* c, HWND h) {
    int idx = (int)SendMessageW(c->hList, LB_GETCURSEL, 0, 0);
    if (idx < 0 || idx >= (int)c->list.size()) {
        MessageBoxW(h, L"请先选择一条公式", L"公式管理器", MB_ICONWARNING); return;
    }
    FormulaDef d = c->list[(size_t)idx];
    if (RunFormulaEditor(h, c->state, d, false)) {
        RefreshManagerList(c);
        if (d.type == FormulaType::Tech) { c->applied = true; InvalidateRect(c->owner, nullptr, FALSE); }
    }
}
void ManagerDelete(ManagerCtx* c, HWND h) {
    int idx = (int)SendMessageW(c->hList, LB_GETCURSEL, 0, 0);
    if (idx < 0 || idx >= (int)c->list.size()) {
        MessageBoxW(h, L"请先选择一条公式", L"公式管理器", MB_ICONWARNING); return;
    }
    const FormulaDef& d = c->list[(size_t)idx];
    int r = MessageBoxW(h, (L"确定删除公式 “" + U2W(d.name) + L"” ？").c_str(),
                        L"公式管理器", MB_YESNO | MB_ICONQUESTION);
    if (r == IDYES) {
        if (DeleteFormula(d.type, d.name)) { RefreshManagerList(c); RefreshUserFormulas(); }
        else MessageBoxW(h, L"删除失败", L"公式管理器", MB_ICONWARNING);
    }
}
void ManagerApply(ManagerCtx* c, HWND h) {
    int idx = (int)SendMessageW(c->hList, LB_GETCURSEL, 0, 0);
    if (idx < 0 || idx >= (int)c->list.size()) {
        MessageBoxW(h, L"请先选择一条公式", L"公式管理器", MB_ICONWARNING); return;
    }
    const FormulaDef& d = c->list[(size_t)idx];
    if (d.type != FormulaType::Tech) {
        MessageBoxW(h, L"条件选股公式请在选股器中使用", L"公式管理器", MB_ICONINFORMATION);
        return;
    }
    ApplyFormula(c->state, d);
    c->applied = true;
    InvalidateRect(c->owner, nullptr, FALSE);
    MessageBoxW(h, (L"已应用：“" + U2W(d.name) + L"”").c_str(), L"公式管理器", MB_ICONINFORMATION);
}

LRESULT CALLBACK ManagerProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    ManagerCtx* c = (ManagerCtx*)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!c) return DefWindowProcW(h, m, w, l);
    if (m == WM_COMMAND) {
        int id = (int)LOWORD(w);
        if (id == MID_RADIO_TECH) { c->type = FormulaType::Tech; RefreshManagerList(c); EnableWindow(c->hApply, TRUE); }
        else if (id == MID_RADIO_SEL) { c->type = FormulaType::Select; RefreshManagerList(c); EnableWindow(c->hApply, FALSE); }
        else if (id == MID_LIST && HIWORD(w) == LBN_DBLCLK) { ManagerModify(c, h); }
        else if (id == MID_NEW) { ManagerNew(c, h); }
        else if (id == MID_EDIT) { ManagerModify(c, h); }
        else if (id == MID_DEL) { ManagerDelete(c, h); }
        else if (id == MID_APPLY) { ManagerApply(c, h); }
        else if (id == MID_CLOSE || id == IDCANCEL) { DestroyWindow(h); }
    } else if (m == WM_CLOSE) {
        DestroyWindow(h);
    }
    const LRESULT theme = HandleThemeMessage(h, m, w, l);
    if (theme != -1) return theme;
    return DefWindowProcW(h, m, w, l);
}

void RunFormulaManager(plat::WindowHandle owner, AppState* state) {
    HWND native_owner = static_cast<HWND>(owner);
    InitFont();
    RegisterManagerClass();
    EnsureSample();
    RefreshUserFormulas();   // 让键盘精灵能搜到已存公式

    HWND h = CreateWindowExW(WS_EX_CONTROLPARENT, g_manager_class, L"公式管理器",
                             WS_POPUP | WS_CAPTION | WS_SYSMENU,
                             CW_USEDEFAULT, 0, 540, 420, native_owner, nullptr, GetInst(native_owner), nullptr);
    if (!h) return;

    ManagerCtx c;
    c.state = state; c.owner = native_owner;

    ClearCards(h);
    AddCard(h, 10, 8, 520, 32);          // 顶部：公式类别
    c.hRadioTech = MakeRadio(h, MID_RADIO_TECH, L"技术指标公式", 22, 14, 130, 22, true);
    c.hRadioSel  = MakeRadio(h, MID_RADIO_SEL, L"条件选股公式", 156, 14, 130, 22, false);
    SendMessageW(c.hRadioTech, BM_SETCHECK, BST_CHECKED, 0);

    AddCard(h, 10, 46, 368, 336);        // 左卡片：公式列表
    c.hList = MakeList(h, MID_LIST, 22, 60, 344, 310);

    AddCard(h, 386, 46, 144, 336);       // 右卡片：操作按钮列
    c.hNew   = MakeButton(h, MID_NEW,   L"新建", 398, 66, 120, 34, true);
    c.hEdit  = MakeButton(h, MID_EDIT,  L"修改", 398, 108, 120, 34);
    c.hDel   = MakeButton(h, MID_DEL,   L"删除", 398, 150, 120, 34);
    c.hApply = MakeButton(h, MID_APPLY, L"应用", 398, 192, 120, 34, true);
    c.hClose = MakeButton(h, MID_CLOSE, L"关闭", 398, 318, 120, 34);

    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)&c);
    RefreshManagerList(&c);

    RECT r; GetWindowRect(native_owner, &r);
    int ox = r.left + (r.right - r.left - 540) / 2;
    int oy = r.top + (r.bottom - r.top - 420) / 2;
    SetWindowPos(h, nullptr, ox < 0 ? 50 : ox, oy < 0 ? 50 : oy, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

    ShowWindow(h, SW_SHOW);

    MSG msg;
    while (IsWindow(h)) {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0) break;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    SetForegroundWindow(native_owner);
}

// ============================================================
// 窗口类注册（编辑器 / 管理器）
// ============================================================
void RegisterEditorClass() {
    if (g_editor_reg) return;
    WNDCLASSW wc{};
    wc.lpfnWndProc = EditorProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = g_editor_class;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);
    g_editor_reg = true;
}
void RegisterManagerClass() {
    if (g_manager_reg) return;
    WNDCLASSW wc{};
    wc.lpfnWndProc = ManagerProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = g_manager_class;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);
    g_manager_reg = true;
}
void RegisterFnListClass() {
    if (g_fnlist_reg) return;
    WNDCLASSW wc{};
    wc.lpfnWndProc = FnListProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = g_fnlist_class;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);
    g_fnlist_reg = true;
}

}  // namespace formula_manager
