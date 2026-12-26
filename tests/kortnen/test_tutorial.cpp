#include <cstdio>
#include <set>
#include <string>

#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "wattn_help.hpp"

#include "app.hpp"
#include "test.hpp"
#include "tutorial.hpp"
#include "wattn/advisor.hpp"
#include "wattn_screen.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using namespace stubn::ui;

TEST(lesson_script_is_legal_and_wins_five_to_nil) {
    Match m(Tutorial::setup());
    const auto& script = Tutorial::script();
    for (std::size_t i = 0; i < script.size(); ++i) {
        const LogEntry& e = script[i];
        const bool ok = e.seat == LogEntry::kNextHand ? m.nextHand() : m.submit(e.seat, e.action);
        if (!ok) std::printf("  script entry %zu rejected\n", i);
        CHECK(ok);
    }
    CHECK(m.game().phase() == Phase::MatchOver);
    CHECK_EQ(m.game().scores()[0], 5);
    CHECK_EQ(m.game().scores()[1], 0);
}

TEST(lesson_teaches_what_it_claims) {
    Match m(Tutorial::setup());
    const auto& script = Tutorial::script();
    auto step = [&](std::size_t upto) {
        while (m.log().size() < upto) {
            const LogEntry& e = script[m.log().size()];
            if (e.seat == LogEntry::kNextHand) m.nextHand();
            else m.submit(e.seat, e.action);
        }
    };
    // Hand 1: Sepp deals, the player calls the Schlag.
    CHECK_EQ(m.game().dealer(), 3);
    CHECK_EQ(m.game().vorhand(), 0);
    // The advisor agrees with the lesson's Schlag (two Kings).
    CHECK(adviseSchlag(m.game().view(0)).action.rank == cards::Rank::Koenig);
    step(2);
    // Trumpf zugeben: after the Rechter is led, Moidl may only answer with trumps.
    step(3);
    step(4);
    const CardSet moidl = m.game().legalPlays(2);
    for (cards::Card c : m.game().hand(2).cards()) CHECK_EQ(moidl.contains(c), c.suit == cards::Suit::Herz);
    step(14);
    CHECK_EQ(m.game().tricksWon()[0], 3);
    CHECK_EQ(m.game().scores()[0], 2);
    // Hand 2: the player deals, so they call trumps; Eichel is also the advice.
    step(16);
    CHECK_EQ(m.game().dealer(), 0);
    CHECK(adviseTrump(m.game().view(0)).action.suit == cards::Suit::Oachl);
    step(18);
    CHECK(m.game().phase() == Phase::RaisePending);
    CHECK_EQ(m.game().currentSeat(), 0);  // the player answers Sepp's raise
    step(19);
    CHECK_EQ(m.game().handValue(), 3);
}

namespace {

struct TutorialRun {
    Tutorial tutorial;
    WattnScreen screen;
    Context ctx;
    InputTracker in;
    std::set<std::string> messages;

    TutorialRun() { screen.start(&tutorial, &tutorial); }
    void step(std::uint32_t held, bool touching = false, stubn::gfx::Point p = {}) {
        if (const auto* m = screen.coach().current()) messages.insert(m->body);
        screen.update(in.next(held, touching, p), ctx);
    }
    void tap(stubn::gfx::Point p) {
        step(0, true, p);
        step(0, false);
    }
    bool done() const { return screen.mode() == WattnScreen::Mode::MatchResult && !screen.coach().active(); }
};

}  // namespace

