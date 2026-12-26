// The app on a simulated console: every page by buttons and by touch,
// sampling, vocal takes on a real file, saving, and the strings.

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "app.hpp"
#include "fake_audio.hpp"
#include "kit.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "stubn/storage/file.hpp"
#include "test.hpp"

using namespace studio;
namespace ui = stubn::ui;

namespace {

std::string tempDir(const char* name) {
    const auto p = std::filesystem::temp_directory_path() / (std::string("stubn-studio-") + name);
    std::filesystem::remove_all(p);
    return p.string();
}

struct Harness {
    std::vector<gfx::Color> pixels = std::vector<gfx::Color>(2 * 256 * 192);
    gfx::Canvas top{pixels.data(), 256, 192};
    gfx::Canvas bottom{pixels.data() + 256 * 192, 256, 192};
    std::unique_ptr<Engine> engine = std::make_unique<Engine>();
    std::unique_ptr<FakeAudio> audio = std::make_unique<FakeAudio>(*engine);
    std::unique_ptr<App> app;
    ui::InputTracker tracker;

    explicit Harness(const std::string& dir = {}) {
        app = std::make_unique<App>(*engine, *audio, dir);
        app->draw(top, bottom, {true, true});
    }
    void frame(std::uint32_t held = 0, bool touching = false, gfx::Point at = {}) {
        audio->videoFrame();
        app->draw(top, bottom, app->update(tracker.next(held, touching, at)));
    }
    void frames(int n) {
        for (int i = 0; i < n; ++i) frame();
    }
    void press(std::uint32_t b) { frame(b), frame(); }
    void open(App::Page p) { tap(App::tab(static_cast<int>(p))); }
    void tap(const gfx::Rect& r) { frame(0, true, r.center()), frame(); }
};

}  // namespace

TEST(beat_page_works_by_buttons) {
    Harness h;
    clearSong(*h.engine);
    h.press(ui::kButtonR);
    CHECK_EQ(h.app->track(), 1);
    h.press(ui::kButtonDown);
    h.press(ui::kButtonRight);
    h.press(ui::kButtonA);
    CHECK_EQ(int{h.engine->patterns[0].notes[1][9]}, kBaseNote);
    h.press(ui::kButtonX);
    CHECK_EQ(int{h.engine->patterns[0].notes[1][9]}, kBaseNote + 1);
    h.frame(ui::kButtonB);
    h.frame(ui::kButtonB | ui::kButtonRight);
    h.frame(0);
    CHECK_EQ(h.engine->bpm(), 111);
    h.frame(ui::kButtonB);
    h.frame(ui::kButtonB | ui::kButtonA);
    h.frame(0);
    CHECK_EQ(int{h.engine->patterns[0].notes[1][9]}, 0);
    h.press(ui::kButtonStart);
    h.frames(5);
    CHECK(h.engine->playing());
    h.press(ui::kButtonStart);
    h.frames(5);
    CHECK(!h.engine->playing());
}

TEST(beat_page_works_by_touch) {
    Harness h;
    clearSong(*h.engine);
    h.tap(App::trackButton(4));
    h.tap(App::stepButton(12));
    CHECK_EQ(int{h.engine->patterns[0].notes[4][12]}, defaultNote(4));
    h.tap(App::noteDown());
    CHECK_EQ(int{h.engine->patterns[0].notes[4][12]}, defaultNote(4) - 1);
    h.tap(App::tempoDown());
    CHECK_EQ(h.engine->bpm(), 109);
    h.tap(App::clearButton());
    CHECK_EQ(int{h.engine->patterns[0].notes[4][12]}, 0);
    h.tap(App::playButton());
    h.frames(5);
    CHECK(h.engine->playing());
}

