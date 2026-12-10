#pragma once
// ============================================================
// DSL 求值器
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md §9.6 / §11
//
// 求值模型：**列式（逐语句、整列）**
//   - 每个表达式节点一次算出**整条序列**（n 根）
//   - 语句按源码顺序求值，后面的语句可引用前面的变量
//
// 语句语义（通达信）：
//   - `NAME := expr`  中间变量：算完写入变量表，**不登记输出线**
//   - `NAME : expr`   输出线：算完写入变量表，**并登记一条输出线**（含绘图属性）
//
// 函数调用走 S1~S3 的函数底座 `fivts_dsl::Lookup`（**已大小写不敏感**）：
//   - 序列参数 → `Arg::S(&series)`
//   - 常量参数 → `Arg::C(v)`
//
// **算术/比较/逻辑运算符是编译器内建的**（不在函数库里——
// `formula` 的函数表中没有 ADD/SUB/MUL/DIV，印证这一点），本文件实现。
//
// ============================================================
// 数据结构（重要）
// ------------------------------------------------------------
// **一份数据 + 索引**，不做冗余拷贝：
//
//   EvalResult::pool   —— 所有变量的值**连续存放**在同一个 buffer 里
//                         （预留 n × 语句数 容量，**一次分配**）
//   EvalResult::slots  —— 每个槽位一条记录：名字 + 在 pool 里的 offset + 绘图属性
//
// 「变量」和「输出线」不是两个东西：输出线只是**带绘图属性、且标记为输出**的变量。
// 所以它们共享 pool 里的同一段数据 —— 早期版本用两个容器（map + vector）
// 各存一份、再深拷贝进 EvalResult，同一条语句的数据被存了 **4 遍**，
// 那是**数据结构设计错误**，不是局部优化能补的。
//
// 变量名在**绑定期**就解析成槽位号（照搬通达信「编译期绑定」，
// 反编译实证：`*(float *)(base + 变量索引 * 4)`）——
// 求值期变量引用变成**一次数组下标**，零 map 查找、零字符串比较。
//
// ============================================================
// 效率约定
// ------------------------------------------------------------
//   1) `EvalExpr` 返回 `const Series*`（指向既有数据或中间缓冲），调用方不拷贝
//   2) 用户变量 / 内建行情 / 扩展数据 → 直接返回指针，**零拷贝**
//   3) 中间序列用 `EvalScope` 层级栈复用 → 稳态零分配
//   4) 最终结果一次性写入 `pool` 的对应段 → 每条语句零冗余写入
// ============================================================
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "Ast.h"
#include "Binder.h"
#include "indicators/fiv_ts/dsl/DslTypes.h"
#include "indicators/fiv_ts/ohlc.h"     // Frame（全局结构体）

namespace dsl {

class UserFormulaResolver;   // 用户公式解析接口（求值器只依赖它，不引头文件循环）
struct CompiledFormula;      // 被引用公式（已编译）快照

// ---------------- 槽位记录（pool 的索引视图）----------------
struct EvalSlot {
    std::string           name;        // 变量名（已转大写）
    std::vector<DrawAttr> attrs;       // 绘图属性（仅输出线有意义）
    size_t                offset = 0;  // 在 EvalResult::pool 中的起始下标
    size_t                length = 0;  // 序列长度
    bool                  is_output = false;   // 是否画到界面
    bool                  is_draw_stmt = false;// 绘图语句（STICKLINE/DRAWTEXT/DRAWICON 等）：是绘图指令，不计入数值输出线
    // 柱体起点序列（STICKLINE 的 PRICE1）：通达信是**逐根**从 PRICE1 画到 PRICE2
    // （见 CChartBarSerie::GetBarRectangle / DrawBar 的反编译），故这里存整条序列，
    // 不能只存标量——PRICE1 一旦是序列（例如随 K 线变化），标量做法立刻失效。
    std::vector<float>       bar_base_series;
    // 空心柱（虚框）：STICKLINE(...,EMPTY) 的 EMPTY≠0 时只描边，不填充。
    bool                  hollow = false;
    // 柱宽比例：STICKLINE 的 WIDTH/10（10≈满宽）。**仅记录，暂不参与柱宽计算**——
    // 依据 09_STICKLINE反汇编与实现.md §7.1，通达信的柱宽由「窗口宽/(组数+1)/点数」
    // 决定、WIDTH 并不参与；而 DrawCommand 里 bar_ratio>0 会替代 bar_width 把柱子压窄。
    bool                  has_bar_ratio = false;
    float                 bar_ratio = 0.f;
};

// ---------------- 求值结果 ----------------
struct EvalResult {
    // ---- 错误信息 ----
    bool        ok = true;
    std::string message;              // 失败原因
    int         line = 0;             // 出错行号
    std::string var_name;             // 出错涉及的变量名

