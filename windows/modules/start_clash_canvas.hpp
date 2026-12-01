#pragma once
// Start-menu Clash pages on the shared design canvas: the port of
// design/windows-start/prototypes/navigation.js clashGeneral..clashSettings.
// Six tabs swap through navigate; the model's onChanged re-renders in place.
#include "modules/hud_design_page.hpp"
#include "modules/start_clash_model.hpp"
#include "modules/start_menu.hpp"
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace endfield::modules::startmenu {

class StartClashCanvas final : public design::Canvas {
public:
    StartClashCanvas(design::Context&, ClashModel&);
    ~StartClashCanvas() override;
    void buildPage(design::Page&) override;
    void didActivate() override;
    void didDeactivate() override;
    void willLeave() override;
    void resetSession() override;
    int tab() const noexcept { return tab_; }
    void setTab(int index);
    // The host wires this to a YAML file picker; unset toasts that import is
    // unavailable (the prototype's hidden file input).
    std::function<void()> onImportYaml;
private:
    using SelectOptions = std::vector<std::pair<std::string, std::string>>; // english / chinese pairs
    ClashModel* model_;
    int tab_{};
    design::Deadlines::Token refreshTimer_{};
    void scheduleRefresh();
    std::map<std::string, std::string> drafts_; // uncommitted text fields survive re-renders
    void buildGeneral(design::Page&, design::ScrollArea&, double& y);
    void buildProxies(design::Page&, design::ScrollArea&, double& y);
    void buildProfiles(design::Page&, design::ScrollArea&, double& y);
    void buildLogs(design::Page&, design::ScrollArea&, double& y);
    void buildConnections(design::Page&, design::ScrollArea&, double& y);
    void buildSettings(design::Page&, design::ScrollArea&, double& y);
    void placeRow(design::Page&, design::ScrollArea&, design::Layer&, double& y);
    design::Layer& readout(design::Page&, const std::string& id, const std::string& value);
    design::RowPlate& toggleRow(design::Page&, const std::string& id, const std::string& title, const std::string& key, bool fallback,
        std::optional<std::string> sublabel = {});
    design::RowPlate& selectRow(design::Page&, const std::string& id, const std::string& title, const std::string& key, const SelectOptions&);
    design::RowPlate& buttonRow(design::Page&, const std::string& id, const std::string& title, const std::string& buttonTitle, design::Icon,
        std::optional<std::string> sublabel, std::function<void()> action);
    void openSelectMenu(const std::string& key, const SelectOptions&, const design::Dropdown& anchor);
    std::string draftOrSnapshot(const std::string& key, const std::string& fallback) const;
    bool snapshotOn(const std::string& key, bool fallback) const;
    std::string logLevelTitle(const std::string& level) const;
    std::vector<ClashLogEntry> shownLogs() const;
};

} // namespace endfield::modules::startmenu
