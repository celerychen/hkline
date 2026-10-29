# 23 · DSL 函数底座规范（fiv_ts 内核版）

> 本文是 `src/indicators/fiv_ts/dsl/` 适配层的**唯一语义依据**。
> 任何实现与本文冲突，以本文为准；本文与通达信行为冲突时，以本文为准（并在 §6 记录差异）。
>
> 状态：已定稿（2026-10-29）。配套实现见 `src/indicators/fiv_ts/dsl/`。

---

## 0. 一句话概括

DSL 的函数底座**建在 `fiv_ts` 内核之上**，不另起炉灶；`src/formula` 降级为**语义参考实现 + 测试 oracle**，不进 App 运行时。

---

## 1. 关键决策与理由

### 1.1 为什么底座选 `fiv_ts` 而不是 `formula`

| 理由 | 说明 |
|---|---|
| **消除双实现** | `fiv_ts` 已在役（`IndicatorCatalog` 驱动整个指标面板），用户天天在看。DSL 若走 `formula`，会出现"面板里的 MACD"与"自己写的 MACD"数值不同 |
| **可复用** | `common.hpp` 已有 `sma / sma_strict / ema / rolling_std`，且已有增量变体 `sma_from / ema_from / rolling_std_from`（`s0` 起始偏移），正是流式求值需要的形态 |
| **风格对口** | 模板化 `float`/`double` 泛型、O(1) 热循环、零分支 |
| **`formula` 的定位** | 通达信语义参考 + 对照 oracle（像筹码峰那样做交叉验证），**不进运行时** |

### 1.2 两库的角色划分

| | `src/formula` | `src/indicators/fiv_ts/dsl/` |
|---|---|---|
| 来源 | 照通达信反编译结论手写（带 RE quirks） | 基于 `fiv_ts` 内核新写 |
| 语义 | 通达信语义（`MA` 前 p-1 根 NaN、`KDJ` 的 K/D 初值 50 等） | **fiv_ts 语义**（`MA` 预热为扩展均值，见 §2.3） |
| 状态 | 测试 oracle，不编进 App | **运行时唯一底座** |

> ⚠️ **禁止**把 `formula` 的函数体直接拷进 `dsl/`。`formula` 的作用是"另一个独立实现"，用于交叉验证；一旦拷贝，两边就同源，交叉验证失效。

---

## 2. 统一约定

### 2.1 调用约定

DSL 求值是**逐点（流式）**的：第 i 根的输出只依赖 ≤i 的输入。因此适配层采用**列式接口 + 状态机**：

```cpp
// fiv_ts/dsl/DslTypes.h
namespace fivts_dsl {

using Series = std::vector<float>;          // 长度 = K 线根数，NaN = 无效值

struct Arg {
    bool          is_const = true;
    float         c = 0.f;                   // 常量值
    const Series* s = nullptr;               // 序列（列式）
};

// 列式求值：out 预分配为 n 根，函数只需填值
using DslFn = void (*)(const DslCtx& ctx, const Arg* args, int argc,
                       float* out, int n);

struct DslCtx {
    const fivts::Frame* frame = nullptr;     // 行情（供 CLOSE/OPEN 等内建变量取用）
    int                n = 0;                // = frame 行数
    float At(const Arg& a, int i) const;     // 取第 i 根的值（越界/空 → NaN）
};

} // namespace fivts_dsl
```

**为什么不用 `formula` 的 `FnImpl(ctx,args,argc,out,n)` 逐点签名**：
两者签名形状相同，但语义层次不同——`formula` 的实现是"每根重算整列"友好的（滑窗状态在函数内维护），`fiv_ts` 的算子是"整列批处理"。适配层要**自己维护滑窗状态**，把 `fiv_ts` 的整列算子拆成流式版本。

### 2.2 数据类型

沿用 `fiv_ts` 的既有规矩（`fiv_ts_indicator.h` 里的"两个类型焊死"规则）：

| 类别 | 类型 | 说明 |
|---|---|---|
| 价格类（O/H/L/C、指标输出） | `float` | 全程 float，禁止出现 double |
| 成交量/成交额类（V、VOL、AMOUNT） | `double` | 只有 VOL 指标可用 double |

