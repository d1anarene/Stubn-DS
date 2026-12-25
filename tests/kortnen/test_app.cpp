#include <cstdio>
#include <string>
#include <vector>

#include "app.hpp"
#include "help_strings.hpp"
#include "art.hpp"
#include "themes.hpp"
#include "stubn/ui/theme.hpp"
#include "sound.hpp"
#include "wattn_screen.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "strings.hpp"
#include "audio_recorder.hpp"
#include "test.hpp"

using namespace kortnen;
using namespace stubn::ui;

namespace {

struct Harness {
    App app;
    InputTracker in;
    explicit Harness(App::Services services = {}) : app(std::move(services)) {}
    Redraw step(std::uint32_t held, bool touching = false, stubn::gfx::Point p = {}) {
        return app.update(in.next(held, touching, p));
    }
    /// Lets a screen change (fade-in) finish before acting.
    void settle() {
        for (int i = 0; i < 10; ++i) step(0);
    }
    void press(std::uint32_t b) {
        step(b);
        step(0);
    }
    void tap(stubn::gfx::Point p) {
        step(0, true, p);
        step(0, false);
    }
    void openWattnMenu() {
        settle();
        tap(TitleScreen::itemRects()[TitleScreen::kWattn].center());
        settle();
    }
    /// Title → Wattn → New game → Start (the Start row is focused).
    void startGame() {
        openWattnMenu();
        tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kNew].center());
        settle();
        press(kButtonA);
        settle();
    }
    /// Plays until the match result shows (mashing A), then picks `item`.
    int finishMatch(WattnScreen::ResultItem item) {
        int frames = 0;
        while (app.screen() == ScreenId::Wattn && app.wattn().mode() != WattnScreen::Mode::MatchResult && frames < 600000) {
            step(frames % 8 == 0 ? kButtonA : (frames % 97 == 0 ? kButtonRight : 0u));
            ++frames;
        }
        settle();
        tap(WattnScreen::resultRects()[item].center());
        settle();
        return frames;
    }
};

}  // namespace

TEST(starts_on_title_in_german) {
    App app;
    CHECK(app.screen() == ScreenId::Title);
    CHECK(app.context().settings.language == Language::German);
}

TEST(language_button_cycles_all_languages) {
    Harness h;
    h.tap(TitleScreen::itemRects()[TitleScreen::kLanguage].center());
    CHECK(h.app.context().settings.language == Language::Italian);
    h.press(kButtonA);  // the language button keeps the focus
    CHECK(h.app.context().settings.language == Language::English);
    h.press(kButtonA);
    CHECK(h.app.context().settings.language == Language::SouthTyrolean);
    h.press(kButtonA);
    CHECK(h.app.context().settings.language == Language::German);
}

TEST(language_change_redraws_both_screens) {
    Harness h;
    auto p = TitleScreen::itemRects()[TitleScreen::kLanguage].center();
    h.step(0, true, p);
    Redraw r = h.step(0, false);
    CHECK(r.top && r.bottom);
    CHECK(h.app.context().settings.language == Language::Italian);
    CHECK(h.app.screen() == ScreenId::Title);
}

TEST(multiplayer_without_radio_shows_message) {
    Harness h;
    h.openWattnMenu();
    h.tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kMultiplayer].center());
    h.settle();
    CHECK(h.app.screen() == ScreenId::Multiplayer);
    h.press(kButtonA);  // host a game
    CHECK(h.app.multiplayer().page() == MultiplayerScreen::Page::Message);
    h.press(kButtonA);
    CHECK(h.app.multiplayer().page() == MultiplayerScreen::Page::Menu);
    h.press(kButtonB);
    h.settle();
    CHECK(h.app.screen() == ScreenId::WattnMenu);
}
TEST(focus_move_redraws_bottom_only) {
    Harness h;
    Redraw r = h.step(kButtonDown);
    CHECK(r.bottom);
    CHECK(!r.top);
}

TEST(idle_frames_need_no_redraw) {
    Harness h;
    CHECK(!h.step(0).any());
}

TEST(new_game_goes_through_setup_and_pause_menu_returns) {
    Harness h;
    h.openWattnMenu();
    CHECK(h.app.screen() == ScreenId::WattnMenu);
    h.tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kNew].center());
    h.settle();
    CHECK(h.app.screen() == ScreenId::GameSetup);  // no match starts without setup
    h.press(kButtonA);  // "Spiel starten"
    h.settle();
    CHECK(h.app.screen() == ScreenId::Wattn);
    while (h.app.wattn().mode() == WattnScreen::Mode::Coaching) h.press(kButtonA);  // read the tips
    h.press(kButtonStart);
    CHECK(h.app.wattn().mode() == WattnScreen::Mode::Paused);
    h.press(kButtonStart);  // resume
    CHECK(h.app.wattn().mode() != WattnScreen::Mode::Paused);
    while (h.app.wattn().mode() == WattnScreen::Mode::Coaching) h.press(kButtonA);
    h.press(kButtonStart);
    h.tap(WattnScreen::pauseRects()[WattnScreen::kToMenu].center());
    h.settle();
    CHECK(h.app.screen() == ScreenId::WattnMenu);
}

