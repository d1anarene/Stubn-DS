#include "wattn_screen.hpp"

#include <string>

#include "art.hpp"
#include "help_strings.hpp"
#include "sound.hpp"
#include "stubn/ui/theme.hpp"

namespace kortnen {

using cards::Card;
using cards::Rank;
using cards::Suit;
using stubn::gfx::Rect;
using stubn::ui::FocusList;
using stubn::ui::InputFrame;
using namespace wattn;

// ---------------------------------------------------------------------------
// Layout

std::array<Rect, 2> WattnScreen::answerRects() { return {{{20, 56, 100, 28}, {136, 56, 100, 28}}}; }

std::array<Rect, WattnScreen::kPauseItems> WattnScreen::pauseRects() {
    std::array<Rect, kPauseItems> r{};
    for (int i = 0; i < kPauseItems; ++i) r[static_cast<std::size_t>(i)] = {44, 8 + i * 27, 168, 24};
    return r;
}

std::array<Rect, WattnScreen::kResultItems> WattnScreen::resultRects() {
    std::array<Rect, kResultItems> r{};
    for (int i = 0; i < kResultItems; ++i) r[static_cast<std::size_t>(i)] = {44, 40 + i * 34, 168, 28};
    return r;
}

Rect WattnScreen::continueRect() { return {68, 64, 120, 28}; }

Rect WattnScreen::raiseRect() { return {150, 34, 96, 26}; }

std::array<Rect, 2> WattnScreen::askRects() { return {{{8, 78, 116, 24}, {132, 78, 116, 24}}}; }

Rect WattnScreen::openTrickRect(bool ours, int i) {
    // One below the other: the top edge of each card shows rank and suit.
    return {ours ? 176 : 39, 131 + i * 15, art::kTableCardW, art::kTableCardH};
}

Rect WattnScreen::helpButtonRect() { return {230, 3, 24, 22}; }

Rect WattnScreen::coachRect() { return {6, 4, 244, 112}; }

std::array<Rect, kHandSize> WattnScreen::handRects(int count) {
    std::array<Rect, kHandSize> r{};
    const int w = art::kHandCardW;
    const int gap = 4;
    const int total = count * w + (count - 1) * gap;
    const int x0 = (stubn::gfx::kScreenWidth - total) / 2;
    for (int i = 0; i < count; ++i) r[static_cast<std::size_t>(i)] = {x0 + i * (w + gap), 125, w, art::kHandCardH};
    return r;
}

Rect WattnScreen::plaqueRect(int pos) {
    switch (pos) {
        case 0: return {98, 173, 60, 15};
        case 1: return {3, 112, 52, 15};
        case 2: return {98, 34, 60, 15};
        default: return {201, 112, 52, 15};
    }
}

Rect WattnScreen::tableCardRect(int pos) {
    const int w = art::kTableCardW;
    const int h = art::kTableCardH;
    switch (pos) {
        case 0: return {108, 115, w, h};
        case 1: return {60, 73, w, h};
        case 2: return {108, 52, w, h};
        default: return {156, 73, w, h};
    }
}

// ---------------------------------------------------------------------------
// State

WattnScreen::WattnScreen()
    : hand_(kHandSize, FocusList::Axis::Horizontal),
      answer_(2, FocusList::Axis::Horizontal),
      continue_(1),
      pause_(kPauseItems),
      results_(kResultItems) {}

void WattnScreen::startLocal(std::uint64_t seed, const Rules& rules) {
    MatchSetup setup;
    setup.rules = rules;
    setup.seed = seed;
    local_.start(setup);
    start(&local_);
}

void WattnScreen::start(MatchPort* port, TableGuide* guide) {
    port_ = port;
    tutorial_ = guide;
    const MatchSetup& setup = port_->match().setup();
    view_.emplace(setup.rules, setup.seed, setup.firstDealer);
    view_->setPerspective(setup.perspective);
    if (!setup.deals.empty()) view_->setNextDeal(setup.deals[0], setup.peeks.empty() ? nullptr : &setup.peeks[0]);
    view_->startHand();
    shown_ = 0;
    revealFrames_ = 0;
    counterpart_.reset();
    submittedAt_ = 0;
    bubbles_ = {};
    timer_ = cpuDelay_;
    showTrick_ = false;
    paused_ = false;
    handTricks_.clear();
    results_.setFocused(0);
    helpOpen_ = false;
    humanTurn_ = false;
    raisePressed_ = raiseTouch_ = false;
    askTouch_ = askPressed_ = -1;
    anim_ = {};
    startDeal();
    resultSound_ = false;
    handAnnounced_ = false;
    selected_ = -1;
    trickLine_.clear();
    coach_.clear();
}

stubn::theme::CardMotion WattnScreen::tableMotion(const Trick& t, int i, std::uint32_t& tick) const {
    using stubn::theme::CardMotion;
    const PlayedCard& pc = t.cards[static_cast<std::size_t>(i)];
    if (anim_.kind == Animation::Kind::Collect || (anim_.kind == Animation::Kind::Play && i == t.count - 1)) {
        tick = 0;  // in flight: still picture
        return CardMotion::Idle;
    }
    if (showTrick_ && pc.seat == t.winner) {
        tick = ticks_ - trickShownAt_;
        return CardMotion::Winning;
    }
    const std::uint32_t landed = landedAt_[static_cast<std::size_t>(pc.seat)];
    tick = ticks_ >= landed ? ticks_ - landed : 0;
    return CardMotion::Played;
}

stubn::theme::CardMotion WattnScreen::handMotion(int i, std::uint32_t& tick) const {
    using stubn::theme::CardMotion;
    if (anim_.kind == Animation::Kind::Deal) {
        tick = 0;
        return CardMotion::Idle;
    }
    const bool focused = mode() == Mode::Play && (hand_.focused() == i || selected_ == i);
    // Offsets per card, so the figures don't blink in unison.
    tick = ticks_ + static_cast<std::uint32_t>(i) * 53u;
    return focused ? CardMotion::Selected : CardMotion::Idle;
}

std::uint32_t WattnScreen::tableAnimKey() const {
    const Game& g = *view_;
    const Trick& t = showTrick_ ? g.lastTrick() : g.trick();
    std::uint32_t key = 0;
    for (int i = 0; i < t.count; ++i) {
        std::uint32_t tick = 0;
        const auto motion = tableMotion(t, i, tick);
        key = key * 131u + art::cardAnimationKey(t.cards[static_cast<std::size_t>(i)].card, motion, tick);
    }
    return key;
}

std::uint32_t WattnScreen::handAnimKey() const {
    auto cards = view_->hand(port_->localSeat()).cards();
    std::uint32_t key = 0;
    for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
        std::uint32_t tick = 0;
        const auto motion = handMotion(i, tick);
        key = key * 131u + art::cardAnimationKey(cards[static_cast<std::size_t>(i)], motion, tick);
    }
    return key;
}

