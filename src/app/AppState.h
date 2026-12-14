#pragma once
// ============================================================
// AppState：全局状态的唯一封装类（单例）
// ------------------------------------------------------------
// 原 main.cpp 散落的 ~30 个文件级静态全局变量，统一收进此类：
//   * 颜色 / 尺寸 / 菜单 ID / 周期标签等常量 -> 类内 inline static
//   * 交互状态（视口、激活指标、键盘精灵、参数面板、光标…）-> 成员
//   * 市场数据（bars + fn_ctx）-> 原子 shared_ptr 双缓冲（无锁）
//
// 多线程安全设计（为后续后台 ML 计算线程铺路）：
//   * MarketData 用 std::atomic<std::shared_ptr<const MarketData>> 发布/订阅：
//     后台线程算好新 bars / 指标结果后 Publish，UI 线程每帧 Lock 取只读快照。
//     —— 渲染热路径零锁，后台写者与 UI 读者互不阻塞。
//   * 交互状态（mtx_ 保护）当前仅 UI 线程访问；若将来后台线程需读取
//     （例如 ML 读取"当前激活指标参数"），持 mtx_ 即可，不会数据竞争。
// ============================================================
#include "platform/Types.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include <string>
#include <deque>

#include "KLineData.h"
#include "backtest/backtest.h"
#include "backtest/BacktestView.h"
#include "ChartView.h"
#include "Renderer.h"
#include "DrawCommand.h"
#include "IndicatorCatalog.h"
#include "CostDistribution.h"
#include "chan/chan.h"
#include "chan/chan_render.h"
#include "min_cache.h"
#include "formula/host/FormulaHost.h"   // 用户公式（DSL）宿主状态

namespace drawcmd { struct PaneMapping; }

// 单个 pane 的矩形（像素坐标）
struct PaneRect { float top = 0.f, bottom = 0.f; };

// 已激活指标实例（主图叠加或某个子图）
struct ActiveIndicator {
    int catalog = -1;
    indicator_catalog::Result result;
    std::vector<std::vector<uint8_t>> bar_colors;   // 柱状线每根取色（1=涨/正）
};

// 工具栏按钮（绘制与命中共用，避免状态不同步）
struct ToolbarButton {
    float x0 = 0.f, x1 = 0.f;
    int   id = 0;
    int   kind = 0;        // 0=周期 1=复权
    bool  disabled = false; // 置灰（如指数时无复权概念）
    const wchar_t* label = nullptr;
};

// 参数面板命中区域（绘制与命中共用）
// 参数面板命中区域（绘制与命中共用）
//   action = 0 → 减 / 枚举上一个候选
//   action = 1 → 加 / 枚举下一个候选
struct ParamButton { int pi = 0; float x0 = 0.f, x1 = 0.f, y0 = 0.f, y1 = 0.f; int action = 0; };
// 参数面板一行的控件：输入框（数字/枚举/开关共用）+ 删除按钮 + 追加按钮
struct ParamRowRects {
    float input_x0 = 0.f, input_y0 = 0.f, input_x1 = 0.f, input_y1 = 0.f;
    float del_x0 = 0.f,   del_y0 = 0.f,   del_x1 = 0.f,   del_y1 = 0.f;
    bool  has_del = false;
    float add_x0 = 0.f,   add_y0 = 0.f,   add_x1 = 0.f,   add_y1 = 0.f;
    bool  has_add = false;
};
struct ParamPanelLayout {
    bool  visible = false;
    float x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f;
    float close_x0 = 0.f, close_y0 = 0.f, close_x1 = 0.f, close_y1 = 0.f;
    std::wstring title;                           // 标题文本（已按面板宽度截断）
    std::vector<ParamButton>   buttons;    // 每行的 +/- 快速微调
    std::vector<ParamRowRects> rows;       // 每行的输入框 / 删除按钮
    float add_x0 = 0.f, add_y0 = 0.f, add_x1 = 0.f, add_y1 = 0.f;
    bool  has_add = false;                 // "添加均线"按钮（仅条数可变的指标）
    float title_x0 = 0.f, title_y0 = 0.f, title_x1 = 0.f, title_y1 = 0.f;  // 标题栏（拖动把手）
};

