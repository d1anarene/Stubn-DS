#include <cstdio>
#include <string>

#include "app.hpp"
#include "savegame.hpp"
#include "settings.hpp"
#include "test.hpp"

using namespace kortnen;

TEST(settings_round_trip_with_every_field) {
    Settings s;
    s.language = Language::SouthTyrolean;
    s.playerName = "Vroni";
    s.deckTheme = 1;
    s.backTheme = 2;
    s.tableTheme = 1;
    s.sound = false;
    s.animations = false;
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
    s.matchesPlayed = 300;
    s.matchesWon = 299;
    auto d = decodeSettings(encodeSettings(s));
    CHECK(d.has_value() && *d == s);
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
    {
        App app(nullptr, &file);
        stubn::ui::InputTracker in;
        auto p = TitleScreen::itemRects()[TitleScreen::kLanguage].center();
        app.update(in.next(0, true, p));
        app.update(in.next(0, false));
        CHECK(app.context().settings.language == Language::Italian);
    }
    App again(nullptr, &file);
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

TEST_MAIN()
