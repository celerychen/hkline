// ============================================================
// 路线 B 骨架主程序：Win32 + Direct2D（入口 / 启动 / 消息转发）
// 功能实现分散到：
//   AppState（全局状态封装）  IndicatorManager（指标生命周期）
//   KeyboardWizard（键盘精灵）Painter（绘图指令 + 渲染）
//   InputController（窗口消息分发）
// ============================================================
#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
#endif
#include <chrono>
#include <functional>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>

#include "AppState.h"
#include "backtest/backtest.h"
#include "features/BacktestController.h"
#include "IndicatorManager.h"
#include "KeyboardWizard.h"
#include "Painter.h"
#include "RpsEngine.h"
#include "MarketUpScore.h"
#include "fiv_ts_dmi.h"
#include "fiv_ts_smoother.h"
#include "InputController.h"
#include "AppMenu.h"
#include "IndicatorCatalog.h"
#include "LocalDataLoader.h"
#include "TdxDayLoader.h"
#include "AdjustFactorStore.h"
#include "SymbolIndex.h"
#include "CapitalStore.h"
#include "formula/host/FormulaHost.h"
#include "FormulaManager.h"
#include "chan/chan_manager.h"
#include "kline_agg.h"
#include "platform/IWindow.h"
#include "platform/fs_util.h"

// 窗口过程：仅做 C 回调转发
// 窗口消息由 plat::Win32Window → InputController::HandleEvent 处理（见文件末尾主循环）。

// ============================================================
// 命令行：--dump <png>   --indicators VOL,KDJ,MACD   --keys ...   --palette ...
// ============================================================
#ifndef _WIN32
namespace {
int g_argc = 0;
char** g_argv = nullptr;
const wchar_t* CommandLineText() {
    static std::wstring cmd;
    if (!cmd.empty()) return cmd.c_str();
    for (int i = 0; i < g_argc; ++i) {
        if (i) cmd.push_back(L' ');
        const std::wstring arg = plat::Utf8ToWide(g_argv[i]);
        if (arg.find(L' ') != std::wstring::npos) {
            cmd.push_back(L'"');
            cmd += arg;
            cmd.push_back(L'"');
        } else {
            cmd += arg;
        }
    }
    return cmd.c_str();
}
}
#define GetCommandLineW CommandLineText
#else
static const wchar_t* CommandLineText() { return GetCommandLineW(); }
#endif

static void ReportError(const std::wstring& title, const std::wstring& message) {
#ifdef _WIN32
    MessageBoxW(nullptr, message.c_str(), title.c_str(), MB_ICONERROR);
#else
    fprintf(stderr, "%ls: %ls\n", title.c_str(), message.c_str());
#endif
}

static void ReportError(const std::string& title, const std::string& message) {
#ifdef _WIN32
    MessageBoxA(nullptr, message.c_str(), title.c_str(), MB_ICONWARNING);
#else
    fprintf(stderr, "%s: %s\n", title.c_str(), message.c_str());
#endif
}

static bool ParseDumpPath(std::wstring& out_path) {
    const wchar_t* cmd = CommandLineText();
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
    if (*pos == L'"') {
        ++pos;
        const wchar_t* end = wcschr(pos, L'"');
        if (end == nullptr || end == pos) return false;
        std::wstring wide(pos, end);
        out_value = plat::WideToUtf8(wide);
        return !out_value.empty();
    }
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    if (end == pos) return false;
    std::wstring wide(pos, end);
    out_value = plat::WideToUtf8(wide);
    return !out_value.empty();
}

static bool ParseCode(std::string& out_code)   { return ParseAsciiArg(L"--code", out_code);   }
static bool ParseVipdoc(std::string& out_root) { return ParseAsciiArg(L"--vipdoc", out_root); }
static bool ParseArchive(std::string& out_root) { return ParseAsciiArg(L"--archive", out_root); }

// 通达信数据目录解析顺序：
//   1) 命令行 --vipdoc
//   2) 环境变量 KLINE_VIPDOC（脚本/自动化最省事）
//   3) 上次成功使用的路径（database/vipdoc_path.txt 自动记忆）
//   4) 自动探测（Windows: 常见安装目录；Mac: Parallels/VMware 挂载盘）
static std::string VipdocConfigFile() {
    return AppState::GetDataDir() + "/vipdoc_path.txt";
}

static std::string ReadVipdocConfig() {
    std::ifstream in(VipdocConfigFile());
    if (!in) return std::string();
    std::string line;
    std::getline(in, line);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
        line.pop_back();
    return line;
}

static void SaveVipdocConfig(const std::string& root) {
    if (root.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(AppState::GetDataDir(), ec);
    std::ofstream out(VipdocConfigFile(), std::ios::trunc);
    if (out) out << root << "\n";
}

static std::string ResolveVipdocRootArg() {
    std::string root;
    if (ParseVipdoc(root)) return root;
    if (const char* env = std::getenv("KLINE_VIPDOC")) {
        if (env[0] != '\0') return env;
    }
    // 自动探测优先（挂载盘名可能变化）；探测失败再回落"上次成功的路径"
    tdx_day::DetectVipdocRoot(root);
    if (!root.empty()) return root;
    root = ReadVipdocConfig();
    if (!root.empty() && tdx_day::IsVipdocRoot(root)) return root;
    return root;
}

// 纯开关 flag：命令行里出现该 token 即返回 true（无需 =value），用于 --simvzoom 等。
static bool ParseFlag(const wchar_t* name) {
    const wchar_t* cmd = GetCommandLineW();
    return (cmd != nullptr) ? (wcsstr(cmd, name) != nullptr) : false;
}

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

// 浮点参数（取后续第一个 token）：--xxx 3.14
static bool ParseFloatArg(const wchar_t* name, float& out_value) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, name) : nullptr;
    if (pos == nullptr) return false;
    pos += wcslen(name);
    while (*pos == L' ' || *pos == L'\t') ++pos;
    wchar_t* endp = nullptr;
    const float value = (float)wcstof(pos, &endp);
    if (endp == pos) return false;
    out_value = value;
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

// 读取文本文件到字符串（解析用户公式 formula.txt 用）
static bool LoadTextFile(const std::string& path, std::string& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return false; }
    out.resize((size_t)sz);
    const size_t rd = fread(&out[0], 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) out.clear();
    return !out.empty();
}

