// ============================================================
// chan_verify：对拍程序 —— 读 data CSV，算缠论（当前到"笔"），输出 JSON
// 用法：chan_verify [csv 路径] [输出 json 路径]
// ============================================================
#include <cstdio>
#include <iomanip>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

#include "chan_common.h"
#include "chan_klinelist.h"

using namespace chan;

static std::vector<KLineUnit*> load_csv(const std::string& path) {
    std::vector<KLineUnit*> res;
    std::ifstream f(path);
    if (!f) { std::printf("cannot open %s\n", path.c_str()); return res; }
    std::string line;
    std::getline(f, line);          // 跳过表头（可能带 BOM）
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> p;
        std::stringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, ',')) p.push_back(tok);
        if (p.size() < 6) continue;
        int y = std::stoi(p[0].substr(0, 4));
        int m = std::stoi(p[0].substr(5, 2));
        int d = std::stoi(p[0].substr(8, 2));
        CTime t(y, m, d, 0, 0);
        res.push_back(new KLineUnit(t, std::stof(p[2]), std::stof(p[3]),
                                    std::stof(p[4]), std::stof(p[5]), true));
    }
    return res;
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string csv = (argc > 1) ? argv[1] : "C:\\new_tdx64_reversed\\data\\sh000001_daily.csv";
    std::string out = (argc > 2) ? argv[2] : "C:\\new_tdx64_reversed\\src\\chan_test\\cpp_out.json";

    std::vector<KLineUnit*> klus = load_csv(csv);
    std::printf("loaded %zu bars\n", klus.size());

    ChanConfig config;
    KLineList kl_list(KLType::KDay, config);

    int idx = 0;
    for (KLineUnit* klu : klus) {
        klu->idx = idx++;
        klu->kl_type = KLType::KDay;
        kl_list.add_single_klu(klu);
    }
    try { kl_list.finish(); } catch (const std::exception& e) { std::printf("finish exception: %s\n", e.what()); }

    std::ofstream ofs(out);
    ofs << std::setprecision(15);
    auto& bis = kl_list.bi_list.bi_list;

    ofs << "{\n  \"klc\": [\n";
    for (size_t i = 0; i < kl_list.lst.size(); ++i) {
        KLine* klc = kl_list.lst[i];
        const char* dir = (klc->dir == KLineDir::Up) ? "UP" : (klc->dir == KLineDir::Down ? "DOWN" : "COMBINE");
        const char* fx = (klc->fx == FxType::Top) ? "TOP" : (klc->fx == FxType::Bottom ? "BOTTOM" : "UNKNOWN");
        ofs << "    {\"idx\": " << klc->idx << ", \"dir\": \"" << dir << "\", \"fx\": \"" << fx
            << "\", \"low\": " << klc->low << ", \"high\": " << klc->high
            << ", \"klu_cnt\": " << klc->lst.size() << "}"
            << (i + 1 < kl_list.lst.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"bi\": [\n";
    for (size_t i = 0; i < bis.size(); ++i) {
        CBi* bi = bis[i];
        ofs << "    {\"idx\": " << bi->idx
            << ", \"dir\": \"" << (bi->is_up() ? "UP" : "DOWN") << "\""
            << ", \"begin_klc\": " << bi->begin_klc->idx
            << ", \"end_klc\": " << bi->end_klc->idx
            << ", \"is_sure\": " << (bi->is_sure ? "true" : "false")
            << ", \"begin_val\": " << bi->get_begin_val()
            << ", \"end_val\": " << bi->get_end_val() << "}"
            << (i + 1 < bis.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"seg\": [\n";
    auto& segs = kl_list.seg_list->lst;
    for (size_t i = 0; i < segs.size(); ++i) {
        CSeg<CBi>* seg = segs[i];
        ofs << "    {\"idx\": " << seg->idx
            << ", \"dir\": \"" << (seg->is_up() ? "UP" : "DOWN") << "\""
            << ", \"start_bi\": " << seg->start_bi->idx
            << ", \"end_bi\": " << seg->end_bi->idx
            << ", \"is_sure\": " << (seg->is_sure ? "true" : "false")
            << ", \"begin_val\": " << seg->get_begin_val()
            << ", \"end_val\": " << seg->get_end_val() << "}"
            << (i + 1 < segs.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"segseg\": [\n";
    auto& segsegs = kl_list.segseg_list->lst;
    for (size_t i = 0; i < segsegs.size(); ++i) {
        CSeg<CSeg<CBi>>* seg = segsegs[i];
        ofs << "    {\"idx\": " << seg->idx
            << ", \"dir\": \"" << (seg->is_up() ? "UP" : "DOWN") << "\""
            << ", \"start_bi\": " << seg->start_bi->idx
            << ", \"end_bi\": " << seg->end_bi->idx
            << ", \"is_sure\": " << (seg->is_sure ? "true" : "false") << "}"
            << (i + 1 < segsegs.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"zs\": [\n";
    auto& zss = kl_list.zs_list->zs_lst;
    for (size_t i = 0; i < zss.size(); ++i) {
        CZS<CBi>* zs = zss[i];
        ofs << "    {\"idx\": " << i
            << ", \"begin_bi\": " << zs->begin_bi->idx
            << ", \"end_bi\": " << zs->end_bi->idx
            << ", \"low\": " << zs->low << ", \"high\": " << zs->high
            << ", \"peak_low\": " << zs->peak_low << ", \"peak_high\": " << zs->peak_high
            << ", \"is_sure\": " << (zs->is_sure ? "true" : "false")
            << ", \"sub_zs\": " << zs->sub_zs_lst.size() << "}"
            << (i + 1 < zss.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"segzs\": [\n";
    auto& segzss = kl_list.segzs_list->zs_lst;
    for (size_t i = 0; i < segzss.size(); ++i) {
        CZS<CSeg<CBi>>* zs = segzss[i];
        ofs << "    {\"idx\": " << i
            << ", \"begin_bi\": " << zs->begin_bi->idx
            << ", \"end_bi\": " << zs->end_bi->idx
            << ", \"low\": " << zs->low << ", \"high\": " << zs->high
            << ", \"is_sure\": " << (zs->is_sure ? "true" : "false") << "}"
            << (i + 1 < segzss.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"bsp\": [\n";
    auto bsps = kl_list.bs_point_lst->get_sorted_bsp_list();
    for (size_t i = 0; i < bsps.size(); ++i) {
        CBS_Point<CBi>* bsp = bsps[i];
        ofs << "    {\"bi_idx\": " << bsp->bi->idx
            << ", \"is_buy\": " << (bsp->is_buy ? "true" : "false")
            << ", \"type\": \"" << bsp->type2str() << "\""
            << ", \"klu_idx\": " << bsp->klu->idx
            << ", \"price\": " << bsp->bi->get_end_val() << "}"
            << (i + 1 < bsps.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n  \"segbsp\": [\n";
    auto segbsps = kl_list.seg_bs_point_lst->get_sorted_bsp_list();
    for (size_t i = 0; i < segbsps.size(); ++i) {
        CBS_Point<CSeg<CBi>>* bsp = segbsps[i];
        ofs << "    {\"bi_idx\": " << bsp->bi->idx
            << ", \"is_buy\": " << (bsp->is_buy ? "true" : "false")
            << ", \"type\": \"" << bsp->type2str() << "\""
            << ", \"klu_idx\": " << bsp->klu->idx
            << ", \"price\": " << bsp->bi->get_end_val() << "}"
            << (i + 1 < segbsps.size() ? "," : "") << "\n";
    }
    ofs << "  ]\n}\n";
    ofs.close();

    std::printf("klc=%zu bi=%zu seg=%zu\n", kl_list.lst.size(), bis.size(), kl_list.seg_list->size());
    return 0;
}