void WattnScreen::startDeal() {
    // Cards slide into the hand one by one (cancelled if animations are off).
    anim_ = {Animation::Kind::Deal, 0, kDealStep * wattn::kHandSize};
}

void WattnScreen::applyPace(const Context& ctx) {
    const Speed speed = tutorial_ ? Speed::Normal : ctx.settings.speed;
    cpuDelay_ = cpuDelayFrames(speed);
    static constexpr int kTrickFrames[] = {120, 75, 40, 20};  // slow, normal, fast, instant
    trickDelay_ = kTrickFrames[static_cast<int>(speed)];
    manualTricks_ = ctx.settings.manualTricks || tutorial_;
    animate_ = ctx.settings.animations && speed != Speed::Instant;
}

bool WattnScreen::awaitingTrickConfirm() const { return showTrick_ && anim_.kind == Animation::Kind::None && manualTricks_; }

bool WattnScreen::knowsContract() const { return view_->knowsContract(port_->localSeat()); }

bool WattnScreen::caughtUp() const { return shown_ >= port_->match().log().size(); }

int WattnScreen::screenPos(int seat) const { return (seat - port_->localSeat() + kSeats) % kSeats; }

std::string WattnScreen::seatName(Language lang, int seat) const {
    static constexpr std::string_view kNames[] = {"Vroni", "Luis", "Moidl", "Sepp"};
    if (seat == port_->localSeat()) return std::string(tr(lang, Text::You));
    if (port_->humanAt(seat)) {
        std::string_view name = port_->humanName(seat);
        if (!name.empty()) return std::string(name);
        return std::string(tr(lang, Text::Player)) + " " + std::to_string(seat + 1);
    }
    return std::string(kNames[seat]);
}