static int RunApp() {
#ifndef _WIN32
    // macOS：宽字符 printf 会按 locale 转换格式串，C locale 下中文会被截断 →
    // 必须先切到系统 UTF-8 locale（Windows 的 MSVC 不走 locale，不受影响）。
    setlocale(LC_ALL, "");
#endif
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
    int focus_index = -1;     // headless：把指定索引居中铺满可视区（解决默认只显示末段导致局部图定位错）
    const bool has_focus     = ParseIntArg(L"--focus", focus_index);
    int zoom_steps = 0;
    const bool has_zoom      = ParseIntArg(L"--zoom", zoom_steps);
    int zoomback_steps = 0;   // headless：先缩小 N 步后放大 M 步（验证自动聚合还原）
    const bool has_zoomback  = ParseIntArg(L"--zoomback", zoomback_steps);
    // headless 回归：--vset <min> <max> 直接设定主图价格轴量程（验证垂直缩放渲染路径）
    float vset_min = 0.f, vset_max = 0.f;
    bool  has_vset = false;
    {
        const wchar_t* cmd = GetCommandLineW();
        const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--vset") : nullptr;
        if (pos) {
            pos += 6;
            while (*pos == L' ' || *pos == L'\t') ++pos;
            wchar_t* e1 = nullptr;
            const float a = (float)wcstof(pos, &e1);
            if (e1 && e1 != pos) {
                pos = e1;
                while (*pos == L' ' || *pos == L'\t') ++pos;
                wchar_t* e2 = nullptr;
                const float b = (float)wcstof(pos, &e2);
                if (e2 && e2 != pos) { vset_min = a; vset_max = b; has_vset = true; }
            }
        }
    }
    // headless 回归：--vzoom <factor> 在价格轴中点模拟一次垂直缩放（验证 VZoomAtPixel）
    float vzoom_factor = 1.f;
    const bool has_vzoom = ParseFloatArg(L"--vzoom", vzoom_factor);
    // headless 回归：--formula <NAME> 按名应用一条用户公式（验证跨公式引用）
    std::string formula_name;
    const bool has_formula   = ParseAsciiArg(L"--formula", formula_name);
    // headless 回归：--testformula <NAME> 模拟编辑器「测试公式」路径（自行构造 Evaluator）
    std::string testformula_name;
    const bool has_testformula = ParseAsciiArg(L"--testformula", testformula_name);
    // headless 回归：--formulas A,B,C 同时应用多条用户公式（多副图并存验证）
    std::string formulas_list;
    const bool has_formulas    = ParseAsciiArg(L"--formulas", formulas_list);
    // headless 回归：--svset <i> <min> <max> 直接设定第 i 个副图 Y 轴手动量程（验证副图垂直缩放，任务 #83）
    int   svset_index = -1;
    float svset_min = 0.f, svset_max = 0.f;
    bool  has_svset = false;
    {
        const wchar_t* cmd = GetCommandLineW();
        const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--svset") : nullptr;
        if (pos) {
            pos += 7;
            while (*pos == L' ' || *pos == L'\t') ++pos;
            wchar_t* e1 = nullptr;
            const long a = (long)wcstol(pos, &e1, 10);
            if (e1 && e1 != pos) {
                pos = e1;
                while (*pos == L' ' || *pos == L'\t') ++pos;
                wchar_t* e2 = nullptr;
                const float b = (float)wcstof(pos, &e2);
                if (e2 && e2 != pos) {
                    pos = e2;
                    while (*pos == L' ' || *pos == L'\t') ++pos;
                    wchar_t* e3 = nullptr;
                    const float c = (float)wcstof(pos, &e3);
                    if (e3 && e3 != pos) { svset_index = (int)a; svset_min = b; svset_max = c; has_svset = true; }
                }
            }
        }
    }
    // headless 回归：--sweights a,b,c 设定各副图相对权重（验证副图高度布局，任务 #82）
    std::string sweights_list;
    const bool has_sweights = ParseAsciiArg(L"--sweights", sweights_list);
    // headless 回归：--cyq 开启筹码分布（CYQ）面板，用于复现/验证 K 线与筹码区重叠问题
    const bool has_cyq = ParseFlag(L"--cyq");
    // headless：用「放量突破买 + 两日退出卖」跑回测，把买卖点标注到 K 线上
    const bool has_backtest = ParseFlag(L"--backtest");
    // headless：模拟菜单「倍量模式」默认参数（3.4% / 1.4 倍 / 止盈 3%）跑回测
    const bool has_ui_smoke_backtest = ParseFlag(L"--ui-smoke-backtest");
    // headless 回归：--chan 开启缠论主图标注（笔 / 线段 / 中枢 / 买卖点）
    const bool has_chan = ParseFlag(L"--chan");
    // headless 回归：--zscombine zs|peak 设置中枢合并模式
    std::string zscombine;
    const bool has_zscombine = ParseAsciiArg(L"--zscombine", zscombine);

    // 加载本地数据；失败则生成假数据降级
    // ── 数据源优先级（11_ 方案 §5.3）──
    //   1) 通达信 vipdoc .day（主路径，不复权原始价）
    //   2) 失败 -> data\\sh000001_daily.csv（baostock，可与 .day 交叉验证）
    //   3) 失败 -> GenerateFakeData 兜底
    std::string vipdoc_root = ResolveVipdocRootArg();
    // 按票分片 1min 归档（分钟线全历史，统一折240）：--archive 显式指定，
    // 否则探测默认目录（含 index.txt 即启用）；缺失则分钟线回退通达信 lc1。
    std::string archive_root;
    if (!ParseArchive(archive_root)) {
        const std::string cand = "D:/BaiduNetdiskDownload/1min_by_symbol";
        std::ifstream probe(cand + "/index.txt");
        if (probe) archive_root = cand;
    }
    std::string symbol;
    // 默认：上证指数。与仓库自带的兜底日线 database/sh000001_daily.csv 对应，
    // 克隆下来编译即能看到 K 线（也符合通达信默认打开上证指数的习惯）。
    if (!ParseCode(symbol)) symbol = "sh000001";

    // 复权因子表（baostock 口径 adjust_factors.json）：
    //   统一放在项目 database/ 目录下（与 CapitalStore 的 capital.bin 同目录）。
    //   优先 --adjust 显式指定；否则从 exe 目录及向上各级祖先的 database/ 下查找
    //   （覆盖 MSVC 仓库根构建：database 即 exe 旁；gcc build/bin 构建：需向上两级
    //   才能找到仓库 database/）。缺失则 Init 失败、退化为不复权（不崩溃）。
    {
        std::string adj_path;
        if (!ParseAsciiArg(L"--adjust", adj_path)) {
            const std::string exe = AppState::GetExeDir();
            auto exists = [](const std::string& p) {
                std::ifstream f(p); return (bool)f;
            };
            std::string d = exe;
            for (int level = 0; level < 6 && adj_path.empty(); ++level) {
                // 主路径：database/adjust_factors.json（与 CapitalStore 同目录约定）
                const std::string cand_db = d + "/database/adjust_factors.json";
                if (exists(cand_db)) { adj_path = cand_db; break; }
                // 兜底：exe 旁直接放 adjust_factors.json
                const std::string cand_local = d + "/adjust_factors.json";
                if (exists(cand_local)) { adj_path = cand_local; break; }
                // 向上一级
                const size_t pos = d.find_last_of("\\/");
                if (pos == std::string::npos) break;
                const std::string up = d.substr(0, pos);
                if (up == d) break;
                d = up;
            }
        }
        adjust_factor_store::Init(adj_path);
        if (dump_mode)
            printf("[adjust] %s ready=%d\n", adj_path.c_str(), (int)adjust_factor_store::Ready());
    }

    // headless 回归：--adjmode 0|1|2 设定复权模式（0=不复权 1=前复权 2=后复权）
    // 注意：不可用 --adjust 前缀名（--adjust 是复权因子表路径，wcsstr 前缀匹配会冲突）
    {
        std::string adjmode_str;
        if (ParseAsciiArg(L"--adjmode", adjmode_str)) state.adjust_mode = std::atoi(adjmode_str.c_str());
    }
    // headless 回归：--period 0..9 设定周期（0=1分 5=日 6=周 7=月 8=季 9=年）
    {
        int pv = 0;
        if (ParseIntArg(L"--period", pv) && pv >= 0 && pv < AppState::kPeriodCount) {
#ifdef __APPLE__
            if (pv == 0) {
                fprintf(stderr, "[warn] 1-minute period is disabled on macOS (no 1m data); fallback to daily\n");
                pv = AppState::kPeriodDay;
            }
#endif
            state.period = pv;
            state.zoom_base_period = pv;
        }
    }

    KLineSeries loaded;
    bool frame_ok = true;
    bool from_tdx = false;
    if (!vipdoc_root.empty() && tdx_day::LoadByCode(vipdoc_root, symbol, loaded)) {
        from_tdx = true;
        // 复权：指数无复权概念强制 mode=0；非指数按当前 adjust_mode（仅调 OHLC 四价）
        const int eff = tdx_day::IsIndexCode(symbol) ? 0 : state.adjust_mode;
        adjust_factor_store::ApplyAdjustment(loaded, eff, symbol);
        state.daily_bars = loaded;   // 缓存复权日线（周期线由它聚合）
        {
            kline_agg::Period p;
            KLineSeries shown = kline_agg::PeriodOfIndex(state.period, p)
                                    ? kline_agg::Aggregate(loaded, p) : loaded;
            frame_ok = state.PublishMarketData(std::move(shown));
        }
        if (dump_mode) printf("[data] tdx .day: %s @ %s\n", symbol.c_str(), vipdoc_root.c_str());
        SaveVipdocConfig(vipdoc_root);   // 记住这次可用的路径，下次不用再带参数
    } else {
        // 兜底日线：优先 database\（与复权因子/股本同目录 → 分发只需带一份 database\）；
        //   再兼容旧布局回退 data\。
        std::string csv_path = AppState::GetDataDir() + "/sh000001_daily.csv";
        if (!plat::FileExists(csv_path))
            csv_path = AppState::GetExeDir() + "/data/sh000001_daily.csv";
        if (LoadBaostockCsv(csv_path, loaded) && !loaded.empty()) {
            // 本地 CSV 也是日线：必须缓存为 daily_bars，否则周/月/季/年按钮
            // 在 ReloadPeriod() 里因 daily_bars.empty() 直接返回，表现为“点了没反应”。
            state.daily_bars = loaded;
            kline_agg::Period p;
            KLineSeries shown = kline_agg::PeriodOfIndex(state.period, p)
                                    ? kline_agg::Aggregate(loaded, p) : loaded;
            frame_ok = state.PublishMarketData(std::move(shown));
            if (dump_mode) printf("[data] fallback csv: %s\n", csv_path.c_str());
        } else {
            indicator_manager::GenerateFakeData(state, 500);
            if (!dump_mode)
                ReportError("Data", "CSV load failed: " + csv_path +
                            "\ntdx root: " + (vipdoc_root.empty() ? "(未找到)" : vipdoc_root));
        }
    }
    state.data_source_tdx = from_tdx;
    state.vipdoc_root     = vipdoc_root;
    state.archive_root    = archive_root;
    // 数据来源标识：走通达信时用所选代码；回退 CSV 时用该 CSV 的代码
    // （供 HSL 查股本 / 窗口标题 / 缠论缓存判据使用；否则 data_symbol 为空）
    state.data_symbol = from_tdx ? symbol : std::string("sh000001");

    // 分钟周期（1/5/15/30/60）：用 1 分钟数据按需合成覆盖日线数据
    if ((from_tdx || !archive_root.empty()) && state.period >= 0 && state.period <= 4) {
        indicator_manager::ReloadPeriod(state, state.period);
    } else if (!state.data_symbol.empty()) {
        // 默认日线显示时预载该票 1 分钟原始数据：切分钟周期秒开
        state.min_store.Preload(state.vipdoc_root, state.archive_root, state.data_symbol);
    }

    // 逐日流通股本库（HSL 换手率的分母）：<exe>/database
    //   主包 capital.bin 用 gbbq 全量派生（指纹变了自动重建），
    //   补录包 capital_extra.bin 由 tools/baostock_fill_capital.py 离线补齐 gbbq 没覆盖的标的。
    {
        const std::string database_dir = AppState::GetDataDir();
        const std::string gbbq_path = capital_store::GbbqPathFromVipdoc(vipdoc_root);
        capital_store::Initialize(database_dir, gbbq_path);
        if (dump_mode) {
            printf("[capital] %s\n", capital_store::StatusMessage().c_str());
        }
    }

    // 键盘精灵的标的索引：通达信 T0002/hq_cache/*.tnf（自带拼音缩写），
    // 只保留 vipdoc 里真实存在 .day 的标的，避免选中后打不开
    if (!vipdoc_root.empty()) {
        // 传入 vipdoc 根：内部取其上一级（通达信安装根）去找 T0002/hq_cache/*.tnf，
        // 与行情数据共用同一套挂载盘探测结果。
        const int loaded = symbol_index::Load(vipdoc_root);
        if (loaded > 0) {
            symbol_index::RestrictTo(tdx_day::ListSymbols(vipdoc_root, true));
            if (dump_mode)
                printf("[data] 标的索引 %d 条（已过滤为有 .day 的）\n",
                       (int)symbol_index::Entries().size());
        }
    }
    if (!frame_ok) {
        if (dump_mode) printf("[warn] columnar frame mismatch: frame differs from bars\n");
        else            ReportError("Data", "Columnar frame mismatch: frame differs from bars");
    }

    // 参数 schema 与参考库适配器默认值的一致性自检
    {
        const std::string check = indicator_catalog::SelfCheck();
        if (!check.empty()) {
            if (dump_mode) printf("[warn] schema self-check failed: %s\n", check.c_str());
            else            ReportError("Data", "Schema self-check failed: " + check);
        } else if (dump_mode) {
            printf("[ok] schema self-check passed (%d indicators)\n",
                   indicator_catalog::Count());
        }
    }

    // 默认：主图叠加 MA，子图默认加载公式库里的 DBLVOL（成交量倍量）
    {
        ActiveIndicator ma_item;
        ma_item.catalog = indicator_catalog::FindByCode(L"MA");
        state.overlays.push_back(std::move(ma_item));
    }
    {
        formula_manager::RefreshUserFormulas();
        formula_manager::FormulaDef vol_def;
        if (formula_manager::FindFormulaDef("DBLVOL", vol_def)) {
            formula_manager::ApplyFormula(&state, vol_def);
        } else {
            ActiveIndicator vol;
            vol.catalog = indicator_catalog::FindByCode(L"VOL");
            state.sub_panes.push_back(std::move(vol));
        }
    }

    // 初始化各指标默认参数（跨激活保持；键盘精灵也用它）
    indicator_manager::EnsureParams(state);

    // 用户公式（DSL）：启动不再自动挂公式，由用户在「公式管理器」里自选应用。
    // 如需恢复内置样例，把下面这段取消注释即可：
    // {
    //     std::string src;
    //     const std::string fp = AppState::GetExeDir() + "\\formula.txt";
    //     if (LoadTextFile(fp, src) && !src.empty()) {
    //         if (!formula_host::ParseFormula(state.formula, src))
    //             printf("[formula] parse error: %s\n", state.formula.parse_error.c_str());
    //         else
    //             printf("[formula] loaded formula.txt (%zu bytes)\n", src.size());
    //     } else {
    //         static const char* kDefaultFormula =
    //             "MTM:CLOSE-REF(CLOSE,12),COLORSTICK;\n"
    //             "MTMMA:MA(MTM,6);\n";
    //         formula_host::ParseFormula(state.formula, kDefaultFormula);
    //         printf("[formula] using built-in sample (MTM momentum)\n");
    //     }
    //     state.formula.enabled = state.formula.parsed_ok;
    //     state.formula.placement_main = false;   // 默认子图（MACD 友好）
    // }

    indicator_manager::UpdateIndicators(state);
    if (has_indicators) indicator_manager::ApplyIndicatorList(state, indicator_list);

    // headless 回归：--formula <NAME> 按名应用一条用户公式（验证跨公式引用链路）
    if (has_formula && !formula_name.empty()) {
        formula_manager::RefreshUserFormulas();
        formula_manager::FormulaDef fdef;
        if (formula_manager::FindFormulaDef(formula_name, fdef)) {
            formula_manager::ApplyFormula(&state, fdef);
            if (dump_mode) {
                // 找到刚应用的这条（按公式名匹配）
                const formula_host::FormulaState* applied = nullptr;
                for (const auto& f : state.formulas)
                    if (f.def_name == formula_name) { applied = &f; break; }
                const int enabled = applied ? (int)applied->enabled : 0;
                printf("[formula] applied: %s  enabled=%d  total_formulas=%zu\n",
                       formula_name.c_str(), enabled, state.formulas.size());
                if (applied) {
                // 数值校验：把每条输出线的有限值之和/最小/最大打印出来，
                // 便于 headless 比对「引用版」与「等价内联版」是否逐值一致。
                const auto& res = applied->result;
                for (size_t li = 0; li < res.lines.size(); ++li) {
                    const auto& v = res.lines[li];
                    double sum = 0.0; long nfinite = 0;
                    float mn = 1e30f, mx = -1e30f;
                    for (float x : v) {
                        if (x == x) { sum += (double)x; ++nfinite; if (x < mn) mn = x; if (x > mx) mx = x; }
                    }
                    const char* nm = (li < res.column_names.size()) ? res.column_names[li].c_str() : "?";
                    const int st = (li < res.styles.size()) ? (int)res.styles[li] : -1;
                    const int dw = (li < res.draw_flags.size()) ? (int)res.draw_flags[li] : -1;
                    const int lg = (li < res.legend_flags.size()) ? (int)res.legend_flags[li] : -1;
                    const float bb = (li < res.bar_base_lines.size() && !res.bar_base_lines[li].empty())
                                  ? res.bar_base_lines[li][0] : 0.f;
                    const int hw = (li < res.bar_hollow.size()) ? (int)res.bar_hollow[li] : -1;
                    const float br = (li < res.bar_ratios.size()) ? res.bar_ratios[li] : 0.f;
                    printf("[formula]   line[%zu] name=%-8s n=%-5zu finite=%ld sum=%.10g min=%.8g max=%.8g style=%d draw=%d legend=%d bar_base=%.6g hollow=%d ratio=%.6g\n",
                           li, nm, v.size(), nfinite, sum, mn, mx, st, dw, lg, bb, hw, br);
                    // 采样首/尾精确值，便于判定"引用版"与"内联版"是否逐值一致（区分浮点噪声与逻辑错误）
                    if (!v.empty()) {
                        const size_t N = v.size();
                        const size_t idxs[5] = {0, 1, 2, N > 2 ? N - 2 : 0, N > 1 ? N - 1 : 0};
                        char sample[256] = {0}; int off = 0;
                        for (int s = 0; s < 5; ++s)
                            off += snprintf(sample + off, sizeof(sample) - (size_t)off, " %.9g", v[idxs[s]]);
                        printf("[formula]      sample%s\n", sample);
                    }
                }
                }
            }
        } else if (dump_mode) {
            printf("[formula] not found: '%s' (len=%zu)\n", formula_name.c_str(), formula_name.size());
            // 列出公式库里实际存在的公式（名称/类型/参数个数），便于定位「明明存了却找不到」
            for (int t = 0; t < 2; ++t) {
                const formula_manager::FormulaType ft = (t == 0) ? formula_manager::FormulaType::Tech
                                                             : formula_manager::FormulaType::Select;
                for (const auto& d : formula_manager::ListFormulas(ft))
                    printf("[formula]   have: %-14s type=%-6s params=%zu\n",
                           d.name.c_str(), (t == 0) ? "TECH" : "SELECT", d.params.size());
            }
        }
    }

    // headless 回归：--formulas A,B,C 同时应用多条用户公式（验证多副图并存，任务 #80）
    if (has_formulas && !formulas_list.empty()) {
        formula_manager::RefreshUserFormulas();
        std::string cur;
        for (char ch : formulas_list) {
            if (ch == ',') {
                if (!cur.empty()) {
                    formula_manager::FormulaDef fd;
                    if (formula_manager::FindFormulaDef(cur, fd))
                        formula_manager::ApplyFormula(&state, fd);
                    else if (dump_mode)
                        printf("[formulas] not found: '%s'\n", cur.c_str());
                }
                cur.clear();
            } else cur += ch;
        }
        if (!cur.empty()) {
            formula_manager::FormulaDef fd;
            if (formula_manager::FindFormulaDef(cur, fd))
                formula_manager::ApplyFormula(&state, fd);
            else if (dump_mode)
                printf("[formulas] not found: '%s'\n", cur.c_str());
        }
        if (dump_mode) printf("[formulas] applied %zu formula(s)\n", state.formulas.size());
    }

    // headless 回归：--testformula <NAME> 复现编辑器「测试公式」路径
    // （ParseFormula + 自行构造 Evaluator + 参数注入），验证引用其他用户公式是否可用。
    if (has_testformula && !testformula_name.empty()) {
        formula_manager::RefreshUserFormulas();
        formula_manager::FormulaDef fdef;
        if (!formula_manager::FindFormulaDef(testformula_name, fdef)) {
            printf("[testformula] not found: %s\n", testformula_name.c_str());
        } else {
            formula_host::FormulaState tmp;
            if (!formula_host::ParseFormula(tmp, fdef.source)) {
                printf("[testformula] parse failed: %s\n", tmp.parse_error.c_str());
            } else {
                auto md = state.LockMarketData();
                if (!md || md->frame.close.empty()) {
                    printf("[testformula] no market data\n");
                } else {
                    dsl::Evaluator ev(md->frame, tmp.formula);
                    ev.SetResolver(formula_host::GetDepResolver());
                    ev.SetSymbol(state.data_symbol,
                                 plat::WideToUtf8(symbol_index::NameOf(state.data_symbol)));
                    // 与 RebuildFormula 同口径：解析器扫到的参数先给默认值，
                    // 再用 #PARAM 覆盖。否则编辑器「测试公式」会对未声明的变量报错。
                    for (const auto& pn : tmp.param_names)
                        ev.SetParam(pn, formula_host::DefaultParam(pn));
                    for (const auto& p : fdef.params) ev.SetParam(p.name, p.def);
                    dsl::EvalResult res;
                    if (!ev.Run(res)) {
                        printf("[testformula] eval failed: line %d %s\n",
                               res.line, res.message.c_str());
                    } else {
                        printf("[testformula] OK: outputs=%zu (引用解析已生效)\n",
                               res.output_slots().size());
                    }
                }
            }
        }
    }

    indicator_manager::PrepareView(state);

    if (dump_mode) {
        auto md_diag = state.LockMarketData();
        const size_t n_diag = md_diag ? md_diag->bars.size() : 0;
        const long long first_t = (n_diag > 0) ? (long long)md_diag->bars.front().time : 0;
        const long long last_t  = (n_diag > 0) ? (long long)md_diag->bars.back().time  : 0;
        printf("[period] index=%d bars=%zu first=%lld last=%lld\n",
               state.period, n_diag, first_t, last_t);
    }

    // 诊断：模拟「从参数面板选择平滑类型」并出图，用于区分
    // 「参数没传到计算」与「UI 选择没生效」这两类问题。
    {
        std::string sim_type;
        if (ParseAsciiArg(L"--sim-smooth", sim_type) && !sim_type.empty()) {
            const int idx = indicator_catalog::FindByCode(L"DMI");
            if (idx >= 0) {
                indicator_manager::EnsureParams(state);
                const auto& schema = indicator_catalog::ParamSchema(idx);
                int enum_idx = -1;
                for (size_t i = 0; i < schema.size(); ++i)
                    if (schema[(size_t)i].type == indicator_catalog::ParamType::Enum)
                        enum_idx = (int)i;
                if (enum_idx >= 0) {
                    indicator_manager::SetSlotEnum(state, idx, enum_idx,
                                                   plat::Utf8ToWide(sim_type));
                    printf("[sim-smooth] set DMI smooth_type=%s enum_idx=%d\n",
                           sim_type.c_str(), enum_idx);
                }
            }
        }
    }

    // 参数面板默认聚焦当前主图指标（MA）
    state.param_panel_catalog = !state.overlays.empty() ? state.overlays[0].catalog
                              : (state.sub_panes.empty() ? -1 : state.sub_panes[0].catalog);

    // headless 出图用：同步预加载 RPS 全市场数据（UI 下走后台线程，这里为 --dump 服务）
    if (ParseFlag(L"--rps-preload")) {
        std::string root;
        if (!ParseAsciiArg(L"--vipdoc", root)) {
            if (!tdx_day::DetectVipdocRoot(root)) root = state.vipdoc_root;
        }
        adjust_factor_store::Init(AppState::GetDataDir() + "/adjust_factors.json");
        rps_engine::Engine::Instance().Build(root);
        printf("[rps-preload] loaded=%d root=%s\n",
               rps_engine::Engine::Instance().IsLoaded() ? 1 : 0, root.c_str());
    }

    // headless 验证：把 RPS 的周期列表改成指定值（逗号分隔），检查参数面板交互是否生效
    {
        std::string rps_periods;
        if (ParseAsciiArg(L"--rps-periods", rps_periods) && !rps_periods.empty()) {
            const int idx = indicator_catalog::FindByCode(L"RPS");
            if (idx >= 0) {
                indicator_manager::EnsureParams(state);
                std::vector<int> vals;
                size_t pos = 0;
                while (pos <= rps_periods.size()) {
                    const size_t comma = rps_periods.find(',', pos);
                    const std::string tok = rps_periods.substr(
                        pos, comma == std::string::npos ? std::string::npos : comma - pos);
                    if (!tok.empty()) vals.push_back(std::atoi(tok.c_str()));
                    if (comma == std::string::npos) break;
                    pos = comma + 1;
                }
                auto& slot = state.indicator_params[(size_t)idx].slots[0];
                slot.list = vals;
                printf("[rps-periods] set=%s count=%zu\n", rps_periods.c_str(), slot.list.size());
            }
        }
    }

    // headless 验证：把 RPS 的排名范围改成 个股/行业/概念。
    {
        std::string rps_scope;
        if (ParseAsciiArg(L"--rps-scope", rps_scope) && !rps_scope.empty()) {
            const int idx = indicator_catalog::FindByCode(L"RPS");
            if (idx >= 0) {
                indicator_manager::EnsureParams(state);
                auto& params = state.indicator_params[(size_t)idx];
                if (params.slots.size() > 1) {
                    params.slots[1].text = plat::Utf8ToWide(rps_scope);
                    printf("[rps-scope] set=%s\n", rps_scope.c_str());
                }
            }
        }
    }

    // headless 验证：直接构建 RPS，打印副图线条数与末值，确认范围切换生效。
    if (ParseFlag(L"--probe-rps-scope")) {
        const int idx = indicator_catalog::FindByCode(L"RPS");
        indicator_manager::EnsureParams(state);
        indicator_catalog::Result rps_result;
        const auto market = state.LockMarketData();
        if (!market) return 1;
        const Frame& frame = market->frame;
        indicator_catalog::BuildEnv benv;
        benv.symbol = state.data_symbol;
        benv.vipdoc_root = state.vipdoc_root;
        const bool ok = indicator_catalog::Build(idx, frame,
                                                 state.indicator_params[(size_t)idx],
                                                 benv, rps_result);
        printf("[probe-rps-scope] symbol=%s scope=%s ok=%d lines=%zu",
               state.data_symbol.c_str(),
               plat::WideToUtf8(state.indicator_params[(size_t)idx].slots[1].text).c_str(),
               ok ? 1 : 0, rps_result.lines.size());
        for (size_t li = 0; li < rps_result.lines.size(); ++li) {
            const auto& v = rps_result.lines[li];
            const char* nm = li < rps_result.column_names.size()
                           ? rps_result.column_names[li].c_str() : "?";
            printf(" | %s:%.4f", nm, v.empty() ? NAN : v.back());
        }
        printf("\n");
        state.renderer().Shutdown();
        return 0;
    }

    if (has_keys) {                       // 自动化验证：按真实键盘路径回放按键    if (has_keys) {                       // 自动化验证：按真实键盘路径回放按键
        for (wchar_t ch : keys) keyboard_wizard::HandleCommandChar(state, ch);
        if (dump_mode) {
            printf("[palette] active=%d text=%s matches=%d sel=%d\n",
                   state.palette_active ? 1 : 0,
                   plat::WideToUtf8(state.palette_text).c_str(),
                   (int)state.palette_matches.size(), state.palette_sel);
        }
        // 默认回车确认（走完整切换链路）；--keys-no-enter 保留面板状态用于截图核对
        if (!ParseFlag(L"--keys-no-enter"))
            keyboard_wizard::HandleCommandChar(state, L'\r');   // 回车确认
        if (dump_mode) {
            // 诊断：回车确认后标的是否真的切过去了
            const AppState::PaletteEntry* pick =
                state.palette_matches.empty() ? nullptr : &state.palette_matches[0];
            printf("[palette] after-enter symbol=%s kind=%d idx=%d name=%s\n",
                   state.data_symbol.c_str(),
                   pick ? pick->kind : -1,
                   pick ? pick->index : -1,
                   pick && !pick->name.empty()
                       ? plat::WideToUtf8(pick->name).c_str() : "-");
        }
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

    if (has_focus) {
        auto md_focus = state.LockMarketData();
        const int bar_count = md_focus ? (int)md_focus->bars.size() : 0;
        if (bar_count > 0) {
            int idx = focus_index;
            if (idx < 0) idx = 0;
            if (idx > bar_count - 1) idx = bar_count - 1;
            const int half = 20;
            state.view().ZoomToIndexRange((float)std::max(0, idx - half),
                                          (float)std::min(bar_count - 1, idx + half));
            state.cursor_index = idx;
            state.view().SetCrosshair(state.view().IndexToX((float)idx), state.cursor_y);
            indicator_manager::RebuildCost(state);
            if (dump_mode) printf("[focus] %d / %d, visible=%d..%d\n", idx, bar_count,
                                  state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
        }
    }

    if (has_zoom) {                       // 自动化验证：定位光标后再缩放，核对"光标仍停在同一根 K 线"
        const int   steps = (zoom_steps < 0) ? -zoom_steps : zoom_steps;
        const float per   = (zoom_steps < 0) ? (1.f / 1.15f) : 1.15f;
        for (int s = 0; s < steps; ++s) input_controller::ZoomKeepingCursor(state, per);
        if (dump_mode) printf("[zoom] %d 步 (%s), cursor_index=%d, visible=%d..%d\n",
                              steps, zoom_steps < 0 ? "缩小" : "放大", state.cursor_index,
                              state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
    }

    if (has_zoomback) {
        for (int s = 0; s < zoomback_steps; ++s) input_controller::ZoomKeepingCursor(state, 1.15f);
        if (dump_mode) printf("[zoomback] %d 步, period=%d, visible=%d..%d\n",
                              zoomback_steps, state.period,
                              state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
    }

    if (has_cyq) {                        // 自动化验证：开启筹码分布面板
        state.cost.enabled = true;
        indicator_manager::RebuildCost(state);
        indicator_manager::ReflowKeepRightAnchor(state);   // 重排 K 线以适配收窄的绘图区
        if (dump_mode) printf("[cyq] enabled\n");
    }

    if (has_chan) {                       // 自动化验证：开启缠论主图标注
        state.chan.enabled = true;
        if (has_zscombine) state.chan.cfg.zs.zs_combine_mode = zscombine;
        state.chan.cached_symbol.clear();   // 强制重算（确保配置生效）
        chan_manager::RebuildChan(state);
        indicator_manager::FitViewToChan(state);   // 分钟周期：扩展可见区以显示缠论标注
        if (dump_mode) printf("[chan] enabled, bi/seg/segseg/zs/segzs/bsp/segbsp = %zu/%zu/%zu/%zu/%zu/%zu/%zu\n",
                              state.chan.cache.bi_list.size(), state.chan.cache.seg_list.size(),
                              state.chan.cache.segseg_list.size(), state.chan.cache.zs_list.size(),
                              state.chan.cache.segzs_list.size(), state.chan.cache.bsp_list.size(),
                              state.chan.cache.segbsp_list.size());
        if (dump_mode) {
            int zs_sub_cnt = 0, zs_sub_total = 0;
            for (const auto& z : state.chan.cache.zs_list) {
                if (!z.sub_zs.empty()) { zs_sub_cnt += 1; zs_sub_total += (int)z.sub_zs.size(); }
            }
            printf("[chan] zs with sub_zs=%d, total sub_zs=%d\n", zs_sub_cnt, zs_sub_total);
        }
    }

    if (has_vset) {                       // 自动化验证：直接设定主图价格轴量程
        state.view().SetPriceRange(vset_min, vset_max);
        indicator_manager::RebuildCost(state);
        if (dump_mode) printf("[vset] price range [%.4f, %.4f] zoomed=%d\n",
                              vset_min, vset_max, (int)state.view().PriceZoomed());
    }

    if (has_vzoom) {                      // 自动化验证：在价格轴中点模拟一次垂直缩放
        const float cy = state.main_pane.top +
                        (state.main_pane.bottom - state.main_pane.top) * 0.5f;
        const float lo0 = state.view().PriceMin();
        const float hi0 = state.view().PriceMax();
        state.view().VZoomAtPixel(cy, vzoom_factor);
        indicator_manager::RebuildCost(state);
        if (dump_mode) printf("[vzoom] factor=%.4f  range [%.4f,%.4f] -> [%.4f,%.4f] zoomed=%d\n",
                              vzoom_factor, lo0, hi0,
                              state.view().PriceMin(), state.view().PriceMax(),
                              (int)state.view().PriceZoomed());
    }

    // headless 回归：--sweights a,b,c 设定各副图相对权重并重排（任务 #82）
    if (has_sweights && !sweights_list.empty()) {
        std::vector<float> ws;
        std::string cur;
        for (char ch : sweights_list) {
            if (ch == ',') { if (!cur.empty()) { ws.push_back((float)std::atof(cur.c_str())); cur.clear(); } }
            else cur += ch;
        }
        if (!cur.empty()) ws.push_back((float)std::atof(cur.c_str()));
        if (!ws.empty()) {
            state.sub_weights = ws;   // LayoutPanes 会按 sub_count 截断/补默认并归一化
            indicator_manager::LayoutPanes(state, state.client_w, state.client_h);
            if (dump_mode) {
                printf("[sweights] set %zu weights ->", ws.size());
                for (float w : state.sub_weights) printf(" %.3f", w);
                printf("\n");
                for (size_t i = 0; i < state.sub_rects.size(); ++i)
                    printf("[sweights]   sub[%zu] top=%.1f bottom=%.1f h=%.1f\n",
                           i, state.sub_rects[i].top, state.sub_rects[i].bottom,
                           state.sub_rects[i].bottom - state.sub_rects[i].top);
            }
        }
    }

    // headless 回归：--svset <i> <min> <max> 设定第 i 个副图 Y 轴手动量程（任务 #83）
    if (has_svset) {
        if (svset_index >= 0 && (size_t)svset_index < state.sub_zoom_min.size()) {
            state.sub_zoom_min[(size_t)svset_index] = svset_min;
            state.sub_zoom_max[(size_t)svset_index] = svset_max;
            state.sub_zoomed[(size_t)svset_index]  = 1;
            if (dump_mode) printf("[svset] pane %d -> [%.4f, %.4f] (n=%zu)\n",
                                  svset_index, svset_min, svset_max, state.sub_zoom_min.size());
        } else if (dump_mode) {
            printf("[svset] index %d out of range (n=%zu)\n", svset_index, state.sub_zoom_min.size());
        }
    }

    // headless 回归：--simvzoom 用合成消息驱动 InputController，
    // 验证「左键在右侧价格轴条带上下拖动」是否真能触发主图垂直缩放（不需要真实窗口）。
#ifdef _WIN32
    {
        if (ParseFlag(L"--simvzoom")) {
            const float cw = 1200.f, ch = 700.f;   // 固定窗口尺寸（仅用于布局，避免依赖真实 WM_SIZE）
            state.client_w = cw;
            state.client_h = ch;
            indicator_manager::LayoutPanes(state, cw, ch);
            HWND fake = (HWND)0x1234;
            const int ax = (int)cw - 30;            // 价格轴条带内（w-64 .. w）
            const float mid = state.main_pane.top +
                             (state.main_pane.bottom - state.main_pane.top) * 0.5f;
            const int ay = (int)mid;
            const float lo0 = state.view().PriceMin();
            const float hi0 = state.view().PriceMax();
            // —— 路径①：左键在右轴条带按下 → 上拖 40px → 抬起 ——
            input_controller::HandleMessage(fake, WM_LBUTTONDOWN, 0, MAKELPARAM(ax, ay));
            const bool down_zoom = state.vzoom_dragging;
            input_controller::HandleMessage(fake, WM_MOUSEMOVE, 0, MAKELPARAM(ax, ay - 40)); // 上拖=放大
            const float lo1 = state.view().PriceMin();
            const float hi1 = state.view().PriceMax();
            input_controller::HandleMessage(fake, WM_LBUTTONUP, 0, MAKELPARAM(ax, ay - 40));
            printf("[simvzoom] fixed cw=%.0f main_pane=[%.0f,%.0f] drag-hit=%d\n",
                   cw, state.main_pane.top, state.main_pane.bottom, (int)down_zoom);
            printf("[simvzoom] drag range [%.4f,%.4f] -> [%.4f,%.4f] zoomed=%d\n",
                   lo0, hi0, lo1, hi1, (int)state.view().PriceZoomed());
            // —— 路径②：Ctrl + 滚轮（光标落在主图区中部）垂直缩放 ——
            const float wy = mid;
            input_controller::HandleMessage(fake, WM_MOUSEWHEEL,
                                           MAKEWPARAM(MK_CONTROL, 120),
                                           MAKELPARAM(ax, (int)wy));
            printf("[simwheel] after Ctrl+wheel-up range [%.4f,%.4f] zoomed=%d\n",
                   state.view().PriceMin(), state.view().PriceMax(),
                   (int)state.view().PriceZoomed());
        }
    }
#endif

    {
        int bench = 0;
        if (ParseIntArg(L"--bench-zoom", bench) && bench > 0) {
            const auto tz = std::chrono::steady_clock::now();
            for (int i = 0; i < bench; ++i) input_controller::ZoomKeepingCursor(state, 1.15f);
            const double ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - tz).count();
            printf("[bench] zoom x%d = %.1f ms (%.2f ms/op)\n", bench, ms, ms / bench);
            return 0;
        }
    }

    // 纯绘制基准：只跑 Begin/DrawChart/End，不含 PNG/RAW 写盘
    {
        int frames = 0;
        if (ParseIntArg(L"--bench-frame", frames) && frames > 0) {
            int bw_i = state.client_w, bh_i = state.client_h;
            ParseIntArg(L"--bench-w", bw_i);
            ParseIntArg(L"--bench-h", bh_i);
            state.client_w = bw_i;
            state.client_h = bh_i;
            indicator_manager::LayoutPanes(state, bw_i, bh_i);
            state.view().SetViewport(bw_i, bh_i);
            const plat::u32 bw = (plat::u32)bw_i;
            const plat::u32 bh = (plat::u32)bh_i;
            if (!state.renderer().InitOffscreen(bw, bh)) return 3;
            // 预热
            for (int i = 0; i < 2; ++i) {
                state.renderer().Begin();
                painter::DrawChart(state);
                state.renderer().End();
            }
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < frames; ++i) {
                state.renderer().Begin();
                painter::DrawChart(state);
                state.renderer().End();
            }
            const double ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - t0).count();
            printf("[bench-frame] %ux%u x%d = %.1f ms (%.2f ms/frame, %.0f fps ceiling)\n",
                   bw, bh, frames, ms, ms / frames, 1000.0 / (ms / frames));
            state.renderer().Shutdown();
            return 0;
        }
    }

    // 无界面诊断（macOS 专用，不显示窗口）：重绘入口链路 / AppKit 上下文方向
#ifdef __APPLE__
    {
        extern int MacProbeRepaintPath();
        extern int MacProbeAppKitCTM();
        if (ParseFlag(L"--probe-repaint")) {
            const int rc = MacProbeRepaintPath();
            state.renderer().Shutdown();
            return rc;
        }
        if (ParseFlag(L"--probe-ctm")) {
            const int rc = MacProbeAppKitCTM();
            state.renderer().Shutdown();
            return rc;
        }
    }
#endif

    // 无界面验证：直绘路径与离屏路径的像素等价校验（macOS 专用诊断）
    {
        int vw = 0, vh = 0;
        if (ParseIntArg(L"--verify-direct", vw) && vw > 0) {
            ParseIntArg(L"--verify-direct-h", vh);
            if (vh <= 0) vh = state.client_h;
            state.client_w = vw;
            state.client_h = vh;
            indicator_manager::LayoutPanes(state, vw, vh);
            state.view().SetViewport(vw, vh);
#ifdef __APPLE__
            extern int MacVerifyDirectRender(AppState&, unsigned int, unsigned int);
            extern int MacBenchDirectRender(AppState&, unsigned int, unsigned int, int);
            if (ParseFlag(L"--bench-direct")) {
                const int rc = MacBenchDirectRender(state, (unsigned)vw, (unsigned)vh, 60);
                state.renderer().Shutdown();
                return rc;
            }
            const int rc = MacVerifyDirectRender(state, (unsigned)vw, (unsigned)vh);
            state.renderer().Shutdown();
            return rc;
#else
            printf("[direct-verify] 仅 macOS 支持该校验\n");
            state.renderer().Shutdown();
            return 0;
#endif
        }
    }

    // 无界面验证：合成工具栏点击（日/周/月/季/年），检查按钮路径和聚合结果
    if (ParseFlag(L"--simperiod-click")) {
#ifndef _WIN32
        const auto buttons = painter::ComputeToolbar(state, (float)state.client_w);
        for (int id = AppState::kPeriodDay; id <= 9; ++id) {
            for (const auto& b : buttons) {
                if (b.kind != 0 || b.id != id) continue;
                plat::Event e;
                e.type = plat::Event::MouseDown;
                e.x = (int)((b.x0 + b.x1) * 0.5f);
                e.y = (int)(AppState::kTopBand * 0.5f);
                e.native_hwnd = state.hwnd;
                input_controller::HandleEvent(e);
                auto md = state.LockMarketData();
                printf("[period-click] id=%d state=%d bars=%zu\n",
                       id, state.period, md ? md->bars.size() : 0);
                break;
            }
        }
#endif
        state.renderer().Shutdown();
        return 0;
    }

#ifdef __APPLE__
    if (has_ui_smoke_backtest && !has_backtest) {
        auto md = state.LockMarketData();
        if (md && !md->bars.empty() && !tdx_day::IsIndexCode(state.data_symbol)) {
            const bool ok = app_menu::RunBacktestVolume(state, md->bars.front().time,
                                                        md->bars.back().time, 3.4, 1.4, 3.0);
            printf("[menu-backtest] ok=%d trades=%zu\n",
                   ok ? 1 : 0, state.backtest_view.trades.size());
            for (const auto& tr : state.backtest_view.trades) {
                printf("[menu-trade] B %lld @ %.2f (%d) -> S %lld @ %.2f (%d)\n",
                       (long long)tr.entry_time, tr.entry_price, tr.entry_index,
                       (long long)tr.exit_time, tr.exit_price, tr.exit_index);
            }
        }
    }
#endif

    if (has_backtest) {
        auto md = state.LockMarketData();
        if (md && !md->bars.empty()) {
            backtest::BacktestConfig bcfg;
            bcfg.symbol = state.data_symbol;
            bcfg.name = plat::WideToUtf8(symbol_index::NameOf(state.data_symbol));
            auto rr = backtest::RunWithRules(md->bars, {}, bcfg,
                                             backtest::VolumeBreakoutBuyRule{},
                                             backtest::TwoDayTakeProfitExitRule{});
            state.backtest_view = backtest_view::FromResult(
                md->bars, state.data_symbol, state.adjust_mode, 0,
                (int)md->bars.size() - 1, rr);
            printf("[backtest] ok=%d trades=%zu terminal_nav=%.4f error=%s\n",
                   rr.ok ? 1 : 0, rr.trades.size(), rr.perf.terminal_nav, rr.error.c_str());
            for (const auto& tr : rr.trades) {
                printf("[trade] B %lld @ %.2f (%d) -> S %lld @ %.2f (%d) ret=%.4f reason=%d\n",
                       (long long)tr.entry_time, tr.entry_price, tr.entry_index,
                       (long long)tr.exit_time, tr.exit_price, tr.exit_index,
                       tr.net_ret, (int)tr.exit_reason);
            }
        }
    }

    if (dump_mode) {
        const auto t0 = std::chrono::steady_clock::now();
        const int rc = painter::DumpFrame(state, dump_path);
        const double ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - t0).count();
        printf("[render] %.1f ms\n", ms);
        return rc;
    }

    // 窗口（平台无关）：由 plat::CreateWindow() 按平台创建（Windows=Win32，macOS=Cocoa）
    auto window = plat::CreateAppWindow();
#ifdef _WIN32
    if (!window->Create(L"KLine Engine (Route B / Direct2D + 键盘精灵)", 1280, 720)) return 1;
#else
    // macOS：窗口尺寸由 Cocoa 后端按屏幕可用区域决定，这里给的只是最小值
    if (!window->Create(L"KLine Engine", 1280, 720)) return 1;
#endif

    if (!state.renderer().Init(window->Handle())) {
        ReportError(L"Error", L"渲染后端初始化失败");
        return 1;
    }

    state.hwnd = window->Handle();

    // 首帧布局：macOS 没有 WM_SIZE，这里主动取客户区尺寸并画第一帧
    {
        int cw = 0, ch = 0;
        window->GetContentSize(cw, ch);
        if (cw > 0 && ch > 0) {
            state.client_w = cw;
            state.client_h = ch;
            state.renderer().Resize((plat::u32)cw, (plat::u32)ch);
            state.view().SetViewport(cw, ch);
            indicator_manager::LayoutPanes(state, cw, ch);
        }
        state.renderer().Begin();
        painter::DrawChart(state);
        state.renderer().End();
    }

#ifdef __APPLE__
    // 诊断：窗口起来 N 秒后在运行时切换标的，用于验证
    // 「事件 → SwitchSymbol → InvalidateWindow → drawRect 直绘 → 画面更新」整条链路。
    // headless 的 --keys 验证不到这条链路（dump 模式 hwnd 为空，重绘请求直接被丢掉）。
    {
        int close_after_ms = 0;
        if (ParseIntArg(L"--ui-auto-close", close_after_ms) && close_after_ms > 0) {
            extern void MacRunAfter(std::function<void()> fn, double seconds);
            extern void MacCloseMainWindow();
            MacRunAfter([]() { MacCloseMainWindow(); }, (double)close_after_ms / 1000.0);
        }
        std::string code;
        if (ParseAsciiArg(L"--ui-auto-switch", code) && !code.empty()) {
            int delay_ms = 3000;
            ParseIntArg(L"--ui-auto-switch-delay", delay_ms);
            extern void MacRunAfter(std::function<void()> fn, double seconds);
            MacRunAfter([&state, code]() {
                const bool ok = indicator_manager::SwitchSymbol(state, code);
                std::fprintf(stderr, "[ui-switch] %s -> %s\n",
                             ok ? "OK" : "FAILED", code.c_str());
            }, (double)delay_ms / 1000.0);
        }
    }
#endif

    // 一帧绘制回调：macOS 由视图在 drawRect 时调用（延迟绘制 + 合并重绘请求）；
    // Windows 走 WM_PAINT，不使用该回调。
    window->SetRenderCallback([&state]() {
#ifdef __APPLE__
        // RPS 后台加载完成：在此调度一次延迟重算（不能在 drawRect 内改 result），
        // 随后重绘副图，用户无需手动刷新就能看到三条 RPS 线。
        if (rps_engine::Engine::Instance().ConsumeJustLoaded()) {
            extern void MacRunAfter(std::function<void()> fn, double seconds);
            MacRunAfter([&state]() {
                indicator_manager::RebuildAllIndicators(state);
                plat::InvalidateWindow(state.hwnd);
            }, 0.05);
        }
#endif
        state.renderer().Begin();
        painter::DrawChart(state);
        state.renderer().End();
    });

    formula_manager::RefreshUserFormulas();   // 启动即加载用户公式缓存，键盘精灵可直接按名调出
    indicator_manager::UpdateWindowTitle(state);

    // 菜单栏：数据 / 指标 / AI模型（指标项勾选状态随指标增删自动同步）
    app_menu::Build(state, window->NativeInstance(), state.hwnd);

    // 自动化冒烟：只构建菜单后退出（配 KLINE_DUMP_MENU=1 打印菜单树），不显示窗口。
    if (ParseFlag(L"--ui-smoke-menu")) {
        state.renderer().Shutdown();
        return 0;
    }

#ifdef __APPLE__
    {
        extern int MacProbeWindowConfig();
        if (ParseFlag(L"--probe-window")) {
            const int rc = MacProbeWindowConfig();
            state.renderer().Shutdown();
            return rc;
        }
    }
#endif

    window->Show();

    // 自动化冒烟：打开一次公式编辑器后立即退出
    if (ParseFlag(L"--ui-smoke-editor")) {
        formula_manager::FormulaDef smoke_def;
        smoke_def.type = formula_manager::FormulaType::Tech;
        smoke_def.name = "冒烟公式";
        smoke_def.source = "MA:MA(CLOSE,5);\n";
        formula_manager::RunFormulaEditor(state.hwnd, &state, smoke_def, true);
        state.renderer().Shutdown();
        return 0;
    }

    // 自动化冒烟：合成一次右键短按，验证指标右键菜单事件链路（配 KLINE_UI_SMOKE=1 自动关闭菜单）
    // 自动化冒烟：验证参数枚举菜单（KLINE_UI_SMOKE=1 时不弹菜单）
    if (ParseFlag(L"--ui-choice-smoke")) {
        int choice = -1;
        const bool ok = plat::PickChoice(L"选择参数值",
                                         {L"MA", L"EMA", L"SMA", L"WMA"}, choice);
        printf("[choice] ok=%d index=%d\n", ok ? 1 : 0, choice);
        state.renderer().Shutdown();
        return 0;
    }

    // 诊断：核对 DMI 参数面板在不同平滑类型下的可见参数（条件显示）
    if (ParseFlag(L"--probe-dmi-params")) {
        const int idx = indicator_catalog::FindByCode(L"DMI");
        if (idx < 0) {
            printf("[dmi-params] 未找到 DMI\n");
            state.renderer().Shutdown();
            return 0;
        }
        indicator_manager::EnsureParams(state);
        const auto& schema = indicator_catalog::ParamSchema(idx);
        int enum_idx = -1;
        for (size_t i = 0; i < schema.size(); ++i)
            if (schema[(size_t)i].type == indicator_catalog::ParamType::Enum) enum_idx = (int)i;
        for (const wchar_t* type : {L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA"}) {
            if (enum_idx >= 0)
                indicator_manager::SetSlotEnum(state, idx, enum_idx, type);
            const auto& set = state.indicator_params[(size_t)idx];
            std::wstring shown;
            for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
                if (!indicator_catalog::ParamVisible(idx, set, i)) continue;
                if (!shown.empty()) shown += L", ";
                shown += schema[i].name;
            }
            printf("[dmi-params] %-9s 可见参数: %s\n",
                   plat::WideToUtf8(type).c_str(), plat::WideToUtf8(shown).c_str());
        }
        printf("[dmi-params] 标题: %s\n",
               plat::WideToUtf8(indicator_catalog::ParamTitle(
                   idx, state.indicator_params[(size_t)idx])).c_str());
        state.renderer().Shutdown();
        return 0;
    }

    // 诊断：RPS 五套宇宙（headless，读真实通达信数据；界面不接入）
    if (ParseFlag(L"--probe-rps")) {
        std::string root;
        {
            std::string arg;
            if (ParseAsciiArg(L"--vipdoc", arg)) root = arg;
            else if (!tdx_day::DetectVipdocRoot(root)) {
                printf("[rps] 未找到 vipdoc 根目录\n");
                state.renderer().Shutdown();
                return 1;
            }
        }
        adjust_factor_store::Init(AppState::GetDataDir() + "/adjust_factors.json");
        rps_engine::Engine::Instance().Build(root);
        std::string cmp;
        if (ParseAsciiArg(L"--rps-compare", cmp)) {
            // cmp = kind[,group]，配合 --code / --rps-n / --rps-date 输出精确值供 Python 对齐
            std::string group;
            const size_t comma = cmp.find(',');
            if (comma != std::string::npos) {
                group = cmp.substr(comma + 1);
                cmp = cmp.substr(0, comma);
            }
            std::string code;
            ParseAsciiArg(L"--code", code);
            int n = 20, date = 0;
            ParseIntArg(L"--rps-n", n);
            ParseIntArg(L"--rps-date", date);
            const auto r = rps_engine::Engine::Instance().Query(code, cmp, n, group);
            if (!r.ok) {
                printf("[rps-compare] NOT FOUND %s %s %s N=%d\n",
                       cmp.c_str(), group.c_str(), code.c_str(), n);
            } else {
                size_t at = r.dates.size() ? r.dates.size() - 1 : 0;
                if (date) {
                    const auto it = std::lower_bound(r.dates.begin(), r.dates.end(), date);
                    if (it != r.dates.end() && *it == date) at = (size_t)(it - r.dates.begin());
                }
                printf("[rps-compare] %s %s %s N=%d date=%d val=%.6f rows=%zu\n",
                       cmp.c_str(), group.c_str(), code.c_str(), n,
                       at < r.dates.size() ? r.dates[at] : 0,
                       at < r.values.size() ? r.values[at] : NAN, r.dates.size());
            }
        } else {
            rps_engine::Engine::Instance().Dump();
        }
        state.renderer().Shutdown();
        return 0;
    }

    // 诊断：核对 DMI 的平滑类型（不同类型应给出不同 ADX；MA 必须与旧版一致）
    {
        std::string smooth_type;
        if (ParseAsciiArg(L"--probe-dmi", smooth_type) && !smooth_type.empty()) {
            auto md = state.LockMarketData();
            std::vector<float> hi, lo, cl;
            if (md) {
                for (const auto& b : md->bars) {
                    hi.push_back(b.high);
                    lo.push_back(b.low);
                    cl.push_back(b.close);
                }
            }
            const DmiResult r = compute_dmi(hi, lo, cl, 14, 6,
                                            fivts_smooth::ParseKind(smooth_type), 0.05f, 0.f);
            printf("[dmi] smooth_type=%s bars=%zu\n", smooth_type.c_str(), cl.size());
            // 波动度：相邻有效点一阶差分的平均绝对值（越小越平滑）
            auto roughness = [](const std::vector<float>& v) {
                double sum = 0.0; int n = 0;
                for (size_t i = 1; i < v.size(); ++i) {
                    if (!(v[i] == v[i]) || !(v[i - 1] == v[i - 1])) continue;
                    sum += std::fabs((double)v[i] - (double)v[i - 1]);
                    ++n;
                }
                return n > 0 ? sum / n : 0.0;
            };
            printf("[dmi] 波动度 PDI=%.4f MDI=%.4f ADX=%.4f ADXR=%.4f\n",
                   roughness(r.pdi), roughness(r.mdi), roughness(r.adx), roughness(r.adxr));
            int printed = 0;
            for (size_t i = r.adx.size(); i > 0 && printed < 5; --i) {
                const size_t k = i - 1;
                if (!(r.adx[k] == r.adx[k])) continue;      // 跳过 NaN
                printf("[dmi]   adx[%zu]=%.4f adxr=%.4f pdi=%.2f mdi=%.2f\n",
                       k, r.adx[k], r.adxr[k], r.pdi[k], r.mdi[k]);
                ++printed;
            }
            state.renderer().Shutdown();
            return 0;
        }
    }

    // 离线构建全市场情绪指标（上涨得分比例）缓存，从 vipdoc 自行算，不读 Python 缓存
    if (ParseFlag(L"--upscore-build")) {
        std::string root;
        if (!ParseAsciiArg(L"--vipdoc", root)) {
            if (!tdx_day::DetectVipdocRoot(root)) root = state.vipdoc_root;
        }
        std::string adj;
        if (!ParseAsciiArg(L"--adj", adj)) adj = AppState::GetDataDir() + "/adjust_factors.json";
        const bool ok = market_up_score::Build(root, adj);
        printf("[upscore-build] %s\n", ok ? "OK" : "FAILED");
        state.renderer().Shutdown();
        return ok ? 0 : 1;
    }

    // 诊断：打印情绪指标缓存末几日（headless，只读缓存）
    if (ParseFlag(L"--upscore-probe")) {
        market_up_score::Probe();
        state.renderer().Shutdown();
        return 0;
    }

    // 诊断：导出指标目录树（分类 -> 组 -> 指标），用于核对菜单结构而无需开窗口
    if (ParseFlag(L"--print-catalog")) {
        for (int ci = 0; ci < indicator_catalog::CategoryCount(); ++ci) {
            const auto& cat = indicator_catalog::CategoryAt(ci);
            printf("[catalog] 分类 %s\n", plat::WideToUtf8(cat.title).c_str());
            for (int gi : cat.groups) {
                const auto& grp = indicator_catalog::GroupAt(gi);
                printf("[catalog]   组 %s :", plat::WideToUtf8(grp.title).c_str());
                for (int ei : grp.entries)
                    printf(" %s", plat::WideToUtf8(indicator_catalog::At(ei).code).c_str());
                printf("\n");
            }
        }
        state.renderer().Shutdown();
        return 0;
    }

    // 自动化验证：参数输入框编辑态按方向键不应缩放视图（Windows 的 WM_KEYDOWN 直接 break）
    if (ParseFlag(L"--ui-param-arrow-smoke")) {
        const auto L = painter::ComputeParamPanel(state);
        int target_row = -1;
        for (size_t i = 0; i < L.rows.size() && L.visible; ++i) {
            const auto& bind = state.param_row_bindings[i];
            const auto k = (indicator_catalog::ParamType)bind.kind;
            // Int/Float 直接可编辑；PeriodList 的每一项也可编辑（MA 的五组参数就是这种）
            if (k == indicator_catalog::ParamType::Int ||
                k == indicator_catalog::ParamType::Float ||
                (k == indicator_catalog::ParamType::PeriodList && bind.item_index >= 0)) {
                target_row = (int)i;
                break;
            }
        }
        if (target_row >= 0) {
            const auto& r = L.rows[(size_t)target_row];
            plat::Event md;
            md.type = plat::Event::MouseDown;
            md.x = (int)((r.input_x0 + r.input_x1) * 0.5f);
            md.y = (int)((r.input_y0 + r.input_y1) * 0.5f);
            md.native_hwnd = state.hwnd;
            input_controller::HandleEvent(md);
            printf("[param-arrow] editing=%d\n", state.param_edit_row);

            const float before = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
            plat::Event key;
            key.type = plat::Event::KeyDown;
            key.key = 126;                        // 上箭头
            input_controller::HandleEvent(key);
            const float after = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
            printf("[param-arrow] visible before=%.0f after=%.0f => %s\n",
                   before, after,
                   (std::fabs(after - before) < 0.5f) ? "OK(不缩放)" : "FAIL(图被缩放)");

            plat::Event enter = key;
            enter.key = 36;                       // 回车提交
            input_controller::HandleEvent(enter);
            printf("[param-arrow] after-enter editing=%d\n", state.param_edit_row);
        } else {
            printf("[param-arrow] 未找到可编辑的数值参数行\n");
        }
        state.renderer().Shutdown();
        return 0;
    }

    if (ParseFlag(L"--ui-rightclick-smoke")) {
        // 点副图整块必定命中该副图指标（与 Windows 右键口径一致）
        const int hit_y = state.sub_rects.empty()
                              ? 300
                              : (int)((state.sub_rects[0].top + state.sub_rects[0].bottom) * 0.5f);
        plat::Event down;
        down.type = plat::Event::MouseDown;
        down.button = 1;
        down.x = 300; down.y = hit_y;
        down.native_hwnd = state.hwnd;
        input_controller::HandleEvent(down);
        plat::Event up = down;
        up.type = plat::Event::MouseUp;
        input_controller::HandleEvent(up);
        // 模拟 macOS 重复投递抬起事件：菜单/缩放都只允许触发一次
        input_controller::HandleEvent(up);
        input_controller::HandleEvent(up);
        state.renderer().Shutdown();
        return 0;
    }

    // 自动化冒烟：在主图 MA 线上做一次右键，检查命中与视图是否被误缩放
    if (ParseFlag(L"--ui-ma-rightclick-smoke")) {
        int hit_catalog = -2;
        float hx = 300.f, hy = 300.f;
        if (!state.overlays.empty() && !state.overlays[0].result.lines.empty()) {
            const auto& line = state.overlays[0].result.lines[0];
            const int idx = (state.view().FirstVisibleIndex() + state.view().LastVisibleIndex()) / 2;
            if (idx >= 0 && idx < (int)line.size() && IsValid(line[(size_t)idx])) {
                hx = state.view().IndexToX((float)idx);
                hy = state.view().PriceToY(line[(size_t)idx]);
                hit_catalog = painter::HitTestIndicator(state, hx, hy);
            }
        }
        const float before = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
        printf("[ma-hit] x=%.1f y=%.1f catalog=%d before=[%d,%d]\n", hx, hy, hit_catalog,
               state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
        plat::Event down;
        down.type = plat::Event::MouseDown;
        down.button = 1;
        down.x = (int)hx; down.y = (int)hy;
        down.native_hwnd = state.hwnd;
        input_controller::HandleEvent(down);
        plat::Event up = down;
        up.type = plat::Event::MouseUp;
        input_controller::HandleEvent(up);
        const float after = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
        printf("[ma-click] visible before=%.0f after=%.0f  after=[%d,%d]\n", before, after,
               state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
        state.renderer().Shutdown();
        return 0;
    }


    // 自动化冒烟：验证右键菜单 Delete 命令（不弹菜单）
    if (ParseFlag(L"--ui-delete-smoke")) {
        const int before = (int)state.overlays.size() + (int)state.sub_panes.size();
        if (!state.overlays.empty() && !state.overlays[0].result.lines.empty()) {
            const auto& line = state.overlays[0].result.lines[0];
            const int idx = (state.view().FirstVisibleIndex() + state.view().LastVisibleIndex()) / 2;
            if (idx >= 0 && idx < (int)line.size() && IsValid(line[(size_t)idx])) {
                const float hx = state.view().IndexToX((float)idx);
                const float hy = state.view().PriceToY(line[(size_t)idx]);
                state.context_catalog = painter::HitTestIndicator(state, hx, hy);
            }
        }
        input_controller::HandleMenuCommand(AppState::kIdDeleteIndicator);
        const int after = (int)state.overlays.size() + (int)state.sub_panes.size();
        printf("[delete] catalog=%d active %d -> %d\n", state.context_catalog, before, after);
        state.renderer().Shutdown();
        return 0;
    }

    if (ParseFlag(L"--ui-rightdrag-smoke")) {
        const float before = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
        plat::Event down;
        down.type = plat::Event::MouseDown;
        down.button = 1;
        down.x = 300; down.y = 300;
        down.native_hwnd = state.hwnd;
        input_controller::HandleEvent(down);
        plat::Event move = down;
        move.type = plat::Event::MouseMove;
        move.x = 500;
        input_controller::HandleEvent(move);
        plat::Event up = move;
        up.type = plat::Event::MouseUp;
        input_controller::HandleEvent(up);
        // 重复抬起不应再触发任何动作
        input_controller::HandleEvent(up);
        input_controller::HandleEvent(up);
        const float after = state.view().LastVisibleIndex() - state.view().FirstVisibleIndex();
        printf("[rightdrag] visible before=%.0f after=%.0f\n", before, after);
        state.renderer().Shutdown();
        return 0;
    }


    if (ParseFlag(L"--ui-smoke")) {
        formula_manager::RunFormulaManager(state.hwnd, &state);
        state.renderer().Shutdown();
        return 0;
    }


    // 主循环：平台无关事件入口（迁移期内部复用 Win32 消息逻辑）
    window->Run([](const plat::Event& e) -> intptr_t {
        return input_controller::HandleEvent(e);
    });

    state.renderer().Shutdown();
    return 0;
}

#ifdef _WIN32
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    return RunApp();
}
#else
int main(int argc, char** argv) {
    g_argc = argc;
    g_argv = argv;
    return RunApp();
}
#endif
