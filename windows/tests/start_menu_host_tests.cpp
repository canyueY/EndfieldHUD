#include "modules/start_menu_host.hpp"
#include "tests/hud_design_oracle.hpp"
#include <iostream>
#include <stdexcept>

namespace s = endfield::modules::startmenu;
namespace d = endfield::modules::design;
namespace {
unsigned checks{};
void check(bool value, const char* why) {
    ++checks;
    if (!value) throw std::runtime_error(why);
}
d::Control* findControl(d::Canvas& canvas, std::string_view id) {
    for (auto* control : canvas.page().controls()) if (control->id() == id) return control;
    return nullptr;
}
void host() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::StartHomeModel model;
    model.setItems({{"pin.notepad", "记事本", "文本编辑器", "app.launch", ""}});
    endfield::modules::SettingsCallbacks callbacks;
    endfield::modules::SettingsController controller(ehud::data::Settings::defaults(), callbacks, endfield::core::Language::simplifiedChinese);
    s::StartMenuHost menu(context, model, controller, {});
    check(menu.plate() == s::Slot::system && menu.screenId() == "start.home" && menu.home().isActive(), "The system plate opens the home page");
    check(menu.home().header().titleTexts().first == "首页", "The open home page is the start home canvas");
    menu.selectPlate(s::Slot::about);
    check(menu.screenId() == "start.settings" && menu.settings().isActive() && !menu.home().isActive(), "The about plate opens settings and leaves home");
    check(menu.category() == s::SettingsCategory::system && &menu.mountedSettings() == &menu.mountedSettings(), "Settings starts on the system category");
    check(menu.mountedSettings().root().parent() == menu.settings().mount(), "The system settings canvas is mounted on the right");
    check(!menu.mountedSettings().page().controls().empty(), "The mounted page is the original settings canvas");
    auto* display = findControl(menu.settings(), "settings.category.显示");
    check(display != nullptr, "The display category is on the left rail");
    display->activate();
    check(menu.category() == s::SettingsCategory::display && menu.mountedSettings().module() == endfield::core::Module::display, "Choosing display mounts the original display canvas");
    check(menu.mountedSettings().root().parent() == menu.settings().mount() && menu.plate() == s::Slot::about, "The display canvas stays inside settings; the plate does not change");
    menu.selectPlate(s::Slot::system);
    check(menu.screenId() == "start.home" && menu.home().isActive() && menu.mountedSettings().root().parent() == nullptr, "Returning home detaches the settings canvas");
}
} // namespace

int main() {
    try {
        host();
        std::cout << "PASS " << checks << " start menu host checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
