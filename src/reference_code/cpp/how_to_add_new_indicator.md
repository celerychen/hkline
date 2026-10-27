# 如何新增一个指标

C++ 侧用**策略模式**组织指标（对应 Python 的 `BaseIndicator` + `IndicatorRegistry`），
新增一个指标固定 **3 步代码 + 1 条 Makefile + 1 条 Python 基准**，对外接口（`Registry::create` /
`Params` / `Table` / `bin/fiv_ts_run` / `make <NAME>`）**完全不用改**。

以新增 `DEMA`（双指数均线）为例，全流程如下，示例代码已实测可编译运行。

---

## 0. 前置：先有 Python 实现

C++ 的验收基准来自**现有 Python 指标的输出**，所以先要有 `backend/core/indicators/dema.py`：

```python
# backend/core/indicators/dema.py
import numpy as np
import pandas as pd
from .base import BaseIndicator, IndicatorRegistry


@IndicatorRegistry.register("DEMA")
class DEMAIndicator(BaseIndicator):
    def compute(self, df: pd.DataFrame, params: dict) -> pd.DataFrame:
        period = int(params.get("period", 20))
        close = df["close"].to_numpy(dtype=np.float32)
        e1 = pd.Series(close).ewm(span=period, adjust=False).mean()
        e2 = e1.ewm(span=period, adjust=False).mean()
        result = df[["date"]].copy()
        result[f"DEMA_{period}"] = (2 * e1 - e2).astype(np.float32)
        return result
```

> 列名 `DEMA_20` 决定 C++ 侧必须输出**同名同序**的列（见「约定」第 3 条）。

---

## 1. 写内核（纯函数，只做数学）

新增两个文件，**文件名全小写**：

- `include/fiv_ts_dema.h`
- `src/fiv_ts_dema.cpp`

```cpp
// include/fiv_ts_dema.h
#pragma once
#include <vector>

// DEMA 双指数均线 —— 纯价格指标，内部全程 float32
std::vector<float> compute_dema(const std::vector<float>& close, int period);
```

```cpp
// src/fiv_ts_dema.cpp
#include "fiv_ts_dema.h"
#include "common.hpp"     // ema / sma / rolling_std 及偏移版 sma_from 等

std::vector<float> compute_dema(const std::vector<float>& close, int period) {
    const std::vector<float> e1 = ema<float>(close, period);
    const std::vector<float> e2 = ema<float>(e1, period);
    std::vector<float> out(close.size());
    for (size_t i = 0; i < close.size(); ++i) out[i] = 2.f * e1[i] - e2[i];
    return out;
}
```

内核约定：
- 入参是**列引用**（`const std::vector<float>&`），**不要复制**（见「约定」第 5 条）；
- 返回与输入等长的 `std::vector<float>`，无效点为 `NAN`；
- 不解析参数、不拼列名、不读文件 —— 这些是适配器的事。

---

## 2. 加适配器 + 一行注册宏

打开 `src/fiv_ts_adapters.cpp`，在末尾（或同族指标旁边）加：

```cpp
class DemaIndicator : public fivts::Indicator {
public:
    const char* name() const override { return "DEMA"; }
    fivts::Table compute(const Frame& f, const fivts::Params& p) const override {
        fivts::Table t;
        t.add_close(f);                                       // 借用输入列，零拷贝
        const int period = p.get_int("period", 20);           // 默认值与 Python 保持一致
        t.add("DEMA_" + std::to_string(period), compute_dema(f.close, period));
        return t;
    }
};
FIVTS_REGISTER("DEMA", DemaIndicator);                        // 等于 Python 的 @register
```

同时在该文件顶部 `#include "fiv_ts_dema.h"`。

到这里 `bin/fiv_ts_run` 已经能用：
```bash
make runner && ./bin/fiv_ts_run DEMA data/sample.csv /tmp/dema.csv
# 或带参数覆盖
./bin/fiv_ts_run DEMA data/sample.csv /tmp/dema.csv period=60
```

---

## 3. Makefile 加名字

`Makefile` 第 5 行的 `INDICATORS` 加上新指标名（大写，与注册名一致）：

```make
INDICATORS = ATR MA EMA IIR ONE_EURO JMA MACD MA_SLOPE RSI BOLL KDJ VOL \
             RSRS YZ_VOLATILITY CHOP DMX DONCHIAN MA_INVERSE ZIGZAG SUPERTREND \
             DEMA
```

这一步是必要的：`make DEMA` 与 `make all-tests` 都按这个列表跑。
（源文件本身不用登记 —— `SRCS = $(wildcard src/*.cpp)` 自动收录。）

---

## 4. 生成基准并验收

