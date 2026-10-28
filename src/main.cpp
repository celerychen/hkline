// ============================================================
// 路线 B 骨架主程序：Win32 + Direct2D（入口 / 启动 / 消息转发）
// 功能实现分散到：
//   AppState（全局状态封装）  IndicatorManager（指标生命周期）
//   KeyboardWizard（键盘精灵）Painter（绘图指令 + 渲染）
//   InputController（窗口消息分发）
// ============================================================
#include <windows.h>
#include <windowsx.h>
#include <cwctype>
#include <string>
#include <vector>

#include "AppState.h"
#include "IndicatorManager.h"
#include "KeyboardWizard.h"
#include "Painter.h"
#include "InputController.h"
#include "AppMenu.h"
#include "IndicatorCatalog.h"
#include "LocalDataLoader.h"
#include "TdxDayLoader.h"
#include "SymbolIndex.h"
#include "CapitalStore.h"

// 窗口过程：仅做 C 回调转发
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    return input_controller::HandleMessage(hwnd, msg, wp, lp);
}

// ============================================================
// 命令行：--dump <png>   --indicators VOL,KDJ,MACD   --keys ...   --palette ...
// ============================================================
static bool ParseDumpPath(std::wstring& out_path) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--dump") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    if (*pos == L'"') {
        ++pos;
        const wchar_t* end = wcschr(pos, L'"');
        if (end == nullptr) return false;
        out_path.assign(pos, end);
    } else {
        const wchar_t* end = pos;
        while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
        out_path.assign(pos, end);
    }
    return !out_path.empty();
}

// 单个 ASCII 参数取值：--xxx value（沿用本文件既有的手写解析风格）
static bool ParseAsciiArg(const wchar_t* name, std::string& out_value) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, name) : nullptr;
    if (pos == nullptr) return false;
    pos += wcslen(name);
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    if (end == pos) return false;
    std::wstring wide(pos, end);
    out_value.assign(wide.begin(), wide.end());      // 代码/目录均为 ASCII
    return !out_value.empty();
}

static bool ParseCode(std::string& out_code)   { return ParseAsciiArg(L"--code", out_code);   }
static bool ParseVipdoc(std::string& out_root) { return ParseAsciiArg(L"--vipdoc", out_root); }

// 整数参数：--cursor N（自动化验证：把光标定位到指定根后再出图）
static bool ParseIntArg(const wchar_t* name, int& out_value) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, name) : nullptr;
    if (pos == nullptr) return false;
    pos += wcslen(name);
    while (*pos == L' ' || *pos == L'\t') ++pos;
    wchar_t* endp = nullptr;
    const long value = wcstol(pos, &endp, 10);
    if (endp == pos) return false;
    out_value = (int)value;
    return true;
}

static bool ParseIndicatorList(std::wstring& out_list) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--indicators") : nullptr;
    if (pos == nullptr) return false;
    pos += 12;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_list.assign(pos, end);
    return !out_list.empty();
}

static bool ParseKeys(std::wstring& out_keys) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--keys") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_keys.assign(pos, end);
    return !out_keys.empty();
}

