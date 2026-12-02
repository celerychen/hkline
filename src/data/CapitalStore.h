#pragma once
// ============================================================
// 流通股本库 —— 逐日流通股本的本地二进制缓存（设计见文档 19_）
// ------------------------------------------------------------
// 数据模型：股本按天是阶梯常量，只存"变化点"（RLE）+ 一条 date=0 的 pre 记录。
//   pre 记录 = 上市前股本，取首条记录的 f0/f1；用于覆盖首根 K 线早于首条
//   股本记录的 1005 只票（实测）。这样查表永远是"date <= D 的最后一条"。
//
// 文件：<database>/capital.bin        —— 由 gbbq 全量派生，用 gbbq 的 size+mtime 判失效
//       <database>/capital_extra.bin  —— 外部补录（baostock 脚本产出），只对主包缺失的标的生效
//
// 取数优先级：主包 → 补录包 → 无（返回 0，由调用方转 NaN）。
// ============================================================
#include <cstdint>
#include <string>
#include <vector>

namespace capital_store {

// 磁盘结构 == 内存结构，可直接 memcpy（12 字节）
struct ShareStep {
    uint32_t date;              // YYYYMMDD；0 = 上市前（pre 记录）
    float    float_shares_wan;  // 该日起生效的流通股本（万股）
    float    total_shares_wan;  // 该日起生效的总股本（万股）
};

struct ShareSeries {
    std::vector<ShareStep> steps;   // date 严格升序，steps[0].date 恒为 0
};

// ============================================================
// 生命周期
// ============================================================

// 初始化：加载补录包 + 主包。主包缺失/版本不符/gbbq 指纹变化 → 立刻从 gbbq 重建。
// gbbq_path 为空或不存于磁盘时仍可用（只有主包与补录包，不做重建）。
void Initialize(const std::string& database_dir, const std::string& gbbq_path);

bool IsReady();

// 是否可用（例如 gbbq 路径探测失败时用于提示）
const std::string& StatusMessage();

// ============================================================
// 查询
// ============================================================

// symbol 形如 "sh600000" / "sz000001" / "bj430047"。找不到返回 nullptr。
const ShareSeries* Find(const std::string& symbol);

// 批量填充：bar_days 为 YYYYMMDD 升序。无股本数据的元素填 0。
// 内部是双指针 O(n+m)，不逐点二分。
void FillShares(const std::string& symbol,
                const std::vector<int64_t>& bar_days,
                std::vector<float>& out_float_shares_wan);

// 把内存里的主包序列写回 capital.bin（仅 dirty 时动作）；原子替换。
bool FlushIfDirty();

// ============================================================
// 统计（界面提示 / 自检用）
// ============================================================
struct Stats {
    int         pack_symbols = 0;
    int         pack_records = 0;
    int         extra_symbols = 0;
    int         extra_records = 0;
    bool        pack_loaded = false;
    bool        pack_rebuilt = false;    // 本次是否因失效而重建
    bool        gbbq_available = false;
    std::string message;
};

const Stats& GetStats();

// ============================================================
// 工具/自检接口
// ============================================================

struct GbbqParseReport {
    int              total_records = 0;        // 文件头声明的记录数
    int              accepted_records = 0;     // 通过口径过滤的股本记录
    int              symbol_count = 0;         // 有股本序列的标的数
    int              bad_code_records = 0;     // market/code/date 非法的记录
    int              bad_value_records = 0;    // 股本四元组不自洽（f2/f3 为 0 或 f2>f3）
    std::vector<int> category_histogram;       // 各 category 出现次数
    std::string      error;
};

// 全量解析 gbbq，写入内存主包（不清空补录包）。成功返回 true。
bool RebuildFromGbbq(GbbqParseReport* report);

// 把内存主包写成指定路径的 pack 文件（原子替换）。失败时 error 非空。
bool WritePackFile(const std::string& path, std::string& error);

// 读某个 pack 文件到内存（不清空已有内容）。失败时 error 非空。
bool ReadPackFile(const std::string& path, std::string& error);

// 从 vipdoc 根目录推导 gbbq 路径（<tdx>/vipdoc → <tdx>/T0002/hq_cache/gbbq）
std::string GbbqPathFromVipdoc(const std::string& vipdoc_root);

// 磁盘结构与常量（供自检与外部脚本对齐）
static constexpr uint32_t kPackVersion = 1;
static constexpr size_t   kPackHeaderBytes = 64;
static constexpr size_t   kPackIndexBytes = 16;

#pragma pack(push, 1)
struct PackHeader {
    char     magic[8];          // "TDXCAP01"
    uint32_t version;
    uint32_t symbol_count;
    uint32_t record_count;      // 含 pre 记录
    uint32_t gbbq_size;         // 补录包写 0（不参与失效判断）
    uint64_t gbbq_mtime;        // FILETIME(100ns)
    uint32_t body_crc32;        // 记录区校验
    uint32_t index_offset;      // 恒为 64
    uint32_t body_offset;       // 64 + symbol_count*16
    uint32_t flags;
    uint32_t reserved[4];
};

struct PackIndexEntry {
    uint8_t  market;            // 0 深 1 沪 2 北
    char     code[6];           // ASCII 六位
    uint8_t  reserved;
    uint32_t first;             // 在记录区的起始下标
    uint32_t count;
};
#pragma pack(pop)

static_assert(sizeof(PackHeader) == kPackHeaderBytes, "PackHeader 必须是 64 字节");
static_assert(sizeof(PackIndexEntry) == kPackIndexBytes, "PackIndexEntry 必须是 16 字节");
static_assert(sizeof(ShareStep) == 12, "ShareStep 必须是 12 字节");

// CRC-32（IEEE 802.3，poly 0xEDB88320）；Python 脚本需用同一口径
uint32_t ComputeCrc32(const void* data, size_t bytes);

}  // namespace capital_store
