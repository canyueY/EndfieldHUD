#include "modules/start_clash_model.hpp"
#include <algorithm>
#include <initializer_list>
#include <utility>

namespace endfield::modules::startmenu {
namespace {
using ehud::data::Json;

std::string trimmed(std::string_view value) {
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; };
    while (!value.empty() && space(value.front())) value.remove_prefix(1);
    while (!value.empty() && space(value.back())) value.remove_suffix(1);
    return std::string(value);
}
// URLSearchParams of the prototype's delay query: UTF-8 bytes percent-encoded.
std::string urlEncoded(std::string_view value) {
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string out;
    for (const unsigned char c : value) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') out += char(c);
        else { out += '%'; out += digits[c >> 4]; out += digits[c & 15]; }
    }
    return out;
}
std::string body(std::initializer_list<std::pair<const std::string, Json>> fields) {
    Json::Object object;
    for (const auto& [key, value] : fields) object[key] = value;
    return Json(std::move(object)).encode();
}
std::string stringField(const Json& json, std::string_view key) {
    const auto& value = json[key];
    return value.isString() ? value.string() : std::string();
}
bool boolField(const Json& json, std::string_view key, bool fallback) {
    const auto& value = json[key];
    return value.isBool() ? value.boolean() : fallback;
}
std::vector<ClashGroup> standInGroups() {
    return {
        {"PROXY", "Selector", "HK-01", true, {{"HK-01", "Shadowsocks", 42, true}, {"HK-02", "Shadowsocks", 118, true}, {"JP-01", "VMess", 0, false}, {"DIRECT", "Direct", 0, true}}},
        {"AUTO", "URLTest", "JP-01", false, {{"JP-01", "VMess", 96, true}, {"US-01", "Trojan", 210, true}}},
        {"FINAL", "Selector", "PROXY", true, {{"PROXY", "Group", 0, true}, {"DIRECT", "Direct", 0, true}}},
    };
}
} // namespace

ClashModel::ClashModel() {
    profiles_ = {
        {"desktop-a", "桌面配置 A", "本地 YAML · 今天 09:41"},
        {"subscription-b", "机场订阅 B", "https://example.com/sub · 昨天 22:10"},
    };
    logs_ = {
        {"09:41:02", "INFO", "Clash 核心已启动"},
        {"09:41:03", "DEBUG", "规则集加载完成 · 1284 条"},
        {"09:41:07", "WARN", "节点 HK-02 延迟偏高"},
        {"09:42:11", "ERROR", "订阅更新失败 · 超时"},
    };
    connections_ = {
        {"c1", "github.com:443", "DIRECT · TCP · 1.2 MB"},
        {"c2", "api.example.com:443", "PROXY · TCP · 86 KB"},
        {"c3", "cdn.example.org:80", "REJECT · UDP · 0 KB"},
    };
}

bool ClashModel::pending(std::string_view key) const { return pending_.count(std::string(key)) != 0; }
std::string ClashModel::snapshot(std::string_view key, std::string_view fallback) const {
    const auto it = snapshots_.find(std::string(key));
    return it != snapshots_.end() ? it->second : std::string(fallback);
}
void ClashModel::setSnapshot(std::string key, std::string value) {
    const auto it = snapshots_.find(key);
    if (it != snapshots_.end() && it->second == value) return;
    snapshots_[std::move(key)] = std::move(value);
    ++revision_;
    notify();
}
void ClashModel::setTransport(ClashTransport transport) {
    transport_ = std::move(transport);
    ++generation_;
    pending_.clear();
    if (transport_) { state_ = {}; profiles_.clear(); logs_.clear(); connections_.clear(); closed_.clear(); snapshots_.clear(); }
}

bool ClashModel::begin(std::string_view key) {
    if (pending(std::string(key))) return false;
    pending_.emplace(key);
    return true;
}
void ClashModel::finish(std::string_view key) {
    pending_.erase(std::string(key));
    ++revision_;
    notify();
}
void ClashModel::failed(std::string_view key, const std::string& error) {
    error_ = error.empty() ? "核心操作失败" : error;
    finish(key);
}
void ClashModel::notify() { if (onChanged) onChanged(); }

