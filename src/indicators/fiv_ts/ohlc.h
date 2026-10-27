#pragma once
#include <string>
#include <vector>

// 行情数据：**列式存储（SoA）**，一列一个连续数组。
// 这样指标直接吃列引用（const vector<float>&），既不用把行式结构逐行拆成列，
// 也不会为每次计算复制一遍数据。读 CSV 时一次解析就填进各列。
// 数据类型约定（用户规则）：开盘/最高/最低/收盘 -> 32 位 float；成交量/成交额 -> double。
struct Frame {
    std::vector<std::string> date;
    std::vector<float> open, high, low, close;   // 价格：32 位 float
    std::vector<double> volume, amount;          // 成交量/成交额：double
    size_t size() const { return date.size(); }
};

namespace csv {

// 读 CSV（首行表头 date,open,high,low,close[,volume[,amount]]）-> 直接填列，不构造行式中间对象
bool read_frame(const std::string& path, Frame& out);

// 输出列：默认**借用**外部向量（如 close 回显），不复制。
// 数值只分两类：f = 指标列（float32）；vol = 成交量/成交额列（double，仅 VOL 使用）。
// s 非空表示字符串列（如 ZIGZAG）。
struct ColumnRef {
    std::string name;
    const std::vector<float>* f = nullptr;
    const std::vector<double>* vol = nullptr;
    const std::vector<std::string>* s = nullptr;
};

// 写出：按行遍历、按列取值，不构造任何中间行容器
// （旧实现的 vector<vector<double>> 每行一次堆分配，已移除）
bool write_csv(const std::string& path,
               const std::vector<std::string>& dates,
               const std::vector<ColumnRef>& cols);

}  // namespace csv
