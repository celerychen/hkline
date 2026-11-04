# 通达信 SAR（抛物转向）算法 · 反汇编还原

> 目标文件：`C:\new_tdx64\TCalc64.dll`（通达信 64 位指标计算引擎，ImageBase `0x180000000`）
> 实现函数入口：`0x180034020`（由 name-pool 名字 "SAR\0" @ `0x1800ec16c` 经注册初始化函数关联）
> 关键常量：`0x1800eb804`=100.0、`0x1800eb860`=abs掩码、`0x1800eb8f8`=1e-7、`0x1800eb6c8`=1e-5

---

## 1. 定位路线（怎么找到 SAR 实现）

1. **函数名表**：`calc_functions.txt` 共 1308 个内置函数，SAR 在第 959 行。name-pool 是 8 字节块对齐的字符串池（`0x1800ec000` 段），"SAR\0" 落在 `0x1800ec16c`（文件 `0xead6c`）。
2. **名字如何关联到实现**：name-pool 本身被引用的指针极少。真正关联在 **`0x1800c8000` 起的巨型注册初始化函数**（编译器生成的全局函数表构造器）——它逐条读取 name-pool 名字块，并 `lea rcx,<func>` 把函数指针写进 `.data` 的 `FuncDef` 数组（`0x180142000` 段）。
3. **锁定 SAR**：在该初始化函数中，指令 `0x1800c81ff` 读 name-pool `0x1800ec16c`（"SAR\0"），随后 `0x1800c8219 lea rcx,0x180034020`，并在 `0x1800c8228` 把 `0x180034020` 写入 `FuncDef` 的函数指针字段。即 **SAR 实现 = `0x180034020`**。（`.data` 静态值为 0 属正常——FuncDef 数组由该构造函数**运行时**填充。）
4. 旁证：`0x180034370` 另有一个**结构几乎相同**的函数，也调用 helper `0x180015ff0` 且有同样的反转/极值逻辑——它对应 **NEWSAR（"新抛物转向"，名字内联于 `0x1003cc`）**，是通达信较新的修正版；本报告聚焦经典 SAR `@0x180034020`。

---

## 2. 反汇编关键片段（已确认 = SAR）

### 2.1 函数序言与常量加载（`0x180034020`）

```asm
180034020: mov    r11,rsp
180034031: mov    rbx,QWORD PTR [rcx+0xfa1c]     ; rbx = 输出结果数组(float*)
180034038: cvttss2si ebp,DWORD PTR [rcx+0xfd3c]  ; ebp = 参数 N(周期,转int)
18003405f: mov    rcx,QWORD PTR [rcx+0xfa0c]     ; rcx = 输入数据数组(OHLC记录)
180034099: movss  xmm8,DWORD PTR [rip+0xb7762]   # 0x1800eb804 = 100.0
1800340de: movss  xmm10,DWORD PTR [rip+0xb7811]  # 0x1800eb8f8 = 1e-7
1800340f9: movss  xmm11,DWORD PTR [rip+0xb75c6]  # 0x1800eb6c8 = 1e-5
1800340cf: movsd  xmm9,QWORD PTR [rip+0xb7788]  # 0x1800eb860 = 0x7FFFFFFFFFFFFFFF (abs掩码)
1800340b7: divss  xmm6,xmm8                       ; xmm6 = 参数S/100.0  → AF初始步长(0.02)
```

### 2.2 趋势分支（核心状态机，`esi`=趋势方向）

> ⚠️ **`esi` 语义与直觉相反**：`esi==0` 走的是"SAR 在价格下方、EP 取最高 HIGH"的**上升**分支；`esi==1` 走"SAR 在价格上方、EP 取最低 LOW"的**下降**分支。下文严格按此标注。

