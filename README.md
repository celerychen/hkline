# HKline — 本地 K 线 / 指标引擎

自研的桌面 K 线分析引擎。**不依赖 MFC、不依赖通达信 DLL、非 Web**：
图形层自己画，数据直接读通达信本地文件。

| 平台 | 图形后端 | 状态 |
|---|---|---|
| **macOS** | AppKit + Core Graphics（`NSView` 内直绘） | 当前主力开发与验证平台 |
| **Windows** | Direct2D + Win32 | 后端保留，沿用既有实现 |

业务层（数据、指标、公式、缠论、筹码、布局、交互状态机）**两端共用同一份代码**，
差异只在 `src/platform/win/` 与 `src/platform/mac/` 两个目录里。

---

## 一分钟上手（macOS）

```bash
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release
cmake --build build/mac -j8
./build/bin/kline
```

启动即自动找通达信数据：`--vipdoc` → 环境变量 `KLINE_VIPDOC` → 遍历 `/Volumes/*`
（Parallels/VMware 挂载的 Windows 盘）→ 上次成功的路径。平时不用带任何参数。

没装通达信也能直接看到图：仓库自带 `database/sh000001_daily.csv`，默认标的即上证指数，
找到通达信数据后会自动切过去。

打包成可双击的 App（软链，编译后自动生效，不用重新打包）：

```bash
tools/make_app_bundle.sh "$HOME/Applications/KLine.app"
open ~/Applications/KLine.app
```

---

## 目录结构

```
src/
  app/           main（参数解析/启动流程）+ AppState（全局状态）
  core/          KLineData / ChartView（坐标映射）/ DrawCommand（绘图指令）/ kline_agg（周期聚合）
  data/          数据接入
                 ├─ TdxDayLoader   日线 .day 读取（win/ 与 mac/ 各一份，含自动路径探测）
                 ├─ lc5_line       5 分钟 .lc5 解析（15/30/60 由它合成）
                 ├─ min_parquet    分钟归档（Arrow C++ 直读）+ min_cache 读时合并
                 ├─ AdjustFactorStore  复权因子
                 ├─ CapitalStore       逐日流通股本（HSL 分母，gbbq 派生）
                 └─ SymbolIndex        标的索引（代码 + 中文名 + 拼音缩写）
  render/        Painter（绘制编排，全部平台共用）+ Renderer（后端接口）
  ui/            InputController（事件分派）/ AppMenu（菜单）/ KeyboardWizard（键盘精灵）
                 ├─ InputControllerMac.cpp   交互状态机（macOS）
                 └─ mac/AppMenuMac.mm        菜单 + 右键上下文菜单（macOS）
  features/      IndicatorManager（指标编排/布局/自动缩放）/ CostDistribution（筹码）
  indicators/    IndicatorCatalog（指标目录：放置/样式/参数 schema）
                 └─ fiv_ts/  指标计算内核，一指标一文件；fiv_ts_smoother 统一平滑器
  formula/       公式引擎：FormulaCore（注册表）+ dsl/（Lexer/Parser/Binder/Evaluator）
                 + host/（公式宿主）+ DrawFunctions（STICKLINE/DRAWTEXT/DRAWICON）
  chan/          缠论内核（笔/段/中枢/买卖点）
  backtest/      回测框架
  platform/
    win/         Direct2D + Win32 后端
    mac/         Cocoa 窗口 + Core Graphics 渲染后端（含直绘路径与诊断探针）
docs/            设计文档（编号 00–34 + 专题）
database/        复权因子 / 兜底日线（sh000001）/ 股本库 / vipdoc 路径记忆
formulas/        用户公式（*.txt）
tools/           辅助脚本（含 make_app_bundle.sh）
build/           构建目录与产物（build/bin/kline）
```

---

## 已实现

### 数据

- **日线**：通达信 `vipdoc/<mkt>/lday/*.day`，自动探测安装目录
- **5 分钟**：`vipdoc/<mkt>/fzline/*.lc5`，15/30/60 分钟由它合成
- **1 分钟**：按票分片归档（Arrow/Parquet）+ 通达信 `lc1` 读时合并
- **复权**：`database/adjust_factors.json`，支持不复权/前复权/后复权；指数自动跳过
- **股本库**：`database/capital.bin`，由 `gbbq` 派生（主包）+ 离线补录包
- **标的索引**：`T0002/hq_cache/*.tnf`（自带中文名与拼音缩写，9500+ 条）
- **兜底**：共享盘离线时回落本地 CSV，自动切回

### 周期

日 / 周 / 月 / 季 / 年 + 1 / 5 / 15 / 30 / 60 分钟。
极端缩放时自动升降档聚合（保留时间窗与可见根数）；手动点周期按钮则重置自动聚合基准。

### 指标（24 个，4 分类 19 组）

