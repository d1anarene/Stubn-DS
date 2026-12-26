// Rules verified against watten.org (wattn.org) and watten-suedtirol.com, with
// the regional variants documented in docs/games/wattn-rules.md.

#include <algorithm>
#include <array>
#include <vector>

#include "test.hpp"
#include "wattn/rules.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using cards::Card;
using cards::Rank;
using cards::Suit;

namespace {

const Rules kDefault{};

Card C(Suit s, Rank r) { return {s, r}; }

int winner(std::initializer_list<Card> cards, Contract c, const Rules& r = kDefault) {
    std::vector<Card> v(cards);
    return trickWinner(v, c, r);
}

void announce(Game& g, Rank r, Suit t) {
    CHECK(g.apply(g.vorhand(), Action::schlag(r)));
    CHECK(g.apply(g.dealer(), Action::trump(t)));
}

// Gives `team` points quickly: the other team concedes whole hands.
void concedeTo(Game& g, int team, int hands) {
    for (int i = 0; i < hands; ++i) {
        g.startHand();
        announce(g, Rank::Koenig, Suit::Herz);
        if (g.phase() == Phase::RaisePending) g.apply(g.currentSeat(), Action::accept());
        const int loserSeat = teamOf(g.currentSeat()) == team ? nextSeat(g.currentSeat()) : g.currentSeat();
        CHECK(g.apply(loserSeat, Action::concede()));
    }
}

Card firstLegal(const Game& g, int seat) {
    for (Card c : g.hand(seat).cards())
        if (g.legalPlays(seat).contains(c)) return c;
    return {};
}

}  // namespace

TEST(raise_any_time_teams_alternate_fold_gives_pre_raise_value) {
    Game g(kDefault, 77, 0);
    g.startHand();
    announce(g, Rank::Koenig, Suit::Herz);
    CHECK(g.canRaise(1));
    CHECK(g.canRaise(2));  // raising is allowed out of turn
    CHECK(g.apply(2, Action::raise()));
    CHECK(g.phase() == Phase::RaisePending);
    CHECK_EQ(g.currentSeat(), 3);  // the opponent to the raiser's left answers
    CHECK(g.apply(3, Action::accept()));
    CHECK_EQ(g.handValue(), 3);
    CHECK_EQ(g.currentSeat(), 1);  // play resumes with the seat to play
    CHECK(!g.canRaise(0) && !g.canRaise(2));  // teams alternate
    CHECK(g.apply(1, Action::play(firstLegal(g, 1))));
    CHECK(g.canRaise(3));
    CHECK(g.apply(3, Action::raise()));
    CHECK_EQ(g.currentSeat(), 0);
    CHECK(g.apply(0, Action::fold()));
    CHECK(g.phase() == Phase::HandOver);
    CHECK_EQ(g.scores()[1], 3);  // raisers score the value before their raise
    CHECK(g.handEndedByFold());
}

TEST(concede_gives_current_value_to_opponents) {
    Game g(kDefault, 5, 0);
    g.startHand();
    announce(g, Rank::Ober, Suit::Laab);
    CHECK(g.apply(1, Action::concede()));
    CHECK(g.phase() == Phase::HandOver);
    CHECK_EQ(g.scores()[0], 2);
    CHECK_EQ(g.scores()[1], 0);
}

TEST(dealer_rotates_left_and_the_schlag_announcer_deals_next) {
    Game g(kDefault, 9, 2);
    for (int hand = 0; hand < 8; ++hand) {
        g.startHand();
        CHECK_EQ(g.dealer(), (2 + hand) % kSeats);
        CHECK_EQ(g.vorhand(), nextSeat(g.dealer()));
        const int vorhand = g.vorhand();
        announce(g, Rank::Ass, Suit::Herz);
        CHECK(g.apply(vorhand, Action::concede()));
        Game next = g;
        next.startHand();
        CHECK_EQ(next.dealer(), vorhand);
    }
}

TEST(announcement_order_schlag_then_trump_then_vorhand_leads) {
    Game g(kDefault, 12, 1);
    g.startHand();
    const int vorhand = g.vorhand(), dealer = g.dealer();
    CHECK(!g.apply(dealer, Action::trump(Suit::Herz)));   // trump cannot come first
    CHECK(!g.apply(dealer, Action::schlag(Rank::Ober)));  // the dealer calls trumps, not the Schlag
    CHECK(g.apply(vorhand, Action::schlag(Rank::Ober)));
    CHECK(!g.apply(vorhand, Action::trump(Suit::Herz)));
    CHECK(g.apply(dealer, Action::trump(Suit::Herz)));
    CHECK_EQ(g.currentSeat(), vorhand);
    CHECK(!g.apply(dealer, Action::play(g.hand(dealer).cards()[0])));
}