TEST(touch_targets_are_big_enough_and_do_not_overlap) {
    const auto check = [](std::vector<gfx::Rect> rects) {
        for (int i = 0; i < static_cast<int>(App::Page::Count); ++i) rects.push_back(App::tab(i));
        for (std::size_t i = 0; i < rects.size(); ++i) {
            CHECK(rects[i].w >= 24 && rects[i].h >= 24);
            CHECK(rects[i].x >= 0 && rects[i].right() <= 256 && rects[i].bottom() <= 192);
            for (std::size_t k = 0; k < i; ++k) CHECK(rects[i].intersect(rects[k]).empty());
        }
    };
    std::vector<gfx::Rect> beat{App::noteDown(), App::noteUp(),     App::tempoDown(),
                                App::tempoUp(),  App::playButton(), App::clearButton()};
    for (int t = 0; t < kTracks; ++t) beat.push_back(App::trackButton(t));
    for (int s = 0; s < kSteps; ++s) beat.push_back(App::stepButton(s));
    check(beat);
    std::vector<gfx::Rect> pads{App::octaveDown(), App::octaveUp(), App::sampleRecord()};
    for (int i = 0; i < 12; ++i) pads.push_back(App::padButton(i));
    check(pads);
    check({App::vocalRecord(), App::vocalPlay(), App::vocalToggle(), App::offsetDown(),
           App::offsetUp()});
    std::vector<gfx::Rect> song{App::songPlay(), App::barInsert(), App::barDelete(),
                                App::barPage()};
    for (int i = 0; i < App::kBarsShown; ++i) song.push_back(App::barButton(i));
    for (int p = 0; p < kPatterns; ++p) song.push_back(App::letterButton(p));
    check(song);
    std::vector<gfx::Rect> setup;
    for (int i = 0; i < App::kSetupItems; ++i) setup.push_back(App::setupItem(i));
    check(setup);
}

TEST(microphone_sample_is_trimmed_loud_and_playable) {
    const std::string dir = tempDir("sample");
    {
        Harness h(dir);
        h.press(ui::kButtonSelect);
        CHECK(h.app->page() == App::Page::Song);
        h.press(ui::kButtonSelect);
        CHECK(h.app->page() == App::Page::Sample);
        const std::uint32_t start = h.audio->playedFrames();
        // A quiet half-second tone on a DC offset, 1.5 s after pressing record.
        h.audio->room = [start](std::uint32_t f) {
            const std::uint32_t t = f - start;
            const bool on = t > 49000 && t < 65000;
            return static_cast<std::int16_t>(900 + (on ? (t % 64 < 32 ? 2000 : -2000) : 0));
        };
        h.tap(App::sampleRecord());
        CHECK(h.app->mic() == App::Mic::Sampling);
        h.frames(180);
        h.tap(App::sampleRecord());
        CHECK(h.app->mic() == App::Mic::Off);
        CHECK(!h.audio->micOn());
        // 8000 microphone samples of tone plus a little room around it.
        CHECK(h.app->sample().length() > 7900 && h.app->sample().length() < 9800);
        h.frames(10);
        h.audio->output.clear();
        h.tap(App::padButton(0));
        h.frames(10);
        int peak = 0;
        for (std::int16_t s : h.audio->output) peak = std::max(peak, std::abs(int{s}));
        CHECK(peak > 12000);
    }
    Harness again(dir);
    CHECK(!again.app->sample().empty());
}

TEST(silence_keeps_the_previous_sample) {
    Harness h(tempDir("silence"));
    h.open(App::Page::Sample);
    h.press(ui::kButtonX);
    h.frames(60);
    h.press(ui::kButtonX);
    CHECK(h.app->sample().empty());
    h.press(ui::kButtonA);  // Nothing to play, nothing breaks.
    h.audio->micWorks = false;
    h.press(ui::kButtonX);
    CHECK(h.app->mic() == App::Mic::Off);
}

TEST(sampling_stops_when_the_memory_is_full) {
    Harness h;
    h.open(App::Page::Sample);
    h.audio->room = [](std::uint32_t f) {
        return static_cast<std::int16_t>(f % 64 < 32 ? 9000 : -9000);
    };
    h.press(ui::kButtonX);
    h.frames(60 * 6);
    CHECK(h.app->mic() == App::Mic::Off);
    CHECK(h.app->sample().length() > 65000);
}