```bash
# 4.1 在 cpp/gen_baseline.py 的 DEFAULTS 里加一条（参数须与前端 getParams 默认值一致）
#     "DEMA": {"period": 20},

cd hqaiquant/cpp
/opt/miniconda3/envs/tdx2026/bin/python gen_baseline.py     # -> baseline/DEMA.csv
make DEMA                                                    # -> out/DEMA.csv
/opt/miniconda3/envs/tdx2026/bin/python compare.py DEMA       # 浮点容差比对
/opt/miniconda3/envs/tdx2026/bin/python audit.py DEMA         # 列覆盖 + 点数完整性（必须跑）
```

**验收标准（两条都要过）**：

1. `compare.py DEMA` → `PASS ... 超差 0`；
2. `audit.py DEMA` → 结论 `OK`，且**点数列显示 `期望/实际` 相等**（期望 = 基准里非 NaN 的单元格数，600 行满列即 600 × 列数）。

最后跑一次全量回归，确认没影响别人：
```bash
make clean && make all-tests && python compare.py && python audit.py
```

---

## 约定（务必遵守）

### 1. 命名
| 对象 | 规则 | 例 |
|---|---|---|
| 文件名 | **全小写** `fiv_ts_<name>.cpp/.h` | `fiv_ts_ma_slope.cpp` |
| 注册名 / CLI 名 | **大写** | `FIVTS_REGISTER("MA_SLOPE", ...)`、`make MA_SLOPE` |
| 输出 CSV | `out/<大写名>.csv` | `out/MA_SLOPE.csv` |

> macOS 文件系统大小写不敏感，改文件名要**两段式**（先改成 `.tmp` 再改目标名）。

### 2. 数据类型（float32 规则）
- 除成交量/成交额外，**输入、输出、内部一律 `float`**，非必要不得转 double；
- 成交量/成交额列用 `double`（`Frame::volume/amount`）；
- 自检（应为 0 条）：
  ```bash
  g++ -std=c++17 -O2 -Iinclude -Wdouble-promotion -c src/fiv_ts_dema.cpp -o /dev/null
  ```
  > 注意：`printf` 打印 `float` 会触发该告警（可变参自动提升），那不是指标代码的问题。
- `std::sqrt/log/exp/pow` 传 `float` 会走 float 重载，但传 `2.0` 会把整条表达式拉成 double → **写 `2.0f`**。

### 3. 输出列名必须与 Python 完全一致
`compare.py` 只比对**两边都存在**的列：C++ 少一列会被静默跳过、点数变少却仍可能判 PASS（假绿）。
所以列名/列序必须照抄 Python 的 `DataFrame` 列，并且**必须再用 `audit.py` 复核一次**。

### 3.1 不要输出前导 NaN（项目约定）
均线/方差类及其派生指标**一律从第 1 根起有值**，预热段用"已有数据"算（扩展窗口）：

- 均值/方差/极值直接用 `sma` / `rolling_std` / `fiv_ts_max` / `fiv_ts_min`（它们已经是无 NaN 的扩展版）；
- 需要 pandas 语义（前导 NaN）时用 `sma_strict` / `rolling_std_from` / `fiv_ts_max_strict` / `fiv_ts_min_strict`；
- **递推型指标**（值依赖上一根，如 K/D、棘轮轨道、JMA 滤波）：种子一提前、后面全变。做法是
  「正式段从 Python 的 lookback 起照原样递推 + 预热段用同一递推从 0 独立算一遍填空」，
  参考 `src/fiv_ts_kdj.cpp`、`src/fiv_ts_supertrend.cpp`、`src/fiv_ts_ma_inverse.cpp::smooth_quantile`；
- 比对口径：基准为 NaN 的位置不约束（`compare.py` 记为"预热额外值"），基准有值而 C++ 为空仍判错。

### 4. Table 的四种列
```cpp
t.add_close(f);                       // 回显 close（借用 Frame 的列，零拷贝）
t.add("NAME", std::move(vec));        // float 指标列（移动，别按值传）
t.add_vol("VOL_MA5", std::move(v));   // double 列 —— 仅成交量类指标可用
t.add_str("direction", std::move(s)); // 字符串列（如 ZIGZAG 的 up/down、True/False）
```
`Table::num` 里只有 `Column`（纯 float），**类型上没有写 double 的入口**；double 只能走 `Table::vol`。

### 5. 内存（硬性要求）
- **直接吃 Frame 的列**：`compute_dema(f.close, period)` —— 不要 `const std::vector<float> c = f.close;`；
- 内核返回的 vector 用 `std::move` 交给 `Table`，不要先存成 `const` 再按值 add（会整列复制）；
- 需要"跳过前导 NaN 后滚动"时，用 `common.hpp` 的偏移版，**不要切子数组**：
  ```cpp
  // ✗ std::vector<float> sub(x.begin() + i0, x.end());  auto m = sma(sub, p);
  // ✓ auto m = sma_from(x, i0, p);
  ```
  可用：`sma_from` / `ema_from` / `rolling_std_from`；
