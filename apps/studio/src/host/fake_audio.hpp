#pragma once

// Stands in for the console's sound hardware in tests, previews and the
// desktop renderer: 60 video frames a second, the output buffer runs ahead of
// the speaker, and the microphone hears whatever `room` returns.

#include <cstdint>
#include <functional>
#include <vector>

#include "device.hpp"
#include "engine.hpp"

namespace studio {

class FakeAudio : public AudioDevice {
public:
    static constexpr int kBlock = 512;  ///< As on the console
    static constexpr int kBufferAhead = 1008;
    static constexpr int kMicBlock = 256;

    explicit FakeAudio(Engine& engine) : engine_(engine) { renderTo(kBufferAhead); }

    /// What the microphone picks up at an output frame.
    std::function<std::int16_t(std::uint32_t frame)> room = [](std::uint32_t) {
        return std::int16_t{0};
    };
    std::vector<std::int16_t> output;  ///< Interleaved, everything rendered.
    bool micWorks = true;

    /// Lets one video frame (1/60 s) pass.
    void videoFrame() {
        due_ += kOutputRate;
        const std::uint32_t frames = due_ / 60;
        due_ %= 60;
        for (std::uint32_t i = 0; i < frames; ++i) {
            ++played_;
            if (played_ % kBlock == 0) renderTo(kBlock);
            if (sink_ && played_ % kFramesPerMicSample == 0) {
                mic_.push_back(room(played_));
                if (mic_.size() == kMicBlock) {
                    sink_->micBlock(mic_.data(), kMicBlock, played_);
                    mic_.clear();
                }
            }
        }
    }

    std::uint32_t playedFrames() const override { return played_; }
    bool startMic(MicSink& sink) override {
        if (!micWorks) return false;
        mic_.clear();
        sink_ = &sink;
        return true;
    }
    void stopMic() override { sink_ = nullptr; }
    Stats stats() const override { return {true, 12, 17}; }
    bool micOn() const { return sink_ != nullptr; }

private:
    void renderTo(int frames) {
        const std::size_t at = output.size();
        output.resize(at + static_cast<std::size_t>(2 * frames));
        engine_.render(output.data() + at, frames);
    }

    Engine& engine_;
    MicSink* sink_ = nullptr;
    std::vector<std::int16_t> mic_;
    std::uint32_t played_ = 0;
    std::uint32_t due_ = 0;
};

}  // namespace studio
