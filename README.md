# K 线 / 指标引擎

基于对 `TDXCtrlMore100_x64.dll` 的静态取证与反编译提炼，用 **Direct2D + Win32** 自研的本地 C++ K 线渲染引擎骨架。
**不依赖 MFC / 不依赖通达信 DLL / 非 Web。**

## 目录结构（已提交内容）

```
src/                 C++ 主程序源码（按域分子目录，见 docs/源码模块化重构统一路线图.md）
  app/               main / AppState（入口壳 + 全局状态）
  core/              KLineData 数据结构 / ChartView 坐标 / DrawCommand 绘图指令 / kline_agg 周期聚合
  data/              数据接入：TdxDayLoader(日线) / min_parquet(分钟归档) / min_cache(读时合并) /
                     min_line(分钟合成) / AdjustFactorStore(复权) / CapitalStore(股本) / SymbolIndex / Blowfish
  render/            Painter（绘制编排）/ Renderer（Direct2D 后端接口）
  ui/                InputController（消息分派）/ AppMenu / KeyboardWizard（键盘精灵）
  features/          IndicatorManager（指标编排 + 自动缩放）/ CostDistribution(筹码) / Indicator
  indicators/        IndicatorCatalog（指标目录/样式/放置）+ fiv_ts/（参考指标内核，20 指标，一指标一文件）
  formula/           FormulaManager + host/（公式宿主）+ dsl/（自研公式引擎 Lexer/Parser/Binder/Evaluator）
  chan/              缠论内核（笔/段/中枢/买卖点，递归，需大栈）
  platform/          跨平台抽象（Types/IWindow/IRenderBackend/fs_util）+ win/（D2D/Win32 后端）
  py/                因子/IC 评价管线（Python，独立于 C++ 引擎）
  chan_test/         缠论对拍用例与 golden 数据
  nlohmann/          vendored JSON 库
  reference_code/    第三方参考实现（chan.py、参考 C++ 指标库等，非本工程代码）
build/               构建与测试
  build.bat            主程序构建（自动 vcvars64 + clean 后重编 → build/bin/kline.exe）
  tests/               测试脚本与用例（build_mintest/build_mergetest + test_*.cpp + lc1 夹具）
  bin/                 产物：kline.exe / test_min.exe / test_merge.exe + 随附 Arrow/VC DLL（*.exe/*.dll 不入库）
  legacy/              历史构建脚本与旧验证用例归档（引用旧扁平路径，当前不参与主构建）
docs/                设计文档与反编译结论（00–31 编号 + 专题，含 data_pipeline.md）
database/            运行时数据：复权因子 adjust_factors.json + 逐日流通股本 capital.bin（*.bin 不入库）
data/                早期 CSV 日线兜底（database 优先、data 兜底）
python/              数据下载 / gbbq 解密 / 股本补录 / 截图比对 等辅助脚本
```

> **未入库（本地逆向工具箱）**：`tools/` 下的 Ghidra `.java` 分析脚本、`run_*.bat` 反编译运行器、
> `probe_*/test_*` 一次性探查脚本与反编译转储（`.txt/.csv/.asm`）——仅本地保留，未提交。
> 其中**活动**的归档维护脚本 `tools/py/`（分钟归档重建/追加/校验）与 `tools/data/all_symbols.json` 已入库。

约定：**C++ 主程序按域落在 `src/<模块>/`，测试脚本与用例落在 `build/tests/`，
可执行文件与随附 DLL 落在 `build/bin/`，设计文档落在 `docs/`**。目标文件只落在 `build/obj/`，不散在仓库根目录。

## 与通达信反编译结果的对应关系

