#include "DrawFunctions.h"
#include <algorithm>
#include <cstring>

namespace formula {
namespace drawfn {

namespace {

// 条件序列 → 掩码（通达信语义：数值非 0 即成立；NaN 视为不成立）
const uint8_t* BuildMask(const DrawArgs& ctx, const Arg& cond, int count) {
    if (ctx.mask_scratch == nullptr || count <= 0) return nullptr;
    ctx.mask_scratch->emplace_back((size_t)count, (uint8_t)0);
    std::vector<uint8_t>& mask = ctx.mask_scratch->back();
    for (int i = 0; i < count; ++i) {
        const float value = ctx.fn->At(cond, i);
        mask[(size_t)i] = (IsValid(value) && value != 0.f) ? 1 : 0;
    }
    return mask.data();
}

// 参数 → 连续 float 数组（常量参数物化到 float_scratch，序列参数零拷贝）
const float* Materialize(const DrawArgs& ctx, const Arg& arg, int count) {
    if (ctx.fn == nullptr || count <= 0) return nullptr;
    if (!arg.isConst) {
        if (arg.s == nullptr || arg.s->Size() < count) return nullptr;
        return arg.s->v.data();
    }
    if (ctx.float_scratch == nullptr) return nullptr;
    ctx.float_scratch->emplace_back((size_t)count, arg.c);
    return ctx.float_scratch->back().data();
}

int IntArg(const DrawArgs& ctx, const Arg* args, int argc, int index, int default_value) {
    if (args == nullptr || index >= argc) return default_value;
    const float value = ctx.fn->At(args[index], 0);
    if (!IsValid(value)) return default_value;
    return (int)value;
}

} // namespace

// ============================================================
// STICKLINE(COND, PRICE1, PRICE2, WIDTH, EMPTY)
//
// 反汇编依据（TCalc64.dll FUN_180008b00）：
//   它不"算一个数值"，而是把 5 个参数序列 memcpy 拼接成 5n 的连续输出块
//     [0n] COND  [1n] PRICE1  [2n] PRICE2  [3n] WIDTH  [4n] EMPTY
//   然后逐根判断：COND/PRICE1/PRICE2/WIDTH 任一 == 无效值(-4.0398e34)
//                 → 把 COND 位置 0，即"这一根不画"。
//   绘制落在 TDXCtrlMore100 的 CChartBarSerie：
//     GetBarRectangle: Y == 无效值 → 矩形全 0（DrawAll 跳过）；柱高 < 2px 补到 2px
//     DrawBar:         实心走 FillRect，空心/立体走 GDI+ 描边
//
// 本实现的对应（无效值用 NaN，语义与 TD 哨兵值等价）：
//   * COND 非 0 且 COND/PRICE1/PRICE2 均有效 → 画该根（否则不画）
//   * WIDTH 0~10 按"K 线间距的比例"解释，10 ≈ 满宽；EMPTY 非 0 即空心
//   * 柱高下限 2px（对齐 GetBarRectangle）
//   * by_sign 时按 PRICE2 正负取 color / color2（对应 TD 的 COLORSTICK 双色柱）
// ============================================================
void STICKLINE(const DrawArgs& ctx, const Arg* args, int argc,
               std::vector<drawcmd::DrawCommand>& out) {
    if (ctx.fn == nullptr || args == nullptr || argc < 3) return;
    const int count = ctx.fn->n;
    if (count <= 0) return;

    const float* cond   = Materialize(ctx, args[0], count);
    const float* price1 = Materialize(ctx, args[1], count);
    const float* price2 = Materialize(ctx, args[2], count);
    if (cond == nullptr || price1 == nullptr || price2 == nullptr) return;

    // 掩码：对齐 TD —— 前几个参数任一无效则该根不画
    std::vector<uint8_t>* mask = nullptr;
    if (ctx.mask_scratch != nullptr) {
        ctx.mask_scratch->emplace_back((size_t)count, (uint8_t)0);
        mask = &ctx.mask_scratch->back();
        for (int i = 0; i < count; ++i) {
            const float c = cond[(size_t)i];
            const bool ok = IsValid(c) && IsValid(price1[(size_t)i]) &&
                            IsValid(price2[(size_t)i]) && (c != 0.f);
            (*mask)[(size_t)i] = ok ? 1 : 0;
        }
    }

    drawcmd::DrawCommand command;
    command.prim   = drawcmd::Prim::BarV;
    command.pane   = ctx.pane;
    command.z      = ctx.z;
    command.mask   = (mask != nullptr && !mask->empty()) ? mask->data() : nullptr;
    command.values.y1 = price1;
    command.values.y2 = price2;
    command.values.count = count;

    const int width = IntArg(ctx, args, argc, 3, 8);
    command.style.bar_ratio  = std::min(1.f, std::max(0.05f, (float)width / 10.f));
    command.style.hollow     = (IntArg(ctx, args, argc, 4, 0) != 0);
    command.style.color      = ctx.color;
    command.style.color2     = ctx.color2;
    command.style.min_height = 2.f;      // 对齐 GetBarRectangle：柱高不足 2px 补到 2px

    // 按 PRICE2 正负取色（color_index: 1 → color，0 → color2）
    if (ctx.by_sign && ctx.mask_scratch != nullptr) {
        ctx.mask_scratch->emplace_back((size_t)count, (uint8_t)0);
        std::vector<uint8_t>& index = ctx.mask_scratch->back();
        for (int i = 0; i < count; ++i)
            index[(size_t)i] = (IsValid(price2[(size_t)i]) && price2[(size_t)i] >= 0.f) ? 1 : 0;
        command.color_index = index.data();
    }

    out.push_back(command);
}

// ============================================================
// DRAWTEXT(COND, PRICE, TEXT)
// ============================================================
void DRAWTEXT(const DrawArgs& ctx, const Arg* args, int argc,
              std::vector<drawcmd::DrawCommand>& out) {
    if (ctx.fn == nullptr || args == nullptr || argc < 2) return;
    const int count = ctx.fn->n;
    if (count <= 0) return;

    const float* price = Materialize(ctx, args[1], count);

    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::TextXY;
    command.pane = ctx.pane;
    command.z    = ctx.z;
    command.mask = BuildMask(ctx, args[0], count);
    command.values.y1 = price;
    command.values.count = count;
    command.text   = ctx.label;
    command.text_x = 0.f;
    command.text_y = -14.f;            // 画在价格上方一行
    command.style.color = ctx.color;

    out.push_back(command);
}

// ============================================================
// DRAWICON(COND, PRICE, TYPE)
//   TYPE 只用来挑半径（没有位图图标表）
// ============================================================
void DRAWICON(const DrawArgs& ctx, const Arg* args, int argc,
              std::vector<drawcmd::DrawCommand>& out) {
    if (ctx.fn == nullptr || args == nullptr || argc < 2) return;
    const int count = ctx.fn->n;
    if (count <= 0) return;

    const float* price = Materialize(ctx, args[1], count);

    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Dot;
    command.pane = ctx.pane;
    command.z    = ctx.z;
    command.mask = BuildMask(ctx, args[0], count);
    command.values.y1 = price;
    command.values.count = count;

    const int type = IntArg(ctx, args, argc, 2, 1);
    command.style.radius = (type >= 2) ? 4.5f : 3.f;
    command.style.color  = ctx.color;

    out.push_back(command);
}

// ============================================================
// 注册表
// ============================================================
namespace {
const DrawFnEntry kDrawRegistry[] = {
    { "STICKLINE", STICKLINE, 3, 5 },   // COND, PRICE1, PRICE2, [WIDTH], [EMPTY]
    { "DRAWTEXT",  DRAWTEXT,  2, 3 },   // COND, PRICE, [TEXT 由 DrawArgs::label 提供]
    { "DRAWICON",  DRAWICON,  2, 3 },   // COND, PRICE, [TYPE]
};
const int kDrawRegistryCount = (int)(sizeof(kDrawRegistry) / sizeof(kDrawRegistry[0]));
} // namespace

const DrawFnEntry* LookupDraw(const char* name) {
    if (name == nullptr) return nullptr;
    for (int i = 0; i < kDrawRegistryCount; ++i)
        if (std::strcmp(kDrawRegistry[i].name, name) == 0) return &kDrawRegistry[i];
    return nullptr;
}

int DrawRegistrySize() { return kDrawRegistryCount; }

const DrawFnEntry* DrawRegistryAt(int index) {
    if (index < 0 || index >= kDrawRegistryCount) return nullptr;
    return &kDrawRegistry[index];
}

} // namespace drawfn
} // namespace formula
