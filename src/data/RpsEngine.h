#pragma once
// ============================================================
// RpsEngine —— 全市场 RPS 的计算、缓存校验与查询
// ------------------------------------------------------------
// 口径对齐 Python hqaiquant/backend/core/{return_cache,rps_series_cache,
// rps_grouped_cache}.py：个股后复权、板块指数不复权的 N 日涨幅，
// 逐日做横截面 average 百分位排名（NaN 剔除）×100。
//
// 运行时不做全市场预加载：缓存有效时只校验 meta，查询某标的时才读它
// 自己的单个文件并驻留内存，启动与单票查询都是毫秒级。仅当缓存缺失
// 或过期，才从 vipdoc 全市场重算并落盘（UI 下由后台线程执行）。
// kind: stock / industry_index / concept_index / industry_group / concept_group。
// ============================================================
#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace rps_engine {

struct Result {
    std::vector<int> dates;      // YYYYMMDD 升序
    std::vector<float> values;   // 与 dates 等长，NaN 表示当日无数据
    bool ok = false;
};

class Engine {
public:
    static Engine& Instance();

    // 校验缓存；缓存缺失/过期时同步从 vipdoc 全市场重算并落盘。
    // vipdoc_root 为空时自动探测。UI 请用 EnsureLoadedAsync 走后台线程。
    bool Build(const std::string& vipdoc_root = "");

    bool Ready() const { return ready_.load(); }

    // 后台懒加载：首次调用启动线程；缓存已就绪则立即返回。
    void EnsureLoadedAsync(const std::string& vipdoc_root);
    bool IsLoaded() const { return loaded_.load(); }
    // 返回自上次查询以来是否刚加载完成（用于触发一次重绘）。
    bool ConsumeJustLoaded();

    // 按 (标的, 宇宙, N[, 板块名]) 查询；首次访问读盘，之后常驻内存。
    Result Query(const std::string& code, const std::string& kind,
                 int n, const std::string& group = "");

    // 找某标的所属的第一个行业 / 概念板块名；找不到返回空串。
    // kind: industry_group / concept_group。
    std::string FindGroup(const std::string& code, const std::string& kind);

    // 诊断输出（headless）。
    void Dump(const std::string& code = "sh600000");

    struct Impl;   // 文件内实现，非 public API
private:
    Engine();
    std::unique_ptr<Impl> impl_;
    std::atomic<bool> ready_{false};
    std::atomic<bool> loaded_{false};
    std::atomic<bool> just_loaded_{false};
    std::atomic<bool> loading_{false};
};

}  // namespace rps_engine
