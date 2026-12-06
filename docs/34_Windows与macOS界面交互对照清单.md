# Windows 与 macOS 界面交互对照清单

> 目的：把 Windows 端（基准实现）与 macOS 端（AppKit 移植）的**界面交互入口逐条对账**，
> 明确哪些已实现、哪些行为不一致、哪些完全缺失。
>
> 对照方法：直接枚举源码入口（`WM_*` 消息分支、菜单 ID、控件分支），不凭印象。
> 所有结论都可回溯到具体文件与行号。

---

## 0. 基准与对照文件

| 层 | Windows | macOS | 是否共享 |
|---|---|---|---|
| 输入事件 | `src/ui/InputController.cpp`（878 行） | `src/ui/mac/InputControllerMac.cpp`（698 行） | 否，两份独立实现 |
| 菜单 | `src/ui/AppMenu.cpp` | `src/ui/mac/AppMenuMac.mm` | 否 |
| 窗口 | `src/platform/win/WindowWin32.cpp` | `src/platform/mac/WindowCocoa.mm` | 否 |
| 键盘精灵 | `src/ui/KeyboardWizard.cpp` | 同左 | **是**（完全共用） |
| 绘图 | `src/render/Painter.cpp` | 同左 | **是** |
| 参数面板布局 | `src/render/Painter.cpp` | 同左 | **是** |
| 指标/参数逻辑 | `src/features/IndicatorManager.cpp` | 同左 | **是** |
| 公式管理器/编辑器 | `src/formula/FormulaManager.cpp` | `src/formula/mac/FormulaManagerMac.mm` | 否 |

**关键前提**：凡是标注"共享"的层，两端行为天然一致；差异只可能出现在
`InputController*`、`AppMenu*`、`Window*`、`FormulaManager*` 这四对文件里。

---

## 1. Windows 端交互入口全枚举

### 1.1 窗口消息（`InputController.cpp::HandleMessage`）

| 消息 | 行为 |
|---|---|
| `WM_SIZE` | 取客户区尺寸 → `Resize` → 保持「可见根数 + 右边缘锚点」重排 → `RecalcPriceRange` |
| `WM_ERASEBKGND` | 返回 1（禁止系统擦背景，防闪烁） |
| `WM_CHAR` | 参数输入框编辑态（数字/小数点/退格，即时生效）；否则交给键盘精灵 |
| `WM_KEYDOWN` | 参数编辑态：回车提交 / Esc 回滚或关面板；键盘精灵态：↑↓选、Esc 关；面板态：Esc 关；视图态：↑↓缩放、←→ 移光标并边缘滚动 |
| `WM_MOUSEWHEEL` | Ctrl+滚轮 = 垂直缩放（副图 Y 轴 / 主图价格轴）；普通滚轮 = 水平缩放（锚定光标所在 K 线） |
| `WM_LBUTTONDOWN` | 结束参数编辑 → 工具栏（周期/复权）→ 主图价格轴拖动 → 副图分隔条拖动 → 副图价格轴拖动 → 参数面板（关闭/拖动把手/控件/列表增删/−+微调）→ 图表平移 |
| `WM_LBUTTONUP` | 依次结束面板拖动 / 价格轴缩放 / 分隔条拖动 / 副图缩放 / 平移 |
| `WM_LBUTTONDBLCLK` | 双击主图价格轴复位自动量程；双击副图价格轴复位该副图 |
| `WM_RBUTTONDOWN` | 记录框选起点 |
| `WM_RBUTTONUP` | 位移 >8px → 框选缩放；否则 → 命中指标弹上下文菜单 |
| `WM_MOUSEMOVE` | 面板拖动 / 分隔条 / 副图缩放 / 主图缩放 / 框选 / 平移 / 十字光标（含 `cursor_index` 同步 + 筹码重采样） |
| `WM_SETCURSOR` | 悬停右侧价格轴条带且在 pane 内 → `IDC_SIZENS` 竖向缩放光标 |
| `WM_PAINT` | `Begin → DrawChart → End` |
| `WM_COMMAND` | 菜单命令（见 1.2） |
| `WM_DESTROY` | `FlushIfDirty()` → `PostQuitMessage` |

### 1.2 菜单命令 ID

| ID | 行为 |
|---|---|
| `kIdIndicatorBase + n` | 切换指标；由未激活变激活时顺带聚焦它的参数面板 |
| `kIdReloadData` | 选通达信目录 → 校验 → `SwitchSymbol`；无数据回退 CSV；都失败弹提示 |
| `kIdModifyParam` | 用户公式 → 打开公式编辑器；指标 → `ActivateIndicator` |
| `kIdDeleteIndicator` | 用户公式 → 从图上移除；指标 → `DeactivateIndicator` |
| `kIdFormulaManager` | 打开公式管理器 |
| `kIdExportPng` | 离屏渲染写 `<exe>/export.png`，失败弹提示 |