TEST(full_ranking_from_guater_down) {
    // Schlag Unter, trumps Herz, Eichel led.
    Contract c{Rank::Unter, Suit::Herz};
    const Card order[] = {C(Suit::Herz, Rank::Ober),  C(Suit::Herz, Rank::Unter),  C(Suit::Laab, Rank::Unter),
                          C(Suit::Herz, Rank::Ass),   C(Suit::Herz, Rank::Koenig), C(Suit::Herz, Rank::Ten),
                          C(Suit::Herz, Rank::Seven), C(Suit::Oachl, Rank::Ass),   C(Suit::Oachl, Rank::Seven)};
    for (std::size_t i = 0; i + 1 < std::size(order); ++i)
        CHECK(strength(order[i], c, Suit::Oachl, kDefault) > strength(order[i + 1], c, Suit::Oachl, kDefault));
    CHECK_EQ(strength(C(Suit::Laab, Rank::Ass), c, Suit::Oachl, kDefault), 0);  // off-suit never wins
    // Blinde are equal: the first one played wins.
    CHECK_EQ(winner({C(Suit::Laab, Rank::Unter), C(Suit::Oachl, Rank::Unter)}, c), 0);
}

TEST(gestrichen_blocks_raising_for_everybody) {
    Game g(kDefault, 3, 0);
    concedeTo(g, 1, 7);  // 0 : 14
    CHECK(g.isGespannt(1));
    CHECK(g.raisingBlocked());
}

TEST(es_gehen_die_vier_hold_or_go) {
    Game g(kDefault, 4, 0);
    concedeTo(g, 0, 7);  // 14 : 0
    CHECK_EQ(g.scores()[0], 14);
    g.startHand();
    announce(g, Rank::Unter, Suit::Laab);
    CHECK(g.phase() == Phase::RaisePending);
    CHECK(g.vierDecision());
    const int decider = g.currentSeat();
    CHECK(decider == g.dealer() || decider == g.vorhand());  // an announcer ...
    CHECK_EQ(teamOf(decider), 0);                            // ... of the gestrichen team
    Game hold = g;
    CHECK(hold.apply(decider, Action::accept()));
    CHECK_EQ(hold.handValue(), 4);
    CHECK_EQ(hold.currentSeat(), hold.vorhand());
    for (int s = 0; s < kSeats; ++s) CHECK(!hold.canRaise(s));
    CHECK(g.apply(decider, Action::fold()));
    CHECK_EQ(g.scores()[1], 2);

    Rules three;
    three.vierFoldPoints = 3;  // some places give 3
    Game h(three, 4, 0);
    concedeTo(h, 0, 7);
    h.startHand();
    announce(h, Rank::Unter, Suit::Laab);
    CHECK(h.apply(h.currentSeat(), Action::fold()));
    CHECK_EQ(h.scores()[1], 3);
}

TEST(no_vier_when_both_close_or_gap_below_four) {
    Game g(kDefault, 6, 0);
    concedeTo(g, 1, 6);  // 0 : 12
    concedeTo(g, 0, 7);  // 14 : 12
    g.startHand();
    announce(g, Rank::Ass, Suit::Oachl);
    CHECK(g.phase() == Phase::Play);
    CHECK_EQ(g.handValue(), 2);
    CHECK(g.raisingBlocked());
}

TEST(austrian_variant_only_the_gespannt_team_cannot_raise) {
    Rules r;
    r.limitRule = LimitRule::NoRaise;
    Game g(r, 3, 0);
    concedeTo(g, 1, 7);
    g.startHand();
    announce(g, Rank::Ober, Suit::Herz);
    CHECK(g.phase() == Phase::Play);
    CHECK(!g.canRaise(1) && !g.canRaise(3));
    CHECK(g.canRaise(0) && g.canRaise(2));
}

