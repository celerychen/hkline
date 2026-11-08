#include "platform/win/RendererD2D.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace plat {

D2DRenderBackend::~D2DRenderBackend() { Shutdown(); }

bool D2DRenderBackend::CreateDeviceResources() {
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

bool D2DRenderBackend::InitWindow(WindowHandle native_window) {
    hwnd_ = static_cast<HWND>(native_window);
    if (!factory_ && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_)))
        return false;
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    width_  = (u32)(rc.right - rc.left);
    height_ = (u32)(rc.bottom - rc.top);
    if (FAILED(factory_->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(),
            D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(width_, height_)),
            &hwnd_target_)))
        return false;
    target_ = hwnd_target_;
    target_->AddRef();
    return CreateDeviceResources();
}

bool D2DRenderBackend::InitOffscreen(u32 width, u32 height) {
    if (!factory_ && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_)))
        return false;
    if (!wic_factory_ &&
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&wic_factory_))))
        return false;
    width_ = width;
    height_ = height;
    if (FAILED(wic_factory_->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA,
                                          WICBitmapCacheOnLoad, &wic_bitmap_)))
        return false;
    const D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.f, 96.f);
    if (FAILED(factory_->CreateWicBitmapRenderTarget(wic_bitmap_, props, &target_)))
        return false;
    return CreateDeviceResources();
}

void D2DRenderBackend::Shutdown() {
    if (textFormat_)  { textFormat_->Release();  textFormat_  = nullptr; }
    if (dwrite_)      { dwrite_->Release();      dwrite_      = nullptr; }
    if (brush_)       { brush_->Release();       brush_       = nullptr; }
    if (target_)      { target_->Release();      target_      = nullptr; }
    if (hwnd_target_) { hwnd_target_->Release(); hwnd_target_ = nullptr; }
    if (wic_bitmap_)  { wic_bitmap_->Release();  wic_bitmap_  = nullptr; }
    if (wic_factory_) { wic_factory_->Release(); wic_factory_ = nullptr; }
    if (factory_)     { factory_->Release();     factory_     = nullptr; }
}

void D2DRenderBackend::Resize(u32 width, u32 height) {
    width_ = width;
    height_ = height;
    if (hwnd_target_) hwnd_target_->Resize(D2D1::SizeU(width, height));
}

bool D2DRenderBackend::SaveRawBgra(const wchar_t* path) {
    if (!wic_bitmap_) return false;
    const u32 stride = width_ * 4;
    std::vector<BYTE> pixels((size_t)stride * height_);
    const WICRect rc{ 0, 0, (INT)width_, (INT)height_ };
    if (FAILED(wic_bitmap_->CopyPixels(&rc, stride, (u32)pixels.size(), pixels.data())))
        return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path, L"wb") != 0 || fp == nullptr) return false;
    const size_t written = fwrite(pixels.data(), 1, pixels.size(), fp);
    fclose(fp);
    return written == pixels.size();
}

bool D2DRenderBackend::SavePng(const wchar_t* path) {
    if (!wic_bitmap_ || !wic_factory_) return false;
    IWICBitmapEncoder* encoder = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    bool ok = false;
    do {
        if (FAILED(wic_factory_->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))) break;
        if (FAILED(wic_factory_->CreateStream(&stream))) break;
        if (FAILED(stream->InitializeFromFilename(path, GENERIC_WRITE))) break;
        if (FAILED(encoder->Initialize(stream, WICBitmapEncoderNoCache))) break;
        if (FAILED(encoder->CreateNewFrame(&frame, nullptr))) break;
        if (FAILED(frame->Initialize(nullptr))) break;
        WICPixelFormatGUID format = GUID_WICPixelFormat32bppPBGRA;
        if (FAILED(frame->SetPixelFormat(&format))) break;
        if (FAILED(frame->WriteSource(wic_bitmap_, nullptr))) break;
        if (FAILED(frame->Commit())) break;
        if (FAILED(encoder->Commit())) break;
        ok = true;
    } while (false);
    if (frame)   frame->Release();
    if (stream)  stream->Release();
    if (encoder) encoder->Release();
    return ok;
}

