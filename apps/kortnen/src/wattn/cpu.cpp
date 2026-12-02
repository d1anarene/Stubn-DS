#include "wattn/cpu.hpp"

#include <array>

namespace kortnen::wattn {

namespace {

Contract contractOf(const PlayerView& v) { return {*v.schlag, *v.trump}; }

/// How valuable a card is to keep: used to choose what to throw away.
int keepValue(Card card, const Contract& c, const Rules& rules) {
    int s = strength(card, c, card.suit, rules);
    // Plain cards only matter when they are led; weigh them below trumps.
    return card.suit == c.trump || isSchlag(card, c) ? s : static_cast<int>(card.rank);
}

/// Legal cards from the hand, as a small array.
struct Options {
    std::array<Card, kHandSize> cards{};
    int count = 0;
};

Options legalOptions(const PlayerView& v, const CardSet& legal) {
    Options o;
    for (Card c : v.hand)
        if (legal.contains(c)) o.cards[static_cast<std::size_t>(o.count++)] = c;
    return o;
}

/// Approximate number of tricks the hand can still win on its own.
int countWinners(const PlayerView& v, const Contract& c) {
    int n = 0;
    for (Card card : v.hand)
        if (isSureWinner(card, c, v)) ++n;
    return n;
}

int myTeam(const PlayerView& v) { return teamOf(v.seat); }

}  // namespace

CardSet unseenCards(const PlayerView& v) {
    CardSet unseen;
    for (Card c : cards::wattenDeck()) unseen.insert(c);
    for (Card c : v.hand) unseen.erase(c);
    for (int i = 0; i < v.trick->count; ++i) unseen.erase(v.trick->cards[static_cast<std::size_t>(i)].card);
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

Rank CpuPlayer::chooseSchlag(const PlayerView& v) {
    std::array<int, cards::kRankCount> score{};
    for (Card c : v.hand) {
        score[static_cast<std::size_t>(c.rank)] += 4;
        // A card one rank higher could become the Guater.
        if (c.rank != Rank::Six) {
            Rank below = c.rank == Rank::Seven ? Rank::Ass : static_cast<Rank>(static_cast<int>(c.rank) - 1);
            if (below != Rank::Six) score[static_cast<std::size_t>(below)] += 1;
        }
    }
    // Holding the Weli and calling it as Schlag makes it the unbeatable Rechter.
    if (score[static_cast<std::size_t>(Rank::Six)] > 0) score[static_cast<std::size_t>(Rank::Six)] += 3;
    int best = static_cast<int>(Rank::Seven);
    for (int r = 0; r < cards::kRankCount; ++r) {
        // Prefer higher ranks on ties: their Blinde/trumps are stronger.
        if (score[static_cast<std::size_t>(r)] >= score[static_cast<std::size_t>(best)]) best = r;
    }
    return static_cast<Rank>(best);
}

Suit CpuPlayer::chooseTrump(const PlayerView& v) {
    std::array<int, cards::kSuitCount> score{};
    for (int s = 0; s < cards::kSuitCount; ++s) {
        Contract c{*v.schlag, static_cast<Suit>(s)};
        const auto guater = v.rules->guater ? guaterOf(c) : std::nullopt;
        for (Card card : v.hand) {
            int w = 0;
            if (guater && card == *guater) w = 12;
            else if (card == rechterOf(c)) w = 10;
            else if (isSchlag(card, c)) w = 5;
            else if (card.suit == c.trump) w = 2 + static_cast<int>(card.rank) / 3;
            score[static_cast<std::size_t>(s)] += w;
        }
    }
    int best = 0;
    for (int s = 1; s < cards::kSuitCount; ++s)
        if (score[static_cast<std::size_t>(s)] > score[static_cast<std::size_t>(best)]) best = s;
    return static_cast<Suit>(best);
}

bool CpuPlayer::wantsRaise(const PlayerView& v) {
    const Contract c = contractOf(v);
    const int team = myTeam(v);
    const int have = v.tricksWon[static_cast<std::size_t>(team)];
    const int winners = countWinners(v, c);
    if (have + winners >= kTricksToWin) return true;
    // Occasionally bluff with a decent hand, as people do.
    return have + winners >= kTricksToWin - 1 && rng_.below(5) == 0;
}

Action CpuPlayer::answerRaise(const PlayerView& v) {
    const Contract c = contractOf(v);
    const int team = myTeam(v);
    const int have = v.tricksWon[static_cast<std::size_t>(team)];
    const int theirs = v.tricksWon[static_cast<std::size_t>(1 - team)];
    const int winners = countWinners(v, c);
    if (have + winners >= kTricksToWin) return Action::accept();
    if (theirs == kTricksToWin - 1 && winners == 0) return Action::fold();
    // Trumps and Schläge give a fighting chance; partner holds cards too.
    int strong = 0;
    for (Card card : v.hand)
        if (strength(card, c, card.suit, *v.rules) >= 300) ++strong;
    if (have + strong + 1 >= kTricksToWin - theirs + have) return Action::accept();
    return strong > 0 && rng_.below(3) == 0 ? Action::accept() : Action::fold();
}

Action CpuPlayer::choosePlay(const PlayerView& v) {
    const Contract c = contractOf(v);
    const Rules& rules = *v.rules;
    const Trick& t = *v.trick;
    // Legal cards: recomputed from the view (same rule as the engine).
    CardSet legal;
    for (Card card : v.hand) legal.insert(card);
    if (t.count > 0) {
        const bool obligation =
            rules.trumpObligation == TrumpObligation::Always ||
            (rules.trumpObligation == TrumpObligation::FirstTrickOnly && v.trickNumber == 0);
        if (obligation && isTrump(t.cards[0].card, c)) {
            const auto g = rules.guater ? guaterOf(c) : std::nullopt;
            CardSet answers;
            bool obliged = false;
            for (Card card : v.hand) {
                if (isTrump(card, c) || isSchlag(card, c)) {
                    answers.insert(card);
                    if (!(card == rechterOf(c) || (g && card == *g))) obliged = true;
                }
            }
            if (obliged) legal = answers;
        }
    }
    const Options o = legalOptions(v, legal);

    auto lowest = [&] {
        Card best = o.cards[0];
        for (int i = 1; i < o.count; ++i)
            if (keepValue(o.cards[static_cast<std::size_t>(i)], c, rules) < keepValue(best, c, rules))
                best = o.cards[static_cast<std::size_t>(i)];
        return best;
    };

    if (t.count == 0) {
        // Leading: cash a sure winner, otherwise lead the least useful card.
        for (int i = 0; i < o.count; ++i)
            if (isSureWinner(o.cards[static_cast<std::size_t>(i)], c, v))
                return Action::play(o.cards[static_cast<std::size_t>(i)]);
        return Action::play(lowest());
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

    if (partnerWinning) {
        // Keep strength when partner already has it (trumps rarely get beaten
        // by the remaining players; when last, it is certain).
        if (lastToPlay || winStrength >= 300) return Action::play(lowest());
    }

    // Try to win with the cheapest card that beats the current best.
    std::optional<Card> cheapest;
    for (int i = 0; i < o.count; ++i) {
        Card card = o.cards[static_cast<std::size_t>(i)];
        if (strength(card, c, led, rules) > winStrength &&
            (!cheapest || strength(card, c, led, rules) < strength(*cheapest, c, led, rules)))
            cheapest = card;
    }
    if (cheapest) return Action::play(*cheapest);
    return Action::play(lowest());
}

Action CpuPlayer::decide(const PlayerView& v) {
    switch (v.phase) {
        case Phase::AnnounceSchlag:
            return Action::schlag(chooseSchlag(v));
        case Phase::AnnounceTrump:
            return Action::trump(chooseTrump(v));
        case Phase::RaisePending:
            return answerRaise(v);
        case Phase::Play: {
            const int team = myTeam(v);
            const bool mayRaise = v.lastRaiseTeam != team &&
                                  v.scores[static_cast<std::size_t>(team)] <
                                      v.rules->targetScore - v.rules->gespanntMargin;
            if (mayRaise && wantsRaise(v)) return Action::raise();
            return choosePlay(v);
        }
        default:
            return Action::accept();  // not reached: no decision outside a hand
    }
}

}  // namespace kortnen::wattn