### 1.3 菜单栏结构

```
数据         → 通达信数据源 / 导出PNG
指标         → 分类 → 组 → 指标（三级，带勾选）
已显示指标(N) → 只读列表
AI模型       → 占位（敬请期待）
公式         → 公式管理器...
```

### 1.4 右键上下文菜单

顶部禁用标题（指标名 + 当前参数，或「公式名（用户公式） p1=20 ...」）→ 分隔线 →
`修改指标参数` / `删除指标`。

---

## 2. 逐条对照结果

图例：✅ 已对齐　⚠️ 行为不一致　❌ 缺失

### 2.1 输入层（`InputControllerMac.cpp`）

| # | Windows 入口 | macOS 现状 | 状态 |
|---|---|---|---|
| 1 | `WM_SIZE` | `plat::Event::Resize`（`windowDidResize`）+ 启动时 `GetContentSize` 首帧布局 | ✅ |
| 2 | `WM_CHAR` | `Event::Char`，含 0x7F→0x08 退格映射 | ✅ |
| 3 | `WM_KEYDOWN` | `Event::KeyDown`，键码映射 36/53/123-126 | ✅ |
| 4 | `WM_MOUSEWHEEL` Ctrl 垂直缩放 | `Event::MouseWheel` + `e.ctrl`，副图/主图分支齐全 | ✅ |
| 5 | 普通滚轮水平缩放 | 同上 | ✅ |
| 6 | 工具栏周期/复权 | `HandleToolbarClick` | ✅ |
| 7 | 主图价格轴拖动缩放 | `vzoom_dragging` | ✅ |
| 8 | 副图分隔条拖动 | `resizing` / `resize_index` | ✅ |
| 9 | 副图价格轴拖动缩放 | `sub_vzoom_dragging` | ✅ |
| 10 | 参数面板：关闭按钮 | `HandleParamPanelClick` | ✅ |
| 11 | 参数面板：标题栏拖动 | 同上 | ✅ |
| 12 | 参数面板：Bool 切换 / Enum 弹层 / 数值编辑 | 同上 | ✅ |
| 13 | 参数面板：列表项删除 `has_del` | 同上 | ✅ |
| 14 | 参数面板：列表项追加 `has_add` | 同上 | ✅ |
| 15 | 参数面板：`−/+` 微调 | 同上 | ✅ |
| 16 | 图表左键平移 | `state.dragging` | ✅ |
| 17 | 双击主图价格轴复位 | `Event::MouseDblClk` | ✅ |
| 18 | 双击副图价格轴复位 | 同上 | ✅ |
| 19 | 右键框选缩放（>8px） | `MouseUp` + `button==1` | ✅ |
| 20 | 右键短按弹指标菜单 | 同上 + `HitTestIndicator` | ✅ |
| 21 | 十字光标跟随鼠标（`WM_MOUSEMOVE`） | `mouseMoved:` → `Event::MouseMove` | ⚠️ **原缺 `acceptsMouseMovedEvents`，本轮已修** |
| 22 | `WM_SETCURSOR` 价格轴竖向光标 | `mouseMoved:` 里直接 `[NSCursor set]` | ⚠️ 缺「是否在 pane 内」判断（更宽），本轮随 21 一并修好触发条件 |
| 23 | `WM_PAINT` | `drawRect:` 直绘（`SetRenderCallback`） | ✅ |
| 24 | `WM_COMMAND` | `HandleMenuCommand` | ✅ |
| 25 | `WM_DESTROY` | `Event::Close` → `FlushIfDirty` + `renderer().Shutdown()` | ⚠️ **原不退出应用，本轮已修** |

### 2.2 菜单层（`AppMenuMac.mm`）

| # | 项 | 状态 |
|---|---|---|
| 26 | 数据 / 指标（三级 + 勾选）/ 已显示指标(N) / AI模型 / 公式 | ✅ 结构完全一致 |
| 27 | 右键上下文菜单（标题 + 参数 / 修改 / 删除） | ✅ |
| 28 | 用户公式右键标题格式 `名称（用户公式） p1=20` | ✅ |
| 29 | 菜单项键盘快捷键（如 Cmd+E 导出） | ❌ **两端都没有**（Windows 也没设，不算移植缺项） |

### 2.3 窗口层（`WindowCocoa.mm`）

