#include "stubn/audio/audio.hpp"

namespace stubn::audio {

namespace {

struct State {
    Backend* backend = nullptr;
    bool music = true;
    bool effects = true;
    int track = -1;
    bool loop = true;
    bool started = false;  ///< The backend is (or was) playing `track`.
    int cues[3] = {-1, -1, -1};
};

State gState;

void start() {
    State& s = gState;
    s.started = false;
    if (!s.backend || !s.music || s.track < 0) return;
    s.backend->startMusic(s.track, s.loop);
    s.started = true;
}

}  // namespace

void setBackend(Backend* backend) {
    if (gState.backend && gState.started) gState.backend->stopMusic();
    gState.backend = backend;
    start();
}

void setMusicEnabled(bool enabled) {
    if (enabled == gState.music) return;
    gState.music = enabled;
    if (enabled) {
        start();
    } else if (gState.backend && gState.started) {
        gState.backend->stopMusic();
        gState.started = false;
    }
}

bool musicEnabled() { return gState.music; }

void setEffectsEnabled(bool enabled) { gState.effects = enabled; }

bool effectsEnabled() { return gState.effects; }

void playEffect(int id) {
    if (gState.backend && gState.effects && id >= 0) gState.backend->playEffect(id);
}

void playMusic(int track, bool loop) {
    if (track == gState.track && loop == gState.loop) return;
    if (gState.backend && gState.started) gState.backend->stopMusic();
    gState.track = track;
    gState.loop = loop;
    start();
}

void stopMusic() { playMusic(-1, true); }

int currentMusic() { return gState.track; }

bool musicFinished() {
    const State& s = gState;
    return s.started && !s.loop && s.backend && !s.backend->musicPlaying();
}

void setCueEffects(int move, int confirm, int back) {
    gState.cues[0] = move;
    gState.cues[1] = confirm;
    gState.cues[2] = back;
}

void cue(Cue c) { playEffect(gState.cues[static_cast<int>(c)]); }

}  // namespace stubn::audio