- 多周期指标若各周期可共享中间量（如 RSI 的 gain/loss），加一个 `compute_xxx_multi`，别在外层循环里重复算；
- 建列用 `assign/resize`（或内核直接返回），避免无 `reserve` 的 `push_back`。

### 6. Params 取值
```cpp
int      period  = p.get_int("period", 20);
float    stdDev  = p.get_float("std_dev", 2.f);
bool     ann     = p.get_bool("annualize", false);       // true/false/1/0/yes/no
std::string type = p.get_str("ma_type", "MA");
std::vector<int> periods = p.get_periods("periods", {5, 10, 20, 30, 60});  // "5,10,20"
```
默认值必须与 Python `params.get(...)` 的默认值、以及前端 `getParams` 的默认值三处一致。

### 7. 指标间依赖
内核之间可以直接调用（如 `SUPERTREND → compute_atr`、`MA_INVERSE → compute_jma`）。
Makefile 已"先编全部 `.o` 再整体链接"，**不需要**手工声明依赖。

---

## 常见坑

| 现象 | 原因 / 处理 |
|---|---|
| `--list` 里看不到新指标 | 适配器里漏了 `FIVTS_REGISTER`，或没 `#include` 新头文件 |
| `make DEMA` 报 "No rule to make target" | `Makefile` 的 `INDICATORS` 没加名字 |
| 预热段输出是值而不是 NaN | 刻意设计：`sma`/`rolling_std` 不足 p 根时用扩展窗口；比对口径已改为"基准 NaN 处不约束" |
| `compare.py` PASS 但数据明显不对 | 列名不一致被静默跳过 → 立即跑 `audit.py` |
| `audit.py` 报点数不足 | C++ 少输出列 / 列名与基准不同 / 行数不是 600 |
| 结果整体偏移一格 | 前导 NaN 个数与 Python 不一致（`rolling` 前 p-1 个为 NaN） |
| `compare.py` 直接抛 `ValueError` | 字符串列（True/False、up/down）必须用 `add_str`，不能进数值列 |
| 改了文件名后编译找不到 | 旧 `.o` 残留 → `make clean` |

---

## 一页检查清单

- [ ] `include/fiv_ts_<name>.h` + `src/fiv_ts_<name>.cpp`（全小写），内核是纯函数、只吃列引用
- [ ] `src/fiv_ts_adapters.cpp` 加适配器 + `FIVTS_REGISTER("大写名", XxxIndicator)`
- [ ] 输出列名/列序与 Python `DataFrame` 完全一致
- [ ] 内部全程 float，`-Wdouble-promotion` 0 告警（printf 除外）
- [ ] 没有整列复制、结果用 `std::move`、跳过前导 NaN 用 `*_from`
- [ ] `Makefile` 的 `INDICATORS` 加入名字
- [ ] `gen_baseline.py` 的 `DEFAULTS` 加入同名条目并生成 `baseline/<NAME>.csv`
- [ ] `make <NAME>` → `compare.py <NAME>` PASS（超差 0）→ `audit.py <NAME>` OK
- [ ] `make clean && make all-tests && python compare.py && python audit.py` 全绿

---

## 参考实现

| 场景 | 看这个文件 |
|---|---|
| 最简单的单周期 | `src/fiv_ts_atr.cpp`、`src/fiv_ts_rsi.cpp` |
| 多周期（外层循环） | `src/fiv_ts_ma.cpp` + 适配器 `MaIndicator` |
| 多周期共享中间量 | `src/fiv_ts_rsi.cpp` 的 `compute_rsi_multi` |
| 多输出列（结构体返回） | `src/fiv_ts_macd.cpp`（DIF/DEA/MACD）、`src/fiv_ts_kdj.cpp` |
| 字符串列 + 离散结构 | `src/fiv_ts_zigzag.cpp` |
| 成交量类（double） | `src/fiv_ts_vol.cpp` |
| 依赖其它指标 | `src/fiv_ts_supertrend.cpp`（用 ATR）、`src/fiv_ts_ma_inverse.cpp`（用 JMA） |
| 需要 SIMD（多通道并行） | `src/fiv_ts_iir.cpp`（按周期做 lane，编译器自动向量化） |
| 需要替代第三方库 | `src/fiv_ts_iir.cpp`（scipy→自研）、`src/fiv_ts_ma_inverse.cpp`（erf） |
| 滑动窗口极值（公共工具，直接复用） | `fiv_ts_max(x, window)` / `fiv_ts_min(x, window)` —— `include/fiv_ts_max.h`、`include/fiv_ts_min.h` |
