#include "wattn/cpu.hpp"

#include <array>

namespace kortnen::wattn {

Action CpuPlayer::randomLegal(const PlayerView& v) {
    std::array<Card, kHandSize> options{};
    std::uint32_t n = 0;
    for (Card c : v.hand)
        if (v.legal.contains(c)) options[n++] = c;
    return Action::play(options[rng_.below(n)]);
}

Action CpuPlayer::decide(const PlayerView& v) {
    switch (v.phase) {
        case Phase::AnnounceSchlag:
        case Phase::AnnounceTrump:
            // An easy opponent just calls something.
            if (difficulty_ != Difficulty::Easy)
                if (auto ask = adviseRequest(v)) return ask->action;
            return v.phase == Phase::AnnounceSchlag ? adviseSchlag(v).action : adviseTrump(v).action;
        case Phase::RequestPending:
            return adviseRequestAnswer(v).action;
        case Phase::RaisePending: {
            Advice a = adviseAnswer(v);
            if (difficulty_ == Difficulty::Easy) return rng_.below(2) ? Action::accept() : Action::fold();
            // Sometimes hold anyway with a little strength, as people do.
            if (difficulty_ == Difficulty::Normal && a.action.kind == Action::Kind::Fold && a.count > 0 &&
                rng_.below(3) == 0)
                return Action::accept();
            return a.action;
        }
        case Phase::Play: {
            if (difficulty_ == Difficulty::Easy) {
                if (rng_.below(10) < 4) return randomLegal(v);
                return advisePlay(v).action;
            }
            Advice r = adviseRaise(v);
            if (r.action.kind == Action::Kind::Raise) return r.action;
            const int have = v.tricksWon[static_cast<std::size_t>(teamOf(v.seat))];
            if (v.canRaise && have + r.count >= kTricksToWin - 1) {
                // Normal bluffs now and then; Hard presses its advantage.
                if (difficulty_ == Difficulty::Hard && have >= 1) return Action::raise();
                if (difficulty_ == Difficulty::Normal && rng_.below(5) == 0) return Action::raise();
            }
            return advisePlay(v).action;
        }
        default:
            return Action::accept();  // not reached: no decision outside a hand
    }
}

}  // namespace kortnen::wattn