```asm
; ===== 主循环入口 0x180034102: test esi,esi ; jne 0x180034219 (esi!=0 跳到下降分支) =====

; ---- 上升趋势分支 esi==0 (0x18003410d) ----
18003410d: movss  (%r8),%xmm4           ; xmm4 = 前一SAR = SAR[i-1]
180034119: movss  0xf(%rcx,%rdx,1),%xmm5 ; xmm5 = LOW[i]        (记录内 +0xf)
; tol = LOW + |LOW|*1e-7 + 1e-5  (xmm1, 略高于LOW)
18003413c: comiss %xmm1,%xmm4           ; prev_sar - tol
18003413f: jb     0x180034198           ; prev_sar < tol → 不反转(健康上升, SAR仍在价下)
; 否则(价格跌破SAR) → 0x180034141 反转为下降: esi=1, AF=S/100 重置, EP 重置
180034141: movss  0xb(%rcx,%rdx,1),%xmm0 ; xmm0 = HIGH[i] (+0xb)
18003414f: movss  0xf(%rcx,%rdx,1),%xmm7 ; xmm7 = LOW[i]
180034155: mov    $0x1,%esi             ; 趋势翻转为下降
18003415a: divss  %xmm8,%xmm6           ; AF = S/100 (重置)
180034166/17e: xmm5 = max(HIGH[i-1], HIGH[i])
18003416d: subss %xmm3,%xmm0            ; LOW[i] - EP_up(xmm3)
180034171: mulss %xmm6,%xmm0            ; *(AF)
180034175: addss %xmm3,%xmm0            ; sar = EP_up + (LOW[i]-EP_up)*AF  (分式, 随后被钳掉)
180034318: comiss %xmm0,%xmm5; ja...    ; 钳制 sar = max(sar, max_high) → 实际落到 max_high

; ---- 下降趋势分支 esi==1 (0x180034219) ----
180034219: cmp $0x1,%esi; jne 0x180034320
180034229: movss  (%r8),%xmm4           ; xmm4 = 前一SAR
18003422e: movss  0xb(%rcx,%rdx,1),%xmm5 ; xmm5 = HIGH[i] (+0xb)
; tol = HIGH - |HIGH|*1e-7 - 1e-5  (xmm2, 略低于HIGH)
180034254: comiss %xmm4,%xmm2           ; tol - prev_sar
180034257: jb     0x18003429d           ; tol < prev_sar → 不反转(健康下降, SAR仍在价上)
; 否则(价格涨破SAR) → 0x180034259 反转为上升: esi=0, AF=S/100 重置, EP=HIGH[i]
180034267: movss  0xb(%rcx,%rdx,1),%xmm7 ; xmm7 = HIGH[i] (=新上升段 EP)
18003426d: xor %esi,%esi                ; 趋势翻转为上升
180034289: subss %xmm3,%xmm0            ; HIGH[i] - EP_down(xmm3)
180034290: mulss %xmm6,%xmm0            ; *(AF)
180034294: addss %xmm4,%xmm0            ; sar = prev_sar + AF*(HIGH[i]-EP_down) (分式, 随后被钳掉)
18003431b: comiss %xmm5,%xmm0; ja...    ; 钳制 sar = min(sar, min_low) → 实际落到 min_low
```

### 2.3 同向递推主公式（不反转时，0x180034309 / 0x180034202 附近）

```asm
; 下降分支不反转(0x1800342f6): EP=xmm7(最低LOW), 递进 AF
18003430c: subss %xmm4,%xmm0            ; xmm0 = EP - prev_sar
180034310: mulss %xmm6,%xmm0            ;      * AF(xmm6)
180034314: addss %xmm4,%xmm0            ;      + prev_sar → new_sar = prev_sar + AF*(EP - prev_sar)
180034318: comiss %xmm0,%xmm5; ja...    ; 钳制 new_sar = min(new_sar, max(HIGH[i-1],HIGH[i]))
; 上升分支不反转(0x180034202): EP=xmm7(最高HIGH), 同理
180034205: subss %xmm4,%xmm0            ; EP - prev_sar
180034209: mulss %xmm6,%xmm0            ; * AF
18003420d: addss %xmm4,%xmm0            ; new_sar = prev_sar + AF*(EP - prev_sar)
18003431b: comiss %xmm5,%xmm0; ja...    ; 钳制 new_sar = min(new_sar, min(LOW[i-1],LOW[i]))
180034320: add    $0x4,%r8              ; 输出指针+1
180034324: inc    %ebp                  ; i++
180034326: add    $0x23,%rcx            ; 数据记录指针 +35字节(0x23)
18003432a: movss  %xmm5,(%r8)           ; 写回输出数组 SAR[i]
18003432f: cmp    (%rdi),%ebp
180034331: jl     0x180034102           ; 循环
```

> 数据记录布局（35 字节/条，偏移相对记录基址）：`+0xb`=HIGH，`+0xf`=LOW，`-0x14`=上一根 LOW，`-0x18`=上一根 HIGH（即 `rcx-0x18` = 上一根记录的 `+0xb`）。

---

## 3. 算法技术原理还原

通达信 SAR 是**单精度浮点（float）**实现，与教科书版本一致，但有 3 处工程化细节：

