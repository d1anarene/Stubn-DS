#pragma once

#include <cstdint>

#include "device.hpp"
#include "engine.hpp"
#include "ring.hpp"

namespace studio {

/// Collects microphone blocks in the interrupt and hands them to the main
/// program, cleaned of the microphone's DC offset.
class MicCapture : public MicSink {
public:
    /// Records after `settle` samples: the DS microphone needs a moment.
    void beginFree(std::uint32_t settle);
    /// Records in time with the song: sample 0 is what was heard on its
    /// first beat. Everything earlier (the count-in) is dropped.
    void beginWithSong(const Engine& engine);
    void end() { mode_ = Mode::Off; }

    /// Takes up to `count` samples. Main program only.
    std::uint32_t read(std::int16_t* out, std::uint32_t count);
    std::uint32_t available() const { return silence_ + ring_.available(); }
    /// Loudest sample since the last call, 0..32767. For the level meter.
    int takePeak();
    /// Samples lost because the main program was too slow.
    std::uint32_t lost() const { return lost_; }

    void micBlock(const std::int16_t* samples, int count, std::uint32_t now) override;

private:
    enum class Mode { Off, Settle, Free, WaitForSong, Song };
    void begin();

    SampleRing<32768> ring_;
    const Engine* engine_ = nullptr;
    volatile Mode mode_ = Mode::Off;
    std::uint32_t settle_ = 0;
    /// Silence to deliver first, if recording began after the first beat.
    volatile std::uint32_t silence_ = 0;
    volatile std::uint32_t lost_ = 0;
    volatile int peak_ = 0;
    // DC blocker
    std::int32_t lastIn_ = 0;
    std::int32_t lastOut_ = 0;
    bool primed_ = false;
};

}  // namespace studio
