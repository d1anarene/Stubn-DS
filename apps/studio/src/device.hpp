#pragma once

#include <cstdint>

namespace studio {

/// Receives microphone audio, on the console from an interrupt.
class MicSink {
public:
    virtual ~MicSink() = default;
    /// `samples` were just taken at kMicRate; the last one at output frame
    /// `now` (see AudioDevice::playedFrames).
    virtual void micBlock(const std::int16_t* samples, int count, std::uint32_t now) = 0;
};

/// The sound hardware as the app sees it.
class AudioDevice {
public:
    struct Stats {
        bool dsiMode = false;
        int load = 0;     ///< Share of the processor the mixer uses, percent.
        int maxLoad = 0;  ///< Highest load so far; 100 means sound breaks up.
    };

    virtual ~AudioDevice() = default;
    /// Frame leaving the speaker now. Same count as Engine::rendered(), which
    /// is ahead of it by the output buffer.
    virtual std::uint32_t playedFrames() const = 0;
    virtual bool startMic(MicSink& sink) = 0;
    virtual void stopMic() = 0;
    virtual Stats stats() const = 0;
};

}  // namespace studio
