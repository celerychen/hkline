# 因子库指标 C++ 重实现 —— 全量交叉验证报告

生成时间：2026-10-26
工程位置：`hqaiquant/cpp/`（独立工程，**未改动任何后端 Python 代码**）

## 1. 结论

**20 个指标全部通过验证**（19 个界面指标 + ATR 基础模块），`compare.py` 与 `audit.py` 双判定均为 ALL PASS / ALL OK，零超差点，且每列都被实际覆盖（无静默跳过）。

| 判定脚本 | 结果 |
|---|---|
| `compare.py`（浮点容差 + 字符串列精确比对） | **ALL PASS**（20/20） |
| `audit.py`（列覆盖 + 点数完整性 + 逐点比对） | **AUDIT ALL OK**（20/20） |
| 汇总比对点数 | 47,140 个数据点，超差 0 |

## 2. 指标清单与验证结果

| 指标 | 基准参数 | 比对点数 | max_abs | max_rel | 超差 | 结论 |
|---|---|---|---|---|---|---|
| ATR *(基础模块)* | period=14 | 1187 | 7.143e-05 | 3.580e-06 | 0 | PASS |
| MA | periods=5,10,20,30,60 | 3480 | 5.500e-03 | 4.185e-06 | 0 | PASS |
| EMA | periods=5,10,20,30,60 | 3600 | 6.195e-03 | 4.332e-06 | 0 | PASS |
| IIR | periods=5..60, beta=0.25 | 3600 | 2.898e-02 | 2.072e-05 | 0 | PASS |
| ONE_EURO | periods=5..60, beta=0.05 | 3600 | 5.082e-03 | 4.212e-06 | 0 | PASS |
| JMA | periods=7,14,28, phase=0 | 2354 | 5.157e-03 | 4.239e-06 | 0 | PASS |
| MACD | 12,26,9 ma_type=EMA atr_norm=False | 2400 | 9.613e-04 | 3.331e-02 | 0 | PASS |
| MA_SLOPE | periods=5..60, ma_type=MA, beta=0.25 | 3470 | 1.005e-03 | 9.863e-02 | 0 | PASS |
| RSI | periods=5,10,20,30,60 | 3595 | 2.850e-03 | 7.536e-05 | 0 | PASS |
| BOLL | period=20, std_dev=2 | 2343 | 5.216e-03 | 4.364e-06 | 0 | PASS |
| KDJ | period=9 | 2376 | 5.750e-04 | 5.359e-04 | 0 | PASS |
| VOL | periods=5,10,20,30,60 | 3480 | 4.700e+01 | 3.945e-06 | 0 | PASS |
| RSRS | N=18, M=600 | 1748 | 5.000e-06 | 4.985e-06 | 0 | PASS |
| YZ_VOLATILITY | window=20, annualize=False | 1180 | 6.830e-08 | 6.048e-06 | 0 | PASS |
| CHOP | window=14, ma_type=MA, ma_period=9 | 1766 | 1.293e-04 | 2.943e-06 | 0 | PASS |
| DMX | window=14, ma_type=EMA | 1200 | 4.233e-06 | 3.669e-04 | 0 | PASS |
| DONCHIAN | window=20 | 2343 | 5.000e-03 | 4.141e-06 | 0 | PASS |
| MA_INVERSE | ma_type=MA, N=20, M=60, dist=GAUSS, smooth=JMA | 2221 | 5.000e-03 | 3.419e-05 | 0 | PASS |
| ZIGZAG | depth=12, deviation=5, backstep=3 | 651 | 5.000e-05 | 3.673e-08 | 0 | PASS |
| SUPERTREND | atr_period=10, multiplier=3.0 | 2986 | 5.000e-03 | 4.382e-06 | 0 | PASS |

> MACD / MA_SLOPE / DMX / VOL 的 max_rel 偏大（1e-2 ~ 1e-1 量级），原因是**输出值本身接近 0**（如 MACD 柱、斜率角接近 0），相对误差在零点附近天然放大；其绝对误差分别为 9.6e-4、1.0e-3、4.2e-6、4.7e+1（VOL 基数量级为亿级），均在合理舍入范围内，故未判定超差。