    // **唯一的数据存储**：所有变量的值连续存放
    std::vector<float>   pool;
    // 每个变量一条记录（视图，不含数据）
    std::vector<EvalSlot> slots;

    // 取第 var_index 个变量的序列（零拷贝视图）；越界返回 nullptr
    const float* data(size_t var_index) const {
        if (var_index >= slots.size()) return nullptr;
        return pool.data() + slots[var_index].offset;
    }
    size_t length(size_t var_index) const {
        return var_index < slots.size() ? slots[var_index].length : 0;
    }
    // 按名字找变量下标；找不到返回 -1
    int find(const std::string& name) const {
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i].name == name) return (int)i;
        return -1;
    }
    // 按名字取序列（零拷贝视图）；找不到返回 nullptr
    const float* data_of(const std::string& name) const {
        const int idx = find(name);
        return idx < 0 ? nullptr : data((size_t)idx);
    }
    // 按名字取序列长度；找不到返回 0
    size_t length_of(const std::string& name) const {
        const int idx = find(name);
        return idx < 0 ? 0 : length((size_t)idx);
    }
    // 输出线（is_output 的槽位）下标列表，按语句顺序
    std::vector<size_t> output_slots() const {
        std::vector<size_t> out;
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i].is_output) out.push_back(i);
        return out;
    }
};

// ------------------------------------------------------------
// 求值作用域：中间序列池（层级栈）
// ------------------------------------------------------------
//
// 设计要点：
//   1) **层级栈**语义：Take() 取当前层（depth_++），ReleaseTo(level) 释放
//      level 以上的层。求值时「父节点先取自己的输出缓冲 → 再求值子节点」，
//      于是子节点永远在更深的层，父节点算完把子层一次性释放。
//   2) **引用稳定**：用 std::deque（push_back 不使已有元素引用失效）。
//      std::vector 扩容会让父节点已持有的 Series& 变成悬垂引用 —— 这是
//      真实存在的坑，不是理论担忧。
//   3) **跨次求值复用**：缓冲留在池里，下次求值直接用 → 稳态零分配。
class EvalScope {
public:
    explicit EvalScope(int n) : n_(n) {}

    // 取当前层的缓冲（内容未定义，由调用方填）
    fivts_dsl::Series& Take() {
        if (depth_ >= (int)buffers_.size()) buffers_.emplace_back();
        fivts_dsl::Series& buf = buffers_[(size_t)depth_];
        ++depth_;
        if ((int)buf.size() != n_) buf.resize((size_t)n_);
        return buf;
    }

    // 释放 level 以上的层（保留 level 及以下）
    void ReleaseTo(int level) {
        if (level < 0) level = 0;
        if (level < depth_) depth_ = level;
    }

    int  depth() const { return depth_; }
    void Reset() { depth_ = 0; }

private:
    int                            n_ = 0;
    int                            depth_ = 0;
    std::deque<fivts_dsl::Series>  buffers_;   // deque：引用稳定
};

// ---------------- 求值器 ----------------
class Evaluator {
public:
    // frame: 行情（提供内建变量 CLOSE/OPEN/HIGH/LOW/VOL/...）
    Evaluator(const Frame& frame, const Formula& formula);

    // 设置公式参数（标量）。通达信里 N / M / M1..M6 / N1..N3 / P1..P3 / LL / LH
    // 等是**用户可调参数**，不是行情数据，必须由宿主提供。
    void SetParam(const std::string& name, float value);
    bool HasParam(const std::string& name) const;

    // 注入**扩展数据**（宿主提供，非本股行情）：
    //   INDEXC/INDEXO/INDEXH/INDEXL/INDEXV  大盘指数
    //   ADVANCE/DECLINE                      涨跌家数
    //   PERIOD                                周期类型
    void SetExtra(const std::string& name, const fivts_dsl::Series& values);

