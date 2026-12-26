#pragma once

// South Tyrolean Watten ("Wattn") rules engine. Platform independent and
// deterministic: the same seed and actions always produce the same game.
// Rules reference: docs/games/wattn-rules.md

#include <array>
#include <cstdint>
#include <optional>
#include <span>

#include "cards/card.hpp"
#include "cards/rng.hpp"

namespace kortnen::wattn {

using cards::Card;
using cards::CardSet;
using cards::Rank;
using cards::Suit;

inline constexpr int kSeats = 4;
inline constexpr int kHandSize = 5;
inline constexpr int kTricksToWin = 3;

/// Partners sit opposite: seats 0+2 form team 0, seats 1+3 team 1.
constexpr int teamOf(int seat) { return seat % 2; }
/// Play passes clockwise, i.e. to the left.
constexpr int nextSeat(int seat) { return (seat + 1) % kSeats; }

/// Who must answer a led trump ("Trumpf zugeben"). Rechter and Guater are
/// always exempt: nobody is forced to give them.
enum class TrumpObligation : std::uint8_t {
    AllPlayers,      ///< Open Watten: everybody knows the contract (watten-suedtirol.com).
    AnnouncersOnly,  ///< Only Schlag and Trumpf announcers (watten.org, blind convention).
    None,            ///< No obligation at all (Kritisch/Bavarian style).
};

/// What happens near the end of a match ("gestrichen"/"gespannt").
enum class LimitRule : std::uint8_t {
    /// South Tyrol: once a team is gestrichen nobody may raise; if exactly one
    /// team is gestrichen and the other is >= 4 behind, "es gehen die Vier":
    /// the gestrichen team decides after the announcements whether to play
    /// for 4 or give up (opponents score `vierFoldPoints`).
    Vier,
    /// Austria (pagat): only the gespannt team may not raise.
    NoRaise,
};

/// House rules. Defaults follow South Tyrolean open Watten as described by
/// watten.org and watten-suedtirol.com; see docs/games/wattn-rules.md.
struct Rules {
    int targetScore = 15;    ///< Points needed to win the match (11, 15 or 18).
    int baseValue = 2;       ///< Value of a hand before raising.
    int gespanntMargin = 2;  ///< Gestrichen at target - margin points or more.
    TrumpObligation trumpObligation = TrumpObligation::AllPlayers;
    LimitRule limitRule = LimitRule::Vier;
    int vierFoldPoints = 2;  ///< Points for the other team when "the four" are refused (some play 3).
    bool guater = true;      ///< The trump one rank above the Schlag beats even the Rechter.
    bool guaterLeadForcesTrump = true;  ///< Leading the Guater obliges others to answer trumps.
    bool weliAlwaysTrump = false;       ///< Weli counts as lowest trump (else: lowest Schell).
    /// With the Weli as Schlag (and so Rechter): the trump of this rank is the
    /// Guater. Rank::Six means there is none. Usually none or the 7. [W]
    Rank weliGuater = Rank::Six;
    bool schellAssGuaterIsWeli = false; ///< Schlag Ass with Schell trumps: the Weli is the Guater.
    bool cutterSeesBottomCard = true;   ///< The cutter may look at the bottom card (not in play).
    bool dealerSeesTopAndBottom = false;///< The dealer may look at the top and bottom card.
    /// Blindwatten: only the two announcers know Schlag and Trumpf (they show
    /// them to each other); only they must answer trumps. [W][S]
    bool blind = false;
    /// Schlagtausch: an announcer may ask to swap roles (once per hand). [W][S][Wiki]
    bool schlagSwap = true;
    /// "Bessere"/"Schönere": an announcer may ask for new cards for both
    /// announcers (once per hand). [W][S][P][Wiki]
    bool betterCards = true;
};

/// Schlag (rank) and Trumpf (suit) of the current hand.
struct Contract {
    Rank schlag;
    Suit trump;
};

/// The Guater for a contract, if any (see Rules for the regional variants).
std::optional<Card> guaterOf(const Contract& c, const Rules& rules);
/// The Rechter (Hauptschlag): the Schlag rank in the trump suit. When the
/// Schlag is 6 the Weli is the only Schlag card and therefore the Rechter.
Card rechterOf(const Contract& c);

bool isSchlag(Card card, const Contract& c);
/// Cards that count as trumps: the trump suit, Rechter, Guater, and the Weli
/// if it is always a trump.
bool isTrump(Card card, const Contract& c, const Rules& rules);

/// Strength of `card` in a trick whose first card had suit `led`. Higher wins;
/// on equal strength the earlier card wins (that is how Blinde tie). Cards
/// that are neither Schlag, trump nor of the led suit have strength 0.
int strength(Card card, const Contract& c, Suit led, const Rules& rules);

/// Index (into `played`, in play order) of the card that wins the trick.
int trickWinner(std::span<const Card> played, const Contract& c, const Rules& rules);

enum class Phase : std::uint8_t {
    AnnounceSchlag,  ///< Vorhand (left of dealer; the dealer after a Schlagtausch) names the Schlag.
    AnnounceTrump,   ///< The other announcer names the trump suit.
    Play,            ///< Current seat plays a card (or raises first).
    RaisePending,    ///< Current seat must accept or refuse a raise (or "the four").
    HandOver,        ///< Hand finished; call startHand() for the next.
    MatchOver,
    RequestPending,  ///< The other announcer must agree to or refuse a request (see Request).
};

/// What an announcer can ask the other one for before the play starts.
enum class Request : std::uint8_t {
    None,
    Better,  ///< New cards for both announcers.
    Swap,    ///< Schlagtausch: swap who names Schlag and Trumpf.
};

struct Action {
    /// Concede: the seat's team gives up the hand ("aufgeben"); the other
    /// team scores the current value.
    /// Accept and Fold also answer an announcer's request (agree / refuse).
    enum class Kind : std::uint8_t {
        AnnounceSchlag, AnnounceTrump, Play, Raise, Accept, Fold, Concede, AskBetter, AskSwap,
    };
    Kind kind;
    Card card{};
    Rank rank = Rank::Seven;
    Suit suit = Suit::Herz;

