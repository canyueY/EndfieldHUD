#include "native/start_menu_search.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <commoncontrols.h>
#include <propkey.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <structuredquery.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <iomanip>
#include <list>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace endfield::native {
namespace {
using Microsoft::WRL::ComPtr;

constexpr UINT kSearchIconSize = 48;

struct BitmapGuard {
    HBITMAP value{};
    ~BitmapGuard() { if (value) DeleteObject(value); }
};
struct IconGuard {
    HICON value{};
    ~IconGuard() { if (value) DestroyIcon(value); }
};

std::wstring widen(std::string_view utf8) {
    if (utf8.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring out(static_cast<std::size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), out.data(), count);
    return out;
}

std::string narrow(std::wstring_view text) {
    if (text.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string out(static_cast<std::size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), out.data(), count, nullptr, nullptr);
    return out;
}

std::wstring fold(std::wstring_view text) {
    if (text.empty()) return {};
    const int count = LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_LOWERCASE, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (count <= 0) return std::wstring(text);
    std::wstring out(static_cast<std::size_t>(count), L'\0');
    LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_LOWERCASE, text.data(), static_cast<int>(text.size()), out.data(), count);
    return out;
}

std::wstring trim(std::wstring text) {
    while (!text.empty() && iswspace(text.front())) text.erase(text.begin());
    while (!text.empty() && iswspace(text.back())) text.pop_back();
    return text;
}