static bool ParsePaletteText(std::wstring& out_text) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--palette") : nullptr;
    if (pos == nullptr) return false;
    pos += 9;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_text.assign(pos, end);
    return !out_text.empty();
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    AppState& state = AppState::Get();

    std::wstring dump_path;
    std::wstring indicator_list;
    std::wstring palette_text;
    std::wstring keys;
    const bool dump_mode     = ParseDumpPath(dump_path);
    const bool has_indicators = ParseIndicatorList(indicator_list);
    const bool has_palette   = ParsePaletteText(palette_text);
    const bool has_keys      = ParseKeys(keys);
    int cursor_override = -1;
    const bool has_cursor    = ParseIntArg(L"--cursor", cursor_override);
    int zoom_steps = 0;
    const bool has_zoom      = ParseIntArg(L"--zoom", zoom_steps);

    // 加载本地数据；失败则生成假数据降级
    // ── 数据源优先级（11_ 方案 §5.3）──
    //   1) 通达信 vipdoc .day（主路径，不复权原始价）
    //   2) 失败 -> data\\sh000001_daily.csv（baostock，可与 .day 交叉验证）
    //   3) 失败 -> GenerateFakeData 兜底
    std::string vipdoc_root;
    if (!ParseVipdoc(vipdoc_root)) tdx_day::DetectVipdocRoot(vipdoc_root);
    std::string symbol;
    if (!ParseCode(symbol)) symbol = "sh600000";       // 默认：浦发银行（文档 §10 建议）

    KLineSeries loaded;
    bool frame_ok = true;
    bool from_tdx = false;
    if (!vipdoc_root.empty() && tdx_day::LoadByCode(vipdoc_root, symbol, loaded)) {
        from_tdx = true;
        frame_ok = state.PublishMarketData(std::move(loaded));
        if (dump_mode) printf("[data] tdx .day: %s @ %s\n", symbol.c_str(), vipdoc_root.c_str());
    } else {
        const std::string csv_path = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
        if (LoadBaostockCsv(csv_path, loaded) && !loaded.empty()) {
            frame_ok = state.PublishMarketData(std::move(loaded));
            if (dump_mode) printf("[data] fallback csv: %s\n", csv_path.c_str());
        } else {
            indicator_manager::GenerateFakeData(state, 500);
            if (!dump_mode)
                MessageBoxA(nullptr,
                            ("CSV load failed: " + csv_path +
                             "\ntdx root: " + (vipdoc_root.empty() ? "(未找到)" : vipdoc_root)).c_str(),
                            "Data", MB_ICONWARNING);
        }
    }
    state.data_source_tdx = from_tdx;
    state.vipdoc_root     = vipdoc_root;
    if (from_tdx) state.data_symbol = symbol;

    // 逐日流通股本库（HSL 换手率的分母）：<exe>/database
    //   主包 capital.bin 用 gbbq 全量派生（指纹变了自动重建），
    //   补录包 capital_extra.bin 由 _tools/baostock_fill_capital.py 离线补齐 gbbq 没覆盖的标的。
    {
        const std::string database_dir = AppState::GetExeDir() + "\\database";
        const std::string gbbq_path = capital_store::GbbqPathFromVipdoc(vipdoc_root);
        capital_store::Initialize(database_dir, gbbq_path);
        if (dump_mode) {
            printf("[capital] %s\n", capital_store::StatusMessage().c_str());
        }
    }

    // 键盘精灵的标的索引：通达信 T0002/hq_cache/*.tnf（自带拼音缩写），
    // 只保留 vipdoc 里真实存在 .day 的标的，避免选中后打不开
    if (!vipdoc_root.empty()) {
        const int loaded = symbol_index::Load();
        if (loaded > 0) {
            symbol_index::RestrictTo(tdx_day::ListSymbols(vipdoc_root, true));
            if (dump_mode)
                printf("[data] 标的索引 %d 条（已过滤为有 .day 的）\n",
                       (int)symbol_index::Entries().size());
        }
    }
    if (!frame_ok) {
        if (dump_mode) printf("[warn] columnar frame mismatch: frame differs from bars\n");
        else            MessageBoxA(nullptr, "Columnar frame mismatch: frame differs from bars", "Data", MB_ICONWARNING);
    }

    // 参数 schema 与参考库适配器默认值的一致性自检
    {
        const std::string check = indicator_catalog::SelfCheck();
        if (!check.empty()) {
            if (dump_mode) printf("[warn] schema self-check failed: %s\n", check.c_str());
            else            MessageBoxA(nullptr, ("Schema self-check failed: " + check).c_str(),
                                          "Data", MB_ICONWARNING);
        } else if (dump_mode) {
            printf("[ok] schema self-check passed (%d indicators)\n",
                   indicator_catalog::Count());
        }
    }

    // 默认：主图叠加 MA，子图 [VOL]
    {
        ActiveIndicator ma_item;
        ma_item.catalog = indicator_catalog::FindByCode(L"MA");
        state.overlays.push_back(std::move(ma_item));
    }
    {
        ActiveIndicator vol;
        vol.catalog = indicator_catalog::FindByCode(L"VOL");
        state.sub_panes.push_back(std::move(vol));
    }

    // 初始化各指标默认参数（跨激活保持；键盘精灵也用它）
    indicator_manager::EnsureParams(state);

    indicator_manager::UpdateIndicators(state);
    if (has_indicators) indicator_manager::ApplyIndicatorList(state, indicator_list);
    indicator_manager::PrepareView(state);

    // 参数面板默认聚焦当前主图指标（MA）
    state.param_panel_catalog = !state.overlays.empty() ? state.overlays[0].catalog
                              : (state.sub_panes.empty() ? -1 : state.sub_panes[0].catalog);

    if (has_keys) {                       // 自动化验证：按真实键盘路径回放按键
        for (wchar_t ch : keys) keyboard_wizard::HandleCommandChar(state, ch);
        keyboard_wizard::HandleCommandChar(state, L'\r');         // 回车确认
    }

    if (has_palette) {                    // 仅用于截图/演示：预置键盘精灵的输入内容
        keyboard_wizard::PaletteOpen(state);
        for (wchar_t ch : palette_text) state.palette_text.push_back((wchar_t)std::towupper(ch));
        keyboard_wizard::PaletteRefresh(state);
    }

    if (has_cursor) {                     // 自动化验证：定位光标后重算筹码（用于核对"第一根不显示"）
        auto md_cursor = state.LockMarketData();
        const int bar_count = md_cursor ? (int)md_cursor->bars.size() : 0;
        if (bar_count > 0) {
            int idx = cursor_override;
            if (idx < 0) idx = 0;
            if (idx > bar_count - 1) idx = bar_count - 1;
            state.cursor_index = idx;
            state.view().SetCrosshair(state.view().IndexToX((float)idx), state.cursor_y);
            if (dump_mode) printf("[cursor] %d / %d\n", idx, bar_count);
        }
        indicator_manager::RebuildCost(state);
    }

    if (has_zoom) {                       // 自动化验证：定位光标后再缩放，核对"光标仍停在同一根 K 线"
        const int   steps = (zoom_steps < 0) ? -zoom_steps : zoom_steps;
        const float per   = (zoom_steps < 0) ? (1.f / 1.15f) : 1.15f;
        for (int s = 0; s < steps; ++s) input_controller::ZoomKeepingCursor(state, per);
        if (dump_mode) printf("[zoom] %d 步 (%s), cursor_index=%d, visible=%d..%d\n",
                              steps, zoom_steps < 0 ? "缩小" : "放大", state.cursor_index,
                              state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
    }

    if (dump_mode) return painter::DumpFrame(state, dump_path);

    const wchar_t* cls = L"KLineChartWnd";
    WNDCLASS wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, cls, L"KLine Engine (Route B / Direct2D + 键盘精灵)",
                               WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               1280, 720, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    if (!state.renderer().Init(hwnd)) {
        MessageBox(hwnd, L"Direct2D 初始化失败", L"Error", MB_ICONERROR);
        return 1;
    }

    state.hwnd = hwnd;
    indicator_manager::UpdateWindowTitle(state);

    // 菜单栏：数据 / 指标 / AI模型（指标项勾选状态随指标增删自动同步）
    app_menu::Build(state, hInst, hwnd);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    state.renderer().Shutdown();
    return 0;
}
