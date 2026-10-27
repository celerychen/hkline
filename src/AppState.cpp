#include "AppState.h"

// ============================================================
// AppState 实现：单例、常量、市场数据无锁双缓冲
// ============================================================

AppState& AppState::Get() {
    static AppState instance;     // Meyers 单例：线程安全地只构造一次
    return instance;
}

D2D1_COLOR_F AppState::Col(unsigned r, unsigned g, unsigned b, float a) {
    return D2D1_COLOR_F{ r / 255.f, g / 255.f, b / 255.f, a };
}

bool AppState::PublishMarketData(KLineSeries&& bars) {
    // 在堆对象上就地构造 fn_ctx，使其 data 指向本对象内部的 bars：
    //   fn_ctx 与 bars 同生命周期，后台发布 / UI 读取都不会悬空。
    // 同时构造列式 frame（指标计算入口），一次构造、随快照发布。
    auto sp = std::make_shared<MarketData>();
    sp->bars = std::move(bars);
    sp->fn_ctx = formula::FnCtx{ &sp->bars, (int)sp->bars.size() };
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

std::string AppState::GetExeDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring ws(buf);
    size_t pos = ws.find_last_of(L"\\/");
    std::wstring dir = (pos == std::wstring::npos) ? L"." : ws.substr(0, pos);
    int len = WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(len > 0 ? len - 1 : 0), '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, &s[0], len, nullptr, nullptr);
    return s;
}
