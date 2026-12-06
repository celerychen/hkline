#include "platform/Types.h"
#include "platform/fs_util.h"
#include "AppState.h"

#include <filesystem>
#include <vector>

// ============================================================
// AppState 实现：单例、常量、市场数据无锁双缓冲
// ============================================================

AppState& AppState::Get() {
    static AppState instance;     // Meyers 单例：线程安全地只构造一次
    return instance;
}

plat::Color AppState::Col(unsigned r, unsigned g, unsigned b, float a) {
    return plat::Color{ r / 255.f, g / 255.f, b / 255.f, a };
}

bool AppState::PublishMarketData(KLineSeries&& bars) {
    // 在堆对象上就地构造 fn_ctx，使其 data 指向本对象内部的 bars：
    //   fn_ctx 与 bars 同生命周期，后台发布 / UI 读取都不会悬空。
    // 同时构造列式 frame（指标计算入口），一次构造、随快照发布。
    auto sp = std::make_shared<MarketData>();
    sp->bars = std::move(bars);
    sp->frame = BuildFrame(sp->bars);

    const bool frame_ok = VerifyFrame(sp->bars, sp->frame);

    std::lock_guard<std::mutex> lk(market_mtx_);
    market_ = std::move(sp);   // shared_ptr<MarketData> -> shared_ptr<const MarketData>
    return frame_ok;
}

std::shared_ptr<const MarketData> AppState::LockMarketData() const {
    // 加锁拷贝：返回 shared_ptr 副本（增加引用计数），调用方持有期间数据不会被释放
    std::lock_guard<std::mutex> lk(market_mtx_);
    return market_;
}

#ifdef _WIN32
#include <windows.h>
#else
#include <climits>
#include <cstdlib>
#include <mach-o/dyld.h>
#include <unistd.h>
#endif

std::string AppState::GetExeDir() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring ws(buf);
    size_t pos = ws.find_last_of(L"\\/");
    std::wstring dir = (pos == std::wstring::npos) ? L"." : ws.substr(0, pos);
    int len = WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(len > 0 ? len - 1 : 0), '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, &s[0], len, nullptr, nullptr);
    return s;
#else
    // macOS：取可执行文件真实路径的目录（与 Windows GetModuleFileName 同语义），
    // 这样从任何目录启动，数据/导出文件都落在应用目录附近，而不是当前工作目录。
    char buf[PATH_MAX];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) != 0) return ".";
    char resolved[PATH_MAX];
    const char* path = realpath(buf, resolved) ? resolved : buf;
    std::string full(path);
    const size_t pos = full.find_last_of('/');
    return pos == std::string::npos ? std::string(".") : full.substr(0, pos);
#endif
}

namespace {

// 逐级向上查找已存在的 <name> 目录。
// 候选根（依次尝试）：
//   1) 可执行文件所在目录        —— 直接跑 build/bin/kline 的情形
//   2) 当前工作目录              —— 从终端在工程目录启动的情形
//   3) 构建期工程根 KLINE_PROJECT_ROOT —— 从 .app 包 / 软链启动时也能回到工程目录
// 全部找不到才回退到 exe_dir/<name>（并由调用方创建）。
std::string FindUpwardDir(const std::string& name) {
    const std::string exe_dir = AppState::GetExeDir();
    std::vector<std::string> roots;
    roots.push_back(exe_dir);
    std::error_code ec;
    const std::string cwd = std::filesystem::current_path(ec).string();
    if (!ec && !cwd.empty()) roots.push_back(cwd);
#ifdef KLINE_PROJECT_ROOT
    roots.push_back(KLINE_PROJECT_ROOT);
#endif

    // 不能只判断目录存在：历史上曾留下空的 build/bin/database（只有 capital.bin），
    // 它会抢占真正带 adjust_factors.json / sh000001_daily.csv 的工程目录。
    // 改为按「关键文件数量」打分，取分数最高的候选。
    std::string best;
    int best_score = 0;
    for (const std::string& root : roots) {
        std::string d = root;
        for (int level = 0; level < 6; ++level) {
            const std::string cand = d + "/" + name;
            if (plat::DirExists(cand)) {
                int score = 0;
                if (name == "database") {
                    score += plat::FileExists(cand + "/adjust_factors.json") ? 2 : 0;
                    score += plat::FileExists(cand + "/sh000001_daily.csv") ? 2 : 0;
                    score += plat::FileExists(cand + "/capital.bin") ? 1 : 0;
                } else if (name == "formulas") {
                    score = (int)plat::ListFiles(cand, ".txt").size();
                } else {
                    score = 1;
                }
                if (score > best_score) { best = cand; best_score = score; }
            }
            const size_t pos = d.find_last_of("/\\");
            if (pos == std::string::npos || d == "/" || d.size() <= 1) break;
            d = d.substr(0, pos);
        }
    }
    if (best_score > 0) return best;
    return exe_dir + "/" + name;
}

}  // namespace

std::string AppState::GetDataDir() { return FindUpwardDir("database"); }
std::string AppState::GetFormulaDir() { return FindUpwardDir("formulas"); }
