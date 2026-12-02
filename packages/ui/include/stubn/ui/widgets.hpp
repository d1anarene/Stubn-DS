#pragma once

#include <string_view>

#include "stubn/gfx/canvas.hpp"
#include "stubn/gfx/font.hpp"

namespace stubn::ui {

enum class ButtonVariant {
    Primary,    ///< Main action of a screen: Tyrolean red.
    Secondary,  ///< Other actions: cream paper.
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

/// Draws a round controller-button badge such as (A) followed by `label`.
/// Returns the x coordinate after the label.
int drawButtonHint(gfx::Canvas& canvas, int x, int y, std::string_view badge,
                   std::string_view label, gfx::Color fg, gfx::Color badgeColor,
                   gfx::Color badgeText);

/// Draws the D-pad icon followed by `label`. Returns the x after the label.
int drawDpadHint(gfx::Canvas& canvas, int x, int y, std::string_view label, gfx::Color fg);

}  // namespace stubn::ui
