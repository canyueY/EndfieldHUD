#include "modules/start_menu.hpp"
#include "modules/hud_design_icons.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <stdexcept>

namespace endfield::modules::startmenu {
namespace {
void need(bool value, const char* reason) {
    if (!value) throw std::invalid_argument(reason);
}
double clampInside(double value, double low, double high) {
    if (high < low) return low;
    return std::clamp(value, low, high);
}
} // namespace

const SlotRoute& routeFor(Slot slot) {
    const auto found = std::find_if(slotRoutes.begin(), slotRoutes.end(), [&](const SlotRoute& route) { return route.slot == slot; });
    need(found != slotRoutes.end(), "Unknown start-menu slot");
    return *found;
}
const SlotRoute& routeForPlate(core::Module plate) {
    const auto found = std::find_if(slotRoutes.begin(), slotRoutes.end(), [&](const SlotRoute& route) { return route.plate == plate; });
    need(found != slotRoutes.end(), "Module is not a start-menu slot");
    return *found;
}
bool isStartSlot(core::Module plate) noexcept {
    return std::any_of(slotRoutes.begin(), slotRoutes.end(), [&](const SlotRoute& route) { return route.plate == plate; });
}

void applyStartNavGlyphs(ehud::data::Json& manifest) {
    // design/windows-start/assets/nav/<glyph>.svg, verbatim path data and
    // viewBox. The pinned trees draw the glyph inside [4.5, 4.5, 23, 23];
    // only children[0].shape.path is replaced, so the even-odd fill, the
    // 0.12 grey tint and the hidden observer child stay untouched.
    struct NavGlyph { const char* key; double width, height; const char* path; };
    static constexpr NavGlyph glyphs[] = {
        {"module:system", 763, 752, "M366,2 L353,8 L341,18 L10,352 L2,367 L0,375 L2,396 L9,409 L22,420 L33,424 L50,424 L86,414 L86,702 L89,715 L95,727 L106,739 L117,746 L129,750 L297,751 L298,517 L302,507 L313,496 L327,491 L434,491 L450,497 L459,506 L464,519 L464,751 L625,751 L642,747 L653,741 L665,729 L675,706 L675,415 L677,413 L711,424 L728,424 L741,419 L754,407 L759,397 L762,384 L760,368 L752,352 L418,14 L408,7 L392,1 L376,0 Z"},
        {"module:display", 621, 527, "M335,265 L343,257 L370,249 L398,259 L402,264 L402,270 L399,274 L391,276 L368,267 L352,274 L342,276 L336,271 Z M463,179 L473,179 L484,183 L491,189 L498,204 L498,213 L492,226 L483,234 L475,237 L461,237 L454,234 L445,226 L439,213 L439,202 L443,192 L451,184 Z M264,179 L275,179 L286,183 L295,192 L299,202 L299,214 L296,222 L287,232 L277,237 L263,237 L255,234 L247,227 L241,215 L241,202 L244,194 L253,184 Z M214,5 L209,10 L204,20 L183,118 L142,338 L123,466 L104,467 L85,461 L68,447 L58,430 L56,410 L63,391 L79,374 L97,366 L102,360 L105,351 L104,341 L94,328 L83,324 L69,324 L57,327 L34,341 L22,354 L12,369 L3,390 L0,404 L0,429 L8,458 L25,485 L44,504 L61,515 L78,522 L99,526 L590,526 L599,524 L608,519 L615,512 L620,501 L619,481 L530,18 L525,9 L519,4 L509,0 L500,0 L489,4 L481,12 L441,82 L435,87 L336,86 L302,88 L299,86 L252,9 L245,3 L236,0 L225,0 Z"},
        {"module:hotkeys", 725, 870, "M334,664 L334,691 L336,697 L341,701 L586,701 L593,695 L593,660 L587,654 L341,654 L336,658 Z M164,642 L168,638 L249,638 L253,642 L252,715 L248,718 L168,718 L164,714 Z M141,618 L135,632 L135,725 L140,738 L144,742 L156,747 L265,747 L276,743 L283,736 L286,729 L286,629 L284,623 L277,615 L264,610 L159,610 L150,612 Z M334,501 L334,528 L336,534 L341,538 L587,538 L593,532 L593,498 L586,491 L342,491 L337,494 Z M265,486 L263,494 L203,556 L195,556 L161,520 L162,513 L172,503 L179,503 L199,521 L244,475 L248,473 L254,474 Z M140,458 L136,467 L136,563 L140,573 L146,579 L157,583 L263,583 L273,579 L279,573 L283,563 L283,467 L279,458 L273,452 L263,448 L156,448 L146,452 Z M334,335 L334,363 L336,369 L341,373 L587,373 L593,367 L593,333 L591,329 L586,326 L341,326 L336,330 Z M264,318 L265,324 L260,331 L203,391 L198,392 L193,390 L160,355 L159,351 L161,346 L174,335 L182,338 L199,355 L233,319 L247,307 L254,308 Z M141,289 L135,300 L135,399 L144,413 L157,418 L262,418 L271,415 L278,409 L283,398 L283,301 L281,295 L273,286 L264,282 L153,282 Z M80,241 L89,232 L103,227 L622,227 L630,229 L640,235 L647,244 L651,257 L651,759 L649,769 L644,778 L635,786 L625,790 L100,790 L87,784 L79,775 L74,759 L74,287 L75,252 Z M263,86 L265,81 L270,77 L455,77 L460,81 L462,86 L462,136 L460,141 L453,146 L272,146 L265,141 L263,136 Z M37,124 L21,140 L8,162 L3,177 L0,200 L0,775 L2,793 L7,810 L14,824 L26,840 L40,852 L58,862 L86,869 L640,869 L670,861 L694,845 L713,821 L721,801 L724,785 L724,195 L719,168 L711,151 L702,138 L689,125 L676,116 L661,109 L646,105 L544,104 L542,51 L533,28 L519,13 L505,5 L490,1 L472,0 L265,0 L227,3 L216,7 L205,14 L196,23 L188,36 L183,53 L183,102 L181,104 L79,105 L59,111 Z"},
        {"module:about", 784, 788, "M279,268 L296,258 L308,255 L476,255 L492,260 L511,275 L521,291 L525,306 L525,481 L519,500 L502,520 L486,529 L470,532 L312,532 L292,527 L273,513 L262,496 L258,481 L258,305 L266,283 Z M326,0 L313,6 L305,15 L301,25 L300,113 L296,121 L290,126 L254,141 L245,141 L239,138 L188,86 L174,80 L162,80 L148,86 L63,172 L57,186 L57,199 L61,209 L121,269 L123,281 L113,307 L103,315 L26,316 L17,319 L7,327 L0,343 L0,452 L8,469 L22,478 L105,479 L112,482 L119,489 L129,517 L128,526 L124,532 L72,581 L65,594 L64,607 L66,615 L72,625 L151,704 L166,711 L176,711 L188,707 L246,650 L260,648 L289,661 L297,668 L300,674 L301,763 L308,777 L315,783 L325,787 L458,787 L472,780 L478,773 L482,764 L483,676 L488,666 L493,662 L520,649 L532,648 L538,651 L590,704 L602,710 L616,711 L632,704 L713,622 L719,607 L718,595 L714,585 L656,529 L654,515 L664,489 L668,484 L675,480 L757,479 L769,474 L777,466 L783,452 L783,343 L778,330 L769,321 L761,317 L684,316 L678,314 L669,306 L660,282 L661,270 L720,212 L726,198 L726,186 L720,172 L635,86 L621,80 L605,81 L597,85 L544,138 L538,141 L529,141 L493,126 L488,122 L484,115 L483,27 L478,14 L469,5 L457,0 Z"},
    };
    ehud::data::Json& icons = manifest[std::string("icons")];
    for (const auto& glyph : glyphs) {
        if (!icons.contains(glyph.key)) continue;
        const double scale = 23 / std::max(glyph.width, glyph.height);
        const auto path = design::parseSvgPath(glyph.path).transformed(scale, 0, 0, scale,
            4.5 + (23 - glyph.width * scale) / 2, 4.5 + (23 - glyph.height * scale) / 2);
        ehud::data::Json& node = icons[std::string(glyph.key)][std::string("tree")][std::string("children")];
        ehud::data::Json::Array children = node.array();
        children[0][std::string("shape")][std::string("path")] = path.json();
        node = ehud::data::Json(std::move(children));
    }
}

core::Module settingsModule(SettingsCategory category) {
    switch (category) {
    case SettingsCategory::system: return core::Module::system;
    case SettingsCategory::display: return core::Module::display;
    case SettingsCategory::hotkeys: return core::Module::hotkeys;
    case SettingsCategory::about: return core::Module::about;
    }
    throw std::invalid_argument("Unknown settings category");
}
std::string_view settingsLabel(SettingsCategory category) {
    switch (category) {
    case SettingsCategory::system: return "系统";
    case SettingsCategory::display: return "显示";
    case SettingsCategory::hotkeys: return "快捷键";
    case SettingsCategory::about: return "关于";
    }
    throw std::invalid_argument("Unknown settings category");
}

std::string_view powerActionId(PowerAction action) {
    switch (action) {
    case PowerAction::lock: return "session.lock";
    case PowerAction::sleep: return "power.sleep";
    case PowerAction::shutdown: return "power.shutdown";
    case PowerAction::restart: return "power.restart";
    case PowerAction::signout: return "session.signout";
    }
    throw std::invalid_argument("Unknown power action");
}
bool powerNeedsConfirm(PowerAction action) noexcept {
    return action == PowerAction::shutdown || action == PowerAction::restart || action == PowerAction::signout;
}
std::string_view powerLabel(PowerAction action) {
    switch (action) {
    case PowerAction::lock: return "锁定";
    case PowerAction::sleep: return "睡眠";
    case PowerAction::shutdown: return "关机";
    case PowerAction::restart: return "重启";
    case PowerAction::signout: return "注销";
    }
    throw std::invalid_argument("Unknown power action");
}
std::string_view powerDetail(PowerAction action) {
    switch (action) {
    case PowerAction::lock: return "返回 Windows 锁屏";
    case PowerAction::sleep: return "暂停当前会话";
    case PowerAction::shutdown: return "关闭应用并关闭设备";
    case PowerAction::restart: return "关闭应用并重新启动";
    case PowerAction::signout: return "退出 Windows 会话，请先保存工作";
    }
    throw std::invalid_argument("Unknown power action");
}
double powerSheetHeight(bool touch) noexcept {
    const double row = touch ? powerTouchRowHeight : powerRowHeight;
    return powerRowCount * row + (powerRowCount - 1) * powerRowGap;
}
Box placePowerSheet(Box anchor, Box work, bool touch) {
    return placePowerSheet(anchor, work, powerSheetWidth, powerSheetHeight(touch));
}
Box placePowerSheet(Box anchor, Box work, double width, double height) {
    need(std::isfinite(anchor.x) && std::isfinite(anchor.y) && anchor.width > 0 && anchor.height > 0, "Invalid power anchor");
    need(std::isfinite(work.x) && std::isfinite(work.y) && work.width > 0 && work.height > 0, "Invalid work area");
    need(std::isfinite(width) && std::isfinite(height) && width > 0 && height > 0, "Invalid power sheet size");
    Box sheet;
    sheet.width = width;
    sheet.height = height;
    // Bottom-right touches the red button's top-left with no gap.
    // Flips right when the left edge would leave
    // the work area, then drops below the button when the top would leave it.
    sheet.x = anchor.x - powerSheetGap - sheet.width;
    sheet.y = anchor.y - powerSheetGap - sheet.height;
    if (sheet.x < work.x) sheet.x = anchor.x + anchor.width + powerSheetGap;
    if (sheet.y < work.y) sheet.y = anchor.y + anchor.height + powerSheetGap;
    sheet.x = clampInside(sheet.x, work.x, work.x + work.width - sheet.width);
    sheet.y = clampInside(sheet.y, work.y, work.y + work.height - sheet.height);
    return sheet;
}

void PowerMenu::open() { phase_ = PowerPhase::menu; }
void PowerMenu::dismiss() { phase_ = PowerPhase::closed; }
PowerChoice PowerMenu::choose(PowerAction action, std::string_view requestId, std::uint64_t revision, bool available, std::string_view unavailableReason) {
    need(phase_ == PowerPhase::menu, "Power choice requires the four-row menu");
    need(!requestId.empty(), "Power choice requires a request id");
    if (!available) {
        need(!unavailableReason.empty(), "An unavailable power action needs a reason");
        return {false, true, std::string(unavailableReason), std::nullopt};
    }
    if (powerNeedsConfirm(action)) {
        confirming_ = action;
        phase_ = PowerPhase::confirm;
        return {};
    }
    phase_ = PowerPhase::closed;
    return {true, false, {}, ActionRequest{std::string(requestId), std::string(powerActionId(action)), revision}};
}
PowerChoice PowerMenu::confirm(std::string_view requestId, std::uint64_t revision) {
    need(phase_ == PowerPhase::confirm, "Nothing to confirm");
    need(!requestId.empty(), "Power confirmation requires a request id");
    const auto action = confirming_;
    phase_ = PowerPhase::closed;
    return {true, false, {}, ActionRequest{std::string(requestId), std::string(powerActionId(action)), revision}};
}
void PowerMenu::cancelConfirm() {
    need(phase_ == PowerPhase::confirm, "Nothing to cancel");
    phase_ = PowerPhase::menu;
}

namespace {
std::string trimTaskTitle(std::string title) {
    while (!title.empty() && (title.back() == ' ' || title.back() == '\t' || title.back() == '\n' || title.back() == '\r')) title.pop_back();
    std::size_t start = 0;
    while (start < title.size() && (title[start] == ' ' || title[start] == '\t' || title[start] == '\n' || title[start] == '\r')) ++start;
    title.erase(0, start);
    return title;
}
}

TaskMutation TaskList::add(std::string title, std::uint64_t expectedRevision, std::optional<std::int64_t> remindAt, TaskPriority priority, std::string note) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    title = trimTaskTitle(std::move(title));
    note = trimTaskTitle(std::move(note));
    if (title.empty() || title.size() > 160 || note.size() > 400) return {false, revision_, "invalidInput"};
    items_.push_back(TaskItem{std::to_string(nextId_++), std::move(title), false, remindAt, false, priority, std::move(note)});
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::rename(std::string_view id, std::string title, std::uint64_t expectedRevision) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    title = trimTaskTitle(std::move(title));
    if (title.empty() || title.size() > 160) return {false, revision_, "invalidInput"};
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
    if (found == items_.end()) return {false, revision_, "notFound"};
    if (found->title == title) return {true, revision_, {}};
    found->title = std::move(title);
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::update(std::string_view id, std::string title, std::string note,
    std::optional<std::int64_t> remindAt, TaskPriority priority, std::uint64_t expectedRevision) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    title = trimTaskTitle(std::move(title));
    note = trimTaskTitle(std::move(note));
    if (title.empty() || title.size() > 160 || note.size() > 400) return {false, revision_, "invalidInput"};
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
    if (found == items_.end()) return {false, revision_, "notFound"};
    const bool remindChanged = found->remindAt != remindAt;
    if (found->title == title && found->note == note && !remindChanged && found->priority == priority) {
        return {true, revision_, {}};
    }
    found->title = std::move(title);
    found->note = std::move(note);
    if (remindChanged) {
        found->remindAt = remindAt;
        found->reminded = false;
    }
    found->priority = priority;
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::toggle(std::string_view id, bool done, std::uint64_t expectedRevision) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
    if (found == items_.end()) return {false, revision_, "notFound"};
    if (found->done == done) return {true, revision_, {}};
    found->done = done;
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::setPriority(std::string_view id, TaskPriority priority, std::uint64_t expectedRevision) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
    if (found == items_.end()) return {false, revision_, "notFound"};
    if (found->priority == priority) return {true, revision_, {}};
    found->priority = priority;
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::mutate(std::uint64_t expectedRevision, const std::function<bool()>& change) {
    if (expectedRevision != revision_) return {false, revision_, "staleRevision"};
    if (!change()) return {false, revision_, "notFound"};
    ++revision_;
    if (onChanged) onChanged();
    return {true, revision_, {}};
}
TaskMutation TaskList::remove(std::string_view id, std::uint64_t expectedRevision) {
    return mutate(expectedRevision, [&] {
        const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
        if (found == items_.end()) return false;
        items_.erase(found);
        return true;
    });
}
TaskMutation TaskList::clearCompleted(std::uint64_t expectedRevision) {
    return mutate(expectedRevision, [&] {
        const auto before = items_.size();
        items_.erase(std::remove_if(items_.begin(), items_.end(), [](const TaskItem& item) { return item.done; }), items_.end());
        return items_.size() != before;
    });
}
TaskMutation TaskList::setReminder(std::string_view id, std::optional<std::int64_t> remindAt, std::uint64_t expectedRevision) {
    return mutate(expectedRevision, [&] {
        const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
        if (found == items_.end()) return false;
        found->remindAt = remindAt;
        found->reminded = false;
        return true;
    });
}
TaskMutation TaskList::markReminded(std::string_view id, std::uint64_t expectedRevision) {
    return mutate(expectedRevision, [&] {
        const auto found = std::find_if(items_.begin(), items_.end(), [&](const TaskItem& item) { return item.id == id; });
        if (found == items_.end()) return false;
        found->reminded = true;
        return true;
    });
}
std::optional<std::int64_t> TaskList::nextRemindAt() const noexcept {
    std::optional<std::int64_t> earliest;
    for (const auto& item : items_) {
        if (!item.remindAt || item.done || item.reminded) continue;
        if (!earliest || *item.remindAt < *earliest) earliest = item.remindAt;
    }
    return earliest;
}
ehud::data::Json TaskList::save() const {
    ehud::data::Json::Array rows;
    for (const auto& item : items_) {
        ehud::data::Json::Object row;
        row["id"] = item.id;
        row["title"] = item.title;
        row["done"] = item.done;
        row["remindAt"] = item.remindAt ? ehud::data::Json(*item.remindAt) : ehud::data::Json(nullptr);
        row["reminded"] = item.reminded;
        row["priority"] = static_cast<std::int64_t>(item.priority);
        if (!item.note.empty()) row["note"] = item.note;
        rows.push_back(ehud::data::Json(std::move(row)));
    }
    ehud::data::Json::Object root;
    root["schema"] = 1;
    root["nextId"] = static_cast<std::int64_t>(nextId_);
    root["items"] = ehud::data::Json(std::move(rows));
    return ehud::data::Json(std::move(root));
}
void TaskList::load(const ehud::data::Json& json) {
    items_.clear();
    nextId_ = 1;
    if (json.contains("nextId") && json["nextId"].isNumber()) nextId_ = static_cast<std::uint64_t>(json["nextId"].integer());
    if (json.contains("items") && json["items"].isArray()) {
        for (const auto& row : json["items"].array()) {
            if (!row.isObject() || !row["id"].isString() || !row["title"].isString()) continue;
            TaskItem item;
            item.id = row["id"].string();
            item.title = row["title"].string();
            item.done = row["done"].isBool() && row["done"].boolean();
            if (row["remindAt"].isNumber()) item.remindAt = row["remindAt"].integer();
            item.reminded = row["reminded"].isBool() && row["reminded"].boolean();
            if (row.contains("priority") && row["priority"].isNumber()) {
                const auto p = row["priority"].integer();
                if (p >= 0 && p <= 2) item.priority = static_cast<TaskPriority>(p);
            }
            if (row.contains("note") && row["note"].isString()) item.note = row["note"].string();
            items_.push_back(std::move(item));
        }
    }
    ++revision_;
    if (onChanged) onChanged();
}

std::optional<std::int64_t> parseReminderClock(std::string_view hhmm, std::int64_t nowUnix) {
    auto trimView = [](std::string_view v) {
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.remove_prefix(1);
        while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.remove_suffix(1);
        return v;
    };
    hhmm = trimView(hhmm);
    if (hhmm.empty()) return std::nullopt;
    // Relative shorthand: "+15m", "15m", "+1h", "2h".
    const char unit = hhmm.back();
    if (unit == 'm' || unit == 'M' || unit == 'h' || unit == 'H') {
        auto num = hhmm.substr(0, hhmm.size() - 1);
        if (!num.empty() && num.front() == '+') num.remove_prefix(1);
        if (num.empty() || num.size() > 4) return std::nullopt;
        std::int64_t amount = 0;
        for (const char c : num) {
            if (c < '0' || c > '9') return std::nullopt;
            amount = amount * 10 + (c - '0');
        }
        const bool isHours = (unit == 'h' || unit == 'H');
        if (amount <= 0 || (isHours ? amount > 24 : amount > 1440)) return std::nullopt;
        return nowUnix + amount * (isHours ? 3600 : 60);
    }

    auto parseDigits = [](std::string_view part, std::size_t maxLen) -> std::optional<int> {
        if (part.empty() || part.size() > maxLen) return std::nullopt;
        int value = 0;
        for (const char c : part) { if (c < '0' || c > '9') return std::nullopt; value = value * 10 + (c - '0'); }
        return value;
    };
    auto parseHM = [&](std::string_view clockPart) -> std::optional<std::pair<int, int>> {
        const auto colon = clockPart.find(':');
        if (colon == std::string_view::npos || colon == 0 || colon + 1 >= clockPart.size()) return std::nullopt;
        const auto hour = parseDigits(clockPart.substr(0, colon), 2);
        const auto minute = parseDigits(clockPart.substr(colon + 1), 2);
        if (!hour || !minute || *hour > 23 || *minute > 59) return std::nullopt;
        return std::pair{*hour, *minute};
    };

    std::time_t now = static_cast<std::time_t>(nowUnix);
    std::tm local{};
#if defined(_WIN32)
    if (localtime_s(&local, &now) != 0) return std::nullopt;
#else
    if (!localtime_r(&now, &local)) return std::nullopt;
#endif

    // Check for "明天 HH:MM" / "tomorrow HH:MM" / "MM-DD HH:MM" / "YYYY-MM-DD HH:MM".
    const auto space = hhmm.find(' ');
    if (space != std::string_view::npos) {
        const auto datePart = trimView(hhmm.substr(0, space));
        const auto timePart = trimView(hhmm.substr(space + 1));
        const auto hm = parseHM(timePart);
        if (!hm) return std::nullopt;
        if (datePart == "明天" || datePart == "明日" || datePart == "tomorrow" || datePart == "내일") {
            local.tm_mday += 1;
            local.tm_hour = hm->first; local.tm_min = hm->second; local.tm_sec = 0;
            const std::time_t at = std::mktime(&local);
            return at == static_cast<std::time_t>(-1) ? std::nullopt : std::optional<std::int64_t>(static_cast<std::int64_t>(at));
        }
        const auto d1 = datePart.find('-');
        if (d1 == std::string_view::npos) return std::nullopt;
        const auto d2 = datePart.find('-', d1 + 1);
        int year = local.tm_year + 1900;
        std::optional<int> month, day;
        if (d2 != std::string_view::npos) {
            const auto y = parseDigits(datePart.substr(0, d1), 4);
            if (!y || *y < 2000 || *y > 2100) return std::nullopt;
            year = *y;
            month = parseDigits(datePart.substr(d1 + 1, d2 - d1 - 1), 2);
            day = parseDigits(datePart.substr(d2 + 1), 2);
        } else {
            month = parseDigits(datePart.substr(0, d1), 2);
            day = parseDigits(datePart.substr(d1 + 1), 2);
        }
        if (!month || !day || *month < 1 || *month > 12 || *day < 1 || *day > 31) return std::nullopt;
        local.tm_year = year - 1900;
        local.tm_mon = *month - 1;
        local.tm_mday = *day;
        local.tm_hour = hm->first;
        local.tm_min = hm->second;
        local.tm_sec = 0;
        std::time_t at = std::mktime(&local);
        if (at == static_cast<std::time_t>(-1)) return std::nullopt;
        if (d2 == std::string_view::npos && static_cast<std::int64_t>(at) <= nowUnix) {
            local.tm_year += 1;
            at = std::mktime(&local);
            if (at == static_cast<std::time_t>(-1)) return std::nullopt;
        }
        return static_cast<std::int64_t>(at);
    }

    const auto hm = parseHM(hhmm);
    if (!hm) return std::nullopt;
    local.tm_hour = hm->first; local.tm_min = hm->second; local.tm_sec = 0;
    std::time_t at = std::mktime(&local);
    if (at == static_cast<std::time_t>(-1)) return std::nullopt;
    auto result = static_cast<std::int64_t>(at);
    if (result <= nowUnix) result += 86400;
    return result;
}
std::string formatReminderClock(std::int64_t unixSeconds) {
    std::time_t at = static_cast<std::time_t>(unixSeconds);
    std::tm local{};
#if defined(_WIN32)
    if (localtime_s(&local, &at) != 0) return {};
#else
    if (!localtime_r(&at, &local)) return {};
#endif
    char buffer[6];
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d", local.tm_hour, local.tm_min);
    return buffer;
}
std::string formatReminderDisplay(std::int64_t unixSeconds, std::int64_t nowUnix) {
    std::time_t at = static_cast<std::time_t>(unixSeconds);
    std::time_t now = static_cast<std::time_t>(nowUnix);
    std::tm localAt{}, localNow{};
#if defined(_WIN32)
    if (localtime_s(&localAt, &at) != 0 || localtime_s(&localNow, &now) != 0) return formatReminderClock(unixSeconds);
#else
    if (!localtime_r(&at, &localAt) || !localtime_r(&now, &localNow)) return formatReminderClock(unixSeconds);
#endif
    if (localAt.tm_year == localNow.tm_year && localAt.tm_yday == localNow.tm_yday) {
        return formatReminderClock(unixSeconds);
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d-%02d %02d:%02d",
        localAt.tm_mon + 1, localAt.tm_mday, localAt.tm_hour, localAt.tm_min);
    return buffer;
}

} // namespace endfield::modules::startmenu