TEST(weli_variants) {
    Contract herz{Rank::Ober, Suit::Herz};
    Rules lowestTrump;
    lowestTrump.weliAlwaysTrump = true;
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), Card::weli()}, herz, lowestTrump), 1);
    CHECK_EQ(winner({Card::weli(), C(Suit::Herz, Rank::Seven)}, herz, lowestTrump), 1);
    CHECK(isTrump(Card::weli(), herz, lowestTrump));
    CHECK(!isTrump(Card::weli(), herz, kDefault));
    CHECK_EQ(winner({C(Suit::Laab, Rank::Ass), Card::weli()}, herz, kDefault), 0);

    Contract weliSchlag{Rank::Six, Suit::Laab};
    Rules weliGuater;
    weliGuater.weliGuater = Rank::Seven;
    CHECK(!guaterOf(weliSchlag, kDefault).has_value());
    CHECK(*guaterOf(weliSchlag, weliGuater) == C(Suit::Laab, Rank::Seven));
    CHECK_EQ(winner({Card::weli(), C(Suit::Laab, Rank::Seven)}, weliSchlag, weliGuater), 1);
    CHECK_EQ(winner({Card::weli(), C(Suit::Laab, Rank::Ass)}, weliSchlag, kDefault), 0);

    Contract assSchell{Rank::Ass, Suit::Schelln};
    Rules schellAss;
    schellAss.schellAssGuaterIsWeli = true;
    CHECK(*guaterOf(assSchell, kDefault) == C(Suit::Schelln, Rank::Seven));
    CHECK(*guaterOf(assSchell, schellAss) == Card::weli());
    CHECK_EQ(winner({C(Suit::Schelln, Rank::Ass), Card::weli()}, assSchell, schellAss), 1);
}

TEST(trump_answer_variants_all_announcers_none) {
    for (std::uint64_t seed = 1; seed < 20000; ++seed) {
        Game probe(kDefault, seed, 0);
        probe.startHand();
        announce(probe, Rank::Six, Suit::Herz);  // Weli Schlag: no Blinde, no Guater
        const Contract c = *probe.contract();
        auto mixed = [&](int seat) {
            bool t = false, o = false;
            for (Card x : probe.hand(seat).cards()) (isTrump(x, c, kDefault) ? t : o) = true;
            return t && o;
        };
        std::optional<Card> lead;
        for (Card x : probe.hand(1).cards())
            if (x.suit == Suit::Herz) lead = x;
        if (!lead || !mixed(2) || !mixed(0)) continue;

        for (TrumpObligation ob : {TrumpObligation::AllPlayers, TrumpObligation::AnnouncersOnly, TrumpObligation::None}) {
            Rules r;
            r.trumpObligation = ob;
            Game g(r, seed, 0);
            g.startHand();
            announce(g, Rank::Six, Suit::Herz);
            CHECK(g.apply(1, Action::play(*lead)));
            // Seat 2 is not an announcer (dealer 0, Vorhand 1).
            CHECK_EQ(g.legalPlays(2).size() < g.hand(2).size(), ob == TrumpObligation::AllPlayers);
            CHECK(g.apply(2, Action::play(firstLegal(g, 2))));
            CHECK(g.apply(3, Action::play(firstLegal(g, 3))));
            // Seat 0 is the dealer, i.e. the Trumpf announcer.
            CHECK_EQ(g.legalPlays(0).size() < g.hand(0).size(), ob != TrumpObligation::None);
        }
        return;
    }
    CHECK(false);  // no suitable deal found
}

TEST(guater_lead_obligation_is_a_house_rule) {
    for (std::uint64_t seed = 1; seed < 20000; ++seed) {
        Game probe(kDefault, seed, 0);
        probe.startHand();
        announce(probe, Rank::Ober, Suit::Herz);  // Guater = Herz König
        const Card guater = C(Suit::Herz, Rank::Koenig);
        const Contract c = *probe.contract();
        bool twoMixed = false, twoT = false, twoO = false;
        for (Card x : probe.hand(2).cards()) {
            const bool exempt = x == guater || x == rechterOf(c);
            if (!exempt && (isTrump(x, c, kDefault) || isSchlag(x, c))) twoT = true;
            else twoO = true;
        }
        twoMixed = twoT && twoO;
        if (!probe.hand(1).contains(guater) || !twoMixed) continue;
        Game forced(kDefault, seed, 0);
        forced.startHand();
        announce(forced, Rank::Ober, Suit::Herz);
        CHECK(forced.apply(1, Action::play(guater)));
        CHECK(forced.legalPlays(2).size() < forced.hand(2).size());
        Rules free;
        free.guaterLeadForcesTrump = false;
        Game relaxed(free, seed, 0);
        relaxed.startHand();
        announce(relaxed, Rank::Ober, Suit::Herz);
        CHECK(relaxed.apply(1, Action::play(guater)));
        CHECK_EQ(relaxed.legalPlays(2).size(), relaxed.hand(2).size());
        return;
    }
    CHECK(false);
}

