#pragma once
// Start-menu home page on the shared design canvas. Rows use the existing
// header, rule and RowPlate. The dark centre fill sits behind those plates.
#include "modules/hud_design_page.hpp"
#include "modules/start_menu.hpp"
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace endfield::modules::design { class TextField; class ScrollArea; }

namespace endfield::modules::startmenu {

struct HomeItem {
    std::string id;
    std::string title;
    std::string value;
    std::string actionId;
    std::string target;
    std::string category;   // "calc" | "app" | "command" | "setting" | "document" | "folder" | "web" | "task" | "hud"
    std::string copyText;   // non-empty for calculator results
    bool canRunAsAdmin{};
    bool canOpenLocation{};
    std::optional<design::ImageSource> icon;
};

// One pinned tile on Section 01 of the Home page. Built-in presets use
// custom=false (launch is "edge"/"notepad"/etc.); user-pinned apps use
// custom=true (launch is "target:<app:AUMID or path>").
struct HomePinnedApp {
    std::string id;
    std::string label;      // display label for custom pins (presets localize by id)
    std::string english;    // small English sublabel
    std::string glyph;      // vector glyph name
    std::string launch;     // preset key or "target:<start-search-target>"
    bool custom{};
};

// One real entry of the Windows Recent folder, resolved to its target.
struct HomeRecent {
    std::string id;        // stable id (the index as a string)
    std::string title;     // display file name
    std::string detail;    // "图像 · PNG"
    std::string time;      // "02 MIN" / "03 HR" / "05 D"
    std::string glyph;     // image | file | code | folder
    std::wstring target;   // resolved path to open (falls back to the .lnk)
};

// Caller-owned rows. Search text lives here so a rebuilt page keeps the draft.
class StartHomeModel {
public:
    StartHomeModel();
    std::uint64_t revision() const noexcept { return revision_; }
    std::uint64_t searchGeneration() const noexcept { return searchGeneration_; }
    const std::string& query() const noexcept { return query_; }
    const std::vector<HomeItem>& items() const noexcept { return items_; }
    const std::vector<HomeRecent>& recents() const noexcept { return recents_; }
    const std::vector<HomePinnedApp>& pinnedApps() const noexcept { return pinned_; }
    std::size_t activeTaskCount() const noexcept { return activeTaskCount_; }
    void setItems(std::vector<HomeItem> items);
    void setRecents(std::vector<HomeRecent> recents);
    void setActiveTaskCount(std::size_t count);
    void setQuery(std::string query);
    // Customizable pinned apps (persisted to StartMenu/pinned.json).
    bool isPinnedTarget(std::string_view target) const noexcept;
    bool pinCustomApp(std::string title, std::string target, std::string glyph = "grid");
    bool unpinApp(std::string_view idOrTarget);
    void resetPinnedApps();
    ehud::data::Json savePinned() const;
    void loadPinned(const ehud::data::Json&);

    const std::vector<HomeItem>& searchResults() const noexcept { return searchResults_; }
    bool searching() const noexcept { return searching_; }
    void setSearchResults(const std::string& query, std::vector<HomeItem> rows) {
        if (query != query_) return;
        searching_ = false;
        searchResults_ = std::move(rows);
        ++revision_;
        if (onResultsChanged) onResultsChanged();
    }
    std::function<void(const std::string&)> onSearch;
    std::function<void()> onResultsChanged;
    std::function<void()> onPinnedChanged;
private:
    std::uint64_t revision_{};
    std::uint64_t searchGeneration_{};
    std::uint64_t nextPinId_{1};
    std::size_t activeTaskCount_{};
    std::string query_;
    std::vector<HomeItem> items_;
    std::vector<HomeRecent> recents_;
    std::vector<HomePinnedApp> pinned_;
    std::vector<HomeItem> searchResults_;
    bool searching_{};
};

class StartHomeCanvas final : public design::Canvas {
public:
    StartHomeCanvas(design::Context&, StartHomeModel&);
    ~StartHomeCanvas() override;
    void buildPage(design::Page&) override;
    void didInstall(design::Page&) override;
    void didActivate() override;
    void resetSession() override;
    void willLeave() override;
    bool interceptKey(const design::KeyInput&) override;
    std::optional<double> nextWakeTime(double) const override;
    void wake(double) override;
    const std::vector<ActionRequest>& actions() const noexcept { return actions_; }
    std::function<void(const ActionRequest&)> onAction;
private:
    struct Section {
        design::Layer* heading{};
        design::Layer* count{};
        std::vector<design::Control*> tiles;
        int columns{4};
        double tileH{59};
        int total{};
    };
    StartHomeModel* model_;
    std::uint64_t nextRequest_{1};
    std::vector<ActionRequest> actions_;
    bool compact_{};                 // 简略/详细视图 for the pinned grid
    bool editingPins_{};             // true while managing/unpinning Section 01 tiles
    std::string view_;               // empty: the home sections; else apps.all / recent.all / system.tools / hud.tools
    int searchFilter_{0};            // 0: 全部, 1: 应用, 2: 设置, 3: 文档, 4: 网页
    std::vector<Section> sections_;
    std::vector<design::Control*> visibleTiles_;
    design::Layer* emptyLayer_{};
    design::Layer* resultText_{};
    design::Layer* clockText_{};
    design::Layer* searchingText_{};
    design::Layer* filterBar_{};
    std::array<design::Control*, 5> filterTabs_{};
    design::TextField* searchField_{};
    design::TextField* persistentSearch_{};
    std::optional<core::Language> persistentSearchLang_;
    design::Layer* onlineDot_{};
    design::Control* onlineLink_{};
    design::Control* tasksLink_{};
    std::array<design::Layer*, 5> groupHeads_{};
    double listTop_{};
    double searchBottom_{};
    std::size_t selectedResult_{};
    design::ScrollArea* scroll_{};
    void emit(std::string actionId, std::uint64_t revision);
    void showSub(std::string target);
    void buildHome(design::Page&);
    void buildSub(design::Page&);
    void applyFilter();
    void updateFilterTabs();
    void updateClock();
};

} // namespace endfield::modules::startmenu
