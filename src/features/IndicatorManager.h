#pragma once
// ============================================================
// IndicatorManager：指标的生命周期管理
//   重建 / 激活 / 取关 / 调参 / 布局 / 视图准备 / 窗口标题
// 所有函数以 AppState& 为第一参数，操作其封装的成员。
// ============================================================
#include "AppState.h"
#include <string>

namespace indicator_manager {

// 按目录初始化各指标的默认参数（幂等；跨激活保持，键盘精灵也用它）
void EnsureParams(AppState& state);

// 生成假数据并发布（无 CSV 时的降级路径）
void GenerateFakeData(AppState& state, int count);

// 重建单个活动指标（用 market 快照里的 fn_ctx 与 bars）
void RebuildIndicator(AppState& state, ActiveIndicator& target, const MarketData& md);

// 重建全部活动指标
void RebuildAllIndicators(AppState& state);

// 只重建某个目录索引对应的活动实例（改一个参数时调用，立即重算）
void RebuildCatalog(AppState& state, int catalog);

// 数据加载后驱动全部重建（fn_ctx 由 MarketData 携带，无需单独维护）
void UpdateIndicators(AppState& state);

// 主图 + N 个子图的矩形布局（让出顶部工具栏条带）
void LayoutPanes(AppState& state, int w, int h);

// 数据就绪后的初始视图：绑定数据、布局、显示最后 N 根、光标落在最新根
void PrepareView(AppState& state);

// 周期切换：由缓存的复权日线（state.daily_bars）聚合出目标周期并重发 + 重算全部。
// period_index 为 AppState 周期按钮索引（4=日 5=周 6=月 7=季 8=年）；分钟线忽略。
void ReloadPeriod(AppState& state, int period_index);

// 极远缩放自动聚合：缩小且可见根数过多时切到更粗周期（1分→5→15→30→60→日线），
// 放大且根数足够少时逐级还原；由缩放入口在每次缩放后调用（方向由 zoom_out 指示）。
void UpdateAutoLevel(AppState& state, bool zoom_out);

// 分钟周期显示层自适应：若最后一个缠论笔端点在默认可见区（120 根）左侧，
// 则扩展可见根数把它包进来（纯显示层，不改算法与数据）。
void FitViewToChan(AppState& state);

// 绘图区右界变化（开关筹码面板）后：保持当前可见根数与"最新一根贴右边缘"，
// 重排 K 线使其在新绘图区内向左压缩，杜绝最右根溢出覆盖筹码面板。
// 调用前须已更新 state.cost.enabled（LayoutPanes 据此算出新 plot_right）。
void ReflowKeepRightAnchor(AppState& state);

// 筹码分布（CYQ）：开启且缓存失效时重算（symbol 切换 / 键盘精灵开启时调用）
void RebuildCost(AppState& state);

// 用户公式（DSL）：开启且已解析时随指标一起重建（输出线映射成绘制层 Result）
void RebuildFormula(AppState& state);

// 确保某指标激活并聚焦其参数面板（菜单 / 键盘精灵 / 命令行共用）
void ActivateIndicator(AppState& state, int catalog_index);
// 切换标的：从通达信 vipdoc 重新读取该代码的 .day 并重算全部指标
bool SwitchSymbol(AppState& state, const std::string& code);

// 该指标当前是否已显示（主图叠加或子图）
bool IsActive(AppState& state, int catalog_index);

// 切换某指标：已激活则移除（菜单再点一次即取消显示），未激活则激活
// 主图类指标(MA/EMA/BOLL)互斥：切到另一个主图类指标会替换当前那个
void ToggleIndicator(AppState& state, int catalog_index);

// 移除某指标（参数面板右上 × 调用）
void DeactivateIndicator(AppState& state, int catalog_index);

// ── 参数操作（参数已类型化：Int / Float / Bool / Enum / PeriodList）──
// 调整某个逻辑参数的值：数值型按步长增减、枚举型在候选里循环、布尔型取反。
// item_index 仅对 PeriodList 有意义（指向列表内第几项），其余类型传 0。
void AdjustSlot(AppState& state, int catalog_index, int param_index, int item_index, int dir);

// 给 PeriodList 型参数追加一项（初值 = 末项 + 1；受 list_max 限制）
void AddListItem(AppState& state, int catalog_index, int param_index);
// 删除 PeriodList 型参数的某一项
void RemoveListItem(AppState& state, int catalog_index, int param_index, int item_index);

// 直接写入文本（输入框提交）：Int / Float / PeriodList 的一项
bool SetSlotFromText(AppState& state, int catalog_index, int param_index, int item_index,
                      const std::wstring& text);
// 布尔开关
void SetSlotBool(AppState& state, int catalog_index, int param_index, bool value);
// 枚举选择（value 必须在候选集内，否则忽略）
void SetSlotEnum(AppState& state, int catalog_index, int param_index, const std::wstring& value);
// 退出参数输入框的编辑态
void ResetParamEdit(AppState& state);
// 放弃输入框编辑：把参数值回滚到进入编辑前的快照（ESC / 点别处 / 切换控件时用）。
// 与 ResetParamEdit 的区别：ResetParamEdit 只清编辑态，值保持（回车确认走这条）。
void RevertParamEdit(AppState& state);
// 结束编辑：文本完整则保留，半截文本（"0." "" 这类）回滚到编辑前的值
void FinishParamEdit(AppState& state);
// 关闭参数面板（仅收起面板，不删除指标；删指标走菜单取消勾选 / 右键"删除指标"）
void CloseParamPanel(AppState& state);

// 同步"指标"菜单的勾选状态，反映当前实际显示的指标
// （菜单点击 / 键盘精灵 / 参数面板 × 三条路径都经由 Activate/Deactivate，自动同步）
void RefreshMenuChecks(AppState& state);

// 调整某指标第 pi 个参数（-1 减一档 / +1 加一档），立即重算并刷新
void AdjustParam(AppState& state, int catalog_index, int pi, int dir);

// 命令行：--indicators VOL,KDJ,MACD
void ApplyIndicatorList(AppState& state, const std::wstring& list);

// 把当前指标组合写进窗口标题（也给自动化可读状态）
void UpdateWindowTitle(AppState& state);

} // namespace indicator_manager
