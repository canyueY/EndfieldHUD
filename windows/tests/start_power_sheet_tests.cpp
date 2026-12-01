#include "modules/start_power_sheet.hpp"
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
d::Control* find(s::StartPowerSheet& sheet, std::string_view id) {
    for (auto* control : sheet.controls()) if (control->id() == id) return control;
    return nullptr;
}
void sheet() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::StartPowerSheet power(context);

    check(power.controls().size() == 10, "Four power rows, four account controls and confirmation controls");
    check(find(power, "row.lock") && find(power, "row.sleep") && find(power, "row.shutdown") && find(power, "row.restart"),
        "The four session/power rows are present");

    std::string lastAction;
    unsigned emits{}, closes{};
    power.onAction = [&](const s::ActionRequest& request) { lastAction = request.actionId; ++emits; };
    power.onRequestClose = [&] { ++closes; };

    // Upper-left placement: bottom-right touches the anchor top-left.
    power.open({300, 320, 48, 48}, {0, 0, 600, 600});
    check(power.phase() == s::PowerPhase::menu, "Opening shows the four-row menu");
    const auto frame = power.layer().frame();
    check(frame.x == 300 - s::StartPowerSheet::width, "The sheet sits to the left of the red anchor");
    check(frame.y + s::StartPowerSheet::height() == 320, "The sheet bottom is above the red anchor");

    // Lock is immediate.
    find(power, "row.lock")->activate();
    check(emits == 1 && lastAction == "session.lock" && closes == 1, "Lock emits session.lock and asks to close");

    // Shutdown needs a confirm step.
    power.open({300, 320, 48, 48}, {0, 0, 600, 600});
    find(power, "row.shutdown")->activate();
    check(power.phase() == s::PowerPhase::confirm && emits == 1, "Shutdown enters confirm without emitting");
    find(power, "confirm.cancel")->activate();
    check(power.phase() == s::PowerPhase::menu && emits == 1, "Cancel returns to the menu and emits nothing");
    find(power, "row.shutdown")->activate();
    d::KeyInput enter; enter.virtualKey = d::key::enter;
    const bool handled = power.key(enter);
    check(handled, "Return is handled in the confirm step");
    check(emits == 2, "Return confirms shutdown (emit count)");
    check(lastAction == "power.shutdown", "Return confirms shutdown (action id)");
    check(closes == 2, "Return confirms shutdown (close count)");

    // Restart confirms too.
    power.open({300, 320, 48, 48}, {0, 0, 600, 600});
    find(power, "row.restart")->activate();
    check(power.phase() == s::PowerPhase::confirm, "Restart enters confirm");
    find(power, "confirm.ok")->activate();
    check(emits == 3 && lastAction == "power.restart", "Confirming restart emits power.restart");

    // Sleep unavailable: the row is disabled and inert.
    power.setSleepAvailable(false, "此设备未提供睡眠状态");
    power.open({300, 320, 48, 48}, {0, 0, 600, 600});
    check(!find(power, "row.sleep")->enabled(), "An unavailable sleep row is disabled");
    find(power, "row.sleep")->activate();
    check(emits == 3 && power.phase() == s::PowerPhase::menu, "A disabled sleep row emits nothing");
    power.setSleepAvailable(true, "");
    find(power, "row.sleep")->activate();
    check(emits == 4 && lastAction == "power.sleep", "An available sleep row emits power.sleep");

    // Account line falls back when empty.
    power.setAccount("", "");
    check(true, "setAccount accepts an empty name without throwing");
    // The chrome anchor may be outside the central 590px module box.
    power.open({-120,320,48,48},{-500,-200,1500,1000});
    check(power.layer().frame().x + s::StartPowerSheet::width == -120,
        "A chrome anchor left of the content box stays on its upper-left side");
    unsigned manages{};
    power.onManageAccount=[&]{++manages;};
    power.setAccount("测试管理员", "微软账户", "operator@example.test");
    context.overlay().presentSheet(power.layer(),power.controls(),{});
    const auto accountTarget=find(power,"account.open")->rect(context.overlay().layer());
    const d::Point point{accountTarget.x+accountTarget.width*.5,accountTarget.y+accountTarget.height*.5};
    context.overlay().pointerDown(point);context.overlay().pointerUp(point);
    check(power.accountOpen() && !find(power,"row.lock")->enabled(), "Account header routes outside the central box and opens the profile");
    power.reanchor({-100,340,48,48});
    check(power.accountOpen() && power.layer().frame().x+power.layer().frame().width==-100 && power.layer().frame().y+s::StartPowerSheet::height()==340,
        "Moving the anchor preserves the account page and keeps its corner attached");
    find(power,"account.manage")->activate();
    check(manages==1 && emits==4, "Account management has a separate injected action");
    find(power,"account.signout")->activate();
    check(power.phase()==s::PowerPhase::confirm && emits==4,"Signing out requires confirmation");
    find(power,"confirm.cancel")->activate();
    check(power.accountOpen() && emits==4,"Cancel signout returns to the account page");
    find(power,"account.back")->activate();
    check(!power.accountOpen() && find(power,"row.lock")->enabled(),"Back restores power controls");
    find(power,"account.open")->activate();find(power,"account.signout")->activate();
    find(power,"confirm.ok")->activate();
    check(emits==5 && lastAction=="session.signout","Confirmed signout emits only session.signout");
    context.overlay().dismissSheet();
}
} // namespace

int main() {
    try {
        sheet();
        std::cout << "PASS " << checks << " start power sheet checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
