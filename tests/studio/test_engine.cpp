// Sequencer timing, mixing and the vocal track's place in the song.

#include <cstdlib>
#include <memory>
#include <vector>

#include "engine.hpp"
#include "kit.hpp"
#include "test.hpp"

using namespace studio;

namespace {

/// A sample that is a single full-scale spike: shows exactly when a note
/// starts.
std::int16_t gSpike[201] = {32000, 32000};

struct Rig {
    std::unique_ptr<Engine> engine = std::make_unique<Engine>();
    Sample spike;
    std::vector<std::int16_t> out;

    Rig() {
        spike.data = gSpike;
        spike.length = 200;
        spike.baseStep = 65536;
        for (Instrument& i : engine->instruments) {
            i.sample = &spike;
            i.level = 32767;
        }
    }
    void render(int frames, int block = 512) {
        while (frames > 0) {
            const int n = frames < block ? frames : block;
            const std::size_t at = out.size();
            out.resize(at + static_cast<std::size_t>(2 * n));
            engine->render(out.data() + at, n);
            frames -= n;
        }
    }
    std::vector<int> onsets() const {
        std::vector<int> r;
        for (std::size_t i = 0; i * 2 < out.size(); ++i)
            if (out[2 * i] > 10000 && (i == 0 || out[2 * i - 2] <= 10000))
                r.push_back(static_cast<int>(i));
        return r;
    }
};

}  // namespace

TEST(steps_land_on_the_exact_sample_without_drift) {
    for (int bpm : {60, 97, 120, 173, 200}) {
        Rig rig;
        rig.engine->setBpm(bpm);
        for (int s = 0; s < kSteps; ++s) rig.engine->patterns[0].notes[0][s] = kBaseNote;
        rig.engine->play({});
        rig.render(static_cast<int>(kOutputRate) * 60);
        const std::vector<int> on = rig.onsets();
        // One minute: 4 steps per beat, and maybe the first of the next.
        CHECK(static_cast<int>(on.size()) >= bpm * 4 - 1);
        for (std::size_t i = 0; i < on.size(); ++i) {
            const double ideal = static_cast<double>(i) * kBusClock / 1024.0 * 15.0 / bpm;
            CHECK(std::abs(on[i] - ideal) <= 4.0);  // 0.1 ms, even after a minute
        }
    }
}

TEST(block_size_does_not_change_the_sound) {
    buildKit();
    std::vector<std::int16_t> first;
    for (int block : {512, 1, 37, 1008}) {
        Rig rig;
        for (int t = 0; t < kMicTrack; ++t) rig.engine->instruments[t] = kitInstrument(t);
        loadDemo(*rig.engine);
        rig.engine->play({});
        rig.render(40000, block);
        if (first.empty()) first = rig.out;
        CHECK(first == rig.out);
    }
}

TEST(demo_is_loud_but_does_not_clip) {
    buildKit();
    Rig rig;
    for (int t = 0; t < kMicTrack; ++t) rig.engine->instruments[t] = kitInstrument(t);
    loadDemo(*rig.engine);
    rig.engine->play({.song = true});  // Every pattern of the demo
    rig.render(static_cast<int>(kOutputRate) * 18);
    int peak = 0;
    int clipped = 0;
    for (std::int16_t s : rig.out) {
        peak = std::max(peak, std::abs(int{s}));
        clipped += std::abs(int{s}) >= 32767;
    }
    CHECK(peak > 16000);
    CHECK_EQ(clipped, 0);
}

TEST(notes_play_at_the_right_pitch) {
    buildKit();
    Rig rig;
    rig.engine->instruments[4] = kitInstrument(5);
    rig.engine->instruments[4].decayShift = 0;
    rig.engine->instruments[4].gate = 0;
    for (const auto& [note, hz] :
         {std::pair{69, 440.0}, std::pair{57, 220.0}, std::pair{81, 880.0}}) {
        rig.out.clear();
        rig.engine->trigger(4, note);
        rig.render(static_cast<int>(kOutputRate));
        int crossings = 0;
        for (std::size_t i = 200; 2 * i < rig.out.size(); ++i)
            crossings += rig.out[2 * i - 2] < 0 && rig.out[2 * i] >= 0;
        CHECK(std::abs(crossings - hz) <= hz / 100);
    }
}

