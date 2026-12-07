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
constexpr int kHitStun = 14;        // reeling after a hit: long enough to chain a combo
constexpr int kShardDamage = 7;
constexpr int kShardFreeze = 32;
constexpr int kShardHeight = 52;    // icicle flies at chest height: crouch under it
constexpr int kShardHeightForDrawing = kShardHeight;
constexpr int kAxeDamage = 11;
constexpr int kAxeLunge = 8;
constexpr int kThreadDamage = 6;
constexpr int kThreadReach = 88;
constexpr int kThreadPull = 26;
constexpr int kCapTicks = 100;
constexpr int kCapCooldown = 200;
constexpr int kShardCooldown = 50;
constexpr int kUltimateDamage = 28;
constexpr int kUltimateChip = 8;
constexpr int kBlizzardFreeze = 60;
constexpr int kAlpenglowHeal = 12;
constexpr int kEffectTicks = 50;

const Moveset kOetziMoves{Special::Shard, Special::Axe, Special::Blizzard};
const Moveset kLaurinMoves{Special::Thread, Special::Cap, Special::Alpenglow};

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

/// Chain order for combos: an attack that hit can be cancelled into a
/// stronger one (punch -> kick -> special -> ultimate).
int rank(Move m, Special s) {
    if (isUltimate(s)) return 4;
    if (s != Special::None) return 3;
    if (m == Move::Kick || m == Move::LowKick) return 2;
    if (m == Move::Punch || m == Move::LowPunch) return 1;
    return 0;
}

int clampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

}  // namespace

const Moveset& moveset(const FighterArt& art) {
    const char* id = art.id;
    return id[0] == 'l' ? kLaurinMoves : kOetziMoves;
}

int Fighter::height() const {
    const int t = jumpTick - kJumpStart;
    return t > 0 && t < kAirTicks ? t * (kAirTicks - t) * 3 / 20 : 0;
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
    connected = false;
    special = Special::None;
    lunge = 0;
}

Fight::Fight(const FighterArt& left, int leftCostume, const FighterArt& right, int rightCostume) {
    f_[0].art = &left;
    f_[0].costume = leftCostume;
    f_[0].x = kWorldWidth / 2 - 48;
    f_[1].art = &right;
    f_[1].costume = rightCostume;
    f_[1].x = kWorldWidth / 2 + 48;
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

}  // namespace

bool Fight::startSpecial(int i, Special sp, Events& ev) {
    Fighter& f = f_[i];
    const Fighter& other = f_[1 - i];
    switch (sp) {
        case Special::Shard:
            if (shots_[i].active || f.cooldown > 0) return false;
            f.start(Move::Punch);
            f.cooldown = kShardCooldown;
            break;
        case Special::Axe:
            f.start(Move::Kick);
            f.lunge = kAxeLunge;
            break;
        case Special::Thread:
            f.start(Move::Punch);
            break;
        case Special::Cap: {
            if (f.cooldown > 0) return false;
            f.start(Move::Idle);
            f.hidden = kCapTicks;
            f.cooldown = kCapCooldown;
            // Reappear on the far side of the opponent, if there is room.
            // Near the edge, as far as the stage allows; the fighters are
            // pushed apart afterwards.
            const int side = other.x >= f.x ? 1 : -1;
            f.x = clampInt(other.x + side * kMinDistance, kStageLeft, kStageRight);
            if (f.x == other.x) f.x += f.x > kStageLeft ? -1 : 1;
            break;
        }
        case Special::Blizzard:
        case Special::Alpenglow:
            if (f.meter < kMaxMeter) return false;
            f.meter = 0;
            f.start(Move::Kick);
            superTicks_ = kSuperFlash;
            superBy_ = i;
            break;
        case Special::None:
            return false;
    }
    f.special = sp;
    ev.started[i] = sp;
    f.bufferTicks = f.specialBufferTicks = 0;
    return true;
}

