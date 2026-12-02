#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "strings.hpp"
#include "wattn/rules.hpp"

namespace kortnen {

/// What Kortnen DS remembers between sessions.
struct Settings {
    Language language = Language::German;
    /// House rules used for new Wattn matches (and shared when hosting).
    int targetScore = 15;
    wattn::TrumpObligation trumpObligation = wattn::TrumpObligation::AllPlayers;
    bool guater = true;
    wattn::LimitRule limitRule = wattn::LimitRule::Vier;
    bool weliAlwaysTrump = false;
    /// Beginner assistance in normal games (tips, recommendations).
    bool assist = true;
    /// Statistics: finished matches (any mode) and how many we won.
    int matchesPlayed = 0;
    int matchesWon = 0;

    wattn::Rules rules() const {
        wattn::Rules r;
        r.targetScore = targetScore;
        r.trumpObligation = trumpObligation;
        r.guater = guater;
        r.limitRule = limitRule;
        r.weliAlwaysTrump = weliAlwaysTrump;
        return r;
    }

    friend bool operator==(const Settings&, const Settings&) = default;
};

/// Target scores offered in the settings.
inline constexpr std::array<int, 3> kTargetScores{11, 15, 18};

/// Fixed binary layout: magic "KDS", version, payload, checksum.
using SettingsBlob = std::array<std::uint8_t, 16>;
SettingsBlob encodeSettings(const Settings& s);
/// Returns nullopt for missing, foreign or corrupted data. Older versions
/// are upgraded (missing fields keep their defaults).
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
