#include "modules/start_settings_canvas.hpp"

namespace endfield::modules::startmenu {
namespace d = design;

StartSettingsCanvas::StartSettingsCanvas(d::Context& context) : Canvas(core::Module::about, context) {}

design::Rect StartSettingsCanvas::hitBounds() const {
    return {0, 0, d::metric::boxWidth, d::metric::boxHeight};
}

void StartSettingsCanvas::buildPage(d::Page& page) {
    setShowsHeader(false);
    auto& backdrop = page.makeLayer("settings.backdrop");
    backdrop.setFrame({0, 0, d::metric::boxWidth, d::metric::boxHeight});
    d::setBackground(backdrop, centerPanelDarkBackdrop);
    page.layer().add(backdrop);

    double y = d::metric::headerHeight;
    for (const auto category : settingsCategories) {
        auto& plate = page.make<d::RowPlate>("settings.category." + std::string(settingsLabel(category)), std::string(settingsLabel(category)),
            category == category_ ? std::optional<std::string>{"当前"} : std::nullopt, d::RowPlate::Variant::nav, "", settingsRailWidth, 48);
        plate.layer().setOrigin({0, y});
        page.layer().add(plate.layer());
        page.add(plate);
        page.stagger(plate.layer());
        plate.onActivate = [this, category] { if (onSelect) onSelect(category); };
        y += plate.layer().bounds().height + 6;
    }

    mount_ = &page.makeLayer("settings.mount");
    mount_->setFrame({settingsRailWidth + settingsRailGap, 0, settingsContentWidth, d::metric::boxHeight});
    page.layer().add(*mount_);

    auto& quit = page.make<d::RowPlate>("settings.quit", core::localized("Quit", "退出", env().language),
        std::nullopt, d::RowPlate::Variant::nav, "", settingsRailWidth, 48);
    quit.layer().setOrigin({0, d::metric::boxHeight - 52});
    page.layer().add(quit.layer());
    page.add(quit);
    page.stagger(quit.layer());
    quit.onActivate = [this] { if (onQuit) onQuit(); };
}

} // namespace endfield::modules::startmenu
