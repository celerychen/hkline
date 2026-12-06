#include "platform/fs_util.h"

#include <AppKit/AppKit.h>
#include <dirent.h>
#include <iconv.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>
#include <ctime>

@interface KLineChoiceTarget : NSObject {
@public
    NSInteger selected;
}
- (void)onPick:(NSMenuItem*)item;
@end

@implementation KLineChoiceTarget
- (void)onPick:(NSMenuItem*)item { selected = item.tag; }
@end

namespace plat {

namespace {

std::wstring ConvertEncoding(const char* src, size_t bytes, const char* from, const char* to) {
    iconv_t cd = iconv_open(to, from);
    if (cd == (iconv_t)-1) return std::wstring();

    std::wstring out;
    char* inbuf = const_cast<char*>(src);
    size_t inbytes = bytes;
    wchar_t buf[256];
    while (inbytes > 0) {
        char* outbuf = (char*)buf;
        size_t outbytes = sizeof(buf);
        const size_t r = iconv(cd, &inbuf, &inbytes, &outbuf, &outbytes);
        const wchar_t* begin = buf;
        const wchar_t* end = (const wchar_t*)outbuf;
        out.append(begin, end);
        if (r == (size_t)-1) {
            if (errno == E2BIG) continue;
            break;
        }
    }
    iconv_close(cd);
    return out;
}

} // namespace

std::wstring Utf8ToWide(const std::string& utf8) {
#ifdef _WIN32
    return ConvertEncoding(utf8.data(), utf8.size(), "UTF-8", "UTF-16LE");
#else
    return ConvertEncoding(utf8.data(), utf8.size(), "UTF-8", "UTF-32LE");
#endif
}

std::string WideToUtf8(const std::wstring& wide) {
#ifdef _WIN32
    const std::wstring s = wide;
    return ""; // Windows 实现在 FsWin32.cpp；这里不会编译
#else
    std::string out;
    iconv_t cd = iconv_open("UTF-8", "UTF-32LE");
    if (cd == (iconv_t)-1) return out;
    char* inbuf = (char*)wide.data();
    size_t inbytes = wide.size() * sizeof(wchar_t);
    char buf[512];
    while (inbytes > 0) {
        char* outbuf = buf;
        size_t outbytes = sizeof(buf);
        const size_t r = iconv(cd, &inbuf, &inbytes, &outbuf, &outbytes);
        out.append(buf, (size_t)(outbuf - buf));
        if (r == (size_t)-1) {
            if (errno == E2BIG) continue;
            break;
        }
    }
    iconv_close(cd);
    return out;
#endif
}

std::wstring GbkToWide(const char* gbk, int length) {
    if (gbk == nullptr || length <= 0) return std::wstring();
#ifdef _WIN32
    return ConvertEncoding(gbk, (size_t)length, "GBK", "UTF-16LE");
#else
    return ConvertEncoding(gbk, (size_t)length, "GBK", "UTF-32LE");
#endif
}

bool FileExists(const std::string& utf8_path) {
    struct stat st{};
    return ::stat(utf8_path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool DirExists(const std::string& utf8_path) {
    struct stat st{};
    return ::stat(utf8_path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool FileStat(const std::string& utf8_path, uint64_t& size, uint64_t& mtime) {
    struct stat st{};
    if (::stat(utf8_path.c_str(), &st) != 0) return false;
    size = (uint64_t)st.st_size;
    // 与 Win32 FILETIME 对齐：100ns since 1601-01-01
    constexpr uint64_t kEpochDelta = 11644473600ULL;
    mtime = ((uint64_t)st.st_mtimespec.tv_sec + kEpochDelta) * 10000000ULL
          + (uint64_t)st.st_mtimespec.tv_nsec / 100ULL;
    return true;
}

std::vector<std::string> ListFiles(const std::string& utf8_dir, const std::string& suffix) {
    std::vector<std::string> out;
    DIR* dir = ::opendir(utf8_dir.c_str());
    if (dir == nullptr) return out;
    while (dirent* ent = ::readdir(dir)) {
        const std::string name = ent->d_name;
        if (name == "." || name == "..") continue;
        if (!suffix.empty()) {
            if (name.size() < suffix.size()) continue;
            std::string tail = name.substr(name.size() - suffix.size());
            for (char& ch : tail) {
                if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
            }
            std::string low_suffix = suffix;
            for (char& ch : low_suffix) {
                if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
            }
            if (tail != low_suffix) continue;
        }
        out.push_back(name);
    }
    ::closedir(dir);
    return out;
}

void ShowAlert(const std::wstring& title, const std::wstring& message) {
    @autoreleasepool {
        NSAlert* alert = [[NSAlert alloc] init];
        alert.messageText = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
        alert.informativeText = [NSString stringWithUTF8String:WideToUtf8(message).c_str()];
        [alert addButtonWithTitle:@"OK"];
        [alert runModal];
        [alert release];
    }
}

bool Confirm(const std::wstring& title, const std::wstring& message) {
    @autoreleasepool {
        NSAlert* alert = [[NSAlert alloc] init];
        alert.messageText = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
        alert.informativeText = [NSString stringWithUTF8String:WideToUtf8(message).c_str()];
        // 按钮顺序与 Windows 的 MB_YESNO 一致：第一个是「是」（默认按钮）
        [alert addButtonWithTitle:@"是"];
        [alert addButtonWithTitle:@"否"];
        const NSModalResponse response = [alert runModal];
        [alert release];
        return response == NSAlertFirstButtonReturn;
    }
}

bool PickChoice(const std::wstring& title, const std::vector<std::wstring>& options, int& out_index) {
    if (options.empty()) return false;
    @autoreleasepool {
        // 与 Windows 的 TrackPopupMenu 一致：在光标位置弹出 NSMenu，不做居中对话框。
        // 第一项显示参数名作为禁用标题（仅提示），后面是可选项。
        NSMenu* menu = [[NSMenu alloc] initWithTitle:[NSString stringWithUTF8String:WideToUtf8(title).c_str()]];
        [menu setAutoenablesItems:NO];

        NSMenuItem* header = [[NSMenuItem alloc] initWithTitle:[NSString stringWithUTF8String:WideToUtf8(title).c_str()]
                                                       action:nil
                                                keyEquivalent:@""];
        header.enabled = NO;
        [menu addItem:header];
        [header release];
        [menu addItem:[NSMenuItem separatorItem]];

        for (int i = 0; i < (int)options.size(); ++i) {
            NSMenuItem* item = [[NSMenuItem alloc] initWithTitle:
                [NSString stringWithUTF8String:WideToUtf8(options[(size_t)i]).c_str()]
                                                         action:nil
                                                  keyEquivalent:@""];
            item.tag = i;
            [menu addItem:item];
            [item release];
        }

        // target 必须活得比菜单久：NSMenuItem.target 是 assign（不持有），
        // 而 popUpMenuPositioningItem 会跑事件循环，期间 autorelease pool 会被排空 ——
        // 用 autorelease 的话 target 在菜单还开着时就已释放，点菜单项等于发给野指针，
        // 表现就是「选了但什么都没变」。这里用 static 单例，与 AppMenuMac 的 g_target 同款。
        static KLineChoiceTarget* g_choice_target = nil;
        if (g_choice_target == nil) g_choice_target = [[KLineChoiceTarget alloc] init];
        KLineChoiceTarget* target = g_choice_target;
        target->selected = -1;
        for (NSInteger i = 2; i < (NSInteger)[menu itemArray].count; ++i) {
            NSMenuItem* item = [[menu itemArray] objectAtIndex:(NSUInteger)i];
            item.target = target;
            item.action = @selector(onPick:);
        }

        if (std::getenv("KLINE_UI_SMOKE") != nullptr) {
            // 冒烟：不弹菜单，但走完整的 target/action 分发（等价于用户点第一项），
            // 这样能验证「点菜单项 → 记录选择」链路，而不是直接赋值骗过自己。
            [menu performActionForItemAtIndex:2];
        } else {
            NSPoint at = [NSEvent mouseLocation];   // 屏幕坐标，与 GetCursorPos 同口径
            [menu popUpMenuPositioningItem:nil atLocation:at inView:nil];
        }
        const bool ok = target->selected >= 0 && target->selected < (NSInteger)options.size();
        if (ok) out_index = (int)target->selected;
        [menu release];
        return ok;
    }
}

bool PickFolder(std::wstring& out_path, const std::wstring& title) {
    @autoreleasepool {
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        panel.canChooseFiles = NO;
        panel.canChooseDirectories = YES;
        panel.allowsMultipleSelection = NO;
        if (!title.empty()) panel.message = [NSString stringWithUTF8String:WideToUtf8(title).c_str()];
        if ([panel runModal] != NSModalResponseOK) return false;
        NSString* path = panel.URL.path;
        out_path = Utf8ToWide(path.UTF8String ? path.UTF8String : "");
        return true;
    }
}

} // namespace plat
