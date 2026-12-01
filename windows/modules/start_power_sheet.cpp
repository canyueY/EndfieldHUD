#include "modules/start_power_sheet.hpp"
#include "modules/hud_design_nodes.hpp"
#include <array>

namespace endfield::modules::startmenu {
namespace d = endfield::modules::design;

namespace {
d::Icon iconFor(PowerAction action) noexcept {
    switch (action) {
    case PowerAction::lock: return d::Icon::lock;
    case PowerAction::sleep: return d::Icon::pause;
    case PowerAction::shutdown: return d::Icon::power;
    case PowerAction::restart: return d::Icon::refresh;
    case PowerAction::signout: return d::Icon::user;
    }
    return d::Icon::power;
}
constexpr std::array<PowerAction, 4> actions{PowerAction::lock, PowerAction::sleep, PowerAction::shutdown, PowerAction::restart};
constexpr std::array<const char*, 4> rowKeys{"lock", "sleep", "shutdown", "restart"};
} // namespace

StartPowerSheet::StartPowerSheet(design::Context& context)
    : context_(&context), env_(&context.env()), arena_("power.sheet", &context.env().deadlines),
      builder_{context.env(), arena_, controls_} {
    build();
    showMenu();
}

void StartPowerSheet::build() {
    const d::Palette& p = env_->palette;
    const double rowW = width - 2 * pad;
    root_ = &builder_.layer("root");
    root_->setAnchorPoint({0, 0});
    root_->setFrame({0, 0, width, height()});

    auto& panel = builder_.layer("panel"); panel_ = &panel;
    panel.setFrame({0, 0, width, height()});
    panel.setContent(d::shape("panel", {0, 0, width, height()},
        d::chamfer({0, 0, width, height()}, d::metric::rowChamfer),
        p.token(d::ThemeToken::panel), p.token(d::ThemeToken::separator), d::StrokeStyle{1}));
    root_->add(panel);
    auto& accent = builder_.layer("accent"); accent_ = &accent;
    accent.setFrame({0, 0, width - d::metric::rowChamfer, 3});
    d::setBackground(accent, p.accentInk());
    root_->add(accent);

    auto& header = builder_.layer("header"); header_ = &header;
    header.setFrame({pad, pad, rowW, headerHeight});
    root_->add(header);
    auto& avatar = builder_.layer("avatar");
    avatar.setFrame({0, (headerHeight - 32) / 2, 32, 32});
    d::setBorder(avatar, p.token(d::ThemeToken::control), p.token(d::ThemeToken::ringIcon), 1);
    header.add(avatar);
    auto& avatarIcon = builder_.layer("avatar.icon");
    headerAvatar_=&avatarIcon;
    avatarIcon.setFrame({6, 6, 20, 20});
    d::setIcon(avatarIcon, d::Icon::user, 20, p.foreground(.9));
    avatar.add(avatarIcon);
    const double textX = 40, textW = rowW - textX;
    accountNameText_ = &d::makeText(builder_, "account.name", accountName_,
        {13, d::FontWeight::medium, p.token(d::ThemeToken::titleText)}, {textX, 6, textW, 16});
    header.add(*accountNameText_);
    accountDetailText_ = &d::makeText(builder_, "account.detail", accountDetail_,
        {11, d::FontWeight::regular, p.token(d::ThemeToken::caption)}, {textX, 24, textW, 13});
    header.add(*accountDetailText_);
    accountHeader_ = &controls_.make<d::Control>(*env_, "account.open", "查看当前账户", header);
    accountHeader_->setTarget({0, 0, rowW, headerHeight});
    accountHeader_->onActivate = [this] { showAccount(); };
    auto& hint = d::makeText(builder_, "account.hint", "›", {12, d::FontWeight::medium, p.accentInk()}, {rowW - 9, 4, 9, 14});
    header.add(hint);

    accountGroup_ = &builder_.layer("account.page");
    accountGroup_->setFrame({0, 0, 280, height()});
    root_->add(*accountGroup_);
    accountBack_ = &builder_.make<d::Button>("account.back", "返回", d::Icon::back, d::Button::Kind::secondary, d::Button::Height::compact);
    accountBack_->place({pad, pad}); accountBack_->onActivate = [this] { showMenu(); };
    accountGroup_->add(accountBack_->layer());
    auto& tag = d::makeText(builder_, "account.tag", "ENDFIELD // ACCOUNT", {10, d::FontWeight::medium, p.accentInk()}, {100, 19, 168, 13});
    accountGroup_->add(tag);
    auto& profileAvatar = builder_.layer("account.avatar"); profileAvatar.setFrame({pad, 58, 44, 44});
    d::setBorder(profileAvatar, p.token(d::ThemeToken::control), p.accentInk(), 1);
    accountGroup_->add(profileAvatar);
    auto& profileIcon = builder_.layer("account.avatar.icon"); profileIcon.setFrame({10, 10, 24, 24});
    profileAvatar_=&profileIcon;
    d::setIcon(profileIcon, d::Icon::user, 24, p.token(d::ThemeToken::titleText)); profileAvatar.add(profileIcon);
    profileNameText_ = &d::makeText(builder_, "account.profile.name", accountName_, {16, d::FontWeight::medium, p.token(d::ThemeToken::titleText)}, {68, 60, 200, 22});
    accountGroup_->add(*profileNameText_);
    profileTypeText_ = &d::makeText(builder_, "account.profile.type", accountDetail_, {11, d::FontWeight::regular, p.token(d::ThemeToken::caption)}, {68, 86, 200, 14});
    accountGroup_->add(*profileTypeText_);
    identityText_ = &d::makeText(builder_, "account.identity", "正在读取账户资料…", {12, d::FontWeight::regular, p.token(d::ThemeToken::caption)}, {pad, 114, 256, 18});
    accountGroup_->add(*identityText_);
    accountManage_ = &builder_.make<d::Button>("account.manage", "管理我的账户", d::Icon::ext, d::Button::Kind::secondary, d::Button::Height::regular);
    accountManage_->place({pad, 150}); accountManage_->onActivate = [this] { if(onManageAccount)onManageAccount(); };
    accountGroup_->add(accountManage_->layer());
    accountSignout_ = &builder_.make<d::Button>("account.signout", "注销 Windows", d::Icon::user, d::Button::Kind::secondary, d::Button::Height::regular);
    accountSignout_->place({pad, 198}); accountSignout_->onActivate = [this] { choose(PowerAction::signout); };
    accountGroup_->add(accountSignout_->layer());
    auto& notice = d::makeText(builder_, "account.notice", "会话操作 / 注销前请先保存工作", {10, d::FontWeight::regular, p.token(d::ThemeToken::caption)}, {pad, 246, 256, 15});
    accountGroup_->add(notice);

    menuGroup_ = &builder_.layer("menu");
    menuGroup_->setFrame({pad, pad + headerHeight + 8, rowW, menuHeight()});
    root_->add(*menuGroup_);
    for (std::size_t i = 0; i < actions.size(); ++i) {
        const PowerAction action = actions[i];
        auto& row = builder_.make<d::RowPlate>(std::string("row.") + rowKeys[i],
            std::string(powerLabel(action)), std::string(powerDetail(action)),
            d::RowPlate::Variant::nav, "", rowW, rowHeight);
        row.layer().setOrigin({0, double(i) * (rowHeight + rowGap)});
        row.setTitleInset(16);
        row.setLabelRightInset(8);
        auto& glyph = builder_.layer(std::string("row.") + rowKeys[i] + ".icon");
        glyph.setFrame({10, (rowHeight - 18) / 2, 18, 18});
        d::setIcon(glyph, iconFor(action), 18, d::fixed::ink);
        row.layer().add(glyph);
        row.onActivate = [this, action] { choose(action); };
        rows_[i] = &row;
        menuGroup_->add(row.layer());
    }

    confirmGroup_ = &builder_.layer("confirm");
    confirmGroup_->setFrame({pad, pad + headerHeight + 8, 256, menuHeight()});
    confirmGroup_->setHidden(true);
    root_->add(*confirmGroup_);
    confirmText_ = &d::makeText(builder_, "confirm.text", "",
        {13, d::FontWeight::medium, p.token(d::ThemeToken::titleText), 1.3}, {0, 0, 256, 90});
    confirmGroup_->add(*confirmText_);
    cancel_ = &builder_.make<d::Button>("confirm.cancel", "取消", d::Icon::x, d::Button::Kind::secondary, d::Button::Height::regular);
    cancel_->place({0, menuHeight() - 32});
    cancel_->onActivate = [this] { const bool account = menu_.confirming() == PowerAction::signout; menu_.cancelConfirm(); if(account)showAccount();else showMenu(); };
    confirmGroup_->add(cancel_->layer());
    confirm_ = &builder_.make<d::Button>("confirm.ok", "确认关机", d::Icon::power, d::Button::Kind::secondary, d::Button::Height::regular);
    confirm_->place({rowW - confirm_->preferredWidth(), menuHeight() - 32});
    confirm_->onActivate = [this] {
        auto choice = menu_.confirm("power.confirm." + std::to_string(++serial_), 0);
        if (choice.requested && choice.action) emit(*choice.action);
    };
    confirmGroup_->add(confirm_->layer());
}

std::vector<d::Control*> StartPowerSheet::controls() const {
    std::vector<d::Control*> out;
    for (d::RowPlate* row : rows_) if (row) out.push_back(row);
    for(auto* c : std::array<d::Control*,4>{accountHeader_,accountBack_,accountManage_,accountSignout_}) if(c)out.push_back(c);
    if (cancel_) out.push_back(cancel_);
    if (confirm_) out.push_back(confirm_);
    return out;
}

void StartPowerSheet::setAccount(std::string name, std::string detail, std::string identity) {
    accountIdentity_ = std::move(identity);
    accountName_ = name.empty() ? "Endministrator" : std::move(name);
    accountDetail_ = detail.empty() ? "Windows 账户" : std::move(detail);
    d::editText(*accountNameText_, [&](d::TextBlock& block) {
        block.runs = {{accountName_, block.runs.front().style}};
    });
    d::editText(*accountDetailText_, [&](d::TextBlock& block) {
        block.runs = {{accountDetail_, block.runs.front().style}};
    });
    for(auto* text : {profileNameText_, profileTypeText_, identityText_}) d::editText(*text, [&](d::TextBlock& block){
        const auto& value = text==profileNameText_ ? accountName_ : text==profileTypeText_ ? accountDetail_ : accountIdentity_;
        block.runs = {{value.empty() ? "邮箱暂不可用，请检查账户设置" : value, block.runs.front().style}};
    });
}

void StartPowerSheet::setAccountAvatar(std::optional<d::ImageSource> image) {
    headerAvatar_->setFrame(image ? d::Rect{0,0,32,32} : d::Rect{6,6,20,20});
    profileAvatar_->setFrame(image ? d::Rect{0,0,44,44} : d::Rect{10,10,24,24});
    for(auto* target:{headerAvatar_,profileAvatar_}){
        if(image)target->setContent(d::image(target->id(),d::localBounds(*target),*image,"resizeAspectFill"));
        else d::setIcon(*target,d::Icon::user,target->bounds().width,env_->palette.token(d::ThemeToken::titleText));
    }
}

void StartPowerSheet::setSleepAvailable(bool available, std::string unavailableReason) {
    sleepAvailable_ = available;
    sleepReason_ = std::move(unavailableReason);
    if (rows_[1]) {
        rows_[1]->setEnabled(available);
        rows_[1]->setSublabel(available ? std::string(powerDetail(PowerAction::sleep)) : sleepReason_);
    }
}

void StartPowerSheet::open(Box anchor, Box work) {
    menu_.open();
    anchor_ = anchor; work_ = work;
    showMenu();
}
void StartPowerSheet::reanchor(Box anchor) {
    anchor_=anchor;
    const auto box=placePowerSheet(anchor_,work_,panelWidth_,height());
    root_->setOrigin({box.x,box.y});
}

void StartPowerSheet::layoutPanel(double panelWidth) {
    panelWidth_ = panelWidth;
    const auto box = work_.width>0 ? placePowerSheet(anchor_, work_, panelWidth, height()) : Box{0,0,panelWidth,height()};
    root_->setFrame({box.x,box.y,panelWidth,height()});
    panel_->setFrame({0,0,panelWidth,height()});
    const auto& p = env_->palette;
    panel_->setContent(d::shape("panel", {0,0,panelWidth,height()}, d::chamfer({0,0,panelWidth,height()},d::metric::rowChamfer),
        p.token(d::ThemeToken::panel),p.token(d::ThemeToken::separator),d::StrokeStyle{1}));
    accent_->setFrame({0,0,panelWidth-d::metric::rowChamfer,3});
    d::setBackground(*accent_,p.accentInk());
}
void StartPowerSheet::showAccount() {
    accountOpen_=true; layoutPanel(280);
    header_->setHidden(true); menuGroup_->setHidden(true); confirmGroup_->setHidden(true); accountGroup_->setHidden(false);
    accountHeader_->setEnabled(false); for(auto* r:rows_)r->setEnabled(false);
    cancel_->setEnabled(false); confirm_->setEnabled(false);
    for(auto* c:{accountBack_,accountManage_,accountSignout_})c->setEnabled(true);
}
void StartPowerSheet::showMenu() {
    accountOpen_=false; layoutPanel(width);
    header_->setHidden(false); accountGroup_->setHidden(true); accountHeader_->setEnabled(true);
    for(auto* c:{accountBack_,accountManage_,accountSignout_})c->setEnabled(false);
    menuGroup_->setHidden(false);
    confirmGroup_->setHidden(true);
    for (std::size_t i = 0; i < std::size(rows_); ++i)
        if (rows_[i]) rows_[i]->setEnabled(i == 1 ? sleepAvailable_ : true);
    if (cancel_) cancel_->setEnabled(false);
    if (confirm_) confirm_->setEnabled(false);
}

void StartPowerSheet::showConfirm(PowerAction action) {
    accountOpen_=false; layoutPanel(280);
    header_->setHidden(false); accountGroup_->setHidden(true); accountHeader_->setEnabled(false);
    for(auto* c:{accountBack_,accountManage_,accountSignout_})c->setEnabled(false);
    menuGroup_->setHidden(true);
    confirmGroup_->setHidden(false);
    for (d::RowPlate* row : rows_) if (row) row->setEnabled(false);
    cancel_->setEnabled(true);
    confirm_->setEnabled(true);
    confirm_->setTitle("确认" + std::string(powerLabel(action)));
    const double rowW = 256;
    confirm_->place({rowW - confirm_->preferredWidth(), menuHeight() - 32});
    d::editText(*confirmText_, [&](d::TextBlock& block) {
        block.runs = {{std::string(powerLabel(action)) + "？\n" + std::string(powerDetail(action)), block.runs.front().style}};
    });
}

void StartPowerSheet::choose(PowerAction action) {
    const bool available = action == PowerAction::sleep ? sleepAvailable_ : true;
    const std::string reason = action == PowerAction::sleep ? sleepReason_ : std::string{};
    auto choice = menu_.choose(action, "power." + std::to_string(++serial_), 0, available, reason);
    if (choice.requested && choice.action) { emit(*choice.action); return; }
    if (menu_.phase() == PowerPhase::confirm) showConfirm(menu_.confirming());
}

void StartPowerSheet::emit(const ActionRequest& request) {
    if (onAction) onAction(request);
    if (onRequestClose) onRequestClose();
}

bool StartPowerSheet::key(const d::KeyInput& input) {
    if (menu_.phase() == PowerPhase::confirm && input.isReturn()) {
        confirm_->activate();
        return true;
    }
    return false;
}

} // namespace endfield::modules::startmenu
