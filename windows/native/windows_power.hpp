#pragma once
// Real Windows session / power actions behind an injectable adapter, so the
// start menu's power sheet runs Lock / Sleep / Shutdown / Restart for real in
// production while tests drive fakes and NEVER touch the actual session.
//  - lock:     LockWorkStation
//  - sleep:    SetSuspendState(FALSE, TRUE, FALSE) — only when available
//  - shutdown: ExitWindowsEx(EWX_POWEROFF) after enabling SE_SHUTDOWN_NAME
//  - restart:  ExitWindowsEx(EWX_REBOOT) after enabling SE_SHUTDOWN_NAME
// Availability mirrors the prototype's capability map: sleep is unavailable in
// a remote-desktop session or when the hardware offers no suspend state. No
// call shows a permission prompt; enabling the shutdown privilege is silent.
// Every OS call is injected (WindowsPowerCalls). performWindowsPower never
// throws and reports a short reason on failure.
#ifdef _WIN32
#include <functional>
#include <string>
#include <string_view>

namespace endfield::native {
struct WindowsPowerCalls {
    std::function<bool()> lock;
    std::function<bool()> sleep;
    std::function<bool()> shutdown;
    std::function<bool()> restart;
    std::function<bool()> sleepAvailable;   // IsPwrSuspendAllowed and not a remote session
    std::function<bool()> remoteSession;    // GetSystemMetrics(SM_REMOTESESSION)
    std::function<bool()> signout;          // ExitWindowsEx(EWX_LOGOFF), explicitly confirmed by the sheet
};
// The real calls (production only; never in tests, previews or hidden coverage).
WindowsPowerCalls currentWindowsPowerCalls();
// True when Sleep can be offered now. Never throws; missing hooks mean available.
bool windowsSleepAvailable(const WindowsPowerCalls&) noexcept;
// A short unavailable reason ("已连接远程桌面" / "此设备未提供睡眠状态"), or empty.
std::string windowsSleepUnavailableReason(const WindowsPowerCalls&);
// Runs the action named by PowerMenu's ActionRequest::actionId
// ("session.lock" / "power.sleep" / "power.shutdown" / "power.restart").
// Returns false and sets `error` for an unknown id, an unavailable sleep or a
// failed OS call. Never throws.
bool performWindowsPower(const WindowsPowerCalls&, std::string_view actionId, std::string& error) noexcept;
}
#endif