## 3. 范围说明：CHAN（缠论）不纳入 C++ 范围

- `chan.py` 是 263 行薄适配层，真正的算法在外部开源框架 `backend/chan.py-main`（7223 行 Python，含分型/笔/线段/中枢/买卖点）。
- C++ "重实现"意味着重写整套外部框架，成本与失配风险均最高。**按用户决策，CHAN 保持 Python 原样，标注为范围外。**

## 4. 第三方库依赖的处理（重写数学，不引库）

因子库里依赖第三方库的指标共 3 个，全部用 C++ 自研替代，未引入任何外部库：

| 指标 | Python 依赖 | C++ 替代方案 |
|---|---|---|
| IIR | `scipy.signal.lfilter` / `lfilter_zi` | 自研 `lfilter2`（转置直接 II 型状态方程）+ 稳态初值闭式：`z0=(b1+b2−b0(a1+a2))/(1+a1+a2)`，`z1=b2−a2·b0−a2·z0`，再乘 `data[0]` |
| MA_INVERSE | `scipy.stats.norm.cdf` | `0.5*(1+std::erf(x/√2))`（`norm_cdf`） |
| RSRS | `ts_regression.ts_linear_regress`（依赖 numba，仅 JIT 加速） | 自研滚动最小二乘（斜率/截距/R²），numba 与算法无关 |

## 5. 验收方法与其有效性证明

### 5.1 验收流程
1. `gen_baseline.py`：用本机 `tdx2026` 环境跑现有 Python 指标，在固定样本上产 `baseline/<NAME>.csv`（即唯一真值来源）。
2. `make <NAME>`：用 gcc 单独编译该指标的验证驱动并运行，输出 `out/<NAME>.csv`。
3. `compare.py`：按日期对齐做容差比对；`audit.py`：补充结构完整性校验。

样本：`data/sample.csv`，茅台 sh600519 日线 600 根（含 `amount` 列）。

### 5.2 发现并修复的"假绿"漏洞（重要）
初版验收出现过 **伪 PASS**：ZIGZAG 的输出被写成 `ZZ_tentative`、`ZZ_direction`（与基准列名 `tentative`、`direction` 不符），而 `compare.py` 只比对"两边都有的列"，缺列被**静默跳过**——比对点数从应有的 651 掉到 26，却仍然判定 PASS。

修复：
1. ZIGZAG 改为输出与基准**同名同值**的列（`True/False`、`up/down`），不再改名规避；
2. `compare.py` 支持**字符串列精确比对**（此前遇到非数值列会因 `float("False")` 崩溃）；
3. 新增 `audit.py`，校验 **列覆盖 + 点数完整性**（期望点数 = 基准非 NaN 单元格数），从机制上堵住漏检；`compare.py` 也补了缺列告警。

修复后 ZIGZAG 比对点数 26 → **651**，且 `tentative`/`direction` 两列真正进入验收。

### 5.3 变异测试（证明验收确有判别力）
仅为"测试通过"不足以说明正确。向源码注入一个真实 bug 验证判别力：

- 注入：把 MA 的均线周期 `sma<float>(close, p)` 改为 `sma<float>(close, p + 1)`（典型 off-by-one）。
- 结果：`compare.py` → **FAIL，2739 个超差点，max_abs=45.67**；`audit.py` → **FAIL**，并额外发现点数由 3480 掉到 3475。
- 干净源码：PASS（3480 点，max_abs=5.5e-03）。

结论：验收流程对微小算法偏差敏感，不是空壳。

## 6. 性能：滚动窗口的复杂度

RSRS 有两处滑动窗口，原先都是"每根 K 线把整个窗口重扫一遍"，即 **O(n·N + n·M)**。实测（2 万根合成日线，N=18）：

