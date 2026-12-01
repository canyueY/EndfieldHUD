#include "modules/start_home_canvas.hpp"
#include "modules/hud_design_icons.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>

namespace endfield::modules::startmenu {
namespace d = design;
namespace {

std::string sub(std::string_view base, std::string_view name) { std::string s(base); s += '.'; s += name; return s; }
std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

// The prototype's 24 x 24 stroke glyphs (home.js homeGlyph). <path> parts go
// through the SVG reader (relative commands + arcs); <rect>/<circle> become
// rect/ellipse. Stroke 1.6, square caps, bevel joins, exactly as the CSS.
d::PathBuilder glyphPath(std::string_view name) {
    d::PathBuilder p;
    auto path = [&](const char* dstr) { p.append(d::parseSvgPath(dstr)); };
    if (name == "edge") {
        path("M4 13a8 8 0 1 1 15.7 2.5c-2.2-2.8-5.1-4.1-8.3-2.7-2.1.9-3.3 2.5-3.5 4.7");
        path("M4 13c2.6 1.1 5 .7 6.5-1.7M7.9 17.5c.7 2.1 3 3.2 5.6 2.5 2.2-.6 3.8-2 4.7-4");
    } else if (name == "word") path("M5 3h14v18H5zM8 7l1.4 7L12 8l2.6 6L16 7M8 17h8");
    else if (name == "excel") path("M4 4h16v16H4zM9 4v16M4 9h16M4 15h16M12 7l5 5m0-5-5 5");
    else if (name == "powerpoint") path("M4 5h12v14H4zM7 9h4a2.5 2.5 0 0 1 0 5H7zM15 3h5v5M17 8a5 5 0 1 0 3 3");
    else if (name == "notepad") path("M5 4h14v16H5zM9 8h6M9 12h6M9 16h4M8 2v4m4-4v4m4-4v4");
    else if (name == "folder") path("M3 6h7l2 2h9v11H3zM3 9h18");
    else if (name == "calculator") { p.rect({5, 2.5, 14, 19}); path("M8 6h8v3H8zM8 13h1m3 0h1m3 0h1M8 17h1m3 0h1m3 0h1"); }
    else if (name == "settings") {
        p.ellipse({9, 9, 6, 6}); p.ellipse({4, 4, 16, 16});
        path("M12 2v3m0 14v3M2 12h3m14 0h3M5 5l2 2m10 10 2 2M19 5l-2 2M7 17l-2 2");
    } else if (name == "image") { p.rect({3, 4, 18, 16}); p.ellipse({6.5, 7.5, 3, 3}); path("M4 18l5-5 3 3 3-4 5 6"); }
    else if (name == "file") path("M6 2h8l4 4v16H6zM14 2v5h4M9 12h6M9 16h6");
    else if (name == "code") path("M5 3h14v18H5zM9 8l-3 4 3 4m6-8 3 4-3 4m-2-10-2 12");
    else if (name == "grid") { p.rect({3, 3, 7, 7}); p.rect({14, 3, 7, 7}); p.rect({3, 14, 7, 7}); p.rect({14, 14, 7, 7}); }
    else if (name == "terminal") { p.rect({3, 4, 18, 16}); path("M7 9l3 3-3 3m6 0h4"); }
    else if (name == "modules") path("M12 2l8 5v10l-8 5-8-5V7zM4 7l8 5 8-5M12 12v10M8 4.5l8 5");
    else if (name == "search") { p.ellipse({4, 4, 13, 13}); path("M15.5 15.5l5 5"); }
    else if (name == "globe") { p.ellipse({3, 3, 18, 18}); path("M3 12h18M12 3c3 3 3 15 0 18M12 3c-3 3-3 15 0 18"); }
    return p;
}

// Places a bordered glyph container (optional) with the stroke glyph centred.
void addGlyph(d::Builder& b, d::Layer& parent, const std::string& id, std::string_view name,
    d::Rect frame, double glyphSize, d::Color stroke, std::optional<d::Color> boxFill, std::optional<d::Color> boxBorder) {
    auto& box = b.layer(id);
    box.setFrame(frame);
    if (boxFill || boxBorder) d::setBorder(box, boxFill, boxBorder.value_or(d::Color{}), boxBorder ? 1 : 0);
    const double s = glyphSize / 24.0;
    auto& glyph = b.layer(sub(id, "glyph"));
    const d::Rect gframe{(frame.width - glyphSize) / 2, (frame.height - glyphSize) / 2, glyphSize, glyphSize};
    glyph.setFrame(gframe);
    const auto path = glyphPath(name).transformed(s, 0, 0, s, 0, 0);
    glyph.setContent(d::shape(glyph.id(), d::Rect{0, 0, glyphSize, glyphSize}, path,
        std::nullopt, stroke, d::StrokeStyle{1.6 * s, 10, "square", "bevel"}));
    box.add(glyph);
    parent.add(box);
}

// EndfieldHUD-styled chamfered metallic icon housing for real Windows icons.
struct EndfieldIconHousing {
    d::Layer* border{};
    d::Layer* accentTick{};
};

EndfieldIconHousing addEndfieldFramedIcon(d::Builder& b, d::Layer& parent, const std::string& id,
    d::Rect frame, const d::ImageSource& iconSource, const d::Palette& pal) {
    auto& host = b.layer(id);
    host.setFrame(frame);
    const d::Rect local{0, 0, frame.width, frame.height};
    const double cut = 5.0;
    const auto housingPath = d::chamfer(local, cut);

    // Dark recessed industrial backing plate with subtle metallic gradient.
    auto& bg = b.layer(sub(id, "bg"));
    bg.setFrame(local);
    const std::array<d::Color, 2> bgColors{d::rgb(0x1D1D1A), d::rgb(0x121210)};
    const std::array<double, 2> bgStops{0, 1};
    bg.setContent(d::plate(bg.id(), local, bgColors, bgStops, cut, d::topRight, false));
    host.add(bg);

    // Chamfered outer border frame (animates to accent yellow on selection/hover).
    auto& border = b.layer(sub(id, "border"));
    border.setFrame(local);
    border.setAnimatable();
    border.setContent(d::shape(border.id(), local, housingPath, std::nullopt, d::rgb(0x737268), d::StrokeStyle{1.0, 10, "butt", "miter"}));
    host.add(border);

    // Endfield signature corner accent tick on the left-bottom edge.
    auto& tick = b.layer(sub(id, "tick"));
    tick.setFrame({0, frame.height - 9, 2, 7});
    tick.setAnimatable();
    d::setTintedBackground(tick, pal.yellow());
    host.add(tick);

    // Top-right corner diagonal micro-highlight.
    auto& corner = b.layer(sub(id, "corner"));
    corner.setFrame({frame.width - 7, 1, 6, 6});
    d::PathBuilder cornerPath;
    cornerPath.move({0, 0});
    cornerPath.line({6, 6});
    corner.setContent(d::shape(corner.id(), {0, 0, 6, 6}, cornerPath, std::nullopt, d::rgb(0x9A998D), d::StrokeStyle{1.0}));
    host.add(corner);

    // Real Windows icon centred inside the industrial housing.
    const double pad = 4.0;
    const d::Rect iconRect{pad, pad, std::max(8.0, frame.width - pad * 2), std::max(8.0, frame.height - pad * 2)};
    auto& img = b.layer(sub(id, "img"));
    img.setFrame(iconRect);
    img.setContent(d::image(img.id(), {0, 0, iconRect.width, iconRect.height}, iconSource, "resizeAspect"));
    host.add(img);

    parent.add(host);
    return {&border, &tick};
}

// Compact Endfield-styled chamfered quick action chip inside a search result row.
class HomeActionChip final : public d::Control {
public:
    HomeActionChip(d::Builder& b, std::string id, std::string label, double height = 22)
        : Control(b.env, id, label, b.layer(id)) {
        text_ = &d::makeText(b, sub(id, "text"), label, d::TextStyle{7.5, d::FontWeight::bold, d::rgb(0xD8D8CE), 1.0, .02, true}, {0, 0, 120, 12}, d::TextAlignment::center);
        text_->setAnimatable();
        const double w = std::max(38.0, std::ceil(d::preferredWidth(d::textOf(*text_), b.env.text)) + 14.0);
        const d::Rect bounds{0, 0, w, height};
        layer().setBounds({w, height});
        layer().setAnimatable();
        plate_ = &b.layer(sub(id, "plate"));
        plate_->setFrame(bounds);
        plate_->setAnimatable();
        const auto shapePath = d::chamfer(bounds, 4.0);
        plate_->setContent(d::shape(plate_->id(), bounds, shapePath, d::rgb(0x2F2F2A), d::rgb(0x636259), d::StrokeStyle{1.0}));
        d::setLine(*text_, {0, (height - 10) / 2, w, 10});
        layer().add(*plate_);
        layer().add(*text_);
        setTarget(bounds, shapePath, false);
    }
    void hoverChanged() override {
        d::applyHoverMotion(*this, 1, 1, .96, nullptr);
        const bool on = hovered() && enabled();
        const d::Rect bounds = d::localBounds(layer());
        const auto shapePath = d::chamfer(bounds, 4.0);
        plate_->setContent(d::shape(plate_->id(), bounds, shapePath,
            on ? palette().yellow() : d::rgb(0x2F2F2A),
            on ? palette().yellow() : d::rgb(0x636259),
            d::StrokeStyle{1.0}));
        d::motion::animateTint(*text_, on ? d::fixed::nearBlack : d::rgb(0xD8D8CE), d::duration::hover, clock(), d::easing::ease);
    }
    void pressChanged() override { d::applyHoverMotion(*this, 1, 1, .96, nullptr); }
private:
    d::Layer* plate_{};
    d::Layer* text_{};
};

// Lightweight Endfield-styled category filter tab (全部 / 应用 / 设置 / 文档 / 网页).
class HomeFilterTab final : public d::Control {
public:
    HomeFilterTab(d::Builder& b, std::string id, std::string label, double width, double height = 22)
        : Control(b.env, id, label, b.layer(id)) {
        const d::Rect bounds{0, 0, width, height};
        layer().setBounds({width, height});
        layer().setAnimatable();
        plate_ = &b.layer(sub(id, "plate"));
        plate_->setFrame(bounds);
        plate_->setAnimatable();
        text_ = &d::makeText(b, sub(id, "text"), label, d::TextStyle{8.0, d::FontWeight::bold, d::rgb(0xAAA99D), 1.0, .03, true},
            {0, (height - 10) / 2, width, 10}, d::TextAlignment::center);
        text_->setAnimatable();
        layer().add(*plate_);
        layer().add(*text_);
        setTarget(bounds, d::chamfer(bounds, 4.0), false);
        refreshVisual();
    }
    void setSelected(bool on) {
        if (selected_ == on) return;
        selected_ = on;
        refreshVisual();
    }
    void hoverChanged() override {
        d::applyHoverMotion(*this, 1, 1, .97, nullptr);
        refreshVisual();
    }
    void pressChanged() override { d::applyHoverMotion(*this, 1, 1, .97, nullptr); }
private:
    void refreshVisual() {
        const d::Rect bounds = d::localBounds(layer());
        const auto shapePath = d::chamfer(bounds, 4.0);
        const bool on = selected_;
        const bool hov = hovered() && enabled();
        const d::Color fill = on ? palette().yellow() : (hov ? d::rgb(0x32322D) : d::rgb(0x21211E));
        const d::Color border = on ? palette().yellow() : (hov ? palette().yellowLow() : d::rgb(0x4C4B44));
        plate_->setContent(d::shape(plate_->id(), bounds, shapePath, fill, border, d::StrokeStyle{1.0}));
        d::motion::animateTint(*text_, on ? d::fixed::nearBlack : (hov ? d::rgb(0xF0F0E8) : d::rgb(0xAAA99D)),
            d::duration::hover, clock(), d::easing::ease);
    }
    bool selected_{};
    d::Layer* plate_{};
    d::Layer* text_{};
};

enum class Kind { app, recent, category };

// One prototype tile (.home-app / .home-recent / .home-category). Owns its
// plate, notch / bottom bar, glyph or Endfield-framed real icon, texts,
// optional quick action chips, and hover sheen.
class HomeTile final : public d::Control {
public:
    HomeTile(d::Builder& b, std::string id, Kind kind, std::string title, std::string subtitle,
        std::string trailing, std::string number, std::string glyph, double width, double height, bool compact = false,
        bool listed = false, bool web = false, int bucket = 0, bool filler = false, bool calc = false,
        std::optional<d::ImageSource> realIcon = std::nullopt, double trailingChipsWidth = 0)
        : Control(b.env, id, title, b.layer(id)), kind_(kind), titleText_(title), search_(lower(title + " " + subtitle)),
          listed_(listed), web_(web), filler_(filler), calc_(calc), bucket_(bucket), hasRealIcon_(realIcon.has_value()) {
        const d::Rect bounds{0, 0, width, height};
        auto& l = layer();
        l.setAnimatable();
        l.setPartRoot(true);
        l.setBounds({width, height});
        plate_ = &b.layer(sub(id, "plate"));
        brighten_ = &b.layer(sub(id, "brighten"));
        bar_ = &b.layer(sub(id, "bar"));
        l.add(*plate_); l.add(*brighten_); l.add(*bar_);
        plate_->setFrame(bounds);
        const double cut = kind == Kind::app ? 10 : kind == Kind::recent ? 7 : 6;
        if (kind == Kind::app) {
            const std::array<d::Color, 3> colors{d::rgb(0xEEEEE9), d::rgb(0xD8D8D1), d::rgb(0xC1C2BA)};
            const std::array<double, 3> stops{0, .58, 1};
            plate_->setContent(d::plate(plate_->id(), bounds, colors, stops, cut, d::topRight, true));
        } else if (kind == Kind::recent) {
            const std::array<d::Color, 2> colors{d::rgb(0x2B2B27), d::rgb(0x181816)};
            const std::array<double, 2> stops{0, 1};
            plate_->setContent(d::plate(plate_->id(), bounds, colors, stops, cut, d::topRight, false));
        } else {
            plate_->setContent(d::solid(plate_->id(), bounds, d::rgb(0x232320)));
        }
        const auto shapePath = d::chamfer(bounds, cut);
        brighten_->setFrame(bounds); brighten_->setAnimatable();
        brighten_->setContent(d::shape(brighten_->id(), bounds, shapePath, d::white(.07)));
        brighten_->setValue(d::Channel::opacity, 0);
        if (kind == Kind::app) {
            bar_->setFrame({0, 0, 3, height});
            d::setTintedBackground(*bar_, d::rgb(0xF4F4EE));
            const d::Size tag = d::microTagSize(b.env.text);
            auto& tagLayer = b.layer(sub(id, "tag"));
            tagLayer.setFrame({10, 3, tag.width, tag.height});
            tagLayer.setContent(d::microTag(tagLayer.id(), {0, 0}, false, b.env.text, palette()));
            l.add(tagLayer);
            auto& hatch = b.layer(sub(id, "hatch"));
            hatch.setFrame({51, 3, 30, 5});
            hatch.setContent(d::hatch(hatch.id(), {0, 0, 30, 5}, d::Hatch::light, palette()));
            l.add(hatch);
            auto& no = d::makeText(b, sub(id, "no"), number, d::TextStyle{6, d::FontWeight::regular, d::rgb(0x5F5F57), 1, 0, false, true},
                {width - 42, 4, 36, 8}, d::TextAlignment::right);
            l.add(no);
            const double box = compact ? 24 : 28, glyphSize = compact ? 18 : 21;
            const double top = compact ? (height - box) / 2 : 13;
            addGlyph(b, l, sub(id, "icon"), glyph, {9, top, box, box}, glyphSize, d::rgb(0x2C2C26), std::nullopt, d::rgb(0x99998F));
            title_ = &d::makeText(b, sub(id, "title"), title, d::TextStyle{10.5, d::FontWeight::bold, d::rgb(0x171713), 1.15},
                {44, compact ? (height - 14) / 2 : 24, width - 50, 14});
            sub_ = &d::makeText(b, sub(id, "sub"), subtitle, d::TextStyle{6, d::FontWeight::regular, d::rgb(0x5D5D55), 1.1, .04, true},
                {44, 38, width - 50, 9});
            l.add(*title_); l.add(*sub_);
            sub_->setHidden(compact);
            sheen_ = std::make_unique<d::Sheen>(b, sub(id, "sheen"));
            l.add(sheen_->layer());
            sheen_->setShape(*plate_, {width, height});
        } else if (kind == Kind::recent) {
            addGlyph(b, l, sub(id, "icon"), glyph, {8, (height - 29) / 2, 27, 29}, 17, d::rgb(0x22221F), d::rgb(0xD8D8D0), std::nullopt);
            title_ = &d::makeText(b, sub(id, "title"), title, d::TextStyle{8.5, d::FontWeight::bold, d::rgb(0xE9E9E2), 1.15},
                {43, 11, width - 50, 12});
            sub_ = &d::makeText(b, sub(id, "sub"), subtitle, d::TextStyle{6.5, d::FontWeight::regular, d::rgb(0x8F8E84), 1.1},
                {43, 25, width - 50, 10});
            time_ = &d::makeText(b, sub(id, "time"), trailing, d::TextStyle{6, d::FontWeight::bold, palette().yellow(), 1, .02, true, true},
                {width - 62, height - 13, 54, 8}, d::TextAlignment::right);
            l.add(*title_); l.add(*sub_); l.add(*time_);
        } else {
            bar_->setFrame({0, height - 2, width, 2});
            d::setTintedBackground(*bar_, d::rgb(0x525149));
            double textLeft = 32;
            if (realIcon) {
                const double boxSize = height >= 44 ? 32.0 : 26.0;
                const d::Rect iconFrame{8, (height - boxSize) / 2, boxSize, boxSize};
                const auto housing = addEndfieldFramedIcon(b, l, sub(id, "icon"), iconFrame, *realIcon, palette());
                iconBorder_ = housing.border;
                textLeft = 8 + boxSize + 10;
            } else if (listed) {
                // Endfield-styled chamfered vector glyph housing for non-bitmap search rows (settings, web, calc).
                const double boxSize = height >= 44 ? 30.0 : 24.0;
                const d::Rect iconFrame{8, (height - boxSize) / 2, boxSize, boxSize};
                auto& housing = b.layer(sub(id, "iconbox"));
                housing.setFrame(iconFrame);
                const d::Rect local{0, 0, boxSize, boxSize};
                housing.setContent(d::shape(housing.id(), local, d::chamfer(local, 4.0),
                    calc ? d::rgb(0x2B2814) : d::rgb(0x181816),
                    calc ? palette().yellowLow() : d::rgb(0x525149), d::StrokeStyle{1.0}));
                l.add(housing);
                addGlyph(b, l, sub(id, "icon"), glyph, iconFrame, 16, calc ? palette().yellow() : d::rgb(0xC8C8BE), std::nullopt, std::nullopt);
                textLeft = 8 + boxSize + 10;
            } else {
                addGlyph(b, l, sub(id, "icon"), glyph, {8, (height - 18) / 2, 18, 18}, 18, d::rgb(0xAAA99D), std::nullopt, std::nullopt);
            }
            const double rightReserve = trailingChipsWidth > 0 ? (trailingChipsWidth + 16) : 24;
            const double textW = std::max(60.0, width - textLeft - rightReserve);
            const double titleY = height >= 44 ? 10.0 : 7.0;
            const double subY = height >= 44 ? 26.0 : 22.0;
            title_ = &d::makeText(b, sub(id, "title"), title,
                d::TextStyle{calc ? 11.5 : (height >= 44 ? 9.5 : 8.5), d::FontWeight::bold, calc ? palette().yellow() : d::rgb(0xE6E6DD), 1.15},
                {textLeft, titleY, textW, 14});
            sub_ = &d::makeText(b, sub(id, "sub"), subtitle,
                d::TextStyle{height >= 44 ? 6.5 : 5.0, d::FontWeight::regular, d::rgb(0x8D8C82), 1.1, .03, true},
                {textLeft, subY, textW, 10});
            l.add(*title_); l.add(*sub_);
            if (trailingChipsWidth <= 0) {
                arrow_ = &d::makeText(b, sub(id, "arrow"), "›", d::TextStyle{15, d::FontWeight::regular, d::rgb(0x8F8E83)},
                    {width - 20, (height - 18) / 2, 14, 18}, d::TextAlignment::right);
                l.add(*arrow_);
            }
        }
        const d::Rect hitBounds = trailingChipsWidth > 0
            ? d::Rect{0, 0, std::max(40.0, width - trailingChipsWidth - 10), height}
            : bounds;
        setTarget(hitBounds, trailingChipsWidth > 0 ? std::nullopt : std::optional<d::PathBuilder>(shapePath), false);
    }
    // A row the Windows search provider already accepted stays visible. Filtering
    // it again by the title drops keyword/Pinyin hits (jsb → 记事本, 亮度 → 显示设置).
    bool matches(const std::string& lowerQuery) const { return listed_ || lowerQuery.empty() || search_.find(lowerQuery) != std::string::npos; }
    bool web() const noexcept { return web_; }
    bool provided() const noexcept { return listed_; }
    bool filler() const noexcept { return filler_; }
    bool calc() const noexcept { return calc_; }
    const std::string& titleText() const noexcept { return titleText_; }
    int bucket() const noexcept { return bucket_; } // 0 app/command, 1 setting, 2 document/folder, 3 web
    void setPicked(bool on) {
        picked_ = on;
        if (!bar_ || kind_ != Kind::category) return;
        brighten_->setValue(d::Channel::opacity, on ? 1 : 0);
        d::motion::animateTint(*bar_, on ? palette().yellow() : d::rgb(0x525149), d::duration::hover, clock(), d::easing::ease);
        updateIconBorder();
    }
    void hoverChanged() override {
        const double lift = kind_ == Kind::category ? 1 : 2;
        d::applyHoverMotion(*this, lift, 1, kind_ == Kind::app ? .975 : .97, brighten_);
        const auto c = clock();
        const bool on = hovered() && enabled();
        if (kind_ == Kind::app) {
            d::motion::animateTint(*bar_, on ? palette().yellowLow() : d::rgb(0xF4F4EE), d::duration::hover, c, d::easing::ease);
            if (sheen_) sheen_->play(on, c);
        } else if (kind_ == Kind::category && !picked_) {
            d::motion::animateTint(*bar_, on ? palette().yellow() : d::rgb(0x525149), d::duration::hover, c, d::easing::ease);
        }
        updateIconBorder();
    }
    void pressChanged() override { d::applyHoverMotion(*this, kind_ == Kind::category ? 1 : 2, 1, kind_ == Kind::app ? .975 : .97, brighten_); }
private:
    void updateIconBorder() {
        if (!iconBorder_ || !hasRealIcon_) return;
        const bool active = picked_ || (hovered() && enabled());
        const d::Rect local = d::localBounds(*iconBorder_);
        iconBorder_->setContent(d::shape(iconBorder_->id(), local, d::chamfer(local, 5.0),
            std::nullopt, active ? palette().yellow() : d::rgb(0x737268), d::StrokeStyle{active ? 1.4 : 1.0, 10, "butt", "miter"}));
    }
    Kind kind_;
    std::string titleText_;
    std::string search_;
    bool listed_{}, web_{}, filler_{}, calc_{}, picked_{}, hasRealIcon_{};
    int bucket_{};
    d::Layer *plate_{}, *brighten_{}, *bar_{}, *title_{}, *sub_{}, *time_{}, *arrow_{}, *iconBorder_{};
    std::unique_ptr<d::Sheen> sheen_;
};

// A small section-heading action / inline link (.section-heading button).
class HomeLink final : public d::Control {
public:
    HomeLink(d::Builder& b, std::string id, std::string text, d::Color color, double size = 8)
        : Control(b.env, id, text, b.layer(id)) {
        text_ = &d::makeText(b, sub(id, "text"), text, d::TextStyle{size, d::FontWeight::regular, color, 1.1, .02, true}, {0, 0, 200, size + 4});
        text_->setAnimatable();
        const double w = std::ceil(d::preferredWidth(d::textOf(*text_), b.env.text)) + 2;
        layer().setBounds({w, size + 6});
        layer().setAnimatable();
        d::setLine(*text_, {0, 0, w, size + 4});
        layer().add(*text_);
        setTarget({0, 0, w, size + 6});
    }
    void hoverChanged() override {
        d::applyHoverMotion(*this, 1, 1, .97, nullptr);
        d::motion::animateTint(*text_, hovered() ? palette().yellow() : base_, d::duration::hover, clock(), d::easing::ease);
    }
    void pressChanged() override { d::applyHoverMotion(*this, 1, 1, .97, nullptr); }
    void setBase(d::Color c) { base_ = c; }
private:
    d::Layer* text_{};
    d::Color base_{};
};

struct App { const char* id; const char* en; const char* zh; const char* ja; const char* ko; const char* english; const char* glyph; const char* launch; };
constexpr App kApps[] = {
    {"edge", "Microsoft Edge", "Microsoft Edge", "Microsoft Edge", "Microsoft Edge", "WEB BROWSER", "edge", "edge"},
    {"word", "Word", "Word", "Word", "Word", "DOCUMENT", "word", "word"},
    {"excel", "Excel", "Excel", "Excel", "Excel", "SPREADSHEET", "excel", "excel"},
    {"powerpoint", "PowerPoint", "PowerPoint", "PowerPoint", "PowerPoint", "PRESENTATION", "powerpoint", "powerpoint"},
    {"notepad", "Notepad", "记事本", "メモ帳", "메모장", "TEXT EDITOR", "notepad", "notepad"},
    {"explorer", "File Explorer", "资源管理器", "エクスプローラー", "파일 탐색기", "FILE EXPLORER", "folder", "explorer"},
    {"calculator", "Calculator", "计算器", "電卓", "계산기", "CALCULATOR", "calculator", "calculator"},
    {"settings", "Windows Settings", "Windows 设置", "Windows 設定", "Windows 설정", "SYSTEM CONTROL", "settings", "settings"},
};
struct Category { const char* id; const char* en; const char* zh; const char* ja; const char* ko; const char* english; const char* glyph; const char* target; };
constexpr Category kCategories[] = {
    {"c0", "Productivity", "效率工具", "仕事効率化", "생산성 도구", "PRODUCTIVITY", "grid", "apps.all"},
    {"c1", "Development", "开发工具", "開発ツール", "개발 도구", "DEVELOPMENT", "terminal", "apps.all"},
    {"c2", "System places", "系统位置", "システム", "시스템 위치", "SYSTEM PLACES", "folder", "system.tools"},
    {"c3", "HUD modules", "HUD 模块", "HUD モジュール", "HUD 모듈", "WATCH MODULES", "modules", "hud.tools"},
};
constexpr App kSystemTools[] = {
    {"explorer", "File Explorer", "资源管理器", "エクスプローラー", "파일 탐색기", "FILE EXPLORER", "folder", "explorer"},
    {"calculator", "Calculator", "计算器", "電卓", "계산기", "CALCULATOR", "calculator", "calculator"},
    {"notepad", "Notepad", "记事本", "メモ帳", "메모장", "TEXT EDITOR", "notepad", "notepad"},
    {"settings", "Windows Settings", "Windows 设置", "Windows 設定", "Windows 설정", "SYSTEM CONTROL", "settings", "settings"},
};
// All 16 right-side original HUD modules + Start Menu modules, localized to all 5 languages.
constexpr App kHudModules[] = {
    {"m.notes", "Notes", "便笺", "メモ", "메모", "NOTES", "notepad", "open:notes"},
    {"m.fileShelf", "File Shelf", "文件暂存架", "一時ファイルシェルフ", "임시 파일 선반", "FILE SHELF", "folder", "open:fileShelf"},
    {"m.clipboard", "Clipboard", "剪贴板", "クリップボード", "클립보드", "CLIPBOARD", "file", "open:clipboard"},
    {"m.archive", "Archive", "档案库", "アーカイブ", "아카이브", "ARCHIVE", "word", "open:archive"},
    {"m.reader", "E-Reader", "阅读器", "リーダー", "리더", "E-READER", "word", "open:reader"},
    {"m.mediaAssembly", "Media Assembly", "影像加工", "メディア編集", "미디어 편집", "MEDIA ASSEMBLY", "image", "open:mediaAssembly"},
    {"m.projection", "Projection", "投影", "プロジェクション", "프로젝션", "PROJECTION", "modules", "open:projection"},
    {"m.nowPlaying", "Now Playing", "当前播放", "再生中", "재생 중", "NOW PLAYING", "grid", "open:nowPlaying"},
    {"m.workMode", "Work Mode", "工作模式", "ワークモード", "작업 모드", "WORK MODE", "terminal", "open:workMode"},
    {"m.volume", "Volume", "音量", "音量", "음량", "VOLUME", "settings", "open:volume"},
    {"m.calendar", "Calendar", "日历", "カレンダー", "캘린더", "CALENDAR", "grid", "open:calendar"},
    {"m.storage", "Storage", "存储", "ストレージ", "저장소", "STORAGE", "folder", "open:storage"},
    {"m.activityMonitor", "Activity Monitor", "活动监视器", "アクティビティモニタ", "활동 모니터", "ACTIVITY MONITOR", "terminal", "open:activityMonitor"},
    {"m.map", "Map", "地图", "マップ", "지도", "MAP", "globe", "open:map"},
    {"m.minigame", "Closure's Minigame", "可露希尔的小游戏", "クロージャのミニゲーム", "클로저의 미니게임", "ORBIPOM MERGE", "modules", "open:minigame"},
    {"m.eventLog", "Event Log", "事件日志", "イベントログ", "이벤트 로그", "EVENT LOG", "terminal", "open:eventLog"},
    {"m.hotkeys", "Tasks", "待办", "タスク", "할 일", "TASKS", "notepad", "open:hotkeys"},
    {"m.display", "Clash", "Clash", "Clash", "Clash", "CLASH", "terminal", "open:display"},
};

std::vector<HomePinnedApp> defaultPinnedApps() {
    std::vector<HomePinnedApp> out;
    out.reserve(std::size(kApps));
    for (const auto& app : kApps) {
        out.push_back({app.id, app.zh, app.english, app.glyph, app.launch, false});
    }
    return out;
}

std::string presetPinnedLabel(std::string_view id, core::Language lang) {
    for (const auto& app : kApps) {
        if (id == app.id) return startMenuText(lang, app.en, app.zh, app.ja, app.ko);
    }
    return {};
}

} // namespace

StartHomeModel::StartHomeModel() : pinned_(defaultPinnedApps()) {}

void StartHomeModel::setItems(std::vector<HomeItem> items) {
    items.erase(std::remove_if(items.begin(), items.end(), [](const HomeItem& item) { return item.id.empty() || item.title.empty(); }), items.end());
    items_ = std::move(items);
    ++revision_;
}
void StartHomeModel::setRecents(std::vector<HomeRecent> recents) {
    recents_ = std::move(recents);
    ++revision_;
}
void StartHomeModel::setActiveTaskCount(std::size_t count) {
    if (activeTaskCount_ == count) return;
    activeTaskCount_ = count;
    ++revision_;
    if (onResultsChanged) onResultsChanged();
}
bool StartHomeModel::isPinnedTarget(std::string_view target) const noexcept {
    if (target.empty()) return false;
    const std::string needle = "target:" + std::string(target);
    return std::any_of(pinned_.begin(), pinned_.end(), [&](const HomePinnedApp& app) {
        return app.launch == needle || app.launch == target;
    });
}
bool StartHomeModel::pinCustomApp(std::string title, std::string target, std::string glyph) {
    if (title.empty() || target.empty() || pinned_.size() >= 16 || isPinnedTarget(target)) return false;
    pinned_.push_back({"pin." + std::to_string(nextPinId_++), std::move(title), "PINNED APP", std::move(glyph), "target:" + std::move(target), true});
    ++revision_;
    if (onPinnedChanged) onPinnedChanged();
    if (onResultsChanged) onResultsChanged();
    return true;
}
bool StartHomeModel::unpinApp(std::string_view idOrTarget) {
    const std::string needle = "target:" + std::string(idOrTarget);
    const auto before = pinned_.size();
    pinned_.erase(std::remove_if(pinned_.begin(), pinned_.end(), [&](const HomePinnedApp& app) {
        return app.id == idOrTarget || app.launch == idOrTarget || app.launch == needle;
    }), pinned_.end());
    if (pinned_.size() == before) return false;
    ++revision_;
    if (onPinnedChanged) onPinnedChanged();
    if (onResultsChanged) onResultsChanged();
    return true;
}
void StartHomeModel::resetPinnedApps() {
    pinned_ = defaultPinnedApps();
    ++revision_;
    if (onPinnedChanged) onPinnedChanged();
    if (onResultsChanged) onResultsChanged();
}
ehud::data::Json StartHomeModel::savePinned() const {
    ehud::data::Json::Array rows;
    for (const auto& app : pinned_) {
        ehud::data::Json::Object row;
        row["id"] = app.id;
        row["label"] = app.label;
        row["english"] = app.english;
        row["glyph"] = app.glyph;
        row["launch"] = app.launch;
        row["custom"] = app.custom;
        rows.push_back(ehud::data::Json(std::move(row)));
    }
    ehud::data::Json::Object root;
    root["schema"] = 1;
    root["nextPinId"] = static_cast<std::int64_t>(nextPinId_);
    root["items"] = ehud::data::Json(std::move(rows));
    return ehud::data::Json(std::move(root));
}
void StartHomeModel::loadPinned(const ehud::data::Json& json) {
    if (!json.isObject() || !json.contains("items") || !json["items"].isArray()) return;
    std::vector<HomePinnedApp> loaded;
    if (json.contains("nextPinId") && json["nextPinId"].isNumber()) nextPinId_ = std::max<std::uint64_t>(1, static_cast<std::uint64_t>(json["nextPinId"].integer()));
    for (const auto& row : json["items"].array()) {
        if (!row.isObject() || !row["id"].isString() || !row["launch"].isString()) continue;
        HomePinnedApp app;
        app.id = row["id"].string();
        app.label = row["label"].isString() ? row["label"].string() : app.id;
        app.english = row["english"].isString() ? row["english"].string() : "APP";
        app.glyph = row["glyph"].isString() ? row["glyph"].string() : "grid";
        app.launch = row["launch"].string();
        app.custom = row["custom"].isBool() && row["custom"].boolean();
        loaded.push_back(std::move(app));
    }
    if (!loaded.empty()) {
        pinned_ = std::move(loaded);
        ++revision_;
        if (onResultsChanged) onResultsChanged();
    }
}
void StartHomeModel::setQuery(std::string query) {
    if (query == query_) return;
    query_ = std::move(query);
    ++searchGeneration_;
    if (query_.empty()) {
        searchResults_.clear();
        searching_ = false;
    } else {
        // Keep previous searchResults_ visible while the next async query is
        // in flight so rapid typing never flashes a blank list.
        searching_ = bool(onSearch);
    }
    if (onSearch) onSearch(query_);
}

StartHomeCanvas::StartHomeCanvas(d::Context& context, StartHomeModel& model)
    : Canvas(core::Module::system, context), model_(&model) {
    model_->onResultsChanged = [this] {
        if (isShown()) { catchUpClock(); rerender(); }
        else deferRerender();
    };
}
StartHomeCanvas::~StartHomeCanvas() { model_->onResultsChanged = nullptr; }

void StartHomeCanvas::emit(std::string actionId, std::uint64_t revision) {
    ActionRequest request{"home-" + std::to_string(nextRequest_++), std::move(actionId), revision};
    actions_.push_back(request);
    if (onAction) onAction(actions_.back());
}

void StartHomeCanvas::showSub(std::string target) { view_ = std::move(target); rerender(); }

void StartHomeCanvas::resetSession() { view_.clear(); searchFilter_ = 0; editingPins_ = false; }
void StartHomeCanvas::didInstall(d::Page&) { refreshTextFieldProjection(); }
void StartHomeCanvas::didActivate() {
    if (view_.empty() && searchField_ && !searchField_->editing()) searchField_->beginEditing();
}
void StartHomeCanvas::willLeave() { clockText_ = nullptr; searchField_ = nullptr; }

void StartHomeCanvas::buildPage(d::Page& page) {
    clockText_ = nullptr; searchField_ = nullptr; sections_.clear(); visibleTiles_.clear();
    emptyLayer_ = nullptr; resultText_ = nullptr; searchingText_ = nullptr; scroll_ = nullptr;
    filterBar_ = nullptr; filterTabs_.fill(nullptr);
    onlineDot_ = nullptr; onlineLink_ = nullptr; tasksLink_ = nullptr; groupHeads_.fill(nullptr);
    auto& backdrop = page.makeLayer("home.backdrop");
    backdrop.setFrame(d::metric::box);
    d::setBackground(backdrop, centerPanelDarkBackdrop);
    page.layer().add(backdrop);
    if (view_.empty()) buildHome(page); else buildSub(page);
}

void StartHomeCanvas::buildHome(d::Page& page) {
    auto& b = page.builder();
    const double contentW = d::metric::boxWidth - 4;
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return startMenuText(lang, en, zh, ja, ko);
    };
    const std::string homeLocalized = tr("Home", "首页", "ホーム", "홈");
    header().configure({tr("Start", "开始", "スタート", "시작")}, "HOME", d::ModuleTitle{"Home", "首页", homeLocalized}, "08", false);

