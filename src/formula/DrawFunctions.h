#pragma once
// P3 绘图函数（通达信 DRAW* 系列的最小可用子集）
// ------------------------------------------------------------
// 与 P1/P2 的数值函数本质不同：
//   数值函数：Series 进 → Series 出（参与后续计算）
//   绘图函数：条件 + 数值 → **DrawCommand 指令**（不参与计算，只影响画面）
//
// 已实现 3 个（覆盖"涨停金色柱 / 买卖信号点 / 顶底文字"三类典型效果）：
//   STICKLINE(COND, PRICE1, PRICE2, WIDTH, EMPTY)  画柱（可空心）
//   DRAWTEXT (COND, PRICE, TEXT)                   条件成立处画文字
//   DRAWICON (COND, PRICE, TYPE)                   条件成立处画标记点
//
// 已知限制（Arg 模型目前只有 float / Series，没有字符串与图标资源）：
//   * 文字内容通过 DrawArgs::label 由调用方传入，不能写成公式里的字符串字面量
//   * DRAWICON 的 TYPE 只用于挑点半径/形状，没有通达信那套位图图标表
//   * 颜色通过 DrawArgs::color 传入，对应 TD 公式末尾的 ,COLORxxx
#include "DrawCommand.h"
#include "platform/Types.h"
#include "formula/Formula.h"
#include <vector>

namespace formula {
namespace drawfn {

// 绘图函数的调用上下文
struct DrawArgs {
    const FnCtx* fn = nullptr;                        // 数据上下文（提供 bars 与序列长度）
    int          pane = 0;                            // 目标 pane
    int          z    = drawcmd::Z_OVERLAY;           // 层序（叠加层默认 Z_OVERLAY）
    plat::Color color = { 1.f, 1.f, 1.f, 1.f };      // 对应公式末尾的 ,COLORxxx
    plat::Color color2 = { 1.f, 1.f, 1.f, 1.f };     // 次色（按正负取色时用）
    bool         by_sign = false;                     // 按数值正负在 color / color2 间取色
    const wchar_t* label = nullptr;                   // 文字类函数的文案
    // 指令里的指针必须活到回放结束 → 由调用方提供这两块存储，生命周期覆盖 Execute
    std::vector<std::vector<uint8_t>>* mask_scratch  = nullptr;
    std::vector<std::vector<float>>*   float_scratch = nullptr;
};

using DrawEmitter = void (*)(const DrawArgs& ctx, const Arg* args, int argc,
                             std::vector<drawcmd::DrawCommand>& out);

struct DrawFnEntry {
    const char* name;
    DrawEmitter emit;
    int         minArgs;
    int         maxArgs;
};

const DrawFnEntry* LookupDraw(const char* name);
int                DrawRegistrySize();
const DrawFnEntry* DrawRegistryAt(int index);

// TD 名字
void STICKLINE(const DrawArgs&, const Arg*, int, std::vector<drawcmd::DrawCommand>&);
void DRAWTEXT(const DrawArgs&, const Arg*, int, std::vector<drawcmd::DrawCommand>&);
void DRAWICON(const DrawArgs&, const Arg*, int, std::vector<drawcmd::DrawCommand>&);

} // namespace drawfn
} // namespace formula
