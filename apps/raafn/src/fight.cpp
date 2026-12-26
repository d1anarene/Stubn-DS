#include "fight.hpp"

#include <initializer_list>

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
constexpr int kJumpCancel = 3;  // an attack this young still gives way to a jump
constexpr int kJumpPeak = 26;   // just above the top of the arc
// Changes of speed per frame, in 1/256 pixel.
constexpr int kAccelerate = 320;  // full speed on the third frame
constexpr int kBrake = 320;       // and a stop in three
constexpr int kAttackFade = 96;   // a running strike comes to rest after about ten frames
constexpr int kStrideSpeed = 400;  // faster than this, a strike winds up in mid-stride
constexpr int kAirSteer = 96;
constexpr int kAirSteerMax = 512;  // steering alone never reaches a running jump's speed
constexpr int kHitStun = 14;       // reeling after a hit: long enough to chain a combo
constexpr int kLateStun = 9;       // from the third hit on: only a real chain still connects
constexpr int kCapTicks = 100;
constexpr int kUltimateChip = 8;
constexpr int kEffectTicks = 50;

using K = SpecialKind;
// kind, pose, damage, reach, speed, height, push, freeze, stun, heal, cooldown, lunge,
// catches jumpers, look
constexpr SpecialSpec kSpecs[kSpecialCount] = {
    {K::None, Move::Idle, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, false, Look::Smoke},
    {K::Projectile, Move::Punch, 7, 0, 6, 52, 0, 32, 0, 0, 50, 0, false, Look::Ice},    // Shard
    {K::Lunge, Move::Kick, 11, 9, 0, 0, 15, 0, 0, 0, 0, 8, true, Look::Steel},         // Axe
    {K::Lash, Move::Punch, 6, 88, 0, 0, -26, 0, 0, 0, 0, 0, false, Look::Silk},        // Thread
    {K::Teleport, Move::Idle, 0, 0, 0, 0, 0, 0, 0, 0, 200, 0, false, Look::Silk},      // Cap
    {K::Ultimate, Move::Kick, 28, 0, 0, 0, 0, 60, 0, 0, 0, 0, false, Look::Ice},       // Blizzard
    {K::Ultimate, Move::Kick, 28, 0, 0, 0, 0, 0, 0, 12, 0, 0, false, Look::Glow},      // Alpenglow
    {K::Lash, Move::Punch, 12, 62, 0, 0, 18, 0, 0, 0, 30, 0, false, Look::Steel},      // Sabre
    {K::Lunge, Move::Punch, 10, 6, 0, 0, 22, 0, 0, 0, 0, 10, false, Look::Smoke},      // BeardRam
    {K::Ultimate, Move::Punch, 32, 0, 0, 0, 20, 0, 0, 0, 0, 0, false, Look::Smoke},    // Volley
    {K::Lash, Move::Punch, 7, 92, 0, 0, 0, 0, 0, 0, 20, 0, false, Look::Chain},        // ChainWhip
    {K::Lunge, Move::LowKick, 8, 6, 0, 0, 8, 0, 0, 0, 0, 9, false, Look::Wood},        // BirchRod
    {K::Ultimate, Move::Kick, 22, 0, 0, 0, 0, 0, 70, 0, 0, 0, false, Look::Sound},     // BellDin
    {K::Drop, Move::Punch, 9, 0, 0, 0, 0, 0, 10, 0, 70, 0, false, Look::Hail},         // HailCloud
    {K::Lunge, Move::Kick, 10, 6, 0, 0, 12, 0, 0, 0, 0, 12, true, Look::Smoke},        // BroomDive
    {K::Ultimate, Move::Punch, 26, 0, 0, 0, 0, 0, 30, 0, 0, 0, false, Look::Storm},    // Storm
    {K::Projectile, Move::Punch, 10, 0, 4, 48, 10, 0, 0, 0, 60, 0, false, Look::Snow}, // Snowball
    {K::Daze, Move::Punch, 3, 80, 0, 0, 0, 0, 45, 0, 120, 0, false, Look::Sound},      // Roar
    {K::Ultimate, Move::Kick, 30, 0, 0, 0, 0, 40, 0, 0, 0, 0, false, Look::Snow},      // Avalanche
    {K::Projectile, Move::Punch, 5, 0, 8, 62, 0, 0, 0, 0, 35, 0, false, Look::Silver}, // Arrow
    {K::Shield, Move::Block, 0, 0, 0, 0, 0, 0, 50, 0, 150, 0, false, Look::Gold},      // Shield
    {K::Ultimate, Move::Kick, 30, 0, 0, 0, 30, 0, 0, 0, 0, 0, false, Look::Gold},      // Charge
    {K::Daze, Move::Punch, 2, 110, 0, 0, 0, 0, 50, 0, 140, 0, false, Look::Sound},     // Whistle
    {K::Pact, Move::Idle, 10, 0, 0, 0, 0, 0, 0, 0, 240, 0, false, Look::Fire},         // Pact
    {K::Ultimate, Move::Punch, 22, 0, 0, 0, 0, 0, 80, 0, 0, 0, false, Look::Fire},     // DevilDance
    {K::Throw, Move::Punch, 13, 46, 0, 0, 0, 0, 0, 0, 70, 0, false, Look::Earth},      // Throw
    {K::Lash, Move::LowKick, 12, 70, 0, 0, 20, 0, 0, 0, 40, 0, false, Look::Wood},     // Trunk
    {K::Ultimate, Move::Kick, 32, 0, 0, 0, 0, 0, 20, 0, 0, 0, false, Look::Earth},     // Rockfall
    {K::Lash, Move::Punch, 6, 76, 0, 0, 6, 0, 0, 0, 15, 0, false, Look::Steel},        // Poles
    {K::Projectile, Move::Punch, 3, 0, 5, 10, 0, 0, 40, 0, 80, 0, false, Look::Cream}, // SunCream
    {K::Ultimate, Move::Punch, 20, 0, 0, 0, 0, 0, 60, 0, 0, 0, false, Look::Flash},    // Selfie
    {K::Lash, Move::Punch, 9, 72, 0, 0, 10, 0, 0, 0, 30, 0, false, Look::Fire},        // FireBreath
    {K::Teleport, Move::Crouch, 0, 0, 0, 0, 0, 0, 0, 0, 200, 0, false, Look::Earth},   // Burrow
    {K::Ultimate, Move::Kick, 34, 0, 0, 0, 0, 0, 0, 0, 0, 0, false, Look::Fire},       // Firestorm
};

