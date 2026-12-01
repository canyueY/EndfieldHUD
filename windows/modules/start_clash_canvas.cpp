#include "modules/start_clash_canvas.hpp"
#include "modules/start_menu.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace endfield::modules::startmenu {
namespace d = design;
namespace {
struct TabTitle {
    std::string_view en, zh, ja, ko;
};
constexpr std::array<TabTitle, 6> tabTitles{{
    {"General", "常规", "一般", "일반"},
    {"Proxies", "代理", "プロキシ", "프록시"},
    {"Profiles", "配置", "プロファイル", "프로필"},
    {"Logs", "日志", "ログ", "로그"},
    {"Connections", "连接", "接続", "연결"},
    {"Settings", "设置", "設定", "설정"},
}};

std::string trClash(core::Language lang, std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
    return startMenuText(lang, en, zh, ja, ko);
}

std::string trimmed(const std::string& value) {
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; };
    std::string_view view(value);
    while (!view.empty() && space(view.front())) view.remove_prefix(1);
    while (!view.empty() && space(view.back())) view.remove_suffix(1);
    return std::string(view);
}
} // namespace

StartClashCanvas::StartClashCanvas(d::Context& context, ClashModel& model)
    : Canvas(core::Module::display, context), model_(&model) {
    model_->onChanged = [this] {
        if (isShown()) { catchUpClock(); rerender(); }
        else deferRerender();
    };
}
StartClashCanvas::~StartClashCanvas() { model_->onChanged = nullptr; }

void StartClashCanvas::didActivate() { model_->refresh(); scheduleRefresh(); }
void StartClashCanvas::didDeactivate() { if (refreshTimer_) cancel(refreshTimer_); }
void StartClashCanvas::willLeave() { didDeactivate(); }
void StartClashCanvas::scheduleRefresh() {
    if (!model_->connectedTransport()) return;
    if (!refreshTimer_) refreshTimer_ = timerGroup();
    cancel(refreshTimer_);
    after(3, refreshTimer_, [this] { if (isShown()) { if (!editingText()) model_->refresh(); scheduleRefresh(); } });
}
void StartClashCanvas::resetSession() {
    tab_ = 0;
    drafts_.clear();
    Canvas::resetSession();
}
void StartClashCanvas::setTab(int index) {
    index = std::clamp(index, 0, int(tabTitles.size()) - 1);
    if (index == tab_) return;
    const double direction = index > tab_ ? 1 : -1;
    tab_ = index;
    if (isShown()) navigate(direction);
    else deferRerender();
}

void StartClashCanvas::buildPage(d::Page& page) {
    const auto lang = env().language;
    const auto& live = model_->state();
    std::string counter;
    switch (tab_) {
    case 1: counter = std::to_string(live.groups.size()); break;
    case 2: counter = std::to_string(model_->profiles().size()); break;
    case 3: counter = std::to_string(shownLogs().size()); break;
    case 4: counter = std::to_string(model_->connections().size()); break;
    case 5: counter = "6"; break;
    default: counter = model_->connectedTransport() ? "10" : "13"; break;
    }
    const auto& curTab = tabTitles[std::size_t(tab_)];
    const std::string tabLocalized = trClash(lang, curTab.en, curTab.zh, curTab.ja, curTab.ko);
    header().configure({"CLASH"}, "NET-02", d::ModuleTitle{std::string(curTab.en), std::string(curTab.zh), tabLocalized}, counter, false);
    auto& backdrop = page.makeLayer("clash.backdrop");
    backdrop.setFrame(d::metric::box);
    d::setBackground(backdrop, centerPanelDarkBackdrop);
    page.layer().add(backdrop);

    std::vector<d::Tabs::Title> titles;
    for (const auto& t : tabTitles) titles.push_back({trClash(lang, t.en, t.zh, t.ja, t.ko), std::nullopt});
    auto& tabs = page.makeTabs("clash.tabs", std::move(titles), tab_, d::metric::boxWidth);
    tabs.onSelect = [this](int index, double direction) { tab_ = index; navigate(direction); };
    tabs.layer().setOrigin({0, d::metric::headerHeight});
    page.layer().add(tabs.layer());
    page.tabs = &tabs;
    page.add(tabs.controls());
    page.stagger(tabs.layer());

    const double top = d::metric::headerHeight + 34 + 8;
    auto& scroll = page.scrollArea("clash.rows", {0, top, d::metric::boxWidth, d::metric::boxHeight - top});
    double y = 0;
    if (tab_ > 1 && !model_->error().empty()) {
        auto& row = page.make<d::RowPlate>("clash.client.error",
            trClash(lang, "Clash operation failed", "Clash 操作失败", "Clash 操作に失敗しました", "Clash 작업 실패"),
            model_->error(), d::RowPlate::Variant::standard);
        page.add(row);
        placeRow(page, scroll, row.layer(), y);
    }
    switch (tab_) {
    case 1: buildProxies(page, scroll, y); break;
    case 2: buildProfiles(page, scroll, y); break;
    case 3: buildLogs(page, scroll, y); break;
    case 4: buildConnections(page, scroll, y); break;
    case 5: buildSettings(page, scroll, y); break;
    default: buildGeneral(page, scroll, y); break;
    }
    scroll.setContentHeight(std::max(0.0, y - d::metric::rowGap));
    page.restoreOffset(scroll);
}

