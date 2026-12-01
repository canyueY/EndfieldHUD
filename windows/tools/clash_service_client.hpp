#pragma once
// The start-menu Clash page reads the local control service (design/windows-start/
// clash-service.js) over loopback HTTP. The secret stays in that service; this
// client only calls its /api/clash routes. Requests run on the shared utility
// executor, never on the frame thread.
#include <functional>
#include <string>
#include "core/data/json.hpp"

namespace endfield::tools {
using ClashCompletion = std::function<void(bool ok, const std::string& error, const ehud::data::Json& json)>;
using ClashTransport = std::function<void(const std::string& method, const std::string& path, const std::string& body, ClashCompletion)>;
using ClashSubmit = std::function<bool(std::function<void()> work, std::function<void(std::exception_ptr)> completion)>;
// Model paths already include /api/clash; base is only the loopback origin.
ClashTransport makeClashTransport(ClashSubmit submit, std::string base = "http://127.0.0.1:4174");
}
