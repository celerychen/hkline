#include "DslSymbol.h"

#include <cmath>
#include <cstddef>
#include <string>

namespace fivts_dsl {

namespace {

// 取纯数字代码："sh600000" -> "600000"，"600000" -> "600000"。
// 通达信 CODELIKE 的匹配对象是**证券代码数字部分**，不含市场前缀。
std::string DigitsOf(const std::string& symbol) {
    std::size_t i = 0;
    while (i < symbol.size() && (symbol[i] < '0' || symbol[i] > '9')) ++i;
    return symbol.substr(i);
}

}  // namespace

void CodeLike(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    if (argc < 1 || args[0].text == nullptr || ctx.symbol == nullptr) {
        FillNan(out, n);
        return;
    }
    const std::string code = DigitsOf(*ctx.symbol);
    const std::string& pat = *args[0].text;
    const float hit = (!pat.empty() && code.compare(0, pat.size(), pat) == 0) ? 1.f : 0.f;
    for (int i = 0; i < n; ++i) out[i] = hit;
}

void NameLike(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    if (argc < 1 || args[0].text == nullptr || ctx.name == nullptr) {
        FillNan(out, n);
        return;
    }
    const std::string& name = *ctx.name;
    const std::string& pat = *args[0].text;
    const float hit = (!pat.empty() && name.find(pat) != std::string::npos) ? 1.f : 0.f;
    for (int i = 0; i < n; ++i) out[i] = hit;
}

void ZtPrice(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    if (argc < 2) {
        FillNan(out, n);
        return;
    }
    const Arg& x_arg = args[0];   // 基期价（如前收）
    const Arg& n_arg = args[1];   // 涨跌幅（0.10/0.20/0.05）
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(x_arg, i);
        const float rate = ctx.At(n_arg, i);
        if (!IsValid(x) || !IsValid(rate)) { out[i] = Nan(); continue; }
        // 涨停价按最小变动价位 0.01 四舍五入（通达信 ZTPRICE 口径）。
        const float price = std::round(x * (1.f + rate) * 100.f) / 100.f;
        out[i] = price;
    }
}

}  // namespace fivts_dsl