// --- Shared rows -------------------------------------------------------------
void StartClashCanvas::placeRow(d::Page& page, d::ScrollArea& scroll, d::Layer& layer, double& y) {
    layer.setOrigin({0, y});
    scroll.content().add(layer);
    page.stagger(layer);
    y += layer.bounds().height + d::metric::rowGap;
}
d::Layer& StartClashCanvas::readout(d::Page& page, const std::string& id, const std::string& value) {
    auto& layer = page.makeLayer(id);
    d::TextBlock block;
    block.runs = {{"[ ", d::type::readoutBracket()}, {value, d::type::readout()}, {" ]", d::type::readoutBracket()}};
    block.alignment = d::TextAlignment::right;
    block.setLineFrame({0, 0, std::ceil(d::preferredWidth(block, env().text)) + 2, 12});
    layer.setText(std::move(block));
    return layer;
}
std::string StartClashCanvas::draftOrSnapshot(const std::string& key, const std::string& fallback) const {
    const auto it = drafts_.find(key);
    return it != drafts_.end() ? it->second : model_->snapshot(key, fallback);
}
bool StartClashCanvas::snapshotOn(const std::string& key, bool fallback) const {
    const auto value = model_->snapshot(key);
    return value.empty() ? fallback : value == "开启";
}
d::RowPlate& StartClashCanvas::toggleRow(d::Page& page, const std::string& id, const std::string& title, const std::string& key, bool fallback,
    std::optional<std::string> sublabel) {
    auto& plate = page.make<d::RowPlate>("clash.row." + id, title, std::move(sublabel), d::RowPlate::Variant::standard);
    auto& toggle = page.make<d::Toggle>("clash.toggle." + id, title, snapshotOn(key, fallback));
    toggle.onChange = [this, key](bool on) { model_->setSnapshot(key, on ? "开启" : "关闭"); };
    if (model_->connectedTransport() && (id == "systemProxy" || id == "tun")) {
        toggle.setEnabled(model_->state().ready && model_->state().clientConnected && !model_->pending("client"));
        toggle.onChange = [this, id](bool on) { model_->clientAction(id, {}, on ? "on" : "off"); };
    }
    plate.setCluster({&toggle.layer()});
    page.add(plate);
    page.add(toggle);
    return plate;
}
void StartClashCanvas::openSelectMenu(const std::string& key, const SelectOptions& options, const d::Dropdown& anchor) {
    const auto current = model_->snapshot(key, text(options.front().first, options.front().second));
    std::vector<d::Menu::Item> items;
    for (const auto& [english, chinese] : options) {
        d::Menu::Item item;
        item.id = text(english, chinese);
        item.title = item.id;
        item.selected = item.id == current;
        items.push_back(std::move(item));
    }
    // The pick outlives this page: capture the canvas and the key only.
    openMenu("clash.menu." + key, std::move(items), anchor, std::nullopt,
        [this, key](const d::Menu::Item& item) { model_->setSnapshot(key, item.id); });
}
d::RowPlate& StartClashCanvas::selectRow(d::Page& page, const std::string& id, const std::string& title, const std::string& key, const SelectOptions& options) {
    auto& plate = page.make<d::RowPlate>("clash.row." + id, title, std::nullopt, d::RowPlate::Variant::standard);
    auto& field = page.make<d::Dropdown>("clash.select." + id, title, model_->snapshot(key, text(options.front().first, options.front().second)));
    field.onActivate = [this, &field, key, options] { if (menuOpen()) closeMenu(); else openSelectMenu(key, options, field); };
    plate.setCluster({&field.layer()});
    page.add(plate);
    page.add(field);
    return plate;
}
d::RowPlate& StartClashCanvas::buttonRow(d::Page& page, const std::string& id, const std::string& title, const std::string& buttonTitle, d::Icon icon,
    std::optional<std::string> sublabel, std::function<void()> action) {
    auto& plate = page.make<d::RowPlate>("clash.row." + id, title, std::move(sublabel), d::RowPlate::Variant::standard);
    auto& button = page.make<d::Button>("clash.action." + id, buttonTitle, icon, d::Button::Kind::secondary, d::Button::Height::compact);
    button.place({0, 0});
    button.onActivate = std::move(action);
    plate.setCluster({&button.layer()});
    page.add(plate);
    page.add(button);
    return plate;
}