TEST(pause_settings_return_to_the_paused_match) {
    Harness h;
    h.startGame();
    while (h.app.wattn().mode() == WattnScreen::Mode::Coaching) h.press(kButtonA);
    h.press(kButtonStart);
    h.tap(WattnScreen::pauseRects()[WattnScreen::kPauseSettings].center());
    h.settle();
    CHECK(h.app.screen() == ScreenId::GameSetup);
    CHECK(h.app.gameSetup().mode() == GameSetupScreen::Mode::InGame);
    h.press(kButtonB);
    h.settle();
    CHECK(h.app.screen() == ScreenId::Wattn);
    CHECK(h.app.wattn().mode() == WattnScreen::Mode::Paused);
}
TEST(full_match_through_the_ui_with_buttons_only) {
    Harness h;
    h.startGame();
    CHECK(h.app.screen() == ScreenId::Wattn);
    const int frames = h.finishMatch(WattnScreen::kResultMenu);
    CHECK(frames < 600000);
    CHECK(h.app.screen() == ScreenId::WattnMenu);
}

TEST(match_result_offers_rematch) {
    Harness h;
    h.startGame();
    h.finishMatch(WattnScreen::kRematch);
    CHECK(h.app.screen() == ScreenId::Wattn);
    CHECK_EQ(h.app.wattn().game().scores()[0] + h.app.wattn().game().scores()[1], 0);
}
TEST(full_match_through_the_ui_with_touch_only) {
    Harness h;
    h.openWattnMenu();
    h.tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kNew].center());
    h.settle();
    // Start via touch: scroll to and tap the Start row.
    const auto& list = h.app.gameSetup().list();
    h.tap(list.rowRect(list.focused()).center());
    h.settle();
    CHECK(h.app.screen() == ScreenId::Wattn);
    int frames = 0;
    std::uint32_t pick = 0;
    while (h.app.screen() == ScreenId::Wattn && frames < 600000) {
        const WattnScreen& w = h.app.wattn();
        stubn::gfx::Point p{};
        switch (w.mode()) {
            case WattnScreen::Mode::ChooseSchlag:
            case WattnScreen::Mode::ChooseTrump:
                p = WattnScreen::handRects(5)[pick++ % 5].center();
                h.tap(p);
                break;
            case WattnScreen::Mode::AnswerRaise: p = WattnScreen::answerRects()[0].center(); break;
            case WattnScreen::Mode::HandResult: p = WattnScreen::continueRect().center(); break;
            case WattnScreen::Mode::MatchResult: p = WattnScreen::resultRects()[WattnScreen::kResultMenu].center(); break;
            case WattnScreen::Mode::Coaching: p = WattnScreen::coachRect().center(); break;
            case WattnScreen::Mode::Play: {
                // First tap selects (inspect), the second plays.
                int n = w.game().hand(w.localSeat()).size();
                p = WattnScreen::handRects(n)[pick++ % static_cast<std::uint32_t>(n)].center();
                h.tap(p);
                break;
            }
            default: break;
        }
        if (p.x != 0) {
            h.tap(p);
            frames += 2;
        } else {
            h.step(0);
            ++frames;
        }
    }
    h.settle();
    CHECK(h.app.screen() == ScreenId::WattnMenu);
}
TEST(wattn_strings_fit_their_buttons) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        auto lang = static_cast<Language>(l);
        for (int r = 0; r < 9; ++r) CHECK(stubn::gfx::measureText(font, rankName(lang, static_cast<cards::Rank>(r))) <= 72 - 8);
        for (int s = 0; s < 4; ++s) CHECK(stubn::gfx::measureText(font, suitName(lang, static_cast<cards::Suit>(s))) <= 54 - 4);
        for (Text t : {Text::Accept, Text::Fold}) CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= 100 - 8);
        for (Text t : {Text::Continue, Text::ToMenu}) CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= 120 - 8);
        CHECK(stubn::gfx::measureText(font, std::string(tr(lang, Text::Raise)) + " 99") <= 96 - 8);
        std::string trumpStatus = std::string(tr(lang, Text::ChooseTrump)) + " (" + std::string(tr(lang, Text::Schlag)) +
                                  ": " + std::string(rankName(lang, cards::Rank::Koenig)) + ")";
        CHECK(stubn::gfx::measureText(font, trumpStatus) <= 250);
        CHECK(stubn::gfx::measureText(font, std::string(tr(lang, Text::OpponentsRaise)) + " 10") <= 250);
        CHECK(stubn::gfx::measureText(font, std::string(tr(lang, Text::MatchWon))) <= 180);
        for (Text t : {Text::ModePartners, Text::ModeOpponents, Text::ModeFour, Text::HostGame, Text::JoinGame,
                       Text::StartMatch, Text::Cancel, Text::Multiplayer})
            CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= 200 - 8);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::MultiplayerIntro)) <= 216 - 8);
        for (Text t : {Text::HelpTarget, Text::HelpTrumpRule, Text::HelpGuater, Text::AboutBody})
            CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= 216 - 16);
        for (Text v : {Text::ObligationAll, Text::ObligationAnnouncers, Text::ObligationNone})
            CHECK(stubn::gfx::measureText(font, std::string(tr(lang, Text::TrumpRule)) + ": " + std::string(tr(lang, v))) <= 184 - 8);
        CHECK(stubn::gfx::measureText(font, std::string(tr(lang, Text::Guater)) + ": " + std::string(tr(lang, Text::Yes))) <= 184 - 8);
        for (Text t : {Text::WaitingForHost, Text::WaitingForPlayers, Text::ConnectionLost, Text::ConnectFailed,
                       Text::NoWireless, Text::Searching})
            CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= 216 - 8);
        std::string header = std::string(tr(lang, Text::TeamUs)) + " 14 · 14 " + std::string(tr(lang, Text::TeamThem));
        CHECK(stubn::gfx::measureText(font, header) <= 110);
    }
}

