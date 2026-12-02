# 19 换手率 HSL 与流通股本库（设计定稿）

> 状态：**设计已定稿，代码未动**。四个决策点已确认（见 §0）。
> 前置文档：[11_通达信无复权日线数据接入方案.md](11_通达信无复权日线数据接入方案.md) §11.1 / §12（gbbq 解密与字段语义）。

---

## 0. 决策记录

| 决策点 | 结论 |
|---|---|
| 股本库存储粒度 | **单包** `database/capital.bin`（header + 索引 + 记录区一个文件） |
| gbbq 无记录标的的兜底 | **直接取最新股本信息** —— `base.dbf` 的 `LTAG/ZGB` 造一条 `date=0` 常量记录 |
| HSL 均线默认周期 | **5,10,20,30,60**（与 VOL 副图同款） |
| 记录字段 | **12 B：日期 + 流通股本 + 总股本**（万股，float32） |

---

## 1. 设计依据（本机实测数据）

| 项 | 数值 | 对设计的约束 |
|---|---|---|
| `gbbq` 记录 / 标的 | 194,384 条 / 6,356 只 | 全市场单文件，**无法只解一只票** → 一次全量解密 + 内存索引 |
| category 分布 | 1:63,967 / 2:4,143 / 3:4,439 / 5:112,707 / 8:657 / 9:7,578 / 10:274 / 其它 | 只有 2/3/5/8/9/10 带股本四元组 |
| 过滤后可用 | **129,487 条 / 5,677 只** | 真正落库的量 |
| 每票记录数 | 中位 15，p90 60，最大 173 | RLE（只存变化点）成立 |
| 落库体积 | 135,164 条 × 12 B ≈ 1.55 MB + 索引 91 KB ≈ **1.64 MB** | 可整包常驻内存 |
| 首根 K 线早于首条股本记录 | **1,005 只** | 必须补 pre 记录（取首条 `f0`） |
| `f0 ≠ 上一条 f2` | 766 / 123,810 = **0.6%** | 记录链基本连续，按 `f2` 序列查表安全 |
| gbbq 无任何股本记录 | **679 只** | 需 `base.dbf` 兜底 |
| `base.dbf` | 8,020 条，`GPDM/LTAG/ZGB`，7,911 条 `LTAG>0` | 现成的最新股本常量源 |
| `.day` 文件 / 键盘精灵候选 | 12,223 / 9,845 | 5,677 只有股本序列，其余（ETF/指数/部分北交所）HSL 留空 |
| `volume` 单位 | **股**（`amount/volume ≈ 10.3 元/股` 实测） | 换手率换算不涉及「手」 |
| Python 全量解密耗时 | 3.33 s | C++ 预计 40~80 ms（需实测），只在 stamp 变化时付一次 |

---

## 2. HSL 副图指标

### 2.1 为什么要单独一个副图

VOL 的成交量在 `1e7~1e11` 量级，HSL 在 `0.001~0.1`（比例）量级，**差 9~13 个数量级**。同图叠线时 HSL 会被压成贴着零轴的一条直线，Y 轴刻度也全被成交量主导。所以 HSL 独立成副图，不自建渲染。

### 2.2 目录条目

`src/IndicatorCatalog.cpp` 的 `kEntries` 新增一条：

```cpp
{ L"HSL", L"换手率HSL", Placement::SubPane, StyleKind::Vol },
```

复用 `StyleKind::Vol` 即得到「成交量同款」外观：
- 第 0 列 `LineStyle::BarByUpDown`（涨红绿柱，取色逻辑在 `IndicatorManager.cpp` 按 `bars[i].close >= bars[i].open`）
- 第 1..N 列走 `kVolPalette` 调色板的均线
- 无需改 `Painter` / `DrawCommand`

### 2.3 参数 schema

```cpp
schema.push_back(MakePeriodList(L"周期", "periods", {5, 10, 20, 30, 60}, 10));   // 与 VOL 一致
```

### 2.4 计算

```
HSL[i]      = bars[i].volume / (float_shares_wan[i] * 10000)      // 得比例，非百分数
HSL_MA_k[i] = sma<float>(HSL, periods[k])
```

逐日流通股本 `float_shares_wan[i]` 通过 `capital_store` 批量取（§3.6）。