TableGuide* WattnScreen::activeGuide(const Context& ctx) {
    if (tutorial_) return tutorial_;
    return ctx.settings.assist ? &assistant_ : nullptr;
}

TableGuide::Env WattnScreen::env(const Context& ctx, const SeatNamer& namer) {
    return {*view_, port_->localSeat(), ctx.settings.language, coach_, namer,
            [this](int seat) { return plaqueOfSeat(seat); }};
}

WattnScreen::Mode WattnScreen::mode() const {
    if (revealFrames_) return Mode::Reveal;
    if (paused_) return Mode::Paused;
    if (coach_.active()) return Mode::Coaching;
    if (showTrick_) return Mode::ShowTrick;
    const Game& g = *view_;
    if (!caughtUp()) return Mode::Waiting;
    switch (g.phase()) {
        case Phase::HandOver: return Mode::HandResult;
        case Phase::MatchOver: return Mode::MatchResult;
        default: break;
    }
    if (g.currentSeat() != port_->localSeat() || submittedAt_ != 0) return Mode::Waiting;
    // The turn starts on the next update (sound, focus, explanations).
    if (!humanTurn_) return Mode::Waiting;
    switch (g.phase()) {
        case Phase::AnnounceSchlag: return Mode::ChooseSchlag;
        case Phase::AnnounceTrump: return Mode::ChooseTrump;
        case Phase::RaisePending: return Mode::AnswerRaise;
        case Phase::RequestPending: return Mode::AnswerRequest;
        default: return Mode::Play;
    }
}

bool WattnScreen::humanCanRaise() const {
    return caughtUp() && submittedAt_ == 0 && view_->canRaise(port_->localSeat()) && allowed(Action::raise());
}

bool WattnScreen::humanCanAsk(Request r) const {
    return caughtUp() && submittedAt_ == 0 && view_->canAsk(port_->localSeat(), r) &&
           allowed(r == Request::Better ? Action::askBetter() : Action::askSwap());
}

bool WattnScreen::firstTrickOpen() const {
    // While it is still shown or collected it is on the table itself.
    return !handTricks_.empty() && !(showTrick_ && handTricks_.size() == 1);
}

bool WattnScreen::allowed(const Action& a) const {
    if (!tutorial_) return true;
    auto req = tutorial_->required(*view_, port_->localSeat());
    if (!req) return true;
    if (req->kind != a.kind) return false;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag: return req->rank == a.rank;
        case Action::Kind::AnnounceTrump: return req->suit == a.suit;
        case Action::Kind::Play: return req->card == a.card;
        default: return true;
    }
}

