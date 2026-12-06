# 21 · 筹码峰（CYQ / 成本分布）实现算法说明

> 本文描述**本仓库代码实际实现的算法过程**（`src/CostDistribution.{h,cpp}` + 界面接线），
> 与 `10_筹码峰反汇编与算法还原.md`（通达信反汇编结论）配套阅读：
> 10_ 回答"通达信是怎么做的"，本文回答"我们照着做成了什么样、每一步是什么"。
>
> 全文标注约定：
> - **【通达信原样】** —— 必须与通达信一致，改了就和通达信对不上
> - **【本项目适配】** —— 为渲染/性能做的处理，不影响面板数值

---

## 0. 一句话

筹码分布 = **按价格分桶的直方图**，逐根 K 线做两步：
1. 存量筹码整体按当日换手率衰减（`dist *= (1-h)`）
2. 当日成交量按三角形（或矩形）投放到当日 `[low, high]` 对应的桶里

稳态下总筹码量 ≈ 流通股本。所有面板指标（平均成本、90%/70% 成本区间、集中度、
获利比例）都由这一份分布派生，不另算。

---

## 1. 关键决策：复刻"界面层"，不是"公式层"

通达信里 `TdxW.exe`（界面筹码峰面板）和 `TCalc64.dll`（`WINNER()`/`COST()` 公式函数）
是**两套独立实现**（10_ §7.10）。因为要和屏幕上看到的三行数字对齐，
本实现整体复刻 **界面层**，两者有 4 处差异，**必须整套用界面层的，混抄必然对不上**：

| 维度 | 公式层 `TCalc64`（未采用） | 界面层 `TdxW`（本实现） |
|---|---|---|
| 桶网格 | `res` 自适应 0.01/0.1 元，`lo = res*minP+1` | `lo` 恒为 0，按最高价切 ≈1000 桶 |
| 顶点 `mid` | `(int)(x*0.5 + 0.503)` 四舍五入 | `(bHigh+bLow)/2` **整数截断** |
| 投放斜率 | 上下两段共用 `vol/Jl²` | 低段 `vol/Jl²`、高段 `vol/(Jl·Jh)` **两段不同** |
| 集中度 | `SCR` 公式字符串 | 区间跨档数 / 总档数 |

> 实测教训：一开始混用（桶网格用公式层、`mid` 用公式层、斜率用公式层），
> 结果第 2 根能对上、后面全部发散 —— 因为前两根的区间桶数恰好是偶数，两种写法等价。

---

## 2. 输入

```cpp
Build(frame, float_shares_wan, out, as_of, vis_lo, vis_hi, panel_px, params)
```

| 参数 | 含义 |
|---|---|
| `frame` | 列式行情：`open/high/low/close` 为 `float`，`volume/amount` 为 `double`（股/元） |
| `float_shares_wan` | **逐日流通股本**（万股），与 `frame` 等长；来自 `capital_store::FillShares` |
| `as_of` | 截止到第几根（含），即光标所在根；`<0` 取最后一根 |
| `vis_lo/vis_hi` | 主图可见价格轴（`ChartView::PriceMin/Max`），仅用于显示采样 |
| `panel_px` | 主图窗格像素高，决定低价股精度与显示行数 |
| `params` | 见 §3 |

前置校验（`CostDistribution.cpp`）：`nBar>0`、股本数组长度足够、
`loP>0 且 loP/hiP ≤ 10000`（超 10000 视为脏数据直接返回 false）。

---

## 3. 参数 `CostParams`（全部对齐通达信，10_ §7.2 / cbset.dat）

| 字段 | 通达信偏移 / 来源 | 默认 | 作用 |
|---|---|---|---|
| `decay_coef` | `+0x0668` 换手衰减系数 | `1.0` | `h = vol * decay_coef / 流通股本` |
| `dist_type` | `+0x066c` 分布类型 | `1`（三角形） | `0`=平均(矩形) / `1`=三角形 |
| `display_mode` | `+0x0710` 显示模式 | `0`（单一分布） | `1`=N周期前成本 / `2`=N周期内成本 |
| `periods[6]` | cbset.dat 6×short | `{10,5,20,30,60,100}` | 移动筹码 6 条序列的周期 |

---