    // Command: search + system line / category filter bar.
    const double searchY = d::metric::headerHeight + 8;
    if (!persistentSearch_ || persistentSearchLang_ != lang) {
        d::TextFieldOptions searchOptions;
        searchOptions.focusBar = false;
        searchOptions.submitMarkedReturn = true;
        searchOptions.inset = {32, 0};
        const auto placeholder = tr("Search apps, settings, files and commands", "搜索应用、设置、文件和命令", "アプリ、設定、ファイル、コマンドを検索", "앱, 설정, 파일 및 명령 검색");
        persistentSearch_ = &canvasBuilder().make<d::TextField>("home.search", placeholder, model_->query(), placeholder, d::Size{contentW, 38}, searchOptions);
        addGlyph(canvasBuilder(), persistentSearch_->layer(), "home.search.icon", "search", {8, 11, 16, 16}, 14, d::rgb(0xC8C8BE), std::nullopt, std::nullopt);
        persistentSearchLang_ = lang;
    }
    auto& search = *persistentSearch_;
    search.layer().setOrigin({2, searchY});
    page.layer().add(search.layer());
    page.add(search);
    registerField(search);
    searchField_ = &search;
    search.onChange = [this](const std::string& value) {
        selectedResult_ = 0;
        if (value.empty()) searchFilter_ = 0;
        model_->setQuery(value);
        applyFilter();
    };
    search.onReturn = [this] {
        const auto query = searchField_ ? searchField_->text() : model_->query();
        if (query.empty()) return;
        if (query != model_->query()) {
            selectedResult_ = 0;
            model_->setQuery(query);
            applyFilter();
            return;
        }
        // Windows Start Menu behavior: pressing Enter launches the currently
        // highlighted result (Best Match by default) once results are ready.
        if (!model_->searching() && selectedResult_ < visibleTiles_.size()) {
            visibleTiles_[selectedResult_]->activate();
        }
    };
    search.onCancel = [this] {
        if (searchField_) {
            searchFilter_ = 0;
            model_->setQuery("");
            searchField_->setText("");
            applyFilter();
        }
    };