void WattnScreen::onHumanTurnStart(const Context& ctx) {
    const Game& g = *view_;
    const int me = port_->localSeat();
    hand_.setCount(g.hand(me).size());
    if (g.phase() == Phase::AnnounceSchlag || g.phase() == Phase::AnnounceTrump) hand_.setFocused(0);
    selected_ = -1;
    if (g.phase() == Phase::Play) {
        // Put the focus on the first card that may be played (or the required one).
        CardSet legal = g.legalPlays(me);
        auto cards = g.hand(me).cards();
        for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
            const Card c = cards[static_cast<std::size_t>(i)];
            if (legal.contains(c) && allowed(Action::play(c))) {
                hand_.setFocused(i);
                break;
            }
        }
    }
    if (g.phase() == Phase::RaisePending || g.phase() == Phase::RequestPending) answer_.setFocused(0);
    if (tutorial_) {
        if (auto req = tutorial_->required(g, me)) {
            if (req->kind == Action::Kind::AnnounceSchlag || req->kind == Action::Kind::AnnounceTrump) {
                auto cards = g.hand(me).cards();
                for (std::size_t i = 0; i < cards.size(); ++i)
                    if (cards[i] == req->card) hand_.setFocused(static_cast<int>(i));
            }
            if (req->kind == Action::Kind::Fold) answer_.setFocused(1);
        }
    }
    if (TableGuide* guide = activeGuide(ctx)) {
        const SeatNamer namer = [&](int s) { return seatName(ctx.settings.language, s); };
        guide->onHumanTurn(env(ctx, namer));
    }
}

void WattnScreen::showEntry(const LogEntry& e, Redraw& redraw, const Context& ctx) {
    Game& g = *view_;
    const int trickBefore = g.trickNumber();
    const Request request = g.request();
    if (!applyEntry(g, e, port_->match().setup())) return;  // cannot happen with a consistent log
    ++shown_;
    if (e.seat == LogEntry::kNextHand) {
        bubbles_ = {};
        handAnnounced_ = false;
        trickLine_.clear();
        handTricks_.clear();
        startDeal();
    } else {
        const Action& a = e.action;
        Bubble& b = bubbles_[static_cast<std::size_t>(e.seat)];
        switch (a.kind) {
            case Action::Kind::AnnounceSchlag: b = {Bubble::Kind::Schlag, a.rank, {}, kBubbleTime}; break;
            case Action::Kind::AnnounceTrump:
                b = {Bubble::Kind::Trump, {}, a.suit, kBubbleTime};
                counterpart_ = e.shownCard ? e.shownCard : g.shownTo(port_->localSeat());
                if (counterpart_) {
                    revealFrames_ = 108;
                    helpOpen_ = false;
                    bubbles_ = {};
                }
                break;
            case Action::Kind::Raise:
                b = {Bubble::Kind::Raise, {}, {}, kBubbleTime};
                playSfx(Sfx::Knock);  // knocking on the table is how you raise
                break;
            case Action::Kind::AskBetter: b = {Bubble::Kind::AskBetter, {}, {}, kBubbleTime}; break;
            case Action::Kind::AskSwap: b = {Bubble::Kind::AskSwap, {}, {}, kBubbleTime}; break;
            case Action::Kind::Accept:
                b = {request == Request::None ? Bubble::Kind::Accept : Bubble::Kind::Agree, {}, {}, kBubbleTime};
                // Our new cards slide in like a fresh deal.
                if (request == Request::Better && g.isAnnouncer(port_->localSeat())) startDeal();
                break;
            case Action::Kind::Fold:
                b = {request == Request::None ? Bubble::Kind::Fold : Bubble::Kind::Refuse, {}, {}, kBubbleTime};
                break;
            case Action::Kind::Concede: b = {Bubble::Kind::Concede, {}, {}, kBubbleTime}; break;
            case Action::Kind::Play: playSfx(Sfx::Card); break;
        }
    }
    resultSound_ = resultSound_ && e.seat != LogEntry::kNextHand;
    const SeatNamer namer = [&](int s) { return seatName(ctx.settings.language, s); };
    TableGuide* guide = activeGuide(ctx);
    if (g.trickNumber() > trickBefore) {
        showTrick_ = true;
        trickShownAt_ = ticks_;
        timer_ = trickDelay_;
        handTricks_.push_back(g.lastTrick());
        const TrickExplanation why = explainTrick(g.lastTrick(), *g.contract(), g.rules());
        // Explain why only with help on, and never reveal a hidden contract.
        if ((ctx.settings.assist || tutorial_) && knowsContract()) {
            trickLine_ = trickText(ctx.settings.language, why, namer(why.winnerSeat));
        } else {
            trickLine_ = format(help(ctx.settings.language, Help::TrickUnknown), namer(why.winnerSeat));
        }
        if (guide) guide->onTrickShown(env(ctx, namer), why);
    } else {
        timer_ = cpuDelay_;
    }
    if (guide) guide->onEntryShown(env(ctx, namer), e);
    if (e.seat != LogEntry::kNextHand && e.action.kind == Action::Kind::Play) {
        if (animate_) anim_ = {Animation::Kind::Play, 0, kPlayFrames};
        // The figure bows once it has landed.
        landedAt_[static_cast<std::size_t>(e.seat)] = ticks_ + (animate_ ? kPlayFrames : 0);
    }
    hand_.setCount(g.hand(port_->localSeat()).size());
    continue_.setFocused(0);
    humanTurn_ = false;
    selected_ = -1;
    redraw = {true, true};
}

