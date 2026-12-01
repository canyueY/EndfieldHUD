#include "modules/start_tasks_canvas.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <vector>

namespace endfield::modules::startmenu {
namespace d = design;
namespace {

std::string sub(std::string_view base, std::string_view name) {
    std::string out(base);
    out += '.';
    out += name;
    return out;
}

TaskPriority nextPriority(TaskPriority p) noexcept {
    switch (p) {
    case TaskPriority::normal: return TaskPriority::high;
    case TaskPriority::high: return TaskPriority::low;
    case TaskPriority::low: return TaskPriority::normal;
    }
    return TaskPriority::normal;
}

std::string priorityLabel(TaskPriority p, core::Language lang) {
    switch (p) {
    case TaskPriority::high: return startMenuText(lang, "HIGH", "高", "高", "높음");
    case TaskPriority::normal: return startMenuText(lang, "MID", "中", "中", "보통");
    case TaskPriority::low: return startMenuText(lang, "LOW", "低", "低", "낮음");
    }
    return startMenuText(lang, "MID", "中", "中", "보통");
}

// Compact Endfield-styled chamfered pill for filter tabs, priority badges, presets, and actions.
class TaskPill final : public d::Control {
public:
    enum class Style { filter, priorityHigh, priorityNormal, priorityLow, preset, primary, danger };
    TaskPill(d::Builder& b, std::string id, std::string label, double width, double height, Style style, bool selected = false)
        : Control(b.env, id, label, b.layer(id)), style_(style), selected_(selected) {
        const d::Rect bounds{0, 0, width, height};
        layer().setBounds({width, height});
        layer().setAnimatable();
        plate_ = &b.layer(sub(id, "plate"));
        plate_->setFrame(bounds);
        plate_->setAnimatable();
        text_ = &d::makeText(b, sub(id, "text"), label,
            d::TextStyle{style == Style::preset ? 7.5 : 8.0, d::FontWeight::bold, d::rgb(0xC8C8BE), 1.0, .03, true},
            {0, (height - 10) / 2, width, 10}, d::TextAlignment::center);
        text_->setAnimatable();
        layer().add(*plate_);
        layer().add(*text_);
        setTarget(bounds, d::chamfer(bounds, 4.0), false);
        refreshVisual();
    }
    void hoverChanged() override {
        d::applyHoverMotion(*this, 1, 1, .97, nullptr);
        refreshVisual();
    }
    void pressChanged() override { d::applyHoverMotion(*this, 1, 1, .97, nullptr); }
private:
    void refreshVisual() {
        const d::Rect bounds = d::localBounds(layer());
        const auto shapePath = d::chamfer(bounds, 4.0);
        const bool hov = hovered() && enabled();
        d::Color fill = d::rgb(0x21211E);
        d::Color border = d::rgb(0x4C4B44);
        d::Color ink = d::rgb(0xAAA99D);
        if (style_ == Style::primary) {
            fill = hov ? palette().yellowLow() : palette().yellow();
            border = palette().yellow();
            ink = d::fixed::nearBlack;
        } else if (style_ == Style::filter || style_ == Style::preset) {
            if (selected_) { fill = palette().yellow(); border = palette().yellow(); ink = d::fixed::nearBlack; }
            else if (hov) { fill = d::rgb(0x32322D); border = palette().yellowLow(); ink = d::rgb(0xF0F0E8); }
            else if (style_ == Style::preset) { fill = d::rgb(0x1C1C19); border = d::rgb(0x3E3E38); ink = d::rgb(0x9A998D); }
        } else if (style_ == Style::priorityHigh) {
            fill = hov ? palette().yellow() : d::rgb(0x3A3214);
            border = palette().yellow();
            ink = hov ? d::fixed::nearBlack : palette().yellow();
        } else if (style_ == Style::priorityLow) {
            fill = hov ? d::rgb(0x2E2E2A) : d::rgb(0x1C1C19);
            border = hov ? d::rgb(0x78776D) : d::rgb(0x3E3E38);
            ink = hov ? d::rgb(0xD8D8CE) : d::rgb(0x7A7970);
        } else if (style_ == Style::danger) {
            fill = hov ? d::rgb(0x4A2220) : d::rgb(0x261B1A);
            border = hov ? d::rgb(0xE05A50) : d::rgb(0x6E3C38);
            ink = hov ? d::rgb(0xFFE0DD) : d::rgb(0xD4938E);
        } else {
            fill = hov ? d::rgb(0x32322D) : d::rgb(0x232320);
            border = hov ? palette().yellowLow() : d::rgb(0x5A5951);
            ink = hov ? d::rgb(0xF0F0E8) : d::rgb(0xC8C8BE);
        }
        plate_->setContent(d::shape(plate_->id(), bounds, shapePath, fill, border, d::StrokeStyle{1.0}));
        d::motion::animateTint(*text_, ink, d::duration::hover, clock(), d::easing::ease);
    }
    Style style_;
    bool selected_{};
    d::Layer* plate_{};
    d::Layer* text_{};
};

TaskPill::Style priorityStyle(TaskPriority p) noexcept {
    switch (p) {
    case TaskPriority::high: return TaskPill::Style::priorityHigh;
    case TaskPriority::low: return TaskPill::Style::priorityLow;
    case TaskPriority::normal: return TaskPill::Style::priorityNormal;
    }
    return TaskPill::Style::priorityNormal;
}

} // namespace

StartTasksCanvas::StartTasksCanvas(d::Context& context, TaskList& list)
    : Canvas(core::Module::hotkeys, context), list_(&list) {}

void StartTasksCanvas::didInstall(d::Page&) {
    refreshTextFieldProjection();
    if (pendingFocusEdit_ && editTitleField_) {
        pendingFocusEdit_ = false;
        editTitleField_->beginEditing();
    }
}

void StartTasksCanvas::didActivate() {
    if (editingTaskId_.empty() && entryField_ && !entryField_->editing()) entryField_->beginEditing();
}

void StartTasksCanvas::willLeave() {
    entryField_ = nullptr;
    editTitleField_ = nullptr;
}

void StartTasksCanvas::resetSession() {
    draft_.clear();
    draftRemind_.clear();
    draftPriority_ = TaskPriority::normal;
    filter_ = 0;
    cancelEdit();
    Canvas::resetSession();
}

bool StartTasksCanvas::interceptKey(const d::KeyInput& k) {
    if (k.control && (k.character == U'n' || k.character == U'N') && entryField_) {
        entryField_->beginEditing();
        return true;
    }
    return false;
}

void StartTasksCanvas::beginEdit(const TaskItem& item) {
    const auto nowUnix = static_cast<std::int64_t>(std::time(nullptr));
    editingTaskId_ = item.id;
    editingTitleDraft_ = item.title;
    editingNoteDraft_ = item.note;
    editingTimeDraft_ = item.remindAt ? formatReminderDisplay(*item.remindAt, nowUnix) : std::string();
    editingPriorityDraft_ = item.priority;
    pendingFocusEdit_ = true;
    rerender();
}

void StartTasksCanvas::cancelEdit() {
    editingTaskId_.clear();
    editingTitleDraft_.clear();
    editingNoteDraft_.clear();
    editingTimeDraft_.clear();
    editingPriorityDraft_ = TaskPriority::normal;
    pendingFocusEdit_ = false;
}

void StartTasksCanvas::addDraft() {
    const auto lang = env().language;
    std::optional<std::int64_t> remindAt;
    if (!draftRemind_.empty()) {
        remindAt = parseReminderClock(draftRemind_, static_cast<std::int64_t>(std::time(nullptr)));
        if (!remindAt) {
            toast(d::Icon::warn,
                startMenuText(lang, "Use HH:MM, MM-DD HH:MM, or +15m", "时间格式：HH:MM / MM-DD HH:MM / +15m", "HH:MM / MM-DD HH:MM / +15m 形式で入力", "HH:MM / MM-DD HH:MM / +15m 형식으로 입력"),
                "");
            return;
        }
    }
    const auto mutation = list_->add(draft_, list_->revision(), remindAt, draftPriority_);
    if (!mutation.applied) {
        toast(d::Icon::warn,
            startMenuText(lang, "Enter a task", "请输入待办事项", "タスクを入力してください", "할 일을 입력하세요"),
            "");
        return;
    }
    draft_.clear();
    draftRemind_.clear();
    draftPriority_ = TaskPriority::normal;
    if (filter_ == 2) filter_ = 0;
    rerender();
}

void StartTasksCanvas::commitEdit(const std::string& id) {
    const auto lang = env().language;
    std::optional<std::int64_t> remindAt;
    if (!editingTimeDraft_.empty()) {
        remindAt = parseReminderClock(editingTimeDraft_, static_cast<std::int64_t>(std::time(nullptr)));
        if (!remindAt) {
            toast(d::Icon::warn,
                startMenuText(lang, "Use HH:MM, MM-DD HH:MM, or +15m", "时间格式：HH:MM / MM-DD HH:MM / +15m", "HH:MM / MM-DD HH:MM / +15m 形式で入力", "HH:MM / MM-DD HH:MM / +15m 형식으로 입력"),
                "");
            return;
        }
    }
    const auto mutation = list_->update(id, editingTitleDraft_, editingNoteDraft_, remindAt, editingPriorityDraft_, list_->revision());
    if (!mutation.applied) {
        toast(d::Icon::warn,
            startMenuText(lang, "Task title cannot be empty", "待办标题不能为空", "タスク名は空にできません", "할 일 제목은 비워 둘 수 없습니다"),
            "");
        return;
    }
    cancelEdit();
    rerender();
}

void StartTasksCanvas::buildPage(d::Page& page) {
    entryField_ = nullptr;
    editTitleField_ = nullptr;
    const auto lang = env().language;
    const auto nowUnix = static_cast<std::int64_t>(std::time(nullptr));
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return startMenuText(lang, en, zh, ja, ko);
    };

