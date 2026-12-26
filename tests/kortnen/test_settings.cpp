#include <cstdio>
#include <string>

#include "app.hpp"
#include "savegame.hpp"
#include "settings.hpp"
#include "test.hpp"
#include "themes.hpp"

using namespace kortnen;

TEST(settings_round_trip_with_every_field) {
    Settings s;
    s.language = Language::SouthTyrolean;
    s.playerName = "Vroni";
    s.deckTheme = 1;
    s.backTheme = 2;
    s.tableTheme = 1;
    s.sound = 0;
    s.music = 6;
    s.animations = false;
    s.cardFigures = false;
    s.difficulty = wattn::Difficulty::Hard;
    s.speed = Speed::Slow;
    s.manualTricks = true;
    s.assist = false;
    s.blind = true;
    s.targetScore = 11;
    s.trumpObligation = wattn::TrumpObligation::None;
    s.guater = false;
    s.limitRule = wattn::LimitRule::NoRaise;
    s.weliAlwaysTrump = true;
    s.weliGuater = cards::Rank::Koenig;
    s.schlagSwap = false;
    s.betterCards = false;
    s.matchesPlayed = 300;
    s.matchesWon = 299;
    auto d = decodeSettings(encodeSettings(s));
    CHECK(d.has_value() && *d == s);
}

TEST(raiffeisen_back_is_independent_of_the_deck) {
    for (int deck = 0; deck < themes::deckCount(); ++deck) {
        Settings s;
        s.deckTheme = deck;
        s.backTheme = 3;
        CHECK(s.backTheme < themes::backCount());
        CHECK(themes::backName(s.backTheme, Language::English) == "Raiffeisen");
        auto saved = decodeSettings(encodeSettings(s));
        CHECK(saved && saved->deckTheme == deck && saved->backTheme == s.backTheme);
    }
}

TEST(corrupted_or_foreign_settings_are_rejected) {
    auto b = encodeSettings(Settings{});
    b[6] ^= 1;
    CHECK(!decodeSettings(b).has_value());
    std::vector<std::uint8_t> junk(20, 0);
    CHECK(!decodeSettings(junk).has_value());
}

TEST(unknown_tags_are_skipped_and_bad_values_fall_back) {
    Settings s;
    s.speed = Speed::Fast;
    auto b = encodeSettings(s);
    // Insert an unknown tag from a "newer version" before the checksum.
    b.resize(b.size() - 2);
    b.insert(b.end(), {200, 3, 1, 2, 3});
    // And an out-of-range target score.
    b.insert(b.end(), {13, 2, 99, 0});
    std::uint16_t c = 0x5A5A;
    for (std::uint8_t x : b) c = static_cast<std::uint16_t>((c << 1 | c >> 15) ^ x);
    b.push_back(static_cast<std::uint8_t>(c));
    b.push_back(static_cast<std::uint8_t>(c >> 8));
    auto d = decodeSettings(b);
    CHECK(d.has_value());
    CHECK(d->speed == Speed::Fast);
    CHECK_EQ(d->targetScore, 15);
}

TEST(old_fixed_size_files_still_load) {
    std::vector<std::uint8_t> v1{'K', 'D', 'S', 1, 2, 0, 0, 0};
    std::uint8_t sum = 0x5A;
    for (std::size_t i = 0; i + 1 < 8; ++i) sum = static_cast<std::uint8_t>((sum << 1 | sum >> 7) ^ v1[i]);
    v1[7] = sum;
    auto up = decodeSettings(v1);
    CHECK(up.has_value());
    CHECK(up->language == Language::English);
    CHECK_EQ(up->targetScore, 15);
}

TEST(app_remembers_language_in_file) {
    const std::string path = "kortnen_test_dir/data/settings.dat";
    std::remove(path.c_str());
    SettingsFile file(path);
    CHECK(!file.load().has_value());
    App::Services services;
    services.settings = &file;
    {
        App app(services);
        stubn::ui::InputTracker in;
        for (int i = 0; i < 10; ++i) app.update(in.next(0, false));  // let the title fade in
        auto p = TitleScreen::itemRects()[TitleScreen::kLanguage].center();
        app.update(in.next(0, true, p));
        app.update(in.next(0, false));
        CHECK(app.context().settings.language == Language::Italian);
    }
    App again(services);
    CHECK(again.context().settings.language == Language::Italian);
    std::remove(path.c_str());
}

namespace {

wattn::Match playedMatch(std::uint64_t seed, int actions) {
    wattn::MatchSetup setup;
    setup.seed = seed;
    setup.difficulty = wattn::Difficulty::Normal;  // uses randomness
    setup.rules.blind = true;
    setup.rules.targetScore = 11;
    setup.seats = {wattn::SeatKind::Cpu, wattn::SeatKind::Cpu, wattn::SeatKind::Cpu, wattn::SeatKind::Cpu};
    wattn::Match m(setup);
    while (static_cast<int>(m.log().size()) < actions && m.game().phase() != wattn::Phase::MatchOver) {
        m.runCpus();
        if (m.game().phase() == wattn::Phase::HandOver) m.nextHand();
    }
    return m;
}

}  // namespace

