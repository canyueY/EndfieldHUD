#pragma once
// The start-menu settings page as one design canvas: the four category plates
// on the left rail, the original SettingsCanvas of the selected category
// mounted on the right. The mounted canvas keeps its own controller observer,
// text fields and sub-pages; this hub forwards input, lifecycle and the scene
// generation to it so the shared DesignOwnerCore drives one canvas per module.
#include "modules/settings_canvas.hpp"
#include "modules/start_menu.hpp"
#include "modules/start_settings_canvas.hpp"
#include <array>
#include <functional>
#include <memory>

namespace endfield::modules::startmenu {

class StartSettingsHub final : public design::Canvas {
public:
    using design::Canvas::page;
    StartSettingsHub(design::Context&, SettingsController&,
        std::array<std::unique_ptr<SettingsCanvas>, 4>& pages);
    SettingsCategory category() const noexcept { return category_; }
    void setCategory(SettingsCategory);
    // A category requested while the hub is hidden (a home search deep link):
    // kept pending and applied at the next install/show, when a swap is safe.
    void requestCategory(SettingsCategory);
    SettingsCanvas& mounted() const;
    design::Layer* mount() const noexcept { return mount_; }
    // System > Quit EndfieldHUD lives at the foot of the rail (the red power
    // button opens the power sheet instead). Unset, the button does nothing.
    std::function<void()> onQuit;

    void buildPage(design::Page&) override;
    void didInstall(design::Page&) override;
    void show(double now) override;
    void didActivate() override;
    void didDeactivate() override;
    void willLeave() override;
    void resetSession() override;
    void closePopups() override;
    bool pointerDown(design::Point, const design::PointerInput&, double now) override;
    bool interceptKey(const design::KeyInput&) override;
    void handlePointerMoved(std::optional<design::Point>) override;
    void handlePointerDragged(design::Point) override;
    void handlePointerUp(design::Point) override;
    bool handleScroll(design::Point, design::Point) override;
    bool handleRightPointerDown(design::Point) override;
    bool editingOtherText() const override;
    void endOtherEditing(bool commit) override;
    bool capturesKeys() const override;
    bool inputLocked() const override;
    std::optional<design::Cursor> cursor(std::optional<design::Point>) const override;
    std::optional<double> nextWakeTime(double) const override;
    void wake(double) override;
    void accessibilityItems(std::vector<design::AccessibilityItem>&) const override;
    bool accessibilityAction(std::string_view id) override;
    bool accessibilityText(std::string_view id, std::string_view value) override;
    design::Rect hitBounds() const override;
    std::uint64_t extraContentRevision() const noexcept override;
private:
    SettingsController* controller_;
    std::array<std::unique_ptr<SettingsCanvas>, 4>* pages_;
    SettingsCategory category_{SettingsCategory::system};
    std::optional<SettingsCategory> pendingCategory_;
    design::Layer* mount_{};
    SettingsCanvas* mounted_{};
    bool mountedPress_{};
    SettingsCanvas& page(SettingsCategory) const;
    void detach();
    void mountCurrent();
    void applyPendingCategory();
    std::optional<design::Point> local(design::Point) const;
    bool inMount(design::Point) const noexcept;
};

} // namespace endfield::modules::startmenu