void D2DRenderBackend::Begin() { if (target_) target_->BeginDraw(); }

void D2DRenderBackend::End() {
    if (!target_) return;
    const HRESULT hr = target_->EndDraw();
    if (hr == (HRESULT)D2DERR_RECREATE_TARGET && hwnd_target_) {
        if (brush_) { brush_->Release(); brush_ = nullptr; }
        CreateDeviceResources();
    }
}

void D2DRenderBackend::SetBrush(const Color& color) {
    if (brush_) brush_->SetColor(ToD2D(color));
}

void D2DRenderBackend::FillRect(const Rect& rc, const Color& color) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->FillRectangle(D2D1::RectF(rc.l, rc.t, rc.r, rc.b), brush_);
}

void D2DRenderBackend::DrawRect(const Rect& rc, const Color& color, float sw) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->DrawRectangle(D2D1::RectF(rc.l, rc.t, rc.r, rc.b), brush_, sw);
}

void D2DRenderBackend::DrawLine(float x1, float y1, float x2, float y2, const Color& color,
                                float sw, float dash) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    if (dash <= 0.f) {
        target_->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush_, sw);
        return;
    }
    const float dx = x2 - x1, dy = y2 - y1;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 0.f) return;
    const float ux = dx / length, uy = dy / length;
    const float step = dash * 2.f;
    for (float t = 0.f; t < length; t += step) {
        const float t2 = (t + dash < length) ? (t + dash) : length;
        target_->DrawLine(D2D1::Point2F(x1 + ux * t, y1 + uy * t),
                          D2D1::Point2F(x1 + ux * t2, y1 + uy * t2), brush_, sw);
    }
}

void D2DRenderBackend::DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                                 float barWidth, const Color& upColor, const Color& downColor,
                                 bool hollowUp) {
    const bool isUp = (yClose <= yOpen);   // Y 反向：收盘价高 => Y 更小
    const Color col = isUp ? upColor : downColor;
    float top = std::min(yOpen, yClose);
    float bot = std::max(yOpen, yClose);
    if (bot - top < 1.f) bot = top + 1.f;
    DrawLine(cx, yHigh, cx, top, col, 1.f);
    DrawLine(cx, bot, cx, yLow, col, 1.f);
    const float half = std::max(0.5f, barWidth * 0.5f - 1.f);
    if (isUp && hollowUp) DrawRect(Rect{ cx - half, top, cx + half, bot }, col, 1.f);
    else                  FillRect(Rect{ cx - half, top, cx + half, bot }, col);
}

void D2DRenderBackend::FillCircle(float cx, float cy, float radius, const Color& color) {
    if (!target_ || !brush_) return;
    SetBrush(color);
    target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush_);
}

void D2DRenderBackend::DrawPolyline(const Point* pts, size_t count, const Color& color, float sw) {
    if (!target_ || !brush_ || pts == nullptr || count < 2) return;
    SetBrush(color);
    for (size_t i = 1; i < count; ++i)
        target_->DrawLine(D2D1::Point2F(pts[i - 1].x, pts[i - 1].y),
                          D2D1::Point2F(pts[i].x, pts[i].y), brush_, sw);
}

void D2DRenderBackend::DrawTextAt(float x, float y, const std::wstring& text, const Color& color) {
    if (!target_ || !brush_ || !textFormat_ || text.empty()) return;
    SetBrush(color);
    target_->DrawText(text.c_str(), (UINT32)text.size(), textFormat_,
                      D2D1::RectF(x, y, x + 640.f, y + 18.f), brush_);
}

void D2DRenderBackend::PushClip(const Rect& rc) {
    if (target_)
        target_->PushAxisAlignedClip(D2D1::RectF(rc.l, rc.t, rc.r, rc.b),
                                     D2D1_ANTIALIAS_MODE_ALIASED);
}

void D2DRenderBackend::PopClip() {
    if (target_) target_->PopAxisAlignedClip();
}

}  // namespace plat
