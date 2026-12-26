#pragma once

#include <cstdint>
#include <string>

#include "engine.hpp"
#include "wav.hpp"

namespace studio {

/// Streams the vocal take from the card into the engine's ring.
class TapePlayer {
public:
    explicit TapePlayer(Engine& engine) : engine_(engine) {}

    bool open(const std::string& path) { return reader_.open(path); }
    void close() { reader_.close(); }
    /// Length of the take in samples; 0 without one.
    std::uint32_t length() const { return reader_.isOpen() ? reader_.length() : 0; }

    /// Fills the ring before the song starts and returns the tape
    /// end for Engine::play(). Positive `offset` plays the take later, in
    /// microphone samples. `from` is where in the song playback begins.
    std::uint32_t prepare(std::int32_t offset, std::uint32_t from = 0);
    /// Where a take shifted by `offset` ends in the song.
    std::uint32_t endWith(std::int32_t offset) const;
    /// Tops up the ring with at most `maxSamples`. Call every frame.
    void pump(std::uint32_t maxSamples);

private:
    Engine& engine_;
    WavReader reader_;
    std::int32_t offset_ = 0;
    std::uint32_t end_ = 0;
    std::uint32_t filePos_ = 0;
};

}  // namespace studio
