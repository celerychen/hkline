#pragma once
// 本地数据加载（A）：读取 baostock 日线 CSV
// 列格式：date,code,open,high,low,close,preclose,volume,amount,adjustflag,turn,pctChg,tradestatus
#include "KLineData.h"
#include <string>

// 成功返回 true，bars 按文件顺序（日期升序）；失败返回 false 且不修改 out
bool LoadBaostockCsv(const std::string& path, KLineSeries& out);