TEST(cutter_sees_the_bottom_card_and_only_they_know) {
    Game g(kDefault, 31, 0);
    g.startHand();
    const int cutter = g.cutter();
    CHECK_EQ(cutter, 3);  // right of the dealer
    CHECK_EQ(static_cast<int>(g.knownOut(cutter).size()), 1);
    const Card seen = g.knownOut(cutter)[0];
    for (int s = 0; s < kSeats; ++s) {
        CHECK(!g.hand(s).contains(seen));  // the cut card stays out of play
        if (s != cutter) CHECK(g.knownOut(s).empty());
    }
    CHECK_EQ(static_cast<int>(g.view(cutter).knownOut.size()), 1);
    CHECK(g.view(0).knownOut.empty());
    Rules dealerPeek;
    dealerPeek.dealerSeesTopAndBottom = true;
    Game d(dealerPeek, 31, 0);
    d.startHand();
    CHECK_EQ(static_cast<int>(d.knownOut(d.dealer()).size()), 2);
}

TEST(any_trump_can_be_the_guater_over_the_weli) {
    for (int k = 0; k < cards::kRankCount; ++k) {
        Rules r;
        r.weliGuater = static_cast<Rank>(k);
        for (Suit trump : {Suit::Herz, Suit::Schelln, Suit::Laab, Suit::Oachl}) {
            const Contract c{Rank::Six, trump};
            const auto g = guaterOf(c, r);
            CHECK_EQ(g.has_value(), k != 0);
            if (!g) continue;
            CHECK(*g == C(trump, r.weliGuater));
            CHECK_EQ(winner({Card::weli(), *g}, c, r), 1);  // beats the Rechter
            // Every other trump still loses against the Weli.
            const Rank other = r.weliGuater == Rank::Ass ? Rank::Koenig : Rank::Ass;
            CHECK_EQ(winner({Card::weli(), C(trump, other)}, c, r), 0);
        }
        // Other Schlags keep their usual Guater, and "no Guater" means none.
        CHECK(*guaterOf({Rank::Ober, Suit::Herz}, r) == C(Suit::Herz, Rank::Koenig));
        r.guater = false;
        CHECK(!guaterOf({Rank::Six, Suit::Herz}, r).has_value());
    }
}

TEST(schlagtausch_swaps_the_calls_but_not_the_lead) {
    Game g(kDefault, 8, 0);
    g.startHand();
    CHECK(!g.canAsk(0, Request::Swap));  // not the dealer's turn yet
    CHECK(g.apply(1, Action::askSwap()));
    CHECK(g.phase() == Phase::RequestPending);
    CHECK(g.request() == Request::Swap);
    CHECK_EQ(g.requester(), 1);
    CHECK_EQ(g.currentSeat(), 0);
    CHECK(!g.apply(1, Action::accept()));  // only the other announcer answers
    CHECK(g.apply(0, Action::accept()));
    CHECK(g.phase() == Phase::AnnounceSchlag);
    CHECK_EQ(g.currentSeat(), 0);  // the dealer names the Schlag now
    CHECK(!g.canAsk(0, Request::Swap));
    const Card schlag = g.hand(0).cards()[0], trump = g.hand(1).cards()[0];
    CHECK(g.apply(0, Action::schlag(schlag)));
    CHECK_EQ(g.currentSeat(), 1);
    CHECK(g.apply(1, Action::trump(trump)));
    CHECK(*g.shownTo(1) == schlag);
    CHECK(*g.shownTo(0) == trump);
    CHECK(!g.shownTo(2) && !g.shownTo(3));
    CHECK(g.phase() == Phase::Play);
    CHECK_EQ(g.currentSeat(), 1);  // the original Vorhand still leads
    CHECK(g.apply(1, Action::concede()));
    // The next hand is as if nothing had happened.
    g.startHand();
    CHECK_EQ(g.dealer(), 1);
    CHECK_EQ(g.schlagSeat(), 2);
    CHECK_EQ(g.trumpSeat(), 1);
}

TEST(better_cards_come_from_the_stock) {
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        Game g(kDefault, seed, 0);
        g.startHand();
        const Hand before[] = {g.hand(0), g.hand(1), g.hand(2), g.hand(3)};
        CHECK(g.apply(1, Action::askBetter()));
        CHECK(g.apply(0, Action::accept()));
        CardSet all;
        for (int s = 0; s < kSeats; ++s) {
            CHECK_EQ(g.hand(s).size(), kHandSize);
            for (Card c : g.hand(s).cards()) all.insert(c);
        }
        CHECK_EQ(all.size(), kSeats * kHandSize);  // no card twice
        for (int s : {0, 1})
            for (Card c : before[s].cards()) CHECK(!all.contains(c));
        for (int s : {2, 3})
            for (int i = 0; i < kHandSize; ++i)
                CHECK(g.hand(s).cards()[static_cast<std::size_t>(i)] == before[s].cards()[static_cast<std::size_t>(i)]);
        // What the cutter saw stays out of play.
        CHECK(!all.contains(g.knownOut(g.cutter())[0]));
        CHECK_EQ(static_cast<int>(g.knownOut(1).size()), kHandSize);
        CHECK(!g.canAsk(1, Request::Better));
        announce(g, Rank::Ober, Suit::Herz);
        CHECK(!g.canAsk(0, Request::Better));  // only one new deal per hand
    }
}

