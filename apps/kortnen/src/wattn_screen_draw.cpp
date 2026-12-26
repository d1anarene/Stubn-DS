// Drawing for the Wattn table (see wattn_screen.cpp for state and input).

#include <string>

#include "art.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"
#include "wattn_screen.hpp"

namespace kortnen {

using cards::Card;
using cards::Rank;
using cards::Suit;
using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::Rect;
using namespace wattn;
namespace tok = stubn::ui::tokens;
namespace col = stubn::ui::tokens::color;

namespace {

constexpr int kHeaderH = WattnScreen::kHeaderH;

const stubn::gfx::Font& font() { return stubn::gfx::fonts::stubnSans(); }

std::string num(int v) { return std::to_string(v); }

using art::drawTeamMark;
using art::teamColor;

/// Ease-out interpolation between a and b; t in [0, n].
int easeOut(int a, int b, int t, int n) {
    const int inv = n - t;
    const int p = 256 - (inv * inv * 256) / (n * n);  // 0..256, fast start, soft landing
    return a + ((b - a) * p) / 256;
}

Rect lerpRect(const Rect& from, const Rect& to, int t, int n) {
    return {easeOut(from.x, to.x, t, n), easeOut(from.y, to.y, t, n), to.w, to.h};
}

constexpr std::uint16_t kStarRows[] = {
    0b0001000000000000, 0b0001000000000000, 0b1111111000000000, 0b0111110000000000,
    0b0011100000000000, 0b0110110000000000, 0b1100011000000000,
};

/// Marks the recommended option.
void drawTipStar(Canvas& canvas, int x, int y) {
    canvas.drawMaskOutlined({7, 7, kStarRows}, x, y, col::brass, col::ink);
}

void drawRanking(Canvas& canvas, Language lang, const Game& g) {
    Rect panel{6, kHeaderH + 4, canvas.width() - 12, canvas.height() - kHeaderH - 8};
    canvas.fillRoundRect(panel, tok::radius::md, col::ink);
    canvas.fillRoundRect(panel.inset(1), tok::radius::md - 1, col::paper);
    stubn::gfx::drawTextIn(canvas, font(),
                           std::string(tr(lang, Text::Paused)) + " · " + std::string(tr(lang, Text::RankingTitle)),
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
    if (auto gu = guaterOf(c, rules)) slots[static_cast<std::size_t>(n++)] = {*gu, Text::Guater};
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
        const bool firstBlind =
            sl.label == Text::Blinde && (i == 0 || slots[static_cast<std::size_t>(i - 1)].label != Text::Blinde);
        if (sl.label != Text::Blinde || firstBlind) {
            const int span = sl.label == Text::Blinde ? (n - i) * (w + gap) - gap : w;
            stubn::gfx::drawTextIn(canvas, font(), tr(lang, sl.label), {x, y + art::kTableCardH + 2, span, 12},
                                   col::inkSoft);
        }
        x += w + gap;
    }

    // Row 2: remaining trumps, high to low.
    std::string trumps = std::string(tr(lang, Text::ThenTrumps)) + " ";
    const auto guater = guaterOf(c, rules);
    bool first = true;
    for (int r = cards::kRankCount - 1; r >= 0; --r) {
        Card card{c.trump, static_cast<Rank>(r)};
        if (card.rank == Rank::Six && c.trump != Suit::Schelln) continue;  // only the Weli is a 6
        if (card.rank == c.schlag || (guater && card == *guater)) continue;
        if (!first) trumps += " ";
        trumps += art::rankLabel(card.rank);
        first = false;
    }
    if (rules.weliAlwaysTrump && c.trump != Suit::Schelln && c.schlag != Rank::Six) trumps += " W";
    const int ty = y + art::kTableCardH + 20;
    const int tx = stubn::gfx::drawText(canvas, font(), trumps, panel.x + 10, ty, col::ink);
    art::drawSuit(canvas, c.trump, tx + 4, ty + 1);
    stubn::gfx::drawText(canvas, font(), tr(lang, Text::ThenLedSuit), panel.x + 10, ty + 18, col::ink);
}

}  // namespace

// ---------------------------------------------------------------------------
// Top screen: the table

void WattnScreen::drawHeader(Canvas& canvas, Language lang) const {
    const Game& g = *view_;
    canvas.fillRect({0, 0, canvas.width(), kHeaderH}, tok::evening::night);
    canvas.hline(0, 15, canvas.width(), tok::evening::line);
    canvas.hline(0, kHeaderH, canvas.width(), col::woodDark);
    const int us = teamOf(port_->localSeat());
    const auto score = [&](int team) { return g.scores()[static_cast<std::size_t>(team)]; };
    const auto tricks = [&](int team) { return g.tricksWon()[static_cast<std::size_t>(team)]; };

    // Row 1: match score (left) and what this round is worth (right).
    int x = 5;
    drawTeamMark(canvas, x, 3, false);
    x = stubn::gfx::drawText(canvas, font(), std::string(tr(lang, Text::TeamThem)), x + 13, 1, col::paper);
    x = stubn::gfx::drawText(canvas, font(), num(score(1 - us)), x + 5, 1, col::white);
    x = stubn::gfx::drawText(canvas, font(), ":", x + 4, 1, col::woodLight);
    x = stubn::gfx::drawText(canvas, font(), num(score(us)), x + 4, 1, col::white);
    x = stubn::gfx::drawText(canvas, font(), std::string(tr(lang, Text::TeamUs)), x + 5, 1, col::paper);
    drawTeamMark(canvas, x + 4, 3, true);
    const std::string goal = "/ " + num(g.rules().targetScore);
    stubn::gfx::drawText(canvas, font(), goal, x + 20, 1, col::woodLight);
    const std::string value = std::string(tr(lang, Text::PlayingFor)) + " " + num(g.handValue());
    stubn::gfx::drawText(canvas, font(), value, canvas.width() - 5 - stubn::gfx::measureText(font(), value), 1, col::brass);

    // Row 2: tricks of this round and how many more we need (left), contract (right).
    const bool live = g.phase() != Phase::HandOver && g.phase() != Phase::MatchOver;
    std::string trickLine = std::string(tr(lang, Text::Tricks)) + " " + num(tricks(1 - us)) + ":" + num(tricks(us));
    x = stubn::gfx::drawText(canvas, font(), trickLine, 5, 16, col::paper) + 6;
    for (int p = 0; p < kTricksToWin; ++p) {
        canvas.fillRoundRect({x, 19, 6, 6}, 2, p < tricks(us) ? teamColor(true) : col::woodDark);
        x += 9;
    }
    if (live && tricks(us) < kTricksToWin) {
        stubn::gfx::drawText(canvas, font(), format(tr(lang, Text::StillNeeded), num(kTricksToWin - tricks(us))), x + 4,
                             16, col::brass);
    }
    int rx = canvas.width() - 5;
    if (g.trump() || g.schlag()) {
        const bool known = knowsContract();
        if (g.trump()) {
            rx -= 11;
            if (known) {
                art::drawSuit(canvas, *g.trump(), rx, 17);
            } else {
                stubn::gfx::drawTextIn(canvas, font(), "?", {rx, 16, 11, 12}, col::paper);
            }
        }
        if (g.schlag()) {
            const std::string label = std::string(tr(lang, Text::Schlag)) + " " + (known ? art::rankLabel(*g.schlag()) : "?");
            rx -= stubn::gfx::measureText(font(), label) + tok::space::sm;
            stubn::gfx::drawText(canvas, font(), label, rx, 16, col::paper);
        }
    }
}

void WattnScreen::drawCardCounts(Canvas& canvas) const {
    // A little fan of card backs shows how many cards each other player holds.
    const Game& g = *view_;
    for (int s = 0; s < kSeats; ++s) {
        const int pos = screenPos(s);
        if (pos == 0) continue;
        const int n = g.hand(s).size();
        const Rect p = plaqueRect(pos);
        int x = pos == 2 ? p.right() + 6 : p.center().x - (n * 4 + 3) / 2;
        const int y = pos == 2 ? p.y + 2 : p.bottom() + 3;
        for (int i = 0; i < n; ++i) {
            const Rect b{x + i * 4, y, 7, 10};
            canvas.fillRect(b, col::ink);
            canvas.fillRect(b.inset(1), col::red);
            canvas.vline(b.x + 3, b.y + 2, 6, col::brass);
        }
    }
}

namespace {
struct RoleSpots {
    Rect chip;  ///< Schlag / Trumpf call
    Rect deck;  ///< dealer
};
/// Where a seat's role indicators go, by screen position.
RoleSpots roleSpots(int pos) {
    const Rect p = WattnScreen::plaqueRect(pos);
    switch (pos) {
        case 0: return {{p.x - 18, p.y, 14, 14}, {p.right() + 5, p.y + 1, 10, 13}};
        case 1: return {{p.x, p.y - 17, 14, 14}, {p.x + 18, p.y - 16, 10, 13}};
        case 2: return {{p.x - 18, p.y, 14, 14}, {p.x - 33, p.y + 1, 10, 13}};
        default: return {{p.right() - 14, p.y - 17, 14, 14}, {p.right() - 30, p.y - 16, 10, 13}};
    }
}
}  // namespace

void WattnScreen::drawPlaques(Canvas& canvas, Language lang) const {
    const Game& g = *view_;
    const bool handLive = g.phase() != Phase::HandOver && g.phase() != Phase::MatchOver;
    const int us = teamOf(port_->localSeat());
    for (int s = 0; s < kSeats; ++s) {
        const Rect p = plaqueOfSeat(s);
        const bool active = handLive && !showTrick_ && g.currentSeat() == s;
        const bool trickWinner = showTrick_ && anim_.kind == Animation::Kind::None && g.lastTrick().winner == s;
        if (trickWinner) canvas.fillRoundRect(p.inset(-2), tok::radius::sm + 2, (coach_.frame() / 16) % 2 ? col::red : col::white);
        canvas.fillRoundRect(p.translated(0, 1), tok::radius::sm, col::feltDark);
        canvas.fillRoundRect(p, tok::radius::sm, active ? tok::evening::mint : col::paper);
        // Team mark (shape and colour) on the left, name in the rest.
        drawTeamMark(canvas, p.x + 3, p.y + 3, teamOf(s) == us);
        stubn::gfx::drawTextIn(canvas, font(), seatName(lang, s), {p.x + 12, p.y, p.w - 14, p.h}, col::ink);

        // The dealer has a little deck; announcers get a chip with their
        // call. Both sit next to the plaque, never on it.
        const RoleSpots spots = roleSpots(screenPos(s));
        if (g.dealer() == s) {
            art::drawCardBack(canvas, spots.deck.translated(1, 1));
            art::drawCardBack(canvas, spots.deck);
        }
        const bool callsSchlag = s == g.schlagSeat();
        const bool callsTrump = s == g.trumpSeat();
        if (!callsSchlag && !callsTrump) continue;
        const bool announcing = handLive && g.currentSeat() == s &&
                                ((callsSchlag && g.phase() == Phase::AnnounceSchlag) ||
                                 (callsTrump && g.phase() == Phase::AnnounceTrump));
        const bool hasCall = callsSchlag ? g.schlag().has_value() : g.trump().has_value();
        if (!hasCall && !announcing) continue;
        const Rect chip = spots.chip;
        canvas.fillRoundRect(chip, 3, col::ink);
        canvas.fillRoundRect(chip.inset(1), 2, col::white);
        if (!hasCall || !knowsContract()) {
            stubn::gfx::drawTextIn(canvas, font(), hasCall ? "!" : "?", chip, col::red);
        } else if (callsSchlag) {
            stubn::gfx::drawTextIn(canvas, font(), art::rankLabel(*g.schlag()), chip, col::ink);
        } else {
            art::drawSuit(canvas, *g.trump(), chip.x + 1, chip.y + 1);
        }
    }
}

void WattnScreen::drawFirstTrick(Canvas& canvas) const {
    // The first trick stays face up for everyone; the later ones don't.
    if (!firstTrickOpen()) return;
    const Trick& t = handTricks_.front();
    const bool ours = teamOf(t.winner) == teamOf(port_->localSeat());
    drawTeamMark(canvas, ours ? 222 : 25, 145, ours);
    for (int i = 0; i < t.count; ++i) {
        const PlayedCard& pc = t.cards[static_cast<std::size_t>(i)];
        const Rect r = openTrickRect(ours, i);
        if (pc.seat == t.winner) canvas.fillRoundRect(r.inset(-1), 4, col::red);
        art::drawCard(canvas, pc.card, r);
        if (pc.seat == t.winner) canvas.strokeRect(r.inset(1), col::brass);
    }
}

void WattnScreen::drawTrick(Canvas& canvas) const {
    const Game& g = *view_;
    // The newest card may still be flying in from its player; a finished
    // trick may be sliding towards its winner.
    const Trick& t = showTrick_ ? g.lastTrick() : g.trick();
    for (int i = 0; i < t.count; ++i) {
        const PlayedCard& pc = t.cards[static_cast<std::size_t>(i)];
        const int pos = screenPos(pc.seat);
        Rect r = tableCardRect(pos);
        if (anim_.kind == Animation::Kind::Play && i == t.count - 1) {
            const Rect pl = plaqueRect(pos);
            Rect from = pos == 0 ? Rect{r.x, canvas.height(), r.w, r.h}
                                 : Rect{pl.center().x - r.w / 2, pl.center().y - r.h / 2, r.w, r.h};
            r = lerpRect(from, r, anim_.frame, anim_.frames);
        } else if (anim_.kind == Animation::Kind::Collect) {
            // The first trick stays open next to the winners, the others go away.
            const Rect p = plaqueOfSeat(t.winner);
            const Rect to = handTricks_.size() == 1
                                ? openTrickRect(teamOf(t.winner) == teamOf(port_->localSeat()), i)
                                : Rect{p.center().x - r.w / 2, p.center().y - r.h / 2, r.w, r.h};
            r = lerpRect(r, to, anim_.frame, anim_.frames);
        } else if (showTrick_ && pc.seat == t.winner) {
            // The winning card pulses so it can't be missed.
            const bool bright = (coach_.frame() / 16) % 2 == 0;
            canvas.fillRoundRect(r.inset(-3), 6, bright ? col::brass : col::red);
            canvas.fillRoundRect(r.inset(-1), 4, col::white);
        }
        std::uint32_t tick = 0;
        const auto motion = tableMotion(t, i, tick);
        art::drawCard(canvas, pc.card, r, motion, tick);
    }
}

void WattnScreen::drawBubbles(Canvas& canvas, Language lang) const {
    for (int s = 0; s < kSeats; ++s) {
        const Bubble& b = bubbles_[static_cast<std::size_t>(s)];
        if (b.timer <= 0) continue;
        std::string text;
        switch (b.kind) {
            case Bubble::Kind::Schlag:
                text = knowsContract() ? std::string(tr(lang, Text::Schlag)) + ": " + std::string(rankName(lang, b.rank))
                                       : std::string(help(lang, Help::AnnouncedHidden));
                break;
            case Bubble::Kind::Trump:
                text = knowsContract() ? std::string(tr(lang, Text::Trump)) + ": " + std::string(suitName(lang, b.suit))
                                       : std::string(help(lang, Help::AnnouncedHidden));
                break;
            case Bubble::Kind::Raise: text = std::string(tr(lang, Text::SaysRaise)); break;
            case Bubble::Kind::AskBetter: text = std::string(tr(lang, Text::SaysAskBetter)); break;
            case Bubble::Kind::AskSwap: text = std::string(tr(lang, Text::SaysAskSwap)); break;
            case Bubble::Kind::Agree: text = std::string(tr(lang, Text::SaysAgree)); break;
            case Bubble::Kind::Refuse: text = std::string(tr(lang, Text::SaysRefuse)); break;
            case Bubble::Kind::Accept: text = std::string(tr(lang, Text::SaysAccept)); break;
            case Bubble::Kind::Fold:
            case Bubble::Kind::Concede: text = std::string(tr(lang, Text::SaysFold)); break;
            default: continue;
        }
        const Rect p = plaqueOfSeat(s);
        const int w = stubn::gfx::measureText(font(), text) + 10;
        // Side players show their card fan under the plaque: bubbles go below it.
        const int pos = screenPos(s);
        Rect r{p.center().x - w / 2, p.bottom() + (pos == 1 || pos == 3 ? 16 : 4), w, 15};
        if (screenPos(s) == 0) r.y = p.y - 19;
        r.x = std::max(2, std::min(r.x, canvas.width() - 2 - w));
        canvas.fillRoundRect(r, tok::radius::sm, col::ink);
        canvas.fillRoundRect(r.inset(1), tok::radius::sm - 1, col::white);
        stubn::gfx::drawTextIn(canvas, font(), text, r, col::ink);
    }
}

// Keep the opponent on the left on every console, including seats 1 and 3.
static void drawScores(Canvas& canvas, Language lang, const Game& g, int us, int top, bool showTricks) {
    canvas.vline(128, top + 3, showTricks ? 65 : 45, tok::evening::line);
    for (int side : {0, 1}) {
        const auto team = static_cast<std::size_t>(side ? us : 1 - us);
        const int x = 24 + side * 108;
        stubn::gfx::drawTextIn(canvas, font(), tr(lang, side ? Text::TeamUs : Text::TeamThem),
                               {x, top, 100, 14}, side ? tok::evening::mint : tok::evening::sky);
        stubn::gfx::drawTextIn(canvas, font(), num(g.scores()[team]), {x, top + 16, 100, 32},
                               col::white, stubn::gfx::Align::Center, 3);
        if (showTricks) {
            const auto tricks = std::string(tr(lang, Text::Tricks)) + "  " + num(g.tricksWon()[team]);
            stubn::gfx::drawTextIn(canvas, font(), tricks, {x, top + 54, 100, 14}, tok::evening::muted);
        }
    }
}

void WattnScreen::drawResult(Canvas& canvas, Language lang) const {
    const Game& g = *view_;
    const int us = teamOf(port_->localSeat());
    const bool usWon = g.handWinner() == us;
    const Rect panel{20, 42, 216, 112};
    canvas.fillRoundRect(panel, 10, col::brassDark);
    canvas.fillRoundRect(panel.inset(1), 9, tok::evening::night);
    const auto title = std::string(tr(lang, usWon ? Text::HandWon : Text::HandLost)) +
                       "  +" + num(g.handValue()) + " " + std::string(tr(lang, Text::Points));
    stubn::gfx::drawTextIn(canvas, font(), title, {20, 47, 216, 18}, col::brass);
    canvas.hline(34, 69, 188, tok::evening::line);
    drawScores(canvas, lang, g, us, 74, true);
}

void WattnScreen::drawMatchResult(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    const Game& g = *view_;
    const int us = teamOf(port_->localSeat());
    const bool usWon = g.matchWinner() == us;
    art::drawStubeWall(canvas, 160);
    Rect card{20, 14, canvas.width() - 40, 136};
    canvas.fillRoundRect(card, 10, col::brassDark);
    canvas.fillRoundRect(card.inset(1), 9, tok::evening::night);
    stubn::gfx::drawTextIn(canvas, font(), tr(lang, usWon ? Text::MatchWon : Text::MatchLost),
                           {card.x, card.y + 9, card.w, 23}, col::brass, stubn::gfx::Align::Center, 2);
    drawScores(canvas, lang, g, us, 49, false);
    const std::string names = ctx.playerName().empty() ? std::string(tr(lang, Text::TeamUs)) : ctx.playerName();
    stubn::gfx::drawTextIn(canvas, font(), names + " & " + seatName(lang, (port_->localSeat() + 2) % kSeats),
                           {card.x, card.y + 88, card.w, 14}, tok::evening::muted);
    const Settings& st = ctx.settings;
    stubn::gfx::drawTextIn(canvas, font(),
                           std::string(tr(lang, Text::Matches)) + ": " + num(st.matchesPlayed) + ", " + num(st.matchesWon) +
                               " " + std::string(tr(lang, Text::Won)),
                           {card.x, card.y + 104, card.w, 14}, tok::evening::muted);
    // Networked matches: did every console reproduce this result?
    const ResultCheck check = port_->resultCheck();
    if (check != ResultCheck::None) {
        const Text t = check == ResultCheck::Confirmed ? Text::ResultConfirmed
                       : check == ResultCheck::Failed  ? Text::ResultNotConfirmed
                                                       : Text::ResultChecking;
        stubn::gfx::drawTextIn(canvas, font(), tr(lang, t), {card.x, card.y + 119, card.w, 14},
                               check == ResultCheck::Failed ? tok::evening::alert : tok::evening::muted);
    }
}

void WattnScreen::drawTrickHistory(Canvas& canvas, Language lang) const {
    // Every trick of the round, in play order, with the winning card marked.
    stubn::gfx::drawText(canvas, font(), tr(lang, Text::TricksHistory), 8, 96, col::paper);
    int y = 110;
    for (const Trick& t : handTricks_) {
        int x = 8;
        for (int i = 0; i < t.count; ++i) {
            const PlayedCard& pc = t.cards[static_cast<std::size_t>(i)];
            const Rect chip{x, y, 30, 13};
            const bool winner = pc.seat == t.winner;
            canvas.fillRoundRect(chip, 2, winner ? col::brass : col::ink);
            canvas.fillRoundRect(chip.inset(1), 1, col::white);
            if (pc.card.isWeli()) {
                stubn::gfx::drawTextIn(canvas, font(), "W", {chip.x, chip.y, 14, chip.h}, col::ink);
            } else {
                stubn::gfx::drawTextIn(canvas, font(), art::rankLabel(pc.card.rank), {chip.x + 1, chip.y, 13, chip.h}, col::ink);
            }
            art::drawSuit(canvas, pc.card.suit, chip.x + 16, chip.y + 1);
            x += 33;
        }
        const Rect name{x + 2, y, canvas.width() - x - 6, 13};
        drawTeamMark(canvas, name.x, name.y + 2, teamOf(t.winner) == teamOf(port_->localSeat()));
        stubn::gfx::drawText(canvas, font(), seatName(lang, t.winner), name.x + 12, name.y + 1, col::paper);
        y += 15;
        if (y > 172) break;
    }
}

void WattnScreen::drawHelpOverlay(Canvas& canvas, Language lang) const {
    const Game& g = *view_;
    const int me = port_->localSeat();
    const SeatNamer namer = [&](int s) { return seatName(lang, s); };
    std::string body = phaseText(lang, g, me, namer);
    if (auto advice = currentAdvice(g, me)) {
        const std::string tip = adviceText(lang, *advice);
        if (!tip.empty()) body += "\n\n" + tip;
    }
    if (g.canRaise(me) && g.phase() == Phase::Play) {
        body += "\n\n" + format(help(lang, Help::RaiseRisk), num(g.handValue()));
    }
    if (me == g.cutter() && !g.knownOut(me).empty() && g.phase() != Phase::HandOver) {
        body += "\n\n" + format(help(lang, Help::TipCut), cardName(lang, g.knownOut(me)[0]));
    }
    if (body.empty()) body = std::string(tr(lang, Text::RankingGeneral));
    stubn::ui::drawCoachPanel(canvas, {6, kHeaderH + 4, canvas.width() - 12, canvas.height() - kHeaderH - 8},
                              {std::string(help(lang, Help::HelpTitle)), body, std::nullopt}, {});
}

void WattnScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Game& g = *view_;
    const Language lang = ctx.settings.language;
    art::drawFelt(canvas);
    drawHeader(canvas, lang);
    if (revealFrames_ && counterpart_) {
        const int other = localSeat() == g.trumpSeat() ? g.schlagSeat() : g.trumpSeat();
        const auto title = seatName(lang, other) + "  ·  " +
                           std::string(tr(lang, other == g.trumpSeat() ? Text::Trump : Text::Schlag));
        canvas.fillRoundRect({32, 39, 192, 144}, 12, tok::evening::night);
        stubn::gfx::drawTextIn(canvas, font(), title, {32, 45, 192, 19}, tok::evening::mint);
        art::drawCard(canvas, *counterpart_, {105, 72, art::kHandCardW, art::kHandCardH});
        stubn::gfx::drawTextIn(canvas, font(), cardName(lang, *counterpart_), {32, 145, 192, 23}, col::paper);
        return;
    }
    const bool resultTime = !showTrick_ && caughtUp() && anim_.kind == Animation::Kind::None;
    if (resultTime && g.phase() == Phase::HandOver) {
        drawResult(canvas, lang);
        return;
    }
    drawPlaques(canvas, lang);
    drawFirstTrick(canvas);
    drawTrick(canvas);
    drawBubbles(canvas, lang);
    drawCardCounts(canvas);
    if (resultTime && g.phase() == Phase::MatchOver) {
        drawMatchResult(canvas, ctx);
        return;
    }