    const double sysY = searchY + 38 + 6;
    auto& dot = page.makeLayer("home.online.dot");
    onlineDot_ = &dot;
    dot.setFrame({2, sysY + 4, 6, 6});
    d::setBackground(dot, d::fixed::green, 3);
    page.layer().add(dot);
    auto& online = page.make<HomeLink>("home.online", "SYSTEM ONLINE", d::rgb(0x9A998D));
    online.setBase(d::rgb(0x9A998D));
    online.layer().setOrigin({12, sysY});
    page.layer().add(online.layer());
    page.add(online);
    onlineLink_ = &online;
    online.onActivate = [this] { emit("open:display", model_->revision()); };

    // Live Tasks counter shortcut right next to SYSTEM ONLINE.
    const std::string tasksBadge = "·  " + std::to_string(model_->activeTaskCount()) + " " + tr("TASKS", "项待办", "件のタスク", "개 할 일");
    auto& tasksJump = page.make<HomeLink>("home.tasks.badge", tasksBadge, model_->activeTaskCount() > 0 ? env().palette.yellow() : d::rgb(0x8F8E83));
    tasksJump.setBase(model_->activeTaskCount() > 0 ? env().palette.yellow() : d::rgb(0x8F8E83));
    tasksJump.layer().setOrigin({12 + online.layer().bounds().width + 10, sysY});
    page.layer().add(tasksJump.layer());
    page.add(tasksJump);
    tasksLink_ = &tasksJump;
    tasksJump.onActivate = [this] { emit("open:hotkeys", model_->revision()); };
    resultText_ = &d::makeText(b, "home.result", "", d::TextStyle{8, d::FontWeight::regular, env().palette.yellow(), 1, .02, true, true},
        {2, sysY, contentW, 10}, d::TextAlignment::right);
    page.layer().add(*resultText_);
    clockText_ = &d::makeText(b, "home.clock", "", d::TextStyle{8, d::FontWeight::regular, d::rgb(0x8F8E83), 1, .02, true, true},
        {2, sysY + 12, contentW, 10}, d::TextAlignment::right);
    page.layer().add(*clockText_);
    updateClock();