TEST(setup_choices_are_used_by_the_new_match) {
    Harness h;
    h.openWattnMenu();
    h.tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kNew].center());
    h.settle();
    // Walk the rows with the D-pad, changing a few values with Right.
    auto rows = h.app.gameSetup().rows();
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto row = rows[h.app.gameSetup().list().focused()];
        if (row == GameSetupScreen::Row::Target || row == GameSetupScreen::Row::GameMode ||
            row == GameSetupScreen::Row::Difficulty || row == GameSetupScreen::Row::Speed ||
            row == GameSetupScreen::Row::Guater)
            h.press(kButtonRight);
        h.press(kButtonDown);
    }
    const Settings& s = h.app.context().settings;
    CHECK_EQ(s.targetScore, 18);
    CHECK(s.blind);
    CHECK(s.difficulty == wattn::Difficulty::Hard);
    CHECK(s.speed == Speed::Fast);
    CHECK(!s.guater);
    // Setup opens on "Start"; after a full round the focus is back there.
    h.press(kButtonA);
    h.settle();
    CHECK(h.app.screen() == ScreenId::Wattn);
    const wattn::Rules& r = h.app.wattn().game().rules();
    CHECK_EQ(r.targetScore, 18);
    CHECK(r.blind);
    CHECK(!r.guater);
}
TEST(menu_buttons_meet_touch_target_size) {
    for (const auto& r : WattnMenuScreen::itemRects()) CHECK(r.h >= 24);
    for (const auto& r : WattnScreen::pauseRects()) CHECK(r.h >= 24);
    for (const auto& r : TitleScreen::itemRects()) {
        CHECK(r.h >= 24);
        CHECK(r.x >= 2 && r.right() <= 254);
    }
}

TEST(all_strings_present_in_all_languages) {
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            CHECK(!tr(static_cast<Language>(l), static_cast<Text>(t)).empty());
        }
    }
}

TEST(all_strings_render_with_font_glyphs) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            const std::string s = format(tr(static_cast<Language>(l), static_cast<Text>(t)), "7", "8");
            std::size_t pos = 0;
            while (pos < s.size()) {
                char32_t cp = stubn::gfx::decodeUtf8(s, pos);
                bool ok = cp == U' ' || cp == U'\n' || font.find(cp) != nullptr;
                if (!ok) std::printf("  missing glyph U+%04X in \"%.*s\"\n", static_cast<unsigned>(cp),
                                     static_cast<int>(s.size()), s.data());
                CHECK(ok);
            }
        }
    }
}

TEST(all_strings_fit_their_screens) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        auto lang = static_cast<Language>(l);
        std::string language = std::string(tr(lang, Text::LanguageLabel)) + ": " +
                               std::string(tr(lang, Text::LanguageName));
        CHECK(stubn::gfx::measureText(font, language) <= 184 - 16);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::PlayWattn)) <= 184 - 16);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::AboutBody)) <= 216 - 16);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Tagline)) <= 248);
    }
}

