# 阶段 G 实施说明：补齐 ma_type 分支与界面参数

> 状态：**已完成**。阶段 0~4 见 `17_指标层重构实施说明.md`。
> 方案来源：`13_因子库菜单组织方案.md` §1.5（8 项施工清单 B1~B8）。

---

## 1. 做了什么

把 `ma_type` 的五个取值（MA / EMA / IIR / ONE_EURO / JMA）在五个指标上**全部补齐**，
并把对应的 `beta` / `phase` / `atr_norm` / `atr_period` 参数接入界面。

| 指标 | 补齐前 | 补齐后 |
|---|---|---|
| `CHOP` | MA / EMA / NONE | MA / EMA / **IIR / ONE_EURO / JMA** / NONE |
| `DMX` | MA / EMA | MA / EMA / **IIR / ONE_EURO / JMA** |
| `MA_SLOPE` | 只有 MA | MA / EMA / **IIR / ONE_EURO / JMA** |
| `MACD` | 只有 EMA | MA / EMA / **IIR / ONE_EURO / JMA** + **ATR 归一化** |
| `MA_INVERSE` | MA / EMA / JMA（smooth 仅 JMA/NONE） | MA / EMA / **IIR / ONE_EURO / JMA**（smooth 增加 **ONE_EURO / IIR**） |

### 补齐前的真实危害（不是"功能缺失"，是**静默出错**）

`fiv_ts_dmx.cpp` 原本是二分派发：

```cpp
std::vector<float> y = (upper(ma_type) == "MA") ? sma(x, window) : ema(x, window);
```

即 **IIR / ONE_EURO / JMA 会被静默按 EMA 计算** —— 不报错、不出 NaN，数值是错的。
用户在界面上选了 IIR，拿到的是一条 EMA 线，**没有任何提示**。

其余指标则是输出全 NaN（`CHOP` 的 IIR/ONE_EURO/JMA）或直接忽略 `ma_type`
（`MACD` / `MA_SLOPE`）。

---

## 2. 关键发现：递归滤波器的**起算点**决定数值正确性

这是本次实施中最重要、也最容易漏掉的一点。

### 2.1 现象

补齐分支后首次与 Python 基线对拍，`CHOP+EMA` 的偏差高达 **10.19（相对误差 21%）**，
而 `CHOP+MA` 只差 **9.7e-5**。同一份 chop 序列，同一个平滑步骤，为何差这么多？

### 2.2 原因

- **MA 是有限记忆窗口**（只回看 p 根）→ 起算点不同只影响前 p 个点，之后必然一致。
- **EMA / IIR / ONE_EURO / JMA 是无限记忆递归滤波器** → 起算点不同会**永久**改变
  整条曲线的收敛值。

而两边的起算点本来就不一样：

| | Python | C++（原实现） |
|---|---|---|
| chop 序列 | `tr.rolling(14).sum()` → 前 13 根 **NaN** | 扩展窗口 → 前 13 根**有值** |
| 平滑起点 | 第 13 根 | 第 0 根 |

于是递归滤波器的**种子**不同 → 整条曲线不同。

### 2.3 实测证据

```python
# 判别实验：float32 vs float64 的 EMA 差
float64 vs float32 的 EMA 差: maxabs=1.65265e-06   ← 精度差可忽略

# 跳过前导 NaN 后递归（Python 的做法）
Python ewm(跳过前导NaN后递归) maxabs=0            ← 完全一致
```

**结论：差异 100% 来自起算点，与精度无关。**

### 2.4 修法

统一到 Python 的语义（`fiv_ts_smoother.h` 的核心约定）：

```cpp
i0 = 首个有限值下标;          // Python: valid_idx[0]
body = x[i0..n);              // Python: sub = arr[i0:]
out[i0..n) = f(body);         // Python: out[i0:] = f(sub)
```

用**切片**而非"加 start 参数"，是因为 Python 侧本来就是"新建滤波器跑子序列"
（ONE_EURO 首点返回原值、IIR 的 `lfilter_zi` 用 `data[0]` 做种子）——切片是逐字等价的。

配套改动：

