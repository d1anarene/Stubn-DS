#pragma once

#include <string_view>

#include "stubn/gfx/canvas.hpp"
#include "stubn/gfx/font.hpp"

namespace stubn::ui {

/// A 256 x 124 sunset panorama, clipped by the caller when used as a strip.
void drawAlps(gfx::Canvas& canvas, int y = 0);
/// Quiet, dark background for touch controls.
void drawDusk(gfx::Canvas& canvas);

enum class ButtonVariant {
    Primary,    ///< Main action of a screen: rose red.
    Secondary,  ///< Other actions: indigo.
};

struct ButtonState {
    bool focused = false;
    bool pressed = false;
};

/// Draws a tactile button inside `r` (the rectangle includes the bottom lip
/// and must leave 2px around it free for the focus ring). Pressed buttons sink
/// into their lip.
void drawButton(gfx::Canvas& canvas, const gfx::Rect& r, std::string_view label,
                ButtonVariant variant, ButtonState state);

/// Flat buttons of the evening palette (tool apps: Stubn Home, Stubn Code).
enum class PillVariant {
    Primary,    ///< Main action: mint with dark text.
    Secondary,  ///< Other actions: raised surface with light text.
    Quiet,      ///< Unavailable for now: no face, dim text.
};

/// Draws a flat rounded button filling `r`. Focus is a 2-px mint ring
/// inside `r`; pressed (or "current", e.g. the open chapter) darkens it.
void drawPill(gfx::Canvas& canvas, const gfx::Rect& r, std::string_view label, PillVariant variant,
              ButtonState state);

/// Draws a round controller-button badge such as (A) followed by `label`.
/// Returns the x coordinate after the label.
int drawButtonHint(gfx::Canvas& canvas, int x, int y, std::string_view badge,
                   std::string_view label, gfx::Color fg, gfx::Color badgeColor,
                   gfx::Color badgeText);

/// Draws the D-pad icon followed by `label`. Returns the x after the label.
int drawDpadHint(gfx::Canvas& canvas, int x, int y, std::string_view label, gfx::Color fg);

}  // namespace stubn::ui