TEST(full_redraw_draws_every_pixel_opaque) {
    std::vector<stubn::gfx::Color> top(256 * 192, 0), bottom(256 * 192, 0);
    stubn::gfx::Canvas t(top.data(), 256, 192), b(bottom.data(), 256, 192);
    App app;
    app.draw(t, b, {true, true});
    for (auto px : top) CHECK((px & stubn::gfx::kOpaqueBit) != 0);
    for (auto px : bottom) CHECK((px & stubn::gfx::kOpaqueBit) != 0);
}

TEST(a_match_makes_the_expected_sounds) {
    AudioRecorder rec;
    Harness h;
    h.startGame();
    h.finishMatch(WattnScreen::kResultMenu);
    auto count = [&](Sfx s) { return rec.count(static_cast<int>(s)); };
    CHECK(count(Sfx::Click) > 0);
    CHECK(count(Sfx::Card) >= 20);     // at least one hand's worth of cards
    CHECK(count(Sfx::Collect) >= 3);
    CHECK(count(Sfx::Turn) > 0);
    CHECK(count(Sfx::Win) + count(Sfx::Lose) >= 2);
}

TEST(menus_and_matches_have_their_own_music) {
    AudioRecorder rec;
    Harness h;
    CHECK_EQ(rec.playing, static_cast<int>(Music::Menu));
    h.startGame();
    const int first = rec.playing;
    CHECK(first >= static_cast<int>(Music::Game1) && first <= static_cast<int>(Music::Game4));
    CHECK(rec.loop);
    h.finishMatch(WattnScreen::kRematch);  // a rematch brings the next tune
    h.settle();
    CHECK(rec.playing != first);
    CHECK(rec.playing >= static_cast<int>(Music::Game1));
}

TEST(music_and_effects_switch_off_separately) {
    AudioRecorder rec;
    Harness h;
    h.settle();
    h.tap(TitleScreen::itemRects()[TitleScreen::kAppearance].center());
    h.settle();
    // Rows: language, deck, back, table, music, effects, ...
    for (int i = 0; i < 4; ++i) h.press(kButtonDown);
    h.press(kButtonA);  // music off
    CHECK(!h.app.context().settings.music);
    CHECK_EQ(rec.playing, -1);
    CHECK(stubn::audio::effectsEnabled());
    h.press(kButtonDown);
    h.press(kButtonA);  // effects off
    CHECK(!h.app.context().settings.sound);
    const std::size_t before = rec.effects.size();
    h.press(kButtonDown);  // would click
    CHECK_EQ(rec.effects.size(), before);
    h.press(kButtonUp);
    h.press(kButtonUp);
    h.press(kButtonA);  // music on again: the menu tune is back
    CHECK_EQ(rec.playing, static_cast<int>(Music::Menu));
    CHECK_EQ(h.app.context().settings.music, 1);  // back at the lowest step
    h.press(kButtonRight);
    h.press(kButtonRight);
    CHECK_EQ(h.app.context().settings.music, 3);
    CHECK_EQ(rec.musicLevel, 3);
    h.press(kButtonLeft);
    CHECK_EQ(rec.musicLevel, 2);
    stubn::audio::setEffectsEnabled(true);
    stubn::audio::setMusicEnabled(true);
}

TEST(navigating_with_buttons_makes_sounds) {
    AudioRecorder rec;
    Harness h;
    h.settle();
    h.press(kButtonDown);
    CHECK_EQ(rec.count(static_cast<int>(Sfx::Move)), 1);
    h.tap(TitleScreen::itemRects()[TitleScreen::kWattn].center());
    h.settle();
    CHECK(rec.count(static_cast<int>(Sfx::Click)) >= 1);
    h.press(kButtonB);
    CHECK_EQ(rec.count(static_cast<int>(Sfx::Back)), 1);
}

TEST(cached_felt_matches_drawn_pattern) {
    const auto& felt = themes::table(0);
    themes::select(0, 0, 0);
    std::vector<stubn::gfx::Color> a(256 * 192, 0), b(256 * 192, 1);
    stubn::gfx::Canvas ca(a.data(), 256, 192), cb(b.data(), 256, 192);
    cb.fillPattern(cb.bounds(), felt.surface, felt.pattern, felt.patternPeriod);
    art::drawFelt(ca);  // first call fills the cache
    CHECK(a == b);
    std::fill(a.begin(), a.end(), 0);
    art::drawFelt(ca);  // second call copies it
    CHECK(a == b);
}

TEST_MAIN()
