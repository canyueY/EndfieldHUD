#include "native/windows_account.hpp"
#ifdef _WIN32
#include "core/data/application_root.hpp"
#include <algorithm>
#include <cwctype>
#include <fstream>
#include <iterator>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef SECURITY_WIN32
#define SECURITY_WIN32
#endif
#include <windows.h>
#include <lm.h>
#include <security.h>

namespace endfield::native {
namespace {
// Issue #17: the UID line shows the account's RID until a Player ID or game
// UID is set (the Mac shows the macOS uid). Not yet confirmed for Windows:
// false keeps the stored random UID on the line.
constexpr bool showsAccountRID = true;
constexpr std::uintmax_t pictureLimit = 16ull * 1024 * 1024;
constexpr std::size_t textLimit = 1024; // UTF-16 units kept of any name
std::string utf8(std::wstring_view text) {
    text = text.substr(0, std::min(text.size(), textLimit));
    if (text.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}
// Some text besides spaces and control characters (Mac: normalizedName != nil).
bool visible(const std::optional<std::wstring>& text) {
    return text && std::any_of(text->begin(), text->end(), [](wchar_t c) { return !std::iswspace(c) && !std::iswcntrl(c); });
}
template<class F> auto guarded(const F& call) -> decltype(call()) {
    if (!call) return std::nullopt;
    try { return call(); } catch (...) { return std::nullopt; }
}
std::optional<std::wstring> stringFrom(BOOL ok, std::wstring text, DWORD length) {
    if (!ok) return std::nullopt;
    text.resize(std::min<std::size_t>(length, text.size()));
    while (!text.empty() && text.back() == L'\0') text.pop_back();
    return text;
}
}

WindowsAccountCalls currentWindowsAccountCalls() {
    WindowsAccountCalls calls;
    calls.sid = []() -> std::optional<std::wstring> { return ehud::data::currentUserSid(); };
    calls.displayName = []() -> std::optional<std::wstring> {
        ULONG length = 0;
        GetUserNameExW(NameDisplay, nullptr, &length);
        if (length == 0 || length > 4096) return std::nullopt;
        std::wstring text(length, L'\0');
        const BOOL ok = GetUserNameExW(NameDisplay, text.data(), &length);
        return stringFrom(ok, std::move(text), length);
    };
    calls.userName = []() -> std::optional<std::wstring> {
        std::wstring text(UNLEN + 1, L'\0');
        DWORD length = static_cast<DWORD>(text.size());
        const BOOL ok = GetUserNameW(text.data(), &length);
        return stringFrom(ok, std::move(text), length);
    };
    calls.fullName = [user = calls.userName]() -> std::optional<std::wstring> {
        const auto name = user();
        if (!name || name->empty()) return std::nullopt;
        LPBYTE buffer = nullptr;
        if (NetUserGetInfo(nullptr, name->c_str(), 2, &buffer) != NERR_Success || !buffer) return std::nullopt;
        std::optional<std::wstring> full;
        if (const auto* info = reinterpret_cast<const USER_INFO_2*>(buffer); info->usri2_full_name) full = std::wstring(info->usri2_full_name);
        NetApiBufferFree(buffer);
        return full;
    };
    calls.userPrincipal = []() -> std::optional<std::wstring> {
        const auto read = [](EXTENDED_NAME_FORMAT format) -> std::optional<std::wstring> {
            ULONG length = 0;
            GetUserNameExW(format, nullptr, &length);
            if (length == 0 || length > 4096) return std::nullopt;
            std::wstring text(length, L'\0');
            const BOOL ok = GetUserNameExW(format, text.data(), &length);
            return stringFrom(ok, std::move(text), length);
        };
        if (auto principal = read(NameUserPrincipal); visible(principal) && principal->find(L'@') != std::wstring::npos) return principal;
        if (auto sam = read(NameSamCompatible); visible(sam)) {
            const std::wstring prefix = L"MicrosoftAccount\\";
            if (sam->size() > prefix.size() && _wcsnicmp(sam->c_str(), prefix.c_str(), static_cast<int>(prefix.size())) == 0) {
                auto email = sam->substr(prefix.size());
                if (email.find(L'@') != std::wstring::npos) return email;
            }
        }
        return std::nullopt;
    };
    calls.internetName = [user = calls.userName]() -> std::optional<std::wstring> {
        const auto name = user(); if(!name || name->empty())return std::nullopt;
        LPBYTE buffer=nullptr;
        if(NetUserGetInfo(nullptr,name->c_str(),24,&buffer)!=NERR_Success || !buffer)return std::nullopt;
        const auto* info=reinterpret_cast<const USER_INFO_24*>(buffer);
        std::optional<std::wstring> principal;
        if(info->usri24_internet_identity && info->usri24_internet_principal_name)
            principal=std::wstring(info->usri24_internet_principal_name).substr(0,textLimit);
        NetApiBufferFree(buffer); return principal;
    };
    calls.cachedInternetNames = [] {
        std::vector<std::wstring> names;
        HKEY key{};
        if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\IdentityCRL\\UserExtendedProperties",0,KEY_ENUMERATE_SUB_KEYS,&key)!=ERROR_SUCCESS)return names;
        // Only names of current-user profile metadata keys; never read any
        // values beneath these keys (which may contain authentication data).
        for(DWORD index=0;index<32;++index){wchar_t name[1025]{};DWORD length=1024;
            const auto status=RegEnumKeyExW(key,index,name,&length,nullptr,nullptr,nullptr,nullptr);
            if(status==ERROR_NO_MORE_ITEMS)break;
            if(status==ERROR_SUCCESS)names.emplace_back(name,length);
        }
        RegCloseKey(key);return names;
    };
    const auto registryString = [](HKEY hive, const std::wstring& key, const std::wstring& value) -> std::optional<std::wstring> {
        DWORD bytes = 0;
        if (RegGetValueW(hive, key.c_str(), value.c_str(), RRF_RT_REG_SZ, nullptr, nullptr, &bytes) != ERROR_SUCCESS) return std::nullopt;
        if (bytes == 0 || bytes > 65536) return std::nullopt;
        std::wstring text(bytes / sizeof(wchar_t), L'\0');
        if (RegGetValueW(hive, key.c_str(), value.c_str(), RRF_RT_REG_SZ, nullptr, text.data(), &bytes) != ERROR_SUCCESS) return std::nullopt;
        text.resize(bytes / sizeof(wchar_t));
        while (!text.empty() && text.back() == L'\0') text.pop_back();
        return text;
    };
    calls.machineString = [registryString](const std::wstring& key, const std::wstring& value) { return registryString(HKEY_LOCAL_MACHINE, key, value); };
    calls.userString = [registryString](const std::wstring& key, const std::wstring& value) { return registryString(HKEY_CURRENT_USER, key, value); };
    calls.readFile = [](const std::filesystem::path& path, std::uintmax_t limit) -> std::optional<std::vector<std::uint8_t>> {
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) return std::nullopt;
        const auto size = std::filesystem::file_size(path, error);
        if (error || size == 0 || size > limit) return std::nullopt;
        std::ifstream in(path, std::ios::binary);
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        if (!in.eof() && in.fail()) return std::nullopt;
        if (bytes.empty() || bytes.size() > limit) return std::nullopt;
        return bytes;
    };
    return calls;
}

std::optional<std::string> readWindowsAccountPrincipal(const WindowsAccountCalls& calls) {
    const auto principal=guarded(calls.internetName);
    if(visible(principal))return utf8(*principal);
    if(const auto upn=guarded(calls.userPrincipal); visible(upn) && upn->find(L'@')!=std::wstring::npos) return utf8(*upn);
    if(!calls.cachedInternetNames)return std::nullopt;
    std::vector<std::wstring> names;
    try{names=calls.cachedInternetNames();}catch(...){return std::nullopt;}
    const auto lower=[](std::wstring s){for(auto& c:s)c=wchar_t(std::towlower(c));return s;};
    std::vector<std::wstring> emails;
    for(const auto& name:names){
        const auto at=name.find(L'@');
        if(name.size()>textLimit||at==std::wstring::npos||at==0||at+1==name.size()||name.find_first_of(L" \\/:\t\r\n")!=std::wstring::npos)continue;
        if(std::none_of(emails.begin(),emails.end(),[&](const auto& old){return lower(old)==lower(name);}))emails.push_back(name);
    }
    // Multiple cached Microsoft accounts must not select an unrelated person.
    if(const auto user=guarded(calls.userName))for(const auto& email:emails)
        if(lower(*user)==lower(email)||lower(*user)==L"microsoftaccount\\"+lower(email))return utf8(email);
    return emails.size()==1 ? std::optional<std::string>(utf8(emails.front())) : std::nullopt;
}

std::optional<std::string> windowsAccountRID(std::wstring_view sid) {
    const auto dash = sid.rfind(L'-');
    if (!sid.starts_with(L"S-") || dash == std::wstring_view::npos) return std::nullopt;
    const auto digits = sid.substr(dash + 1);
    if (digits.empty() || digits.size() > 10 || !std::all_of(digits.begin(), digits.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; })) return std::nullopt;
    return utf8(digits);
}

