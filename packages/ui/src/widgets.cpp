#include "stubn/ui/widgets.hpp"

#include <cstdint>

#include "stubn/ui/theme.hpp"

namespace stubn::ui {

using gfx::Canvas;
using gfx::Color;
using gfx::Rect;
namespace c = tokens::color;

namespace {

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

namespace e = tokens::evening;

void drawDusk(Canvas& cv) {
    for (int y = 0; y < cv.height(); ++y)
        cv.hline(0, y, cv.width(), gfx::mix(e::night, e::dusk, y));
    for (int y = 8; y < cv.height(); y += 16)
        for (int x = 8; x < cv.width(); x += 16) cv.setPixel(x, y, e::line);
}

void drawAlps(Canvas& cv, int y) {
    using gfx::hex;
    for (int i = 0; i < 96; ++i) {
        const auto color = i < 48 ? gfx::mix(hex(0x211948), hex(0x8357C8), i * 5)
                                  : gfx::mix(hex(0x8357C8), hex(0xFF907D), (i - 48) * 5);
        cv.hline(0, y + i, 256, color);
    }
    for (int i = 0; i < 54; ++i)
        cv.setPixel((i * 73) & 255, y + ((i * i * 3 + i * 11) & 63), e::muted);
    for (gfx::Point star : {gfx::Point{23, 24}, {102, 14}, {148, 42}, {229, 17}}) {
        cv.hline(star.x - 2, star.y + y, 5, e::text);
        cv.vline(star.x, star.y + y - 2, 5, e::text);
    }
    cv.fillCircle({158, y + 29}, 47, hex(0xFFE599));
    for (int i : {54, 60, 65, 69})
        cv.hline(152, y + i, 58, gfx::mix(hex(0x8357C8), hex(0xFF907D), (i - 48) * 5));
    cv.hline(126, y + 56, 36, hex(0xFFADAC));
    cv.hline(193, y + 49, 28, hex(0xFFADAC));
    auto peak = [&](int x, int top, Color shadow, Color light) {
        for (int i = 0; i < 100 - top; ++i) {
            const int edge = i + ((i >> 2) & 1);
            const int seam = (i >> 1) - ((i >> 2) & 3);
            cv.hline(x - edge, y + top + i, edge + seam + 1, shadow);
            cv.hline(x + seam, y + top + i, edge - seam + 1, light);
            if (i < 15) {
                cv.hline(x - edge, y + top + i, i < 7 ? edge + 1 : 3, e::muted);
                cv.hline(x + seam, y + top + i, edge - seam + 1, hex(0xFFCCBC));
            }
        }
    };
    peak(133, 63, hex(0x7244A3), hex(0xFD829C));
    peak(215, 65, hex(0x684592), hex(0xF57C95));
    peak(19, 51, hex(0x413580), hex(0xBF599D));
    peak(99, 55, hex(0x393175), hex(0xB65496));
    peak(69, 34, hex(0x26245C), hex(0x914C99));
    peak(253, 43, hex(0x343072), hex(0xAD519E));
    for (int x = 0; x < 256; ++x) {
        const int distance = x < 128 ? x : 255 - x;
        const int ridge = 67 + (distance >> 2) - ((x * 7) & 3);
        cv.vline(x, y + ridge, 102 - ridge, gfx::hex(0x221E50));
    }
    cv.fillRect({0, y + 102, 256, 22}, hex(0x604699));
    for (int i = 0; i < 80; ++i) {
        const int x = (i * 123) & 255;
        cv.hline(x, y + 102 + i % 21, 3 + (i & 7), x > 158 && x < 198 ? e::lamp : e::dusk);
    }
    for (int side : {0, 255}) {
        for (int n = 0; n < 100; n += 4) {
            const int x = side ? side - n : n;
            const int height = ((100 - n) * (100 - n) >> 8) + ((n * 7) & 15);
            for (int i = 0; i < height; ++i) {
                const int w = (i + (i & 7)) >> 2;
                cv.hline(x - w, y + 124 - height + i, 2 * w + 1, e::night);
            }
        }
    }
}

void drawButton(Canvas& canvas, const Rect& r, std::string_view label, ButtonVariant variant,
                ButtonState state) {
    const bool primary = variant == ButtonVariant::Primary;
    const Color face = primary ? e::ember : state.focused ? e::active : e::raised;
    const Color border = primary ? e::alert : e::line;
    if (state.focused) canvas.fillRoundRect(r.inset(-1), 9, e::mint);
    canvas.fillRoundRect(r, 8, state.focused ? e::mint : border);
    canvas.fillRoundRect(r.inset(1), 7, state.pressed ? gfx::mix(face, e::night, 98) : face);
    gfx::drawTextIn(canvas, gfx::fonts::stubnSans(), label, r.translated(0, state.pressed ? 1 : 0), e::text);
}

void drawPill(Canvas& canvas, const Rect& r, std::string_view label, PillVariant variant,
              ButtonState state) {

    Color face = e::raised;
    Color text = e::text;
    if (variant == PillVariant::Primary) {
        face = state.pressed ? e::sky : e::mint;
        text = e::night;
    } else if (variant == PillVariant::Quiet) {
        face = e::night;
        text = e::line;
    } else if (state.pressed) {
        face = e::line;
    }
    const int radius = r.h < 20 ? r.h / 2 : 8;
    if (state.focused) {
        canvas.fillRoundRect(r, radius, variant == PillVariant::Primary ? e::text : e::mint);
        canvas.fillRoundRect(r.inset(2), radius - 2, face);
    } else {
        canvas.fillRoundRect(r, radius, variant == PillVariant::Secondary ? e::line : face);
        canvas.fillRoundRect(r.inset(1), radius - 1, face);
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
