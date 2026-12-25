// The brawl's screens: choosing an arena, the fight and its result.

#include <algorithm>
#include <string>

#include "app.hpp"
#include "stage.hpp"
#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace raafn {

namespace col = stubn::ui::tokens::color;
namespace glow = stubn::ui::tokens::evening;
using gfx::Canvas;
using gfx::Rect;
using stubn::gfx::fonts::stubnSans;
using stubn::ui::ButtonVariant;
using stubn::ui::InputFrame;

namespace {

constexpr int kW = gfx::kScreenWidth;
constexpr int kH = gfx::kScreenHeight;
constexpr int kHudY = 165;       // the players' panels start here
constexpr int kCameraTop = -20;  // how far up and down the camera goes
constexpr int kCameraBottom = 165;

void play(Sfx sfx) { stubn::audio::playEffect(static_cast<int>(sfx)); }

bool inside(const Rect& r, gfx::Point p) {
    return p.x >= r.x && p.y >= r.y && p.x < r.right() && p.y < r.bottom();
}

Text arenaName(int i) {
    return static_cast<Text>(static_cast<int>(Text::ArenaRosengarten) + i);
}

}  // namespace

void App::showArena(int arena) {
    if (arena == arenaShown_) return;
    arenaShown_ = arena;
    Canvas c(stage_.data(), kWorldWidth, kH);
    if (arena < 0) drawRosengarten(c);
    else drawArenaBackdrop(c, arena);
}

void App::openArenaSelect() {
    screen_ = Screen::ArenaSelect;
    updateMusic();
    showArena(arenaPick_);
}

void App::startBrawl() {
    const FighterArt* arts[kMaxBrawlers] = {&rosterArt(pick_)};
    int next = rival();
    for (int i = 1; i <= rivals_; ++i) {
        arts[i] = &rosterArt(next);
        next = next + 1 == kFighters ? 0 : next + 1;
        if (next == pick_) next = next + 1 == kFighters ? 0 : next + 1;
    }
    brawl_ = raafn::Brawl(arenaPick_, arts, rivals_ + 1);
    for (int i = 0; i < kMaxBrawlers; ++i)
        cpus_[i] = BrawlCpu(tick_ * 8 + static_cast<unsigned>(i) * 977 + 5);
    showArena(arenaPick_);
    arrowTicks_ = 0;
    padHeld_ = 0;
    meterShown_ = -1;
    screen_ = Screen::Brawl;
    brawlCamera_ = brawlCameraTarget();
    fightTrack_ = fightTrack_ + 1 == kFightTracks ? 0 : fightTrack_ + 1;
    play(Sfx::Round);
    updateMusic();
}

Redraw App::updateArenaSelect(const InputFrame& in) {
    if (in.isPressed(stubn::ui::kButtonB | stubn::ui::kButtonStart) ||
        (in.touchPressed && inside(padRect(Pad::Back), in.touch))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        showArena(-1);
        screen_ = Screen::Select;
        return {true, true};
    }
    int arena = arenaPick_, rivals = rivals_;
    if (in.isRepeated(stubn::ui::kButtonUp)) arena = arena == 0 ? kArenaCount - 1 : arena - 1;
    if (in.isRepeated(stubn::ui::kButtonDown)) arena = arena + 1 == kArenaCount ? 0 : arena + 1;
    if (in.isRepeated(stubn::ui::kButtonLeft)) rivals = std::max(1, rivals - 1);
    if (in.isRepeated(stubn::ui::kButtonRight)) rivals = std::min(kMaxBrawlers - 1, rivals + 1);
    bool go = in.isPressed(stubn::ui::kButtonA);
    if (in.touchPressed) {
        go |= inside(selectButton(), in.touch);
        for (int i = 0; i < kArenaCount; ++i) {
            if (!inside(arenaButton(i), in.touch)) continue;
            go |= i == arenaPick_;  // a second tap: fight there
            arena = i;
        }
        for (int i = 0; i < kMaxBrawlers - 1; ++i)
            if (inside(rivalsButton(i), in.touch)) rivals = i + 1;
    }
    if (go) {
        stubn::audio::cue(stubn::audio::Cue::Confirm);
        startBrawl();
        return {true, true};
    }
    if (arena == arenaPick_ && rivals == rivals_) return {};
    arenaPick_ = arena;
    rivals_ = rivals;
    showArena(arenaPick_);
    stubn::audio::cue(stubn::audio::Cue::Move);
    return {true, true};
}