ehud::data::SystemAccount readWindowsAccount(const WindowsAccountCalls& calls) {
    ehud::data::SystemAccount account;
    if constexpr (showsAccountRID) if (const auto sid = guarded(calls.sid)) account.uid = windowsAccountRID(*sid);
    for (const auto* source : {&calls.displayName, &calls.fullName, &calls.userName})
        if (const auto name = guarded(*source); visible(name)) { account.name = utf8(*name); break; }
    return account;
}

std::optional<std::vector<std::uint8_t>> readWindowsAccountPicture(const WindowsAccountCalls& calls) {
    const auto sid = guarded(calls.sid);
    if (!sid || !sid->starts_with(L"S-") || !calls.readFile) return std::nullopt;
    const auto fromKey = [&](const auto& reader, const std::wstring& key) -> std::optional<std::vector<std::uint8_t>> {
        if (!reader) return std::nullopt;
        for (const auto* value : {L"Image448", L"Image1080", L"Image240", L"Image424", L"Image208", L"Image192", L"Image96"}) {
            std::optional<std::wstring> path;
            try { path = reader(key, value); } catch (...) { path.reset(); }
            if (!path || path->empty()) continue;
            try {
                if (auto bytes = calls.readFile(std::filesystem::path(*path), pictureLimit)) return bytes;
            } catch (...) {}
        }
        return std::nullopt;
    };
    const std::wstring userKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AccountPicture\\Users\\" + *sid;
    if (auto bytes = fromKey(calls.machineString, userKey)) return bytes;
    if (auto bytes = fromKey(calls.userString, userKey)) return bytes;
    return fromKey(calls.userString, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AccountPicture");
}
}
#endif
