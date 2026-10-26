#pragma once
// Direct2D 渲染层（路线 B）
// 职责对应通达信 CChartCtrl::OnPaint / DrawChart / DrawBackground 的绘制部分：
//   双缓冲由 D2D 的 HwndRenderTarget 自动处理（替代原实现的 CreateCompatibleDC + BitBlt）
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <vector>

class Renderer {
public:
    bool Init(HWND hwnd);
    void Shutdown();
    void Resize(UINT width, UINT height);

    void Begin();
    void End();

    void FillRect(float l, float t, float r, float b, D2D1_COLOR_F color);
    void DrawRect(float l, float t, float r, float b, D2D1_COLOR_F color, float strokeWidth = 1.f);
    void DrawLine(float x1, float y1, float x2, float y2, D2D1_COLOR_F color, float strokeWidth = 1.f);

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
    ID2D1Factory* factory_ = nullptr;
    ID2D1HwndRenderTarget* target_ = nullptr;
    ID2D1SolidColorBrush* brush_ = nullptr;
    IDWriteFactory* dwrite_ = nullptr;
    IDWriteTextFormat* textFormat_ = nullptr;

    void SetBrush(D2D1_COLOR_F color);
};
