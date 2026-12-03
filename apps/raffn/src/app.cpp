#include "app.hpp"

#include <cstring>
#include <string>

#include "stage.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace raffn {

namespace col = stubn::ui::tokens::color;
namespace tok = stubn::ui::tokens;
using gfx::Canvas;
using gfx::Rect;
using stubn::gfx::fonts::stubnSans;
using stubn::ui::ButtonVariant;
using stubn::ui::InputFrame;

namespace {

constexpr int kW = gfx::kScreenWidth;
constexpr int kH = gfx::kScreenHeight;
constexpr int kKoPause = 150;  // frames before the partner gets up again
constexpr int kTitleButtons = 2;

bool inside(const Rect& r, gfx::Point p) {
    return p.x >= r.x && p.y >= r.y && p.x < r.right() && p.y < r.bottom();
}

void drawArrow(Canvas& c, const Rect& r, bool right, gfx::Color color) {
    const int cx = r.x + r.w / 2, cy = r.y + (r.h - tok::size::buttonDepth) / 2;
    for (int i = 0; i < 8; ++i) {
        const int x = right ? cx - 4 + i : cx + 3 - i;
        c.vline(x, cy - 7 + i, 15 - 2 * i, color);
    }
}

}  // namespace

App::App() : stage_(static_cast<std::size_t>(kW * kH)), fight_(*kRoster[0], 0, *kRoster[0], 1) {
    Canvas c(stage_.data(), kW, kH);
    drawRosengarten(c);
}

Rect App::padRect(Pad p) {
    switch (p) {
        case Pad::Left:
            return {8, 100, 60, 40};
        case Pad::Right:
            return {72, 100, 60, 40};
        case Pad::Punch:
            return {144, 52, 104, 38};
        case Pad::Kick:
            return {144, 96, 104, 38};
        case Pad::Block:
            return {144, 140, 104, 38};
        case Pad::Back:
            return {8, 8, 84, 28};
        default:
            return {};
    }
}

Rect App::titleButton(int i) {
    return {48, 96 + i * 40, 160, 32};
}

void App::startTraining() {
    fight_ = Fight(*kRoster[0], 0, *kRoster[0], 1);
    koTimer_ = 0;
    padHeld_ = 0;
    screen_ = Screen::Training;
}

Redraw App::update(const InputFrame& in) {
    return screen_ == Screen::Title ? updateTitle(in) : updateTraining(in);
}

Redraw App::updateTitle(const InputFrame& in) {
    int activate = -1;
    if (in.isRepeated(stubn::ui::kButtonUp | stubn::ui::kButtonDown)) {
        focus_ = 1 - focus_;
        return {false, true};
    }
    if (in.isPressed(stubn::ui::kButtonA)) activate = focus_;
    if (in.touchPressed) {
        for (int i = 0; i < kTitleButtons; ++i)
            if (inside(titleButton(i), in.touch)) activate = focus_ = i;
    }
    if (activate == 0) {
        startTraining();
        return {true, true};
    }
    if (activate == 1) {
        lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                      static_cast<int>(Language::Count));
        return {true, true};
    }
    return {};
}

Redraw App::updateTraining(const InputFrame& in) {
    // Touch: a pad is held while the stylus is on it.
    std::uint32_t touchPads = 0;
    if (in.touching || in.touchPressed) {
        for (int p = 0; p < static_cast<int>(Pad::Count); ++p)
            if (inside(padRect(static_cast<Pad>(p)), in.touch)) touchPads |= 1u << p;
    }
    auto pad = [&](Pad p) { return (touchPads >> static_cast<int>(p)) & 1u; };
    if (in.isPressed(stubn::ui::kButtonStart | stubn::ui::kButtonSelect) ||
        (in.touchPressed && pad(Pad::Back))) {
        screen_ = Screen::Title;
        return {true, true};
    }

    const Fighter& me = fight_.fighter(0);
    const bool left = in.isHeld(stubn::ui::kButtonLeft) || pad(Pad::Left);
    const bool right = in.isHeld(stubn::ui::kButtonRight) || pad(Pad::Right);
    Intent p0;
    p0.forward = me.facingRight ? right : left;
    p0.back = me.facingRight ? left : right;
    p0.punch = in.isPressed(stubn::ui::kButtonA | stubn::ui::kButtonY) ||
               (in.touchPressed && pad(Pad::Punch));
    p0.kick = in.isPressed(stubn::ui::kButtonB | stubn::ui::kButtonX) ||
              (in.touchPressed && pad(Pad::Kick));
    p0.block = in.isHeld(stubn::ui::kButtonR | stubn::ui::kButtonL) || pad(Pad::Block);

    // The sparring partner just stands there, and gets up after a K.O.
    fight_.update(p0, Intent{});
    if (fight_.fighter(1).knockedOut() && ++koTimer_ >= kKoPause) {
        Fighter& partner = fight_.fighter(1);
        partner.health = kMaxHealth;
        partner.start(Move::Idle);
        koTimer_ = 0;
    }

    std::uint32_t shown = touchPads & ~(1u << static_cast<int>(Pad::Back));
    if (left) shown |= 1u << static_cast<int>(Pad::Left);
    if (right) shown |= 1u << static_cast<int>(Pad::Right);
    if (in.isHeld(stubn::ui::kButtonA | stubn::ui::kButtonY))
        shown |= 1u << static_cast<int>(Pad::Punch);
    if (in.isHeld(stubn::ui::kButtonB | stubn::ui::kButtonX))
        shown |= 1u << static_cast<int>(Pad::Kick);
    if (p0.block) shown |= 1u << static_cast<int>(Pad::Block);
    const bool bottomChanged = shown != padHeld_;
    padHeld_ = shown;
    return {true, bottomChanged};
}

