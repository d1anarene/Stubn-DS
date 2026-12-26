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

std::optional<Card> guaterOf(const Contract& c, const Rules& rules) {
    if (!rules.guater) return std::nullopt;
    if (c.schlag == Rank::Six) {
        if (rules.weliGuater == Rank::Six) return std::nullopt;
        return Card{c.trump, rules.weliGuater};
    }
    if (c.schlag == Rank::Ass) {
        if (c.trump == Suit::Schelln && rules.schellAssGuaterIsWeli) return Card::weli();
        return Card{c.trump, Rank::Seven};
    }
    return Card{c.trump, static_cast<Rank>(rankValue(c.schlag) + 1)};
}

Card rechterOf(const Contract& c) {
    if (c.schlag == Rank::Six) return Card::weli();
    return Card{c.trump, c.schlag};
}

bool isSchlag(Card card, const Contract& c) { return card.rank == c.schlag; }

bool isTrump(Card card, const Contract& c, const Rules& rules) {
    if (card.suit == c.trump || card == rechterOf(c)) return true;
    if (card.isWeli() && rules.weliAlwaysTrump) return true;
    auto g = guaterOf(c, rules);
    return g && card == *g;
}

int strength(Card card, const Contract& c, Suit led, const Rules& rules) {
    if (auto g = guaterOf(c, rules); g && card == *g) return kRankGuater;
    if (card == rechterOf(c)) return kRankRechter;
    if (isSchlag(card, c)) return kRankBlind;
    if (card.isWeli() && rules.weliAlwaysTrump) return kRankTrump;  // lowest trump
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
    std::size_t next = 0;
    if (nextDeal_) {
        // Scripted deal: give the chosen cards, keep the rest as the stock.
        CardSet dealt;
        for (int s = 0; s < kSeats; ++s) {
            for (Card c : (*nextDeal_)[static_cast<std::size_t>(s)]) {
                hands_[static_cast<std::size_t>(s)].add(c);
                dealt.insert(c);
            }
        }
        std::size_t i = 0;
        for (Card c : cards::wattenDeck())
            if (dealt.contains(c)) deck[i++] = c;
        for (Card c : cards::wattenDeck())
            if (!dealt.contains(c)) deck[i++] = c;
        next = static_cast<std::size_t>(kSeats * kHandSize);
        nextDeal_.reset();
    } else {
        // Deal clockwise from Vorhand: first a packet of three, then two.
        for (int packet : {3, 2}) {
            for (int i = 0; i < kSeats; ++i) {
                Hand& h = hands_[static_cast<std::size_t>((dealer_ + 1 + i) % kSeats)];
                for (int k = 0; k < packet; ++k) h.add(deck[next++]);
            }
        }
    }

    // The stock's next cards, should the announcers get better ones. The
    // bottom card is never among them.
    for (std::size_t i = 0; i < stock_.size(); ++i) stock_[i] = deck[next + i];
    static_assert(kSeats * kHandSize + 2 * kHandSize < cards::kWattenDeckSize);

    // The cutter (right of the dealer) may look at the bottom card, which
    // stays out of play; in some places the dealer also sees the top card of
    // the remaining stock and the bottom card.
    peekCount_ = {};
    if (rules_.cutterSeesBottomCard) {
        peeks_[static_cast<std::size_t>(cutter())][0] = deck[cards::kWattenDeckSize - 1];
        peekCount_[static_cast<std::size_t>(cutter())] = 1;
    }
    if (rules_.dealerSeesTopAndBottom) {
        auto& d = peeks_[static_cast<std::size_t>(dealer_)];
        d[0] = deck[next];
        d[1] = deck[cards::kWattenDeckSize - 1];
        peekCount_[static_cast<std::size_t>(dealer_)] = 2;
    }
    if (nextPeeks_) {
        // Given by the authority (a replica cannot derive them from its deck).
        for (std::size_t s = 0; s < kSeats; ++s)
            for (std::size_t k = 0; k < 2; ++k) peeks_[s][k] = nextPeeks_->cards[s][k];
        for (int s = 0; s < kSeats; ++s)
            peekCount_[static_cast<std::size_t>(s)] = nextPeeks_->count[static_cast<std::size_t>(s)] > 2 ? 2 : nextPeeks_->count[static_cast<std::size_t>(s)];
        nextPeeks_.reset();
    }

    // "Es gehen die Vier": exactly one team gestrichen, the other >= 4 behind.
    vierDecider_ = -1;
    if (rules_.limitRule == LimitRule::Vier && isGespannt(0) != isGespannt(1)) {
        const int team = isGespannt(0) ? 0 : 1;
        if (scores_[static_cast<std::size_t>(team)] - scores_[static_cast<std::size_t>(1 - team)] >= 4) {
            // The announcer (dealer or Vorhand) of the gestrichen team decides.
            vierDecider_ = teamOf(dealer_) == team ? dealer_ : nextSeat(dealer_);
        }
    }
    resume_ = -1;

    schlagCard_.reset();
    trumpCard_.reset();
    schlag_.reset();
    trump_.reset();
    contractHidden_ = false;
    newCards_.reset();
    request_ = Request::None;
    swapped_ = false;
    gotBetter_ = false;
    asked_ = 0;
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

bool Game::raisingBlocked() const {
    return rules_.limitRule == LimitRule::Vier && (isGespannt(0) || isGespannt(1));
}

bool Game::canRaise(int seat) const {
    // Any player may raise at any time during the play, teams alternating.
    if (phase_ != Phase::Play || seat < 0 || seat >= kSeats) return false;
    const int team = teamOf(seat);
    return lastRaiseTeam_ != team && !isGespannt(team) && !raisingBlocked();
}

bool Game::canAsk(int seat, Request request) const {
    // On their turn to announce, before they do. Each announcer may ask for
    // each thing once per hand, and each is granted at most once.
    if ((phase_ != Phase::AnnounceSchlag && phase_ != Phase::AnnounceTrump) || seat != current_) return false;
    switch (request) {
        case Request::Better: return rules_.betterCards && !gotBetter_ && !(asked_ & (1u << seat));
        case Request::Swap: return rules_.schlagSwap && !swapped_ && !(asked_ & (16u << seat));
        case Request::None: default: return false;
    }
}

std::span<const Card> Game::knownOut(int seat) const {
    return {peeks_[static_cast<std::size_t>(seat)].data(), static_cast<std::size_t>(peekCount_[static_cast<std::size_t>(seat)])};
}

bool Game::knowsContract(int seat) const {
    return !rules_.blind || isAnnouncer(seat);
}

bool Game::mustAnswerTrump(int seat) const {
    if (rules_.trumpObligation == TrumpObligation::None) return false;
    // Blind players don't know the trump suit, so only announcers can be bound.
    if (rules_.blind) return isAnnouncer(seat);
    switch (rules_.trumpObligation) {
        case TrumpObligation::AllPlayers: return true;
        case TrumpObligation::AnnouncersOnly: return isAnnouncer(seat);
        case TrumpObligation::None: default: return false;
    }
}

CardSet Game::legalPlays(int seat) const {
    CardSet out;
    if (phase_ != Phase::Play || seat != current_) return out;
    const Hand& hand = hands_[static_cast<std::size_t>(seat)];
    for (Card c : hand.cards()) out.insert(c);
    if (trick_.count == 0 || !mustAnswerTrump(seat)) return out;

    const Contract c = *contract();
    const Card lead = trick_.cards[0].card;
    if (!isTrump(lead, c, rules_)) return out;
    const std::optional<Card> guater = guaterOf(c, rules_);
    if (guater && lead == *guater && !rules_.guaterLeadForcesTrump) return out;

    // Trump was led: answer with a trump or beat it with a Schlag. Rechter
    // and Guater never have to be given.
    auto exempt = [&](Card card) { return card == rechterOf(c) || (guater && card == *guater); };
    CardSet answers;
    bool obliged = false;
    for (Card card : hand.cards()) {
        if (isTrump(card, c, rules_) || isSchlag(card, c)) {
            answers.insert(card);
            if (!exempt(card)) obliged = true;
        }
    }
    return obliged ? answers : out;
}

bool Game::isLegal(int seat, const Action& a) const {
    if (seat < 0 || seat >= kSeats) return false;
    // Raising and conceding are allowed out of turn; everything else isn't.
    if (a.kind != Action::Kind::Raise && a.kind != Action::Kind::Concede && seat != current_) return false;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag:
            return phase_ == Phase::AnnounceSchlag &&
                   (!a.hasCard || (a.card.rank == a.rank && hand(seat).contains(a.card)));
        case Action::Kind::AnnounceTrump:
            return phase_ == Phase::AnnounceTrump &&
                   (!a.hasCard || (a.card.suit == a.suit && hand(seat).contains(a.card)));
        case Action::Kind::Play:
            return legalPlays(seat).contains(a.card) && hands_[static_cast<std::size_t>(seat)].contains(a.card);
        case Action::Kind::Raise:
            return canRaise(seat);
        case Action::Kind::Accept:
        case Action::Kind::Fold:
            return phase_ == Phase::RaisePending || phase_ == Phase::RequestPending;
        case Action::Kind::Concede:
            return phase_ == Phase::Play;
        case Action::Kind::AskBetter:
            return canAsk(seat, Request::Better);
        case Action::Kind::AskSwap:
            return canAsk(seat, Request::Swap);
    }
    return false;
}