TEST(a_vocal_lands_exactly_where_it_was_sung) {
    const std::string dir = tempDir("vocal");
    Harness h(dir);
    clearSong(*h.engine);
    h.open(App::Page::Vocal);
    CHECK(h.app->page() == App::Page::Vocal);
    // The singer hears the song and claps exactly 1 and 6 seconds into it.
    const auto clap = [&](std::uint32_t f) {
        if (!h.engine->songStarted()) return std::int16_t{0};
        const std::int32_t t = static_cast<std::int32_t>(f - h.engine->songStart());
        const bool now = (t >= 32768 && t < 32800) || (t >= 6 * 32768 && t < 6 * 32768 + 32);
        return static_cast<std::int16_t>(now ? 20000 : 0);
    };
    h.audio->room = clap;
    h.press(ui::kButtonX);
    h.frames(60 * 10);
    CHECK(h.app->mic() == App::Mic::Vocal);
    h.press(ui::kButtonSelect);  // Locked while recording.
    CHECK(h.app->page() == App::Page::Vocal);
    h.press(ui::kButtonX);
    CHECK(h.app->mic() == App::Mic::Off);
    CHECK(h.app->vocalLength() > 7 * kMicRate);

    const auto heardAt = [&]() {
        h.frames(10);
        h.audio->output.clear();
        const std::uint32_t base = h.engine->rendered();
        h.press(ui::kButtonStart);
        h.frames(60 * 7);
        std::vector<int> at;
        const auto& o = h.audio->output;
        for (std::size_t i = 1; 2 * i < o.size(); ++i)
            if (o[2 * i] > 8000 && o[2 * i - 2] <= 8000)
                at.push_back(static_cast<int>(i + base - h.engine->songStart()));
        h.press(ui::kButtonStart);
        return at;
    };
    std::vector<int> at = heardAt();
    CHECK_EQ(at.size(), std::size_t{2});
    if (at.size() == 2) {
        CHECK(std::abs(at[0] - 32768) <= 4);
        CHECK(std::abs(at[1] - 6 * 32768) <= 4);
    }
    CHECK_EQ(h.engine->tapeUnderruns(), 0u);

    // Moved 50 ms later, and then switched off.
    for (int i = 0; i < 10; ++i) h.press(ui::kButtonRight);
    CHECK_EQ(h.app->offsetMs(), 50);
    at = heardAt();
    CHECK_EQ(at.size(), std::size_t{2});
    if (!at.empty()) CHECK(std::abs(at[0] - 32768 - 1636) <= 6);
    h.press(ui::kButtonA);
    CHECK(!h.app->vocalOn());
    CHECK(heardAt().empty());

    // Everything is still there after switching the console off and on.
    h.frames(200);
    Harness again(dir);
    CHECK(!again.app->vocalOn());
    CHECK_EQ(again.app->offsetMs(), 50);
    CHECK_EQ(again.app->vocalLength(), h.app->vocalLength());
}

TEST(vocal_needs_a_card_and_start_ends_the_take) {
    Harness none;
    none.open(App::Page::Vocal);
    none.press(ui::kButtonX);
    CHECK(none.app->mic() == App::Mic::Off);

    Harness h(tempDir("start"));
    h.open(App::Page::Vocal);
    h.press(ui::kButtonX);
    h.frames(30);
    h.press(ui::kButtonStart);  // Cancelled during the count-in.
    CHECK(h.app->mic() == App::Mic::Off);
    CHECK_EQ(h.app->vocalLength(), 0u);
}

TEST(song_and_language_are_saved) {
    const std::string dir = tempDir("song");
    {
        Harness h(dir);
        h.open(App::Page::Setup);
        h.tap(App::setupItem(0));
        h.tap(App::setupItem(3));
        CHECK(h.app->page() == App::Page::Setup);  // Asks first
        CHECK(h.engine->patterns[0].notes[0][0] != 0);
        h.tap(App::setupItem(3));
        CHECK(h.app->page() == App::Page::Beat);
        h.tap(App::stepButton(3));
        h.tap(App::tempoUp());
        h.open(App::Page::Song);
        h.tap(App::letterButton(4));
        h.tap(App::letterButton(1));
        h.frames(200);
    }
    Harness h(dir);
    CHECK(h.app->language() == Language::Italian);
    CHECK_EQ(int{h.engine->patterns[0].notes[0][3]}, kBaseNote);
    CHECK_EQ(int{h.engine->patterns[0].notes[0][0]}, 0);
    CHECK_EQ(h.engine->bpm(), 111);
    CHECK_EQ(int{h.engine->song.length}, 2);
    CHECK_EQ(int{h.engine->song.bars[0]}, 4);
    CHECK_EQ(int{h.engine->song.bars[1]}, 1);
}

