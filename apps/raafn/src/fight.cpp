#include "fight.hpp"

namespace raafn {

std::uint32_t clipLength(const gfx::AnimClip& clip) {
    std::uint32_t total = 0;
    for (int i = 0; i < clip.count; ++i) total += clip.frames[i].ticks;
    return total;
}

namespace {

constexpr int kJumpStart = 3;
constexpr int kAirTicks = 26;
constexpr int kLandingTicks = 3;
constexpr int kInputBuffer = 6;

int damage(Move m) {
    switch (m) {
        case Move::Punch:
            return kPunchDamage;
        case Move::Kick:
            return kKickDamage;
        case Move::LowPunch:
            return 5;
        case Move::LowKick:
            return 9;
        default:
            return 0;
    }
}

}  // namespace

int Fighter::height() const {
    const int t = jumpTick - kJumpStart;
    return t > 0 && t < kAirTicks ? t * (kAirTicks - t) / 5 : 0;
}

const gfx::AnimFrame& Fighter::frame() const {
    const gfx::AnimClip& clip = art->move(move).clip;
    return clip.frames[gfx::clipFrame(clip, moveTick)];
}

void Fighter::advanceFrame() {
    ++moveTick;
    if (jumpTick > 0 && ++jumpTick >= kJumpStart + kAirTicks + kLandingTicks) jumpTick = 0;
}

void Fighter::start(Move m) {
    move = m;
    moveTick = 0;
    attackDone = false;
}

Fight::Fight(const FighterArt& left, int leftCostume, const FighterArt& right, int rightCostume) {
    f_[0].art = &left;
    f_[0].costume = leftCostume;
    f_[0].x = 76;
    f_[1].art = &right;
    f_[1].costume = rightCostume;
    f_[1].x = 180;
    f_[1].facingRight = false;
}

namespace {

bool busy(const Fighter& f) {
    const gfx::AnimClip& clip = f.art->move(f.move).clip;
    switch (f.move) {
        case Move::Punch:
        case Move::Kick:
        case Move::LowPunch:
        case Move::LowKick:
        case Move::Hit:
            return f.moveTick < clipLength(clip);
        case Move::Ko:
            return true;
        default:
            return false;
    }
}

int clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

}  // namespace

void Fight::control(Fighter& f, const Intent& in) {
    if (f.knockedOut()) return;

    // Keep the latest action edge briefly, including whether it was a low
    // attack. Movement and defence still follow the buttons held this frame.
    if (in.jump && f.jumpTick == 0) {
        f.bufferedMove = Move::Jump;
        f.bufferTicks = kInputBuffer;
    } else if (in.punch || in.kick) {
        const bool low = in.crouch && f.jumpTick == 0;
        f.bufferedMove =
            in.punch ? (low ? Move::LowPunch : Move::Punch) : (low ? Move::LowKick : Move::Kick);
        f.bufferTicks = kInputBuffer;
    }
    const Move queued = f.bufferTicks > 0 ? f.bufferedMove : Move::Idle;
    if (f.bufferTicks > 0) --f.bufferTicks;

    if (f.move == Move::Jump && f.jumpTick > 0) {
        if (f.height() > 0) {
            if (in.forward != in.back) f.x += in.forward == f.facingRight ? 2 : -2;
            if (isAttack(queued)) {
                f.start(queued == Move::Punch || queued == Move::LowPunch ? Move::Punch
                                                                          : Move::Kick);
                f.bufferTicks = 0;
            }
        }
        return;
    }
    if (busy(f) || f.jumpTick > 0) return;
    Move next = Move::Idle;
    if (queued != Move::Idle) {
        next = queued;
        f.bufferTicks = 0;
        if (next == Move::Jump) f.jumpTick = 1;
    } else if (in.crouch) {
        next = Move::Crouch;
    } else if (in.block) {
        next = Move::Block;
    } else if (in.forward != in.back) {
        next = Move::Walk;
        const int dir = (in.forward == f.facingRight) ? 1 : -1;
        const int speed = 2 + (in.forward && (f.moveTick & 1) ? 1 : 0);
        f.x += dir * speed;
    }
    if (next != f.move || isAttack(next) || next == Move::Jump) f.start(next);
}

HitResult Fight::checkAttack(Fighter& a, const Fighter& t) {
    if (!isAttack(a.move) || a.attackDone || t.knockedOut()) return HitResult::None;
    const FighterMove& mv = a.art->move(a.move);
    if (gfx::clipFrame(mv.clip, a.moveTick) != mv.activeFrame) return HitResult::None;
    a.attackDone = true;
    const int distance = a.facingRight ? t.x - a.x : a.x - t.x;
    if (distance < 0 || distance > mv.reach * kArtScale) return HitResult::None;
    const bool low = isLowAttack(a.move);
    const int above = t.height() - a.height();
    if ((low && above > 6) || above > 30 || above < -30) return HitResult::None;
    if (t.move == Move::Crouch && a.move == Move::Punch) return HitResult::None;
    if ((t.move == Move::Block && !low) || (t.move == Move::Crouch && low))
        return HitResult::Blocked;
    return damage(a.move) >= t.health ? HitResult::KnockOut : HitResult::Hit;
}

Fight::Events Fight::update(const Intent& p0, const Intent& p1) {
    for (Fighter& f : f_) f.advanceFrame();
    control(f_[0], p0);
    control(f_[1], p1);
    // Keep both on the stage and apart; then face each other.
    for (Fighter& f : f_) f.x = clamp(f.x, kStageLeft, kStageRight);
    if (f_[1].x - f_[0].x < kMinDistance && f_[0].x <= f_[1].x) {
        const int push = kMinDistance - (f_[1].x - f_[0].x);
        f_[0].x -= push / 2;
        f_[1].x += push - push / 2;
        if (f_[0].x < kStageLeft) f_[1].x += kStageLeft - f_[0].x, f_[0].x = kStageLeft;
        if (f_[1].x > kStageRight) f_[0].x -= f_[1].x - kStageRight, f_[1].x = kStageRight;
    }
    if (!busy(f_[0]) && !busy(f_[1])) {
        f_[0].facingRight = f_[0].x <= f_[1].x;
        f_[1].facingRight = !f_[0].facingRight;
    }
    Events ev;
    // Judge both attacks against the same poses. Equal timing can trade hits.
    ev.toFighter[1] = checkAttack(f_[0], f_[1]);
    ev.toFighter[0] = checkAttack(f_[1], f_[0]);
    const int incoming[] = {damage(f_[1].move), damage(f_[0].move)};
    for (int i = 0; i < 2; ++i) {
        if (ev.toFighter[i] == HitResult::Hit || ev.toFighter[i] == HitResult::KnockOut) {
            f_[i].health = clamp(f_[i].health - incoming[i], 0, kMaxHealth);
            f_[i].start(f_[i].health ? Move::Hit : Move::Ko);
        }
    }
    return ev;
}

void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY) {
    const FighterArt& art = *f.art;
    const gfx::AnimFrame& fr = f.frame();
    const int left = f.facingRight ? art.anchor - fr.dx : art.width - 1 - art.anchor + fr.dx;
    canvas.drawIndexed(fr.pixels, art.width, art.height, art.width, art.palettes[f.costume & 1],
                       f.x - left * kArtScale,
                       groundY - f.height() - (art.height - fr.dy) * kArtScale, kArtScale,
                       !f.facingRight);
}

}  // namespace raafn
