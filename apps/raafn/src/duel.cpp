#include "duel.hpp"

namespace raafn {

void Duel::nextRound() {
    remaining = kRoundTicks;
    roundOver = false;
    winner = -1;
    held_ = {};
    thinkIn_ = 10;
    reeling_ = false;
}

void Duel::judge(int health0, int health1) {
    if (roundOver) return;
    if (--remaining > 0 && health0 > 0 && health1 > 0) return;
    roundOver = true;
    if (health0 != health1) {
        winner = health0 > health1 ? 0 : 1;
        ++wins[winner];
    }
}

Intent Duel::opponent(const Fight& fight) {
    const Fighter& player = fight.fighter(0);
    const Fighter& cpu = fight.fighter(1);
    // A blow interrupts whatever was planned, after a moment to react.
    if (cpu.stun > 0 && !reeling_ && thinkIn_ > 6) thinkIn_ = 6;
    reeling_ = cpu.stun > 0;
    if (--thinkIn_ > 0) return held_;
    const int gap = cpu.x > player.x ? cpu.x - player.x : player.x - cpu.x;
    const unsigned beat = choice_++ % 7;
    // Decisions use visible poses and spacing at intervals. Movement and
    // defence persist to the next decision; attacks are single press edges.
    held_ = {};
    Intent press;
    thinkIn_ = 10;
    const Moveset& moves = moveset(*cpu.art);
    // A shot on its way: duck under it (or jump a low one); walk out from
    // under a hail cloud.
    const Shot& shot = fight.shot(0);
    if (shot.active && beat != 0) {
        const SpecialSpec& sp = specialSpec(shot.kind);
        const int d = shot.x > cpu.x ? shot.x - cpu.x : cpu.x - shot.x;
        if (shot.dir == 0 && d < 30) {
            held_.back = true;
            thinkIn_ = 8;
            return held_;
        }
        if (shot.dir != 0 && (shot.dir > 0) == (cpu.x > shot.x) && d < 90) {
            if (sp.height < 20) {
                press.jump = true;
                thinkIn_ = 20;
                return press;
            }
            held_.crouch = true;
            thinkIn_ = 6;
            return held_;
        }
    }
    // Hit: often come out of it with the guard up, high or low as the blows came.
    if (cpu.stun > 0 && cpu.dazed == 0 && (beat & 1) != 0) {
        (isLowAttack(player.move) ? held_.crouch : held_.block) = true;
        thinkIn_ = cpu.stun + 10;
        return held_;
    }
    const int kickReach = artPx(*cpu.art, cpu.art->move(Move::Kick).reach);
    if (cpu.meter >= kMaxMeter && !player.knockedOut() && (beat == 1 || beat == 6)) {
        press.ultimate = true;
        thinkIn_ = kSuperFlash + 20;
        return press;
    }
    // Specials when they can land from here (only what a player sees: spacing).
    auto fits = [&](Special sp) {
        const SpecialSpec& s = specialSpec(sp);
        switch (s.kind) {
            case SpecialKind::Projectile:
            case SpecialKind::Drop:
                return gap > kickReach + 22 && !fight.shot(1).active && cpu.cooldown == 0;
            case SpecialKind::Lash:
                return gap > kickReach - 16 && gap < s.reach - 4 && cpu.cooldown == 0;
            case SpecialKind::Daze:
                return gap < s.reach - 8 && player.height() == 0 && cpu.cooldown == 0;
            case SpecialKind::Throw:
                return gap < s.reach - 4 && player.height() == 0 && cpu.cooldown == 0;
            case SpecialKind::Lunge:
                return gap <= kickReach + 20;
            case SpecialKind::Teleport:
                return beat == 4 && cpu.cooldown == 0;
            case SpecialKind::Shield:
                return isAttack(player.move) && player.moveTick < 3 && cpu.cooldown == 0;
            case SpecialKind::Pact:
                return cpu.health > 40 && cpu.meter < kMaxMeter / 2 && gap > 100 &&
                       cpu.cooldown == 0;
            default:
                return false;
        }
    };
    if ((beat & 1) == 0 || beat == 3) {
        if (fits(moves.special)) {
            press.special = true;
        } else if (beat != 0 && fits(moves.lowSpecial)) {
            press.special = press.crouch = true;
        }
        if (press.special) {
            thinkIn_ = 26;
            return press;
        }
    }
    // In the air: strike once the opponent comes into reach.
    if (cpu.height() > 0) {
        thinkIn_ = 2;
        press.kick = cpu.move == Move::Jump && gap < kickReach + 24;
        return press;
    }
    // Someone comes flying in: guard, or let them fall short.
    if (player.height() > 0 && gap < kickReach + 60 && beat != 0) {
        if (beat == 4)
            held_.back = true;
        else
            held_.block = true;
        thinkIn_ = 6;
        return held_;
    }
    // Someone runs in: a kick takes a moment, so start it before they arrive;
    // or wait for them behind the guard.
    if (player.move == Move::Walk && gap > kickReach - 12 && gap < kickReach + 32 &&
        (beat == 2 || beat == 3 || beat == 5)) {
        if (beat == 3) {
            held_.block = true;
            thinkIn_ = 12;
            return held_;
        }
        press.kick = true;
        thinkIn_ = static_cast<int>(clipLength(cpu.art->move(Move::Kick).clip)) + 2;
        return press;
    }
    if (gap > kickReach - 4) {
        held_.forward = true;
        // Runs cover 45 pixels in ten frames: look again sooner up close.
        if (gap < kickReach + 45) thinkIn_ = 5;
        if (beat == 5 && gap > 100 && gap < 150) {  // a running jump
            press = held_;
            press.jump = true;
            thinkIn_ = 5;
            return press;
        }
    } else if (isAttack(player.move) && player.moveTick >= 3 && beat != 0) {
        if (isLowAttack(player.move)) {
            if (beat == 3)
                press.jump = true;
            else
                held_.crouch = true;
        } else {
            held_.block = true;
        }
    } else if (beat == 4) {
        held_.back = true;
        thinkIn_ = 7;
    } else {
        const bool low = player.move == Move::Block || beat == 2;
        const Move jab = low ? Move::LowPunch : Move::Punch;
        press.crouch = low;
        press.kick = player.move == Move::Crouch ||
                     gap > artPx(*cpu.art, cpu.art->move(jab).reach) || beat == 5;
        press.punch = !press.kick;
        const Move move = press.kick ? (low ? Move::LowKick : Move::Kick) : jab;
        thinkIn_ = static_cast<int>(clipLength(cpu.art->move(move).clip)) + 8;
    }
    return press.punch || press.kick || press.jump || press.special ? press : held_;
}

}  // namespace raafn