DSL 层统一用 `float` 承载序列（与 `formula` 一致），`VOL`/`AMOUNT` 作为内建变量时在 `DslCtx` 层取 `double` 再转 `float`——**仅用于显示与比较，不参与价格运算**。

> 用户既有硬规则：**禁止使用 `double` 做数值计算**。DSL 适配层一律 `float`。

### 2.3 预热段语义（**已决策：选 fiv_ts 口径**）

| 函数 | 预热段（前 p-1 根） | 依据 |
|---|---|---|
| `MA(X,N)` / `SMA` | **扩展均值**：`s / cnt`（已有几根就除以几），无 NaN | `fiv_ts::sma` |
| `EMA(X,N)` | 第 0 根 = `X[0]`，从第 1 根起递推 | `fiv_ts::ema` |
| `STD(X,N)` | 扩展方差（样本数 = 已有根数） | `fiv_ts::rolling_std` |

**理由**：底座既然统一到 `fiv_ts`，DSL 与指标面板数值**必须 100% 一致**——用户在面板看到的 MA 和自己写的 `MA(CLOSE,5)` 应当完全相同，否则用户会怀疑系统。代价是前 p-1 根与通达信不同（通达信为 NaN），这是**已知且接受的差异**，记录于 §6。

> `fiv_ts::sma_strict`（前 p-1 根 NaN）保留可用，但**DSL 默认不用**。

### 2.4 NaN 语义

- `NaN` = 该位置**无有效值**（数据未就绪 / 未来函数作用不到）。
- **条件类函数**：条件值为 `NaN` → 视为**不成立**（`false`）。
- **数值类函数**：输入含 `NaN` → 该点输出 `NaN`（不传播错误值）。

**窗口类函数的 NaN 策略（按函数语义分三种，已由交叉验证实测确定）**：

| 类别 | 策略 | 函数 | 理由 |
|---|---|---|---|
| **窗口污染型** | 窗口内含任何 NaN → **该点输出 NaN** | `MA EMA STD DEVSQ AVEDEV` | 这些是"均值/离散度"，窗口内缺数据则统计量无意义。`formula` 同口径 |
| **有效值累加型** | NaN **不计入和、不清零**；当前点为 NaN → 该点输出 NaN | `SUM` | 语义是"有效值之和"，一个坏点不应让其它点全废。`formula` 同口径 |
| **极值清空型** | 遇 NaN **清空队列** → 队空时输出 NaN | `HHV LLV` | 单调队列无法跨越 NaN。`formula` 同口径 |

> ⚠️ 这三种策略**不可混用**。初版实现把三者都写成"跳过 NaN 继续累计"，交叉验证立刻暴露 6 个函数不一致（MA/SUM/HHV/LLV/STD/SMA）。详见 §7.2 实施记录。

**数值精度要求**：窗口方差类（`STD`）**必须用两遍算法**（先求窗口均值，再求离差平方和），不能用单遍 `E[X²]-E[X]²`——后者在大均值小波动时会灾难性抵消（实测偏差 0.013，而正确值应在 1e-6 量级）。

### 2.5 名称查找

**必须大小写不敏感**（通达信用 `_stricmp`，已从 `FUN_18009e090` 反编译确认）。

```cpp
const DslEntry* Lookup(const char* name);   // 内部用 _stricmp
```

> `formula::Lookup()` 用 `strcmp`（大小写敏感）——**这是 `formula` 的已知缺陷，不修**（它只是 oracle），但 `dsl/` 的实现必须用 `_stricmp`。这是两库语义差异之一，记录于 §6。

### 2.6 参数个数

`DslEntry { name, impl, min_args, max_args }`，`max_args = -1` 表示可变。
参数不足时输出全 `NaN`（不崩溃）。

---

## 3. 函数清单与语义

### 3.1 分类与实现方式

