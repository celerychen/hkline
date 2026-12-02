# 分钟/日线数据处理流程（归档、读取、增量维护）

> 适用范围：kline.exe（C++ 图表客户端）及其分钟数据归档的构建、读取与增量维护。
> 涉及路径均为本机绝对路径，换机需按同结构部署。

## 1. 数据资产

| 资产 | 路径 | 规模 | 说明 |
|---|---|---|---|
| 按票分片归档（主数据） | `D:\BaiduNetdiskDownload\1min_by_symbol` | 130 文件 / 28.0 GiB / 3.417B 行 / 9114 票 | kline 分钟线的数据源 |
| 原始按月归档（重建源） | `D:\BaiduNetdiskDownload\1min` | 26 文件 / 39.5 GiB / 3.50B 行 | 含北交所；仅用于重建分片，读取链不直接访问 |
| 通达信日线 | `<vipdoc>\<sh|sz>\lday\*.day` | ~ | kline 日线**永远**读这里（CSV 仅兜底） |
| 通达信分钟 | `<vipdoc>\<sh|sz>\minline\*.lc1` | ~4.1 GiB | 分钟增量来源；合并进归档后可删除，盘后下载会重新生成 |

`vipdoc` 默认 `C:\new_tdx64\vipdoc`，可用 `--vipdoc` 覆盖。

## 2. 分片归档格式

- 股票池：沪深 A/B 股 + 基金/ETF/LOF + 指数 + 板块指数，共 **9114 只**；**不含北交所**，**不含可转债**（已按需求剔除）。
- 文件：`shard_NNN.parquet`，按 (symbol, ts) 升序；每片 100 或 50 只（再切后 50 只片对半为 25 只）；**单文件 ≤ 400 MiB**。
- 列：`ts`(int64, epoch 毫秒), `symbol`(string), `open/high/low/close`(double), `volume/amount`(double)。
- **每日恰 240 根**：09:30 集合竞价按完整 OHLC 折进 09:31 后落盘：
  open 取 09:30、high/low 取两者极值、volume/amount 相加、close 与时间取 09:31。通达信原生 240 的数据折叠为 no-op。
- 停牌：**不补假 bar**，停牌日无行；日内停牌保留实际根数（如 80 根）。
- 复权：归档存**不复权原始价**；复权在读取端按 `database/adjust_factors.json` 应用。
- 编码约定（违规会导致体积约 +37%）：
  - `ts` 用 DELTA_BINARY_PACKED；`ts`、`amount` **关闭字典**；`symbol/open/high/low/close/volume` 开字典；
  - zstd level 12；行组 200k 行。

### 索引与清单

- `index.txt`（v2）：首行 `v2 <文件数>`，其余每行 `SYMBOL<TAB>片号`；
- `index.json`：`{format:"v2", symbols:[...], shard_of:[...]}`；
- `state.json`：`version=2`，含 `covered_until`（YYYYMMDD，全部票的最晚日）、`files/symbols/rows`、**按票 `last_ts`**（每票在归档中的最后一根 ts，增量合并的去重基准）、`updated_at`。

## 3. 读取链（C++，kline.exe）

1. **日线**：`TdxDayLoader` 读通达信 `.day` → 失败回退 CSV → 失败生成假数据（仅调试）。
2. **分钟（1/5/15/30/60）**：`min_cache::MinStore`
   - 归档分片存在 → `min_parquet::LoadArchiveMinute` 读全历史；
   - 再解析该票 lc1，**以通达信为准**：与归档同一时刻的 bar 若存在"实际差异"则用 lc1 值覆盖（价格差 >5e-4 / 量 >0.5 / 额 >1；忽略 float32 精度噪声），归档之后的新 bar 追加；lc1 中**早于归档首根**的部分前置补齐（指数等历史较短的标的靠这条延长分钟历史）；读时拼接，归档不改写；重叠区不重复写入；
   - 缓存失效为**双源戳**（分片 mtime/size + lc1 mtime/size）；`Preload()` 在选票/启动时预载原始 1 分钟，切周期零解析；缓存按最近使用**最多 3 票**；
   - 归档缺该票 → 整票回退 lc1。