bool Game::apply(int seat, const Action& a) {
    if (!isLegal(seat, a)) return false;
    return applyChecked(seat, a);
}

bool Game::applyAsReplica(int seat, const Action& a, bool hidden, int trickWinner) {
    if (perspective_ < 0 || seat == perspective_ || a.kind != Action::Kind::Play) {
        // Our own moves, and everything that depends only on public state,
        // are checked as usual; hidden announcements only for phase and turn.
        if (hidden && (a.kind == Action::Kind::AnnounceSchlag || a.kind == Action::Kind::AnnounceTrump)) {
            if (seat != current_ || !isLegal(seat, a)) return false;
            contractHidden_ = true;
            return applyChecked(seat, a);  // placeholder value, never shown
        }
        if (!isLegal(seat, a)) return false;
        // Our new cards must have arrived before we can go on.
        if (a.kind == Action::Kind::Accept && request_ == Request::Better && isAnnouncer(perspective_) && !newCards_)
            return false;
    } else {
        // Another seat's card: we cannot see its hand, the authority checked it.
        if (phase_ != Phase::Play || seat != current_ || seat < 0 || seat >= kSeats) return false;
        Hand& h = hands_[static_cast<std::size_t>(seat)];
        if (h.size() == 0 || played_.contains(a.card)) return false;
        for (int i = 0; i < trick_.count; ++i)
            if (trick_.cards[static_cast<std::size_t>(i)].card == a.card) return false;
        if (!h.contains(a.card)) {
            // Swap one placeholder for the revealed card.
            h.remove(h.cards()[static_cast<std::size_t>(h.size() - 1)]);
            h.add(a.card);
        }
    }
    if (a.kind == Action::Kind::Play && contractHidden_ && trick_.count == kSeats - 1) {
        // This card completes a trick we cannot judge: the authority says who won.
        bool inTrick = trickWinner == seat;
        for (int i = 0; i < trick_.count; ++i) inTrick |= trick_.cards[static_cast<std::size_t>(i)].seat == trickWinner;
        if (!inTrick) return false;
        hands_[static_cast<std::size_t>(seat)].remove(a.card);
        trick_.cards[static_cast<std::size_t>(trick_.count++)] = {seat, a.card};
        finishTrick(trickWinner);
        return true;
    }
    return applyChecked(seat, a);
}