| 类别 | 实现方式 | 函数 |
|---|---|---|
| **A. 纯逐点数学** | 直接逐点运算 | `ABS SQRT MAX MIN SIN COS TAN ASIN ACOS ATAN LOG EXP POW INTPART ROUND CEILING FLOOR SIGN MOD` |
| **B. 窗口统计** | 复用 `fiv_ts` 算子 / 新写 O(N) 滑窗 | `MA EMA SMA SUM HHV LLV STD DEVSQ AVEDEV` |
| **C. 引用/时序** | 列式移位 | `REF REFX REFV` |
| **D. 条件/状态** | **全新写**（`fiv_ts` 无此能力） | `CROSS LONGCROSS IF IFC COUNT EVERY EXIST FILTER BARSLAST BARSLASTCOUNT BARSSINCE BARSSINCEN VALUEWHEN BACKSET CONST BETWEEN UPNDAY DOWNNDAY NDAY` |
| **E. 常量/位置** | 逐点常量 | `CURRBARSCOUNT TOTALBARSCOUNT ISLASTBAR DRAWNULL` |
| **F. 逻辑** | 逐点布尔 | `AND OR NOT` |
| **G. 时间** | 从 `Frame` 取 | `DATE TIME YEAR MONTH DAY HOUR MINUTE WEEKDAY` |

### 3.2 窗口统计的预热与 NaN 约定

预热段口径与 NaN 策略见 §2.3 / §2.4。汇总：

| 函数 | 预热段（i < N-1） | 窗口含 NaN |
|---|---|---|
| `MA` | **扩展均值**（有值） | 该点 NaN |
| `EMA` | 第 0 根 = X[0] | 该点 NaN（且 `prev` 复位） |
| `SMA` | 第 0 根 = X[0] | 该点 NaN（且 `prev` 复位） |
| `SUM` | **部分窗口也有值** | 当前点 NaN → 该点 NaN；不影响其它点 |
| `HHV`/`LLV` | NaN（窗口未满） | 队列清空 → 该点 NaN |
| `STD`/`DEVSQ`/`AVEDEV` | NaN（窗口未满） | 该点 NaN |

### 3.3 逐函数语义表

**B. 窗口统计**

| 函数 | 语义 | 与 fiv_ts 对应 |
|---|---|---|
| `MA(X,N)` | 窗口均值，扩展均值预热 | `sma` |
| `EMA(X,N)` | `alpha = 2/(N+1)`，第 0 根 = X[0] | `ema` |
| `SMA(X,N,M)` | 递归：`Y[i] = (M*X[i] + (N-M)*Y[i-1]) / N` | 新写（fiv_ts 无） |
| `SUM(X,N)` | 窗口求和；`N<=0` → 从首根累计 | 新写 |
| `HHV(X,N)` | 窗口最高值（单调队列 O(N)） | 新写 |
| `LLV(X,N)` | 窗口最低值（单调队列 O(N)） | 新写 |
| `STD(X,N)` | 窗口样本标准差（`ddof=1`，与 BOLL 面板一致） | `rolling_std`（显式传 `ddof=1`） |
| `DEVSQ(X,N)` | 窗口离差平方和 | 新写 |
| `AVEDEV(X,N)` | 窗口平均绝对偏差 | 新写 |

> `HHV/LLV` 是 `fiv_ts` 的**空白**（实测无 `rolling_max/rolling_min`），必须新写。

**C. 引用/时序**

| 函数 | 语义 |
|---|---|
| `REF(X,N)` | 第 i 根取 `X[i-N]`；`i<N` → NaN；`N<0` 视作 0 |
| `REFX(X,N)` | 第 i 根取 `X[i-N]`，`N` 可负（引用未来）；越界 → NaN |
| `REFV(X,N)` | 同 `REF` |

**D. 条件/状态**（语义照 `formula` 的通达信口径实现，但**用 fiv_ts 风格重写**）

