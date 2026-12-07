#include "app.hpp"

#include <algorithm>
#include <cstring>
#include <string>

#include "stage.hpp"
#include "stubn/audio/audio.hpp"
#include "stubn/storage/file.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

#ifndef RAAFN_VERSION
#define RAAFN_VERSION "dev"
#endif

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

App::App(std::string settingsPath)
    : stage_(static_cast<std::size_t>(kWorldWidth * kH)),
      fight_(oetziArt, 0, laurinArt, 0),
      settingsPath_(std::move(settingsPath)) {
    if (!settingsPath_.empty()) {
        if (auto s = decodeSettings(stubn::storage::readFile(settingsPath_))) {
            lang_ = s->language;
            pick_ = s->fighter;
            stubn::audio::setMusicVolume(s->music);
            stubn::audio::setEffectsVolume(s->effects);
        }
    }
    Canvas c(stage_.data(), kWorldWidth, kH);
    drawRosengarten(c);
    stubn::audio::setCueEffects(static_cast<int>(Sfx::Move), static_cast<int>(Sfx::Confirm),
                                static_cast<int>(Sfx::Back));
    updateMusic();
}

void App::saveSettings() const {
    if (settingsPath_.empty()) return;
    Settings s;
    s.language = lang_;
    s.music = stubn::audio::musicVolume();
    s.effects = stubn::audio::effectsVolume();
    s.fighter = pick_;
    stubn::storage::writeFile(settingsPath_, encodeSettings(s));
}

void App::updateMusic() {
    if (screen_ == Screen::Title || screen_ == Screen::Select)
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
        const SpecialSpec& started = specialSpec(events.started[i]);
        switch (started.kind) {
            case SpecialKind::Ultimate:
                play(Sfx::Super);
                break;
            case SpecialKind::Teleport:
            case SpecialKind::Shield:
            case SpecialKind::Pact:
            case SpecialKind::Drop:
                play(Sfx::Magic);
                break;
            case SpecialKind::Projectile:
                play(started.look == Look::Ice ? Sfx::Ice : Sfx::Whoosh);
                break;
            default:
                if (isAttack(f.move) && f.moveTick == 0) play(Sfx::Whoosh);
                break;
        }
        const Move by = fight_.fighter(1 - i).move;
        const SpecialSpec& landed = specialSpec(events.landed[i]);
        switch (events.toFighter[i]) {
            case HitResult::Hit:
                if (landed.freeze > 0 || landed.look == Look::Ice || landed.look == Look::Snow)
                    play(Sfx::Ice);
                else
                    play(by == Move::Kick || by == Move::LowKick || landed.damage >= 10
                             ? Sfx::HeavyHit
                             : Sfx::Hit);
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
        case Pad::Special:
            return {90, 4, 76, 25};
        case Pad::Super:
            return {174, 4, 76, 25};
        default:
            return {};
    }
}

Rect App::fighterCard(int i) {
    return {6 + (i & 3) * 62, 38 + (i >> 2) * 50, 58, 46};
}

Rect App::titleButton(int i) {
    return {43, 37 + i * 27, 170, 25};
}

void App::startRound(Screen mode) {
    const FighterArt& me = rosterArt(pick_);
    // Duel: the other legend. Training: a sparring partner in the second costume.
    fight_ = Fight(me, 0, mode == Screen::Duel ? rosterArt(rival()) : me,
                   mode == Screen::Training ? 1 : 0);
    comboTicks_ = 0;
    camera_ = cameraTarget();
    koTimer_ = impactTicks_ = 0;
    padHeld_ = 0;
    screen_ = mode;
    duel_.nextRound();
    play(Sfx::Round);
}

Redraw App::update(const InputFrame& in) {
    ++tick_;
    if (screen_ == Screen::Title) return updateTitle(in);
    if (screen_ == Screen::Select) return updateSelect(in);
    return updateArena(in);
}