| 分类 | 指标 |
|---|---|
| 均线与趋势类 | `MA` `EMA` `IIR` `ONE_EURO` `JMA` · `MA_SLOPE` · `SUPERTREND` · `SAR` |
| 动量与摆动类 | `MACD` `RSI` `KDJ` `DMX` `DMI` |
| 通道与波动类 | `BOLL` `DONCHIAN` `VOL` `HSL` `YZ_VOLATILITY` `CHOP` |
| 形态与统计类 | `MA_INVERSE` `RSRS` `ZIGZAG` |

- 价格同量纲的叠加到主图，其余各占一个副图（**副图最多 3 个**，超出挤掉最早的）
- 默认布局：**主图 MA + 副图 VOL**
- 参数类型：整数 / 浮点 / 布尔 / 枚举 / 周期列表；支持**条件显示**
  （如 MACD 的 `beta` 只在 IIR/ONE_EURO 下出现）
- `VOL` / `HSL` / `AMO` 默认只要 **3 根均线（5 / 60 / 120）**，避免副图被挤满
- `DMI` 的「平滑类型」可选 `MA`/`EMA`/`IIR`/`ONE_EURO`/`JMA`，直接替换原来的等权均值

### 交互

| 操作 | 效果 |
|---|---|
| 滚轮 | 时间轴缩放（锚定光标所在 K 线） |
| `Ctrl` + 滚轮 | 价格轴缩放（主图或副图，锚定光标处价格） |
| 左键拖动 | 平移 |
| 右键拖动 | 框选缩放（位移 > 8px） |
| 右键单击 | 指标上下文菜单（修改参数 / 删除指标） |
| 双击价格轴 | 复位自动量程 |
| `↑` / `↓` | 放大 / 缩小 |
| `←` / `→` | 移动十字光标，顶到边缘才滚动 |
| 拖动分隔条 | 调整主图/副图高度 |
| 拖动参数面板标题 | 面板可拖到窗体内任意位置 |

### 键盘精灵

敲字母或数字即唤起，支持四类候选：

| 输入 | 候选 |
|---|---|
| `600000` / `PFYH` / `浦发` | 股票（代码 / 拼音缩写 / 中文名） |
| `MACD` / `DMI` | 指标 |
| 自定义公式名 | 用户公式（DSL） |
| `CMF` / `CHAN` | 命令开关 |

命令词：

- **`CMF`** → 切换筹码分布（成本分布 / 筹码峰）
- **`CHAN`** → 切换缠论标注（笔 / 线段 / 中枢 / 买卖点）

`↑`/`↓` 选候选，回车确认，`Esc` 取消，`Backspace` 退格。

### 公式引擎

自研通达信风格 DSL：**118 个函数**，覆盖均线、时序引用、极值统计、逻辑条件、数学、指标子线。

```cpp
FnCtx ctx{ &bars, (int)bars.size() };
const ind::MACDResult macd = ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
const FnEntry* entry = Lookup("MACD_DIF");        // 按名字取函数
entry->impl(ctx, nullptr, 0, out, ctx.n);         // 统一签名调用
```

绘图函数 `STICKLINE` / `DRAWTEXT` / `DRAWICON` 走**绘图指令中间层**：
一帧约 25 条指令，与 K 线根数解耦。渲染引擎不认识"放量""涨停"这类业务概念，
新效果 = 一条新指令，不用改引擎。

### 筹码分布与缠论

- **筹码分布（CYQ）**：按光标所在根的截止日重算，随光标/切股变动；主图右侧竖直分布条 +
  成本统计（平均成本 / 获利比例 / 90% 与 70% 集中度）
- **缠论**：笔 / 线段 / 中枢 / 买卖点叠加渲染

---

## 渲染

### Windows

Direct2D `HwndRenderTarget` 直接画窗口，自动双缓冲。

### macOS

**窗口内直绘**：`NSView.drawRect:` 里把当前 `CGContext` 交给渲染后端直接绘制，
没有中间的离屏位图与全屏贴图。

```
旧：离屏位图 → CGBitmapContextCreateImage → CGContextDrawImage 全屏贴图  （每帧两次 ~30MB 拷贝）
新：drawRect 里直接把绘制指令画进当前上下文
```

实测（1280×720）：绘制本身 1.28 ms/帧，旧路径额外拷贝 5.14 ms/帧，**整帧提速 80%**。

代价是要自己处理坐标系：AppKit 视图上下文 y 向上，后端在 `Begin()` 里翻转成 y 向下，
绘图代码仍然用"点"坐标，Retina 靠 `backingScaleFactor` 缩放。

---

## 构建

### macOS

```bash
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release
cmake --build build/mac -j8           # 产物 build/bin/kline
```

分钟数据依赖 Arrow/Parquet。用 pyarrow wheel 而不是 brew：

```bash
pip install --user pyarrow -i https://pypi.tuna.tsinghua.edu.cn/simple
```

CMake 会从 `python3 -c "import pyarrow..."` 取 include/lib 并设 `BUILD_RPATH`。

### Windows

```
build\build.bat                       :: 自动 vcvars64 + clean 重编 → build\bin\kline.exe
build\bin\kline.exe
```