void WattnScreen::submit(const Action& a, Redraw& redraw) {
    if (a.kind != Action::Kind::Play && a.kind != Action::Kind::Raise) playSfx(Sfx::Click);
    submittedAt_ = port_->match().log().size() + 1;
    port_->submit(a);
    selected_ = -1;
    redraw = {true, true};
}

void WattnScreen::handleRaiseButton(const InputFrame& input, Outcome& out) {
    if (!humanCanRaise()) {
        raisePressed_ = raiseTouch_ = false;
        return;
    }
    const Rect rr = raiseRect();
    if (input.touchPressed && rr.contains(input.touch)) raiseTouch_ = true;
    const bool wasPressed = raisePressed_;
    raisePressed_ = raiseTouch_ && input.touching && rr.contains(input.touch);
    if (wasPressed != raisePressed_) out.redraw.bottom = true;
    const bool tapped = raiseTouch_ && input.touchReleased && rr.contains(input.touch);
    if (!input.touching) raiseTouch_ = false;
    if (tapped || input.isPressed(stubn::ui::kButtonX)) {
        raisePressed_ = false;
        submit(Action::raise(), out.redraw);
    }
}

void WattnScreen::handleAskButtons(const InputFrame& input, Outcome& out) {
    static constexpr Request kRequests[] = {Request::Better, Request::Swap};
    static constexpr std::uint32_t kButtons[] = {stubn::ui::kButtonX, stubn::ui::kButtonY};
    const auto rects = askRects();
    const int wasPressed = askPressed_;
    int chosen = -1;
    askPressed_ = -1;
    for (int i = 0; i < 2; ++i) {
        const auto n = static_cast<std::size_t>(i);
        if (!humanCanAsk(kRequests[n])) continue;
        const bool inside = rects[n].contains(input.touch);
        if (input.touchPressed && inside) askTouch_ = i;
        if (askTouch_ == i && inside && input.touching) askPressed_ = i;
        if ((askTouch_ == i && inside && input.touchReleased) || input.isPressed(kButtons[n])) chosen = i;
    }
    if (!input.touching) askTouch_ = -1;
    if (askPressed_ != wasPressed) out.redraw.bottom = true;
    if (chosen < 0) return;
    askPressed_ = -1;
    submit(chosen == 0 ? Action::askBetter() : Action::askSwap(), out.redraw);
}