Redraw App::updateSelect(const InputFrame& in) {
    if (in.isPressed(stubn::ui::kButtonB | stubn::ui::kButtonStart) ||
        (in.touchPressed && inside(padRect(Pad::Back), in.touch))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        screen_ = Screen::Title;
        return {true, true};
    }
    int step = 0;
    if (in.isRepeated(stubn::ui::kButtonLeft)) step = -1;
    if (in.isRepeated(stubn::ui::kButtonRight)) step = 1;
    if (in.isRepeated(stubn::ui::kButtonUp)) step = -4;
    if (in.isRepeated(stubn::ui::kButtonDown)) step = 4;
    if (step != 0) {
        pick_ = (pick_ + step + 2 * kFighters) % kFighters;
        stubn::audio::cue(stubn::audio::Cue::Move);
        return {true, true};
    }
    bool go = in.isPressed(stubn::ui::kButtonA);
    if (in.touchPressed) {
        if (inside(selectButton(), in.touch)) go = true;
        for (int i = 0; i < kFighters; ++i) {
            if (!inside(fighterCard(i), in.touch)) continue;
            if (i == pick_) {  // a second tap on the same legend: fight
                go = true;
            } else {
                pick_ = i;
                stubn::audio::cue(stubn::audio::Cue::Move);
                return {true, true};
            }
        }
    }
    if (!go) return {};
    stubn::audio::cue(stubn::audio::Cue::Confirm);
    saveSettings();
    enterArena(mode_);
    return {true, true};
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
    int step = 0;  // volume buttons: -1 / +1, 0 = one up, wrapping to off
    if ((focus_ == 2 || focus_ == 3) && in.isRepeated(stubn::ui::kButtonLeft | stubn::ui::kButtonRight)) {
        activate = focus_;
        step = in.isRepeated(stubn::ui::kButtonLeft) ? -1 : 1;
    }
    if (in.touchPressed) {
        for (int i = 0; i < kTitleButtons; ++i) {
            const Rect r = titleButton(i);
            if (!inside(r, in.touch)) continue;
            activate = focus_ = i;
            // The ends of a volume button are "-" and "+".
            if (in.touch.x < r.x + 40) step = -1;
            if (in.touch.x >= r.right() - 40) step = 1;
        }
    }
    auto adjust = [&](int level) {
        if (step == 0) return level >= stubn::audio::kMaxVolume ? 0 : level + 1;
        const int v = level + step;
        return v < 0 ? 0 : (v > stubn::audio::kMaxVolume ? stubn::audio::kMaxVolume : v);
    };
    if (activate >= 0 && activate != 3) stubn::audio::cue(stubn::audio::Cue::Confirm);
    if (activate == 0 || activate == 1) {
        mode_ = activate == 0 ? Screen::Duel : Screen::Training;
        screen_ = Screen::Select;
        return {true, true};
    }
    if (activate == 2) {
        stubn::audio::setMusicVolume(adjust(stubn::audio::musicVolume()));
        saveSettings();
        return {false, true};
    }
    if (activate == 3) {
        stubn::audio::setEffectsVolume(adjust(stubn::audio::effectsVolume()));
        stubn::audio::cue(stubn::audio::Cue::Confirm);  // a sample at the new volume
        saveSettings();
        return {false, true};
    }
    if (activate == 4) {
        lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                      static_cast<int>(Language::Count));
        saveSettings();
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
            if (duel_.complete()) {
                // A win brings the next legend; a defeat the rematch.
                if (duel_.winner == 0) rival_ = (rival() + 1) % kFighters;
                enterArena(Screen::Duel);
            }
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
    p0.punch = in.isPressed(stubn::ui::kButtonA) || (in.touchPressed && pad(Pad::Punch));
    p0.kick = in.isPressed(stubn::ui::kButtonB) || (in.touchPressed && pad(Pad::Kick));
    p0.special = in.isPressed(stubn::ui::kButtonX) || (in.touchPressed && pad(Pad::Special));
    p0.ultimate = in.isPressed(stubn::ui::kButtonY) || (in.touchPressed && pad(Pad::Super));
    p0.block = in.isHeld(stubn::ui::kButtonR | stubn::ui::kButtonL) || pad(Pad::Block);

    p0.jump = in.isPressed(stubn::ui::kButtonUp) || (in.touchPressed && pad(Pad::Jump));
    p0.crouch = in.isHeld(stubn::ui::kButtonDown) || pad(Pad::Crouch) || pad(Pad::LowPunch) ||
                pad(Pad::LowKick);
    p0.punch |= in.touchPressed && pad(Pad::LowPunch);
    p0.kick |= in.touchPressed && pad(Pad::LowKick);
    // One stylus cannot hold "crouch" and tap "special": up close the touch
    // button gives the second special (the axe, the cap).
    if (in.touchPressed && pad(Pad::Special)) {
        const int gap = fight_.fighter(1).x - me.x;
        p0.crouch = (gap < 0 ? -gap : gap) < 60;
    }

    const Intent opponent = screen_ == Screen::Duel ? duel_.opponent(fight_) : Intent{};
    const Fight::Events events = fight_.update(p0, opponent);
    sounds(events);
    // The camera glides toward the middle of the fight.
    camera_ += std::clamp(cameraTarget() - camera_, -4, 4);
    if (comboTicks_ > 0) --comboTicks_;
    for (int i = 0; i < 2; ++i) {
        if (events.toFighter[i] != HitResult::None && fight_.fighter(i).combo >= 2) {
            comboShown_ = fight_.fighter(i).combo;
            comboTicks_ = 70;
            comboSide_ = 1 - i;
        }
    }
    if (screen_ == Screen::Training) {  // practise the ultimate: the meter refills
        for (int i = 0; i < 2; ++i) {
            Fighter& f = fight_.fighter(i);
            if (f.meter < kMaxMeter && (tick_ & 1)) ++f.meter;
        }
    }
    if (impactTicks_ > 0) --impactTicks_;
    for (int i = 0; i < 2; ++i) {
        if (events.toFighter[i] == HitResult::None) continue;
        const Fighter& attacker = fight_.fighter(1 - i);
        const Fighter& target = fight_.fighter(i);
        impact_ = {target.x + (target.facingRight ? 8 : -8),
                   kGroundY - attacker.height() - (isLowAttack(attacker.move) ? 22 : 51)};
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
    if (in.isHeld(stubn::ui::kButtonX)) shown |= 1u << static_cast<int>(Pad::Special);
    if (in.isHeld(stubn::ui::kButtonY)) shown |= 1u << static_cast<int>(Pad::Super);
    if (in.isHeld(stubn::ui::kButtonDown)) shown |= 1u << static_cast<int>(Pad::Crouch);
    if (p0.block) shown |= 1u << static_cast<int>(Pad::Block);
    const int meterStep = fight_.fighter(0).meter / 4;  // redraw the Super bar as it fills
    const bool bottomChanged = shown != padHeld_ || meterStep != meterShown_;
    meterShown_ = meterStep;
    padHeld_ = shown;
    return {true, bottomChanged};
}

void App::draw(Canvas& top, Canvas& bottom, Redraw what) {
    if (screen_ == Screen::Title) {
        if (what.any()) drawTitle(top, bottom);
        return;
    }
    if (screen_ == Screen::Select) {
        if (what.any()) drawSelect(top, bottom);
        return;
    }
    if (what.top) drawArenaTop(top);
    if (what.bottom) drawArenaBottom(bottom);
}

int App::cameraTarget() const {
    const int middle = (fight_.fighter(0).x + fight_.fighter(1).x) / 2;
    return std::clamp(middle - kW / 2, 0, kWorldWidth - kW);
}

void App::drawStage(Canvas& top, int camera) const {
    for (int y = 0; y < kH; ++y)
        std::memcpy(top.pixels() + y * top.stride(), stage_.data() + y * kWorldWidth + camera,
                    kW * sizeof(gfx::Color));
}

void App::drawTitle(Canvas& top, Canvas& bottom) {
    drawStage(top, (kWorldWidth - kW) / 2);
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
    auto volume = [&](Text name, int level) {
        return std::string(tr(lang_, name)) + ": " +
               (level > 0 ? std::to_string(level) : std::string(tr(lang_, Text::Off)));
    };
    for (int i : {2, 3}) {
        const Rect r = titleButton(i);
        const bool music = i == 2;
        stubn::ui::drawButton(
            bottom, r,
            volume(music ? Text::Music : Text::Sound,
                   music ? stubn::audio::musicVolume() : stubn::audio::effectsVolume()),
            ButtonVariant::Secondary, {focus_ == i, false});
        const int cy = r.y + (r.h - tok::size::buttonDepth) / 2;
        bottom.fillRect({r.x + 10, cy - 1, 9, 3}, col::ink);  // "-"
        bottom.fillRect({r.right() - 19, cy - 1, 9, 3}, col::ink);  // "+"
        bottom.fillRect({r.right() - 16, cy - 4, 3, 9}, col::ink);
    }
    stubn::ui::drawButton(bottom, titleButton(4), language, ButtonVariant::Secondary,
                          {focus_ == 4, false});
    stubn::ui::drawButtonHint(bottom, 8, kH - 18, "A", tr(lang_, Text::Select), col::paper,
                              col::paper, col::woodDeep);
    gfx::drawTextIn(bottom, font, "v" RAAFN_VERSION, {kW - 80, kH - 18, 74, 14},
                    gfx::hex(0x8B7F96), gfx::Align::Right);
}

void App::drawSelect(Canvas& top, Canvas& bottom) {
    drawStage(top, (kWorldWidth - kW) / 2);
    const auto& font = stubnSans();
    const FighterArt& art = rosterArt(pick_);
    const Moveset& moves = moveset(art);
    top.fillRoundRect({4, 4, 248, 22}, tok::radius::md, col::ink);
    gfx::drawTextIn(top, font, tr(lang_, Text::ChooseFighter), {4, 4, 248, 22}, col::paper);
    Fighter hero;
    hero.art = &art;
    hero.x = 64;
    drawFighter(top, hero);
    const Rect panel{128, 32, 122, 118};
    top.fillRoundRect(panel, tok::radius::md, col::ink);
    const auto name = fighterName(lang_, art.id);
    const int nameScale = gfx::measureText(font, name) * 2 <= panel.w - 8 ? 2 : 1;
    gfx::drawTextIn(top, font, name, {panel.x, 36, panel.w, 22}, col::brass, gfx::Align::Center,
                    nameScale);
    struct Line {
        const char* key;
        Special move;
    };
    const std::string low = std::string(tr(lang_, Text::Crouch)) + " + X";
    const Line lines[] = {{"X", moves.special}, {low.c_str(), moves.lowSpecial},
                          {"Y", moves.ultimate}};
    for (int i = 0; i < 3; ++i) {
        const int y = 60 + i * 22;
        gfx::drawTextIn(top, font, lines[i].key, {panel.x + 6, y, panel.w - 12, 10}, col::paperShade,
                        gfx::Align::Left);
        gfx::drawTextIn(top, font, specialName(lang_, lines[i].move),
                        {panel.x + 6, y + 9, panel.w - 12, 12},
                        i == 2 ? col::brass : col::paper, gfx::Align::Left);
    }
    // Duel: who the CPU sends; the last legend is the final boss.
    std::string footer;
    if (mode_ == Screen::Duel)
        footer = std::string(tr(lang_, Text::Versus)) + " " +
                 std::string(fighterName(lang_, rosterArt(rival()).id));
    else if (pick_ == kFighters - 1)
        footer = tr(lang_, Text::Boss);
    gfx::drawTextIn(top, font, footer, {panel.x + 4, 128, panel.w - 8, 18}, col::paperShade);

    bottom.clear(gfx::hex(0x382F40));
    bottom.fillRect({0, 0, kW, 33}, gfx::hex(0x2A2431));
    bottom.hline(0, 32, kW, gfx::hex(0x8B6B66));
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    stubn::ui::drawButton(bottom, selectButton(), tr(lang_, Text::Select), ButtonVariant::Primary,
                          {});
    for (int i = 0; i < kFighters; ++i) {
        const Rect r = fighterCard(i);
        const bool on = i == pick_;
        bottom.fillRoundRect(r, tok::radius::md, on ? col::brass : gfx::hex(0x2A2431));
        const Rect inner{r.x + 3, r.y + 3, r.w - 6, r.h - 6};
        bottom.fillRoundRect(inner, tok::radius::md,
                             i == kFighters - 1 ? gfx::hex(0x4A2E36)
                                                : gfx::hex(on ? 0x5A4E68 : 0x30293C));
        // Portrait: head and shoulders of the idle pose at 1x.
        const FighterArt& legend = rosterArt(i);
        const gfx::AnimFrame& fr = legend.move(Move::Idle).clip.frames[0];
        bottom.setClip(inner);
        bottom.drawIndexed(fr.pixels, legend.width, legend.height, legend.width,
                           legend.palettes[0], r.x + r.w / 2 - 26, r.y + 2);
        bottom.resetClip();
    }
}

void App::drawArenaTop(Canvas& top) {
    drawStage(top, camera_);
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
        // Ultimate meter.
        const Rect meter{bar.x, 29, bar.w, 2};
        const int filled = meter.w * f.meter / kMaxMeter;
        top.fillRect(meter, col::inkSoft);
        const bool full = f.meter >= kMaxMeter;
        top.fillRect({i == 0 ? meter.x : meter.right() - filled, meter.y, filled, meter.h},
                     full && (tick_ & 8) ? gfx::hex(0xFFFFFF) : gfx::hex(0x6FD0F0));
        const int w = 26 - f.height() / 4;
        top.fillRoundRect({f.x - camera_ - w / 2, kGroundY - 2, w, 5}, 2, gfx::hex(0x775650));
    }
    if (screen_ == Screen::Duel) {
        const int seconds = (duel_.remaining + 59) / 60;
        const char time[] = {static_cast<char>('0' + seconds / 10),
                             static_cast<char>('0' + seconds % 10), 0};
        gfx::drawTextIn(top, font, time, {112, 3, 32, 24}, col::paper, gfx::Align::Center, 2);
    }
    // The fighter in front (the one attacking) is drawn last.
    const int first = isAttack(fight_.fighter(0).move) ? 1 : 0;
    top.setOrigin({camera_, 0});  // the fight is in world coordinates
    drawFighter(top, fight_.fighter(first));
    drawFighter(top, fight_.fighter(1 - first));
    drawEffects(top, fight_, tick_);
    top.setOrigin({0, 0});
    if (fight_.superFlash() > 0 && fight_.superBy() >= 0) {
        const Fighter& f = fight_.fighter(fight_.superBy());
        top.fillRoundRect({28, 60, 200, 36}, tok::radius::md, col::ink);
        const auto name = specialName(lang_, f.special);
        gfx::drawTextIn(top, font, name, {28, 60, 200, 36}, col::brass, gfx::Align::Center,
                        gfx::measureText(font, name) * 2 <= 192 ? 2 : 1);
    }
    if (comboTicks_ > 0 && comboShown_ >= 2) {
        const std::string hits =
            std::to_string(comboShown_) + " " + std::string(tr(lang_, Text::Hits)) + "!";
        gfx::drawTextIn(top, font, hits, {comboSide_ == 0 ? 8 : 128, 36, 120, 16}, col::brass,
                        comboSide_ == 0 ? gfx::Align::Left : gfx::Align::Right);
    }
    if (impactTicks_ && !duel_.roundOver) {
        const int radius = 8 - impactTicks_;
        const auto color = blocked_ ? gfx::hex(0xA8E8E1) : gfx::hex(0xFFF0AA);
        const int x = impact_.x - camera_;
        top.hline(x - radius - 3, impact_.y, 3, color);
        top.hline(x + radius, impact_.y, 3, color);
        top.vline(x, impact_.y - radius - 3, 3, color);
        top.vline(x, impact_.y + radius, 3, color);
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
    if (duel_.roundOver) {
        gfx::drawTextIn(bottom, font, tr(lang_, Text::FirstToTwo), {88, 4, 160, 25}, col::paper,
                        gfx::Align::Right);
        Text result = Text::DrawRound;
        if (duel_.winner == 0) result = duel_.complete() ? Text::Victory : Text::WonRound;
        if (duel_.winner == 1) result = duel_.complete() ? Text::Defeat : Text::LostRound;
        gfx::drawTextIn(bottom, font, tr(lang_, result), {0, 49, kW, 32}, col::brass,
                        gfx::Align::Center, 2);
        stubn::ui::drawButton(bottom, continueButton(),
                              tr(lang_, !duel_.complete()  ? Text::Continue
                                        : duel_.winner == 0 ? Text::NextRival
                                                            : Text::Rematch),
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
    const Fighter& me = fight_.fighter(0);
    const bool full = me.meter >= kMaxMeter;
    stubn::ui::drawButton(bottom, padRect(Pad::Special), tr(lang_, Text::Special),
                          ButtonVariant::Secondary, {false, held(Pad::Special)});
    stubn::ui::drawButton(bottom, padRect(Pad::Super), tr(lang_, Text::Super),
                          full ? ButtonVariant::Primary : ButtonVariant::Secondary,
                          {false, held(Pad::Super)});
    const Rect sr = padRect(Pad::Super);
    bottom.fillRect({sr.x + 4, 30, sr.w - 8, 2}, col::inkSoft);
    bottom.fillRect({sr.x + 4, 30, (sr.w - 8) * me.meter / kMaxMeter, 2}, gfx::hex(0x6FD0F0));
    for (Pad p : {Pad::Left, Pad::Right}) {
        Rect r = padRect(p);
        stubn::ui::drawButton(bottom, r, "", ButtonVariant::Secondary, {false, held(p)});
        if (held(p)) r.y += tok::size::buttonDepth;
        drawArrow(bottom, r, p == Pad::Right, col::ink);
    }
}

}  // namespace raafn
