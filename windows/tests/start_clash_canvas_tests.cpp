#include "modules/start_clash_canvas.hpp"
#include "tests/hud_design_oracle.hpp"
#include <iostream>
#include <stdexcept>

namespace s = endfield::modules::startmenu;
namespace d = endfield::modules::design;
namespace {
using ehud::data::Json;
unsigned checks{};
void check(bool value, const char* why) {
    ++checks;
    if (!value) throw std::runtime_error(why);
}
bool hasSuffix(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}
const d::Layer* findLayer(const d::Layer& layer, std::string_view suffix) {
    if (hasSuffix(layer.id(), suffix)) return &layer;
    for (const auto* child : layer.children()) if (const auto* found = findLayer(*child, suffix)) return found;
    return nullptr;
}
d::Control* findControl(d::Canvas& canvas, std::string_view suffix) {
    for (auto* control : canvas.page().controls()) if (hasSuffix(control->id(), suffix)) return control;
    return nullptr;
}
bool anyControl(d::Canvas& canvas, std::string_view fragment) {
    for (auto* control : canvas.page().controls()) if (control->id().find(fragment) != std::string::npos) return true;
    return false;
}
void configureContext(d::Context& context) {
    d::Context::Appearance appearance;
    appearance.language = endfield::core::Language::simplifiedChinese;
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
}

// The /api/clash service stand-in: requests queue up, the test delivers each
// completion by hand (nothing here touches a network or a real core).
struct FakeClashService {
    struct Request {
        std::string method, path, body;
        std::function<void(bool, const std::string&, const Json&)> completion;
    };
    std::vector<Request> requests;
    const char* stateJson = R"({"ready":true,"running":true,"managed":true,"mode":"rule","version":"1.2.3",)"
        R"("groups":[{"name":"PROXY","type":"Selector","now":"HK-01","selectable":true,)"
        R"("options":[{"name":"HK-01","type":"Shadowsocks","delay":42,"alive":true},)"
        R"({"name":"JP-01","type":"VMess","delay":0,"alive":false}]}]})";
    s::ClashTransport transport() {
        return [this](const std::string& method, const std::string& path, const std::string& body,
            std::function<void(bool, const std::string&, const Json&)> completion) {
            requests.push_back({method, path, body, std::move(completion)});
        };
    }
    void deliver(std::size_t index, bool ok, const std::string& error, const Json& json) {
        requests.at(index).completion(ok, error, json);
    }
};

void tabsAndHeader() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    configureContext(context);
    s::ClashModel model;
    s::StartClashCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    check(canvas.header().titleTexts().first == "常规", "General is the first tab's title");
    unsigned tabs = 0;
    for (auto* control : canvas.page().controls()) if (hasSuffix(control->id(), "clash.tabs:0") || hasSuffix(control->id(), "clash.tabs:1")
        || hasSuffix(control->id(), "clash.tabs:2") || hasSuffix(control->id(), "clash.tabs:3")
        || hasSuffix(control->id(), "clash.tabs:4") || hasSuffix(control->id(), "clash.tabs:5")) ++tabs;
    check(tabs == 6, "Six Clash tabs exist");
    const auto* backdrop = findLayer(canvas.root(), "clash.backdrop");
    const auto& channels = backdrop && backdrop->content() ? (*backdrop->content())["backgroundColor"]["sRGB"].array() : Json::Array{};
    check(backdrop && channels.size() == 4 && channels[0].number() == 0 && channels[3].number() == 0, "The Clash centre backdrop is fully transparent");
    // Every tab builds its stagger and scroll area without throwing.
    const std::array<const char*, 6> titles{"常规", "代理", "配置", "日志", "连接", "设置"};
    for (int index = 0; index < 6; ++index) {
        canvas.setTab(index);
        check(canvas.tab() == index && canvas.header().titleTexts().first == titles[std::size_t(index)], "The header title follows the selected tab");
        check(!canvas.page().scrollAreas().empty() && !canvas.page().staggered().empty(), "Each tab builds a scroll area and a stagger");
    }
    auto* proxies = findControl(canvas, "clash.tabs:1");
    check(proxies != nullptr, "The proxies tab is a control");
    proxies->activate();
    check(canvas.tab() == 1 && canvas.header().titleTexts().first == "代理", "Activating a tab swaps the page and the title");
}