void WattnScreen::handleCard(const InputFrame& input, Outcome& out) {
    const Game& g = *view_;
    const int me = port_->localSeat();
    if (g.phase() == Phase::Play) handleRaiseButton(input, out);
    else handleAskButtons(input, out);
    if (submittedAt_ != 0) return;

    const int count = g.hand(me).size();
    auto rects = handRects(count);
    const int focusBefore = hand_.focused();
    auto r = hand_.update(input, std::span<const Rect>(rects.data(), static_cast<std::size_t>(count)));
    out.redraw.bottom = out.redraw.bottom || r.changed;
    if (hand_.focused() != focusBefore && !input.touchReleased) selected_ = -1;
    if (r.activated < 0) return;

    const Card card = g.hand(me).cards()[static_cast<std::size_t>(r.activated)];
    // A tap first selects a card so it can be inspected; tapping the same
    // card again plays it. The A button plays the focused card directly.
    if (input.touchReleased && selected_ != r.activated) {
        selected_ = r.activated;
        out.redraw.bottom = true;
        return;
    }
    const Action choice = g.phase() == Phase::AnnounceSchlag ? Action::schlag(card)
                        : g.phase() == Phase::AnnounceTrump ? Action::trump(card)
                                                            : Action::play(card);
    if (g.isLegal(me, choice) && allowed(choice)) {
        submit(choice, out.redraw);
    } else {
        selected_ = r.activated;  // show why it can't be played
        out.redraw.bottom = true;
    }
}

