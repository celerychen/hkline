# macOS AppKit 移植实施方案（P1–P6）

> 状态：**待实施**。本文是 `docs/跨平台移植方案与现状.md` 的修订版执行计划。
>
> 修订原因：用户明确不使用 Qt（体积过大），改用 macOS 原生 SDK/AppKit。Windows D2D 后端保留，Mac 新增原生后端。
>
> 工程根目录：`/Users/celerychen2024/HKline/new_tdx64_reversed`
>
> Windows 虚拟机共享目录：`/Volumes/[C] Windows 11/new_tdx64/`

---

## 0. 前置基线（P1 之前必须准备）

虽然本文正文只排 P1–P6，但先固定一份 Windows 侧黄金样本，否则后续无法证明“移植正确”。

需要保存：

1. `--dump` 离屏 PNG：5/15/30/60 分钟、日线、周线、复权、MACD、缠论、CYQ。
2. `src/chan_test/` 下 Python ↔ C++ 对拍 JSON：缠论、周期聚合、筹码。
3. `build/tests/test_backtest.cpp` 的全部断言结果。
4. 至少 3 只标的的 `.day` 解析结果快照：`sh600000`、`sz000001`、`sh000001`。

这些样本只用于验收，不参与运行时。

---

## 1. 现状纠偏

`docs/跨平台移植方案与现状.md` 说 P0–P4 已完成、Mac 只差后端。按当前源码核对，这个结论过于乐观：

