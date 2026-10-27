#pragma once
// Direct2D 渲染层（路线 B）
// 职责对应通达信 CChartCtrl::OnPaint / DrawChart / DrawBackground 的绘制部分：
//   双缓冲由 D2D 的 RenderTarget 自动处理（替代原实现的 CreateCompatibleDC + BitBlt）
//
// 两种目标：
//   Init(hwnd)                 窗口渲染（HwndRenderTarget）
//   InitOffscreen(w, h)        离屏渲染（WICBitmapRenderTarget）→ 可导出 PNG / RAW
// 离屏模式用于：截图、以及"渲染改动前后逐像素回归对比"（画面是否真的没变）
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <vector>

class Renderer {
public:
    bool Init(HWND hwnd);                          // 窗口目标
    bool InitOffscreen(UINT width, UINT height);   // 离屏目标（截图/回归）
    void Shutdown();
    void Resize(UINT width, UINT height);

    bool IsOffscreen() const { return wic_bitmap_ != nullptr; }
    bool SaveToPng(const wchar_t* path);           // 仅离屏模式
    bool SaveRawBgra(const wchar_t* path);         // 仅离屏模式（逐像素对比用）
    UINT Width()  const { return width_; }
    UINT Height() const { return height_; }

    void Begin();
    void End();

    void FillRect(float l, float t, float r, float b, D2D1_COLOR_F color);
    void DrawRect(float l, float t, float r, float b, D2D1_COLOR_F color, float strokeWidth = 1.f);
    // dash > 0 时画虚线：沿线段等距画长 dash 的短段，间隔 dash
    void DrawLine(float x1, float y1, float x2, float y2, D2D1_COLOR_F color,
                  float strokeWidth = 1.f, float dash = 0.f);
    void FillCircle(float cx, float cy, float radius, D2D1_COLOR_F color);

    // 单根 K 线（对齐反编译 DrawCandleStick：影线 + 实体 + 涨跌色 + 空心）
    void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                   float barWidth, D2D1_COLOR_F upColor, D2D1_COLOR_F downColor,
                   bool hollowUp);

    void DrawPolyline(const std::vector<D2D1_POINT_2F>& pts, D2D1_COLOR_F color,
                      float strokeWidth = 1.f);
    void DrawTextAt(float x, float y, const wchar_t* text, D2D1_COLOR_F color);

    // 裁剪（对应通达信 DrawAll 里的 IntersectClipRect / SelectClipRgn）
    void PushClip(float l, float t, float r, float b);
    void PopClip();

private:
    HWND hwnd_ = nullptr;
    UINT width_  = 0;
    UINT height_ = 0;

    ID2D1Factory*          factory_     = nullptr;
    ID2D1RenderTarget*     target_      = nullptr;   // 基类接口，窗口/离屏通用
    ID2D1HwndRenderTarget* hwnd_target_ = nullptr;   // 仅窗口模式（Resize 用）
    ID2D1SolidColorBrush*  brush_       = nullptr;
    IDWriteFactory*        dwrite_      = nullptr;
    IDWriteTextFormat*     textFormat_  = nullptr;

    IWICImagingFactory*    wic_factory_ = nullptr;   // 仅离屏模式
    IWICBitmap*            wic_bitmap_  = nullptr;

    bool CreateDeviceResources();                    // 画笔 + 文字格式
    void SetBrush(D2D1_COLOR_F color);
};