void ClashModel::standIn() {
    state_.ready = true;
    state_.running = true;
    state_.version = "stand-in";
    if (state_.groups.empty()) state_.groups = standInGroups();
    error_.clear();
}
// /state and /config return the whole state (clash-runtime.js).
void ClashModel::applyState(const Json& json) {
    ClashState next;
    next.ready = boolField(json, "ready", false);
    next.running = boolField(json, "running", false);
    next.managed = boolField(json, "managed", false);
    next.mode = stringField(json, "mode");
    if (next.mode.empty()) next.mode = "rule";
    next.version = stringField(json, "version");
    if (json["groups"].isArray()) {
        for (const auto& entry : json["groups"].array()) {
            ClashGroup group;
            group.name = stringField(entry, "name");
            group.type = stringField(entry, "type");
            group.now = stringField(entry, "now");
            group.selectable = boolField(entry, "selectable", true);
            if (entry["options"].isArray()) {
                for (const auto& node : entry["options"].array()) {
                    ClashOption option;
                    option.name = stringField(node, "name");
                    option.type = stringField(node, "type");
                    option.delay = node["delay"].isNumber() ? int(node["delay"].number()) : 0;
                    option.alive = boolField(node, "alive", true);
                    group.options.push_back(std::move(option));
                }
            }
            next.groups.push_back(std::move(group));
        }
    }
    state_ = std::move(next);
    if (transport_) {
        const auto& client=json["client"];
        state_.clientConnected=boolField(client,"connected",false);
        state_.systemProxy=boolField(client,"systemProxy",false);
        state_.tun=boolField(client,"tun",false);
        const auto activeSource=[](const auto& profiles){
            const auto p=std::find_if(profiles.begin(),profiles.end(),[](const auto& p){return p.selected;});
            return p==profiles.end()?std::string():p->id+(p->remote?"/subscription":"/local");
        };
        const auto previousSource=activeSource(profiles_);
        profiles_.clear();
        if(client["profiles"].isArray())for(const auto& p:client["profiles"].array())profiles_.push_back({stringField(p,"id"),stringField(p,"name"),stringField(p,"detail"),boolField(p,"remote",false),boolField(p,"selected",false)});
        // A temporary browsing choice must not hide a profile change made in
        // CFW itself (including changes from URL subscriptions to local files).
        if(activeSource(profiles_)!=previousSource)snapshots_.erase("client.source");
        const auto& refreshed=client["localRefresh"];
        snapshots_["client.localRefresh.id"]=stringField(refreshed,"id");
        snapshots_["client.localRefresh.at"]=stringField(refreshed,"at");
        if (json["connections"].isArray()) {
            connections_.clear(); closed_.clear();
            for (const auto& item : json["connections"].array()) connections_.push_back({stringField(item,"id"),stringField(item,"host"),stringField(item,"detail")});
        }
        if (json["logs"].isArray()) {
            logs_.clear();
            for (const auto& item : json["logs"].array()) logs_.push_back({stringField(item,"clock"),stringField(item,"level"),stringField(item,"message")});
        }
        snapshots_["proxy.controller"] = stringField(json,"controller");
        const auto& settings = json["settings"];
        if (settings["port"].isNumber()) snapshots_["proxy.port"] = std::to_string(int(settings["port"].number()));
        snapshots_["proxy.setAllowLan"] = boolField(settings,"allowLan",false) ? "开启" : "关闭";
        snapshots_["proxy.setIPv6"] = boolField(settings,"ipv6",false) ? "开启" : "关闭";
        snapshots_["proxy.setLogLevel"] = stringField(settings,"logLevel");
    }
    error_.clear();
}

