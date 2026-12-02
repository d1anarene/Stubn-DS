#include "wattn_screen.hpp"

#include <string>

#include "art.hpp"
#include "sound.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace kortnen {

using cards::Card;
using cards::Rank;
using cards::Suit;
using stubn::gfx::Canvas;
using stubn::gfx::Point;
using stubn::gfx::Rect;
using stubn::ui::FocusList;
using stubn::ui::InputFrame;
using namespace wattn;
namespace tok = stubn::ui::tokens;
namespace col = stubn::ui::tokens::color;

namespace {

constexpr int kHeaderH = 18;

const stubn::gfx::Font& font() { return stubn::gfx::fonts::stubnSans(); }

// Positions on the top screen, relative to the local player at the bottom
// (pos 0). Play passes clockwise, so the next seat sits on the left.
Rect plaqueRect(int pos) {
    switch (pos) {
        case 0: return {98, 173, 60, 15};
        case 1: return {3, 112, 52, 15};
        case 2: return {98, 21, 60, 15};
        default: return {201, 112, 52, 15};
    }
}

Rect tableCardRect(int pos) {
    const int w = art::kTableCardW;
    const int h = art::kTableCardH;
    switch (pos) {
        case 0: return {110, 119, w, h};
        case 1: return {62, 76, w, h};
        case 2: return {110, 39, w, h};
        default: return {158, 76, w, h};
    }
}

std::string num(int v) { return std::to_string(v); }

/// Ease-out interpolation between a and b; t in [0, n].
int easeOut(int a, int b, int t, int n) {
    const int inv = n - t;
    const int p = 256 - (inv * inv * 256) / (n * n);  // 0..256, fast start, soft landing
    return a + ((b - a) * p) / 256;
}

Rect lerpRect(const Rect& from, const Rect& to, int t, int n) {
    return {easeOut(from.x, to.x, t, n), easeOut(from.y, to.y, t, n), to.w, to.h};
}

}  // namespace

// ---------------------------------------------------------------------------
// Layout

std::array<Rect, 9> WattnScreen::schlagRects() {
    std::array<Rect, 9> r{};
    for (int i = 0; i < 9; ++i) r[static_cast<std::size_t>(i)] = {12 + (i % 3) * 80, 24 + (i / 3) * 31, 72, 25};
    return r;
}

std::array<Rect, 4> WattnScreen::trumpRects() {
    std::array<Rect, 4> r{};
    for (int i = 0; i < 4; ++i) r[static_cast<std::size_t>(i)] = {10 + i * 60, 34, 54, 50};
    return r;
}

std::array<Rect, 2> WattnScreen::answerRects() { return {{{20, 52, 100, 28}, {136, 52, 100, 28}}}; }

std::array<Rect, 2> WattnScreen::pauseRects() { return {{{52, 40, 152, 28}, {52, 80, 152, 28}}}; }

Rect WattnScreen::continueRect() { return {68, 64, 120, 28}; }

Rect WattnScreen::raiseRect() { return {150, 24, 96, 26}; }

std::array<Rect, kHandSize> WattnScreen::handRects(int count) {
    std::array<Rect, kHandSize> r{};
    const int w = art::kHandCardW;
    const int gap = 6;
    const int total = count * w + (count - 1) * gap;
    const int x0 = (stubn::gfx::kScreenWidth - total) / 2;
    for (int i = 0; i < count; ++i) r[static_cast<std::size_t>(i)] = {x0 + i * (w + gap), 126, w, art::kHandCardH};
    return r;
}

// ---------------------------------------------------------------------------
// State

WattnScreen::WattnScreen()
    : schlag_(9, FocusList::Axis::Grid, 3),
      trump_(4, FocusList::Axis::Horizontal),
      hand_(kHandSize, FocusList::Axis::Horizontal),
      answer_(2, FocusList::Axis::Horizontal),
      continue_(1),
      pause_(2) {}

void WattnScreen::startLocal(std::uint64_t seed, const Rules& rules) {
    MatchSetup setup;
    setup.rules = rules;
    setup.seed = seed;
    local_.start(setup);
    start(&local_);
}