// 市场数据快照：后台/加载线程发布、UI 线程原子读取（无锁双缓冲）
//   bars  : 行式（AoS），Painter / 光标 / 日期显示用
//   frame : 列式（SoA），参考 C++ 指标库的计算入口用（构造一次，随快照发布）
struct MarketData {
    KLineSeries  bars;      // AoS：Painter / 光标 / 日期显示
    Frame        frame;     // SoA：参考指标库的计算入口
};

class AppState {
public:
    // Meyers 单例：首次访问时构造（Renderer 仅默认构造，不触 D3D）
    static AppState& Get();

    // ---- 主题常量（类内 inline static，消除文件级 const）----
    static plat::Color Col(unsigned r, unsigned g, unsigned b, float a = 1.f);

    inline static const plat::Color kBg      { 12.f / 255.f,  18.f / 255.f,  34.f / 255.f, 1.f };  // 深蓝底
    inline static const plat::Color kGrid    { 34.f / 255.f,  46.f / 255.f,  72.f / 255.f, 1.f };  // 网格虚线
    inline static const plat::Color kUp      {230.f / 255.f,  60.f / 255.f,  60.f / 255.f, 1.f };
    inline static const plat::Color kDown    {  0.f / 255.f, 180.f / 255.f, 120.f / 255.f, 1.f };  // 绿：空头/跌柱（MACD 等保持绿）
    inline static const plat::Color kDownCyan{  0.f / 255.f, 200.f / 255.f, 200.f / 255.f, 1.f };  // 青：VOL/AMO/HSL 跌柱（与通达信一致）
    inline static const plat::Color kText    {200.f / 255.f, 205.f / 255.f, 215.f / 255.f, 1.f };
    inline static const plat::Color kCross   {150.f / 255.f, 150.f / 255.f, 160.f / 255.f, 1.f };
    inline static const plat::Color kGold    {255.f / 255.f, 200.f / 255.f,  40.f / 255.f, 1.f };
    inline static const plat::Color kPanel   { 24.f / 255.f,  32.f / 255.f,  52.f / 255.f, 0.96f };
    inline static const plat::Color kPanelSel{ 60.f / 255.f,  90.f / 255.f, 140.f / 255.f, 0.96f };
    inline static const plat::Color kToolbar { 18.f / 255.f,  25.f / 255.f,  44.f / 255.f, 1.f };
    inline static const plat::Color kSelFill {100.f / 255.f, 160.f / 255.f, 255.f / 255.f, 0.18f };
    inline static const plat::Color kSelStroke{120.f / 255.f, 180.f / 255.f, 255.f / 255.f, 0.90f };
    inline static const plat::Color kCyan    { 40.f / 255.f, 220.f / 255.f, 220.f / 255.f, 1.f }; // 筹码分布单色

    static constexpr float kAxisRight  = 64.f;
    static constexpr float kAxisBottom = 20.f;
    static constexpr float kTopBand    = 30.f;
    static constexpr float kChipWidth     = 160.f;   // 筹码分布面板宽度
    static constexpr float kMainPlotRight = kAxisRight + kChipWidth;  // 主图/子图绘图区右界（价轴 + 面板）

    // 周期工具栏（最左为 1 分钟；分钟线由 1 分钟数据合成）
    inline static const wchar_t* kPeriodLabels[10] = {
        L"1分钟", L"5分钟", L"15分钟", L"30分钟", L"1小时",
        L"日线", L"周线", L"月线", L"季线", L"年线"
    };
    static constexpr int kPeriodCount = 10;
    static constexpr int kPeriodDay   = 5;   // 日线默认（索引已后移）

    // 复权工具栏：不复权 / 前复权 / 后复权（与周期按钮同高，置于其右侧）
    static constexpr int kAdjustCount   = 3;
    inline static const wchar_t* kAdjustLabels[kAdjustCount] = {
        L"不复权", L"前复权", L"后复权"
    };
    static constexpr int kAdjustIdBase  = 100;   // 复权按钮 id 偏移（避开周期 0..8）

    // 菜单命令 ID
    static constexpr int kIdIndicatorBase = 1000;
    static constexpr int kIdReloadData    = 2000;
    static constexpr int kIdExportPng     = 2001;
    static constexpr int kIdModifyParam   = 2002;   // 指标右键菜单：修改指标参数
    static constexpr int kIdDeleteIndicator = 2003; // 指标右键菜单：删除指标
    static constexpr int kIdFormulaManager = 2004;  // 公式：公式管理器
    static constexpr int kIdBacktestVolumeParent = 2005;   // 策略回测→倍量（父项，仅用于动态启用）
    static constexpr int kIdBacktestVolumeMode   = 2006;   // 策略回测→倍量→倍量模式
    static constexpr int kIdBacktestVolumeSideways = 2007; // 策略回测→倍量→倍量横盘（占位）
    // 右键命中结果里表示「用户公式」的哨兵值（指标目录索引恒 >= 0，故用负值区分）
    static constexpr int kHitFormula      = -2;

