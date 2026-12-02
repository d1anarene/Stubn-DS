#pragma once

// Saving and restoring a singleplayer Wattn match. A save holds the match
// setup and the action log; replaying the log through the deterministic
// engine restores everything exactly: deck order, hands, played cards,
// scores, phase and random state.

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "wattn/match.hpp"

namespace kortnen {

struct SavedMatch {
    wattn::MatchSetup setup;
    std::vector<wattn::LogEntry> log;
};

enum class SaveError { None, Missing, Corrupt, Incompatible };

std::vector<std::uint8_t> encodeSave(const wattn::Match& match);
/// Decodes and validates a save by replaying it. `error` explains failures.
std::optional<SavedMatch> decodeSave(std::span<const std::uint8_t> data, SaveError& error);
/// Rebuilds the match from a save (the log is known to be valid).
wattn::Match restoreMatch(const SavedMatch& saved);

class SaveFile {
public:
    explicit SaveFile(std::string path) : path_(std::move(path)) {}
    bool save(const wattn::Match& match) const;
    std::optional<SavedMatch> load(SaveError& error) const;
    bool exists() const;
    void remove() const;

private:
    std::string path_;
};

}  // namespace kortnen