void WattnScreen::start(MatchPort* port) {
    port_ = port;
    const MatchSetup& setup = port_->match().setup();
    view_.emplace(setup.rules, setup.seed, setup.firstDealer);
    view_->startHand();
    shown_ = 0;
    submittedAt_ = 0;
    bubbles_ = {};
    timer_ = kCpuDelay;
    showTrick_ = false;
    paused_ = false;
    humanTurn_ = false;
    raisePressed_ = raiseTouch_ = false;
    anim_ = {};
    resultSound_ = false;
}

bool WattnScreen::caughtUp() const { return shown_ >= port_->match().log().size(); }

int WattnScreen::screenPos(int seat) const { return (seat - port_->localSeat() + kSeats) % kSeats; }

std::string WattnScreen::seatName(const Context& ctx, int seat) const {
    static constexpr std::string_view kNames[] = {"Vroni", "Luis", "Moidl", "Sepp"};
    if (seat == port_->localSeat()) return std::string(tr(ctx.settings.language, Text::You));
    if (port_->humanAt(seat)) {
        std::string_view name = port_->humanName(seat);
        if (!name.empty()) return std::string(name);
        return std::string(tr(ctx.settings.language, Text::Player)) + " " + std::to_string(seat + 1);
    }
    return std::string(kNames[seat]);
}

WattnScreen::Mode WattnScreen::mode() const {
    if (paused_) return Mode::Paused;
    if (showTrick_) return Mode::ShowTrick;
    const Game& g = *view_;
    if (!caughtUp()) return Mode::Waiting;
    switch (g.phase()) {
        case Phase::HandOver: return Mode::HandResult;
        case Phase::MatchOver: return Mode::MatchResult;
        default: break;
    }
    if (g.currentSeat() != port_->localSeat() || submittedAt_ != 0) return Mode::Waiting;
    switch (g.phase()) {
        case Phase::AnnounceSchlag: return Mode::ChooseSchlag;
        case Phase::AnnounceTrump: return Mode::ChooseTrump;
        case Phase::RaisePending: return Mode::AnswerRaise;
        default: return Mode::Play;
    }
}

bool WattnScreen::humanCanRaise() const { return view_->canRaise(port_->localSeat()); }

void WattnScreen::onHumanTurnStart() {
    const Game& g = *view_;
    const int me = port_->localSeat();
    hand_.setCount(g.hand(me).size());
    if (g.phase() == Phase::Play) {
        // Put the focus on the first card that may be played.
        CardSet legal = g.legalPlays(me);
        auto cards = g.hand(me).cards();
        for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
            if (legal.contains(cards[static_cast<std::size_t>(i)])) {
                hand_.setFocused(i);
                break;
            }
        }
    }
    if (g.phase() == Phase::RaisePending) answer_.setFocused(0);
}

void WattnScreen::showEntry(const LogEntry& e, Redraw& redraw) {
    Game& g = *view_;
    const int trickBefore = g.trickNumber();
    if (!applyEntry(g, e)) return;  // cannot happen with a consistent log
    ++shown_;
    if (e.seat == LogEntry::kNextHand) {
        bubbles_ = {};
    } else {
        const Action& a = e.action;
        Bubble& b = bubbles_[static_cast<std::size_t>(e.seat)];
        switch (a.kind) {
            case Action::Kind::AnnounceSchlag: b = {Bubble::Kind::Schlag, a.rank, {}, kBubbleTime}; break;
            case Action::Kind::AnnounceTrump: b = {Bubble::Kind::Trump, {}, a.suit, kBubbleTime}; break;
            case Action::Kind::Raise:
                b = {Bubble::Kind::Raise, {}, {}, kBubbleTime};
                playSfx(Sfx::Knock);  // knocking on the table is how you raise
                break;
            case Action::Kind::Accept: b = {Bubble::Kind::Accept, {}, {}, kBubbleTime}; break;
            case Action::Kind::Fold: b = {Bubble::Kind::Fold, {}, {}, kBubbleTime}; break;
            case Action::Kind::Play: playSfx(Sfx::Card); break;
            default: break;
        }
    }
    resultSound_ = resultSound_ && e.seat != LogEntry::kNextHand;
    if (g.trickNumber() > trickBefore) {
        showTrick_ = true;
        timer_ = kTrickDelay;
    } else {
        timer_ = kCpuDelay;
    }
    if (e.seat != LogEntry::kNextHand && e.action.kind == Action::Kind::Play) anim_ = {Animation::Kind::Play, 0, kPlayFrames};
    hand_.setCount(g.hand(port_->localSeat()).size());
    continue_.setFocused(0);
    humanTurn_ = false;
    redraw = {true, true};
}

