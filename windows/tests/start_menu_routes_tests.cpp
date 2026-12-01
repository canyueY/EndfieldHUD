#include "modules/start_menu.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace s = endfield::modules::startmenu;
namespace {
unsigned checks{};
void check(bool value, const char* why) {
    ++checks;
    if (!value) throw std::runtime_error(why);
}
void routes() {
    check(s::slotRoutes.size() == 4, "Four original plates stay");
    check(s::routeFor(s::Slot::system).screenId == "start.home" && s::routeFor(s::Slot::system).plate == endfield::core::Module::system, "System plate opens the home screen");
    check(s::routeFor(s::Slot::display).screenId == "network.overview" && s::routeForPlate(endfield::core::Module::display).glyph == "clash", "Display plate opens Clash");
    check(s::routeFor(s::Slot::hotkeys).screenId == "start.tasks" && s::routeFor(s::Slot::hotkeys).label == "待办", "Hotkeys plate opens the task screen, not the prototype route");
    check(s::routeFor(s::Slot::about).screenId == "start.settings", "About plate opens settings");
    check(!s::isStartSlot(endfield::core::Module::notes) && s::isStartSlot(endfield::core::Module::about), "Only the four left plates are start slots");
    check(s::settingsModule(s::SettingsCategory::display) == endfield::core::Module::display, "Display category mounts the original display canvas");
    check(s::settingsLabel(s::SettingsCategory::hotkeys) == "快捷键", "Hotkeys category keeps its label");
    check(s::centerPanelDarkBackdrop.r == 0 && s::centerPanelDarkBackdrop.g == 0 && s::centerPanelDarkBackdrop.b == 0 && s::centerPanelDarkBackdrop.a == 0,
        "The start centre backdrop is fully transparent");
}
void powerSheet() {
    const s::Box anchor{200, 200, 48, 48};
    const s::Box work{0, 0, 600, 600};
    const auto placed = s::placePowerSheet(anchor, work, false);
    check(placed.width == 100 && std::abs(placed.height - (4 * 31 + 3)) < 1e-9, "Pointer sheet is 100 wide and four 31px rows");
    check(std::abs(placed.x - (200 - 100)) < 1e-9 && std::abs((placed.y + placed.height) - 200) < 1e-9,
        "Sheet bottom-right touches the anchor top-left without a gap");
    const auto flipped = s::placePowerSheet({4, 4, 48, 48}, work, false);
    check(std::abs(flipped.x - (4 + 48)) < 1e-9 && std::abs(flipped.y - (4 + 48)) < 1e-9,
        "A tight left/top corner flips the sheet right of and below the anchor");
    const auto touch = s::placePowerSheet(anchor, work, true);
    check(std::abs(touch.height - (4 * 44 + 3)) < 1e-9, "Touch rows are 44px");
    check(s::powerNeedsConfirm(s::PowerAction::shutdown) && s::powerNeedsConfirm(s::PowerAction::restart) && !s::powerNeedsConfirm(s::PowerAction::lock) && !s::powerNeedsConfirm(s::PowerAction::sleep),
        "Shutdown and restart confirm; lock and sleep do not");
    s::PowerMenu menu;
    menu.open();
    const auto blocked = menu.choose(s::PowerAction::sleep, "req-sleep", 3, false, "已连接远程桌面");
    check(blocked.blocked && !blocked.requested && blocked.reason == "已连接远程桌面" && menu.phase() == s::PowerPhase::menu, "Unavailable sleep stays on the menu and shows the reason");
    const auto lock = menu.choose(s::PowerAction::lock, "req-lock", 3, true, {});
    check(lock.requested && lock.action && lock.action->actionId == "session.lock" && lock.action->requestId == "req-lock" && menu.phase() == s::PowerPhase::closed, "Lock emits the session action and closes");
    menu.open();
    const auto ask = menu.choose(s::PowerAction::shutdown, "req-ask", 4, true, {});
    check(!ask.requested && menu.phase() == s::PowerPhase::confirm, "Shutdown waits for confirmation");
    menu.cancelConfirm();
    check(menu.phase() == s::PowerPhase::menu, "Cancel returns to the four actions");
    menu.choose(s::PowerAction::restart, "req-ask-2", 4, true, {});
    const auto restart = menu.confirm("req-restart", 4);
    check(restart.requested && restart.action && restart.action->actionId == "power.restart" && restart.action->expectedRevision == 4 && menu.phase() == s::PowerPhase::closed,
        "Confirmed restart emits power.restart");
    menu.dismiss();
    check(menu.phase() == s::PowerPhase::closed, "Dismiss closes the sheet");
}
void tasks() {
    s::TaskList list;
    const auto empty = list.add("   ", 0);
    check(!empty.applied && empty.errorCode == "invalidInput" && list.items().empty(), "Blank tasks are rejected");
    const auto added = list.add("  交接待办  ", 0);
    check(added.applied && added.revision == 1 && list.items().size() == 1 && list.items()[0].title == "交接待办" && !list.items()[0].done, "A task is stored trimmed");
    const auto stale = list.toggle(list.items()[0].id, true, 0);
    check(!stale.applied && stale.errorCode == "staleRevision" && !list.items()[0].done, "A stale toggle does not mark the task done");
    const auto done = list.toggle(list.items()[0].id, true, list.revision());
    check(done.applied && list.items()[0].done && list.revision() == 2, "The current revision completes the task");
    s::TaskList& reopened = list;
    check(reopened.items().size() == 1 && reopened.items()[0].done, "Reopening the same list keeps the completed task");
}
} // namespace

int main() {
    try {
        routes();
        powerSheet();
        tasks();
        std::cout << "PASS " << checks << " start menu route checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
