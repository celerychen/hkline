#pragma once
// ============================================================
// DSL 绑定器：把「变量名」解析成「槽位号」
// ------------------------------------------------------------
// 依据：通达信 TCalc64.dll 的反编译实证（见 tools/ccalcbase.txt）
//
//   通达信的做法：
//     · 编译期把变量名解析成索引（`DAT_1804345e8` 类别表，5088 字节/条目）
//     · 运行期只做 `*(float *)(base + 变量索引 * 4)` 的数组访问
//       —— 反编译实证：`fVar8 = *(float *)(local_17b8 + -4 + lVar6 * 4);`
//     · 全部结果存在**一个连续 buffer** 里（`(K线数+1) × 每根记录字节`，
//       一次分配），变量是 buffer 里的偏移
//
// 本项目照此设计：
//   · Bind() 一次性遍历 AST，把每个 kVariable 节点的 slot 填好
//   · 求值阶段变量引用变成 **一次数组下标**，零 map 查找、零字符串比较
//   · 结果存在一个连续 pool 里，每个槽位占一段
//
// 绑定期只做一次（绑定结果可以缓存复用）。
// ============================================================
#include <map>
#include <string>
#include <vector>

#include "Ast.h"

namespace dsl {

// 绑定结果
struct Binding {
    // 变量名 → 槽位号（绑定期用，求值期不再需要）
    std::map<std::string, int> name_to_slot;
    // 槽位数（= 变量个数）
    int slot_count = 0;
    // 每个槽位对应的名字（顺序 = 槽位号）
    std::vector<std::string> slot_names;

    int Find(const std::string& name) const {
        auto it = name_to_slot.find(name);
        return it == name_to_slot.end() ? -1 : it->second;
    }
};

// 把 AST 里的变量名绑定成槽位号。
//
// 规则（与通达信一致）：
//   · 语句 `NAME := expr` / `NAME : expr` → NAME 占用一个槽位
//   · 同一名字被多次赋值 → **复用同一槽位**（通达信变量表按名字唯一）
//   · 表达式里的 kVariable：
//       - 名字已在变量表里 → 填该槽位号
//       - 名字不在变量表里 → 保持 slot = -1（是内建行情或公式参数，
//         求值时另行判定；通达信也是这样：编译期区分「用户变量 / 系统函数」
//         后，运行期只剩索引运算）
//
// 注意：**先定义后使用**是通达信的规则。若在定义之前引用了某个名字，
// 它会被判为内建/参数（slot = -1），求值时报「未定义的变量」——
// 这与通达信报错「变量名错误」的行为一致。
void Bind(Formula& formula, Binding& out);

}  // namespace dsl
