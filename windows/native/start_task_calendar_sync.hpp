#pragma once
// Windows native Calendar (.ics VEVENT+VALARM import & outlookcal: launch) and
// Windows 11 Notification Center ScheduledToastNotification synchronization
// for Start Menu Tasks.
#include "core/localization.hpp"
#include "modules/start_menu.hpp"
#include <cstdint>
#include <string_view>
#include <vector>

namespace endfield::native {

// Generates a standard RFC 5545 .ics calendar event with a VALARM reminder and
// opens it with the default Windows Calendar / Outlook app for one-click import.
bool exportTaskToWindowsCalendar(const modules::startmenu::TaskItem& task, int durationMinutes = 30);

// Opens the Windows native Calendar application (outlookcal: protocol).
bool openWindowsCalendarApp();

// Reconciles all pending (undone, un-reminded, future) task reminders into the
// Windows Notification Center ScheduledToastNotification queue when the process
// has an established AppUserModelID. Safe to call on a utility worker thread.
void syncTasksToWindowsReminders(const std::vector<modules::startmenu::TaskItem>& items, core::Language language);

} // namespace endfield::native
