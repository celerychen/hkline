#pragma once
// ============================================================
// platform/IRenderBackend.h —— 渲染后端抽象接口
// 上层只依赖本接口与 plat 类型；各平台实现放在 platform/<os>/。
// 现有 15 个绘图原语与 Windows/D2D 实现一一对应（P1 先从 Renderer 抽出）。
// ============================================================
#include <memory>
#include <string>
#include <vector>

#include "platform/Types.h"

namespace plat {

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    // ---- 生命周期 ----
    virtual bool InitWindow(WindowHandle native_window) = 0;   // Win:HWND  Mac:NSView*
    virtual bool InitOffscreen(u32 width, u32 height) = 0;      // 截图/回归
    virtual void Shutdown() = 0;
    virtual void Resize(u32 width, u32 height) = 0;
    virtual bool IsOffscreen() const = 0;
    virtual u32  Width() const = 0;
    virtual u32  Height() const = 0;

    // ---- 帧 ----
    virtual void Begin() = 0;
    virtual void End() = 0;

    // ---- 导出（路径为项目惯用的宽字符；平台实现内部转原生编码）----
    virtual bool SavePng(const wchar_t* path) = 0;
    virtual bool SaveRawBgra(const wchar_t* path) = 0;

    // ---- 绘图原语（全部用 plat 类型）----
    virtual void FillRect(const Rect& rc, const Color& color) = 0;
    virtual void DrawRect(const Rect& rc, const Color& color, float strokeWidth = 1.f) = 0;
    // dash > 0 画虚线：沿段等距画长 dash 的短段、间隔 dash
    virtual void DrawLine(float x1, float y1, float x2, float y2, const Color& color,
                          float strokeWidth = 1.f, float dash = 0.f) = 0;
    virtual void FillCircle(float cx, float cy, float radius, const Color& color) = 0;
    // 单根 K 线：影线 + 实体 + 涨跌色 + 空心阳线
    virtual void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                           float barWidth, const Color& up, const Color& down, bool hollowUp) = 0;
    virtual void DrawPolyline(const Point* pts, size_t count, const Color& color,
                              float strokeWidth = 1.f) = 0;
    virtual void DrawTextAt(float x, float y, const std::wstring& text, const Color& color) = 0;

    // ---- 裁剪 ----
    virtual void PushClip(const Rect& rc) = 0;
    virtual void PopClip() = 0;
};

// 工厂：返回当前平台的渲染后端实现（Windows=Direct2D；macOS 待实现）
std::unique_ptr<IRenderBackend> CreateRenderBackend();

}  // namespace plat
