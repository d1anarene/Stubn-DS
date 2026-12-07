#include "app.hpp"

#include <cstring>
#include <string>

#include "stage.hpp"
#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace raafn {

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
constexpr int kTitleButtons = 5;  // duel, training, music, sounds, language

void play(Sfx sfx) { stubn::audio::playEffect(static_cast<int>(sfx)); }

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

App::App() : stage_(static_cast<std::size_t>(kW * kH)), fight_(oetziArt, 0, laurinArt, 0) {
    Canvas c(stage_.data(), kW, kH);
    drawRosengarten(c);
    stubn::audio::setCueEffects(static_cast<int>(Sfx::Move), static_cast<int>(Sfx::Confirm),
                                static_cast<int>(Sfx::Back));
    updateMusic();
}

void App::updateMusic() {
    if (screen_ == Screen::Title)
        stubn::audio::playMusic(static_cast<int>(Music::Menu));
    else
        stubn::audio::playMusic(static_cast<int>(Music::Fight1) + fightTrack_, false);
}

void App::enterArena(Screen mode) {
    duel_ = {};
    fightTrack_ = fightTrack_ + 1 == kFightTracks ? 0 : fightTrack_ + 1;
    startRound(mode);
    updateMusic();
}

void App::sounds(const Fight::Events& events) {
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight_.fighter(i);
        if (isAttack(f.move) && f.moveTick == 0) play(Sfx::Whoosh);
        const Move by = fight_.fighter(1 - i).move;
        switch (events.toFighter[i]) {
            case HitResult::Hit:
                play(by == Move::Kick || by == Move::LowKick ? Sfx::HeavyHit : Sfx::Hit);
                break;
            case HitResult::Blocked:
                play(Sfx::Block);
                break;
            case HitResult::KnockOut:
                play(Sfx::Ko);
                break;
            case HitResult::None:
                break;
        }
    }
}

Rect App::padRect(Pad p) {
    switch (p) {
        case Pad::Jump:
            return {6, 48, 76, 31};
        case Pad::Punch:
            return {90, 48, 76, 31};
        case Pad::Kick:
            return {174, 48, 76, 31};
        case Pad::Crouch:
            return {6, 98, 76, 31};
        case Pad::LowPunch:
            return {90, 98, 76, 31};
        case Pad::LowKick:
            return {174, 98, 76, 31};
        case Pad::Left:
            return {6, 148, 76, 34};
        case Pad::Right:
            return {90, 148, 76, 34};
        case Pad::Block:
            return {174, 148, 76, 34};
        case Pad::Back:
            return {6, 4, 76, 25};
        default:
            return {};
    }
}

Rect App::titleButton(int i) {
    return {43, 37 + i * 27, 170, 25};
}

void App::startRound(Screen mode) {
    fight_ = Fight(oetziArt, 0, mode == Screen::Duel ? laurinArt : oetziArt,
                   mode == Screen::Training ? 1 : 0);
    koTimer_ = impactTicks_ = 0;
    padHeld_ = 0;
    screen_ = mode;
    duel_.nextRound();
    play(Sfx::Round);
}

Redraw App::update(const InputFrame& in) {
    return screen_ == Screen::Title ? updateTitle(in) : updateArena(in);
}

Redraw App::updateTitle(const InputFrame& in) {
    int activate = -1;
    if (in.isRepeated(stubn::ui::kButtonUp | stubn::ui::kButtonDown)) {
        focus_ = (focus_ + (in.isRepeated(stubn::ui::kButtonUp) ? kTitleButtons - 1 : 1)) %
                 kTitleButtons;
        stubn::audio::cue(stubn::audio::Cue::Move);
        return {false, true};
    }
    if (in.isPressed(stubn::ui::kButtonA)) activate = focus_;
    if (in.touchPressed) {
        for (int i = 0; i < kTitleButtons; ++i)
            if (inside(titleButton(i), in.touch)) activate = focus_ = i;
    }
    if (activate >= 0) stubn::audio::cue(stubn::audio::Cue::Confirm);
    if (activate == 0 || activate == 1) {
        enterArena(activate == 0 ? Screen::Duel : Screen::Training);
        return {true, true};
    }
    if (activate == 2) {
        stubn::audio::setMusicEnabled(!stubn::audio::musicEnabled());
        return {false, true};
    }
    if (activate == 3) {
        stubn::audio::setEffectsEnabled(!stubn::audio::effectsEnabled());
        stubn::audio::cue(stubn::audio::Cue::Confirm);  // heard only when switched on
        return {false, true};
    }
    if (activate == 4) {
        lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                      static_cast<int>(Language::Count));
        return {true, true};
    }
    return {};
}

