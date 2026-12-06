// min_parquet 实现：Arrow C++ 直读按票分片归档。本 TU 用 /std:c++20 编译
// （Arrow 23 头文件要求 C++20）；对外接口经 min_parquet.h 保持 C++17 兼容。
#include "min_parquet.h"

#include <arrow/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/reader.h>
#include <parquet/metadata.h>
#include <parquet/statistics.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#ifndef _WIN32
#define gmtime_s(tm, time) gmtime_r((time), (tm))
#endif

#include "platform/fs_util.h"

namespace min_parquet {
namespace {

struct Index {
    int shard_size = 100;
    bool explicit_map = false;          // v2 索引：每行 SYMBOL<tab>片号
    std::vector<std::string> symbols;   // 升序
    std::vector<int> shard_of;          // explicit_map 时与 symbols 等长
};

std::mutex g_mu;
std::map<std::string, Index> g_index;

const Index* GetIndex(const std::string& root) {
    std::lock_guard<std::mutex> lk(g_mu);
    auto it = g_index.find(root);
    if (it != g_index.end()) return &it->second;
    Index idx;
    std::ifstream f(root + "\\index.txt");
    if (!f) return nullptr;
    std::string line;
    if (!std::getline(f, line)) return nullptr;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("v2", 0) == 0) {
        idx.explicit_map = true;
    } else {
        idx.shard_size = std::atoi(line.c_str());
        if (idx.shard_size <= 0) idx.shard_size = 100;
    }
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (idx.explicit_map) {
            const size_t pos = line.find_last_of("\t ");
            if (pos == std::string::npos) continue;
            idx.symbols.push_back(line.substr(0, pos));
            idx.shard_of.push_back(std::atoi(line.c_str() + pos + 1));
        } else {
            idx.symbols.push_back(line);
        }
    }
    if (idx.symbols.empty()) return nullptr;
    if (idx.explicit_map && idx.shard_of.size() != idx.symbols.size()) return nullptr;
    auto res = g_index.emplace(root, std::move(idx));
    return &res.first->second;
}

bool CodeToSymbol(const std::string& code, std::string& sym) {
    if (code.size() < 3) return false;
    const std::string mkt = code.substr(0, 2);
    const std::string num = code.substr(2);
    if (mkt == "sh")      sym = num + ".XSHG";
    else if (mkt == "sz") sym = num + ".XSHE";
    else return false;
    return true;
}

bool ShardPath(const std::string& root, const std::string& code, std::string& path) {
    if (root.empty()) return false;
    std::string sym;
    if (!CodeToSymbol(code, sym)) return false;
    const Index* idx = GetIndex(root);
    if (!idx) return false;
    auto it = std::lower_bound(idx->symbols.begin(), idx->symbols.end(), sym);
    if (it == idx->symbols.end() || *it != sym) return false;
    const int rank = (int)(it - idx->symbols.begin());
    const int shard = idx->explicit_map ? idx->shard_of[(size_t)rank] : rank / idx->shard_size;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "shard_%03d.parquet", shard);
    path = root + "\\" + buf;
    return true;
}

// ts（真实 epoch ms）→ 北京墙钟 YYYYMMDDHHMM
int64_t TsToTime(int64_t ms) {
    time_t sec = (time_t)(ms / 1000) + 8 * 3600;
    struct tm g;
    gmtime_s(&g, &sec);
    return (int64_t)(g.tm_year + 1900) * 100000000LL + (int64_t)(g.tm_mon + 1) * 1000000LL
         + (int64_t)g.tm_mday * 10000LL + (int64_t)g.tm_hour * 100LL + g.tm_min;
}

}  // namespace

bool ArchiveSourceStamp(const std::string& archive_root, const std::string& code,
                        int64_t& mtime, uint64_t& size) {
    std::string path;
    if (!ShardPath(archive_root, code, path)) return false;
    uint64_t sz = 0, mt = 0;
    if (!plat::FileStat(path, sz, mt)) return false;
    size = sz;
    mtime = (int64_t)mt;
    return true;
}