## 4. 算法主流程

### 4.1 价格区间【通达信原样】

只用 `[0, as_of]`：

```
loP = min(low[i]);  hiP = max(high[i])
```

### 4.2 桶网格【通达信原样 · §7.3.1】

```
pscale = 100                          // 0.01 元为单位
hi0 = (int)(hiP * 100.0f + 0.503f)    // 只看最高价，不看最低价
if (hi0 + 1 < panel_px) { pscale = 1000; hi0 *= 10; }   // 低价股切 0.001 元精度
div = 1
if (hi0 + 1 > 1000) div = ceil((hi0 + 1) / 1000.0)      // 桶数压到 ≈1000
n  = hi0 / div + 1                    // 桶数
bucket_w = div / pscale               // 每桶价格宽
```

映射（二者**不是严格互逆**，这是通达信自身的特征）：

```cpp
BucketOf(price)  = clamp((int)((price*100.0f + 0.503f) / div), 0, n-1)
PriceOfBin(k)    = k * bucket_w       // lo 恒为 0，所以就是 k*bucket_w
```

**实例（宇树科技 sh688836，首日最高 1100）**：
`hi0=110000 → div=111 → n=991 → bucket_w=1.11 元`。
通达信显示的 `856.92 / 709.29 / 1034.52 / 727.05 / 986.79` **全是 1.11 的整数倍**
（772 / 639 / 932 / 655 / 889 倍）—— 这是桶网格结论的铁证。

### 4.3 单日换手率【通达信原样 · §7.4】

```
cap = float_shares_wan[i] * 10000.0        // 万股 → 股
if (cap <= 0.001) h = 0.01                 // 无股本兜底（反汇编常量 0.01）
else              h = vol[i] * decay_coef / cap
if (h <= 0) h = 0.01                       // 停牌 / 无成交
if (h > 1)  h = 1.0                        // 夹到 (0,1]
```

### 4.4 回溯窗口【本项目适配 · 性能】

从 `as_of` 往前累乘 `(1-h)`，权重跌破 `1e-8` 的旧单直接丢弃（贡献 < 总量 1e-8，不可见）：

```
w = 1; start = as_of
for (i = as_of; i >= 0; --i) { if (w < 1e-8) { start = i+1; break; } start = i; w *= (1-h(i)); }
// 兜底：窗口*桶数 > 6e7 时再截一次，防超长历史爆带宽（对齐通达信 §4.3 的 5e7 量级预算）
```

实测 44 根新股累乘为 `1.28e-4`，不触发截断（IPO 首日筹码完整保留）。

### 4.5 主循环【通达信原样 + 本项目性能改写】

通行做法是每天对全桶做一次 `dist[k] *= (1-h)`（O(n)）。因为**衰减对全桶同比例**，
本项目改为"未衰减坐标系 + 单标量"，把每天的 O(n) 降成 O(1)：

```cpp
// 约定：dist[k] = raw[k] * scale
scale = 1.0
for (i = start; i <= as_of; ++i) {
    scale *= (1.0 - h(i));                     // 衰减：一次乘法搞定
    vol = volume[i]; if (vol <= 0) continue;

    bLow = BucketOf(low[i]); bHigh = BucketOf(high[i]);
    bMid = (bHigh + bLow) / 2;                 // 整数截断

    // 矩形模式（dist_type == 0）
    each = (vol/scale) / (bHigh-bLow+1);  [bLow..bHigh] 每桶 += each

    // 三角形模式（dist_type == 1）
    if (bMid == bLow || bMid == bHigh) { raw[bMid] += vol/scale; continue; }  // 一字板
    p  = (vol/scale) / (bMid - bLow);          // p = vol / Jl
    wl = p / (bMid - bLow);                    // 低段斜率 = vol / Jl²
    wh = p / (bHigh - bMid);                   // 高段斜率 = vol / (Jl·Jh)  ← 两段不同
    for (k = bLow;  k <  bMid;  ++k) raw[k] += (k - bLow)  * wl;   // 上升段（不含中点）
    for (k = bMid;  k <= bHigh; ++k) raw[k] += (bHigh - k) * wh;   // 下降段（含中点）
}
// 收尾：dist[k] = raw[k] * scale
```