    if (const auto* msg = coach_.current(); msg && msg->highlight && msg->highlight->topScreen) {
        stubn::ui::drawHighlight(canvas, msg->highlight->rect, coach_.frame());
    }
    if (paused_) {
        if (knowsContract()) {
            drawRanking(canvas, lang, g);
        } else {
            stubn::ui::drawCoachPanel(canvas, {6, kHeaderH + 4, canvas.width() - 12, canvas.height() - kHeaderH - 8},
                                      {std::string(tr(lang, Text::Paused)), std::string(help(lang, Help::BlindGuess)), std::nullopt}, {});
        }
    } else if (helpOpen_) {
        drawHelpOverlay(canvas, lang);
    }
}

// ---------------------------------------------------------------------------
// Bottom screen: the hand and every decision

std::string WattnScreen::statusText(Language lang, bool assist) const {
    const Game& g = *view_;
    const int me = port_->localSeat();
    const SeatNamer namer = [&](int s) { return seatName(lang, s); };
    if (mode() == Mode::Reveal) return {};
    if (tutorial_ && mode() != Mode::ShowTrick) {
        std::string text = tutorial_->instruction(g, me, lang);
        if (!text.empty()) return text;
    }
    switch (mode()) {
        case Mode::ShowTrick: return trickLine_;
        case Mode::ChooseSchlag:
        case Mode::ChooseTrump:
        case Mode::AnswerRaise:
        case Mode::AnswerRequest:
            if (assist) {
                if (auto advice = currentAdvice(g, me); advice && mode() != Mode::AnswerRaise && mode() != Mode::AnswerRequest) {
                    return adviceText(lang, *advice);
                }
            }
            return phaseText(lang, g, me, namer);
        case Mode::Play: {
            auto cards = g.hand(me).cards();
            const int idx = selected_ >= 0 ? selected_ : hand_.focused();
            const auto advice = currentAdvice(g, me);
            // With help on, the tip is shown while the recommended card is
            // focused; moving to another card describes that card instead.
            const bool onTip = advice && advice->action.kind == Action::Kind::Play && idx >= 0 &&
                               idx < static_cast<int>(cards.size()) &&
                               cards[static_cast<std::size_t>(idx)] == advice->action.card;
            const bool inspecting = selected_ >= 0 || !assist || !onTip;
            if (inspecting && idx >= 0 && idx < static_cast<int>(cards.size()) && g.contract() && knowsContract()) {
                const Card c = cards[static_cast<std::size_t>(idx)];
                // A tapped card is visibly lifted: skip its name to leave
                // room for "tap again".
                std::string line = selected_ >= 0 ? std::string() : cardName(lang, c) + ": ";
                if (!g.legalPlays(me).contains(c)) {
                    line += help(lang, Help::NotAllowed);
                } else {
                    line += roleText(lang, roleOf(c, *g.contract(), g.rules()), guaterOf(*g.contract(), g.rules()).has_value());
                    if (selected_ >= 0) line += "\n" + std::string(help(lang, Help::TapAgain));
                }
                return line;
            }
            if (advice) return adviceText(lang, *advice);
            return std::string(tr(lang, Text::PlayACard));
        }
        case Mode::Waiting:
            if (g.phase() == Phase::HandOver || g.phase() == Phase::MatchOver || g.currentSeat() == me) return {};
            if (g.phase() == Phase::RaisePending) return format(help(lang, Help::PhaseRaiseOther), namer(g.currentSeat()));
            if (g.phase() == Phase::RequestPending) return format(help(lang, Help::PhaseRequestOther), namer(g.currentSeat()));
            return namer(g.currentSeat()) + " " + std::string(tr(lang, Text::IsThinking)) + "…";
        default:
            return {};
    }
}

