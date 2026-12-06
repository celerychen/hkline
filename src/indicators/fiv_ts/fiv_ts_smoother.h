#pragma once
#include <cstddef>
#include <string>
#include <vector>

// ============================================================
// 统一平滑分发器（本工程新增，非参考代码原文）
// ------------------------------------------------------------
// 参考代码把「按 ma_type 平滑」抄了三遍：
//   backend/core/indicators/chop.py::_smooth_chop
//   backend/core/indicators/dmx.py::_smooth_component
//   backend/core/indicators/ma_inverse.py::compute_ma
// 三份完全同构。C++ 侧原本只实现了子集（CHOP 只有 MA/EMA/NONE、DMX 只有
// MA/EMA、MA_INVERSE 只有 MA/EMA/JMA），缺失分支不是"报错"而是**静默出错**：
// DMX 把 IIR/ONE_EURO/JMA 全部按 EMA 算（fiv_ts_dmx.cpp 的 `== "MA" ? sma : ema`），
// 不报错、不出 NaN，数值是错的。
// 这里把逻辑收敛到一处，并补齐全部分支。
//
// ── 语义严格对齐 Python（backend/core/indicators/*.py）──
//
// 1) **输入序列的 NaN 前导**：Python 的均线类算子用 pandas，窗口不完整即 NaN
//    （rolling(p).mean() 前 p-1 个为 NaN；_calc_jma 前 length-1 个为 NaN）。
//    C++ 库原本用"无 NaN 扩展窗口"，两者**起算点不同**。
//
// 2) **递归滤波器的种子**（最关键）：EMA / IIR / ONE_EURO / JMA 都是**无限记忆**
//    滤波器 —— 起算点不同会让整条曲线**永久**不同。实测 CHOP+EMA 与 Python
//    差 10.19（相对误差 21%）；而 MA 是有限记忆窗口，起点只影响前 p 个点
//    （实测差 9.7e-5）。所以递归分支的起点必须与 Python 一致。
//
//    Python 的做法（chop.py::_smooth_chop）：
//        i0 = 首个有限值下标
//        sub = arr[i0:]                       # 切片
//        out[i0:] = f(sub)                    # 在子序列上新建滤波器
//    本实现**逐字等价**：先找 i0，再切子序列，在子序列上跑滤波器。
//    实测：对拍 Python 基线 maxabs = 0（完全一致）。
//
// 3) **NaN 传播**：窗口不完整 / 输入含 NaN 的位置输出保持 NaN。
//    这与"库内无 NaN 约定"不同，但**必须如此** —— 否则递归滤波器的种子就错了。
//
// 参数语义：
//   MA       rolling(period).mean()
//   EMA      ewm(span=period, adjust=False)
//   IIR      2 阶低通，alpha = 2/(period+1)，beta
//   ONE_EURO One Euro，min_cutoff = freq/(pi*(period-1))，beta
//   JMA      Jurik 自适应均线，phase（前 length-1 个为 NaN）
// ============================================================
namespace fivts_smooth {

enum class Kind {
    kNone,      // 不平滑（Python: "NONE" 或空串）
    kMa,
    kEma,
    kIir,
    kOneEuro,
    kJma,
};

// 解析 ma_type 字符串（大小写不敏感；未知类型按 kMa 兜底，对齐 Python 的 else 分支）
Kind ParseKind(const std::string& type);

// 按类型平滑一列，语义与 Python 的 _smooth_* 完全一致：
//   · 跳过输入序列的前导 NaN（i0 = 首个有限值下标），在 x[i0..] 上计算
//   · 输出与输入等长；[0, i0) 为 NaN
//   · 窗口不完整的位置（MA 的前 p-1 个、JMA 的前 length-1 个）保持 NaN
std::vector<float> Smooth(const std::vector<float>& x, Kind kind, int period,
                          float beta, float phase);

// EMA：从 start 起递归，[0, start) 保持 NaN。
// 用于 MACD 的 DEA —— Python 侧 dif 含 NaN 时 ewm 从首个有效值起算。
std::vector<float> EmaFrom(const std::vector<float>& x, int period, size_t start);

// 首个有限值下标（没有则返回 x.size()）
size_t FirstFinite(const std::vector<float>& x);

} // namespace fivts_smooth