// --- General (clashGeneral) ----------------------------------------------------
void StartClashCanvas::buildGeneral(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    const auto& live = model_->state();
    if (!model_->error().empty()) {
        auto& error = page.make<d::RowPlate>("clash.error",
            tr("Controller request failed", "控制器请求失败", "コントローラー要求に失敗しました", "컨트롤러 요청 실패"),
            model_->error(), d::RowPlate::Variant::standard);
        page.add(error);
        placeRow(page, scroll, error.layer(), y);
    }
    auto& status = page.make<d::RowPlate>("clash.row.status", "CLASH CORE",
        live.ready ? live.version : tr("Controller offline", "控制器未连接", "コントローラー未接続", "컨트롤러 오프라인"),
        d::RowPlate::Variant::standard);
    status.setCluster({&readout(page, "clash.status.state", live.ready ? "CORE RUNNING" : "CORE OFFLINE")});
    page.add(status);
    placeRow(page, scroll, status.layer(), y);

    if (model_->connectedTransport()) {
        placeRow(page, scroll, toggleRow(page, "systemProxy",
            tr("System proxy", "系统代理", "システムプロキシ", "시스템 프록시"),
            "client.systemProxy", live.systemProxy,
            live.clientConnected
                ? tr("Synced with Clash for Windows", "与 Clash for Windows 同步", "Clash for Windows と同期中", "Clash for Windows와 동기화됨")
                : tr("Client adapter unavailable", "客户端适配器未连接", "クライアントアダプター未接続", "클라이언트 어댑터 연결 안 됨")).layer(), y);
        placeRow(page, scroll, toggleRow(page, "tun",
            tr("TUN mode", "TUN 模式", "TUN モード", "TUN 모드"),
            "client.tun", live.tun,
            model_->pending("client")
                ? tr("Waiting for client confirmation…", "正在等待客户端确认…", "クライアントの確認を待機中…", "클라이언트 확인 대기 중…")
                : tr("Uses the client's service and permissions", "使用 Clash 原有服务与权限；失败会回滚", "Clash のサービスと権限を使用（失敗時は元に戻ります）", "Clash 서비스 및 권한 사용 (실패 시 복원)")).layer(), y);
        const auto info = [&](const std::string& id, const std::string& title, const std::string& value) {
            auto& row = page.make<d::RowPlate>(id, title, value, d::RowPlate::Variant::standard);
            page.add(row);
            placeRow(page, scroll, row.layer(), y);
        };
        info("clash.live.controller", tr("Controller", "控制器", "コントローラー", "컨트롤러"),
            model_->snapshot("proxy.controller", tr("Discovering local Clash…", "正在发现本机 Clash…", "ローカル Clash を検出中…", "로컬 Clash 검색 중…")));
        info("clash.live.port", tr("Proxy port", "代理监听端口", "プロキシポート", "프록시 포트"), model_->snapshot("proxy.port", "—"));
        info("clash.live.mode", tr("Mode", "运行模式", "モード", "모드"), live.mode);
        info("clash.live.lan", tr("Allow LAN", "局域网连接", "LAN 接続を許可", "LAN 연결 허용"), model_->snapshot("proxy.setAllowLan", "—"));
        info("clash.live.ipv6", "IPv6", model_->snapshot("proxy.setIPv6", "—"));
        info("clash.live.loglevel", tr("Log level", "日志级别", "ログレベル", "로그 수준"), model_->snapshot("proxy.setLogLevel", "—"));
        placeRow(page, scroll, buttonRow(page, "refresh",
            tr("Refresh core state", "刷新核心状态", "コア状態を更新", "코어 상태 새로고침"),
            tr("Refresh", "刷新", "更新", "새로고침"),
            d::Icon::refresh, {}, [this] { model_->refresh(); }).layer(), y);
        return;
    }

    auto& port = page.make<d::RowPlate>("clash.row.port", tr("Port", "端口", "ポート", "포트"),
        tr("HTTP / SOCKS listening port", "HTTP / SOCKS 监听端口", "HTTP / SOCKS 待受ポート", "HTTP / SOCKS 수신 포트"),
        d::RowPlate::Variant::standard);
    auto& field = page.make<d::TextField>("clash.port", tr("Port", "端口", "ポート", "포트"), draftOrSnapshot("proxy.port", "7890"), "7890", d::Size{120, 26});
    field.onChange = [this](const std::string& value) { drafts_["proxy.port"] = value; };
    field.onCommit = [this](const std::string& value) { drafts_.erase("proxy.port"); model_->setSnapshot("proxy.port", value); };
    registerField(field);
    port.setCluster({&field.layer()});
    page.add(port);
    page.add(field);
    placeRow(page, scroll, port.layer(), y);

    placeRow(page, scroll, toggleRow(page, "allowLan", tr("Allow LAN connections", "允许局域网连接入 Clash", "LAN からの接続を許可", "LAN 연결 허용"), "proxy.setAllowLan", true, "ALLOW LAN").layer(), y);
    placeRow(page, scroll, selectRow(page, "logLevel", tr("Log level", "当前日志级别", "ログレベル", "로그 수준"), "proxy.setLogLevel",
        {{"Info", "信息"}, {"Debug", "调试"}, {"Warn", "警告"}, {"Error", "错误"}}).layer(), y);
    placeRow(page, scroll, toggleRow(page, "ipv6", "IPv6", "proxy.setIPv6", true).layer(), y);

    auto& core = page.make<d::RowPlate>("clash.row.core", tr("Clash core (API port)", "Clash 核心（API 端口）", "Clash コア (API ポート)", "Clash 코어 (API 포트)"),
        "API 9090 · " + (live.ready
            ? tr("Controller connected", "控制器已连接", "コントローラー接続済み", "컨트롤러 연결됨")
            : tr("Controller offline", "控制器未连接", "コントローラー未接続", "컨트롤러 오프라인")),
        d::RowPlate::Variant::standard);
    core.setCluster({&readout(page, "clash.core.version", live.ready ? live.version : "OFFLINE")});
    page.add(core);
    placeRow(page, scroll, core.layer(), y);

    placeRow(page, scroll, buttonRow(page, "profileDirectory", tr("Profile directory", "配置文件主目录", "プロファイルフォルダ", "프로필 폴더"),
        tr("Open", "打开目录", "開く", "열기"), d::Icon::folder, {},
        [this] { toast(d::Icon::folder, "Profile directory", "配置文件主目录"); }).layer(), y);
    placeRow(page, scroll, buttonRow(page, "uwpHelper", tr("UWP proxy exemption tool", "UWP 应用代理限制解除工具", "UWP ループバック解除ツール", "UWP 프록시 예외 도구"),
        tr("Launch helper", "启动助手", "ツールを起動", "도구 실행"), d::Icon::open, {},
        [this] { toast(d::Icon::open, "UWP helper", "UWP 助手"); }).layer(), y);
    placeRow(page, scroll, buttonRow(page, "tap", tr("TAP network adapter", "TAP 网络适配器", "TAP ネットワークアダプター", "TAP 네트워크 어댑터"),
        tr("Manage", "管理", "管理", "관리"), d::Icon::gear, {},
        [this] { toast(d::Icon::gear, "TAP adapter", "TAP 网络适配器"); }).layer(), y);
    placeRow(page, scroll, buttonRow(page, "service", tr("Service mode", "服务模式", "サービスモード", "서비스 모드"),
        tr("Manage", "管理", "管理", "관리"), d::Icon::gear, {},
        [this] { toast(d::Icon::gear, "Service mode", "服务模式"); }).layer(), y);
    placeRow(page, scroll, toggleRow(page, "tun", tr("TUN mode", "TUN 模式", "TUN モード", "TUN 모드"), "proxy.setTun", false,
        tr("Enhanced mode · requires authorization", "增强模式 · 需要授权", "拡張モード · 管理者権限が必要", "확장 모드 · 권한 필요")).layer(), y);
    placeRow(page, scroll, toggleRow(page, "mixin", "Mixin", "proxy.setMixin", false).layer(), y);
    placeRow(page, scroll, toggleRow(page, "systemProxy", tr("System proxy", "系统代理", "システムプロキシ", "시스템 프록시"), "proxy.setSystemProxy", true).layer(), y);
    placeRow(page, scroll, toggleRow(page, "launchAtLogin", tr("Launch at login", "开机启动", "ログイン時に起動", "로그인 시 시작"), "proxy.setLaunchAtLogin", false).layer(), y);
}