    // Endfield-styled lightweight category filter bar (visible during Windows search).
    filterBar_ = &page.makeLayer("home.filter.bar");
    filterBar_->setFrame({2, sysY, contentW, 24});
    filterBar_->setHidden(true);
    const std::array<std::string, 5> tabLabels{
        tr("All", "全部", "すべて", "전체"),
        tr("Apps", "应用", "アプリ", "앱"),
        tr("Settings", "设置", "設定", "설정"),
        tr("Docs", "文档", "ファイル", "문서"),
        tr("Web", "网页", "Web", "웹"),
    };
    const char* tabIds[5] = {"home.filter.all", "home.filter.app", "home.filter.setting", "home.filter.doc", "home.filter.web"};
    double tabX = 0;
    for (int i = 0; i < 5; ++i) {
        const double tabW = lang == core::Language::japanese ? 64.0 : (i == 0 ? 52.0 : 58.0);
        auto& tab = page.make<HomeFilterTab>(tabIds[i], tabLabels[i], tabW, 22);
        tab.layer().setOrigin({tabX, 0});
        filterBar_->add(tab.layer());
        page.add(tab);
        tab.onActivate = [this, i] {
            if (searchFilter_ == i) return;
            searchFilter_ = i;
            selectedResult_ = 0;
            updateFilterTabs();
            applyFilter();
        };
        filterTabs_[i] = &tab;
        tabX += tabW + 5;
    }
    searchingText_ = &d::makeText(b, "home.searching", tr("SEARCHING...", "正在检索...", "検索中...", "검색 중..."),
        d::TextStyle{7.5, d::FontWeight::bold, env().palette.yellow(), 1.0, .04, true, true},
        {tabX + 6, 6, std::max(60.0, contentW - tabX - 6), 10}, d::TextAlignment::right);
    searchingText_->setHidden(true);
    filterBar_->add(*searchingText_);
    page.layer().add(*filterBar_);
    updateFilterTabs();

