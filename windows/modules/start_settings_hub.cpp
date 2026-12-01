#include "modules/start_settings_hub.hpp"
#include "modules/hud_design_control.hpp"
#include "modules/hud_design_layer.hpp"
#include <stdexcept>

namespace endfield::modules::startmenu {
namespace d = design;

namespace {
// Same plate geometry, colors and hover treatment as ArchiveCategoryPlate.
class RailTab final : public d::Control {
public:
    RailTab(d::Builder& b,std::string id,std::string title,bool active,double width,double height)
        : Control(b.env,id,title,b.layer(id)),active_(active) {
        const d::Rect bounds{0,0,width,height};layer().setBounds({width,height});layer().setAnimatable();
        auto& fill=b.layer(id+".plate");fill.setFrame(bounds);
        const auto colors=active ? std::array{d::fixed::charcoal,d::fixed::charcoal} : std::array{d::rgb(0xDCDDD8),d::rgb(0xCBCCC7)};
        fill.setContent(d::plate(fill.id(),bounds,colors,{},10));layer().add(fill);
        lit_=&b.layer(id+".lit");lit_->setFrame(bounds);lit_->setAnimatable();lit_->setValue(d::Channel::opacity,0);
        const auto lit=active ? std::array{d::rgb(0x282828),d::rgb(0x282828)} : std::array{d::rgb(0xE9EAE5),d::rgb(0xD7D8D3)};
        lit_->setContent(d::plate(lit_->id(),bounds,lit,{},10));layer().add(*lit_);
        auto& name=d::makeText(b,id+".name",title,{14,d::FontWeight::medium,active?d::rgb(0xF2F2F2):d::fixed::nearBlack,1.25},{16,7,width-28,17.5});layer().add(name);
        auto& detail=d::makeText(b,id+".detail",id=="settings.quit"?"END SESSION":"SETTINGS",{9.5,d::FontWeight::bold,d::rgb(active?0x9A9A9A:0x666666),1,.06,false,true},{16,26,width-28,9.5});layer().add(detail);
        if(active){auto& bar=b.layer(id+".bar");bar.setFrame({6,10,3,height-20});d::setBackground(bar,b.env.palette.yellow());layer().add(bar);}
        setTarget(bounds,d::chamfer(bounds,10),true);
    }
    void hoverChanged() override {
        const bool on=hovered()&&enabled();
        d::motion::animate(layer(),d::Channel::translateX,on?3:0,d::duration::hover,clock());
        d::motion::animate(*lit_,d::Channel::opacity,on?1:0,d::duration::hover,clock(),d::easing::ease);
    }
    std::optional<d::AccessibilityRole> accessibilityRole() const override {return d::AccessibilityRole::tab;}
    void accessibilityItems(const d::Layer& root,std::vector<d::AccessibilityItem>& out) const override {
        auto item=accessibilityItem(root,d::AccessibilityRole::tab);item.on=active_;out.push_back(std::move(item));
    }
private:
    bool active_; d::Layer* lit_{};
};
} // namespace

StartSettingsHub::StartSettingsHub(d::Context& context, SettingsController& controller,
    std::array<std::unique_ptr<SettingsCanvas>, 4>& pages)
    : Canvas(core::Module::about, context), controller_(&controller), pages_(&pages) {
    for(auto& page:pages)page->setContentWidth(settingsContentWidth);
}

SettingsCanvas& StartSettingsHub::page(SettingsCategory category) const {
    for (std::size_t index = 0; index < settingsCategories.size(); ++index)
        if (settingsCategories[index] == category) return *(*pages_)[index];
    throw std::invalid_argument("Unknown settings category");
}
SettingsCanvas& StartSettingsHub::mounted() const { return page(category_); }

bool StartSettingsHub::inMount(d::Point point) const noexcept {
    return point.y < d::metric::headerHeight || point.x >= settingsRailWidth + settingsRailGap;
}
std::optional<d::Point> StartSettingsHub::local(d::Point point) const {
    if (!inMount(point)) return std::nullopt;
    return d::Point{point.x - (settingsRailWidth + settingsRailGap), point.y};
}

void StartSettingsHub::detach() {
    mountedPress_=false;
    if (!mounted_) return;
    mounted_->root().removeFromParent();
    mounted_->setActive(false, now());
    mounted_ = nullptr;
}
void StartSettingsHub::mountCurrent() {
    detach();
    if (!mount_) return;
    auto& canvas = mounted();
    canvas.show(now());
    canvas.setActive(true, now());
    mount_->add(canvas.root());
    canvas.header().layer().setOrigin({-settingsRailWidth-settingsRailGap,0});
    mounted_ = &canvas;
}

void StartSettingsHub::setCategory(SettingsCategory category) {
    if (category == category_ || transitioning()) return;
    int from = 0, to = 0;
    for (std::size_t index = 0; index < settingsCategories.size(); ++index) {
        if (settingsCategories[index] == category_) from = int(index);
        if (settingsCategories[index] == category) to = int(index);
    }
    category_ = category;
    // ArchiveCanvas::selectFilter: the column leaves on the list direction
    // and the next page plays the same stagger entrance.
    navigate(0, to > from ? 1 : -1);
}

void StartSettingsHub::requestCategory(SettingsCategory category) {
    pendingCategory_ = category;
    applyPendingCategory();
}
void StartSettingsHub::applyPendingCategory() {
    if (!pendingCategory_ || transitioning() || !mount_) return;
    const auto category = *pendingCategory_;
    pendingCategory_.reset();
    if (category != category_) setCategory(category);
}

d::Rect StartSettingsHub::hitBounds() const {
    return d::metric::box;
}

namespace {
d::Layer* findLayer(d::Layer& layer, std::string_view suffix) {
    if (layer.id().size() >= suffix.size() && layer.id().compare(layer.id().size() - suffix.size(), suffix.size(), suffix) == 0) return &layer;
    for (auto* child : layer.children()) if (auto* found = findLayer(*child, suffix)) return found;
    return nullptr;
}
} // namespace

void StartSettingsHub::buildPage(d::Page& page) {
    setShowsHeader(false);
    const bool staged = buildingStagedPage();
    if (!staged) detach();
    auto& backdrop = page.makeLayer("settings.backdrop");
    backdrop.setFrame(hitBounds());
    d::setBackground(backdrop, centerPanelDarkBackdrop);
    page.layer().add(backdrop);

    double y = d::metric::headerHeight;
    const double tabWidth = settingsRailWidth;
    auto localizedCategory = [lang = env().language](SettingsCategory category) {
        switch (category) {
        case SettingsCategory::system: return startMenuText(lang, "System", "系统", "システム", "시스템");
        case SettingsCategory::display: return startMenuText(lang, "Display", "显示", "ディスプレイ", "디스플레이");
        case SettingsCategory::hotkeys: return startMenuText(lang, "Hotkeys", "快捷键", "ショートカット", "단축키");
        case SettingsCategory::about: return startMenuText(lang, "About", "关于", "情報", "정보");
        }
        return std::string(settingsLabel(category));
    };
    for (const auto category : settingsCategories) {
        const bool active = category == category_;
        auto& tab = page.make<RailTab>("settings.category." + std::string(settingsLabel(category)),
            localizedCategory(category), active, tabWidth, 48);
        tab.layer().setOrigin({0, y});
        page.layer().add(tab.layer());
        page.add(tab);
        page.stagger(tab.layer());
        tab.onActivate = [this, category] { setCategory(category); };
        y += 48 + 6;
    }
    auto& separator = page.makeLayer("settings.rail.separator");
    separator.setFrame({settingsRailWidth+6,d::metric::headerHeight,1,d::metric::boxHeight-d::metric::headerHeight});
    d::setBackground(separator, env().palette.foreground(.15));
    page.layer().add(separator);

    auto& quit = page.make<RailTab>("settings.quit", core::localized("Quit", "退出", env().language), false, tabWidth, 48);
    quit.layer().setOrigin({0, d::metric::boxHeight - 48});
    page.layer().add(quit.layer());
    page.add(quit);
    page.stagger(quit.layer());
    quit.onActivate = [this] { if (onQuit) onQuit(); };

    auto* mount = &page.makeLayer("settings.mount");
    mount->setFrame({settingsRailWidth + settingsRailGap, 0, settingsContentWidth, d::metric::boxHeight});
    page.layer().add(*mount);
    // A swap builds the next page while the current column is still leaving.
    // Keep that column mounted until the new page is installed.
    if (!staged) {
        mount_ = mount;
        mountCurrent();
    }
}

void StartSettingsHub::didInstall(d::Page& page) {
    mount_ = findLayer(page.layer(), "settings.mount");
    mountCurrent();
    if (mount_) page.stagger(*mount_);
    applyPendingCategory();
}

void StartSettingsHub::show(double now) {
    Canvas::show(now);
    if (!mounted_ && mount_) mountCurrent();
    if (mounted_) mounted_->show(now);
    applyPendingCategory();
}
void StartSettingsHub::didActivate() { if (mounted_) mounted_->setActive(true, now()); }
void StartSettingsHub::didDeactivate() { if (mounted_) mounted_->setActive(false, now()); }
void StartSettingsHub::willLeave() { if (mounted_) mounted_->prepareToLeave(now()); }
void StartSettingsHub::resetSession() {
    detach();
    for (auto& canvas : *pages_) if (canvas) canvas->resetSession();
    category_ = SettingsCategory::system;
    pendingCategory_.reset();
    Canvas::resetSession();
    if (renderedLanguage()) rerender();
}
void StartSettingsHub::closePopups() {
    if (mounted_) mounted_->closePopups();
    Canvas::closePopups();
}

bool StartSettingsHub::pointerDown(d::Point point, const d::PointerInput& input, double now) {
    mountedPress_=false;
    if (mounted_) if (const auto q = local(point)) {mountedPress_=mounted_->pointerDown(*q,input,now);return mountedPress_;}
    return Canvas::pointerDown(point, input, now);
}
bool StartSettingsHub::interceptKey(const d::KeyInput& input) {
    return mounted_ && mounted_->keyDown(input, now());
}
void StartSettingsHub::handlePointerMoved(std::optional<d::Point> point) {
    if(mounted_)mounted_->pointerMoved(point?local(*point):std::nullopt,false,now());
}
void StartSettingsHub::handlePointerDragged(d::Point point) {
    if(mounted_&&mountedPress_)mounted_->pointerDragged({point.x-settingsRailWidth-settingsRailGap,point.y},now());
}
void StartSettingsHub::handlePointerUp(d::Point point) {
    if(mounted_&&mountedPress_)mounted_->pointerUp({point.x-settingsRailWidth-settingsRailGap,point.y},now());
    mountedPress_=false;
}
bool StartSettingsHub::handleScroll(d::Point point, d::Point delta) {
    if (mounted_) if (const auto q = local(point)) return mounted_->scroll(*q, delta, now());
    return false;
}
bool StartSettingsHub::handleRightPointerDown(d::Point point) {
    if (mounted_) if (const auto q = local(point)) return mounted_->rightPointerDown(*q, now());
    return false;
}
bool StartSettingsHub::editingOtherText() const { return mounted_ && mounted_->editingText(); }
void StartSettingsHub::endOtherEditing(bool commit) { if (mounted_) mounted_->endEditing(commit); }
bool StartSettingsHub::capturesKeys() const { return mounted_ && mounted_->capturesKeys(); }
bool StartSettingsHub::inputLocked() const { return (mounted_ && mounted_->inputLocked()) || Canvas::inputLocked(); }
std::optional<d::Cursor> StartSettingsHub::cursor(std::optional<d::Point> point) const {
    if (mounted_ && point) if (const auto q = local(*point)) return mounted_->cursor(q);
    return Canvas::cursor(point);
}
std::optional<double> StartSettingsHub::nextWakeTime(double now) const {
    return mounted_ ? mounted_->nextWakeTime(now) : std::nullopt;
}
void StartSettingsHub::wake(double now) { if (mounted_) mounted_->wake(now); }
void StartSettingsHub::accessibilityItems(std::vector<d::AccessibilityItem>& out) const {
    Canvas::accessibilityItems(out);
    if (mounted_) {std::vector<d::AccessibilityItem> items;mounted_->accessibilityItems(items);
        for(auto& item:items){item.rect.x+=settingsRailWidth+settingsRailGap;out.push_back(std::move(item));}
    }
}
bool StartSettingsHub::accessibilityAction(std::string_view id) {
    return mounted_ && mounted_->performAccessibilityAction(id, now());
}
bool StartSettingsHub::accessibilityText(std::string_view id, std::string_view value) {
    return mounted_ && mounted_->setAccessibilityText(id, value, now());
}
std::uint64_t StartSettingsHub::extraContentRevision() const noexcept {
    // Keep the full-width header inside the child's input tree. Moving it
    // into a sibling layer makes isVisible(control, child.root) reject Back.
    if(mounted_)mounted_->header().layer().setOrigin({-settingsRailWidth-settingsRailGap,0});
    return mounted_ ? mounted_->contentRevision() : 0;
}

} // namespace endfield::modules::startmenu