| # | 项 | 状态 |
|---|---|---|
| 30 | 窗口尺寸默认铺满屏幕可用区 | ✅ Mac 特有改进 |
| 31 | 最小尺寸限制 | ✅ 1024×640 |
| 32 | 视图接受第一响应者（方向键可达） | ✅ `acceptFirstResponder` + `initialFirstResponder` |
| 33 | 鼠标移动事件派发 | ❌ **原缺 `window.acceptsMouseMovedEvents`，本轮已修** |
| 34 | 跟踪区随窗口 resize 更新 | ❌ **原用固定 frame 且无 `updateTrackingAreas`，本轮已修（改 `NSTrackingInVisibleRect`）** |
| 35 | 关最后一个窗口退出进程 | ❌ **原不退出（进程挂在后台），本轮已修** |
| 36 | Cmd+Q 退出前冲刷股本库 | ❌ **原不落盘，本轮已修（`applicationWillTerminate`）** |
| 37 | Retina 缩放比（2x 位图 + CTM） | ✅ |
| 38 | 首帧布局（无 `WM_SIZE` 等价物） | ✅ `GetContentSize` + 主动首帧 |
| 39 | 窗口标题 `标的 名称 数据源` | ✅ `UpdateWindowTitle`（共享） |

### 2.4 公式管理器 / 编辑器（`FormulaManagerMac.mm`）

| # | 项 | 状态 |
|---|---|---|
| 40 | 类型切换（技术指标 / 条件选股） | ✅ |
| 41 | 列表（`NSTableView`，双击应用） | ✅ |
| 42 | 应用 / 修改 / 删除 / 新建 / 关闭 | ✅ |
| 43 | 编辑器：名称 / 类型 / 画线方法 / 描述 / 参数组 / 源码 | ✅ |
| 44 | 编辑器：测试公式 / 确定 / 取消 | ✅ |
| 45 | 条件选股公式的「请在选股器中使用」拦截 | ⚠️ 未核对到文案，行为待确认 |

### 2.5 滚轮手感

| # | 项 | 状态 |
|---|---|---|
| 46 | 鼠标一格 ≈ 15% 缩放 | ✅（`pow(1.15, 1)`） |
| 47 | 触控板一次滑动 | ❌ **原每个事件都 ×1.15，一次滑动瞬间缩到极限；本轮改为按像素归一化的连续缩放** |

---

## 3. 第二轮对齐（逐行复核补充）

第一轮修掉 5 项后，又按 Windows 源码逐行复核了一遍 `WM_KEYDOWN` / `WM_MOUSEMOVE` /
`Manager*` 四个操作，补上 6 处**行为差异**（不是"没实现"，而是"实现了但语义不同"，
这类比缺失更难发现，因为功能看起来是好的）：

| # | 差异 | Windows 行为 | Mac 原行为 | 影响 |
|---|---|---|---|---|
| 1 | 参数输入框按方向键 | `break` 跳出 switch，方向键不动图 | 继续走到视图态 | **输入参数时按方向键，K 线图被缩放** |
| 2 | 无光标时按 → 的起点 | `FirstVisibleIndex` | `LastVisibleIndex` | 从最右端开始，行为不一致 |
| 3 | 键盘精灵回车 | `WM_CHAR '\r'` → `HandleCommandChar` | `KeyDown(36)` 单独处理 | 与 Windows 路径不同（结果相同） |
| 4 | 按键派发顺序 | `WM_KEYDOWN` → `TranslateMessage` → `WM_CHAR` | 先 Char 后 KeyDown | 分支优先级颠倒 |
| 5 | 悬停光标判定 | 价格轴条带 **且** 在 pane 内 | 只判 x | 时间轴/工具栏右侧也显示缩放光标 |
| 6 | `WM_MOUSEMOVE` 分支顺序 | 面板→分隔条→副图缩放→主图缩放→框选/平移/光标 | 框选排最前 | 状态互斥时无影响，但对齐后无隐患 |

**公式管理器**也补齐了 Windows 的四个操作语义：

| 操作 | 补上的行为 |
|---|---|
| 应用 | 未选公式 → 提示；条件选股 → 「请在选股器中使用」拦截；成功 → 「已应用：“名”」提示；**不自动关闭管理器窗口**（原来 Mac 会 `stopModal` 关窗） |
| 修改 | 未选公式 → 提示；只在编辑器确认后才刷新列表 |
| 删除 | 未选公式 → 提示；**确认框**「确定删除公式 “名” ？」；失败 → 提示 |
| 新建 | 名称/源码留空（原来 Mac 预填了「新公式」和一段 MA 源码） |

为此新增 `plat::Confirm`（Windows `MB_YESNO` 的等价物，两端按钮文案都是「是 / 否」）。

---

## 3b. 第一轮修复清单（5 项）

