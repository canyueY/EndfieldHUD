#pragma once
#include "core/localization.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace endfield::native {

// Extracted 48x48 straight RGBA8 icon from Windows Shell (apps, files, folders).
struct StartMenuSearchIcon {
    unsigned width{};
    unsigned height{};
    std::vector<std::uint8_t> straightRGBA;
};

// One Windows Start search hit. `target` is app:<AUMID>, cmd:<executable>,
// ms-settings:<page>, search-ms:query=, copy:<text>, a file/folder path, or a
// URL. The caller opens or copies it; searchStartMenu is read-only.
struct StartMenuSearchHit {
    std::string id;
    std::string title;
    std::string value;
    std::string target;
    std::string category;   // "calc" | "app" | "command" | "setting" | "document" | "folder" | "web"
    std::string copyText;   // non-empty for calculator results
    bool canRunAsAdmin{};   // true for executables / apps / system commands
    bool canOpenLocation{}; // true for files / folders / .lnk shortcuts
    std::optional<StartMenuSearchIcon> icon;
};

// Windows 11-style unified search: calculator expressions, direct paths/URLs,
// installed apps (AppsFolder + Start Menu shortcuts with Pinyin initials),
// system commands, 65+ Windows Settings pages, indexed files & folders,
// Explorer search fallback, and Bing web search. Does not throw.
std::vector<StartMenuSearchHit> searchStartMenu(std::string_view query,
    core::Language language = core::Language::simplifiedChinese);

// Opens one hit from searchStartMenu. When runAsAdmin is true, elevates via
// the "runas" verb for commands, executables, and shortcuts. Does not throw.
bool openStartSearchTarget(std::string_view target, bool runAsAdmin = false);

// Opens Windows Explorer and selects the file/folder (or shortcut target).
bool revealStartSearchTarget(std::string_view target);

// Copies UTF-8 text to the Windows clipboard (used by calculator hits).
bool copyStartSearchText(std::string_view text);

} // namespace endfield::native
