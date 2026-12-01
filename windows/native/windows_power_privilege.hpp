#pragma once
#ifdef _WIN32
namespace endfield::native::detail {
// Borrowed token with TOKEN_ADJUST_PRIVILEGES access. Tests use a duplicated
// token, never the process token and never a real shutdown/restart call.
bool enableShutdownPrivilegeOnToken(void* token) noexcept;
}
#endif
