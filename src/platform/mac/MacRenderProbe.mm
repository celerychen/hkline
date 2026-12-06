// ============================================================
// macOS 渲染路径像素等价校验（诊断工具，不参与正式流程）
// ------------------------------------------------------------
// 目的：验证「直绘路径（画进视图上下文）」与「离屏路径（画进 CGBitmapContext）」
//       产出的像素完全一致，避免优化后画面走样。
// 做法：同一帧分别用两条路径渲染到等大的缓冲区，逐字节比较。
// 无需打开窗口，可 headless 运行。
// ============================================================
#include "MacViewBridge.h"

#include "app/AppState.h"
#include "render/Painter.h"
#include "render/Renderer.h"
#include "platform/fs_util.h"

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

std::vector<unsigned char> ReadFile(const char* path) {
    std::vector<unsigned char> out;
    FILE* fp = fopen(path, "rb");
    if (!fp) return out;
    fseek(fp, 0, SEEK_END);
    const long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size > 0) {
        out.resize((size_t)size);
        if (fread(out.data(), 1, out.size(), fp) != out.size()) out.clear();
    }
    fclose(fp);
    return out;
}

}  // namespace

int MacVerifyDirectRender(AppState& state, plat::u32 width, plat::u32 height) {
    if (width == 0 || height == 0) return 2;

    Renderer* saved = &state.renderer();
    Renderer offscreen;
    if (!offscreen.InitOffscreen(width, height)) return 3;
    state.SetRenderer(&offscreen);

    // ---- 路径 A：离屏位图 ----
    offscreen.Begin();
    painter::DrawChart(state);
    offscreen.End();
    const char* raw_path = "/tmp/mac_direct_off.raw";
    offscreen.SaveRawBgra(plat::Utf8ToWide(raw_path).c_str());
    const std::vector<unsigned char> a = ReadFile(raw_path);

    // ---- 路径 B：直绘（画进一个与视图等大的上下文） ----
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef probe = CGBitmapContextCreate(nullptr, width, height, 8, width * 4, space,
                                               kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(space);
    if (probe == nullptr) { state.SetRenderer(saved); return 4; }

    MacSetDirectContext(probe);
    offscreen.Begin();
    painter::DrawChart(state);
    offscreen.End();
    MacSetDirectContext(nullptr);

    const size_t bytes = (size_t)width * height * 4;
    const unsigned char* data = (const unsigned char*)CGBitmapContextGetData(probe);
    const bool same_size = a.size() == bytes;
    size_t diff = 0;
    long max_delta = 0;
    if (same_size) {
        for (size_t i = 0; i < bytes; ++i) {
            if (a[i] != data[i]) {
                ++diff;
                const long d = std::labs((long)a[i] - (long)data[i]);
                if (d > max_delta) max_delta = d;
            }
        }
    }
    CGContextRelease(probe);
    state.SetRenderer(saved);

    printf("[direct-verify] %ux%u offscreen_bytes=%zu direct_bytes=%zu diff=%zu max_delta=%ld\n",
           width, height, a.size(), bytes, diff, max_delta);
    if (!same_size) {
        printf("[direct-verify] FAIL: 缓冲区大小不一致\n");
        return 1;
    }
    if (diff != 0) {
        printf("[direct-verify] FAIL: 两条路径像素不一致\n");
        return 1;
    }
    printf("[direct-verify] PASS: 直绘与离屏像素完全一致\n");

    // ---- 路径 C：真实 KLineMacView.drawRect（走 AppKit 的 NSGraphicsContext）----
    CGColorSpaceRef space2 = CGColorSpaceCreateDeviceRGB();
    CGContextRef view_ctx = CGBitmapContextCreate(nullptr, width, height, 8, width * 4, space2,
                                                  kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(space2);
    if (view_ctx != nullptr) {
        Renderer* keep = &state.renderer();
        Renderer view_renderer;
        view_renderer.InitOffscreen(width, height);
        state.SetRenderer(&view_renderer);
        MacRenderViaView(view_ctx, (int)width, (int)height, [&]() {
            view_renderer.Begin();
            painter::DrawChart(state);
            view_renderer.End();
        });
        state.SetRenderer(keep);

        const unsigned char* vd = (const unsigned char*)CGBitmapContextGetData(view_ctx);
        size_t vdiff = 0;
        long vmax = 0;
        for (size_t i = 0; i < bytes && i < a.size(); ++i) {
            if (a[i] != vd[i]) {
                ++vdiff;
                const long d = std::labs((long)a[i] - (long)vd[i]);
                if (d > vmax) vmax = d;
            }
        }
        printf("[direct-verify] view-path diff=%zu max_delta=%ld\n", vdiff, vmax);
        if (vdiff != 0) {
            printf("[direct-verify] WARN: 真实视图路径与离屏路径不一致\n");
        } else {
            printf("[direct-verify] PASS: 真实视图路径与离屏路径一致\n");
        }
        CGContextRelease(view_ctx);
    }
    return 0;
}

// 读取真实 AppKit 视图上下文的 CTM，确认坐标系方向（y 向上 / 向下）与缩放。
// 不显示窗口（NSWindow 不 order front），因此不会在屏幕上弹窗。
int MacProbeAppKitCTM() {
    @autoreleasepool {
        NSRect rect = NSMakeRect(0, 0, 800, 600);
        NSWindow* win = [[NSWindow alloc] initWithContentRect:rect
                                                      styleMask:NSWindowStyleMaskBorderless
                                                        backing:NSBackingStoreBuffered
                                                          defer:NO];
        NSView* view = win.contentView;
        [view lockFocus];
        NSGraphicsContext* gctx = [NSGraphicsContext currentContext];
        CGContextRef ctx = [gctx CGContext];
        const CGAffineTransform ctm = CGContextGetCTM(ctx);
        printf("[appkit-ctm] a=%.3f b=%.3f c=%.3f d=%.3f tx=%.1f ty=%.1f "
               "(d<0 => y 向上，需自己翻转；d>0 => y 向下)\n",
               ctm.a, ctm.b, ctm.c, ctm.d, ctm.tx, ctm.ty);
        [view unlockFocus];
        [win release];
        return 0;
    }
}

// 性能对比：旧路径（离屏位图 → CGImage → 全屏贴图） vs 新路径（直绘）
//
// 旧路径每帧多出两笔全屏开销：
//   C1 = CGBitmapContextCreateImage：把整帧位图拷成 CGImage（Retina 下 3552x2148x4 ≈ 30MB）
//   C2 = CGContextDrawImage：把这张 CGImage 全屏贴到窗口 backing store（又一遍 30MB）
// 新路径（直绘）这两笔全部省掉，绘制指令本身完全相同。
// 本函数测的是「同样大小缓冲区的绘制耗时」+「这两笔拷贝耗时」，据此给出新旧每帧成本。
int MacBenchDirectRender(AppState& state, plat::u32 width, plat::u32 height, int frames) {
    if (width == 0 || height == 0 || frames <= 0) return 2;

    Renderer* saved = &state.renderer();
    Renderer offscreen;
    if (!offscreen.InitOffscreen(width, height)) return 3;
    state.SetRenderer(&offscreen);

    const plat::u32 scale = 2;                 // Retina
    const plat::u32 pw = width * scale;
    const plat::u32 ph = height * scale;

    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef backing = CGBitmapContextCreate(nullptr, pw, ph, 8, pw * 4, space,
                                                  kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGContextRef target = CGBitmapContextCreate(nullptr, pw, ph, 8, pw * 4, space,
                                                 kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(space);
    if (!backing || !target) {
        if (backing) CGContextRelease(backing);
        if (target) CGContextRelease(target);
        state.SetRenderer(saved);
        return 4;
    }
    // 模拟 AppKit backing store：CTM 已按 Retina 放大，点坐标直接对应像素
    CGContextScaleCTM(backing, scale, scale);
    CGContextScaleCTM(target, scale, scale);

    auto now_ms = []() {
        return std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    };

    // ---- 绘制本身（新路径：直接画进 backing store）----
    for (int i = 0; i < 3; ++i) {
        MacSetDirectContext(backing);
        offscreen.Begin();
        painter::DrawChart(state);
        offscreen.End();
        MacSetDirectContext(nullptr);
    }
    double draw_ms = 0.0;
    {
        const double t0 = now_ms();
        for (int i = 0; i < frames; ++i) {
            MacSetDirectContext(backing);
            offscreen.Begin();
            painter::DrawChart(state);
            offscreen.End();
            MacSetDirectContext(nullptr);
        }
        draw_ms = (now_ms() - t0) / frames;
    }

    // ---- 旧路径额外的两笔全屏拷贝 ----
    double copy_ms = 0.0;
    {
        const double t0 = now_ms();
        for (int i = 0; i < frames; ++i) {
            CGImageRef img = CGBitmapContextCreateImage(backing);
            if (img) {
                CGContextDrawImage(target, CGRectMake(0, 0, (CGFloat)pw, (CGFloat)ph), img);
                CGImageRelease(img);
            }
        }
        copy_ms = (now_ms() - t0) / frames;
    }

    CGContextRelease(backing);
    CGContextRelease(target);
    state.SetRenderer(saved);

    const double old_frame = draw_ms + copy_ms;
    const double gain = old_frame > 0.0 ? (1.0 - draw_ms / old_frame) * 100.0 : 0.0;
    printf("[direct-bench] %ux%u pt -> %ux%u px  绘制=%.2f ms/帧  旧路径额外拷贝=%.2f ms/帧  "
           "旧=%.2f ms/帧  新=%.2f ms/帧  提速=%.0f%%\n",
           width, height, pw, ph, draw_ms, copy_ms, old_frame, draw_ms, gain);
    return 0;
}