void ClashModel::refresh() {
    if(pending("client"))return;
    if (!transport_) { standIn(); finish("refresh"); return; }
    if (!begin("refresh")) return;
    const auto generation = generation_;
    transport_("GET", "/api/clash/state", {}, [this, generation](bool ok, const std::string& error, const Json& json) {
        if (generation != generation_) return;
        if (ok) applyState(json);
        else { state_.ready = false; state_.running = false; error_ = error.empty() ? "无法连接 Clash 控制器" : error; }
        finish("refresh");
    });
}
void ClashModel::clientAction(const std::string& action,const std::string& id,const std::string& value){
    if(!transport_||!state_.clientConnected||pending("client"))return;
    // A state request started before this mutation must not overwrite its readback.
    ++generation_;pending_.clear();begin("client");
    ++revision_;notify();
    const auto generation=generation_;
    transport_("POST","/api/clash/client",body({{"action",Json(action)},{"id",Json(id)},{"value",Json(value)}}),
        [this,generation](bool ok,const std::string& error,const Json& json){
            if(generation!=generation_)return;
            if(ok){applyState(json);finish("client");}
            else failed("client",error);
        });
}
void ClashModel::setMode(const std::string& mode) {
    if (!transport_) { state_.mode = mode; standIn(); finish("mode"); return; }
    if (!begin("mode")) return;
    const auto generation = generation_;
    transport_("PUT", "/api/clash/mode", body({{"mode", Json(mode)}}), [this, generation](bool ok, const std::string& error, const Json& json) {
        if (generation != generation_) return;
        if (ok) {
            const auto result = stringField(json, "mode");
            if (!result.empty()) state_.mode = result;
            state_.ready = true; state_.running = true;
            error_.clear();
            finish("mode");
        } else failed("mode", error);
    });
}
void ClashModel::applySelect(const std::string& group, const std::string& now) {
    const auto it = std::find_if(state_.groups.begin(), state_.groups.end(), [&](const ClashGroup& item) { return item.name == group; });
    if (it != state_.groups.end()) it->now = now;
}
void ClashModel::select(const std::string& group, const std::string& name) {
    if (!transport_) { standIn(); applySelect(group, name); finish("select:" + group); return; }
    const auto key = "select:" + group;
    if (!begin(key)) return;
    const auto generation = generation_;
    // The completion may arrive after this call returns: capture the group by value.
    transport_("PUT", "/api/clash/proxies/select", body({{"group", Json(group)}, {"name", Json(name)}}),
        [this, generation, key, group](bool ok, const std::string& error, const Json& json) {
            if (generation != generation_) return;
            if (ok) { applySelect(group, stringField(json, "now")); error_.clear(); finish(key); }
            else failed(key, error);
        });
}
void ClashModel::testDelay(const std::string& group, const std::string& name) {
    const auto key = "delay:" + group;
    if (!transport_) {
        standIn();
        const auto it = std::find_if(state_.groups.begin(), state_.groups.end(), [&](const ClashGroup& item) { return item.name == group; });
        if (it != state_.groups.end()) {
            int index = 0;
            for (auto& option : it->options) {
                if (name.empty() || option.name == name) { option.delay = 36 + (index * 37) % 180; option.alive = true; }
                ++index;
            }
        }
        finish(key);
        return;
    }
    if (!begin(key)) return;
    auto path = "/api/clash/proxies/delay?group=" + urlEncoded(group) + "&timeout=5000";
    if (!name.empty()) path += "&name=" + urlEncoded(name);
    const auto generation = generation_;
    transport_("GET", path, {}, [this, generation, key, group](bool ok, const std::string& error, const Json& json) {
        if (generation != generation_) return;
        if (ok) {
            const auto& delays = json["delays"];
            const auto it = std::find_if(state_.groups.begin(), state_.groups.end(), [&](const ClashGroup& item) { return item.name == group; });
            if (it != state_.groups.end() && delays.isObject()) {
                for (auto& option : it->options) {
                    const auto& value = delays[option.name];
                    if (value.isNumber()) { option.delay = int(value.number()); option.alive = true; }
                }
            }
            error_.clear();
            finish(key);
        } else failed(key, error);
    });
}
void ClashModel::importYaml(const std::string& yaml) {
    if (!transport_) {
        if (trimmed(yaml).empty()) { error_ = "配置为空"; finish("config"); return; }
        standIn();
        finish("config");
        return;
    }
    if (!begin("config")) return;
    const auto generation = generation_;
    transport_("POST", "/api/clash/config", body({{"yaml", Json(yaml)}}), [this, generation](bool ok, const std::string& error, const Json& json) {
        if (generation != generation_) return;
        if (ok) { applyState(json); finish("config"); }
        else failed("config", error);
    });
}

std::vector<ClashConnection> ClashModel::connections() const {
    std::vector<ClashConnection> active;
    for (const auto& connection : connections_)
        if (!closed_.count(connection.id)) active.push_back(connection);
    return active;
}
void ClashModel::closeConnection(const std::string& id) {
    if (transport_) {
        const auto key = "close:" + id;
        if (!begin(key)) return;
        const auto generation = generation_;
        transport_("DELETE", "/api/clash/connections/" + urlEncoded(id), {}, [this,generation,key](bool ok,const std::string& error,const Json& json){
            if(generation!=generation_)return;
            if(ok){applyState(json);finish(key);}else failed(key,error);
        });
        return;
    }
    const auto it = std::find_if(connections_.begin(), connections_.end(), [&](const ClashConnection& item) { return item.id == id; });
    if (it == connections_.end() || closed_.count(id)) return;
    closed_.insert(id);
    ++revision_;
    notify();
}
void ClashModel::closeAllConnections() {
    if (transport_) {
        if (!begin("closeAll")) return;
        const auto generation = generation_;
        transport_("DELETE", "/api/clash/connections", {}, [this,generation](bool ok,const std::string& error,const Json& json){
            if(generation!=generation_)return;
            if(ok){applyState(json);finish("closeAll");}else failed("closeAll",error);
        });
        return;
    }
    if (connections().empty()) return;
    for (const auto& connection : connections_) closed_.insert(connection.id);
    ++revision_;
    notify();
}

} // namespace endfield::modules::startmenu
