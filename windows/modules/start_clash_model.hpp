#pragma once
// Clash state of the start menu: the portable port of
// design/windows-start/prototypes/clash-runtime.js (/api/clash contract).
// No Win32: the host wires a transport, tests and offline previews run on
// the stand-in state. Completions may arrive later; nothing here blocks.
#include "core/data/json.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace endfield::modules::startmenu {

struct ClashOption {
    std::string name, type;
    int delay{};
    bool alive{true};
};
struct ClashGroup {
    std::string name, type, now;
    bool selectable{true};
    std::vector<ClashOption> options;
};
struct ClashState {
    bool ready{}, running{}, managed{};
    std::string mode{"rule"}, version;
    std::vector<ClashGroup> groups;
    bool clientConnected{}, systemProxy{}, tun{};
};

struct ClashProfile { std::string id, name, detail; bool remote{}, selected{}; };
struct ClashLogEntry { std::string clock, level, message; }; // level: INFO / DEBUG / WARN / ERROR
struct ClashConnection { std::string id, host, detail; };

// method / path / body -> completion(ok, error, json). The path is the full
// /api/clash route; the body is JSON text (empty for GET).
using ClashTransport = std::function<void(const std::string& method, const std::string& path, const std::string& body,
    std::function<void(bool ok, const std::string& error, const ehud::data::Json& json)> completion)>;

class ClashModel {
public:
    ClashModel();
    const ClashState& state() const noexcept { return state_; }
    const std::string& error() const noexcept { return error_; }
    // The prototype's clashProxyPending keys: "refresh", "mode", "config",
    // "select:<group>", "delay:<group>".
    bool pending(std::string_view key) const;
    std::uint64_t revision() const noexcept { return revision_; }
    const std::map<std::string, std::string>& snapshots() const noexcept { return snapshots_; }
    std::string snapshot(std::string_view key, std::string_view fallback = {}) const;
    void setSnapshot(std::string key, std::string value);
    // Replacing the transport drops every in-flight request's effect.
    void setTransport(ClashTransport transport);
    bool connectedTransport() const noexcept { return bool(transport_); }
    void refresh();
    void setMode(const std::string& mode);
    void select(const std::string& group, const std::string& name);
    void testDelay(const std::string& group, const std::string& name = {});
    void importYaml(const std::string& yaml);
    void clientAction(const std::string& action, const std::string& id = {}, const std::string& value = {});
    const std::vector<ClashProfile>& profiles() const noexcept { return profiles_; }
    const std::vector<ClashLogEntry>& logs() const noexcept { return logs_; }
    std::vector<ClashConnection> connections() const; // the ones not closed yet
    void closeConnection(const std::string& id);
    void closeAllConnections();
    std::function<void()> onChanged;
private:
    ClashState state_;
    std::string error_;
    std::set<std::string> pending_;
    std::uint64_t revision_{}, generation_{};
    std::map<std::string, std::string> snapshots_;
    ClashTransport transport_;
    std::vector<ClashProfile> profiles_;
    std::vector<ClashLogEntry> logs_;
    std::vector<ClashConnection> connections_;
    std::set<std::string> closed_;
    bool begin(std::string_view key);
    void finish(std::string_view key);
    void failed(std::string_view key, const std::string& error);
    void applyState(const ehud::data::Json& json);
    void applySelect(const std::string& group, const std::string& now);
    void standIn();
    void notify();
};

} // namespace endfield::modules::startmenu