TEST(lesson_completes_with_buttons_only) {
    TutorialRun run;
    int frames = 0;
    int reveals = 0;
    bool showing = false;
    for (; frames < 50000 && !run.done(); ++frames) {
        run.step(frames % 6 == 0 ? kButtonA : 0u);
        const bool reveal = run.screen.mode() == WattnScreen::Mode::Reveal;
        if (reveal && !showing) {
            ++reveals;
            CHECK(run.screen.game().shownTo(0).has_value());
            CHECK_EQ(run.screen.game().trick().count, 0);
            CHECK_EQ(run.screen.game().hand(0).size(), 5);
        }
        showing = reveal;
    }
    CHECK_EQ(reveals, 2);
    CHECK(run.done());
    CHECK_EQ(run.screen.game().scores()[0], 5);
    CHECK(run.messages.size() >= 18);  // every lesson step was shown
}

TEST(lesson_completes_with_touch_only_and_wrong_taps_do_nothing) {
    TutorialRun run;
    int frames = 0;
    for (; frames < 50000 && !run.done(); ++frames) {
        run.step(0);  // let the screen react (e.g. show the lesson text) before acting
        if (run.done()) break;
        const auto& script = Tutorial::script();
        const std::size_t next = run.tutorial.match().log().size();
        using Mode = WattnScreen::Mode;
        const Mode m = run.screen.mode();
        if (m == Mode::Coaching) {
            run.tap(WattnScreen::coachRect().center());
            continue;
        }
        if (m == Mode::HandResult || m == Mode::ShowTrick) {
            run.tap(WattnScreen::continueRect().center());  // tricks wait for a tap in the lesson
            continue;
        }
        if (next >= script.size() || script[next].seat != 0) {
            run.step(0);
            continue;
        }
        const Action& want = script[next].action;
        switch (m) {
            case Mode::ChooseSchlag:
            case Mode::ChooseTrump: {
                const auto rects = WattnScreen::handRects(5);
                run.tap(rects[4].center());
                run.tap(rects[4].center());
                CHECK_EQ(run.tutorial.match().log().size(), next);
                run.tap(rects[0].center());
                CHECK_EQ(run.tutorial.match().log().size(), next);
                run.tap(rects[0].center());
                break;
            }
            case Mode::AnswerRaise:
                run.tap(WattnScreen::answerRects()[0].center());
                break;
            case Mode::Play: {
                auto cards = run.screen.game().hand(0).cards();
                auto rects = WattnScreen::handRects(static_cast<int>(cards.size()));
                for (std::size_t i = 0; i < cards.size(); ++i) {
                    if (cards[i] == want.card) {
                        run.tap(rects[i].center());  // select
                        CHECK_EQ(run.screen.selectedCard(), static_cast<int>(i));
                        run.tap(rects[i].center());  // play
                    }
                }
                break;
            }
            default:
                run.step(0);
                break;
        }
    }
    CHECK(run.done());
}

TEST(lesson_is_reachable_from_the_title_menu) {
    App app;
    InputTracker in;
    auto settle = [&] {
        for (int i = 0; i < 10; ++i) app.update(in.next(0, false));
    };
    auto tap = [&](stubn::gfx::Point p) {
        app.update(in.next(0, true, p));
        app.update(in.next(0, false));
    };
    settle();
    tap(TitleScreen::itemRects()[TitleScreen::kWattn].center());
    settle();
    tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kLearn].center());
    settle();
    CHECK(app.screen() == ScreenId::Wattn);
    CHECK_EQ(app.wattn().game().rules().targetScore, Tutorial::kTargetScore);
    int frames = 0;
    for (; frames < 50000 && app.screen() == ScreenId::Wattn &&
           (app.wattn().mode() != WattnScreen::Mode::MatchResult || app.wattn().coach().active());
         ++frames)
        app.update(in.next(frames % 6 == 0 ? kButtonA : 0u, false));
    settle();
    // The closing lesson message appears with the result: read it first.
    while (app.wattn().coach().active()) {
        app.update(in.next(kButtonA, false));
        app.update(in.next(0, false));
    }
    tap(WattnScreen::resultRects()[WattnScreen::kResultMenu].center());
    settle();
    CHECK(app.screen() == ScreenId::WattnMenu);
}