    const auto& allItems = list_->items();
    std::size_t activeCount = 0;
    std::size_t doneCount = 0;
    for (const auto& item : allItems) {
        if (item.done) ++doneCount;
        else ++activeCount;
    }
    const std::string counter = allItems.empty()
        ? "0"
        : (std::to_string(activeCount) + "/" + std::to_string(allItems.size()));

    // Header actions: Windows native Calendar + HUD Calendar + HUD Notes.
    std::vector<d::Control*> headerActions;
    if (onOpenWindowsCalendar) {
        auto& toWinCal = page.make<d::Button>("tasks.goto.winCalendar", tr("Win Calendar", "Win 日历", "Win カレンダー", "Win 캘린더"),
            d::Icon::ext, d::Button::Kind::secondary, d::Button::Height::compact);
        toWinCal.place({0, 0});
        toWinCal.onActivate = [this] { if (onOpenWindowsCalendar) onOpenWindowsCalendar(); };
        page.add(toWinCal);
        headerActions.push_back(&toWinCal);
    }
    if (onNavigateModule) {
        auto& toCalendar = page.make<d::Button>("tasks.goto.calendar", tr("Calendar", "日历", "カレンダー", "캘린더"),
            d::Icon::timer, d::Button::Kind::secondary, d::Button::Height::compact);
        toCalendar.place({0, 0});
        toCalendar.onActivate = [this] { if (onNavigateModule) onNavigateModule(core::Module::calendar); };
        page.add(toCalendar);
        headerActions.push_back(&toCalendar);

        auto& toNotes = page.make<d::Button>("tasks.goto.notes", tr("Notes", "便笺", "メモ", "메모"),
            d::Icon::text, d::Button::Kind::secondary, d::Button::Height::compact);
        toNotes.place({0, 0});
        toNotes.onActivate = [this] { if (onNavigateModule) onNavigateModule(core::Module::notes); };
        page.add(toNotes);
        headerActions.push_back(&toNotes);
    }