bool Game::applyChecked(int seat, const Action& a) {
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag:
            schlag_ = a.rank;
            if (a.hasCard) schlagCard_ = a.card;
            phase_ = Phase::AnnounceTrump;
            current_ = trumpSeat();
            break;
        case Action::Kind::AnnounceTrump:
            trump_ = a.suit;
            if (a.hasCard) trumpCard_ = a.card;
            phase_ = Phase::Play;
            current_ = trick_.leader;
            if (vierDecider_ >= 0) {
                // The gestrichen team decides before the first card.
                phase_ = Phase::RaisePending;
                raiser_ = -1;
                resume_ = trick_.leader;
                current_ = vierDecider_;
            }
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
            resume_ = current_;
            phase_ = Phase::RaisePending;
            current_ = nextSeat(seat);  // the opponent to the raiser's left answers
            break;
        case Action::Kind::Accept:
            if (phase_ == Phase::RequestPending) {
                answerRequest(true);
                break;
            }
            if (raiser_ < 0) {
                // "Es gehen die Vier": the gestrichen team holds.
                handValue_ = 4;
                lastRaiseTeam_ = 1 - teamOf(vierDecider_);
            } else {
                ++handValue_;
                lastRaiseTeam_ = teamOf(raiser_);
            }
            phase_ = Phase::Play;
            current_ = resume_;
            raiser_ = -1;
            break;
        case Action::Kind::Fold:
            if (phase_ == Phase::RequestPending) {
                answerRequest(false);
                break;
            }
            if (raiser_ < 0) {
                // Refusing "the four": the other team scores the agreed points.
                handValue_ = rules_.vierFoldPoints;
                finishHand(1 - teamOf(vierDecider_), true);
            } else {
                // Refusing a raise concedes the hand at its value before the raise.
                finishHand(teamOf(raiser_), true);
            }
            break;
        case Action::Kind::Concede:
            finishHand(1 - teamOf(seat), true);
            break;
        case Action::Kind::AskBetter:
        case Action::Kind::AskSwap: {
            const bool better = a.kind == Action::Kind::AskBetter;
            request_ = better ? Request::Better : Request::Swap;
            asked_ = static_cast<std::uint8_t>(asked_ | ((better ? 1u : 16u) << seat));
            phase_ = Phase::RequestPending;
            current_ = seat == dealer_ ? vorhand() : dealer_;
            break;
        }
    }
    return true;
}

