#pragma once

#include "cards/rng.hpp"
#include "wattn/advisor.hpp"
#include "wattn/rules.hpp"

namespace kortnen::wattn {

/// How well CPU players play.
enum class Difficulty : std::uint8_t {
    Easy,    ///< Often plays a random legal card, never raises.
    Normal,  ///< Plays the Advisor's choice with human-like bluffs.
    Hard,    ///< Plays the Advisor's choice consistently, raises more aggressively.
};

/// Heuristic CPU player. It decides from a PlayerView only — exactly what a
/// human in that seat could know — so it can never cheat. Its decisions are
/// the Advisor's recommendations plus a little human-like variety.
class CpuPlayer {
public:
    explicit CpuPlayer(std::uint64_t seed, Difficulty difficulty = Difficulty::Normal)
        : rng_(seed), difficulty_(difficulty) {}

    /// Chooses an action for `view.seat`, which must be the seat to act.
    Action decide(const PlayerView& view);

    static Rank chooseSchlag(const PlayerView& view) { return adviseSchlag(view).action.rank; }
    static Suit chooseTrump(const PlayerView& view) { return adviseTrump(view).action.suit; }

private:
    Action randomLegal(const PlayerView& view);

    Rng rng_;
    Difficulty difficulty_;
};

}  // namespace kortnen::wattn
