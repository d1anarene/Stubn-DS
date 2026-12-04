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
    const int gap = cpu.x - player.x;
    const unsigned beat = choice_++ % 7;
    // Decisions use visible poses and spacing at intervals. Movement and
    // defence persist to the next decision; attacks are single press edges.
    held_ = {};
    Intent press;
    thinkIn_ = 10;
    if (gap > cpu.art->move(Move::Kick).reach * kArtScale - 4) {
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
    return press.punch || press.kick || press.jump ? press : held_;
}

}  // namespace raafn
