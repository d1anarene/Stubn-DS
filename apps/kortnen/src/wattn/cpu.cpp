#include "wattn/cpu.hpp"

namespace kortnen::wattn {

Action CpuPlayer::decide(const PlayerView& v) {
    switch (v.phase) {
        case Phase::AnnounceSchlag:
            return adviseSchlag(v).action;
        case Phase::AnnounceTrump:
            return adviseTrump(v).action;
        case Phase::RaisePending: {
            Advice a = adviseAnswer(v);
            // Sometimes hold anyway with a little strength, as people do.
            if (a.action.kind == Action::Kind::Fold && a.count > 0 && rng_.below(3) == 0) return Action::accept();
            return a.action;
        }
        case Phase::Play: {
            Advice r = adviseRaise(v);
            if (r.action.kind == Action::Kind::Raise) return r.action;
            // Occasionally bluff with a decent hand.
            const int have = v.tricksWon[static_cast<std::size_t>(teamOf(v.seat))];
            if (v.canRaise && have + r.count >= kTricksToWin - 1 && rng_.below(5) == 0) return Action::raise();
            return advisePlay(v).action;
        }
        default:
            return Action::accept();  // not reached: no decision outside a hand
    }
}

}  // namespace kortnen::wattn