TEST(save_and_restore_reproduces_the_exact_state) {
    for (int actions : {0, 7, 40, 95}) {
        wattn::Match m = playedMatch(1234 + static_cast<std::uint64_t>(actions), actions);
        SaveError err;
        auto saved = decodeSave(encodeSave(m), err);
        CHECK(saved.has_value());
        CHECK(err == SaveError::None);
        if (!saved) continue;
        wattn::Match r = restoreMatch(*saved);
        CHECK_EQ(r.log().size(), m.log().size());
        CHECK(r.game().phase() == m.game().phase());
        CHECK_EQ(r.game().scores()[0], m.game().scores()[0]);
        CHECK_EQ(r.game().scores()[1], m.game().scores()[1]);
        CHECK_EQ(r.game().dealer(), m.game().dealer());
        for (int s = 0; s < wattn::kSeats; ++s) {
            CHECK_EQ(r.game().hand(s).size(), m.game().hand(s).size());
            for (int i = 0; i < m.game().hand(s).size(); ++i)
                CHECK(r.game().hand(s).cards()[static_cast<std::size_t>(i)] == m.game().hand(s).cards()[static_cast<std::size_t>(i)]);
        }
        CHECK(r.setup().rules.blind);
        CHECK(r.setup().difficulty == wattn::Difficulty::Normal);
        // Random state: the next deals are identical too.
        wattn::Match a = m, b = r;
        for (int i = 0; i < 30; ++i) {
            a.runCpus();
            b.runCpus();
            if (a.game().phase() == wattn::Phase::HandOver) a.nextHand();
            if (b.game().phase() == wattn::Phase::HandOver) b.nextHand();
        }
        CHECK_EQ(a.log().size(), b.log().size());
        for (std::size_t i = 0; i < a.log().size() && i < b.log().size(); ++i)
            CHECK(a.log()[i].seat == b.log()[i].seat && a.log()[i].action.kind == b.log()[i].action.kind);
        CHECK_EQ(a.game().scores()[0], b.game().scores()[0]);
    }
}

TEST(saves_keep_requests_and_their_house_rules) {
    wattn::MatchSetup setup;
    setup.seed = 9;
    setup.seats = {wattn::SeatKind::Human, wattn::SeatKind::Human, wattn::SeatKind::Human, wattn::SeatKind::Human};
    setup.rules.weliGuater = cards::Rank::Ten;
    wattn::Match m(setup);
    CHECK(m.submit(0, wattn::Action::askBetter()));
    CHECK(m.submit(3, wattn::Action::accept()));
    CHECK(m.submit(0, wattn::Action::askSwap()));
    SaveError err;
    const auto data = encodeSave(m);
    const auto saved = decodeSave(data, err);
    CHECK(saved.has_value());
    if (!saved) return;
    CHECK(saved->setup.rules.weliGuater == cards::Rank::Ten);
    const wattn::Match r = restoreMatch(*saved);
    CHECK(r.game().request() == wattn::Request::Swap);
    CHECK(r.game().hand(0).cards()[0] == m.game().hand(0).cards()[0]);
}

TEST(saves_from_before_the_requests_still_load) {
    // Version 1 has no byte for the new rules (after the flags, offset 25).
    const wattn::Match m = [] {
        wattn::MatchSetup setup;
        setup.seed = 4;
        setup.rules.schlagSwap = setup.rules.betterCards = false;
        setup.seats.fill(wattn::SeatKind::Cpu);
        wattn::Match played(setup);
        played.runCpus();
        return played;
    }();
    auto data = encodeSave(m);
    data[3] = 1;
    data.resize(data.size() - 2);
    data.erase(data.begin() + 25);
    std::uint16_t c = 0x3C3C;
    for (std::uint8_t b : data) c = static_cast<std::uint16_t>((c << 1 | c >> 15) ^ b);
    data.push_back(static_cast<std::uint8_t>(c));
    data.push_back(static_cast<std::uint8_t>(c >> 8));
    SaveError err;
    const auto saved = decodeSave(data, err);
    CHECK(saved.has_value());
    if (!saved) return;
    CHECK(!saved->setup.rules.schlagSwap && !saved->setup.rules.betterCards);
    CHECK(saved->setup.rules.weliGuater == cards::Rank::Six);
    CHECK_EQ(saved->log.size(), m.log().size());
}

