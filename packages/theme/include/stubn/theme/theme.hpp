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

/// What a card is doing, for decks with animated pictures. `tick` passed with
/// it counts display frames (60 per second) since the motion started.
enum class CardMotion : std::uint8_t {
    Idle,      ///< In the hand or lying on the table.
    Selected,  ///< Focused / chosen in the hand.
    Played,    ///< Just landed on the table.
    Winning,   ///< Wins the trick on show.
};

struct DeckTheme {
    Names names;
    /// Draws the face of `card` filling `r` (table cards 40x56, hand cards 46x64).
    void (*draw)(gfx::Canvas& canvas, CardFace card, const gfx::Rect& r);
    /// Draws a suit symbol (for headers, chips, buttons) at roughly 11x11 * scale.
    void (*drawSuit)(gfx::Canvas& canvas, int suit, int x, int y, int scale);
    /// Optional: animated face. Must keep rank and suit readable in every frame.
    void (*drawAnimated)(gfx::Canvas& canvas, CardFace card, const gfx::Rect& r, CardMotion motion,
                         std::uint32_t tick) = nullptr;
    /// Optional: changes exactly when drawAnimated's picture changes, so
    /// screens redraw only on real changes (0 = never animated).
    std::uint32_t (*animationKey)(CardFace card, CardMotion motion, std::uint32_t tick) = nullptr;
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