std::string urlEncode(std::string_view query) {
    std::string out;
    constexpr char hex[] = "0123456789ABCDEF";
    for (unsigned char c : query) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_') out += static_cast<char>(c);
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

bool isAsciiAlphaOnly(std::wstring_view s) {
    if (s.empty()) return false;
    for (wchar_t c : s) {
        if (!((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z'))) return false;
    }
    return true;
}

// GB2312 level-1 (CP936) contiguous Pinyin initial lookup (covers 3,755 primary Hanzi).
char hanziPinyinInitial(wchar_t ch) {
    if (ch >= L'a' && ch <= L'z') return static_cast<char>(ch);
    if (ch >= L'A' && ch <= L'Z') return static_cast<char>(ch - L'A' + L'a');
    if (ch < 0x4E00 || ch > 0x9FFF) return '\0';
    // Common characters outside GB2312 level-1 or frequently searched in Windows.
    switch (ch) {
    case L'讯': return 'x';
    case L'腾': return 't';
    case L'晖': return 'h';
    case L'岚': return 'l';
    case L'昱': return 'y';
    default: break;
    }
    char gbk[4]{};
    BOOL usedDefault = FALSE;
    const int n = WideCharToMultiByte(936, 0, &ch, 1, gbk, static_cast<int>(sizeof(gbk)), nullptr, &usedDefault);
    if (n != 2 || usedDefault) return '\0';
    const unsigned code = (static_cast<unsigned char>(gbk[0]) << 8) | static_cast<unsigned char>(gbk[1]);
    if (code < 0xB0A1 || code > 0xD7F9) return '\0';
    struct Range { unsigned start; char letter; };
    static constexpr Range kRanges[] = {
        {0xB0A1, 'a'}, {0xB0C5, 'b'}, {0xB2C1, 'c'}, {0xB4EE, 'd'}, {0xB6EA, 'e'},
        {0xB7A2, 'f'}, {0xB8C1, 'g'}, {0xB9FE, 'h'}, {0xBBF7, 'j'}, {0xBFA6, 'k'},
        {0xC0AC, 'l'}, {0xC2E8, 'm'}, {0xC4C3, 'n'}, {0xC5B6, 'o'}, {0xC5BE, 'p'},
        {0xC6DA, 'q'}, {0xC8BB, 'r'}, {0xC8F6, 's'}, {0xCBFA, 't'}, {0xCDDA, 'w'},
        {0xCEF4, 'x'}, {0xD1B9, 'y'}, {0xD4D1, 'z'},
    };
    char out = 'a';
    for (const auto& r : kRanges) {
        if (code >= r.start) out = r.letter;
        else break;
    }
    return out;
}

std::wstring buildPinyinInitials(std::wstring_view text) {
    std::wstring out;
    out.reserve(text.size());
    bool wordStart = true;
    for (wchar_t ch : text) {
        if (ch >= 0x4E00 && ch <= 0x9FFF) {
            const char p = hanziPinyinInitial(ch);
            if (p) out.push_back(static_cast<wchar_t>(p));
            wordStart = true;
        } else if ((ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z')) {
            if (wordStart) out.push_back(static_cast<wchar_t>(towlower(ch)));
            wordStart = false;
        } else if (ch >= L'0' && ch <= L'9') {
            out.push_back(ch);
            wordStart = true;
        } else {
            wordStart = true;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Safe recursive-descent math calculator for Windows-style instant calculation
// ---------------------------------------------------------------------------
class MathParser {
public:
    explicit MathParser(std::string_view expr) : s_(expr) {}
    std::optional<double> evaluate() {
        skipSpaces();
        if (pos_ >= s_.size()) return std::nullopt;
        const double value = parseExpr();
        skipSpaces();
        if (!ok_ || !hasOperator_ || pos_ != s_.size() || !std::isfinite(value)) return std::nullopt;
        return value;
    }
private:
    std::string_view s_;
    std::size_t pos_{};
    bool ok_{true};
    bool hasOperator_{false};
    int depth_{};

    void skipSpaces() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t')) ++pos_;
    }
    double parseExpr() {
        double left = parseTerm();
        for (;;) {
            skipSpaces();
            if (!ok_ || pos_ >= s_.size()) break;
            const char op = s_[pos_];
            if (op != '+' && op != '-') break;
            ++pos_;
            hasOperator_ = true;
            const double right = parseTerm();
            left = (op == '+') ? (left + right) : (left - right);
        }
        return left;
    }
    double parseTerm() {
        double left = parsePower();
        for (;;) {
            skipSpaces();
            if (!ok_ || pos_ >= s_.size()) break;
            const char op = s_[pos_];
            if (op != '*' && op != '/' && op != '%') break;
            ++pos_;
            hasOperator_ = true;
            const double right = parsePower();
            if (op == '*') left *= right;
            else if (op == '/') {
                if (std::abs(right) < 1e-15) { ok_ = false; return 0; }
                left /= right;
            } else {
                if (std::abs(right) < 1e-15) { ok_ = false; return 0; }
                left = std::fmod(left, right);
            }
        }
        return left;
    }
    double parsePower() {
        double base = parseUnary();
        skipSpaces();
        if (ok_ && pos_ < s_.size() && s_[pos_] == '^') {
            ++pos_;
            hasOperator_ = true;
            const double exp = parsePower();
            base = std::pow(base, exp);
        }
        return base;
    }
    double parseUnary() {
        skipSpaces();
        if (!ok_ || pos_ >= s_.size()) { ok_ = false; return 0; }
        if (s_[pos_] == '+') { ++pos_; return parseUnary(); }
        if (s_[pos_] == '-') { ++pos_; return -parseUnary(); }
        return parsePrimary();
    }
    double parsePrimary() {
        skipSpaces();
        if (!ok_ || pos_ >= s_.size() || depth_ > 24) { ok_ = false; return 0; }
        if (s_[pos_] == '(') {
            ++pos_;
            ++depth_;
            const double val = parseExpr();
            --depth_;
            skipSpaces();
            if (pos_ >= s_.size() || s_[pos_] != ')') { ok_ = false; return 0; }
            ++pos_;
            return val;
        }
        const std::size_t start = pos_;
        bool hasDigit = false;
        bool hasDot = false;
        while (pos_ < s_.size()) {
            const char c = s_[pos_];
            if (c >= '0' && c <= '9') { hasDigit = true; ++pos_; }
            else if (c == '.' && !hasDot) { hasDot = true; ++pos_; }
            else break;
        }
        if (!hasDigit) { ok_ = false; return 0; }
        try {
            return std::stod(std::string(s_.substr(start, pos_ - start)));
        } catch (...) {
            ok_ = false;
            return 0;
        }
    }
};

std::optional<std::string> tryCalculate(std::wstring_view raw) {
    std::string ascii;
    ascii.reserve(raw.size());
    for (wchar_t c : raw) {
        if (c == L'×' || c == L'＊') ascii.push_back('*');
        else if (c == L'÷' || c == L'／') ascii.push_back('/');
        else if (c == L'＋') ascii.push_back('+');
        else if (c == L'－') ascii.push_back('-');
        else if (c == L'（') ascii.push_back('(');
        else if (c == L'）') ascii.push_back(')');
        else if (c == L'＝' || c == L'=') continue;
        else if (c < 128) ascii.push_back(static_cast<char>(c));
        else return std::nullopt;
    }
    MathParser parser(ascii);
    const auto result = parser.evaluate();
    if (!result) return std::nullopt;
    const double val = *result;
    if (std::abs(val) > 1e15) {
        std::ostringstream oss;
        oss << std::setprecision(10) << val;
        return oss.str();
    }
    const double rounded = std::round(val);
    if (std::abs(val - rounded) < 1e-9) {
        return std::to_string(static_cast<long long>(rounded));
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8) << val;
    std::string out = oss.str();
    while (!out.empty() && out.back() == '0') out.pop_back();
    if (!out.empty() && out.back() == '.') out.pop_back();
    return out;
}

// ---------------------------------------------------------------------------
// Real Windows Shell Icon Extraction (48x48 straight RGBA8 + bounded LRU)
// ---------------------------------------------------------------------------
std::optional<StartMenuSearchIcon> wicToRgba(IWICImagingFactory* wic, IWICBitmapSource* source) {
    if (!wic || !source) return std::nullopt;
    UINT width = 0, height = 0;
    if (FAILED(source->GetSize(&width, &height)) || width == 0 || height == 0 || width > 512 || height > 512) return std::nullopt;
    const double scale = std::min(double(kSearchIconSize) / width, double(kSearchIconSize) / height);
    const UINT targetW = std::max(1u, static_cast<UINT>(std::lround(width * scale)));
    const UINT targetH = std::max(1u, static_cast<UINT>(std::lround(height * scale)));
    ComPtr<IWICBitmapScaler> scaler;
    if (FAILED(wic->CreateBitmapScaler(&scaler))) return std::nullopt;
    if (FAILED(scaler->Initialize(source, targetW, targetH, WICBitmapInterpolationModeFant))) return std::nullopt;
    ComPtr<IWICFormatConverter> converter;
    if (FAILED(wic->CreateFormatConverter(&converter))) return std::nullopt;
    if (FAILED(converter->Initialize(scaler.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return std::nullopt;
    std::vector<std::uint8_t> tight(std::size_t(targetW) * targetH * 4);
    if (FAILED(converter->CopyPixels(nullptr, targetW * 4, static_cast<UINT>(tight.size()), tight.data()))) return std::nullopt;
    StartMenuSearchIcon icon;
    icon.width = kSearchIconSize;
    icon.height = kSearchIconSize;
    icon.straightRGBA.assign(std::size_t(kSearchIconSize) * kSearchIconSize * 4, 0);
    const UINT offsetX = (kSearchIconSize - targetW) / 2;
    const UINT offsetY = (kSearchIconSize - targetH) / 2;
    for (UINT row = 0; row < targetH; ++row) {
        std::copy_n(tight.data() + std::size_t(row) * targetW * 4, std::size_t(targetW) * 4,
            icon.straightRGBA.data() + (std::size_t(offsetY + row) * kSearchIconSize + offsetX) * 4);
    }
    return icon;
}

std::optional<StartMenuSearchIcon> extractIconFromShellItem(IWICImagingFactory* wic, const std::wstring& parsingName, DWORD flags) {
    ComPtr<IShellItemImageFactory> factory;
    if (FAILED(SHCreateItemFromParsingName(parsingName.c_str(), nullptr, IID_PPV_ARGS(&factory))) || !factory) return std::nullopt;
    BitmapGuard bmp;
    if (FAILED(factory->GetImage({static_cast<LONG>(kSearchIconSize), static_cast<LONG>(kSearchIconSize)}, flags, &bmp.value)) || !bmp.value) return std::nullopt;
    ComPtr<IWICBitmap> decoded;
    if (FAILED(wic->CreateBitmapFromHBITMAP(bmp.value, nullptr, WICBitmapUsePremultipliedAlpha, &decoded)) || !decoded) return std::nullopt;
    return wicToRgba(wic, decoded.Get());
}

std::optional<StartMenuSearchIcon> extractIconBySHGetFileInfo(IWICImagingFactory* wic, const std::wstring& path, bool isFolder) {
    SHFILEINFOW info{};
    const DWORD attrs = isFolder ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    if (!SHGetFileInfoW(path.c_str(), attrs, &info, static_cast<UINT>(sizeof(info)), SHGFI_SYSICONINDEX | SHGFI_USEFILEATTRIBUTES)) return std::nullopt;
    ComPtr<IImageList> list;
    if (FAILED(SHGetImageList(SHIL_EXTRALARGE, IID_PPV_ARGS(&list))) || !list) {
        if (FAILED(SHGetImageList(SHIL_LARGE, IID_PPV_ARGS(&list))) || !list) return std::nullopt;
    }
    IconGuard hicon;
    if (FAILED(list->GetIcon(info.iIcon, ILD_TRANSPARENT, &hicon.value)) || !hicon.value) return std::nullopt;
    ComPtr<IWICBitmap> bitmap;
    if (FAILED(wic->CreateBitmapFromHICON(hicon.value, &bitmap)) || !bitmap) return std::nullopt;
    return wicToRgba(wic, bitmap.Get());
}

struct IconCacheEntry {
    bool valid{};
    StartMenuSearchIcon icon;
};
std::mutex iconCacheMutex;
std::unordered_map<std::string, IconCacheEntry> iconCache;

std::optional<StartMenuSearchIcon> resolveIconCached(IWICImagingFactory* wic, const std::string& target, std::string_view category) {
    if (!wic || target.empty()) return std::nullopt;
    if (category != "app" && category != "document" && category != "folder" && category != "command") return std::nullopt;
    {
        std::lock_guard lock(iconCacheMutex);
        if (const auto it = iconCache.find(target); it != iconCache.end()) {
            return it->second.valid ? std::optional(it->second.icon) : std::nullopt;
        }
    }
    std::optional<StartMenuSearchIcon> extracted;
    if (target.starts_with("app:")) {
        const std::wstring parsing = L"shell:AppsFolder\\" + widen(target.substr(4));
        extracted = extractIconFromShellItem(wic, parsing, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK);
        if (!extracted) extracted = extractIconFromShellItem(wic, parsing, SIIGBF_BIGGERSIZEOK);
    } else if (target.starts_with("cmd:")) {
        const std::wstring exe = widen(target.substr(4));
        wchar_t resolved[MAX_PATH]{};
        if (SearchPathW(nullptr, exe.c_str(), L".exe", MAX_PATH, resolved, nullptr) > 0) {
            extracted = extractIconFromShellItem(wic, resolved, SIIGBF_ICONONLY);
            if (!extracted) extracted = extractIconBySHGetFileInfo(wic, resolved, false);
        }
    } else {
        const std::wstring path = widen(target);
        if (!path.empty()) {
            extracted = extractIconFromShellItem(wic, path, SIIGBF_ICONONLY);
            if (!extracted) extracted = extractIconBySHGetFileInfo(wic, path, category == "folder");
        }
    }
    {
        std::lock_guard lock(iconCacheMutex);
        if (iconCache.size() >= 96) iconCache.clear();
        iconCache[target] = extracted ? IconCacheEntry{true, *extracted} : IconCacheEntry{false, {}};
    }
    return extracted;
}

// ---------------------------------------------------------------------------
// Installed Apps Cache (FOLDERID_AppsFolder + Start Menu .lnk)
// ---------------------------------------------------------------------------
struct App {
    std::wstring name;
    std::string target;
    std::wstring folded;
    std::wstring initials;
    bool isShortcut{};
};
std::mutex appsMutex;
std::vector<App> apps;
ULONGLONG appsAt = 0;

void ensureApps() {
    const auto now = GetTickCount64();
    {
        std::lock_guard lock(appsMutex);
        if (!apps.empty() && now - appsAt < 5ull * 60ull * 1000ull) return;
    }
    ComPtr<IShellItem> folder;
    if (FAILED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&folder)))) return;
    ComPtr<IEnumShellItems> items;
    if (FAILED(folder->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&items)))) return;
    std::vector<App> next;
    next.reserve(256);
    for (int guard = 0; guard < 900; ++guard) {
        ComPtr<IShellItem> item;
        if (items->Next(1, item.GetAddressOf(), nullptr) != S_OK) break;
        LPWSTR name = nullptr;
        if (FAILED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &name)) || !name) continue;
        ComPtr<IShellItem2> props;
        LPWSTR id = nullptr;
        if (SUCCEEDED(item.As(&props))) props->GetString(PKEY_AppUserModel_ID, &id);
        App app;
        app.name = name;
        CoTaskMemFree(name);
        if (id) { app.target = "app:" + narrow(id); CoTaskMemFree(id); }
        if (app.target.empty()) {
            LPWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
                app.target = narrow(path);
                app.isShortcut = true;
                CoTaskMemFree(path);
            }
        }
        if (app.name.empty() || app.target.empty()) continue;
        if (app.target.find_first_of("\"\r\n") != std::string::npos) continue;
        {
            const auto foldedTarget = fold(widen(app.target));
            const bool webLink = foldedTarget.rfind(L"http://", 0) == 0 || foldedTarget.rfind(L"https://", 0) == 0
                || (foldedTarget.size() >= 4 && foldedTarget.rfind(L".url") == foldedTarget.size() - 4);
            if (webLink || foldedTarget.find(L"windows kits\\") != std::wstring::npos) continue;
        }
        app.folded = fold(app.name);
        app.initials = buildPinyinInitials(app.name);
        next.push_back(std::move(app));
    }
    auto links = [](const KNOWNFOLDERID& folderId, std::vector<App>& out) {
        PWSTR root = nullptr;
        if (FAILED(SHGetKnownFolderPath(folderId, 0, nullptr, &root)) || !root) return;
        std::vector<std::wstring> dirs{root};
        CoTaskMemFree(root);
        for (std::size_t i = 0; i < dirs.size() && i < 100; ++i) {
            WIN32_FIND_DATAW data{};
            const HANDLE find = FindFirstFileW((dirs[i] + L"\\*").c_str(), &data);
            if (find == INVALID_HANDLE_VALUE) continue;
            do {
                if (data.cFileName[0] == L'.') continue;
                const std::wstring path = dirs[i] + L'\\' + data.cFileName;
                if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (dirs.size() < 100) dirs.push_back(path); continue; }
                if (path.size() < 5) continue;
                const auto ext = path.substr(path.size() - 4);
                if (fold(ext) != L".lnk") continue;
                std::wstring title(data.cFileName, wcslen(data.cFileName) - 4);
                const auto target = narrow(path);
                if (title.empty() || target.empty() || target.find_first_of("\"\r\n") != std::string::npos) continue;
                const auto folded = fold(title);
                const bool seen = std::any_of(out.begin(), out.end(), [&](const App& app) { return app.folded == folded; });
                if (seen) continue;
                auto initials = buildPinyinInitials(title);
                out.push_back({std::move(title), target, folded, std::move(initials), true});
            } while (FindNextFileW(find, &data) && out.size() < 900);
            FindClose(find);
        }
    };
    links(FOLDERID_Programs, next);
    links(FOLDERID_CommonPrograms, next);
    if (next.empty()) return;
    std::lock_guard lock(appsMutex);
    apps = std::move(next);
    appsAt = now;
}

// ---------------------------------------------------------------------------
// Built-in Windows System Commands (Run / Power-user tools)
// ---------------------------------------------------------------------------
struct SystemCommand {
    const wchar_t* terms;
    const char* title;
    const char* detail;
    const char* exe;
};
constexpr SystemCommand kCommands[] = {
    {L"cmd command prompt 命令提示符 命令行 终端", "命令提示符", "系统命令 · cmd.exe", "cmd.exe"},
    {L"powershell ps 命令行 脚本", "Windows PowerShell", "系统命令 · powershell.exe", "powershell.exe"},
    {L"wt terminal windows terminal 终端", "Windows 终端", "系统命令 · wt.exe", "wt.exe"},
    {L"taskmgr task manager 任务管理器 进程 性能", "任务管理器", "系统命令 · taskmgr.exe", "taskmgr.exe"},
    {L"regedit registry 注册表 编辑器", "注册表编辑器", "系统命令 · regedit.exe", "regedit.exe"},
    {L"control panel 控制面板", "控制面板", "系统命令 · control.exe", "control.exe"},
    {L"services.msc services 服务", "服务", "系统管理 · services.msc", "services.msc"},
    {L"devmgmt.msc device manager 设备管理器 驱动", "设备管理器", "系统管理 · devmgmt.msc", "devmgmt.msc"},
    {L"diskmgmt.msc disk management 磁盘管理 分区", "磁盘管理", "系统管理 · diskmgmt.msc", "diskmgmt.msc"},
    {L"eventvwr event viewer 事件查看器 日志", "事件查看器", "系统管理 · eventvwr.msc", "eventvwr.msc"},
    {L"msconfig system configuration 系统配置 启动项", "系统配置", "系统工具 · msconfig.exe", "msconfig.exe"},
    {L"dxdiag directx 诊断 显卡信息", "DirectX 诊断工具", "系统工具 · dxdiag.exe", "dxdiag.exe"},
    {L"ncpa.cpl network connections 网络连接 网卡 适配器", "网络连接", "控制面板 · ncpa.cpl", "ncpa.cpl"},
    {L"appwiz.cpl programs features 卸载程序 程序和功能", "程序和功能", "控制面板 · appwiz.cpl", "appwiz.cpl"},
    {L"sysdm.cpl system properties 系统属性 环境变量 计算机名", "系统属性 / 环境变量", "控制面板 · sysdm.cpl", "sysdm.cpl"},
    {L"cleanmgr disk cleanup 磁盘清理", "磁盘清理", "系统工具 · cleanmgr.exe", "cleanmgr.exe"},
    {L"mstsc remote desktop 远程桌面", "远程桌面连接", "系统工具 · mstsc.exe", "mstsc.exe"},
    {L"resmon resource monitor 资源监视器", "资源监视器", "系统工具 · resmon.exe", "resmon.exe"},
    {L"perfmon performance monitor 性能监视器", "性能监视器", "系统工具 · perfmon.exe", "perfmon.exe"},
    {L"winver windows version 版本 系统版本", "关于 Windows", "系统命令 · winver.exe", "winver.exe"},
    {L"mspaint paint 画图", "画图", "系统应用 · mspaint.exe", "mspaint.exe"},
    {L"calc calculator 计算器", "计算器", "系统应用 · calc.exe", "calc.exe"},
    {L"notepad 记事本", "记事本", "系统应用 · notepad.exe", "notepad.exe"},
    {L"explorer file explorer 文件资源管理器", "文件资源管理器", "系统应用 · explorer.exe", "explorer.exe"},
    {L"snippingtool 截图 截图工具", "截图工具", "系统应用 · snippingtool.exe", "snippingtool.exe"},
};

// ---------------------------------------------------------------------------
// Expanded Windows 11 Settings Catalog (65+ ms-settings pages)
// ---------------------------------------------------------------------------
struct Setting {
    const wchar_t* terms;
    const char* title;
    const char* page;
};
constexpr Setting kSettings[] = {
    {L"显示 分辨率 亮度 屏幕 刷新率 缩放 display brightness screen resolution scale", "显示设置", "display"},
    {L"夜间模式 护眼 蓝光 nightlight night light", "夜间模式", "nightlight"},
    {L"hdr 高动态范围", "HDR 显示设置", "display-advancedgraphics"},
    {L"声音 音量 音频 扬声器 麦克风 sound volume audio", "声音设置", "sound"},
    {L"音量合成器 独立音量 volume mixer", "音量合成器", "apps-volume"},
    {L"通知 横幅 提醒 notification notifications", "通知", "notifications"},
    {L"专注 专注助手 勿扰 focus quiet hours", "专注助手", "quiethours"},
    {L"电源 电池 睡眠 休眠 节能 性能模式 power battery sleep", "电源和电池", "powersleep"},
    {L"电池使用情况 电量 battery usage", "电池使用情况", "batterysaver-usagedetails"},
    {L"存储 磁盘 空间 清理 临时文件 storage disk space", "存储设置", "storagesense"},
    {L"多任务 贴靠 虚拟桌面 multitasking snap", "多任务处理", "multitasking"},
    {L"剪贴板 历史记录 clipboard", "剪贴板设置", "clipboard"},
    {L"远程桌面 rdp remote desktop", "远程桌面设置", "remotedesktop"},
    {L"关于 系统信息 设备规格 电脑配置 about system info", "关于本机", "about"},
    {L"蓝牙 bluetooth 耳机 配对", "蓝牙和其他设备", "bluetooth"},
    {L"已连接设备 外设 devices", "已连接的设备", "connecteddevices"},
    {L"打印机 扫描仪 printer scanner", "打印机和扫描仪", "printers"},
    {L"鼠标 指针 滚轮 mouse pointer", "鼠标设置", "mousetouchpad"},
    {L"触摸板 手势 touchpad", "触摸板设置", "devices-touchpad"},
    {L"键入 键盘 拼写 typing keyboard", "键入与键盘", "typing"},
    {L"usb 接口 设备", "USB 设置", "usb"},
    {L"自动播放 autoplay", "自动播放", "autoplay"},
    {L"网络 internet 网络状态 network", "网络和 Internet", "network"},
    {L"wifi wi-fi 无线 无线网络", "WLAN (Wi-Fi)", "network-wifi"},
    {L"以太网 有线网络 ethernet", "以太网", "network-ethernet"},
    {L"代理 proxy 科学上网", "代理设置", "network-proxy"},
    {L"vpn 虚拟专用网", "VPN 设置", "network-vpn"},
    {L"移动热点 共享网络 hotspot", "移动热点", "network-mobilehotspot"},
    {L"飞行模式 airplane mode", "飞行模式", "network-airplanemode"},
    {L"个性化 外观 personalization", "个性化", "personalization"},
    {L"壁纸 背景 桌面图片 wallpaper background", "背景与壁纸", "personalization-background"},
    {L"颜色 深色模式 浅色模式 主题色 透明 color dark light theme", "颜色与深浅模式", "colors"},
    {L"主题 themes", "主题", "themes"},
    {L"锁屏 屏保 lockscreen lock screen", "锁屏界面", "lockscreen"},
    {L"任务栏 系统托盘 taskbar", "任务栏设置", "taskbar"},
    {L"开始菜单 start menu", "开始菜单设置", "personalization-start"},
    {L"字体 fonts", "字体管理", "fonts"},
    {L"应用 卸载 软件 已安装 apps uninstall programs", "已安装的应用", "appsfeatures"},
    {L"默认应用 关联 文件打开方式 default apps", "默认应用", "defaultapps"},
    {L"启动应用 开机自启 自启动 startup apps", "启动应用", "startupapps"},
    {L"可选功能 optional features", "可选功能", "optionalfeatures"},
    {L"账户 微软账户 用户资料 account yourinfo", "你的账户信息", "yourinfo"},
    {L"登录选项 密码 pin 指纹 人脸 hello signin password", "登录选项 (PIN / 密码)", "signinoptions"},
    {L"其他用户 家庭 切换账户 users family", "其他用户", "otherusers"},
    {L"日期 时间 时区 同步时间 date time clock", "日期和时间", "dateandtime"},
    {L"语言 输入法 地区 键盘布局 language region ime", "语言和区域", "regionlanguage"},
    {L"语音 朗读 听写 speech voice", "语音设置", "speech"},
    {L"游戏模式 gaming game mode", "游戏模式", "gaming-gamemode"},
    {L"xbox game bar 录屏 捕获", "Xbox Game Bar", "gaming-gamebar"},
    {L"辅助功能 无障碍 accessibility ease of access", "辅助功能", "easeofaccess"},
    {L"放大镜 magnifier", "放大镜", "easeofaccess-magnifier"},
    {L"颜色滤镜 高对比度 contrast colorfilter", "颜色滤镜", "easeofaccess-colorfilter"},
    {L"隐私 权限 privacy", "隐私和安全性", "privacy"},
    {L"windows 安全中心 杀毒 防火墙 defender security antivirus", "Windows 安全中心", "windowsdefender"},
    {L"定位 位置权限 location", "位置权限", "privacy-location"},
    {L"相机权限 摄像头 camera", "相机权限", "privacy-webcam"},
    {L"麦克风权限 microphone", "麦克风权限", "privacy-microphone"},
    {L"windows 更新 检查更新 补丁 update", "Windows 更新", "windowsupdate"},
    {L"更新历史 update history", "更新历史记录", "windowsupdate-history"},
    {L"恢复 重置此电脑 高级启动 recovery reset", "恢复与重置", "recovery"},
    {L"开发者 开发者模式 终端 developer", "开发者选项", "developers"},
    {L"疑难解答 故障排除 troubleshoot", "疑难解答", "troubleshoot"},
    {L"激活 密钥 许可证 activation license", "系统激活", "activation"},
    {L"投影到此电脑 无线投屏 projection miracast", "投影到此电脑", "project"},
    {L"就近共享 分享 nearby sharing", "就近共享", "crossdevice"},
};

// ---------------------------------------------------------------------------
// Windows Search SystemIndex (Files AND Folders)
// ---------------------------------------------------------------------------
std::string trSearch(core::Language language, std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
    switch (language) {
    case core::Language::simplifiedChinese: return std::string(zh);
    case core::Language::traditionalChinese: return core::hansToHant(zh).value_or(std::string(zh));
    case core::Language::japanese: return std::string(ja);
    case core::Language::korean: return std::string(ko);
    default: return std::string(en);
    }
}

void appendIndexed(std::wstring_view folded, std::string_view query, core::Language language, std::vector<StartMenuSearchHit>& rows) {
    std::wstring cleaned;
    for (wchar_t c : widen(query)) {
        if (c == L'"' || c == L'*' || c == L'?' || c == L':' || c == L'(' || c == L')') continue;
        cleaned.push_back(c);
    }
    cleaned = trim(std::move(cleaned));
    if (cleaned.empty()) return;
    ComPtr<IQueryParserManager> manager;
    if (FAILED(CoCreateInstance(__uuidof(QueryParserManager), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&manager)))) return;
    ComPtr<IQueryParser> parser;
    if (FAILED(manager->CreateLoadedParser(L"SystemIndex", LOCALE_USER_DEFAULT, IID_PPV_ARGS(&parser)))) return;
    PROPVARIANT option{};
    option.vt = VT_BOOL;
    option.boolVal = VARIANT_TRUE;
    parser->SetOption(SQSO_AUTOMATIC_WILDCARD, &option);
    parser->SetOption(SQSO_NATURAL_SYNTAX, &option);
    ComPtr<IQuerySolution> solution;
    if (FAILED(parser->Parse(cleaned.c_str(), nullptr, &solution)) || !solution) return;
    ComPtr<ICondition> condition;
    if (FAILED(solution->GetQuery(&condition, nullptr)) || !condition) return;
    ComPtr<ISearchFolderItemFactory> factory;
    if (FAILED(CoCreateInstance(__uuidof(SearchFolderItemFactory), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return;
    if (FAILED(factory->SetCondition(condition.Get()))) return;
    ComPtr<IShellItem> folder;
    if (FAILED(factory->GetShellItem(IID_PPV_ARGS(&folder))) || !folder) return;
    ComPtr<IEnumShellItems> items;
    if (FAILED(folder->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&items)))) return;
    const auto deadline = GetTickCount64() + 450;
    int added = 0;
    for (int guard = 0; guard < 64 && added < 10 && GetTickCount64() < deadline; ++guard) {
        ComPtr<IShellItem> item;
        if (items->Next(1, item.GetAddressOf(), nullptr) != S_OK || !item) break;
        SFGAOF attrs = 0;
        const bool isFolder = SUCCEEDED(item->GetAttributes(SFGAO_FOLDER | SFGAO_STREAM, &attrs))
            && (attrs & SFGAO_FOLDER) && !(attrs & SFGAO_STREAM);
        LPWSTR name = nullptr;
        if (FAILED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &name)) || !name) continue;
        LPWSTR path = nullptr;
        const HRESULT pathResult = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
        std::wstring title = name;
        CoTaskMemFree(name);
        if (FAILED(pathResult) || !path) { if (path) CoTaskMemFree(path); continue; }
        std::wstring target = path;
        CoTaskMemFree(path);
        const auto foldedName = fold(title);
        const auto foldedPath = fold(target);
        if (foldedName.find(folded) == std::wstring::npos && foldedPath.find(folded) == std::wstring::npos) continue;
        const auto targetUtf8 = narrow(target);
        if (title.empty() || targetUtf8.empty() || targetUtf8.find_first_of("\"\r\n") != std::string::npos) continue;
        std::wstring parent = target;
        const auto slash = parent.find_last_of(L"\\/");
        if (slash != std::wstring::npos) parent.erase(slash);
        const auto leaf = parent.find_last_of(L"\\/");
        const std::wstring where = leaf == std::wstring::npos ? parent : parent.substr(leaf + 1);
        auto parentLabel = narrow(where);
        const std::string folderWord = trSearch(language, "Folder", "文件夹", "フォルダ", "폴더");
        const std::string fileWord = trSearch(language, "File", "文件", "ファイル", "파일");
        std::string subtitle = isFolder
            ? (parentLabel.empty() ? folderWord : folderWord + " · " + parentLabel)
            : (parentLabel.empty() ? fileWord : fileWord + " · " + parentLabel);
        StartMenuSearchHit hit;
        hit.id = (isFolder ? "os.folder." : "os.doc.") + std::to_string(added++);
        hit.title = narrow(title);
        hit.value = std::move(subtitle);
        hit.target = targetUtf8;
        hit.category = isFolder ? "folder" : "document";
        hit.canOpenLocation = true;
        rows.push_back(std::move(hit));
    }
}