// --- Proxies (clashProxies) ----------------------------------------------------
void StartClashCanvas::buildProxies(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    const auto& live = model_->state();
    struct ModeSpec { std::string_view id, en, zh, ja, ko; };
    constexpr std::array<ModeSpec, 3> modes{{
        {"rule", "Rule", "规则", "ルール", "규칙"},
        {"global", "Global", "全局", "グローバル", "글로벌"},
        {"direct", "Direct", "直连", "ダイレクト", "직접 연결"},
    }};
    double x = 0;
    for (const auto& m : modes) {
        auto& button = page.make<d::Button>("clash.mode." + std::string(m.id), tr(m.en, m.zh, m.ja, m.ko), std::nullopt,
            live.mode == m.id ? d::Button::Kind::primary : d::Button::Kind::secondary, d::Button::Height::regular);
        button.place({x, y});
        button.setEnabled(live.ready && !model_->pending("mode"));
        button.onActivate = [this, mode = std::string(m.id)] { model_->setMode(mode); };
        scroll.content().add(button.layer());
        page.add(button);
        page.stagger(button.layer());
        x += button.preferredWidth() + 8;
    }
    y += 32 + d::metric::rowGap;

    if (!model_->error().empty()) {
        auto& error = page.make<d::RowPlate>("clash.proxies.error",
            tr("Core error", "核心操作失败", "コアエラー", "코어 오류"), model_->error(), d::RowPlate::Variant::compact);
        page.add(error);
        placeRow(page, scroll, error.layer(), y);
    }
    if (!live.ready) {
        auto& offline = page.make<d::RowPlate>("clash.proxies.offline", "CLASH CONTROLLER OFFLINE",
            model_->error().empty()
                ? tr("Reading core state", "正在读取核心状态", "コア状態を読み込み中", "코어 상태 읽는 중")
                : model_->error(), d::RowPlate::Variant::standard);
        auto& retry = page.make<d::Button>("clash.proxies.retry", tr("Reconnect", "重新连接", "再接続", "다시 연결"),
            d::Icon::refresh, d::Button::Kind::secondary, d::Button::Height::compact);
        retry.place({0, 0});
        retry.onActivate = [this] { model_->refresh(); };
        offline.setCluster({&retry.layer()});
        page.add(offline);
        page.add(retry);
        placeRow(page, scroll, offline.layer(), y);
        return;
    }
    if (live.groups.empty()) {
        auto& empty = page.make<d::RowPlate>("clash.proxies.empty",
            tr("No proxy groups", "核心未返回策略组", "プロキシグループがありません", "프록시 그룹 없음"),
            std::nullopt, d::RowPlate::Variant::standard);
        page.add(empty);
        placeRow(page, scroll, empty.layer(), y);
        return;
    }
    for (const auto& group : live.groups) {
        const bool testing = model_->pending("delay:" + group.name);
        auto& heading = page.make<d::RowPlate>("clash.group." + group.name, d::asciiUppercase(group.type) + " / " + group.name,
            std::nullopt, d::RowPlate::Variant::compact);
        auto& testAll = page.make<d::Button>("clash.testAll." + group.name,
            testing ? tr("Testing…", "测试中…", "テスト中…", "테스트 중…") : tr("Test all", "全部测速", "一括テスト", "전체 테스트"),
            std::nullopt, d::Button::Kind::secondary, d::Button::Height::compact);
        testAll.place({0, 0});
        testAll.setEnabled(!testing);
        testAll.onActivate = [this, name = group.name] { model_->testDelay(name); };
        heading.setCluster({&testAll.layer()});
        page.add(heading);
        page.add(testAll);
        placeRow(page, scroll, heading.layer(), y);
        for (const auto& option : group.options) {
            const bool current = group.now == option.name;
            const auto suffix = group.name + "." + option.name;
            auto& row = page.make<d::RowPlate>("clash.node." + suffix, option.name,
                option.type + (group.selectable ? std::string() : " · " + tr("Auto select", "自动选择", "自動選択", "자동 선택")),
                d::RowPlate::Variant::nav);
            auto& badge = readout(page, "clash.node.badge." + suffix, current ? tr("Current", "当前", "選択中", "현재") : option.type);
            auto& delay = readout(page, "clash.node.delay." + suffix,
                testing ? "…" : (option.delay > 0 ? std::to_string(option.delay) + " ms" : tr("Test", "测速", "計測", "측정")));
            auto& test = page.make<d::Button>("clash.test." + suffix, tr("Test", "测速", "計測", "측정"),
                std::nullopt, d::Button::Kind::secondary, d::Button::Height::compact);
            test.place({0, 0});
            test.setEnabled(!testing);
            test.onActivate = [this, name = group.name, node = option.name] { model_->testDelay(name, node); };
            row.setCluster({&badge, &delay, &test.layer()});
            row.setEnabled(group.selectable && !model_->pending("select:" + group.name));
            row.onActivate = [this, name = group.name, node = option.name] { model_->select(name, node); };
            page.add(row);
            page.add(test);
            placeRow(page, scroll, row.layer(), y);
        }
    }
}