void WattnScreen::submit(const Action& a, Redraw& redraw) {
    if (a.kind != Action::Kind::Play && a.kind != Action::Kind::Raise) playSfx(Sfx::Click);
    submittedAt_ = port_->match().log().size() + 1;
    port_->submit(a);
    redraw = {true, true};
}

WattnScreen::Outcome WattnScreen::update(const InputFrame& input) {
    Outcome out;
    port_->update();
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

    // Pause menu (Start). In network games the match keeps running.
    if (paused_) {
        auto r = pause_.update(input, pauseRects());
        out.redraw.bottom = out.redraw.bottom || r.changed;
        if (r.activated == 0 || input.isPressed(stubn::ui::kButtonStart) || input.isPressed(stubn::ui::kButtonB)) {
            paused_ = false;
            out.redraw = {true, true};
        } else if (r.activated == 1) {
            out.exitToMenu = true;
        }
        if (r.activated >= 0) playSfx(Sfx::Click);
        return out;
    }
    const Game& g = *view_;
    const bool resultShown = caughtUp() && !showTrick_ &&
                             (g.phase() == Phase::HandOver || g.phase() == Phase::MatchOver);
    if (input.isPressed(stubn::ui::kButtonStart) && !resultShown) {
        paused_ = true;
        pause_.setFocused(0);
        out.redraw = {true, true};
        return out;
    }

    // Cards in motion: only the top screen changes.
    if (anim_.kind != Animation::Kind::None) {
        out.redraw.top = true;
        if (++anim_.frame >= anim_.frames) {
            if (anim_.kind == Animation::Kind::Collect) {
                showTrick_ = false;
                timer_ = kCpuDelay;
                out.redraw = {true, true};
            }
            anim_ = {};
        }
        return out;
    }

    // A finished trick stays on the table for a moment (A or a tap skips),
    // then slides over to whoever won it.
    if (showTrick_) {
        if (--timer_ <= 0 || input.isPressed(stubn::ui::kButtonA) || input.touchPressed) {
            anim_ = {Animation::Kind::Collect, 0, kCollectFrames};
            playSfx(Sfx::Collect);
            out.redraw.top = true;
        }
        return out;
    }

    // Replay the log: our own actions and new hands at once, others with a
    // short "thinking" pause.
    if (!caughtUp()) {
        const LogEntry& e = log[shown_];
        const bool instant = e.seat == port_->localSeat() || e.seat == LogEntry::kNextHand;
        if (instant || --timer_ <= 0) showEntry(e, out.redraw);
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
        }
        const bool canContinue = g.phase() == Phase::MatchOver || port_->canAdvanceHand();
        if (!canContinue) return out;
        auto r = continue_.update(input, std::array{continueRect()});
        out.redraw.bottom = out.redraw.bottom || r.changed;
        if (r.activated == 0) {
            playSfx(Sfx::Click);
            if (g.phase() == Phase::MatchOver) {
                out.exitToMenu = true;
            } else {
                port_->advanceHand();
                out.redraw = {true, true};
            }
        }
        return out;
    }

    const int me = port_->localSeat();
    if (g.currentSeat() != me || submittedAt_ != 0) return out;

    if (!humanTurn_) {
        humanTurn_ = true;
        playSfx(Sfx::Turn);
        onHumanTurnStart();
        out.redraw = {true, true};
    }

    switch (g.phase()) {
        case Phase::AnnounceSchlag: {
            auto r = schlag_.update(input, schlagRects());
            out.redraw.bottom = out.redraw.bottom || r.changed;
            if (r.activated >= 0) submit(Action::schlag(static_cast<Rank>(r.activated)), out.redraw);
            break;
        }
        case Phase::AnnounceTrump: {
            auto r = trump_.update(input, trumpRects());
            out.redraw.bottom = out.redraw.bottom || r.changed;
            if (r.activated >= 0) submit(Action::trump(static_cast<Suit>(r.activated)), out.redraw);
            break;
        }
        case Phase::RaisePending: {
            auto r = answer_.update(input, answerRects());
            out.redraw.bottom = out.redraw.bottom || r.changed;
            if (r.activated == 0) submit(Action::accept(), out.redraw);
            if (r.activated == 1) submit(Action::fold(), out.redraw);
            break;
        }
        case Phase::Play: {
            // Raise: X button or tapping the Bieten button.
            if (humanCanRaise()) {
                const Rect rr = raiseRect();
                if (input.touchPressed && rr.contains(input.touch)) raiseTouch_ = true;
                bool wasPressed = raisePressed_;
                raisePressed_ = raiseTouch_ && input.touching && rr.contains(input.touch);
                if (wasPressed != raisePressed_) out.redraw.bottom = true;
                bool tapped = raiseTouch_ && input.touchReleased && rr.contains(input.touch);
                if (!input.touching) raiseTouch_ = false;
                if (tapped || input.isPressed(stubn::ui::kButtonX)) {
                    raisePressed_ = false;
                    submit(Action::raise(), out.redraw);
                    break;
                }
            }
            const int count = g.hand(me).size();
            auto rects = handRects(count);
            auto r = hand_.update(input, std::span<const Rect>(rects.data(), static_cast<std::size_t>(count)));
            out.redraw.bottom = out.redraw.bottom || r.changed;
            if (r.activated >= 0) {
                Card card = g.hand(me).cards()[static_cast<std::size_t>(r.activated)];
                if (g.isLegal(me, Action::play(card))) submit(Action::play(card), out.redraw);
            }
            break;
        }
        default:
            break;
    }
    return out;
}