    static std::string GetExeDir();
    // 数据目录（database/）与公式目录（formulas/）：从 exe 目录逐级向上找已存在的同名目录，
    // 找不到就用 exe 目录下的同名目录。这样无论从哪个工作目录启动，
    // 复权因子 / 股本库 / 公式库都落在同一份数据上。
    static std::string GetDataDir();
    static std::string GetFormulaDir();

    // ---- 渲染器 ----
    Renderer&       renderer()       { return *renderer_; }
    const Renderer& renderer() const { return *renderer_; }
    void            SetRenderer(Renderer* r) { renderer_ = r; }
    Renderer&       window_renderer()       { return window_renderer_; }
    const Renderer& window_renderer() const { return window_renderer_; }

    // ---- 坐标/视口 ----
    ChartView&       view()       { return view_; }
    const ChartView& view() const { return view_; }

    // ---- 市场数据（线程安全发布/订阅）----
    // 接收 KLineSeries（已加载/生成的 bars），在堆对象上就地构造 fn_ctx，
    // 使 fn_ctx.data 指向该对象自身的 bars（与 fn_ctx 同生命周期，杜绝悬空指针）。
    // 同时构造列式 frame。返回 frame 与 bars 的一致性校验结果。
    bool PublishMarketData(KLineSeries&& bars);
    std::shared_ptr<const MarketData> LockMarketData() const;

    // ---- 交互状态（UI 线程独占；后台线程若需读取应持 mtx_）----
    std::mutex mtx_;

    int                client_w = 1280, client_h = 720;
    PaneRect           main_pane;
    std::vector<PaneRect> sub_rects;          // 与 sub_panes + 非主图公式副图 + 回测(净值/回撤)一一对应

    // 回测额外副图在 sub_rects 中的槽位（LayoutPanes 分配；-1 表示未启用回测）。
    // 净值槽 = backtest_nav_slot，回撤槽 = backtest_dd_slot（=nav_slot+1）。
    int                backtest_nav_slot = -1;
    int                backtest_dd_slot  = -1;

    // 副图高度可拖拽缩放（任务 #82）
    std::vector<float> sub_weights;           // 副图相对权重，与 sub_rects 同序，权重和恒为 1
    float              main_split = 0.f;      // 主图占可用高度比例；0=用默认 main_ratio（未手动调过）
    bool               main_split_set = false;
    bool               resizing = false;      // 正在拖动某条分隔条
    int                resize_index = -1;     // 分隔条序号：0=主图/副图0 之间；k=副图[k-1]/副图[k] 之间
    float              resize_start_y = 0.f;  // 拖拽起点 Y（像素）

    bool               dragging = false;
    int                drag_last_x = 0;

    // 主图价格轴垂直拖动缩放（任务 #79）：左键在右侧价格轴条带上下拖动触发
    bool               vzoom_dragging = false;       // 正在垂直缩放主图价格轴
    float              vzoom_start_y = 0.f;          // 拖拽起点 Y（像素）
    float              vzoom_price_min0 = 0.f;       // 拖拽起点处的量程（基准，避免累积漂移）
    float              vzoom_price_max0 = 0.f;

    // 副图（指标副图 + 公式副图）垂直拖动缩放（任务 #83）：左键在副图右侧价格轴条带上下拖动触发
    bool               sub_vzoom_dragging = false;   // 正在垂直缩放某副图 Y 轴
    int                sub_vzoom_index = -1;         // 被缩放的副图下标（与 sub_rects 同序）
    float              sub_vzoom_start_y = 0.f;      // 拖拽起点 Y（像素）
    float              sub_vzoom_vmin0 = 0.f;        // 拖拽起点处的量程（基准，避免累积漂移）
    float              sub_vzoom_vmax0 = 0.f;
    std::vector<float> sub_zoom_min;                 // 与 sub_rects 同序；zoomed 时作为手动量程下界
    std::vector<float> sub_zoom_max;                 // 上界
    std::vector<char>  sub_zoomed;                   // 是否处于手动量程