gfx::Point App::brawlCameraTarget() const {
    // The middle of everybody on the way, but the player always in view.
    int left = 1 << 16, right = -(1 << 16), top = left, bottom = right;
    for (int i = 0; i < brawl_.count(); ++i) {
        const Brawler& b = brawl_.brawler(i);
        if (!b.present()) continue;
        left = std::min(left, b.px());
        right = std::max(right, b.px());
        top = std::min(top, b.py());
        bottom = std::max(bottom, b.py());
    }
    if (left > right) return brawlCamera_;
    int x = ((left + right) >> 1) - kW / 2;
    int y = ((top + bottom) >> 1) - 118;
    const Brawler& me = brawl_.brawler(0);
    if (me.present()) {
        x = std::clamp(x, me.px() - kW + 48, me.px() - 48);
        y = std::clamp(y, me.py() - kHudY + 14, me.py() - 74);
    }
    return {std::clamp(x, 0, kBrawlWidth - kW), std::clamp(y, kCameraTop, kCameraBottom)};
}

Redraw App::updateBrawl(const InputFrame& in) {
    const std::uint32_t touchPads = touchedPads(in);
    auto pad = [&](Pad p) { return ((touchPads >> static_cast<int>(p)) & 1u) != 0; };
    if (in.isPressed(stubn::ui::kButtonStart | stubn::ui::kButtonSelect) ||
        (in.touchPressed && pad(Pad::Back))) {
        stubn::audio::cue(stubn::audio::Cue::Back);
        openArenaSelect();
        return {true, true};
    }
    rotateMusic();
    if (brawl_.over()) {
        if (in.isPressed(stubn::ui::kButtonA) ||
            (in.touchPressed && inside(continueButton(), in.touch))) {
            stubn::audio::cue(stubn::audio::Cue::Confirm);
            if (brawl_.winner() == 0) rival_ = (rival() + 1) % kFighters;
            startBrawl();
            return {true, true};
        }
        return {};
    }

    const Brawler& me = brawl_.brawler(0);
    BrawlInput inputs[kMaxBrawlers];
    BrawlInput& p = inputs[0];
    p.left = in.isHeld(stubn::ui::kButtonLeft) || pad(Pad::Left);
    p.right = in.isHeld(stubn::ui::kButtonRight) || pad(Pad::Right);
    p.up = in.isHeld(stubn::ui::kButtonUp);
    p.down = in.isHeld(stubn::ui::kButtonDown) || pad(Pad::Crouch) || pad(Pad::LowPunch) ||
             pad(Pad::LowKick);
    p.block = in.isHeld(stubn::ui::kButtonR | stubn::ui::kButtonL) || pad(Pad::Block);
    p.jump = in.isPressed(stubn::ui::kButtonUp) || (in.touchPressed && pad(Pad::Jump));
    p.punch = in.isPressed(stubn::ui::kButtonA) ||
              (in.touchPressed && (pad(Pad::Punch) || pad(Pad::LowPunch)));
    p.kick = in.isPressed(stubn::ui::kButtonB) ||
             (in.touchPressed && (pad(Pad::Kick) || pad(Pad::LowKick)));
    p.special = in.isPressed(stubn::ui::kButtonX) || (in.touchPressed && pad(Pad::Special));
    p.ultimate = in.isPressed(stubn::ui::kButtonY) || (in.touchPressed && pad(Pad::Super));
    // As in the duel, the touch button gives the second special up close.
    if (in.touchPressed && pad(Pad::Special)) {
        const int target = brawl_.nearest(0);
        const int gap = target < 0 ? 999 : brawl_.brawler(target).px() - me.px();
        p.down = (gap < 0 ? -gap : gap) < 40;
    }
    if (const int arrow = rememberedArrow(in, touchPads, p.left || p.right)) {
        p.running = true;
        p.left = arrow < 0;
        p.right = arrow > 0;
    }
    for (int i = 1; i < brawl_.count(); ++i) inputs[i] = cpus_[i].play(brawl_, i);

    const raafn::Brawl::Events ev = brawl_.update(inputs);
    for (int i = 0; i < brawl_.count(); ++i) {
        const Brawler& b = brawl_.brawler(i);
        const SpecialSpec& landed = specialSpec(ev.landed[i]);
        if (ev.fell[i]) play(Sfx::Ko);
        if (ev.leapt[i]) play(Sfx::Magic);
        if (ev.to[i] == HitResult::Blocked) play(Sfx::Block);
        if (ev.to[i] == HitResult::Hit)
            play(landed.freeze > 0 ? Sfx::Ice : (b.stun > 22 ? Sfx::HeavyHit : Sfx::Hit));
        const SpecialKind started = specialSpec(ev.started[i]).kind;
        if (started == SpecialKind::Ultimate) play(Sfx::Super);
        else if (started != SpecialKind::None || (isAttack(b.move) && b.moveTick == 0))
            play(Sfx::Whoosh);
    }
    if (brawl_.over()) {
        play(brawl_.winner() == 0 ? Sfx::Victory : Sfx::Defeat);
        return {true, true};
    }
    const gfx::Point goal = brawlCameraTarget();
    brawlCamera_.x += std::clamp((goal.x - brawlCamera_.x) / 4, -7, 7);
    brawlCamera_.y += std::clamp((goal.y - brawlCamera_.y) / 4, -7, 7);

    std::uint32_t shown = touchPads & ~(1u << static_cast<int>(Pad::Back));
    auto show = [&](bool on, Pad q) {
        if (on) shown |= 1u << static_cast<int>(q);
    };
    show(p.left, Pad::Left);
    show(p.right, Pad::Right);
    show(p.up, Pad::Jump);
    show(in.isHeld(stubn::ui::kButtonDown), Pad::Crouch);
    show(in.isHeld(stubn::ui::kButtonA), p.down ? Pad::LowPunch : Pad::Punch);
    show(in.isHeld(stubn::ui::kButtonB), p.down ? Pad::LowKick : Pad::Kick);
    show(in.isHeld(stubn::ui::kButtonX), Pad::Special);
    show(in.isHeld(stubn::ui::kButtonY), Pad::Super);
    show(p.block, Pad::Block);
    // Redraw the panel as the Super bar fills and the special recharges.
    const int meterStep = (me.meter / 4) * 2 + (me.cooldown > 0 ? 1 : 0);
    const bool bottomChanged = shown != padHeld_ || meterStep != meterShown_;
    meterShown_ = meterStep;
    padHeld_ = shown;
    return {true, bottomChanged};
}