**为什么不能"归一化"**：本实现刻意**不做归一化**（早期版本做过，结果对不上）。
区间桶数为奇数时 `Jl = Jh+1`，两段项数不等，投放总量会偏离 `vol` ——
这是通达信原版固有的离散化损耗（10_ §4.4），必须原样保留才能对上面板数字。

### 4.6 收尾

```
dist[k] = raw[k] * scale ； total = Σ dist[k]
if (!any_cap || used_bars==0 || total <= 1e-9) return false
out.total_chips = total        // 守恒校验基准（注意：因上面的损耗，它 ≠ 流通股本）
```

---

## 5. 面板指标【通达信原样 · §7.7】

一趟前缀和遍历同时拿到全部指标：

```
cum = 0; best = +∞
for (k = 0; k < n; ++k) {
    cum += dist[k];  frac = cum / total
    if (!got5  && frac >= 0.05) b5  = k      // 90% 下界
    if (!got15 && frac >= 0.15) b15 = k      // 70% 下界
    if (|cum - 0.5*total| < best) b50 = k    // 平均成本
    if (!got95 && frac >= 0.95) b95 = k      // 90% 上界
    if (!got85 && frac >= 0.85) b85 = k      // 70% 上界
}
cost5/95/15/85/avg = PriceOfBin(b5/b95/b15/b85/b50)
```

三条必须记住的结论：

1. **"平均成本"是中位成本 `COST(50)`，不是加权平均** `Σ(k·dist)/Σdist`。
   真实分布右偏（高位套牢盘拖尾），两者不等。
2. **集中度不是 `(高-低)/(高+低)`**，而是
   ```
   conc90 = (b95 - b5)  / n
   conc70 = (b85 - b15) / n
   ```
   即"区间跨档数 / 总档数"。因桶宽恒定，数学上等于 `(上限-下限)/最高价`。
3. `COST(p)`（供外部调用）用 `min + (max-min)*k/n`，**分母是 `n` 不是 `n-1`**（10_ §5.3）。

---

## 6. 获利比例 `WINNER` / 获利盘

```
Winner(price) = Σ_{k <= BucketOf(price)} dist[k] / total
```

- `out.winner_now` = 截止日收盘价处的获利比例
- `WinnerAt(price)` = 任意价位的获利比例（面板"xx.xx 处获利盘"）
- 【本项目适配】面板显示的获利比例**跟随十字光标所在价格**（通达信行为），
  光标纵向移动不触发重建，绘制时实时调用 `WinnerAt()`，显示为 `获利 x% @<光标价>`

---

## 7. 显示采样【本项目适配 · 仅供绘制，不影响指标】

指标（§5）在**全桶**上算；显示只取"看得见的那一段"：

```
1) 真实筹码支撑：从两端各累计到 total*0.001 处 → [k_lo, k_hi]
   （不能用整段历史高低点，否则 6~62 元铺 150 行、80% 是空气 → 画面"太稀疏"）
2) 与可见价格轴求交： [k_lo,k_hi] ∩ [BucketOf(vis_lo), BucketOf(vis_hi)]
   无交集则退回支撑本身
3) 行数：rows = min(clamp(panel_px+2, 64, 1200), span)     // §7.8：≈面板像素行数
4) 面积重采样（不是按整数边界整桶求和）：
   for k in [k_lo, k_hi]:
       pos = (k-k_lo) * rows / span
       r0 = floor(pos); frac = pos - r0
       row_dist[r0]   += dist[k] * (1-frac)
       row_dist[r0+1] += dist[k] * frac
```

**为什么要面积重采样**：按整数边界求和时，若 `span` 略大于 `rows`，相邻行会分别
合并 1 个和 2 个桶 → 长度差 100%（`span` 在 151~300 之间最严重）→ 密集毛刺。
宇树科技 10-26 起支撑变宽到 248 桶（>150 行），毛刺就是这么来的。

---

## 8. 绘制（`src/Painter.cpp`）