void offlineProxies() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    configureContext(context);
    s::ClashModel model;
    s::StartClashCanvas canvas(context, model);
    canvas.setTab(1);
    canvas.show(1); // shown but not active: no refresh ran, the core stays offline
    check(!model.state().ready, "Without a transport the model starts offline");
    check(findControl(canvas, "clash.proxies.offline") != nullptr && findControl(canvas, "clash.proxies.retry") != nullptr,
        "Offline proxies show the empty state with a retry");
    check(!anyControl(canvas, "clash.node."), "Offline proxies list no nodes");
    auto* retry = findControl(canvas, "clash.proxies.retry");
    retry->activate();
    check(model.state().ready && model.state().version == "stand-in" && !model.state().groups.empty(),
        "The retry falls back to the stand-in state");
    check(findControl(canvas, "clash.proxies.retry") == nullptr && findControl(canvas, "clash.node.PROXY.HK-01") != nullptr,
        "The stand-in state replaces the empty state with node rows");
    auto* mode = findControl(canvas, "clash.mode.global");
    check(mode != nullptr, "The mode buttons exist");
    mode->activate();
    check(model.state().mode == "global", "A mode button switches the stand-in mode");
    auto* node = findControl(canvas, "clash.node.PROXY.JP-01");
    check(node != nullptr, "A node is a nav row");
    node->activate();
    check(model.state().groups[0].now == "JP-01", "Selecting a node updates the stand-in group");
    auto* test = findControl(canvas, "clash.testAll.PROXY");
    check(test != nullptr, "Each group has a test-all button");
    test->activate();
    check(model.state().groups[0].options[2].delay > 0 && model.state().groups[0].options[2].alive,
        "The stand-in delay test fills delays");
}

void transportFlow() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    configureContext(context);
    FakeClashService service;
    s::ClashModel model;
    model.setTransport(service.transport());
    check(model.profiles().empty() && model.logs().empty() && model.connections().empty(), "Production transport drops all example profiles, logs and connections");
    s::StartClashCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    check(service.requests.size() == 1 && service.requests[0].method == "GET" && service.requests[0].path == "/api/clash/state",
        "Activation refreshes through GET /api/clash/state");
    check(model.pending("refresh") && !model.state().ready, "The refresh stays pending until the completion runs");
    const auto revision = model.revision();
    service.deliver(0, true, {}, Json::parse(service.stateJson));
    check(!model.pending("refresh") && model.revision() > revision, "The completion clears the pending flag and bumps the revision");
    const auto& state = model.state();
    check(state.ready && state.running && state.managed && state.version == "1.2.3" && state.groups.size() == 1,
        "The state JSON populates the model");
    check(state.groups[0].options.size() == 2 && state.groups[0].options[0].delay == 42 && !state.groups[0].options[1].alive,
        "Group options parse with delays and liveness");
    canvas.setTab(1);
    check(findControl(canvas, "clash.node.PROXY.JP-01") != nullptr, "The delivered state renders node rows");
    auto* node = findControl(canvas, "clash.node.PROXY.JP-01");
    node->activate();
    check(service.requests.size() == 2 && service.requests[1].method == "PUT" && service.requests[1].path == "/api/clash/proxies/select"
        && service.requests[1].body.find("\"group\":\"PROXY\"") != std::string::npos
        && service.requests[1].body.find("\"name\":\"JP-01\"") != std::string::npos,
        "Selecting a node issues PUT /proxies/select with group and name");
    check(model.pending("select:PROXY"), "The select stays pending");
    findControl(canvas, "clash.node.PROXY.HK-01")->activate();
    check(service.requests.size() == 2, "A second select in the same group is guarded while one is pending");
    service.deliver(1, true, {}, Json::parse(R"({"now":"JP-01"})"));
    check(model.state().groups[0].now == "JP-01" && !model.pending("select:PROXY"), "The select completion updates the group's now");
    findControl(canvas, "clash.mode.global")->activate();
    check(service.requests.size() == 3 && service.requests[2].method == "PUT" && service.requests[2].path == "/api/clash/mode"
        && service.requests[2].body.find("\"mode\":\"global\"") != std::string::npos, "A mode button issues PUT /mode");
    service.deliver(2, true, {}, Json::parse(R"({"mode":"global"})"));
    check(model.state().mode == "global" && model.state().ready, "The mode completion applies the returned mode");
    findControl(canvas, "clash.testAll.PROXY")->activate();
    check(service.requests.size() == 4 && service.requests[3].method == "GET"
        && service.requests[3].path == "/api/clash/proxies/delay?group=PROXY&timeout=5000", "Test-all issues the delay query");
    service.deliver(3, true, {}, Json::parse(R"({"delays":{"JP-01":97,"HK-01":55}})"));
    check(model.state().groups[0].options[0].delay == 55 && model.state().groups[0].options[1].delay == 97
        && model.state().groups[0].options[1].alive, "The delay completion merges delays by node name");
    model.importYaml("mixed-port: 7890");
    check(service.requests.size() == 5 && service.requests[4].method == "POST" && service.requests[4].path == "/api/clash/config"
        && service.requests[4].body.find("mixed-port") != std::string::npos, "Import issues POST /config with the YAML");
    service.deliver(4, true, {}, Json::parse(service.stateJson));
    check(model.state().version == "1.2.3" && !model.pending("config"), "The config completion replaces the state");
    model.refresh();
    service.deliver(5, false, "boom", {});
    check(!model.state().ready && !model.state().running && model.error() == "boom", "A failed refresh marks the core offline with the error");
    check(findControl(canvas, "clash.proxies.retry") != nullptr && findLayer(canvas.root(), "clash.proxies.error") != nullptr,
        "The failure re-renders the offline state and the error row");
}