    int                period = kPeriodDay;
    int                zoom_base_period = kPeriodDay;   // 用户显式选择的周期（缩放自动聚合的还原基准）
    bool               auto_zoomed = false;             // 当前显示由缩放自动聚合得出（更粗周期）
    KLineSeries        daily_bars;      // 复权后的日线缓存（周/月/季/年线由它聚合）
    min_cache::MinStore min_store;      // 分钟数据按需缓存（1/5/15/30/60）

    // 复权模式：0=不复权 1=前复权 2=后复权（指数为 0 强制，由 IsIndexCode 在加载时判定）
    int                adjust_mode = 0;

    // 当前数据的来源：true = 通达信 vipdoc .day（恒为不复权原始价）；false = baostock CSV / 兜底假数据
    bool               data_source_tdx = false;
    std::string        data_symbol;                    // 标的代码，如 sh600000
    std::string        vipdoc_root;                    // 通达信 vipdoc 根目录（换股时复用）
    std::string        archive_root;                   // 按票分片 1min 归档目录（1min_by_symbol）；非空时分钟线优先读它

    // 每个指标的"当前参数值"（类型化，跨激活保持）
    std::vector<indicator_catalog::ParamSet> indicator_params;
    int                param_panel_catalog = -1;        // 参数面板聚焦的指标（<0 不显示）
    int                context_catalog = -1;            // 右键菜单当前针对的指标（<0 无）
    int                context_formula_index = -1;       // 右键菜单当前针对的"用户公式"下标（<0 无）

    // 参数输入框的编辑态（用户可直接键入数值）
    int                param_edit_row = -1;             // 正在编辑的参数行（-1 无）
    int                param_edit_catalog = -1;         // 编辑属于哪个指标
    std::wstring       param_edit_text;                 // 输入框文本缓冲
    // 进入编辑前的值快照：文本被清空到一半（"0." / "" / "0"）时放弃编辑，
    // 必须回滚到这个快照 —— 否则"清空重输"的中间值会被写死成 0
    float              param_edit_prev_num = 0.f;       // Int / Float 旧值
    int                param_edit_prev_item = 0;        // PeriodList 列表项旧值
    bool               param_edit_any   = false;        // 本次编辑是否动过文本
    bool               param_edit_digit = false;        // 本次编辑是否键入过数字（纯退格不算）

    // 参数面板的"行"与"逻辑参数"的映射（行 = 展平后的参数单元）
    //   param_index : schema 里的第几个逻辑参数
    //   item_index  : PeriodList 内的第几项（其它类型恒 0）
    //   kind        : ParamType 快照，绘制时按它决定控件
    struct ParamRowBinding {
        int param_index = 0;
        int item_index  = 0;
        int kind        = 0;
    };
    std::vector<ParamRowBinding> param_row_bindings;

    // 参数面板位置（可拖到窗体内任意位置；未拖动过则默认左下角并随窗口自适应）
    float              param_panel_x = 0.f;
    float              param_panel_y = 0.f;
    bool               param_panel_moved = false;
    bool               param_panel_dragging = false;
    float              param_panel_off_x = 0.f;         // 拖动时：点击点相对面板左上角的偏移
    float              param_panel_off_y = 0.f;

    int                cursor_index = -1;      // 方向键控制的键盘光标（数据索引）
    float              cursor_y = 0.f;

    std::vector<drawcmd::PaneMapping> pane_maps;         // [0]=主图, [i+1]=子图 i（布局变化时算一次）

    // 主图叠加的指标组：可同时叠加多组（MA + EMA + BOLL 并存），不再互斥
    std::vector<ActiveIndicator>  overlays;
    std::vector<ActiveIndicator>  sub_panes;    // 子图列表

    plat::WindowHandle hwnd = nullptr;
    plat::MenuHandle   menu = nullptr;                       // 主菜单
    plat::MenuHandle   menu_indicator_root = nullptr;        // "指标"弹出菜单
    std::vector<plat::MenuHandle> menu_indicator_groups;     // 各指标组菜单（勾选状态同步用）
    plat::MenuHandle   menu_added = nullptr;                 // "已显示指标 (N)" 弹出菜单
    int                menu_added_pos = -1;               // 该项在主菜单里的位置

