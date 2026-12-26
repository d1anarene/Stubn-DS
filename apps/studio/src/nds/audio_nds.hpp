#pragma once

#include "device.hpp"
#include "engine.hpp"

namespace studio {

/// Sound output through a Maxmod stream, microphone through libnds. Uses
/// ARM9 timers 0 to 2. Only one may exist.
class NdsAudio : public AudioDevice {
public:
    /// Starts the sound. `engine` must live forever.
    bool begin(Engine& engine);

    std::uint32_t playedFrames() const override;
    bool startMic(MicSink& sink) override;
    void stopMic() override;
    Stats stats() const override;
};

}  // namespace studio