void Game::answerRequest(bool agreed) {
    const int asker = requester();
    if (!agreed) {
        // Everything stays as it was; the asker announces now.
        phase_ = schlag_ ? Phase::AnnounceTrump : Phase::AnnounceSchlag;
        current_ = asker;
        request_ = Request::None;
        return;
    }
    if (request_ == Request::Better) dealBetterCards();
    else swapped_ = true;
    request_ = Request::None;
    // A Schlag that was already named is taken back: both announce anew.
    schlag_.reset();
    schlagCard_.reset();
    contractHidden_ = false;
    phase_ = Phase::AnnounceSchlag;
    current_ = schlagSeat();
}

void Game::dealBetterCards() {
    gotBetter_ = true;
    // The announcers lay their cards away and get five new ones from the
    // stock, again a packet of three and one of two, Vorhand first.
    const std::array<int, 2> seats{vorhand(), dealer_};
    if (rules_.dealerSeesTopAndBottom && peekCount_[static_cast<std::size_t>(dealer_)] == 2) {
        // The top card the dealer saw is now in play.
        auto& d = peeks_[static_cast<std::size_t>(dealer_)];
        d[0] = d[1];
        peekCount_[static_cast<std::size_t>(dealer_)] = 1;
    }
    std::array<HandCards, 2> fresh{};
    std::size_t next = 0;
    for (std::size_t from : {std::size_t{0}, std::size_t{3}})
        for (HandCards& h : fresh)
            for (std::size_t k = from; k < (from == 0 ? 3u : kHandSize); ++k) h[k] = stock_[next++];
    for (std::size_t i = 0; i < seats.size(); ++i) {
        const int seat = seats[i];
        // A replica only knows its own new cards; the others stay placeholders.
        if (perspective_ >= 0 && seat != perspective_) continue;
        Hand& hand = hands_[static_cast<std::size_t>(seat)];
        // Only they know which cards they laid away.
        int& known = peekCount_[static_cast<std::size_t>(seat)];
        for (Card c : hand.cards()) peeks_[static_cast<std::size_t>(seat)][static_cast<std::size_t>(known++)] = c;
        hand.clear();
        for (Card c : perspective_ >= 0 && newCards_ ? *newCards_ : fresh[i]) hand.add(c);
    }
    newCards_.reset();
}

void Game::finishTrick(int winnerHint) {
    std::array<Card, kSeats> cards{};
    for (int i = 0; i < kSeats; ++i) cards[static_cast<std::size_t>(i)] = trick_.cards[static_cast<std::size_t>(i)].card;
    if (winnerHint >= 0) {
        trick_.winner = winnerHint;
    } else {
        const int w = trickWinner(cards, *contract(), rules_);
        trick_.winner = trick_.cards[static_cast<std::size_t>(w)].seat;
    }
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
    v.legal = legalPlays(seat);
    v.canRaise = canRaise(seat);
    v.canAskBetter = canAsk(seat, Request::Better);
    v.canAskSwap = canAsk(seat, Request::Swap);
    v.request = request_;
    for (int s = 0; s < kSeats; ++s) v.handSizes[static_cast<std::size_t>(s)] = hands_[static_cast<std::size_t>(s)].size();
    v.announced = schlag_.has_value() && trump_.has_value();
    if (knowsContract(seat)) {
        v.schlag = schlag_;
        v.trump = trump_;
    }
    v.trick = &trick_;
    v.trickNumber = trickNumber_;
    v.playedCards = played_;
    v.tricksWon = tricksWon_;
    v.scores = scores_;
    v.handValue = handValue_;
    v.lastRaiseTeam = lastRaiseTeam_;
    v.vierDecision = vierDecision();
    v.knownOut = knownOut(seat);
    v.rules = &rules_;
    return v;
}

}  // namespace kortnen::wattn
