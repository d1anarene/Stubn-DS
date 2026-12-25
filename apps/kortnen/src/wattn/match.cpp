#include "wattn/match.hpp"

namespace kortnen::wattn {

namespace {

void dealScripted(Game& game, const MatchSetup& setup, std::size_t hand) {
    if (hand >= setup.deals.size()) return;
    game.setNextDeal(setup.deals[hand], hand < setup.peeks.size() ? &setup.peeks[hand] : nullptr);
}

}  // namespace

bool applyEntry(Game& game, const LogEntry& e, const MatchSetup& setup) {
    if (e.seat == LogEntry::kNextHand) {
        if (game.phase() != Phase::HandOver) return false;
        const auto hand = static_cast<std::size_t>(game.handsPlayed());
        // A replica cannot deal a hand it has no private message for.
        if (game.perspective() >= 0 && hand >= setup.deals.size()) return false;
        dealScripted(game, setup, hand);
        game.startHand();
        return true;
    }
    if (game.perspective() >= 0) return game.applyAsReplica(e.seat, e.action, e.hidden, e.trickWinner);
    return game.apply(e.seat, e.action);
}

Match::Match(const MatchSetup& setup)
    : setup_(setup),
      game_(setup.rules, setup.seed, setup.firstDealer) {
    game_.setPerspective(setup_.perspective);
    dealScripted(game_, setup_, 0);
    game_.startHand();
    recordDeal();
    log_.reserve(512);
}

void Match::recordDeal() {
    Deal d{};
    HandPeeks p{};
    for (int s = 0; s < kSeats; ++s) {
        const auto cards = game_.hand(s).cards();
        for (std::size_t i = 0; i < cards.size() && i < kHandSize; ++i) d[static_cast<std::size_t>(s)][i] = cards[i];
        const auto seen = game_.knownOut(s);
        p.count[static_cast<std::size_t>(s)] = static_cast<std::uint8_t>(seen.size());
        for (std::size_t i = 0; i < seen.size() && i < 2; ++i) p.cards[static_cast<std::size_t>(s)][i] = seen[i];
    }
    dealt_.push_back(d);
    dealtPeeks_.push_back(p);
}

bool Match::push(LogEntry e) {
    const int tricksBefore = game_.trickNumber();
    const int handsBefore = game_.handsPlayed();
    if (!applyEntry(game_, e, setup_)) return false;
    if (e.seat == LogEntry::kNextHand) {
        recordDeal();
    } else if (e.action.kind == Action::Kind::Play &&
               (game_.trickNumber() > tricksBefore || game_.handsPlayed() > handsBefore)) {
        e.trickWinner = static_cast<std::int8_t>(game_.lastTrick().winner);  // replicas may need it
    }
    log_.push_back(e);
    return true;
}

std::uint64_t Match::cpuSeed(std::uint64_t matchSeed, std::size_t logIndex, int seat) {
    return (matchSeed ^ 0x9E3779B97F4A7C15ull) * (logIndex + 1) * 31 + static_cast<std::uint64_t>(seat);
}

void Match::addDeal(const Deal& deal, const HandPeeks& peeks) {
    setup_.deals.push_back(deal);
    setup_.peeks.push_back(peeks);
}

void Match::revealContract(int hand, Rank schlag, Suit trump) {
    int current = 0;
    for (LogEntry& e : log_) {
        if (e.seat == LogEntry::kNextHand) {
            ++current;
            continue;
        }
        if (current != hand || !e.hidden) continue;
        if (e.action.kind == Action::Kind::AnnounceSchlag) e.action = Action::schlag(schlag);
        if (e.action.kind == Action::Kind::AnnounceTrump) e.action = Action::trump(trump);
        e.hidden = false;
    }
}

bool Match::submit(int seat, const Action& action) {
    // Older saves and redacted logs may contain only a value. Live calls
    // must always identify a particular card in the announcer's hand.
    if ((action.kind == Action::Kind::AnnounceSchlag || action.kind == Action::Kind::AnnounceTrump) &&
        !action.hasCard) return false;
    return push({static_cast<std::int8_t>(seat), action});
}

bool Match::nextHand() { return push({LogEntry::kNextHand, Action::accept()}); }

bool Match::appendFromHost(const LogEntry& e) {
    if (!applyEntry(game_, e, setup_)) return false;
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
        CpuPlayer cpu(cpuSeed(setup_.seed, log_.size(), seat), setup_.difficulty);
        if (!submit(seat, cpu.decide(game_.view(seat)))) return;
    }
}

}  // namespace kortnen::wattn
