#include "stubn/nds/maxmod_audio.hpp"

#include <maxmod9.h>

namespace stubn::nds {

namespace {
// Music sits a little under the effects so clicks and hits stay audible.
constexpr mm_word kMusicVolume = 760;
constexpr int kStartGrace = 30;
}  // namespace

bool MaxmodAudio::init(const void* soundbank, std::span<const unsigned> effects,
                       std::span<const unsigned> modules) {
    if (!mmInitDefaultMem(const_cast<mm_addr>(soundbank))) return false;
    effects_ = effects;
    modules_ = modules;
    for (unsigned id : effects_) mmLoadEffect(id);
    for (unsigned id : modules_) mmLoad(id);
    mmSetModuleVolume(kMusicVolume);
    ready_ = true;
    return true;
}

void MaxmodAudio::playEffect(int id) {
    if (ready_ && id >= 0 && static_cast<std::size_t>(id) < effects_.size())
        mmEffect(effects_[static_cast<std::size_t>(id)]);
}

void MaxmodAudio::startMusic(int track, bool loop) {
    if (!ready_ || track < 0 || static_cast<std::size_t>(track) >= modules_.size()) return;
    mmStart(modules_[static_cast<std::size_t>(track)], loop ? MM_PLAY_LOOP : MM_PLAY_ONCE);
    grace_ = kStartGrace;
}

void MaxmodAudio::stopMusic() {
    if (ready_) mmStop();
    grace_ = 0;
}

void MaxmodAudio::setVolumes(int music, int effects) {
    if (!ready_) return;
    mmSetModuleVolume(static_cast<mm_word>(kMusicVolume * music / audio::kMaxVolume));
    mmSetEffectsVolume(static_cast<mm_word>(1024 * effects / audio::kMaxVolume));
}

bool MaxmodAudio::musicPlaying() const {
    if (!ready_) return false;
    if (grace_ > 0) {
        --grace_;
        return true;
    }
    return mmActive();
}

}  // namespace stubn::nds