| 位置 | 改动 | 原因 |
|---|---|---|
| `fiv_ts_chop.cpp` | `rolling_sum` 改**严格窗口**；`fiv_ts_max/min` 改 `_strict` 版 | 让 chop 序列本身与 Python 同构（前 window-1 根 NaN） |
| `fiv_ts_macd.cpp` | DEA 用 `EmaFrom(dif, signal, 首有效点)` | Python 的 `dif.ewm(...)` 会跳过 dif 的前导 NaN |
| `fiv_ts_macd.cpp` | ATR 归一化用**严格窗口**的 ATR（新增 `StrictAtr`） | Python 的 ATR 用 `tr.rolling(p).mean()`；库内 `compute_atr` 是扩展窗口，归一化后起点不同 → DEA 整条曲线偏移（实测 DEA 差 6.06） |

> 注：`compute_atr` 本身**未改动**（它被 SUPERTREND 等复用），
> 严格窗口版本只在 MACD 的归一化路径内新建。

---

## 3. 新增的统一平滑分发器

**`src/indicators/fiv_ts/fiv_ts_smoother.{h,cpp}`**（本工程新增，非参考代码原文）

Python 侧把「按 ma_type 平滑」这段逻辑抄了三遍，且完全同构：

- `backend/core/indicators/chop.py::_smooth_chop`
- `backend/core/indicators/dmx.py::_smooth_component`
- `backend/core/indicators/ma_inverse.py::compute_ma`

C++ 侧原本只实现了子集。分发器把三份收敛到一处并补齐全部分支：

```cpp
namespace fivts_smooth {
enum class Kind { kNone, kMa, kEma, kIir, kOneEuro, kJma };
Kind ParseKind(const std::string& type);
std::vector<float> Smooth(const std::vector<float>& x, Kind kind, int period,
                          float beta, float phase);
std::vector<float> EmaFrom(const std::vector<float>& x, int period, size_t start);
size_t FirstFinite(const std::vector<float>& x);
}
```

**为什么不需要改动任何平滑算法内核**：

- IIR / ONE_EURO：切片起算即等价（见上）
- JMA：库内已有 `compute_jma_from(close, length, phase, start)` 支持起算点
- MA / EMA：`common.hpp` 的 `sma_strict` / `ema` 已够用

---

## 4. 界面参数（`IndicatorCatalog::MakeSchema`）

### 4.1 新增的参数

| 指标 | 参数 | 类型 | 键名 | 默认 | 条件显示 |
|---|---|---|---|---|---|
| MACD | 均线类型 | Enum | `ma_type` | EMA | 恒显示 |
| MACD | beta | Float | `beta` | 0.05 | 仅 IIR / ONE_EURO |
| MACD | phase | Float | `phase` | 0 | 仅 JMA |
| MACD | ATR归一化 | Bool | `atr_norm` | false | 恒显示 |
| MACD | ATR周期 | Int | `atr_period` | 14 | 仅 ATR归一化 开启时 |
| MA_SLOPE | 均线类型 | Enum | `ma_type` | MA | 恒显示 |
| MA_SLOPE | beta / phase | Float | `beta` / `phase` | 0.25 / 0 | 同上 |
| CHOP | 均线类型 | Enum | `ma_type` | MA | 恒显示 |
| CHOP | beta / phase | Float | `ma_beta` / `ma_phase` | 0.25 / 0 | 同上 |
| DMX | 均线类型 | Enum | `ma_type` | EMA | 恒显示 |
| DMX | beta / phase | Float | `ma_beta` / `ma_phase` | 0.25 / 0 | 同上 |
| MA_INVERSE | 均线类型 | Enum | `ma_type` | MA | 恒显示 |
| MA_INVERSE | 平滑方式 | Enum | `smooth` | JMA | 恒显示（新增 ONE_EURO / IIR） |

### 4.2 键名差异（重要）

**CHOP / DMX 用 `ma_beta` / `ma_phase`，MACD / MA_SLOPE / MA_INVERSE 用 `beta` / `phase`。**

这不是笔误，而是对齐前端 `frontend/main.js:1539-1551` 与 Python 后端：
`chop.py` / `dmx.py` 读 `params.get("ma_beta")`，
`macd.py` / `ma_slope.py` / `ma_inverse.py` 读 `params.get("beta")`。

### 4.3 条件显示机制