### 2.5 量纲与显示

```cpp
out.from_zero    = true;                        // 柱从 0 起（同 VOL）
out.axis_format  = AxisFormat::Percent;         // Painter.cpp:176 会 ×100 → "0.24%"
```

**内部一律存比例（0.0024），绝不存百分数（0.24）**，否则 Y 轴会显示成 `24.25%`。

### 2.6 Build 上下文

`Build()` 现在只有 `Frame`，拿不到标的代码。新增：

```cpp
// IndicatorCatalog.h
struct BuildEnv {
    std::string symbol;       // "sh600000"
    std::string gbbq_path;    // "<tdx>/T0002/hq_cache/gbbq"
    std::string database_dir; // "<exe>/database"
};
bool Build(int index, const Frame& frame, const ParamSet& set,
           const BuildEnv& env, Result& out);
```

调用点只有 `IndicatorManager.cpp:76` 一处；`RebuildIndicator` 已有 `AppState&`，可从中取 `data_symbol` / `vipdoc_root` 推导 `gbbq_path`（`vipdoc_root` 的父目录 + `T0002/hq_cache/gbbq`）。

### 2.7 与 ZIGZAG 同模式特判

HSL 不走 `fivts::Registry`（那里只吃 OHLCV，不含股本，也不该被股本污染），在 `Build()` 开头特判，与 `BuildZigzag` 并列：

```cpp
if (code == L"HSL") return BuildHsl(frame, env, set, out);
```

---

## 3. 流通股本库

### 3.1 记录语义：RLE + pre

股本按天是**阶梯常量**（大多时候不变），所以只存变化点。两个必须补的细节：

1. **pre 记录**：1,005 只票的首根 K 线早于首条股本记录。给每票强制加一条 `date=0`，值取首条记录的 `f0/f1`（变更前流通/总股本）。
   → 查表永远是「`date <= D` 的最后一条」，无特殊分支。
2. **同时存总股本**：多 4 字节，将来算市值/股本变动分析不用重建库。

```cpp
struct ShareStep {              // 12 B，磁盘布局 == 内存布局，可直接 memcpy
    uint32_t date;              // YYYYMMDD；0 = 上市前（pre 记录）
    float    float_shares_wan;  // 该日起生效的流通股本（万股）
    float    total_shares_wan;  // 该日起生效的总股本（万股）
};
```

**为什么 float32 够**：相对精度 1e-7。工行 3.5e7 万股时步长 4 万股（相对 1.1e-7），换算成换手率误差 < 1e-5 个百分点，而显示只到 0.01%。且本工程禁止 double 参与数值计算。

### 3.2 数据来源与过滤规则

`gbbq` 29 B 记录（解密见文档 11_ §12）：

```
+0  market(1)  0深 1沪 2北
+1  code(6)    ASCII
+8  date(4)    uint32 小端 YYYYMMDD
+12 category(1)
+13 4×float32  万股 / 或分红配股价，看 category
```

**字段语义（重新核对，纠正文档 11_ 的旧表述）**：

| category | `f0` | `f1` | `f2` | `f3` | 取否 |
|---|---|---|---|---|---|
| 2 送配股 | 流通前 | 总股本前 | 流通后 | 总股本后 | ✅ |
| 3 非流通股上市 | 同上 | 同上 | 同上 | 同上 | ✅ |
| 5 股本变动 | 同上 | 同上 | 同上 | 同上 | ✅ |
| 7 | 同上 | 同上 | 同上 | 同上 | ✅（实测 18 条，与序列完全衔接） |
| 8 缩股 | 同上 | 同上 | 同上 | 同上 | ✅ |
| 9 / 10 | 同上 | 同上 | 同上 | 同上 | ✅ |
| 1 除权除息 | 分红 | 配股价 | 送转比例 | — | ❌ **必须整类排除** |
| 4 / 6 / 11 / 15 | 语义各异 | | | | ❌（数值判据即可挡掉） |

**最终口径（实施后校准）**：不硬编码类别白名单，只**硬排除 category=1**，
其余交给数值自洽判据：

```
接受条件：category != 1
      且 f2 > 0 且 f3 > 0 且 f2 <= f3 * 1.0001     // 流通 ≤ 总股本
      且 date 在 [19900101, 21000101)
同日多条 → 按文件顺序取最后一条（gbbq 记录顺序即生效顺序）
```