void App::draw(Canvas& top, Canvas& bottom, Redraw what) {
    if (screen_ == Screen::Title) {
        if (what.any()) drawTitle(top, bottom);
        return;
    }
    if (what.top) drawTrainingTop(top);
    if (what.bottom) drawTrainingBottom(bottom);
}

void App::drawTitle(Canvas& top, Canvas& bottom) {
    std::memcpy(top.pixels(), stage_.data(), stage_.size() * sizeof(gfx::Color));
    const auto& font = stubnSans();
    top.fillRoundRect({40, 24, 176, 52}, tok::radius::md, col::ink);
    gfx::drawTextIn(top, font, "Raffn DS", {40, 28, 176, 26}, col::brass, gfx::Align::Center, 2);
    gfx::drawTextIn(top, font, tr(lang_, Text::Tagline), {40, 54, 176, 18}, col::paper);
    Fighter hero;
    hero.art = kRoster[0];
    hero.x = 128;
    drawFighter(top, hero);

    bottom.fillPattern(bottom.bounds(), col::woodDark, col::woodDeep, 6);
    gfx::drawTextIn(bottom, font, "Raffn DS", {0, 40, kW, 24}, col::paper, gfx::Align::Center, 2);
    const std::string language = std::string(tr(lang_, Text::LanguageLabel)) + ": " +
                                 std::string(tr(lang_, Text::LanguageName));
    stubn::ui::drawButton(bottom, titleButton(0), tr(lang_, Text::Training), ButtonVariant::Primary,
                          {focus_ == 0, false});
    stubn::ui::drawButton(bottom, titleButton(1), language, ButtonVariant::Secondary,
                          {focus_ == 1, false});
    stubn::ui::drawButtonHint(bottom, 8, kH - 18, "A", tr(lang_, Text::Select), col::paper,
                              col::paper, col::woodDeep);
}

void App::drawTrainingTop(Canvas& top) {
    std::memcpy(top.pixels(), stage_.data(), stage_.size() * sizeof(gfx::Color));
    const auto& font = stubnSans();
    // Health bars with names; the partner's bar runs from the right.
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight_.fighter(i);
        const Rect bar{i == 0 ? 8 : 136, 8, 112, 10};
        top.fillRect(bar, col::ink);
        const int fill = (bar.w - 2) * f.health / kMaxHealth;
        const gfx::Color c = f.health > kMaxHealth / 4 ? col::brass : col::red;
        top.fillRect({i == 0 ? bar.x + 1 : bar.right() - 1 - fill, bar.y + 1, fill, bar.h - 2}, c);
        const std::string name = i == 0 ? std::string(fighterName(lang_, f.art->id))
                                        : std::string(tr(lang_, Text::Sparring));
        gfx::drawTextIn(top, font, name, {bar.x, bar.bottom() + 2, bar.w, 12}, col::white,
                        i == 0 ? gfx::Align::Left : gfx::Align::Right);
    }
    // The fighter in front (the one attacking) is drawn last.
    const int first =
        fight_.fighter(0).move == Move::Punch || fight_.fighter(0).move == Move::Kick ? 1 : 0;
    drawFighter(top, fight_.fighter(first));
    drawFighter(top, fight_.fighter(1 - first));
    if (fight_.fighter(1).knockedOut()) {
        top.fillRoundRect({88, 56, 80, 32}, tok::radius::md, col::ink);
        gfx::drawTextIn(top, font, tr(lang_, Text::KnockOut), {88, 56, 80, 32}, col::brass,
                        gfx::Align::Center, 2);
    }
}

void App::drawTrainingBottom(Canvas& bottom) {
    const auto& font = stubnSans();
    bottom.fillPattern(bottom.bounds(), col::woodDark, col::woodDeep, 6);
    auto held = [&](Pad p) { return ((padHeld_ >> static_cast<int>(p)) & 1u) != 0; };
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Training), {100, 8, 148, 28}, col::paper,
                    gfx::Align::Right);
    for (Pad p : {Pad::Left, Pad::Right}) {
        stubn::ui::drawButton(bottom, padRect(p), "", ButtonVariant::Secondary, {false, held(p)});
        Rect r = padRect(p);
        if (held(p)) r.y += tok::size::buttonDepth;
        drawArrow(bottom, r, p == Pad::Right, col::ink);
    }
    stubn::ui::drawButton(bottom, padRect(Pad::Punch), tr(lang_, Text::Punch),
                          ButtonVariant::Primary, {false, held(Pad::Punch)});
    stubn::ui::drawButton(bottom, padRect(Pad::Kick), tr(lang_, Text::Kick), ButtonVariant::Primary,
                          {false, held(Pad::Kick)});
    stubn::ui::drawButton(bottom, padRect(Pad::Block), tr(lang_, Text::Block),
                          ButtonVariant::Secondary, {false, held(Pad::Block)});
    // Button hints for the console's keys.
    int y = 148;
    stubn::ui::drawDpadHint(bottom, 10, y, tr(lang_, Text::Move), col::paper);
    y += 14;
    int x = stubn::ui::drawButtonHint(bottom, 10, y, "A", tr(lang_, Text::Punch), col::paper,
                                      col::paper, col::woodDeep);
    stubn::ui::drawButtonHint(bottom, x + 6, y, "B", tr(lang_, Text::Kick), col::paper, col::paper,
                              col::woodDeep);
    y += 14;
    stubn::ui::drawButtonHint(bottom, 10, y, "R", tr(lang_, Text::Block), col::paper, col::paper,
                              col::woodDeep);
}

}  // namespace raffn
