#include "wattn/rules.hpp"

namespace kortnen::wattn {

namespace {

constexpr int kRankGuater = 700;
constexpr int kRankRechter = 600;
constexpr int kRankBlind = 500;
constexpr int kRankTrump = 300;
constexpr int kRankLed = 100;

int rankValue(Rank r) { return static_cast<int>(r); }

}  // namespace

// ---------------------------------------------------------------------------
// Card ranking

std::optional<Card> guaterOf(const Contract& c) {
    if (c.schlag == Rank::Six) return std::nullopt;
    Rank above = c.schlag == Rank::Ass ? Rank::Seven : static_cast<Rank>(rankValue(c.schlag) + 1);
    return Card{c.trump, above};
}

Card rechterOf(const Contract& c) {
    if (c.schlag == Rank::Six) return Card::weli();
    return Card{c.trump, c.schlag};
}

bool isSchlag(Card card, const Contract& c) { return card.rank == c.schlag; }

bool isTrump(Card card, const Contract& c) {
    return card.suit == c.trump || card == rechterOf(c);
}

int strength(Card card, const Contract& c, Suit led, const Rules& rules) {
    if (rules.guater) {
        if (auto g = guaterOf(c); g && card == *g) return kRankGuater;
    }
    if (card == rechterOf(c)) return kRankRechter;
    if (isSchlag(card, c)) return kRankBlind;
    if (card.suit == c.trump) return kRankTrump + rankValue(card.rank);
    if (card.suit == led) return kRankLed + rankValue(card.rank);
    return 0;
}

int trickWinner(std::span<const Card> played, const Contract& c, const Rules& rules) {
    if (played.empty()) return -1;
    const Suit led = played[0].suit;
    int best = 0;
    int bestStrength = strength(played[0], c, led, rules);
    for (std::size_t i = 1; i < played.size(); ++i) {
        int s = strength(played[i], c, led, rules);
        if (s > bestStrength) {  // strict: on ties (Blinde) the earlier card wins
            best = static_cast<int>(i);
            bestStrength = s;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
// Hand

bool Hand::contains(Card c) const {
    for (Card h : cards()) {
        if (h == c) return true;
    }
    return false;
}

void Hand::add(Card c) {
    if (size_ < kHandSize) cards_[static_cast<std::size_t>(size_++)] = c;
}

bool Hand::remove(Card c) {
    for (int i = 0; i < size_; ++i) {
        if (cards_[static_cast<std::size_t>(i)] == c) {
            for (int j = i + 1; j < size_; ++j) cards_[static_cast<std::size_t>(j - 1)] = cards_[static_cast<std::size_t>(j)];
            --size_;
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Game

Game::Game(const Rules& rules, std::uint64_t seed, int firstDealer)
    : rules_(rules), rng_(seed), dealer_(firstDealer % kSeats) {}

std::optional<Contract> Game::contract() const {
    if (!schlag_ || !trump_) return std::nullopt;
    return Contract{*schlag_, *trump_};
}

bool Game::isGespannt(int team) const {
    return scores_[static_cast<std::size_t>(team)] >= rules_.targetScore - rules_.gespanntMargin;
}

void Game::startHand() {
    if (phase_ != Phase::HandOver) return;
    if (handsPlayed_ > 0) dealer_ = nextSeat(dealer_);

    auto deck = cards::wattenDeck();
    rng_.shuffle(std::span<Card>(deck));

    for (Hand& h : hands_) h.clear();
    // Deal clockwise from Vorhand: first a packet of three, then two.
    std::size_t next = 0;
    for (int packet : {3, 2}) {
        for (int i = 0; i < kSeats; ++i) {
            Hand& h = hands_[static_cast<std::size_t>((dealer_ + 1 + i) % kSeats)];
            for (int k = 0; k < packet; ++k) h.add(deck[next++]);
        }
    }

    schlag_.reset();
    trump_.reset();
    trick_ = Trick{};
    lastTrick_ = Trick{};
    trickNumber_ = 0;
    played_ = CardSet{};
    tricksWon_ = {0, 0};
    handValue_ = rules_.baseValue;
    lastRaiseTeam_ = -1;
    raiser_ = -1;
    handWinner_ = -1;
    handEndedByFold_ = false;
    phase_ = Phase::AnnounceSchlag;
    current_ = vorhand();
    trick_.leader = vorhand();
}

bool Game::canRaise(int seat) const {
    if (phase_ != Phase::Play || seat != current_) return false;
    const int team = teamOf(seat);
    return lastRaiseTeam_ != team && !isGespannt(team);
}

CardSet Game::legalPlays(int seat) const {
    CardSet out;
    if (phase_ != Phase::Play || seat != current_) return out;
    const Hand& hand = hands_[static_cast<std::size_t>(seat)];
    for (Card c : hand.cards()) out.insert(c);
    if (trick_.count == 0) return out;

    const Contract c = *contract();
    const bool obligation =
        rules_.trumpObligation == TrumpObligation::Always ||
        (rules_.trumpObligation == TrumpObligation::FirstTrickOnly && trickNumber_ == 0);
    if (!obligation || !isTrump(trick_.cards[0].card, c)) return out;

    // Trump was led: answer with a trump or a Schlag if you hold one that you
    // are obliged to give. Rechter and Guater never have to be given.
    const std::optional<Card> guater = rules_.guater ? guaterOf(c) : std::nullopt;
    auto exempt = [&](Card card) { return card == rechterOf(c) || (guater && card == *guater); };
    CardSet answers;
    bool obliged = false;
    for (Card card : hand.cards()) {
        if (isTrump(card, c) || isSchlag(card, c)) {
            answers.insert(card);
            if (!exempt(card)) obliged = true;
        }
    }
    return obliged ? answers : out;
}

bool Game::isLegal(int seat, const Action& a) const {
    if (seat != current_) return false;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag:
            return phase_ == Phase::AnnounceSchlag;
        case Action::Kind::AnnounceTrump:
            return phase_ == Phase::AnnounceTrump;
        case Action::Kind::Play:
            return legalPlays(seat).contains(a.card) && hands_[static_cast<std::size_t>(seat)].contains(a.card);
        case Action::Kind::Raise:
            return canRaise(seat);
        case Action::Kind::Accept:
        case Action::Kind::Fold:
            return phase_ == Phase::RaisePending;
    }
    return false;
}

bool Game::apply(int seat, const Action& a) {
    if (!isLegal(seat, a)) return false;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag:
            schlag_ = a.rank;
            phase_ = Phase::AnnounceTrump;
            current_ = dealer_;
            break;
        case Action::Kind::AnnounceTrump:
            trump_ = a.suit;
            phase_ = Phase::Play;
            current_ = trick_.leader;
            break;
        case Action::Kind::Play:
            hands_[static_cast<std::size_t>(seat)].remove(a.card);
            trick_.cards[static_cast<std::size_t>(trick_.count++)] = {seat, a.card};
            if (trick_.count == kSeats) {
                finishTrick();
            } else {
                current_ = nextSeat(seat);
            }
            break;
        case Action::Kind::Raise:
            raiser_ = seat;
            phase_ = Phase::RaisePending;
            current_ = nextSeat(seat);  // first opponent to the left answers
            break;
        case Action::Kind::Accept:
            ++handValue_;
            lastRaiseTeam_ = teamOf(raiser_);
            phase_ = Phase::Play;
            current_ = raiser_;
            raiser_ = -1;
            break;
        case Action::Kind::Fold:
            // Refusing a raise concedes the hand at its value before the raise.
            finishHand(teamOf(raiser_), true);
            break;
    }
    return true;
}

void Game::finishTrick() {
    const Contract c = *contract();
    std::array<Card, kSeats> cards{};
    for (int i = 0; i < kSeats; ++i) cards[static_cast<std::size_t>(i)] = trick_.cards[static_cast<std::size_t>(i)].card;
    const int w = trickWinner(cards, c, rules_);
    trick_.winner = trick_.cards[static_cast<std::size_t>(w)].seat;
    for (Card card : cards) played_.insert(card);

    const int team = teamOf(trick_.winner);
    ++tricksWon_[static_cast<std::size_t>(team)];
    lastTrick_ = trick_;
    ++trickNumber_;

    if (tricksWon_[static_cast<std::size_t>(team)] >= kTricksToWin) {
        finishHand(team, false);
        return;
    }
    const int leader = trick_.winner;
    trick_ = Trick{};
    trick_.leader = leader;
    current_ = leader;
}

void Game::finishHand(int winningTeam, bool byFold) {
    scores_[static_cast<std::size_t>(winningTeam)] += handValue_;
    handWinner_ = winningTeam;
    handEndedByFold_ = byFold;
    raiser_ = -1;
    ++handsPlayed_;
    phase_ = scores_[static_cast<std::size_t>(winningTeam)] >= rules_.targetScore ? Phase::MatchOver
                                                                                  : Phase::HandOver;
}

PlayerView Game::view(int seat) const {
    PlayerView v{};
    v.seat = seat;
    v.dealer = dealer_;
    v.phase = phase_;
    v.currentSeat = current_;
    v.hand = hands_[static_cast<std::size_t>(seat)].cards();
    for (int s = 0; s < kSeats; ++s) v.handSizes[static_cast<std::size_t>(s)] = hands_[static_cast<std::size_t>(s)].size();
    v.schlag = schlag_;
    v.trump = trump_;
    v.trick = &trick_;
    v.trickNumber = trickNumber_;
    v.playedCards = played_;
    v.tricksWon = tricksWon_;
    v.scores = scores_;
    v.handValue = handValue_;
    v.lastRaiseTeam = lastRaiseTeam_;
    v.rules = &rules_;
    return v;
}

}  // namespace kortnen::wattn
