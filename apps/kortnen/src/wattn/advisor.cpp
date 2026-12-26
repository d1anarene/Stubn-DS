#include "wattn/advisor.hpp"

#include <algorithm>
#include <array>

namespace kortnen::wattn {

namespace {

Contract contractOf(const PlayerView& v) { return {*v.schlag, *v.trump}; }

bool knows(const PlayerView& v) { return v.schlag.has_value() && v.trump.has_value(); }

/// Blindwatten without knowing the contract: lead high to probe, otherwise
/// keep good cards and give the lowest rank.
Advice adviseBlind(const PlayerView& v) {
    std::optional<Card> pick;
    for (Card c : v.hand) {
        if (!v.legal.contains(c)) continue;
        const bool better = !pick || (v.trick->count == 0 ? c.rank > pick->rank : c.rank < pick->rank);
        if (better) pick = c;
    }
    return {Action::play(pick ? *pick : v.hand[0]), Reason::BlindGuess};
}

Advice adviseTrump(const PlayerView& v, int* strengthOut);

/// How valuable a card is to keep; used to pick what to throw away.
int keepValue(Card card, const Contract& c, const Rules& rules) {
    const int s = strength(card, c, card.suit, rules);
    return isTrump(card, c, rules) || isSchlag(card, c) ? s : static_cast<int>(card.rank);
}

int myTeam(const PlayerView& v) { return teamOf(v.seat); }

}  // namespace

CardRole roleOf(Card card, const Contract& c, const Rules& rules) {
    if (auto g = guaterOf(c, rules); g && card == *g) return CardRole::Guater;
    if (card == rechterOf(c)) return CardRole::Rechter;
    if (isSchlag(card, c)) return CardRole::Blind;
    if (isTrump(card, c, rules)) return CardRole::Trump;
    return CardRole::Plain;
}

CardSet unseenCards(const PlayerView& v) {
    CardSet unseen;
    for (Card c : cards::wattenDeck()) unseen.insert(c);
    for (Card c : v.hand) unseen.erase(c);
    for (int i = 0; i < v.trick->count; ++i) unseen.erase(v.trick->cards[static_cast<std::size_t>(i)].card);
    for (Card c : v.knownOut) unseen.erase(c);
    for (Card c : cards::wattenDeck())
        if (v.playedCards.contains(c)) unseen.erase(c);
    return unseen;
}

bool isSureWinner(Card card, const Contract& c, const PlayerView& v) {
    const CardSet unseen = unseenCards(v);
    const int mine = strength(card, c, card.suit, *v.rules);
    for (Card u : cards::wattenDeck()) {
        if (unseen.contains(u) && strength(u, c, card.suit, *v.rules) > mine) return false;
    }
    return true;
}

int countSureWinners(const PlayerView& v) {
    if (!knows(v)) return 0;
    const Contract c = contractOf(v);
    int n = 0;
    for (Card card : v.hand)
        if (isSureWinner(card, c, v)) ++n;
    return n;
}

Advice adviseSchlag(const PlayerView& v) {
    std::array<int, cards::kRankCount> count{};
    std::array<int, cards::kRankCount> score{};
    for (Card c : v.hand) {
        ++count[static_cast<std::size_t>(c.rank)];
        score[static_cast<std::size_t>(c.rank)] += 4;
        // A card one rank higher could become the Guater.
        if (c.rank != Rank::Six) {
            Rank below = c.rank == Rank::Seven ? Rank::Ass : static_cast<Rank>(static_cast<int>(c.rank) - 1);
            if (below != Rank::Six) score[static_cast<std::size_t>(below)] += 1;
        }
    }
    // Holding the Weli and calling it as Schlag makes it the top card, or
    // the second best where the house rules give it a Guater.
    const bool weliGuater = v.rules->guater && v.rules->weliGuater != Rank::Six;
    if (count[0] > 0) score[0] += weliGuater ? 2 : 3;
    int best = static_cast<int>(v.hand.front().rank);
    for (int r = 0; r < cards::kRankCount; ++r) {
        // Prefer higher ranks on ties: their Blinde/trumps are stronger.
        if (count[static_cast<std::size_t>(r)] && score[static_cast<std::size_t>(r)] >= score[static_cast<std::size_t>(best)]) best = r;
    }
    const Rank rank = static_cast<Rank>(best);
    Reason why = rank == Rank::Six              ? (weliGuater ? Reason::SchlagWeliRechter : Reason::SchlagWeli)
                 : count[static_cast<std::size_t>(best)] >= 2 ? Reason::SchlagPair
                                                              : Reason::SchlagHigh;
    Card choice = v.hand.front();
    for (Card c : v.hand) if (c.rank == rank) choice = c;
    return {Action::schlag(choice), why, count[static_cast<std::size_t>(best)]};
}

Advice adviseTrump(const PlayerView& v) {
    return adviseTrump(v, nullptr);
}

namespace {
Advice adviseTrump(const PlayerView& v, int* strengthOut) {
    std::array<int, cards::kSuitCount> score{};
    std::array<Reason, cards::kSuitCount> why{};
    std::array<int, cards::kSuitCount> trumps{};
    for (int s = 0; s < cards::kSuitCount; ++s) {
        Contract c{*v.schlag, static_cast<Suit>(s)};
        why[static_cast<std::size_t>(s)] = Reason::TrumpLength;
        bool rechter = false, guater = false;
        for (Card card : v.hand) {
            int w = 0;
            switch (roleOf(card, c, *v.rules)) {
                case CardRole::Guater: w = 12; guater = true; break;
                case CardRole::Rechter: w = 10; rechter = true; break;
                case CardRole::Blind: w = 5; break;
                case CardRole::Trump: w = 2 + static_cast<int>(card.rank) / 3; break;
                default: break;
            }
            if (isTrump(card, c, *v.rules)) ++trumps[static_cast<std::size_t>(s)];
            score[static_cast<std::size_t>(s)] += w;
        }
        if (guater) why[static_cast<std::size_t>(s)] = Reason::TrumpGuater;
        else if (rechter) why[static_cast<std::size_t>(s)] = Reason::TrumpRechter;
    }
    Card choice = v.hand.front();
    for (Card c : v.hand) {
        const auto value = score[static_cast<std::size_t>(c.suit)];
        const auto bestValue = score[static_cast<std::size_t>(choice.suit)];
        if (value > bestValue || (value == bestValue && c.suit < choice.suit)) choice = c;
    }
    const int best = static_cast<int>(choice.suit);
    if (strengthOut) *strengthOut = score[static_cast<std::size_t>(best)];
    return {Action::trump(choice), why[static_cast<std::size_t>(best)],
            trumps[static_cast<std::size_t>(best)]};
}

/// What a hand offers before anything is announced.
struct HandShape {
    int sameRank = 0;  ///< Most cards of one rank.
    int sameSuit = 0;  ///< Most cards of one suit.
    bool weli = false;
};
HandShape shapeOf(std::span<const Card> hand) {
    HandShape s;
    std::array<int, cards::kRankCount> ranks{};
    std::array<int, cards::kSuitCount> suits{};
    for (Card c : hand) {
        s.sameRank = std::max(s.sameRank, ++ranks[static_cast<std::size_t>(c.rank)]);
        s.sameSuit = std::max(s.sameSuit, ++suits[static_cast<std::size_t>(c.suit)]);
        s.weli |= c.isWeli();
    }
    return s;
}
}  // namespace

std::optional<Advice> adviseRequest(const PlayerView& v) {
    const HandShape s = shapeOf(v.hand);
    const bool goodSchlag = s.sameRank >= 2 || s.weli;
    if (v.phase == Phase::AnnounceSchlag) {
        if (goodSchlag) return std::nullopt;
        // No rank stands out: a long suit is better for calling trumps.
        if (v.canAskSwap && s.sameSuit >= 4) return Advice{Action::askSwap(), Reason::AskSwap};
        if (v.canAskBetter && s.sameSuit <= 2) return Advice{Action::askBetter(), Reason::AskBetter};
        return std::nullopt;
    }
    if (v.phase != Phase::AnnounceTrump || !v.schlag) return std::nullopt;
    // The Schlag is known: how good is our best trump suit with it? One
    // Rechter or Guater alone counts 10 or 12.
    int strength = 0;
    adviseTrump(v, &strength);
    if (strength >= 9) return std::nullopt;
    if (v.canAskSwap && goodSchlag && strength < 7) return Advice{Action::askSwap(), Reason::AskSwap};
    if (v.canAskBetter && !goodSchlag) return Advice{Action::askBetter(), Reason::AskBetter};
    return std::nullopt;
}

Advice adviseRequestAnswer(const PlayerView& v) {
    const HandShape s = shapeOf(v.hand);
    const bool goodSchlag = s.sameRank >= 2 || s.weli;
    bool agree = false;
    if (v.request == Request::Better) {
        agree = !goodSchlag && s.sameSuit <= 3;  // our cards are nothing special either
    } else {
        // After the swap the dealer names the Schlag, Vorhand the Trumpf.
        agree = v.seat == v.dealer ? goodSchlag : (s.sameSuit >= 3 || !goodSchlag);
    }
    return agree ? Advice{Action::accept(), Reason::RequestAgree} : Advice{Action::fold(), Reason::RequestRefuse};
}

Advice advisePlay(const PlayerView& v) {
    if (!knows(v)) return adviseBlind(v);
    const Contract c = contractOf(v);
    const Rules& rules = *v.rules;
    const Trick& t = *v.trick;

    std::array<Card, kHandSize> options{};
    int n = 0;
    for (Card card : v.hand)
        if (v.legal.contains(card)) options[static_cast<std::size_t>(n++)] = card;
    const bool restricted = n < static_cast<int>(v.hand.size());

    auto lowest = [&] {
        Card best = options[0];
        for (int i = 1; i < n; ++i)
            if (keepValue(options[static_cast<std::size_t>(i)], c, rules) < keepValue(best, c, rules))
                best = options[static_cast<std::size_t>(i)];
        return best;
    };

    if (t.count == 0) {
        // Leading: cash a sure winner, otherwise lead the least useful card.
        for (int i = 0; i < n; ++i)
            if (isSureWinner(options[static_cast<std::size_t>(i)], c, v))
                return {Action::play(options[static_cast<std::size_t>(i)]), Reason::LeadSureWinner};
        return {Action::play(lowest()), Reason::LeadLow};
    }

    const Suit led = t.cards[0].card.suit;
    int winIdx = 0;
    int winStrength = strength(t.cards[0].card, c, led, rules);
    for (int i = 1; i < t.count; ++i) {
        int s = strength(t.cards[static_cast<std::size_t>(i)].card, c, led, rules);
        if (s > winStrength) {
            winIdx = i;
            winStrength = s;
        }
    }
    const bool partnerWinning = teamOf(t.cards[static_cast<std::size_t>(winIdx)].seat) == myTeam(v);
    const bool lastToPlay = t.count == kSeats - 1;
    if (partnerWinning && (lastToPlay || winStrength >= 300)) {
        return {Action::play(lowest()), restricted ? Reason::MustAnswerTrump : Reason::PartnerWinning};
    }

    // Win with the cheapest card that beats the current best.
    std::optional<Card> cheapest;
    for (int i = 0; i < n; ++i) {
        Card card = options[static_cast<std::size_t>(i)];
        if (strength(card, c, led, rules) > winStrength &&
            (!cheapest || strength(card, c, led, rules) < strength(*cheapest, c, led, rules)))
            cheapest = card;
    }
    if (cheapest) return {Action::play(*cheapest), Reason::BeatCheapest};
    return {Action::play(lowest()), restricted ? Reason::MustAnswerTrump : Reason::CannotBeat};
}

Advice adviseRaise(const PlayerView& v) {
    const int have = v.tricksWon[static_cast<std::size_t>(myTeam(v))];
    const int winners = countSureWinners(v);
    if (v.canRaise && have + winners >= kTricksToWin) return {Action::raise(), Reason::RaiseSafe, winners};
    return {Action::accept(), Reason::RaiseNotNow, winners};
}

Advice adviseAnswer(const PlayerView& v) {
    const int team = myTeam(v);
    const int have = v.tricksWon[static_cast<std::size_t>(team)];
    const int theirs = v.tricksWon[static_cast<std::size_t>(1 - team)];
    if (!knows(v)) return {have >= theirs ? Action::accept() : Action::fold(), Reason::BlindGuess};
    const Contract c = contractOf(v);
    const int winners = countSureWinners(v);
    if (have + winners >= kTricksToWin) return {Action::accept(), Reason::AcceptStrong, winners};
    if (theirs == kTricksToWin - 1 && winners == 0) return {Action::fold(), Reason::FoldWeak, winners};
    // Trumps and Schläge give a fighting chance; the partner holds cards too.
    int strong = 0;
    for (Card card : v.hand)
        if (strength(card, c, card.suit, *v.rules) >= 300) ++strong;
    if (have + strong >= 2) return {Action::accept(), Reason::AcceptChance, strong};
    return {Action::fold(), Reason::FoldWeak, strong};
}

TrickExplanation explainTrick(const Trick& t, const Contract& c, const Rules& rules) {
    std::array<Card, kSeats> cards{};
    for (int i = 0; i < t.count; ++i) cards[static_cast<std::size_t>(i)] = t.cards[static_cast<std::size_t>(i)].card;
    const int w = trickWinner(std::span<const Card>(cards.data(), static_cast<std::size_t>(t.count)), c, rules);
    const Card card = cards[static_cast<std::size_t>(w)];
    const CardRole role = roleOf(card, c, rules);
    int blinde = 0;
    for (int i = 0; i < t.count; ++i)
        if (roleOf(cards[static_cast<std::size_t>(i)], c, rules) == CardRole::Blind) ++blinde;
    return {t.cards[static_cast<std::size_t>(w)].seat, card, role, role == CardRole::Blind && blinde > 1};
}

}  // namespace kortnen::wattn
