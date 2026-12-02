#include <cstdio>
#include <string>

#include "app.hpp"
#include "settings.hpp"
#include "test.hpp"

using namespace kortnen;

TEST(settings_round_trip) {
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        Settings s{static_cast<Language>(l)};
        auto d = decodeSettings(encodeSettings(s));
        CHECK(d.has_value() && *d == s);
    }
}

TEST(house_rules_round_trip_and_old_files_upgrade) {
    Settings s;
    s.language = Language::SouthTyrolean;
    s.targetScore = 11;
    s.trumpObligation = wattn::TrumpObligation::Never;
    s.guater = false;
    CHECK(*decodeSettings(encodeSettings(s)) == s);
    // A version-1 file (language only) still loads, with default rules.
    SettingsBlob v1{'K', 'D', 'S', 1, 2, 0, 0, 0};
    std::uint8_t sum = 0x5A;
    for (std::size_t i = 0; i + 1 < v1.size(); ++i) sum = static_cast<std::uint8_t>((sum << 1 | sum >> 7) ^ v1[i]);
    v1.back() = sum;
    auto up = decodeSettings(v1);
    CHECK(up.has_value());
    CHECK(up->language == Language::English);
    CHECK_EQ(up->targetScore, 15);
}

TEST(corrupted_settings_are_rejected) {
    SettingsBlob b = encodeSettings(Settings{Language::English});
    b[4] ^= 1;
    CHECK(!decodeSettings(b).has_value());
    SettingsBlob junk{};
    CHECK(!decodeSettings(junk).has_value());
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

TEST_MAIN()
