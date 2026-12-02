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
        CHECK(app.context().language == Language::Italian);
    }
    App again(nullptr, &file);
    CHECK(again.context().language == Language::Italian);
    std::remove(path.c_str());
}

TEST_MAIN()
