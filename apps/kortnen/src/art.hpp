#pragma once

#include "cards/card.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/theme/theme.hpp"

namespace kortnen::art {

using Suit = cards::Suit;

/// Card sizes: on the table (top screen) and in the hand (touchscreen).
inline constexpr int kTableCardW = 40;
inline constexpr int kTableCardH = 56;
inline constexpr int kHandCardW = 46;
inline constexpr int kHandCardH = 64;

/// Card face filling `r` (use one of the sizes above). Original artwork.
void drawCard(stubn::gfx::Canvas& canvas, cards::Card card, const stubn::gfx::Rect& r);
/// Card face with an animated picture (face-card figures blink, breathe and
/// move). Falls back to the still picture if the deck has none or figure
/// animation is switched off. `tick`: frames since the motion started.
void drawCard(stubn::gfx::Canvas& canvas, cards::Card card, const stubn::gfx::Rect& r,
              stubn::theme::CardMotion motion, std::uint32_t tick);
/// Changes exactly when drawCard(…, motion, tick)'s picture changes.
std::uint32_t cardAnimationKey(cards::Card card, stubn::theme::CardMotion motion, std::uint32_t tick);
/// Turns the living figures on or off (setting "Animated figures").
void setCardFigures(bool on);
/// Card back filling `r`.
void drawCardBack(stubn::gfx::Canvas& canvas, const stubn::gfx::Rect& r);
/// The original simple card art ("Schlicht" deck theme).
void classicSuit(stubn::gfx::Canvas& canvas, Suit suit, int x, int y, int scale = 1);
void classicCard(stubn::gfx::Canvas& canvas, cards::Card card, const stubn::gfx::Rect& r);
/// Kortnen card back with the given colours.
void kortnenBack(stubn::gfx::Canvas& canvas, const stubn::gfx::Rect& r, stubn::gfx::Color face,
                 stubn::gfx::Color shade, stubn::gfx::Color frame);
/// Selects the themes that drawCard/drawCardBack/drawSuit/drawFelt use.
void useThemes(int deck, int back, int table);

/// Team colours: red for the local player's team, blue for the others.
/// Always shown together with a shape (drawTeamMark), never colour alone.
stubn::gfx::Color teamColor(bool ours);
/// 9x9 team mark: a red circle for us, a blue diamond for them.
void drawTeamMark(stubn::gfx::Canvas& canvas, int x, int y, bool ours);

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
