#pragma once

// Turns game state and Advisor results into short sentences for the beginner
// assistance and the tutorial. Only uses what the local player may know.

#include <functional>
#include <string>

#include "help_strings.hpp"
#include "wattn/advisor.hpp"

namespace kortnen {

std::string cardName(Language lang, cards::Card card);

/// Sentence for a recommendation, e.g. "Tipp: König. Du hast 2 davon…".
std::string adviceText(Language lang, const wattn::Advice& advice);

/// "Luis sticht mit dem Rechten."
std::string trickText(Language lang, const wattn::TrickExplanation& e, std::string_view winnerName);

/// What a card in the hand means right now.
std::string roleText(Language lang, wattn::CardRole role, bool guaterExists);

using SeatNamer = std::function<std::string(int seat)>;

/// What is happening right now, from `me`'s point of view.
std::string phaseText(Language lang, const wattn::Game& game, int me, const SeatNamer& name);

/// The current recommendation for `me` (empty if it's not their decision).
std::optional<wattn::Advice> currentAdvice(const wattn::Game& game, int me);

}  // namespace kortnen
