#include "wattn/match.hpp"

namespace kortnen::wattn {

bool applyEntry(Game& game, const LogEntry& e, const std::vector<Deal>& deals) {
    if (e.seat == LogEntry::kNextHand) {
        if (game.phase() != Phase::HandOver) return false;
        const auto hand = static_cast<std::size_t>(game.handsPlayed());
        if (hand < deals.size()) game.setNextDeal(deals[hand]);
        game.startHand();
        return true;
    }
    return game.apply(e.seat, e.action);
}

Match::Match(const MatchSetup& setup)
    : setup_(setup),
      game_(setup.rules, setup.seed, setup.firstDealer) {
    if (!setup_.deals.empty()) game_.setNextDeal(setup_.deals[0]);
    game_.startHand();
    log_.reserve(512);
}

bool Match::submit(int seat, const Action& action) {
    LogEntry e{static_cast<std::int8_t>(seat), action};
    if (!applyEntry(game_, e, setup_.deals)) return false;
    log_.push_back(e);
    return true;
}

bool Match::nextHand() {
    LogEntry e{LogEntry::kNextHand, Action::accept()};
    if (!applyEntry(game_, e, setup_.deals)) return false;
    log_.push_back(e);
    return true;
}

bool Match::appendFromHost(const LogEntry& e) {
    if (!applyEntry(game_, e, setup_.deals)) return false;
    log_.push_back(e);
    return true;
}

void Match::runCpus() {
    for (int guard = 0; guard < 64; ++guard) {
        const Phase p = game_.phase();
        if (p == Phase::HandOver || p == Phase::MatchOver) return;
        const int seat = game_.currentSeat();
        if (setup_.seats[static_cast<std::size_t>(seat)] != SeatKind::Cpu) return;
        // Each decision's randomness depends only on the seed and the
        // position in the log, so a restored save plays on identically.
        const std::uint64_t mix = (setup_.seed ^ 0x9E3779B97F4A7C15ull) * (log_.size() + 1) * 31 +
                                  static_cast<std::uint64_t>(seat);
        CpuPlayer cpu(mix, setup_.difficulty);
        if (!submit(seat, cpu.decide(game_.view(seat)))) return;
    }
}

}  // namespace kortnen::wattn