WattnScreen::Outcome WattnScreen::update(const InputFrame& input, Context& ctx) {
    Outcome out;
    ++ticks_;
    port_->update();
    assistOn_ = ctx.settings.assist || tutorial_;
    applyPace(ctx);
    // Living figures: redraw a screen only when one of its pictures changes.
    if (const std::uint32_t k = tableAnimKey(); k != topAnimKey_) {
        topAnimKey_ = k;
        out.redraw.top = true;
    }
    if (const std::uint32_t k = handAnimKey(); k != bottomAnimKey_) {
        bottomAnimKey_ = k;
        out.redraw.bottom = true;
    }
    if (const ResultCheck c = port_->resultCheck(); c != shownCheck_) {
        shownCheck_ = c;
        out.redraw = {true, true};
    }
    const bool finished = caughtUp() && view_->phase() == Phase::MatchOver;
    if (!port_->connected() && !finished) {
        out.exitToMenu = true;
        out.connectionLost = true;
        return out;
    }
    const auto& log = port_->match().log();
    if (submittedAt_ != 0 && log.size() >= submittedAt_) submittedAt_ = 0;

    for (Bubble& b : bubbles_) {
        if (b.timer > 0 && --b.timer == 0) out.redraw.top = true;
    }
    const SeatNamer namer = [&](int s) { return seatName(ctx.settings.language, s); };
    TableGuide* guide = activeGuide(ctx);

    // Tell the guide about a freshly dealt hand once it's in the player's hand.
    if (!handAnnounced_ && caughtUp() && anim_.kind != Animation::Kind::Deal) {
        handAnnounced_ = true;
        if (guide) guide->onHandShown(env(ctx, namer));
    }

    // Stop local playback even if the authority has already played the lead.
    if (revealFrames_ > 0) {
        if (--revealFrames_ == 0) {
            counterpart_.reset();
            out.redraw = {true, true};
        }
        return out;
    }

    // Explanations come first: everything waits until they are read.
    {
        auto c = coach_.update(input);
        if (c.changed) out.redraw = {true, true};
        if (coach_.active() || c.dismissed) return out;
        if (auto rr = requiredRect(); rr && stubn::ui::highlightPulseChanged(coach_.frame())) out.redraw.bottom = true;
    }

    // Pause menu (Start). In network games the match keeps running.
    if (paused_) {
        auto r = pause_.update(input, pauseRects());
        out.redraw.bottom = out.redraw.bottom || r.changed;
        if (r.activated >= 0) playSfx(Sfx::Click);
        const bool local = port_->savable();
        if (r.activated == kResume || input.isPressed(stubn::ui::kButtonStart) || input.isPressed(stubn::ui::kButtonB)) {
            paused_ = false;
            out.redraw = {true, true};
        } else if (r.activated == kPauseSettings) {
            out.openSettings = true;  // the match stays paused meanwhile
        } else if (r.activated == kRestart && (local || tutorial_)) {
            out.restart = true;
        } else if (r.activated == kSaveExit && local && ctx.canSave) {
            out.saveAndExit = true;
        } else if (r.activated == kConcede) {
            if (caughtUp() && view_->phase() == Phase::Play && !tutorial_) {
                paused_ = false;
                submit(Action::concede(), out.redraw);
            }
        } else if (r.activated == kToMenu) {
            out.exitToMenu = true;
        }
        return out;
    }
    const Game& g = *view_;
    const bool resultShown = caughtUp() && !showTrick_ && anim_.kind == Animation::Kind::None &&
                             (g.phase() == Phase::HandOver || g.phase() == Phase::MatchOver);
    if (input.isPressed(stubn::ui::kButtonStart) && !resultShown) {
        paused_ = true;
        pause_.setFocused(0);
        out.redraw = {true, true};
        return out;
    }
    // Help overlay: SELECT or the "?" button.
    const bool helpTapped = input.touchPressed && helpButtonRect().contains(input.touch);
    if (input.isPressed(stubn::ui::kButtonSelect) || helpTapped) {
        helpOpen_ = !helpOpen_;
        playSfx(Sfx::Click);
        out.redraw = {true, true};
        return out;
    }

    // Cards in motion: only the top screen changes (the hand while dealing).
    if (anim_.kind == Animation::Kind::Deal && !animate_) anim_ = {};
    if (anim_.kind != Animation::Kind::None) {
        out.redraw.top = true;
        if (anim_.kind == Animation::Kind::Deal) {
            out.redraw.bottom = true;
            if (anim_.frame % kDealStep == 0) playSfx(Sfx::Card);
        }
        if (++anim_.frame >= anim_.frames) {
            if (anim_.kind == Animation::Kind::Collect) {
                showTrick_ = false;
                timer_ = cpuDelay_;
                out.redraw = {true, true};
            }
            anim_ = {};
        }
        return out;
    }

    // A finished trick stays on the table for a moment (A or a tap skips),
    // then slides over to whoever won it.
    if (showTrick_) {
        // Manual confirmation waits for A or a tap; otherwise the trick
        // stays visible for the chosen time (A or a tap skip it).
        const bool confirmed = input.isPressed(stubn::ui::kButtonA) || input.touchPressed;
        if (!manualTricks_) --timer_;
        if (confirmed || (!manualTricks_ && timer_ <= 0)) {
            playSfx(Sfx::Collect);
            if (animate_) {
                anim_ = {Animation::Kind::Collect, 0, kCollectFrames};
            } else {
                showTrick_ = false;
                timer_ = cpuDelay_;
            }
            out.redraw = {true, true};
        } else if (stubn::ui::highlightPulseChanged(coach_.frame())) {
            out.redraw.top = true;  // the winning card pulses
        }
        return out;
    }

    // Replay the log: our own actions and new hands at once, others with a
    // short "thinking" pause. Bieten is possible meanwhile.
    if (!caughtUp()) {
        const LogEntry& e = log[shown_];
        const bool instant = e.seat == port_->localSeat() || e.seat == LogEntry::kNextHand;
        if (instant || --timer_ <= 0) showEntry(e, out.redraw, ctx);
        return out;
    }

    if (resultShown) {
        if (!resultSound_) {
            resultSound_ = true;
            const bool won = g.handWinner() == teamOf(port_->localSeat());
            playSfx(won ? Sfx::Win : Sfx::Lose);
            if (g.phase() == Phase::MatchOver) {
                out.matchEnded = true;
                out.matchWon = won;
            }
            if (guide) guide->onResultShown(env(ctx, namer));
            out.redraw = {true, true};
            return out;
        }
        if (g.phase() == Phase::MatchOver) {
            // Match result: rematch, change settings or back to the menu.
            auto r = results_.update(input, resultRects());
            out.redraw.bottom = out.redraw.bottom || r.changed;
            const bool local = port_->savable() || tutorial_;
            if (r.activated >= 0) playSfx(Sfx::Click);
            if (r.activated == kRematch && local) out.rematch = true;
            if (r.activated == kChangeSettings && port_->savable()) out.changeSettings = true;
            if (r.activated == kResultMenu) out.exitToMenu = true;
            return out;
        }
        if (!port_->canAdvanceHand()) return out;
        auto r = continue_.update(input, std::array{continueRect()});
        out.redraw.bottom = out.redraw.bottom || r.changed;
        if (r.activated == 0) {
            playSfx(Sfx::Click);
            port_->advanceHand();
            out.redraw = {true, true};
        }
        return out;
    }

    const int me = port_->localSeat();
    if (g.currentSeat() != me || submittedAt_ != 0) {
        // Not our turn: raising is still allowed.
        if (g.phase() == Phase::Play) handleRaiseButton(input, out);
        return out;
    }

    if (!humanTurn_) {
        humanTurn_ = true;
        playSfx(Sfx::Turn);
        onHumanTurnStart(ctx);
        out.redraw = {true, true};
        if (coach_.active()) return out;
    }

    switch (g.phase()) {
        case Phase::AnnounceSchlag:
        case Phase::AnnounceTrump:
            handleCard(input, out);
            break;
        case Phase::RequestPending:
        case Phase::RaisePending: {
            auto r = answer_.update(input, answerRects());
            out.redraw.bottom = out.redraw.bottom || r.changed;
            if (r.activated == 0 && allowed(Action::accept())) submit(Action::accept(), out.redraw);
            if (r.activated == 1 && allowed(Action::fold())) submit(Action::fold(), out.redraw);
            break;
        }
        case Phase::Play:
            handleCard(input, out);
            break;
        default:
            break;
    }
    return out;
}

