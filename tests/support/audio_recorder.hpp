#pragma once

// Records what a game asks the sound system to do (installed as the
// stubn::audio backend for the lifetime of the recorder).

#include <vector>

#include "stubn/audio/audio.hpp"

struct AudioRecorder final : stubn::audio::Backend {
    std::vector<int> effects;
    std::vector<int> started;  ///< Every track started, in order.
    int playing = -1;
    bool loop = true;
    bool ended = false;  ///< Set by a test: the current one-shot track has finished.
    int musicLevel = -1;
    int effectsLevel = -1;

    AudioRecorder() {
        stubn::audio::setMusicEnabled(true);
        stubn::audio::setEffectsEnabled(true);
        stubn::audio::setBackend(this);
    }
    ~AudioRecorder() override { stubn::audio::setBackend(nullptr); }

    void playEffect(int id) override { effects.push_back(id); }
    void startMusic(int track, bool l) override {
        started.push_back(track);
        playing = track;
        loop = l;
        ended = false;
    }
    void stopMusic() override { playing = -1; }
    bool musicPlaying() const override { return playing >= 0 && !ended; }
    void setVolumes(int musicVolume, int effectsVolume) override {
        musicLevel = musicVolume;
        effectsLevel = effectsVolume;
    }

    int count(int effect) const {
        int n = 0;
        for (int e : effects) n += e == effect;
        return n;
    }
};