    const std::string tasksTitle = tr("Tasks", "待办", "タスク", "할 일");
    header().configure({tasksTitle}, "TASKS", d::ModuleTitle{"Tasks", "待办", tasksTitle}, counter, false, std::move(headerActions));

    auto& backdrop = page.makeLayer("tasks.backdrop");
    backdrop.setFrame(d::metric::box);
    d::setBackground(backdrop, centerPanelDarkBackdrop);
    page.layer().add(backdrop);

    // Row 1: Task entry field + priority toggle + reminder field + Add button.
    constexpr double entryHeight = 36;
    const double bodyTop = d::metric::headerHeight + 8;
    d::TextFieldOptions titleOptions;
    titleOptions.maximumLength = 160;
    titleOptions.focusBar = false;
    auto& field = page.make<d::TextField>("tasks.entry", tr("New task", "待办事项", "新しいタスク", "새 할 일"), draft_,
        tr("Add a task... (Ctrl+N)", "添加待办事项... (Ctrl+N)", "タスクを追加... (Ctrl+N)", "할 일 추가... (Ctrl+N)"),
        d::Size{334, entryHeight}, titleOptions);
    field.layer().setOrigin({0, bodyTop});
    page.layer().add(field.layer());
    page.add(field);
    registerField(field);
    entryField_ = &field;
    page.stagger(field.layer());
    field.onChange = [this](const std::string& value) { draft_ = value; };
    field.onCommit = [this](const std::string& value) { draft_ = value; };
    field.onReturn = [this] { addDraft(); };

