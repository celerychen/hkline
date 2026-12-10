#pragma once
// ============================================================
// RpsUniverse.h —— RPS 五套排名宇宙的标的解析
// ------------------------------------------------------------
// 对齐 Python hqaiquant/backend/core/sector_source.py：
//   stock          全部 A 股个股（vipdoc/sh,sz,bj/lday 扫描）
//   industry_index 行业指数（tdxhy.cfg T码 -> tdxzs3.cfg 880 代码）
//   concept_index  概念指数（infoharbor_block.dat #GN_ 段的 880 代码）
//   industry_group 行业内个股（tdxhy.cfg 按 T 码分组）
//   concept_group  概念内个股（infoharbor_block.dat #GN_ 成分）
//
// 所有路径从 vipdoc root 推导：<root>/../T0002/hq_cache/。
// 本文件只解析"标的清单"，不读行情、不算指标。
// ============================================================
#include <map>
#include <string>
#include <vector>

namespace rps_universe {

enum class Kind {
    Stock, IndustryIndex, ConceptIndex, IndustryGroup, ConceptGroup
};

// 一个排名单元：指数宇宙 = 一个代码；组内宇宙 = 一个板块名 + 成分股列表。
struct Group {
    std::string name;                    // 行业/概念名（指数宇宙时为空）
    std::string index_code;              // 指数宇宙的 880 代码（组内为空）
    std::vector<std::string> members;    // 组内成员代码，如 sh600000
};

// 一次解析全部五套。root = vipdoc 根目录。
struct UniverseSet {
    std::vector<std::string> stocks;                         // 全部个股代码
    std::vector<Group> industry_indexes, concept_indexes;    // 指数宇宙
    std::vector<Group> industry_groups, concept_groups;      // 组内宇宙
    bool ok = false;
};

UniverseSet LoadAll(const std::string& vipdoc_root);

// 个股判定：与 Python tdx_source._STOCK_PREFIXES 完全一致（排除指数/基金/债券/B股）
bool IsStockCode(const std::string& code);

// 工具：把 gbk 文件读入 UTF-8 字符串（失败返回空）
std::string ReadTextAuto(const std::string& path);

}  // namespace rps_universe
