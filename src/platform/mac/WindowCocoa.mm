#include "platform/IWindow.h"
#include "platform/fs_util.h"
#include "MacViewBridge.h"
#include "AppState.h"
#include "CapitalStore.h"

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#include <dispatch/dispatch.h>

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>

@interface KLineMacView : NSView {
@public
    plat::EventHandler* handler;
    CGImageRef presentedImage;
    NSTrackingArea* trackingArea;
    std::function<void()>* renderFn;   // 一帧绘制回调（与 Windows WM_PAINT 同职责）
    BOOL needsRender;                   // 有待绘制的请求
    BOOL inDraw;                        // 正在 drawRect 中（避免 present 再触发一次绘制）
}
- (void)present:(CGImageRef)image;
- (void)requestRender;
@end

@implementation KLineMacView

// 视图必须接受第一响应者，否则方向键等按键事件不会送到 keyDown:
- (BOOL)acceptFirstResponder { return YES; }
- (BOOL)becomeFirstResponder { return YES; }

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        handler = nullptr;
        presentedImage = nullptr;
        renderFn = nullptr;
        needsRender = NO;
        inDraw = NO;
        // NSTrackingInVisibleRect：跟踪区自动跟随视图尺寸（窗口 resize 后仍有效）。
        // 固定 frame 的写法在窗口放大后，新增区域收不到鼠标移动事件。
        trackingArea = [[NSTrackingArea alloc]
            initWithRect:NSZeroRect
                 options:(NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited |
                          NSTrackingActiveAlways | NSTrackingInVisibleRect)
                   owner:self
                userInfo:nil];
        [self addTrackingArea:trackingArea];
    }
    return self;
}

- (void)dealloc {
    if (presentedImage) CGImageRelease(presentedImage);
    if (trackingArea) [self removeTrackingArea:trackingArea];
    [super dealloc];
}

// 系统在视图尺寸/位置变化时调用：重建跟踪区，保证整个可见区域都能收到 mouseMoved
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (trackingArea) { [self removeTrackingArea:trackingArea]; [trackingArea release]; }
    trackingArea = [[NSTrackingArea alloc]
        initWithRect:NSZeroRect
             options:(NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited |
                      NSTrackingActiveAlways | NSTrackingInVisibleRect)
               owner:self
            userInfo:nil];
    [self addTrackingArea:trackingArea];
}

- (void)present:(CGImageRef)image {
    if (presentedImage) CGImageRelease(presentedImage);
    presentedImage = image ? CGImageRetain(image) : nullptr;
    if (!inDraw) [self setNeedsDisplay:YES];
}