| 阶段 | 改前 | 改后 | 说明 |
|---|---|---|---|
| 回归段（N=18，5 个窗口和） | 0.014 us/根 | 0.014 us/根 | 未改，见下 |
| 标准化段（M=600） | 1.11 us/根 | 0.02 us/根 | 改为 O(1) 滑窗 |
| 合计（M=600） | 1.12 us/根 | **0.034 us/根**（33×） | |
| 合计（M=6000） | 10.09 us/根 | **0.029 us/根**（348×） | 改后与 M 无关 |

**改法**：标准化段在窗口内维护 `cnt / Σx / Σx²` 三个量，右端进一个、左端出一个，两趟 O(M) 循环降为每根一次加减；`M` 不再是成本因子。

**精度**：累加用 **double**——这不是"过度保守升精度"，而是对齐 pandas 的累加口径（pandas 的 rolling 聚合内部用 float64 累加器，输入/输出 dtype 仍是 float32）。实测把累加改成 float32：与基准偏 **5.705e-02、3 个超差点 → FAIL**；double：偏 **5.0e-06**（约 200 倍余量）→ PASS。20 万根对拍"每窗重算"参照实现，`max_abs = 0`、NaN 判定完全一致，无累加漂移。样本比对结果与改前逐位相同（1748 点，max_abs=5.0e-06）。

> ⚠ RSRS 两段的"正确 dtype"恰好相反，但都不是随意选的：回归段 5 个和**必须 float32**（numba 对 float32 数组求和），标准化段 Σx/Σx² **必须 double**（pandas 内部 float64 累加）。若将来要严格"纯价格全 float32"，需连基准一起改成 float32 累加口径。

**为什么回归段不能同样 O(1)**：窗口内 5 个和必须按 **float32 顺序累加**才能与 numba 基准对齐；改成 double 增量/前缀和虽然"更准"，但 `numer`/`denom` 存在约 1e3 量级抵消，float32 与 double 的差异被同倍放大——真实样本上 `beta` 实测偏 **1.88e-02（相对 1.5%）**，远超 1e-3 容差，会直接判定 FAIL。该段只占优化后总耗时的约 40%（0.014/0.034 us/根），不值得为这点耗时牺牲可验证性。

> 顺带说明：这里复刻的 float32 误差是**基准自身的误差**。若将来 RSRS 以 C++ 作为生产实现（不再需要与 Python 逐位对齐），应改用 double + O(1) 前缀和——既更快也更准，届时同步更新基准即可。

### 6.1 公共窗口算子：均值 / 标准差 / 极值

三个算子原先都带"每窗重扫 + 循环内判断"，已全部改为滑窗：

| 算子 | 原实现 | 现实现 | 复杂度 |
|---|---|---|---|
| `sma` / `sma_from` | 单循环 + 两个 `if` | 三段式（预热 → 首窗 → 热循环），`s += x[i] - x[i-p]` | O(n) |
| `rolling_std` / `_from` | 滑窗求和后**每窗再扫 p 点** | 以锚点中心化维护 Σd、Σd²，锚点每 p 根重定位一次 | **O(n·p) → O(n)**（摊还） |
| `fiv_ts_max` / `fiv_ts_min` | 每窗扫 p 点 | 分块前后缀（van Herk / Gil-Werman） | **O(n·p) → O(n)** |

**全程 float32，累加器不做任何强转。**

**方差为什么不能直接滑窗平方和**：`Σx² - (Σx)²/p` 在 float32 下会灾难性相消（价格 690、窗口标准差 15 时放大 ~2e3 倍），实测相对误差 1.4e-3 → BOLL 330 点超差。改用**锚点中心化**后解决：以 c 为锚维护 `Σd`、`Σd²`（`d = x - c`），`c` 每 p 根重置为当前窗口首值，使 `d` 的量级始终是"窗口内波动"而非价格本身。实测相对误差 **1.3e-5**（600 根）/ 8.7e-5（20 万根），仍远优于容差。

**均值不做定点重算**：Σx 在 float32 下 600 根的漂移只有 1e-7；反之若像方差那样每 p 根重算，会在 MA 上引入周期跳变，被 `MA_SLOPE`（`MA[i]-MA[i-2]` 差分）放大 → 实测 13 个超差点。

