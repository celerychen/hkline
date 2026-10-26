#include "Renderer.h"
#include <algorithm>

bool Renderer::Init(HWND hwnd) {
    hwnd_ = hwnd;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_)))
        return false;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU((UINT32)(rc.right - rc.left), (UINT32)(rc.bottom - rc.top));
    if (FAILED(factory_->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(),
            D2D1::HwndRenderTargetProperties(hwnd, size),
            &target_)))
        return false;

    if (FAILED(target_->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &brush_)))
        return false;

    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(&dwrite_))))
        return false;

    dwrite_->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                              DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                              12.f, L"zh-cn", &textFormat_);
    return true;
}

void Renderer::Shutdown() {
    if (textFormat_) { textFormat_->Release(); textFormat_ = nullptr; }
    if (dwrite_)     { dwrite_->Release();     dwrite_ = nullptr; }
    if (brush_)      { brush_->Release();      brush_ = nullptr; }
    if (target_)     { target_->Release();     target_ = nullptr; }
    if (factory_)    { factory_->Release();    factory_ = nullptr; }
}

void Renderer::Resize(UINT width, UINT height) {
    if (target_) target_->Resize(D2D1::SizeU(width, height));
}

void Renderer::Begin() { if (target_) target_->BeginDraw(); }
void Renderer::End()   { if (target_) target_->EndDraw(); }

void Renderer::SetBrush(D2D1_COLOR_F color) {
    if (brush_) brush_->SetColor(color);
}

void Renderer::FillRect(float l, float t, float r, float b, D2D1_COLOR_F color) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->FillRectangle(D2D1::RectF(l, t, r, b), brush_);
}

void Renderer::DrawRect(float l, float t, float r, float b, D2D1_COLOR_F color, float sw) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->DrawRectangle(D2D1::RectF(l, t, r, b), brush_, sw);
}

void Renderer::DrawLine(float x1, float y1, float x2, float y2, D2D1_COLOR_F color, float sw) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush_, sw);
}

// 对齐通达信 CChartCandlestickSerie::DrawCandleStick：
//   影线(high..low) + 实体(min..max) + 涨跌色 + 空心阳线
void Renderer::DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                         float barWidth, D2D1_COLOR_F upColor, D2D1_COLOR_F downColor,
                         bool hollowUp) {
    bool isUp = (yClose <= yOpen);          // Y 反向：收盘价高 => Y 更小
    D2D1_COLOR_F col = isUp ? upColor : downColor;

    DrawLine(cx, yHigh, cx, yLow, col, 1.f);

    float top = std::min(yOpen, yClose);
    float bot = std::max(yOpen, yClose);
    if (bot - top < 1.f) bot = top + 1.f;

    float half = std::max(0.5f, barWidth * 0.5f - 1.f);
    if (isUp && hollowUp) {
        DrawRect(cx - half, top, cx + half, bot, col, 1.f);
    } else {
        FillRect(cx - half, top, cx + half, bot, col);
    }
}

void Renderer::DrawPolyline(const std::vector<D2D1_POINT_2F>& pts, D2D1_COLOR_F color, float sw) {
    if (!target_ || !brush_ || pts.size() < 2) return;
    SetBrush(color);
    for (size_t i = 1; i < pts.size(); ++i)
        target_->DrawLine(pts[i - 1], pts[i], brush_, sw);
}

void Renderer::DrawTextAt(float x, float y, const wchar_t* text, D2D1_COLOR_F color) {
    if (!target_ || !brush_ || !textFormat_) return;
    SetBrush(color);
    target_->DrawText(text, (UINT32)wcslen(text), textFormat_,
                      D2D1::RectF(x, y, x + 640.f, y + 18.f), brush_);
}

void Renderer::PushClip(float l, float t, float r, float b) {
    if (target_)
        target_->PushAxisAlignedClip(D2D1::RectF(l, t, r, b), D2D1_ANTIALIAS_MODE_ALIASED);
}

void Renderer::PopClip() {
    if (target_) target_->PopAxisAlignedClip();
}
