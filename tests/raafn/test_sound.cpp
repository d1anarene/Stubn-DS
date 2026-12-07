// Raafn music, fight sounds and the title's sound switches.

#include <string>

#include "app.hpp"
#include "audio_recorder.hpp"
#include "stubn/gfx/font.hpp"
#include "test.hpp"

using namespace raafn;
namespace ui = stubn::ui;

namespace {

int sfx(Sfx s) { return static_cast<int>(s); }
int track(Music m) { return static_cast<int>(m); }

void tap(App& app, ui::InputTracker& t, stubn::gfx::Rect r) {
    const stubn::gfx::Point p{r.x + r.w / 2, r.y + r.h / 2};
    app.update(t.next(0, true, p));
    app.update(t.next(0, false, p));
}

}  // namespace

TEST(sound_switch_labels_fit) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        for (Text name : {Text::Music, Text::Sound})
            for (Text state : {Text::On, Text::Off}) {
                const std::string label =
                    std::string(tr(lang, name)) + ": " + std::string(tr(lang, state));
                CHECK(stubn::gfx::measureText(font, label) <= App::titleButton(2).w - 8);
            }
    }
    for (int i = 0; i < 5; ++i) CHECK(App::titleButton(i).h >= 24);
    CHECK(App::titleButton(4).bottom() <= 172);
}

TEST(title_loops_the_menu_tune_and_fights_take_turns) {
    AudioRecorder audio;
    App app;
    ui::InputTracker t;
    CHECK_EQ(audio.playing, track(Music::Menu));
    CHECK(audio.loop);
    app.update(t.next(ui::kButtonA, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));  // Ötzi
    CHECK(app.screen() == App::Screen::Duel);
    CHECK_EQ(audio.playing, track(Music::Fight1));
    CHECK(!audio.loop);
    // A finished fight track hands over to the next one.
    audio.ended = true;
    app.update(t.next(0, false));
    CHECK_EQ(audio.playing, track(Music::Fight2));
    app.update(t.next(ui::kButtonStart, false));
    CHECK_EQ(audio.playing, track(Music::Menu));
    CHECK_EQ(audio.count(sfx(Sfx::Back)), 1);
    // The next duel starts with the next tune.
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));
    CHECK_EQ(audio.playing, track(Music::Fight3));
}

TEST(fights_make_sounds) {
    AudioRecorder audio;
    App app;
    ui::InputTracker t;
    tap(app, t, App::titleButton(1));
    tap(app, t, App::fighterCard(0));
    CHECK(app.screen() == App::Screen::Training);
    CHECK_EQ(audio.count(sfx(Sfx::Confirm)), 2);  // title and character select
    CHECK_EQ(audio.count(sfx(Sfx::Round)), 1);
    for (int i = 0; i < 200; ++i) app.update(t.next(ui::kButtonRight, false));
    app.update(t.next(ui::kButtonB, false));
    for (int i = 0; i < 40; ++i) app.update(t.next(0, false));
    CHECK(app.fight().fighter(1).health < kMaxHealth);
    CHECK_EQ(audio.count(sfx(Sfx::Whoosh)), 1);
    CHECK_EQ(audio.count(sfx(Sfx::HeavyHit)), 1);
}

TEST(duel_end_plays_the_result) {
    AudioRecorder audio;
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonA, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i <= Duel::kRoundTicks && !app.duel().roundOver; ++i)
            app.update(t.next(0, false));
        if (round == 0) app.update(t.next(ui::kButtonA, false));
    }
    CHECK(app.duel().complete());
    CHECK_EQ(audio.count(sfx(Sfx::Defeat)), 1);
    CHECK_EQ(audio.count(sfx(Sfx::Ko)), 2);
}

TEST(music_and_effects_switch_off_separately_by_buttons_and_touch) {
    AudioRecorder audio;
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonDown, false));
    CHECK_EQ(audio.count(sfx(Sfx::Move)), 1);
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonDown, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));  // music off
    CHECK(!stubn::audio::musicEnabled());
    CHECK_EQ(audio.playing, -1);
    CHECK(stubn::audio::effectsEnabled());
    tap(app, t, App::titleButton(3));  // effects off
    CHECK(!stubn::audio::effectsEnabled());
    const auto heard = audio.effects.size();
    app.update(t.next(ui::kButtonUp, false));
    CHECK_EQ(audio.effects.size(), heard);
    tap(app, t, App::titleButton(2));  // music back on
    CHECK_EQ(audio.playing, track(Music::Menu));
    tap(app, t, App::titleButton(3));
    CHECK(stubn::audio::effectsEnabled());
    CHECK(app.screen() == App::Screen::Title);
    // Volume steps: the "+" and "-" ends by touch, left/right on buttons.
    const auto r = App::titleButton(2);
    app.update(t.next(0, true, {r.right() - 8, r.y + 10}));
    app.update(t.next(0, false));
    app.update(t.next(0, true, {r.right() - 8, r.y + 10}));
    app.update(t.next(0, false));
    CHECK_EQ(stubn::audio::musicVolume(), 3);
    app.update(t.next(0, true, {r.x + 8, r.y + 10}));
    app.update(t.next(0, false));
    CHECK_EQ(stubn::audio::musicVolume(), 2);
    app.update(t.next(ui::kButtonLeft, false));
    app.update(t.next(0, false));
    CHECK_EQ(stubn::audio::musicVolume(), 1);
    CHECK_EQ(audio.musicLevel, 1);
    stubn::audio::setMusicEnabled(true);
    stubn::audio::setEffectsEnabled(true);
}

TEST_MAIN()
