#include "app.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <string>

#include "stage.hpp"
#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/storage/file.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

#ifndef RAAFN_VERSION
#define RAAFN_VERSION "dev"
#endif

namespace raafn {

namespace col = stubn::ui::tokens::color;
namespace tok = stubn::ui::tokens;
namespace glow = tok::evening;
using gfx::Canvas;
using gfx::Rect;
using stubn::gfx::fonts::stubnSans;
using stubn::ui::ButtonVariant;
using stubn::ui::InputFrame;

namespace {

constexpr int kW = gfx::kScreenWidth;
constexpr int kH = gfx::kScreenHeight;
constexpr int kKoPause = 150;  // frames before the partner gets up again
constexpr int kTitleRows = 5;
constexpr int kStoryButton = 5;  // right of Duel
struct Chapter {
    Stage stage;
    Text place, scene;
    int rival, alternate;
};
constexpr Chapter chapters[] = {{Stage::Garden, Text::Garden, Text::Roses, 1, 6},
                                {Stage::Arcades, Text::Arcades, Text::Tracks, 2, 9},
                                {Stage::Parlour, Text::Parlour, Text::Ember, 3, 7},
                                {Stage::Pass, Text::Pass, Text::Bell, 4, 8},
                                {Stage::Glacier, Text::Glacier, Text::Ice, 5, 0},
                                {Stage::Schlern, Text::Schlern, Text::Beast, 10, 10}};
constexpr int kChapters = static_cast<int>(std::size(chapters));
constexpr int kBrawlButton = 7;
constexpr int kArrowMemory = 15;  // frames an arrow pad still counts for the next tap

void play(Sfx sfx) {
    stubn::audio::playEffect(static_cast<int>(sfx));
}

bool inside(const Rect& r, gfx::Point p) {
    return p.x >= r.x && p.y >= r.y && p.x < r.right() && p.y < r.bottom();
}

}  // namespace

App::App(std::string settingsPath, Wireless::Radio* radio)
    : link_(radio),
      stage_(static_cast<std::size_t>(kWorldWidth * kH)),
      fight_(oetziArt, 0, laurinArt, 0),
      brawl_([] {
          const FighterArt* arts[] = {&oetziArt, &laurinArt};
          return raafn::Brawl(0, arts, 2);
      }()),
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

void App::saveSettings() {
    if (settingsPath_.empty()) {
        saveFailed_ = true;
        return;
    }
    Settings s;
    s.language = lang_;
    s.music = stubn::audio::musicVolume();
    s.effects = stubn::audio::effectsVolume();
    s.fighter = pick_;
    saveFailed_ = !stubn::storage::writeFile(settingsPath_, encodeSettings(s));
}

void App::updateMusic() {
    if (screen_ == Screen::Title || screen_ == Screen::Select || screen_ == Screen::Lobby ||
        screen_ == Screen::ArenaSelect)
        stubn::audio::playMusic(static_cast<int>(Music::Menu));
    else
        stubn::audio::playMusic(static_cast<int>(Music::Fight1) + fightTrack_, false);
}

int App::rival() const {
    if (multiplayer_ && link_.opponent() >= 0) return link_.opponent();
    if (!story_) return rival_ == pick_ ? (rival_ + 1) % kFighters : rival_;
    const auto& c = chapters[chapter_];
    return pick_ == c.rival ? c.alternate : c.rival;
}

bool App::storyWon() const {
    return story_ && chapter_ == kChapters - 1 && duel_.complete() && duel_.winner == 0;
}

void App::leaveArena() {
    if (multiplayer_) link_.stop();
    multiplayer_ = false;
    if (story_) {
        Canvas c(stage_.data(), kWorldWidth, kH);
        drawRosengarten(c);
    }
    screen_ = Screen::Title;
    story_ = intro_ = false;
    updateMusic();
}

void App::enterArena(Screen mode) {
    if (story_ && intro_) {
        Canvas c(stage_.data(), kWorldWidth, kH);
        drawBackdrop(c, chapters[chapter_].stage);
    }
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
    // Left: a D-pad cross with wide up/down arms (their labels are long).
    // Right: round punch and kick, then low attacks, specials and block.
    switch (p) {
        case Pad::Jump:
            return {20, 38, 68, 40};
        case Pad::Crouch:
            return {20, 126, 68, 40};
        case Pad::Left:
            return {2, 80, 38, 44};
        case Pad::Right:
            return {68, 80, 38, 44};
        case Pad::Punch:
            return {115, 36, 56, 56};
        case Pad::Kick:
            return {189, 36, 56, 56};
        case Pad::LowPunch:
            return {108, 98, 70, 26};
        case Pad::LowKick:
            return {182, 98, 70, 26};
        case Pad::Special:
            return {108, 130, 70, 28};
        case Pad::Super:
            return {182, 130, 70, 28};
        case Pad::Block:
            return {182, 164, 70, 26};
        case Pad::LowSpecial:
            return {108, 164, 70, 26};
        case Pad::Back:
            return {4, 3, 60, 26};
        default:
            return {};
    }
}

Rect App::fighterCard(int i) {
    return {6 + (i & 3) * 62, 38 + (i >> 2) * 50, 58, 46};
}

Rect App::titleButton(int i) {
    if (i == 0) return {4, 37, 59, 25};
    if (i == kStoryButton) return {66, 37, 73, 25};
    if (i == kBrawlButton) return {142, 37, 110, 25};
    if (i == 1 || i == kWirelessButton) return {i == 1 ? 4 : 130, 64, 122, 25};
    return {22, 37 + i * 27, 212, 25};
}

void App::startRound(Screen mode) {
    ready_ = 0;
    const int other = mode == Screen::Training ? pick_ : rival();
    const int left = localSide() == 0 ? pick_ : other;
    const int right = localSide() == 0 ? other : pick_;
    fight_ = Fight(rosterArt(left), 0, rosterArt(right), left == right ? 1 : 0);
    comboTicks_ = 0;
    camera_ = cameraTarget();
    koTimer_ = impactTicks_ = arrowTicks_ = 0;
    padHeld_ = 0;
    screen_ = mode;
    duel_.nextRound();
    if (!intro_) play(Sfx::Round);
}

Redraw App::update(const InputFrame& in) {
    ++tick_;
    if (screen_ == Screen::Title) return updateTitle(in);
    if (screen_ == Screen::Select) return updateSelect(in);
    if (screen_ == Screen::Lobby) return updateLobby(in);
    if (screen_ == Screen::ArenaSelect) return updateArenaSelect(in);
    if (screen_ == Screen::Brawl) return updateBrawl(in);
    return updateArena(in);
}

Redraw App::updateSelect(const InputFrame& in) {
    if (in.isPressed(stubn::ui::kButtonX) || (in.touchPressed && inside(movesButton(), in.touch))) {
        showMoves_ = !showMoves_;
        stubn::audio::cue(stubn::audio::Cue::Move);
        return {false, true};
    }
    if (in.isPressed(stubn::ui::kButtonB | stubn::ui::kButtonStart) ||
        (in.touchPressed && inside(padRect(Pad::Back), in.touch))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        if (showMoves_) {
            showMoves_ = false;
            return {false, true};
        }
        story_ = multiplayer_ = false;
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
    bool go =
        in.isPressed(stubn::ui::kButtonA) || (in.touchPressed && inside(selectButton(), in.touch));
    if (in.touchPressed && !showMoves_) {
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
    if (multiplayer_) {
        screen_ = Screen::Lobby;
        lobbyFocus_ = 0;
        return {true, true};
    }
    intro_ = story_;
    if (mode_ == Screen::Brawl)
        openArenaSelect();
    else
        enterArena(mode_);
    return {true, true};
}

Redraw App::updateTitle(const InputFrame& in) {
    int activate = -1;
    if (in.isRepeated(stubn::ui::kButtonUp | stubn::ui::kButtonDown)) {
        if (focus_ == kStoryButton || focus_ == kBrawlButton) focus_ = 0;
        if (focus_ == kWirelessButton) focus_ = 1;
        focus_ = (focus_ + (in.isRepeated(stubn::ui::kButtonUp) ? kTitleRows - 1 : 1)) % kTitleRows;
        stubn::audio::cue(stubn::audio::Cue::Move);
        return {false, true};
    }
    if ((focus_ == 0 || focus_ == kStoryButton || focus_ == kBrawlButton || focus_ == 1 ||
         focus_ == kWirelessButton) &&
        in.isPressed(stubn::ui::kButtonLeft | stubn::ui::kButtonRight)) {
        if (focus_ == 0 || focus_ == kStoryButton || focus_ == kBrawlButton) {
            constexpr int modes[] = {0, kStoryButton, kBrawlButton};
            const int pos = focus_ == 0 ? 0 : focus_ == kStoryButton ? 1 : 2;
            focus_ = modes[(pos + (in.isPressed(stubn::ui::kButtonRight) ? 1 : 2)) % 3];
        } else
            focus_ = focus_ == 1 ? kWirelessButton : 1;
        stubn::audio::cue(stubn::audio::Cue::Move);
        return {false, true};
    }
    if (in.isPressed(stubn::ui::kButtonA)) activate = focus_;
    int step = 0;  // volume buttons: -1 / +1, 0 = one up, wrapping to off
    if ((focus_ == 2 || focus_ == 3) &&
        in.isRepeated(stubn::ui::kButtonLeft | stubn::ui::kButtonRight)) {
        activate = focus_;
        step = in.isRepeated(stubn::ui::kButtonLeft) ? -1 : 1;
    }
    if (in.touchPressed) {
        for (int i = 0; i <= kBrawlButton; ++i) {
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
    if (activate == kBrawlButton || activate == 0 || activate == 1 || activate == kStoryButton ||
        activate == kWirelessButton) {
        multiplayer_ = activate == kWirelessButton;
        story_ = activate == kStoryButton;
        chapter_ = 0;
        mode_ = activate == kBrawlButton ? Screen::Brawl
                : activate == 1          ? Screen::Training
                                         : Screen::Duel;
        showMoves_ = false;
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

std::uint32_t App::touchedPads(const InputFrame& in) {
    std::uint32_t pads = 0;
    if (in.touching || in.touchPressed) {
        for (int p = 0; p < static_cast<int>(Pad::Count); ++p)
            if (inside(padRect(static_cast<Pad>(p)), in.touch)) pads |= 1u << p;
    }
    return pads;
}

int App::rememberedArrow(const InputFrame& in, std::uint32_t touchPads, bool steering) {
    // One stylus cannot hold an arrow and tap a jump or strike. Leaving the
    // arrow still stops at once, but a jump, punch or kick tapped right after
    // it starts out of the run.
    auto pad = [&](Pad p) { return (touchPads >> static_cast<int>(p)) & 1u; };
    if (pad(Pad::Left) || pad(Pad::Right)) {
        arrow_ = pad(Pad::Left) ? Pad::Left : Pad::Right;
        arrowTicks_ = kArrowMemory;
        return 0;
    }
    if (arrowTicks_ == 0) return 0;
    --arrowTicks_;
    if (!in.touchPressed || touchPads == 0) return 0;
    arrowTicks_ = 0;  // used up, or something else was tapped
    const bool move = pad(Pad::Jump) || pad(Pad::Punch) || pad(Pad::Kick);
    return !move || steering ? 0 : (arrow_ == Pad::Right ? 1 : -1);
}

void App::rotateMusic() {
    // Fight tracks end after a few minutes; the next one follows.
    if (!stubn::audio::musicFinished()) return;
    fightTrack_ = fightTrack_ + 1 == kFightTracks ? 0 : fightTrack_ + 1;
    updateMusic();
}

Redraw App::updateArena(const InputFrame& in) {
    // Touch: a pad is held while the stylus is on it.
    const std::uint32_t touchPads = touchedPads(in);
    auto pad = [&](Pad p) { return (touchPads >> static_cast<int>(p)) & 1u; };
    if (in.isPressed(stubn::ui::kButtonStart | stubn::ui::kButtonSelect) ||
        (in.touchPressed && pad(Pad::Back))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        leaveArena();
        return {true, true};
    }
    rotateMusic();

    if (intro_) {
        if (in.isPressed(stubn::ui::kButtonA) ||
            (in.touchPressed && inside(continueButton(), in.touch))) {
            intro_ = false;
            play(Sfx::Round);
            return {true, true};
        }
        return {};
    }
    if (!multiplayer_ && screen_ == Screen::Duel && duel_.roundOver) {
        for (int i = 0; i < 2; ++i) fight_.fighter(i).advanceFrame();
        if (in.isPressed(stubn::ui::kButtonA) ||
            (in.touchPressed && inside(continueButton(), in.touch))) {
            stubn::audio::cue(stubn::audio::Cue::Confirm);
            if (duel_.complete()) {
                // A win brings the next legend; a defeat the rematch.
                if (storyWon()) {
                    leaveArena();
                    return {true, true};
                }
                if (duel_.winner == 0) {
                    if (story_) {
                        ++chapter_;
                        intro_ = true;
                    } else
                        rival_ = (rival() + 1) % kFighters;
                }
                enterArena(Screen::Duel);
            } else
                startRound(Screen::Duel);
            return {true, true};
        }
        return {true, false};
    }
    const Fighter& me = fight_.fighter(localSide());
    const bool left = in.isHeld(stubn::ui::kButtonLeft) || pad(Pad::Left);
    const bool right = in.isHeld(stubn::ui::kButtonRight) || pad(Pad::Right);
    Intent p0;
    p0.forward = me.facingRight ? right : left;
    p0.back = me.facingRight ? left : right;
    p0.punch = in.isPressed(stubn::ui::kButtonA) || (in.touchPressed && pad(Pad::Punch));
    p0.kick = in.isPressed(stubn::ui::kButtonB) || (in.touchPressed && pad(Pad::Kick));
    p0.special = in.isPressed(stubn::ui::kButtonX) ||
                 (in.touchPressed && (pad(Pad::Special) || pad(Pad::LowSpecial)));
    p0.ultimate = in.isPressed(stubn::ui::kButtonY) || (in.touchPressed && pad(Pad::Super));
    p0.block = in.isHeld(stubn::ui::kButtonR | stubn::ui::kButtonL) || pad(Pad::Block);

    p0.jump = in.isPressed(stubn::ui::kButtonUp) || (in.touchPressed && pad(Pad::Jump));
    p0.crouch = in.isHeld(stubn::ui::kButtonDown) || pad(Pad::Crouch) || pad(Pad::LowPunch) ||
                pad(Pad::LowKick);
    p0.punch |= in.touchPressed && pad(Pad::LowPunch);
    p0.kick |= in.touchPressed && pad(Pad::LowKick);
    if (in.touchPressed && (pad(Pad::Special) || pad(Pad::LowSpecial)))
        p0.crouch = pad(Pad::LowSpecial);

    if (const int arrow = rememberedArrow(in, touchPads, left || right)) {
        p0.running = true;
        p0.forward = (arrow > 0) == me.facingRight;
        p0.back = !p0.forward;
    }

    Intent first = p0, second{};
    bool resumed = false;
    if (multiplayer_) {
        const bool confirm =
            duel_.roundOver && (in.isPressed(stubn::ui::kButtonA) ||
                                (in.touchPressed && inside(continueButton(), in.touch)));
        Wireless::Step step;
        resumed = link_.stalled();
        if (!link_.exchange(duel_.roundOver ? Intent{} : p0, confirm, fight_, duel_, ready_,
                            step)) {
            if (link_.state() != Wireless::State::Playing) {
                screen_ = Screen::Lobby;
                updateMusic();
                return {true, true};
            }
            return {false, resumed != link_.stalled()};
        }
        if (duel_.roundOver) {
            const auto prior = ready_;
            for (int i = 0; i < 2; ++i) {
                fight_.fighter(i).advanceFrame();
                if (step.proceed[i]) ready_ |= 1u << i;
            }
            if (ready_ == 3) {
                if (duel_.complete())
                    enterArena(Screen::Duel);
                else
                    startRound(Screen::Duel);
                return {true, true};
            }
            return {true, resumed || ready_ != prior};
        }
        first = step.input[0];
        second = step.input[1];
    } else if (screen_ == Screen::Duel)
        second = duel_.opponent(fight_);
    const Fight::Events events = fight_.update(first, second);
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
            if (duel_.complete()) play(duel_.winner == localSide() ? Sfx::Victory : Sfx::Defeat);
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
    if (in.isHeld(stubn::ui::kButtonA))
        shown |= 1u << static_cast<int>(p0.crouch ? Pad::LowPunch : Pad::Punch);
    if (in.isHeld(stubn::ui::kButtonB))
        shown |= 1u << static_cast<int>(p0.crouch ? Pad::LowKick : Pad::Kick);
    if (p0.jump) shown |= 1u << static_cast<int>(Pad::Jump);
    if (in.isHeld(stubn::ui::kButtonX))
        shown |= 1u << static_cast<int>(p0.crouch ? Pad::LowSpecial : Pad::Special);
    if (in.isHeld(stubn::ui::kButtonY)) shown |= 1u << static_cast<int>(Pad::Super);
    if (in.isHeld(stubn::ui::kButtonDown)) shown |= 1u << static_cast<int>(Pad::Crouch);
    if (p0.block) shown |= 1u << static_cast<int>(Pad::Block);
    const int meterStep = me.meter / 4;  // redraw the Super bar as it fills
    const bool cooling = me.cooldown > 0;
    const bool bottomChanged =
        shown != padHeld_ || meterStep != meterShown_ || cooling != cooldownShown_;
    cooldownShown_ = cooling;
    meterShown_ = meterStep;
    padHeld_ = shown;
    return {true, resumed || bottomChanged};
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
    if (screen_ == Screen::Lobby) {
        if (what.any()) drawLobby(top, bottom);
        return;
    }
    if (screen_ == Screen::ArenaSelect) {
        if (what.any()) drawArenaSelect(top, bottom);
        return;
    }
    if (what.top) screen_ == Screen::Brawl ? drawBrawlTop(top) : drawArenaTop(top);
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
    top.fillRoundRect({40, 4, 176, 50}, 10, glow::line);
    top.fillRoundRect({41, 5, 174, 48}, 9, glow::night);
    top.hline(106, 4, 44, glow::mint);
    gfx::drawTextIn(top, font, "RAAFN DS", {40, 8, 176, 26}, glow::mint, gfx::Align::Center, 2);
    gfx::drawTextIn(top, font, tr(lang_, Text::Tagline), {40, 34, 176, 18}, col::paper);
    Fighter hero;
    hero.art = &oetziArt;
    hero.x = 76;
    drawFighter(top, hero);
    hero.art = &laurinArt;
    hero.facingRight = false;
    hero.x = 184;
    drawFighter(top, hero);

    stubn::ui::drawDusk(bottom);
    bottom.fillRect({0, 0, kW, 33}, glow::night);
    bottom.hline(0, 32, kW, glow::line);
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Select), {0, 2, kW, 28}, glow::muted);
    for (int i = 0; i < 3; ++i) {
        bottom.hline(39 + i * 7, 16, 5, glow::mint);
        bottom.hline(198 + i * 7, 16, 5, glow::alert);
    }
    const std::string language = std::string(tr(lang_, Text::LanguageLabel)) + ": " +
                                 std::string(tr(lang_, Text::LanguageName));
    stubn::ui::drawButton(bottom, titleButton(0), tr(lang_, Text::DuelMode), ButtonVariant::Primary,
                          {focus_ == 0, false});
    stubn::ui::drawButton(bottom, titleButton(kStoryButton), tr(lang_, Text::Story),
                          ButtonVariant::Primary, {focus_ == kStoryButton, false});
    stubn::ui::drawButton(bottom, titleButton(kBrawlButton), tr(lang_, Text::BrawlMode),
                          ButtonVariant::Primary, {focus_ == kBrawlButton, false});
    stubn::ui::drawButton(bottom, titleButton(1), tr(lang_, Text::Training),
                          ButtonVariant::Secondary, {focus_ == 1, false});
    stubn::ui::drawButton(bottom, titleButton(kWirelessButton), tr(lang_, Text::Local),
                          ButtonVariant::Secondary, {focus_ == kWirelessButton, false});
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
        bottom.fillRect({r.x + 10, cy - 1, 9, 3}, glow::mint);        // "-"
        bottom.fillRect({r.right() - 19, cy - 1, 9, 3}, glow::mint);  // "+"
        bottom.fillRect({r.right() - 16, cy - 4, 3, 9}, glow::mint);
    }
    stubn::ui::drawButton(bottom, titleButton(4), language, ButtonVariant::Secondary,
                          {focus_ == 4, false});
    if (saveFailed_) {
        const Text message =
            settingsPath_.empty() ? Text::NoSettingsStorage : Text::SettingsNotSaved;
        gfx::drawTextIn(bottom, font, tr(lang_, message), {8, kH - 18, 192, 14}, col::brass,
                        gfx::Align::Left);
    } else {
        stubn::ui::drawButtonHint(bottom, 8, kH - 18, "A", tr(lang_, Text::Select), col::paper,
                                  col::paper, col::woodDeep);
    }
    gfx::drawTextIn(bottom, font, "v" RAAFN_VERSION, {kW - 80, kH - 18, 74, 14}, glow::muted,
                    gfx::Align::Right);
}

void App::drawSelect(Canvas& top, Canvas& bottom) {
    drawStage(top, (kWorldWidth - kW) / 2);
    const auto& font = stubnSans();
    const FighterArt& art = rosterArt(pick_);
    const Legend& fighter = legend(pick_);
    const auto name = fighterName(lang_, art.id);
    top.fillRoundRect({4, 4, 248, 29}, tok::radius::md, glow::night);
    gfx::drawTextIn(top, font, name, {4, 4, 248, 29}, glow::mint, gfx::Align::Center, 2);
    Fighter hero;
    hero.art = &art;
    hero.x = 45;
    drawFighter(top, hero);
    const Rect panel{90, 39, 162, 148};
    top.fillRoundRect(panel, tok::radius::md, glow::night);
    const auto bio = gfx::wrapText(font, fighterBio(lang_, pick_), 146);
    gfx::drawTextIn(top, font, bio, {98, 42, 146, 62}, col::paper, gfx::Align::Left);
    top.hline(98, 106, 146, glow::line);
    auto stat = [&](int y, Text label, std::string_view value) {
        const Rect row{98, y, 146, 16};
        gfx::drawTextIn(top, font, tr(lang_, label), row, glow::muted, gfx::Align::Left);
        gfx::drawTextIn(top, font, value, row, glow::mint, gfx::Align::Right);
    };
    stat(110, Text::Health, std::to_string(kMaxHealth));
    stat(127, Text::Power, std::to_string(fighter.power) + "%");
    const Text speed = fighter.walk < 0 ? Text::Slow : fighter.walk > 0 ? Text::Fast : Text::Normal;
    stat(144, Text::Speed, tr(lang_, speed));
    std::string footer;
    if (multiplayer_)
        footer = tr(lang_, Text::Local);
    else if (mode_ == Screen::Duel)
        footer = std::string(tr(lang_, Text::Versus)) + " " +
                 std::string(fighterName(lang_, rosterArt(rival()).id));
    else if (mode_ == Screen::Brawl)
        footer = tr(lang_, Text::BrawlMode);
    else
        footer = tr(lang_, pick_ == kFighters - 1 ? Text::Boss : Text::Training);
    top.hline(98, 163, 146, glow::line);
    gfx::drawTextIn(top, font, footer, {94, 164, 154, 21}, col::paper);

    stubn::ui::drawDusk(bottom);
    bottom.fillRect({0, 0, kW, 33}, glow::night);
    bottom.hline(0, 32, kW, glow::line);
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    stubn::ui::drawButton(bottom, selectButton(), tr(lang_, Text::Select), ButtonVariant::Primary,
                          {});
    const auto toggle = tr(lang_, showMoves_ ? Text::Roster : Text::Attacks);
    stubn::ui::drawButton(bottom, movesButton(), "X  " + std::string(toggle),
                          ButtonVariant::Secondary, {});
    if (showMoves_) {
        const Moveset& moves = fighter.moves;
        const Special attacks[] = {moves.special, moves.lowSpecial, moves.ultimate};
        const std::string keys[] = {"X", std::string(tr(lang_, Text::Crouch)) + " + X",
                                    "Y  " + std::string(tr(lang_, Text::FullMeter))};
        for (int i = 0; i < 3; ++i) {
            const Special move = attacks[i];
            const auto& spec = specialSpec(move);
            const int y = 36 + i * 52;
            const auto accent = i == 2 ? col::brass : glow::mint;
            bottom.fillRoundRect({4, y, 248, 49}, tok::radius::md, glow::night);
            gfx::drawTextIn(bottom, font, keys[i], {10, y + 2, 86, 15}, accent, gfx::Align::Left);
            const auto title = specialName(lang_, move);
            const int titleX = std::max(128 - gfx::measureText(font, title) / 2,
                                        16 + gfx::measureText(font, keys[i]));
            gfx::drawTextIn(bottom, font, title, {titleX, y + 2, 110, 15}, col::paper,
                            gfx::Align::Left);
            if (spec.damage && spec.kind != SpecialKind::Pact) {
                const auto damage = std::string(tr(lang_, Text::Damage)) + " " +
                                    std::to_string(fighter.damageFor(spec.damage));
                gfx::drawTextIn(bottom, font, damage, {10, y + 2, 236, 15}, accent,
                                gfx::Align::Right);
            }
            const auto desc = gfx::wrapText(font, specialDescription(lang_, move), 236);
            gfx::drawTextIn(bottom, font, desc, {10, y + 18, 236, 28}, glow::muted,
                            gfx::Align::Left);
        }
        return;
    }
    for (int i = 0; i < kFighters; ++i) {
        const Rect r = fighterCard(i);
        const bool on = i == pick_;
        bottom.fillRoundRect(r, tok::radius::md, on ? glow::mint : glow::line);
        const Rect inner{r.x + 3, r.y + 3, r.w - 6, r.h - 6};
        bottom.fillRoundRect(
            inner, tok::radius::md,
            i == kFighters - 1 ? gfx::hex(0x4A2E36) : (on ? glow::active : glow::raised));
        // Portrait: head and shoulders of the idle pose at 1x.
        const FighterArt& legend = rosterArt(i);
        const gfx::AnimFrame& fr = legend.move(Move::Idle).clip.frames[0];
        bottom.setClip(inner);
        bottom.drawIndexed(fr.pixels, legend.width, legend.height, legend.width, legend.palettes[0],
                           r.x + r.w / 2 - 26, r.y + 2);
        bottom.resetClip();
    }
}

void App::drawArenaTop(Canvas& top) {
    drawStage(top, camera_);
    const auto& font = stubnSans();
    top.fillRect({0, 0, kW, 31}, glow::night);
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight_.fighter(i);
        const Rect bar{i == 0 ? 7 : 143, 17, 106, 7};
        top.fillRect(bar, glow::line);
        const int fill = (bar.w - 2) * f.health / kMaxHealth;
        const int x = i == 0 ? bar.x + 1 : bar.right() - 1 - fill;
        top.fillRect({x, bar.y + 1, fill, 5},
                     f.health > 25 ? (i == 0 ? glow::mint : glow::alert) : glow::ember);
        top.hline(x, bar.y + 1, fill, glow::muted);
        const auto name = i == 1 && screen_ == Screen::Training ? tr(lang_, Text::Sparring)
                                                                : fighterName(lang_, f.art->id);
        gfx::drawTextIn(top, font, name, {bar.x, 1, bar.w, 14}, col::white,
                        i == 0 ? gfx::Align::Left : gfx::Align::Right);
        if (screen_ == Screen::Duel) {
            for (int n = 0; n < 2; ++n)
                top.fillRect({i == 0 ? bar.x + n * 9 : bar.right() - 7 - n * 9, 26, 7, 2},
                             duel_.wins[i] > n ? col::brass : glow::line);
        }
        // Ultimate meter.
        const Rect meter{bar.x, 29, bar.w, 2};
        const int filled = meter.w * f.meter / kMaxMeter;
        top.fillRect(meter, glow::line);
        const bool full = f.meter >= kMaxMeter;
        top.fillRect({i == 0 ? meter.x : meter.right() - filled, meter.y, filled, meter.h},
                     full && (tick_ & 8) ? gfx::hex(0xFFFFFF) : glow::sky);
        const int w = 26 - f.height() / 4;
        top.fillRoundRect({f.x - camera_ - w / 2, kGroundY - 2, w, 5}, 2, glow::dusk);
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
        const int time = fight_.superFlash();
        const int slide = std::max(0, 6 - std::min(time, kSuperFlash - time));
        // Leave headroom on the jumping fighter's side of the screen.
        const bool glacier = f.special == Special::Blizzard;
        const int width = glacier ? 118 : 200;
        const int start = glacier ? (f.x - camera_ < 128 ? 134 : 4) : 28;
        const int direction = glacier ? (start == 4 ? -1 : 1) : (f.facingRight ? -1 : 1);
        const Rect banner{start + direction * slide * slide * 6, 36, width, 25};
        top.fillRoundRect(banner, tok::radius::md, glow::night);
        top.hline(banner.x + 4, 60, (width - 8) * (kSuperFlash - time) / kSuperFlash, col::brass);
        const auto name = specialName(lang_, f.special);
        gfx::drawTextIn(top, font, name, banner, col::brass, gfx::Align::Center,
                        gfx::measureText(font, name) * 2 <= width - 8 ? 2 : 1);
    }
    if (fight_.superFlash() == 0 && comboTicks_ > 0 && comboShown_ >= 2) {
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
        top.fillRoundRect({88, 56, 80, 32}, tok::radius::md, glow::night);
        gfx::drawTextIn(top, font, tr(lang_, Text::KnockOut), {88, 56, 80, 32}, col::brass,
                        gfx::Align::Center, 2);
    }
}

namespace {

// The fight controller: a dark arcade panel.
constexpr gfx::Color kPanel = glow::night;
constexpr gfx::Color kPanelLine = glow::line;
constexpr gfx::Color kKey = glow::raised;  ///< D-pad arms, block
constexpr gfx::Color kKeyHeld = glow::active;
constexpr gfx::Color kKeyShade = glow::night;
constexpr gfx::Color kIce = glow::sky;  ///< Ultimate meter

/// A flat key with a 2 px shadow that disappears while held.
void drawKey(Canvas& c, Rect r, gfx::Color face, bool held) {
    c.fillRoundRect({r.x, r.y + 2, r.w, r.h - 2}, 6, kKeyShade);
    if (!held)
        r.h -= 2;
    else
        r.y += 2, r.h -= 2;
    c.fillRoundRect(r, 6, face);
}

/// A round arcade button with a rim, a highlight and its key badge.
void drawRound(Canvas& c, const Rect& r, gfx::Color face, gfx::Color rim, std::string_view label,
               gfx::Color text, std::string_view badge, bool held) {
    const int d = r.w;
    const int sink = held ? 2 : 0;
    c.fillCircle({r.x, r.y + 3}, d - 1, kKeyShade);
    c.fillCircle({r.x, r.y + sink}, d - 1, rim);
    c.fillCircle({r.x + 3, r.y + 3 + sink}, d - 7, face);
    if (!held)
        c.fillRoundRect({r.x + d / 2 - 9, r.y + 8, 10, 4}, 2, gfx::mix(face, col::white, 60));
    gfx::drawTextIn(c, stubnSans(), label, {r.x, r.y + sink + 2, d, d - 4}, text);
    stubn::ui::drawButtonHint(c, r.x + d / 2 - 4, r.y + d - 14 + sink, badge, "", text,
                              gfx::mix(face, kKeyShade, 50), col::white);
}

/// A filled triangle pointing in (dx, dy), 7 px long, centred on `m`.
void drawTriangle(Canvas& c, gfx::Point m, int dx, int dy, gfx::Color color) {
    for (int i = 0; i < 7; ++i) {
        if (dx != 0) {
            c.vline(m.x + dx * (3 - i), m.y - i, 2 * i + 1, color);
        } else {
            c.hline(m.x - i, m.y + dy * (3 - i), 2 * i + 1, color);
        }
    }
}

}  // namespace

void App::drawArenaBottom(Canvas& bottom) {
    const auto& font = stubnSans();
    bottom.clear(kPanel);
    auto held = [&](Pad p) { return ((padHeld_ >> static_cast<int>(p)) & 1u) != 0; };
    {
        const Rect r = padRect(Pad::Back);
        drawKey(bottom, r, kKey, false);
        gfx::drawTextIn(bottom, font, tr(lang_, Text::Back), {r.x, r.y, r.w, r.h - 2}, col::paper);
    }
    if (multiplayer_ && link_.stalled()) {
        gfx::drawTextIn(bottom, font, tr(lang_, Text::LinkPause), {6, 70, 244, 40}, col::brass);
        return;
    }
    if (intro_ || storyWon()) {
        const auto& chapter = chapters[chapter_];
        const std::string progress = std::string(tr(lang_, Text::Story)) + "  " +
                                     std::to_string(chapter_ + 1) + " / " +
                                     std::to_string(kChapters);
        gfx::drawTextIn(bottom, font, progress, {69, 3, 179, 26}, col::paper, gfx::Align::Right);
        bottom.hline(0, 32, kW, kPanelLine);
        gfx::drawTextIn(bottom, font, tr(lang_, storyWon() ? Text::Victory : chapter.place),
                        {4, 36, 248, 20}, col::brass);
        const auto scene =
            gfx::wrapText(font, tr(lang_, storyWon() ? Text::Ending : chapter.scene), 232);
        gfx::drawTextIn(bottom, font, scene, {12, 56, 232, 40}, col::paper);
        stubn::ui::drawPill(bottom, continueButton(),
                            tr(lang_, storyWon() ? Text::Title : Text::FightNow),
                            stubn::ui::PillVariant::Primary, {true, false});
        for (int i = 0; i < kChapters; ++i) {
            const int x = 28 + 34 * i;
            bottom.fillRoundRect({x, 142, 30, 5}, 2, i <= chapter_ ? col::brass : kKey);
        }
        stubn::ui::drawButtonHint(bottom, 8, 171, "A", tr(lang_, Text::Select), col::paper, kKey,
                                  col::white);
        return;
    }
    if (screen_ == Screen::Brawl && brawl_.over()) return drawBrawlResult(bottom);
    if (screen_ != Screen::Brawl && duel_.roundOver) {
        gfx::drawTextIn(bottom, font, tr(lang_, Text::FirstToTwo), {88, 4, 160, 25}, col::paper,
                        gfx::Align::Right);
        if (multiplayer_) {
            for (int i = 0; i < 2; ++i) {
                const auto label =
                    std::string(i == 0 ? "P1" : "P2") +
                    ((ready_ & (1u << i)) ? "  " + std::string(tr(lang_, Text::Ready)) : " ...");
                gfx::drawTextIn(bottom, font, label, {8 + i * 122, 132, 118, 22}, col::paper);
            }
        }
        Text result = Text::DrawRound;
        if (duel_.winner == localSide()) result = duel_.complete() ? Text::Victory : Text::WonRound;
        if (duel_.winner == 1 - localSide())
            result = duel_.complete() ? Text::Defeat : Text::LostRound;
        gfx::drawTextIn(bottom, font, tr(lang_, result), {0, 49, kW, 32}, col::brass,
                        gfx::Align::Center, 2);
        stubn::ui::drawPill(bottom, continueButton(),
                            tr(lang_, multiplayer_ && (ready_ & (1u << localSide())) ? Text::Waiting
                                      : !duel_.complete()                  ? Text::Continue
                                      : !multiplayer_ && duel_.winner == 0 ? Text::NextRival
                                                                           : Text::Rematch),
                            stubn::ui::PillVariant::Primary, {true, false});
        stubn::ui::drawButtonHint(bottom, 8, 171, "A", tr(lang_, Text::Select), col::paper, kKey,
                                  col::white);
        return;
    }

    // The mode, in the header.
    const bool brawling = screen_ == Screen::Brawl;
    const int cooldown =
        brawling ? brawl_.brawler(0).cooldown : fight_.fighter(localSide()).cooldown;
    const int charge = brawling ? brawl_.brawler(0).meter : fight_.fighter(localSide()).meter;
    gfx::drawTextIn(bottom, font,
                    multiplayer_ ? (std::string(localSide() == 0 ? "P1  " : "P2  ") +
                                    std::string(fighterName(lang_, rosterArt(pick_).id)))
                                 : tr(lang_, brawling                  ? Text::LeapHint
                                             : story_                  ? chapters[chapter_].place
                                             : screen_ == Screen::Duel ? Text::FirstToTwo
                                                                       : Text::Training),
                    {70, 3, 180, 26}, gfx::mix(col::paper, kPanel, 55), gfx::Align::Right);
    bottom.hline(0, 32, kW, kPanelLine);

    // D-pad: arms, the hub, arrows and labels.
    const Rect up = padRect(Pad::Jump), down = padRect(Pad::Crouch);
    const Rect left = padRect(Pad::Left), right = padRect(Pad::Right);
    bottom.fillRoundRect({left.right(), left.y, right.x - left.right(), left.h}, 2, kKey);
    for (Pad p : {Pad::Jump, Pad::Crouch, Pad::Left, Pad::Right}) {
        drawKey(bottom, padRect(p), held(p) ? kKeyHeld : kKey, held(p));
    }
    bottom.fillCircle({left.right() + 4, left.y + 12}, 20, kKeyShade);
    const int s = 2;
    drawTriangle(bottom, {up.x + up.w / 2, up.y + 11 + (held(Pad::Jump) ? s : 0)}, 0, -1,
                 col::paper);
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Jump),
                    {up.x, up.y + 20 + (held(Pad::Jump) ? s : 0), up.w, 14}, col::paper);
    drawTriangle(bottom, {down.x + down.w / 2, down.y + 25 + (held(Pad::Crouch) ? s : 0)}, 0, 1,
                 col::paper);
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Crouch),
                    {down.x, down.y + 3 + (held(Pad::Crouch) ? s : 0), down.w, 14}, col::paper);
    drawTriangle(bottom, {left.x + left.w / 2, left.y + 20 + (held(Pad::Left) ? s : 0)}, -1, 0,
                 col::paper);
    drawTriangle(bottom, {right.x + right.w / 2, right.y + 20 + (held(Pad::Right) ? s : 0)}, 1, 0,
                 col::paper);
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Move), {2, 172, 104, 14},
                    gfx::mix(col::paper, kPanel, 55));

    // Punch and kick: the big round buttons.
    drawRound(bottom, padRect(Pad::Punch), glow::ember, col::redDark, tr(lang_, Text::Punch),
              col::white, "A", held(Pad::Punch));
    drawRound(bottom, padRect(Pad::Kick), glow::mint, glow::active, tr(lang_, Text::Kick), col::ink,
              "B", held(Pad::Kick));

    // Low attacks: the same colours, darker.
    for (Pad p : {Pad::LowPunch, Pad::LowKick}) {
        const bool punch = p == Pad::LowPunch;
        const Rect r = padRect(p);
        drawKey(bottom, r,
                held(p) ? kKeyHeld : gfx::mix(punch ? col::redDark : glow::active, kKey, 40),
                held(p));
        const int y = r.y + (held(p) ? 2 : 0);
        const std::string_view label = tr(lang_, punch ? Text::LowPunch : Text::LowKick);
        // The "low" arrow only where the label leaves room for it.
        const bool arrow = gfx::measureText(font, label) <= r.w - 20;
        if (arrow) {
            drawTriangle(bottom, {r.x + 9, y + 10}, 0, 1, punch ? glow::alert : glow::mint);
        }
        const int tx = arrow ? r.x + 16 : r.x;
        gfx::drawTextIn(bottom, font, label, {tx, y, r.right() - tx, r.h - 2}, col::paper);
    }

    for (Pad key : {Pad::Special, Pad::LowSpecial}) {
        const Rect r = padRect(key);
        const auto moves = legend(pick_).moves;
        const auto move = key == Pad::Special ? moves.special : moves.lowSpecial;
        const bool ready = cooldown == 0 || (!brawling && specialSpec(move).cooldown == 0);
        drawKey(bottom, r, ready ? gfx::hex(0x327BAB) : kKey, held(key));
        const int y = r.y + (held(key) ? 2 : 0);
        const auto label =
            std::string(tr(lang_, Text::Special)) + (key == Pad::Special ? " 1" : " 2");
        gfx::drawTextIn(bottom, font, label, {r.x, y, r.w, r.h - 2},
                        ready ? col::white : gfx::mix(col::paper, kKey, 50));
    }
    // Super (Y): the button fills up with the meter and glows when full.
    {
        const Rect r = padRect(Pad::Super);
        const bool full = charge >= kMaxMeter;
        drawKey(bottom, r, kKey, held(Pad::Super));
        const int y = r.y + (held(Pad::Super) ? 2 : 0);
        const Rect face{r.x, y, r.w, r.h - 2};
        const int fill = full ? face.w : face.w * charge / kMaxMeter;
        if (fill > 0) {
            bottom.setClip({face.x, face.y, fill, face.h});
            bottom.fillRoundRect(face, 6, full ? col::brass : gfx::mix(kIce, kKey, 45));
            bottom.resetClip();
        }
        gfx::drawTextIn(
            bottom, font,
            full ? std::string(tr(lang_, Text::Super)) + "!" : std::string(tr(lang_, Text::Super)),
            {face.x + 14, face.y, face.w - 16, face.h}, full ? col::ink : col::paper);
        stubn::ui::drawButtonHint(bottom, r.x + 4, y + 8, "Y", "", col::paper, kKeyShade,
                                  col::white);
    }
    // Block (R / L).
    {
        const Rect r = padRect(Pad::Block);
        drawKey(bottom, r, held(Pad::Block) ? kKeyHeld : kKey, held(Pad::Block));
        const int y = r.y + (held(Pad::Block) ? 2 : 0);
        gfx::drawTextIn(bottom, font, tr(lang_, Text::Block), {r.x, y, r.w, r.h - 2}, col::paper);
        stubn::ui::drawButtonHint(bottom, r.x + 6, y + 7, "L", "", col::paper, kKeyShade,
                                  col::white);
        stubn::ui::drawButtonHint(bottom, r.right() - 15, y + 7, "R", "", col::paper, kKeyShade,
                                  col::white);
    }
}

}  // namespace raafn

