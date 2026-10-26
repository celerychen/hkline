# 09 — STICKLINE 的反汇编结论与我们的实现

> 目标：看清通达信 `STICKLINE` 到底怎么实现，然后在我们工程里实现它，
> 用于把**特定指标**以柱状方式画到**子窗体（子图）**。

---

## 一、结论速览

`STICKLINE` 的实现横跨**两个 DLL**，分工非常清楚：

| 层 | DLL | 函数 | 职责 |
|---|---|---|---|
| 计算/数据层 | `TCalc64.dll` | `FUN_180008b00` | **不是算数值**，而是把 5 个参数序列**打包**成一块 5n 的输出，并逐根做有效性过滤 |
| 绘制层 | `TDXCtrlMore100_x64.dll` | `CChartBarSerie::GetBarRectangle` / `DrawBar` / `DrawAll` | 把每根数据变成**矩形**并画出来（实心 FillRect / 空心走 GDI+ 描边） |

关键认知：**`STICKLINE` 在公式引擎里没有"绘图代码"**，它只是产出结构化数据，
真正的矩形绘制是通用柱状序列（`CChartBarSerie`）完成的。

---

## 二、定位过程（可复现）

1. `calc_functions.txt` 里确认 `STICKLINE` 是 1308 个公式函数之一。
2. Ghidra 脚本 `FindStick.java`（见 `_tools/`）：
   - 搜符号表 → 找到字符串 `s_STICKLINE_1800ff9f0`；
   - 查该字符串的**交叉引用** → 只有 `FUN_1800c8830` 引用它（反编译产物 398KB，即公式函数注册表）。
3. 在注册表里定位条目，并与相邻条目 `DRAWKLINE` 对照：

```
条目 A（DRAWKLINE）: 名字 @ 0x18014a5ec   实现 @ 0x18014a60f = FUN_180008c50
条目 B（STICKLINE）: 名字 @ 0x18014a643   实现 @ 0x18014a666 = FUN_180008b00
                     ↑ 名字与函数指针的偏移都是 +0x23，条目大小 0x57(87) → 配对确认
```

→ **`STICKLINE` 的实现函数 = `FUN_180008b00`**。

---

## 三、计算层：`FUN_180008b00`（已反编译）

反编译产物：`decompiled_stick2/01_FUN_180008b00.c`

还原成可读的伪代码：

```c
// param_1 = 数据根数 n
// param_2 = 输出缓冲区     param_3..param_7 = 5 个输入序列
void STICKLINE_impl(int n, float* out, float* cond, float* price1,
                    float* price2, float* width, float* empty)
{
    if (n <= 0) return;

    // 1) 把 5 个参数原样拼接成 5n 的连续输出块
    memcpy(out + 0*n, cond,   n*4);
    memcpy(out + 1*n, price1, n*4);
    memcpy(out + 2*n, price2, n*4);
    memcpy(out + 3*n, width,  n*4);
    memcpy(out + 4*n, empty,  n*4);

    // 2) 逐根：前 4 个参数任一 == 无效值 → 把 COND 位置 0（这一根不画）
    for (int i = 0; i < n; ++i) {
        float invalid = *(float*)PTR_DAT_180142038;   // 全局无效值哨兵
        if (cond[i]   == invalid || price1[i] == invalid ||
            price2[i] == invalid || width[i]  == invalid) {
            out[i] = 0;                 // 注意：置 0，不是置无效值
        }
    }
}
```

### 无效值是什么？

`PTR_DAT_180142038` 指向 `.data` 的 `0x180142008`，其值为：

```
raw = 0xF8F8F8F8   →  float = -4.0398e+34
```

**是具体的大负数值，不是 NaN** —— 这很重要：代码用 `==` 比较，
若用 NaN 则 `NaN == NaN` 恒为假，判断就失效了。所以用哨兵值是必然选择。

旁边的 `DRAWKLINE`（`FUN_180008c50`）行为对比：
- 同样拼接（4 段），但无效时是**把所有段都置为无效值**（整根 K 线缺一不可）。
- `STICKLINE` 只把 COND 置 0，含义是"这根不画"，其它段保留。

---

## 四、绘制层：`CChartBarSerie`

反编译产物：`decompiled_bar/04_GetBarRectangle.c`、`03_DrawBar.c`、`decompiled_all/08_DrawAll_CChartBarSerie.c`

`GetBarRectangle`（每根柱的矩形）：