TEST(song_page_builds_a_song_by_touch_and_by_buttons) {
    Harness h;
    clearSong(*h.engine);
    h.open(App::Page::Song);
    const auto song = [&] {
        std::string s;
        for (int i = 0; i < h.engine->song.length; ++i)
            s += static_cast<char>('A' + h.engine->song.bars[i]);
        return s;
    };
    for (int p : {2, 0, 1, 1}) h.tap(App::letterButton(p));
    CHECK_EQ(song(), std::string("CABB"));
    h.tap(App::barButton(1));
    h.tap(App::barInsert());
    CHECK_EQ(song(), std::string("CAABB"));
    h.tap(App::barDelete());
    CHECK_EQ(song(), std::string("CABB"));

    h.press(ui::kButtonL);
    h.press(ui::kButtonX);
    CHECK_EQ(song(), std::string("DABB"));
    h.press(ui::kButtonY);
    h.press(ui::kButtonR);
    CHECK_EQ(h.app->bar(), 4);
    h.press(ui::kButtonA);
    CHECK_EQ(song(), std::string("CABBB"));
    for (int i = 0; i < 10; ++i) h.press(ui::kButtonL), h.press(ui::kButtonB);
    CHECK_EQ(song(), std::string("B"));  // Never empty
    for (int i = 0; i < 80; ++i) h.press(ui::kButtonA);
    CHECK_EQ(int{h.engine->song.length}, kMaxBars);
    h.tap(App::barPage());
    CHECK(h.app->bar() < App::kBarsShown);
}

TEST(song_stops_at_its_end_and_starts_at_the_cursor) {
    Harness h;
    h.engine->setBpm(200);  // A bar lasts 1.2 seconds.
    h.open(App::Page::Song);
    h.press(ui::kButtonR);
    h.press(ui::kButtonLeft);
    h.press(ui::kButtonLeft);  // Second to last bar
    h.press(ui::kButtonStart);
    h.frames(60);
    CHECK(h.engine->playing());
    CHECK_EQ(h.engine->step() / kSteps, 6);
    h.frames(100);
    CHECK(!h.engine->playing());
    h.press(ui::kButtonStart);  // One press starts it again.
    h.frames(10);
    CHECK(h.engine->playing());
}

TEST(patterns_can_be_copied) {
    Harness h;
    const auto held = [&](std::uint32_t b) {
        h.frame(ui::kButtonB);
        h.frame(ui::kButtonB | b);
        h.frame(0);
    };
    held(ui::kButtonUp);  // Nothing copied yet: nothing is lost.
    CHECK(h.engine->patterns[0].notes[5][0] != 0);
    held(ui::kButtonDown);
    held(ui::kButtonL);
    CHECK_EQ(h.app->pattern(), 7);
    held(ui::kButtonUp);
    CHECK_EQ(int{h.engine->patterns[7].notes[5][0]}, int{h.engine->patterns[0].notes[5][0]});
    CHECK(h.engine->patterns[7].notes[5][0] != 0);
    h.tap(App::patternUp());
    CHECK_EQ(h.app->pattern(), 0);
}

TEST(vocal_follows_the_song_from_any_bar_and_holds_it_open) {
    const std::string dir = tempDir("frombar");
    std::filesystem::create_directories(dir);
    {
        // Eight seconds with a click at 3 and at 7 seconds.
        std::vector<std::int16_t> take(8 * 16384);
        for (int at : {3, 7})
            for (int i = 0; i < 16; ++i) take[static_cast<std::size_t>(at * 16384 + i)] = 20000;
        WavWriter w;
        CHECK(w.open(dir + "/vocal.wav", kMicRate));
        CHECK(w.append(take.data(), static_cast<std::uint32_t>(take.size())));
        CHECK(w.close());
    }
    Harness h(dir);
    clearSong(*h.engine);
    h.engine->setBpm(120);  // A bar lasts 2 seconds.
    h.open(App::Page::Song);
    h.press(ui::kButtonA);  // Two bars, shorter than the vocal
    h.press(ui::kButtonL);
    h.press(ui::kButtonRight);
    h.frames(5);
    h.audio->output.clear();
    const std::uint32_t base = h.engine->rendered();
    h.press(ui::kButtonStart);
    h.frames(30);
    const std::uint32_t top = h.engine->songStart();
    h.frames(60 * 5);
    CHECK(h.engine->playing());  // Repeats until the vocal is over.
    h.frames(180);               // Up to the end of the bar in which the take ends
    CHECK(!h.engine->playing());
    std::vector<int> at;
    const auto& o = h.audio->output;
    for (std::size_t i = 1; 2 * i < o.size(); ++i)
        if (o[2 * i] > 8000 && o[2 * i - 2] <= 8000)
            at.push_back(static_cast<int>(base + static_cast<std::uint32_t>(i) - top));
    CHECK_EQ(at.size(), std::size_t{2});
    if (at.size() == 2) {
        CHECK(std::abs(at[0] - 3 * 32768) <= 2);
        CHECK(std::abs(at[1] - 7 * 32768) <= 2);
    }
    CHECK_EQ(h.engine->tapeUnderruns(), 0u);
    // On the Beat page the pattern loops without the vocal.
    h.open(App::Page::Beat);
    h.press(ui::kButtonStart);
    h.frames(60 * 6);
    CHECK(h.engine->playing());
    CHECK(!h.engine->playingSong());
}

