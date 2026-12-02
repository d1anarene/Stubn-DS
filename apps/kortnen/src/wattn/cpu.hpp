#pragma once

#include "cards/rng.hpp"
#include "wattn/rules.hpp"

namespace kortnen::wattn {

/// Heuristic CPU player. It decides from a PlayerView only — exactly what a
/// human in that seat could know — so it can never cheat.
class CpuPlayer {
public:
    explicit CpuPlayer(std::uint64_t seed) : rng_(seed) {}

    /// Chooses an action for `view.seat`, which must be the seat to act.
    Action decide(const PlayerView& view);

    // Exposed for tests.
    static Rank chooseSchlag(const PlayerView& view);
    static Suit chooseTrump(const PlayerView& view);

private:
    Action choosePlay(const PlayerView& view);
    Action answerRaise(const PlayerView& view);
    bool wantsRaise(const PlayerView& view);

    Rng rng_;
};

/// Cards this seat cannot see: not in its hand, not played, not on the table.
CardSet unseenCards(const PlayerView& view);

/// True if no unseen card could beat `card` when it is led.
bool isSureWinner(Card card, const Contract& c, const PlayerView& view);

}  // namespace kortnen::wattn