// Select-screen order; the index is saved, so only ever append.
constexpr Legend kLegends[kLegendCount] = {
    {"oetzi", {Special::Shard, Special::Axe, Special::Blizzard}, 0, 100},
    {"laurin", {Special::Thread, Special::Cap, Special::Alpenglow}, 0, 100},
    {"hofer", {Special::Sabre, Special::BeardRam, Special::Volley}, -1, 115},
    {"krampus", {Special::ChainWhip, Special::BirchRod, Special::BellDin}, 1, 95},
    {"hexe", {Special::HailCloud, Special::BroomDive, Special::Storm}, 0, 95},
    {"yeti", {Special::Snowball, Special::Roar, Special::Avalanche}, -1, 120},
    {"dolasilla", {Special::Arrow, Special::Shield, Special::Charge}, 1, 95},
    {"huisele", {Special::Whistle, Special::Pact, Special::DevilDance}, 0, 95},
    {"salvan", {Special::Throw, Special::Trunk, Special::Rockfall}, -1, 115},
    {"frischler", {Special::Poles, Special::SunCream, Special::Selfie}, 0, 90},
    {"tatzelwurm", {Special::FireBreath, Special::Burrow, Special::Firestorm}, -1, 120},
};

bool sameId(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}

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

/// `v` moved toward `goal` by at most `step`.
int approach(int v, int goal, int step) {
    return v < goal ? (goal - v < step ? goal : v + step) : (v - goal < step ? goal : v - step);
}

}  // namespace

const SpecialSpec& specialSpec(Special s) {
    const int i = static_cast<int>(s);
    return kSpecs[i >= 0 && i < kSpecialCount ? i : 0];
}

const Legend& legend(int i) { return kLegends[i >= 0 && i < kLegendCount ? i : 0]; }

const Legend& legendOf(const FighterArt& art) {
    for (const Legend& l : kLegends)
        if (sameId(l.id, art.id)) return l;
    return kLegends[0];
}

const FighterArt& legendArt(int i) {
    const char* id = legend(i).id;
    for (int r = 0; r < kRosterSize; ++r)
        if (sameId(kRoster[r]->id, id)) return *kRoster[r];
    return oetziArt;
}

const Moveset& moveset(const FighterArt& art) { return legendOf(art).moves; }

int Fighter::height() const {
    if (move == Move::Super && special == Special::Blizzard) {
        // Twelve frames each for takeoff and descent, with a hold at the apex.
        const int age = static_cast<int>(moveTick);
        const int t = clampInt(age < 23 ? age - 5 : 41 - age, 0, 12);
        return t * (24 - t) * 3 / 8;
    }
    const int t = jumpTick - kJumpStart;
    return t > 0 && t < kAirTicks ? t * (kAirTicks - t) * 3 / 20 : 0;
}

const gfx::AnimFrame& Fighter::frame() const {
    // Visual clips can change without altering hit windows, cancels or reach.
    if (special != Special::None && !isUltimate(special)) {
        const auto key = special == moveset(*art).special ? Move::Special : Move::LowSpecial;
        const auto& visual = art->move(key).clip;
        if (moveTick < clipLength(visual)) return visual.frames[gfx::clipFrame(visual, moveTick)];
    }
    // Blizzard has its own landing animation during the normal kick recovery.
    const bool landing = special == Special::Blizzard && move == Move::Kick;
    const FighterMove& mv = art->move(move);
    const gfx::AnimClip& own = mv.clip;
    if (isAttack(move)) {
        const int at = gfx::clipFrame(own, moveTick);
        // In the air only the strike itself leaves the tucked jump.
        if (jumpTick > 0 && (at != mv.activeFrame || moveTick >= clipLength(own))) {
            const gfx::AnimClip& jump = art->move(Move::Jump).clip;
            return jump.frames[gfx::clipFrame(jump, static_cast<std::uint32_t>(jumpTick))];
        }
        // Out of a run, the last stride is the wind-up: no planted feet that slide.
        if (jumpTick == 0 && at == 0 && (facingRight ? vx : -vx) > kStrideSpeed)
            return art->move(Move::Walk).clip.frames[0];
    }
    const gfx::AnimClip& clip = landing ? art->move(Move::Super).clip : own;
    return clip.frames[gfx::clipFrame(clip, landing ? kSuperFlash + moveTick : moveTick)];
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
    shield = 0;
}

void Fighter::slide() {
    // Shifting the magnitude keeps both directions exactly alike.
    const int sum = subX + vx;
    const int pixels = sum < 0 ? -(-sum >> kSubpixelBits) : sum >> kSubpixelBits;
    x += pixels;
    subX = vx == 0 ? 0 : sum - pixels * (1 << kSubpixelBits);
}

void Fighter::halt() {
    vx = subX = 0;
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
    const SpecialSpec& s = specialSpec(sp);
    if (s.cooldown > 0 && f.cooldown > 0) return false;
    switch (s.kind) {
        case SpecialKind::None:
            return false;
        case SpecialKind::Projectile:
            if (shots_[i].active) return false;
            f.start(s.pose);
            break;
        case SpecialKind::Drop:  // the cloud gathers over the opponent at once
            if (shots_[i].active) return false;
            f.start(s.pose);
            shots_[i] = {true, other.x, 0, 0, sp};
            break;
        case SpecialKind::Lunge:
            f.start(s.pose);
            f.lunge = s.lunge;
            break;
        case SpecialKind::Lash:
        case SpecialKind::Daze:
        case SpecialKind::Throw:
            f.start(s.pose);
            break;
        case SpecialKind::Teleport: {
            f.start(s.pose);
            f.hidden = kCapTicks;
            f.vanished = sp;
            // Reappear on the far side of the opponent, if there is room.
            // Near the edge, as far as the stage allows; the fighters are
            // pushed apart afterwards.
            const int side = other.x >= f.x ? 1 : -1;
            f.x = clampInt(other.x + side * kMinDistance, kStageLeft, kStageRight);
            if (f.x == other.x) f.x += f.x > kStageLeft ? -1 : 1;
            break;
        }
        case SpecialKind::Shield:
            f.start(Move::Block);
            f.shield = s.stun;
            break;
        case SpecialKind::Pact:  // health for the meter; never fatal
            if (f.health <= s.damage) return false;
            f.start(Move::Idle);
            f.health -= s.damage;
            f.meter = clampInt(f.meter + kMaxMeter / 2, 0, kMaxMeter);
            break;
        case SpecialKind::Ultimate:
            if (f.meter < kMaxMeter) return false;
            f.meter = 0;
            f.start(Move::Super);
            effectTicks_ = 0;
            superTicks_ = kSuperFlash;
            superBy_ = i;
            break;
    }
    // Standing strikes let a run fade out; everything else plants the feet.
    if (s.kind == SpecialKind::Lunge || (f.move != Move::Punch && f.move != Move::Kick)) f.halt();
    if (s.cooldown > 0) f.cooldown = s.cooldown;
    f.special = sp;
    ev.started[i] = sp;
    f.jumpBufferTicks = f.bufferTicks = f.specialBufferTicks = 0;
    return true;
}