// ---------------------------------------------------------------------------
// Drawing: card ranking (shown while paused)

namespace {

void drawRanking(Canvas& canvas, const Context& ctx, const Game& g) {
    const Language lang = ctx.settings.language;
    Rect panel{6, kHeaderH + 4, canvas.width() - 12, canvas.height() - kHeaderH - 8};
    canvas.fillRoundRect(panel, tok::radius::md, col::ink);
    canvas.fillRoundRect(panel.inset(1), tok::radius::md - 1, col::paper);
    stubn::gfx::drawTextIn(canvas, font(), std::string(tr(lang, Text::Paused)) + " \u00B7 " +
                                               std::string(tr(lang, Text::RankingTitle)),
                           {panel.x, panel.y + 3, panel.w, 14}, col::red);

    auto contract = g.contract();
    if (!contract) {
        stubn::gfx::drawTextIn(canvas, font(), tr(lang, Text::RankingGeneral), panel.inset(8, 24), col::ink);
        return;
    }
    const Contract c = *contract;
    const Rules& rules = g.rules();

    // Row 1: the highest cards, as cards.
    struct Slot {
        Card card;
        Text label;
    };
    std::array<Slot, 5> slots{};
    int n = 0;
    if (rules.guater) {
        if (auto gu = guaterOf(c)) slots[static_cast<std::size_t>(n++)] = {*gu, Text::Guater};
    }
    slots[static_cast<std::size_t>(n++)] = {rechterOf(c), Text::Rechter};
    if (c.schlag != Rank::Six) {
        for (int s = 0; s < cards::kSuitCount; ++s) {
            if (static_cast<Suit>(s) == c.trump) continue;
            slots[static_cast<std::size_t>(n++)] = {Card{static_cast<Suit>(s), c.schlag}, Text::Blinde};
        }
    }
    const int w = art::kTableCardW, gap = 6;
    int x = panel.x + (panel.w - (n * w + (n - 1) * gap)) / 2;
    const int y = panel.y + 20;
    for (int i = 0; i < n; ++i) {
        const Slot& sl = slots[static_cast<std::size_t>(i)];
        art::drawCard(canvas, sl.card, {x, y, w, art::kTableCardH});
        const bool firstBlind = sl.label == Text::Blinde && (i == 0 || slots[static_cast<std::size_t>(i - 1)].label != Text::Blinde);
        if (sl.label != Text::Blinde || firstBlind) {
            const int span = sl.label == Text::Blinde ? (n - i) * (w + gap) - gap : w;
            stubn::gfx::drawTextIn(canvas, font(), tr(lang, sl.label), {x, y + art::kTableCardH + 2, span, 12}, col::inkSoft);
        }
        x += w + gap;
    }

    // Row 2: remaining trumps, high to low.
    std::string trumps = std::string(tr(lang, Text::ThenTrumps)) + " ";
    const auto guater = rules.guater ? guaterOf(c) : std::nullopt;
    bool first = true;
    for (int r = cards::kRankCount - 1; r >= 0; --r) {
        Card card{c.trump, static_cast<Rank>(r)};
        if (card.rank == Rank::Six && !(c.trump == Suit::Schelln)) continue;  // only the Weli is a 6
        if (card.rank == c.schlag || (guater && card == *guater)) continue;
        if (!first) trumps += " ";
        trumps += art::rankLabel(card.rank);
        first = false;
    }
    const int ty = y + art::kTableCardH + 20;
    int tx = stubn::gfx::drawText(canvas, font(), trumps, panel.x + 10, ty, col::ink);
    art::drawSuit(canvas, c.trump, tx + 4, ty + 1);
    stubn::gfx::drawText(canvas, font(), tr(lang, Text::ThenLedSuit), panel.x + 10, ty + 18, col::ink);
}

}  // namespace