```c
if (Y == 无效值) { rect = {0,0,0,0}; }        // DrawAll 里矩形全 0 → 直接跳过，不画
else {
    x0 = ValueToScreen(X);  x1 = x0 + barWidth;    // 柱宽来自 series 的 BarWidth 属性
    y0 = ValueToScreen(price1或baseline);          // 起点（或基线）
    y1 = ValueToScreen(price2);                    // 终点
    归一化 min/max;
    if (y1 - y0 < 2) 补到 2px;                     // 保证 0 值柱也可见
}
```

`DrawAll`：循环每根 → `GetBarRectangle` → 若矩形非全 0 → `DrawBar`。
`DrawBar`：`InflateRect` 留出间距后，
- 普通柱 → `FillRect`（**实心**）
- 立体/空心 → GDI+ 多边形 + `GdipDrawLineI` 描边（**空心**）

---

## 五、我们工程的实现

### 1. `formula::drawfn::STICKLINE`（`src/formula/DrawFunctions.cpp`）

对齐上述反汇编语义：

| 通达信行为 | 我们的对应 |
|---|---|
| 5 段参数打包后交给绘图 | 直接产出一条 `Prim::BarV` 指令（`y1=PRICE1, y2=PRICE2`） |
| 前 4 参数任一无效 → 该根不画 | `mask[i] = COND 有效 && PRICE1 有效 && PRICE2 有效 && COND≠0` |
| 无效值 = `-4.04e34` 哨兵 | 用 **NaN**（本工程公式库的统一约定，`IsValid(v)= v==v`，语义等价） |
| 柱高 < 2px 补到 2px | `style.min_height = 2.f` |
| 实心 / 空心 | `EMPTY != 0 → style.hollow = true` |
| WIDTH | 按 0~10 的比例：`bar_ratio = WIDTH/10`（10 ≈ 满宽） |
| 双色柱（COLORSTICK 效果） | 新增 `DrawArgs::by_sign` + `color2`，按 PRICE2 正负输出 `color_index` |

### 2. 指标 → STICKLINE 的通路

为了让"特定指标"能用它，在 `indicator_catalog::Result` 增加可选字段：

```cpp
struct StickLineSpec {
    bool            used = false;
    formula::Series cond, price1, price2;
    float           width = 6.f;
    bool            empty = false;
    D2D1_COLOR_F    color, color2;
    bool            by_sign = false;   // 按 price2 正负取色
};
struct Result { ...; StickLineSpec stick; };
```

`Painter::BuildFrame` 在子图分支：若 `stick.used`，就调用
`formula::drawfn::STICKLINE` 生成指令（柱画在折线之下，与通达信一致）。
指令里的 `mask / color_index / 常量参数` 由 `DrawChart` 提供的
`mask_scratch / float_scratch` 持有，生命周期覆盖 `Execute`。

### 3. 落地样例：MACD 柱改走 STICKLINE

`BuildMACD` 现在：

```cpp
out.stick.used   = true;
out.stick.cond[i]   = 1.f;      // 每根都画（无效值由 STICKLINE 逐根过滤）
out.stick.price1[i] = 0.f;      // 从 0 起
out.stick.price2    = macd.bar; // 柱终点 = MACD 值
out.stick.width     = 6.f;
out.stick.by_sign   = true;     // 正红 / 负绿
DIF / DEA 仍走普通折线
```

这样任意指标只要填 `result.stick`，就能**用 STICKLINE 画到自己的子图**，
不需要改动绘制层。

---

## 六、已知差异与限制

1. **WIDTH 是整体宽度，不是逐根宽度**。
   反汇编里 `GetBarRectangle` 的柱宽取自 series 的单一 BarWidth 属性，
   未见逐根读取。TD 的 STICKLINE 的 WIDTH 虽以序列形式传递，
   实际绘制多半仍按整体宽度处理；我们也按整体比例实现。
2. **WIDTH 的精确映射**未拿到（绘制侧把 WIDTH 段转成像素宽度的代码在
   TDXCtrlMore100 更高层，未反编译）。我们按 `WIDTH/10` 的比例近似，
   视觉上 6~8 与通达信观感接近。
3. **EMPTY 的"空心"**：TD 走 GDI+ 多边形描边（含立体效果），
   我们是简单的矩形描边，没有立体阴影面。
4. 无效值表示不同（NaN vs 哨兵值），语义等价，但跨实现移植时需注意。

