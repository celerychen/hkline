// 阶段 G 验收：补齐的 ma_type 分支 + UI 参数是否真的生效
//   1) 五个指标的每个 ma_type 取值都必须 Build 成功，且各分支输出**互不相同**
//      （若 DMX 仍走 EMA 二分，IIR/ONE_EURO/JMA 三列会与 EMA 完全相同 -> 立即暴露）
//   2) 改 beta / phase / atr_norm / atr_period 后数值必须改变
//   3) 参数面板的条件显示（visible_when）必须按 ma_type 正确开关
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

#include "IndicatorCatalog.h"
#include "KLineData.h"
#include "LocalDataLoader.h"

using namespace indicator_catalog;

namespace {

int g_fail = 0;

void Check(bool ok, const char* what) {
    printf("  [%s] %s\n", ok ? "OK  " : "FAIL", what);
    if (!ok) ++g_fail;
}

// 取某指标某列的首个有效值（避免用绝对值判同）
bool FirstValid(const std::vector<float>& v, float& out) {
    for (float x : v) {
        if (x == x) { out = x; return true; }
    }
    return false;
}

bool SameSeries(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        const float x = a[i], y = b[i];
        if ((x != x) != (y != y)) return false;
        if (x == x && std::fabs(x - y) > 1e-6f) return false;
    }
    return true;
}

// 找到指标在目录中的下标（按内容匹配，忽略大小写）
int IndexOf(const wchar_t* code) {
    return FindByCode(std::wstring(code));
}

// 改一个 schema 槽位的值
void SetSlot(ParamSet& set, const std::vector<ParamSpec>& schema,
             const std::string& key, const std::wstring& text, float num, bool flag) {
    for (size_t k = 0; k < schema.size() && k < set.slots.size(); ++k) {
        if (schema[k].key != key) continue;
        if (schema[k].type == ParamType::Enum)  set.slots[k].text = text;
        else if (schema[k].type == ParamType::Bool) set.slots[k].flag = flag;
        else set.slots[k].num = num;
        return;
    }
}

} // namespace