3. **定位与剪枝**：索引二分 → 片文件 → 行组 symbol 统计剪枝 → 列式读 8 列 → Arrow 拼接。单票全历史（92 万根）读取 **0.05~0.17 s**，与文件大小无关。
4. **周期合成**：5/15/30/60 由 1 分钟按交易日分组组内合成；周/月/季/年由日线聚合。09:30 无独立 bar，时间轴标签格式 `MM-DD HH:MM`（分钟）/`YYYY-MM-DD`（日）。
5. **极远缩放自动聚合**：分钟周期缩小到可见根数 >3000 时自动升一档（1分→5→15→30→60→日线，保持缩放前的时间窗口）；放大到 <1500 根时逐级还原。日线及以上不再升档；工具栏高亮跟随实际显示周期，点击周期按钮会重置自动聚合基准并关闭自动状态。
6. 实现注意：`src/min_parquet.cpp` 单独以 `/std:c++20` 编译（Arrow 23 要求），其余 C++17；全 exe `/MD`；Arrow 头文件/导入库/DLL 直接复用本机 pyarrow；`symbol` 是字典编码，C++ 必须按 DictionaryArray 读取。

## 4. 维护流程（Python，`tools/py/`）

| 脚本 | 作用 |
|---|---|
| `append_lc1_update.py --init` | 生成/刷新 `state.json`（全量扫描 symbol+ts，约 2 分钟） |
| `append_lc1_update.py [--dry-run] [--prefer-lc1] [--workers N]` | lc1 增量合并进分片；`--prefer-lc1` 表示重叠区以通达信为准（实际差异才覆盖） |
| `append_lc1_update.py --purge-lc1` | 合并后删除已被归档完全覆盖的 lc1（仅索引内沪深票；未覆盖/被占用保留） |
| `rebalance_shards.py` | 超 400MiB 文件按符号对半再切 + 重建索引（月度） |
| `verify_shard.py` | 抽样票对原始归档逐字段校验 |
| `reshard_fold240.py` | 从原始按月归档全量重建分片（灾难恢复用） |

标准日常流程（通达信盘后下载之后）：

```
python tools/py/append_lc1_update.py --dry-run      # 预演，看有多少新数据
python tools/py/append_lc1_update.py --purge-lc1    # 合并 + 清理 lc1
python tools/py/rebalance_shards.py                 # 月末：超 400MiB 再切
```

合并语义：

- 只追加「ts > 该票 `state.last_ts`」的 bar；09:30 若出现（241 口径）先折叠；
- **幂等**：重复运行不会重复写入；中断后重跑安全；
- 按 (symbol, ts) 规范顺序插回各票旧行之后（流式重写 + tmp + 行数校验 + 原子替换）；
- 成功后增量更新 `state.json`（last_ts / rows / covered_until），不整体重扫；
- 一次全量追加约需 40~60 分钟（4~8 进程，涉及大多数文件的重编码）。

再切语义：未超限文件用硬链接复用（零额外磁盘），超限文件流式对半拆；拆前后**总行数必须一致**，目录级替换，旧目录默认删除（`--keep-old` 保留）。

lc1 清理的后果：通达信软件自身的 1 分钟图会暂时为空，下次盘后下载自动恢复；kline 不受影响（归档已全覆盖）。

## 5. 校验与已知边界

- 行数审计：`verify_shard.py` 抽样日逐字段比对原始归档；另可用按票行数审计（源行数 − 归档行数 = 该票 09:30 折叠次数）。
- 已知非 240 的日均为源数据原貌：B 股上午停牌午后复牌（如 80 根）、停牌复牌首日等；整日停牌无行。
- 历史修正：**以通达信为准**——lc1 与归档同一时刻的 bar 有实际差异（价格差 >5e-4 / 量 >0.5 / 额 >1）时，读取端即时覆盖；落盘追加启用 `--prefer-lc1` 时同样覆盖。float32 精度噪声（~1e-7）不触发覆盖。
- 原始按月归档（39.5 GiB，含北交所）为重建源，是否删除需业务决定；北交所未纳入分片归档。
- 数据库方案已评估否决：单票读取已 0.05~0.17 s，列式 parquet + 行组剪枝已接近最优；如未来需要全市场横截面 SQL，用 DuckDB 直接查询现有 parquet，不迁移数据。

## 6. 构建

```
build\build.bat        # MSVC，/MD；产出 kline.exe + Arrow/VC 运行库 DLL（同目录）
```

- 链接必须带 **`/STACK:67108864`（64MB）**：缠论在 ~90 万根分钟序列上递归较深，默认 1MB 栈会栈溢出（进程退出码 0xC00000FD）。
- `build.bat` 必须是 CRLF 行尾；用 sed 等工具改完后要确保行尾未变，否则 cmd 解析失败、构建静默不执行。