    const double listTop = sysY + 26;
    listTop_ = listTop;
    searchBottom_ = sysY + 28;
    auto& scroll = page.scrollArea("home.rows", {2, listTop, contentW, d::metric::boxHeight - listTop - 2});
    scroll_ = &scroll;

    // Sections: 0 pinned, 1 recent, 2 categories, 3 search matches.
    sections_.push_back({});
    sections_.push_back({});
    sections_.push_back({});
    sections_.push_back({});
    auto& pinned = sections_[0];
    auto& recent = sections_[1];
    auto& cats = sections_[2];
    auto& matches = sections_[3];

    auto makeHeading = [&](Section& section, const char* id, const char* index, std::string zh, const char* en,
                           std::string actionLabel, std::function<void()> action) {
        auto& heading = page.makeLayer(id);
        heading.setBounds({contentW, 24});
        auto& chip = b.layer(sub(id, "chip"));
        chip.setFrame({0, 0, 25, 24});
        const std::array<d::Color, 1> c{env().palette.yellow()};
        const std::array<double, 1> s{0};
        chip.setContent(d::plate(chip.id(), {0, 0, 25, 24}, c, s, 5, d::bottomRight, false));
        heading.add(chip);
        auto& idx = d::makeText(b, sub(id, "idx"), index, d::TextStyle{8, d::FontWeight::bold, d::fixed::nearBlack, 1, 0, false, true},
            {0, 7, 25, 10}, d::TextAlignment::center);
        heading.add(idx);
        auto& h2 = d::makeText(b, sub(id, "h2"), zh, d::TextStyle{11, d::FontWeight::bold, d::rgb(0xE9E9E2), 1.1}, {31, 3, 200, 13});
        heading.add(h2);
        const double h2w = std::ceil(d::preferredWidth(d::textOf(h2), env().text));
        auto& small = d::makeText(b, sub(id, "en"), en, d::TextStyle{6, d::FontWeight::regular, d::rgb(0x8F8E83), 1, .04, true},
            {31, 15, 300, 8});
        heading.add(small);
        section.count = &d::makeText(b, sub(id, "count"), "", d::TextStyle{8, d::FontWeight::regular, env().palette.yellow(), 1, .02, true, true},
            {31 + h2w + 8, 4, 120, 11});
        heading.add(*section.count);
        if (!actionLabel.empty()) {
            auto& link = page.make<HomeLink>(sub(id, "action"), actionLabel, d::rgb(0x8F8E83));
            link.setBase(d::rgb(0x8F8E83));
            link.layer().setOrigin({contentW - link.layer().bounds().width, 6});
            heading.add(link.layer());
            page.add(link);
            link.onActivate = std::move(action);
        }
        scroll.content().add(heading);
        section.heading = &heading;
    };

