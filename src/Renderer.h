#pragma once
// ============================================================
// Renderer：平台无关渲染门面（P1）
//   内部持有 plat::IRenderBackend（由 plat::CreateRenderBackend() 按平台创建），
//   对外保留原有的 float 便捷签名，现有调用点无需改动。
//   平台专有类型（HWND/D2D1_*/WIC）不出现在本头文件。
// ============================================================
#include "platform/IRenderBackend.h"
#include "platform/Types.h"

#include <memory>
#include <vector>

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool Init(void* native_window);                 // Win: HWND（P2 将改为 plat::WindowHandle）
    bool InitOffscreen(plat::u32 width, plat::u32 height);
    void Shutdown();
    void Resize(plat::u32 width, plat::u32 height);

    bool IsOffscreen() const;
    bool SaveToPng(const wchar_t* path);
    bool SaveRawBgra(const wchar_t* path);
    plat::u32 Width() const;
    plat::u32 Height() const;

    void Begin();
    void End();

    void FillRect(float l, float t, float r, float b, plat::Color color);
    void DrawRect(float l, float t, float r, float b, plat::Color color, float strokeWidth = 1.f);
    void DrawLine(float x1, float y1, float x2, float y2, plat::Color color,
                  float strokeWidth = 1.f, float dash = 0.f);
    void FillCircle(float cx, float cy, float radius, plat::Color color);
    void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                   float barWidth, plat::Color upColor, plat::Color downColor, bool hollowUp);
    void DrawPolyline(const std::vector<plat::Point>& pts, plat::Color color,
                      float strokeWidth = 1.f);
    void DrawTextAt(float x, float y, const wchar_t* text, plat::Color color);

    void PushClip(float l, float t, float r, float b);
    void PopClip();

private:
    std::unique_ptr<plat::IRenderBackend> backend_;
};