    // 注入**用户公式解析器**：引用其他公式（USERFORMULA(...)）时按需查编译缓存。
    void SetResolver(UserFormulaResolver* r) { resolver_ = r; }

    // 注入**当前标的信息**：CODELIKE/NAMELIKE 据此判断代码/名称是否匹配模式串。
    // 字符串必须在本次 Run 期间保持有效（通常传 AppState 的成员）。
    void SetSymbol(const std::string& code, const std::string& name) {
        symbol_ = code; name_ = name;
    }

    // 注入「序列型参数」：被引用公式的 P1.. 可接收外部序列（而非仅标量）。
    // 求值器在引用其他公式时，把外层实参（可能是序列表达式）按位置绑给子公式的参数名。
    void SetSeriesParam(const std::string& name, const fivts_dsl::Arg& a);

    // 执行求值。
    //
    // **out 会被复用**：out.pool 的容量在多次 Run 之间保留 → 稳态零分配。
    // 调用方应重复使用同一个 EvalResult 对象（而不是每次新建）。
    bool Run(EvalResult& out);

private:
    // ---- 表达式求值 ----
    //
    // 返回 `Arg`（能表达常量 / 拥有型序列 / 非拥有视图三种形态）：
    //   - 变量 / 行情 / 扩展数据 → 非拥有视图（零拷贝）
    //   - 常量 → Arg::C
    //   - 运算 / 函数 → scope_ 池里的中间缓冲（Arg::S 指向它）
    //
    // **调用方不得释放**，只读；中间缓冲的生命周期由 scope_ 的层级栈管理。
    fivts_dsl::Arg EvalExpr(const Expr* expr);
    fivts_dsl::Arg EvalVariable(const Expr* expr);
    fivts_dsl::Arg EvalNumber(const Expr* expr);
    fivts_dsl::Arg EvalString(const Expr* expr);
    fivts_dsl::Arg EvalUnary(const Expr* expr);
    fivts_dsl::Arg EvalBinary(const Expr* expr);
    fivts_dsl::Arg EvalFunction(const Expr* expr);
    // 用户公式引用（USERFORMULA[.OUT](...)）：查解析器、建子求值器、取指定输出线。
    fivts_dsl::Arg EvalUserCall(const CompiledFormula* cf, const Expr* expr);

    // ---- 内建变量（零拷贝：直接返回 frame_ / 缓存的指针）----
    bool LookupBuiltin(const std::string& name, const fivts_dsl::Series*& out);

    // ---- 错误 ----
    bool Fail(const std::string& msg, int line, const std::string& var = std::string());

    const Frame&          frame_;    // 行情（注意：Frame 是全局结构体，不在 fivts 命名空间）
    const Formula&        formula_;
    int                  n_ = 0;                       // K 线根数

    // ---- 绑定期产物：变量名 → 槽位（求值期只用 slot 索引，不查表）----
    Binding               binding_;
    const float*          pool_base_ = nullptr;         // 当前 pool 首地址（变量引用用）

    // ---- 用户公式引用 ----
    UserFormulaResolver*  resolver_ = nullptr;          // 用户公式解析器（可为空）
    std::map<std::string, fivts_dsl::Arg> series_params_;  // 序列型参数（P1.. 可接序列）

    // ---- 公式参数与扩展数据（宿主注入）----
    std::map<std::string, float>  params_;              // 公式参数（标量）
    std::map<std::string, fivts_dsl::Series> extra_;   // 扩展数据（宿主注入）
    std::string symbol_;                                // 当前标的代码（CODELIKE）
    std::string name_;                                  // 当前标的名称（NAMELIKE）

    // ---- 效率：复用缓冲（避免每次求值重新分配）----
    EvalScope                 scope_;              // 中间序列池
    std::map<std::string, fivts_dsl::Series> param_buffers_;  // 标量参数展开的整列
    fivts_dsl::Series         scratch_;            // 通用临时缓冲
    fivts_dsl::Series         window_buf_;         // 滑窗环形缓冲
    std::vector<char>         window_ok_;          // 滑窗有效性标记
    fivts_dsl::Series         vol_cache_;          // VOL 转 float 的缓存
    fivts_dsl::Series         amount_cache_;       // AMOUNT 转 float 的缓存

    std::string          err_msg_;
    int                  err_line_ = 0;
    std::string          err_var_;
};

}  // namespace dsl
