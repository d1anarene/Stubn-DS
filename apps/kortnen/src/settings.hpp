#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "strings.hpp"

namespace kortnen {

/// What Kortnen DS remembers between sessions.
struct Settings {
    Language language = Language::German;

    friend bool operator==(const Settings&, const Settings&) = default;
};

/// Fixed binary layout: magic "KDS", version, payload, checksum.
using SettingsBlob = std::array<std::uint8_t, 8>;
SettingsBlob encodeSettings(const Settings& s);
/// Returns nullopt for missing, foreign or corrupted data.
std::optional<Settings> decodeSettings(const SettingsBlob& blob);

/// Settings kept in a small file. Works with stdio on the desktop and on the
/// DS once the card's filesystem is mounted (fatInitDefault()).
class SettingsFile {
public:
    explicit SettingsFile(std::string path) : path_(std::move(path)) {}
    std::optional<Settings> load() const;
    bool save(const Settings& s) const;

private:
    std::string path_;
};

}  // namespace kortnen
