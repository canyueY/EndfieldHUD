#include "modules/start_tasks_canvas.hpp"
#include "tests/hud_design_oracle.hpp"
#include "tests/start_text_editor_host.hpp"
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
bool hasSuffix(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}
d::Control* findControl(d::Canvas& canvas, std::string_view suffix) {
    for (auto* control : canvas.page().controls()) if (hasSuffix(control->id(), suffix)) return control;
    return nullptr;
}
void tasks() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    endfield::tests::StartTextHost editor;context.setEditorHost(&editor);
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::TaskList list;
    s::StartTasksCanvas canvas(context, list);
    canvas.show(1);
    canvas.setActive(true, 1);
    check(canvas.header().titleTexts().first == "待办", "Tasks uses the module title");
    check(findControl(canvas, "tasks.empty") != nullptr, "An empty list explains that there is nothing to do");
    auto* field = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.entry"));
    check(field != nullptr, "Tasks has an entry field");
    field->activate();check(editor.active==field&&canvas.editingField()==field,"Task title attaches the native editor");
    editor.value="买牛奶";field->editorChanged(editor.value);
    d::KeyInput enter;enter.virtualKey=d::key::enter;
    editor.marked=true;check(!field->handleEditingKey(enter)&&list.items().empty(),"IME composition Return does not submit a task prematurely");editor.marked=false;
    auto* reminder=dynamic_cast<d::TextField*>(findControl(canvas,"tasks.remind"));reminder->activate();
    check(!field->editing()&&editor.active==reminder&&canvas.editingField()==reminder,"Switching to reminder commits the title and transfers native focus");
    check(reminder->handleEditingKey(enter),"Return from the reminder editor submits the draft");
    check(list.items().size() == 1 && list.items()[0].title == "买牛奶", "Return adds the trimmed draft");
    check(findControl(canvas, "tasks.empty") == nullptr, "The empty row leaves once a task exists");
    auto* toggle = dynamic_cast<d::Toggle*>(findControl(canvas, "tasks.done." + list.items()[0].id));
    check(toggle != nullptr && !toggle->isOn(), "A new task is not done");
    toggle->activate();
    check(list.items()[0].done, "The row toggle commits done at the current revision");
    auto* add = findControl(canvas, "tasks.add");
    check(add != nullptr, "Tasks has an add button");
    check(add->layer().parent() != nullptr, "The add button layer is attached to the page");
    const auto id = list.items()[0].id;
    auto* time = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.time." + id));
    check(time != nullptr, "Each row edits its reminder time inline");
    time->activate();check(editor.active==time&&canvas.editingField()==time,"Inline task reminder attaches the native editor");
    editor.value="21:30";time->editorChanged(editor.value);time->endEditing(true);
    check(list.items()[0].remindAt.has_value(), "A valid HH:MM commit sets the reminder");
    time = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.time." + id));
    check(time && time->text() == s::formatReminderClock(*list.items()[0].remindAt), "The rebuilt row field shows the saved reminder");
    time->onCommit("99:99");
    check(list.items()[0].remindAt.has_value(), "An invalid clock keeps the previous reminder");
    time->onCommit("");
    check(!list.items()[0].remindAt.has_value(), "An empty commit clears the reminder");
    auto* remove = findControl(canvas, "tasks.delete." + id);
    check(remove != nullptr, "Each row has a delete button");
    remove->activate();
    check(list.items().empty(), "The row delete button removes the task");

    // Relative & date-time reminder parsing (+15m / 1h / MM-DD HH:MM / 明天 HH:MM).
    const auto rel15 = s::parseReminderClock("+15m", 10000);
    const auto rel1h = s::parseReminderClock("1h", 10000);
    const auto dateClock = s::parseReminderClock("2026-12-25 09:30", 1700000000);
    const auto tmrClock = s::parseReminderClock("明天 09:00", 1700000000);
    check(rel15 && *rel15 == 10000 + 900, "parseReminderClock parses +15m");
    check(rel1h && *rel1h == 10000 + 3600, "parseReminderClock parses 1h");
    check(dateClock.has_value() && s::formatReminderClock(*dateClock) == "09:30", "parseReminderClock parses YYYY-MM-DD HH:MM");
    check(tmrClock.has_value() && s::formatReminderClock(*tmrClock) == "09:00", "parseReminderClock parses 明天 HH:MM");

    // Draft priority, expanded inline edit (title + note + time + auto-focus + Win Cal sync), filter tabs, clear completed, and persistence.
    std::string syncedTitle;
    bool openedWinCal = false;
    canvas.onSyncWindowsCalendar = [&](const s::TaskItem& t) { syncedTitle = t.title; };
    canvas.onOpenWindowsCalendar = [&] { openedWinCal = true; };
    auto* draftPrio = findControl(canvas, "tasks.priority.draft");
    check(draftPrio != nullptr, "Draft priority toggle exists");
    draftPrio->activate(); // normal -> high
    field = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.entry"));
    field->activate();
    editor.value = "提交周报";
    field->editorChanged(editor.value);
    field->onReturn();
    check(list.items().size() == 1 && list.items()[0].priority == s::TaskPriority::high, "New task inherits high priority");

    const auto highId = list.items()[0].id;
    auto* editBtn = findControl(canvas, "tasks.edit." + highId);
    check(editBtn != nullptr, "Task row exposes inline edit button");
    editBtn->activate();
    auto* editTitle = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.editTitle." + highId));
    auto* editNote = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.editNote." + highId));
    auto* editTime = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.editTime." + highId));
    check(editTitle != nullptr && editNote != nullptr && editTime != nullptr, "Clicking edit opens expanded inline editor");
    check(editor.active == editTitle, "Expanding inline editor auto-focuses the title field");
    editor.value = "提交终末地周报";
    editTitle->editorChanged(editor.value);
    editNote->activate();
    editor.value = "附带进度截图";
    editNote->editorChanged(editor.value);
    editTime->activate();
    editor.value = "+30m";
    editTime->editorChanged(editor.value);
    auto* syncCalBtn = findControl(canvas, "tasks.syncCal." + highId);
    check(syncCalBtn != nullptr, "Expanded editor exposes Sync to Windows Calendar button");
    syncCalBtn->activate();
    check(list.items()[0].title == "提交终末地周报" && list.items()[0].note == "附带进度截图" && list.items()[0].remindAt.has_value(),
        "Expanded inline editor commits title, note, and reminder atomically");
    check(syncedTitle == "提交终末地周报", "Sync Win Cal exports the saved task");
    auto* winCalHeader = findControl(canvas, "tasks.goto.winCalendar");
    check(winCalHeader != nullptr, "Header exposes Win Calendar shortcut");
    winCalHeader->activate();
    check(openedWinCal, "Win Calendar header button invokes Windows Calendar");

    // Add a second normal task and mark first done, then test filters & Clear Done.
    list.add("整理桌面", list.revision(), std::nullopt, s::TaskPriority::normal, "清理临时文件");
    list.toggle(highId, true, list.revision());
    canvas.rerender();
    findControl(canvas, "tasks.filter.active")->activate();
    check(findControl(canvas, "tasks.row." + highId) == nullptr, "Active filter hides completed task");
    findControl(canvas, "tasks.filter.done")->activate();
    check(findControl(canvas, "tasks.row." + highId) != nullptr, "Done filter shows completed task");
    auto* clearDone = findControl(canvas, "tasks.clearDone");
    check(clearDone != nullptr, "Clear done button appears when completed tasks exist");
    clearDone->activate();
    check(list.items().size() == 1 && !list.items()[0].done, "Clear done removes only completed tasks");

    // Save/load preserves priority and note.
    const auto saved = list.save();
    s::TaskList restored;
    restored.load(saved);
    check(restored.items().size() == 1 && restored.items()[0].priority == s::TaskPriority::normal && restored.items()[0].note == "清理临时文件",
        "TaskList save/load preserves priority and note");

    // Quick reminder preset pill + Calendar / Notes quick jump buttons.
    std::optional<endfield::core::Module> jumped;
    canvas.onNavigateModule = [&](endfield::core::Module m) { jumped = m; };
    canvas.rerender();
    auto* toCal = findControl(canvas, "tasks.goto.calendar");
    auto* toNotes = findControl(canvas, "tasks.goto.notes");
    check(toCal != nullptr && toNotes != nullptr, "Tasks header exposes Calendar and Notes module links");
    toCal->activate();
    check(jumped == endfield::core::Module::calendar, "Calendar button jumps to the right-side Calendar module");
    toNotes->activate();
    check(jumped == endfield::core::Module::notes, "Notes button jumps to the right-side Notes module");
    auto* preset0 = findControl(canvas, "tasks.preset.0");
    check(preset0 != nullptr, "Quick reminder preset pills exist");
    preset0->activate();
    auto* draftRemind = dynamic_cast<d::TextField*>(findControl(canvas, "tasks.remind"));
    check(draftRemind && draftRemind->text() == "+15m", "Clicking +15m preset fills the reminder field");

    // Japanese, Korean & English localization sync.
    appearance.language = endfield::core::Language::japanese;
    context.apply(appearance, 2);
    canvas.rerender();
    check(canvas.header().titleTexts().first == "タスク", "Tasks header localizes to Japanese");
    appearance.language = endfield::core::Language::korean;
    context.apply(appearance, 3);
    canvas.rerender();
    check(canvas.header().titleTexts().first == "할 일", "Tasks header localizes to Korean");
    appearance.language = endfield::core::Language::english;
    context.apply(appearance, 4);
    canvas.rerender();
    check(canvas.header().titleTexts().first == "Tasks", "Tasks header localizes to English");
}
} // namespace

int main() {
    try {
        tasks();
        std::cout << "PASS " << checks << " start tasks canvas checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