    auto& draftPrio = page.make<TaskPill>("tasks.priority.draft", priorityLabel(draftPriority_, lang), 44, entryHeight, priorityStyle(draftPriority_));
    draftPrio.layer().setOrigin({340, bodyTop});
    page.layer().add(draftPrio.layer());
    page.add(draftPrio);
    page.stagger(draftPrio.layer());
    draftPrio.onActivate = [this] {
        draftPriority_ = nextPriority(draftPriority_);
        rerender();
    };

    d::TextFieldOptions draftTimeOptions;
    draftTimeOptions.maximumLength = 16;
    draftTimeOptions.focusBar = false;
    auto& draftTime = page.make<d::TextField>("tasks.remind", tr("Reminder time", "提醒时间", "リマインダー時刻", "알림 시간"), draftRemind_,
        "MM-DD HH:MM", d::Size{110, entryHeight}, draftTimeOptions);
    draftTime.layer().setOrigin({390, bodyTop});
    page.layer().add(draftTime.layer());
    page.add(draftTime);
    registerField(draftTime);
    page.stagger(draftTime.layer());
    draftTime.onChange = [this](const std::string& value) { draftRemind_ = value; };
    draftTime.onCommit = [this](const std::string& value) { draftRemind_ = value; };
    draftTime.onReturn = [this] { addDraft(); };

    auto& add = page.make<d::Button>("tasks.add", tr("Add", "添加", "追加", "추가"), std::nullopt, d::Button::Kind::primary, d::Button::Height::regular);
    add.place({d::metric::boxWidth - 84, bodyTop + 2});
    page.layer().add(add.layer());
    page.add(add);
    page.stagger(add.layer());
    add.onActivate = [this] { addDraft(); };

    // Row 2: Filter tabs (All / Active / Done) + One-click reminder presets + Clear Completed.
    const double filterTop = bodyTop + entryHeight + 8;
    const std::array<std::string, 3> filterLabels{
        tr("All", "全部", "すべて", "전체") + " (" + std::to_string(allItems.size()) + ")",
        tr("Active", "待完成", "未完了", "진행 중") + " (" + std::to_string(activeCount) + ")",
        tr("Done", "已完成", "完了", "완료") + " (" + std::to_string(doneCount) + ")",
    };
    const char* filterIds[3] = {"tasks.filter.all", "tasks.filter.active", "tasks.filter.done"};
    double fx = 0;
    for (int i = 0; i < 3; ++i) {
        const double fw = lang == core::Language::english ? 80.0 : 86.0;
        auto& tab = page.make<TaskPill>(filterIds[i], filterLabels[i], fw, 22, TaskPill::Style::filter, filter_ == i);
        tab.layer().setOrigin({fx, filterTop});
        page.layer().add(tab.layer());
        page.add(tab);
        tab.onActivate = [this, i] {
            if (filter_ == i) return;
            filter_ = i;
            rerender();
        };
        fx += fw + 5;
    }