| 项 | 实现 |
|---|---|
| 面板矩形 | `main_pane.top` → `client_h - kAxisBottom`，即**高于 K 线窗格**（通达信行为），下方空白放统计 |
| 分布条 | 每行一条横向矩形，Y 用 `pane_maps[0].ValueToY(price)`（与 K 线同一价格轴） |
| 行高 | 上/下边界取**相邻行价格的中点**再各外扩 0.35px，保证严丝合缝（行价非严格等距，单一步长会露缝） |
| 归一化 | `len = row_dist[r] / peak * panel_w`，峰值顶满宽度 |
| 参考线 | 截止日收盘价（金色虚线）、平均成本（金色实线） |
| 统计信息 | 7 行，画在 `main_pane.bottom` 下方（**筹码条下面**，通达信同），且**不再加不透明底块** |
| 参数面板 | 默认移到**左下角**（原右下会压住筹码统计） |
| 第一根 K 线 | 不画筹码条、不画统计，只保留面板底色（通达信行为） |

---

## 9. 移动筹码分布：6 条序列 `BuildSeries`【通达信原样 · §7.6】

两条序列共用同一个投放原语，只是符号相反：

```
decay = 1.0
for (s = 0; s <= min(as_of, period-1); ++s) {
    i = as_of - s
    mass = volume[i] * decay                  // decay = Π_{j>i}(1-h_j)
    delta = 按 §4.5 的投放形状(mass, bLow, bHigh)
    mode 1「N周期前成本」：out.dist[k] -= delta[k]     // 从当前分布往回倒扣
    mode 2「N周期内成本」：out.dist[k] += delta[k]     // 只累加最近 N 根
    decay *= (1 - h(i))
}
if (mode == 1) 逐桶 max(0, ·)                 // 必须显式夹 0，否则浮点残渣让绘制多边形自交
out.ratio = Σ out.dist / Σ 主分布
```

- `mode 1` 减的是"已乘过全部后续衰减"的量，所以与"从零正推到第 n-N 根"严格等价
- 默认周期 `{10,5,20,30,60,100}`
- 面板每行文案：`%d周期前成本 x%` / `%d周期内成本 x%`；配色 mode1 全红橙、mode2 全蓝紫（10_ §7.8）

---

## 10. 界面接线（何时算、算到哪根）

| 环节 | 位置 | 说明 |
|---|---|---|
| 截止日 | `IndicatorManager::RebuildCost` | `as_of = state.cursor_index`（夹到合法范围） |
| 可见价格轴 | 同上 | `vis_lo/vis_hi = view().PriceMin()/Max()` |
| 窗格像素 | 同上 | `panel_px = main_pane.bottom - main_pane.top` |
| 缓存键 | `AppState::CostState` | `(cached_symbol, cached_as_of, cached_vis_lo, cached_vis_hi)`；股本数组按 symbol 缓存 |
| 首根规则 | 同上 | `as_of < 1` → 显式作废缓存（`cache = {}`），面板只留底色；**不显式作废会显示上一份陈旧结果** |

**触发重算的时机**（`InputController.cpp`）：

- 光标移动：`←/→`、鼠标移动（`WM_MOUSEMOVE`）
- 缩放：滚轮、`↑/↓` —— 走 `ZoomKeepingCursor`
- 平移：拖拽 `PanByPixels`
- 框选缩放：`ZoomToIndexRange`
- 键盘精灵 `CMF` 开关、切换股票

**缩放保持光标停在同一根 K 线**（通达信行为）：

```
① 锚点优先取"光标所在 K 线"的像素 x（不是屏幕中心/鼠标像素），
   使该 K 线缩放前后屏幕位置不变（光标不在可视区时退化成原锚点）
② 缩放后 SetCrosshair(IndexToX(cursor_index), cursor_y) 重新锚定光标
```
> 只调 `ZoomAtPixel` 而不重锚光标，可视区变了但光标像素没变 → 光标"跑"到别的 K 线 → 筹码日期跟着跳。

---

## 11. 必须保留的通达信"怪癖"

| 现象 | 说明 |
|---|---|
| 总筹码 ≠ 流通股本 | 三角形两段斜率不同 + 不归一化，总量会在流通股本**上下双向**波动（奇数区间偏多、偶数偏少）。因为指标都是比值/分位，**不影响面板数值**。测试断言改为校验偏差 <20% |
| 桶轴 `lo=0` | `[0, minP)` 一整段永远是 0，白占内存与乘法，但结果与"贴合价格区间"等价 |
| `WINNER` 与 `COST` 不严格互逆 | 前者按桶定位、后者按区间均分，数值差约半个桶宽（通达信自身特征） |
| 顶点偏下 | `mid` 用整数截断，奇数区间顶点比几何中点低 1 桶 → 低价端质量更多。改成四舍五入会让中位成本偏高 2~3 桶、对不上数字 |
| 面板比公式版"钝" | 桶宽 ≈ 最高价/1000（本例 1.11 元），比公式层的 0.01 元粗得多 |