void Fight::control(int i, const Intent& in, Events& ev) {
    Fighter& f = f_[i];
    if (f.knockedOut()) return f.halt();
    if (f.cooldown > 0) --f.cooldown;
    if (f.hidden > 0) --f.hidden;
    if (f.shield > 0) --f.shield;
    if (f.dazed > 0) --f.dazed;
    if (f.frozen > 0) {
        if (--f.frozen == 0) f.start(Move::Idle);
        return f.halt();
    }
    if (f.stun > 0) {
        --f.stun;
        return f.halt();
    }
    if (f.lunge > 0) {
        --f.lunge;
        f.x += f.facingRight ? kLungeSpeed : -kLungeSpeed;
    }

    // Keep the latest action edges briefly, including whether an attack was
    // low. A jump and an attack can wait together: the jump goes first.
    // Movement and defence still follow the buttons held this frame.
    const Moveset& moves = moveset(*f.art);
    if (in.ultimate && f.meter >= kMaxMeter) {
        f.bufferedSpecial = moves.ultimate;
        f.specialBufferTicks = kInputBuffer;
    } else if (in.special) {
        f.bufferedSpecial = in.crouch ? moves.lowSpecial : moves.special;
        f.specialBufferTicks = kInputBuffer;
    }
    if (in.punch || in.kick) {
        const bool low = in.crouch && f.jumpTick == 0;
        f.bufferedMove =
            in.punch ? (low ? Move::LowPunch : Move::Punch) : (low ? Move::LowKick : Move::Kick);
        f.bufferTicks = kInputBuffer;
    }
    if (in.jump && f.jumpTick == 0) {
        f.jumpBufferTicks = kInputBuffer;
        // The attack button came down a moment before: jump first after all.
        if ((f.move == Move::Punch || f.move == Move::Kick) && f.special == Special::None &&
            f.moveTick <= kJumpCancel && !f.attackDone) {
            if (f.bufferTicks == 0) f.bufferedMove = f.move;
            f.bufferTicks = kInputBuffer;
            f.start(Move::Idle);
        }
    }
    const Special queuedSpecial = f.specialBufferTicks > 0 ? f.bufferedSpecial : Special::None;
    if (f.specialBufferTicks > 0) --f.specialBufferTicks;
    const bool jumping = f.jumpBufferTicks > 0;
    if (jumping) --f.jumpBufferTicks;
    const Move queued = f.bufferTicks > 0 ? f.bufferedMove : Move::Idle;
    if (f.bufferTicks > 0) --f.bufferTicks;

    // Where the held direction pulls, and how fast this legend gets there.
    const bool steering = in.forward != in.back;
    const int dir = !steering ? 0 : (in.forward == f.facingRight ? 1 : -1);
    const GroundSpeed pace = groundSpeed(legendOf(*f.art).walk);
    const int runSpeed = dir * (in.forward ? pace.forward : pace.back);
    auto run = [&] {
        if (f.vx * dir < 0) f.halt();  // turning round answers at once
        f.vx = approach(f.vx, runSpeed, kAccelerate);
        f.slide();
    };
    if (in.running && steering && !in.crouch && (in.jump || in.punch || in.kick) &&
        f.jumpTick == 0 && !busy(f))
        f.vx = runSpeed;
    auto fade = [&](int step) {
        f.vx = approach(f.vx, 0, step);
        f.slide();
    };

    // Combos: an attack that hit can be cut short by a stronger one.
    if (f.connected && f.jumpTick == 0) {
        const int now = rank(f.move, f.special);
        if (queuedSpecial != Special::None && rank(f.move, queuedSpecial) > now &&
            startSpecial(i, queuedSpecial, ev))
            return;
        if (!jumping && isAttack(queued) && rank(queued, Special::None) > now) {
            f.start(queued);
            f.bufferTicks = 0;
            if (isLowAttack(queued)) f.halt();
            return fade(kAttackFade);
        }
    }

    if (f.jumpTick > 0) {
        // A strike does not end the flight: momentum lasts until the landing.
        if (f.move != Move::Jump && f.move != Move::Punch && f.move != Move::Kick) return f.halt();
        if (f.height() == 0) {
            if (steering) return run();  // takeoff and landing push off the ground
            return f.jumpTick > kJumpStart ? fade(kBrake) : f.slide();
        }
        // Limited steering: braking always works, but only up to a drift.
        if (steering && f.vx * dir < kAirSteerMax)
            f.vx = approach(f.vx, dir * kAirSteerMax, kAirSteer);
        f.slide();
        if (f.move == Move::Jump && isAttack(queued)) {
            f.start(queued == Move::Punch || queued == Move::LowPunch ? Move::Punch : Move::Kick);
            f.bufferTicks = 0;
        }
        return;
    }
    if (busy(f)) {
        // Strikes on the ground carry a run on for a moment; low ones,
        // rushes (which have their own speed) and everything else do not.
        if ((f.move == Move::Punch || f.move == Move::Kick) && f.lunge == 0)
            return fade(kAttackFade);
        return f.halt();
    }
    if (queuedSpecial != Special::None && startSpecial(i, queuedSpecial, ev))
        return fade(kAttackFade);
    Move next = Move::Idle;
    if (jumping) {
        next = Move::Jump;
        f.jumpBufferTicks = 0;
        f.jumpTick = 1;
        if (f.bufferTicks > 0) f.bufferTicks = kInputBuffer;  // it waits for the takeoff
    } else if (queued != Move::Idle) {
        next = queued;
        f.bufferTicks = 0;
    } else if (f.shield > 0 && !in.forward && !in.back) {
        // Down can still be held from the activation chord. Stay guarded until
        // the timer expires or the player deliberately starts another action.
        next = Move::Block;
    } else if (in.crouch ||
               (f.special == Special::Burrow && f.moveTick < 12 && !in.forward && !in.back)) {
        next = Move::Crouch;
    } else if (in.block) {
        next = Move::Block;
    } else if (steering) {
        next = in.forward ? Move::Walk : Move::Back;
    }
    if (next != f.move || isAttack(next) || next == Move::Jump) f.start(next);
    switch (next) {
        case Move::Walk:
        case Move::Back:
            return run();
        case Move::Jump:
            return steering ? run() : f.slide();
        case Move::Punch:
        case Move::Kick:
            return fade(kAttackFade);
        case Move::Idle:
            return fade(kBrake);
        default:
            return f.halt();
    }
}

HitResult Fight::checkAttack(Fighter& a, Fighter& t) {
    if (!isAttack(a.move) || a.attackDone || t.knockedOut()) return HitResult::None;
    const FighterMove& mv = a.art->move(a.move);
    if (gfx::clipFrame(mv.clip, a.moveTick) != mv.activeFrame) return HitResult::None;
    const SpecialSpec& sp = specialSpec(a.special);
    // Punches, kicks and rushes hit whatever they meet while the limb is
    // out; the fighters are too fast now for a single check to be fair.
    const HitResult result = meets(a, t, mv, sp);
    if (result != HitResult::None ||
        (sp.kind != SpecialKind::None && sp.kind != SpecialKind::Lunge))
        a.attackDone = true;
    return result;
}