TEST(refused_requests_change_nothing_and_cannot_be_repeated) {
    Game g(kDefault, 12, 0);
    g.startHand();
    const Hand before = g.hand(1);
    CHECK(g.apply(1, Action::askBetter()));
    CHECK(g.apply(0, Action::fold()));
    CHECK(g.phase() == Phase::AnnounceSchlag);
    CHECK_EQ(g.currentSeat(), 1);
    CHECK(g.hand(1).cards()[0] == before.cards()[0]);
    CHECK(!g.apply(1, Action::askBetter()));
    CHECK(g.apply(1, Action::askSwap()));  // the other request is still open
    CHECK(g.apply(0, Action::fold()));
    CHECK(g.apply(1, Action::schlag(Rank::Ober)));
    // The dealer may still ask for himself; a refusal keeps the Schlag.
    CHECK(g.apply(0, Action::askBetter()));
    CHECK_EQ(g.requester(), 0);
    CHECK(g.apply(1, Action::fold()));
    CHECK(g.phase() == Phase::AnnounceTrump);
    CHECK(*g.schlag() == Rank::Ober);
    CHECK_EQ(g.handsPlayed(), 0);
}

TEST(an_agreed_request_takes_the_schlag_back) {
    Game g(kDefault, 12, 0);
    g.startHand();
    CHECK(g.apply(1, Action::schlag(Rank::Ober)));
    CHECK(g.apply(0, Action::askSwap()));
    CHECK(g.apply(1, Action::accept()));
    CHECK(!g.schlag().has_value());
    CHECK_EQ(g.currentSeat(), 0);
    CHECK(g.apply(0, Action::schlag(Rank::Ten)));
    CHECK(g.apply(1, Action::askBetter()));
    CHECK(g.apply(0, Action::accept()));
    CHECK_EQ(g.currentSeat(), 0);  // the swap stays
    CHECK(!g.schlag().has_value());
}

TEST(requests_are_house_rules) {
    Rules r;
    r.betterCards = false;
    r.schlagSwap = false;
    Game g(r, 12, 0);
    g.startHand();
    CHECK(!g.apply(1, Action::askBetter()));
    CHECK(!g.apply(1, Action::askSwap()));
    Game h(kDefault, 12, 0);
    h.startHand();
    announce(h, Rank::Ober, Suit::Herz);
    CHECK(!h.apply(1, Action::askBetter()));  // too late once the play starts
}

TEST(random_matches_with_every_variant_stay_consistent) {
    for (int variant = 0; variant < 16; ++variant) {
        Rules r;
        r.limitRule = (variant & 1) ? LimitRule::NoRaise : LimitRule::Vier;
        r.weliAlwaysTrump = variant & 2;
        r.trumpObligation = static_cast<TrumpObligation>((variant >> 2) % 3);
        r.weliGuater = (variant & 4) ? Rank::Seven : Rank::Six;
        r.schellAssGuaterIsWeli = variant & 8;
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            Game g(r, seed * 13 + static_cast<std::uint64_t>(variant), 0);
            Rng rng(seed);
            for (int guard = 0; guard < 5000 && g.phase() != Phase::MatchOver; ++guard) {
                if (g.phase() == Phase::HandOver) {
                    g.startHand();
                    continue;
                }
                const int seat = g.currentSeat();
                switch (g.phase()) {
                    case Phase::AnnounceSchlag: CHECK(g.apply(seat, Action::schlag(static_cast<Rank>(rng.below(9))))); break;
                    case Phase::AnnounceTrump: CHECK(g.apply(seat, Action::trump(static_cast<Suit>(rng.below(4))))); break;
                    case Phase::RaisePending: CHECK(g.apply(seat, rng.below(3) ? Action::accept() : Action::fold())); break;
                    default: {
                        const int raiser = static_cast<int>(rng.below(kSeats));
                        if (rng.below(12) == 0 && g.canRaise(raiser)) {
                            CHECK(g.apply(raiser, Action::raise()));
                        } else {
                            CHECK(g.apply(seat, Action::play(firstLegal(g, seat))));
                        }
                    }
                }
            }
            CHECK(g.phase() == Phase::MatchOver);
        }
    }
}

TEST_MAIN()
