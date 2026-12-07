#include "duel.hpp"

namespace raafn {

void Duel::nextRound() {
    remaining = kRoundTicks;
    roundOver = false;
    winner = -1;
    held_ = {};
    thinkIn_ = 10;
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
    if (--thinkIn_ > 0) return held_;
    const Fighter& player = fight.fighter(0);
    const Fighter& cpu = fight.fighter(1);
    const int gap = cpu.x > player.x ? cpu.x - player.x : player.x - cpu.x;
    const unsigned beat = choice_++ % 7;
    // Decisions use visible poses and spacing at intervals. Movement and
    // defence persist to the next decision; attacks are single press edges.
    held_ = {};
    Intent press;
    thinkIn_ = 10;
    const Moveset& moves = moveset(*cpu.art);
    // An icicle on its way: duck under it.
    const Shot& shot = fight.shot(0);
    if (shot.active && (shot.dir > 0) == (cpu.x > shot.x)) {
        const int d = shot.x > cpu.x ? shot.x - cpu.x : cpu.x - shot.x;
        if (d < 90 && beat != 0) {
            held_.crouch = true;
            thinkIn_ = 6;
            return held_;
        }
    }
    const int kickReach = cpu.art->move(Move::Kick).reach * kArtScale;
    if (cpu.meter >= kMaxMeter && !player.knockedOut() && (beat == 1 || beat == 6)) {
        press.ultimate = true;
        thinkIn_ = kSuperFlash + 20;
        return press;
    }
    if (gap > kickReach + 30 && (beat & 1) == 0) {
        // Out of reach: the legend's ranged special.
        if (moves.special == Special::Shard && !fight.shot(1).active) {
            press.special = true;
        } else if (moves.special == Special::Thread && gap < 112) {
            press.special = true;
        } else if (moves.lowSpecial == Special::Cap && beat == 4) {
            press.special = press.crouch = true;
        }
        if (press.special) {
            thinkIn_ = 26;
            return press;
        }
    }
    if (gap <= kickReach && beat == 6 && cpu.cooldown == 0) {
        press.special = press.crouch = true;  // ice axe / cap up close
        thinkIn_ = 30;
        return press;
    }
    if (gap > kickReach - 4) {
        held_.forward = true;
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
        press.kick =
            player.move == Move::Crouch || gap > cpu.art->move(jab).reach * kArtScale || beat == 5;
        press.punch = !press.kick;
        const Move move = press.kick ? (low ? Move::LowKick : Move::Kick) : jab;
        thinkIn_ = static_cast<int>(clipLength(cpu.art->move(move).clip)) + 8;
    }
    return press.punch || press.kick || press.jump || press.special ? press : held_;
}

}  // namespace raafn