void App::drawArenaSelect(Canvas& top, Canvas& bottom) {
    const auto& font = stubnSans();
    const FighterArt* arts[] = {&rosterArt(pick_), &rosterArt(rival())};
    const raafn::Brawl preview(arenaPick_, arts, 2);
    drawStage(top, 64);
    top.setOrigin({kBrawlWidth / 2 - kW / 2, 108});
    drawBrawl(top, preview, 0);
    top.setOrigin({0, 0});
    top.fillRoundRect({28, 4, 200, 26}, 5, glow::night);
    gfx::drawTextIn(top, font, tr(lang_, arenaName(arenaPick_)), {28, 4, 200, 26}, glow::mint,
                    gfx::Align::Center, 2);

    stubn::ui::drawDusk(bottom);
    bottom.fillRect({0, 0, kW, 33}, glow::night);
    bottom.hline(0, 32, kW, glow::line);
    stubn::ui::drawButton(bottom, padRect(Pad::Back), tr(lang_, Text::Back),
                          ButtonVariant::Secondary, {});
    gfx::drawTextIn(bottom, font, tr(lang_, Text::BrawlMode), {66, 3, 106, 26}, glow::muted);
    stubn::ui::drawButton(bottom, selectButton(), tr(lang_, Text::Fight), ButtonVariant::Primary,
                          {});
    for (int i = 0; i < kArenaCount; ++i)
        stubn::ui::drawButton(bottom, arenaButton(i), tr(lang_, arenaName(i)),
                              ButtonVariant::Secondary, {i == arenaPick_, false});
    gfx::drawTextIn(bottom, font, tr(lang_, Text::Rivals), {12, 133, 88, 28}, col::paper,
                    gfx::Align::Left);
    for (int i = 0; i < kMaxBrawlers - 1; ++i) {
        const char number[] = {static_cast<char>('1' + i), 0};
        stubn::ui::drawButton(bottom, rivalsButton(i), number, ButtonVariant::Secondary,
                              {i + 1 == rivals_, false});
    }
    gfx::drawTextIn(bottom, font, tr(lang_, Text::LeapHint), {4, 169, 248, 18}, glow::muted);
}

