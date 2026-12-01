#include "tools/clash_service_client.hpp"
#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <memory>
#include <vector>
#include <filesystem>
#include <mutex>
#include <chrono>
#include <thread>

namespace endfield::tools {
namespace {
std::wstring wide(const std::string& value) {
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), length);
    return result;
}
struct Handle {
    HINTERNET value{};
    ~Handle() { if (value) WinHttpCloseHandle(value); }
    explicit operator bool() const noexcept { return value != nullptr; }
};
struct Result { bool ok{}; std::string error; std::string body; };
// Launch only our loopback bridge, never the user's Clash executable. It attaches
// to the existing core and retains the controller credential server-side.
void startLocalBridge() {
    static std::mutex mutex;
    static auto lastAttempt = std::chrono::steady_clock::time_point{};
    std::lock_guard lock(mutex);
    if (std::chrono::steady_clock::now() - lastAttempt < std::chrono::seconds(10)) return;
    lastAttempt = std::chrono::steady_clock::now();
    wchar_t executable[32768]{};
    if (!GetModuleFileNameW(nullptr, executable, 32768)) return;
    auto directory = std::filesystem::path(executable).parent_path();
    std::filesystem::path script;
    for (unsigned i = 0; i < 6 && !directory.empty(); ++i) {
        const auto candidate = directory / L"design/windows-start/clash-service.js";
        if (std::filesystem::exists(candidate)) { script = candidate; break; }
        const auto parent = directory.parent_path();
        if (parent == directory) break;
        directory = parent;
    }
    if (script.empty()) return;
    wchar_t node[32768]{};
    if (!SearchPathW(nullptr, L"node.exe", nullptr, 32768, node, nullptr)) {
        wchar_t programFiles[32768]{};
        if (!GetEnvironmentVariableW(L"ProgramFiles", programFiles, 32768)) return;
        const auto fallback = std::filesystem::path(programFiles) / L"nodejs/node.exe";
        if (!std::filesystem::exists(fallback)) return;
        wcscpy_s(node, fallback.c_str());
    }
    std::wstring command = L"\"" + std::wstring(node) + L"\" \"" + script.wstring() + L"\"";
    STARTUPINFOW startup{}; startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW; startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    if (CreateProcessW(node, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
            script.parent_path().c_str(), &startup, &process)) {
        CloseHandle(process.hThread); CloseHandle(process.hProcess);
    }
}
Result request(const std::string& base, const std::string& method, const std::string& path, const std::string& body) {
    Result result;
    const auto url = wide(base + path);
    URL_COMPONENTS components{};
    components.dwStructSize = sizeof(components);
    wchar_t host[256]{}, urlPath[4096]{}, extra[4096]{};
    components.lpszHostName = host; components.dwHostNameLength = 256;
    components.lpszUrlPath = urlPath; components.dwUrlPathLength = 4096;
    components.lpszExtraInfo = extra; components.dwExtraInfoLength = 4096;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &components)) { result.error = "Invalid controller service URL"; return result; }
    Handle session{WinHttpOpen(L"EndfieldHUD", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
    if (!session) { result.error = "WinHTTP unavailable"; return result; }
    WinHttpSetTimeouts(session.value, 5000, 5000, 10000, 60000);
    Handle connection{WinHttpConnect(session.value, host, components.nPort, 0)};
    if (!connection) { result.error = "Cannot reach the controller service"; return result; }
    const auto verb = wide(method);
    const auto target = std::wstring(urlPath, components.dwUrlPathLength) + std::wstring(extra, components.dwExtraInfoLength);
    Handle requestHandle{WinHttpOpenRequest(connection.value, verb.c_str(), target.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
        components.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)};
    if (!requestHandle) { result.error = "Cannot open the controller request"; return result; }
    const wchar_t* headers = body.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : L"Content-Type: application/json\r\n";
    if (!WinHttpSendRequest(requestHandle.value, headers, body.empty() ? 0 : -1L,
            body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()), static_cast<DWORD>(body.size()),
            static_cast<DWORD>(body.size()), 0)) {
        result.error = "Controller service request failed"; return result;
    }
    if (!WinHttpReceiveResponse(requestHandle.value, nullptr)) { result.error = "Controller service did not respond"; return result; }
    DWORD status = 0, size = sizeof(status);
    WinHttpQueryHeaders(requestHandle.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
    std::string data;
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(requestHandle.value, &available)) { result.error = "Controller read failed"; return result; }
        if (available == 0) break;
        if (available > 8 * 1024 * 1024 - data.size()) { result.error = "Controller response too large"; return result; }
        std::vector<char> buffer(available);
        DWORD read = 0;
        if (!WinHttpReadData(requestHandle.value, buffer.data(), available, &read)) { result.error = "Controller read failed"; return result; }
        data.append(buffer.data(), read);
        if (data.size() > 8 * 1024 * 1024) { result.error = "Controller response too large"; return result; }
    }
    result.body = std::move(data);
    result.ok = status >= 200 && status < 300;
    if (!result.ok) result.error = "Controller service returned " + std::to_string(status);
    return result;
}
}
ClashTransport makeClashTransport(ClashSubmit submit, std::string base) {
    return [submit, base = std::move(base)](const std::string& method, const std::string& path, const std::string& body, ClashCompletion completion) {
        if (!submit) { completion(false, "Controller service unavailable", ehud::data::Json{}); return; }
        auto result = std::make_shared<Result>();
        const bool accepted = submit([result, base, method, path, body] {
                *result = request(base, method, path, body);
                if (!result->ok && result->body.empty() && base == "http://127.0.0.1:4174" && method == "GET") {
                    startLocalBridge();
                    for (int i = 0; i < 12; ++i) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(250));
                        *result = request(base, method, path, body);
                        if (!result->body.empty()) break;
                    }
                }
            },
            [result, completion](std::exception_ptr error) {
                if (error) { completion(false, "Controller service request failed", ehud::data::Json{}); return; }
                ehud::data::Json json;
                if (!result->body.empty()) { try { json = ehud::data::Json::parse(result->body); } catch (...) { completion(false, "Invalid controller service response", json); return; } }
                std::string message = result->error;
                if (json.isObject() && json["error"].isString()) message = json["error"].string();
                completion(result->ok && json.isObject() && message.empty(), message, json);
            });
        if (!accepted) completion(false, "Controller service busy", ehud::data::Json{});
    };
}
}
#endif