    makeHeading(pinned, "home.sec.pinned", "01", tr("Pinned", "已固定", "ピン留め", "고정됨"), "PINNED APPLICATIONS",
        compact_ ? tr("Detailed", "详细", "詳細", "자세히") : tr("Compact", "简略", "コンパクト", "간략히"), [this] { compact_ = !compact_; rerender(); });
    // Add Manage / Reset links to Section 01 heading so users can unpin or reset pinned tiles.
    if (pinned.heading) {
        double rightEdge = contentW - 56;
        auto& manage = page.make<HomeLink>("home.sec.pinned.manage",
            editingPins_ ? tr("Done", "完成", "完了", "완료") : tr("Manage", "管理", "編集", "편집"),
            editingPins_ ? env().palette.yellow() : d::rgb(0x8F8E83));
        manage.setBase(editingPins_ ? env().palette.yellow() : d::rgb(0x8F8E83));
        rightEdge -= manage.layer().bounds().width;
        manage.layer().setOrigin({rightEdge, 6});
        pinned.heading->add(manage.layer());
        page.add(manage);
        manage.onActivate = [this] { editingPins_ = !editingPins_; rerender(); };
        if (editingPins_) {
            auto& reset = page.make<HomeLink>("home.sec.pinned.reset", tr("Reset", "恢复默认", "初期化", "초기화"), d::rgb(0xC8908A));
            reset.setBase(d::rgb(0xC8908A));
            rightEdge -= reset.layer().bounds().width + 10;
            reset.layer().setOrigin({rightEdge, 6});
            pinned.heading->add(reset.layer());
            page.add(reset);
            reset.onActivate = [this] { model_->resetPinnedApps(); editingPins_ = false; rerender(); };
        }
    }
    makeHeading(recent, "home.sec.recent", "02", tr("Recent", "最近使用", "最近使った項目", "최근 항목"), "RECENT ACTIVITY",
        tr("Show all", "全部显示", "すべて表示", "모두 보기"), [this] { showSub("recent.all"); });
    makeHeading(cats, "home.sec.cats", "03", tr("All", "全部", "すべて", "전체"), "APPLICATION LIBRARY",
        tr("App library", "应用目录", "アプリ一覧", "앱 라이브러리"), [this] { showSub("apps.all"); });
    makeHeading(matches, "home.sec.matches", "04", tr("Search matches", "搜索匹配", "検索結果", "검색 결과"), "SEARCH MATCHES", "", {});

    const char* groupIds[] = {"home.grp.best", "home.grp.app", "home.grp.setting", "home.grp.file", "home.grp.web"};
    const std::array<std::string, 5> groupLabels{
        tr("Best match", "最佳匹配", "最も一致する検索結果", "가장 정확한 결과"),
        tr("Apps & commands", "应用与命令", "アプリとコマンド", "앱 및 명령"),
        tr("Settings", "设置", "設定", "설정"),
        tr("Documents & folders", "文档与文件夹", "ドキュメントとフォルダ", "문서 및 폴더"),
        tr("Browser", "浏览器", "ブラウザ", "브라우저"),
    };
    for (int g = 0; g < 5; ++g) {
        auto& head = page.makeLayer(groupIds[g]);
        head.setBounds({contentW, 18});
        head.setHidden(true);
        auto& accent = b.layer(sub(groupIds[g], "bar"));
        accent.setFrame({0, 4, 3, 10});
        d::setTintedBackground(accent, g == 0 ? env().palette.yellow() : d::rgb(0x78776D));
        head.add(accent);
        auto& label = d::makeText(b, sub(groupIds[g], "label"), groupLabels[g], d::TextStyle{10, d::FontWeight::bold, d::rgb(0xE9E9E2), 1.1}, {8, 2, 260, 14});
        head.add(label);
        scroll.content().add(head);
        groupHeads_[g] = &head;
    }

    // Tiles (customizable pinned apps).
    const double gap = 5;
    const auto& pinnedApps = model_->pinnedApps();
    pinned.columns = 4; pinned.tileH = compact_ ? 48 : 59; pinned.total = int(pinnedApps.size());
    const double pinnedW = (contentW - (pinned.columns - 1) * gap) / pinned.columns;
    int n = 0;
    for (const auto& app : pinnedApps) {
        std::string label = app.custom ? app.label : presetPinnedLabel(app.id, lang);
        if (label.empty()) label = app.label;
        const std::string subtext = editingPins_ ? tr("CLICK TO UNPIN", "点击取消固定", "クリックで解除", "클릭하여 해제") : app.english;
        auto& tile = page.make<HomeTile>(std::string("home.app.") + app.id, Kind::app, label, subtext, "",
            editingPins_ ? "×" : ((n < 9 ? "0" : "") + std::to_string(n + 1)), app.glyph, pinnedW, pinned.tileH, compact_);
        scroll.content().add(tile.layer());
        page.add(tile);
        page.stagger(tile.layer());
        if (editingPins_) {
            const std::string pinId = app.id;
            tile.onActivate = [this, pinId] { model_->unpinApp(pinId); rerender(); };
        } else {
            const std::string action = app.launch.starts_with("target:") ? ("launch-target:" + app.launch.substr(7)) : ("launch:" + app.launch);
            tile.onActivate = [this, action] { emit(action, model_->revision()); };
        }
        pinned.tiles.push_back(&tile);
        ++n;
    }
    recent.columns = 3; recent.tileH = 48; recent.total = int(model_->recents().size());
    const double recentW = (contentW - (recent.columns - 1) * gap) / recent.columns;
    for (const auto& r : model_->recents()) {
        auto& tile = page.make<HomeTile>("home.recent." + r.id, Kind::recent, r.title, r.detail, r.time, "", r.glyph, recentW, recent.tileH);
        scroll.content().add(tile.layer());
        page.add(tile);
        page.stagger(tile.layer());
        const std::string action = "recent:" + r.id;
        tile.onActivate = [this, action] { emit(action, model_->revision()); };
        recent.tiles.push_back(&tile);
    }
    cats.columns = 4; cats.tileH = 39; cats.total = int(std::size(kCategories));
    const double catW = (contentW - (cats.columns - 1) * gap) / cats.columns;
    for (const auto& c : kCategories) {
        auto& tile = page.make<HomeTile>(std::string("home.cat.") + c.id, Kind::category, tr(c.en, c.zh, c.ja, c.ko), c.english, "", "", c.glyph, catW, cats.tileH);
        scroll.content().add(tile.layer());
        page.add(tile);
        page.stagger(tile.layer());
        const std::string target = c.target;
        tile.onActivate = [this, target] { showSub(target); };
        cats.tiles.push_back(&tile);
    }