- (void)requestRender {
    needsRender = YES;
    [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    // 窗口模式「永远直绘」：drawRect 是 AppKit 唯一的重绘入口，
    // 可能由我们 setNeedsDisplay 触发，也可能由系统（遮挡恢复 / 首次显示）自己发起。
    // 若在这里用 needsRender 做闸门，系统主动发起的重绘就会画不出东西（切股后画面不动）。
    // 直绘本身只要约 1.3ms，不需要靠「贴旧图」来省这一帧。
    if (renderFn != nullptr && *renderFn) {
        needsRender = NO;
        inDraw = YES;
        // 直绘：把当前窗口上下文交给渲染后端，由它直接画进窗口。
        // 这样省掉「离屏位图 → CGImage → 全屏贴图」两次全屏拷贝，
        // 与 Windows 的 D2D 直接画 HWND 保持同一量级。
        CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
        MacSetDirectContext(ctx);
        (*renderFn)();
        MacSetDirectContext(nullptr);
        inDraw = NO;
        // 直绘已完成：清掉兜底用的旧图，避免后续无 renderFn 的路径贴回过期内容
        if (presentedImage) { CGImageRelease(presentedImage); presentedImage = nullptr; }
        return;                     // 直绘完成，无需再贴图
    }
    // 兜底：没有直绘上下文时用上一帧的 CGImage（离屏模式/异常路径）
    if (!presentedImage) return;
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGContextSaveGState(ctx);
    CGContextDrawImage(ctx, self.bounds, presentedImage);
    CGContextRestoreGState(ctx);
}

static void Dispatch(plat::EventHandler* handler, const plat::Event& e) {
    if (handler && *handler) (*handler)(e);
}

static NSPoint PointInView(NSEvent* event, NSView* view) {
    NSPoint p = [view convertPoint:[event locationInWindow] fromView:nil];
    p.y = view.bounds.size.height - p.y;
    return p;
}

static void FillModifiers(plat::Event& e, NSEvent* event) {
    const NSUInteger flags = event.modifierFlags;
    e.ctrl  = (flags & NSEventModifierFlagControl) != 0;
    e.shift = (flags & NSEventModifierFlagShift) != 0;
    e.alt   = (flags & NSEventModifierFlagOption) != 0;
}

- (void)keyDown:(NSEvent*)event {
    // 顺序对齐 Win32：先派发 WM_KEYDOWN 等价物，再派发 TranslateMessage 产生的 WM_CHAR。
    // 这样「参数编辑态回车提交」「键盘精灵回车确认」的分支优先级与 Windows 完全一致。
    plat::Event e;
    e.type = plat::Event::KeyDown;
    e.key = (int)[event keyCode];
    FillModifiers(e, event);
    Dispatch(handler, e);

    NSString* chars = event.characters;
    if (chars.length == 1) {
        plat::Event c;
        c.type = plat::Event::Char;
        unichar ch = [chars characterAtIndex:0];
        // macOS 退格键给的是 DEL(0x7F)，Windows 是 BS(0x08)：统一成 0x08
        if (ch == 0x7F) ch = 0x08;
        c.key = (int)ch;
        FillModifiers(c, event);
        Dispatch(handler, c);
    }
}

- (void)scrollWheel:(NSEvent*)event {
    const CGFloat dy = [event scrollingDeltaY];
    // 触控板「双指轻触=右键」会附带一次 deltaY=0 的 scrollWheel；0 不能当作向下滚动。
    // 右键按住期间（含菜单弹出前后）的滚轮事件也一律忽略。
    if (std::fabs(dy) < 0.5) return;
    if ((event.buttonMask & (1u << 1)) != 0) return;
    plat::Event e;
    e.type = plat::Event::MouseWheel;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    // 归一化成「滚轮格数」：鼠标一格 = 1 格；触控板 delta 是像素级，
    // 一次双指滑动会产生几十个事件，若不归一化就会 1.15^n 立刻缩到极限。
    e.wheel = [event hasPreciseScrollingDeltas] ? (float)(dy / 60.0) : (float)dy;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)mouseDown:(NSEvent*)event {
    plat::Event e;
    e.type = event.clickCount >= 2 ? plat::Event::MouseDblClk : plat::Event::MouseDown;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)mouseUp:(NSEvent*)event {
    plat::Event e;
    e.type = plat::Event::MouseUp;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

// 右键：框选缩放 / 指标右键菜单（对齐 Windows 的 WM_RBUTTONDOWN/UP）
- (void)rightMouseDown:(NSEvent*)event {
    plat::Event e;
    e.type = plat::Event::MouseDown;
    e.button = 1;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)rightMouseUp:(NSEvent*)event {
    plat::Event e;
    e.type = plat::Event::MouseUp;
    e.button = 1;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)rightMouseDragged:(NSEvent*)event {
    plat::Event e;
    e.type = plat::Event::MouseMove;
    e.button = 1;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)mouseMoved:(NSEvent*)event {
    // 对应 Windows WM_SETCURSOR：悬停右侧价格轴条带**且落在某个 pane 内**才显示缩放光标。
    // 只判 x 会让时间轴 / 工具栏右侧也显示缩放光标，与 Windows 不一致。
    const NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    const CGFloat ax0 = self.bounds.size.width - 64.f;   // AppState::kAxisRight
    const bool over_axis = (local.x >= ax0 && local.x <= self.bounds.size.width);
    const AppState& st = AppState::Get();
    bool in_pane = false;
    if (over_axis) {
        const CGFloat y_top = self.bounds.size.height - local.y;   // 转成客户区 y（向下为正）
        in_pane = (y_top >= st.main_pane.top && y_top <= st.main_pane.bottom);
        for (size_t i = 0; !in_pane && i < st.sub_rects.size(); ++i) {
            const PaneRect& r = st.sub_rects[i];
            if (y_top >= r.top && y_top <= r.bottom) in_pane = true;
        }
    }
    if (over_axis && in_pane) {
        [[NSCursor resizeUpDownCursor] set];
    } else {
        [[NSCursor arrowCursor] set];
    }
    plat::Event e;
    e.type = plat::Event::MouseMove;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (void)mouseDragged:(NSEvent*)event {
    // 只派发 MouseMove（对齐 WM_MOUSEMOVE）；悬停光标切换只在真正"移动"时做。
    plat::Event e;
    e.type = plat::Event::MouseMove;
    const NSPoint p = PointInView(event, self);
    e.x = (int)p.x; e.y = (int)p.y;
    FillModifiers(e, event);
    Dispatch(handler, e);
}

- (BOOL)acceptsFirstResponder { return YES; }
@end

// 应用级 delegate：对齐 Windows 的 WM_DESTROY → PostQuitMessage 语义。
@interface KLineAppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation KLineAppDelegate
// 关掉最后一个窗口即退出（Windows 关窗就是退出进程）
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    return YES;
}
// Cmd+Q 不经过 windowShouldClose，股本库脏数据必须在这里落盘
- (void)applicationWillTerminate:(NSNotification*)notification {
    capital_store::FlushIfDirty();
}
@end

@interface KLineWindowDelegate : NSObject <NSWindowDelegate>
@property (nonatomic, assign) plat::EventHandler* handler;
@end

@implementation KLineWindowDelegate
- (void)windowDidResize:(NSNotification*)notification {
    NSWindow* window = notification.object;
    const NSSize size = window.contentView.bounds.size;
    plat::Event e;
    e.type = plat::Event::Resize;
    e.x = (int)size.width;
    e.y = (int)size.height;
    if (self.handler && *self.handler) (*self.handler)(e);
}
- (BOOL)windowShouldClose:(id)sender {
    plat::Event e;
    e.type = plat::Event::Close;
    if (self.handler && *self.handler) (*self.handler)(e);
    return YES;
}
@end

void MacViewPresent(NSView* view, CGImageRef image) {
    if ([view isKindOfClass:[KLineMacView class]]) {
        [(KLineMacView*)view present:image];
    }
}

namespace {
// 直绘目标上下文（视图 drawRect 期间有效；nullptr = 走离屏位图）。
CGContextRef g_direct_ctx = nullptr;
}  // namespace

void MacSetDirectContext(CGContextRef ctx) { g_direct_ctx = ctx; }
CGContextRef MacGetDirectContext() { return g_direct_ctx; }

void MacRenderViaView(CGContextRef ctx, int width, int height,
                      const std::function<void()>& drawFn) {
    @autoreleasepool {
        // 用 NSGraphicsContext 包装目标上下文，坐标系与 AppKit 视图上下文一致（y 向上）。
        NSGraphicsContext* gctx = [NSGraphicsContext graphicsContextWithCGContext:ctx flipped:NO];
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gctx];
        KLineMacView* view = [[KLineMacView alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
        std::function<void()> fn = drawFn;
        view->renderFn = &fn;
        [view requestRender];
        @try {
            [view drawRect:NSMakeRect(0, 0, width, height)];
        } @catch (NSException* ex) {
            const char* reason = [[ex reason] UTF8String];
            fprintf(stderr, "[view-probe] exception: %s\n", reason ? reason : "(unknown)");
        }
        [NSGraphicsContext restoreGraphicsState];
        [view release];
    }
}



namespace plat {

class CocoaWindow : public IWindow {
public:
    bool Create(const std::wstring& title, int width, int height) override {
        @autoreleasepool {
            [NSApplication sharedApplication];
            // 默认铺满屏幕可用区域（菜单栏/Dock 之外），保证图表一次看全；
            // 请求尺寸小于屏幕时按请求值兜底。
            NSRect frame = NSMakeRect(0, 0, width, height);
            NSRect visible = [[NSScreen mainScreen] visibleFrame];
            if (visible.size.width > 0 && visible.size.height > 0) {
                const CGFloat margin = 12.0;
                NSRect full = NSInsetRect(visible, margin, margin);
                if (full.size.width >= width && full.size.height >= height) {
                    frame = full;
                }
            }
            NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                      NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
            window_ = [[NSWindow alloc] initWithContentRect:frame
                                                  styleMask:style
                                                    backing:NSBackingStoreBuffered
                                                      defer:NO];
            if (window_ == nil) return false;
            window_.minSize = NSMakeSize(1024, 640);
            NSString* nsTitle = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
            window_.title = nsTitle;
            view_ = [[KLineMacView alloc] initWithFrame:frame];
            window_.contentView = view_;
            window_.initialFirstResponder = view_;   // 方向键等按键直接进我们的视图
            delegate_ = [[KLineWindowDelegate alloc] init];
            window_.delegate = delegate_;
            if (NSApp.delegate == nil) NSApp.delegate = [[KLineAppDelegate alloc] init];
            // NSTrackingMouseMoved 依赖窗口开启鼠标移动事件，否则 mouseMoved: 不会派发，
            // 表现为十字光标不跟随鼠标、悬停价格轴不换缩放光标。
            window_.acceptsMouseMovedEvents = YES;
            [window_ center];
            // 调试用：KLINE_UI_SHOT=1 时打印主窗口号，便于 screencapture -l<id> 截图
            if (std::getenv("KLINE_UI_SHOT") != nullptr) {
                std::fprintf(stderr, "[ui] main window id=%d size=%.0fx%.0f\n",
                             (int)window_.windowNumber,
                             (double)window_.frame.size.width, (double)window_.frame.size.height);
            }
            return true;
        }
    }

    void Show() override {
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [window_ makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
    }

    void Invalidate() override { [view_ setNeedsDisplay:YES]; }

    void SetTitle(const std::wstring& title) override {
        window_.title = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
    }

    WindowHandle Handle() const override { return (__bridge void*)view_; }

    void SetRenderCallback(std::function<void()> fn) override {
        render_fn_ = std::move(fn);
        view_->renderFn = &render_fn_;
        [view_ requestRender];      // 首帧由视图在 drawRect 里直绘
    }

    void GetContentSize(int& out_w, int& out_h) const override {
        out_w = out_h = 0;
        if (view_ == nil) return;
        const NSRect b = view_.bounds;
        out_w = (int)b.size.width;
        out_h = (int)b.size.height;
    }
    void* NativeInstance() const override { return (__bridge void*)NSApp; }

    int Run(const EventHandler& handler) override {
        handler_ = handler;
        view_->handler = &handler_;
        delegate_.handler = &handler_;
        [NSApp run];
        return 0;
    }

    void Quit() override { [NSApp terminate:nil]; }

private:
    NSWindow* window_ = nil;
    KLineMacView* view_ = nil;
    KLineWindowDelegate* delegate_ = nil;
    EventHandler handler_;
    std::function<void()> render_fn_;
};

std::unique_ptr<IWindow> CreateAppWindow() {
    return std::unique_ptr<IWindow>(new CocoaWindow());
}

void RequestRepaint(WindowHandle handle) {
    KLineMacView* view = (__bridge KLineMacView*)handle;
    if (view != nil) [view requestRender];
}

void InvalidateWindow(WindowHandle handle) {
    // 与 Windows 的 InvalidateRect 语义一致：请求重绘。
    // 注意不能只 setNeedsDisplay —— 视图 drawRect 需要 needsRender 参与合并重绘，
    // 这里是功能层（切股 / 激活指标 / 删除指标 / 应用公式）共用的重绘入口。
    RequestRepaint(handle);
}

void SetWindowTitle(WindowHandle handle, const std::wstring& title) {
    NSView* view = (__bridge NSView*)handle;
    if (view != nil && view.window != nil) {
        view.window.title = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
    }
}

} // namespace plat

void MacRunAfter(std::function<void()> fn, double seconds) {
    if (!fn) return;
    std::function<void()> task = std::move(fn);
    const int64_t delay_ns = (int64_t)(seconds * (double)NSEC_PER_SEC);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, delay_ns),
                   dispatch_get_main_queue(), ^{
                       task();
                   });
}

int MacProbeRepaintPath() {
    @autoreleasepool {
        KLineMacView* view = [[KLineMacView alloc] initWithFrame:NSMakeRect(0, 0, 200, 100)];
        int calls = 0;
        std::function<void()> fn = [&calls]() { ++calls; };
        view->renderFn = &fn;                 // 相当于 SetRenderCallback

        CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx = CGBitmapContextCreate(nullptr, 200, 100, 8, 200 * 4, space,
                                                 kCGBitmapByteOrder32Little |
                                                 kCGImageAlphaPremultipliedFirst);
        CGColorSpaceRelease(space);
        NSGraphicsContext* gctx = [NSGraphicsContext graphicsContextWithCGContext:ctx flipped:NO];
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gctx];

        // 场景 A：功能层请求重绘（SwitchSymbol / ActivateIndicator / 删除指标 都走这条）
        plat::InvalidateWindow((__bridge void*)view);
        const int after_invalidate_before = calls;
        [view drawRect:NSMakeRect(0, 0, 200, 100)];
        const int after_invalidate = calls - after_invalidate_before;

        // 场景 B：系统主动发起重绘（遮挡恢复等），没有 InvalidateWindow
        const int before_system = calls;
        [view drawRect:NSMakeRect(0, 0, 200, 100)];
        const int after_system = calls - before_system;

        [NSGraphicsContext restoreGraphicsState];
        CGContextRelease(ctx);
        [view release];

        const int rc = ((after_invalidate > 0) ? 0 : 1) | ((after_system > 0) ? 0 : 2);
        printf("[repaint-probe] InvalidateWindow 出帧=%d  系统主动重绘出帧=%d  => %s\n",
               after_invalidate, after_system, rc == 0 ? "PASS" : "FAIL");
        return rc;
    }
}

// 诊断：核对窗口级配置。这些配置都对应 Windows 的既有行为，
// 缺任何一个都会表现成"某个交互没反应"（十字光标不跟随 / 关窗不退出 / 悬停不换光标）。
// 诊断/自动化：关闭主窗口（验证 applicationShouldTerminateAfterLastWindowClosed 生效）
void MacCloseMainWindow() {
    @autoreleasepool {
        for (NSWindow* w in [NSApp windows]) {
            if ([w.contentView isKindOfClass:[KLineMacView class]]) { [w close]; return; }
        }
    }
}

int MacProbeWindowConfig() {
    @autoreleasepool {
        NSWindow* found = nil;
        for (NSWindow* w in [NSApp windows]) {
            if ([w.contentView isKindOfClass:[KLineMacView class]]) { found = w; break; }
        }
        const bool has_app_delegate = (NSApp.delegate != nil);
        bool terminate_on_close = false;
        if (has_app_delegate &&
            [NSApp.delegate respondsToSelector:
                @selector(applicationShouldTerminateAfterLastWindowClosed:)]) {
            terminate_on_close =
                [NSApp.delegate applicationShouldTerminateAfterLastWindowClosed:NSApp] ? true : false;
        }
        const bool accepts_moved = (found != nil) && found.acceptsMouseMovedEvents;
        NSInteger areas = 0;
        bool in_visible_rect = false;
        if (found != nil && found.contentView != nil) {
            for (NSTrackingArea* ta in found.contentView.trackingAreas) {
                ++areas;
                if ((ta.options & NSTrackingInVisibleRect) != 0) in_visible_rect = true;
            }
        }
        printf("[window-probe] appDelegate=%d terminateOnClose=%d acceptsMouseMoved=%d"
               " trackingAreas=%ld inVisibleRect=%d\n",
               has_app_delegate ? 1 : 0, terminate_on_close ? 1 : 0,
               accepts_moved ? 1 : 0, (long)areas, in_visible_rect ? 1 : 0);
        const bool ok = has_app_delegate && terminate_on_close && accepts_moved &&
                        areas > 0 && in_visible_rect;
        printf("[window-probe] %s\n", ok ? "PASS" : "FAIL");
        return ok ? 0 : 1;
    }
}