namespace raafn {
Redraw App::updateLobby(const InputFrame& in) {
    using State = Wireless::State;
    const auto state = link_.state();
    const bool back = in.isPressed(stubn::ui::kButtonB | stubn::ui::kButtonStart) ||
                      (in.touchPressed && inside(padRect(Pad::Back), in.touch));
    if (back) {
        if (state == State::Off)
            screen_ = Screen::Select;
        else
            link_.stop();
        lobbyFocus_ = hostCount_ = 0;
        stubn::audio::cue(stubn::audio::Cue::Back);
        return {true, true};
    }
    const bool confirm = in.isPressed(stubn::ui::kButtonA);
    if (state == State::Lost || state == State::Mismatch) {
        if (confirm || (in.touchPressed && inside(lobbyButton(1), in.touch))) {
            link_.stop();
            lobbyFocus_ = hostCount_ = 0;
            return {true, true};
        }
        return {};
    }
    if (state == State::Hosting || state == State::Joining) {
        link_.pollLobby();
        if (link_.state() == State::Playing) enterArena(Screen::Duel);
        const bool changed = link_.state() != state;
        return {changed, changed};
    }
    bool refresh = false;
    if (state == State::Scanning && (hostCount_ == 0 || tick_ % 30 == 0)) {
        const int old = hostCount_;
        hostCount_ = link_.scan(hosts_);
        if (lobbyFocus_ >= hostCount_) lobbyFocus_ = 0;
        refresh = old != hostCount_ || tick_ % 30 == 0;
    }
    const int count = state == State::Off ? 2 : hostCount_;
    if (!count) return {false, refresh};
    if (in.isRepeated(stubn::ui::kButtonUp | stubn::ui::kButtonDown)) {
        lobbyFocus_ = (lobbyFocus_ + (in.isRepeated(stubn::ui::kButtonUp) ? count - 1 : 1)) % count;
        stubn::audio::cue(stubn::audio::Cue::Move);
        refresh = true;
    }
    int chosen = confirm ? lobbyFocus_ : -1;
    if (in.touchPressed)
        for (int i = 0; i < count; ++i)
            if (inside(lobbyButton(i), in.touch)) chosen = i;
    if (chosen < 0) return {false, refresh};
    stubn::audio::cue(stubn::audio::Cue::Confirm);
    if (state == State::Off) {
        link_.start(chosen == 0, pick_, tick_);
        lobbyFocus_ = hostCount_ = 0;
    } else
        link_.join(hosts_[chosen].id);
    return {true, true};
}

void App::drawLobby(Canvas& top, Canvas& bottom) {
    using State = Wireless::State;
    const auto& font = stubnSans();
    const auto state = link_.state();
    drawStage(top, (kWorldWidth - kW) / 2);
    top.fillRoundRect({12, 8, 232, 61}, tok::radius::md, col::ink);
    gfx::drawTextIn(top, font, fighterName(lang_, rosterArt(pick_).id), {18, 10, 220, 18},
                    col::brass);
    const auto help = gfx::wrapText(font, tr(lang_, Text::LocalHelp), 212);
    gfx::drawTextIn(top, font, help, {22, 28, 212, 39}, col::paper);
    Fighter hero;
    hero.art = &rosterArt(pick_);
    hero.x = 128;
    drawFighter(top, hero);
    bottom.clear(kPanel);
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Local), {68, 3, 179, 26}, col::brass,
                    gfx::Align::Right);
    bottom.hline(0, 32, kW, kPanelLine);
    if (state == State::Off) {
        for (int i = 0; i < 2; ++i)
            stubn::ui::drawButton(bottom, lobbyButton(i), tr(lang_, i ? Text::Join : Text::Host),
                                  i ? ButtonVariant::Secondary : ButtonVariant::Primary,
                                  {lobbyFocus_ == i, false});
    } else if (state == State::Scanning && hostCount_) {
        for (int i = 0; i < hostCount_; ++i) {
            const auto& name = hosts_[i].name;
            stubn::ui::drawButton(bottom, lobbyButton(i), name.empty() ? "Raafn DS" : name,
                                  ButtonVariant::Secondary, {lobbyFocus_ == i, false});
        }
    } else {
        const auto status = state == State::Hosting    ? Text::Waiting
                            : state == State::Joining  ? Text::Connecting
                            : state == State::Scanning ? Text::Searching
                            : state == State::Mismatch ? Text::OutOfSync
                                                       : Text::Disconnected;
        gfx::drawTextIn(bottom, font, tr(lang_, status), {6, 49, 244, 28}, col::paper);
        if (state == State::Hosting) {
            const auto name = link_.playerName();
            gfx::drawTextIn(bottom, font, name.empty() ? "Raafn DS" : name, {6, 79, 244, 24},
                            col::brass);
        }
        if (state == State::Lost || state == State::Mismatch)
            stubn::ui::drawButton(bottom, lobbyButton(1), tr(lang_, Text::Back),
                                  ButtonVariant::Primary, {true, false});
    }
}
}  // namespace raafn