复用阶段 2 已实现的两字段机制（`visible_when_key` + `visible_when_values`），
`Painter::IsParamVisible` 已支持 Enum 与 Bool 两种依赖类型：

- `beta` 依赖 `ma_type ∈ {IIR, ONE_EURO}`
- `phase` 依赖 `ma_type == JMA`
- `atr_period` 依赖 `atr_norm == true`（Bool 槽位映射为 `"true"` / `"false"`）

对齐前端 `onMaTypeChange` 的联动语义（`main.js:1468-1490`）。

---

## 5. 验证

### 5.1 分支矩阵逐值对拍（`_tools/run_branch_matrix.bat` + `compare_ext.py`）

**31 个用例**（5 指标 × 全部 ma_type × beta/phase 变体）× 全部输出列，
与 Python 基线（`backend/core/indicators` 现算）逐值对比：

```
超差列数：0
```

判据：绝对误差 > 1e-3 **且** 值域相对误差 > 1e-4。

> **判据不能用逐点相对误差**：DIF/DEA/MACD/SLOPE 是差值型序列，过零附近分母趋零，
> 实测过零处相对误差可达 0.9，而值域比仅 1e-5。
> 也不能只用绝对误差：`MA_LINE` 是价格量纲（值域数千），0.008 的 float32 误差
> 只占值域的 1e-5，属正常精度噪声。

### 5.2 原 20 指标基线回归

```
超差列数：0     （20 个指标 × 600 行，列名列序全一致）
```

默认参数路径**零回归**。

### 5.3 阶段 G 专项验收（`_tools/verify_stage_g.cpp`）

```
5 个指标的各 ma_type 输出互不相同（分支真实生效）   OK
beta / phase 影响 CHOP / DMX / MA_SLOPE / MACD / MA_INVERSE   OK
ATR 归一化开关生效 / ATR 周期生效                  OK
beta 仅在 IIR/ONE_EURO 时显示 / phase 仅在 JMA 时显示
ATR周期 仅在 ATR归一化开启时显示                   OK
失败项: 0
```

> 「输出互不相同」这条是关键 —— 如果 DMX 仍是 EMA 二分，
> IIR/ONE_EURO/JMA 三列会与 EMA **完全相同**，测试立即失败。

### 5.4 编译与工程自检

```
MSVC: [OK] kline.exe generated          零警告
gcc : [OK] kline_gcc.exe generated      零警告
schema self-check passed (20 indicators)
20 指标验证: ALL PASS
```

---

## 6. 遗留与已知差异

| # | 项 | 说明 |
|---|---|---|
| 1 | **IIR 稳态初值的精度** | Python 的 `lfilter_zi` 用 float64 算稳态初值，C++ 库内用 float32。实测 MACD+IIR 的 DIF 差 0.0044（值域比 2.6e-5）。这是**参考 C++ 库 IIR 内核的既有特性**（库内注释已记录："系数用 float 反而更贴近基准"），非本次引入 |
| 2 | **MA_SLOPE 前 2 根** | Python 用 `ma.shift(2)` 故前 2 根为 NaN；C++ 库按"无 NaN 扩展窗口"约定填了值。第 3 根起完全一致（值域比 9e-6）。库内既有约定，非本次引入 |
| 3 | **MA_INVERSE 的 MA_LINE** | 值域比 1.2e-5，float32 精度噪声 |
| 4 | **`MA_INVERSE.smooth` 的 beta** | Python 的 smooth 有独立默认值（ONE_EURO 用 0.05），已在适配器中实现；但界面只有一个 beta 输入框（与前端一致，前端也是共用） |

---

## 7. 新增文件

| 文件 | 用途 |
|---|---|
| `src/indicators/fiv_ts/fiv_ts_smoother.{h,cpp}` | 统一平滑分发器（五分支齐备） |
| `_tools/verify_stage_g.cpp` | 阶段 G 专项验收（分支生效 + 参数生效 + 条件显示） |
| `_tools/run_branch_matrix.bat` | 跑 31 个分支用例 |
| `src/reference_code/cpp/compare_ext.py` | 分支矩阵逐值对拍（值域比判据） |
| `src/reference_code/cpp/baseline_ext/` | 31 个 Python 基线（由 `backend/core/indicators` 现算生成） |