---

## 12. 复杂度与性能

- 主循环：每天只对"当日桶跨度"做投放 + 一次标量乘法 → O(窗口 × 日内桶数)
- 收尾/指标/显示：各 O(n)（n ≈ 1000）
- 实测重建耗时 **≈0.047 ms**（sh600000，6414 根日线，60 次平均），
  足以在鼠标移动时逐帧重算（改成界面层桶网格后桶数从 ~5600 降到 ~1000，比旧版更快）

---

## 13. 验证

### 13.1 工具

| 工具 | 用途 |
|---|---|
| `tests/cost_dump.cpp` | 多个 as_of 的统计/稀疏度/ASCII 直方图 + 导出 JSON + 重建耗时基准 |
| `tests/cost_compare.cpp` | 与通达信读数逐项对照（含集中度各分母候选） |
| `tests/cost_real_smoke.cpp` | 真实日线 + 真实股本端到端冒烟 |
| `tests/verify_cost_dist.cpp` | 合成数据回归（分位单调、范围、离散化偏差） |
| `python/make_cost_html.py` | 分布可视化（2×2 截止日对比 + 默认视图大图） |

离屏出图与光标/缩放验证（`src/main.cpp`）：

```bash
kline.exe --code sh688836 --vipdoc C:/new_tdx64/vipdoc \
          --dump out.png --keys CYQ --cursor 42        # 定位到第 42 根
kline.exe ... --cursor 20 --zoom 3                     # 定位后再放大 3 步
```

### 13.2 实测对齐结果（宇树科技 sh688836）

| 日期（as_of） | 指标 | 通达信 | 本实现 |
|---|---|---|---|
| 2026-08-20（第 2 根） | 平均成本 | 856.92 | 856.92 |
| | 90%成本 | 709.29 ~ 1034.52 | 709.29 ~ 1034.52 |
| | 90%集中 | 29.6% | 29.57% |
| | 70%成本 | 727.05 ~ 986.79 | 727.05 ~ 986.79 |
| | 70%集中 | 23.6% | 23.61% |
| 2026-10-26（第 42 根） | 平均成本 | 552.78 | 552.78 |
| | 90%成本 | 428.46 ~ 703.74 | 428.46 ~ 703.74 |
| | 90%集中 | 25.0% | 25.03% |
| | 70%成本 | 487.29 ~ 679.32 | 487.29 ~ 679.32 |
| | 70%集中 | 17.5% | 17.46% |

交叉验证方法（推荐复用）：用 Python 按 10_ 文档**独立重写**一遍算法，与 C++ 对同一
`as_of` 逐位比对（as_of=42 时两者完全一致），可证明 C++ 忠实于反汇编结论。

---

## 14. 文件清单

| 文件 | 职责 |
|---|---|
| `src/CostDistribution.h/.cpp` | 核心算法：`Build` / `BuildSeries` / `WinnerAt` / `Cost` / `CostParams` |
| `src/AppState.h` | `CostState`（开关 + 缓存 + 股本缓存 + `impl` 实例）、`kChipWidth` / `kMainPlotRight` |
| `src/IndicatorManager.cpp` | `RebuildCost`：取 as_of / 可见轴 / 窗格像素，管缓存键与首根规则 |
| `src/InputController.cpp` | 光标、缩放（`ZoomKeepingCursor`）、平移后触发重算 |
| `src/Painter.cpp` | `DrawCostDistribution` + 底部统计 + 面板布局 |
| `src/KeyboardWizard.cpp` | 键盘精灵 `CMF` 开关 |
| `src/main.cpp` | `--cursor N` / `--zoom N` / `--dump` 离屏验证入口 |
| `tests/cost_*.cpp`、`python/make_cost_html.py` | 验证与可视化 |