namespace {

bool hasGlyphs(std::string_view s) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    std::size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = stubn::gfx::decodeUtf8(s, pos);
        if (cp != U' ' && cp != U'\n' && !font.find(cp)) {
            std::printf("  missing glyph U+%04X in \"%.*s\"\n", static_cast<unsigned>(cp), static_cast<int>(s.size()), s.data());
            return false;
        }
    }
    return true;
}

}  // namespace

TEST(lesson_texts_render_and_fit_the_panel_in_every_language) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        TutorialRun run;
        run.ctx.settings.language = static_cast<Language>(l);
        for (int f = 0; f < 50000 && !run.done(); ++f) run.step(f % 6 == 0 ? kButtonA : 0u);
        CHECK(run.done());
        for (const std::string& m : run.messages) {
            CHECK(hasGlyphs(m));
            // Panel: 228 px wide, room for 6 lines of text.
            const std::string wrapped = stubn::gfx::wrapText(font, m, WattnScreen::coachRect().w - 16);
            const int lines = stubn::gfx::countLines(wrapped);
            if (lines > 6) std::printf("  too long (%d lines): %s\n", lines, m.c_str());
            CHECK(lines <= 6);
        }
    }
}

TEST(help_sentences_render_and_status_lines_fit) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const auto lang = static_cast<Language>(l);
        for (int h = 0; h < static_cast<int>(Help::Count); ++h) CHECK(hasGlyphs(format(help(lang, static_cast<Help>(h)), "Moidl", "3")));
        // Status bar: at most two lines of 222 px, with the longest names.
        const std::string card = cardName(lang, {cards::Suit::Schelln, cards::Rank::Koenig});
        const std::string name = "Maximilianus";
        auto fits = [&](const std::string& s) {
            const int lines = stubn::gfx::countLines(stubn::gfx::wrapText(font, s, 222));
            if (lines > 2) std::printf("  status too long: %s\n", s.c_str());
            return lines <= 2;
        };
        for (Help h : {Help::SchlagPair, Help::SchlagHigh, Help::TrumpRechter, Help::TrumpGuater, Help::TrumpLength,
                       Help::LeadSureWinner, Help::LeadLow, Help::PartnerWinning, Help::BeatCheapest, Help::CannotBeat,
                       Help::MustAnswerTrump, Help::RaiseSafe, Help::PhaseRaiseYou, Help::PhaseVierYou,
                       Help::PhaseRaiseOther, Help::PhaseSchlagYou, Help::PhaseTrumpYou, Help::PhasePlayYou,
                       Help::AcceptStrong, Help::AcceptChance, Help::FoldWeak, Help::SchlagWeli})
            CHECK(fits(format(help(lang, h), h == Help::SchlagPair || h == Help::SchlagHigh ? std::string(rankName(lang, cards::Rank::Koenig))
                                                 : h == Help::TrumpRechter || h == Help::TrumpGuater || h == Help::TrumpLength ? std::string(suitName(lang, cards::Suit::Schelln))
                                                 : h == Help::PhaseRaiseOther ? name : card, "3")));
        for (Help h : {Help::TrickGuater, Help::TrickRechter, Help::TrickBlind, Help::TrickFirstBlind, Help::TrickTrump, Help::TrickLed})
            CHECK(fits(format(help(lang, h), name)));
        for (Help h : {Help::RoleGuater, Help::RoleRechter, Help::RoleBlind, Help::RoleTrump, Help::RolePlain, Help::NotAllowed})
        {
            CHECK(fits(std::string(help(lang, h)) + "\n" + std::string(help(lang, Help::TapAgain))));  // tapped card
            CHECK(fits(card + ": " + std::string(help(lang, h))));                                       // inspected card
        }
        for (Help h : {Help::HelpOn, Help::HelpOff, Help::Concede}) CHECK(stubn::gfx::measureText(font, help(lang, h)) <= 152 - 8);
    }
}

TEST_MAIN()