为什么 cat=1 必须硬排除：实测 cat=1 里有 **55 条**恰好满足上面的数值判据
（分红/配股价碰巧落在"流通≤总股本"的区间），只靠数值筛会误收成股本。
反之 cat=7 的 18 条全部通过且与序列衔接（`f0` == 上条 `f2`、下条 `f0` == 本条 `f2`），
是真实的股本变动，**不能按类别丢掉**。

结果：接受 129,487 条 / 5,677 只；被数值判据挡掉 930 条
（主要是 cat5 里"只有总股本、流通为 0"的 294 条 IPO 登记记录）。

**兜底源** `base.dbf`（dBASE III+，8,020 条 × 481 B，header 1,313 B）：
一期**未接入**（改用 baostock 补录，见 §11），字段位置记录在此备查。

| 字段 | 偏移/长度 | 含义 |
|---|---|---|
| `GPDM` | +2, 6 | 6 位代码 |
| `ZGB` | +16, 14 | 总股本（万股） |
| `LTAG` | +100, 14 | 流通 A 股（万股） |

### 3.3 文件格式：单包 `database/capital.bin`

```
偏移 0                 PackHeader            64 B
偏移 64                ShareIndex[]          16 B × symbol_count
偏移 64+16*N           ShareStep[]           12 B × record_count   （按 (market,code) 字典序连续存放）
```

```cpp
struct PackHeader {              // 64 B
    char     magic[8];           // "TDXCAP01"
    uint32_t version;            // 1
    uint32_t symbol_count;
    uint32_t record_count;       // 含 pre 记录
    uint32_t gbbq_size;          // gbbq 文件字节数 —— 失效判据①
    uint64_t gbbq_mtime;         // FILETIME 100ns —— 失效判据②
    uint32_t body_crc32;         // 记录区校验，不匹配则整包重建
    uint32_t index_offset;       // = 64
    uint32_t body_offset;        // = 64 + symbol_count*16（4 字节对齐）
    uint32_t flags;              // bit0 曾用 base.dbf 兜底
    uint32_t reserved[4];
};

struct ShareIndex {              // 16 B
    uint8_t  market;             // 0深 1沪 2北
    char     code[6];            // ASCII，保留前导零，便于调试
    uint8_t  reserved;
    uint32_t first;              // 在 ShareStep[] 里的起始下标
    uint32_t count;              // 记录数（含 pre）
};
```

规模：`64 + 5,677×16 + 135,164×12 = 1,713,680 B ≈ 1.63 MB`。

### 3.4 失效判据

不用「按日期猜是否过期」，直接比对源文件指纹：

```
pack 有效  ⟺  header.magic/version 正确
            ∧  header.body_crc32 正确
            ∧  header.gbbq_size == 当前 gbbq 字节数
            ∧  header.gbbq_mtime == 当前 gbbq FILETIME
```

通达信每下载一次 gbbq 就会改 size/mtime → 自动重解一次；没变则永远读包，**换股零 IO**。

### 3.5 合并 / 追加 / 落盘

```
merge(old_steps, new_steps):
    all = old_steps ∪ new_steps
    按 date 排序；同 date 以 gbbq 解析结果为准（覆盖旧值）
    若 all[0].date != 0  →  在头部插入 pre 记录（取 all[0] 的 f0/f1）
    去掉「相邻两条 float/total 完全相等」的冗余步（压缩历史积累的重复）
    若结果与旧序列逐字节相同 → 不标脏
```

- **落盘时机**：标脏后立即在内存生效（HSL 当场能画），写盘推迟到 `WM_APP` 空闲消息 / 切股前 / `WM_DESTROY`。
- **原子替换**：写 `capital.bin.tmp` → `MoveFileExA(tmp, dst, MOVEFILE_REPLACE_EXISTING)`。中途崩溃最多丢一次追加，下次照旧判据重建。
- **整包重写成本** 1.63 MB，< 10 ms，一年也触发不了几次（新股上市 + 股本变动）。

### 3.6 查表

