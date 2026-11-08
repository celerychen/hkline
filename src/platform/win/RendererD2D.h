#pragma once
// ============================================================
// platform/win/RendererD2D.h —— Windows Direct2D 渲染后端
// 实现 plat::IRenderBackend；D2D/WIC 类型全部封在本文件+实现内。
// ============================================================
#include "platform/IRenderBackend.h"

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>

namespace plat {

class D2DRenderBackend : public IRenderBackend {
public:
    ~D2DRenderBackend() override;

    bool InitWindow(WindowHandle native_window) override;
    bool InitOffscreen(u32 width, u32 height) override;
    void Shutdown() override;
    void Resize(u32 width, u32 height) override;
    bool IsOffscreen() const override { return wic_bitmap_ != nullptr; }
    u32  Width() const override { return width_; }
    u32  Height() const override { return height_; }

    void Begin() override;
    void End() override;

    bool SavePng(const wchar_t* path) override;        // 走 WIC
    bool SaveRawBgra(const wchar_t* path) override;

    void FillRect(const Rect& rc, const Color& color) override;
    void DrawRect(const Rect& rc, const Color& color, float strokeWidth = 1.f) override;
    void DrawLine(float x1, float y1, float x2, float y2, const Color& color,
                  float strokeWidth = 1.f, float dash = 0.f) override;
    void FillCircle(float cx, float cy, float radius, const Color& color) override;
    void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                   float barWidth, const Color& up, const Color& down, bool hollowUp) override;
    void DrawPolyline(const Point* pts, size_t count, const Color& color,
                      float strokeWidth = 1.f) override;
    void DrawTextAt(float x, float y, const std::wstring& text, const Color& color) override;

    void PushClip(const Rect& rc) override;
    void PopClip() override;

private:
    HWND hwnd_ = nullptr;
    u32  width_ = 0, height_ = 0;

    ID2D1Factory*          factory_     = nullptr;
    ID2D1RenderTarget*     target_      = nullptr;
    ID2D1HwndRenderTarget* hwnd_target_ = nullptr;
    ID2D1SolidColorBrush*  brush_       = nullptr;
    IDWriteFactory*        dwrite_      = nullptr;
    IDWriteTextFormat*     textFormat_  = nullptr;
    IWICImagingFactory*    wic_factory_ = nullptr;
    IWICBitmap*            wic_bitmap_  = nullptr;

    bool CreateDeviceResources();
    void SetBrush(const Color& color);
    static D2D1_COLOR_F ToD2D(const Color& c) { return D2D1_COLOR_F{ c.r, c.g, c.b, c.a }; }
};

}  // namespace plat
