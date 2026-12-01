#include "modules/start_settings_hub.hpp"
#include "tests/hud_design_oracle.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>

namespace s = endfield::modules::startmenu;
namespace d = endfield::modules::design;
namespace m = endfield::modules;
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
void hub() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    m::SettingsCallbacks callbacks;
    m::SettingsController controller(ehud::data::Settings::defaults(), callbacks, endfield::core::Language::simplifiedChinese);
    std::array<std::unique_ptr<m::SettingsCanvas>, 4> pages;
    for (std::size_t n = 0; n < s::settingsCategories.size(); ++n)
        pages[n] = std::make_unique<m::SettingsCanvas>(s::settingsModule(s::settingsCategories[n]), context, controller, m::SettingsCanvasHooks{});
    s::StartSettingsHub canvas(context, controller, pages);
    canvas.show(1);
    canvas.setActive(true, 1);
    check(canvas.category() == s::SettingsCategory::system, "Settings starts on the system category");
    check(canvas.mounted().root().parent() == canvas.mount(), "The system settings canvas is mounted on the right");
    check(canvas.extraContentRevision() != 0, "The hub follows the mounted canvas generation");
    check(canvas.hitBounds().width==d::metric::boxWidth,"Settings uses the same full width as Archive");
    check(s::settingsRailWidth==150&&s::settingsRailGap==12&&canvas.mounted().contentWidth()==428,"Archive-sized rail leaves a genuine 428px content column");
    auto* loginControl=findControl(canvas.mounted(),"login");
    check(loginControl!=nullptr,"The actual persisted login setting remains mounted");
    const auto rect=loginControl->rect(canvas.root());
    std::vector<d::AccessibilityItem> accessible;canvas.accessibilityItems(accessible);
    bool aligned=false;for(const auto& item:accessible)if(item.id=="login")aligned=std::abs(item.rect.x-rect.x)<1e-6;
    check(aligned,"Mounted accessibility controls use the same column coordinates as rendered controls");
    auto* display = findControl(canvas, "settings.category.显示");
    check(display != nullptr, "The display category is on the left rail");
    display->activate();
    check(canvas.category() == s::SettingsCategory::display && canvas.mounted().module() == endfield::core::Module::display,
        "Choosing display mounts the original display canvas");
    check(canvas.mounted().root().parent() == canvas.mount(), "The display canvas stays inside the hub");
    check(canvas.mounted().performAccessibilityAction("modules",1),"The mounted display modules sub-page opens");
    (void)canvas.extraContentRevision();
    auto* back=canvas.mounted().header().back();
    check(back&&d::isVisible(back->layer(),canvas.mounted().root()),"Full-width Back stays inside the child input tree");
    const auto backRect=back->rect(canvas.root());const d::Point p{backRect.x+backRect.width/2,backRect.y+backRect.height/2};
    check(canvas.pointerDown(p,{},1),"Full-width Back takes native pointer down");canvas.pointerUp(p,1);
    check(canvas.mounted().section()=="main","Native pointer Back returns from a mounted sub-page");
    canvas.resetSession();
    check(canvas.category() == s::SettingsCategory::system, "A new HUD session returns to the system category");
}
// The archive switch: the current column stays through the leave, then the
// next page staggers in. Reduce Motion installs that page immediately.
void motion() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.reduceMotion = false;
    context.apply(appearance, 1);
    m::SettingsCallbacks callbacks;
    m::SettingsController controller(ehud::data::Settings::defaults(), callbacks, endfield::core::Language::simplifiedChinese);
    std::array<std::unique_ptr<m::SettingsCanvas>, 4> pages;
    for (std::size_t n = 0; n < s::settingsCategories.size(); ++n)
        pages[n] = std::make_unique<m::SettingsCanvas>(s::settingsModule(s::settingsCategories[n]), context, controller, m::SettingsCanvasHooks{});
    s::StartSettingsHub canvas(context, controller, pages);
    canvas.show(1);
    canvas.setActive(true, 1);
    auto* display = findControl(canvas, "settings.category.显示");
    check(display != nullptr, "The animated rail still has the display plate");
    display->activate();
    check(canvas.transitioning(), "A category change leaves on the archive page direction");
    check(pages[0]->root().parent() != nullptr, "The system column stays mounted while it leaves");
    check(pages[1]->root().parent() == nullptr, "The next column is built offscreen until the leave ends");
    check(context.env().deadlines.advance(2), "The leave deadline runs");
    check(!canvas.transitioning(), "The swap finishes");
    check(canvas.category() == s::SettingsCategory::display, "The installed page is the display category");
    check(pages[1]->root().parent() == canvas.mount(), "The display canvas mounts when the new page installs");
    check(pages[0]->root().parent() == nullptr, "The leaving system canvas is detached after the swap");
}
// A home search deep link requests a category before the hub ever showed;
// the pending request lands with the first installed page.
void deepLink() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    m::SettingsCallbacks callbacks;
    m::SettingsController controller(ehud::data::Settings::defaults(), callbacks, endfield::core::Language::simplifiedChinese);
    std::array<std::unique_ptr<m::SettingsCanvas>, 4> pages;
    for (std::size_t n = 0; n < s::settingsCategories.size(); ++n)
        pages[n] = std::make_unique<m::SettingsCanvas>(s::settingsModule(s::settingsCategories[n]), context, controller, m::SettingsCanvasHooks{});
    s::StartSettingsHub canvas(context, controller, pages);
    canvas.requestCategory(s::SettingsCategory::about);
    check(canvas.category() == s::SettingsCategory::system, "A hidden hub keeps its current category until shown");
    canvas.show(1);
    canvas.setActive(true, 1);
    check(canvas.category() == s::SettingsCategory::about, "The pending category lands with the first page");
    check(canvas.mounted().module() == endfield::core::Module::about, "The about canvas is mounted for the deep link");
    canvas.requestCategory(s::SettingsCategory::display);
    check(canvas.category() == s::SettingsCategory::display, "A visible hub applies the request immediately");
    canvas.requestCategory(s::SettingsCategory::hotkeys);
    canvas.resetSession();
    check(canvas.category() == s::SettingsCategory::system, "A new session drops the pending category");
}
} // namespace

int main() {
    try {
        hub();
        motion();
        deepLink();
        std::cout << "PASS " << checks << " start settings hub checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
