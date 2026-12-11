// Raafn remembers language, volumes and the last legend.

#include <cstdio>
#include <string>

#include "app.hpp"
#include "audio_recorder.hpp"
#include "settings.hpp"
#include "test.hpp"

using namespace raafn;
namespace ui = stubn::ui;

TEST(settings_round_trip_and_reject_damage) {
    Settings s;
    s.language = Language::SouthTyrolean;
    s.music = 3;
    s.effects = 0;
    s.fighter = 1;
    auto data = encodeSettings(s);
    auto back = decodeSettings(data);
    CHECK(back.has_value() && *back == s);
    data[5] ^= 1;
    CHECK(!decodeSettings(data).has_value());
    CHECK(!decodeSettings({}).has_value());
}

TEST(the_app_remembers_between_sessions) {
    AudioRecorder audio;
    const std::string path = "raafn_test_settings.dat";
    std::remove(path.c_str());
    {
        App app(path);
        ui::InputTracker t;
        app.update(t.next(ui::kButtonUp, false));  // language
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonA, false));
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonUp, false));  // effects
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonLeft, false));
        app.update(t.next(0, false));
        CHECK(app.language() == Language::Italian);
    }
    stubn::audio::setEffectsVolume(10);
    App again(path);
    CHECK(again.language() == Language::Italian);
    CHECK_EQ(stubn::audio::effectsVolume(), 9);
    std::remove(path.c_str());
    stubn::audio::setEffectsVolume(10);
}

TEST(muting_music_and_effects_survives_reopening) {
    AudioRecorder audio;
    const std::string path = "raafn_test_muted.dat";
    std::remove(path.c_str());
    {
        App app(path);
        ui::InputTracker input;
        for (int button : {2, 3}) {
            const auto r = App::titleButton(button);
            app.update(input.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
            app.update(input.next(0, false));
        }
        CHECK_EQ(stubn::audio::musicVolume(), 0);
        CHECK_EQ(stubn::audio::effectsVolume(), 0);
    }
    stubn::audio::setMusicVolume(10);
    stubn::audio::setEffectsVolume(10);
    App reopened(path);
    CHECK_EQ(stubn::audio::musicVolume(), 0);
    CHECK_EQ(stubn::audio::effectsVolume(), 0);
    std::remove(path.c_str());
}

TEST_MAIN()
