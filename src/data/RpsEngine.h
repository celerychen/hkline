#pragma once
// ============================================================
// RpsEngine.h —— 全市场 RPS 计算与查询（五套宇宙）
// ------------------------------------------------------------
// 对齐 Python hqaiquant/backend/core/{return_cache,rps_series_cache,rps_grouped_cache}.py：
//   个股后复权、板块指数不复权的 N 日涨幅 -> 横截面 average 百分位排名（NaN 剔除）。
//
// 一次性加载 vipdoc 全市场日线并算好五套宇宙，之后按 (代码, 宇宙, N) 查询。
// 界面暂不接入；只暴露查询接口给指标适配器和诊断探针。
// ============================================================
#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace rps_engine {

struct Result {
    std::vector<int> dates;      // YYYYMMDD 升序
    std::vector<float> values;   // 与 dates 等长，NaN=当日无数据
    bool ok = false;
};

class Engine {
public:
    static Engine& Instance();

    // 加载并计算。vipdoc_root 为空时自动探测。返回是否至少有个股宇宙可用。
    bool Build(const std::string& vipdoc_root = "");

    bool Ready() const { return ready_; }

    // 后台懒加载（Mac UI 用）：首次调用启动线程，之后立即返回。
    void EnsureLoadedAsync(const std::string& vipdoc_root);
    bool IsLoaded() const { return loaded_.load(); }
    // 返回自上次查询以来是否刚加载完成（用于触发一次重绘）
    bool ConsumeJustLoaded();

    // kind: stock / industry_index / concept_index / industry_group / concept_group
    // group: 组内宇宙的板块名；指数/个股宇宙传空。n: 排名周期（须在 kNList 中）。
    Result Query(const std::string& code, const std::string& kind,
                 int n, const std::string& group = "") const;

    // 诊断输出（headless）
    void Dump(const std::string& code = "sh600000") const;

    struct Impl;   // 文件内实现使用（非 public API）
private:
    Engine();
    std::unique_ptr<Impl> impl_;
    bool ready_ = false;
    std::atomic<bool> loaded_{false};
    std::atomic<bool> just_loaded_{false};
    std::atomic<bool> loading_{false};
};

}  // namespace rps_engine
