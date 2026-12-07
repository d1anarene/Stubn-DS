#include "stubn/audio/audio.hpp"

namespace stubn::audio {

namespace {

struct State {
    Backend* backend = nullptr;
    int music = kMaxVolume;
    int effects = kMaxVolume;
    int track = -1;
    bool loop = true;
    bool started = false;  ///< The backend is (or was) playing `track`.
    int cues[3] = {-1, -1, -1};
};

State gState;

int clampLevel(int v) {
    return v < 0 ? 0 : (v > kMaxVolume ? kMaxVolume : v);
}

void applyVolumes() {
    const State& s = gState;
    if (s.backend) s.backend->setVolumes(s.music, s.effects);
}

void start() {
    State& s = gState;
    s.started = false;
    if (!s.backend || s.music == 0 || s.track < 0) return;
    s.backend->startMusic(s.track, s.loop);
    s.started = true;
}

}  // namespace

void setBackend(Backend* backend) {
    if (gState.backend && gState.started) gState.backend->stopMusic();
    gState.backend = backend;
    applyVolumes();
    start();
}

void setMusicVolume(int level) {
    level = clampLevel(level);
    const bool was = gState.music > 0;
    gState.music = level;
    applyVolumes();
    if (level > 0 && !was) {
        start();
    } else if (level == 0 && was && gState.backend && gState.started) {
        gState.backend->stopMusic();
        gState.started = false;
    }
}

int musicVolume() { return gState.music; }

void setEffectsVolume(int level) {
    gState.effects = clampLevel(level);
    applyVolumes();
}

int effectsVolume() { return gState.effects; }

void playEffect(int id) {
    if (gState.backend && gState.effects > 0 && id >= 0) gState.backend->playEffect(id);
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
