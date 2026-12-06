#pragma once
// ============================================================
// platform/Types.h —— 平台无关基础类型
// 上层（业务 / 绘制指令）只依赖这里的类型，不直接使用任何平台类型：
//   Windows 的 D2D1_COLOR_F / D2D1_POINT_2F、macOS 的 NS/MTL 类型一律不外泄。
// 布局约定：Color 与 D2D1_COLOR_F 同为 {float r,g,b,a}，后端可零成本桥接。
// ============================================================
#include <cstdint>

namespace plat {

using u32 = uint32_t;
using i32 = int32_t;

// RGBA 颜色（分量 0~1）
struct Color {
    float r = 0.f, g = 0.f, b = 0.f, a = 1.f;
};

// 二维点
struct Point {
    float x = 0.f, y = 0.f;
};

// 矩形（左上 l,t；右下 r,b）
struct Rect {
    float l = 0.f, t = 0.f, r = 0.f, b = 0.f;
};

// 原生句柄一律以不透明 void* 跨层传递；具体平台后端内部再转回原生类型。
// Windows=HWND/HMENU/HINSTANCE，macOS=NSView*/NSMenu*/NSApplication*。
using WindowHandle   = void*;
using MenuHandle     = void*;
using InstanceHandle = void*;

}  // namespace plat
