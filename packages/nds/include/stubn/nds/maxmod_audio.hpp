#pragma once

#include <span>

#include "stubn/audio/audio.hpp"

namespace stubn::nds {

/// stubn::audio backend on Maxmod. The app passes its sound bank (embedded
/// in the ROM) and the bank ids of its effects and modules, indexed by the
/// app's own effect and track numbers. Needs an ARM7 core with Maxmod.
class MaxmodAudio final : public audio::Backend {
public:
    /// Returns false (and stays silent) if Maxmod could not start.
    bool init(const void* soundbank, std::span<const unsigned> effects, std::span<const unsigned> modules);

    void playEffect(int id) override;
    void startMusic(int track, bool loop) override;
    void stopMusic() override;
    bool musicPlaying() const override;
    void setVolumes(int music, int effects) override;

private:
    std::span<const unsigned> effects_;
    std::span<const unsigned> modules_;
    bool ready_ = false;
    /// The ARM7 reports a newly started module a little later: count it as
    /// playing for the first calls.
    mutable int grace_ = 0;
};

}  // namespace stubn::nds