**提速**（20 万根，取 5 次最优）：

| 窗口 p | 标准差 | 滚动最大值 |
|---|---|---|
| 20 | 3.3× | **8.1×** |
| 60 | 6.4× | **24.4×** |
| 250 | **29×** | **105.7×** |

改后耗时与 p 基本无关。

### 6.2 全指标不输出前导 NaN（预热段用扩展窗口 / 独立回填）

**除两个"结构性空值"外，20 个指标的前导空值全部清零。**（当前实测：只有 `SUPERTREND_SIGNAL` 和 `ZIGZAG` 还有）

| 指标 | 改动前前导 NaN | 现在的做法 |
|---|---|---|
| `MA` / `BOLL` | 4 / 3 | `sma`、`rolling_std` 预热段用扩展窗口 |
| `EMA` / `ONE_EURO` | 无 | 本就从 `y[0]=x[0]` 起递推 |
| `IIR` | 无 | 稳态初值（`lfilter_zi` 等价），等价于"滤波器已运行无穷久" |
| `JMA` | 6/13/27 | 去掉 Python 末尾的人为遮蔽 `jma[:length-1]=np.nan`（递推本身每根都有值） |
| `ATR` | 13 | 改用无 NaN 的 `sma`（TR 的扩展均值） |
| `CHOP` | 13 / 21 | 滚动和 / 滚动极值都换成扩展窗口；`CHOP_MA` 随之从第 1 根起 |
| `DONCHIAN` | 19 | `fiv_ts_max/min` 改为扩展语义 |
| `YZ_VOLATILITY` | 20 | 输出映射从"只出完整窗口"改成从第 1 根起重映射（`out[0]=0`：单根方差为 0） |
| `MA_SLOPE` | 2 | 第 1 根斜率 0；第 2 根用 1 根滞后（`REF(A1,1)`） |
| `RSI` | 1 | 第 1 根无前收，取中性 50 |
| `KDJ` | 8 | 见下"递推型" |
| `SUPERTREND` | 9 | 见下"递推型" |
| `MA_INVERSE` | 78 / 19 / 82 | `MA` 改无 NaN 版；`sma_from`/`rolling_std_from` 预热改扩展；`std==0` 时 z 取 0（CDF=0.5）；平滑种子仍钉在 Python 起点 |
| `RSRS` | 17 / 17 / 18 | beta 预热用扩展回归（单点取斜率 1、`beta_r2`=0）；zscore 正式段仍基于严格 beta |

**递推型指标（KDJ / SUPERTREND / MA_INVERSE 的平滑）为什么不能简单扩窗**
它们的值是递推出来的（`K←K[i-1]`、棘轮轨道、JMA 滤波），种子点一提前，**后面全部数值都会变**，就不满足"第 p 根之后与原来一致"。所以采用**两段法**：

- **正式段**（下标 ≥ Python 的 lookback，如 KDJ 的 `period-1`、SuperTrend 的 `atr_period-1`、MA_INVERSE 平滑的 `N+M-2`）：照原样从该点递推，值逐位不变；
- **预热段**（前面的空位）：用同一个递推但只喂"当时已有的数据"独立算一遍，仅用于填空。

代价是正式段起点会有一条可见接缝（KDJ 最明显，第 9 根 `K=D=RSV`）。这是"保持历史值不变"与"填满前导"的必然取舍。

**`sma` / `rolling_std` 的扩展窗口做法**

- 均值：`out[i] = Σx[0..i] / (i+1)`，`i >= p-1` 起与原滑窗**完全一致**（MA5 第 5 根 = 1701.01，与 pandas 的 1701.014 相同）；
- 方差：样本数取 `i+1`，`ddof=1` 且只有 1 根时输出 0，同样 `i >= p-1` 起一致。

**保留的严格版**：`sma_strict`（前导 NaN，等同 pandas rolling）、`fiv_ts_max_strict` / `fiv_ts_min_strict`。当前指标已不调用它们，保留作"需要复刻 pandas `min_periods=window` 语义"的备选。