HitResult Fight::meets(const Fighter& a, const Fighter& t, const FighterMove& mv,
                       const SpecialSpec& sp) const {
    if (sp.kind == SpecialKind::Projectile || sp.kind == SpecialKind::Drop)
        return HitResult::None;  // thrown, see moveShot
    int reach = artPx(*a.art, mv.reach);
    if (sp.kind == SpecialKind::Lash || sp.kind == SpecialKind::Daze ||
        sp.kind == SpecialKind::Throw)
        reach = sp.reach;
    if (sp.kind == SpecialKind::Lunge) reach += sp.reach;
    const int distance = a.facingRight ? t.x - a.x : a.x - t.x;
    if (distance < 0 || distance > reach) return HitResult::None;
    // Dazes and grabs cannot be blocked, but they only catch a grounded target.
    if (sp.kind == SpecialKind::Daze || sp.kind == SpecialKind::Throw)
        return t.height() > 0 || t.hidden > 0 ? HitResult::None : HitResult::Hit;
    const bool low = isLowAttack(a.move);
    const int above = t.height() - a.height();
    if (!sp.catchesJumpers) {  // the ice axe and the broom sweep upward: they catch jumpers
        // A strike from the air comes down on a standing opponent from any
        // height of the jump, but passes over a crouching one near the top.
        const int below = t.move == Move::Crouch ? 22 : kJumpPeak;
        if ((low && above > 5) || above > 22 || above < -below) return HitResult::None;
        if (t.move == Move::Crouch && a.move == Move::Punch) return HitResult::None;
    }
    if (t.shield > 0) return HitResult::Blocked;  // the shield turns it, high or low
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
    t.stun = ko ? 0 : (t.combo >= 3 ? kLateStun : kHitStun);
    t.frozen = ko ? 0 : frozen;
    t.lunge = 0;
    t.halt();
    t.jumpBufferTicks = t.bufferTicks = t.specialBufferTicks = 0;  // no stale moves afterwards
    (void)ev;
    return ko ? HitResult::KnockOut : HitResult::Hit;
}

void Fight::moveShot(int i, Events& ev) {
    Shot& s = shots_[i];
    if (!s.active) return;
    ++s.age;
    const SpecialSpec& sp = specialSpec(s.kind);
    Fighter& t = f_[1 - i];
    bool blocked = false;
    if (s.dir == 0) {  // hail: falls after a moment where the cloud is
        if (s.age < kDropDelay) return;
        s.active = false;
        const int dx = s.x - t.x;
        if (dx < -20 || dx > 20 || t.knockedOut() || t.hidden > 0) return;
        blocked = (t.move == Move::Block && t.frozen == 0) || t.shield > 0;
    } else {
        s.x += s.dir * sp.speed;
        if (s.x < kStageLeft - 18 || s.x > kStageRight + 18) {
            s.active = false;
            return;
        }
        const int dx = s.x - t.x;
        if (dx < -11 || dx > 11 || t.knockedOut()) return;
        const bool low = sp.height < 20;
        // Low shots are jumped; the others ducked (or jumped, below the head).
        if (low && t.height() > 8) return;
        if (!low && (t.move == Move::Crouch || (sp.height < 56 && t.height() > 22))) return;
        s.active = false;
        blocked = t.shield > 0 || (t.frozen == 0 && (low ? t.move == Move::Crouch
                                                       : t.move == Move::Block));
    }
    const int damage = legendOf(*f_[i].art).damageFor(sp.damage);
    const HitResult r = strike(i, blocked ? 0 : damage, blocked, ev);
    if (r == HitResult::Hit) applyEffect(i, s.kind, s.dir == 0 ? 0 : s.dir);
    if (blocked && t.health > 2) t.health -= 2;  // chip damage
    ev.toFighter[1 - i] = r;
    ev.landed[1 - i] = s.kind;
}

void Fight::applyEffect(int i, Special sp, int dir) {
    const SpecialSpec& s = specialSpec(sp);
    Fighter& t = f_[1 - i];
    if (s.freeze) t.frozen = s.freeze;
    if (s.stun) {
        t.stun = s.stun;
        t.dazed = s.stun;
    }
    if (s.push) t.x = clampInt(t.x + dir * s.push, kStageLeft, kStageRight);
    if (s.kind == SpecialKind::Throw) {  // over the shoulder: lands on the other side
        const Fighter& a = f_[i];
        t.x = clampInt(a.x - dir * kMinDistance, kStageLeft, kStageRight);
        t.stun += 10;
    }
}

void Fight::resolveUltimate(Events& ev) {
    const int i = superBy_;
    Fighter& a = f_[i];
    Fighter& t = f_[1 - i];
    const SpecialSpec& s = specialSpec(a.special);
    // Resume the normal recovery and keep the impact fixed at contact.
    a.move = s.pose;
    a.moveTick = 0;
    a.attackDone = true;  // The ultimate itself deals the hit.
    effectX_ = t.x;
    effectDir_ = a.facingRight ? 1 : -1;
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
        r = strike(i, legendOf(*a.art).damageFor(s.damage), false, ev);
        if (r == HitResult::Hit) applyEffect(i, a.special, a.facingRight ? 1 : -1);
    }
    a.health = clampInt(a.health + s.heal, 0, kMaxHealth);
    a.meter = 0;
    ev.toFighter[1 - i] = r;
    ev.landed[1 - i] = effect_;
}