    // Value-only calls are used by public logs and older saved games.
    bool hasCard = false;
    static Action schlag(Card c) { return {Kind::AnnounceSchlag, c, c.rank, c.suit, true}; }
    static Action trump(Card c) { return {Kind::AnnounceTrump, c, c.rank, c.suit, true}; }
    static Action schlag(Rank r) { return {Kind::AnnounceSchlag, {}, r, Suit::Herz}; }
    static Action trump(Suit s) { return {Kind::AnnounceTrump, {}, Rank::Seven, s}; }
    static Action play(Card c) { return {Kind::Play, c, Rank::Seven, Suit::Herz}; }
    static Action raise() { return {Kind::Raise}; }
    static Action accept() { return {Kind::Accept}; }
    static Action fold() { return {Kind::Fold}; }
    static Action concede() { return {Kind::Concede}; }
    static Action askBetter() { return {Kind::AskBetter}; }
    static Action askSwap() { return {Kind::AskSwap}; }
};

/// Up to five cards held by one player, in the order they were dealt.
class Hand {
public:
    std::span<const Card> cards() const { return {cards_.data(), static_cast<std::size_t>(size_)}; }
    int size() const { return size_; }
    bool contains(Card c) const;
    void add(Card c);
    bool remove(Card c);
    void clear() { size_ = 0; }

private:
    std::array<Card, kHandSize> cards_{};
    int size_ = 0;
};

struct PlayedCard {
    int seat;
    Card card;
};

struct Trick {
    std::array<PlayedCard, kSeats> cards{};
    int count = 0;
    int leader = 0;
    int winner = -1;  ///< Seat that won, once complete.
};

/// Everything one seat is allowed to know. CPU players only ever see this,
/// which guarantees they cannot cheat.
struct PlayerView {
    int seat;
    int dealer;
    Phase phase;
    int currentSeat;
    std::span<const Card> hand;
    CardSet legal;               ///< Cards this seat may play right now.
    bool canRaise;               ///< This seat may raise right now.
    bool canAskBetter;           ///< This seat may ask for new cards right now.
    bool canAskSwap;             ///< This seat may ask for a Schlagtausch right now.
    Request request;             ///< Pending request (Phase::RequestPending).
    std::array<int, kSeats> handSizes;
    std::optional<Rank> schlag;  ///< Announced Schlag, if known to this seat.
    std::optional<Suit> trump;   ///< Announced trump, if known to this seat.
    bool announced;              ///< Both announcements were made (known or not).
    const Trick* trick;          ///< Current (possibly empty) trick.
    int trickNumber;             ///< 0..4
    CardSet playedCards;         ///< All cards played in completed tricks.
    std::array<int, 2> tricksWon;
    std::array<int, 2> scores;
    int handValue;
    int lastRaiseTeam;           ///< -1 if nobody has raised this hand.
    bool vierDecision;           ///< The pending decision is "the four", not a raise.
    std::span<const Card> knownOut;  ///< Cards this seat saw that are out of play (cut, or laid away).
    const Rules* rules;
};

/// Cards for each seat, for scripted deals (tutorials, tests, network replicas).
using Deal = std::array<std::array<Card, kHandSize>, kSeats>;
using HandCards = std::array<Card, kHandSize>;

/// Cards each seat may look at after the deal (cut card, dealer's peek).
struct HandPeeks {
    std::array<std::array<Card, 2>, kSeats> cards{};
    std::array<std::uint8_t, kSeats> count{};
};

/// One match of Watten between two teams.
class Game {
public:
    Game(const Rules& rules, std::uint64_t seed, int firstDealer = 0);