**仍带空值的两处（不是预热，无法也不该填）**

- `SUPERTREND_SIGNAL`：只在方向翻转时才有值，前 20 根没翻转 → 空；
- `ZIGZAG` 的 `zigzag` / `direction`：之字转向需要 `depth` 根才能确认第一个转折点，前面没有转折点 → 空。

**比对口径**：`compare.py` / `audit.py` 为**基准为 NaN 的位置不约束**（统计为"预热额外值"），基准有值而 C++ 为空仍判错——正对应"第 p 根之后一致即可"的验收要求。当前预热额外值合计：MA 120、MA_SLOPE 130、MA_INVERSE 179、BOLL/DONCHIAN 各 57、JMA 46、SUPERTREND 36、CHOP 34、KDJ 24、YZ 20、ATR 13、RSI 5。

**验证**：`compare.py` **ALL PASS**（零超差）、`audit.py` **ALL OK**。

## 7. 数据类型审计（float32 规则）

规则：**除成交量相关指标外，输入/输出均为 32 位 float，内部非必要不得转 double。**

检查手段（两层，后者是权威判据）：
1. 逐文件扫描 `double` 关键字与裸双精度字面量（`1.0` 而非 `1.0f`，会隐式把整条 float 表达式提升为 double）；
2. 全部指标源用 `-Wdouble-promotion -Wconversion` 编译，**零告警**。

| 分类 | 指标 | 结论 |
|---|---|---|
| 纯价格 · 全 float32 | ATR, MA, EMA, IIR, ONE_EURO, JMA, MACD, MA_SLOPE, RSI, BOLL, KDJ, MA_INVERSE, YZ_VOLATILITY, CHOP, DMX, DONCHIAN, ZIGZAG, SUPERTREND | 输入/输出/内部全 float，`-Wdouble-promotion` 无告警 |
| 成交量相关 | VOL | volume/amount 与均线用 double（符合规则） |
| **例外（已实证必要）** | RSRS | 见下 |

**本次清掉的 double（都是非必要）**：

| 文件 | 原写法 | 改为 | 影响 |
|---|---|---|---|
| MA_INVERSE | `std::erf(double)` 版 `norm_cdf`、`rank_avg`、`z` | `std::erff` / float 运算 | max_rel 不变（3.419e-05） |
| IIR | 系数推导 + 稳态初值用 double 标量 | 全 float | **更准**：5.46e-5 → 2.07e-5 |
| JMA | `std::log(std::sqrt((double)ln))/std::log(2.0)` | `std::log(std::sqrt(ln))/std::log(2.0f)`（float 重载） | 不变 |
| YZ_VOLATILITY | `0.34/(1.34+(double)(w+1)/(double)(w-1))` | float 常数 | 不变 |
| CHOP | `(float)std::log10((double)window)` | `std::log10((float)window)` | 不变 |

**RSRS 保留的 double 及理由（实测，非保守）**：
- 回归段 `numer/denom/ss_res` 用 double：Python 侧是 numba，`int64 window × float32 数组` 按 numpy 规则提升为 float64；改成 float32 会与基准偏 1.88e-2。
- 标准化段 `Σx/Σx²` 用 double：pandas 的 rolling 聚合内部是 float64 累加器；改成 float32 实测偏 5.705e-02、3 个超差点 → FAIL。
- 这两处的 double 已是"必要性"的下限，无进一步收缩空间（除非连基准口径一起改）。

> 说明：`csv::write_result` 的参数是 `vector<vector<double>>`，那只是 CSV 格式化出口，指标的**存储值本身就是 float**（float→double 为无损提升），不构成计算精度提升。

## 8. 指标策略层（对齐 Python 的设计模式）

Python 侧用**策略模式 + 注册表**组织指标（`BaseIndicator` + `@IndicatorRegistry.register` + `IndicatorRegistry.create`）。C++ 初版是 20 个散装自由函数，签名三种混用（`vector<float>` 返回、出参、自定义 struct），**没有**遵循该模式；现已补齐，内核一行未改。