### 3.1 参数（4 个槽，对齐通达信 SAR 界面）
> ⚠️ 修订（2026-11-04）：此前把 `fd44`（加速因子增量）与 `fd48`（反向临界）合并成单个 "M" 是**错误的**。原始反汇编（`_tools/tcalc_text.asm` @ `0x180034020`）明确读取 **4 个独立参数槽**：`[rcx+0xfd3c]`(N)、`[rdi+0xfd40]`(初始AF)、`[rdi+0xfd44]`(增量)、`[rdi+0xfd48]`(上限)。通达信 SAR 界面也暴露这 4 个参数（起始统计周期 / 加速因子参数 / 加速因子增量 / 反向临界参数）。
- `N`（起始统计周期）：`cvttss2si` 从 `[rcx+0xfd3c]` 取，决定从哪一根 K 线开始输出/初始化统计窗口。
- 槽2 `加速因子参数`（默认 2）：存于 `[rdi+0xfd40]`，运行时 `/100` → AF 初始值（反转/起点处 AF 重置回此值）。
- 槽3 `加速因子增量`（默认 2）：存于 `[rdi+0xfd44]`，运行时 `/100` → 每次同向创新高/低后 `AF += 此值`。
- 槽4 `反向临界参数`（默认 20）：存于 `[rdi+0xfd48]`，运行时 `/100` → AF 封顶上限（`AF = min(AF + 增量, 上限)`）。
- 四个槽均以“百分点”形式传参（内部 `/100`）。标准公式 `SAR(N,S,M)` 把槽2、槽3 都填 `S`、槽4 填 `M`，故默认行为 = 经典 SAR(N,S,M)；底层引擎暴露 4 个独立槽，界面可分别调整（如让初始 AF 与增量不同）。

### 3.2 初始化
- 由初始化 helper `0x180015ff0` 在前 `N` 根上求极值 `EP`，并据首末价格相对位置定初始趋势 `esi`（**0=上升 / 1=下降**），把**初始 SAR（= 初始 EP）**写到输出数组的第 `N-1` 位——即 SAR 序列从第 N 根起有值，前 N-1 根为空。
- 初始 `AF = 加速因子参数/100`；EP 在上升段取最高 HIGH、下降段取最低 LOW。

### 3.3 逐根递推（与反汇编一一对应；`esi`：0=上升 / 1=下降）

```
af    = AF_INIT/100                   # 加速因子参数（反转后 AF 起点, fd40）
afStep = AF_STEP/100                  # 加速因子增量（每创新高/低 AF += 它, fd44）
maxAF = AF_MAX/100                    # 反向临界参数（AF 封顶上限, fd48）
sar   = EP0                           # 初始SAR = 初始极值(由helper求出, 落在输出[N-1])
for i in N .. len-1:
    if trend == UP:                   # esi == 0 (SAR 在价格下方, EP=最高HIGH)
        new_extreme = (HIGH[i] >= EP - |EP|*1e-7 - 1e-5)  # 创出更高高?
        if new_extreme:
            EP = HIGH[i]; af = min(af + afStep, maxAF)     # 仅创新高才加速
        new_sar = sar + af*(EP - sar)                     # 递推
        new_sar = min(new_sar, min(LOW[i-1], LOW[i]))     # 钳制: 始终在价格下方
        # 反转判定: 若 价格跌破SAR(LOW 触及/越过SAR) → 转下降
        if sar >= LOW[i] + |LOW[i]|*1e-7 + 1e-5:
            trend = DOWN; af = AF_INIT/100
            sar = max(HIGH[i-1], HIGH[i])   # 反转SAR=反转处最高价(=新下降段起点EP)
            EP  = LOW[i]
        else:
            sar = new_sar
    else:                             # trend == DOWN (esi == 1, SAR 在价格上方, EP=最低LOW)
        new_extreme = (LOW[i] <= EP + |EP|*1e-7 + 1e-5)    # 创出更高低?
        if new_extreme:
            EP = LOW[i]; af = min(af + afStep, maxAF)
        new_sar = sar + af*(EP - sar)
        new_sar = min(new_sar, max(HIGH[i-1], HIGH[i]))    # 钳制: 始终在价格上方
        # 反转判定: 若 价格涨破SAR(HIGH 触及/越过SAR) → 转上升
        if sar <= HIGH[i] - |HIGH[i]|*1e-7 - 1e-5:         # 等价 HIGH[i] >= sar + |HIGH|*1e-7 + 1e-5
            trend = UP; af = AF_INIT/100
            sar = min(LOW[i-1], LOW[i])    # 反转SAR=反转处最低价(=新上升段起点EP)
            EP  = HIGH[i]
        else:
            sar = new_sar
    OUT[i] = sar
```