TEST(broken_saves_are_rejected_gracefully) {
    wattn::Match m = playedMatch(5, 30);
    auto data = encodeSave(m);
    SaveError err;
    auto bad = data;
    bad[20] ^= 0xFF;
    CHECK(!decodeSave(bad, err).has_value());
    CHECK(err == SaveError::Corrupt);
    auto future = data;
    future[3] = 99;
    CHECK(!decodeSave(future, err).has_value());
    CHECK(err == SaveError::Incompatible);
    std::vector<std::uint8_t> tiny{'K', 'S'};
    CHECK(!decodeSave(tiny, err).has_value());
    SaveFile missing("kortnen_test_dir/none.sav");
    missing.remove();
    CHECK(!missing.load(err).has_value());
    CHECK(err == SaveError::Missing);
    SaveFile file("kortnen_test_dir/data/match.sav");
    CHECK(file.save(m));
    CHECK(file.exists());
    CHECK(file.load(err).has_value());
    file.remove();
    CHECK(!file.exists());
}

TEST(save_and_exit_then_continue) {
    const std::string path = "kortnen_test_dir/data/flow.sav";
    SaveFile save(path);
    save.remove();
    App::Services services;
    services.save = &save;
    App app(services);
    stubn::ui::InputTracker in;
    auto settle = [&] {
        for (int i = 0; i < 10; ++i) app.update(in.next(0, false));
    };
    auto tap = [&](stubn::gfx::Point p) {
        app.update(in.next(0, true, p));
        app.update(in.next(0, false));
    };
    auto press = [&](std::uint32_t b) {
        app.update(in.next(b, false));
        app.update(in.next(0, false));
    };
    settle();
    tap(TitleScreen::itemRects()[TitleScreen::kWattn].center());
    settle();
    CHECK(!app.context().hasSave);
    tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kNew].center());
    settle();
    press(stubn::ui::kButtonA);
    settle();
    // Play a little, then save and exit.
    for (int i = 0; i < 400; ++i) app.update(in.next(i % 8 == 0 ? stubn::ui::kButtonA : 0u, false));
    while (app.wattn().mode() == WattnScreen::Mode::Coaching) press(stubn::ui::kButtonA);
    const std::size_t shown = app.wattn().game().trickNumber();
    const int handsBefore = app.wattn().game().handsPlayed();
    press(stubn::ui::kButtonStart);
    tap(WattnScreen::pauseRects()[WattnScreen::kSaveExit].center());
    settle();
    CHECK(app.screen() == ScreenId::WattnMenu);
    CHECK(app.context().hasSave);
    CHECK(save.exists());
    tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kContinue].center());
    settle();
    CHECK(app.screen() == ScreenId::Wattn);
    // The restored table catches up with the saved log.
    for (int i = 0; i < 2000; ++i) app.update(in.next(0, false));
    CHECK(app.wattn().game().handsPlayed() >= handsBefore);
    (void)shown;
    save.remove();
}

TEST(broken_save_is_reported_and_removed) {
    const std::string path = "kortnen_test_dir/data/broken.sav";
    const std::vector<std::uint8_t> junk{'K', 'S', 'V', 1, 0, 0, 0, 0, 9, 9};
    CHECK(writeFile(path, junk));
    SaveFile save(path);
    App::Services services;
    services.save = &save;
    App app(services);
    CHECK(app.context().hasSave);
    stubn::ui::InputTracker in;
    for (int i = 0; i < 10; ++i) app.update(in.next(0, false));
    app.update(in.next(0, true, TitleScreen::itemRects()[TitleScreen::kWattn].center()));
    app.update(in.next(0, false));
    for (int i = 0; i < 10; ++i) app.update(in.next(0, false));
    app.update(in.next(0, true, WattnMenuScreen::itemRects()[WattnMenuScreen::kContinue].center()));
    app.update(in.next(0, false));
    CHECK(app.screen() == ScreenId::WattnMenu);  // stays in the menu with a notice
    CHECK(!app.context().hasSave);
    CHECK(!save.exists());
}

TEST(volumes_are_saved_and_old_on_off_files_still_load) {
    Settings s;
    s.music = 3;
    s.sound = 7;
    auto d = decodeSettings(encodeSettings(s));
    CHECK(d && d->music == 3 && d->sound == 7);
    // A 0.x file only knew on/off: drop the volume entries (tag, 2, lo, hi)
    // and fix the checksum the way an old build wrote it.
    s.music = 0;
    s.sound = 10;
    std::vector<std::uint8_t> old = encodeSettings(s);
    old.resize(old.size() - 2 - 8);
    std::uint16_t c = 0x5A5A;
    for (std::uint8_t b : old) c = static_cast<std::uint16_t>((c << 1 | c >> 15) ^ b);
    old.push_back(static_cast<std::uint8_t>(c));
    old.push_back(static_cast<std::uint8_t>(c >> 8));
    d = decodeSettings(old);
    CHECK(d.has_value());
    CHECK_EQ(d->music, 0);
    CHECK_EQ(d->sound, 10);
}

TEST_MAIN()
