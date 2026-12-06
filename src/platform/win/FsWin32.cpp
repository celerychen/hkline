// ============================================================
// platform/win/FsWin32.cpp —— Windows 文件/编码实现
//   * 目录遍历/存在性：std::filesystem（跨平台语义）
//   * 编码：MultiByteToWideChar（封在本文件内）
// ============================================================
#include "platform/fs_util.h"

#include <windows.h>
#include <shobjidl.h>   // IFileDialog（选择文件夹）

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace plat {

namespace {
std::string ToLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}
}  // namespace

std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    const int need = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), nullptr, 0);
    if (need <= 0) return std::wstring();
    std::wstring out((size_t)need, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), &out[0], need);
    return out;
}

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return std::string();
    const int need = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(),
                                         nullptr, 0, nullptr, nullptr);
    if (need <= 0) return std::string();
    std::string out((size_t)need, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), &out[0], need, nullptr, nullptr);
    return out;
}

std::wstring GbkToWide(const char* gbk, int length) {
    if (gbk == nullptr || length <= 0) return std::wstring();
    const int need = MultiByteToWideChar(936, 0, gbk, length, nullptr, 0);
    if (need <= 0) return std::wstring();
    std::wstring out((size_t)need, L'\0');
    MultiByteToWideChar(936, 0, gbk, length, &out[0], need);
    return out;
}

bool FileExists(const std::string& utf8_path) {
    std::error_code ec;
    return std::filesystem::exists(std::filesystem::u8path(utf8_path), ec);
}

bool DirExists(const std::string& utf8_path) {
    std::error_code ec;
    return std::filesystem::is_directory(std::filesystem::u8path(utf8_path), ec);
}

bool FileStat(const std::string& utf8_path, uint64_t& size, uint64_t& mtime) {
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExA(utf8_path.c_str(), GetFileExInfoStandard, &info)) return false;
    if (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return false;
    size = info.nFileSizeLow;
    mtime = ((uint64_t)info.ftLastWriteTime.dwHighDateTime << 32) |
            (uint64_t)info.ftLastWriteTime.dwLowDateTime;
    return size > 0;
}

std::vector<std::string> ListFiles(const std::string& utf8_dir, const std::string& suffix) {
    std::vector<std::string> out;
    std::error_code ec;
    const auto dir = std::filesystem::u8path(utf8_dir);
    if (!std::filesystem::is_directory(dir, ec)) return out;
    const std::string want = ToLowerAscii(suffix);
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec)) continue;
        const std::string name = entry.path().filename().u8string();
        if (want.empty() || ToLowerAscii(name).size() >= want.size()) {
            if (want.empty() ||
                ToLowerAscii(name).compare(ToLowerAscii(name).size() - want.size(), want.size(), want) == 0)
                out.push_back(name);
        }
    }
    return out;
}

bool PickFolder(std::wstring& out_path, const std::wstring& title) {
    IFileDialog* dlg = nullptr;
    const HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                        IID_PPV_ARGS(&dlg));
    if (FAILED(hr) || dlg == nullptr) return false;
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    if (!title.empty()) dlg->SetTitle(title.c_str());
    bool ok = false;
    if (SUCCEEDED(dlg->Show(nullptr))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item != nullptr) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path != nullptr) {
                out_path = path;
                CoTaskMemFree(path);
                ok = true;
            }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

void ShowAlert(const std::wstring& title, const std::wstring& message) {
    MessageBoxW(nullptr, message.c_str(), title.c_str(), MB_ICONWARNING);
}

bool Confirm(const std::wstring& title, const std::wstring& message) {
    return MessageBoxW(nullptr, message.c_str(), title.c_str(),
                       MB_YESNO | MB_ICONQUESTION) == IDYES;
}

bool PickChoice(const std::wstring&, const std::vector<std::wstring>&, int&) {
    return false;   // Windows 端参数选择走既有 HMENU，不使用该抽象
}

}  // namespace plat