    constexpr std::array<const char*, 4> kPresets{"+15m", "+30m", "+1h", "20:00"};
    double px = fx + 6;
    for (std::size_t i = 0; i < kPresets.size(); ++i) {
        const std::string preset = kPresets[i];
        const double pw = preset.size() >= 5 ? 44.0 : 38.0;
        if (doneCount > 0 && px + pw > d::metric::boxWidth - 102) break;
        const bool activePreset = draftRemind_ == preset;
        auto& pill = page.make<TaskPill>("tasks.preset." + std::to_string(i), preset, pw, 22, TaskPill::Style::preset, activePreset);
        pill.layer().setOrigin({px, filterTop});
        page.layer().add(pill.layer());
        page.add(pill);
        pill.onActivate = [this, preset] {
            draftRemind_ = (draftRemind_ == preset) ? std::string() : preset;
            rerender();
        };
        px += pw + 4;
    }

    if (doneCount > 0) {
        const double cw = lang == core::Language::english ? 98.0 : 90.0;
        auto& clearDone = page.make<TaskPill>("tasks.clearDone", tr("Clear done", "清除已完成", "完了を削除", "완료 삭제"), cw, 22, TaskPill::Style::danger);
        clearDone.layer().setOrigin({d::metric::boxWidth - cw, filterTop});
        page.layer().add(clearDone.layer());
        page.add(clearDone);
        clearDone.onActivate = [this] {
            const auto mutation = list_->clearCompleted(list_->revision());
            if (mutation.applied) rerender();
        };
    }

    // Build filtered + priority-sorted view (undone first, then high > normal > low).
    std::vector<const TaskItem*> visible;
    visible.reserve(allItems.size());
    for (const auto& item : allItems) {
        if (filter_ == 1 && item.done) continue;
        if (filter_ == 2 && !item.done) continue;
        visible.push_back(&item);
    }
    std::stable_sort(visible.begin(), visible.end(), [](const TaskItem* a, const TaskItem* b) {
        if (a->done != b->done) return !a->done;
        return static_cast<int>(a->priority) > static_cast<int>(b->priority);
    });

    const double listTop = filterTop + 28;
    auto& scroll = page.scrollArea("tasks.rows", {0, listTop, d::metric::boxWidth, d::metric::boxHeight - listTop});
    double y = 0;

    if (visible.empty()) {
        const std::string emptyMsg = allItems.empty()
            ? tr("Nothing to do", "暂无待办", "タスクはありません", "할 일이 없습니다")
            : (filter_ == 1
                ? tr("All tasks completed", "全部待办已完成", "すべてのタスクが完了しました", "모든 할 일을 완료했습니다")
                : tr("No completed tasks", "暂无已完成待办", "完了したタスクはありません", "완료된 할 일이 없습니다"));
        auto& plate = page.make<d::RowPlate>("tasks.empty", emptyMsg, std::nullopt, d::RowPlate::Variant::standard);
        plate.layer().setOrigin({0, y});
        scroll.content().add(plate.layer());
        page.add(plate);
        page.stagger(plate.layer());
        y += plate.layer().bounds().height + d::metric::rowGap;
    }

