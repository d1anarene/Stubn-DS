#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "stubn/gfx/canvas.hpp"

namespace stubn::gfx {

/// One glyph of a bitmap font. Row `y` of the glyph cell is `rows[y]`, with
/// bit 15 being the leftmost pixel. Glyphs are at most 16 pixels wide.
struct Glyph {
    char32_t codepoint = 0;
    std::uint8_t width = 0;
    std::uint16_t rows[16] = {};
};

/// A proportional 1-bit bitmap font. All glyph cells share the same height;
/// `baseline` is the row index just below the bottom of capital letters.
struct Font {
    std::span<const Glyph> glyphs;  ///< Sorted by code point.
    int cellHeight;
    int baseline;
    int letterSpacing;
    int spaceWidth;
    int lineHeight;

    /// Returns the glyph for `cp`, or nullptr if the font does not have it.
    const Glyph* find(char32_t cp) const;
};

enum class Align { Left, Center, Right };

/// Width in pixels of the widest line of `text` (lines separated by '\n').
int measureText(const Font& font, std::string_view text, int scale = 1);

/// Inserts line breaks so no line of `text` is wider than `maxWidth` pixels.
/// Breaks at spaces; existing '\n' are kept; a single overlong word stays on
/// its own line.
std::string wrapText(const Font& font, std::string_view text, int maxWidth, int scale = 1);

/// Number of lines in `text`.
int countLines(std::string_view text);

/// Draws UTF-8 `text` with the top of the glyph cell at `y`. Missing glyphs
/// are drawn as a hollow box. Returns the x coordinate after the last glyph
/// of the last line.
int drawText(Canvas& canvas, const Font& font, std::string_view text, int x, int y, Color color,
             int scale = 1);

/// Draws text aligned horizontally inside `box` and centred vertically on the
/// capital-letter height, which is what looks centred to the eye.
void drawTextIn(Canvas& canvas, const Font& font, std::string_view text, const Rect& box,
                Color color, Align align = Align::Center, int scale = 1);

namespace fonts {

/// "Stubn Sans": the house pixel font. 11-pixel cell, 7-pixel capitals,
/// covers ASCII plus the letters needed for German and Italian.
const Font& stubnSans();

}  // namespace fonts

}  // namespace stubn::gfx
