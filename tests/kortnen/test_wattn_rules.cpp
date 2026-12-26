#include <array>
#include <vector>

#include "cards/card.hpp"
#include "cards/rng.hpp"
#include "test.hpp"
#include "wattn/rules.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using cards::Card;
using cards::Rank;
using cards::Suit;

namespace {

const Rules kDefault{};

int winner(std::initializer_list<Card> cards, Contract c, const Rules& r = kDefault) {
    std::vector<Card> v(cards);
    return trickWinner(v, c, r);
}

Card C(Suit s, Rank r) { return {s, r}; }

// Plays a whole game with seeded random legal actions; checks invariants.
void playRandomGame(std::uint64_t seed, const Rules& rules) {
    Game g(rules, seed, static_cast<int>(seed % 4));
    Rng choice(seed * 7 + 1);
    int guard = 0;
    while (g.phase() != Phase::MatchOver && ++guard < 10000) {
        if (g.phase() == Phase::HandOver) {
            g.startHand();
            int total = 0;
            for (int s = 0; s < kSeats; ++s) total += g.hand(s).size();
            CHECK_EQ(total, 20);
            continue;
        }
        const int seat = g.currentSeat();
        switch (g.phase()) {
            case Phase::AnnounceSchlag:
                CHECK_EQ(seat, g.vorhand());
                CHECK(g.apply(seat, Action::schlag(static_cast<Rank>(choice.below(9)))));
                break;
            case Phase::AnnounceTrump:
                CHECK_EQ(seat, g.dealer());
                CHECK(g.apply(seat, Action::trump(static_cast<Suit>(choice.below(4)))));
                break;
            case Phase::RaisePending:
                CHECK(g.apply(seat, choice.below(4) == 0 ? Action::fold() : Action::accept()));
                break;
            case Phase::Play: {
                if (g.canRaise(seat) && choice.below(10) == 0) {
                    CHECK(g.apply(seat, Action::raise()));
                    break;
                }
                CardSet legal = g.legalPlays(seat);
                CHECK(!legal.empty());
                std::vector<Card> options;
                for (Card c : g.hand(seat).cards())
                    if (legal.contains(c)) options.push_back(c);
                // Every hand card outside the legal set must be rejected.
                for (Card c : g.hand(seat).cards())
                    if (!legal.contains(c)) CHECK(!g.apply(seat, Action::play(c)));
                Card pick = options[choice.below(static_cast<std::uint32_t>(options.size()))];
                CHECK(g.apply(seat, Action::play(pick)));
                break;
            }
            default:
                break;
        }
        CHECK(g.tricksWon()[0] <= 3 && g.tricksWon()[1] <= 3);
    }
    CHECK(g.phase() == Phase::MatchOver);
    int w = g.matchWinner();
    CHECK(w == 0 || w == 1);
    CHECK(g.scores()[static_cast<std::size_t>(w)] >= rules.targetScore);
    CHECK(g.scores()[static_cast<std::size_t>(1 - w)] < rules.targetScore);
}

}  // namespace

TEST(deck_has_33_unique_cards_including_weli) {
    auto deck = cards::wattenDeck();
    CardSet set;
    for (Card c : deck) set.insert(c);
    CHECK_EQ(set.size(), 33);
    CHECK(set.contains(Card::weli()));
    for (int i = 0; i < 33; ++i) CHECK_EQ(Card::fromIndex(i).index(), i);
}

TEST(rng_is_deterministic_and_shuffle_is_permutation) {
    Rng a(42), b(42);
    for (int i = 0; i < 100; ++i) CHECK_EQ(a.next(), b.next());
    auto deck = cards::wattenDeck();
    Rng r(7);
    r.shuffle(std::span<Card>(deck));
    CardSet set;
    for (Card c : deck) set.insert(c);
    CHECK_EQ(set.size(), 33);
    for (int i = 0; i < 1000; ++i) CHECK(r.below(5) < 5);
}

TEST(guater_is_trump_one_rank_above_schlag) {
    CHECK(*guaterOf({Rank::Unter, Suit::Herz}, Rules{}) == C(Suit::Herz, Rank::Ober));
    CHECK(*guaterOf({Rank::Ass, Suit::Laab}, Rules{}) == C(Suit::Laab, Rank::Seven));
    CHECK(*guaterOf({Rank::Ten, Suit::Oachl}, Rules{}) == C(Suit::Oachl, Rank::Unter));
    CHECK(!guaterOf({Rank::Six, Suit::Herz}, Rules{}).has_value());
}

TEST(rechter_is_schlag_in_trump_or_weli) {
    CHECK(rechterOf({Rank::Koenig, Suit::Schelln}) == C(Suit::Schelln, Rank::Koenig));
    CHECK(rechterOf({Rank::Six, Suit::Herz}) == Card::weli());
}