    for (const auto* itemPtr : visible) {
        const auto& item = *itemPtr;
        const auto id = item.id;
        const bool isEditing = (editingTaskId_ == id);

        if (isEditing) {
            // Expanded Endfield-styled inline editor card for full task modification + Windows Calendar sync.
            constexpr double cardH = 114;
            const d::Rect cardBounds{0, 0, d::metric::boxWidth, cardH};
            auto& card = page.makeLayer("tasks.editor." + id);
            card.setFrame({0, y, d::metric::boxWidth, cardH});
            auto& bg = page.builder().layer("tasks.editor." + id + ".bg");
            bg.setFrame(cardBounds);
            bg.setContent(d::shape(bg.id(), cardBounds, d::chamfer(cardBounds, 8.0),
                d::rgb(0x21211E), env().palette.yellowLow(), d::StrokeStyle{1.0}));
            card.add(bg);
            auto& accent = page.builder().layer("tasks.editor." + id + ".bar");
            accent.setFrame({0, 8, 3, cardH - 16});
            d::setTintedBackground(accent, env().palette.yellow());
            card.add(accent);

            // Line 1: Title + Priority + Date/Time reminder.
            d::TextFieldOptions editTitleOpts;
            editTitleOpts.maximumLength = 160;
            editTitleOpts.focusBar = false;
            auto& editTitle = page.make<d::TextField>("tasks.editTitle." + id, tr("Edit task", "编辑待办", "タスクを編集", "할 일 편집"),
                editingTitleDraft_, tr("Task title", "待办标题", "タスク名", "할 일 제목"), d::Size{354, 28}, editTitleOpts);
            editTitle.layer().setOrigin({12, 8});
            card.add(editTitle.layer());
            page.add(editTitle);
            registerField(editTitle);
            editTitleField_ = &editTitle;
            editTitle.onChange = [this](const std::string& v) { editingTitleDraft_ = v; };
            editTitle.onCommit = [this](const std::string& v) { editingTitleDraft_ = v; };
            editTitle.onReturn = [this, id] { commitEdit(id); };
            editTitle.onCancel = [this] { cancelEdit(); rerender(); };

            auto& editPrio = page.make<TaskPill>("tasks.editPriority." + id, priorityLabel(editingPriorityDraft_, lang),
                44, 28, priorityStyle(editingPriorityDraft_));
            editPrio.layer().setOrigin({372, 8});
            card.add(editPrio.layer());
            page.add(editPrio);
            editPrio.onActivate = [this] {
                editingPriorityDraft_ = nextPriority(editingPriorityDraft_);
                rerender();
            };

            d::TextFieldOptions editTimeOpts;
            editTimeOpts.maximumLength = 16;
            editTimeOpts.focusBar = false;
            auto& editTime = page.make<d::TextField>("tasks.editTime." + id, tr("Reminder time", "提醒时间", "リマインダー時刻", "알림 시간"),
                editingTimeDraft_, "MM-DD HH:MM / +15m", d::Size{156, 28}, editTimeOpts);
            editTime.layer().setOrigin({422, 8});
            card.add(editTime.layer());
            page.add(editTime);
            registerField(editTime);
            editTime.onChange = [this](const std::string& v) { editingTimeDraft_ = v; };
            editTime.onCommit = [this](const std::string& v) { editingTimeDraft_ = v; };
            editTime.onReturn = [this, id] { commitEdit(id); };
            editTime.onCancel = [this] { cancelEdit(); rerender(); };

            // Line 2: Note / description field (also exported into Windows Calendar DESCRIPTION).
            d::TextFieldOptions editNoteOpts;
            editNoteOpts.maximumLength = 400;
            editNoteOpts.focusBar = false;
            auto& editNote = page.make<d::TextField>("tasks.editNote." + id, tr("Note", "备注", "メモ", "메모"),
                editingNoteDraft_, tr("Note / details (synced to Windows Calendar)...", "备注 / 详情（同步到 Windows 日历）...", "メモ / 詳細（Windows カレンダーに同期）...", "메모 / 세부 정보 (Windows 캘린더에 동기화)..."),
                d::Size{d::metric::boxWidth - 24, 28}, editNoteOpts);
            editNote.layer().setOrigin({12, 43});
            card.add(editNote.layer());
            page.add(editNote);
            registerField(editNote);
            editNote.onChange = [this](const std::string& v) { editingNoteDraft_ = v; };
            editNote.onCommit = [this](const std::string& v) { editingNoteDraft_ = v; };
            editNote.onReturn = [this, id] { commitEdit(id); };
            editNote.onCancel = [this] { cancelEdit(); rerender(); };

            // Line 3: Quick time presets (left) + Sync Windows Calendar / Cancel / Save (right).
            const std::array<std::pair<std::string, std::string>, 4> editPresets{{
                {"+15m", "+15m"},
                {"+1h", "+1h"},
                {tr("Tmr 09:00", "明天 09:00", "明日 09:00", "내일 09:00"), "明天 09:00"},
                {tr("Clear", "清除", "クリア", "지우기"), ""},
            }};
            double ex = 12;
            for (std::size_t pi = 0; pi < editPresets.size(); ++pi) {
                const auto& [label, val] = editPresets[pi];
                const double w = pi == 2 ? 68.0 : 42.0;
                auto& pbtn = page.make<TaskPill>("tasks.editPreset." + id + "." + std::to_string(pi), label, w, 24,
                    TaskPill::Style::preset, !val.empty() && editingTimeDraft_ == val);
                pbtn.layer().setOrigin({ex, 80});
                card.add(pbtn.layer());
                page.add(pbtn);
                pbtn.onActivate = [this, val] {
                    editingTimeDraft_ = val;
                    rerender();
                };
                ex += w + 5;
            }

            double rx = d::metric::boxWidth - 12;
            auto& saveBtn = page.make<TaskPill>("tasks.editSave." + id, tr("Save", "保存", "保存", "저장"), 54, 24, TaskPill::Style::primary);
            rx -= 54;
            saveBtn.layer().setOrigin({rx, 80});
            card.add(saveBtn.layer());
            page.add(saveBtn);
            saveBtn.onActivate = [this, id] { commitEdit(id); };

            rx -= 60;
            auto& cancelBtn = page.make<TaskPill>("tasks.editCancel." + id, tr("Cancel", "取消", "キャンセル", "취소"), 54, 24, TaskPill::Style::priorityNormal);
            cancelBtn.layer().setOrigin({rx, 80});
            card.add(cancelBtn.layer());
            page.add(cancelBtn);
            cancelBtn.onActivate = [this] { cancelEdit(); rerender(); };

            if (onSyncWindowsCalendar) {
                const double syncW = lang == core::Language::english ? 116.0 : 108.0;
                rx -= syncW + 6;
                auto& syncBtn = page.make<TaskPill>("tasks.syncCal." + id, tr("Sync Win Cal", "同步 Windows 日历", "Win カレンダー同期", "Win 캘린더 동기화"),
                    syncW, 24, TaskPill::Style::priorityHigh);
                syncBtn.layer().setOrigin({rx, 80});
                card.add(syncBtn.layer());
                page.add(syncBtn);
                syncBtn.onActivate = [this, id] {
                    commitEdit(id);
                    const auto& rows = list_->items();
                    const auto found = std::find_if(rows.begin(), rows.end(), [&](const TaskItem& t) { return t.id == id; });
                    if (found != rows.end() && onSyncWindowsCalendar) onSyncWindowsCalendar(*found);
                };
            }

            scroll.content().add(card);
            page.stagger(card);
            y += cardH + d::metric::rowGap;
            continue;
        }

        // Standard task row.
        std::optional<std::string> subtitle;
        std::string subText;
        if (item.done) {
            subText = tr("Completed", "已完成", "完了済み", "완료됨");
        } else if (item.remindAt) {
            subText = item.reminded
                ? tr("Reminded", "已提醒", "通知済み", "알림 완료")
                : (tr("Remind at ", "提醒于 ", "リマインダー ", "알림 ") + formatReminderDisplay(*item.remindAt, nowUnix));
        }
        if (!item.note.empty()) {
            if (!subText.empty()) subText += " · ";
            subText += item.note;
        }
        if (!subText.empty()) subtitle = std::move(subText);

        auto& plate = page.make<d::RowPlate>("tasks.row." + id, item.title, subtitle, d::RowPlate::Variant::standard);

        std::vector<d::Layer*> cluster;
        auto& prio = page.make<TaskPill>("tasks.priority." + id, priorityLabel(item.priority, lang), 42, 24, priorityStyle(item.priority));
        prio.onActivate = [this, id, next = nextPriority(item.priority)] {
            const auto mutation = list_->setPriority(id, next, list_->revision());
            if (mutation.applied) rerender();
        };
        cluster.push_back(&prio.layer());

        d::TextFieldOptions rowTimeOptions;
        rowTimeOptions.maximumLength = 16;
        rowTimeOptions.focusBar = false;
        auto& rowTime = page.make<d::TextField>("tasks.time." + id, tr("Reminder time", "提醒时间", "リマインダー時刻", "알림 시간"),
            item.remindAt ? formatReminderDisplay(*item.remindAt, nowUnix) : std::string(), "HH:MM", d::Size{76, 24}, rowTimeOptions);
        rowTime.onCommit = [this, id, &rowTime, lang, nowUnix](const std::string& value) {
            std::optional<std::int64_t> at;
            if (!value.empty()) {
                at = parseReminderClock(value, static_cast<std::int64_t>(std::time(nullptr)));
                if (!at) {
                    toast(d::Icon::warn,
                        startMenuText(lang, "Use HH:MM, MM-DD HH:MM, or +15m", "时间格式：HH:MM / MM-DD HH:MM / +15m", "HH:MM / MM-DD HH:MM / +15m 形式で入力", "HH:MM / MM-DD HH:MM / +15m 형식으로 입력"),
                        "");
                    const auto& rows = list_->items();
                    const auto row = std::find_if(rows.begin(), rows.end(), [&](const TaskItem& t) { return t.id == id; });
                    rowTime.setText(row != rows.end() && row->remindAt ? formatReminderDisplay(*row->remindAt, nowUnix) : std::string());
                    return;
                }
            }
            const auto mutation = list_->setReminder(id, at, list_->revision());
            if (mutation.applied) rerender();
        };
        cluster.push_back(&rowTime.layer());

        if (onSyncWindowsCalendar && item.remindAt && !item.done) {
            auto& calBtn = page.make<d::IconButton>("tasks.sync." + id,
                tr("Sync to Windows Calendar", "同步到 Windows 日历", "Windows カレンダーに同期", "Windows 캘린더에 동기화"),
                d::Icon::timer);
            calBtn.onActivate = [this, item] { if (onSyncWindowsCalendar) onSyncWindowsCalendar(item); };
            cluster.push_back(&calBtn.layer());
            page.add(calBtn);
        }

        auto& editBtn = page.make<d::IconButton>("tasks.edit." + id, tr("Edit task", "编辑待办", "タスクを編集", "할 일 편집"), d::Icon::pen);
        editBtn.onActivate = [this, item] { beginEdit(item); };
        cluster.push_back(&editBtn.layer());

        auto& toggle = page.make<d::Toggle>("tasks.done." + id, "", item.done);
        toggle.onChange = [this, id](bool done) {
            const auto mutation = list_->toggle(id, done, list_->revision());
            if (mutation.applied) rerender();
        };
        cluster.push_back(&toggle.layer());

        auto& remove = page.make<d::IconButton>("tasks.delete." + id, tr("Delete task", "删除待办", "タスクを削除", "할 일 삭제"), d::Icon::trash);
        remove.onActivate = [this, id] {
            if (editingTaskId_ == id) cancelEdit();
            const auto mutation = list_->remove(id, list_->revision());
            if (mutation.applied) rerender();
        };
        cluster.push_back(&remove.layer());

        plate.setCluster(cluster);
        plate.layer().setOrigin({0, y});
        scroll.content().add(plate.layer());
        page.add(plate);
        page.add(prio);
        page.add(rowTime);
        registerField(rowTime);
        page.add(editBtn);
        page.add(toggle);
        page.add(remove);
        page.stagger(plate.layer());
        y += plate.layer().bounds().height + d::metric::rowGap;
    }

    scroll.setContentHeight(std::max(0.0, y - d::metric::rowGap));
    page.restoreOffset(scroll);
}

} // namespace endfield::modules::startmenu
