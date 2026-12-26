#pragma once

// Explainable Wattn advice. Everything here works from a PlayerView, i.e.
// only from what the player in that seat is allowed to know. The CPU players
// and the beginner assistance share this code, so the advice shown to a
// learner is exactly how the computer plays.

#include <optional>

#include "wattn/rules.hpp"

namespace kortnen::wattn {

/// What a card means in the current hand.
enum class CardRole : std::uint8_t { Guater, Rechter, Blind, Trump, Plain };
CardRole roleOf(Card card, const Contract& c, const Rules& rules);

/// Why a recommendation was made. The UI turns these into sentences.
enum class Reason : std::uint8_t {
    // Choosing the Schlag
    SchlagWeli,         ///< Weli as Schlag makes it the top card.
    SchlagWeliRechter,  ///< As above, but the house rules give it a Guater.
    SchlagPair,         ///< Several cards of this rank: one Rechter plus Blinde.
    SchlagHigh,         ///< Single high card: becomes a strong Blind/Rechter.
    // Choosing the trump suit
    TrumpRechter,       ///< This suit turns your Schlag card into the Rechter.
    TrumpGuater,        ///< You would hold the Guater in this suit.
    TrumpLength,        ///< Most cards in this suit.
    // Playing
    LeadSureWinner,     ///< No unseen card can beat it.
    LeadLow,            ///< Nothing certain: lead your weakest card.
    PartnerWinning,     ///< Partner already wins the trick: keep good cards.
    BeatCheapest,       ///< Cheapest card that beats the current best.
    CannotBeat,         ///< Nothing beats the current best: give the weakest.
    MustAnswerTrump,    ///< Trump was led: only trumps/Schläge are allowed.
    // Raising and answering
    RaiseSafe,          ///< Enough sure winners to take three tricks.
    RaiseNotNow,        ///< Too risky to raise.
    AcceptStrong,       ///< Good chance to win: keep playing for more.
    AcceptChance,       ///< Some strength: worth the risk.
    FoldWeak,           ///< Little chance: give up cheaply.
    BlindGuess,         ///< Blindwatten: Schlag and Trumpf unknown, play by feel.
    // Requests between the announcers
    AskBetter,          ///< Weak cards: ask for better ones.
    AskSwap,            ///< The cards suit the other announcement.
    RequestAgree,       ///< The change helps this hand too.
    RequestRefuse,      ///< Keep the cards or roles as they are.
};

struct Advice {
    Action action;
    Reason reason;
    int count = 0;  ///< e.g. number of sure winners / cards of the Schlag rank
};

/// Cards this seat cannot see: not in hand, not played, not on the table,
/// not seen when cutting.
CardSet unseenCards(const PlayerView& view);
/// True if no unseen card could beat `card` when it is led.
bool isSureWinner(Card card, const Contract& c, const PlayerView& view);
/// Sure winners in the hand.
int countSureWinners(const PlayerView& view);

Advice adviseSchlag(const PlayerView& view);
Advice adviseTrump(const PlayerView& view);
/// Whether to ask the other announcer for something first; nullopt: announce.
std::optional<Advice> adviseRequest(const PlayerView& view);
/// Agree to or refuse the other announcer's request.
Advice adviseRequestAnswer(const PlayerView& view);
Advice advisePlay(const PlayerView& view);
/// Whether to raise now (action is Raise, or a Play advice if not).
Advice adviseRaise(const PlayerView& view);
/// Accept or fold a pending raise (or "the four").
Advice adviseAnswer(const PlayerView& view);

/// Why a finished trick went to its winner.
struct TrickExplanation {
    int winnerSeat;
    Card card;
    CardRole role;
    bool firstOfEqualBlinde;  ///< Won as the first of several Blinde.
};
TrickExplanation explainTrick(const Trick& trick, const Contract& c, const Rules& rules);

}  // namespace kortnen::wattn
