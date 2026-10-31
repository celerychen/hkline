#include "Binder.h"

namespace dsl {

namespace {

// 给一个名字分配（或复用）槽位
int AllocSlot(Binding& b, const std::string& name) {
    auto it = b.name_to_slot.find(name);
    if (it != b.name_to_slot.end()) return it->second;
    const int slot = b.slot_count++;
    b.name_to_slot[name] = slot;
    b.slot_names.push_back(name);
    return slot;
}

// 递归绑定表达式里的变量引用
void BindExpr(Expr* e, Binding& b) {
    if (!e) return;
    switch (e->type) {
        case NodeType::kVariable: {
            const int slot = b.Find(e->name);
            e->slot = slot;      // -1 = 不是用户变量（内建行情 / 公式参数）
            break;
        }
        case NodeType::kUnary:
            BindExpr(e->object.get(), b);
            break;
        case NodeType::kBinary:
            BindExpr(e->object.get(), b);
            for (auto& a : e->args) BindExpr(a.get(), b);
            break;
        case NodeType::kFunction:
            for (auto& a : e->args) BindExpr(a.get(), b);
            break;
        case NodeType::kMember:
        case NodeType::kPeriod:
            BindExpr(e->object.get(), b);
            break;
        default:
            break;      // kNumber / kString：无需绑定
    }
}

}  // namespace

void Bind(Formula& formula, Binding& out) {
    out.name_to_slot.clear();
    out.slot_names.clear();
    out.slot_count = 0;

    int draw_seq = 0;
    for (auto& stmt : formula.stmts) {
        if (!stmt) continue;
        // 语句左侧的名字占用一个槽位（同名复用）
        // 绘图语句（STICKLINE…）没有变量名：同名多条语句必须各自独立占槽位，
        // 否则后一条会覆盖前一条的柱子。
        const std::string key = (stmt->type == NodeType::kDraw)
            ? stmt->name + "#" + std::to_string(draw_seq++)
            : stmt->name;
        stmt->slot = AllocSlot(out, key);
        // 右侧表达式里的引用绑定到已分配的槽位
        BindExpr(stmt->expr.get(), out);
    }
}

}  // namespace dsl