TEST(ranking_guater_rechter_blinde_trump_led) {
    Contract c{Rank::Unter, Suit::Herz};  // Guater = Herz Ober, Rechter = Herz Unter
    CHECK_EQ(winner({C(Suit::Herz, Rank::Unter), C(Suit::Herz, Rank::Ober)}, c), 1);
    CHECK_EQ(winner({C(Suit::Laab, Rank::Unter), C(Suit::Herz, Rank::Unter)}, c), 1);
    CHECK_EQ(winner({C(Suit::Herz, Rank::Ass), C(Suit::Laab, Rank::Unter)}, c), 1);
    CHECK_EQ(winner({C(Suit::Herz, Rank::Seven), C(Suit::Herz, Rank::Ass)}, c), 1);
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), C(Suit::Herz, Rank::Seven)}, c), 1);
    CHECK_EQ(winner({C(Suit::Laab, Rank::Seven), C(Suit::Laab, Rank::Ass)}, c), 1);
}

TEST(off_suit_cards_never_win) {
    Contract c{Rank::Unter, Suit::Herz};
    CHECK_EQ(winner({C(Suit::Laab, Rank::Seven), C(Suit::Oachl, Rank::Ass), C(Suit::Schelln, Rank::Ass),
                     C(Suit::Oachl, Rank::Koenig)},
                    c),
             0);
}

TEST(first_blind_wins_ties) {
    Contract c{Rank::Nine, Suit::Herz};
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), C(Suit::Oachl, Rank::Nine), C(Suit::Schelln, Rank::Nine),
                     C(Suit::Laab, Rank::Nine)},
                    c),
             1);
}

TEST(weli_is_schelln_six_unless_schlag) {
    // Schelln trump: Weli is the lowest trump, still beats any non-trump.
    Contract schellTrump{Rank::Ober, Suit::Schelln};
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), Card::weli()}, schellTrump), 1);
    CHECK_EQ(winner({Card::weli(), C(Suit::Schelln, Rank::Seven)}, schellTrump), 1);
    // Other trump, Schelln led: Weli is the lowest Schelln card.
    Contract herzTrump{Rank::Ober, Suit::Herz};
    CHECK_EQ(winner({C(Suit::Schelln, Rank::Seven), Card::weli()}, herzTrump), 0);
    CHECK_EQ(winner({Card::weli(), C(Suit::Laab, Rank::Ass)}, herzTrump), 0);
    // Weli as Schlag: it is the Rechter and the highest card.
    Contract weliSchlag{Rank::Six, Suit::Laab};
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), Card::weli()}, weliSchlag), 1);
    CHECK(isTrump(Card::weli(), weliSchlag, Rules{}));
}

TEST(guater_can_be_disabled) {
    Rules r;
    r.guater = false;
    Contract c{Rank::Unter, Suit::Herz};
    CHECK_EQ(winner({C(Suit::Herz, Rank::Unter), C(Suit::Herz, Rank::Ober)}, c, r), 0);
}

TEST(only_the_two_callers_exchange_cards_after_both_calls) {
    for (int dealer = 0; dealer < kSeats; ++dealer) {
        Game g(kDefault, 77, dealer);
        g.startHand();
        const int lead = g.vorhand();
        const auto rankCard = g.hand(lead).cards()[4];
        const auto suitCard = g.hand(dealer).cards()[3];
        CHECK(!g.apply(lead, Action::schlag(suitCard)));
        CHECK(g.apply(lead, Action::schlag(rankCard)));
        CHECK(!g.shownTo(dealer));
        CHECK(!g.apply(dealer, Action::trump(rankCard)));
        CHECK(g.apply(dealer, Action::trump(suitCard)));
        CHECK(g.schlag() == rankCard.rank && g.trump() == suitCard.suit);
        CHECK(g.shownTo(lead) == suitCard && g.shownTo(dealer) == rankCard);
        CHECK(!g.shownTo(nextSeat(lead)) && !g.shownTo(nextSeat(nextSeat(lead))));
        CHECK(g.hand(lead).size() == 5 && g.hand(dealer).size() == 5);
        CHECK(g.trick().count == 0 && g.currentSeat() == lead);
    }
}

TEST(hand_flow_announce_and_deal) {
    Game g(kDefault, 1234, 0);
    CHECK(g.phase() == Phase::HandOver);
    g.startHand();
    CHECK(g.phase() == Phase::AnnounceSchlag);
    CHECK_EQ(g.dealer(), 0);
    CHECK_EQ(g.currentSeat(), 1);
    for (int s = 0; s < kSeats; ++s) CHECK_EQ(g.hand(s).size(), 5);
    CHECK(!g.apply(0, Action::schlag(Rank::Ass)));  // not Vorhand
    CHECK(g.apply(1, Action::schlag(Rank::Ass)));
    CHECK(g.phase() == Phase::AnnounceTrump);
    CHECK_EQ(g.currentSeat(), 0);
    CHECK(g.apply(0, Action::trump(Suit::Laab)));
    CHECK(g.phase() == Phase::Play);
    CHECK_EQ(g.currentSeat(), 1);  // Vorhand leads
}