bool absolutePath(std::wstring_view path) {
    if (path.size() >= 3 && path[1] == L':' && (path[2] == L'\\' || path[2] == L'/')) return true;
    return path.size() >= 2 && path[0] == L'\\' && path[1] == L'\\';
}

bool shellOpen(const std::wstring& file, const std::wstring& parameters, bool runAsAdmin = false) {
    SHELLEXECUTEINFOW execute{};
    execute.cbSize = sizeof(execute);
    execute.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
    execute.lpVerb = runAsAdmin ? L"runas" : L"open";
    execute.lpFile = file.c_str();
    execute.lpParameters = parameters.empty() ? nullptr : parameters.c_str();
    execute.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&execute) == TRUE;
}

bool openSearchWindow(std::wstring query) {
    for (auto& c : query) {
        if (c == L'"' || c == L'*' || c == L'?' || c == L':' || c == L'(' || c == L')' || c == L'&' || c == L'\r' || c == L'\n') c = L' ';
    }
    query = trim(std::move(query));
    if (query.empty() || query.size() > 80) return false;
    const auto protocol = [&] { return shellOpen(L"explorer.exe", L"search-ms:query=" + query); };
    ComPtr<IQueryParserManager> manager;
    if (FAILED(CoCreateInstance(__uuidof(QueryParserManager), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&manager)))) return protocol();
    ComPtr<IQueryParser> parser;
    if (FAILED(manager->CreateLoadedParser(L"SystemIndex", LOCALE_USER_DEFAULT, IID_PPV_ARGS(&parser)))) return protocol();
    PROPVARIANT option{};
    option.vt = VT_BOOL;
    option.boolVal = VARIANT_TRUE;
    parser->SetOption(SQSO_AUTOMATIC_WILDCARD, &option);
    parser->SetOption(SQSO_NATURAL_SYNTAX, &option);
    ComPtr<IQuerySolution> solution;
    if (FAILED(parser->Parse(query.c_str(), nullptr, &solution)) || !solution) return protocol();
    ComPtr<ICondition> condition;
    if (FAILED(solution->GetQuery(&condition, nullptr)) || !condition) return protocol();
    ComPtr<ISearchFolderItemFactory> factory;
    if (FAILED(CoCreateInstance(__uuidof(SearchFolderItemFactory), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return protocol();
    if (FAILED(factory->SetCondition(condition.Get()))) return protocol();
    ComPtr<IShellItem> folder;
    if (FAILED(factory->GetShellItem(IID_PPV_ARGS(&folder))) || !folder) return protocol();
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (FAILED(SHGetIDListFromObject(folder.Get(), &pidl)) || !pidl) return protocol();
    SHELLEXECUTEINFOW execute{};
    execute.cbSize = sizeof(execute);
    execute.fMask = SEE_MASK_IDLIST | SEE_MASK_FLAG_NO_UI;
    execute.lpIDList = pidl;
    execute.nShow = SW_SHOWNORMAL;
    const bool opened = ShellExecuteExW(&execute) == TRUE;
    CoTaskMemFree(pidl);
    return opened || protocol();
}

} // namespace

std::vector<StartMenuSearchHit> searchStartMenu(std::string_view query, core::Language language) {
    std::vector<StartMenuSearchHit> rows;
    try {
        const auto rawWide = trim(widen(query));
        const auto folded = fold(rawWide);
        if (folded.empty() || folded.size() > 120) return rows;

        // 1. Instant Calculator (Best Match when query is a math expression).
        if (const auto calcValue = tryCalculate(rawWide)) {
            StartMenuSearchHit calc;
            calc.id = "os.calc";
            calc.title = "= " + *calcValue;
            calc.value = trSearch(language, "Result · Press Enter or click to copy", "计算结果 · 回车或点击复制", "計算結果 · Enter またはクリックでコピー", "계산 결과 · Enter 또는 클릭하여 복사");
            calc.target = "copy:" + *calcValue;
            calc.category = "calc";
            calc.copyText = *calcValue;
            rows.push_back(std::move(calc));
        }

        // 2. Direct Path / Environment Variable Path (e.g. %appdata%, C:\Windows).
        if (absolutePath(rawWide) || (rawWide.size() >= 3 && rawWide.front() == L'%' && rawWide.find(L'%', 1) != std::wstring::npos)) {
            wchar_t expanded[MAX_PATH * 2]{};
            const DWORD len = ExpandEnvironmentStringsW(rawWide.c_str(), expanded, static_cast<DWORD>(std::size(expanded)));
            if (len > 0 && len < std::size(expanded)) {
                const DWORD attrs = GetFileAttributesW(expanded);
                if (attrs != INVALID_FILE_ATTRIBUTES) {
                    const bool isDir = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
                    const std::string resolved = narrow(expanded);
                    if (!resolved.empty()) {
                        StartMenuSearchHit direct;
                        direct.id = "os.path.0";
                        direct.title = resolved;
                        direct.value = isDir
                            ? trSearch(language, "Open folder", "直接打开文件夹", "フォルダを開く", "폴더 열기")
                            : trSearch(language, "Open file", "直接打开文件", "ファイルを開く", "파일 열기");
                        direct.target = resolved;
                        direct.category = isDir ? "folder" : "document";
                        direct.canOpenLocation = true;
                        direct.canRunAsAdmin = !isDir && (fold(expanded).ends_with(L".exe") || fold(expanded).ends_with(L".bat") || fold(expanded).ends_with(L".cmd"));
                        rows.push_back(std::move(direct));
                    }
                }
            }
        }

        // 3. Direct URL (http:// or https://).
        if (folded.rfind(L"http://", 0) == 0 || folded.rfind(L"https://", 0) == 0) {
            const std::string url = narrow(rawWide);
            if (!url.empty() && url.find_first_of("\"\r\n ") == std::string::npos) {
                StartMenuSearchHit webDirect;
                webDirect.id = "os.url.0";
                webDirect.title = trSearch(language, "Open URL: ", "打开网址：", "URL を開く: ", "URL 열기: ") + url;
                webDirect.value = trSearch(language, "Open in default browser", "使用默认浏览器访问", "既定のブラウザで開く", "기본 브라우저에서 열기");
                webDirect.target = url;
                webDirect.category = "web";
                rows.push_back(std::move(webDirect));
            }
        }

        // 4. Installed Apps (AppsFolder + Start Menu shortcuts + Pinyin initials).
        ensureApps();
        std::vector<App> copy;
        {
            std::lock_guard lock(appsMutex);
            copy = apps;
        }
        struct Hint { const wchar_t* needle; bool exact; const char* mark; const char* title; const char* target; };
        constexpr Hint kHints[] = {
            {L"微软商店", false, "Microsoft.WindowsStore_", "Microsoft Store", "app:Microsoft.WindowsStore_8wekyb3d8bbwe!App"},
            {L"应用商店", false, "Microsoft.WindowsStore_", "Microsoft Store", "app:Microsoft.WindowsStore_8wekyb3d8bbwe!App"},
            {L"商店", true, "Microsoft.WindowsStore_", "Microsoft Store", "app:Microsoft.WindowsStore_8wekyb3d8bbwe!App"},
            {L"microsoft store", false, "Microsoft.WindowsStore_", "Microsoft Store", "app:Microsoft.WindowsStore_8wekyb3d8bbwe!App"},
            {L"新闻", false, "Microsoft.BingNews_", "资讯", "app:Microsoft.BingNews_8wekyb3d8bbwe!AppexNews"},
            {L"帮助", false, "Microsoft.GetHelp_", "获取帮助", "app:Microsoft.GetHelp_8wekyb3d8bbwe!App"},
            {L"微软画图", false, "Microsoft.Paint_", "画图", "app:Microsoft.Paint_8wekyb3d8bbwe!App"},
            {L"计算器", false, "Microsoft.WindowsCalculator_", "计算器", "app:Microsoft.WindowsCalculator_8wekyb3d8bbwe!App"},
            {L"记事本", false, "Microsoft.WindowsNotepad_", "记事本", "app:Microsoft.WindowsNotepad_8wekyb3d8bbwe!App"},
            {L"照片", false, "Microsoft.Windows.Photos_", "照片", "app:Microsoft.Windows.Photos_8wekyb3d8bbwe!App"},
            {L"相机", false, "Microsoft.WindowsCamera_", "相机", "app:Microsoft.WindowsCamera_8wekyb3d8bbwe!App"},
            {L"时钟", false, "Microsoft.WindowsAlarms_", "时钟", "app:Microsoft.WindowsAlarms_8wekyb3d8bbwe!App"},
            {L"闹钟", false, "Microsoft.WindowsAlarms_", "时钟", "app:Microsoft.WindowsAlarms_8wekyb3d8bbwe!App"},
            {L"地图", false, "Microsoft.WindowsMaps_", "地图", "app:Microsoft.WindowsMaps_8wekyb3d8bbwe!App"},
            {L"录音", false, "Microsoft.WindowsSoundRecorder_", "录音机", "app:Microsoft.WindowsSoundRecorder_8wekyb3d8bbwe!App"},
            {L"截图", false, "Microsoft.ScreenSketch_", "截图工具", "app:Microsoft.ScreenSketch_8wekyb3d8bbwe!App"},
            {L"终端", false, "Microsoft.WindowsTerminal_", "终端", "app:Microsoft.WindowsTerminal_8wekyb3d8bbwe!App"},
            {L"便笺", false, "Microsoft.MicrosoftStickyNotes_", "便笺", "app:Microsoft.MicrosoftStickyNotes_8wekyb3d8bbwe!App"},
            {L"便签", false, "Microsoft.MicrosoftStickyNotes_", "便笺", "app:Microsoft.MicrosoftStickyNotes_8wekyb3d8bbwe!App"},
            {L"天气", false, "Microsoft.BingWeather_", "天气", "app:Microsoft.BingWeather_8wekyb3d8bbwe!App"},
            {L"邮件", false, "windowslive.mail", "邮件", "app:microsoft.windowscommunicationsapps_8wekyb3d8bbwe!microsoft.windowslive.mail"},
            {L"日历", false, "windowslive.calendar", "日历", "app:microsoft.windowscommunicationsapps_8wekyb3d8bbwe!microsoft.windowslive.calendar"},
            {L"电影", false, "Microsoft.ZuneVideo_", "电影和电视", "app:Microsoft.ZuneVideo_8wekyb3d8bbwe!Microsoft.ZuneVideo"},
            {L"设置", true, "immersivecontrolpanel", "设置", "app:windows.immersivecontrolpanel_cw5n1h2txyewy!microsoft.windows.immersivecontrolpanel"},
        };
        const Hint* hint = nullptr;
        for (const auto& item : kHints) {
            const auto needle = fold(item.needle);
            if (item.exact ? folded == needle : folded.find(needle) != std::wstring::npos) { hint = &item; break; }
        }
        const bool pinyinQuery = isAsciiAlphaOnly(folded) && folded.size() >= 2;
        auto hinted = [&](const App& app) { return hint && app.target.find(hint->mark) != std::string::npos; };
        std::vector<const App*> matched;
        for (const auto& app : copy) {
            const bool named = app.folded.find(folded) != std::wstring::npos;
            const bool alias = app.folded.size() >= 2 && folded.find(app.folded) != std::wstring::npos;
            const bool pinyin = pinyinQuery && !app.initials.empty() && app.initials.find(folded) != std::wstring::npos;
            if (named || alias || pinyin || hinted(app)) matched.push_back(&app);
        }
        std::stable_sort(matched.begin(), matched.end(), [&](const App* a, const App* b) {
            auto rank = [&](const App* app) {
                if (hinted(*app)) return 0;
                if (app->folded == folded) return 1;
                if (app->folded.rfind(folded, 0) == 0) return app->target.starts_with("app:") ? 2 : 3;
                if (pinyinQuery && !app->initials.empty() && app->initials.rfind(folded, 0) == 0) return 4;
                if (app->folded.find(folded) != std::wstring::npos) return app->target.starts_with("app:") ? 5 : 6;
                if (pinyinQuery && !app->initials.empty() && app->initials.find(folded) != std::wstring::npos) return 7;
                return 8;
            };
            const int ra = rank(a), rb = rank(b);
            if (ra != rb) return ra < rb;
            return a->folded.size() < b->folded.size();
        });
        if (matched.size() > 8) matched.resize(8);
        int appIndex = 0;
        const std::string appLabel = trSearch(language, "App", "应用", "アプリ", "앱");
        if (hint && std::none_of(matched.begin(), matched.end(), [&](const App* app) { return hinted(*app); })) {
            StartMenuSearchHit h;
            h.id = "os.app." + std::to_string(appIndex++);
            h.title = hint->title;
            h.value = appLabel;
            h.target = hint->target;
            h.category = "app";
            rows.push_back(std::move(h));
        }
        for (const auto* app : matched) {
            auto title = narrow(app->name);
            if (title.empty()) continue;
            StartMenuSearchHit h;
            h.id = "os.app." + std::to_string(appIndex++);
            h.title = std::move(title);
            h.value = appLabel;
            h.target = app->target;
            h.category = "app";
            h.canRunAsAdmin = app->isShortcut;
            h.canOpenLocation = app->isShortcut;
            rows.push_back(std::move(h));
        }

        // 5. Built-in Windows System Commands (cmd, taskmgr, regedit, control, etc.).
        int cmdIndex = 0;
        for (const auto& cmd : kCommands) {
            const auto terms = fold(cmd.terms);
            const auto titleWide = widen(cmd.title);
            const auto initials = buildPinyinInitials(titleWide);
            const bool matchTerm = terms.find(folded) != std::wstring::npos;
            const bool matchPinyin = pinyinQuery && !initials.empty() && initials.find(folded) != std::wstring::npos;
            if (!matchTerm && !matchPinyin) continue;
            StartMenuSearchHit h;
            h.id = "os.cmd." + std::to_string(cmdIndex++);
            h.title = cmd.title;
            h.value = cmd.detail;
            h.target = std::string("cmd:") + cmd.exe;
            h.category = "command";
            h.canRunAsAdmin = true;
            rows.push_back(std::move(h));
            if (cmdIndex >= 5) break;
        }

        // 6. Expanded Windows Settings Catalog (65+ ms-settings pages + Pinyin initials).
        int settingIndex = 0;
        const std::string settingsLabel = trSearch(language, "Windows Settings", "Windows 设置", "Windows 設定", "Windows 설정");
        for (const auto& setting : kSettings) {
            const auto terms = fold(setting.terms);
            const auto titleWide = widen(setting.title);
            const auto initials = buildPinyinInitials(titleWide);
            const bool matchTerm = terms.find(folded) != std::wstring::npos;
            const bool matchPinyin = pinyinQuery && !initials.empty() && initials.find(folded) != std::wstring::npos;
            if (!matchTerm && !matchPinyin) continue;
            StartMenuSearchHit h;
            h.id = "os.setting." + std::to_string(settingIndex++);
            h.title = setting.title;
            h.value = settingsLabel;
            h.target = std::string("ms-settings:") + setting.page;
            h.category = "setting";
            rows.push_back(std::move(h));
            if (settingIndex >= 6) break;
        }

        // 7. Indexed Files and Folders (Windows Search SystemIndex).
        const auto beforeFiles = rows.size();
        appendIndexed(folded, query, language, rows);

        // 8. Explorer Search Fallback & Bing Web Search (always last).
        const std::string text(query);
        if (rows.size() == beforeFiles) {
            std::string plain = text;
            for (char& c : plain) if (c == '"' || c == '&' || c == '\r' || c == '\n' || c == '\\') c = ' ';
            StartMenuSearchHit browse;
            browse.id = "os.browse";
            browse.title = trSearch(language, "Search files in Windows: ", "在 Windows 中搜索文件：", "Windows でファイルを検索: ", "Windows에서 파일 검색: ") + text;
            browse.value = trSearch(language, "Open File Explorer search", "打开系统文件搜索", "エクスプローラーで検索", "파일 탐색기 검색 열기");
            browse.target = "search-ms:query=" + plain;
            browse.category = "document";
            rows.push_back(std::move(browse));
        }
        StartMenuSearchHit web;
        web.id = "os.web";
        web.title = trSearch(language, "Search the web", "在浏览器搜索", "Web で検索", "웹에서 검색");
        web.value = text;
        web.target = "https://www.bing.com/search?q=" + urlEncode(query);
        web.category = "web";
        rows.push_back(std::move(web));

        // 9. Extract real Windows icons for top native app/command/file/folder hits (cached).
        ComPtr<IWICImagingFactory> wic;
        if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) && wic) {
            int iconBudget = 12;
            for (auto& hit : rows) {
                if (iconBudget <= 0) break;
                if (hit.category == "app" || hit.category == "command" || hit.category == "document" || hit.category == "folder") {
                    if (hit.id == "os.browse") continue;
                    hit.icon = resolveIconCached(wic.Get(), hit.target, hit.category);
                    --iconBudget;
                }
            }
        }
    } catch (const std::exception&) {
        rows.clear();
    }
    return rows;
}

