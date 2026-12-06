#pragma once
// ============================================================
// platform/IWindow.h —— 窗口 + 事件 + 主循环 抽象
// 上层（main / InputController / AppMenu）只依赖本接口与 plat::Event。
// 各平台实现：platform/win/WindowWin32.cpp（Windows），platform/mac/…（macOS）。
// ============================================================
#include <functional>
#include <memory>
#include <string>

#include "platform/Types.h"

namespace plat {

// 归一化事件。迁移期额外携带原始平台消息（Windows=WM_*），
// 供既有 InputController 复用；平台归一化完成（Mac 后端）后逐步以 type 为准。
struct Event {
    enum Type : int {
        None = 0,
        Resize, EraseBkgnd, Char, KeyDown,
        MouseWheel, MouseDown, MouseUp, MouseDblClk, MouseMove,
        SetCursor, Paint, Command, Destroy, Close, Timer
    };
    Type type = None;
    int  x = 0, y = 0;          // 客户区坐标（鼠标类）
    float wheel = 0.f;          // 滚轮增量
    int  key = 0;               // 虚拟键/字符
    int  button = 0;            // 鼠标键：0=左，1=右，2=中（Windows 走 raw_msg 不需要）
    bool ctrl = false, shift = false, alt = false;

    // 迁移期：原始平台消息（Windows=WM_*；其他平台为 0）
    unsigned  raw_msg = 0;
    intptr_t  raw_wp = 0, raw_lp = 0;
    void*     native_hwnd = nullptr;
};

// 事件处理回调：返回"消息处理结果"（Windows 对应 LRESULT；其他平台为 0）
using EventHandler = std::function<intptr_t(const Event&)>;

class IWindow {
public:
    virtual ~IWindow() = default;

    virtual bool Create(const std::wstring& title, int width, int height) = 0;
    virtual void Show() = 0;
    virtual void Invalidate() = 0;                     // 替代 InvalidateRect
    virtual void SetTitle(const std::wstring& title) = 0;
    virtual WindowHandle Handle() const = 0;           // 传给渲染后端 InitWindow
    virtual void* NativeInstance() const = 0;          // Win:HINSTANCE（菜单等用）
    // 客户区尺寸（点）。macOS 没有 WM_SIZE，首帧布局要靠它。
    virtual void GetContentSize(int& out_w, int& out_h) const = 0;
    virtual int  Run(const EventHandler& handler) = 0; // 消息循环
    // 注册“一帧绘制”回调。Windows 走 WM_PAINT 自绘；macOS 由视图在 drawRect 里调用它，
    // 从而与 Windows 一样把渲染推迟到绘制时机（并合并多次重绘请求）。
    virtual void SetRenderCallback(std::function<void()> fn) = 0;
    virtual void Quit() = 0;
};

std::unique_ptr<IWindow> CreateAppWindow();

// 请求重绘（跨平台）：Windows=InvalidateRect；macOS=标记待重绘并在下一轮 drawRect 绘制。
void RequestRepaint(WindowHandle handle);

// 请求窗口重绘 / 修改标题。替代上层直接调用 Win32 API。
void InvalidateWindow(WindowHandle handle);
void SetWindowTitle(WindowHandle handle, const std::wstring& title);

}  // namespace plat