    /// Shuffles and deals a new hand. Valid at the start and in HandOver.
    void startHand();
    /// Makes the next startHand() deal exactly these cards (scripted games),
    /// optionally with the peeks each seat gets (else derived from the deck).
    void setNextDeal(const Deal& deal, const HandPeeks* peeks = nullptr) {
        nextDeal_ = deal;
        nextPeeks_.reset();
        if (peeks) nextPeeks_ = *peeks;
    }

    /// Network replica seen from `seat`: only that seat's cards are real; the
    /// other hands hold placeholders and the authority has validated their
    /// moves. Use applyAsReplica() for actions from the authority's log.
    void setPerspective(int seat) { perspective_ = seat; }
    int perspective() const { return perspective_; }
    /// Replica only: our new cards for the accepted request for better cards
    /// that is applied next.
    void setNewCards(const HandCards& cards) { newCards_ = cards; }
    /// Applies an action the authority already validated. `hidden`: an
    /// announcement whose value this seat may not know (Blindwatten); the
    /// tricks are then decided by `trickWinner` (the seat the authority says
    /// took the trick this play completes).
    bool applyAsReplica(int seat, const Action& action, bool hidden, int trickWinner);
    /// Whether this replica holds placeholder announcements this hand.
    bool contractHidden() const { return contractHidden_; }

    /// Applies `action` for `seat`. Returns false (and changes nothing) if the
    /// action is not legal right now.
    bool apply(int seat, const Action& action);

    bool isLegal(int seat, const Action& action) const;
    /// Cards `seat` may play now (empty unless it is their turn to play).
    CardSet legalPlays(int seat) const;
    bool canRaise(int seat) const;
    /// Whether `seat` may make this request right now.
    bool canAsk(int seat, Request request) const;

