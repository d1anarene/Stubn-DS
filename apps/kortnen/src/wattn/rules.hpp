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

/// When players must answer a led trump ("Trumpfzwang").
enum class TrumpObligation : std::uint8_t {
    Always,          ///< Whenever trump is led (common South Tyrolean rule).
    FirstTrickOnly,  ///< Only in the first trick of a hand.
    Never,           ///< No obligations at all.
};

/// House rules. Defaults follow the most common South Tyrolean conventions.
struct Rules {
    int targetScore = 15;   ///< Points needed to win the match.
    int baseValue = 2;      ///< Value of a hand before raising.
    int gespanntMargin = 2; ///< A team with >= target - margin points is "gespannt" and may not raise.
    TrumpObligation trumpObligation = TrumpObligation::Always;
    bool guater = true;     ///< The trump one rank above the Schlag is the highest card.
};

/// Schlag (rank) and Trumpf (suit) of the current hand.
struct Contract {
    Rank schlag;
    Suit trump;
};

/// The Guater for a contract, if any: the trump one rank above the Schlag
/// (trump 7 when the Schlag is Ass; none when the Weli/6 is the Schlag).
std::optional<Card> guaterOf(const Contract& c);
/// The Rechter (Hauptschlag): the Schlag rank in the trump suit. When the
/// Schlag is 6 the Weli is the only Schlag card and therefore the Rechter.
Card rechterOf(const Contract& c);

bool isSchlag(Card card, const Contract& c);
/// Trump-suit cards, including Rechter and Guater.
bool isTrump(Card card, const Contract& c);

/// Strength of `card` in a trick whose first card had suit `led`. Higher wins;
/// on equal strength the earlier card wins (that is how Blinde tie). Cards
/// that are neither Schlag, trump nor of the led suit have strength 0.
int strength(Card card, const Contract& c, Suit led, const Rules& rules);

/// Index (into `played`, in play order) of the card that wins the trick.
int trickWinner(std::span<const Card> played, const Contract& c, const Rules& rules);

enum class Phase : std::uint8_t {
    AnnounceSchlag,  ///< Vorhand (left of dealer) names the Schlag.
    AnnounceTrump,   ///< Dealer names the trump suit.
    Play,            ///< Current seat plays a card (or raises first).
    RaisePending,    ///< Current seat must accept or refuse a raise.
    HandOver,        ///< Hand finished; call startHand() for the next.
    MatchOver,
};

struct Action {
    enum class Kind : std::uint8_t { AnnounceSchlag, AnnounceTrump, Play, Raise, Accept, Fold };
    Kind kind;
    Card card{};
    Rank rank = Rank::Seven;
    Suit suit = Suit::Herz;

    static Action schlag(Rank r) { return {Kind::AnnounceSchlag, {}, r, Suit::Herz}; }
    static Action trump(Suit s) { return {Kind::AnnounceTrump, {}, Rank::Seven, s}; }
    static Action play(Card c) { return {Kind::Play, c, Rank::Seven, Suit::Herz}; }
    static Action raise() { return {Kind::Raise}; }
    static Action accept() { return {Kind::Accept}; }
    static Action fold() { return {Kind::Fold}; }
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
    std::array<int, kSeats> handSizes;
    std::optional<Rank> schlag;  ///< Announced Schlag, if any.
    std::optional<Suit> trump;   ///< Announced trump, if any.
    const Trick* trick;          ///< Current (possibly empty) trick.
    int trickNumber;             ///< 0..4
    CardSet playedCards;         ///< All cards played in completed tricks.
    std::array<int, 2> tricksWon;
    std::array<int, 2> scores;
    int handValue;
    int lastRaiseTeam;           ///< -1 if nobody has raised this hand.
    const Rules* rules;
};

/// One match of Watten between two teams.
class Game {
public:
    Game(const Rules& rules, std::uint64_t seed, int firstDealer = 0);

    /// Shuffles and deals a new hand. Valid at the start and in HandOver.
    void startHand();

    /// Applies `action` for `seat`. Returns false (and changes nothing) if the
    /// action is not legal right now.
    bool apply(int seat, const Action& action);

    bool isLegal(int seat, const Action& action) const;
    /// Cards `seat` may play now (empty unless it is their turn to play).
    CardSet legalPlays(int seat) const;
    bool canRaise(int seat) const;

    // --- State -----------------------------------------------------------
    const Rules& rules() const { return rules_; }
    Phase phase() const { return phase_; }
    int currentSeat() const { return current_; }
    int dealer() const { return dealer_; }
    int vorhand() const { return nextSeat(dealer_); }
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
    int handsPlayed() const { return handsPlayed_; }

    PlayerView view(int seat) const;

private:
    void finishTrick();
    void finishHand(int winningTeam, bool byFold);

    Rules rules_;
    Rng rng_;
    Phase phase_ = Phase::HandOver;
    int dealer_;
    int current_ = 0;
    std::array<Hand, kSeats> hands_{};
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
    int handWinner_ = -1;
    bool handEndedByFold_ = false;
    int handsPlayed_ = 0;
};

}  // namespace kortnen::wattn
