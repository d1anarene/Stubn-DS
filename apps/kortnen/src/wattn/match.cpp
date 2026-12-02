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
      game_(setup.rules, setup.seed, setup.firstDealer),
      cpus_{CpuPlayer(setup.seed * 31 + 1, setup.difficulty), CpuPlayer(setup.seed * 31 + 2, setup.difficulty),
            CpuPlayer(setup.seed * 31 + 3, setup.difficulty), CpuPlayer(setup.seed * 31 + 4, setup.difficulty)} {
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
        if (!submit(seat, cpus_[static_cast<std::size_t>(seat)].decide(game_.view(seat)))) return;
    }
}

}  // namespace kortnen::wattn