TEST(songs_of_the_prototype_still_load) {
    const std::string dir = tempDir("v1");
    std::vector<std::uint8_t> d(144);
    const std::uint8_t head[] = {'S', 'T', 'U', '1', 2, 95, 1, 0, 0, 0, 0, 0x10, 0, 0};
    std::copy(std::begin(head), std::end(head), d.begin());
    d[14 + 16 * 4 + 2] = 40;
    const std::uint16_t sum = stubn::storage::checksum16({d.data(), 142});
    d[142] = static_cast<std::uint8_t>(sum);
    d[143] = static_cast<std::uint8_t>(sum >> 8);
    CHECK(stubn::storage::writeFile(dir + "/song.dat", d));
    Harness h(dir);
    CHECK_EQ(h.engine->bpm(), 95);
    CHECK_EQ(int{h.engine->patterns[0].notes[4][2]}, 40);
    CHECK_EQ(int{h.engine->song.length}, 1);
    CHECK(h.app->language() == Language::English);
}

TEST(strings_have_glyphs_and_fit) {
    const auto& font = gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const auto lang = static_cast<Language>(l);
        const auto width = [&](Text t) { return gfx::measureText(font, tr(lang, t)); };
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            const std::string_view s = tr(lang, static_cast<Text>(t));
            CHECK(!s.empty());
            for (std::size_t pos = 0; pos < s.size();) {
                const char32_t cp = gfx::decodeUtf8(s, pos);
                CHECK(cp == U' ' || font.find(cp) != nullptr);
            }
        }
        for (Text t :
             {Text::TabBeat, Text::TabSong, Text::TabSample, Text::TabVocal, Text::TabSetup})
            CHECK(width(t) <= App::tab(0).w - 8);
        for (Text t : {Text::HintBeat1, Text::HintBeat2, Text::HintBeat3, Text::HintSong1,
                       Text::HintSong2, Text::HintSong3, Text::HintSample1, Text::HintSample2,
                       Text::HintVocal1, Text::HintVocal2, Text::HintSetup, Text::NoCard,
                       Text::CardError, Text::NoMic, Text::VocalEmpty, Text::VocalReady})
            CHECK(width(t) <= 246);
        // Next to the length of the sample
        for (Text t : {Text::SampleQuiet, Text::SampleReady, Text::Recording, Text::GetReady,
                       Text::SampleEmpty})
            CHECK(width(t) <= (t == Text::SampleReady || t == Text::Recording ? 195 : 246));
        for (Text t : {Text::Play, Text::Stop}) CHECK(width(t) <= App::playButton().w - 8);
        CHECK(width(Text::Clear) <= App::clearButton().w - 8);
        for (Text t : {Text::Listen, Text::VocalOn, Text::VocalOff})
            CHECK(width(t) <= App::vocalToggle().w - 8);
        for (Text t : {Text::Console, Text::SoundLoad, Text::CardSlowest, Text::Dropouts})
            CHECK(width(t) <= 170);
        CHECK(gfx::measureText(font, std::string(tr(lang, Text::Note)) + " G#6") <=
              App::noteUp().x - App::noteDown().right());
        for (Text t : {Text::CopyPattern, Text::PastePattern, Text::NewSong, Text::DemoSong,
                       Text::ReallyReplace})
            CHECK(width(t) <= App::setupItem(0).w - 28);
        CHECK(width(Text::VocalOff) <= 160);
        CHECK(gfx::countLines(gfx::wrapText(font, tr(lang, Text::Headphones), 232)) <= 2);
    }
    for (int t = 0; t < kTracks; ++t)
        CHECK(gfx::measureText(font, trackName(t)) <= App::trackButton(t).w - 2);
}

TEST_MAIN()