// --- Profiles (clashProfiles) ----------------------------------------------------
void StartClashCanvas::buildProfiles(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    if (model_->connectedTransport()) {
        const bool enabled = model_->state().clientConnected && !model_->pending("client");
        const auto active = std::find_if(model_->profiles().begin(), model_->profiles().end(), [](const auto& p) { return p.selected; });
        const bool subscription = model_->snapshot("client.source", active != model_->profiles().end() && active->remote ? "subscription" : "local") == "subscription";
        double x = 0;
        for (const bool remote : {false, true}) {
            auto& source = page.make<d::Button>(remote ? "clash.source.subscription" : "clash.source.local",
                remote ? tr("Subscription URL", "订阅 URL", "サブスクリプション URL", "구독 URL")
                       : tr("Free / local profiles", "免费 / 本地配置", "無料 / ローカル設定", "무료 / 로컬 프로필"),
                std::nullopt, remote == subscription ? d::Button::Kind::primary : d::Button::Kind::secondary, d::Button::Height::regular);
            source.place({x, y});
            x += source.preferredWidth() + 8;
            source.onActivate = [this, remote] { model_->setSnapshot("client.source", remote ? "subscription" : "local"); };
            scroll.content().add(source.layer());
            page.add(source);
        }
        y += 36 + d::metric::rowGap;
        auto& status = page.make<d::RowPlate>("clash.client.status",
            subscription ? tr("Subscription manager", "订阅管理", "サブスクリプション管理", "구독 관리")
                         : tr("Free / local profiles", "免费 / 本地配置", "無料 / ローカル設定", "무료 / 로컬 프로필"),
            !model_->state().clientConnected
                ? tr("Client adapter unavailable", "客户端适配器未连接", "クライアントアダプター未接続", "클라이언트 어댑터 연결 안 됨")
                : model_->pending("client")
                    ? tr("Waiting for client confirmation…", "正在等待客户端确认…", "クライアントの確認を待機中…", "클라이언트 확인 대기 중…")
                    : active != model_->profiles().end() && active->remote
                        ? tr("Auto detected: current Clash profile uses a subscription URL", "自动识别：Clash 当前使用订阅配置", "自動検出：現在の Clash 設定はサブスクリプション URL です", "자동 감지: 현재 Clash 프로필이 구독 URL을 사용 중입니다")
                        : tr("Auto detected: current Clash profile is free / local; no URL needed", "自动识别：Clash 当前使用免费 / 本地配置，无需 URL", "自動検出：現在の Clash 設定は無料 / ローカル設定です", "자동 감지: 현재 Clash 프로필은 무료 / 로컬 설정입니다"),
            d::RowPlate::Variant::standard);
        page.add(status);
        placeRow(page, scroll, status.layer(), y);
        if (subscription) {
            auto& field = page.make<d::TextField>("clash.client.url",
                tr("Subscription URL", "订阅地址", "サブスクリプション URL", "구독 URL"),
                draftOrSnapshot("client.subscription", {}), "https://…", d::Size{450, 36});
            registerField(field);
            field.layer().setOrigin({0, y});
            scroll.content().add(field.layer());
            page.add(field);
            auto& add = page.make<d::Button>("clash.client.add",
                tr("Add", "添加订阅", "追加", "추가"), d::Icon::plus, d::Button::Kind::primary, d::Button::Height::regular);
            add.place({458, y + 2});
            add.setEnabled(enabled && !trimmed(draftOrSnapshot("client.subscription", {})).empty());
            add.onActivate = [this] { const auto url = trimmed(draftOrSnapshot("client.subscription", {})); if (!url.empty()) model_->clientAction("add", {}, url); };
            field.onChange = [this, &add, enabled](const std::string& value) { drafts_["client.subscription"] = value; add.setEnabled(enabled && !trimmed(value).empty()); };
            field.onCommit = [this](const std::string& value) { drafts_["client.subscription"] = value; };
            scroll.content().add(add.layer());
            page.add(add);
            y += 36 + d::metric::rowGap;
        } else {
            auto& hint = page.make<d::RowPlate>("clash.local.hint",
                tr("No subscription URL required", "无需订阅 URL", "サブスクリプション URL は不要です", "구독 URL이 필요하지 않습니다"),
                tr("Use the free / local configuration already in Clash", "使用 Clash 现有的免费或本地配置；不会自动切换当前配置", "Clash 内の無料 / ローカル設定をそのまま使用します", "Clash에 있는 무료 / 로컬 설정을 사용합니다"),
                d::RowPlate::Variant::standard);
            page.add(hint);
            placeRow(page, scroll, hint.layer(), y);
            const bool canRefresh = active != model_->profiles().end() && !active->remote;
            const auto currentId = canRefresh ? active->id : std::string();
            const auto refreshed = model_->snapshot("client.localRefresh.id") == currentId ? model_->snapshot("client.localRefresh.at") : std::string();
            auto& refresh = buttonRow(page, "refreshLocal",
                tr("Reload local nodes", "刷新本地节点", "ローカルノードを再読み込み", "로컬 노드 새로고침"),
                model_->pending("client") ? tr("Reloading…", "正在刷新…", "更新中…", "새로고침 중…") : tr("Refresh", "刷新", "更新", "새로고침"),
                d::Icon::refresh,
                refreshed.empty()
                    ? tr("Re-read the current Clash YAML and sync the core", "重新读取 Clash 当前本地 YAML，并同步核心节点列表", "現在の Clash YAML を再読み込みしてコアと同期します", "현재 Clash YAML을 다시 읽어 코어와 동기화합니다")
                    : tr("Last refresh (UTC): ", "上次刷新（UTC）：", "最終更新 (UTC): ", "마지막 새로고침 (UTC): ") + refreshed,
                [this, currentId] { model_->clientAction("refreshLocal", currentId); });
            for (auto* control : page.controls()) if (control->id() == "clash.action.refreshLocal") control->setEnabled(enabled && canRefresh);
            placeRow(page, scroll, refresh.layer(), y);
        }
        unsigned visibleProfiles = 0;
        for (const auto& profile : model_->profiles()) {
            if (profile.remote != subscription) continue;
            ++visibleProfiles;
            auto& row = page.make<d::RowPlate>("clash.profile." + profile.id, profile.name, profile.detail, d::RowPlate::Variant::standard);
            auto& name = page.make<d::TextField>("clash.profile.rename." + profile.id,
                tr("Rename", "重命名", "名前変更", "이름 변경"), draftOrSnapshot("client.name." + profile.id, profile.name), profile.name, d::Size{150, 26});
            name.setEnabled(enabled);
            registerField(name);
            name.onChange = [this, id = profile.id](const std::string& value) { drafts_["client.name." + id] = value; };
            name.onCommit = [this, id = profile.id, previous = profile.name](const std::string& value) {
                drafts_.erase("client.name." + id);
                if (!trimmed(value).empty() && trimmed(value) != previous) model_->clientAction("rename", id, trimmed(value));
            };
            auto& select = page.make<d::Button>("clash.profile.select." + profile.id,
                profile.selected ? tr("Current", "当前", "使用中", "현재") : tr("Use", "使用", "使用", "사용"),
                std::nullopt, profile.selected ? d::Button::Kind::primary : d::Button::Kind::secondary, d::Button::Height::compact);
            select.setEnabled(enabled && !profile.selected);
            select.onActivate = [this, id = profile.id] { model_->clientAction("select", id); };
            auto& update = page.make<d::Button>("clash.profile.update." + profile.id,
                tr("Update", "更新", "更新", "업데이트"), d::Icon::refresh, d::Button::Kind::secondary, d::Button::Height::compact);
            update.setEnabled(enabled && (profile.remote || profile.selected));
            update.onActivate = [this, id = profile.id, remote = profile.remote] { model_->clientAction(remote ? "update" : "refreshLocal", id); };
            auto& remove = page.make<d::Button>("clash.profile.remove." + profile.id,
                tr("Remove", "移除", "削除", "제거"), d::Icon::trash, d::Button::Kind::secondary, d::Button::Height::compact);
            remove.setEnabled(enabled && !profile.selected);
            remove.onActivate = [this, id = profile.id, name = profile.name, lang] {
                d::ConfirmRequest request;
                request.id = "clash.profile.remove";
                request.title = trClash(lang, "Remove subscription?", "确认移除订阅？", "サブスクリプションを削除しますか？", "구독을 제거하시겠습니까?");
                request.message = name;
                request.confirmTitle = trClash(lang, "Remove", "移除", "削除", "제거");
                request.icon = d::Icon::trash;
                confirm(std::move(request), [this, id] { model_->clientAction("remove", id); });
            };
            row.setCluster({&name.layer(), &select.layer(), &update.layer(), &remove.layer()});
            page.add(row); page.add(name); page.add(select); page.add(update); page.add(remove);
            placeRow(page, scroll, row.layer(), y);
        }
        if (!visibleProfiles) {
            auto& empty = page.make<d::RowPlate>("clash.profiles.empty",
                subscription ? tr("No subscriptions yet", "尚未添加订阅", "サブスクリプションはまだありません", "아직 구독이 없습니다")
                             : tr("No free / local profiles", "暂无免费或本地配置", "無料 / ローカル設定がありません", "무료 / 로컬 프로필 없음"),
                subscription ? tr("Add your subscription URL when available", "有订阅地址时可在上方添加；没有 URL 可选择免费 / 本地配置", "URL がある場合は上から追加できます", "URL이 있으면 위에서 추가할 수 있습니다")
                             : tr("Get a free configuration in your Clash client first", "可先在 Clash 客户端的免费模式中获取配置", "先に Clash クライアントで設定を取得してください", "먼저 Clash 클라이언트에서 설정을 가져오세요"),
                d::RowPlate::Variant::standard);
            page.add(empty);
            placeRow(page, scroll, empty.layer(), y);
        }
        return;
    }
    auto& import = page.make<d::Button>("clash.import", tr("Import YAML", "导入 YAML", "YAML をインポート", "YAML 가져오기"), std::nullopt, d::Button::Kind::secondary, d::Button::Height::regular);
    auto& download = page.make<d::Button>("clash.download", tr("Download", "下载", "ダウンロード", "다운로드"), std::nullopt, d::Button::Kind::primary, d::Button::Height::regular);
    const double importWidth = import.preferredWidth(), downloadWidth = download.preferredWidth();
    const double fieldWidth = d::metric::boxWidth - importWidth - downloadWidth - 24;
    const auto url = draftOrSnapshot("proxy.subscriptionUrl", {});
    auto& field = page.make<d::TextField>("clash.subscription", tr("Subscription URL", "订阅地址", "サブスクリプション URL", "구독 URL"), url,
        tr("Download from a URL", "从 URL 下载", "URL からダウンロード", "URL에서 다운로드"), d::Size{fieldWidth, 36});
    field.layer().setOrigin({0, y});
    scroll.content().add(field.layer());
    page.add(field);
    page.stagger(field.layer());
    registerField(field);
    download.place({fieldWidth + 8, y + 2});
    download.setEnabled(!trimmed(url).empty());
    download.onActivate = [this] {
        const auto value = trimmed(draftOrSnapshot("proxy.subscriptionUrl", {}));
        if (value.empty()) { toast(d::Icon::warn, "Enter a subscription URL", "请输入订阅地址"); return; }
        drafts_.erase("proxy.subscriptionUrl");
        model_->setSnapshot("proxy.subscriptionUrl", value);
        toast(d::Icon::check, "Downloading subscription", "下载订阅配置");
    };
    import.place({fieldWidth + downloadWidth + 16, y + 2});
    import.onActivate = [this] {
        if (onImportYaml) onImportYaml();
        else toast(d::Icon::warn, "Import unavailable", "导入不可用");
    };
    scroll.content().add(download.layer());
    page.add(download);
    page.stagger(download.layer());
    scroll.content().add(import.layer());
    page.add(import);
    page.stagger(import.layer());
    field.onChange = [this, &download](const std::string& value) {
        drafts_["proxy.subscriptionUrl"] = value;
        download.setEnabled(!trimmed(value).empty());
    };
    field.onCommit = [this](const std::string& value) {
        drafts_.erase("proxy.subscriptionUrl");
        model_->setSnapshot("proxy.subscriptionUrl", trimmed(value));
    };
    y += 36 + d::metric::rowGap;

    const auto current = model_->snapshot("proxy.applyProfile", model_->profiles().empty() ? std::string() : model_->profiles().front().name);
    for (const auto& profile : model_->profiles()) {
        auto& card = page.make<d::RowPlate>("clash.profile." + profile.id, profile.name, profile.detail, d::RowPlate::Variant::nav);
        auto& badge = readout(page, "clash.profile.badge." + profile.id,
            profile.name == current ? tr("In use", "正在使用", "使用中", "사용 중") : tr("Enable", "启用", "有効化", "사용"));
        auto& update = page.make<d::Button>("clash.profile.update." + profile.id, tr("Update", "更新", "更新", "업데이트"), std::nullopt,
            d::Button::Kind::secondary, d::Button::Height::compact);
        update.place({0, 0});
        update.onActivate = [this, name = profile.name] { toast(d::Icon::refresh, "Updating profile", "更新配置", name); };
        card.setCluster({&badge, &update.layer()});
        card.onActivate = [this, name = profile.name] { model_->setSnapshot("proxy.applyProfile", name); };
        page.add(card);
        page.add(update);
        placeRow(page, scroll, card.layer(), y);
    }
}