```cpp
namespace capital_store {

// 批量取：bars 升序 + steps 升序 → 双指针 O(n+m)
// 输出 float_shares_wan[i]，无数据处填 0（由调用方转 NaN）
void FillShares(const std::string& symbol,
                const std::vector<int64_t>& bar_days,   // YYYYMMDD 升序
                std::vector<float>& float_shares_wan,
                std::vector<float>& total_shares_wan);

bool EnsureReady(const std::string& database_dir,
                 const std::string& gbbq_path,
                 const std::string& base_dbf_path);

void MarkDirty();
void FlushIfDirty();       // 空闲/关窗调用
}
```

单点查询（十字光标、图例）用 `upper_bound(steps.dates, day) - 1`，不做二分以外的优化。

---

## 4. 取数流程

```
① 需要某只票的股本序列（换股 / 改参数 / 切周期）
        ↓
② 内存 map 命中？ ──是──→ 直接算，零磁盘
        ↓ 否
③ 读 database/capital.bin：stamp 一致 + crc OK？ ──是──→ 载入内存 → 算
        ↓ 否 / 包里没有该票
④ 解密 gbbq（全市场一次，本进程只做一次）
        ↓
⑤ 与包内旧记录 merge，标记脏
        ↓
⑥ 双指针算 HSL；idle 时原子落盘
```

**关键点**：gbbq 是全市场单文件，物理上无法「只解这一只票」。所以第 ④ 步粒度是「整个 gbbq 一次」，解完建 `map<(market,code) → vector<ShareStep>>`，之后所有票都从内存取。用户要求「DB 优先、缺了才回通达信、并回写」在语义上完全成立。

---

## 5. 兜底链（按优先级，实施后定稿）

| 优先级 | 来源 | 结果 |
|---|---|---|
| 1 | `capital.bin`（gbbq 派生）里有该票序列 | 逐日股本，精确 |
| 2 | `capital_extra.bin`（baostock 反推）里有该票序列 | 逐日股本，1% 容差内精确 |
| 3 | 两包都没有 | 整列 NaN，图例显示 `--`，柱不画 |

一期**没有**接 `base.dbf` 常量兜底 —— 679 只「gbbq 有记录但全被数值判据否决」的标的
连同 2,516 只「gbbq 里根本没有记录」的标的，统一交给 baostock 补录包解决（§11）。
补录包缺失时退化为 NaN，不崩。

---

## 6. 边界

| 情况 | 处理 |
|---|---|
| 首根 K 线早于首条记录 | pre 记录取首条 `f0`；`f0 == 0` → 该段 NaN（上市初期无流通数据） |
| 同日多条记录 | 取文件顺序最后一条 |
| 停牌日 `volume == 0` | HSL = 0，柱高 0 |
| 指数 / ETF / 部分北交所 | 无流通股本概念 → 整列 NaN，副图空白不崩 |
| 周线 / 月线 | 按 K 线收盘日查表即自然正确（无需额外聚合） |
| 记录日期在未来（如 20260924） | 不参与当前 bar，无害 |
| `float_shares_wan == 0` | 该点 NaN，不产生除零 |

---

## 7. 与通达信 `HSL` 的口径差异（预期内，勿当 bug）

通达信 `HSL: VOL/CAPITAL*100` 的 `CAPITAL` 是**当前**流通股本常量：

- **最新一天：两边数值一致**（唯一对账口径）
- **历史：必然不同**，如 `sh600000` 2003-09-24 通达信 0.029%、本系统 2.411%（差 83 倍）

本系统口径是「当日真实换手率」，更准，但**不能拿历史值跟通达信比**。

---

## 8. 验收

1. **Blowfish 自检**：标准向量 `BLOWFISH` / key `abcdefgh` → `0x324ed0fe f413a203`（先过这个再碰 gbbq）。
2. **gbbq 解密对账**：`market∈{0,1,2}` 且 code 为 6 位数字 = 194,384/194,384。
3. **换手率四点**（`sh600000`，已用 baostock `turn` 字段独立验证，见下）：

   | 日期 | 成交量(股) | 流通股本(万股) | 期望 HSL | baostock `turn` |
   |---|---|---|---|---|
   | 2026-10-27 | 80,753,036 | 3,330,583.75 | 0.2425% | 0.242500% |
   | 2022-09-06 | 21,866,681 | 2,935,217.25 | 0.0745% | 0.074500% |
   | 2014-05-08 | 95,225,892 | 1,492,277.75 | 0.6381% | 0.638124% |
   | 2003-09-24 | 9,644,024 | 900,000.00 | 1.0716% | 1.071558% |

   > 误差容限：float32 写盘后 ≤ 5e-5（绝对值，单位为百分点）。
   > **注意**：`11_` 文档 §12.5 初版表里的 2.411%/0.830% 是只取 `category=5` 的错误值，已在 v5 订正。