    // --- State -----------------------------------------------------------
    const Rules& rules() const { return rules_; }
    Phase phase() const { return phase_; }
    int currentSeat() const { return current_; }
    std::optional<Card> shownTo(int seat) const {
        if (!trump_) return {};
        if (seat == trumpSeat()) return schlagCard_;
        if (seat == schlagSeat()) return trumpCard_;
        return {};
    }
    int dealer() const { return dealer_; }
    /// Leads the first trick, also after a Schlagtausch.
    int vorhand() const { return nextSeat(dealer_); }
    /// Who names the Schlag and who the Trumpf (they swap in a Schlagtausch).
    int schlagSeat() const { return swapped_ ? dealer_ : vorhand(); }
    int trumpSeat() const { return swapped_ ? vorhand() : dealer_; }
    bool isAnnouncer(int seat) const { return seat == dealer_ || seat == vorhand(); }
    /// Request being decided, and who asked (-1 if nobody).
    Request request() const { return request_; }
    int requester() const { return request_ == Request::None ? -1 : (current_ == dealer_ ? vorhand() : dealer_); }
    const Hand& hand(int seat) const { return hands_[static_cast<std::size_t>(seat)]; }
    std::optional<Rank> schlag() const { return schlag_; }
    std::optional<Suit> trump() const { return trump_; }
    std::optional<Contract> contract() const;
    const Trick& trick() const { return trick_; }
    const Trick& lastTrick() const { return lastTrick_; }
    int trickNumber() const { return trickNumber_; }
    const std::array<int, 2>& tricksWon() const { return tricksWon_; }
    const std::array<int, 2>& scores() const { return scores_; }
    int handValue() const { return handValue_; }
    int lastRaiseTeam() const { return lastRaiseTeam_; }
    /// Team that won the last finished hand (-1 before), and whether by fold.
    int handWinner() const { return handWinner_; }
    bool handEndedByFold() const { return handEndedByFold_; }
    int matchWinner() const { return phase_ == Phase::MatchOver ? handWinner_ : -1; }
    bool isGespannt(int team) const;
    /// True if any team is gestrichen and the limit rule forbids raising.
    bool raisingBlocked() const;
    /// The pending RaisePending decision is "es gehen die Vier".
    bool vierDecision() const { return phase_ == Phase::RaisePending && raiser_ < 0; }
    /// Seat that raised (or -1 for "the four") while a decision is pending.
    int raiser() const { return raiser_; }
    /// Seat that cut the cards this hand (right of the dealer).
    int cutter() const { return (dealer_ + kSeats - 1) % kSeats; }
    /// Cards `seat` has seen that are out of play (cutter / dealer peeks, and
    /// an announcer's first hand after getting better cards).
    std::span<const Card> knownOut(int seat) const;
    /// Who must answer a led trump in the current hand.
    bool mustAnswerTrump(int seat) const;
    /// Whether `seat` knows Schlag and Trumpf (always, except in Blindwatten).
    bool knowsContract(int seat) const;
    int handsPlayed() const { return handsPlayed_; }

    PlayerView view(int seat) const;

private:
    void finishTrick(int winnerHint = -1);
    bool applyChecked(int seat, const Action& action);
    void finishHand(int winningTeam, bool byFold);
    void answerRequest(bool agreed);
    void dealBetterCards();

    Rules rules_;
    Rng rng_;
    Phase phase_ = Phase::HandOver;
    int dealer_;
    int current_ = 0;
    std::array<Hand, kSeats> hands_{};
    std::optional<Card> schlagCard_, trumpCard_;
    std::optional<Rank> schlag_;
    std::optional<Suit> trump_;
    Trick trick_{};
    Trick lastTrick_{};
    int trickNumber_ = 0;
    CardSet played_{};
    std::array<int, 2> tricksWon_{};
    std::array<int, 2> scores_{};
    int handValue_ = 2;
    int lastRaiseTeam_ = -1;
    int raiser_ = -1;
    int resume_ = -1;     ///< Seat to continue with after a raise decision.
    int vierDecider_ = -1;///< Seat deciding "the four" this hand, or -1.
    std::array<std::array<Card, 2 + kHandSize>, kSeats> peeks_{};
    std::array<int, kSeats> peekCount_{};
    std::optional<Deal> nextDeal_;
    std::optional<HandPeeks> nextPeeks_;
    int perspective_ = -1;
    bool contractHidden_ = false;
    std::array<Card, 2 * kHandSize> stock_{};  ///< Next cards for the announcers.
    std::optional<HandCards> newCards_;
    Request request_ = Request::None;
    bool swapped_ = false;
    bool gotBetter_ = false;
    std::uint8_t asked_ = 0;  ///< Bits: 0..3 seat asked for better cards, 4..7 for a swap.
    int handWinner_ = -1;
    bool handEndedByFold_ = false;
    int handsPlayed_ = 0;
};

}  // namespace kortnen::wattn