void Fight::control(int i, const Intent& in, Events& ev) {
    Fighter& f = f_[i];
    if (f.knockedOut()) return;
    if (f.cooldown > 0) --f.cooldown;
    if (f.hidden > 0) --f.hidden;
    if (f.frozen > 0) {
        if (--f.frozen == 0) f.start(Move::Idle);
        return;
    }
    if (f.stun > 0) {
        --f.stun;
        return;
    }
    if (f.lunge > 0) {
        --f.lunge;
        f.x += f.facingRight ? 3 : -3;
    }

    // Keep the latest action edge briefly, including whether it was a low
    // attack. Movement and defence still follow the buttons held this frame.
    const Moveset& moves = moveset(*f.art);
    if (in.ultimate && f.meter >= kMaxMeter) {
        f.bufferedSpecial = moves.ultimate;
        f.specialBufferTicks = kInputBuffer;
    } else if (in.special) {
        f.bufferedSpecial = in.crouch ? moves.lowSpecial : moves.special;
        f.specialBufferTicks = kInputBuffer;
    }
    if (in.jump && f.jumpTick == 0) {
        f.bufferedMove = Move::Jump;
        f.bufferTicks = kInputBuffer;
    } else if (in.punch || in.kick) {
        const bool low = in.crouch && f.jumpTick == 0;
        f.bufferedMove =
            in.punch ? (low ? Move::LowPunch : Move::Punch) : (low ? Move::LowKick : Move::Kick);
        f.bufferTicks = kInputBuffer;
    }
    const Special queuedSpecial = f.specialBufferTicks > 0 ? f.bufferedSpecial : Special::None;
    if (f.specialBufferTicks > 0) --f.specialBufferTicks;
    const Move queued = f.bufferTicks > 0 ? f.bufferedMove : Move::Idle;
    if (f.bufferTicks > 0) --f.bufferTicks;

    // Combos: an attack that hit can be cut short by a stronger one.
    if (f.connected && f.jumpTick == 0) {
        const int now = rank(f.move, f.special);
        if (queuedSpecial != Special::None && rank(f.move, queuedSpecial) > now &&
            startSpecial(i, queuedSpecial, ev))
            return;
        if (isAttack(queued) && rank(queued, Special::None) > now) {
            f.start(queued);
            f.bufferTicks = 0;
            return;
        }
    }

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
    if (queuedSpecial != Special::None && startSpecial(i, queuedSpecial, ev)) return;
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

HitResult Fight::checkAttack(Fighter& a, Fighter& t) {
    if (!isAttack(a.move) || a.attackDone || t.knockedOut()) return HitResult::None;
    const FighterMove& mv = a.art->move(a.move);
    if (gfx::clipFrame(mv.clip, a.moveTick) != mv.activeFrame) return HitResult::None;
    a.attackDone = true;
    if (a.special == Special::Shard) return HitResult::None;  // thrown, see moveShot
    int reach = artPx(mv.reach);
    if (a.special == Special::Thread) reach = kThreadReach;
    if (a.special == Special::Axe) reach += 9;
    const int distance = a.facingRight ? t.x - a.x : a.x - t.x;
    if (distance < 0 || distance > reach) return HitResult::None;
    const bool low = isLowAttack(a.move);
    const int above = t.height() - a.height();
    if (a.special != Special::Axe) {  // the axe sweeps upward: it catches jumpers
        if ((low && above > 5) || above > 22 || above < -22) return HitResult::None;
        if (t.move == Move::Crouch && a.move == Move::Punch) return HitResult::None;
    }
    if (t.frozen == 0 && ((t.move == Move::Block && !low) || (t.move == Move::Crouch && low)))
        return HitResult::Blocked;
    return HitResult::Hit;
}

HitResult Fight::strike(int i, int damage, bool blocked, Events& ev) {
    Fighter& a = f_[i];
    Fighter& t = f_[1 - i];
    t.hidden = 0;
    if (blocked) {
        a.meter = clampInt(a.meter + 3, 0, kMaxMeter);
        t.meter = clampInt(t.meter + 4, 0, kMaxMeter);
        return HitResult::Blocked;
    }
    t.combo = (t.stun > 0 || t.frozen > 0 || t.move == Move::Hit) ? t.combo + 1 : 1;
    if (t.combo >= 3) damage = (damage * 3 + 3) / 4;  // long combos hit a little softer
    t.health = clampInt(t.health - damage, 0, kMaxHealth);
    a.connected = true;
    a.meter = clampInt(a.meter + 6 + damage / 2, 0, kMaxMeter);
    t.meter = clampInt(t.meter + 5, 0, kMaxMeter);
    const bool ko = t.health == 0;
    const int frozen = t.frozen;
    t.start(ko ? Move::Ko : Move::Hit);
    t.stun = ko ? 0 : kHitStun;
    t.frozen = ko ? 0 : frozen;
    t.lunge = 0;
    (void)ev;
    return ko ? HitResult::KnockOut : HitResult::Hit;
}

void Fight::moveShot(int i, Events& ev) {
    Shot& s = shots_[i];
    if (!s.active) return;
    ++s.age;
    s.x += s.dir * kShotSpeed;
    Fighter& t = f_[1 - i];
    if (s.x < kStageLeft - 18 || s.x > kStageRight + 18) {
        s.active = false;
        return;
    }
    const int dx = s.x - t.x;
    if (dx < -11 || dx > 11 || t.knockedOut()) return;
    // Duck under it or jump over it.
    if (t.move == Move::Crouch || t.height() > 22) return;
    s.active = false;
    const bool blocked = t.move == Move::Block && t.frozen == 0;
    const HitResult r = strike(i, blocked ? 2 : kShardDamage, blocked, ev);
    if (r == HitResult::Hit) t.frozen = kShardFreeze;
    if (blocked && t.health > 2) t.health -= 2;  // chip damage
    ev.toFighter[1 - i] = r;
    ev.landed[1 - i] = Special::Shard;
}

void Fight::resolveUltimate(Events& ev) {
    const int i = superBy_;
    Fighter& a = f_[i];
    Fighter& t = f_[1 - i];
    effect_ = a.special;
    effectTicks_ = kEffectTicks;
    superBy_ = -1;
    if (t.knockedOut()) return;
    const bool blocked = t.move == Move::Block && t.frozen == 0;
    HitResult r;
    if (blocked) {
        r = strike(i, 0, true, ev);
        t.health = clampInt(t.health - kUltimateChip, 1, kMaxHealth);
    } else {
        r = strike(i, kUltimateDamage, false, ev);
        if (r == HitResult::Hit && effect_ == Special::Blizzard) t.frozen = kBlizzardFreeze;
    }
    if (effect_ == Special::Alpenglow) a.health = clampInt(a.health + kAlpenglowHeal, 0, kMaxHealth);
    a.meter = 0;
    ev.toFighter[1 - i] = r;
    ev.landed[1 - i] = effect_;
}

Fight::Events Fight::update(const Intent& p0, const Intent& p1) {
    Events ev;
    if (effectTicks_ > 0) --effectTicks_;
    if (superTicks_ > 0) {  // everything waits while the ultimate is announced
        if (--superTicks_ == 0) resolveUltimate(ev);
        return ev;
    }
    for (Fighter& f : f_) {
        if (f.frozen == 0) f.advanceFrame();
        if (f.combo && f.stun == 0 && f.frozen == 0 && f.move != Move::Hit) f.combo = 0;
    }
    const int before[2] = {f_[0].x, f_[1].x};
    control(0, p0, ev);
    control(1, p1, ev);
    if (superTicks_ > 0) return ev;
    // Keep both on the stage and apart; then face each other.
    for (Fighter& f : f_) f.x = clampInt(f.x, kStageLeft, kStageRight);
    if (f_[1].x - f_[0].x < kMinDistance && f_[0].x <= f_[1].x) {
        const int push = kMinDistance - (f_[1].x - f_[0].x);
        f_[0].x -= push / 2;
        f_[1].x += push - push / 2;
        if (f_[0].x < kStageLeft) f_[1].x += kStageLeft - f_[0].x, f_[0].x = kStageLeft;
        if (f_[1].x > kStageRight) f_[0].x -= f_[1].x - kStageRight, f_[1].x = kStageRight;
    }
    if (f_[0].x - f_[1].x < kMinDistance && f_[1].x < f_[0].x) {  // after a swap of sides
        const int push = kMinDistance - (f_[0].x - f_[1].x);
        f_[1].x -= push / 2;
        f_[0].x += push - push / 2;
        if (f_[1].x < kStageLeft) f_[0].x += kStageLeft - f_[1].x, f_[1].x = kStageLeft;
        if (f_[0].x > kStageRight) f_[1].x -= f_[0].x - kStageRight, f_[0].x = kStageRight;
    }
    // Never further apart than the screen shows: whoever walked away stops.
    const int lo = f_[0].x <= f_[1].x ? 0 : 1;
    const int hi = 1 - lo;
    int excess = f_[hi].x - f_[lo].x - kMaxDistance;
    if (excess > 0) {
        const int backLo = clampInt(before[lo] - f_[lo].x, 0, excess);
        f_[lo].x += backLo;
        excess -= backLo;
        const int backHi = clampInt(f_[hi].x - before[hi], 0, excess);
        f_[hi].x -= backHi;
        excess -= backHi;
        f_[lo].x += excess / 2;
        f_[hi].x -= excess - excess / 2;
    }
    if (!busy(f_[0]) && !busy(f_[1])) {
        f_[0].facingRight = f_[0].x <= f_[1].x;
        f_[1].facingRight = !f_[0].facingRight;
    }
    // Judge both attacks against the same poses. Equal timing can trade hits.
    HitResult result[2];
    Special by[2];
    for (int i = 0; i < 2; ++i) {
        const bool thrown = f_[i].attackDone;
        result[1 - i] = checkAttack(f_[i], f_[1 - i]);
        by[1 - i] = f_[i].special;
        // The icicle leaves the hand on the throwing frame.
        const Fighter& f = f_[i];
        if (f.special == Special::Shard && f.attackDone && !thrown)
            shots_[i] = {true, f.x + (f.facingRight ? 18 : -18), f.facingRight ? 1 : -1, 0};
    }
    const int incoming[2] = {damage(f_[1].move), damage(f_[0].move)};
    for (int i = 0; i < 2; ++i) {
        const int attacker = 1 - i;
        if (result[i] == HitResult::None) continue;
        int dmg = incoming[i];
        if (by[i] == Special::Axe) dmg = kAxeDamage;
        if (by[i] == Special::Thread) dmg = kThreadDamage;
        if (f_[attacker].hidden > 0) dmg += 3;  // a strike out of nowhere
        ev.toFighter[i] = strike(attacker, dmg, result[i] == HitResult::Blocked, ev);
        ev.landed[i] = by[i];
        Fighter& t = f_[i];
        const int dir = f_[attacker].facingRight ? 1 : -1;
        if (by[i] == Special::Thread && ev.toFighter[i] == HitResult::Hit)
            t.x = clampInt(t.x - dir * kThreadPull, kStageLeft, kStageRight);
        if (by[i] == Special::Axe && ev.toFighter[i] == HitResult::Hit)
            t.x = clampInt(t.x + dir * 15, kStageLeft, kStageRight);
        f_[attacker].hidden = 0;
    }
    // Icicles: two in the air shatter each other.
    if (shots_[0].active && shots_[1].active) {
        const int gap = shots_[0].x - shots_[1].x;
        if (gap > -10 && gap < 10) shots_[0].active = shots_[1].active = false;
    }
    for (int i = 0; i < 2; ++i) moveShot(i, ev);
    return ev;
}

void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY) {
    if (f.hidden > 0 && (f.hidden & 6) != 0) return;  // under the cap: a flicker
    const FighterArt& art = *f.art;
    const gfx::AnimFrame& fr = f.frame();
    const int left = f.facingRight ? art.anchor - fr.dx : art.width - 1 - art.anchor + fr.dx;
    // Placed so the feet's centre and the soles stay put whatever the frame.
    canvas.drawIndexedScaled(fr.pixels, art.width, art.height, art.width,
                             art.palettes[f.costume & 1], f.x - artPx(left),
                             groundY - f.height() + artPx(fr.dy) - artPx(art.height), kArtNum,
                             kArtDen, !f.facingRight);
}

