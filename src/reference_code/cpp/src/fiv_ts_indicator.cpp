#include "fiv_ts_indicator.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace fivts {

namespace {
std::string upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}
std::string trim(const std::string& s) {
    const size_t b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return "";
    const size_t e = s.find_last_not_of(" \t");
    return s.substr(b, e - b + 1);
}
}  // namespace

int Params::get_int(const std::string& key, int def) const {
    auto it = kv_.find(key);
    if (it == kv_.end() || it->second.empty()) return def;
    return std::stoi(it->second);
}

float Params::get_float(const std::string& key, float def) const {
    auto it = kv_.find(key);
    if (it == kv_.end() || it->second.empty()) return def;
    return std::stof(it->second);
}

bool Params::get_bool(const std::string& key, bool def) const {
    auto it = kv_.find(key);
    if (it == kv_.end() || it->second.empty()) return def;
    std::string v = upper(trim(it->second));
    if (v == "1" || v == "TRUE" || v == "YES" || v == "ON") return true;
    if (v == "0" || v == "FALSE" || v == "NO" || v == "OFF") return false;
    return def;
}

std::string Params::get_str(const std::string& key, const std::string& def) const {
    auto it = kv_.find(key);
    if (it == kv_.end() || it->second.empty()) return def;
    return it->second;
}

std::vector<int> Params::get_periods(const std::string& key, const std::vector<int>& def) const {
    auto it = kv_.find(key);
    if (it == kv_.end() || it->second.empty()) return def;
    std::vector<int> out;
    std::stringstream ss(it->second);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        tok = trim(tok);
        if (!tok.empty()) out.push_back(std::stoi(tok));
    }
    return out.empty() ? def : out;
}

Registry& Registry::instance() {
    static Registry r;
    return r;
}

void Registry::add(const std::string& name, Factory f) {
    factories_[upper(name)] = f;
}

std::unique_ptr<Indicator> Registry::create(const std::string& name) const {
    auto it = factories_.find(upper(name));
    if (it == factories_.end()) {
        std::string avail;
        for (const auto& kv : factories_) { if (!avail.empty()) avail += ", "; avail += kv.first; }
        throw std::runtime_error("不支持的指标: " + upper(name) + "，可用指标: [" + avail + "]");
    }
    return it->second();
}

std::vector<std::string> Registry::names() const {
    std::vector<std::string> out;
    out.reserve(factories_.size());
    for (const auto& kv : factories_) out.push_back(kv.first);
    return out;
}

bool write_table(const std::string& path, const Frame& f, const Table& t) {
    std::vector<csv::ColumnRef> cols;
    cols.reserve(t.num.size() + t.vol.size() + t.str.size());
    for (const Column& c : t.num) {                 // 指标列：float
        csv::ColumnRef r;
        r.name = c.name;
        r.f = c.ref ? c.ref : &c.values;
        cols.push_back(std::move(r));
    }
    for (const VolColumn& c : t.vol) {              // 成交量/成交额列：double
        csv::ColumnRef r;
        r.name = c.name;
        r.vol = c.ref ? c.ref : &c.values;
        cols.push_back(std::move(r));
    }
    for (const StrColumn& c : t.str) {
        csv::ColumnRef r;
        r.name = c.name;
        r.s = &c.values;
        cols.push_back(std::move(r));
    }
    return csv::write_csv(path, f.date, cols);
}

}  // namespace fivts
