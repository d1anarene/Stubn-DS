#include <cstdio>
#include <string>
#include <vector>

#include "app.hpp"
#include "art.hpp"
#include "stubn/ui/theme.hpp"
#include "sound.hpp"
#include "wattn_screen.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "strings.hpp"
#include "test.hpp"

using namespace kortnen;
using namespace stubn::ui;

namespace {

struct Harness {
    App app;
    InputTracker in;
    Redraw step(std::uint32_t held, bool touching = false, stubn::gfx::Point p = {}) {
        return app.update(in.next(held, touching, p));
    }
    void press(std::uint32_t b) {
        step(b);
        step(0);
    }
    void tap(stubn::gfx::Point p) {
        step(0, true, p);
        step(0, false);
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
    h.tap(TitleScreen::itemRects()[TitleScreen::kMultiplayer].center());
    CHECK(h.app.screen() == ScreenId::Multiplayer);
    h.press(kButtonA);  // host a game
    CHECK(h.app.multiplayer().page() == MultiplayerScreen::Page::Message);
    h.press(kButtonA);
    CHECK(h.app.multiplayer().page() == MultiplayerScreen::Page::Menu);
    h.press(kButtonB);
    CHECK(h.app.screen() == ScreenId::Title);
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

TEST(touch_play_opens_wattn_and_pause_menu_returns) {
    Harness h;
    h.tap(TitleScreen::itemRects()[TitleScreen::kPlay].center());
    CHECK(h.app.screen() == ScreenId::Wattn);
    h.press(kButtonB);
    CHECK(h.app.screen() == ScreenId::Wattn);
    while (h.app.wattn().mode() == WattnScreen::Mode::Coaching) h.press(kButtonA);  // read the tips
    h.press(kButtonStart);
    CHECK(h.app.wattn().mode() == WattnScreen::Mode::Paused);
    h.press(kButtonStart);  // resume
    CHECK(h.app.wattn().mode() != WattnScreen::Mode::Paused);
    while (h.app.wattn().mode() == WattnScreen::Mode::Coaching) h.press(kButtonA);
    h.press(kButtonStart);
    h.tap(WattnScreen::pauseRects()[WattnScreen::kToMenu].center());
    CHECK(h.app.screen() == ScreenId::Title);
}

TEST(full_match_through_the_ui_with_buttons_only) {
    Harness h;
    h.press(kButtonA);  // "Wattn spielen" is focused
    CHECK(h.app.screen() == ScreenId::Wattn);
    int frames = 0;
    while (h.app.screen() == ScreenId::Wattn && frames < 200000) {
        // Press A every few frames, sometimes move: the UI must never get stuck.
        std::uint32_t b = (frames % 8 == 0) ? kButtonA : (frames % 97 == 0 ? kButtonRight : 0u);
        h.step(b);
        ++frames;
    }
    CHECK(h.app.screen() == ScreenId::Title);  // match finished, "To menu" pressed
    CHECK(frames < 200000);
}

TEST(full_match_through_the_ui_with_touch_only) {
    Harness h;
    h.tap(TitleScreen::itemRects()[TitleScreen::kPlay].center());
    int frames = 0;
    std::uint32_t pick = 0;
    while (h.app.screen() == ScreenId::Wattn && frames < 200000) {
        const WattnScreen& w = h.app.wattn();
        stubn::gfx::Point p{};
        switch (w.mode()) {
            case WattnScreen::Mode::ChooseSchlag: p = WattnScreen::schlagRects()[pick++ % 9].center(); break;
            case WattnScreen::Mode::ChooseTrump: p = WattnScreen::trumpRects()[pick++ % 4].center(); break;
            case WattnScreen::Mode::AnswerRaise: p = WattnScreen::answerRects()[0].center(); break;
            case WattnScreen::Mode::HandResult:
            case WattnScreen::Mode::MatchResult: p = WattnScreen::continueRect().center(); break;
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
    CHECK(h.app.screen() == ScreenId::Title);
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

TEST(settings_change_house_rules_used_by_new_matches) {
    Harness h;
    h.tap(TitleScreen::itemRects()[TitleScreen::kSettings].center());
    CHECK(h.app.screen() == ScreenId::Settings);
    auto items = SettingsScreen::itemRects();
    h.tap(items[SettingsScreen::kTarget].center());     // 15 -> 18
    h.tap(items[SettingsScreen::kTrumpRule].center());  // always -> first trick
    h.tap(items[SettingsScreen::kGuater].center());     // on -> off
    const Settings& s = h.app.context().settings;
    CHECK_EQ(s.targetScore, 18);
    CHECK(s.trumpObligation == wattn::TrumpObligation::AnnouncersOnly);
    CHECK(!s.guater);
    h.press(kButtonB);
    CHECK(h.app.screen() == ScreenId::Title);
    h.tap(TitleScreen::itemRects()[TitleScreen::kPlay].center());
    const wattn::Rules& r = h.app.wattn().game().rules();
    CHECK_EQ(r.targetScore, 18);
    CHECK(r.trumpObligation == wattn::TrumpObligation::AnnouncersOnly);
    CHECK(!r.guater);
}

TEST(menu_buttons_meet_touch_target_size) {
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
            std::string_view s = tr(static_cast<Language>(l), static_cast<Text>(t));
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

namespace {
std::array<int, static_cast<int>(Sfx::Count)> gSfxCount{};
void recordSfx(Sfx s) { ++gSfxCount[static_cast<std::size_t>(s)]; }
}  // namespace

TEST(a_match_makes_the_expected_sounds) {
    gSfxCount = {};
    setSfxHandler(recordSfx);
    Harness h;
    h.press(kButtonA);
    for (int frames = 0; h.app.screen() == ScreenId::Wattn && frames < 200000; ++frames)
        h.step(frames % 8 == 0 ? kButtonA : 0u);
    setSfxHandler(nullptr);
    auto count = [](Sfx s) { return gSfxCount[static_cast<std::size_t>(s)]; };
    CHECK(count(Sfx::Click) > 0);
    CHECK(count(Sfx::Card) >= 20);     // at least one hand's worth of cards
    CHECK(count(Sfx::Collect) >= 3);
    CHECK(count(Sfx::Turn) > 0);
    CHECK(count(Sfx::Win) + count(Sfx::Lose) >= 2);
}

TEST(cached_felt_matches_drawn_pattern) {
    namespace col = stubn::ui::tokens::color;
    std::vector<stubn::gfx::Color> a(256 * 192, 0), b(256 * 192, 1);
    stubn::gfx::Canvas ca(a.data(), 256, 192), cb(b.data(), 256, 192);
    cb.fillPattern(cb.bounds(), col::felt, stubn::gfx::mix(col::felt, col::feltDark, 110), 4);
    art::drawFelt(ca);  // first call fills the cache
    CHECK(a == b);
    std::fill(a.begin(), a.end(), 0);
    art::drawFelt(ca);  // second call copies it
    CHECK(a == b);
}

TEST_MAIN()
