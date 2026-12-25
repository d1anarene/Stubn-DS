#include "brawl.hpp"

namespace raafn {
namespace {

constexpr int kOne = 1 << kSubpixelBits;
constexpr int kGravity = 56;
constexpr int kFallMax = 1150;
constexpr int kFastFall = 1750;
constexpr int kJump = -1340;     // 61 pixels high: the next platform is 50 away
constexpr int kAirJump = -1240;  // another 53
constexpr int kLeap = -1660;     // the rescue leap: 96
constexpr int kAccelerate = 160;
constexpr int kBrake = 160;
constexpr int kAttackFade = 48;
constexpr int kAirSteer = 44;
constexpr int kAirDrag = 6;
constexpr int kFlyDrag = 8;
constexpr int kRushSpeed = 900;
constexpr int kWait = 6;
constexpr int kDropHold = 7;    // "crouch" this long on a soft platform: down through it
constexpr int kLedgeReach = 12;
constexpr int kLedgeDepth = 32;
constexpr int kMaxLaunch = 4200;
constexpr int kUltimateX = 130, kUltimateY = 100;
constexpr int kEffectTicks = 50;

constexpr Arena kArenas[kArenaCount] = {
    // Rosengarten: an island with three ledges.
    {{{136, 240, 240, 22}, {156, 190, 60, 0}, {296, 190, 60, 0}, {226, 140, 60, 0}, {}},
     4, -1, {176, 336, 226, 286}},
    // Cable car: one broad summit; the cabin's roof crosses it.
    {{{112, 240, 288, 22}, {140, cableY(140), 64, 0}, {228, 150, 56, 0}, {}, {}},
     3, 1, {160, 352, 224, 288}},
    // Reschensee: two shores and the drowned church tower between them.
    {{{88, 240, 124, 22}, {300, 240, 124, 22}, {230, 196, 52, 0}, {112, 188, 56, 0},
      {344, 188, 56, 0}},
     5, -1, {130, 382, 186, 326}},
};

/// A blow: damage, launch speed and what each percent adds to it, direction (/256).
struct Blow {
    int damage, base, growth, dx, dy;
};
constexpr Blow kPunch{5, 330, 5, 230, -110};
constexpr Blow kLowPunch{4, 300, 5, 200, -160};
constexpr Blow kKick{11, 560, 13, 200, -160};
constexpr Blow kLowKick{8, 620, 15, 60, -249};

int absInt(int v) { return v < 0 ? -v : v; }
int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
int approach(int v, int goal, int step) {
    return v < goal ? (goal - v < step ? goal : v + step) : (v - goal < step ? goal : v - step);
}

bool busy(const Brawler& b) {
    return (isAttack(b.move) || b.move == Move::Hit) &&
           b.moveTick < clipLength(b.art->move(b.move).clip);
}

/// Steps match the ground they cover: half the duel's speed at half its size.
int runSpeed(const Brawler& b) { return groundSpeed(legendOf(*b.art).walk).forward >> 1; }

/// Heavy legends fly less far (/256).
int lightness(const Brawler& b) {
    const int walk = legendOf(*b.art).walk;
    return walk < 0 ? 236 : (walk > 0 ? 268 : 256);
}

Blow blowOf(Special by, Move pose) {
    const SpecialSpec& s = specialSpec(by);
    switch (s.kind) {
        case SpecialKind::None:
            break;
        case SpecialKind::Ultimate:
            return {s.damage, 1100, 10, 190, -172};
        case SpecialKind::Lunge:
            return {s.damage, 600, 11, 210, -146};
        case SpecialKind::Throw:  // over the shoulder
            return {s.damage, 700, 9, -190, -172};
        case SpecialKind::Lash:
            if (s.push < 0) return {s.damage, 700, 0, -240, -88};  // pulled in
            return {s.damage, 420 + s.push * 14, 9, 215, -140};
        case SpecialKind::Drop:  // slow and easy to leave: it throws people up
            return {s.damage, 700, 11, 90, -240};
        default:
            return {s.damage, 400, 6, 220, -130};
    }
    switch (pose) {
        case Move::Punch: return kPunch;
        case Move::LowPunch: return kLowPunch;
        case Move::Kick: return kKick;
        default: return kLowKick;
    }
}

}  // namespace

const Arena& arena(int i) { return kArenas[i >= 0 && i < kArenaCount ? i : 0]; }

int Brawler::bodyHeight() const {
    const bool low = move == Move::Crouch || isLowAttack(move);
    return brawlPx(*art, low ? 36 : 54);
}

void Brawler::start(Move m) {
    move = m;
    moveTick = 0;
    attackDone = false;
    hitMask = 0;
    special = Special::None;
    lunge = 0;
    shield = 0;
}

const gfx::AnimFrame& Brawler::frame() const {
    const FighterMove& mv = art->move(move);
    const int at = gfx::clipFrame(mv.clip, moveTick);
    // In the air everything but the strike itself is the tucked jump; its
    // phase follows from the speed (0 at the top of the arc).
    if (airborne() && (move == Move::Jump || (isAttack(move) && at != mv.activeFrame))) {
        const gfx::AnimClip& jump = art->move(Move::Jump).clip;
        const int phase = clampInt(16 + ((vy * 9) >> 10), 4, 26);
        return jump.frames[gfx::clipFrame(jump, static_cast<std::uint32_t>(phase))];
    }
    return mv.clip.frames[at];
}

Brawl::Brawl(int arenaIndex, const FighterArt* const* arts, int count)
    : arena_(clampInt(arenaIndex, 0, kArenaCount - 1)), count_(clampInt(count, 2, kMaxBrawlers)) {
    const Arena& a = raafn::arena(arena_);
    for (int i = 0; i < kMaxPlatforms; ++i) platforms_[i] = a.platforms[i];
    if (a.gondola >= 0) gondolaX_ = platforms_[a.gondola].x * kOne;
    for (int i = 0; i < kMaxBrawlers; ++i) {
        Brawler& b = b_[i];
        b.art = arts[i < count_ ? i : 0];
        b.lives = i < count_ ? kLives : 0;
        for (int k = 0; k < i && i < count_; ++k)  // the same legend twice: another costume
            if (b_[k].art == b.art) b.costume = 1;
        b.x = a.spawnX[i] * kOne;
        b.y = 240 * kOne;
        b.facingRight = a.spawnX[i] < kBrawlWidth / 2;
        b.ground = 0;
        for (int p = 0; p < a.count; ++p) {
            const Platform& q = platforms_[p];
            if (q.depth > 0 && a.spawnX[i] >= q.x && a.spawnX[i] <= q.x + q.w) b.ground = p;
        }
    }
}

int Brawl::groundBelow(int x, int y) const {
    int best = -1;
    for (int i = 0; i < platformCount(); ++i) {
        const Platform& p = platforms_[i];
        if (x < p.x || x > p.x + p.w || p.y < y) continue;
        if (best < 0 || p.y < platforms_[best].y) best = i;
    }
    return best;
}

int Brawl::nearest(int i) const {
    int best = -1, distance = 0;
    for (int k = 0; k < count_; ++k) {
        if (k == i || !b_[k].present()) continue;
        const int d = absInt(b_[k].px() - b_[i].px()) + absInt(b_[k].py() - b_[i].py());
        if (best < 0 || d < distance) best = k, distance = d;
    }
    return best;
}

void Brawl::buffer(Brawler& b, const BrawlInput& in) {
    if (b.jumpWait > 0) --b.jumpWait;
    if (b.moveWait > 0) --b.moveWait;
    if (b.specialWait > 0) --b.specialWait;
    if (in.jump) b.jumpWait = kWait;
    if (in.punch || in.kick) {
        const bool low = in.down && !b.airborne();
        b.waiting = in.punch ? (low ? Move::LowPunch : Move::Punch)
                             : (low ? Move::LowKick : Move::Kick);
        b.moveWait = kWait;
    }
    const Moveset& moves = moveset(*b.art);
    if (in.ultimate && b.meter >= kMaxMeter) {
        b.waitingSpecial = moves.ultimate;
        b.waitingLeap = false;
        b.specialWait = kWait;
    } else if (in.special) {
        // Up + special leaps, and so does special once the second jump is spent.
        b.waitingLeap = b.airborne() ? (in.up || !b.airJump) : in.up;
        b.waitingSpecial = in.down ? moves.lowSpecial : moves.special;
        b.specialWait = kWait;
    }
}

void Brawl::moveGondola() {
    const int g = raafn::arena(arena_).gondola;
    if (g < 0) return;
    Platform& p = platforms_[g];
    gondolaX_ += gondolaDir_ * 160;
    const int x = gondolaX_ >> kSubpixelBits;
    if (x <= kCableLeft) gondolaDir_ = 1;
    if (x >= kCableRight) gondolaDir_ = -1;
    const int dx = x - p.x;
    p.x = x;
    p.y = cableY(x);
    for (Brawler& b : b_) {
        if (b.ground != g) continue;
        b.x += dx * kOne;
        b.y = p.y * kOne;
    }
}

bool Brawl::startSpecial(int i, Special sp, Events& ev) {
    Brawler& b = b_[i];
    const SpecialSpec& s = specialSpec(sp);
    const int target = nearest(i);
    if (s.cooldown > 0 && b.cooldown > 0) return false;
    switch (s.kind) {
        case SpecialKind::None:
            return false;
        case SpecialKind::Projectile:
            if (shots_[i].active) return false;
            b.start(s.pose);
            break;
        case SpecialKind::Drop: {
            if (shots_[i].active || target < 0) return false;
            b.start(s.pose);
            const int x = b_[target].px();
            const int under = groundBelow(x, b_[target].py());
            shots_[i] = {true, x, under < 0 ? b_[target].py() : platforms_[under].y, 0, 0, sp};
            break;
        }
        case SpecialKind::Lunge:
            b.start(s.pose);
            b.lunge = s.lunge;
            break;
        case SpecialKind::Lash:
        case SpecialKind::Daze:
        case SpecialKind::Throw:
            b.start(s.pose);
            break;
        case SpecialKind::Teleport: {
            if (target < 0) return false;
            b.start(s.pose);
            b.hidden = 60;
            b.vanished = sp;
            // Behind the opponent, but never out over the abyss.
            const Brawler& t = b_[target];
            const int x = t.px() + (t.px() >= b.px() ? 24 : -24);
            const int under = groundBelow(x, t.py());
            if (under < 0) break;
            b.x = x * kOne;
            b.y = t.y;
            b.ground = -1;
            b.vx = b.vy = 0;
            b.facingRight = t.px() >= x;
            break;
        }
        case SpecialKind::Shield:
            b.start(Move::Block);
            b.shield = s.stun;
            break;
        case SpecialKind::Pact:  // takes damage for the meter
            b.start(Move::Idle);
            b.percent = clampInt(b.percent + s.damage, 0, kMaxPercent);
            b.meter = clampInt(b.meter + kMaxMeter / 2, 0, kMaxMeter);
            break;
        case SpecialKind::Ultimate:
            if (b.meter < kMaxMeter) return false;
            b.meter = 0;
            b.start(Move::Super);
            superTicks_ = kSuperFlash;
            superBy_ = i;
            effectTicks_ = 0;
            break;
    }
    if (s.cooldown > 0) b.cooldown = s.cooldown;
    b.special = sp;
    ev.started[i] = sp;
    b.specialWait = b.moveWait = 0;
    return true;
}

void Brawl::control(int i, const BrawlInput& in, Events& ev) {
    Brawler& b = b_[i];
    for (int* t : {&b.cooldown, &b.hidden, &b.shield, &b.dazed, &b.safe, &b.dropTicks})
        if (*t > 0) --*t;
    if (!b.guarding() && b.guard < kMaxGuard) ++b.guard;
    b.downTicks = in.down ? b.downTicks + 1 : 0;
    if (b.frozen > 0) {
        if (--b.frozen == 0) b.start(Move::Idle);
        b.vx = approach(b.vx, 0, kBrake);
        return;
    }
    ++b.moveTick;
    if (b.stun > 0) {
        --b.stun;
        b.vx = approach(b.vx, 0, b.airborne() ? kFlyDrag : kBrake);
        return;
    }
    if (b.lag > 0) {
        --b.lag;
        b.vx = 0;
        return;
    }

    const int dir = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    const int speed = runSpeed(b);
    if (b.lunge > 0) {
        --b.lunge;
        b.vx = b.facingRight ? kRushSpeed : -kRushSpeed;
        if (b.airborne()) b.vy = 0;  // a rush through the air keeps its height
        const int target = nearest(i);
        if (target >= 0) {  // it ends at the opponent, not behind
            const int dx = b_[target].px() - b.px();
            if ((dx > 0) == b.facingRight && absInt(dx) < 18 &&
                absInt(b_[target].py() - b.py()) < 34)
                b.vx = b.lunge = 0;
        }
        return;
    }
    if (in.running && dir != 0 && !b.airborne() && !busy(b)) b.vx = dir * speed;

    const bool free = !busy(b);
    if (b.airborne()) {
        if (dir != 0 && b.vx * dir < speed)
            b.vx = b.vx * dir < speed - kAirSteer ? b.vx + dir * kAirSteer : dir * speed;
        else
            b.vx = approach(b.vx, 0, kAirDrag);
        if (b.leapt || !free) return;
        if (b.jumpWait > 0 && b.airJump) {
            b.jumpWait = 0;
            b.airJump = false;
            b.vy = kAirJump;
            if (dir != 0) b.vx = dir * speed;  // the second jump may turn round
            b.start(Move::Jump);
            return;
        }
        if (b.specialWait > 0) {
            if (b.waitingLeap) {
                b.specialWait = 0;
                b.leapt = true;
                b.vy = kLeap;
                if (dir != 0) b.vx = dir * speed;
                b.start(Move::Jump);
                ev.leapt[i] = true;
                return;
            }
            if (dir != 0) b.facingRight = dir > 0;
            if (startSpecial(i, b.waitingSpecial, ev)) return;
        }
        if (b.moveWait > 0) {
            if (dir != 0) b.facingRight = dir > 0;
            b.moveWait = 0;
            b.start(b.waiting == Move::Punch || b.waiting == Move::LowPunch ? Move::Punch
                                                                            : Move::Kick);
            return;
        }
        if (b.move != Move::Jump) b.start(Move::Jump);
        return;
    }

    // On the ground.
    if (!free) {
        b.vx = approach(b.vx, 0, isLowAttack(b.move) ? kBrake : kAttackFade);
        return;
    }
    if (b.shield > 0) {
        b.vx = approach(b.vx, 0, kBrake);
        return;
    }
    if (dir != 0 && !in.block) b.facingRight = dir > 0;
    if (b.jumpWait > 0 || (b.specialWait > 0 && b.waitingLeap)) {
        const bool leap = b.jumpWait == 0;
        b.jumpWait = 0;
        if (leap) b.specialWait = 0;
        b.leapt = leap;
        ev.leapt[i] = leap;
        b.ground = -1;
        b.airJump = true;
        b.vy = leap ? kLeap : kJump;
        if (dir != 0) b.vx = dir * speed;
        b.start(Move::Jump);
        return;
    }
    if (b.specialWait > 0 && startSpecial(i, b.waitingSpecial, ev)) return;
    if (b.moveWait > 0) {
        b.moveWait = 0;
        b.start(b.waiting);
        b.vx = approach(b.vx, 0, kAttackFade);
        return;
    }
    if (b.downTicks > kDropHold && platforms_[b.ground].depth == 0) {
        b.ground = -1;
        b.airJump = true;
        b.dropTicks = 12;
        b.start(Move::Jump);
        return;
    }
    Move next = Move::Idle;
    if (in.block && b.guard > 0) {
        next = Move::Block;
        if (--b.guard == 0) {  // held for too long: the guard breaks
            b.start(Move::Hit);
            b.stun = b.dazed = 90;
            b.guard = kMaxGuard / 2;
            return;
        }
    } else if (in.down) {
        next = Move::Crouch;
    } else if (dir != 0) {
        next = Move::Walk;
    }
    // The pact keeps its own pose until something else is done.
    if (next != b.move || b.special != Special::None) {
        if (!(next == Move::Idle && specialSpec(b.special).kind == SpecialKind::Pact &&
              b.moveTick < 30))
            b.start(next);
    }
    if (next == Move::Walk)
        b.vx = b.vx * dir < 0 ? dir * kAccelerate : approach(b.vx, dir * speed, kAccelerate);
    else
        b.vx = approach(b.vx, 0, kBrake);
}

void Brawl::land(Brawler& b, int platform) {
    b.ground = platform;
    b.y = platforms_[platform].y * kOne;
    b.vy = 0;
    b.airJump = true;
    b.leapt = false;
    b.dropTicks = 0;
    if (b.stun > 10) b.stun = 10;  // hitting the ground ends the flight
    if (b.move == Move::Jump) b.start(Move::Idle);
}

void Brawl::travel(Brawler& b, const BrawlInput& in) {
    const int fromX = b.px(), fromY = b.y;
    b.x += b.vx;
    if (!b.airborne()) {
        const Platform& p = platforms_[b.ground];
        const int x = b.px();
        if (x >= p.x - 3 && x <= p.x + p.w + 3) return;
        b.ground = -1;
        b.airJump = true;
        if (!isAttack(b.move) && b.move != Move::Hit) b.start(Move::Jump);
    }
    const bool fast = in.down && b.stun == 0 && b.vy > 0 && b.frozen == 0;
    const int most = fast ? kFastFall : kFallMax;
    b.vy += fast ? kGravity * 2 : kGravity;
    if (b.vy > most) b.vy = b.vy - kGravity * 2 > most ? b.vy - kGravity * 2 : most;
    b.y += b.vy;
    const int half = 7, x = b.px();
    for (int i = 0; i < platformCount(); ++i) {
        const Platform& p = platforms_[i];
        const int top = p.y * kOne;
        const bool over = x >= p.x - 3 && x <= p.x + p.w + 3;
        // The gondola moves by a pixel at a time: two pixels of grace.
        if (over && b.vy >= 0 && fromY <= top + 2 * kOne && b.y >= top &&
            (p.depth > 0 || b.dropTicks == 0)) {
            land(b, i);
            return;
        }
        if (p.depth == 0) continue;
        // Climb a ledge just missed, unless steering away from it.
        const int dir = (in.right ? 1 : 0) - (in.left ? 1 : 0);
        const int below = (b.y - top) >> kSubpixelBits;
        if (b.vy > 0 && b.stun == 0 && b.frozen == 0 && !in.down && below > 0 &&
            below < kLedgeDepth) {
            const bool left = x < p.x && x >= p.x - half - kLedgeReach && dir >= 0;
            const bool right = x > p.x + p.w && x <= p.x + p.w + half + kLedgeReach && dir <= 0;
            if (left || right) {
                land(b, i);
                b.x = (left ? p.x + 6 : p.x + p.w - 6) * kOne;
                b.vx = 0;
                b.facingRight = left;
                b.start(Move::Crouch);
                b.lag = 10;
                b.safe = b.safe > 20 ? b.safe : 20;
                return;
            }
        }
        // Solid rock: no way in from the side or from below.
        if (b.y <= top || b.y - b.bodyHeight() * kOne >= top + p.depth * kOne) continue;
        if (x <= p.x - half || x >= p.x + p.w + half) continue;
        if (fromX <= p.x - half + 1 || fromX >= p.x + p.w + half - 1) {
            b.x = (fromX < p.x ? p.x - half : p.x + p.w + half) * kOne;
            b.vx = 0;
        } else if (b.vy < 0) {
            b.y = top + (p.depth + b.bodyHeight()) * kOne;
            b.vy = 0;
        }
    }
}

bool Brawl::meets(const Brawler& a, const Brawler& t) const {
    const SpecialSpec& s = specialSpec(a.special);
    if (s.kind == SpecialKind::Projectile || s.kind == SpecialKind::Drop) return false;
    int reach = brawlPx(*a.art, a.art->move(a.move).reach);
    if (s.kind == SpecialKind::Lash || s.kind == SpecialKind::Daze || s.kind == SpecialKind::Throw)
        reach = s.reach >> 1;
    if (s.kind == SpecialKind::Throw) reach += 6;  // nobody is held at arm's length here
    if (s.kind == SpecialKind::Lunge) reach += s.reach >> 1;
    int dx = t.px() - a.px();
    if (!a.facingRight) dx = -dx;
    if (s.kind == SpecialKind::Daze) dx = absInt(dx);  // sound goes both ways
    if (dx < -6 || dx > reach) return false;
    if ((s.kind == SpecialKind::Daze || s.kind == SpecialKind::Throw) &&
        (t.airborne() || t.hidden > 0))
        return false;
    // The limb's height against the target's body, with some goodwill.
    const int limb = a.py() - (isLowAttack(a.move) ? 10 : 25);
    return limb >= t.py() - t.bodyHeight() - 8 && limb <= t.py() + 8;
}

void Brawl::strike(int i, int target, Special by, Move pose, int dir, Events& ev) {
    Brawler& a = b_[i];
    Brawler& t = b_[target];
    const SpecialSpec& s = specialSpec(by);
    const Blow blow = blowOf(by, pose);
    ev.landed[target] = by;
    const bool grab = s.kind == SpecialKind::Throw || s.kind == SpecialKind::Daze;
    const bool turned = t.shield > 0 && t.facingRight == (dir < 0);
    // Weight already favours the strong ones: their power counts half here.
    const int power = (legendOf(*a.art).power + 100) >> 1;
    const int damage = (blow.damage * power + 50) / 100 + (a.hidden > 0 ? 3 : 0);
    a.hidden = t.hidden = 0;
    if (!grab && (turned || (t.guarding() && t.frozen == 0))) {
        ev.to[target] = HitResult::Blocked;
        t.meter = clampInt(t.meter + 4, 0, kMaxMeter);
        t.vx = dir * 200;
        if (turned) {  // the Fanes shield throws the attacker back
            if (s.kind != SpecialKind::Projectile) {
                a.start(Move::Hit);
                a.stun = 18;
                a.vx = -dir * 500;
            }
            return;
        }
        t.guard -= s.kind == SpecialKind::Ultimate ? kMaxGuard : damage * 5;
        if (t.guard <= 0) {
            t.start(Move::Hit);
            t.stun = t.dazed = 90;
            t.guard = kMaxGuard / 2;
        }
        return;
    }
    ev.to[target] = HitResult::Hit;
    t.percent = clampInt(t.percent + damage, 0, kMaxPercent);
    a.meter = clampInt(a.meter + 6 + (damage >> 1), 0, kMaxMeter);
    t.meter = clampInt(t.meter + 5, 0, kMaxMeter);
    t.start(Move::Hit);
    t.jumpWait = t.moveWait = t.specialWait = t.lag = 0;
    t.leapt = false;  // a hit gives the rescue leap back
    t.frozen = t.dazed = 0;
    if (s.freeze > 0) {  // held in place, open for the next blow
        t.frozen = s.freeze + clampInt(t.percent >> 2, 0, 30);
        t.stun = 0;
        t.vx = 0;
        t.safe = 0;
        return;
    }
    if (s.stun > 0) {
        t.stun = t.dazed = s.stun;
        t.vx = 0;
        return;
    }
    int launch = blow.base + t.percent * blow.growth;
    launch = clampInt((launch * lightness(t)) >> 8, 0, kMaxLaunch);
    const int sideways = (launch * absInt(blow.dx)) >> 8;
    t.vx = blow.dx * dir < 0 ? -sideways : sideways;
    t.vy = (launch * blow.dy) >> 8;
    t.facingRight = dir < 0;
    t.ground = -1;
    t.stun = 8 + (launch >> 6);
    if (launch > 900) pause_ = clampInt(launch >> 8, 3, 8);
}

void Brawl::moveShot(int i, Events& ev) {
    BrawlShot& s = shots_[i];
    if (!s.active) return;
    ++s.age;
    const SpecialSpec& sp = specialSpec(s.kind);
    if (s.dir == 0 && s.age < kDropDelay) {  // the cloud drifts along, slower than a run
        const int target = nearest(i);
        if (target >= 0 && s.age < kDropDelay - 10) {
            const int dx = b_[target].px() - s.x;
            s.x += dx > 0 ? 1 : (dx < 0 ? -1 : 0);
        }
        return;
    }
    s.x += s.dir * (sp.speed - 1);
    if (s.x < kBlastLeft || s.x > kBlastRight || (s.dir != 0 && s.age > 60)) {
        s.active = false;
        return;
    }
    for (int k = 0; k < platformCount(); ++k) {  // solid rock stops a shot
        const Platform& p = platforms_[k];
        if (s.dir != 0 && p.depth > 0 && s.y > p.y && s.y < p.y + p.depth && s.x > p.x &&
            s.x < p.x + p.w)
            s.active = false;
    }
    if (!s.active) return;
    const int half = s.dir == 0 ? 24 : 10;
    for (int k = 0; k < count_; ++k) {
        const Brawler& t = b_[k];
        if (k == i || !t.present() || t.safe > 0 || t.hidden > 0) continue;
        if (absInt(s.x - t.px()) > half) continue;
        const bool level = s.dir == 0 ? t.py() <= s.y + 4 && t.py() > s.y - 90
                                      : s.y > t.py() - t.bodyHeight() - 3 && s.y < t.py() + 3;
        if (!level) continue;
        const int dir = s.dir != 0 ? s.dir : (t.px() >= b_[i].px() ? 1 : -1);
        strike(i, k, s.kind, sp.pose, dir, ev);
        s.active = false;
        if (s.dir != 0) return;  // hail catches everyone underneath
    }
    if (s.dir == 0) s.active = false;
}

void Brawl::resolveUltimate(Events& ev) {
    const int i = superBy_;
    Brawler& a = b_[i];
    const Special sp = a.special;
    superBy_ = -1;
    const int first = nearest(i);
    effect_ = sp;
    effectTicks_ = kEffectTicks;
    effectDir_ = a.facingRight ? 1 : -1;
    effectX_ = a.px() + effectDir_ * 50;
    effectY_ = a.py();
    for (int k = 0; k < count_; ++k) {
        Brawler& t = b_[k];
        if (k == i || !t.present() || t.safe > 0) continue;
        const int dx = t.px() - a.px();
        if (absInt(dx) > kUltimateX || absInt(t.py() - a.py()) > kUltimateY) continue;
        if (k == first) {
            effectX_ = t.px();
            effectY_ = t.py();
            effectDir_ = dx >= 0 ? 1 : -1;
        }
        strike(i, k, sp, Move::Kick, dx >= 0 ? 1 : -1, ev);
    }
    a.percent = clampInt(a.percent - specialSpec(sp).heal, 0, kMaxPercent);
    a.meter = 0;
    a.start(Move::Kick);
    a.special = sp;
    a.attackDone = true;
}

void Brawl::judge(Events& ev) {
    for (int i = 0; i < count_; ++i) {
        Brawler& b = b_[i];
        if (!b.present()) continue;
        const int x = b.px(), y = b.py();
        if (x > kBlastLeft && x < kBlastRight && y > kBlastTop && y < kBlastBottom) continue;
        ev.fell[i] = true;
        const int lives = b.lives - 1;
        const FighterArt* art = b.art;
        const int costume = b.costume, meter = b.meter;
        b = {};
        b.art = art;
        b.costume = costume;
        b.meter = meter;
        b.lives = lives;
        b.respawn = kRespawnTicks;
        b.x = (kBrawlWidth / 2) * kOne;
        b.y = 90 * kOne;
    }
    int alive = 0, last = -1;
    for (int i = 0; i < count_; ++i)
        if (!b_[i].out()) ++alive, last = i;
    if (remaining_ > 0) --remaining_;
    if (alive > 1 && remaining_ > 0) return;
    over_ = true;
    winner_ = last;
    if (alive < 2) return;
    // Time is up: most lives, then the least damage.
    winner_ = -1;
    int best = -1;
    for (int i = 0; i < count_; ++i) {
        if (b_[i].out()) continue;
        const int score = b_[i].lives * (kMaxPercent + 1) - b_[i].percent;
        if (score == best) winner_ = -1;
        if (score > best) best = score, winner_ = i;
    }
}

Brawl::Events Brawl::update(const BrawlInput (&in)[kMaxBrawlers]) {
    Events ev;
    if (over_) return ev;
    for (int i = 0; i < count_; ++i)
        if (b_[i].present()) buffer(b_[i], in[i]);
    if (effectTicks_ > 0) --effectTicks_;
    if (superTicks_ > 0) {
        ++b_[superBy_].moveTick;
        if (--superTicks_ == 0) resolveUltimate(ev);
        return ev;
    }
    if (pause_ > 0) {
        --pause_;
        return ev;
    }
    moveGondola();
    for (int i = 0; i < count_; ++i) {
        Brawler& b = b_[i];
        if (b.out()) continue;
        if (b.respawn > 0) {
            if (--b.respawn == 0) {
                b.safe = kSafeTicks;
                b.start(Move::Jump);
            }
            continue;
        }
        control(i, in[i], ev);
        if (superTicks_ > 0) return ev;
        travel(b, in[i]);
    }
    // Judge every attack against the same poses, then deal the blows.
    std::uint8_t struck[kMaxBrawlers]{};
    struct {
        Special by;
        Move pose;
        int dir;
    } blows[kMaxBrawlers]{};
    for (int i = 0; i < count_; ++i) {
        Brawler& a = b_[i];
        if (!a.present() || !isAttack(a.move) || a.attackDone || a.stun > 0 || a.frozen > 0)
            continue;
        const FighterMove& mv = a.art->move(a.move);
        if (gfx::clipFrame(mv.clip, a.moveTick) != mv.activeFrame) continue;
        const SpecialSpec& s = specialSpec(a.special);
        const int dir = a.facingRight ? 1 : -1;
        blows[i] = {a.special, a.move, dir};
        if (s.kind == SpecialKind::Projectile) {
            shots_[i] = {true, a.px() + dir * 14, a.py() - clampInt(s.height >> 1, 6, 28), dir, 0,
                         a.special};
            a.attackDone = true;
            a.safe = 0;
            continue;
        }
        for (int k = 0; k < count_; ++k) {
            const Brawler& t = b_[k];
            if (k == i || !t.present() || t.safe > 0 || (a.hitMask >> k & 1)) continue;
            if (meets(a, t)) struck[i] = static_cast<std::uint8_t>(struck[i] | (1u << k));
        }
        a.hitMask = static_cast<std::uint8_t>(a.hitMask | struck[i]);
        a.safe = 0;  // whoever attacks can be hit again
        if (s.kind != SpecialKind::None && s.kind != SpecialKind::Lunge) a.attackDone = true;
    }
    for (int i = 0; i < count_; ++i)
        for (int k = 0; k < count_; ++k)
            if (struck[i] >> k & 1) strike(i, k, blows[i].by, blows[i].pose, blows[i].dir, ev);
    for (int i = 0; i < count_; ++i) moveShot(i, ev);
    judge(ev);
    return ev;
}

}  // namespace raafn
