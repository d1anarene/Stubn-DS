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
};

struct MatchSetup;

/// Applies a log entry to a game (dealing scripted `deals` for new hands).
/// Returns false if it is not legal.
bool applyEntry(Game& game, const LogEntry& entry, const std::vector<Deal>& deals = {});

/// Everything needed to reproduce a match from scratch on any console.
struct MatchSetup {
    Rules rules{};
    std::uint64_t seed = 1;
    int firstDealer = 3;
    std::array<SeatKind, kSeats> seats{SeatKind::Human, SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu};
    /// Scripted deals for the first hands (tutorial); later hands are shuffled.
    std::vector<Deal> deals;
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

    /// Authority only: lets CPU seats act until a human must decide.
    void runCpus();
    /// Authority only: e.g. a CPU takes over for a disconnected player.
    void setSeatKind(int seat, SeatKind kind) { setup_.seats[static_cast<std::size_t>(seat)] = kind; }

private:
    MatchSetup setup_;
    Game game_;
    std::vector<LogEntry> log_;
    std::array<CpuPlayer, kSeats> cpus_;
};

}  // namespace kortnen::wattn
