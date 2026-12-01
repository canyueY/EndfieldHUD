#pragma once
// Which centre page a start-menu plate shows. The original Settings canvases
// stay mounted inside the settings page; they are not the four plate pages.
#include "modules/settings_canvas.hpp"
#include "modules/start_home_canvas.hpp"
#include "modules/start_settings_canvas.hpp"
#include <array>
#include <memory>

namespace endfield::modules::startmenu {

class StartMenuHost {
public:
    StartMenuHost(design::Context&, StartHomeModel&, SettingsController&, SettingsCanvasHooks);
    Slot plate() const noexcept { return plate_; }
    SettingsCategory category() const noexcept { return settings_.category(); }
    std::string_view screenId() const;
    StartHomeCanvas& home() noexcept { return home_; }
    StartSettingsCanvas& settings() noexcept { return settings_; }
    SettingsCanvas& mountedSettings();
    void selectPlate(Slot);
    void selectCategory(SettingsCategory);
private:
    design::Context* context_;
    StartHomeModel* model_;
    SettingsController* controller_;
    Slot plate_{Slot::system};
    StartHomeCanvas home_;
    StartSettingsCanvas settings_;
    std::array<std::unique_ptr<SettingsCanvas>, 4> pages_;
    void show(design::Canvas&);
    void hideSettings();
    void mount();
    SettingsCanvas& page(SettingsCategory);
};

} // namespace endfield::modules::startmenu