| 角色 | Python | C++ |
|---|---|---|
| 策略基类 | `BaseIndicator.compute(df, params)` | `fivts::Indicator::compute(bars, params) -> Table` |
| 注册表（单例） | `IndicatorRegistry` | `fivts::Registry::instance()` |
| 注册语法 | `@IndicatorRegistry.register("MA")` | `FIVTS_REGISTER("MA", MaIndicator)`（静态自注册） |
| 参数 | `params: dict` | `fivts::Params`（字符串键值 + 类型化读取：`get_int/get_float/get_bool/get_str/get_periods`） |
| 结果 | `DataFrame` | `fivts::Table`：`num`（float 列）+ `vol`（成交量列，double，仅 VOL）+ `str`（字符串列） |

新增文件：`include/fiv_ts_indicator.h`、`src/fiv_ts_indicator.cpp`、`src/fiv_ts_adapters.cpp`、`tests/fiv_ts_run.cpp`。

**等价性证明**：`make run-all` 用统一接口把 20 个指标全跑一遍，输出与 20 个原逐指标驱动**逐字节相同（20/20）**，`compare.py` ALL PASS、`audit.py` ALL OK。

**新增一个指标的成本**（对外接口零改动）：
1. 写内核 `compute_xxx`（纯函数，不管参数解析/列名）；
2. 在 `fiv_ts_adapters.cpp` 加 8~12 行适配器 + 一行 `FIVTS_REGISTER`；
3. 结束——`Registry::create("XXX")` 即可用，`--list` 自动包含。

```bash
./bin/fiv_ts_run --list                                   # 列出已注册指标
./bin/fiv_ts_run MA data/sample.csv out/MA.csv            # 默认参数
./bin/fiv_ts_run MA data/sample.csv /tmp/m.csv periods=7,21   # 覆盖参数
./bin/fiv_ts_run NOPE data/sample.csv /tmp/x.csv          # 报错并列出可用指标（与 Python 一致）
```

### 8.1 数据与结果的内存布局（列式，零逐行拷贝）

初版是「行式 `vector<Bar>` 读盘 → 每算一个指标就 `push_back` 拆一份列 → 结果塞 `vector<vector<double>>` 逐行输出」，三处都在做无谓复制与堆分配。现已改成**一开头就是列式**：

| 环节 | 初版 | 现在 |
|---|---|---|
| 读盘 | `vector<Bar>`（行式），再逐行拆列 | `Frame`（列式），`read_frame` 一次解析直接填 `open/high/low/close/volume/amount` |
| 计算 | 每个指标各自 `push_back` 复制一份列 | 内核签名本就是 `const vector<float>&`，直接吃 `frame.high/low/close`，**零拷贝** |
| 回显列 | `close` 再复制一份进结果 | 结果列**借用**输入列（`Column::ref`），不复制 |
| 输出 | `vector<vector<double>>`：n 行 = n 次堆分配 | 按行遍历、按列取值直写文件，**0 个中间行容器** |
| 日期 | 每个 Table 复制一份 date 字符串数组 | 直接用 `frame.date` |

实测（2 万根 × 6 列，统计 `operator new`）：

```
旧模式（行式 + 逐行 push + vector<vector<double>>）: 80017 次堆分配, 4766.0 KB
新模式（Frame 列式 + ColumnRef 借用）              :    14 次堆分配, 1488.7 KB
```

分配次数 **80017 → 14**（≈5700×），峰值内存降 3.2×；输出逐字节不变（20/20）。

> 顺带删除了 20 个逐指标测试驱动（每个 40~60 行、内容 90% 相同，正是"读成行式再逐行 push"的来源）。现在统一走 `bin/fiv_ts_run`，`make <NAME>` 仍可单独验某一个。

### 8.2 第二轮：逐处清理残余拷贝

第一轮之后仍有隐性复制，逐处清理（全部通过 `operator new` 计数验证，输出逐字节不变）：

