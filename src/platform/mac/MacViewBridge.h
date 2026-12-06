#pragma once

#import <AppKit/NSView.h>
#import <CoreGraphics/CoreGraphics.h>

// 渲染后端把一帧 CGImage 交给 NSView，由窗口层在 drawRect: 中绘制。
void MacViewPresent(NSView* view, CGImageRef image);