void App::drawBrawlTop(Canvas& top) {
    const auto& font = stubnSans();
    drawStage(top, brawlCamera_.x >> 2);
    top.setOrigin(brawlCamera_);
    drawBrawl(top, brawl_, tick_);
    top.setOrigin({0, 0});

    // Who is out of sight? A pointer at the edge.
    for (int i = 0; i < brawl_.count(); ++i) {
        const Brawler& b = brawl_.brawler(i);
        if (!b.present()) continue;
        const int x = b.px() - brawlCamera_.x, y = b.py() - brawlCamera_.y - 20;
        if (x > -8 && x < kW + 8 && y > -14 && y < kHudY + 14) continue;
        const int cx = std::clamp(x, 8, kW - 9), cy = std::clamp(y, 8, kHudY - 10);
        top.fillCircle({cx - 7, cy - 7}, 15, glow::night);
        top.fillCircle({cx - 5, cy - 5}, 11, brawlerColor(i));
    }

    const int seconds = (brawl_.remaining() + 59) / 60;
    const std::string clock = std::to_string(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") +
                              std::to_string(seconds % 60);
    top.fillRoundRect({108, 2, 40, 16}, 4, glow::night);
    gfx::drawTextIn(top, font, clock, {108, 2, 40, 16}, seconds <= 10 ? glow::alert : col::paper);

    const int n = brawl_.count();
    const int left = (kW - n * 64) / 2;
    for (int i = 0; i < n; ++i) {
        const Brawler& b = brawl_.brawler(i);
        const Rect r{left + i * 64 + 1, kHudY, 62, 26};
        top.fillRoundRect(r, 4, glow::night);
        top.fillRect({r.x + 2, r.y, r.w - 4, 2}, b.out() ? glow::line : brawlerColor(i));
        // The head tells who it is; the number grows redder with the damage.
        const gfx::AnimFrame& face = b.art->move(Move::Idle).clip.frames[0];
        top.setClip({r.x + 1, r.y + 3, 23, 19});
        top.drawIndexedScaled(face.pixels, b.art->width, b.art->height, b.art->width,
                              b.art->palettes[b.costume & 1],
                              r.x + 12 - ((b.art->anchor * 3) >> 2), r.y + 4, 3, 4);
        top.resetClip();
        if (!b.out()) {
            const gfx::Color c = b.percent < 50    ? glow::text
                                 : b.percent < 100 ? glow::lamp
                                                   : glow::alert;
            const std::string value = std::to_string(b.percent);
            gfx::drawTextIn(top, font, value, {r.x + 22, r.y + 2, 31, 16}, c, gfx::Align::Right,
                            b.percent < 100 ? 2 : 1);
            gfx::drawTextIn(top, font, "%", {r.x + 54, r.y + 4, 8, 14}, c);
            for (int k = 0; k < b.lives; ++k)
                top.fillRect({r.x + 27 + k * 7, r.y + 19, 5, 3}, brawlerColor(i));
        }
        const bool full = b.meter >= kMaxMeter;
        top.fillRect({r.x + 2, r.y + 23, (r.w - 4) * b.meter / kMaxMeter, 2},
                     full && (tick_ & 8) != 0 ? glow::text : glow::sky);
    }
    if (brawl_.superFlash() > 0 && brawl_.superBy() >= 0) {
        const auto name = specialName(lang_, brawl_.brawler(brawl_.superBy()).special);
        top.fillRoundRect({28, 22, 200, 24}, 5, glow::night);
        gfx::drawTextIn(top, font, name, {28, 22, 200, 24}, col::brass, gfx::Align::Center,
                        gfx::measureText(font, name) * 2 <= 192 ? 2 : 1);
    }
}

void App::drawBrawlResult(Canvas& bottom) {
    const auto& font = stubnSans();
    const int winner = brawl_.winner();
    const Text result = winner < 0    ? Text::DrawRound
                        : winner == 0 ? Text::BrawlWon
                                      : Text::BrawlLost;
    gfx::drawTextIn(bottom, font, tr(lang_, result), {0, 40, kW, 32}, col::brass,
                    gfx::Align::Center, 2);
    if (winner >= 0) {
        const std::string name = "1. " + std::string(fighterName(lang_, brawl_.brawler(winner).art->id));
        gfx::drawTextIn(bottom, font, name, {0, 70, kW, 20}, brawlerColor(winner));
    }
    stubn::ui::drawPill(bottom, continueButton(),
                        tr(lang_, winner == 0 ? Text::NextRival : Text::Rematch),
                        stubn::ui::PillVariant::Primary, {true, false});
    stubn::ui::drawButtonHint(bottom, 8, 171, "A", tr(lang_, Text::Select), col::paper,
                              glow::raised, col::white);
}

}  // namespace raafn
