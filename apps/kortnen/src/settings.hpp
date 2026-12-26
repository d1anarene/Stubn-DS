#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "strings.hpp"
#include "stubn/storage/file.hpp"
#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

namespace kortnen {

/// How fast CPU players act and cards move.
enum class Speed : std::uint8_t { Slow, Normal, Fast, Instant };

/// Frames (60 per second) a CPU "thinks" before acting at each speed:
/// about 1.5 s, 0.8 s, 0.3 s and immediately.
constexpr int cpuDelayFrames(Speed s) {
    switch (s) {
        case Speed::Slow: return 90;
        case Speed::Normal: return 48;
        case Speed::Fast: return 18;
        case Speed::Instant: default: return 0;
    }
}

/// What Kortnen DS remembers between sessions (stored on the SD card).
struct Settings {
    // --- Personalisation (local to this console, never sent to others) ---
    Language language = Language::German;
    std::string playerName;  ///< Empty: use the name from the DS settings.
    int deckTheme = 0;       ///< Index into the card deck themes.
    int backTheme = 0;       ///< Index into the card back themes.
    int tableTheme = 0;      ///< Index into the table themes.
    int sound = 10;          ///< Effects volume 0 (off) .. 10, interface clicks included.
    int music = 10;          ///< Music volume 0 (off) .. 10.
    bool animations = true;
    /// Face-card figures blink, breathe and move (purely cosmetic).
    bool cardFigures = true;

    // --- Wattn: how new games are set up ---
    wattn::Difficulty difficulty = wattn::Difficulty::Normal;
    Speed speed = Speed::Normal;
    bool manualTricks = false;  ///< Wait for A/tap after every trick.
    bool assist = true;         ///< Beginner assistance (tips, recommendations).
    bool blind = false;         ///< Blindwatten instead of open Watten.
    int targetScore = 15;
    wattn::TrumpObligation trumpObligation = wattn::TrumpObligation::AllPlayers;
    bool guater = true;
    wattn::LimitRule limitRule = wattn::LimitRule::Vier;
    bool weliAlwaysTrump = false;
    /// Guater when the Weli is the Rechter: the trump of this rank (Six: none).
    cards::Rank weliGuater = cards::Rank::Six;
    bool schlagSwap = true;   ///< Schlagtausch may be asked for.
    bool betterCards = true;  ///< Better cards may be asked for.

    // --- Statistics ---
    int matchesPlayed = 0;
    int matchesWon = 0;

    wattn::Rules rules() const {
        wattn::Rules r;
        r.targetScore = targetScore;
        r.trumpObligation = trumpObligation;
        r.guater = guater;
        r.limitRule = limitRule;
        r.weliAlwaysTrump = weliAlwaysTrump;
        r.weliGuater = weliGuater;
        r.schlagSwap = schlagSwap;
        r.betterCards = betterCards;
        r.blind = blind;
        return r;
    }

    friend bool operator==(const Settings&, const Settings&) = default;
};

/// Target scores offered in the settings.
inline constexpr std::array<int, 3> kTargetScores{11, 15, 18};
inline constexpr std::size_t kMaxNameBytes = 12;

/// Settings file: "KDS", version 5, then tagged entries (tag, length,
/// bytes) and a 16-bit checksum. Unknown tags are skipped, missing ones keep
/// their defaults, so files from older and newer versions load gracefully.
std::vector<std::uint8_t> encodeSettings(const Settings& s);
/// Returns nullopt for missing, foreign or corrupted data. Also reads the
/// fixed-size files of versions 1–4.
std::optional<Settings> decodeSettings(std::span<const std::uint8_t> data);

/// Settings kept in a small file. Works with stdio on the desktop and on the
/// DS once the card's filesystem is mounted (fatInitDefault()).
class SettingsFile {
public:
    explicit SettingsFile(std::string path) : path_(std::move(path)) {}
    std::optional<Settings> load() const;
    bool save(const Settings& s) const;
    const std::string& path() const { return path_; }

private:
    std::string path_;
};

using stubn::storage::readFile;
using stubn::storage::writeFile;

}  // namespace kortnen
