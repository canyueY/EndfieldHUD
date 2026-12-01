#pragma once
// Start-menu tasks page on the shared design library. Supports task creation,
// full expanded inline editing (title, date/time reminder, note, priority) with
// auto-focus, Windows native Calendar (.ics) & ScheduledToast sync, Active/Done
// filtering, Clear Completed, direct links to Calendar & Notes, and 5 languages.
#include "modules/hud_design_page.hpp"
#include "modules/start_menu.hpp"
#include <functional>
#include <string>

namespace endfield::modules::design { class TextField; }

namespace endfield::modules::startmenu {

class StartTasksCanvas final : public design::Canvas {
public:
    StartTasksCanvas(design::Context&, TaskList&);
    void buildPage(design::Page&) override;
    void didInstall(design::Page&) override;
    void didActivate() override;
    void willLeave() override;
    void resetSession() override;
    bool interceptKey(const design::KeyInput&) override;
    // Jump directly to a right-side HUD module (Calendar / Notes).
    std::function<void(core::Module)> onNavigateModule;
    // Sync one task as an RFC 5545 event+alarm into Windows native Calendar.
    std::function<void(const TaskItem&)> onSyncWindowsCalendar;
    // Open Windows native Calendar app (outlookcal:).
    std::function<void()> onOpenWindowsCalendar;
private:
    TaskList* list_;
    std::string draft_;
    std::string draftRemind_;      // optional "HH:MM", "MM-DD HH:MM", "+15m", "明天 09:00"
    TaskPriority draftPriority_{TaskPriority::normal};
    int filter_{0};                // 0: All, 1: Active, 2: Done
    std::string editingTaskId_;    // non-empty while editing a task inline
    std::string editingTitleDraft_;
    std::string editingNoteDraft_;
    std::string editingTimeDraft_;
    TaskPriority editingPriorityDraft_{TaskPriority::normal};
    bool pendingFocusEdit_{};
    design::TextField* entryField_{};
    design::TextField* editTitleField_{};
    void addDraft();
    void beginEdit(const TaskItem& item);
    void cancelEdit();
    void commitEdit(const std::string& id);
};

} // namespace endfield::modules::startmenu
