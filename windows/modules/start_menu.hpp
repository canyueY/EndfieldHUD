#pragma once
// Start-menu slot routes, power sheet and task list. The four left-hand
// plates stay the original system / display / hotkeys / about hit targets;
// this table is what those plates open. Prototype route preview.todo is not
// a production screen id.
#include "core/localization.hpp"
#include "core/motion.hpp"
#include "core/data/json.hpp"
#include "modules/hud_design_tokens.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace endfield::modules::startmenu {

enum class Slot { system, display, hotkeys, about };
enum class SettingsCategory { system, display, hotkeys, about };

struct SlotRoute {
    Slot slot{};
    core::Module plate{};
    std::string_view glyph;
    std::string_view label;
    std::string_view screenId;
};

// Glyph names are design/windows-start/assets/nav/<glyph>.svg.
inline constexpr std::array<SlotRoute, 4> slotRoutes{{
    {Slot::system, core::Module::system, "home", "首页", "start.home"},
    {Slot::display, core::Module::display, "clash", "Clash", "network.overview"},
    {Slot::hotkeys, core::Module::hotkeys, "todo", "待办", "start.tasks"},
    {Slot::about, core::Module::about, "settings", "设置", "start.settings"},
}};

const SlotRoute& routeFor(Slot slot);
const SlotRoute& routeForPlate(core::Module plate);
bool isStartSlot(core::Module plate) noexcept;

// Replaces the four left plates' glyph paths in a parsed watch-appearance
// manifest with the start-menu nav artwork (assets/nav/<glyph>.svg), keeping
// every other node of the pinned original trees untouched.
void applyStartNavGlyphs(ehud::data::Json& manifest);

// Settings centre page: left rail, original SettingsCanvas on the right.
inline constexpr std::array<SettingsCategory, 4> settingsCategories{
    SettingsCategory::system, SettingsCategory::display, SettingsCategory::hotkeys, SettingsCategory::about};
core::Module settingsModule(SettingsCategory category);
std::string_view settingsLabel(SettingsCategory category);

// Token start.centerPanel.darkBackdrop. Fully transparent: the four start
// boards let the desktop show through the centre. Parent opacity stays 1.
// This is not the desktop dim or the display-module background-brightness slider.
inline constexpr design::Color centerPanelDarkBackdrop = design::black(0);

struct Box {
    double x{}, y{}, width{}, height{};
    bool operator==(const Box&) const = default;
};

// Power sheet: its bottom-right corner touches the red anchor's top-left
// corner with no gap, width 100. Four rows, gap 1. Flips
// right when the left edge would leave the work area, then below the anchor
// when the top would leave it, and stays inside that area.
inline constexpr double powerSheetGap = 0;
inline constexpr double powerSheetWidth = 100;
inline constexpr double powerRowHeight = 31;
inline constexpr double powerRowGap = 1;
inline constexpr double powerIcon = 16;
inline constexpr double powerIconTextGap = 9;
inline constexpr double powerTouchRowHeight = 44;
inline constexpr double powerWipeMilliseconds = 180;
inline constexpr int powerRowCount = 4;

enum class PowerAction { lock, sleep, shutdown, restart, signout };
std::string_view powerActionId(PowerAction action);
// The sheet row's two lines (prototype system.power PowerActionSheet).
std::string_view powerLabel(PowerAction action);
std::string_view powerDetail(PowerAction action);
bool powerNeedsConfirm(PowerAction action) noexcept;
double powerSheetHeight(bool touch) noexcept;
Box placePowerSheet(Box anchor, Box work, bool touch);
// Same upper-left placement for a sheet of an explicit size (the rendered
// power sheet is wider/taller than the four-row model: account header + two-line rows).
Box placePowerSheet(Box anchor, Box work, double width, double height);

enum class PowerPhase { closed, menu, confirm };

struct ActionRequest {
    std::string requestId;
    std::string actionId;
    std::uint64_t expectedRevision{};
};

struct PowerChoice {
    bool requested{};
    bool blocked{};
    std::string reason;
    std::optional<ActionRequest> action;
};

