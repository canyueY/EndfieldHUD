#include "native/windows_power.hpp"
#include "native/windows_power_privilege.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
namespace {
unsigned checks{};
void check(bool value, const char* why) {
    ++checks;
    if (!value) throw std::runtime_error(why);
}
struct Fake {
    endfield::native::WindowsPowerCalls calls;
    std::string invoked;
    bool remote{}, suspend{true}, fail{};
    Fake() {
        calls.lock = [this] { invoked = "lock"; return !fail; };
        calls.sleep = [this] { invoked = "sleep"; return !fail; };
        calls.shutdown = [this] { invoked = "shutdown"; return !fail; };
        calls.restart = [this] { invoked = "restart"; return !fail; };
        calls.sleepAvailable = [this] { return suspend; };
        calls.remoteSession = [this] { return remote; };
        calls.signout = [this] { invoked = "signout"; return !fail; };
    }
};
void routes() {
    Fake f;
    std::string error;
    check(endfield::native::performWindowsPower(f.calls, "session.lock", error) && f.invoked == "lock", "session.lock locks");
    check(endfield::native::performWindowsPower(f.calls, "power.sleep", error) && f.invoked == "sleep", "power.sleep sleeps");
    check(endfield::native::performWindowsPower(f.calls, "power.shutdown", error) && f.invoked == "shutdown", "power.shutdown shuts down");
    check(endfield::native::performWindowsPower(f.calls, "power.restart", error) && f.invoked == "restart", "power.restart restarts");
    check(endfield::native::performWindowsPower(f.calls, "session.signout", error) && f.invoked == "signout", "session.signout logs off through the injected adapter");
    f.invoked.clear();
    check(!endfield::native::performWindowsPower(f.calls, "power.unknown", error) && f.invoked.empty() && !error.empty(), "An unknown id runs nothing");
}
void availability() {
    Fake f;
    f.remote = true;
    std::string error;
    check(!endfield::native::windowsSleepAvailable(f.calls), "A remote session has no sleep");
    check(endfield::native::windowsSleepUnavailableReason(f.calls) == "已连接远程桌面", "Remote reason");
    check(!endfield::native::performWindowsPower(f.calls, "power.sleep", error) && f.invoked.empty() && error == "已连接远程桌面",
        "Sleep is blocked in a remote session without calling the OS");
    f.remote = false;
    f.suspend = false;
    check(!endfield::native::windowsSleepAvailable(f.calls) && endfield::native::windowsSleepUnavailableReason(f.calls) == "此设备未提供睡眠状态",
        "No suspend state is reported");
    f.suspend = true;
    check(endfield::native::windowsSleepAvailable(f.calls) && endfield::native::windowsSleepUnavailableReason(f.calls).empty(), "Sleep is available again");
}
void failures() {
    Fake f;
    f.fail = true;
    std::string error;
    check(!endfield::native::performWindowsPower(f.calls, "power.restart", error) && !error.empty(), "A failed OS call reports a reason");
    f.calls.shutdown = [] { SetLastError(ERROR_PRIVILEGE_NOT_HELD); return false; };
    check(!endfield::native::performWindowsPower(f.calls, "power.shutdown", error) && error.find("1314") != std::string::npos,
        "A native failure preserves its Windows error code");
}
struct Token {
    HANDLE value{};
    ~Token() { if (value) CloseHandle(value); }
};
std::vector<LUID_AND_ATTRIBUTES> privileges(HANDLE token) {
    DWORD bytes{};
    GetTokenInformation(token, TokenPrivileges, nullptr, 0, &bytes);
    check(bytes > 0, "Token privilege buffer is sized");
    std::vector<unsigned char> buffer(bytes);
    check(GetTokenInformation(token, TokenPrivileges, buffer.data(), bytes, &bytes) != 0, "Read token privileges");
    const auto* values = reinterpret_cast<const TOKEN_PRIVILEGES*>(buffer.data());
    return {values->Privileges, values->Privileges + values->PrivilegeCount};
}
void shutdownPrivilege() {
    // Adjust only a detached duplicate; no process privilege changes and no
    // ExitWindowsEx / SetSuspendState / LockWorkStation calls in these tests.
    Token process, copy;
    check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &process.value) != 0, "Open source token for duplication");
    check(DuplicateTokenEx(process.value, TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, nullptr, SecurityIdentification,
        TokenPrimary, &copy.value) != 0, "Duplicate token without assigning it to any process");
    LUID shutdown{};
    check(LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &shutdown) != 0, "Resolve shutdown privilege");
    const auto before = privileges(copy.value);
    bool hasShutdown{};
    for (const auto& item : before) if (item.Luid.LowPart == shutdown.LowPart && item.Luid.HighPart == shutdown.HighPart) hasShutdown = true;
    const bool enabled = endfield::native::detail::enableShutdownPrivilegeOnToken(copy.value);
    const DWORD error = GetLastError();
    check(enabled == hasShutdown, "Enable only a shutdown privilege already held by the token");
    if (!hasShutdown) check(error == ERROR_NOT_ALL_ASSIGNED, "Missing shutdown privilege is reported");
    const auto after = privileges(copy.value);
    check(before.size() == after.size(), "Enabling shutdown preserves the privilege list");
    for (std::size_t i = 0; i < before.size(); ++i) {
        const bool selected = before[i].Luid.LowPart == shutdown.LowPart && before[i].Luid.HighPart == shutdown.HighPart;
        if (selected) check((after[i].Attributes & SE_PRIVILEGE_ENABLED) != 0, "Shutdown privilege is enabled, not disabled");
        else check(after[i].Attributes == before[i].Attributes, "Other privileges are not disabled");
    }
}
}
int main() {
    try {
        routes();
        availability();
        failures();
        shutdownPrivilege();
        std::cout << "PASS " << checks << " windows power checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
#else
int main() { return 0; }
#endif
