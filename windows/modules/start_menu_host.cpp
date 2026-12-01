#include "modules/start_menu_host.hpp"
#include <stdexcept>

namespace endfield::modules::startmenu {

StartMenuHost::StartMenuHost(design::Context& context, StartHomeModel& model, SettingsController& controller, SettingsCanvasHooks hooks)
    : context_(&context), model_(&model), controller_(&controller), home_(context, model), settings_(context) {
    for (std::size_t index = 0; index < settingsCategories.size(); ++index)
        pages_[index] = std::make_unique<SettingsCanvas>(settingsModule(settingsCategories[index]), context, controller, hooks);
    settings_.onSelect = [this](SettingsCategory category) { selectCategory(category); };
    selectPlate(Slot::system);
}

std::string_view StartMenuHost::screenId() const { return routeFor(plate_).screenId; }

SettingsCanvas& StartMenuHost::page(SettingsCategory category) {
    for (std::size_t index = 0; index < settingsCategories.size(); ++index)
        if (settingsCategories[index] == category) return *pages_[index];
    throw std::invalid_argument("Unknown settings category");
}
SettingsCanvas& StartMenuHost::mountedSettings() { return page(settings_.category()); }

void StartMenuHost::show(design::Canvas& canvas) {
    const double now = context_->env().now;
    canvas.show(now);
    canvas.setActive(true, now);
}
void StartMenuHost::hideSettings() {
    const double now = context_->env().now;
    for (auto& page : pages_) if (page && page->isActive()) page->setActive(false, now);
    if (auto* mount = settings_.mount()) {
        const auto children = mount->children();
        for (auto* child : children) child->removeFromParent();
    }
}
void StartMenuHost::mount() {
    auto* mount = settings_.mount();
    if (!mount) return;
    const auto children = mount->children();
    for (auto* child : children) child->removeFromParent();
    auto& canvas = page(settings_.category());
    show(canvas);
    mount->add(canvas.root());
}
void StartMenuHost::selectPlate(Slot slot) {
    plate_ = slot;
    const double now = context_->env().now;
    if (slot == Slot::about) {
        if (home_.isActive()) home_.setActive(false, now);
        show(settings_);
        mount();
        return;
    }
    hideSettings();
    if (settings_.isActive()) settings_.setActive(false, now);
    if (slot == Slot::system) show(home_);
}
void StartMenuHost::selectCategory(SettingsCategory category) {
    settings_.setCategory(category);
    if (plate_ == Slot::about) mount();
}

} // namespace endfield::modules::startmenu