| 通达信原实现 | 本骨架 |
|---|---|
| `CChartAxis::ValueToScreen` / `ScreenToValue` | `ChartView::PriceToY` / `YToPrice`、`IndexToX` / `XToIndex` |
| `CChartShift` / `CChartScrollBar` / 鼠标滚轮 | `ChartView::ZoomAtPixel` / `PanByPixels` |
| `CChartAxis::Recalculate` / `GetSeriesMinMax` | `ChartView::RecalcPriceRange` |
| `CChartCandlestickSerie::DrawCandleStick` | `Renderer::DrawKLine` |
| `CChartCtrl::OnPaint` + GDI 双缓冲(`CreateCompatibleDC`+`BitBlt`) | `Renderer::Begin/End`（D2D 自动双缓冲） |
| `AddPoint` 的 `this[0x48]` 自动刷新开关 | 批量加数据后只刷新一次（设计约束） |
| `CChartLineSerie::Draw`（指标折线） | `Renderer::DrawPolyline` |

## 核心算法（从反编译提炼）

**坐标映射（线性）**
```
X = offsetX + index * barWidth
Y = plotTop + (priceMax - price) / (priceMax - priceMin) * plotHeight
```
**缩放（以鼠标为锚点）**
```
newBarWidth = clamp(barWidth * factor, 1.5, 60)
offsetX     = mouseX - anchorIndex * newBarWidth     // anchorIndex 在缩放前后不动
```
**可见区裁剪**
```
first = floor((plotLeft  - offsetX) / barWidth)
last  = ceil ((plotRight - offsetX) / barWidth)
```
**价格自动量程**：可见区 `min(low) .. max(high)` + 6% 上下留白。

**K 线绘制**（对齐 `DrawCandleStick`）：影线 `high..low` + 实体 `min..max`，`close>=open` 上涨用红、否则绿；阳线空心（`hollowUp`）。

## 已实现