void liveConnectionReadback() {
    FakeClashService service;
    s::ClashModel model;model.setTransport(service.transport());model.refresh();
    const auto live=Json::parse(R"({"ready":true,"running":true,"mode":"global","version":"live","groups":[],"controller":"http://127.0.0.1:1234","settings":{"port":7899,"allowLan":false,"ipv6":true,"logLevel":"info"},"logs":[{"clock":"12:00","level":"INFO","message":"real event"}],"connections":[{"id":"real-1","host":"example.test:443","detail":"TCP"}]})");
    service.deliver(0,true,{},live);
    check(model.connections().size()==1&&model.logs().size()==1&&model.snapshot("proxy.port")=="7899", "Live connections, logs and listening port replace fixture data");
    model.closeConnection("real-1");
    check(model.connections().size()==1&&service.requests.back().method=="DELETE"&&service.requests.back().path=="/api/clash/connections/real-1", "Closing a live connection waits for its controller request");
    service.deliver(1,false,"rejected",{});
    check(model.connections().size()==1&&model.error()=="rejected", "Rejected close preserves the live connection");
    model.closeAllConnections();
    auto empty=live;empty["connections"]=Json::Array{};
    service.deliver(2,true,{},empty);
    check(model.connections().empty()&&model.error().empty(), "Confirmed close applies the controller readback");
}
void clientOperations(){
    FakeClashService service;s::ClashModel model;model.setTransport(service.transport());model.refresh();
    auto state=Json::parse(R"({"ready":true,"running":true,"groups":[],"client":{"connected":true,"systemProxy":true,"tun":false,"profiles":[{"id":"one.yml","name":"Actual","detail":"Current","remote":true,"selected":true}]}})");
    service.deliver(0,true,{},state);
    check(model.state().clientConnected&&model.state().systemProxy&&model.profiles().size()==1&&model.profiles()[0].selected,"Native model loads real client switches and subscriptions");
    model.clientAction("tun",{},"on");
    check(model.pending("client")&&!model.state().tun&&service.requests.back().path=="/api/clash/client","Client switch waits for CFW readback");
    const auto count=service.requests.size();model.refresh();model.clientAction("systemProxy",{},"off");
    check(service.requests.size()==count,"Refresh and concurrent client mutation wait for the outstanding operation");
    service.deliver(1,false,"TUN_NOT_ACTIVE",{});
    check(!model.state().tun&&model.error()=="TUN_NOT_ACTIVE"&&!model.pending("client"),"Failed TUN remains at its previous confirmed state with an error");
    model.clientAction("rename","one.yml","Renamed");state["client"]["profiles"]=Json::Array{Json::parse(R"({"id":"one.yml","name":"Renamed","remote":true,"selected":true})")};
    service.deliver(2,true,{},state);
    check(model.profiles()[0].name=="Renamed"&&model.error().empty(),"Confirmed CFW rename updates the native subscription list");
    endfield::tests::design_oracle::FakeMeasurer measurer;d::Context context(measurer,d::asciiUppercase);configureContext(context);
    s::StartClashCanvas canvas(context,model);canvas.show(1);canvas.setActive(true,1);
    auto* tun=dynamic_cast<d::Toggle*>(findControl(canvas,"clash.toggle.tun"));
    check(tun&&tun->enabled()&&!tun->isOn(),"Connected CFW enables the actual native TUN control");
    tun->activate();const auto index=service.requests.size()-1;
    check(model.pending("client")&&service.requests[index].body.find("tun")!=std::string::npos,"Native TUN control dispatches the client adapter action");
    check(!findControl(canvas,"clash.toggle.systemProxy")->enabled(),"Switches disable while the client confirms a mutation");
    state["client"]["tun"]=Json(true);service.deliver(index,true,{},state);
    canvas.setTab(2);
    check(findControl(canvas,"clash.client.url")&&findControl(canvas,"clash.client.add"),"Native subscription manager provides an actual URL field and add action");
    check(findControl(canvas,"clash.profile.update.one.yml")->enabled()&&!findControl(canvas,"clash.profile.remove.one.yml")->enabled(),"Subscription update is available and removing the active profile is disabled");
    const auto requestsBeforeSource=service.requests.size();
    findControl(canvas,"clash.source.local")->activate();
    check(findControl(canvas,"clash.client.url")==nullptr&&findControl(canvas,"clash.local.hint")!=nullptr,"Free/local source does not require or display a subscription URL");
    check(service.requests.size()==requestsBeforeSource&&model.profiles()[0].selected,"Choosing a source only changes the view and preserves the current CFW profile");
    findControl(canvas,"clash.source.subscription")->activate();
    check(findControl(canvas,"clash.client.url")&&findControl(canvas,"clash.profile.one.yml"),"Returning to subscriptions restores the real URL controls and remote profile list");
    model.refresh();const auto external=service.requests.size()-1;
    state["client"]["profiles"]=Json::Array{Json::parse(R"({"id":"free.yml","name":"Free configuration","remote":false,"selected":true})")};
    service.deliver(external,true,{},state);
    check(findControl(canvas,"clash.local.hint")&&!findControl(canvas,"clash.client.url"),"A profile change made in CFW automatically follows the current free/local source");
    auto* localRefresh=findControl(canvas,"clash.action.refreshLocal");
    check(localRefresh&&localRefresh->enabled(),"Active free/local YAML exposes the real refresh action");
    localRefresh->activate();const auto localRequest=service.requests.size()-1;
    check(service.requests[localRequest].body.find("refreshLocal")!=std::string::npos&&service.requests[localRequest].body.find("free.yml")!=std::string::npos,"Local refresh dispatches the active profile id without a subscription URL");
    check(!findControl(canvas,"clash.action.refreshLocal")->enabled(),"Local refresh disables while waiting for the client");
    state["client"]["localRefresh"]=Json::parse(R"({"id":"free.yml","at":"2026-11-22T06:00:00.000Z"})");service.deliver(localRequest,true,{},state);
    check(model.snapshot("client.localRefresh.at")=="2026-11-22T06:00:00.000Z"&&findControl(canvas,"clash.action.refreshLocal")->enabled(),"Successful core/client readback publishes the refresh time and re-enables refresh");
    model.refresh();const auto remoteAgain=service.requests.size()-1;
    state["client"]["profiles"]=Json::Array{Json::parse(R"({"id":"remote.yml","name":"Subscription","remote":true,"selected":true})")};
    service.deliver(remoteAgain,true,{},state);
    check(findControl(canvas,"clash.client.url")&&!findControl(canvas,"clash.local.hint"),"Switching CFW to a subscription automatically selects the URL source");
}

void toggleSnapshot() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    configureContext(context);
    s::ClashModel model;
    s::StartClashCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    auto* toggle = dynamic_cast<d::Toggle*>(findControl(canvas, "clash.toggle.allowLan"));
    check(toggle != nullptr && toggle->isOn(), "Allow LAN defaults to on");
    const auto revision = model.revision();
    toggle->activate();
    check(model.snapshot("proxy.setAllowLan") == "关闭" && model.revision() > revision, "A toggle flip writes its snapshot and bumps the revision");
    toggle = dynamic_cast<d::Toggle*>(findControl(canvas, "clash.toggle.allowLan"));
    check(toggle != nullptr && !toggle->isOn(), "The re-rendered toggle reads the snapshot back");
    toggle->activate();
    check(model.snapshot("proxy.setAllowLan") == "开启", "Flipping again writes the on value");
}

