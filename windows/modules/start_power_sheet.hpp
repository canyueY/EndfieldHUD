#pragma once
// The start menu's power sheet: a chrome-anchored floating panel hosted by the
// shared CenterOverlay (presentSheet). Microsoft account header + the four
// session/power rows (锁定 / 睡眠 / 关机 / 重启), with a confirm step for the
// destructive two. Pure design controls; the real OS calls live behind
// native::WindowsPowerCalls and are dispatched by the owner through onAction.
// The sheet drives startmenu::PowerMenu and asks the owner to close through
// onRequestClose (the owner calls CenterOverlay::dismissSheet).
#include "modules/hud_design_page.hpp"
#include "modules/start_menu.hpp"
#include <functional>
#include <string>
#include <vector>

namespace endfield::modules::startmenu {

class StartPowerSheet final {
public:
    explicit StartPowerSheet(design::Context& context);
    design::Layer& layer() noexcept { return *root_; }
    std::vector<design::Control*> controls() const;
    // The signed-in account line (name + "微软账户" / "本地账户"). Empty name
    // falls back to Endministrator.
    void setAccount(std::string name, std::string detail, std::string identity = {});
    void setAccountAvatar(std::optional<design::ImageSource>);
    void setSleepAvailable(bool available, std::string unavailableReason);
    // Positions the panel at the upper left of `anchor` inside `work` and
    // opens the four-row menu.
    void open(Box anchor, Box work);
    void reanchor(Box anchor); // follows the visible button during HUD/parallax motion, preserving the current page
    bool accountOpen() const noexcept { return accountOpen_; }
    PowerPhase phase() const noexcept { return menu_.phase(); }
    // Return confirms the destructive step; Esc is handled by the overlay.
    bool key(const design::KeyInput&);
    std::function<void(const ActionRequest&)> onAction;
    std::function<void()> onRequestClose, onManageAccount;
    static constexpr double width = 136, pad = 12, headerHeight = 44, rowHeight = 46, rowGap = 6;
    static double menuHeight() noexcept { return 4 * rowHeight + 3 * rowGap; }
    static double height() noexcept { return pad + headerHeight + 8 + menuHeight() + pad; }
private:
    void build();
    void showMenu();
    void showAccount();
    void layoutPanel(double panelWidth);
    void showConfirm(PowerAction action);
    void choose(PowerAction action);
    void emit(const ActionRequest& request);
    design::Context* context_;
    design::Environment* env_;
    design::LayerArena arena_;
    design::ControlSet controls_;
    design::Builder builder_;
    design::Layer* root_{};
    design::Layer *panel_{}, *accent_{}, *header_{}, *accountGroup_{}, *identityText_{}, *profileNameText_{}, *profileTypeText_{};
    design::Control* accountHeader_{};
    design::Layer *headerAvatar_{}, *profileAvatar_{};
    design::Button *accountBack_{}, *accountManage_{}, *accountSignout_{};
    Box anchor_{}, work_{};
    bool accountOpen_{};
    double panelWidth_{width};
    design::Layer* menuGroup_{};
    design::Layer* confirmGroup_{};
    design::Layer* confirmText_{};
    design::Layer* accountNameText_{};
    design::Layer* accountDetailText_{};
    design::RowPlate* rows_[4]{};
    design::Button* cancel_{};
    design::Button* confirm_{};
    PowerMenu menu_;
    std::string accountName_{"Endministrator"}, accountDetail_{"微软账户"};
    bool sleepAvailable_{true};
    std::string sleepReason_, accountIdentity_;
    std::uint64_t serial_{};
};

} // namespace endfield::modules::startmenu