| 函数 | 语义 |
|---|---|
| `CROSS(A,B)` | A 上穿 B：`A[i-1]<=B[i-1] && A[i]>B[i]`；涉及 NaN → 0；`i=0` → 0 |
| `LONGCROSS(A,B,N)` | 前 N 根 A 都在 B 之下，本根 A 上穿 B |
| `IF(COND,A,B)` | `COND` 非 0 取 A 否则取 B；`COND` 为 NaN → NaN |
| `COUNT(COND,N)` | 最近 N 根内 COND 成立的个数（滑窗计数） |
| `EVERY(COND,N)` | 最近 N 根 COND 全部成立 → 1；前 N-1 根 → NaN |
| `EXIST(COND,N)` | 最近 N 根内 COND 有成立 → 1；前 N-1 根 → NaN |
| `FILTER(COND,N)` | COND 成立时输出 1，其后 N-1 根输出 0（信号过滤） |
| `BARSLAST(COND)` | 距上一次 COND 成立的根数；从未成立 → NaN |
| `BARSLASTCOUNT(COND)` | COND 连续成立的根数（遇不成立清零） |
| `BARSSINCE(COND)` | 距第一次 COND 成立的根数；从未成立 → NaN |
| `BARSSINCEN(COND,N)` | 最近 N 根内距最近一次成立的根数 |
| `VALUEWHEN(COND,X)` | 上一次 COND 成立时的 X 值；未成立过 → NaN |
| `BACKSET(COND,N)` | **未来函数**：COND 成立处向前回填 N 根为 1 |
| `CONST(X)` | 最后一个有效值常量成序列 |
| `BETWEEN(V,A,B)` | `A<=V<=B` → 1 |
| `UPNDAY(X,N)`/`DOWNNDAY(X,N)`/`NDAY(A,B,N)` | 连续 N 根上涨/下跌/ A>B |

**E/F/G**：与 `formula` 现有实现一致（`CURRBARSCOUNT` = 距最后一根的根数等）。

### 3.4 内建变量（不是函数）

`CLOSE(C) OPEN(O) HIGH(H) LOW(L) VOL(V) VOLUME AMOUNT` —— 由 `DslCtx::frame` 直接取。
`AMOUNT` 在本地 `Frame` 中若无独立字段，按 `volume * close` 近似（**需在实现时核实 `Frame` 字段**）。

---

## 4. 内部实现约定

### 4.1 目录结构

```
src/indicators/fiv_ts/dsl/
  DslTypes.h        Arg / DslCtx / DslFn / DslEntry / NaN 工具
  DslOps.h/.cpp     窗口算子（滑窗状态机）：sma/ema/sum/hhv/llv/std/devsq
  DslCond.h/.cpp    条件/状态类函数（全新）
  DslMath.h/.cpp    A 类纯数学 + F 类逻辑
  DslRef.h/.cpp     C 类引用 + E/G 类常量与时间
  DslTable.h/.cpp   名称 → 实现 的注册表（_stricmp）
```

### 4.2 滑窗状态机模板

窗口类函数统一用"进一个出一个"结构（对齐 `fiv_ts` 的热循环风格）：

```cpp
template <typename T>
struct RollingWindow {
    std::vector<T> buf;      // 环形缓冲，存最近 N 个值
    int    head = 0;         // 下一个写入位置
    int    count = 0;        // 已累积个数
    T      sum = 0;          // 累加和
    // ...
};
```

### 4.3 NaN 追踪

窗口内 NaN 的处理统一走一个 `WindowAccumulator`：
- `push(x)`：`if (IsValid(x)) { sum += x; cnt++; }`
- `value()`：`cnt > 0 ? sum / cnt : NaN`

### 4.4 性能目标

单函数在 6000 根日线上的耗时目标 **< 0.05 ms**（O(N) 单遍）。
参照：`formula` 12 个指标全跑 0.890 ms（8748 根），`fiv_ts` 同量级或更快。

---

## 5. 验证方法（必须做）

### 5.1 与 `formula` 交叉验证

`formula` 是**独立实现**（不同作者视角、不同调用约定），因此可当 oracle：

- 对**两边都有**的函数（`MA/EMA/SUM/HHV/LLV/CROSS/COUNT/EVERY/EXIST/FILTER/BARSLAST/...`），用**同一组输入序列**跑两边，逐点比对。
- 允许的差异**仅限** §2.3 预热段口径（`MA/EMA/STD` 的前 p-1 根）。比对时对这些位置单独标注，不算失败。
- 差异超出 §2.3 范围 → **必须查清**，不许"看着差不多"。

