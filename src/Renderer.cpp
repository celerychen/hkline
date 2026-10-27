#include "Renderer.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

// ============================================================
// 初始化
// ============================================================
bool Renderer::CreateDeviceResources() {
    if (FAILED(target_->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &brush_)))
        return false;

    if (!dwrite_) {
        if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                       reinterpret_cast<IUnknown**>(&dwrite_))))
            return false;
    }
    if (!textFormat_) {
        dwrite_->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                  DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                  12.f, L"zh-cn", &textFormat_);
    }
    return true;
}

bool Renderer::Init(HWND hwnd) {
    hwnd_ = hwnd;
    if (!factory_ && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_)))
        return false;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    width_  = (UINT)(rc.right - rc.left);
    height_ = (UINT)(rc.bottom - rc.top);

    if (FAILED(factory_->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(),
            D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(width_, height_)),
            &hwnd_target_)))
        return false;

    target_ = hwnd_target_;
    target_->AddRef();                       // 统一由 target_ 持有一次引用
    return CreateDeviceResources();
}

bool Renderer::InitOffscreen(UINT width, UINT height) {
    if (!factory_ && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_)))
        return false;

    if (!wic_factory_ &&
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&wic_factory_))))
        return false;

    width_  = width;
    height_ = height;

    if (FAILED(wic_factory_->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA,
                                          WICBitmapCacheOnLoad, &wic_bitmap_)))
        return false;

    const D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.f, 96.f);

    if (FAILED(factory_->CreateWicBitmapRenderTarget(wic_bitmap_, props, &target_)))
        return false;

    return CreateDeviceResources();
}

void Renderer::Shutdown() {
    if (textFormat_)  { textFormat_->Release();  textFormat_  = nullptr; }
    if (dwrite_)      { dwrite_->Release();      dwrite_      = nullptr; }
    if (brush_)       { brush_->Release();       brush_       = nullptr; }
    if (target_)      { target_->Release();      target_      = nullptr; }
    if (hwnd_target_) { hwnd_target_->Release(); hwnd_target_ = nullptr; }
    if (wic_bitmap_)  { wic_bitmap_->Release();  wic_bitmap_  = nullptr; }
    if (wic_factory_) { wic_factory_->Release(); wic_factory_ = nullptr; }
    if (factory_)     { factory_->Release();     factory_     = nullptr; }
}

void Renderer::Resize(UINT width, UINT height) {
    width_  = width;
    height_ = height;
    if (hwnd_target_) hwnd_target_->Resize(D2D1::SizeU(width, height));
}

// ============================================================
// 离屏导出
// ============================================================
bool Renderer::SaveRawBgra(const wchar_t* path) {
    if (!wic_bitmap_) return false;

    const UINT stride = width_ * 4;
    std::vector<BYTE> pixels((size_t)stride * height_);
    const WICRect rc{ 0, 0, (INT)width_, (INT)height_ };
    if (FAILED(wic_bitmap_->CopyPixels(&rc, stride, (UINT)pixels.size(), pixels.data())))
        return false;

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path, L"wb") != 0 || fp == nullptr) return false;
    const size_t written = fwrite(pixels.data(), 1, pixels.size(), fp);
    fclose(fp);
    return written == pixels.size();
}

bool Renderer::SaveToPng(const wchar_t* path) {
    if (!wic_bitmap_ || !wic_factory_) return false;

    IWICBitmapEncoder* encoder = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    bool ok = false;

    do {
        if (FAILED(wic_factory_->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)))
            break;
        if (FAILED(wic_factory_->CreateStream(&stream)))
            break;
        if (FAILED(stream->InitializeFromFilename(path, GENERIC_WRITE)))
            break;
        if (FAILED(encoder->Initialize(stream, WICBitmapEncoderNoCache)))
            break;
        if (FAILED(encoder->CreateNewFrame(&frame, nullptr)))
            break;
        if (FAILED(frame->Initialize(nullptr)))
            break;

        WICPixelFormatGUID format = GUID_WICPixelFormat32bppPBGRA;
        if (FAILED(frame->SetPixelFormat(&format)))
            break;
        if (FAILED(frame->WriteSource(wic_bitmap_, nullptr)))
            break;
        if (FAILED(frame->Commit()))
            break;
        if (FAILED(encoder->Commit()))
            break;
        ok = true;
    } while (false);

    if (frame)   frame->Release();
    if (stream)  stream->Release();
    if (encoder) encoder->Release();
    return ok;
}

// ============================================================
// 绘制原语
// ============================================================
void Renderer::Begin() { if (target_) target_->BeginDraw(); }

void Renderer::End() {
    if (!target_) return;
    const HRESULT hr = target_->EndDraw();
    // 窗口模式下设备丢失：丢弃设备相关资源，下次 WM_PAINT 重建
    if (hr == (HRESULT)D2DERR_RECREATE_TARGET && hwnd_target_) {
        if (brush_) { brush_->Release(); brush_ = nullptr; }
        CreateDeviceResources();
    }
}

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

void Renderer::DrawLine(float x1, float y1, float x2, float y2, D2D1_COLOR_F color,
                        float sw, float dash) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    if (dash <= 0.f) {
        target_->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush_, sw);
        return;
    }
    // 虚线：沿段方向等距画短段（段长 dash，间隔 dash）
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 0.f) return;
    const float ux = dx / length;
    const float uy = dy / length;
    const float step = dash * 2.f;
    for (float t = 0.f; t < length; t += step) {
        const float t2 = (t + dash < length) ? (t + dash) : length;
        target_->DrawLine(D2D1::Point2F(x1 + ux * t, y1 + uy * t),
                          D2D1::Point2F(x1 + ux * t2, y1 + uy * t2), brush_, sw);
    }
}

// 对齐通达信 CChartCandlestickSerie::DrawCandleStick：
//   影线(high..low) + 实体(min..max) + 涨跌色 + 空心阳线
void Renderer::DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                         float barWidth, D2D1_COLOR_F upColor, D2D1_COLOR_F downColor,
                         bool hollowUp) {
    bool isUp = (yClose <= yOpen);          // Y 反向：收盘价高 => Y 更小
    D2D1_COLOR_F col = isUp ? upColor : downColor;

    float top = std::min(yOpen, yClose);
    float bot = std::max(yOpen, yClose);
    if (bot - top < 1.f) bot = top + 1.f;

    // 影线分两段画：实体上方(yHigh..top) 与 实体下方(bot..yLow)。
    // 若整条贯穿画(yHigh..yLow)，阳线为空心矩形时，内部会透出一条竖线（与通达信不一致）。
    DrawLine(cx, yHigh, cx, top, col, 1.f);
    DrawLine(cx, bot, cx, yLow, col, 1.f);

    float half = std::max(0.5f, barWidth * 0.5f - 1.f);
    if (isUp && hollowUp) {
        DrawRect(cx - half, top, cx + half, bot, col, 1.f);
    } else {
        FillRect(cx - half, top, cx + half, bot, col);
    }
}

void Renderer::FillCircle(float cx, float cy, float radius, D2D1_COLOR_F color) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush_);
}

void Renderer::DrawPolyline(const std::vector<D2D1_POINT_2F>& pts, D2D1_COLOR_F color, float sw) {
    if (!target_ || !brush_ || pts.size() < 2) return;
    SetBrush(color);
    for (size_t i = 1; i < pts.size(); ++i)
        target_->DrawLine(pts[i - 1], pts[i], brush_, sw);
}

void Renderer::DrawTextAt(float x, float y, const wchar_t* text, D2D1_COLOR_F color) {
    if (!target_ || !brush_ || !textFormat_ || text == nullptr) return;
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
