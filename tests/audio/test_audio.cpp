#include "audio_recorder.hpp"
#include "test.hpp"

namespace audio = stubn::audio;

TEST(effects_reach_the_backend_unless_switched_off) {
    AudioRecorder rec;
    audio::playEffect(3);
    audio::setEffectsEnabled(false);
    audio::playEffect(4);
    audio::setEffectsEnabled(true);
    audio::playEffect(5);
    CHECK_EQ(rec.effects.size(), 2u);
    CHECK_EQ(rec.effects[1], 5);
}

TEST(requesting_the_same_track_does_not_restart_it) {
    AudioRecorder rec;
    audio::stopMusic();
    audio::playMusic(1);
    audio::playMusic(1);
    audio::playMusic(1);
    CHECK_EQ(rec.started.size(), 1u);
    audio::playMusic(2);
    CHECK_EQ(rec.playing, 2);
    CHECK_EQ(rec.started.size(), 2u);
}

TEST(music_switched_off_remembers_the_track) {
    AudioRecorder rec;
    audio::stopMusic();
    audio::playMusic(7);
    audio::setMusicEnabled(false);
    CHECK_EQ(rec.playing, -1);
    audio::playMusic(8);  // e.g. a new screen while music is off
    CHECK_EQ(rec.playing, -1);
    audio::setMusicEnabled(true);
    CHECK_EQ(rec.playing, 8);
}

TEST(one_shot_tracks_report_their_end) {
    AudioRecorder rec;
    audio::stopMusic();
    audio::playMusic(4, false);
    CHECK(!rec.loop);
    CHECK(!audio::musicFinished());
    rec.ended = true;
    CHECK(audio::musicFinished());
    audio::playMusic(5, false);
    CHECK(!audio::musicFinished());
}

TEST(cues_use_the_apps_effects) {
    AudioRecorder rec;
    audio::setCueEffects(10, -1, 12);
    audio::cue(audio::Cue::Move);
    audio::cue(audio::Cue::Confirm);  // no sound mapped
    audio::cue(audio::Cue::Back);
    CHECK_EQ(rec.effects.size(), 2u);
    CHECK_EQ(rec.effects[0], 10);
    CHECK_EQ(rec.effects[1], 12);
}

TEST(volumes_reach_the_backend_and_zero_is_off) {
    AudioRecorder rec;
    CHECK_EQ(rec.musicLevel, audio::kMaxVolume);
    audio::stopMusic();
    audio::playMusic(2);
    const std::size_t starts = rec.started.size();
    audio::setMusicVolume(4);
    audio::setEffectsVolume(7);
    CHECK_EQ(rec.musicLevel, 4);
    CHECK_EQ(rec.effectsLevel, 7);
    CHECK_EQ(rec.playing, 2);  // a quieter tune keeps playing
    CHECK_EQ(rec.started.size(), starts);
    audio::setMusicVolume(0);
    CHECK_EQ(rec.playing, -1);
    CHECK(!audio::musicEnabled());
    audio::setMusicVolume(3);
    CHECK_EQ(rec.playing, 2);
    audio::setEffectsVolume(0);
    audio::playEffect(1);
    CHECK(rec.effects.empty());
    audio::setMusicVolume(99);
    CHECK_EQ(audio::musicVolume(), audio::kMaxVolume);
    audio::setEffectsVolume(-3);
    CHECK_EQ(audio::effectsVolume(), 0);
    audio::setEffectsVolume(audio::kMaxVolume);
}

TEST_MAIN()
