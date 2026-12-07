#pragma once

// Small whole-file reads and writes for settings and save games. Works with
// stdio on the desktop and on the DS once the card's filesystem is mounted
// (fatInitDefault()).

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace stubn::storage {

/// The whole file (at most 64 KiB); empty if it is missing or unreadable.
std::vector<std::uint8_t> readFile(const std::string& path);
/// Writes the file, creating missing folders. False on any error.
bool writeFile(const std::string& path, std::span<const std::uint8_t> data);

/// 16-bit rolling checksum used by the Stubn DS file formats.
std::uint16_t checksum16(std::span<const std::uint8_t> data);

}  // namespace stubn::storage