    // Section 04: Searchable catalog (live Windows search results + local HUD items).
    struct Match {
        std::string id, title, subtitle, glyph, action, target, category, copyText;
        bool canRunAsAdmin{}, canOpenLocation{};
        std::optional<d::ImageSource> icon;
    };
    std::vector<Match> catalog;
    for (const auto& item : model_->searchResults()) {
        std::string glyph = "file";
        if (item.category == "calc") glyph = "calculator";
        else if (item.category == "command") glyph = "terminal";
        else if (item.category == "task") glyph = "notepad";
        else if (item.category == "app" || item.target.starts_with("app:")) glyph = "grid";
        else if (item.category == "setting" || item.target.starts_with("ms-settings:")) glyph = "settings";
        else if (item.category == "folder") glyph = "folder";
        else if (item.category == "web" || item.id == "os.web" || item.id == "os.url.0") glyph = "globe";
        catalog.push_back({item.id, item.title, item.value, glyph, item.actionId, item.target, item.category, item.copyText,
            item.canRunAsAdmin, item.canOpenLocation, item.icon});
    }
    for (const auto& item : model_->items()) {
        std::string glyph = "modules";
        if (item.target == "notes") glyph = "notepad";
        else if (item.target == "reader") glyph = "word";
        else if (item.target == "calendar") glyph = "grid";
        else if (item.target == "eventLog") glyph = "terminal";
        catalog.push_back({item.id, item.title, item.value, glyph, item.actionId, item.target, "app", {}, false, false, std::nullopt});
    }
    for (const auto& app : kSystemTools)
        catalog.push_back({std::string("sys.") + app.id, tr(app.en, app.zh, app.ja, app.ko), app.english, app.glyph, std::string("launch:") + app.launch, {}, "app", {}, false, false, std::nullopt});
    for (const auto& app : kHudModules)
        catalog.push_back({app.id, tr(app.en, app.zh, app.ja, app.ko), app.english, app.glyph, app.launch, {}, "app", {}, false, false, std::nullopt});
    catalog.push_back({"set.system", tr("System settings", "系统设置", "システム設定", "시스템 설정"), "SYSTEM SETTINGS", "settings", "settings:system", {}, "setting", {}, false, false, std::nullopt});
    catalog.push_back({"set.display", tr("Display settings", "显示设置", "ディスプレイ設定", "디스플레이 설정"), "DISPLAY SETTINGS", "settings", "settings:display", {}, "setting", {}, false, false, std::nullopt});
    catalog.push_back({"set.hotkeys", tr("Hotkeys settings", "快捷键设置", "ショートカット設定", "단축키 설정"), "HOTKEYS SETTINGS", "settings", "settings:hotkeys", {}, "setting", {}, false, false, std::nullopt});
    catalog.push_back({"set.about", tr("About", "关于", "情報", "정보"), "ABOUT", "settings", "settings:about", {}, "setting", {}, false, false, std::nullopt});

    matches.columns = model_->onSearch ? 1 : 2;
    matches.tileH = model_->onSearch ? 48 : 39;
    matches.total = int(catalog.size());
    const double matchW = (contentW - (matches.columns - 1) * gap) / matches.columns;
    for (const auto& m : catalog) {
        const bool provided = m.id.rfind("os.", 0) == 0;
        const bool web = m.category == "web" || m.action.rfind("search:os.web", 0) == 0 || m.id == "os.url.0";
        const bool filler = m.id == "os.browse";
        const bool calc = m.category == "calc" || m.id == "os.calc";
        int bucket = 0;
        if (web) bucket = 3;
        else if (m.category == "setting" || m.id.rfind("os.setting", 0) == 0 || m.glyph == "settings") bucket = 1;
        else if (filler || m.category == "document" || m.category == "folder" || m.id.rfind("os.file", 0) == 0 || m.id.rfind("os.doc", 0) == 0 || m.id.rfind("os.folder", 0) == 0 || m.glyph == "file") bucket = 2;

        // Pre-build quick action chips for eligible Windows search results so we
        // know the exact trailing width before sizing the tile's text and hit target.
        struct ChipSpec { std::string suffix, label, action; };
        std::vector<ChipSpec> chipSpecs;
        if (model_->onSearch && provided) {
            if (!m.copyText.empty()) chipSpecs.push_back({"copy", tr("Copy", "复制", "コピー", "복사"), m.action});
            if (m.category == "app" || m.category == "command") {
                const bool pinnedAlready = model_->isPinnedTarget(m.target);
                chipSpecs.push_back({"pin",
                    pinnedAlready ? tr("Unpin", "取消固定", "解除", "해제") : tr("Pin", "固定", "ピン", "고정"),
                    (pinnedAlready ? "unpin:" : "pin:") + m.id});
            }
            if (m.canRunAsAdmin) chipSpecs.push_back({"admin", tr("Admin", "管理员", "管理者", "관리자"), "search-admin:" + m.id});
            if (m.canOpenLocation) chipSpecs.push_back({"reveal", tr("Locate", "位置", "場所", "위치"), "search-reveal:" + m.id});
        }
        std::vector<HomeActionChip*> chips;
        double chipsTotalW = 0;
        for (const auto& spec : chipSpecs) {
            auto& chip = page.make<HomeActionChip>("home.match." + m.id + "." + spec.suffix, spec.label, 22);
            const std::string chipAction = spec.action;
            chip.onActivate = [this, chipAction] { emit(chipAction, model_->revision()); };
            chipsTotalW += chip.layer().bounds().width + 5;
            chips.push_back(&chip);
        }
        if (chipsTotalW > 0) chipsTotalW -= 5;

        auto& tile = page.make<HomeTile>("home.match." + m.id, Kind::category, m.title, m.subtitle, "", "", m.glyph,
            matchW, matches.tileH, false, provided, web, bucket, filler, calc, m.icon, chipsTotalW);
        double chipX = matchW - chipsTotalW - 8;
        for (auto* chip : chips) {
            chip->layer().setOrigin({chipX, (matches.tileH - chip->layer().bounds().height) / 2});
            tile.layer().add(chip->layer());
            page.add(*chip);
            chipX += chip->layer().bounds().width + 5;
        }
        scroll.content().add(tile.layer());
        page.add(tile);
        page.stagger(tile.layer());
        const std::string action = m.action;
        tile.onActivate = [this, action] { emit(action, model_->revision()); };
        matches.tiles.push_back(&tile);
    }

    // Empty state (dashed).
    emptyLayer_ = &page.makeLayer("home.empty");
    emptyLayer_->setBounds({contentW, 120});
    d::PathBuilder dash;
    dash.append(d::chamfer({0, 0, contentW, 120}, 10));
    emptyLayer_->setContent(d::shape(emptyLayer_->id(), {0, 0, contentW, 120}, dash, std::nullopt, d::rgb(0x6A695F),
        d::StrokeStyle{1, 10, "butt", "miter", {4, 4}}));
    auto& emptyText = d::makeText(b, "home.empty.text", tr("No matches", "没有匹配的内容", "一致する結果がありません", "일치하는 항목이 없습니다"), d::TextStyle{11, d::FontWeight::regular, d::rgb(0x8F8E83)},
        {0, 50, contentW, 16}, d::TextAlignment::center);
    emptyLayer_->add(emptyText);
    scroll.content().add(*emptyLayer_);

    applyFilter();
}

void StartHomeCanvas::buildSub(d::Page& page) {
    const double contentW = d::metric::boxWidth - 4;
    const auto lang = env().language;
    auto tr = [lang](std::string_view en, std::string_view zh, std::string_view ja, std::string_view ko) {
        return startMenuText(lang, en, zh, ja, ko);
    };
    std::string en, zh, localized;
    std::span<const App> apps;
    bool isRecent = false;
    if (view_ == "apps.all") { en = "Application library"; zh = "应用目录"; localized = tr("Application library", "应用目录", "アプリ一覧", "앱 라이브러리"); apps = kApps; }
    else if (view_ == "recent.all") { en = "Recent activity"; zh = "最近使用"; localized = tr("Recent activity", "最近使用", "最近使った項目", "최근 항목"); isRecent = true; }
    else if (view_ == "system.tools") { en = "System places"; zh = "系统位置"; localized = tr("System places", "系统位置", "システム", "시스템 위치"); apps = kSystemTools; }
    else { en = "Watch modules"; zh = "HUD 模块"; localized = tr("HUD modules", "HUD 模块", "HUD モジュール", "HUD 모듈"); apps = kHudModules; }
    const d::ModuleTitle moduleTitle{en, zh, localized};
    header().configure({tr("Start", "开始", "スタート", "시작"), moduleTitle.localized}, "HOME", moduleTitle, "", true);

    auto& back = page.make<HomeLink>("home.back", tr("‹ Back", "‹ 返回", "‹ 戻る", "‹ 뒤로"), d::rgb(0x8F8E83), 9);
    back.setBase(d::rgb(0x8F8E83));
    back.layer().setOrigin({2, d::metric::headerHeight + 8});
    page.layer().add(back.layer());
    page.add(back);
    back.onActivate = [this] { view_.clear(); rerender(); };
    page.back = [this] { view_.clear(); rerender(); };

    const double top = d::metric::headerHeight + 30;
    auto& scroll = page.scrollArea("home.sub.rows", {2, top, contentW, d::metric::boxHeight - top - 2});
    const double gap = 5, tileH = isRecent ? 48 : 59;
    double y = 0;
    if (isRecent) {
        for (const auto& r : model_->recents()) {
            auto& tile = page.make<HomeTile>("home.sub." + r.id, Kind::recent, r.title, r.detail, r.time, "", r.glyph, contentW, tileH);
            tile.layer().setOrigin({0, y});
            scroll.content().add(tile.layer());
            page.add(tile);
            page.stagger(tile.layer());
            const std::string action = "recent:" + r.id;
            tile.onActivate = [this, action] { emit(action, model_->revision()); };
            y += tileH + gap;
        }
    } else {
        int n = 0;
        for (const auto& app : apps) {
            auto& tile = page.make<HomeTile>(std::string("home.sub.") + app.id, Kind::app, tr(app.en, app.zh, app.ja, app.ko), app.english, "",
                (n < 9 ? "0" : "") + std::to_string(n + 1), app.glyph, contentW, tileH);
            tile.layer().setOrigin({0, y});
            scroll.content().add(tile.layer());
            page.add(tile);
            page.stagger(tile.layer());
            std::string action = app.launch;
            if (!action.starts_with("open:")) action = "launch:" + action;
            tile.onActivate = [this, action] { emit(action, model_->revision()); };
            y += tileH + gap;
            ++n;
        }
    }
    scroll.setContentHeight(std::max(0.0, y - gap));
    page.restoreOffset(scroll);
}