Redraw App::updateArena(const InputFrame& in) {
    // Touch: a pad is held while the stylus is on it.
    std::uint32_t touchPads = 0;
    if (in.touching || in.touchPressed) {
        for (int p = 0; p < static_cast<int>(Pad::Count); ++p)
            if (inside(padRect(static_cast<Pad>(p)), in.touch)) touchPads |= 1u << p;
    }
    auto pad = [&](Pad p) { return (touchPads >> static_cast<int>(p)) & 1u; };
    if (in.isPressed(stubn::ui::kButtonStart | stubn::ui::kButtonSelect) ||
        (in.touchPressed && pad(Pad::Back))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        screen_ = Screen::Title;
        updateMusic();
        return {true, true};
    }
    // Fight tracks end after a few minutes; the next one follows.
    if (stubn::audio::musicFinished()) {
        fightTrack_ = fightTrack_ + 1 == kFightTracks ? 0 : fightTrack_ + 1;
        updateMusic();
    }

    if (screen_ == Screen::Duel && duel_.roundOver) {
        for (int i = 0; i < 2; ++i) fight_.fighter(i).advanceFrame();
        if (in.isPressed(stubn::ui::kButtonA) ||
            (in.touchPressed && inside(continueButton(), in.touch))) {
            stubn::audio::cue(stubn::audio::Cue::Confirm);
            if (duel_.complete())
                enterArena(Screen::Duel);
            else
                startRound(Screen::Duel);
            return {true, true};
        }
        return {true, false};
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

    p0.jump = in.isPressed(stubn::ui::kButtonUp) || (in.touchPressed && pad(Pad::Jump));
    p0.crouch = in.isHeld(stubn::ui::kButtonDown) || pad(Pad::Crouch) || pad(Pad::LowPunch) ||
                pad(Pad::LowKick);
    p0.punch |= in.touchPressed && pad(Pad::LowPunch);
    p0.kick |= in.touchPressed && pad(Pad::LowKick);

    const Intent opponent = screen_ == Screen::Duel ? duel_.opponent(fight_) : Intent{};
    const Fight::Events events = fight_.update(p0, opponent);
    sounds(events);
    if (impactTicks_ > 0) --impactTicks_;
    for (int i = 0; i < 2; ++i) {
        if (events.toFighter[i] == HitResult::None) continue;
        const Fighter& attacker = fight_.fighter(1 - i);
        const Fighter& target = fight_.fighter(i);
        impact_ = {target.x + (target.facingRight ? 11 : -11),
                   kGroundY - attacker.height() - (isLowAttack(attacker.move) ? 29 : 68)};
        blocked_ = events.toFighter[i] == HitResult::Blocked;
        impactTicks_ = 6;
    }
    if (screen_ == Screen::Duel) {
        duel_.judge(fight_.fighter(0).health, fight_.fighter(1).health);
        if (duel_.roundOver) {
            if (duel_.complete()) play(duel_.winner == 0 ? Sfx::Victory : Sfx::Defeat);
            return {true, true};
        }
    } else if (fight_.fighter(1).knockedOut() && ++koTimer_ >= kKoPause) {
        Fighter& partner = fight_.fighter(1);
        partner.health = kMaxHealth;
        partner.start(Move::Idle);
        koTimer_ = 0;
    }

    std::uint32_t shown = touchPads & ~(1u << static_cast<int>(Pad::Back));
    if (left) shown |= 1u << static_cast<int>(Pad::Left);
    if (right) shown |= 1u << static_cast<int>(Pad::Right);
    if (in.isHeld(stubn::ui::kButtonA | stubn::ui::kButtonY))
        shown |= 1u << static_cast<int>(p0.crouch ? Pad::LowPunch : Pad::Punch);
    if (in.isHeld(stubn::ui::kButtonB | stubn::ui::kButtonX))
        shown |= 1u << static_cast<int>(p0.crouch ? Pad::LowKick : Pad::Kick);
    if (p0.jump) shown |= 1u << static_cast<int>(Pad::Jump);
    if (in.isHeld(stubn::ui::kButtonDown)) shown |= 1u << static_cast<int>(Pad::Crouch);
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
    if (what.top) drawArenaTop(top);
    if (what.bottom) drawArenaBottom(bottom);
}

void App::drawTitle(Canvas& top, Canvas& bottom) {
    std::memcpy(top.pixels(), stage_.data(), stage_.size() * sizeof(gfx::Color));
    const auto& font = stubnSans();
    top.fillRoundRect({40, 4, 176, 50}, tok::radius::md, col::ink);
    gfx::drawTextIn(top, font, "Raafn DS", {40, 8, 176, 26}, col::brass, gfx::Align::Center, 2);
    gfx::drawTextIn(top, font, tr(lang_, Text::Tagline), {40, 34, 176, 18}, col::paper);
    Fighter hero;
    hero.art = &oetziArt;
    hero.x = 76;
    drawFighter(top, hero);
    hero.art = &laurinArt;
    hero.facingRight = false;
    hero.x = 184;
    drawFighter(top, hero);

    bottom.clear(gfx::hex(0x382F40));
    bottom.fillRect({0, 0, kW, 33}, gfx::hex(0x2A2431));
    bottom.hline(0, 32, kW, gfx::hex(0x8B6B66));
    gfx::drawTextIn(bottom, font, "Raafn DS", {0, 2, kW, 30}, col::paper, gfx::Align::Center, 2);
    const std::string language = std::string(tr(lang_, Text::LanguageLabel)) + ": " +
                                 std::string(tr(lang_, Text::LanguageName));
    stubn::ui::drawButton(bottom, titleButton(0), tr(lang_, Text::DuelMode), ButtonVariant::Primary,
                          {focus_ == 0, false});
    stubn::ui::drawButton(bottom, titleButton(1), tr(lang_, Text::Training),
                          ButtonVariant::Secondary, {focus_ == 1, false});
    auto toggle = [&](Text name, bool on) {
        return std::string(tr(lang_, name)) + ": " + std::string(tr(lang_, on ? Text::On : Text::Off));
    };
    stubn::ui::drawButton(bottom, titleButton(2), toggle(Text::Music, stubn::audio::musicEnabled()),
                          ButtonVariant::Secondary, {focus_ == 2, false});
    stubn::ui::drawButton(bottom, titleButton(3),
                          toggle(Text::Sound, stubn::audio::effectsEnabled()),
                          ButtonVariant::Secondary, {focus_ == 3, false});
    stubn::ui::drawButton(bottom, titleButton(4), language, ButtonVariant::Secondary,
                          {focus_ == 4, false});
    stubn::ui::drawButtonHint(bottom, 8, kH - 18, "A", tr(lang_, Text::Select), col::paper,
                              col::paper, col::woodDeep);
}

void App::drawArenaTop(Canvas& top) {
    std::memcpy(top.pixels(), stage_.data(), stage_.size() * sizeof(gfx::Color));
    const auto& font = stubnSans();
    top.fillRect({0, 0, kW, 31}, gfx::hex(0x30293C));
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight_.fighter(i);
        const Rect bar{i == 0 ? 7 : 143, 17, 106, 7};
        top.fillRect(bar, col::ink);
        const int fill = (bar.w - 2) * f.health / kMaxHealth;
        const int x = i == 0 ? bar.x + 1 : bar.right() - 1 - fill;
        top.fillRect({x, bar.y + 1, fill, 5}, f.health > 25 ? col::brass : col::red);
        top.hline(x, bar.y + 1, fill, col::paperShade);
        const auto name = i == 1 && screen_ == Screen::Training ? tr(lang_, Text::Sparring)
                                                                : fighterName(lang_, f.art->id);
        gfx::drawTextIn(top, font, name, {bar.x, 1, bar.w, 14}, col::white,
                        i == 0 ? gfx::Align::Left : gfx::Align::Right);
        if (screen_ == Screen::Duel) {
            for (int n = 0; n < 2; ++n)
                top.fillRect({i == 0 ? bar.x + n * 9 : bar.right() - 7 - n * 9, 26, 7, 2},
                             duel_.wins[i] > n ? col::brass : col::inkSoft);
        }
        const int w = 34 - f.height() / 4;
        top.fillRoundRect({f.x - w / 2, kGroundY - 2, w, 5}, 2, gfx::hex(0x775650));
    }
    if (screen_ == Screen::Duel) {
        const int seconds = (duel_.remaining + 59) / 60;
        const char time[] = {static_cast<char>('0' + seconds / 10),
                             static_cast<char>('0' + seconds % 10), 0};
        gfx::drawTextIn(top, font, time, {112, 3, 32, 24}, col::paper, gfx::Align::Center, 2);
    }
    // The fighter in front (the one attacking) is drawn last.
    const int first = isAttack(fight_.fighter(0).move) ? 1 : 0;
    drawFighter(top, fight_.fighter(first));
    drawFighter(top, fight_.fighter(1 - first));
    if (impactTicks_ && !duel_.roundOver) {
        const int radius = 8 - impactTicks_;
        const auto color = blocked_ ? gfx::hex(0xA8E8E1) : gfx::hex(0xFFF0AA);
        top.hline(impact_.x - radius - 3, impact_.y, 3, color);
        top.hline(impact_.x + radius, impact_.y, 3, color);
        top.vline(impact_.x, impact_.y - radius - 3, 3, color);
        top.vline(impact_.x, impact_.y + radius, 3, color);
    }
    if (screen_ == Screen::Training && fight_.fighter(1).knockedOut()) {
        top.fillRoundRect({88, 56, 80, 32}, tok::radius::md, col::ink);
        gfx::drawTextIn(top, font, tr(lang_, Text::KnockOut), {88, 56, 80, 32}, col::brass,
                        gfx::Align::Center, 2);
    }
}