void profilesLogsConnections() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    configureContext(context);
    s::ClashModel model;
    s::StartClashCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    canvas.setTab(2);
    findControl(canvas, "clash.import")->activate();
    check(context.overlay().toastState().current() && context.overlay().toastState().current()->title == "导入不可用",
        "Import without a host hook toasts that it is unavailable");
    bool imported = false;
    canvas.onImportYaml = [&imported] { imported = true; };
    findControl(canvas, "clash.import")->activate();
    check(imported, "The host import hook runs when wired");
    auto* field = dynamic_cast<d::TextField*>(findControl(canvas, "clash.subscription"));
    check(field != nullptr, "Profiles have a subscription field");
    field->onChange("https://example.com/sub");
    field->onCommit("https://example.com/sub");
    check(model.snapshot("proxy.subscriptionUrl") == "https://example.com/sub", "Committing the field stores the subscription URL");
    check(findControl(canvas, "clash.profile.desktop-a") != nullptr, "Profile cards render");
    findControl(canvas, "clash.profile.subscription-b")->activate();
    check(model.snapshot("proxy.applyProfile") == "机场订阅 B", "A profile card applies its profile");

    canvas.setTab(3);
    check(findControl(canvas, "clash.log.0") != nullptr && findControl(canvas, "clash.log.3") != nullptr, "Log rows render");
    auto* filter = findControl(canvas, "clash.logFilter");
    filter->activate();
    check(canvas.menuOpen(), "The log filter opens its menu");
    canvas.closeMenu();
    model.setSnapshot("proxy.logFilter", "警告");
    check(findControl(canvas, "clash.log.0") != nullptr && findControl(canvas, "clash.log.1") == nullptr, "The filter keeps only the matching level");
    findControl(canvas, "clash.clearLog")->activate();
    check(model.snapshot("proxy.clearLog") == "已清空" && findControl(canvas, "clash.logs.empty") != nullptr, "Clear empties the log list");
    check(!findControl(canvas, "clash.clearLog")->enabled(), "Clear disables once cleared");

    canvas.setTab(4);
    check(model.connections().size() == 3 && findControl(canvas, "clash.connection.c1") != nullptr, "Connection rows render");
    findControl(canvas, "clash.connection.c1")->activate();
    check(context.overlay().isConfirming() && model.connections().size() == 3, "Closing a connection asks first");
    context.overlay().decide(d::ConfirmState::Decision::confirm);
    check(model.connections().size() == 2 && findControl(canvas, "clash.connection.c1") == nullptr, "Confirming closes the connection");
    findControl(canvas, "clash.closeAll")->activate();
    check(context.overlay().isConfirming(), "Close-all asks too");
    context.overlay().decide(d::ConfirmState::Decision::confirm);
    check(model.connections().empty() && findControl(canvas, "clash.connections.empty") != nullptr, "Close-all empties the list");
}
} // namespace

int main() {
    try {
        tabsAndHeader();
        offlineProxies();
        transportFlow();
        liveConnectionReadback();
        clientOperations();
        toggleSnapshot();
        profilesLogsConnections();
        std::cout << "PASS " << checks << " start clash canvas checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
