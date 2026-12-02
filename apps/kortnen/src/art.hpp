#pragma once

#include "cards/card.hpp"
#include "stubn/gfx/canvas.hpp"

namespace kortnen::art {

using Suit = cards::Suit;

/// Card sizes: on the table (top screen) and in the hand (touchscreen).
inline constexpr int kTableCardW = 36;
inline constexpr int kTableCardH = 50;
inline constexpr int kHandCardW = 42;
inline constexpr int kHandCardH = 60;

/// Card face filling `r` (use one of the sizes above). Original artwork.
void drawCard(stubn::gfx::Canvas& canvas, cards::Card card, const stubn::gfx::Rect& r);
/// Card back filling `r`.
void drawCardBack(stubn::gfx::Canvas& canvas, const stubn::gfx::Rect& r);
/// Short index label printed in card corners: W, 7 … 10, U, O, K, A.
const char* rankLabel(cards::Rank rank);

/// 11x11 suit symbol, drawn with an ink outline. Original pixel art.
void drawSuit(stubn::gfx::Canvas& canvas, Suit suit, int x, int y, int scale = 1);

/// Top-screen backdrop: plastered Stube wall above Zirbe wood panelling,
/// which starts at `panelTop`.
void drawStubeWall(stubn::gfx::Canvas& canvas, int panelTop);

/// Bottom-screen backdrop: card-table felt.
void drawFelt(stubn::gfx::Canvas& canvas);

/// The "KORTNEN DS" wordmark centred horizontally with its top at `y`.
void drawLogo(stubn::gfx::Canvas& canvas, int y);

/// Dark wooden footer strip used for control hints, `height` px tall.
stubn::gfx::Rect drawFooter(stubn::gfx::Canvas& canvas, int height);

}  // namespace kortnen::art