### 5.2 自测用例清单

`tests/dsl_fn_test.cpp`（**已实现，58 项断言 + 29 组交叉验证，全通过**）：
1. 逐函数基本行为（正常路径）
2. 边界：空序列、单元素、全 NaN、含 NaN 的序列、`N=1`、`N>n`
3. 交叉验证：`dsl` vs `formula`（含 §2.3 差异标注）
4. 大小写不敏感：`ma` / `MA` / `Ma` / `cRoSs` 都能查到
5. 参数个数不足 → 全 NaN 而非崩溃
6. **注册表自洽性**：全表逐个反查都能命中（二分查找有效性的硬验证）

---

## 6. 与通达信的已知差异（**有意接受**）

| # | 差异 | 原因 | 影响 |
|---|---|---|---|
| D1 | `MA/EMA/STD` 预热段为扩展均值而非 NaN | 与 `fiv_ts` 指标面板一致（§2.3） | 仅前 p-1 根 |
| D2 | `KDJ` 等复合指标初值语义 | `fiv_ts::compute_kdj` 用 pandas 口径 | 待逐个核实（复合指标不在本层） |
| D3 | 名称查找大小写不敏感 | 通达信 `_stricmp` | **一致**（`formula` 才是缺陷方） |
| D4 | `STD` 用**样本口径 `ddof=1`** | 已核实：`fiv_ts_boll.cpp:12` 与 `fiv_ts_yz_volatility.cpp:45` 都用 `ddof=1`（对应 pandas `rolling(p).std()`），面板主力口径即此 | 与面板一致（`MA_INVERSE` 内部另用 `ddof=0`，那是它自己的特例，不影响 DSL） |
| D5 | `SUM` 的 NaN 语义为"有效值累加" | 与 `formula::SUM` 一致；`fiv_ts` 面板无对应场景 | 单点差异，不影响整体 |
| D6 | 未来函数（`BACKSET`/`REFX` 负 N）**默认可用** | 通达信默认也可用，只是绘图时提示 | 与通达信一致；建议后续加编译开关 |

---

## 7. 实施记录（S1~S3 已完成，2026-10-29）

### 7.1 交付物

| 项 | 状态 |
|---|---|
| `23_DSL函数底座规范.md`（本文） | ✅ |
| `src/indicators/fiv_ts/dsl/DslTypes.h` | ✅ Arg/DslCtx/DslFn/DslEntry + NaN 工具 |
| `src/indicators/fiv_ts/dsl/DslOps.{h,cpp}` | ✅ 窗口算子（滑窗状态机 + 单调队列） |
| `src/indicators/fiv_ts/dsl/DslCond.{h,cpp}` | ✅ 条件/状态类 16 个 + 引用 3 个 + 常量位置 5 个 |
| `src/indicators/fiv_ts/dsl/DslMath.{h,cpp}` | ✅ 纯数学 19 个 + 逻辑 3 个 |
| `src/indicators/fiv_ts/dsl/DslTable.{h,cpp}` | ✅ 注册表 58 项（`_stricmp` 语义 + 编译期升序断言） |
| `tests/dsl_fn_test.cpp` | ✅ 58 项断言 + 29 组交叉验证 |
| `build/build_dsl_test.bat` / `_gcc.bat` | ✅ 双编译脚本 |

**注册函数数：58**（A 纯数学 19 + B 窗口统计 9 + C 引用 3 + D 条件状态 19 + E 常量位置 5 + F 逻辑 3）

**验证结果**：`cl` + `gcc` 双编译通过，两产物均 **58/58 断言通过**，29 组交叉验证与 `formula` **逐点一致**。

### 7.2 实施中踩到的坑（都已修正，记录以防重犯）

