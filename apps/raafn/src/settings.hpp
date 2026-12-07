#pragma once

// What Raafn DS remembers between sessions: language, volumes and the last
// legend picked. A tiny file on the SD card ("RDS", version, fields, checksum).

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "strings.hpp"

namespace raafn {

struct Settings {
    Language language = Language::German;
    int music = 10;    ///< 0 (off) .. 10
    int effects = 10;  ///< 0 (off) .. 10
    int fighter = 0;   ///< Last legend picked (roster position).

    friend bool operator==(const Settings&, const Settings&) = default;
};

std::vector<std::uint8_t> encodeSettings(const Settings& s);
/// nullopt for missing, foreign or damaged data; out-of-range fields fall
/// back to their defaults.
std::optional<Settings> decodeSettings(std::span<const std::uint8_t> data);

}  // namespace raafn
