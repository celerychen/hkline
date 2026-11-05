#pragma once
// ============================================================
// chan_common：缠论基础定义（枚举 / 时间 / 异常 / 工具函数）
// 命名空间：chan
// 约定：变量名全小写；文件名 chan_ 打头
// ============================================================
#include <cstdint>
#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>

namespace chan {

// ---- K线级别（数值对齐原 KL_TYPE）----
enum class KLType : int {
    K1S = 1, K3S = 2, K5S = 3, K10S = 4, K15S = 5, K20S = 6, K30S = 7,
    K1M = 8, K3M = 9, K5M = 10, K10M = 11, K15M = 12, K30M = 13,
    K60M = 14, KDay = 15, KWeek = 16, KMon = 17, KQuarter = 18, KYear = 19,
};

// ---- K线/合并元素方向 ----
enum class KLineDir { Up, Down, Combine, Included };

// ---- 分形类型 ----
enum class FxType { Bottom, Top, Unknown };

// ---- 笔/线段方向 ----
enum class BiDir { Up, Down };

// ---- 笔类型 ----
enum class BiType { Unknown, Strict, SubValue, TiaokongThred, Daheng, Tuibi, Unstrict, TiaokongValue };

// ---- 买卖点类型（对应 BSP_TYPE）----
enum class BspType { T1, T1P, T2, T2S, T3A, T3B };

// ---- 线段计算的输入级别：笔级 / 线段级 ----
enum class SegType { Bi, Seg };

// ---- 笔分形校验方法 ----
enum class FxCheckMethod { Strict, Loss, Half, Totally };

// ---- 尾部未确定线段处理方法 ----
enum class LeftSegMethod { All, Peak };

// ---- 背驰度量算法（精简为缠论相关的 5 种）----
enum class MacdAlgo { Area, Peak, FullArea, Slope, Amp };

// ---- 复权类型 ----
enum class AUType { QFQ, HFQ, None };

// ============================================================
// 缠论时间（对应 CTime）：ts 仅用于大小比较，天级别取 23:59
// ============================================================
class CTime {
public:
    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
    bool auto_flag = true;
    double ts = 0.0;

    CTime() {}
    CTime(int y, int m, int d, int h, int mi, int s = 0, bool aut = true)
        : year(y), month(m), day(d), hour(h), minute(mi), second(s), auto_flag(aut) {
        set_timestamp();
    }

    void set_timestamp();
    std::string to_str() const;
    std::string to_date_str(const std::string& splt = "") const;
    CTime to_date() const;

    bool operator>(const CTime& o) const { return ts > o.ts; }
    bool operator>=(const CTime& o) const { return ts >= o.ts; }
    bool operator<(const CTime& o) const { return ts < o.ts; }
    bool operator<=(const CTime& o) const { return ts <= o.ts; }
    bool operator==(const CTime& o) const { return ts == o.ts; }
};

// ============================================================
// 异常（对应 CChanException + ErrCode）
// ============================================================
enum class ErrCode : int {
    CommonError = 1,
    SrcDataNotFound = 3,
    SrcDataTypeErr = 4,
    ParaError = 5,
    ExtraKluErr = 6,
    SegEndValueErr = 7,
    SegEigenErr = 8,
    BiErr = 9,
    CombinerErr = 10,
    PlotErr = 11,
    ModelError = 12,
    SegLenErr = 13,
    EnvConfErr = 14,
    UnknownDbType = 15,
    FeatureError = 16,
    ConfigError = 17,
    SrcDataFormatError = 18,
    KlDataNotAlign = 202,
    KlDataInvalid = 203,
    KlTimeInconsistent = 204,
    KlNotMonotonous = 206,
    NoData = 210,
};

class CChanException : public std::runtime_error {
public:
    ErrCode errcode;
    explicit CChanException(const std::string& msg, ErrCode code = ErrCode::CommonError)
        : std::runtime_error(msg), errcode(code) {}
};

// ============================================================
// 工具函数
// ============================================================
inline BiDir revert_bi_dir(BiDir d) { return d == BiDir::Up ? BiDir::Down : BiDir::Up; }

// 是否重叠：equal=true 时边界相等也算重叠
inline bool has_overlap(float l1, float h1, float l2, float h2, bool equal = false) {
    return equal ? (h2 >= l1 && h1 >= l2) : (h2 > l1 && h1 > l2);
}

inline bool kltype_lt_day(KLType t) { return (int)t < (int)KLType::KDay; }
inline bool kltype_lte_day(KLType t) { return (int)t <= (int)KLType::KDay; }

// 校验级别顺序必须从大到小
void check_kltype_order(const std::vector<KLType>& lst);

}  // namespace chan