| # | 坑 | 现象 | 根因 | 修法 |
|---|---|---|---|---|
| K1 | **注册表未按全局升序** | 二分查找静默查不到函数 | 我按**分类分组**排表，但二分要求**全局严格升序** | 重排 + 加 `static_assert` 编译期校验 |
| K2 | `static_assert` 无法对 `kTable` 求值 | MSVC C2131 | `DslEntry` 含函数指针 → 不是字面类型 | 独立维护 `constexpr const char* kNames[]` 做校验 + 数量一致性断言 |
| K3 | `WindowExtreme` 队列索引写错 | 极值结果错误 | 队列存了相对计数而非绝对下标，无法判断出窗 | 存绝对下标，队首按 `idx <= i - window_` 淘汰 |
| K4 | **NaN 策略一刀切** | 交叉验证 6 个函数不一致 | 误以为"跳过 NaN"是通用策略 | 按函数语义分三类（§2.4），逐个对齐 oracle |
| K5 | `SMA` 递推公式写错 | 16/200 点偏差 | 写成 `M*X + N*prev - M*prev`，代数式错误 | 改 `alpha = M/N`，`Y = alpha*X + (1-alpha)*Y'` |
| K6 | **`STD` 用单遍公式** | 186/200 点偏差，最大 0.013 | `E[X²]-E[X]²` 灾难性抵消 | 改两遍算法（先均值后离差平方和） |
| K7 | `Frame` 不在 `fivts` 命名空间 | 编译失败 C2653 | `ohlc.h` 里 `Frame` 是**全局**结构体 | 去掉 `fivts::` 前缀 |
| K8 | bat 脚本含中文注释 | cmd.exe 报乱码错误 | cp936 解析中文注释冲散命令流 | bat 全部改纯 ASCII（用户既有铁律） |
| K9 | 把 `.h` 传给 cl | LNK1107 | cl 试图编译头文件 | build 脚本只列 `.cpp` |

> K1/K4/K5/K6 都是**交叉验证机制抓出来的**，不是靠读代码看出来的——这证明 oracle 机制是有效的。

### 7.3 性能

- `MA`（200 根）：**0.001 ms/次**
- 所有函数均为 O(N) 单遍，无嵌套重扫。

### 7.4 下一步

S5（DSL 语法分析器 → AST）→ S6（求值器，调用本层）。

**S6 的接线约定已定**：
- 求值器按 AST 逐节点求值，每个节点产出一条 `Series`；
- 参数序列走 `Arg::S(&series)`，常量走 `Arg::C(v)`；
- 查表用 `fivts_dsl::Lookup()`（**已大小写不敏感**）；
- 绘图类函数（`DRAWTEXT`/`STICKLINE` 等）不在本层，走独立通道。

---

## 8. S4 词法分析器（已完成，2026-10-29）

### 8.1 交付物

| 文件 | 职责 |
|---|---|
| `src/dsl/Token.h` | 记号类型枚举 + Token 结构 + `TokenTypeName` |
| `src/dsl/Lexer.h` | `Tokenize` / `TokenizeOrEmpty` + `LexError` |
| `src/dsl/Lexer.cpp` | 扫描器实现 |
| `tests/dsl_lexer_test.cpp` | 81 项断言 + **996 条真实语料全量回归** |
| `build/build_dsl_lexer_test.bat` / `_gcc.bat` | 双编译脚本 |

### 8.2 记号集（全部有实证）

| 类别 | 记号 | 依据 |
|---|---|---|
| 运算符 | `+ - * / % ^ = == != <> < <= > >= && \|\| !` | TCalc64 记号池 `0xF3ECC` + 语料统计 |
| 分隔符 | `:= : , ; ( ) [ ] { }` | 语料统计（`:` 996、`;` 939、`(` 1872） |
| 成员访问 | `.` | `KDJ.K`(2)、`SAR.SAR`(3) |
| 周期后缀 | `#` + 标识符 | `#WEEK`(2)、`#1`(3)、`#2`(1)、`Param#N` |
| 数字 | 整数 / 小数 | **无科学计数法**（语料 0 例） |
| 字符串 | `'...'` | `' '`(2)、`'399001'`(1) |
| 标识符 | `[A-Za-z_][A-Za-z0-9_]*` | 语料 831 种不同标识符 |