// --- Logs (clashLogs) --------------------------------------------------------------
std::string StartClashCanvas::logLevelTitle(const std::string& level) const {
    const auto lang = env().language;
    if (level == "INFO") return trClash(lang, "Info", "信息", "情報", "정보");
    if (level == "DEBUG") return trClash(lang, "Debug", "调试", "デバッグ", "디버그");
    if (level == "WARN") return trClash(lang, "Warn", "警告", "警告", "경고");
    if (level == "ERROR") return trClash(lang, "Error", "错误", "エラー", "오류");
    return level;
}
std::vector<ClashLogEntry> StartClashCanvas::shownLogs() const {
    if (!model_->snapshot("proxy.clearLog").empty()) return {};
    const auto all = trClash(env().language, "All", "全部", "すべて", "전체");
    const auto filter = model_->snapshot("proxy.logFilter", all);
    std::vector<ClashLogEntry> shown;
    for (const auto& entry : model_->logs())
        if (filter == all || filter == text("All", "全部") || logLevelTitle(entry.level) == filter) shown.push_back(entry);
    return shown;
}
void StartClashCanvas::buildLogs(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    const SelectOptions options{{"All", "全部"}, {"Info", "信息"}, {"Debug", "调试"}, {"Warn", "警告"}, {"Error", "错误"}};
    auto& filter = page.make<d::Dropdown>("clash.logFilter", tr("Log filter", "日志筛选", "ログフィルター", "로그 필터"),
        model_->snapshot("proxy.logFilter", tr("All", "全部", "すべて", "전체")));
    filter.layer().setOrigin({0, y});
    scroll.content().add(filter.layer());
    page.add(filter);
    page.stagger(filter.layer());
    filter.onActivate = [this, &filter, options] { if (menuOpen()) closeMenu(); else openSelectMenu("proxy.logFilter", options, filter); };
    auto& clear = page.make<d::Button>("clash.clearLog", tr("Clear", "清空", "クリア", "지우기"), d::Icon::trash, d::Button::Kind::secondary, d::Button::Height::regular);
    clear.place({d::metric::boxWidth - clear.preferredWidth(), y + 2});
    clear.setEnabled(model_->snapshot("proxy.clearLog").empty());
    clear.onActivate = [this] { model_->setSnapshot("proxy.clearLog", "已清空"); toast(d::Icon::trash, "Logs cleared", "清空日志"); };
    scroll.content().add(clear.layer());
    page.add(clear);
    page.stagger(clear.layer());
    y += 30 + d::metric::rowGap;

    const auto shown = shownLogs();
    if (shown.empty()) {
        auto& empty = page.make<d::RowPlate>("clash.logs.empty", tr("No logs", "暂无日志", "ログがありません", "로그 없음"), std::nullopt, d::RowPlate::Variant::standard);
        page.add(empty);
        placeRow(page, scroll, empty.layer(), y);
        return;
    }
    for (std::size_t index = 0; index < shown.size(); ++index) {
        const auto& entry = shown[index];
        auto& row = page.make<d::RowPlate>("clash.log." + std::to_string(index), entry.message, entry.clock, d::RowPlate::Variant::compact);
        row.setCluster({&readout(page, "clash.log.level." + std::to_string(index), logLevelTitle(entry.level))});
        page.add(row);
        placeRow(page, scroll, row.layer(), y);
    }
}

