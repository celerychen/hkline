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
    virtual int  Run(const EventHandler& handler) = 0; // 消息循环
    virtual void Quit() = 0;
};

std::unique_ptr<IWindow> CreateAppWindow();

}  // namespace plat