> 关于反转 SAR：二进制在反转处先算一个分式值（上升→下降：`EP_up + (LOW[i]-EP_up)*AF`；下降→上升：`prev_sar + AF*(HIGH[i]-EP_down)`），但随后立即被钳到反转棒的极值（`max(HIGH[i-1],HIGH[i])` / `min(LOW[i-1],LOW[i])`）。因分式值必落在极值同侧，钳制后**有效反转 SAR = 反转棒的高低极值**，亦即新趋势的起步 EP。这与教科书"反转 SAR 取前趋势极值"一致。

### 3.4 通达信实现细节（区别于教科书）
1. **全程 float**：所有 OHLC/EP/AF/SAR 均为 `movss/mulss/addss/divss`（单精度），非 double——速度优先，精度略损。
2. **穿透容差（用 `prev_sar` 而非 `new_sar` 判定）**：标准 SAR 用严格 `price vs SAR` 比较；通达信用上一根 SAR（`prev_sar`）与带容差的价格比较——上升段判定 `prev_sar >= LOW[i] + |LOW[i]|*1e-7 + 1e-5`（LOW 触及/越过 SAR → 转下降），下降段判定 `prev_sar <= HIGH[i] - |HIGH[i]|*1e-7 - 1e-5`（等价 `HIGH[i] >= prev_sar + |HIGH[i]|*1e-7 + 1e-5`，HIGH 触及/越过 SAR → 转上升）。`abs(price)*1e-7 + 1e-5` 用于抵消浮点误差，**避免临界处反复反转**。注意：反转判定用的是 `prev_sar`（递推前的旧 SAR），不是当天算出的 `new_sar`。
3. **参数百分点**：`S/M` 以整数百分点传入（如 2、20），内部 `/100`，所以用户看到的 `SAR(N,2,20)` 实际步长 0.02、极限 0.20。
4. 数据按 **35 字节（0x23）** 一条记录存储，OHLC 与中间变量（含 SAR 输出）同处；极值点比较用到记录内偏移 `+0xb / +0xf / +0x13` 等字段。

---

## 4. 验证建议
用上述 `S/100`、`M/100`、float、容差 `|P|*1e-7+1e-5` 的 SAR 公式，对任一 A 股日线（取 HIGH/LOW/CLOSE）复算，与通达信 SAR 副图输出逐根比对；差异应在 float 末位误差内。若需完全对齐，注意：初始化窗口 `N` 内极值的取法、以及首根 SAR 取极值（而非首日收盘）这两点与公开公式一致即可。

> 注：同样的算法骨架也存在于 `0x180034370`（NEWSAR/"新抛物转向"），其容差/参数细节可能略有差异，可作为对照。

## 5. C++ 落地实现（本工程）

按本文算法实现，已并入图表引擎（2026-11-02）：

- **计算**：`IndicatorCatalog.cpp::BuildSar`（不走 fivts，直接吃 `Frame` 的 `high/low/close`，float 精度、4 参数均以百分点 `/100`、`tol=|P|*1e-7+1e-5`、`prev_sar` 判定反转、EP 同向加速（`af += 加速因子增量`，封顶于 `反向临界参数`）、`min/max` 钳制，与 §3.3 逐行对应）。输出 SAR 单行（前 N-1 根 NaN）+ `dir_series`（1 升 / -1 降）+ `dot_color_index`（1 红 / 0 绿）。
- **目录**：`IndicatorCatalog` 新增 `SAR` 条目（`MainOverlay` + `StyleKind::Sar`），归入“均线与趋势类 ▸ SAR抛物转向”组；参数 `起始统计周期 N(默认4) / 加速因子参数(默认2) / 加速因子增量(默认2) / 反向临界参数(默认20)`，均走现有类型化参数面板。
- **菜单**：菜单由目录动态生成，无需改菜单代码即自动出现在"指标"菜单下。
- **主图叠加**：`Painter.cpp::DrawSar` 复用 `DrawCommand::Prim::Dot`（已扩展支持逐根 `color_index`）画红/绿小圆圈——上升段 SAR 在价下画**红色小圆圈**，下降段在价上画**绿色小圆圈**，对齐通达信。
- **验证**：真实 `sh600000.day`（6418 根）上，C++ 与独立 Python 复算（同算法）锚点逐项一致（首根 29.80、末根 9.6122、反转 1140 次、趋势-价格自洽）；gcc + MSVC 双编译通过。