bool openStartSearchTarget(std::string_view target, bool runAsAdmin) {
    if (target.empty() || target.find_first_of("\"\r\n") != std::string::npos) return false;
    if (target.starts_with("copy:")) return copyStartSearchText(target.substr(5));
    const auto started = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool own = started == S_OK;
    bool opened = false;
    if (target.starts_with("app:")) {
        const auto aumid = widen(target.substr(4));
        if (!aumid.empty()) {
            ComPtr<IApplicationActivationManager> manager;
            DWORD pid = 0;
            if (SUCCEEDED(CoCreateInstance(CLSID_ApplicationActivationManager, nullptr, CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&manager))) && manager) {
                AllowSetForegroundWindow(ASFW_ANY);
                opened = SUCCEEDED(manager->ActivateApplication(aumid.c_str(), L"", AO_NOERRORUI, &pid));
            }
            if (!opened) opened = shellOpen(L"explorer.exe", L"shell:AppsFolder\\" + aumid);
        }
    } else if (target.starts_with("cmd:")) {
        const auto exe = widen(target.substr(4));
        if (!exe.empty()) opened = shellOpen(exe, {}, runAsAdmin);
    } else if (target.starts_with("search-ms:query=")) {
        opened = openSearchWindow(widen(target.substr(16)));
    } else {
        const auto path = widen(target);
        if (target.starts_with("ms-settings:") || target.starts_with("http://") || target.starts_with("https://")) {
            opened = shellOpen(path, {}, false);
        } else if (absolutePath(path)) {
            opened = shellOpen(path, {}, runAsAdmin);
        }
    }
    if (own) CoUninitialize();
    return opened;
}

