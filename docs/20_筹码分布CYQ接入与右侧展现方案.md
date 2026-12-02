# 20 · 筹码分布（CYQ）接入与 K 线右侧展现方案

> 状态：规划稿，未写实现代码。
> 目标：把已还原的筹码分布算法（`tests/chip_verify.cpp` + `10_筹码峰反汇编与算法还原.md`）
> 用**真实逐日流通股本**（`CapitalStore::FillShares`，见 `19_`）真正跑起来，并在 K 线窗口
> **最右侧**画出通达信式竖直成本分布 + 信息面板。

---

## 0. 复用声明（不要重造算法）

| 已有资产 | 位置 | 本方案怎么用 |
|---|---|---|
| CYQ 核心算法（三角分布 + 换手率衰减） | `tests/chip_verify.cpp` 的 `ChipDistribution` | 原样搬到 `src/CostDistribution.{h,cpp}` 作为正式计算模块 |
| 通达信界面层还原（右侧竖直分布 / 火焰山 / 信息面板 / 90%70% 区间） | `10_` 文档 §7 | 界面布局与绘制直接对齐，不另发明 |
| 逐日流通股本 | `CapitalStore::FillShares(symbol, bar_days, out_float_shares_wan)` | 提供每日 `h = volume / (shares_wan*10000)`，替换验证版的常量 `capital` |
| 换手率口径（已验证） | HSL 的 `BuildHsl`：`volume / (float_shares_wan*10000)` | CYQ 的 `h` 用**同一口径**，保证 HSL 与 CYQ 一致 |

**之前为什么做不了**：`11_` §6、`19_` §1 都明确"筹码峰依赖逐日流通股本，参考代码没有"。
现在 `capital.bin`（5,677 只 / 132,624 条）已建好，`FillShares` 能返回真实逐日股本，
缺的只是"把算法接进引擎计算管线 + 画到界面"，本方案不复算算法。

---

## 1. 计算模块（接真实股本）

### 1.1 新文件 `src/CostDistribution.{h,cpp}`

把 `chip_verify.cpp` 的 `ChipDistribution` 搬过来，**仅改输入层**：

| 验证版（chip_verify） | 正式版（CostDistribution） |
|---|---|
| `Build(vector<KLine>, vector<float> capital)`，`capital` 是**股**、常量 | `Build(const Frame& frame, const vector<float>& float_shares_wan)`，`float_shares_wan` 是**万股**、逐日 |
| `h = bars[i].volume / cap` | `h = (double)frame.volume[i] / (float_shares_wan[i] * 10000.0)`（与 HSL 同口径） |
| `volume` 为 `float` | `frame.volume` 为 `double`（float32 会丢低位，见 `KLineData.h` 说明，保持 `double` 入参、`double dist[]`） |

其余**原样复用**：三角分布投放（`bMid` 顶点、`[low,mid)` 与 `[mid,high]` 两段线性）、
衰减递推 `dist[k] *= (1-h)`、`res` 自适应（高价股 10/桶、低价股 100/桶）、
`Total() / Winner(price) / Cost(percent) / PeakBucket()`。

### 1.2 必须补的两个口径（来自 `10_` 文档）

1. **`h=0` 兜底**：长期停牌 / 当日 `volume=0` 时 `h=0` 会导致分布永不更新。
   `10_` §7.4（反编译 `141_140642bf0`）用 `h = max(h, 0.01)` 兜底（"退化成每天 1% 换手"）。
   正式版需加：`if (h <= 0.0) h = 0.01;`（且 `cap <= 1e-5` 的日仍跳过，避免除零）。
2. **降采样显示行**：`10_` §7.3 说界面把 1000 桶降采样到 **154 显示行**。
   建议正式版绘制前按价格等距取 `kChipRows = 150` 档（每档聚合若干桶 `dist`），
   既控制绘制指令数，又避免高价股"钝"（§7.5 提过 0.05 元/档比 0.01 元/档钝）。

### 1.3 输出结构（供绘制 + 信息面板）