void StartHomeCanvas::updateFilterTabs() {
    for (int i = 0; i < 5; ++i) {
        if (auto* tab = static_cast<HomeFilterTab*>(filterTabs_[i])) {
            tab->setSelected(i == searchFilter_);
        }
    }
}

void StartHomeCanvas::applyFilter() {
    if (!scroll_) return;
    const std::string query = lower(model_->query());
    const bool windows = model_->onSearch && !query.empty();
    const double contentW = d::metric::boxWidth - 4, gap = 5, headingH = 24, afterHeading = 5, sectionGap = 12;
    double y = 0;
    visibleTiles_.clear();
    if (onlineDot_) onlineDot_->setHidden(windows);
    if (onlineLink_) onlineLink_->layer().setHidden(windows);
    if (tasksLink_) tasksLink_->layer().setHidden(windows);
    if (clockText_) clockText_->setHidden(windows);
    if (resultText_) resultText_->setHidden(windows);
    if (filterBar_) filterBar_->setHidden(!windows);
    if (searchingText_) searchingText_->setHidden(!(windows && model_->searching()));
    const double contentTop = windows ? searchBottom_ : listTop_;
    scroll_->layer().setFrame({2, contentTop, contentW, d::metric::boxHeight - contentTop - 2});
    for (auto* head : groupHeads_) if (head) head->setHidden(true);

    for (std::size_t index = 0; index < sections_.size(); ++index) {
        auto* section = &sections_[index];
        const bool matchesSection = index == 3;
        std::vector<HomeTile*> all;
        for (auto* c : section->tiles) all.push_back(static_cast<HomeTile*>(c));
        std::vector<HomeTile*> visible;
        if (!(matchesSection && query.empty()) && !(windows && !matchesSection)) {
            for (auto* tile : all) if (tile->matches(query)) visible.push_back(tile);
        }
        if (windows && matchesSection) {
            if (section->heading) section->heading->setHidden(true);
            for (auto* tile : all) tile->layer().setHidden(true);
            HomeTile* best = nullptr;
            std::array<std::vector<HomeTile*>, 4> found, local;
            std::vector<std::string> providedTitles;
            for (auto* tile : visible) {
                if (tile->provided()) providedTitles.push_back(lower(tile->titleText()));
            }
            for (auto* tile : visible) {
                const int b = std::clamp(tile->bucket(), 0, 3);
                if (searchFilter_ != 0 && b != (searchFilter_ - 1)) continue;
                if (!tile->provided()) {
                    const auto t = lower(tile->titleText());
                    if (std::find(providedTitles.begin(), providedTitles.end(), t) != providedTitles.end()) continue;
                }
                auto& dest = tile->provided() ? found : local;
                if (searchFilter_ == 0 && tile->provided() && !best && (!tile->web() || tile->calc()) && !tile->filler()) {
                    best = tile;
                } else {
                    dest[static_cast<std::size_t>(b)].push_back(tile);
                }
            }
            if (searchFilter_ == 0 && !best) {
                for (auto& rows : local) {
                    for (auto* tile : rows) if (!tile->web()) { best = tile; break; }
                    if (best) break;
                }
            }
            auto place = [&](int headIndex, HomeTile* only, const std::vector<HomeTile*>* rows) {
                std::vector<HomeTile*> shown;
                if (only) shown.push_back(only);
                if (rows) for (auto* tile : *rows) if (tile != best) shown.push_back(tile);
                if (shown.empty() || !groupHeads_[headIndex]) return;
                groupHeads_[headIndex]->setHidden(false);
                groupHeads_[headIndex]->setOrigin({0, y});
                y += 20;
                for (auto* tile : shown) {
                    tile->layer().setHidden(false);
                    tile->layer().setOrigin({0, y});
                    visibleTiles_.push_back(tile);
                    y += section->tileH + gap;
                }
            };
            // Standard Windows Start Menu order:
            // Best Match -> Apps/Commands -> Settings -> Documents/Folders -> Web (last).
            if (searchFilter_ == 0) place(0, best, nullptr);
            for (int bucket = 0; bucket < 4; ++bucket) {
                place(bucket + 1, nullptr, &found[bucket]);
                if (groupHeads_[bucket + 1] && !groupHeads_[bucket + 1]->hidden()) {
                    for (auto* tile : local[bucket]) if (tile != best) {
                        tile->layer().setHidden(false);
                        tile->layer().setOrigin({0, y});
                        visibleTiles_.push_back(tile);
                        y += section->tileH + gap;
                    }
                } else {
                    place(bucket + 1, nullptr, &local[bucket]);
                }
            }
            continue;
        }
        if (visible.empty()) {
            if (section->heading) section->heading->setHidden(true);
            for (auto* tile : all) tile->layer().setHidden(true);
            continue;
        }
        section->heading->setHidden(false);
        section->heading->setOrigin({0, y});
        y += headingH + afterHeading;
        if (section->count) d::editText(*section->count, [&](d::TextBlock& block) {
            block.setText(std::to_string(visible.size()) + "/" + std::to_string(section->total));
        });
        const double colW = (contentW - (section->columns - 1) * gap) / section->columns;
        int i = 0;
        for (auto* tile : all) {
            if (!tile->matches(query)) { tile->layer().setHidden(true); continue; }
            tile->layer().setHidden(false);
            const int col = i % section->columns, row = i / section->columns;
            tile->layer().setOrigin({col * (colW + gap), y + row * (section->tileH + gap)});
            visibleTiles_.push_back(tile);
            ++i;
        }
        const int rows = (int(visible.size()) + section->columns - 1) / section->columns;
        y += rows * (section->tileH + gap) - gap + sectionGap;
    }
    if (selectedResult_ >= visibleTiles_.size()) selectedResult_ = 0;
    for (std::size_t i = 0; i < visibleTiles_.size(); ++i)
        static_cast<HomeTile*>(visibleTiles_[i])->setPicked(windows && i == selectedResult_);
    if (visibleTiles_.empty()) {
        emptyLayer_->setHidden(model_->searching());
        emptyLayer_->setOrigin({0, 0});
        scroll_->setContentHeight(120);
    } else {
        emptyLayer_->setHidden(true);
        scroll_->setContentHeight(std::max(0.0, windows ? y : y - sectionGap));
    }
    if (resultText_ && !windows) d::editText(*resultText_, [&](d::TextBlock& block) {
        char buf[64];
        if (query.empty()) std::snprintf(buf, sizeof buf, "08 PINNED / 03 RECENT");
        else std::snprintf(buf, sizeof buf, "%02d MATCHES", int(visibleTiles_.size()));
        block.setText(buf);
    });
}

void StartHomeCanvas::updateClock() {
    if (!clockText_) return;
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    d::editText(*clockText_, [&](d::TextBlock& block) { block.setText(buf); });
}

std::optional<double> StartHomeCanvas::nextWakeTime(double now) const {
    if (!clockText_) return std::nullopt;
    return now + 1.0;
}
void StartHomeCanvas::wake(double) { updateClock(); }

bool StartHomeCanvas::interceptKey(const d::KeyInput& k) {
    if (searchField_ && searchField_->editing() && !model_->query().empty()) {
        if (!visibleTiles_.empty() && (k.virtualKey == d::key::down || k.virtualKey == d::key::up)) {
            const auto n = visibleTiles_.size();
            selectedResult_ = (selectedResult_ + n + (k.virtualKey == d::key::down ? 1 : -1)) % n;
            for (std::size_t i = 0; i < n; ++i) static_cast<HomeTile*>(visibleTiles_[i])->setPicked(i == selectedResult_);
            if (scroll_) {
                auto* tile = visibleTiles_[selectedResult_];
                const auto origin = tile->layer().position();
                const auto bounds = tile->layer().bounds();
                scroll_->reveal({origin.x, origin.y, bounds.width, bounds.height});
            }
            return true;
        }
        // Tab / Shift+Tab cycles the Windows search category filter tabs.
        if (model_->onSearch && k.virtualKey == d::key::tab && !k.control && !k.alt) {
            searchFilter_ = (searchFilter_ + 5 + (k.shift ? -1 : 1)) % 5;
            selectedResult_ = 0;
            updateFilterTabs();
            applyFilter();
            return true;
        }
    }
    if (k.control && (k.character == U'k' || k.character == U'K') && searchField_) {
        searchField_->beginEditing();
        return true;
    }
    return false;
}

} // namespace endfield::modules::startmenu