bool revealStartSearchTarget(std::string_view target) {
    if (target.empty() || target.find_first_of("\"\r\n") != std::string::npos) return false;
    const auto path = widen(target);
    if (!absolutePath(path)) return false;
    const auto started = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool own = started == S_OK;
    bool revealed = false;
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (SUCCEEDED(SHParseDisplayName(path.c_str(), nullptr, &pidl, 0, nullptr)) && pidl) {
        revealed = SUCCEEDED(SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0));
        CoTaskMemFree(pidl);
    }
    if (!revealed) revealed = shellOpen(L"explorer.exe", L"/select,\"" + path + L"\"");
    if (own) CoUninitialize();
    return revealed;
}

bool copyStartSearchText(std::string_view text) {
    const auto wide = widen(text);
    if (wide.empty()) return false;
    if (!OpenClipboard(nullptr)) return false;
    EmptyClipboard();
    const std::size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!mem) { CloseClipboard(); return false; }
    if (void* dst = GlobalLock(mem)) {
        std::memcpy(dst, wide.c_str(), bytes);
        GlobalUnlock(mem);
        SetClipboardData(CF_UNICODETEXT, mem);
    } else {
        GlobalFree(mem);
        CloseClipboard();
        return false;
    }
    CloseClipboard();
    return true;
}

} // namespace endfield::native