    // 键盘命令面板（通达信"键盘精灵"）：候选既可以是"指标"，也可以是"标的"
    struct PaletteEntry {
        int         kind = 0;    // 0 = 指标（index = 目录索引）；1 = 标的（股票/指数）；2 = 用户公式
        int         index = 0;
        std::wstring symbol;     // kind=1：代码，如 sh600000
        std::wstring name;       // kind=1：中文名；kind=2：公式显示名
        std::wstring abbrev;     // kind=1：拼音缩写
        bool        uf_main = false;  // kind=2：用户公式是否主图叠加
    };

    // 筹码分布（CYQ）状态：开关 + 缓存（symbol 切换时由 IndicatorManager 重算）
    struct CostState {
        bool enabled = false;                          // 开关（键盘精灵 CMF 命令）
        cost_distribution::CostResult cache;           // 当前 (symbol, as_of) 的分布结果
        cost_distribution::CostDistribution impl;      // 保留实例：供按任意价（光标价）算获利比例
        std::string cached_symbol;                     // 失效判据：symbol 变了就重算
        int cached_as_of = -1;                         // 失效判据：光标挪了（as_of 变）就重算
        float cached_vis_lo = 0.f, cached_vis_hi = 0.f; // 失效判据：可见价格轴变了（缩放/平移）就重算
        std::vector<float> shares;                     // 逐日流通股本缓存（换股才重查，挪光标不重查）
    };

    bool                    palette_active = false;
    std::wstring            palette_text;
    std::vector<PaletteEntry> palette_matches;
    int                     palette_sel = 0;

    CostState               cost;                      // 筹码分布状态

    // 缠论（CHAN）状态：开关 + 结果缓存 + 绘制配置/缓冲
    struct ChanState {
        bool                 enabled = false;          // 开关（键盘精灵 CHAN 命令 / --chan）
        chan::ChanResult     cache;                    // 当前 symbol 的缠论结果
        chan::ChanDrawConfig draw_cfg;                 // 绘制配置（配色/显示项）
        chan::ChanConfig     cfg;                      // 计算配置（zs_algo / combine_mode 等）
        std::string          cached_symbol;            // 失效判据：symbol 变了就重算
        int                  cached_bar_count = -1;    // 失效判据：K线数变了就重算
        int                  cached_adjust_mode = -1;  // 失效判据：复权模式变了就重算
        std::vector<std::vector<float>> line_buf;      // 折线数据缓冲（生命周期覆盖本帧 Execute）
    };
    ChanState               chan;

    // 用户公式（DSL）：键盘精灵 MYF 开关；解析一次、随行情/换股重建。
    // 改为 vector：每条"自编公式"各自占用一个独立副图（或主图叠加位），
    // 互不覆盖（任务 #80）。同名公式重应用会原地更新，不重复开副图。
    std::vector<formula_host::FormulaState> formulas;

    // 回测表现层（数据/算法在 backtest/BacktestView 模块）：
    //   config —— 菜单设定的参数，持久化供键盘精灵换股自动重跑复用
    //   view   —— 与全量 bars 对齐的 nav/drawdown + 绩效 + 买卖点
    //   原 backtest_marks 合并进 view.trades，避免买卖点数据两处存放。
    backtest_view::Config   backtest_config;
    backtest_view::ViewData backtest_view;
    // 兼容旧引用：买卖点标注读写 view.trades，enabled 读写 view.enabled

    // 右键框选缩放
    bool               sel_dragging = false;
    int                sel_start_x = 0, sel_start_y = 0;
    int                sel_cur_x = 0, sel_cur_y = 0;

private:
    AppState() = default;
    ~AppState() = default;
    AppState(const AppState&) = delete;
    AppState& operator=(const AppState&) = delete;

    Renderer window_renderer_;
    Renderer* renderer_ = &window_renderer_;
    ChartView view_;

    // 市场数据快照：后台/加载线程发布、UI 线程读取。
    // 用 mutex + shared_ptr（兼容 C++17，shared_ptr 非平凡可拷贝无法放进 std::atomic）：
    //   Publish 加锁替换，Lock 加锁返回 shared_ptr 拷贝（增加引用计数，调用方持有期间安全）。
    //   后台写者与 UI 读者通过此锁串行化，保证后续 ML 后台线程安全。
    mutable std::mutex        market_mtx_;
    std::shared_ptr<const MarketData> market_;
};