void WattnScreen::drawHand(Canvas& canvas, const std::optional<Advice>& tip) const {
    const Game& g = *view_;
    const Mode m = mode();
    const int me = port_->localSeat();
    auto cards = g.hand(me).cards();
    const int count = static_cast<int>(cards.size());
    auto rects = handRects(count);
    const CardSet legal = g.legalPlays(me);
    const auto contract = g.contract();
    // While dealing, cards arrive one by one and slide up into place.
    const bool dealing = anim_.kind == Animation::Kind::Deal;
    const int dealt = dealing ? anim_.frame / kDealStep + 1 : count;
    for (int i = 0; i < count && i < dealt; ++i) {
        const Card card = cards[static_cast<std::size_t>(i)];
        Rect r = rects[static_cast<std::size_t>(i)];
        if (dealing && i == dealt - 1) r = r.translated(0, (kDealStep - anim_.frame % kDealStep) * 8);
        const bool calling = m == Mode::ChooseSchlag || m == Mode::ChooseTrump;
        const bool interactive = m == Mode::Play || calling;
        const bool focused = interactive && (hand_.focused() == i || selected_ == i);
        const bool pressed = interactive && hand_.pressed() == i;
        if (focused) r = r.translated(0, pressed ? -4 : -8);
        if (focused) canvas.fillRoundRect(r.inset(-2), 5, selected_ == i ? col::brass : tok::evening::mint);
        std::uint32_t tick = 0;
        const auto motion = handMotion(i, tick);
        art::drawCard(canvas, card, r, motion, tick);

        // What the card means this hand: ribbon for Guater/Rechter/Blinde,
        // brass frame for other trumps.
        // Strength labels are a beginner aid: only with assistance on.
        if (contract && knowsContract() && assistOn_) {
            const CardRole role = roleOf(card, *contract, g.rules());
            if (role == CardRole::Guater || role == CardRole::Rechter || role == CardRole::Blind) {
                const Text label = role == CardRole::Guater ? Text::Guater
                                   : role == CardRole::Rechter ? Text::Rechter
                                                               : Text::Blinde;
                Rect band{r.x + 1, r.bottom() - 13, r.w - 2, 11};
                canvas.fillRect(band, role == CardRole::Blind ? col::woodDark : col::red);
                stubn::gfx::drawTextIn(canvas, font(), tr(Language::German, label), band, col::white);
            } else if (role == CardRole::Trump) {
                canvas.strokeRect(r.inset(2), col::brass);
            }
        }
        if ((m == Mode::Play && !legal.contains(card)) ||
            (calling && !allowed(m == Mode::ChooseSchlag ? Action::schlag(card) : Action::trump(card)))) canvas.tint(r, col::feltDark, 120);
        if (tip && (tip->action.kind == Action::Kind::Play || tip->action.hasCard) && tip->action.card == card)
            drawTipStar(canvas, r.center().x - 3, r.y - 9);
    }
}