TEST(all_cards_dealt_are_distinct) {
    Game g(kDefault, 99, 2);
    g.startHand();
    CardSet seen;
    for (int s = 0; s < kSeats; ++s)
        for (Card c : g.hand(s).cards()) {
            CHECK(!seen.contains(c));
            seen.insert(c);
        }
    CHECK_EQ(seen.size(), 20);
}

TEST(same_seed_same_deal) {
    Game a(kDefault, 5, 0), b(kDefault, 5, 0);
    a.startHand();
    b.startHand();
    for (int s = 0; s < kSeats; ++s)
        for (int i = 0; i < 5; ++i) CHECK(a.hand(s).cards()[static_cast<std::size_t>(i)] == b.hand(s).cards()[static_cast<std::size_t>(i)]);
}

TEST(trump_obligation) {
    // Build a position by searching seeds for a hand where seat 2 holds both
    // trump and non-trump; seat 1 leads a plain trump.
    for (std::uint64_t seed = 1; seed < 500; ++seed) {
        Game g(kDefault, seed, 0);
        g.startHand();
        g.apply(1, Action::schlag(Rank::Six));  // Weli as Schlag: no Blinde, no Guater
        g.apply(0, Action::trump(Suit::Herz));
        Contract c = *g.contract();
        std::optional<Card> lead;
        for (Card x : g.hand(1).cards())
            if (x.suit == Suit::Herz) lead = x;
        bool twoHasTrump = false, twoHasOther = false;
        for (Card x : g.hand(2).cards()) {
            if (isTrump(x, c, Rules{})) twoHasTrump = true;
            else twoHasOther = true;
        }
        if (!lead || !twoHasTrump || !twoHasOther) continue;
        CHECK(g.apply(1, Action::play(*lead)));
        CardSet legal = g.legalPlays(2);
        for (Card x : g.hand(2).cards()) CHECK_EQ(legal.contains(x), isTrump(x, c, Rules{}));
        return;
    }
    CHECK(false);  // no suitable seed found
}

TEST(rechter_need_not_be_given) {
    for (std::uint64_t seed = 1; seed < 3000; ++seed) {
        Game g(kDefault, seed, 0);
        g.startHand();
        // Seat 2 holds Schelln 6 (Weli) as only trump with Weli as Schlag.
        g.apply(1, Action::schlag(Rank::Six));
        g.apply(0, Action::trump(Suit::Oachl));
        Contract c = *g.contract();
        std::optional<Card> lead;
        for (Card x : g.hand(1).cards())
            if (x.suit == Suit::Oachl) lead = x;
        int trumps = 0;
        bool hasWeli = false;
        for (Card x : g.hand(2).cards()) {
            if (isTrump(x, c, Rules{})) ++trumps;
            if (x == Card::weli()) hasWeli = true;
        }
        if (!lead || !hasWeli || trumps != 1) continue;
        g.apply(1, Action::play(*lead));
        CHECK_EQ(g.legalPlays(2).size(), 5);
        return;
    }
    CHECK(false);
}

TEST(no_obligation_when_plain_suit_led) {
    Rules r;
    Game g(r, 11, 0);
    g.startHand();
    g.apply(1, Action::schlag(Rank::Six));
    g.apply(0, Action::trump(Suit::Herz));
    for (Card x : g.hand(1).cards()) {
        if (x.suit != Suit::Herz && !x.isWeli()) {
            g.apply(1, Action::play(x));
            CHECK_EQ(g.legalPlays(2).size(), 5);
            return;
        }
    }
}

TEST(trick_winner_leads_and_three_tricks_end_hand) {
    playRandomGame(2024, kDefault);
}

TEST(many_random_games_respect_invariants) {
    for (std::uint64_t seed = 1; seed <= 300; ++seed) playRandomGame(seed, kDefault);
    Rules first;
    first.trumpObligation = TrumpObligation::AnnouncersOnly;
    first.limitRule = LimitRule::NoRaise;
    first.targetScore = 11;
    for (std::uint64_t seed = 1; seed <= 100; ++seed) playRandomGame(seed, first);
    Rules none;
    none.trumpObligation = TrumpObligation::None;
    none.guater = false;
    for (std::uint64_t seed = 1; seed <= 100; ++seed) playRandomGame(seed, none);
}

TEST(player_view_hides_other_hands) {
    Game g(kDefault, 8, 0);
    g.startHand();
    PlayerView v = g.view(2);
    CHECK_EQ(v.seat, 2);
    CHECK_EQ(static_cast<int>(v.hand.size()), 5);
    CHECK(v.hand.data() == g.hand(2).cards().data());
    CHECK_EQ(v.handSizes[1], 5);
    CHECK(!v.schlag.has_value());
}

TEST_MAIN()