关键约束：`/MD` 动态 CRT（与 Arrow DLL 一致）、`min_parquet.cpp` 单独 `/std:c++20`、
链接 `/STACK:67108864`（缠论递归在百万级 bar 会溢出默认栈）。

> Windows 后端沿用既有实现，本轮开发与验证都在 macOS 上进行。

---

## 命令行

```bash
kline                                              # 图形界面
kline --code sh600000 --period 5                   # 指定标的（5=日线）
kline --dump out.png                               # 离屏出图（不开窗口）
kline --formula "我的动量MTM"                       # 启动即应用一条用户公式
kline --indicators VOL,KDJ,MACD                    # 直接设定指标集
kline --vipdoc "/Volumes/[C] Windows 11/new_tdx64/vipdoc"   # 手动指定数据目录（一般不用）
```

`--period`：`0`=1分 `1`=5分 `2`=15分 `3`=30分 `4`=60分 `5`=日 `6`=周 `7`=月 `8`=季 `9`=年

---

## 诊断与验证（全部 headless，不开窗口）

改渲染/交互最怕"看起来没事"。这里有一套可复现的自检开关：

### 渲染

| 开关 | 作用 |
|---|---|
| `--dump out.png` | 离屏渲染一帧，同时写 `out.png.raw`（BGRA，供逐像素比对） |
| `--verify-direct 1280` | 直绘 / 离屏 / 真实视图**三条路径逐字节比对**，应 `diff=0` |
| `--bench-frame N` | 纯绘制基准（不含写盘） |
| `--bench-direct` | 直绘 vs 旧路径（离屏→CGImage→贴图）的每帧耗时对比 |

### 交互与窗口

| 开关 | 作用 |
|---|---|
| `--probe-repaint` | 「功能层请求重绘」与「系统主动重绘」两条链路是否真的出帧 |
| `--probe-window` | app delegate（关窗退出）/ `acceptsMouseMovedEvents` / 跟踪区配置 |
| `--probe-ctm` | AppKit 视图上下文 CTM 方向 |
| `--ui-param-arrow-smoke` | 参数输入框里按方向键不应缩放视图 |
| `--ui-choice-smoke` | 枚举参数弹层的 target/action 链路 |
| `--ui-auto-switch <code> --ui-auto-switch-delay <ms>` | 运行时切股，配合截图验证 GUI 刷新 |
| `--ui-auto-close <ms>` | 定时关窗，验证进程是否随之退出 |

### 指标与目录

| 开关 | 作用 |
|---|---|
| `--print-catalog` | 导出「分类 → 组 → 指标」树，核对菜单结构不用开窗口 |
| `--probe-dmi <type>` | 打印 DMI 四条线采样值与波动度 |
| `--probe-dmi-params` | 各平滑类型下参数面板的可见参数 |
| `--sim-smooth <type>` | 模拟从参数面板选平滑类型后出图（区分"计算层"与"UI 层"问题） |
| `--keys <串> [--keys-no-enter]` | 回放按键走真实键盘状态机 |
| `--palette <串>` | 预置键盘精灵输入用于截图 |
| `--simperiod-click` | 合成工具栏点击，验证周期按钮走完整切换链路 |

自检（启动时自动跑，不一致直接报错）：

```
[ok] schema self-check passed (24 indicators)
```

检查项包括：参数默认值与参考实现一致性、目录索引越界、同一指标在菜单里重复出现。

---

## 设计要点

**坐标映射（线性）**

```
X = offsetX + index * barWidth
Y = plotTop + (priceMax - price) / (priceMax - priceMin) * plotHeight
```

**缩放（锚定光标所在 K 线）**：缩放前后该 K 线停在同一屏幕位置。

**价格自动量程**：可见区 `min(low) .. max(high)` + 6% 上下留白。

**K 线绘制**：影线分两段（high→实体顶 / 实体底→low，空心阳线内不出现贯穿竖线），
实体宽度 `barWidth-2`（左右各留 1px 间隙）。

**性能**：只绘可见区 + pane 内裁剪 + 单 brush 复用 + 分钟数据按需缓存。

---

## 文档

`docs/` 下有编号设计与反编译分析，几篇与日常改动直接相关：

| 文档 | 内容 |
|---|---|
| `33_新增指标接入完整指南.md` | 加一个新指标要改哪几处、哪些地方不用动 |
| `34_Windows与macOS界面交互对照清单.md` | 两端交互逐条对账（47 项）与差异说明 |
| `32_macOS_AppKit移植实施方案.md` | 移植分层与后端设计 |
| `21_筹码峰CYQ实现算法说明.md` | 筹码分布算法 |
| `07_公式函数库实现规划.md` | 118 个函数的分层 |
| `data_pipeline.md` | 分钟数据归档全流程 |

---

## 数据来源声明

行情数据主要来自用户本机安装的通达信客户端，仓库**不包含完整行情数据**；
仅自带一份上证指数日线 `database/sh000001_daily.csv` 作为开箱兜底（默认标的）。
`reference_code/` 下是第三方参考实现，仅用于对照，非本项目代码。
