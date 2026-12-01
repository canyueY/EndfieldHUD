#include "native/windows_power.hpp"
#include "native/windows_power_privilege.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <powrprof.h>

namespace endfield::native {
bool detail::enableShutdownPrivilegeOnToken(void* token) noexcept {
    LUID luid{};
    if (!LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &luid)) return false;
    TOKEN_PRIVILEGES privileges{};
    privileges.PrivilegeCount = 1;
    privileges.Privileges[0].Luid = luid;
    privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    SetLastError(ERROR_SUCCESS);
    // The second parameter is DisableAllPrivileges, NOT the token access mask.
    return AdjustTokenPrivileges(static_cast<HANDLE>(token), FALSE, &privileges, 0, nullptr, nullptr) != 0
        && GetLastError() == ERROR_SUCCESS;
}
namespace {
bool enableShutdownPrivilege() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) return false;
    const bool ok = detail::enableShutdownPrivilegeOnToken(token);
    const DWORD error = GetLastError();
    CloseHandle(token);
    SetLastError(error);
    return ok;
}
bool exitWindows(UINT flags) {
    if (!enableShutdownPrivilege()) return false;
    return ExitWindowsEx(flags | EWX_FORCEIFHUNG, SHTDN_REASON_MAJOR_OTHER) != 0;
}
bool guarded(const std::function<bool()>& call) {
    SetLastError(ERROR_SUCCESS);
    if (!call) { SetLastError(ERROR_CALL_NOT_IMPLEMENTED); return false; }
    try { return call(); } catch (...) { SetLastError(ERROR_GEN_FAILURE); return false; }
}
void failure(std::string& error, const char* message) {
    const DWORD code = GetLastError();
    error = message;
    if (code != ERROR_SUCCESS) error += "（Windows 错误 " + std::to_string(code) + "）";
}
}

WindowsPowerCalls currentWindowsPowerCalls() {
    WindowsPowerCalls calls;
    calls.lock = [] { return LockWorkStation() != 0; };
    calls.sleep = [] { return enableShutdownPrivilege() && SetSuspendState(FALSE, FALSE, FALSE) != 0; };
    calls.shutdown = [] { return exitWindows(EWX_POWEROFF); };
    calls.restart = [] { return exitWindows(EWX_REBOOT); };
    calls.sleepAvailable = [] {
        SYSTEM_POWER_CAPABILITIES caps{};
        return GetPwrCapabilities(&caps) && (caps.SystemS1 || caps.SystemS2 || caps.SystemS3 || caps.AoAc);
    };
    calls.remoteSession = [] { return GetSystemMetrics(SM_REMOTESESSION) != 0; };
    calls.signout = [] { return ExitWindowsEx(EWX_LOGOFF, SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED) != 0; };
    return calls;
}

bool windowsSleepAvailable(const WindowsPowerCalls& calls) noexcept {
    if (calls.remoteSession) {
        bool remote = false;
        try { remote = calls.remoteSession(); } catch (...) { remote = false; }
        if (remote) return false;
    }
    if (calls.sleepAvailable) {
        try { return calls.sleepAvailable(); } catch (...) { return false; }
    }
    return true;
}
std::string windowsSleepUnavailableReason(const WindowsPowerCalls& calls) {
    if (calls.remoteSession) {
        bool remote = false;
        try { remote = calls.remoteSession(); } catch (...) { remote = false; }
        if (remote) return "已连接远程桌面";
    }
    if (!windowsSleepAvailable(calls)) return "此设备未提供睡眠状态";
    return {};
}

bool performWindowsPower(const WindowsPowerCalls& calls, std::string_view actionId, std::string& error) noexcept {
    error.clear();
    if (actionId == "session.lock") {
        if (guarded(calls.lock)) return true;
        failure(error, "无法锁定会话");
        return false;
    }
    if (actionId == "power.sleep") {
        if (!windowsSleepAvailable(calls)) { error = windowsSleepUnavailableReason(calls); return false; }
        if (guarded(calls.sleep)) return true;
        failure(error, "无法进入睡眠");
        return false;
    }
    if (actionId == "power.shutdown") {
        if (guarded(calls.shutdown)) return true;
        failure(error, "无法关机");
        return false;
    }
    if (actionId == "power.restart") {
        if (guarded(calls.restart)) return true;
        failure(error, "无法重启");
        return false;
    }
    if (actionId == "session.signout") {
        if (guarded(calls.signout)) return true;
        failure(error, "无法注销会话");
        return false;
    }
    error = "未知电源动作";
    return false;
}
}
#endif