bool LoadArchiveMinute(const std::string& archive_root, const std::string& code,
                       KLineSeries& out) {
    out.clear();
    std::string path;
    if (!ShardPath(archive_root, code, path)) return false;
    std::string sym;
    CodeToSymbol(code, sym);

    auto r_in = arrow::io::ReadableFile::Open(path);
    if (!r_in.ok()) return false;
    std::shared_ptr<arrow::io::RandomAccessFile> infile = *r_in;
    auto r_rd = parquet::arrow::OpenFile(infile, arrow::default_memory_pool());
    if (!r_rd.ok()) return false;
    std::unique_ptr<parquet::arrow::FileReader> reader = std::move(r_rd).ValueOrDie();

    std::shared_ptr<arrow::Schema> schema;
    if (!reader->GetSchema(&schema).ok()) return false;
    const int i_ts   = schema->GetFieldIndex("ts");
    const int i_sym  = schema->GetFieldIndex("symbol");
    const int i_o    = schema->GetFieldIndex("open");
    const int i_h    = schema->GetFieldIndex("high");
    const int i_l    = schema->GetFieldIndex("low");
    const int i_c    = schema->GetFieldIndex("close");
    const int i_v    = schema->GetFieldIndex("volume");
    const int i_a    = schema->GetFieldIndex("amount");
    if (i_ts < 0 || i_sym < 0 || i_o < 0 || i_h < 0 || i_l < 0 || i_c < 0 || i_v < 0 || i_a < 0)
        return false;
    const std::vector<int> cols = { i_ts, i_sym, i_o, i_h, i_l, i_c, i_v, i_a };

    auto md = reader->parquet_reader()->metadata();
    const int nrg = reader->num_row_groups();

    std::vector<Bar> raw;
    for (int rg = 0; rg < nrg; ++rg) {
        auto rgmd = md->RowGroup(rg);
        auto cc = rgmd->ColumnChunk(i_sym);
        auto stats = cc->statistics();
        if (stats && stats->HasMinMax()) {
            const std::string lo = stats->EncodeMin();
            const std::string hi = stats->EncodeMax();
            if (sym < lo || sym > hi) continue;   // 行组不含该票
        }
        std::shared_ptr<arrow::Table> table;
        if (!reader->ReadRowGroup(rg, cols, &table).ok()) return false;
        // table 列按 cols 顺序：0=ts 1=symbol 2=open 3=high 4=low 5=close 6=volume 7=amount
        auto tsCol = table->column(0);
        auto syCol = table->column(1);
        auto oCol  = table->column(2);
        auto hCol  = table->column(3);
        auto lCol  = table->column(4);
        auto cCol  = table->column(5);
        auto vCol  = table->column(6);
        auto aCol  = table->column(7);
        for (int ch = 0; ch < tsCol->num_chunks(); ++ch) {
            auto ts = std::static_pointer_cast<arrow::Int64Array>(tsCol->chunk(ch));
            // symbol 可能是 dictionary 编码（pandas category 写出）或 plain string
            std::shared_ptr<arrow::StringArray> sy;
            std::shared_ptr<arrow::DictionaryArray> sy_dict;
            auto syChunk = syCol->chunk(ch);
            if (syChunk->type_id() == arrow::Type::DICTIONARY) {
                sy_dict = std::static_pointer_cast<arrow::DictionaryArray>(syChunk);
                sy = std::static_pointer_cast<arrow::StringArray>(sy_dict->dictionary());
            } else {
                sy = std::static_pointer_cast<arrow::StringArray>(syChunk);
            }
            int want = -1;   // 字典模式下目标票的下标（-1 = 本块不含该票）
            if (sy_dict) {
                for (int64_t j = 0; j < sy->length(); ++j) {
                    if (sy->GetString(j) == sym) { want = (int)j; break; }
                }
                if (want < 0) continue;
            }
            auto o  = std::static_pointer_cast<arrow::DoubleArray>(oCol->chunk(ch));
            auto h  = std::static_pointer_cast<arrow::DoubleArray>(hCol->chunk(ch));
            auto l  = std::static_pointer_cast<arrow::DoubleArray>(lCol->chunk(ch));
            auto c  = std::static_pointer_cast<arrow::DoubleArray>(cCol->chunk(ch));
            auto v  = std::static_pointer_cast<arrow::DoubleArray>(vCol->chunk(ch));
            auto a  = std::static_pointer_cast<arrow::DoubleArray>(aCol->chunk(ch));
            const int64_t n = ts->length();
            for (int64_t i = 0; i < n; ++i) {
                if (sy_dict) {
                    if (sy_dict->GetValueIndex(i) != want) continue;
                } else if (sy->GetString(i) != sym) {
                    continue;
                }
                Bar b;
                b.time   = TsToTime(ts->Value(i));
                b.open   = (float)o->Value(i);
                b.high   = (float)h->Value(i);
                b.low    = (float)l->Value(i);
                b.close  = (float)c->Value(i);
                b.volume = v->Value(i);
                b.amount = a->Value(i);
                raw.push_back(b);
            }
        }
    }
    if (raw.empty()) return false;

    std::sort(raw.begin(), raw.end(),
              [](const Bar& x, const Bar& y) { return x.time < y.time; });

    // 每日 09:30 折进 09:31：open取0930 / high=max / low=min / close取0931 / 量额求和
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        const int64_t hm  = raw[i].time % 10000;
        const int64_t day = raw[i].time / 10000;
        if (hm == 930 && i + 1 < raw.size()
            && raw[i + 1].time / 10000 == day && raw[i + 1].time % 10000 == 931) {
            Bar& nxt = raw[i + 1];
            nxt.open   = raw[i].open;
            nxt.high   = std::max(raw[i].high, nxt.high);
            nxt.low    = std::min(raw[i].low,  nxt.low);
            nxt.volume += raw[i].volume;
            nxt.amount += raw[i].amount;
            continue;   // 丢弃 0930，close/time 保持 0931
        }
        out.push_back(raw[i]);
    }
    return !out.empty();
}

}  // namespace min_parquet