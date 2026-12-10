// RPS 五套宇宙的标的解析：对齐 Python hqaiquant/backend/core/sector_source.py。
#include "RpsUniverse.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "TdxDayLoader.h"
#include "platform/fs_util.h"

namespace rps_universe {
namespace {

std::string Trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\r' || s[b] == '\n' || s[b] == '\t')) ++b;
    while (e > b && (s[e-1] == ' ' || s[e-1] == '\r' || s[e-1] == '\n' || s[e-1] == '\t')) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> Split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::istringstream is(s);
    std::string tok;
    while (std::getline(is, tok, sep)) out.push_back(tok);
    return out;
}

// 市场标志 -> 前缀（Python _PREFIX_MARKET / tdxhy 的 mkt_flag）
std::string MarketOf(const std::string& flag) {
    if (flag == "0") return "sz";
    if (flag == "1") return "sh";
    if (flag == "2") return "bj";
    return "";
}

// infoharbor_block.dat 成员 token: "0#000408" -> "sz000408"
std::string NormalizeMember(const std::string& tok) {
    const size_t p = tok.find('#');
    if (p == std::string::npos) return "";
    const std::string mkt = MarketOf(tok.substr(0, p));
    const std::string code = Trim(tok.substr(p + 1));
    return mkt.empty() || code.empty() ? "" : mkt + code;
}

std::string HqCacheDir(const std::string& vipdoc_root) {
    // <root>/vipdoc 的上一级 + /T0002/hq_cache
    std::string root = vipdoc_root;
    while (!root.empty() && (root.back() == '/' || root.back() == '\\')) root.pop_back();
    const size_t slash = root.find_last_of("/\\");
    if (slash != std::string::npos && slash > 0) {
        const std::string tail = root.substr(slash + 1);
        if (tail == "vipdoc" || tail == "VipDoc" || tail == "VIPDOC") root = root.substr(0, slash);
    }
    return root + "/T0002/hq_cache";
}

// T码 -> 行业名（tdxzs3.cfg 末字段）
std::map<std::string, std::string> LoadTcodeNames(const std::string& zs_path) {
    std::map<std::string, std::string> m;
    std::ifstream in(zs_path);
    std::string line;
    while (std::getline(in, line)) {
        auto p = Split(line, '|');
        if (p.size() < 6) continue;
        const std::string name = plat::WideToUtf8(plat::GbkToWide(Trim(p[0]).c_str(), (int)Trim(p[0]).size()));
        const std::string tc = Trim(p[5]);
        if (!name.empty() && !tc.empty()) m.emplace(tc, name);
    }
    return m;
}

// T码 -> 880 指数代码（tdxzs3.cfg 第 1 列以 880 开头）
std::map<std::string, std::string> LoadTcodeIndex(const std::string& zs_path) {
    std::map<std::string, std::string> m;
    std::ifstream in(zs_path);
    std::string line;
    while (std::getline(in, line)) {
        auto p = Split(line, '|');
        if (p.size() < 6) continue;
        const std::string code = Trim(p[1]);
        const std::string tc = Trim(p[5]);
        if (code.rfind("880", 0) == 0 && !tc.empty()) m.emplace(tc, code);
    }
    return m;
}

}  // namespace

bool IsStockCode(const std::string& code) {
    if (code.size() != 8) return false;
    const std::string mkt = code.substr(0, 2);
    const std::string num = code.substr(2);
    static const char* sh[] = {"600","601","603","605","688","689","900"};
    static const char* sz[] = {"000","001","002","003","300","301"};
    const char* const* prefixes = nullptr;
    size_t count = 0;
    if (mkt == "sh") { prefixes = sh; count = sizeof(sh)/sizeof(sh[0]); }
    else if (mkt == "sz") { prefixes = sz; count = sizeof(sz)/sizeof(sz[0]); }
    else return false;                              // bj 不在 Python _STOCK_PREFIXES 中
    for (size_t i = 0; i < count; ++i)
        if (num.rfind(prefixes[i], 0) == 0) return true;
    return false;
}

std::string ReadTextAuto(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    // 通达信这些配置文件都是 GBK；转宽再转 UTF-8（UTF-8 输入会被 GbkToWide 破坏，
    // 但本项目只用这些固定的 GBK 文件，不做探测）。
    return plat::WideToUtf8(plat::GbkToWide(raw.c_str(), (int)raw.size()));
}

UniverseSet LoadAll(const std::string& vipdoc_root) {
    UniverseSet u;
    const std::string hq = HqCacheDir(vipdoc_root);

    // ① 全市场个股：用现成扫描（sh+sz+bj）
    for (const auto& code : tdx_day::ListSymbols(vipdoc_root, true))
        if (IsStockCode(code)) u.stocks.push_back(code);

    const std::string zs = hq + "/tdxzs3.cfg";
    const std::string hy = hq + "/tdxhy.cfg";
    const std::string hb = hq + "/infoharbor_block.dat";
    const auto tcode_name = LoadTcodeNames(zs);
    const auto tcode_index = LoadTcodeIndex(zs);

    // ②③ 行业指数 + ④ 行业组内：tdxhy.cfg 按 T 码分组
    std::map<std::string, Group> hy_groups;   // key = T 码
    {
        std::ifstream in(hy);
        std::string line;
        while (std::getline(in, line)) {
            auto p = Split(line, '|');
            if (p.size() < 3) continue;
            const std::string mkt = MarketOf(Trim(p[0]));
            const std::string code = Trim(p[1]);
            const std::string tc = Trim(p[2]);
            if (mkt.empty() || code.empty() || tc.empty()) continue;
            auto& g = hy_groups[tc];
            if (g.name.empty()) {
                auto it = tcode_name.find(tc);
                g.name = (it == tcode_name.end()) ? tc : it->second;
            }
            g.members.push_back(mkt + code);
        }
    }
    for (const auto& kv : hy_groups) {
        auto it = tcode_index.find(kv.first);
        if (it != tcode_index.end()) {
            Group g;
            g.name = kv.second.name;
            g.index_code = "sh" + it->second;
            u.industry_indexes.push_back(g);
        }
        u.industry_groups.push_back(kv.second);
    }

    // ⑤ 概念组内 + ③ 概念指数：infoharbor_block.dat 的 #GN_ 段
    {
        const std::string text = ReadTextAuto(hb);
        std::istringstream is(text);
        std::string line;
        Group cur;
        bool in_gn = false;
        auto flush = [&]() {
            if (in_gn && !cur.name.empty()) {
                if (!cur.index_code.empty()) u.concept_indexes.push_back(cur);
                u.concept_groups.push_back(cur);
            }
            cur = Group{};
            in_gn = false;
        };
        while (std::getline(is, line)) {
            line = Trim(line);
            if (line.empty()) continue;
            if (line[0] == '#') {
                flush();
                const std::string head = line.substr(1);
                const size_t us = head.find('_');
                if (us == std::string::npos) continue;
                if (Trim(head.substr(0, us)) != "GN") continue;
                auto parts = Split(head, ',');
                if (parts.empty()) continue;
                const size_t ns = parts[0].find('_');
                cur.name = (ns == std::string::npos) ? "" : Trim(parts[0].substr(ns + 1));
                if (parts.size() >= 3) cur.index_code = "sh" + Trim(parts[2]);
                in_gn = true;
                continue;
            }
            if (in_gn) {
                for (const auto& tok : Split(line, ',')) {
                    const std::string code = NormalizeMember(Trim(tok));
                    if (!code.empty()) cur.members.push_back(code);
                }
            }
        }
        flush();
    }

    u.ok = !u.stocks.empty();
    return u;
}

}  // namespace rps_universe
