#pragma once
// ============================================================
// platform/fs_util.h —— 文件 / 目录 / 文本编码 的平台抽象
// 上层不再直接调用 Win32 的 FindFirstFile / GetFileAttributes / MultiByteToWideChar 等。
// 各平台实现：platform/win/FsWin32.cpp（Windows），platform/mac/…（macOS）。
// ============================================================
#include <cstdint>
#include <string>
#include <vector>

namespace plat {

// ---- 文本编码 ----
std::wstring Utf8ToWide(const std::string& utf8);        // UTF-8 → 宽字符（Windows=UTF-16）
std::string  WideToUtf8(const std::wstring& wide);       // 宽字符 → UTF-8
std::wstring GbkToWide(const char* gbk, int length);     // GBK(936) → 宽字符（Windows 数据源）

// ---- 文件 / 目录 ----
bool FileExists(const std::string& utf8_path);
bool DirExists(const std::string& utf8_path);
// 文件大小（字节）与最后写时间（Windows=100ns since 1601；其他平台实现需换算到同口径）
bool FileStat(const std::string& utf8_path, uint64_t& size, uint64_t& mtime);
// 列出目录下文件名（含扩展名）；suffix 非空时只返回以它结尾的（大小写不敏感）
std::vector<std::string> ListFiles(const std::string& utf8_dir, const std::string& suffix = "");

// 弹出"选择文件夹"对话框；用户选择返回 true 并写入 out_path（UTF-16）。
// 取消/失败返回 false。各平台实现：Win=IFileDialog，mac=NSOpenPanel。
bool PickFolder(std::wstring& out_path, const std::wstring& title = L"");

// 平台提示框（Windows=MessageBox；macOS=NSAlert）
void ShowAlert(const std::wstring& title, const std::wstring& message);

// 是/否确认框（对齐 Windows 的 MessageBoxW(MB_YESNO | MB_ICONQUESTION)）。
// 返回 true = 用户点了「是」。两端按钮文案一致（是 / 否）。
bool Confirm(const std::wstring& title, const std::wstring& message);

// 单选提示框：返回 true 表示用户选择，out_index 为选项下标。
bool PickChoice(const std::wstring& title, const std::vector<std::wstring>& options, int& out_index);

}  // namespace plat