void WattnScreen::drawDecisions(Canvas& canvas, Language lang, const std::optional<Advice>& tip, bool assist) const {
    const Game& g = *view_;
    const Mode m = mode();
    using stubn::ui::ButtonVariant;
    auto req = tutorial_ ? tutorial_->required(g, port_->localSeat()) : std::nullopt;
    auto dimIfLocked = [&](const Rect& r, const Action& a) {
        if (req && !allowed(a)) canvas.tint(r.inset(-2), col::feltDark, 140);
    };
    switch (m) {
        case Mode::ChooseSchlag:
        case Mode::ChooseTrump: {
            const bool rank = m == Mode::ChooseSchlag;
            const Card card = g.hand(localSeat()).cards()[static_cast<std::size_t>(hand_.focused())];
            const std::string label = std::string(tr(lang, rank ? Text::Schlag : Text::Trump)) + "  " +
                std::string(rank ? rankName(lang, card.rank) : suitName(lang, card.suit));
            // Room for the two request buttons below, as long as there are any.
            const bool better = humanCanAsk(Request::Better), swap = humanCanAsk(Request::Swap);
            const bool compact = better || swap;
            const int top = compact ? 31 : 36;
            canvas.fillRoundRect({32, top, 192, compact ? 43 : 62}, 9, tok::evening::night);
            const int scale = stubn::gfx::measureText(font(), label, 2) <= 184 ? 2 : 1;
            stubn::gfx::drawTextIn(canvas, font(), label, {32, compact ? top + 1 : 41, 192, compact ? 24 : 26}, tok::evening::mint,
                                   stubn::gfx::Align::Center, scale);
            const auto hint = selected_ >= 0 ? tr(lang, Text::ConfirmCall) : tr(lang, Text::HintConfirm);
            if (selected_ >= 0)
                stubn::gfx::drawTextIn(canvas, font(), hint, {32, compact ? top + 25 : 71, 192, compact ? 16 : 18}, col::paper);
            else
                stubn::ui::drawButtonHint(canvas, 120 - stubn::gfx::measureText(font(), hint) / 2,
                                          compact ? top + 27 : 75, "A", hint, col::paper, tok::evening::mint, col::ink);
            const auto rs = askRects();
            const auto ask = [&](std::size_t i, const char* key, Text label2, Action::Kind kind) {
                stubn::ui::drawButton(canvas, rs[i], std::string(key) + "  " + std::string(tr(lang, label2)),
                                      ButtonVariant::Secondary, {false, askPressed_ == static_cast<int>(i)});
                if (tip && tip->action.kind == kind) drawTipStar(canvas, rs[i].right() - 8, rs[i].y - 2);
            };
            if (better) ask(0, "X", Text::BetterCards, Action::Kind::AskBetter);
            if (swap) ask(1, "Y", Text::SchlagSwap, Action::Kind::AskSwap);
            break;
        }
        case Mode::AnswerRequest:
        case Mode::AnswerRaise: {
            auto rs = answerRects();
            const bool request = m == Mode::AnswerRequest;
            stubn::ui::drawButton(canvas, rs[0], tr(lang, request ? Text::Agree : Text::Accept), ButtonVariant::Primary,
                                  {answer_.focused() == 0, answer_.pressed() == 0});
            stubn::ui::drawButton(canvas, rs[1], tr(lang, request ? Text::Refuse : Text::Fold), ButtonVariant::Secondary,
                                  {answer_.focused() == 1, answer_.pressed() == 1});
            dimIfLocked(rs[0], Action::accept());
            dimIfLocked(rs[1], Action::fold());
            if (tip && (assist || tutorial_)) {
                const Rect& r = tip->action.kind == Action::Kind::Accept ? rs[0] : rs[1];
                drawTipStar(canvas, r.right() - 8, r.y - 2);
                stubn::gfx::drawTextIn(canvas, font(), stubn::gfx::wrapText(font(), adviceText(lang, *tip), 240),
                                       {4, 88, 248, 26}, col::paper);
            }
            break;
        }
        case Mode::HandResult:
            if (port_->canAdvanceHand())
                stubn::ui::drawButton(canvas, continueRect(), tr(lang, Text::Continue), ButtonVariant::Primary,
                                      {continue_.focused() == 0, continue_.pressed() == 0});
            drawTrickHistory(canvas, lang);
            break;
        case Mode::MatchResult: {
            auto rs = resultRects();
            const bool local = port_->savable() || tutorial_;
            const Text labels[kResultItems] = {Text::Rematch, Text::ChangeSettings, Text::MainMenu};
            for (int i = 0; i < kResultItems; ++i) {
                stubn::ui::drawButton(canvas, rs[static_cast<std::size_t>(i)], tr(lang, labels[i]),
                                      i == kRematch ? ButtonVariant::Primary : ButtonVariant::Secondary,
                                      {results_.focused() == i, results_.pressed() == i});
            }
            if (!local) canvas.tint(rs[kRematch].inset(-2), col::feltDark, 140);
            if (!port_->savable()) canvas.tint(rs[kChangeSettings].inset(-2), col::feltDark, 140);
            break;
        }
        case Mode::Paused: {
            canvas.tint(canvas.bounds(), col::ink, 120);
            auto rs = pauseRects();
            const bool local = port_->savable();
            const bool canConcede = caughtUp() && g.phase() == Phase::Play && !tutorial_;
            const std::pair<PauseItem, Text> items[] = {{kResume, Text::Resume},          {kPauseSettings, Text::GameSettings},
                                                        {kRestart, Text::RestartMatch},    {kSaveExit, Text::SaveAndExit},
                                                        {kToMenu, Text::MainMenu}};
            for (const auto& [item, label] : items) {
                stubn::ui::drawButton(canvas, rs[item], tr(lang, label),
                                      item == kResume ? ButtonVariant::Primary : ButtonVariant::Secondary,
                                      {pause_.focused() == item, pause_.pressed() == item});
            }
            stubn::ui::drawButton(canvas, rs[kConcede], help(lang, Help::Concede), ButtonVariant::Secondary,
                                  {pause_.focused() == kConcede, pause_.pressed() == kConcede});
            if (!local && !tutorial_) canvas.tint(rs[kRestart].inset(-2), col::ink, 120);
            if (!local) canvas.tint(rs[kSaveExit].inset(-2), col::ink, 120);
            if (!canConcede) canvas.tint(rs[kConcede].inset(-2), col::ink, 120);
            break;
        }
        case Mode::ShowTrick:
            if (awaitingTrickConfirm()) {
                stubn::ui::drawButton(canvas, continueRect(), tr(lang, Text::Continue), ButtonVariant::Primary,
                                      {true, false});
            }
            break;
        default:
            break;
    }
    // Bieten: during the play, also while others are on turn.
    if ((m == Mode::Play || m == Mode::Waiting) && humanCanRaise()) {
        const std::string label = std::string(tr(lang, Text::Raise)) + " " + num(g.handValue() + 1);
        const Rect r = raiseRect();
        stubn::ui::drawButton(canvas, r, label, ButtonVariant::Primary, {false, raisePressed_});
        stubn::ui::drawButtonHint(canvas, 12, r.y + 7, "X", tr(lang, Text::Raise), col::paper, col::paper, col::feltDark);
        if (tip && tip->action.kind == Action::Kind::Raise) drawTipStar(canvas, r.right() - 8, r.y - 2);
    }
}

void WattnScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    const bool assist = ctx.settings.assist || tutorial_;
    const auto tip = visibleTip(ctx);
    art::drawFelt(canvas);

    // Status bar: two lines of explanation, and the "?" help button.
    canvas.fillRect({0, 0, canvas.width(), kStatusH}, tok::evening::night);
    const std::string status = statusText(lang, assist);
    if (!status.empty()) {
        const std::string wrapped = stubn::gfx::wrapText(font(), status, 222);
        stubn::gfx::drawTextIn(canvas, font(), wrapped, {2, 1, 226, kStatusH - 2}, col::paper);
    }
    if (!coach_.active() && !revealFrames_) {
        const Rect hb = helpButtonRect();
        canvas.fillRoundRect(hb, tok::radius::sm, helpOpen_ ? col::brass : col::paper);
        stubn::gfx::drawTextIn(canvas, font(), "?", hb, col::ink);
    }

    drawHand(canvas, tip);
    if (revealFrames_) return;
    drawDecisions(canvas, lang, tip, assist);

    if (auto rr = requiredRect(); rr && !coach_.active() && !paused_) {
        stubn::ui::drawHighlight(canvas, *rr, coach_.frame());
    }
    if (const auto* msg = coach_.current()) {
        if (msg->highlight && !msg->highlight->topScreen) stubn::ui::drawHighlight(canvas, msg->highlight->rect, coach_.frame());
        stubn::ui::drawCoachPanel(canvas, coachRect(), *msg, tr(lang, Text::Continue));
    }
}

}  // namespace kortnen