---

## 七、能否做到与通达信"一模一样"？（评估）

### 7.1 已确认的柱宽公式（样式柱：STICK / VOLSTICK / COLORSTICK）

反编译 `FUN_180038f50`（`decompiled_barwidth2/01_FUN_180038f50.c`）拿到通达信的柱宽规则：

```
iVar14 = 窗口宽度（GetWindowRect）
uVar4  = 各序列点数取最大值
uVar13 = 类型 3（STICKLINE 类）的序列组数
barWidth = (窗口宽 - 120) / ((uVar13 + 1) × uVar4)
barWidth = clamp(barWidth, 2, 46)          // 下限 2px，上限 46px
```

调用点（`FUN_180039f60`，`decompiled_barwidth/01_180039f60_FUN_180039f60.c`）：
- 类型 2（普通柱，如成交量 VOLSTICK）→ **无条件** `SetBarWidth(barWidth)`
- 类型 3（STICKLINE 类）→ 仅当查到某属性（key=9）非空时才 `SetBarWidth(barWidth)`

**反直觉的发现：STICKLINE 的 WIDTH 参数并没有参与这个柱宽计算。**
柱宽完全由"窗口宽 / (组数+1) / 点数"决定，WIDTH 的逐根效果在
TDXCtrlMore100 里另有专门的绘制路径（尚未定位）。

### 7.2 分层面评估

| 层面 | 能否一致 | 说明 |
|---|---|---|
| 参数语义（5 参数：COND/PRICE1/PRICE2/WIDTH/EMPTY） | ✅ 已一致 | — |
| 有效性过滤（前 4 参数任一无效 → 该根不画） | ✅ 已一致 | 我们用 NaN，TD 用 `-4.04e34` 哨兵，语义等价 |
| 柱高下限 2px | ✅ 已一致 | 对齐 `GetBarRectangle` |
| 实心 / 空心（EMPTY） | ⚠️ 基本一致 | TD 空心是 GDI+ 多边形 + 渐变/阴影面；我们是纯矩形描边 |
| **WIDTH → 柱宽** | ❌ 未对齐 | TD 专用绘制路径未定位；我们按 `WIDTH/10` 近似 |
| 样式柱宽公式 | ⚠️ 已知，但缩放模型不同 | 我们的 `barWidth` 是缩放状态量，不宜照搬 |
| 像素级渲染 | ❌ 做不到 | TD 用 GDI/GDI+，我们用 Direct2D；抗锯齿与半像素对齐规则不同 |
| 无效值表示 | ⚠️ 语义等价但不同 | 统一改用 TD 哨兵值需改整个 formula 库约定，收益低 |

### 7.3 为什么"像素级一模一样"不现实

1. **渲染后端不同**：TD 是 GDI/GDI+，我们是 Direct2D。线宽、抗锯齿、
   半像素对齐规则都不一样，1px 级差异无法消除。
2. **缺一环事实**：STICKLINE 的 WIDTH 专用绘制路径还没反编译到
   （它不在 `CChartBarSerie` 里，也没有可搜的字符串线索）。
3. **架构不同**：我们是"一条指令管一个序列"的向量化显示列表，
   TD 是逐根构造矩形再画，绘制顺序与叠加细节天然有差异。

> 结论：**语义/行为层可以做到一致（基本已达成）；
> 像素级"一模一样"做不到，也不必要** —— 把能确定的规则
> （有效性过滤、2px 下限、无效→不画）照搬即可保证结果一致。

---

## 八、验证

- 反编译产物：`decompiled_stick/`（注册表 `FUN_1800c8830`）、
  `decompiled_stick2/`（`FUN_180008b00`、`FUN_180008c50`）、
  `decompiled_bar/`（`GetBarRectangle` / `DrawBar` / `SetBarWidth`）。
- 定位脚本：`_tools/FindStick.java`、`_tools/FindBarRect.java`
  （配套 `run_find_stick.bat`、`run_find_barrect.bat`、日志 `find_stick.log`、`bar_rect.log`）。
- 渲染验证（`--indicators MACD`，读 BGRA 裸数据按区域统计像素）：
  MACD 子图 红柱 12062 px / 绿柱 15427 px（按正负双色正确），
  DIF 黄线 1661 px、DEA 青线 1220 px 均在；
  默认图（MA + VOL）红柱 102318 / 绿柱 80267 与三条均量线无回归。