4. **包往返**：`write → read → 逐字节相等`；`crc32` 人为改一字节必须被识别并重建。
5. **补录包**：`--dry-run` 统计出的候选数、补录包能被 C++ 读出并用于 HSL。
6. **UI**：VOL + HSL 两个副图并存，HSL 柱红涨绿跌、Y 轴从 0 起、刻度 `0.00%`、图例随十字光标显示两位小数。

**实施后实测**（`build/bin/verify_capital.exe`，19/19 全绿）：

```
[PASS] Blowfish 标准向量 + 往返一致性
[PASS] 记录数 194384 / 接受 129487 / 标的 5677 / 非法代码 0
[PASS] sh600000 四个日期 HSL 与 baostock 差 < 1e-4
[PASS] pack 往返一致（1,682,384 字节，5677 只 / 132,624 条）
[PASS] 改 1 字节被 crc32 挡住
```

---

## 9. 改动清单（实施后）

| # | 文件 | 内容 | 实际 |
|---|---|---|---|
| 1 | `python/gen_blowfish_tables.py` | 从 `TdxW.exe` 提取 P/S 常量 → 生成头文件（断言与 π 常量一致） | 155 行 |
| 2 | `src/BlowfishTables.h` | 18 + 4×256 个 `uint32_t`（生成物，15.6 KB） | 生成 |
| 3 | `src/Blowfish.{h,cpp}` | 标准 Blowfish + 小端 32 位字 + 标准向量自检 | 200 行 |
| 4 | `src/CapitalStore.{h,cpp}` | pack 读写 / gbbq 筛选 / merge / 双指针查表 / 原子落盘 / 补录包 | 610 行 |
| 5 | `src/IndicatorCatalog.{h,cpp}` | `HSL` 条目 + schema + `BuildHsl` + `SmaSkipNan` + `BuildEnv` | 120 行 |
| 6 | `src/IndicatorManager.cpp` | 传 `BuildEnv` | 4 行 |
| 7 | `src/main.cpp` / `src/InputController.cpp` | 初始化股本库 / 退出落盘 | 20 行 |
| 8 | `python/baostock_fill_capital.py` | baostock 反推逐日股本 → `capital_extra.bin` | 300 行 |
| 9 | `tests/verify_capital.cpp` | §8 的 1~5 项 | 200 行 |
| 10 | `build/build_cap.bat` | 自检工具的独立构建脚本 | 15 行 |

`BaseDbf` **没有实现**（改用 baostock 补录，见 §11）。

---

## 10. 一期不做（留位）

- 自由流通股本 / 自由流通换手率
- 流通市值、总市值副图
- 股本变动的 F10 明细展示
- gbbq 里 `category=1`（除权除息）→ 复权因子（那是另一条线，见文档 11_ §11）
- `.day` 的 `amount` 按 float32 重新解析（现按 uint32 读，量级正确但低位不准）

---

## 11. 附：baostock 的 `turn` 字段调研结论（2026-10-28）

baostock 的 `query_history_k_data_plus` **有换手率字段 `turn`**，单位 `%`、精度 6 位小数，
定义 `[当日成交量(股) / 当日流通股总股数(股)] × 100%` —— 与本文档的 HSL 口径**完全一致**。

**实测对齐**（`sh600000`，脚本 `conda env kline` 中 baostock 0.9.4）：

| 日期 | baostock `turn` | 本设计算得 | 差 |
|---|---|---|---|
| 2003-09-24 | 1.071558 | 1.071558 | 2e-7 |
| 2014-05-08 | 0.638124 | 0.638124 | 5e-7 |
| 2022-09-06 | 0.074500 | 0.074498 | 2e-6 |
| 2026-10-27 | 0.242500 | 0.242459 | 4e-5 |

→ **可作为离线交叉验证源**（不是运行时数据源）。

**能力边界（实测）**：