| 问题 | 位置 | 改法 |
|---|---|---|
| 整列复制 | 适配器 4 处 `const std::vector<float> c = f.close;` | 直接传 `f.close` |
| 结果被 `const` 挡住 move | MACD/KDJ/CHOP/RSRS/SUPERTREND 共 11 个字段按值 add | 去 `const` + `std::move` |
| 多周期结果按值 add | IIR 的 `out[k]`、MA_INVERSE 的 `q`/`sm` | `std::move` |
| **每行一个 `stringstream`** | `csv::read_frame` | 指针 + `strtod` 直接切分，零逐行分配 |
| 中间列 `delta` | RSI | 折叠进 gain/loss 循环，少一列 |
| 切后缀再滚动（tail copy） | RSI/KDJ 的 `ewm_skipnan`（各 1 处）、CHOP（2 处）、MA_INVERSE（2 处） | `common.hpp` **新增** `sma_from/ema_from/rolling_std_from`（按偏移滚动，不改原算子），直接吃原数组 |
| 列数组逐次扩容 | `Table` | 构造时 `reserve` |
| gain/loss 按周期重算 5 遍 | RSI | 新增 `compute_rsi_multi`：gain/loss 只算一遍 |

效果（`operator new` 计数）：

| 场景 | 清理前 | 清理后 |
|---|---|---|
| `read_frame`（600 行） | 682 次 | **80 次** |
| `read_frame`（20,000 行） | 20,117 次 | **115 次** |
| 20 个指标合计（600 行） | 325 次 | **265 次** |
| RSI（5 周期） | 56 次 / 123 KB | **22 次 / 41 KB** |
| KDJ | 18 次 | 11 次 |
| SUPERTREND | 16 次 | 10 次 |
| MACD | 12 次 | 9 次 |

剩余分配基本都是**每输出列一次**（结果总得落在某个 vector 里）与读盘的向量扩容，属必要开销。

## 9. 工程约定

- **文件命名**：`src/fiv_ts_<name>.cpp` + `include/fiv_ts_<name>.h`，**文件名全小写**（如 `fiv_ts_iir.cpp`、`fiv_ts_ma_slope.cpp`、`fiv_ts_yz_volatility.cpp`）。指标**注册名/指标名仍大写**（`Registry::create("IIR")`、`make IIR`、`out/IIR.csv`）。共享基础设施 `common.hpp` / `ohlc.h` / `csv.cpp` / `fiv_ts_indicator.*` / `fiv_ts_adapters.cpp` 不加指标前缀。验证驱动统一为 `tests/fiv_ts_run.cpp`。
- **数据类型**：`Frame` 中 `open/high/low/close` 为 **float**，`volume/amount` 为 **double**。**内部计算类型跟随数据**——纯价格指标全程 float，仅 VOL 用 double；公共算子 `sma`/`ema`/`rolling_std` 为模板，按实例化类型决定精度。输出侧用**类型强制**：`Table::num` 只能是 `Column`（float），double 只有 `VolColumn`（`Table::vol`）这一个入口且**仅 VOL 使用**——非成交量指标在类型上没有写 double 的可能。
- **依赖链接**：指标间存在依赖（SUPERTREND→ATR、MA_INVERSE→JMA 等），Makefile 统一先把全部模块编译为目标文件再按指标链接，避免逐个手工维护依赖。

## 10. 复现命令

```bash
cd hqaiquant/cpp
make clean && make all-tests          # gcc 编译并运行全部 20 个验证驱动
make run-all                          # 走统一策略接口跑全部指标（输出与上面逐字节一致）
/opt/miniconda3/envs/tdx2026/bin/python gen_baseline.py   # 重新生成 Python 基准（需先有样本）
/opt/miniconda3/envs/tdx2026/bin/python compare.py        # 浮点容差比对
/opt/miniconda3/envs/tdx2026/bin/python audit.py          # 严格结构审计
```

> 注：本机 `gcc` 实际是 Apple clang（macOS 默认工具链），编译标准 C++17 + O2。
