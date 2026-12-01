#pragma once
// Settings entry of the start menu. The four categories stay on the left
// edge. The selected original SettingsCanvas is parented into the mount
// layer on the right; this page does not redraw those rows.
#include "modules/hud_design_page.hpp"
#include "modules/start_menu.hpp"
#include <functional>

namespace endfield::modules::startmenu {

inline constexpr double settingsRailWidth = 150;
inline constexpr double settingsRailGap = 12;
inline constexpr double settingsContentWidth = design::metric::boxWidth-settingsRailWidth-settingsRailGap;

class StartSettingsCanvas final : public design::Canvas {
public:
    explicit StartSettingsCanvas(design::Context&);
    void buildPage(design::Page&) override;
    design::Rect hitBounds() const override;
    SettingsCategory category() const noexcept { return category_; }
    void setCategory(SettingsCategory category) noexcept { category_ = category; }
    design::Layer* mount() const noexcept { return mount_; }
    std::function<void(SettingsCategory)> onSelect;
    // System > Quit EndfieldHUD lives at the foot of the rail (the red power
    // button opens the power sheet instead). Unset, the button does nothing.
    std::function<void()> onQuit;
private:
    SettingsCategory category_{SettingsCategory::system};
    design::Layer* mount_{};
};

} // namespace endfield::modules::startmenu
