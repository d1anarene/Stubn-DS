#pragma once

// Visual themes for Kortnen DS games: card decks, card backs and tables.
//
// Themes are purely cosmetic and local to each console: game logic and
// network code only ever deal with logical card identifiers, and every
// console draws them with its own player's chosen theme. A new theme is just
// another instance of these structs — no game or network code changes.

#include <array>
#include <cstdint>
#include <string_view>

#include "stubn/gfx/canvas.hpp"

namespace stubn::theme {

/// Theme names in the four Kortnen languages: German, Italian, English,
/// South Tyrolean dialect.
using Names = std::array<std::string_view, 4>;

/// A card face, identified only by numbers: suit 0..3 (Herz, Schell, Laub,
/// Eichel) and rank 0..8 (6/Weli, 7, 8, 9, 10, Unter, Ober, König, Ass).
struct CardFace {
    int suit;
    int rank;
};

struct DeckTheme {
    Names names;
    /// Draws the face of `card` filling `r` (table cards ~36x50, hand cards ~42x60).
    void (*draw)(gfx::Canvas& canvas, CardFace card, const gfx::Rect& r);
    /// Draws a suit symbol (for headers, chips, buttons) at roughly 11x11 * scale.
    void (*drawSuit)(gfx::Canvas& canvas, int suit, int x, int y, int scale);
};

struct BackTheme {
    Names names;
    void (*draw)(gfx::Canvas& canvas, const gfx::Rect& r);
};

struct TableTheme {
    Names names;
    gfx::Color surface;      ///< Main colour of the playing surface.
    gfx::Color pattern;      ///< Texture lines.
    int patternPeriod;       ///< Spacing of the texture lines (0 = plain).
    gfx::Color rim;          ///< Wooden rim / header.
    gfx::Color rimLine;      ///< Line under the rim.
    gfx::Color accent;       ///< Plaque shadows, status bars on this table.
};

/// Fills a whole screen with the table surface. Rendered once per theme and
/// then copied, because it is redrawn on every animation frame.
void drawTable(gfx::Canvas& canvas, const TableTheme& table);

}  // namespace stubn::theme