void App::drawArenaBottom(Canvas& bottom) {
    const auto& font = stubnSans();
    bottom.clear(gfx::hex(0x382F40));
    bottom.fillRect({0, 0, kW, 33}, gfx::hex(0x2A2431));
    bottom.hline(0, 32, kW, gfx::hex(0x8B6B66));
    auto held = [&](Pad p) { return ((padHeld_ >> static_cast<int>(p)) & 1u) != 0; };
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    gfx::drawTextIn(bottom, font,
                    tr(lang_, screen_ == Screen::Training ? Text::Training : Text::FirstToTwo),
                    {88, 4, 160, 25}, col::paper, gfx::Align::Right);
    if (duel_.roundOver) {
        Text result = Text::DrawRound;
        if (duel_.winner == 0) result = duel_.complete() ? Text::Victory : Text::WonRound;
        if (duel_.winner == 1) result = duel_.complete() ? Text::Defeat : Text::LostRound;
        gfx::drawTextIn(bottom, font, tr(lang_, result), {0, 49, kW, 32}, col::brass,
                        gfx::Align::Center, 2);
        stubn::ui::drawButton(bottom, continueButton(),
                              tr(lang_, duel_.complete() ? Text::Rematch : Text::Continue),
                              ButtonVariant::Primary, {true, false});
        stubn::ui::drawButtonHint(bottom, 8, 171, "A", tr(lang_, Text::Select), col::paper,
                                  col::paper, col::woodDeep);
        return;
    }
    struct Control {
        Pad pad;
        Text label;
        const char* key;
    };
    static constexpr Control controls[] = {{Pad::Jump, Text::Jump, ""},
                                           {Pad::Punch, Text::Punch, "A"},
                                           {Pad::Kick, Text::Kick, "B"},
                                           {Pad::Crouch, Text::Crouch, ""},
                                           {Pad::LowPunch, Text::LowPunch, "+ A"},
                                           {Pad::LowKick, Text::LowKick, "+ B"},
                                           {Pad::Block, Text::Block, "R / L"}};
    for (auto c : controls) {
        const Rect r = padRect(c.pad);
        const bool low = c.pad == Pad::LowPunch || c.pad == Pad::LowKick;
        if (low || c.pad == Pad::Jump || c.pad == Pad::Crouch) {
            const int cx = r.x + r.w / 2 - (low ? 12 : 0);
            for (int i = 0; i < 4; ++i)
                bottom.hline(cx - i, r.y - (c.pad == Pad::Jump ? 11 - i : 6 + i), i * 2 + 1,
                             col::paper);
        }
        gfx::drawTextIn(bottom, font, c.key, {r.x + (low ? 6 : 0), r.y - 14, r.w, 12}, col::paper);
        stubn::ui::drawButton(bottom, r, tr(lang_, c.label),
                              (c.pad == Pad::Punch || c.pad == Pad::Kick)
                                  ? ButtonVariant::Primary
                                  : ButtonVariant::Secondary,
                              {false, held(c.pad)});
    }
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Move), {6, 134, 160, 12}, col::paper);
    for (Pad p : {Pad::Left, Pad::Right}) {
        Rect r = padRect(p);
        stubn::ui::drawButton(bottom, r, "", ButtonVariant::Secondary, {false, held(p)});
        if (held(p)) r.y += tok::size::buttonDepth;
        drawArrow(bottom, r, p == Pad::Right, col::ink);
    }
}

}  // namespace raafn
