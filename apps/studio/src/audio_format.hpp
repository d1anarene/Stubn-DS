#pragma once

#include <cstdint>

namespace studio {

/// Everything runs off the DS bus clock. The mixer plays one frame every 1024
/// ticks and the microphone takes one sample every 2048, so a recording can
/// never drift against the song.
inline constexpr std::uint32_t kBusClock = 33513982;
inline constexpr std::uint32_t kOutputRate = kBusClock / 1024;  ///< 32728 Hz
inline constexpr std::uint32_t kMicRate = kBusClock / 2048;     ///< 16364 Hz
inline constexpr std::uint32_t kFramesPerMicSample = 2;

}  // namespace studio