// --- Connections (clashConnections) -------------------------------------------------
void StartClashCanvas::buildConnections(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    const auto active = model_->connections();
    auto& summary = page.make<d::RowPlate>("clash.connections.summary", "ACTIVE / " + std::to_string(active.size()) + " CONNECTIONS",
        std::nullopt, d::RowPlate::Variant::standard);
    auto& closeAll = page.make<d::Button>("clash.closeAll", tr("Close all", "全部关闭", "すべて閉じる", "모두 닫기"),
        d::Icon::x, d::Button::Kind::secondary, d::Button::Height::compact);
    closeAll.place({0, 0});
    closeAll.setEnabled(!active.empty());
    closeAll.onActivate = [this, lang] {
        d::ConfirmRequest request;
        request.id = "clash.closeAll";
        request.title = trClash(lang, "Close all connections?", "确认关闭全部连接？", "すべての接続を閉じますか？", "모든 연결을 닫으시겠습니까?");
        request.confirmTitle = trClash(lang, "Close all", "全部关闭", "すべて閉じる", "모두 닫기");
        request.icon = d::Icon::x;
        confirm(std::move(request), [this] { model_->closeAllConnections(); });
    };
    summary.setCluster({&closeAll.layer()});
    page.add(summary);
    page.add(closeAll);
    placeRow(page, scroll, summary.layer(), y);
    if (active.empty()) {
        auto& empty = page.make<d::RowPlate>("clash.connections.empty",
            tr("No active connections", "暂无活动连接", "アクティブな接続がありません", "활성 연결 없음"),
            std::nullopt, d::RowPlate::Variant::standard);
        page.add(empty);
        placeRow(page, scroll, empty.layer(), y);
        return;
    }
    for (const auto& connection : active) {
        auto& row = page.make<d::RowPlate>("clash.connection." + connection.id, connection.host, connection.detail, d::RowPlate::Variant::nav);
        row.setCluster({&readout(page, "clash.connection.badge." + connection.id, tr("Close", "关闭", "閉じる", "닫기"))});
        row.onActivate = [this, id = connection.id, host = connection.host, lang] {
            d::ConfirmRequest request;
            request.id = "clash.close." + id;
            request.title = trClash(lang, "Close connection?", "确认关闭连接？", "接続を閉じますか？", "연결을 닫으시겠습니까?");
            request.message = host;
            request.confirmTitle = trClash(lang, "Close", "确认关闭", "閉じる", "닫기");
            request.icon = d::Icon::x;
            confirm(std::move(request), [this, id] { model_->closeConnection(id); });
        };
        page.add(row);
        placeRow(page, scroll, row.layer(), y);
    }
}

