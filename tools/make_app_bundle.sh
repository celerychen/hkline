#!/bin/bash
# ============================================================
# 打包 macOS .app（可在 Finder 双击 / Dock 启动，与命令行启动同一套数据目录）
#   用法：tools/make_app_bundle.sh [目标 .app 路径]
#   默认输出 build/KLine.app；建议再执行：
#     cp -R build/KLine.app ~/Applications/
# ============================================================
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/build/bin/kline"
APP="${1:-$ROOT/build/KLine.app}"

if [ ! -f "$BIN" ]; then
    echo "找不到 $BIN，先编译：cmake --build build/mac -j8" >&2
    exit 1
fi

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
# 用软链而不是拷贝：包永远指向最新构建，且程序能通过 realpath 回到工程目录
# 找到 database/ 与 formulas/（否则会自己在包里建一套空数据，复权因子和默认公式都丢）。
ln -sf "$BIN" "$APP/Contents/MacOS/kline"

cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>KLine Engine</string>
    <key>CFBundleDisplayName</key><string>KLine Engine</string>
    <key>CFBundleExecutable</key><string>kline</string>
    <key>CFBundleIdentifier</key><string>com.hkline.engine</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>1.0</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>NSHighResolutionCapable</key><true/>
    <key>LSMinimumSystemVersion</key><string>12.0</string>
</dict>
</plist>
PLIST

# 通知 LaunchServices 收录（失败也不影响使用）
if [ -x /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister ]; then
    /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister \
        -f "$APP" >/dev/null 2>&1 || true
fi

echo "已生成：$APP"
echo "启动：open \"$APP\"   （命令行：\"$APP/Contents/MacOS/kline\"）"