**关键字不单独分类**：`AND`/`OR`/`NOT` 统一作 `kIdentifier`，由语法阶段按上下文判定（记号池里它们与普通名字混排）。

### 8.3 关键设计决策

| 决策 | 理由 |
|---|---|
| 标识符**统一转大写**保存（另存 raw 原文） | 通达信大小写不敏感（`_stricmp` 已从 `FUN_18009e090` 确认） |
| **`{ }` 是跨行块注释**（官方语法：`{ 简单均线指标 }`），**未闭合不报错** | 见下方 §8.3 的详细论证（初版曾误判为"块定界符"，已推翻） |
| `.` 单独成记号 | 成员访问（`KDJ.K`）≠ 小数点；小数点归入数字 |
| `$` 单独成记号 | 跨品种引用 `"000001$CLOSE"`（语料 0 例但官方语法有） |
| 词法器只分类，不判名字合法性 | 函数是否存在由求值阶段负责，职责分离 |

### 8.3 `{ }` 语义的定案（**初版结论被推翻，已修正**）

**初版误判**：曾据"语料 35 处 `{` 全在行尾、0 个 `}`"推断 `{` 是**多行公式块定界符**。

**推翻依据（三条独立证据交叉）**：

1. **官方语法**：通达信公式编辑器明确 `{ }` 是注释（示例 `{ 简单均线指标 }`）。
2. **语料上下文**：第 0 行 `A0:=...;{` 的**下一行是 `A10:=CROSS(`** —— 括号未闭合。
   若 `{` 是定界符，`CROSS(` 就是一条残缺语句；若是注释，它本就是注释块里的文字。
   其余 33 处的下一行都是完整语句（那些 `{` 的注释块在更后面被切掉）。
3. **记号数回归**：把 `{` 当注释后，语料累计记号从 **16839 → 16804**（正好少 35 个），
   扫描仍 0 失败——与"{ 是注释、其内容被跳过"完全吻合。

**最终处理**：
- `{` 开始注释，**一直吞到 `}`（可跨行）**，内容不产生记号。
- 若到文件末尾仍未闭合（语料按定长切块的必然产物），**吞掉剩余且不报错**。

> 教训：静态语料的"表象特征"（`{` 全在行尾、0 个 `}`）容易导向错误结论。
> **官方文档 + 上下文推理 + 记号数回归**三条证据交叉才能定案。

### 8.4 语料回归基线（可作后续回归基准）

```
语料 996 条（_tools/calc_formulas.txt）
累计记号 16804 个
扫描失败 0 条（脏数据 1 条已剔除）
记号分布：标识符 5473、数字 1529、字符串 3、周期符# 6
```

**脏数据说明**：语料第 361 行是 `G:\Microsoft Visual Studio 10.0\VC\atlmfc\include\afxwin1.inl`
——抽取时混入的**文件路径**，非公式内容。自测按"含 `:\` 或第 2 字符是 `:`"识别并剔除。

### 8.5 实施中踩到的坑

| # | 坑 | 现象 | 修法 |
|---|---|---|---|
| L1 | **误把 `{ }` 当块定界符** | 当成记号，导致注释内容被当公式解析 | 官方文档 + 语料上下文（`CROSS(` 未闭合）+ 记号数回归三证交叉，改回跨行块注释 |
| L2 | **漏了 `.` 记号** | 6 条语料扫不过（`KDJ.K` 等） | 补 `kDot`，成员访问与小数点分开 |
| L3 | 测试断言漏算 `kEnd` | 记号数差 1 | 注释里写明"记号数含末尾 kEnd" |

> L1 是**靠语料统计推翻的**——如果只读 TCalc64 记号池（里面没有 `/* */`）就没想到这层。

### 8.6 运算符优先级（**S5 的直接输入，官方文档实证**）

三份独立资料一致给出的通达信优先级表（从高到低）：

