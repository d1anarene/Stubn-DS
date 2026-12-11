#include "stubn/ui/widgets.hpp"

#include <cstdint>

#include "stubn/ui/theme.hpp"

namespace stubn::ui {

using gfx::Canvas;
using gfx::Color;
using gfx::Rect;
namespace c = tokens::color;

namespace {

struct ButtonColors {
    Color face, lip, highlight, text;
};

ButtonColors colorsFor(ButtonVariant v) {
    switch (v) {
        case ButtonVariant::Primary:
            return {c::red, c::redDark, gfx::mix(c::red, c::white, 90), c::white};
        case ButtonVariant::Secondary:
        default:
            return {c::paper, c::woodLight, c::white, c::ink};
    }
}

constexpr std::uint16_t kBadgeRows[] = {
    0b0011111000000000, 0b0111111100000000, 0b1111111110000000,
    0b1111111110000000, 0b1111111110000000, 0b1111111110000000,
    0b1111111110000000, 0b0111111100000000, 0b0011111000000000,
};
constexpr gfx::Mask16 kBadge{9, 9, kBadgeRows};

constexpr std::uint16_t kDpadRows[] = {
    0b0001110000000000, 0b0001010000000000, 0b0001010000000000,
    0b1111011110000000, 0b1000000010000000, 0b1111011110000000,
    0b0001010000000000, 0b0001010000000000, 0b0001110000000000,
};
constexpr gfx::Mask16 kDpad{9, 9, kDpadRows};

}  // namespace

void drawButton(Canvas& canvas, const Rect& r, std::string_view label, ButtonVariant variant,
                ButtonState state) {
    const ButtonColors col = colorsFor(variant);
    const int radius = tokens::radius::md;
    const int depth = state.pressed ? 1 : tokens::size::buttonDepth;
    const int sink = tokens::size::buttonDepth - depth;

    if (state.focused) {
        canvas.fillRoundRect(r.inset(-2), radius + 2, c::brass);
    }
    Rect body{r.x, r.y + sink, r.w, r.h - sink};
    canvas.fillRoundRect(body, radius, c::ink);
    Rect inner = body.inset(1);
    canvas.fillRoundRect(inner, radius - 1, col.lip);
    Rect face{inner.x, inner.y, inner.w, inner.h - depth};
    canvas.fillRoundRect(face, radius - 1, col.face);
    canvas.hline(face.x + 3, face.y + 1, face.w - 6, col.highlight);

    gfx::drawTextIn(canvas, gfx::fonts::stubnSans(), label, face, col.text);
}

void drawPill(Canvas& canvas, const Rect& r, std::string_view label, PillVariant variant,
              ButtonState state) {
    namespace e = tokens::evening;
    Color face = e::raised;
    Color text = e::text;
    if (variant == PillVariant::Primary) {
        face = state.pressed ? e::lampDeep : e::lamp;
        text = e::night;
    } else if (variant == PillVariant::Quiet) {
        face = e::night;
        text = e::line;
    } else if (state.pressed) {
        face = e::line;
    }
    const int radius = r.h < 20 ? r.h / 2 : 8;
    if (state.focused) {
        canvas.fillRoundRect(r, radius, e::text);
        canvas.fillRoundRect(r.inset(2), radius - 2, face);
    } else {
        canvas.fillRoundRect(r, radius, face);
    }
    gfx::drawTextIn(canvas, gfx::fonts::stubnSans(), label, r, text);
}

int drawButtonHint(Canvas& canvas, int x, int y, std::string_view badge, std::string_view label,
                   Color fg, Color badgeColor, Color badgeText) {
    const gfx::Font& font = gfx::fonts::stubnSans();
    // Align the 9px badge with the capitals of the label (cap top = row 2).
    canvas.drawMask(kBadge, x, y + 1, badgeColor);
    gfx::drawTextIn(canvas, font, badge, {x, y + 1, 9, 9}, badgeText);
    return gfx::drawText(canvas, font, label, x + 9 + tokens::space::sm, y, fg);
}

int drawDpadHint(Canvas& canvas, int x, int y, std::string_view label, Color fg) {
    canvas.drawMask(kDpad, x, y + 1, fg);
    return gfx::drawText(canvas, gfx::fonts::stubnSans(), label, x + 9 + tokens::space::sm, y, fg);
}

}  // namespace stubn::ui
