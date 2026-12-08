// ============================================================
// platform/win/WindowWin32.cpp —— Windows 窗口 + 消息循环实现
//   * 负责注册窗口类、创建 HWND、跑 GetMessage 循环；
//   * 把 Win32 消息翻译成 plat::Event，交给上层 handler；
//   * 迁移期 Event 同时携带原始消息字段，供既有 InputController 复用。
// ============================================================
#include "platform/IWindow.h"

#include <windows.h>
#include <windowsx.h>   // GET_X_LPARAM / GET_Y_LPARAM

namespace plat {

namespace {
const wchar_t* kWinClass = L"KLineChartWnd";

LRESULT CALLBACK WndProcThunk(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
}  // namespace

class Win32Window : public IWindow {
public:
    ~Win32Window() override {
        if (hwnd_) DestroyWindow(hwnd_);
        if (hinst_) UnregisterClassW(kWinClass, hinst_);
    }

    bool Create(const std::wstring& title, int width, int height) override {
        hinst_ = GetModuleHandleW(nullptr);
        WNDCLASSW wc{};
        wc.style         = CS_DBLCLKS;             // 需要双击消息（价格轴双击复位）
        wc.lpfnWndProc   = WndProcThunk;
        wc.hInstance     = hinst_;
        wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
        // 深色背景：首帧到来之前的擦除用深色而非白色，避免白屏闪烁
        static HBRUSH bg = CreateSolidBrush(RGB(0x0B, 0x0E, 0x12));
        wc.hbrBackground = bg;
        wc.lpszClassName = kWinClass;
        RegisterClassW(&wc);

        hwnd_ = CreateWindowExW(0, kWinClass, title.c_str(), WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                                nullptr, nullptr, hinst_, nullptr);
        if (!hwnd_) return false;
        SetWindowLongPtrW(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        return true;
    }

    void Show() override { ShowWindow(hwnd_, SW_SHOW); UpdateWindow(hwnd_); }
    void Invalidate() override { if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE); }
    void SetTitle(const std::wstring& title) override { if (hwnd_) SetWindowTextW(hwnd_, title.c_str()); }
    WindowHandle Handle() const override { return hwnd_; }

    void SetRenderCallback(std::function<void()> fn) override { render_fn_ = std::move(fn); }

    void GetContentSize(int& out_w, int& out_h) const override {
        out_w = out_h = 0;
        if (hwnd_ == nullptr) return;
        RECT rc{};
        GetClientRect(hwnd_, &rc);
        out_w = rc.right - rc.left;
        out_h = rc.bottom - rc.top;
    }
    void* NativeInstance() const override { return hinst_; }
    int Run(const EventHandler& handler) override {
        handler_ = handler;
        // Show() 阶段的首次 WM_PAINT 可能早于 handler_ 安装而被 DefWindowProc 吞掉
        // （窗口保持空白且不再自动重绘）。这里强制补一次首帧绘制。
        if (hwnd_) {
            InvalidateRect(hwnd_, nullptr, FALSE);
            UpdateWindow(hwnd_);
        }
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return (int)msg.wParam;
    }
    void Quit() override { PostQuitMessage(0); }

    LRESULT OnMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (!handler_) return DefWindowProcW(hwnd, msg, wp, lp);
        Event e = ToEvent(hwnd, msg, wp, lp);
        return (LRESULT)handler_(e);
    }

private:
    static Event::Type MapType(UINT msg) {
        switch (msg) {
            case WM_SIZE:          return Event::Resize;
            case WM_ERASEBKGND:    return Event::EraseBkgnd;
            case WM_CHAR:          return Event::Char;
            case WM_KEYDOWN:       return Event::KeyDown;
            case WM_MOUSEWHEEL:    return Event::MouseWheel;
            case WM_LBUTTONDOWN:   return Event::MouseDown;
            case WM_LBUTTONUP:     return Event::MouseUp;
            case WM_LBUTTONDBLCLK: return Event::MouseDblClk;
            case WM_MOUSEMOVE:     return Event::MouseMove;
            case WM_SETCURSOR:     return Event::SetCursor;
            case WM_PAINT:         return Event::Paint;
            case WM_COMMAND:       return Event::Command;
            case WM_DESTROY:       return Event::Destroy;
            default:               return Event::None;
        }
    }
    static Event ToEvent(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        Event e;
        e.type        = MapType(msg);
        e.native_hwnd = hwnd;
        e.raw_msg = msg; e.raw_wp = wp; e.raw_lp = lp;
        e.x = GET_X_LPARAM(lp);
        e.y = GET_Y_LPARAM(lp);
        e.key = (int)wp;
        e.ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        e.shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
        e.alt   = (GetKeyState(VK_MENU)    & 0x8000) != 0;
        if (msg == WM_MOUSEWHEEL) e.wheel = (float)GET_WHEEL_DELTA_WPARAM(wp) / (float)WHEEL_DELTA;
        return e;
    }

    HINSTANCE hinst_ = nullptr;
    HWND      hwnd_  = nullptr;
    EventHandler handler_;
    // Windows 走 WM_PAINT 自绘，不消费该回调；保留以便与 macOS 共用 IWindow 契约。
    std::function<void()> render_fn_;
};

namespace {
LRESULT CALLBACK WndProcThunk(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* self = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) return self->OnMessage(hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}  // namespace

// 注意：不能叫 CreateWindow——那是 Windows 的宏
std::unique_ptr<IWindow> CreateAppWindow() {
    return std::unique_ptr<IWindow>(new Win32Window());
}

void RequestRepaint(WindowHandle handle) {
    HWND hwnd = static_cast<HWND>(handle);
    if (hwnd) InvalidateRect(hwnd, nullptr, FALSE);
}

void InvalidateWindow(WindowHandle handle) {
    HWND hwnd = static_cast<HWND>(handle);
    if (hwnd) InvalidateRect(hwnd, nullptr, FALSE);
}

void SetWindowTitle(WindowHandle handle, const std::wstring& title) {
    HWND hwnd = static_cast<HWND>(handle);
    if (hwnd) SetWindowTextW(hwnd, title.c_str());
}

}  // namespace plat
