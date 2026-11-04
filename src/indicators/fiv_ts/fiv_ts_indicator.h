#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ohlc.h"

// ============================================================================
// 指标策略层（对应 Python 的 BaseIndicator + IndicatorRegistry）
//
// Python 侧用「策略模式 + 注册表」组织指标：
//     @IndicatorRegistry.register("MA")
//     class MAIndicator(BaseIndicator):
//         def compute(self, df, params) -> DataFrame
//     IndicatorRegistry.create("MA", df, {"periods": [...]})
//
// C++ 侧原本是 20 个散装自由函数（返回值有 vector<float> / 出参 / 自定义 struct 三种，
// 参数各写各的），加新指标就得再动对外接口。这里补上同样的策略层：
//     · Indicator  ：统一抽象基类，唯一入口 compute(bars, params) -> Table
//     · Registry   ：按名字取策略实例（单例），未注册时报错并列出可用指标
//     · FIVTS_REGISTER("MA", MaIndicator)：对应 Python 的 @register 装饰器（静态自注册）
// 指标内核（compute_xxx）保持原样不动，适配器只负责「参数解析 + 列名 + 组织成 Table」。
// ============================================================================

namespace fivts {

// ── 参数：统一以字符串键值存，取用时按类型解析（对齐 Python 的 params: dict）──
class Params {
public:
    Params() = default;
    explicit Params(std::map<std::string, std::string> kv) : kv_(std::move(kv)) {}

    void set(const std::string& key, const std::string& value) { kv_[key] = value; }
    bool has(const std::string& key) const { return kv_.count(key) != 0; }

    int get_int(const std::string& key, int def) const;
    float get_float(const std::string& key, float def) const;
    // 也接受 "true/false/1/0/yes/no"（对齐 Python 的 bool 参数）
    bool get_bool(const std::string& key, bool def) const;
    std::string get_str(const std::string& key, const std::string& def) const;
    // "5,10,20" 或 "5" -> {5,10,20}
    std::vector<int> get_periods(const std::string& key, const std::vector<int>& def) const;

    const std::map<std::string, std::string>& raw() const { return kv_; }

private:
    std::map<std::string, std::string> kv_;
};

// ── 结果列 ──
// 【规则】除成交量/成交额外，指标列一律 float32 —— 这里用**两个不同的类型**把它焊死：
//   · Column    ：普通指标列，只有 float，没有 double 的任何入口
//   · VolColumn ：成交量/成交额列，double，**仅 VOL 指标可使用**
struct Column {
    std::string name;
    std::vector<float> values;                 // 自有结果
    const std::vector<float>* ref = nullptr;   // 借用输入帧的列（如 close 回显），零拷贝

    static Column of(std::string n, std::vector<float> v) {
        Column c; c.name = std::move(n); c.values = std::move(v); return c;
    }
    static Column borrow(std::string n, const std::vector<float>& v) {
        Column c; c.name = std::move(n); c.ref = &v; return c;
    }
};

// 成交量/成交额列：double（float32 只有 24 位尾数，1e8 级成交量会被舍入到 8e6 粒度）
struct VolColumn {
    std::string name;
    std::vector<double> values;
    const std::vector<double>* ref = nullptr;
};

// 字符串列（如 ZIGZAG 的 tentative=True/False、direction=up/down）
struct StrColumn {
    std::string name;
    std::vector<std::string> values;
};

// ── 统一结果表：float 列 + 成交量列 + 字符串列。date 直接从输入 Frame 取，不复制 ──
struct Table {
    std::vector<Column> num;       // 指标列（float32）
    std::vector<VolColumn> vol;    // 仅 VOL 使用
    std::vector<StrColumn> str;

    Table() { num.reserve(6); vol.reserve(1); str.reserve(1); }   // 列数已知，避免扩容重分配

    void add(std::string name, std::vector<float> v) { num.push_back(Column::of(std::move(name), std::move(v))); }
    void add_vol(std::string name, std::vector<double> v) {
        vol.push_back(VolColumn{std::move(name), std::move(v), nullptr});
    }
    void borrow_vol(std::string name, const std::vector<double>& v) {
        vol.push_back(VolColumn{std::move(name), {}, &v});
    }
    void add_str(std::string name, std::vector<std::string> v) { str.push_back(StrColumn{std::move(name), std::move(v)}); }

    // 常用回显列（借用，零拷贝）
    void add_close(const Frame& f) { num.push_back(Column::borrow("close", f.close)); }
    void add_volume(const Frame& f) { borrow_vol("volume", f.volume); }
    void add_amount(const Frame& f) { borrow_vol("AMOUNT", f.amount); }
};

// ── 策略基类（对应 BaseIndicator）──
class Indicator {
public:
    virtual ~Indicator() = default;
    // 注册名（大写），如 "MA"
    virtual const char* name() const = 0;
    // 统一计算入口：列式行情 + 参数 -> 结果表
    virtual Table compute(const Frame& f, const Params& p) const = 0;
};

// 把结果表写成 CSV（date 取自 Frame，数值列/字符串列按顺序输出）
bool write_table(const std::string& path, const Frame& f, const Table& t);

// ── 注册表（单例，对应 IndicatorRegistry）──
class Registry {
public:
    using Factory = std::unique_ptr<Indicator> (*)();

    static Registry& instance();

    void add(const std::string& name, Factory f);
    // 未注册时抛 std::runtime_error，消息里带可用指标列表（与 Python 行为一致）
    std::unique_ptr<Indicator> create(const std::string& name) const;
    std::vector<std::string> names() const;

private:
    std::map<std::string, Factory> factories_;
};

// 静态自注册：FIVTS_REGISTER("MA", MaIndicator) 等价于 Python 的 @IndicatorRegistry.register("MA")
template <class T>
struct AutoReg {
    explicit AutoReg(const char* n) {
        Registry::instance().add(n, []() -> std::unique_ptr<Indicator> {
            return std::unique_ptr<Indicator>(new T());
        });
    }
};

}  // namespace fivts

#define FIVTS_REGISTER(NAME, TYPE) \
    static ::fivts::AutoReg<TYPE> g_fivts_autoreg_##TYPE(NAME)