TEST(count_in_comes_before_the_song) {
    buildKit();
    Rig rig;
    rig.engine->setBpm(120);
    rig.engine->play({.song = true, .countIn = true});
    rig.render(1000);
    CHECK_EQ(rig.engine->step(), -16);
    CHECK(!rig.engine->songStarted());
    rig.render(static_cast<int>(kOutputRate) * 2);
    CHECK(rig.engine->songStarted());
    // A bar at 120 BPM lasts two seconds.
    CHECK(std::abs(static_cast<int>(rig.engine->songStart()) - static_cast<int>(kOutputRate) * 2) <=
          2);
}

TEST(stop_goes_quiet_within_milliseconds) {
    buildKit();
    Rig rig;
    for (int t = 0; t < kMicTrack; ++t) rig.engine->instruments[t] = kitInstrument(t);
    loadDemo(*rig.engine);
    rig.engine->play({});
    rig.render(3000);
    CHECK(rig.engine->activeVoices() > 0);
    rig.engine->stop();
    rig.render(100);
    CHECK_EQ(rig.engine->activeVoices(), 0);
    rig.out.clear();
    rig.render(5000);
    for (std::int16_t s : rig.out) CHECK_EQ(s, 0);
}

TEST(extreme_songs_stay_in_bounds) {
    buildKit();
    Rig rig;
    for (int t = 0; t < kMicTrack; ++t) rig.engine->instruments[t] = kitInstrument(t);
    rig.engine->setBpm(kMaxBpm);
    for (int t = 0; t < kTracks; ++t)
        for (int s = 0; s < kSteps; ++s)
            rig.engine->patterns[0].notes[t][s] =
                static_cast<std::uint8_t>(s % 2 == 0 ? kHighestNote : kLowestNote);
    rig.engine->play({});
    rig.render(static_cast<int>(kOutputRate) * 4);  // The sanitizers watch.
    CHECK(rig.engine->activeVoices() <= Engine::kVoices);
}

TEST(tape_plays_at_its_song_position_and_survives_a_slow_card) {
    Rig rig;
    auto& tape = rig.engine->tape;
    // A click at microphone sample 5000, and only 6000 of 20000 delivered.
    for (std::uint32_t i = 0; i < 6000; ++i) tape.put(i, i == 5000 ? 20000 : 0);
    tape.commitWrite(6000);
    rig.engine->play({.song = true, .tapeEnd = 20000});
    rig.render(16000);
    CHECK_EQ(int{rig.out[2 * 10000]}, 20000);
    CHECK_EQ(int{rig.out[2 * 9990]}, 0);
    CHECK(rig.engine->tapeUnderruns() > 3900);
    CHECK_EQ(tape.readPos(), 8000u);  // Still in time with the song.
}

TEST(song_plays_its_bars_in_order_and_stops) {
    Rig rig;
    // Pattern p has p + 1 notes, so counting onsets reveals the bar.
    for (int p = 0; p < 4; ++p)
        for (int s = 0; s <= p; ++s) rig.engine->patterns[p].notes[0][s] = kBaseNote;
    const int order[] = {2, 0, 3, 3, 1};
    for (int i = 0; i < 5; ++i) rig.engine->song.bars[i] = static_cast<std::uint8_t>(order[i]);
    rig.engine->song.length = 5;
    rig.engine->setSongEnd(5 * kSteps);
    const int bar = static_cast<int>(rig.engine->framesTo(kSteps));
    for (int from : {0, 2}) {
        rig.out.clear();
        rig.engine->play({.song = true, .bar = from});
        rig.render(bar * 7);
        int count[7] = {};
        for (int f : rig.onsets()) ++count[(f + 100) / bar];
        for (int i = 0; i < 7; ++i) CHECK_EQ(count[i], i + from < 5 ? order[i + from] + 1 : 0);
        CHECK(!rig.engine->playing());
    }
}

TEST(loop_changes_pattern_at_the_next_bar) {
    Rig rig;
    rig.engine->patterns[1].notes[0][0] = kBaseNote;
    rig.engine->play({});
    rig.render(1000);
    rig.engine->setLoopPattern(1);
    CHECK_EQ(rig.engine->playingPattern(), 0);
    rig.render(static_cast<int>(rig.engine->framesTo(kSteps)));
    CHECK_EQ(rig.engine->playingPattern(), 1);
    CHECK_EQ(rig.onsets().size(), std::size_t{1});
}

TEST(long_songs_do_not_overflow_the_clock) {
    Rig rig;
    rig.engine->setBpm(kMinBpm);
    const std::uint64_t exact = std::uint64_t{kBusClock} * 15 * kMaxBars * kSteps / 60 / 1024;
    const std::uint32_t frames = rig.engine->framesTo(kMaxBars * kSteps);
    CHECK(frames <= exact && exact - frames < 8);
}

TEST_MAIN()