Fight::Events Fight::update(const Intent& p0, const Intent& p1) {
    Events ev;
    if (effectTicks_ > 0) --effectTicks_;
    if (superTicks_ > 0) {  // Only the casting animation advances.
        ++f_[superBy_].moveTick;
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
    for (Fighter& f : f_) {
        const int x = clampInt(f.x, kStageLeft, kStageRight);
        if (x != f.x) f.subX = 0;
        f.x = x;
    }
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
        // Shots leave the hand on the throwing frame.
        const Fighter& f = f_[i];
        if (specialSpec(f.special).kind == SpecialKind::Projectile && f.attackDone && !thrown)
            shots_[i] = {true, f.x + (f.facingRight ? 18 : -18), f.facingRight ? 1 : -1, 0,
                         f.special};
    }
    const int incoming[2] = {damage(f_[1].move), damage(f_[0].move)};
    for (int i = 0; i < 2; ++i) {
        const int attacker = 1 - i;
        if (result[i] == HitResult::None) continue;
        Fighter& t = f_[i];
        Fighter& a = f_[attacker];
        const SpecialSpec& sp = specialSpec(by[i]);
        int dmg = by[i] != Special::None ? sp.damage : incoming[i];
        dmg = legendOf(*a.art).damageFor(dmg);
        if (a.hidden > 0) dmg += 3;  // a strike out of nowhere
        const bool shielded = result[i] == HitResult::Blocked && t.shield > 0;
        ev.toFighter[i] = strike(attacker, dmg, result[i] == HitResult::Blocked, ev);
        ev.landed[i] = by[i];
        if (ev.toFighter[i] == HitResult::Hit && by[i] != Special::None)
            applyEffect(attacker, by[i], a.facingRight ? 1 : -1);
        if (shielded) {  // the shield throws the attacker back, reeling
            a.start(Move::Hit);
            a.halt();
            a.stun = 18;
            a.x = clampInt(a.x - (a.facingRight ? 10 : -10), kStageLeft, kStageRight);
        }
        a.hidden = 0;
    }
    // Shots: two in the air shatter each other.
    if (shots_[0].active && shots_[1].active && shots_[0].dir != 0 && shots_[1].dir != 0) {
        const int gap = shots_[0].x - shots_[1].x;
        if (gap > -10 && gap < 10) shots_[0].active = shots_[1].active = false;
    }
    for (int i = 0; i < 2; ++i) moveShot(i, ev);
    return ev;
}

void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY) {
    const bool burrowing = f.hidden > 0 && f.vanished == Special::Burrow;
    const int elapsed = kCapTicks - f.hidden;
    if (burrowing && elapsed >= 12) return;
    if (!burrowing && f.hidden > 0 && elapsed >= 10 && (f.hidden & 6) != 0) return;
    const FighterArt& art = *f.art;
    const gfx::AnimFrame& fr = f.frame();
    const int left = f.facingRight ? art.anchor - fr.dx : art.width - 1 - art.anchor + fr.dx;
    // Placed so the feet's centre and the soles stay put whatever the frame.
    // Crop from the soles as the Tatzelwurm dives below the stage.
    const int sink = burrowing ? art.height * elapsed / 12 : 0;
    canvas.drawIndexedScaled(fr.pixels, art.width, art.height - sink, art.width,
                             art.palettes[f.costume & 1], f.x - artPx(art, left),
                             groundY - f.height() + artPx(art, fr.dy) - artPx(art, art.height - sink),
                             art.scale, 4, !f.facingRight);
}