// ---------------------------------------------------------------------------
// Drawing: top screen (the table)

void WattnScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Game& g = *view_;
    const Language lang = ctx.settings.language;
    art::drawFelt(canvas);

    // Wooden rim and header with score and contract.
    canvas.fillRect({0, 0, canvas.width(), kHeaderH}, col::woodDeep);
    canvas.hline(0, kHeaderH, canvas.width(), col::woodDark);
    std::string score = std::string(tr(lang, Text::TeamUs)) + " " + num(g.scores()[0]) + " · " +
                        num(g.scores()[1]) + " " + std::string(tr(lang, Text::TeamThem));
    stubn::gfx::drawText(canvas, font(), score, 6, 3, col::paper);

    int x = canvas.width() - 6;
    std::string value = std::string(tr(lang, Text::PlayingFor)) + " " + num(g.handValue());
    x -= stubn::gfx::measureText(font(), value);
    stubn::gfx::drawText(canvas, font(), value, x, 3, col::brass);
    if (g.trump()) {
        x -= 11 + tok::space::md;
        art::drawSuit(canvas, *g.trump(), x, 4);
    }
    if (g.schlag()) {
        std::string_view label = art::rankLabel(*g.schlag());
        x -= stubn::gfx::measureText(font(), label) + tok::space::sm;
        stubn::gfx::drawText(canvas, font(), label, x, 3, col::paper);
    }

    // Seat plaques: brass for the seat to act, a little deck for the dealer.
    for (int s = 0; s < kSeats; ++s) {
        Rect p = plaqueRect(screenPos(s));
        bool active = !showTrick_ && g.currentSeat() == s &&
                      g.phase() != Phase::HandOver && g.phase() != Phase::MatchOver;
        canvas.fillRoundRect(p.translated(0, 1), tok::radius::sm, col::feltDark);
        canvas.fillRoundRect(p, tok::radius::sm, active ? col::brass : col::paper);
        stubn::gfx::drawTextIn(canvas, font(), seatName(ctx, s), p, col::ink);
        if (g.dealer() == s) {
            Rect deck{p.right() - 10, p.y - 9, 10, 13};
            art::drawCardBack(canvas, deck.translated(1, 1));
            art::drawCardBack(canvas, deck);
        }
    }

    // Cards on the table. The newest card may still be flying in from its
    // player; a finished trick may be sliding towards its winner.
    const Trick& t = showTrick_ ? g.lastTrick() : g.trick();
    for (int i = 0; i < t.count; ++i) {
        const PlayedCard& pc = t.cards[static_cast<std::size_t>(i)];
        const int pos = screenPos(pc.seat);
        Rect r = tableCardRect(pos);
        if (anim_.kind == Animation::Kind::Play && i == t.count - 1) {
            Rect from = pos == 0 ? Rect{r.x, canvas.height(), r.w, r.h}
                                 : Rect{plaqueRect(pos).center().x - r.w / 2, plaqueRect(pos).center().y - r.h / 2, r.w, r.h};
            r = lerpRect(from, r, anim_.frame, anim_.frames);
        } else if (anim_.kind == Animation::Kind::Collect) {
            Rect p = plaqueRect(screenPos(t.winner));
            Rect to{p.center().x - r.w / 2, p.center().y - r.h / 2, r.w, r.h};
            r = lerpRect(r, to, anim_.frame, anim_.frames);
        } else if (showTrick_ && pc.seat == t.winner) {
            canvas.fillRoundRect(r.inset(-2), 5, col::brass);
        }
        art::drawCard(canvas, pc.card, r);
    }

    // Speech bubbles.
    for (int s = 0; s < kSeats; ++s) {
        const Bubble& b = bubbles_[static_cast<std::size_t>(s)];
        if (b.timer <= 0) continue;
        std::string text;
        switch (b.kind) {
            case Bubble::Kind::Schlag:
                text = std::string(tr(lang, Text::Schlag)) + ": " + std::string(rankName(lang, b.rank));
                break;
            case Bubble::Kind::Trump:
                text = std::string(tr(lang, Text::Trump)) + ": " + std::string(suitName(lang, b.suit));
                break;
            case Bubble::Kind::Raise: text = std::string(tr(lang, Text::SaysRaise)); break;
            case Bubble::Kind::Accept: text = std::string(tr(lang, Text::SaysAccept)); break;
            case Bubble::Kind::Fold: text = std::string(tr(lang, Text::SaysFold)); break;
            default: continue;
        }
        Rect p = plaqueRect(screenPos(s));
        int w = stubn::gfx::measureText(font(), text) + 10;
        Rect r{p.center().x - w / 2, p.bottom() + 4, w, 15};
        if (screenPos(s) == 0) r.y = p.y - 19;
        r.x = std::max(2, std::min(r.x, canvas.width() - 2 - w));
        canvas.fillRoundRect(r, tok::radius::sm, col::ink);
        canvas.fillRoundRect(r.inset(1), tok::radius::sm - 1, col::white);
        stubn::gfx::drawTextIn(canvas, font(), text, r, col::ink);
    }

    // Results.
    const bool handOver = g.phase() == Phase::HandOver || g.phase() == Phase::MatchOver;
    if (handOver && !showTrick_) {
        const bool usWon = g.handWinner() == teamOf(port_->localSeat());
        const bool match = g.phase() == Phase::MatchOver;
        Rect panel{36, 58, 184, 74};
        canvas.fillRoundRect(panel.translated(0, 3), tok::radius::md, col::feltDark);
        canvas.fillRoundRect(panel, tok::radius::md, col::ink);
        canvas.fillRoundRect(panel.inset(1), tok::radius::md - 1, col::paper);
        Text headline = match ? (usWon ? Text::MatchWon : Text::MatchLost) : (usWon ? Text::HandWon : Text::HandLost);
        stubn::gfx::drawTextIn(canvas, font(), tr(lang, headline), {panel.x, panel.y + 8, panel.w, 20},
                               usWon ? col::red : col::inkSoft, stubn::gfx::Align::Center, match ? 1 : 1);
        const int us = teamOf(port_->localSeat());
        std::string detail = match ? num(g.scores()[static_cast<std::size_t>(us)]) + " : " +
                                         num(g.scores()[static_cast<std::size_t>(1 - us)])
                                   : "+" + num(g.handValue()) + " " + std::string(tr(lang, Text::Points));
        stubn::gfx::drawTextIn(canvas, font(), detail, {panel.x, panel.y + 32, panel.w, 30}, col::ink,
                               stubn::gfx::Align::Center, 2);
    }

    if (paused_) drawRanking(canvas, ctx, g);
}

