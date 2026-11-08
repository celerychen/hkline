#include "Renderer.h"

// 门面：把平台无关的便捷签名转发给后端（后端按平台在 CreateRenderBackend 里选择）

namespace {
inline plat::Rect R(float l, float t, float r, float b) { return plat::Rect{ l, t, r, b }; }
}  // namespace

Renderer::Renderer() : backend_(plat::CreateRenderBackend()) {}
Renderer::~Renderer() { if (backend_) backend_->Shutdown(); }

bool Renderer::Init(void* native_window) { return backend_->InitWindow(native_window); }
bool Renderer::InitOffscreen(plat::u32 w, plat::u32 h) { return backend_->InitOffscreen(w, h); }
void Renderer::Shutdown() { if (backend_) backend_->Shutdown(); }
void Renderer::Resize(plat::u32 w, plat::u32 h) { backend_->Resize(w, h); }

bool Renderer::IsOffscreen() const { return backend_->IsOffscreen(); }
bool Renderer::SaveToPng(const wchar_t* path) { return backend_->SavePng(path); }
bool Renderer::SaveRawBgra(const wchar_t* path) { return backend_->SaveRawBgra(path); }
plat::u32 Renderer::Width() const  { return backend_->Width(); }
plat::u32 Renderer::Height() const { return backend_->Height(); }

void Renderer::Begin() { backend_->Begin(); }
void Renderer::End()   { backend_->End(); }

void Renderer::FillRect(float l, float t, float r, float b, plat::Color color) {
    backend_->FillRect(R(l, t, r, b), color);
}
void Renderer::DrawRect(float l, float t, float r, float b, plat::Color color, float sw) {
    backend_->DrawRect(R(l, t, r, b), color, sw);
}
void Renderer::DrawLine(float x1, float y1, float x2, float y2, plat::Color color,
                        float sw, float dash) {
    backend_->DrawLine(x1, y1, x2, y2, color, sw, dash);
}
void Renderer::FillCircle(float cx, float cy, float radius, plat::Color color) {
    backend_->FillCircle(cx, cy, radius, color);
}
void Renderer::DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                         float barWidth, plat::Color up, plat::Color down, bool hollowUp) {
    backend_->DrawKLine(cx, yOpen, yClose, yHigh, yLow, barWidth, up, down, hollowUp);
}
void Renderer::DrawPolyline(const std::vector<plat::Point>& pts, plat::Color color, float sw) {
    if (pts.empty()) return;
    backend_->DrawPolyline(pts.data(), pts.size(), color, sw);
}
void Renderer::DrawTextAt(float x, float y, const wchar_t* text, plat::Color color) {
    backend_->DrawTextAt(x, y, text ? std::wstring(text) : std::wstring(), color);
}
void Renderer::PushClip(float l, float t, float r, float b) { backend_->PushClip(R(l, t, r, b)); }
void Renderer::PopClip() { backend_->PopClip(); }