std::optional<wattn::Advice> WattnScreen::visibleTip(const Context& ctx) const {
    if (!(ctx.settings.assist || tutorial_)) return std::nullopt;
    if (tutorial_ && !tutorial_->showsAdvice()) return std::nullopt;
    const Mode m = mode();
    if (m != Mode::ChooseSchlag && m != Mode::ChooseTrump && m != Mode::Play && m != Mode::AnswerRaise &&
        m != Mode::AnswerRequest)
        return std::nullopt;
    if (tutorial_) {
        if (auto req = tutorial_->required(*view_, port_->localSeat())) {
            auto advice = currentAdvice(*view_, port_->localSeat());
            if (advice && advice->action.kind == req->kind) {
                advice->action = *req;
                return advice;
            }
            return std::nullopt;
        }
    }
    return currentAdvice(*view_, port_->localSeat());
}

std::optional<Rect> WattnScreen::requiredRect() const {
    if (!tutorial_ || !view_ || !port_) return std::nullopt;
    auto req = tutorial_->required(*view_, port_->localSeat());
    if (!req) return std::nullopt;
    const Mode m = mode();
    switch (req->kind) {
        case Action::Kind::AnnounceSchlag:
        case Action::Kind::AnnounceTrump: {
            if (m != Mode::ChooseSchlag && m != Mode::ChooseTrump) break;
            const auto cards = view_->hand(port_->localSeat()).cards();
            for (std::size_t i = 0; i < cards.size(); ++i)
                if (cards[i] == req->card) return handRects(kHandSize)[i].translated(0, hand_.focused() == static_cast<int>(i) ? -8 : 0);
            break;
        }
        case Action::Kind::Accept:
            if (m == Mode::AnswerRaise) return answerRects()[0];
            break;
        case Action::Kind::Fold:
            if (m == Mode::AnswerRaise) return answerRects()[1];
            break;
        case Action::Kind::Raise:
            if (humanCanRaise()) return raiseRect();
            break;
        case Action::Kind::Play: {
            if (m != Mode::Play) break;
            auto cards = view_->hand(port_->localSeat()).cards();
            auto rects = handRects(static_cast<int>(cards.size()));
            for (std::size_t i = 0; i < cards.size(); ++i)
                if (cards[i] == req->card) return rects[i].translated(0, hand_.focused() == static_cast<int>(i) ? -8 : 0);
            break;
        }
        default:
            break;
    }
    return std::nullopt;
}

}  // namespace kortnen