| 优先级 | 运算符 | 说明 |
|---|---|---|
| 1 | `( )` | 括号（改变运算顺序） |
| 2 | `NOT`、一元 `-` | 逻辑非 / 取负 |
| 3 | `*` `/`（及 `%`） | 乘除模 |
| 4 | `+` `-` | 加减 |
| 5 | `>` `<` `>=` `<=` `=` `!=` `<>` | 比较运算（**不支持链式比较**：`MA5>MA10>MA20` 是语法错误，须写成 `MA5>MA10 AND MA10>MA20`） |
| 6 | `AND` `OR` | 逻辑运算。**`AND` 优先于 `OR`**（`A AND B OR C` ≡ `(A AND B) OR C`） |
| 7 | `:=` `:` | 赋值 / 输出（**语句层**，不参与表达式内部运算） |

口诀：**括号 > 算术 > 比较 > 逻辑**。

**补充事实**：
- `=` 是**比较运算符**（不是赋值！），赋值只有 `:=`（不输出）和 `:`（输出并画线）。
- `AND`/`OR`/`NOT` 与 `&&`/`||`/`!` **等价**（记号池里两者并存）。
- 线型修饰符（`COLORRED` / `LINETHICK2` / `NODRAW` / `STICK`）**不是运算符**，
  是赋值语句末尾逗号后的绘图属性，不参与数值运算、不改变序列本身的值。

**反编译侧印证**：编译核心里"记号类型 → 运算符名"的查表
（`param_1 + 0x100410 + type*0x13`，见 `decompiled_calc/01_FUN_18009e090.c:915`）
证明**记号类型序即优先级序**——编译器按类型号分派，类型号由记号池顺序决定
（TCalc64 记号池 `0xF3ECC` 起：`OR AND || ] [ != == <> <= >= :=`，`||`/`OR` 在最前 = 最低优先级），
与上表完全吻合。

> 注：优先级表**无法从 DLL 静态镜像挖出**——`DAT_180434610`（各类别条目数）与
> `DAT_1804345e8`（字符串指针数组）在文件镜像里**全为 0**（运行时初始化填充），
> 且这两个地址在当前安装的 `C:\new_tdx64\TCalc64.dll` 里**落在所有 PE 段之外**
> （反编译工程用的是另一个版本的 DLL）。已用 Ghidra headless 导出确认全 0。

### 8.7 下一步

S5 语法分析器 → AST。**已定**：
- 优先级按 §8.6 的表；
- `AND`/`OR`/`NOT` 与 `&&`/`||`/`!` 等价；
- `=` 是比较运算符；
- `:=` 不输出、`:` 输出并画线；
- 绘图属性挂在输出语句末尾。

**仍待定的语义问题**：
1. ~~`AND`/`OR` 作为逻辑运算 vs 变量名的歧义消解~~ → **已定**（见 §8.8）
2. 输出线 `:` 的画线属性与主图/副图归属规则

### 8.8 `AND`/`OR`/`NOT` 的歧义消解（**已定：保留字，不可用作变量名**）

**语料实证**（996 条）：

| 检查项 | 结果 |
|---|---|
| `AND`/`OR`/`NOT` 出现在赋值号左侧（当变量名的迹象） | **0 例**（5 个正则误匹配全是 `NOT(`，前面是 `:=`） |
| `AND`/`OR` 后面跟 `(`（像函数调用） | **0 例**（15 个 `(` 全部来自 `NOT(`） |
| 前一个字符分布 | 空格 182 / `=` 5 / `(` 4 —— 全是运算符上下文 |
| 后一个字符分布 | 空格 176 / `(` 15（`NOT(`）—— 全是运算符上下文 |

**结论**：`AND` / `OR` / `NOT` 是**保留字**，不参与标识符命名空间。
消解规则**与上下文无关**：标识符文本等于 `AND`/`OR`/`NOT`（整词、忽略大小写）→ 一律当运算符。

> 注意 `NOTEXT21` / `NOTEXT2` 这类标识符**不受影响**——按整词匹配，`NOTEXT21` ≠ `NOT`。
> 语料里 `AND`(143) / `OR`(32) / `NOT` 出现极频繁，全是运算符用法。