```
struct CostResult {
    bool  ok = false;
    float minP, maxP;                 // 分布价格区间
    int   rows = 0;                   // 降采样行数（≈150）
    vector<double> row_dist;          // 每行筹码量（股），长度 rows
    vector<float>  row_price;         // 每行中心价（元），长度 rows
    double peak = 0.0;                // 峰值（横向归一化分母）
    // 派生统计（直接复用 Cost/Winner）
    float avg_cost = 0.f;             // = Cost(50) 中位成本（注意不是加权均值，见 10_ §7.7）
    float winner_now = 0.f;           // = Winner(close) 获利比例
    float cost5, cost95, cost15, cost85;   // 90%/70% 成本区间
    float concentration90 = 0.f;      // (c95-c5)/(c95+c5)
    float concentration70 = 0.f;      // (c85-c15)/(c85+c15)
};
```

---

## 2. 界面设计（参考通达信 §7，最右侧竖直分布）

### 2.1 布局（ASCII 草图）

```
 ┌──────────────────────────────────────────────┬─────────┬────────┐
 │ 顶部工具栏 (kTopBand=30)                                    │        │
 ├──────────────────────────────────────────────┤ 筹码分布 ├─ 价轴 ─┤
 │          主图 K 线                              │#####    │ 50.0  │
 │       ▁▂▃▅▇ 当前价 ──────────────              │######   │ 48.0  │
 │   ▃▅▇ 平均成本 ─────────────                  │####     │ 46.0  │ ← 平均成本横线
 │  ▂▄▆█            █                            │###      │ 44.0  │
 │  ▁▃▅█            ███                          │##       │ 42.0  │
 │   ▁▃▅█          ████                          │#        │ 40.0  │
 ├──────────────────────────────────────────────┤ 信息面板 ├────────┤
 │ VOL 子图                                         │ 万/亿   │        │
 └──────────────────────────────────────────────┴─────────┴────────┘
        ↑ 主图绘图区右界 = w - kAxisRight(原64)       ↑ kChipWidth(≈110)  ↑ 价轴64
```

- **右侧面板宽度**：新增 `kChipWidth = 110.f`（可配置）。实现方式：把全局 `kAxisRight`
  从 `64` 增到 `64 + 110 = 174`（`AppState.h:100`），主图/各子图绘图区右界统一左移 110px，
  腾出的 `[w-174, w-64]` 段给筹码分布，**价格轴仍在最右 64px**。这样主图 K 线不被压、分布条与 K 线同高。
- **分布条方向**：竖向面板，每个价格档一条**横向**条，条长 = `row_dist[k] / peak × kChipWidth`，
  高度 = 面板高 / rows。`Y` 位置用**主图价格轴**映射（见 §3），与 K 线同一价格尺度——这是正确性关键。
- **颜色**：一期**单色**（如青色 `kCyan`，与 HSL 区分），与通达信默认"单一分布"一致；
  火焰山（按筹码沉积时间渐变）放二期（见 §5 决策点）。

### 2.2 信息面板（参考 `10_` §7.4 的 9 条字符串）

画在筹码面板右侧或面板内顶部，左对齐、小字号：
```
成本分布,日期: 2026/10/28
平均成本: 44.21
获利比例: 63.4%
90%成本: 40.15~48.90  集中度 9.8%
70%成本: 42.03~46.77  集中度 5.4%
```
- `平均成本 = Cost(50)`（**中位成本**，不是加权均值——`10_` §7.7 强调真实分布右偏使二者不等）。
- `获利比例 = Winner(close)`。
- `90% / 70% 成本区间` 与 `集中度` 直接由 `cost5/cost95/cost15/cost85` 算。

### 2.3 辅助线条

- **当前价水平线**：在主图画一条当前价虚线，并延伸到筹码面板（右侧标 `▶` 或价签）。
- **平均成本水平横线**：`10_` §7.4 说界面左侧总有一根横向小条高亮平均成本——在面板对应价位置画一条加亮短横线。
- 以上都复用主图 `ValueToY`，自然对齐。

---

## 3. 底层绘图接口（无需新增原语）

现有 `drawcmd` 已足够，**不新增任何绘图原语**：

| 用途 | 现有接口 | 说明 |
|---|---|---|
| 分布条（横向） | `Prim::FillRect`（已有，`Painter.cpp:15` `MakeFillRect`） | 每价格档一个矩形：`(x0, y, x0+barLen, y+rowH)` |
| 平均成本 / 当前价横线 | `Prim::LineSeg`（`MakeLineSeg`） | 穿过主图 + 面板 |
| 信息面板文字 | `Prim::Text`（`MakeText`） | 复用图例文字通道 |
| **价格↔Y 对齐** | `pane_maps[0].ValueToY(price)` | 主图映射 `view != nullptr` 走 `PriceToY`，分布条复用它即与 K 线同尺度 |

