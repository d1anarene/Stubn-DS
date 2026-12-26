#include <cstdio>

#include "test.hpp"
#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

using namespace kortnen;
using namespace kortnen::wattn;

namespace {

struct RandomPlayer {
    Rng rng;
    Action decide(const Game& g, int seat) {
        switch (g.phase()) {
            case Phase::AnnounceSchlag: return Action::schlag(static_cast<Rank>(rng.below(9)));
            case Phase::AnnounceTrump: return Action::trump(static_cast<Suit>(rng.below(4)));
            case Phase::RequestPending:
            case Phase::RaisePending: return rng.below(2) ? Action::accept() : Action::fold();
            default: break;
        }
        CardSet legal = g.legalPlays(seat);
        std::vector<Card> o;
        for (Card c : g.hand(seat).cards())
            if (legal.contains(c)) o.push_back(c);
        return Action::play(o[rng.below(static_cast<std::uint32_t>(o.size()))]);
    }
};

// Plays one match; seats of `cpuTeam` use CpuPlayer, the others random play.
// Returns the winning team. Fails the test on any illegal CPU action.
int playMatch(std::uint64_t seed, int cpuTeam, bool allCpu = false) {
    Game g(Rules{}, seed, static_cast<int>(seed % 4));
    CpuPlayer cpus[4] = {CpuPlayer(seed + 1), CpuPlayer(seed + 2), CpuPlayer(seed + 3), CpuPlayer(seed + 4)};
    RandomPlayer random{Rng(seed + 99)};
    for (int guard = 0; guard < 20000 && g.phase() != Phase::MatchOver; ++guard) {
        if (g.phase() == Phase::HandOver) {
            g.startHand();
            continue;
        }
        const int seat = g.currentSeat();
        if (allCpu || teamOf(seat) == cpuTeam) {
            Action a = cpus[seat].decide(g.view(seat));
            bool ok = g.apply(seat, a);
            if (!ok) std::printf("  illegal CPU action kind=%d seed=%llu\n", static_cast<int>(a.kind),
                                 static_cast<unsigned long long>(seed));
            CHECK(ok);
            if (!ok) return -1;
        } else {
            CHECK(g.apply(seat, random.decide(g, seat)));
        }
    }
    CHECK(g.phase() == Phase::MatchOver);
    return g.matchWinner();
}

}  // namespace

TEST(cpu_only_makes_legal_moves) {
    for (std::uint64_t seed = 1; seed <= 200; ++seed) playMatch(seed, 0, true);
}

TEST(cpu_team_beats_random_team) {
    int wins = 0;
    constexpr int kMatches = 200;
    for (std::uint64_t seed = 1; seed <= kMatches; ++seed) {
        int cpuTeam = static_cast<int>(seed % 2);
        if (playMatch(seed, cpuTeam) == cpuTeam) ++wins;
    }
    std::printf("  CPU team won %d/%d matches against random play\n", wins, kMatches);
    CHECK(wins >= kMatches * 3 / 4);
}

TEST(schlag_choice_prefers_weli) {
    for (std::uint64_t seed = 1; seed < 2000; ++seed) {
        Game h(Rules{}, seed, 0);
        h.startHand();
        if (!h.hand(1).contains(Card::weli())) continue;
        CHECK(CpuPlayer::chooseSchlag(h.view(1)) == Rank::Six);
        return;
    }
    CHECK(false);
}

TEST(trump_choice_makes_held_schlag_the_rechter) {
    // Dealer holding exactly one card of the Schlag rank and nothing else of
    // value should make that card the Rechter by calling its suit.
    for (std::uint64_t seed = 1; seed < 5000; ++seed) {
        Game g(Rules{}, seed, 0);
        g.startHand();
        const Rank schlag = Rank::Koenig;
        std::optional<Suit> suit;
        int kings = 0;
        bool otherHigh = false;
        int perSuit[4] = {};
        for (Card c : g.hand(0).cards()) {
            if (c.rank == schlag) {
                suit = c.suit;
                ++kings;
            } else {
                ++perSuit[static_cast<int>(c.suit)];
                if (c.rank >= Rank::Ten || c.isWeli()) otherHigh = true;
            }
        }
        bool clustered = false;
        for (int n : perSuit) clustered = clustered || n >= 2;
        if (kings != 1 || otherHigh || clustered) continue;
        g.apply(1, Action::schlag(schlag));
        CHECK(CpuPlayer::chooseTrump(g.view(0)) == *suit);
        return;
    }
    CHECK(false);
}

TEST(cpu_requests_happen_and_stay_rare) {
    // Weak hands ask, the others just announce; both answers occur.
    int hands = 0, better = 0, swap = 0, agreed = 0;
    for (std::uint64_t seed = 1; seed <= 1000; ++seed) {
        Game g(Rules{}, seed, 0);
        g.startHand();
        CpuPlayer cpu(seed);
        ++hands;
        while (g.phase() != Phase::Play) {
            const int seat = g.currentSeat();
            const Action a = cpu.decide(g.view(seat));
            better += a.kind == Action::Kind::AskBetter;
            swap += a.kind == Action::Kind::AskSwap;
            agreed += a.kind == Action::Kind::Accept;
            CHECK(g.apply(seat, a));
        }
    }
    std::printf("  %d hands: %d x better cards, %d x swap, %d agreed\n", hands, better, swap, agreed);
    CHECK(better > 20 && swap > 20 && agreed > 20);
    CHECK(better + swap < hands * 3 / 4);
}

TEST(cpu_does_not_expect_the_cards_it_laid_away) {
    int seen = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        Game g(Rules{}, seed, 0);
        g.startHand();
        const Hand old = g.hand(1);
        CHECK(g.apply(1, Action::askBetter()));
        CHECK(g.apply(0, Action::accept()));
        const CardSet unseen = unseenCards(g.view(1));
        for (Card c : old.cards()) CHECK(!unseen.contains(c));
        // Nobody else learns what was laid away.
        const CardSet partner = unseenCards(g.view(3));
        for (Card c : old.cards()) seen += partner.contains(c);
    }
    CHECK_EQ(seen, 100);
}

TEST(sure_winner_detection) {
    Game g(Rules{}, 21, 0);
    g.startHand();
    g.apply(1, Action::schlag(Rank::Ober));
    g.apply(0, Action::trump(Suit::Laab));
    Contract c = *g.contract();
    PlayerView v = g.view(1);
    for (Card card : v.hand) {
        if (card == *guaterOf(c, Rules{})) CHECK(isSureWinner(card, c, v));
    }
    CardSet unseen = unseenCards(v);
    // The Rechter is only beaten by the Guater.
    CHECK_EQ(isSureWinner(rechterOf(c), c, v), !unseen.contains(*guaterOf(c, Rules{})));
    // Unseen cards never include the own hand.
    for (Card card : v.hand) CHECK(!unseen.contains(card));
    CHECK_EQ(unseen.size(), 33 - 5);
}

TEST_MAIN()