// --- Settings (clashSettings) -----------------------------------------------------
void StartClashCanvas::buildSettings(d::Page& page, d::ScrollArea& scroll, double& y) {
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return trClash(lang, en, zh, ja, ko);
    };
    if (model_->connectedTransport()) {
        auto& row = page.make<d::RowPlate>("clash.settings.external",
            tr("Clash client settings", "Clash 客户端设置", "Clash クライアント設定", "Clash 클라이언트 설정"),
            tr("System proxy, TUN and startup are managed by Clash for Windows", "系统代理、TUN 和开机启动由 Clash for Windows 管理", "システムプロキシ、TUN、自動起動は Clash for Windows で管理されます", "시스템 프록시, TUN 및 시작 설정은 Clash for Windows에서 관리됩니다"),
            d::RowPlate::Variant::standard);
        page.add(row);
        placeRow(page, scroll, row.layer(), y);
        return;
    }
    placeRow(page, scroll, selectRow(page, "language", tr("Language", "语言", "言語", "언어"), "proxy.setLanguage",
        {{"Simplified Chinese", "简体中文"}, {"English", "English"}}).layer(), y);
    placeRow(page, scroll, selectRow(page, "theme", tr("Theme", "主题", "テーマ", "테마"), "proxy.setTheme",
        {{"Follow system", "跟随系统"}, {"Light", "浅色"}, {"Dark", "深色"}}).layer(), y);
    placeRow(page, scroll, toggleRow(page, "tray", tr("Minimize to tray on close", "关闭时最小化到托盘", "閉じる時にトレイへ最小化", "닫을 때 트레이로 최소화"), "proxy.setMinimizeToTray", true).layer(), y);
    placeRow(page, scroll, toggleRow(page, "silentStart", tr("Silent start", "静默启动", "サイレント起動", "조용히 시작"), "proxy.setSilentStart", false).layer(), y);
    placeRow(page, scroll, toggleRow(page, "autoUpdate", tr("Check for updates automatically", "自动检查更新", "自動的にアップデートを確認", "자동 업데이트 확인"), "proxy.setAutoUpdate", true).layer(), y);
    placeRow(page, scroll, buttonRow(page, "checkUpdate", tr("Check for updates", "检查更新", "アップデートを確認", "업데이트 확인"),
        tr("Check", "检查", "確認", "확인"), d::Icon::refresh,
        "CLASH FOR WINDOWS 0.20.16.4", [this] { toast(d::Icon::refresh, "Checking for updates", "检查更新"); }).layer(), y);
}

} // namespace endfield::modules::startmenu