namespace {

const gfx::Color kIce = gfx::hex(0xA8E8F0);
const gfx::Color kIceDeep = gfx::hex(0x4A9CC8);
const gfx::Color kGlow = gfx::hex(0xF06A4A);

using Colors = SpecialLook;

Colors colors(Look look) {
    switch (look) {
        case Look::Ice: return {kIce, kIceDeep};
        case Look::Silk: return {gfx::hex(0xF4D6E8), kGlow};
        case Look::Glow: return {kGlow, gfx::hex(0xFFC27A)};
        case Look::Steel: return {gfx::hex(0xE4E8F0), gfx::hex(0x7A8494)};
        case Look::Chain: return {gfx::hex(0xA8A8B0), gfx::hex(0x4A4A54)};
        case Look::Wood: return {gfx::hex(0xA8784A), gfx::hex(0x5A3A24)};
        case Look::Hail: return {gfx::hex(0xF0F4FF), gfx::hex(0x5A5A78)};
        case Look::Storm: return {gfx::hex(0xFFF07A), gfx::hex(0x3A3458)};
        case Look::Snow: return {gfx::hex(0xFFFFFF), gfx::hex(0xA8C0D8)};
        case Look::Silver: return {gfx::hex(0xF4F8FC), gfx::hex(0x8890A0)};
        case Look::Gold: return {gfx::hex(0xFFE08A), gfx::hex(0xB88A28)};
        case Look::Sound: return {gfx::hex(0xFFE299), gfx::hex(0xD65063)};
        case Look::Fire: return {gfx::hex(0xFFB03A), gfx::hex(0xD83A28)};
        case Look::Earth: return {gfx::hex(0xA88866), gfx::hex(0x5A4434)};
        case Look::Cream: return {gfx::hex(0xFFF8E8), gfx::hex(0xF0C060)};
        case Look::Flash: return {gfx::hex(0xFFFFFF), gfx::hex(0xFFF0AA)};
        case Look::Smoke: return {gfx::hex(0xD8D0C8), gfx::hex(0x8A8078)};
    }
    return {kIce, kIceDeep};
}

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

SpecialLook specialLook(Special s) { return colors(specialSpec(s).look); }

void drawShot(gfx::Canvas& canvas, const Shot& s, std::uint32_t tick) {
    const SpecialSpec& sp = specialSpec(s.kind);
    const Colors c = colors(sp.look);
    if (s.dir == 0) {  // a dark cloud, then the hail
        const int y = 44;
        canvas.fillRoundRect({s.x - 22, y, 44, 12}, 4, c.edge);
        canvas.fillRoundRect({s.x - 14, y - 5, 26, 9}, 4, c.edge);
        if (s.age > kDropDelay - 10) {
            const int fall = (s.age - (kDropDelay - 10)) * 13;
            for (int k = 0; k < 5; ++k)
                canvas.fillRect({s.x - 18 + k * 9, y + 14 + fall + ((k * 7) & 15), 2, 3}, c.main);
        }
        return;
    }
    const int y = kGroundY - sp.height;
    switch (sp.look) {
        case Look::Ice: {
            const int x = s.x;
            const gfx::Color outline = gfx::hex(0x244760);
            const gfx::Color light = gfx::hex(0xE8FBFF);
            const int shimmer = static_cast<int>((tick >> 2) & 1);
            canvas.hline(s.dir > 0 ? x - 24 : x + 12, y - 2 + shimmer, 13, c.edge);
            canvas.hline(s.dir > 0 ? x - 20 : x + 10, y + 3, 11, c.main);
            canvas.fillRoundRect({x - 10, y - 7, 21, 15}, 6, outline);
            canvas.fillRoundRect({x - 9, y - 6, 19, 13}, 5, c.edge);
            canvas.fillRoundRect({x - 8, y - 5, 16, 10}, 4, c.main);
            canvas.hline(x - 4, y - 4, 8, light);
            canvas.hline(x - 6, y - 3, 5, light);
            canvas.hline(x + 1, y + 3, 5, light);
            break;
        }
        case Look::Snow:
            canvas.fillRoundRect({s.x - 6, y - 6, 13, 13}, 5, c.main);
            canvas.hline(s.x - 3, y + 6, 8, c.edge);
            break;
        case Look::Silver:
            canvas.hline(s.x - 10, y, 18, c.edge);
            diamond(canvas, s.x + s.dir * 9, y, 2, c.main, c.edge);
            canvas.hline(s.dir > 0 ? s.x - 12 : s.x + 8, y - 1, 4, c.main);
            break;
        case Look::Cream:
            canvas.fillRoundRect({s.x - 4, y - 3, 9, 6}, 2, c.main);
            canvas.hline(s.x - s.dir * 10, y + ((tick >> 2) & 1), 5, c.edge);
            break;
        default:
            diamond(canvas, s.x, y, 4, c.main, c.edge);
            canvas.hline(s.x - s.dir * 12, y, 7, c.main);
            break;
    }
}

namespace {

// Midpoint circles keep the wavefront continuous even at small radii.
void ring(gfx::Canvas& canvas, int x, int y, int radius, gfx::Color color) {
    int a = radius;
    int error = 1 - radius;
    for (int b = 0; b <= a; ++b) {
        for (int sx : {-1, 1}) {
            for (int sy : {-1, 1}) {
                canvas.fillRect({x + sx * a, y + sy * b, 2, 2}, color);
                canvas.fillRect({x + sx * b, y + sy * a, 2, 2}, color);
            }
        }
        if (error >= 0) error -= 2 * --a;
        error += 2 * b + 3;
    }
}

// Local coordinates are measured forward from the fighter and up from the floor.
void drawWeapon(gfx::Canvas& canvas, const Fighter& f, const SpecialSpec& spec) {
    const int dir = f.facingRight ? 1 : -1;
    const int age = static_cast<int>(f.moveTick);
    const int floor = kGroundY - f.height();
    const auto x = [&](int d) { return f.x + dir * d; };
    const auto paint = [&](int from, int height, int width, int thick, gfx::Color color) {
        canvas.fillRect({x(dir > 0 ? from : from + width - 1), floor - height, width, thick},
                        color);
    };
    const auto ivory = gfx::hex(0xFFF9DC), dark = gfx::hex(0x37283B);
    const auto gold = gfx::hex(0xECB44E), wood = gfx::hex(0x814828);
    const auto c = colors(spec.look);
    if (spec.kind == SpecialKind::Lunge && age < 14) {
        if (f.special == Special::Axe && age >= 4) {
            // The head swings from the raised hand through a rising cut.
            const int swing = clampInt(age - 7, 0, 5);
            const int hand = age < 9 ? 15 : 43;
            const int h = age < 9 ? 88 : 56;
            for (int i = 0; i < 24; ++i) {
                const int y = h + i * (5 - swing) / 6;
                paint(hand + i, y, 2, 4, dark);
                paint(hand + i, y - 1, 2, 2, wood);
            }
            const int tip = h + 23 * (5 - swing) / 6;
            for (int i = -8; i <= 9; ++i) {
                const int curve = i * i / 16;
                paint(hand + 21 - curve, tip + i, 6, 1, c.edge);
                paint(hand + 24 - curve, tip + i, 3, 1, c.main);
            }
        } else if (f.special == Special::BroomDive && age >= 4) {
            for (int i = -30; i < 42; ++i) {
                paint(i, 27 + i / 4, 2, 4, dark);
                paint(i, 26 + i / 4, 2, 2, wood);
            }
            for (int i = 0; i < 19; ++i) {
                const int w = 2 + i / 3;
                paint(-26 - i, 21 + w - i / 4, 1, 2 * w, i % 4 ? gold : wood);
            }
        } else if (f.special == Special::BirchRod && age >= 8 && age < 13) {
            for (int i = 0; i < 27; ++i) {
                paint(36 + i, 32 - i / 2, 1, 3, wood);
                if (i > 19)
                    for (int j : {-1, 1}) paint(36 + i, 32 - i / 2 + j * (i - 19) / 3, 1, 2, gold);
            }
        } else if (f.special == Special::BeardRam) {
            for (int i = 0; i < 3; ++i) paint(-34 - age % 5, 38 + i * 7, 8 + i * 3, 1, ivory);
        }
    }
    if (spec.kind != SpecialKind::Lash || !f.attackDone) return;
    if (f.special == Special::Trunk ? age >= 13 : age >= 9) return;
    const int end = spec.reach;
    const int retract = clampInt(age - (f.special == Special::Trunk ? 10 : 6), 0, 3);
    const int reach = end - (end - 26) * retract / 6;
    switch (f.special) {
        case Special::ChainWhip:
            for (int i = 20; i < reach; i += 5) {
                const int h = 56 - ((i / 5 + age) % 4 - 2) * retract;
                frame(canvas, x(i) - 3, floor - h, 7, 5, dark);
                frame(canvas, x(i) - 2, floor - h + 1, 5, 3, c.main);
            }
            diamond(canvas, x(reach), floor - 55, 4, c.edge, c.main);
            break;
        case Special::Sabre:
            paint(22, 58, 11, 4, wood);
            paint(31, 64, 3, 15, gold);
            for (int i = 33; i < reach; ++i) {
                const int h = 58 + (i - 33) * (i - 33) / 100 - retract;
                paint(i, h, 1, 4, c.edge);
                paint(i, h, 1, 2, ivory);
            }
            break;
        case Special::Thread:
            for (int i = 42; i < reach; ++i) {
                const int phase = (i + age * 3) % 20;
                const int h = 45 + (phase < 10 ? phase : 20 - phase) / 3;
                paint(i, h, 1, 2, c.main);
                if (phase == 0) diamond(canvas, x(i), floor - h, 2, ivory, c.edge);
            }
            break;
        case Special::Trunk:
            paint(33, 36, reach - 33, 13, dark);
            paint(33, 35, reach - 33, 10, wood);
            paint(36, 33, reach - 38, 2, c.main);
            canvas.fillCircle({x(reach - 4) - 6, floor - 36}, 13, gold);
            ring(canvas, x(reach - 4), floor - 30, 3, wood);
            break;
        case Special::Poles:
            for (int i = 20; i < reach; ++i) {
                paint(i, 57 - (i - 20) / 5, 1, 3, dark);
                paint(i, 57 - (i - 20) / 5, 1, 1, ivory);
            }
            paint(reach - 5, 52, 2, 10, gold);
            break;
        case Special::FireBreath:
            for (int i = 17; i < reach; ++i) {
                const int r = 2 + (i - 17) / 8 + ((i + age * 4) / 5) % 4;
                const int h = 52 - (i - 17) / 7;
                paint(i, h + r, 1, 2 * r, c.edge);
                paint(i, h + r / 2, 1, r, c.main);
                if (i < reach - 8) paint(i, h + 1, 1, 3, ivory);
            }
            break;
        default:
            break;
    }
}

void drawGlacier(gfx::Canvas& canvas, int x, int targetX, int age) {
    if (age < 11) return;
    const int direction = targetX >= x ? 1 : -1;
    const int origin = x + direction * 8;
    const int spread = clampInt((age - 11) * 4, 0, 46);
    const int advance = clampInt(age - 29, 0, 16);
    const int tip = origin + (targetX - origin) * advance / 16;
    const int left = (tip < origin ? tip : origin) - spread;
    const int right = (tip > origin ? tip : origin) + spread;
    const auto frost = gfx::hex(0xF1FFFF);
    canvas.fillRoundRect({left, kGroundY, right - left + 1, 6}, 3, kIceDeep);
    canvas.hline(left, kGroundY, right - left + 1, frost);
    for (int i = left + 3; i < right; i += 9) canvas.hline(i, kGroundY + 2, 5, kIce);
    // Ice shards scatter as the fighter descends.
    for (int side : {-1, 1}) {
        const int rim = origin + side * spread;
        diamond(canvas, rim, kGroundY - 2, 4, kIce, frost);
        for (int i = 0; i < 6; ++i) {
            const int t = age - 29 - i;
            if (t < 0) continue;
            const int px = origin + side * (i * 5 + t * (1 + i % 3));
            const int py = kGroundY - t * (19 + (i * 7 % 11) - t) / 2;
            diamond(canvas, px, py, 2 + i % 3, kIceDeep, frost);
        }
    }
    if (advance > 0) {
        for (int i = 0; i < 4; ++i) {
            const int px = tip - direction * i * 8;
            const int h = 6 + (3 - i) * advance / 2;
            for (int j = 0; j < h; ++j) {
                const int w = (h - j) / 5;
                const int cx = px + direction * j / 4;
                canvas.hline(cx - w, kGroundY - j, w * 2 + 1, kIceDeep);
                canvas.hline(cx - w, kGroundY - j, w + 1, frost);
            }
        }
    }
}

void drawCast(gfx::Canvas& canvas, const Fight& fight) {
    const Fighter& caster = fight.fighter(fight.superBy());
    const Fighter& target = fight.fighter(1 - fight.superBy());
    const Colors c = colors(specialSpec(caster.special).look);
    const int age = kSuperFlash - fight.superFlash();
    const int dir = caster.facingRight ? 1 : -1;
    const int x = caster.x;
    const int y = kGroundY - 44;
    const gfx::Color white = gfx::hex(0xFFFAEF);
    if (caster.special == Special::Blizzard) {
        drawGlacier(canvas, x, target.x, age);
        return;
    }
    if (age < 36) {
        // Gather sparks from the floor, then lift the core over the caster.
        const int lift = clampInt(age - 15, 0, 9);
        const int coreY = y + 13 - 9 * lift;
        const int coreX = x + dir * (15 - lift);
        for (int i = 0; i < 12; ++i) {
            const int phase = (age + i * 7) % 18;
            const int offset = (i % 2 ? -1 : 1) * (18 - phase) * (2 + i % 3);
            const int sparkY = coreY + (kGroundY - coreY) * (18 - phase) / 18;
            canvas.vline(coreX + offset, sparkY - 6, 6, c.edge);
            diamond(canvas, coreX + offset, sparkY - 6, 2, c.main, white);
        }
        const int radius = 3 + age / 3;
        ring(canvas, coreX, coreY, radius + 3 + (age % 6), c.main);
        canvas.fillCircle({coreX - radius, coreY - radius}, radius * 2, c.edge);
        diamond(canvas, coreX, coreY, radius - 1, c.main, white);
        return;
    }
    // Trace the release towards the opponent, including airborne targets.
    for (int i = 0; i < 6; ++i) {
        const int progress = clampInt(age - 36 - i, 0, 9);
        const int start = x + dir * 29;
        const int px = start + (target.x - start) * progress / 9;
        const int py = y - target.height() * progress / 9;
        diamond(canvas, px, py, 12 - i * 2, c.main, i == 0 ? white : c.edge);
    }
}

}  // namespace

void drawImpact(gfx::Canvas& canvas, Special special, int ticksLeft, int x, int dir) {
    const Colors c = colors(specialSpec(special).look);
    const int age = kEffectTicks - ticksLeft;
    const int y = kGroundY - 44;
    const gfx::Color white = gfx::hex(0xFFFAEF);
    if (age < 10) ring(canvas, x, y, 4 + age * 4, white);
    switch (special) {
        case Special::Blizzard:
        case Special::Firestorm: {
            // A fan of staggered ice spires or flame tongues, spreading outwards.
            for (int i = -4; i <= 4; ++i) {
                const int distance = i < 0 ? -i : i;
                const int t = age - distance * 4;
                if (t < 0 || t >= 33) continue;
                const int h = clampInt(t * (33 - t) / 3 - distance * 7, 0, 94);
                for (int j = 0; j < h; j += 2) {
                    const int w = 1 + (h - j) / 10;
                    const int curl = special == Special::Firestorm ? ((j + age) % 16 - 8) / 2 : 0;
                    const int px = x + i * 12 + i * j / 12 + curl;
                    canvas.fillRect({px - w, kGroundY - j - 1, 2 * w + 1, 2}, c.edge);
                    canvas.fillRect({px - w + 1, kGroundY - j - 1, w + 1, 2}, c.main);
                    if (w > 2) canvas.vline(px - w + 2, kGroundY - j - 1, 2, white);
                }
            }
            break;
        }
        case Special::BellDin:
            for (int i = 0; i < 4; ++i) {
                const int t = age - 8 * i;
                if (t >= 0 && t < 26) ring(canvas, x, y, 3 + t * 3, i % 2 ? c.edge : c.main);
            }
            break;
        case Special::Selfie: {
            const int radius = 30 + clampInt(14 - age, 0, 14);
            if (age < 5) canvas.tint({canvas.origin().x, 32, 256, 160}, white, 210 - age * 40);
            if (age < 40) frame(canvas, x - radius, y - radius, 2 * radius, 2 * radius, white);
            diamond(canvas, x + radius, y - radius, 2 + (age % 8), c.edge, white);
            break;
        }
        case Special::Storm:
            for (int i = 0; i < 4; ++i) {
                const int t = age - 11 * i;
                if (t < 0 || t >= 13) continue;
                constexpr int bends[] = {0, -13, 6, -3, 15, -6, 8, 0};
                const int offset = 30 - 20 * i;
                int last = x + offset;
                for (int j = 0; j < 70 && j < (t + 1) * 18; ++j) {
                    const int segment = j / 10;
                    const int bend = bends[segment] * (10 - j % 10) + bends[segment + 1] * (j % 10);
                    const int px = x + offset * (70 - j) / 70 + (i % 2 ? -bend : bend) / 10;
                    const int left = px < last ? px : last;
                    const int width = px + last - 2 * left + 2;
                    canvas.fillRect({left - 2, 32 + j * 2, width + 4, 3}, c.edge);
                    canvas.fillRect({left, 32 + j * 2, width, 2}, t < 6 ? white : c.main);
                    last = px;
                }
            }
            break;
        case Special::Avalanche:
        case Special::Rockfall:
            for (int i = 0; i < 12; ++i) {
                const int t = age - i * 2;
                if (t < 0 || t > 27) continue;
                const int px = x + (i * 31 % 96) - 48 + dir * (t - 14);
                const int py = t < 16 ? 46 + t * t / 2 : 170 - (t - 16) * (27 - t) / 2;
                const int r = 6 + i % 7;
                const int round = special == Special::Avalanche ? 7 : 3;
                canvas.fillRoundRect({px - r, py - r, 2 * r, 2 * r}, round, c.edge);
                canvas.fillRoundRect({px - r + 1, py - r + 1, r + 3, r}, round / 2, c.main);
            }
            break;
        case Special::Charge:
        case Special::Volley:
            for (int i = 0; i < 8; ++i) {
                const int t = age - i * 4;
                if (t < 0 || t > 21) continue;
                const int px = x + dir * (t - 8) * 9;
                const int py = kGroundY - 15 - (i * 31 % 69);
                canvas.fillRect({px - (dir > 0 ? 42 : 0), py, 42, 2}, c.edge);
                if (special == Special::Charge) {
                    diamond(canvas, px, py, 7, c.main, white);
                    canvas.vline(px, py - 11, 22, white);
                } else {
                    canvas.fillCircle({px - dir * 12 - 5, py - 4}, 4 + t / 2, c.main);
                    canvas.hline(px - 5, py, 11, white);
                }
            }
            break;
        case Special::Alpenglow:
        case Special::DevilDance:
            for (int i = 0; i < 14; ++i) {
                const int t = age - i;
                if (t < 0 || t >= 36) continue;
                const int phase = (t + i * 7) % 32;
                const int wave = phase < 16 ? phase - 8 : 24 - phase;
                const int px = x + wave * (3 + i % 4);
                const int py = kGroundY - t * 3;
                if (special == Special::Alpenglow) {
                    canvas.fillCircle({px - 4, py - 3}, 7, c.main);
                    canvas.fillCircle({px, py - 5}, 5, c.edge);
                    canvas.fillRect({px, py, 2, 2}, white);
                } else {
                    diamond(canvas, px, py, 6, c.edge, c.main);
                    canvas.vline(px, py - 10, 12, c.main);
                }
            }
            break;
        default: break;
    }
}

void drawEffects(gfx::Canvas& canvas, const Fight& fight, std::uint32_t tick) {
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = fight.fighter(i);
        const int top = kGroundY - f.height() - artPx(*f.art, f.art->height) + 10;
        const int head = kGroundY - f.height() - artPx(*f.art, 54);
        const int dir = f.facingRight ? 1 : -1;
        // Frozen: an ice block around the fighter.
        if (f.frozen > 0) {
            const int w = artPx(*f.art, 35);
            const int x = f.x - w / 2;
            frame(canvas, x, top, w, kGroundY - top, kIce);
            frame(canvas, x + 2, top + 2, w - 4, kGroundY - top - 4, kIceDeep);
            for (int k = 0; k < 4; ++k) canvas.hline(x + 5 + k * 10, top + 6 + k * 16, 8, kIce);
        }
        // Dazed: notes or stars circling over the head.
        if (f.dazed > 0) {
            const gfx::Color c = gfx::hex(0xFFE299);
            for (int k = 0; k < 3; ++k) {
                const int phase = static_cast<int>((tick >> 2) + static_cast<unsigned>(k) * 3) & 7;
                const int x = f.x - 12 + ((phase < 4 ? phase : 8 - phase) * 6);
                diamond(canvas, x, head - 6 + (k & 1) * 4, 2, c, gfx::hex(0xD65063));
            }
        }
        if (f.special == Special::Arrow && f.moveTick < 7) {
            // Bow and string meet at both tips. The string snaps forward on release.
            const int grip = f.x + dir * (f.attackDone ? 45 : 17);
            for (int j = -17; j <= 17; ++j) {
                const int y = kGroundY - 57 + j;
                const int bend = j * j / 33;
                const int pull = f.attackDone ? 0 : (17 - (j < 0 ? -j : j)) / 2;
                canvas.hline(grip - dir * bend, y, 2, gfx::hex(0xE2B85A));
                canvas.hline(grip - dir * (8 + pull), y, 1, gfx::hex(0xF5F7FF));
            }
        }
        // The Fanes shield in front.
        if (f.shield > 0) {
            const Colors c = colors(Look::Gold);
            const int x = f.x + dir * 22;
            canvas.fillRoundRect({x - 4, kGroundY - 70, 9, 44}, 3, c.edge);
            canvas.fillRoundRect({x - 2, kGroundY - 68, 5, 40}, 2, c.main);
            diamond(canvas, x, kGroundY - 48, 6, c.edge, c.main);
            diamond(canvas, x, kGroundY - 48, 3, gfx::hex(0xCA5044), gfx::hex(0xFFF9DC));
        }
        // Burrowed: a mound of earth moves under the stage.
        if (f.hidden > 0 && f.vanished == Special::Burrow) {
            const Colors c = colors(Look::Earth);
            canvas.fillRoundRect({f.x - 14, kGroundY - 6, 29, 8}, 3, c.edge);
            canvas.fillRoundRect({f.x - 9, kGroundY - 9, 19, 6}, 3, c.main);
        }
        const SpecialSpec& sp = specialSpec(f.special);
        if (sp.kind == SpecialKind::Lash || sp.kind == SpecialKind::Lunge)
            drawWeapon(canvas, f, sp);
        // Dazes: rings of sound around the fighter.
        if (sp.kind == SpecialKind::Daze && f.moveTick < 20) {
            const Colors c = colors(sp.look);
            const int r = 10 + static_cast<int>(f.moveTick) * 4;
            for (int j = -17; j <= 17; ++j) {
                const int px = f.x + dir * (r + 8 - j * j / 32);
                canvas.hline(px, head + 17 + j, 2, c.main);
                if (j >= -12 && j <= 12) canvas.hline(px - dir * 7, head + 17 + j, 2, c.edge);
            }
        }
        // The devil's pact: flames around Huisele.
        if (sp.kind == SpecialKind::Pact && f.moveTick < 30) {
            const Colors c = colors(Look::Fire);
            for (int k = 0; k < 6; ++k) {
                const int fx = f.x - 22 + k * 9;
                const int h = 8 + static_cast<int>((tick + static_cast<unsigned>(k) * 5) & 7);
                canvas.fillRect({fx, kGroundY - h, 3, h}, (k & 1) ? c.main : c.edge);
            }
        }
        // Shots in flight, clouds overhead.
        const Shot& s = fight.shot(i);
        if (s.active) drawShot(canvas, s, tick);
    }
    if (fight.superFlash() > 0) drawCast(canvas, fight);
    if (fight.effectTicks() > 0) 
        drawImpact(canvas, fight.effect(), fight.effectTicks(), fight.effectX(),
                   fight.effectDir());
}

}  // namespace raafn