int main(int argc, char** argv) {
    const std::string csv = (argc > 1) ? argv[1] : "data/sh000001_daily.csv";
    KLineSeries bars;
    if (!LoadBaostockCsv(csv, bars) || bars.empty()) {
        printf("[FAIL] 读入 CSV 失败: %s\n", csv.c_str());
        return 1;
    }
    const Frame frame = BuildFrame(bars);
    printf("数据: %s, %zu 根\n\n", csv.c_str(), bars.size());

    // ── 1) 五个指标的每个 ma_type 都必须生效且互不相同 ──
    struct Case { const wchar_t* code; const wchar_t* ma_key; const wchar_t* types[6]; };
    const Case cases[] = {
        { L"CHOP",      L"ma_type", { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", nullptr } },
        { L"DMX",       L"ma_type", { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", nullptr } },
        { L"MA_SLOPE",  L"ma_type", { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", nullptr } },
        { L"MACD",      L"ma_type", { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", nullptr } },
        { L"MA_INVERSE",L"ma_type", { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA", nullptr } },
    };

    for (const Case& c : cases) {
        printf("%s:\n", c.code);
        const int index = IndexOf(c.code);
        if (index < 0) { Check(false, "指标存在于目录"); continue; }
        const std::vector<ParamSpec>& schema = ParamSchema(index);

        // 收集每个类型的输出（用第一列）
        std::vector<std::vector<float>> outputs;
        std::vector<std::wstring> names;
        for (int t = 0; c.types[t] != nullptr; ++t) {
            ParamSet set = DefaultParams(index);
            SetSlot(set, schema, "ma_type", c.types[t], 0.f, false);
            Result r;
            if (!Build(index, frame, set, r) || r.lines.empty()) {
                Check(false, "Build 失败");
                continue;
            }
            // 取「受平滑参数影响」的那一列（CHOP 有 CHOP_14 与 CHOP_MA_* 两列，
            // 平滑参数只影响后者；DMX 只有 1 列；MACD 取 DIF）
            size_t pick = 0;
            for (size_t k = 0; k < r.column_names.size(); ++k) {
                const std::string& cn = r.column_names[k];
                if (cn.find("CHOP_MA") != std::string::npos) { pick = k; break; }
            }
            outputs.push_back(r.lines[pick]);
            names.push_back(c.types[t]);
        }

        // 两两比较：不同类型必须给出不同曲线
        bool all_differ = true;
        for (size_t a = 0; a < outputs.size(); ++a) {
            for (size_t b = a + 1; b < outputs.size(); ++b) {
                if (SameSeries(outputs[a], outputs[b])) {
                    printf("  [FAIL] %s 与 %s 输出完全相同（分支未真正生效）\n",
                           names[a].c_str(), names[b].c_str());
                    all_differ = false;
                }
            }
        }
        Check(all_differ, "各 ma_type 输出互不相同（分支真实生效）");
    }

    printf("\n");

    // ── 2) 参数改动必须引起数值变化 ──
    struct ParamCase { const wchar_t* code; const char* key; float v1; float v2; const char* label; };
    const ParamCase pcases[] = {
        { L"CHOP",       "ma_beta",    0.25f, 0.05f, "beta 影响 CHOP 平滑" },
        { L"CHOP",       "ma_phase",   0.f,   50.f,  "phase 影响 CHOP 平滑" },
        { L"DMX",        "ma_beta",    0.25f, 0.05f, "beta 影响 DMX 平滑" },
        { L"DMX",        "ma_phase",   0.f,   50.f,  "phase 影响 DMX 平滑" },
        { L"MA_SLOPE",   "beta",       0.25f, 0.05f, "beta 影响 MA_SLOPE" },
        { L"MA_SLOPE",   "phase",      0.f,   50.f,  "phase 影响 MA_SLOPE" },
        { L"MACD",       "beta",       0.05f, 0.25f, "beta 影响 MACD" },
        { L"MACD",       "phase",      0.f,   50.f,  "phase 影响 MACD" },
        { L"MA_INVERSE", "beta",       0.25f, 0.05f, "beta 影响 MA_INVERSE" },
        { L"MA_INVERSE", "phase",      0.f,   50.f,  "phase 影响 MA_INVERSE" },
    };
    for (const ParamCase& pc : pcases) {
        const int index = IndexOf(pc.code);
        const std::vector<ParamSpec>& schema = ParamSchema(index);

        // 只在对应分支下测（beta 对 IIR/ONE_EURO、phase 对 JMA）
        const bool is_phase = (std::string(pc.key).find("phase") != std::string::npos);
        ParamSet base = DefaultParams(index);
        SetSlot(base, schema, "ma_type", is_phase ? L"JMA" : L"IIR", 0.f, false);

        ParamSet s1 = base, s2 = base;
        SetSlot(s1, schema, pc.key, L"", pc.v1, false);
        SetSlot(s2, schema, pc.key, L"", pc.v2, false);

        Result r1, r2;
        const bool b1 = Build(index, frame, s1, r1);
        const bool b2 = Build(index, frame, s2, r2);
        bool changed = false;
        if (b1 && b2 && !r1.lines.empty() && !r2.lines.empty()) {
            // 取受该参数影响的列（CHOP 取 CHOP_MA_*；其余取第 0 列）
            size_t p1 = 0, p2 = 0;
            for (size_t k = 0; k < r1.column_names.size(); ++k) {
                if (r1.column_names[k].find("CHOP_MA") != std::string::npos) { p1 = k; break; }
            }
            for (size_t k = 0; k < r2.column_names.size(); ++k) {
                if (r2.column_names[k].find("CHOP_MA") != std::string::npos) { p2 = k; break; }
            }
            changed = !SameSeries(r1.lines[p1], r2.lines[p2]);
        }
        Check(changed, pc.label);
    }

    // ATR 归一化开关
    {
        const int index = IndexOf(L"MACD");
        const std::vector<ParamSpec>& schema = ParamSchema(index);
        ParamSet s1 = DefaultParams(index), s2 = DefaultParams(index);
        SetSlot(s1, schema, "atr_norm", L"", 0.f, false);
        SetSlot(s2, schema, "atr_norm", L"", 0.f, true);
        Result r1, r2;
        const bool ok = Build(index, frame, s1, r1) && Build(index, frame, s2, r2) &&
                        !SameSeries(r1.lines[0], r2.lines[0]);
        Check(ok, "ATR 归一化开关生效");
    }
    // ATR 周期
    {
        const int index = IndexOf(L"MACD");
        const std::vector<ParamSpec>& schema = ParamSchema(index);
        ParamSet s1 = DefaultParams(index), s2 = DefaultParams(index);
        SetSlot(s1, schema, "atr_norm", L"", 0.f, true);
        SetSlot(s2, schema, "atr_norm", L"", 0.f, true);
        SetSlot(s1, schema, "atr_period", L"", 14.f, false);
        SetSlot(s2, schema, "atr_period", L"", 20.f, false);
        Result r1, r2;
        const bool ok = Build(index, frame, s1, r1) && Build(index, frame, s2, r2) &&
                        !SameSeries(r1.lines[0], r2.lines[0]);
        Check(ok, "ATR 周期生效");
    }

    // ── 3) 参数面板的条件显示（visible_when）必须按依赖值正确开关 ──
    printf("\n条件显示:\n");
    {
        const int index = IndexOf(L"MACD");
        const std::vector<ParamSpec>& schema = ParamSchema(index);
        // 找 beta / phase / atr_period 三个槽位
        int iBeta = -1, iPhase = -1, iAtr = -1;
        for (size_t k = 0; k < schema.size(); ++k) {
            if (schema[k].key == "beta") iBeta = (int)k;
            if (schema[k].key == "phase") iPhase = (int)k;
            if (schema[k].key == "atr_period") iAtr = (int)k;
        }
        Check(iBeta >= 0 && iPhase >= 0 && iAtr >= 0, "MACD 的 beta/phase/atr_period 均在 schema 中");

        // beta 应只在 IIR / ONE_EURO 时显示
        const wchar_t* types[5] = { L"MA", L"EMA", L"IIR", L"ONE_EURO", L"JMA" };
        bool beta_ok = true, phase_ok = true, atr_ok = true;
        for (int t = 0; t < 5; ++t) {
            ParamSet set = DefaultParams(index);
            SetSlot(set, schema, "ma_type", types[t], 0.f, false);
            const bool expect_beta = (std::wstring(types[t]) == L"IIR" || std::wstring(types[t]) == L"ONE_EURO");
            const bool expect_phase = (std::wstring(types[t]) == L"JMA");
            // 复刻 Painter 的判定
            auto visible = [&](int idx) {
                const ParamSpec& sp = schema[(size_t)idx];
                if (sp.visible_when_key.empty()) return true;
                for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
                    if (schema[i].key != sp.visible_when_key) continue;
                    std::wstring v;
                    if (schema[i].type == ParamType::Enum) v = set.slots[i].text;
                    else if (schema[i].type == ParamType::Bool) v = set.slots[i].flag ? L"true" : L"false";
                    for (const std::wstring& o : sp.visible_when_values) if (o == v) return true;
                    return false;
                }
                return true;
            };
            if (iBeta >= 0 && visible(iBeta) != expect_beta) beta_ok = false;
            if (iPhase >= 0 && visible(iPhase) != expect_phase) phase_ok = false;
        }
        Check(beta_ok, "beta 仅在 IIR/ONE_EURO 时显示");
        Check(phase_ok, "phase 仅在 JMA 时显示");

        // atr_period 仅在 atr_norm=true 时显示
        ParamSet sOff = DefaultParams(index);
        SetSlot(sOff, schema, "atr_norm", L"", 0.f, false);
        ParamSet sOn = DefaultParams(index);
        SetSlot(sOn, schema, "atr_norm", L"", 0.f, true);
        auto visibleWith = [&](const ParamSet& set, int idx) {
            const ParamSpec& sp = schema[(size_t)idx];
            if (sp.visible_when_key.empty()) return true;
            for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
                if (schema[i].key != sp.visible_when_key) continue;
                std::wstring v;
                if (schema[i].type == ParamType::Enum) v = set.slots[i].text;
                else if (schema[i].type == ParamType::Bool) v = set.slots[i].flag ? L"true" : L"false";
                for (const std::wstring& o : sp.visible_when_values) if (o == v) return true;
                return false;
            }
            return true;
        };
        if (iAtr >= 0) {
            if (visibleWith(sOff, iAtr)) atr_ok = false;
            if (!visibleWith(sOn, iAtr)) atr_ok = false;
        }
        Check(atr_ok, "ATR周期 仅在 ATR归一化开启时显示");
    }

    printf("\n失败项: %d\n", g_fail);
    return g_fail ? 1 : 0;
}
