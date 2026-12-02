#pragma once

#include "stubn/gfx/canvas.hpp"

namespace kortnen::art {

/// The four suits of the German-suited (Tyrolean) deck used for Watten.
enum class Suit { Herz, Schelln, Laab, Oachl };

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
