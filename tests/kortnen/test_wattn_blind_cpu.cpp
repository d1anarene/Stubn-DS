#include <cstdio>

#include "test.hpp"
#include "wattn/cpu.hpp"
#include "wattn/match.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using cards::Rank;
using cards::Suit;

namespace {

Rules blindRules() {
    Rules r;
    r.blind = true;
    return r;
}

// Plays a match: team 0 at `a`, team 1 at `b` difficulty. Returns the winner.
int duel(std::uint64_t seed, Difficulty a, Difficulty b, const Rules& rules = {}) {
    Game g(rules, seed, static_cast<int>(seed % 4));
    CpuPlayer cpus[4] = {CpuPlayer(seed + 1, a), CpuPlayer(seed + 2, b), CpuPlayer(seed + 3, a), CpuPlayer(seed + 4, b)};
    for (int guard = 0; guard < 20000 && g.phase() != Phase::MatchOver; ++guard) {
        if (g.phase() == Phase::HandOver) {
            g.startHand();
            continue;
        }
        const int seat = g.currentSeat();
        const Action act = cpus[seat].decide(g.view(seat));
        const bool ok = g.apply(seat, act);
        if (!ok) std::printf("  illegal action kind %d seed %llu\n", static_cast<int>(act.kind), static_cast<unsigned long long>(seed));
        CHECK(ok);
        if (!ok) return -1;
    }
    CHECK(g.phase() == Phase::MatchOver);
    return g.matchWinner();
}

}  // namespace

TEST(blind_only_announcers_know_the_contract) {
    Game g(blindRules(), 3, 0);
    g.startHand();
    CHECK(g.apply(1, Action::schlag(Rank::Ober)));
    CHECK(g.apply(0, Action::trump(Suit::Herz)));
    for (int s = 0; s < kSeats; ++s) {
        const PlayerView v = g.view(s);
        const bool announcer = s == 0 || s == 1;
        CHECK_EQ(g.knowsContract(s), announcer);
        CHECK_EQ(v.schlag.has_value(), announcer);
        CHECK_EQ(v.trump.has_value(), announcer);
        CHECK(v.announced);
    }
    // In open Watten everybody knows.
    Game open(Rules{}, 3, 0);
    open.startHand();
    open.apply(1, Action::schlag(Rank::Ober));
    open.apply(0, Action::trump(Suit::Herz));
    for (int s = 0; s < kSeats; ++s) CHECK(open.view(s).trump.has_value());
}

TEST(blind_only_announcers_must_answer_trumps) {
    Game g(blindRules(), 3, 0);
    g.startHand();
    CHECK(g.mustAnswerTrump(0) && g.mustAnswerTrump(1));
    CHECK(!g.mustAnswerTrump(2) && !g.mustAnswerTrump(3));
}

TEST(every_difficulty_plays_legally_open_and_blind) {
    for (Difficulty a : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard}) {
        for (std::uint64_t seed = 1; seed <= 40; ++seed) {
            duel(seed, a, a);
            duel(seed, a, Difficulty::Normal, blindRules());
        }
    }
}

TEST(harder_cpus_beat_easier_ones) {
    int hardWins = 0, normalWins = 0;
    constexpr int kMatches = 150;
    for (std::uint64_t seed = 1; seed <= kMatches; ++seed) {
        if (duel(seed, Difficulty::Hard, Difficulty::Easy) == 0) ++hardWins;
        if (duel(seed * 3, Difficulty::Normal, Difficulty::Easy) == 0) ++normalWins;
    }
    std::printf("  Hard beat Easy %d/%d, Normal beat Easy %d/%d\n", hardWins, kMatches, normalWins, kMatches);
    CHECK(hardWins > kMatches * 6 / 10);
    CHECK(normalWins > kMatches * 6 / 10);
}

TEST_MAIN()
