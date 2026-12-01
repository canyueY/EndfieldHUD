#pragma once
#include "modules/hud_design_text_field.hpp"
namespace endfield::tests {
struct StartTextHost final : modules::design::TextEditorHost {
    modules::design::TextField* active{};std::string value;bool marked{};
    bool begin(const modules::design::TextEditRequest& r) override {active=r.field;value=r.text;return true;}
    void end(modules::design::TextField&) override {active=nullptr;}
    std::string text(const modules::design::TextField&) const override{return value;}
    std::optional<std::pair<std::uint32_t,std::uint32_t>> selection(const modules::design::TextField&) const override{return std::pair<std::uint32_t,std::uint32_t>{0,0};}
    bool hasMarkedText(const modules::design::TextField&) const override{return marked;}
    void setText(modules::design::TextField&,std::string_view v) override{value=v;}
    void reproject(modules::design::TextField&,modules::design::Rect) override{}
};
}
