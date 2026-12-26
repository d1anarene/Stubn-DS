#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

namespace kortnen::wattn {

/// Who controls a seat, from the point of view of the authority (local game
/// or network host).
enum class SeatKind : std::uint8_t { Human, Cpu };

/// One step of a match. `seat == kNextHand` means "deal the next hand".
struct LogEntry {
    static constexpr std::int8_t kNextHand = -1;
    std::int8_t seat;
    Action action;
    /// Replicas only: an announcement whose value this console may not know
    /// yet (Blindwatten); `action` then holds a placeholder.
    bool hidden = false;
    /// Replicas only: who took the trick this play completes (needed while
    /// the contract is hidden), or -1.
    std::int8_t trickWinner = -1;
    // Private to a replica, attached only to the second call.
    std::optional<Card> shownCard{};
    /// Replicas only: our new cards, on the entry that grants better cards.
    std::optional<HandCards> newCards{};
};

struct MatchSetup;

/// Applies a log entry to a game, dealing the setup's scripted deals for new
/// hands. Returns false if it is not legal.
bool applyEntry(Game& game, const LogEntry& entry, const MatchSetup& setup);

/// Everything needed to reproduce a match from scratch on any console.
struct MatchSetup {
    Rules rules{};
    std::uint64_t seed = 1;
    int firstDealer = 3;
    std::array<SeatKind, kSeats> seats{SeatKind::Human, SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu};
    /// Scripted deals for the first hands (tutorial); later hands are shuffled.
    /// Network replicas get every hand's deal here (own cards only).
    std::vector<Deal> deals;
    /// Peeks for the scripted deals (replicas), parallel to `deals`.
    std::vector<HandPeeks> peeks;
    /// Network replica: the seat this console plays; -1 for the authority.
    int perspective = -1;
    Difficulty difficulty = Difficulty::Normal;
};

/// A match as a growing log of actions on top of a deterministic Game.
///
/// The authority (singleplayer game or network host) validates actions with
/// submit() and lets CPU seats act with runCpus(). Replicas (network clients)
/// only append entries received from the host with appendFromHost(). Since the
/// Game is deterministic, every console that applies the same log sees the
/// same match.
class Match {
public:
    explicit Match(const MatchSetup& setup);

    const MatchSetup& setup() const { return setup_; }
    const Game& game() const { return game_; }
    const std::vector<LogEntry>& log() const { return log_; }

    /// Validates and applies an action for `seat`. Returns false if illegal.
    bool submit(int seat, const Action& action);
    /// Deals the next hand. Only valid once the current hand is over.
    bool nextHand();
    /// Replica only: applies an entry from the authority's log.
    bool appendFromHost(const LogEntry& entry);
    /// Replica only: the authority's private message for the next hand to
    /// be dealt (our cards and peeks).
    void addDeal(const Deal& deal, const HandPeeks& peeks);
    /// Number of hands whose deal is known (replicas) or played so far.
    int dealsKnown() const { return static_cast<int>(setup_.deals.size()); }

    /// Authority only: the cards and peeks of every seat as dealt in `hand`.
    const Deal& dealt(int hand) const { return dealt_[static_cast<std::size_t>(hand)]; }
    const HandPeeks& dealtPeeks(int hand) const { return dealtPeeks_[static_cast<std::size_t>(hand)]; }
    /// Authority only: the announcers' new hands in `hand`, if they got better cards.
    const std::optional<Deal>& betterDeal(int hand) const { return better_[static_cast<std::size_t>(hand)]; }
    int handsDealt() const { return static_cast<int>(dealt_.size()); }

    /// Seed of the CPU decision at log position `logIndex` (deterministic, so
    /// every console can check a CPU's moves after the match).
    static std::uint64_t cpuSeed(std::uint64_t matchSeed, std::size_t logIndex, int seat);

    /// Authority only: lets CPU seats act until a human must decide.
    void runCpus();
    /// Authority only: e.g. a CPU takes over for a disconnected player.
    void setSeatKind(int seat, SeatKind kind) { setup_.seats[static_cast<std::size_t>(seat)] = kind; }

private:
    void recordDeal();
    bool push(LogEntry e);

    MatchSetup setup_;
    Game game_;
    std::vector<LogEntry> log_;
    std::vector<Deal> dealt_;
    std::vector<HandPeeks> dealtPeeks_;
    std::vector<std::optional<Deal>> better_;
};

}  // namespace kortnen::wattn