- **数据接入**：通达信 `.day` 日线 + 复权因子/流通股本（`database\`）；按票分片 1 分钟归档（Arrow C++ 直读、折 240 根/日）+ 与 `lc1` 读时合并；CSV 兜底
- **周期**：日/周/月/季/年 + 1/5/15/30/60 分钟；极端缩放自动升降档聚合（可见根数阈值，保留时间窗）
- **指标**：23 个指标（MA/EMA/MACD/KDJ/RSI/BOLL/ATR/DMI/…/VOL/HSL/CYQ 筹码），目录化叠加主图或占子图；键盘精灵（敲字母切指标）
- **缠论**：笔/段/中枢/买卖点叠加渲染
- **交互**：滚轮缩放（鼠标锚点）、左键拖拽平移、右键框选缩放、十字光标 + OHLCV 提示、参数面板调参
- **公式引擎**：自研 DSL（Lexer/Parser/Binder/Evaluator）+ 绘图指令中间层（`STICKLINE`/`DRAWTEXT`/`DRAWICON`）
- **性能**：只绘可见区 + pane 内 `PushAxisAlignedClip` 裁剪 + 单 brush 复用 + 分钟数据按需缓存(LRU)

## 待实现

- macOS 后端（`platform/mac/`，P5；R1–R3 分层完成后业务层零平台符号）
- 更多通达信画线/复权细节对齐

## 编译运行

在 cmd 里：
```
build\build.bat                    :: 自动 vcvars64 + clean + 编译，产物落 build\bin\kline.exe
build\bin\kline.exe                :: 运行（DLL 已随附在 build\bin\）
build\tests\build_mintest.bat      :: 分钟归档读取测试 → build\bin\test_min.exe
build\tests\build_mergetest.bat    :: 分钟读时合并测试 → build\bin\test_merge.exe
```
关键构建约束（见 `build/build.bat` 内注释）：`/MD` 动态 CRT（与 Arrow DLL 一致）、`min_parquet.cpp`
单独 `/std:c++20`（Arrow 23 头文件要求）、链接 `/STACK:67108864`（缠论递归在百万级 bar 会溢出默认栈）。
（`build\build.bat` 会先删掉 `build\obj\main` 与 `build\bin\kline.exe` 再编，避免旧产物混用）

## 性能要点（来自反编译 `AddPoint` / `DrawCandleStick`）

1. **批量加数据时关闭自动刷新**（对应 `this[0x48]`），最后统一 `Invalidate` 一次——这是通达信"高效"的关键。
2. **只遍历可见区索引**，视口外的 K 线直接跳过。
3. **D2D 硬件加速 + HwndRenderTarget 自动双缓冲**，替代原 GDI `CreateCompatibleDC` + `BitBlt`。
4. **坐标先算成像素再绘制**，单根 K 线仅 2 次绘制调用（影线 + 实体）。

## 数据源与指标

- **日线**：通达信 `vipdoc\...\lday\*.day`（无复权）；复权因子/流通股本走 `database\`，`data\sh000001_daily.csv` 仅作早期兜底。
- **分钟线**：按票分片归档 `D:\BaiduNetdiskDownload\1min_by_symbol`（统一折 240 根/日，ts=epoch 毫秒），
  由 `src/data/min_parquet.cpp` 用 Arrow C++ 直读，与通达信 `lc1` 读取时合并（重叠以 lc1 为准）；
  归档维护（重建/追加/拆分/校验）见 `tools/py/`，全流程见 `docs/data_pipeline.md`。
- 三 pane：主图 **K线 + MA5/10/20** / **VOL 柱** / **MACD(12,26,9) 柱 + DIF/DEA**；各 pane 独立量程、共享 X 轴缩放平移、十字光标贯穿、pane 内 `PushAxisAlignedClip` 裁剪。

## 反编译依据

- 反编译过程与结论记录在 `docs/`（02/09/10/22/23 等编号文档）。
- 原始伪代码转储（旧 `decompiled_all\*.c` 等）已从仓库删除；需要时可用 `tools\run_ghidra_*.bat`
  对 `TDXCtrlMore100_x64.dll` 重新生成（`tools/` 为本地逆向工具箱，未入库）。
- 注意：`analyzeHeadless` 不会自动创建项目目录，且出错会等 stdin 挂死 → 脚本里用 `< nul`。

## 扩展指标（计算已实现，可直接加 pane）

`src/features/Indicator.cpp` 已实现 MA / EMA / MACD / KDJ / RSI / BOLL，加新 pane 只需照 `DrawMacdPane` 复制并替换数据源。

## 公式函数库 `src/formula/`（P0+P1+P2 已完成）

模仿通达信 DSL 的**自研公式函数库**，共 **118 个函数**可注册、可按名字查表调用。
详见 `docs/07_公式函数库实现规划.md`。

| 层 | 内容 | 数量 |
|---|---|---|
| **P0 框架** | `Series` / `Arg`（常量或序列）/ `FnCtx` / `FnImpl` 统一签名 / 注册表 `Lookup` | — |
| **P1 基础** | 均线 8、引用时序 22、极值统计 17、逻辑条件 20、数学 19 | **86** |
| **P2 指标** | MACD/KDJ/BOLL/DMI/ATR/RSI/BIAS/OBV/CCI/WR/CR/BRAR/WVAD/EMV/ROC/MTM/PSY/TRIX 的 32 个子线 | **32** |

```cpp
FnCtx ctx{ &bars, (int)bars.size() };
const ind::MACDResult macd = ind::CalcMACD(ctx, 12.f, 26.f, 9.f);
const FnEntry* entry = Lookup("MACD_DIF");                 // 按名字取函数
entry->impl(ctx, nullptr, 0, out, ctx.n);                  // 统一签名调用
```

### 性能（上证 8748 根，`formula_bench.exe`）

热点 6 个指标用**单遍融合**实现，比"纯 P1 组合"快 **2.3~10 倍**，且与原 `indicator::*` 持平或更快：

| 指标 | 单遍融合 | 原实现 | P1 组合 |
|---|---|---|---|
| MACD | 0.031~0.045 ms | 0.031~0.042 ms | 0.099~0.123 ms |
| KDJ | 0.052~0.062 ms | 0.066~0.072 ms | 0.360~0.367 ms |
| BOLL | 0.035~0.056 ms | 0.123~0.128 ms | 0.355~0.371 ms |
| RSI | 0.039~0.044 ms | 0.038~0.043 ms | 0.114~0.124 ms |

12 个指标全跑一遍 **0.91~1.0 ms**（仅数据加载时一次）。

### 编译与自测

```
build\legacy\build_formula_test.bat     # 公式库自测（历史脚手架，引用旧路径，可能需按新布局调整）
build\legacy\build_formula_bench.bat    # 性能对比程序
```


## 绘图指令中间层 + P3 绘图函数（已完成）

渲染不再由 `main.cpp` 直接调渲染原语，而是**构建绘图指令 → 回放**：

```cpp
// 一条指令 = 条件 + 图元 + 几何 + 样式 + 归属/次序
drawcmd::DrawCommand cmd;
cmd.prim = drawcmd::Prim::BarV;
cmd.mask = 放量条件掩码;           // 每根 1 字节
cmd.values.y1 = volumes;           // 几何用数据坐标（索引 + 数值）
cmd.style.color = 金色;
```

| 文件 | 内容 |
|---|---|
| `src/core/DrawCommand.h/.cpp` | 指令结构、`PaneMapping`（数据坐标→像素）、执行器 `Execute` |
| `src/formula/DrawFunctions.h/.cpp` | 绘图函数注册表：`STICKLINE` / `DRAWTEXT` / `DRAWICON` |

**为什么值得这么做**：渲染引擎不认识"涨停""放量"这些业务概念。
新效果 = 一条新指令（条件 + 样式 + z），不用改引擎。当前 VOL 面板的金色放量柱就是这么加的：

```cpp
// 条件：V > 1.1 × MA(V,20)  →  STICKLINE(放量, 0, V, 6, 0) + COLORGOLD
formula::drawfn::LookupDraw("STICKLINE")->emit(args, call, 5, commands);
```

一帧的指令总数约 25 条，**与 K 线根数解耦**（不是每根一条）。

## 离屏渲染与截图回归（`--dump`）

```
build\bin\kline.exe --archive <归档根> --vipdoc <vipdoc> --code sz000001 --period 1 --chan --dump out.png
```

离屏渲染一帧，同时导出：
- `out.png` —— 人看
- `out.png.raw` —— BGRA 原始像素，供 `python/compare_shots.py` 逐像素比对

用途：**任何渲染改动都能证明"画面到底变没变"**，而不是靠肉眼。历史迁移的验证结果（基准图不入库，按需 `--dump` 重生成）：

| 改动 | 与基准图差异 |
|---|---|
| 指标切到 `formula` 库 | **0 像素** |
| 绘制切到指令中间层 | **0 像素** |
| 加 STICKLINE 金色放量柱 | 像素差异全部落在 VOL 面板（符合预期） |

```
python python/compare_shots.py a.png.raw b.png.raw   # 逐像素比对两张 raw
```

## 键盘精灵（通达信式指标切换）

在主图上**直接敲字母**即弹出指标候选面板，回车确认：

```
敲 K  → 面板列出 [MA / EMA / BOLL / ... / KDJ / ...]
敲 D  → 收窄
敲 J  → 只剩 KDJ
回车  → 自动在下方加一个 KDJ 子图
```

| 指标类型 | 默认放置 |
|---|---|
| MA / EMA / BOLL（价格同量纲） | **叠加到主图** |
| MACD / KDJ / RSI / DMI / CCI / WR / BIAS / OBV / TRIX / PSY / ATR / ROC / MTM / VOL | **占一个子图** |

再敲一次同一个 = 关掉。子图最多 3 个，主图高度自适应。ESC 取消，↑/↓ 选候选，Backspace 退格。

代码位置：`src/indicators/IndicatorCatalog.h/.cpp`（目录+放置+计算）、`src/app/main.cpp`（状态机+动态布局+面板渲染）。
详见 `docs/08_键盘精灵与指标目录.md`。

### 无人交互验证（`--dump` 配套参数）

```
build\bin\kline.exe --dump out.png --indicators VOL,KDJ,MACD   # 直接设定指标集
build\bin\kline.exe --dump out.png --palette KD                # 面板处于打开状态
build\bin\kline.exe --dump out.png --keys KDJ                  # 按真实键盘状态机回放
build\bin\kline.exe --dump out.png --zoomback N                # 放大 N 档，验证极端缩放自动降档
```