> 关键：`PaneMapping::ValueToY`（`DrawCommand.cpp:15`）在主图 `view` 非空时走 `PriceToY`，
> 与缩放层同源。筹码面板复用 `pane_maps[0]` 即可保证"同一高度 = 同一价格"，不用自己算量程。

---

## 4. 状态与接线

### 4.1 `AppState` 新增

```
struct CostState {
    bool  enabled = false;            // 开关
    CostResult cache;                 // 当前 symbol 的分布结果
    std::string cached_symbol;        // 失效判据：symbol 变了就重算
    // 一期固定参数（二期再接 ParamPanel）：
    //   dist_type = 三角形(1) / 矩形(0)  显示模式 = 单一(0)  火焰山 = off
};
CostState cost;
```

### 4.2 计算时机（对齐 HSL 的 `BuildEnv` 机制）

- `IndicatorManager::PrepareView`（或 `RebuildIndicator`）里：若 `cost.enabled` 且
  `cached_symbol != 当前symbol`，用 `Frame` + `FillShares(symbol, bar_days, shares_wan)` 调
  `CostDistribution::Build`，结果存 `cost.cache`。
- 与 HSL 同路径取股本：`BuildEnv{symbol}` → `FillShares`，不重复造取数逻辑。

### 4.3 绘制（`Painter.cpp` 主图段之后）

- 主图 K 线画完后（`Painter.cpp:727` 之后），若 `state.cost.enabled && cost.cache.ok`：
  1. `commands.push_back(MakeClip(0, main_pane.top, w, main_pane.bottom));`
  2. 遍历 `cost.cache.rows`，`y = pane_maps[0].ValueToY(row_price[k])`，画 `FillRect` 分布条。
  3. 画当前价线、平均成本线（跨主图+面板）。
  4. 画信息面板文字（右侧面板内）。
  5. `MakeClipPop()`。
- 面板背景可先 `MakeFillRect` 一层深色，和主图区分。

### 4.4 开关入口

- **键盘精灵**：输入 `CYQ`（或 `CMF`/`筹码`）回车 → 在 `KeyboardWizard::PaletteConfirm` 里特判
  `code == L"CYQ"` → `state.cost.enabled = !state.cost.enabled`（类似 HSL 的"非 catalog 指标"处理思路）。
  不必进 `IndicatorCatalog` 的 catalog 体系（CYQ 是主图附加层，不是子图指标）。
- 备选：主图右键菜单加"筹码分布"项（`AppMenu` 已有右键上下文菜单机制）。
- 推荐：键盘精灵 `CYQ` 命令，与现有交互一致、零新增 UI。

---

## 5. 待决策点（需你拍板）

1. **显示模式**：一期只做**单一分布**（今日累积，对齐通达信默认）？还是顺带**移动筹码/火焰山**
   （需每 100 根快照 `10_` §7.3 + 时间渐变着色，复杂度高）？→ 建议一期单一分布。
2. **配色**：单色（青） vs 火焰山渐变？→ 建议一期单色，火焰山二期。
3. **开关入口**：键盘精灵 `CYQ` 命令 vs 右键菜单 vs 工具栏按钮？→ 建议键盘精灵（一致、零 UI）。
4. **面板宽度**：`kChipWidth = 110` 够吗？（影响主图被压缩程度）可配置。
5. **成本均线**（在主图画几条成本均线 `COST(10/50/90)`）→ 一期不做，二期可选。

---

## 6. 验证

- `tests/verify_cost_dist.cpp`（基于 `chip_verify.cpp` 扩展）：
  - 守恒性：`Total() ≈ 流通股本`（偏差 < 1%，§8 实测已 PASS）。
  - `Winner` 单调递增、`Cost` 分位递增且落在 `[minP,maxP]`。
  - 与 `10_` §8 合成数据（1200 根、5 亿股）结果对齐。
- 引擎离屏出图：加 `--chip` 开关，`kline.exe --chip -s sh600000` 出图，肉眼核对右侧分布形态
  （低位套牢盘拖尾、峰在现价下方，符合 §8 结论）。
- 用真实 `FillShares` 喂入后，对比**银行股（股本恒定）** 与 **近期解禁/增发股**：
  后者分布应出现明显"双峰/新峰"，验证逐日股本确实生效。