namespace {

const gfx::Color kIce = gfx::hex(0xA8E8F0);
const gfx::Color kIceDeep = gfx::hex(0x4A9CC8);
const gfx::Color kSilk = gfx::hex(0xF4D6E8);
const gfx::Color kGlow = gfx::hex(0xF06A4A);

void diamond(gfx::Canvas& c, int x, int y, int r, gfx::Color fill, gfx::Color edge) {
    for (int i = 0; i <= r; ++i) {
        const int w = (r - i) * 2 + 1;
        c.hline(x - (r - i), y - i, w, i == r ? edge : fill);
        c.hline(x - (r - i), y + i, w, i == r ? edge : fill);
    }
    c.hline(x - r, y, 2 * r + 1, edge);
}

void frame(gfx::Canvas& c, int x, int y, int w, int h, gfx::Color color) {
    c.hline(x, y, w, color);
    c.hline(x, y + h - 1, w, color);
    c.vline(x, y, h, color);
    c.vline(x + w - 1, y, h, color);
}

}  // namespace

void drawEffects(gfx::Canvas& canvas, const Fight& fight, std::uint32_t tick) {
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight.fighter(i);
        const int top = kGroundY - f.height() - artPx(f.art->height) + 10;
        // Frozen: an ice block around the fighter.
        if (f.frozen > 0) {
            const int w = 52;
            const int x = f.x - w / 2;
            frame(canvas, x, top, w, kGroundY - top, kIce);
            frame(canvas, x + 2, top + 2, w - 4, kGroundY - top - 4, kIceDeep);
            for (int k = 0; k < 4; ++k) canvas.hline(x + 5 + k * 10, top + 6 + k * 16, 8, kIce);
        }
        // The silk thread while the lash is out.
        if (f.special == Special::Thread && f.attackDone && f.moveTick < 14) {
            const int y = kGroundY - f.height() - 58;
            const int x0 = f.x + (f.facingRight ? 15 : -15);
            const int len = kThreadReach - 15;
            canvas.hline(f.facingRight ? x0 : x0 - len, y, len, kSilk);
            canvas.hline(f.facingRight ? x0 : x0 - len, y + 1, len, kGlow);
        }
        // Icicles in flight.
        const Shot& s = fight.shot(i);
        if (s.active) {
            const int y = kGroundY - kShardHeightForDrawing;
            diamond(canvas, s.x, y, 4, kIce, kIceDeep);
            canvas.hline(s.x - s.dir * 12, y, 7, kIce);
        }
    }
    // Ultimates: the announcement, then the storm or the glow.
    if (fight.superFlash() > 0 && fight.superBy() >= 0) {
        const bool ice = fight.fighter(fight.superBy()).special == Special::Blizzard;
        const gfx::Color band = ice ? kIceDeep : kGlow;
        // Bands and the storm cover the screen, wherever the camera is.
        for (int y = 32; y < 192; y += 4) canvas.hline(canvas.origin().x, y, canvas.width(), band);
    }
    if (fight.effectTicks() > 0) {
        const bool ice = fight.effect() == Special::Blizzard;
        std::uint32_t seed = tick * 2654435761u;
        for (int k = 0; k < 90; ++k) {
            seed = seed * 1103515245u + 12345u;
            const int x = canvas.origin().x + static_cast<int>((seed >> 8) & 255u);
            const int y = 32 + static_cast<int>((seed >> 16) % 156u);
            const gfx::Color c = ice ? ((k & 1) ? gfx::hex(0xFFFFFF) : kIce)
                                     : ((k & 1) ? kGlow : gfx::hex(0xFFC27A));
            canvas.fillRect({x, y, ice ? 2 : 3, ice ? 2 : 1}, c);
        }
    }
}

}  // namespace raafn