// ---------------------------------------------------------------------------
// Drawing: bottom screen (hand and decisions)

void WattnScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Game& g = *view_;
    const Language lang = ctx.settings.language;
    const Mode m = mode();
    const int me = port_->localSeat();
    art::drawFelt(canvas);

    // Status line.
    std::string status;
    switch (m) {
        case Mode::ChooseSchlag: status = std::string(tr(lang, Text::ChooseSchlag)); break;
        case Mode::ChooseTrump:
            status = std::string(tr(lang, Text::ChooseTrump)) + " (" + std::string(tr(lang, Text::Schlag)) + ": " +
                     std::string(rankName(lang, *g.schlag())) + ")";
            break;
        case Mode::Play: status = std::string(tr(lang, Text::PlayACard)); break;
        case Mode::AnswerRaise:
            status = std::string(tr(lang, Text::OpponentsRaise)) + " " + num(g.handValue() + 1);
            break;
        case Mode::Waiting:
            if (g.currentSeat() == me || g.phase() == Phase::HandOver || g.phase() == Phase::MatchOver) break;
            status = seatName(ctx, g.currentSeat()) + " " + std::string(tr(lang, Text::IsThinking)) + "…";
            break;
        default: break;
    }
    if (!status.empty()) {
        canvas.fillRect({0, 0, canvas.width(), 17}, col::feltDark);
        stubn::gfx::drawTextIn(canvas, font(), status, {0, 1, canvas.width(), 16}, col::paper);
    }

    // The hand.
    auto cards = g.hand(me).cards();
    const int count = static_cast<int>(cards.size());
    auto rects = handRects(count);
    const CardSet legal = g.legalPlays(me);
    for (int i = 0; i < count; ++i) {
        Rect r = rects[static_cast<std::size_t>(i)];
        const bool interactive = m == Mode::Play;
        const bool focused = interactive && hand_.focused() == i;
        const bool pressed = interactive && hand_.pressed() == i;
        if (focused) r = r.translated(0, pressed ? -4 : -8);
        if (focused) canvas.fillRoundRect(r.inset(-2), 5, col::brass);
        art::drawCard(canvas, cards[static_cast<std::size_t>(i)], r);
        if (interactive && !legal.contains(cards[static_cast<std::size_t>(i)])) canvas.tint(r, col::feltDark, 120);
    }

    // Decisions.
    using stubn::ui::ButtonVariant;
    switch (m) {
        case Mode::ChooseSchlag: {
            auto rs = schlagRects();
            for (int i = 0; i < 9; ++i)
                stubn::ui::drawButton(canvas, rs[static_cast<std::size_t>(i)], rankName(lang, static_cast<Rank>(i)),
                                      ButtonVariant::Secondary, {schlag_.focused() == i, schlag_.pressed() == i});
            break;
        }
        case Mode::ChooseTrump: {
            auto rs = trumpRects();
            for (int i = 0; i < 4; ++i) {
                Rect r = rs[static_cast<std::size_t>(i)];
                const bool pressed = trump_.pressed() == i;
                stubn::ui::drawButton(canvas, r, "", ButtonVariant::Secondary, {trump_.focused() == i, pressed});
                const int sink = pressed ? 2 : 0;
                art::drawSuit(canvas, static_cast<Suit>(i), r.x + (r.w - 22) / 2, r.y + 5 + sink, 2);
                stubn::gfx::drawTextIn(canvas, font(), suitName(lang, static_cast<Suit>(i)),
                                       {r.x, r.y + 30 + sink, r.w, 12}, col::ink);
            }
            break;
        }
        case Mode::AnswerRaise: {
            auto rs = answerRects();
            stubn::ui::drawButton(canvas, rs[0], tr(lang, Text::Accept), ButtonVariant::Primary,
                                  {answer_.focused() == 0, answer_.pressed() == 0});
            stubn::ui::drawButton(canvas, rs[1], tr(lang, Text::Fold), ButtonVariant::Secondary,
                                  {answer_.focused() == 1, answer_.pressed() == 1});
            break;
        }
        case Mode::Play:
            if (humanCanRaise()) {
                std::string label = std::string(tr(lang, Text::Raise)) + " " + num(g.handValue() + 1);
                Rect r = raiseRect();
                stubn::ui::drawButton(canvas, r, label, ButtonVariant::Primary, {false, raisePressed_});
                stubn::ui::drawButtonHint(canvas, 12, r.y + 7, "X", tr(lang, Text::Raise), col::paper, col::paper,
                                          col::feltDark);
            }
            break;
        case Mode::HandResult:
        case Mode::MatchResult:
            if (m == Mode::HandResult && !port_->canAdvanceHand()) break;
            stubn::ui::drawButton(canvas, continueRect(),
                                  tr(lang, m == Mode::MatchResult ? Text::ToMenu : Text::Continue),
                                  ButtonVariant::Primary, {continue_.focused() == 0, continue_.pressed() == 0});
            break;
        case Mode::Paused: {
            canvas.tint(canvas.bounds(), col::ink, 120);
            auto rs = pauseRects();
            stubn::ui::drawButton(canvas, rs[0], tr(lang, Text::Resume), ButtonVariant::Primary,
                                  {pause_.focused() == 0, pause_.pressed() == 0});
            stubn::ui::drawButton(canvas, rs[1], tr(lang, Text::ToMenu), ButtonVariant::Secondary,
                                  {pause_.focused() == 1, pause_.pressed() == 1});
            break;
        }
        default:
            break;
    }
}

}  // namespace kortnen
