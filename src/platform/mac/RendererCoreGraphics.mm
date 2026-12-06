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

class CoreGraphicsBackend : public IRenderBackend {
public:
    bool InitWindow(WindowHandle native_window) override {
        view_ = (NSView*)native_window;
        if (view_ == nil) return false;
        const NSRect bounds = view_.bounds;
        scale_ = view_.window ? view_.window.backingScaleFactor : 1.0;
        if (scale_ <= 0) scale_ = 1.0;
        return EnsureBitmap((u32)(bounds.size.width * scale_), (u32)(bounds.size.height * scale_));
    }

    bool InitOffscreen(u32 width, u32 height) override {
        view_ = nil;
        scale_ = 1.0;
        return EnsureBitmap(width, height);
    }

    void Shutdown() override {
        if (bitmap_) CGContextRelease(bitmap_);
        bitmap_ = nullptr;
        view_ = nil;
    }

    void Resize(u32 width, u32 height) override {
        EnsureBitmap((u32)(width * scale_), (u32)(height * scale_));
    }

    bool IsOffscreen() const override { return view_ == nil; }
    u32 Width() const override { return width_; }
    u32 Height() const override { return height_; }

    void Begin() override {
        if (!bitmap_) return;
        saved_ = true;
        CGContextSaveGState(bitmap_);
        // 上层绘制坐标以左上为原点；Core Graphics 位图默认左下为原点。
        CGContextTranslateCTM(bitmap_, 0, (CGFloat)height_);
        CGContextScaleCTM(bitmap_, scale_, -scale_);
        CGContextSetLineWidth(bitmap_, 1.f);
        CGContextSetLineCap(bitmap_, kCGLineCapButt);
        CGContextSetLineJoin(bitmap_, kCGLineJoinMiter);
        CGContextSetTextMatrix(bitmap_, CGAffineTransformIdentity);
    }

    void End() override {
        if (!bitmap_) return;
        if (saved_) { CGContextRestoreGState(bitmap_); saved_ = false; }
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
        if (!bitmap_) return;
        ApplyColor(bitmap_, color, false);
        CGContextFillRect(bitmap_, ToCGRect(rc));
    }

    void DrawRect(const Rect& rc, const Color& color, float stroke) override {
        if (!bitmap_) return;
        ApplyColor(bitmap_, color, true);
        CGContextSetLineWidth(bitmap_, stroke);
        CGContextStrokeRect(bitmap_, ToCGRect(rc));
    }

    void DrawLine(float x1, float y1, float x2, float y2, const Color& color,
                  float stroke, float dash) override {
        if (!bitmap_) return;
        ApplyColor(bitmap_, color, true);
        CGContextSetLineWidth(bitmap_, stroke);
        if (dash > 0.f) {
            const CGFloat lengths[2] = { dash, dash };
            CGContextSetLineDash(bitmap_, 0, lengths, 2);
        } else {
            CGContextSetLineDash(bitmap_, 0, nullptr, 0);
        }
        CGContextBeginPath(bitmap_);
        CGContextMoveToPoint(bitmap_, x1, y1);
        CGContextAddLineToPoint(bitmap_, x2, y2);
        CGContextStrokePath(bitmap_);
        CGContextSetLineDash(bitmap_, 0, nullptr, 0);
    }

    void FillCircle(float cx, float cy, float radius, const Color& color) override {
        if (!bitmap_) return;
        ApplyColor(bitmap_, color, false);
        CGContextFillEllipseInRect(bitmap_, CGRectMake(cx - radius, cy - radius, radius * 2, radius * 2));
    }

    void DrawKLine(float cx, float yOpen, float yClose, float yHigh, float yLow,
                   float barWidth, const Color& up, const Color& down, bool hollowUp) override {
        if (!bitmap_) return;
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
            ApplyColor(bitmap_, body, true);
            CGContextSetLineWidth(bitmap_, 1.f);
            CGContextStrokeRect(bitmap_, bodyRect);
        } else {
            ApplyColor(bitmap_, body, false);
            CGContextFillRect(bitmap_, bodyRect);
        }
    }

    void DrawPolyline(const Point* pts, size_t count, const Color& color, float stroke) override {
        if (!bitmap_ || pts == nullptr || count < 2) return;
        ApplyColor(bitmap_, color, true);
        CGContextSetLineWidth(bitmap_, stroke);
        CGContextSetLineDash(bitmap_, 0, nullptr, 0);
        CGContextBeginPath(bitmap_);
        CGContextMoveToPoint(bitmap_, pts[0].x, pts[0].y);
        for (size_t i = 1; i < count; ++i) CGContextAddLineToPoint(bitmap_, pts[i].x, pts[i].y);
        CGContextStrokePath(bitmap_);
    }

    void DrawTextAt(float x, float y, const std::wstring& text, const Color& color) override {
        if (!bitmap_ || text.empty()) return;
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
        CGContextSaveGState(bitmap_);
        CGContextSetTextMatrix(bitmap_, CGAffineTransformMake(1, 0, 0, -1, x, y + ascent));
        CTLineDraw(line, bitmap_);
        CGContextRestoreGState(bitmap_);

        CFRelease(line);
        CFRelease(attr);
        CFRelease(attrs);
        CGColorRelease(cgcolor);
        CFRelease(font);
        CFRelease(cftext);
    }

    void PushClip(const Rect& rc) override {
        if (!bitmap_) return;
        CGContextSaveGState(bitmap_);
        CGContextClipToRect(bitmap_, ToCGRect(rc));
    }

    void PopClip() override {
        if (!bitmap_) return;
        CGContextRestoreGState(bitmap_);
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
    CGContextRef bitmap_ = nullptr;
    u32 width_ = 0;
    u32 height_ = 0;
    CGFloat scale_ = 1.0;
    bool saved_ = false;
};

std::unique_ptr<IRenderBackend> CreateRenderBackendMac() {
    return std::unique_ptr<IRenderBackend>(new CoreGraphicsBackend());
}

} // namespace plat