| 项 | 结论 |
|---|---|
| 日线 | 有 `turn` |
| 周线 / 月线 | 有 `turn`（值为该周/月累计），但比日线**滞后**：10-16 那周查不到，9 月的能查到 |
| 分钟线（5/15/30/60） | **没有** `turn`，字段里带上它会整条查询报错 `10004012` |
| `adjustflag` | 与 `turn` 无关，1/2/3 三种复权下 `turn` 完全相同 |
| 停牌日 | `turn` 为空字符串（文档明示），需 `0 if x=="" else float(x)` |
| 指数 | 有值（`sh.000001` 2026-10-26 = 0.881225%），是成分股加权换手率 |
| ETF | 有值（`sh.510300` = 6.01%），是份额换手率 |
| 北交所 | **不支持**（`bj.430047` 返回 `10004011`） |
| 「流通股本」字段 | **没有**，只能反推 `流通股本 = volume / (turn/100)` |

**对项目的影响**：不能当运行时数据源（要联网登录 + 全市场 5,000+ 只逐个下载需数小时），
但有两个用途：
1. 实现完成后的**离线校准**（本文档 §8 的 4 个点就是这么来的，并借此发现 `11_` §12.5 的旧错误）；
2. **实际采用的补库方案**（用户决策）：`python/baostock_fill_capital.py`
   用 `turn` 反推逐日流通股本，产出 `database/capital_extra.bin`。
   候选不是 679 只而是 **3,195 只** —— 679 只是「gbbq 有记录但全被数值判据否决」的，
   另外 2,516 只是「gbbq 里根本没有记录」（次新股、北交所、老退市股）。
   vipdoc 另有 3,350 个指数/ETF 被前缀过滤掉（`turn` 对它们虽存在，但含义是份额换手率）。

---

## 12. 实施记录（2026-10-28）

### 12.1 落地结果

| 项 | 结果 |
|---|---|
| Blowfish 标准向量 | 3 组全过（`4EF997456198DD78` / `51866FD5B85ECB8A` / `61F9C3802281B096`） |
| gbbq 解析 | 194,384 条 → 接受 129,487 条 / 5,677 只，非法 0 条 |
| `capital.bin` | 1,682,384 字节（5,677 只 / 132,624 条含 pre），构建耗时 ~40 ms |
| 换手率四点 | 与 baostock `turn` 差 ≤ 4e-5 个百分点 |
| 补录包 | **235 只 / 3,587 条 / 46,868 字节**（baostock 反推，1% 容差分段） |
| 覆盖 | gbbq 5,677 + 补录 235 = **5,912 只个股**；剩余 27 只全是 B 股（`900xxx`/`200xxx`，baostock 无 `turn`） |
| HSL 副图 | 红绿柱 + 5 条均线 + `0.34%` 刻度，换股/切周期正常 |

### 12.2 踩到的三个坑

1. **Blowfish 末轮白化写反**：16 轮循环加"撤销交换"后奇偶性翻转，末轮是
   `left ^= P[17]; right ^= P[16]`，写成 `P[16]/right, P[17]/left` 会过不了标准向量
   （表现为解出来全是乱码、194,384 条记录全部 code 非法）。
2. **空包被当成有效包**：Blowfish 那版坏掉时 `Initialize` 把「0 只 / 0 条」的空包写了盘，
   并记下了合法的 gbbq 指纹；下次启动命中空包就不再重建，HSL 永远空白。
   修法：`ParsePackBytes` 里 `symbol_count == 0 || record_count == 0` 一律视为无效。
3. **vipdoc 的文件名带市场前缀**：`sh/lday/sh600000.day`，补录脚本按 6 位数字过滤时
   会全部漏掉（表现为候选数 0）。先剥掉 `sh`/`sz`/`bj` 前缀再判断。

### 12.3 已知取舍

- 补录包的 `total_shares_wan` 一律写 0（baostock 只给换手率，反推不出总股本）。
  HSL 只用流通股本，将来算总市值时 0 会明显暴露缺失，不会静默算错。
- 补录值按 1% 相对容差分段，因此补录标的的股本微调（回购 < 1%）会被抹平；
  主包（gbbq 原始记录）没有这个问题。
- `volume == 0`（停牌）时 HSL 记 0 而不是 NaN，柱高 0，与成交量副图一致。
