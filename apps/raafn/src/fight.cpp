#include "fight.hpp"

namespace raafn {

std::uint32_t clipLength(const gfx::AnimClip& clip) {
    std::uint32_t total = 0;
    for (int i = 0; i < clip.count; ++i) total += clip.frames[i].ticks;
    return total;
}

const gfx::AnimFrame& Fighter::frame() const {
    const gfx::AnimClip& clip = art->move(move).clip;
    return clip.frames[gfx::clipFrame(clip, moveTick)];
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
    if (busy(f)) return;
    Move next = Move::Idle;
    if (in.punch) {
        next = Move::Punch;
    } else if (in.kick) {
        next = Move::Kick;
    } else if (in.block) {
        next = Move::Block;
    } else if (in.forward != in.back) {
        next = Move::Walk;
        const int dir = (in.forward == f.facingRight) ? 1 : -1;
        f.x += dir * ((f.moveTick & 1) ? 2 : 1);  // 1.5 px per frame
    }
    if (next != f.move || next == Move::Punch || next == Move::Kick) f.start(next);
}

HitResult Fight::resolveAttack(Fighter& a, Fighter& t) {
    if ((a.move != Move::Punch && a.move != Move::Kick) || a.attackDone || t.knockedOut())
        return HitResult::None;
    const FighterMove& mv = a.art->move(a.move);
    const gfx::AnimClip& clip = mv.clip;
    const int index = gfx::clipFrame(clip, a.moveTick);
    if (index < mv.activeFrame) return HitResult::None;
    a.attackDone = true;  // one chance per attack
    const int distance = a.facingRight ? t.x - a.x : a.x - t.x;
    if (index != mv.activeFrame || distance < 0 || distance > mv.reach * kArtScale)
        return HitResult::None;
    if (t.move == Move::Block) return HitResult::Blocked;
    t.health -= a.move == Move::Punch ? kPunchDamage : kKickDamage;
    if (t.health <= 0) {
        t.health = 0;
        t.start(Move::Ko);
        return HitResult::KnockOut;
    }
    t.start(Move::Hit);
    return HitResult::Hit;
}

Fight::Events Fight::update(const Intent& p0, const Intent& p1) {
    for (Fighter& f : f_) ++f.moveTick;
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
    ev.toFighter[1] = resolveAttack(f_[0], f_[1]);
    ev.toFighter[0] = resolveAttack(f_[1], f_[0]);
    return ev;
}

void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY) {
    const FighterArt& art = *f.art;
    const gfx::AnimFrame& fr = f.frame();
    const int left = f.facingRight ? art.anchor - fr.dx : art.width - 1 - art.anchor + fr.dx;
    canvas.drawIndexed(fr.pixels, art.width, art.height, art.width, art.palettes[f.costume & 1],
                       f.x - left * kArtScale, groundY - (art.height - fr.dy) * kArtScale,
                       kArtScale, !f.facingRight);
}

}  // namespace raafn
