#pragma once

#include <cstdint>
#include <string>

#include "engine.hpp"

namespace studio {

/// The sound recorded with the microphone, playable like an instrument.
class MicSample {
public:
    static constexpr std::uint32_t kMaxLength = 65536;  ///< 4 seconds
    static constexpr int kColumns = 240;

    /// Empties the sample for a new recording (its voices fall silent).
    void beginRecording();
    std::int16_t* writeBuffer() { return data_ + recorded_; }
    std::uint32_t space() const { return kMaxLength - recorded_; }
    void recorded(std::uint32_t count) { recorded_ += count; }
    std::uint32_t recordedLength() const { return recorded_; }

    /// Cuts silence at both ends and makes it loud. False if there was
    /// nothing to hear; the sample is then empty.
    bool finishRecording();

    bool empty() const { return sample_.length == 0; }
    std::uint32_t length() const { return sample_.length; }
    const Sample& sample() const { return sample_; }
    Instrument instrument() const;
    /// Peak per screen column, 0..127, of the finished sample.
    const std::uint8_t* overview() const { return overview_; }

    bool save(const std::string& path) const;
    bool load(const std::string& path);

private:
    void publish(std::uint32_t length);

    std::int16_t data_[kMaxLength + 1] = {};
    Sample sample_;
    std::uint32_t recorded_ = 0;
    std::uint8_t overview_[kColumns] = {};
};

}  // namespace studio