| 项 | 根因 | 修法 |
|---|---|---|
| 十字光标不跟随鼠标 | `window.acceptsMouseMovedEvents` 未设，`NSTrackingMouseMoved` 不派发 | `Create` 里设 `YES` |
| 窗口放大后鼠标事件失效 | 跟踪区用初始 `frame`，resize 后不覆盖新区域，也没实现 `updateTrackingAreas` | 改用 `NSTrackingInVisibleRect`（rect 自动跟随）+ 实现 `updateTrackingAreas` |
| 关窗后进程不退出 | 未设 `applicationShouldTerminateAfterLastWindowClosed` | 加 `KLineAppDelegate` 返回 `YES` |
| Cmd+Q 丢股本库脏数据 | Cmd+Q 不走 `windowShouldClose` | `applicationWillTerminate` 里 `FlushIfDirty()` |
| 触控板缩放过于灵敏 | `e.wheel = deltaY/120` 但消费端只看符号，一次滑动几十个事件 → `1.15^N` | 视图层按 `hasPreciseScrollingDeltas` 归一化成「格数」，消费端改 `pow(1.15, wheel)` |
| 死代码 | 严格按 Windows 重写右键后，`g_right_action_pending` / `g_right_menu_open` / `g_right_done_at` 已无引用 | 删除 |

---

## 4. 仍未实现 / 待确认

| 优先级 | 项 | 说明 |
|---|---|---|
| 待确认 | 条件选股公式的选股器拦截文案 | 需读 Windows `FormulaManager.cpp:1153` 附近与 Mac 对应分支 |
| 待确认 | 右键拖动时是否更新十字光标 | Windows 的 `WM_MOUSEMOVE` 统一更新；Mac 的 `rightMouseDragged` 只更新框选终点，不更新十字光标（影响很小） |
| 低 | 窗口菜单（最小化 Cmd+M / 缩放） | 当前只有「退出」，AppKit 的标准窗口命令没有入口 |
| 低 | `mouseDragged` 复用 `mouseMoved` | 拖动时会多跑一次悬停光标切换逻辑（无害，但语义不干净） |
| 低 | `ShowIndicatorContextMenu` 在 `window == nil` 时 `NSMenu` 泄漏 | 早退前未 `release` |

---

## 5. macOS 端专属验证开关

全部 headless 可跑，不需要真实鼠标，也不会弹窗：

| 开关 | 验证内容 |
|---|---|
| `--probe-repaint` | 「功能层请求重绘」和「系统主动重绘」两条链路是否真的出帧 |
| `--probe-window` | app delegate / 关窗退出 / `acceptsMouseMovedEvents` / 跟踪区 + `InVisibleRect` |
| `--probe-ctm` | AppKit 视图上下文 CTM 方向（y 向上还是向下） |
| `--verify-direct 1280` | 直绘 / 离屏 / 真实视图三条渲染路径逐字节像素等价 |
| `--bench-direct` | 旧路径（离屏→CGImage→全屏贴图）与新路径（直绘）的每帧耗时对比 |
| `--ui-auto-close 2000` | 2 秒后关窗，验证进程是否随之退出 |
| `--ui-auto-switch sh000001 --ui-auto-switch-delay 5000` | 运行时切股，配合截图验证 GUI 刷新 |
| `--keys <串> [--keys-no-enter]` | 回放按键路径；`--keys-no-enter` 保留精灵面板用于截图 |
| `--simperiod-click` | 合成工具栏点击，验证周期按钮走过完整 `ReloadPeriod` |

**校验探针有判别力的做法**：把 bug 代码装回去（变异），探针必须 FAIL。
`--probe-repaint` 与 `--probe-window` 都做过变异测试：

```
probe-repaint  bug 版本：出帧=0 / 出帧=0  => FAIL   |  修复版：1 / 1 => PASS
probe-window   bug 版本：appDelegate=0 terminateOnClose=0 acceptsMouseMoved=0 inVisibleRect=0 => FAIL
               修复版：全 1 => PASS
```

---

## 6. 复现这份对照的方法

```bash
# 1. 枚举 Windows 全部消息分支
grep -n "case WM_" src/ui/InputController.cpp

# 2. 枚举 Mac 全部事件分支
grep -n "case plat::Event::" src/ui/mac/InputControllerMac.cpp

# 3. 菜单命令 ID
grep -n "kId" src/app/AppState.h

# 4. 窗口级配置（最容易漏的一类）
grep -rn "acceptsMouseMovedEvents\|updateTrackingAreas\|NSTrackingInVisibleRect" src/
grep -rn "applicationShouldTerminateAfterLastWindowClosed\|applicationWillTerminate" src/

# 5. 跑探针
./build/bin/kline --code sh600000 --period 5 --probe-repaint
./build/bin/kline --code sh600000 --period 5 --probe-window
```

**核心教训**：纯 `WM_*` 消息对账只能覆盖"事件分支"，覆盖不到三类东西——
① 事件能不能被送到（`acceptsMouseMovedEvents` / 第一响应者）；
② 平台生命周期 hook（关窗退出 / 退出落盘）；
③ 设备差异（触控板 vs 鼠标滚轮）。
这三类必须单独查，而且 headless 验证不到，只能靠探针 + 真实 GUI 截图。