// Emits an action only for an available immediate command, or for shutdown /
// restart after confirm. Cancel returns to the four-row menu and emits nothing.
class PowerMenu {
public:
    PowerPhase phase() const noexcept { return phase_; }
    PowerAction confirming() const { return confirming_; }
    void open();
    void dismiss();
    PowerChoice choose(PowerAction action, std::string_view requestId, std::uint64_t revision, bool available, std::string_view unavailableReason);
    PowerChoice confirm(std::string_view requestId, std::uint64_t revision);
    void cancelConfirm();
private:
    PowerPhase phase_{PowerPhase::closed};
    PowerAction confirming_{PowerAction::shutdown};
};

// Full 5-language (EN / ZH-Hans / ZH-Hant / JA / KO) localization helper for Start Menu UI.
inline std::string startMenuText(core::Language language, std::string_view en, std::string_view zh,
    std::string_view ja, std::string_view ko = {}) {
    switch (language) {
    case core::Language::simplifiedChinese: return std::string(zh);
    case core::Language::traditionalChinese: return core::hansToHant(zh).value_or(std::string(zh));
    case core::Language::japanese: return std::string(ja);
    case core::Language::korean: return ko.empty() ? std::string(en) : std::string(ko);
    default: return std::string(en);
    }
}

enum class TaskPriority : std::uint8_t { low = 0, normal = 1, high = 2 };

struct TaskItem {
    std::string id;
    std::string title;
    bool done{};
    std::optional<std::int64_t> remindAt; // epoch seconds; empty: no reminder
    bool reminded{};
    TaskPriority priority{TaskPriority::normal};
    std::string note;                     // optional detail / description (synced to Windows Calendar)
};

struct TaskMutation {
    bool applied{};
    std::uint64_t revision{};
    std::string errorCode;
};

// In-memory stand-in for the signed-in user's task list. A second reader of
// the same store sees the saved rows; stale revisions do not write.
class TaskList {
public:
    std::function<void()> onChanged;   // after a mutation that changed the rows (the owner persists / re-arms)
    std::uint64_t revision() const noexcept { return revision_; }
    const std::vector<TaskItem>& items() const noexcept { return items_; }
    TaskMutation add(std::string title, std::uint64_t expectedRevision, std::optional<std::int64_t> remindAt = {},
        TaskPriority priority = TaskPriority::normal, std::string note = {});
    TaskMutation rename(std::string_view id, std::string title, std::uint64_t expectedRevision);
    TaskMutation update(std::string_view id, std::string title, std::string note,
        std::optional<std::int64_t> remindAt, TaskPriority priority, std::uint64_t expectedRevision);
    TaskMutation toggle(std::string_view id, bool done, std::uint64_t expectedRevision);
    TaskMutation setPriority(std::string_view id, TaskPriority priority, std::uint64_t expectedRevision);
    TaskMutation remove(std::string_view id, std::uint64_t expectedRevision);
    TaskMutation clearCompleted(std::uint64_t expectedRevision);
    TaskMutation setReminder(std::string_view id, std::optional<std::int64_t> remindAt, std::uint64_t expectedRevision);
    TaskMutation markReminded(std::string_view id, std::uint64_t expectedRevision);
    // The earliest reminder still owed (not done, not reminded), due or future.
    std::optional<std::int64_t> nextRemindAt() const noexcept;
    ehud::data::Json save() const;
    void load(const ehud::data::Json&);
private:
    std::uint64_t revision_{};
    std::uint64_t nextId_{1};
    std::vector<TaskItem> items_;
    TaskMutation mutate(std::uint64_t expectedRevision, const std::function<bool()>& change);
};

// Parses "H:MM" / "HH:MM", relative "+15m" / "+1h", "MM-DD HH:MM",
// "YYYY-MM-DD HH:MM", or "明天 HH:MM" / "tomorrow HH:MM" into local unix seconds.
std::optional<std::int64_t> parseReminderClock(std::string_view hhmm, std::int64_t nowUnix);
std::string formatReminderClock(std::int64_t unixSeconds);
// Shows "HH:MM" for today, or "MM-DD HH:MM" for another day.
std::string formatReminderDisplay(std::int64_t unixSeconds, std::int64_t nowUnix);

} // namespace endfield::modules::startmenu