| 位置 | 实际耦合 |
|---|---|
| `src/app/AppState.h` | `HWND`、`HMENU` |
| `src/ui/InputController.h/.cpp` | `WM_*`、`HWND`、`HandleMessage` |
| `src/ui/AppMenu.h/.cpp` | `CreateMenu`、`TrackPopupMenu`、`HMENU` |
| `src/formula/FormulaManager.cpp` | 大量 Win32 原生对话框与子控件 |
| `src/app/main.cpp` | `wWinMain`、`GetCommandLineW`、`MessageBoxA/W` |
| `src/data/TdxDayLoader.cpp` | `windows.h`、`C:\new_tdx64\vipdoc`、`\` 路径拼接 |
| `src/data/SymbolIndex.cpp` | `C:\new_tdx64`、`T0002\hq_cache`、`\` 路径拼接 |
| `src/data/CapitalStore.cpp` | `DeleteFileA`、`CreateDirectoryA`、`\` 路径拼接 |
| `src/formula/FormulaManager.cpp` | 公式目录硬编码为 exe 同目录 `formulas\` |
| `CMakeLists.txt` | `APPLE` 分支引用不存在的 `src/platform/mac/*` |

真正零平台依赖、可直接复用的部分：

- `src/chan/`
- `src/core/kline_agg.cpp/.h`
- `src/features/CostDistribution.cpp/.h`
- `src/indicators/fiv_ts/`
- `src/formula/dsl/`
- `src/backtest/`

分钟链路中 `src/data/min_line.cpp`、`src/data/min_cache.cpp`、`src/data/min_parquet.cpp` 全部保留。需要做的是改造路径与缓存后端，并新增 5 分钟 `.lc5` 读取分支；不删代码、不删 Arrow/Parquet 依赖。

结论：**不是“补 3 个 Mac 文件”，而是要完成 UI 重写 + 平台类型收口 + 数据路径收口 + 构建改造。**

---

## 2. 目标架构

```text
┌───────────────────────────────────────────────┐
│ 业务层（零平台依赖，保持原样）                  │
│ indicators/fiv_ts · chan · kline_agg · CYQ · DSL │
│ formula/host · backtest · ChartView 逻辑        │
└───────────────────────┬───────────────────────┘
                        │ 只依赖 plat 抽象
┌───────────────────────▼───────────────────────┐
│ 平台抽象层 src/platform/                       │
│ Types.h · IRenderBackend · IWindow · fs_util   │
└───┬───────────────────────┬───────────────────┘
    │                       │
┌───▼──────────┐     ┌──────▼──────────────────┐
│ Windows 后端 │     │ macOS 后端（本文新增）    │
│ Win32 + D2D  │     │ AppKit + Core Graphics   │
│ 保留不动     │     │ CoreText + ImageIO       │
└──────────────┘     └─────────────────────────┘
```

不变式：

1. `HWND` / `HMENU` / `D2D1_*` / `NSView*` / `NSMenu*` 不得出现在业务层。
2. 平台差异只能落在 `src/platform/mac/` 与少数 UI 实现文件中。
3. Windows 后端保留；不为 Mac 改造而破坏 Windows 构建。
4. Mac 端不引入 Qt、Skia、Metal；**Arrow/Parquet 依赖保留**，Windows 与 Mac 都编译。
5. **1 分钟按钮保留但默认置灰禁用**：当前 Mac 没有 1 分钟 K 线数据。原始数据最小粒度是 5 分钟 `.lc5`，15/30/60 分钟由 5 分钟合成；`.lc1` / Arrow 分钟归档代码全部保留，将来补数据后可启用。

---

## 3. 通达信数据目录（本机实际路径）

虚拟机共享目录当前可见：

```text
/Volumes/[C] Windows 11/new_tdx64/
```

关键子路径：

```text
/Volumes/[C] Windows 11/new_tdx64/vipdoc/sh/lday/*.day
/Volumes/[C] Windows 11/new_tdx64/vipdoc/sz/lday/*.day
/Volumes/[C] Windows 11/new_tdx64/vipdoc/bj/lday/*.day
/Volumes/[C] Windows 11/new_tdx64/vipdoc/sh/fzline/*.lc5
/Volumes/[C] Windows 11/new_tdx64/vipdoc/sz/fzline/*.lc5
/Volumes/[C] Windows 11/new_tdx64/vipdoc/bj/fzline/*.lc5
/Volumes/[C] Windows 11/new_tdx64/T0002/hq_cache/gbbq
/Volumes/[C] Windows 11/new_tdx64/T0002/hq_cache/shs.tnf
/Volumes/[C] Windows 11/new_tdx64/T0002/hq_cache/szs.tnf
/Volumes/[C] Windows 11/new_tdx64/T0002/hq_cache/bjs.tnf
```

2026-12-03 现场核对：

| 项 | 数量/大小 |
|---|---:|
| `vipdoc/sh/lday/*.day` | 4894 |
| `vipdoc/sz/lday/*.day` | 4421 |
| `vipdoc/bj/lday/*.day` | 362 |
| `gbbq` | 5.4 MB |
| `shs.tnf` | 10 MB |
| `szs.tnf` | 8.5 MB |
| `bjs.tnf` | 139 KB |
| `sh600000.day` | 40 KB |
| `vipdoc/sh/fzline/*.lc5` | 10000 个 |
| `vipdoc/sz/fzline/*.lc5` | 4387 个 |
| `vipdoc/bj/fzline/*.lc5` | 363 个 |
| `vipdoc/sz/minline/*.lc1` | 2000 个（默认不使用，代码保留） |

路径含空格和方括号。所有 shell 命令必须加引号；C++ 侧用 `std::filesystem::path`，Objective-C++ 侧用 `NSString`，禁止字符串手工拼 `\`。

### 3.1 默认探测顺序

`vipdoc_root` 按下面顺序确定：

1. 命令行 `--vipdoc`
2. 环境变量 `KLINE_VIPDOC`
3. 配置文件 `config.json`
4. 自动探测：`/Volumes/[C] Windows 11/new_tdx64/vipdoc`
5. 本地快照：`~/Library/Application Support/KLineEngine/tdx/vipdoc`
6. App 同目录 `vipdoc`

安装根目录由 `vipdoc_root` 去掉末级 `vipdoc` 得到，用于推导：

```text
<install_root>/T0002/hq_cache/gbbq
<install_root>/T0002/hq_cache/shs.tnf
<install_root>/T0002/hq_cache/szs.tnf
<install_root>/T0002/hq_cache/bjs.tnf
```

### 3.2 两种使用模式

**直接挂载模式（默认）**：VM 开机并共享目录后，Mac 直接读上述路径。优点是数据最新。

**快照模式（可选）**：盘后把必要文件同步到本地 App Support 目录，VM 关机也能看盘。最小同步集合：

```text
vipdoc/{sh,sz,bj}/lday/*.day
vipdoc/{sh,sz,bj}/fzline/*.lc5
T0002/hq_cache/gbbq
T0002/hq_cache/{shs,szs,bjs}.tnf
```

`.lc5` 必须同步：它是 Mac 端 5 分钟 K 线的原始数据源，15/30/60 分钟由它合成。`.lc1` 与 Parquet 分钟归档的读取代码全部保留，默认不同步/不启用；将来虚拟机补了 1 分钟数据或归档后，改配置即可启用，不需要再改代码。同步脚本默认不使用 `--delete`，避免误删 VM 侧数据。

当前虚拟机三市的 `fzline/*.lc5` 都齐全（sh 10000 / sz 4387 / bj 363），因此 Mac 端 5/15/30/60 分钟可覆盖沪深京三市。

### 3.3 配置文件

路径：

```text
~/Library/Application Support/KLineEngine/config.json
```

初版字段：

```json
{
  "vipdoc_root": "/Volumes/[C] Windows 11/new_tdx64/vipdoc",
  "database_dir": "~/Library/Application Support/KLineEngine/database",
  "formulas_dir": "~/Library/Application Support/KLineEngine/formulas",
  "last_code": "sh600000",
  "period": 5,
  "adjust_mode": 0,
  "minute_source": "lc5",
  "enable_1m": false
}
```

其他可写目录：

```text
~/Library/Application Support/KLineEngine/database/adjust_factors.json
~/Library/Application Support/KLineEngine/database/capital.bin
~/Library/Application Support/KLineEngine/database/sh000001_daily.csv
~/Library/Application Support/KLineEngine/formulas/*.txt
```

首次启动时从仓库 `database/`、`formulas/` 播种到 App Support 目录，之后只读用户目录。

---

## 4. P1：Mac 构建骨架与离屏渲染

### 目标

Mac 端能编译、能启动、能 `--dump` 出 PNG。先不考虑完整交互。

### 新增文件

```text
src/platform/mac/WindowCocoa.mm
src/platform/mac/RendererCoreGraphics.mm
src/platform/mac/FsPosix.mm
src/platform/mac/BackendFactoryMac.cpp
```

### 关键实现

**`RendererCoreGraphics.mm`**

- 实现 `plat::IRenderBackend` 全部 15 个原语。
- 窗口绘制：从 `NSView drawRect:` 取 `NSGraphicsContext.currentContext.CGContext`。
- 离屏绘制：`CGBitmapContextCreate`，像素格式用 `kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst`，对齐现有 BGRA 约定。
- 颜色：`plat::Color` 的 `{r,g,b,a}` 直接桥接 `CGColor`。
- 虚线：`CGContextSetLineDash`。
- 裁剪：`CGContextSaveGState` / `CGContextRestoreGState`。
- 文本：CoreText `CTLineDraw`；注意 D2D 使用左上原点，CoreText 使用左下原点，需做 Y 翻转与基线校准。
- PNG 导出：ImageIO `CGImageDestinationCreateWithURL`。
- Retina：视图坐标用逻辑点，后端内部按 `backingScaleFactor` 缩放；对外保持现有 float 坐标不变。

**`FsPosix.mm`**

- `std::filesystem` 做 `FileExists/DirExists/FileStat/ListFiles`。
- `GbkToWide` 用 `iconv` 完成 GBK → UTF-32。
- `PickFolder` 用 `NSOpenPanel`，只选目录。
- 所有路径参数统一 UTF-8 `std::string`。

**`BackendFactoryMac.cpp`**

- `CreateRenderBackend()` 返回 `RendererCoreGraphics`。
- `CreateAppWindow()` 返回 Cocoa 窗口实现。

### CMake 改造

```cmake
project(kline_engine LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 17)

if(APPLE)
  set(KLINE_PLATFORM_SOURCES
    src/platform/mac/WindowCocoa.mm
    src/platform/mac/RendererCoreGraphics.mm
    src/platform/mac/FsPosix.mm
    src/platform/mac/BackendFactoryMac.cpp)
  target_link_libraries(kline PRIVATE
    "-framework AppKit"
    "-framework Foundation"
    "-framework CoreGraphics"
    "-framework CoreText"
    "-framework ImageIO")
endif()
```

注意：`KLINE_COMMON_SOURCES` 中的 `min_line.cpp`、`min_cache.cpp`、`min_parquet.cpp` **继续保留在 Mac 构建中**。Arrow/Parquet 依赖也保留，但 Mac 上不使用 `brew install apache-arrow`（它会带入 LLVM 456MB、AWS SDK 113MB 等无关依赖），改用 `pyarrow` wheel 自带的头文件与 `libarrow/libparquet`：

```bash
python3 -m pip install --user pyarrow -i https://pypi.tuna.tsinghua.edu.cn/simple
```

CMake 通过 `python3 -c "import pyarrow; ..."` 获取 include/lib 路径并链接，不允许为了移植而删掉这些源文件或链接。

### 验收

```bash
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release
cmake --build build/mac -j8

./build/bin/kline \
  --code sh600000 \
  --period 5 \
  --dump out_mac.png \
  --vipdoc "/Volumes/[C] Windows 11/new_tdx64/vipdoc"
```

通过标准：

1. 无 Win32 头文件或符号参与 Mac 编译。
2. `--dump` 输出 PNG，K 线、网格、成交量、文字均可见。
3. 与 Windows 同参数 PNG 的几何像素一致，文字光栅化允许差异。
4. `--adjust`、`--adjustmode`、`--chan`、`--cyq` 参数在离屏模式下可用。
5. `--period 1`（5 分钟）能出图；`--period 0`（1 分钟）默认被拒绝并回落到日线，界面上该按钮存在但置灰不可点。补数据并打开 `enable_1m` 后，`--period 0` 应能走原有链路出图。

---

## 5. P2：数据层路径与编码收口

### 目标

Mac 端从虚拟机共享目录读出真实通达信数据，彻底去掉 `C:\` 和 `\` 路径拼接。

### 修改文件

```text
src/data/TdxDayLoader.cpp/.h
src/data/SymbolIndex.cpp/.h
src/data/CapitalStore.cpp/.h
src/data/lc5_line.cpp/.h          # 新增：5 分钟 .lc5 解析
src/data/min_cache.cpp/.h         # 改为以 5 分钟为最小粒度
src/data/AdjustFactorStore.cpp/.h
src/formula/FormulaManager.cpp/.h
src/app/main.cpp
src/app/AppState.cpp/.h
src/ui/InputController.cpp
```

### 具体动作

1. 新增 `plat::Path::Join(std::initializer_list<std::string>)`，统一用 `/` 生成路径。
2. `TdxDayLoader::DetectVipdocRoot()` 按 §3.1 顺序探测，默认命中 `/Volumes/[C] Windows 11/new_tdx64/vipdoc`。
3. `TdxDayLoader::LoadByCode()` 改为：
   - `<vipdoc>/sh/lday/sh600000.day`
   - 兼容 `<vipdoc>/sh/sh600000.day`
4. `SymbolIndex` 从 `vipdoc_root` 反推 `<install_root>/T0002/hq_cache/`，读取 `shs/szs/bjs.tnf`，GBK 名称用 `iconv` 转码。
5. `CapitalStore::GbbqPathFromVipdoc()` 改为从 `vipdoc_root` 反推 `gbbq`，不再假设 Windows 盘符。
6. 新增 `lc5_line.cpp`：读取 `<vipdoc>/<mkt>/fzline/<code>.lc5`，按通达信 5 分钟记录格式解析；样本 `sz000001.lc5` 为 823296 字节 = 25728 × 32 字节。
7. `min_cache.cpp` 保留原有 `archive_root`、Parquet 与 `.lc1` 分支；新增 5 分钟为默认最小粒度，向上合成 15/30/60 分钟。数据源按 `minute_source` 配置切换，未来补数据无需删改代码。
8. `adjust_factors.json`、`capital.bin`、公式文件的默认目录改为 App Support，不再依赖 exe 同目录。
9. `AppState::GetExeDir()` Mac 实现改为返回 App Support 目录；需要资源目录时另加 `GetResourceDir()`。
10. `main.cpp` 的 `GetCommandLineW` 解析改为 `argc/argv`；UTF-8 路径原样传入。
11. `MessageBoxA/W` 改为平台弹窗抽象，P2 可先用 `fprintf(stderr, ...)`，P3 换 `NSAlert`。

### 验收

1. `sh600000` 日线数量与 Windows 一致。
2. `sh000001` 被识别为指数，复权模式强制为 0。
3. 键盘精灵能列出 `shs.tnf` 中的中文名称和拼音缩写。
4. HSL/筹码能找到 `gbbq` 派生的 `capital.bin`。
5. `--code sz000001 --period 1` 能从 `.lc5` 读出 5 分钟线，`--period 2/3/4` 能合成 15/30/60 分钟线。
6. 全部源码中不再出现 `C:\\new_tdx`、`C:/new_tdx`、`"\\\\"` 路径拼接。

---

## 6. P3：输入、菜单与窗口事件

### 目标

用 AppKit 事件替换 `WM_*`，用 `NSMenu` 替换 `HMENU`，同时把 `AppState` 里的平台句柄清掉。

### 新增文件

```text
src/platform/mac/MenuCocoa.mm
src/ui/UiEvent.h
```

### 修改文件

```text
src/ui/InputController.cpp/.h
src/ui/AppMenu.cpp/.h
src/features/IndicatorManager.cpp/.h
src/app/AppState.h
src/app/main.cpp
```

### 事件映射

| Win32 | AppKit |
|---|---|
| `WM_SIZE` | `NSWindowDelegate windowDidResize:` |
| `WM_PAINT` | `NSView drawRect:` / `setNeedsDisplay` |
| `WM_CHAR` | `NSEvent keyDown` + `characters` |
| `WM_KEYDOWN` | `NSEvent keyDown` + `keyCode` |
| `WM_MOUSEWHEEL` | `NSEvent scrollWheel` |
| `WM_LBUTTONDOWN/UP` | `mouseDown:` / `mouseUp:` |
| `WM_LBUTTONDBLCLK` | `NSEvent clickCount == 2` |
| `WM_MOUSEMOVE` | `mouseMoved:` + `NSTrackingArea` |
| `WM_SETCURSOR` | `NSCursor` |
| `WM_COMMAND` | `NSMenuItem.action` |
| `WM_DESTROY` | `windowWillClose:` |

### 关键设计

1. 定义 `ui::UiEvent`，只保留归一化字段：类型、坐标、按键、修饰键、滚轮增量、命令 ID。
2. `InputController::HandleEvent(const ui::UiEvent&)` 替代 `HandleMessage(HWND, UINT, WPARAM, LPARAM)`。
3. 删除 `plat::Event::raw_msg/raw_wp/raw_lp/native_hwnd` 的上层使用。
4. `AppState` 中 `HWND hwnd`、`HMENU menu` 改为不透明句柄或接口指针：
   - 窗口句柄：`plat::WindowHandle`
   - 菜单句柄：`std::unique_ptr<ui::IMenu>`，Mac 实现持有 `NSMenu*`
5. `AppMenu` 的指标三级菜单、已显示指标菜单、右键指标菜单全部用 `NSMenu` 重建。
6. 指标勾选状态通过 `NSMenuItem.state = NSControlStateValueOn/Off` 同步。

### 验收

- 鼠标悬停显示十字线。
- 滚轮缩放、右键框选缩放、价格轴拖动垂直缩放。
- 双击价格轴复位。
- 周期按钮保留 1 分钟标签但置灰不可点；可切换 5/15/30/60 分钟及日/周/月/季/年。
- 指标菜单勾选/取消与画面同步。
- 键盘精灵输入中文/拼音/代码均可用。

---

## 7. P4：公式管理器原生化

### 目标

把 `src/formula/FormulaManager.cpp` 里的 Win32 对话框改为 AppKit 控件，保留公式 DSL 和文件存储逻辑。

### 新增文件

```text
src/ui/mac/FormulaDialogsCocoa.mm
src/ui/FormulaDialogs.h
```

### 控件映射

| Win32 控件 | AppKit 控件 |
|---|---|
| `STATIC` | `NSTextField`（只读） |
| `EDIT` | `NSTextField` / `NSScrollView + NSTextView` |
| `BUTTON` | `NSButton` |
| `COMBOBOX` | `NSPopUpButton` |
| `LISTBOX` | `NSTableView` |
| 分组框 | `NSBox` |
| `MessageBox` | `NSAlert` |
| 自绘卡片按钮 | `NSView` 子类 + Core Graphics |

### 要保留的功能

1. 新建 / 修改 / 删除 / 应用公式。
2. 技术公式与条件选股公式类型切换。
3. 主图叠加 / 副图放置。
4. 4 个参数名、最小值、最大值、默认值。
5. 公式内容编辑与测试。
6. 插入函数选择器。
7. 公式解析错误提示。
8. 公式保存到 `~/Library/Application Support/KLineEngine/formulas/`。

### 边界

- 不改 `src/formula/dsl/` 任何代码。
- 不改公式文件格式。
- 不改用户公式解析与求值路径。

### 验收

- 新建一个含跨公式引用的公式，保存后能在图表中应用。
- 测试公式按钮输出与 Windows 一致。
- 删除公式后重启不再出现。
- 中文公式名和中文源码无乱码。

---

## 8. P5：1 分钟按钮置灰，保留全部分钟代码与依赖

### 目标

Mac 端当前没有 1 分钟 K 线数据，因此**界面上的“1分钟”按钮保留，但默认置灰不可点**。这不是删除功能：所有现有分钟代码、`.lc1` 解析、Arrow/Parquet 归档读取代码全部保留，将来补了数据改配置即可启用。

原始数据最小粒度是 **5 分钟 `.lc5`**；5/15/30/60 分钟功能保留，其中 15/30/60 由 5 分钟合成。

### 周期索引

当前代码实际索引（`AppState::kPeriodLabels`）保持不变：

```text
0 = 1分钟   ← 按钮保留，默认置灰
1 = 5分钟   ← 可用
2 = 15分钟  ← 可用
3 = 30分钟  ← 可用
4 = 1小时   ← 可用
5 = 日线    ← 可用
6 = 周线    ← 可用
7 = 月线    ← 可用
8 = 季线    ← 可用
9 = 年线    ← 可用
```

不做索引平移。运行时根据 `enable_1m` 与数据源探测结果设置按钮 `enabled` 状态。

### 全部保留的构建模块

```text
src/data/min_line.cpp      # .lc1 解析，保留
src/data/min_cache.cpp     # 缓存与周期合成，保留并扩展 5 分钟源
src/data/min_parquet.cpp   # Arrow/Parquet 归档读取，保留
src/data/lc5_line.cpp      # 新增：5 分钟 .lc5 解析
```

Mac 构建保留 Arrow/Parquet 链接；不再有“Mac 端不链接 Arrow/Parquet”的做法。

### 具体动作

1. `AppState::kPeriodLabels[0]` 继续生成按钮；`NSMenuItem`/ toolbar item 的 `enabled` 绑定 `config.enable_1m`。
2. `enable_1m = false` 时：
   - 1 分钟按钮置灰；
   - `IndicatorManager::ReloadPeriod()` 拒绝 `period_index == 0` 并回落到日线（索引 5）；
   - 不读取 `.lc1`，不访问 Parquet 归档。
3. `enable_1m = true` 且探测到 `.lc1` 或分钟归档时：
   - 1 分钟按钮可点；
   - 走原有 `.lc1` / Arrow 链路，行为与 Windows 一致。
4. `minute_source = "lc5"` 时，5 分钟直接读 `.lc5`；15/30/60 由 5 分钟合成。
5. `minute_source = "lc1"` 时，沿用现有 1 分钟合成 5/15/30/60 的链路。
6. 自动聚合最细一级随 `minute_source` 变化：
   - `lc5`：最细到 5 分钟；
   - `lc1`：最细到 1 分钟。
7. 缠论继续支持所有可用分钟周期，缓存判据沿用现有逻辑。
8. 若某标的缺少当前 `minute_source` 对应的数据，切换周期时明确提示“无分钟数据”，不得用假数据兜底。

### 验收

- 1 分钟按钮**存在但置灰不可点**，不是隐藏。
- `--period 0` 在默认配置下回落到日线；设置 `enable_1m = true` 且补数据后能出 1 分钟图。
- `--period 1` 从 `.lc5` 读出 5 分钟线；`--period 2/3/4` 合成 15/30/60 分钟线。
- Mac 构建日志中保留 Arrow/Parquet 目标。
- `src/data/min_line.cpp`、`min_cache.cpp`、`min_parquet.cpp` 均参与 Mac 编译。
- 5/15/30/60 分钟周期聚合结果与 Windows 对拍 JSON 一致。
- 日→周/月/季/年聚合结果与 Windows 对拍 JSON 一致。

---

## 9. P6：回测接入、验证与打包

### 9.1 回测接入

`src/backtest/` 是纯 C++，`Run()`/`RunWeights()` 不改。分两步：

1. **CLI 阶段**
   - 增加 `--backtest <signal-file>` 或 `--backtest-dsl <formula>`。
   - 输入当前周期数据：5/15/30/60 分钟、日线，或日线聚合后的周/月/季/年线。
   - 输出逐 bar 净值与绩效表。
2. **UI 阶段**
   - 在 `NSWindow` 增加回测面板或副图。
   - 信号来自现有指标/DSL。
   - 净值曲线画成副图。
   - 指标显示：年化收益、夏普、最大回撤、Calmar、胜率、盈亏比、手续费、回合数。

推荐实盘口径：**不复权真实价 + 后复权因子调仓 + 整数手**。

### 9.2 数值验证

| 项目 | 方法 | 通过标准 |
|---|---|---|
| 缠论 | `src/chan_test/cmp.py` | 与 golden JSON 逐值一致 |
| 周期聚合 | `cmp_agg.py` | 与 golden JSON 逐值一致 |
| 筹码 | CYQ 样本对拍 | 与 Windows 结果一致 |
| 指标 | fiv_ts 参考 CSV | 零超差或在既有误差范围内 |
| 回测 | `test_backtest.cpp` | 全部断言 PASS |

### 9.3 渲染验证

- 同数据、同参数、同尺寸，`--dump` PNG 做几何像素比对。
- 重点检查：K 线位置、网格、文字区域、MACD/CYQ/缠论标注、Retina 2x。
- 文字光栅化差异可接受，但不得出现空白、重叠、错位。

### 9.4 交互验证清单

- 启动默认 `sh600000` 日线。
- 键盘精灵切换到 `sz000001`。
- 周期切到 5/15/30/60 分钟、周线、月线；确认 1 分钟按钮存在但置灰不可点。
- 复权切换前复权 / 后复权 / 不复权。
- 指标菜单叠加 MACD、KDJ。
- 公式管理器新建并应用公式。
- 滚轮缩放、右键框选、价格轴拖动。
- 导出 PNG。
- 数据源设置指向另一个共享目录后重新加载。

### 9.5 打包

```bash
cmake --build build/mac --config Release
macdeployqt build/bin/kline.app
```

产物：

```text
build/bin/kline.app
```

目标是不依赖 Homebrew、Qt 或任何第三方动态库，只依赖 macOS 系统框架。

---

## 10. 风险与应对

| 风险 | 说明 | 应对 |
|---|---|---|
| 共享目录不稳定 | VM 关机或 VMware 共享未启用时路径失效 | 配置文件 + 快照模式兜底；启动时明确报错 |
| 路径含空格和方括号 | 命令行和脚本容易漏引号 | 全路径用 `std::filesystem::path` / `NSString` |
| `wchar_t` 宽度差异 | Windows UTF-16，Mac UTF-32 | UI 文本用 `std::wstring`，文件/CLI 路径统一 UTF-8 |
| CoreText 基线不一致 | D2D 左上原点，CoreText 左下原点 | 显式 Y 翻转，做文字专项截图 |
| 公式管理器工作量大 | 对话框控件需逐个重写 | 先完成主流程，自绘卡片后置 |
| 分钟数据源切换 | 当前只有 `.lc5` 齐全，`.lc1`/Parquet 归档不齐 | 默认走 `lc5`；保留 `.lc1`/Arrow 代码，补数据后改 `enable_1m` 即可启用 |
| 业务层被平台类型污染 | 历史遗留 `HWND/HMENU` 扩散 | 用不透明句柄替换，编译期禁止平台头进入业务层 |

---

## 11. 完成定义

满足以下条件才算 Mac 移植完成：

1. `build/mac` 可在 Apple Silicon Mac 上从零构建。
2. 运行时不依赖 Windows、Qt；**Arrow/Parquet 依赖保留**并参与 Mac 构建。
3. 默认读取 `/Volumes/[C] Windows 11/new_tdx64/vipdoc`，包括 `lday/*.day` 与 `fzline/*.lc5`；`.lc1`/Parquet 代码保留。
4. 5/15/30/60 分钟及日/周/月/季/年 K 线可正常显示、缩放、切换复权；1 分钟按钮存在但默认置灰，补数据后可启用。
5. 指标、缠论、CYQ、公式、键盘精灵可用。
6. 回测核心跑通且有绩效输出。
7. 数值对拍与 PNG 几何对拍通过。
8. 可产出独立 `kline.app`。

---

## 12. 当前实施进度（2026-12-03）

P1 骨架已落地并通过离屏验证：

- CMake 新增 `APPLE` 分支，启用 `OBJCXX` + AppKit/CoreGraphics/CoreText/ImageIO。
- 新增 `src/platform/mac/`：`WindowCocoa.mm`、`RendererCoreGraphics.mm`、`FsPosix.mm`、`BackendFactoryMac.cpp`。
- 新增 Mac 专用数据/UI 版本：`TdxDayLoaderMac.cpp`、`SymbolIndexMac.cpp`、`CapitalStoreMac.cpp`、`InputControllerMac.cpp`、`AppMenuMac.cpp`、`FormulaManagerMac.cpp`。
- `min_line.cpp` / `min_cache.cpp` / `min_parquet.cpp` 全部保留并参与 Mac 构建；Arrow/Parquet 通过 pyarrow wheel 链接。
- 新增 `lc5_line.cpp`：默认读取 `vipdoc/<mkt>/fzline/<code>.lc5`，5 分钟直接出图，15/30/60 由 5 分钟合成。
- `1分钟` 按钮保留但 Mac 默认置灰；`--period 0` 回落日线。
- 已用真实数据验证：
  - `sh600000 --period 5` 日线出图
  - `sz000001 --period 1` 5 分钟出图
  - `sz000001 --period 2/3/4` 15/30/60 分钟出图

构建命令：

```bash
python3 -m pip install --user pyarrow -i https://pypi.tuna.tsinghua.edu.cn/simple
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release
cmake --build build/mac -j8
```

运行示例：

```bash
./build/bin/kline \
  --code sh600000 \
  --period 5 \
  --dump /tmp/mac_day.png \
  --vipdoc "/Volumes/[C] Windows 11/new_tdx64/vipdoc"
```

---

## 13. P3 / P4 实施结果（2026-12-03）

### P3 菜单与输入

- `src/ui/mac/AppMenuMac.mm`：用 `NSMenu` 实现主菜单（数据 / 指标三级目录 / 已显示指标(N) / AI模型 / 公式），
  指标项按 `indicator_manager::IsActive` 打勾，菜单动作统一转 `input_controller::HandleMenuCommand(id)`。
- `src/ui/mac/InputControllerMac.cpp`：完成归一化事件处理——
  工具栏点击（周期 / 复权）、滚轮（普通=时间轴缩放，Ctrl=价格轴缩放）、左键平移、
  价格轴竖向拖动缩放、双击复位量程、参数面板（关闭 / 拖动 / 布尔 / 枚举 / 数值）、
  键盘（↑↓ 缩放、←→ 移动光标、Esc、Enter）、键盘精灵（字符 / 上下选择 / 回车确认）。
- 新增平台抽象：`plat::InvalidateWindow` / `plat::SetWindowTitle` / `plat::ShowAlert` / `plat::PickChoice`。

### P4 公式

- `src/formula/mac/FormulaManagerMac.mm`：公式库读写（`#TYPE/#NAME/#PLACE/#DESC/#PARAM` + 源码，与 Windows 同一格式）、
  应用到图表、键盘精灵按名查询与调用。
- 公式管理器：原生 `NSPanel` + `NSTableView` 列表 + 新建 / 修改 / 删除 / 应用 / 关闭按钮。
- 公式编辑器：原生 `NSPanel`（名称 / 类型 / 画线方法 / 描述 / 4 组参数表 / 源码编辑区 / 测试公式 / 确定 / 取消）。

### 数据层补全

- `SymbolIndexMac.cpp`：真实读取通达信 `T0002/hq_cache/{shs,szs,bjs}.tnf`（GBK 名 + 拼音缩写），实测载入 9509 条。
- `CapitalStore.cpp` 改为跨平台（`std::filesystem` 替代 `MoveFileExA`/`CreateDirectoryA`），Mac 与 Windows 共用同一实现；
  实测从 `gbbq` 重建主包 5685 只 / 133402 条，并落盘 `database/capital.bin`。

### 已知问题与修复记录

- 公式编辑器早期用 `NSAlert` + accessory view，`[NSTextField labelWithString:]` 被再次 `release`
  导致退出时 `NSInternalInconsistencyException`（super view 仍持有已释放子视图）。
  修复方式：autorrelease 的控件不再手动 release；管理器/编辑器改为自建 `NSPanel` 并统一在关闭后释放。
- 自动化冒烟开关：`--ui-smoke`（打开公式管理器后自动关闭）、`--ui-smoke-editor`（打开公式编辑器后自动关闭），
  配合环境变量 `KLINE_UI_SMOKE=1`、`KLINE_UI_SMOKE_EDITOR=1`、`KLINE_UI_SMOKE_DELAY=<秒>`，
  用于无人值守地验证 UI 生命周期不崩溃。
