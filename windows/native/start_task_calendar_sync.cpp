#include "native/start_task_calendar_sync.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Notifications.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace endfield::native {
namespace {
namespace n = winrt::Windows::UI::Notifications;
namespace x = winrt::Windows::Data::Xml::Dom;

constexpr const wchar_t* kTaskToastGroup = L"endfield.start.tasks";

std::string escapeIcsText(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (char c : input) {
        if (c == '\\') out += "\\\\";
        else if (c == ';') out += "\\;";
        else if (c == ',') out += "\\,";
        else if (c == '\n') out += "\\n";
        else if (c != '\r') out.push_back(c);
    }
    return out;
}

std::string formatUtcIcsStamp(std::int64_t unixSeconds) {
    std::time_t t = static_cast<std::time_t>(unixSeconds);
    std::tm utc{};
    if (gmtime_s(&utc, &t) != 0) return "20260101T000000Z";
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d%02d%02dT%02d%02d%02dZ",
        utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
        utc.tm_hour, utc.tm_min, utc.tm_sec);
    return buf;
}

std::string escapeXml(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default: out.push_back(c); break;
        }
    }
    return out;
}

std::wstring currentProcessAumid() {
    PWSTR id = nullptr;
    if (FAILED(GetCurrentProcessExplicitAppUserModelID(&id)) || !id) return {};
    std::wstring out(id);
    CoTaskMemFree(id);
    return out;
}

} // namespace

bool exportTaskToWindowsCalendar(const modules::startmenu::TaskItem& task, int durationMinutes) {
    try {
        const auto nowUnix = static_cast<std::int64_t>(std::time(nullptr));
        const auto startUnix = task.remindAt.value_or(nowUnix + 1800);
        const auto endUnix = startUnix + static_cast<std::int64_t>(std::max(15, durationMinutes)) * 60;
        const std::string uid = "endfield-task-" + task.id + "@endfieldhud.local";
        std::string ics;
        ics += "BEGIN:VCALENDAR\r\n";
        ics += "VERSION:2.0\r\n";
        ics += "PRODID:-//EndfieldHUD//StartMenuTasks//EN\r\n";
        ics += "CALSCALE:GREGORIAN\r\n";
        ics += "METHOD:PUBLISH\r\n";
        ics += "BEGIN:VEVENT\r\n";
        ics += "UID:" + uid + "\r\n";
        ics += "DTSTAMP:" + formatUtcIcsStamp(nowUnix) + "\r\n";
        ics += "DTSTART:" + formatUtcIcsStamp(startUnix) + "\r\n";
        ics += "DTEND:" + formatUtcIcsStamp(endUnix) + "\r\n";
        ics += "SUMMARY:" + escapeIcsText(task.title) + "\r\n";
        if (!task.note.empty()) {
            ics += "DESCRIPTION:" + escapeIcsText(task.note) + "\r\n";
        }
        ics += "BEGIN:VALARM\r\n";
        ics += "ACTION:DISPLAY\r\n";
        ics += "DESCRIPTION:" + escapeIcsText(task.title) + "\r\n";
        ics += "TRIGGER:-PT0M\r\n";
        ics += "END:VALARM\r\n";
        ics += "END:VEVENT\r\n";
        ics += "END:VCALENDAR\r\n";

        wchar_t tempDir[MAX_PATH]{};
        const DWORD len = GetTempPathW(MAX_PATH, tempDir);
        if (len == 0 || len >= MAX_PATH) return false;
        std::filesystem::path dir = std::filesystem::path(tempDir) / L"EndfieldHUD";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        std::wstring safeId;
        for (char c : task.id) {
            if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_')
                safeId.push_back(static_cast<wchar_t>(c));
        }
        if (safeId.empty()) safeId = L"item";
        const std::filesystem::path file = dir / (L"task-" + safeId + L".ics");
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            if (!out) return false;
            out.write(ics.data(), static_cast<std::streamsize>(ics.size()));
            if (!out) return false;
        }
        SHELLEXECUTEINFOW exec{};
        exec.cbSize = sizeof(exec);
        exec.fMask = SEE_MASK_FLAG_NO_UI;
        exec.lpVerb = L"open";
        exec.lpFile = file.c_str();
        exec.nShow = SW_SHOWNORMAL;
        return ShellExecuteExW(&exec) == TRUE;
    } catch (...) {
        return false;
    }
}

bool openWindowsCalendarApp() {
    SHELLEXECUTEINFOW exec{};
    exec.cbSize = sizeof(exec);
    exec.fMask = SEE_MASK_FLAG_NO_UI;
    exec.lpVerb = L"open";
    exec.lpFile = L"outlookcal:";
    exec.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&exec) == TRUE;
}

void syncTasksToWindowsReminders(const std::vector<modules::startmenu::TaskItem>& items, core::Language language) {
    try {
        const auto aumid = currentProcessAumid();
        if (aumid.empty()) return;
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct UninitGuard { ~UninitGuard() { winrt::uninit_apartment(); } } guard;
        auto notifier = n::ToastNotificationManager::CreateToastNotifier(winrt::hstring(aumid));
        // Remove all previous task scheduled toasts under our dedicated group.
        auto existing = notifier.GetScheduledToastNotifications();
        for (const auto& scheduled : existing) {
            if (scheduled.Group() == kTaskToastGroup) {
                notifier.RemoveFromSchedule(scheduled);
            }
        }
        const auto nowUnix = static_cast<std::int64_t>(std::time(nullptr));
        const std::string caption = modules::startmenu::startMenuText(language,
            "Task reminder", "待办提醒", "タスクのリマインダー", "할 일 알림");
        int count = 0;
        for (const auto& item : items) {
            if (count >= 32) break;
            if (!item.remindAt || item.done || item.reminded || *item.remindAt <= nowUnix + 1) continue;
            const std::string body = item.note.empty() ? caption : (caption + " · " + item.note);
            const std::string xml = "<toast><visual><binding template=\"ToastGeneric\"><text>"
                + escapeXml(item.title) + "</text><text>" + escapeXml(body)
                + "</text></binding></visual><audio src=\"ms-winsoundevent:Notification.Default\"/></toast>";
            x::XmlDocument doc;
            doc.LoadXml(winrt::to_hstring(xml));
            const auto ticks = static_cast<std::int64_t>((static_cast<long double>(*item.remindAt) + 11644473600.L) * 10000000.L);
            if (ticks <= 0) continue;
            n::ScheduledToastNotification toast(doc, winrt::clock::time_point{winrt::clock::duration{ticks}});
            toast.Group(kTaskToastGroup);
            toast.Tag(winrt::to_hstring("t" + item.id.substr(0, 14)));
            notifier.AddToSchedule(toast);
            ++count;
        }
    } catch (...) {
        // Non-fatal: portable builds without an installed AUMID still use the
        // in-HUD toast + TrayController native Windows notification fallback.
    }
}

} // namespace endfield::native
