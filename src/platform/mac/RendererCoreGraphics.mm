#include "platform/IRenderBackend.h"
#include "platform/fs_util.h"
#include "MacViewBridge.h"

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace plat {
namespace {

CGColorRef MakeColor(const Color& c) {
    static CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();   // 复用，避免每帧反复创建
    const CGFloat comps[4] = { c.r, c.g, c.b, c.a };
    return CGColorCreate(space, comps);
}

void ApplyColor(CGContextRef ctx, const Color& c, bool stroke) {
    CGColorRef color = MakeColor(c);
    if (stroke) CGContextSetStrokeColorWithColor(ctx, color);
    else        CGContextSetFillColorWithColor(ctx, color);
    CGColorRelease(color);
}

CGRect ToCGRect(const Rect& rc) {
    return CGRectMake(rc.l, rc.t, std::max(0.f, rc.r - rc.l), std::max(0.f, rc.b - rc.t));
}

} // namespace

// ============================================================
// Core Graphics 后端
// ------------------------------------------------------------
// 两种绘制目标：
//   1) 直绘（窗口模式）：Begin() 期间若存在直绘上下文（视图 drawRect 提供的
//      当前 CGContext），直接画进窗口。AppKit 上下文已按 Retina 缩放且 y 轴向上，
//      这里只做「y 翻转 + 左上原点」，与离屏位图路径坐标系完全一致。
//      好处：省掉「离屏位图 → CGImage → 全屏贴图」两次全屏拷贝。
//   2) 离屏（--dump / 导出 PNG）：画进 CGBitmapContext，行为与原来一致。
// ============================================================
class CoreGraphicsBackend : public IRenderBackend {
public:
    bool InitWindow(WindowHandle native_window) override {
        view_ = (NSView*)native_window;
        if (view_ == nil) return false;
        const NSRect bounds = view_.bounds;
        scale_ = view_.window ? view_.window.backingScaleFactor : 1.0;
        if (scale_ <= 0) scale_ = 1.0;
        point_w_ = (u32)bounds.size.width;
        point_h_ = (u32)bounds.size.height;
        // 离屏位图按需惰性创建（直绘模式下根本用不到，避免 Retina 下白占一块 30MB 内存）
        width_ = 0;
        height_ = 0;
        return true;
    }

    bool InitOffscreen(u32 width, u32 height) override {
        view_ = nil;
        scale_ = 1.0;
        point_w_ = width;
        point_h_ = height;
        return EnsureBitmap(width, height);
    }

    void Shutdown() override {
        if (bitmap_) CGContextRelease(bitmap_);
        bitmap_ = nullptr;
        view_ = nil;
    }

    void Resize(u32 width, u32 height) override {
        // 入参是客户区「点」尺寸（与 state.client_w/h 同口径）
        point_w_ = width;
        point_h_ = height;
        if (bitmap_) {                       // 离屏位图按需重建（直绘模式不建）
            CGContextRelease(bitmap_);
            bitmap_ = nullptr;
            width_ = 0;
            height_ = 0;
        }
    }

    bool IsOffscreen() const override { return view_ == nil; }
    u32 Width() const override { return width_; }
    u32 Height() const override { return height_; }

    void Begin() override {
        CGContextRef direct = MacGetDirectContext();
        if (direct != nullptr) {
            direct_ = true;
            target_ = direct;
            saved_ = true;
            CGContextSaveGState(target_);
            // 坐标系对齐离屏位图：原点在左上、y 向下、单位为点。
            // AppKit 上下文自带 Retina 缩放，这里只翻 y。
            CGContextTranslateCTM(target_, 0, (CGFloat)point_h_);
            CGContextScaleCTM(target_, 1, -1);
            CGContextSetLineWidth(target_, 1.f);
            CGContextSetLineCap(target_, kCGLineCapButt);
            CGContextSetLineJoin(target_, kCGLineJoinMiter);
            CGContextSetTextMatrix(target_, CGAffineTransformIdentity);
            return;
        }
        direct_ = false;
        // 窗口模式但没有直绘上下文（例如视图尚未进入 drawRect）：
        // 窗口的绘制只发生在 drawRect 里（那里一定有直绘上下文），
        // 这里直接跳过，不再额外创建一块 Retina 离屏位图（省约 30MB 内存与一次全屏拷贝）。
        if (view_ != nil) return;
        if (!EnsureBitmap((u32)(point_w_ * scale_), (u32)(point_h_ * scale_))) return;
        target_ = bitmap_;
        saved_ = true;
        CGContextSaveGState(target_);
        // 上层绘制坐标以左上为原点；Core Graphics 位图默认左下为原点。
        CGContextTranslateCTM(target_, 0, (CGFloat)height_);
        CGContextScaleCTM(target_, scale_, -scale_);
        CGContextSetLineWidth(target_, 1.f);
        CGContextSetLineCap(target_, kCGLineCapButt);
        CGContextSetLineJoin(target_, kCGLineJoinMiter);
        CGContextSetTextMatrix(target_, CGAffineTransformIdentity);
    }

    void End() override {
        if (target_ == nullptr) return;
        if (saved_) { CGContextRestoreGState(target_); saved_ = false; }
        if (direct_) {                          // 直绘：已经在窗口上画完，无需出图/贴图
            target_ = nullptr;
            direct_ = false;
            return;
        }
        CGImageRef image = CGBitmapContextCreateImage(bitmap_);
        if (view_ != nil && image != nullptr) MacViewPresent(view_, image);
        if (image) CGImageRelease(image);
    }

    bool SavePng(const wchar_t* path) override {
        if (!bitmap_) return false;
        CGImageRef image = CGBitmapContextCreateImage(bitmap_);
        if (!image) return false;
        const std::string utf8 = WideToUtf8(path ? path : L"");
        CFStringRef cfpath = CFStringCreateWithCString(nullptr, utf8.c_str(), kCFStringEncodingUTF8);
        CFURLRef url = CFURLCreateWithFileSystemPath(nullptr, cfpath, kCFURLPOSIXPathStyle, false);
        CGImageDestinationRef dest = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, nullptr);
        bool ok = false;
        if (dest) {
            CGImageDestinationAddImage(dest, image, nullptr);
            ok = CGImageDestinationFinalize(dest);
            CFRelease(dest);
        }
        if (url) CFRelease(url);
        if (cfpath) CFRelease(cfpath);
        CGImageRelease(image);
        return ok;
    }

    bool SaveRawBgra(const wchar_t* path) override {
        if (!bitmap_) return false;
        const std::string utf8 = WideToUtf8(path ? path : L"");
        FILE* fp = fopen(utf8.c_str(), "wb");
        if (!fp) return false;
        const size_t bytes = (size_t)width_ * height_ * 4;
        const size_t written = fwrite(CGBitmapContextGetData(bitmap_), 1, bytes, fp);
        fclose(fp);
        return written == bytes;
    }

    void FillRect(const Rect& rc, const Color& color) override {
        if (!target_) return;
        ApplyColor(target_, color, false);
        CGContextFillRect(target_, ToCGRect(rc));
    }

    void DrawRect(const Rect& rc, const Color& color, float stroke) override {
        if (!target_) return;
        ApplyColor(target_, color, true);
        CGContextSetLineWidth(target_, stroke);
        CGContextStrokeRect(target_, ToCGRect(rc));
    }

    void DrawLine(float x1, float y1, float x2, float y2, const Color& color,
                  float stroke, float dash) override {
        if (!target_) return;
        ApplyColor(target_, color, true);
        CGContextSetLineWidth(target_, stroke);
        if (dash > 0.f) {
            const CGFloat lengths[2] = { dash, dash };
            CGContextSetLineDash(target_, 0, lengths, 2);
        } else {
            CGContextSetLineDash(target_, 0, nullptr, 0);
        }
        CGContextBeginPath(target_);
        CGContextMoveToPoint(target_, x1, y1);
        CGContextAddLineToPoint(target_, x2, y2);
        CGContextStrokePath(target_);
        CGContextSetLineDash(target_, 0, nullptr, 0);
    }

    void FillCircle(float cx, float cy, float radius, const Color& color) override {
        if (!target_) return;
        ApplyColor(target_, color, false);
        CGContextFillEllipseInRect(target_, CGRectMake(cx - radius, cy - radius, radius * 2, radius * 2));
    }

    void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                   float barWidth, const Color& up, const Color& down, bool hollowUp) override {
        if (!target_) return;
        const Color& body = yClose <= yOpen ? up : down;
        // 与 Windows 端（D2DRenderBackend::DrawKLine）逐项对齐：
        //   * 影线分两段（high→实体顶 / 实体底→low），空心 K 线里不会出现贯穿竖线
        //   * 实体左右各留 1px 间隙（half = max(0.5, barWidth*0.5-1)），蜡烛之间不粘连
        const float top = std::min(yOpen, yClose);
        const float bot = std::max(std::max(yOpen, yClose), std::min(yOpen, yClose) + 1.f);
        DrawLine(cx, yHigh, cx, top, body, 1.f, 0.f);
        DrawLine(cx, bot, cx, yLow, body, 1.f, 0.f);
        const float half = std::max(0.5f, barWidth * 0.5f - 1.f);
        const CGRect bodyRect = CGRectMake(cx - half, top, half * 2.f, bot - top);
        if (hollowUp && yClose <= yOpen) {
            ApplyColor(target_, body, true);
            CGContextSetLineWidth(target_, 1.f);
            CGContextStrokeRect(target_, bodyRect);
        } else {
            ApplyColor(target_, body, false);
            CGContextFillRect(target_, bodyRect);
        }
    }

    void DrawPolyline(const Point* pts, size_t count, const Color& color, float stroke) override {
        if (!target_ || pts == nullptr || count < 2) return;
        ApplyColor(target_, color, true);
        CGContextSetLineWidth(target_, stroke);
        CGContextSetLineDash(target_, 0, nullptr, 0);
        CGContextBeginPath(target_);
        CGContextMoveToPoint(target_, pts[0].x, pts[0].y);
        for (size_t i = 1; i < count; ++i) CGContextAddLineToPoint(target_, pts[i].x, pts[i].y);
        CGContextStrokePath(target_);
    }

    void DrawTextAt(float x, float y, const std::wstring& text, const Color& color) override {
        if (!target_ || text.empty()) return;
        const std::string utf8 = WideToUtf8(text);
        if (utf8.empty()) return;
        CFStringRef cftext = CFStringCreateWithCString(nullptr, utf8.c_str(), kCFStringEncodingUTF8);
        if (!cftext) return;

        const CGFloat fontSize = 12.f;
        CTFontRef font = CTFontCreateWithName(CFSTR("Menlo"), fontSize, nullptr);
        CFStringRef keys[] = { kCTFontAttributeName, kCTForegroundColorAttributeName };
        CGColorRef cgcolor = MakeColor(color);
        CFTypeRef values[] = { font, cgcolor };
        CFDictionaryRef attrs = CFDictionaryCreate(nullptr, (const void**)keys, (const void**)values, 2,
                                                   &kCFTypeDictionaryKeyCallBacks,
                                                   &kCFTypeDictionaryValueCallBacks);
        CFAttributedStringRef attr = CFAttributedStringCreate(nullptr, cftext, attrs);
        CTLineRef line = CTLineCreateWithAttributedString(attr);

        // D2D 的 DrawText 是顶对齐（rect 顶部 y），基线 ≈ y + ascent；这里用真实 ascent 对齐，
        // 避免比 Windows 低 2~3px。
        const CGFloat ascent = CTFontGetAscent(font);
        CGContextSaveGState(target_);
        CGContextSetTextMatrix(target_, CGAffineTransformMake(1, 0, 0, -1, x, y + ascent));
        CTLineDraw(line, target_);
        CGContextRestoreGState(target_);

        CFRelease(line);
        CFRelease(attr);
        CFRelease(attrs);
        CGColorRelease(cgcolor);
        CFRelease(font);
        CFRelease(cftext);
    }

    void PushClip(const Rect& rc) override {
        if (!target_) return;
        CGContextSaveGState(target_);
        CGContextClipToRect(target_, ToCGRect(rc));
    }

    void PopClip() override {
        if (!target_) return;
        CGContextRestoreGState(target_);
    }

private:
    bool EnsureBitmap(u32 width, u32 height) {
        if (width == 0 || height == 0) return false;
        if (bitmap_ && width_ == width && height_ == height) return true;
        if (bitmap_) CGContextRelease(bitmap_);
        width_ = width;
        height_ = height;
        CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
        bitmap_ = CGBitmapContextCreate(nullptr, width, height, 8, width * 4, space,
                                        kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
        CGColorSpaceRelease(space);
        return bitmap_ != nullptr;
    }

    NSView* view_ = nil;
    CGContextRef bitmap_ = nullptr;      // 离屏位图（仅 --dump / 导出 PNG 用）
    CGContextRef target_ = nullptr;      // 当前绘制目标：直绘上下文或离屏位图
    u32 width_ = 0;                      // 离屏位图像素宽
    u32 height_ = 0;                     // 离屏位图像素高
    u32 point_w_ = 0;                    // 客户区宽（点）
    u32 point_h_ = 0;                    // 客户区高（点）
    CGFloat scale_ = 1.0;
    bool saved_ = false;
    bool direct_ = false;
};

std::unique_ptr<IRenderBackend> CreateRenderBackendMac() {
    return std::unique_ptr<IRenderBackend>(new CoreGraphicsBackend());
}

} // namespace plat
