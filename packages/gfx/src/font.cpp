#include "stubn/gfx/font.hpp"

#include <algorithm>

#include "stubn/gfx/utf8.hpp"

namespace stubn::gfx {

const Glyph* Font::find(char32_t cp) const {
    auto it = std::lower_bound(glyphs.begin(), glyphs.end(), cp,
                               [](const Glyph& g, char32_t c) { return g.codepoint < c; });
    if (it == glyphs.end() || it->codepoint != cp) return nullptr;
    return &*it;
}

namespace {

constexpr int kFallbackWidth = 4;

int advance(const Font& font, char32_t cp) {
    if (cp == U' ') return font.spaceWidth;
    const Glyph* g = font.find(cp);
    return (g ? g->width : kFallbackWidth) + font.letterSpacing;
}

int lineWidth(const Font& font, std::string_view line) {
    int w = 0;
    std::size_t pos = 0;
    while (pos < line.size()) w += advance(font, decodeUtf8(line, pos));
    return w > 0 ? w - font.letterSpacing : 0;
}

template <typename Fn>
void forEachLine(std::string_view text, Fn&& fn) {
    std::size_t start = 0;
    int index = 0;
    while (true) {
        std::size_t nl = text.find('\n', start);
        fn(text.substr(start, nl == std::string_view::npos ? std::string_view::npos : nl - start),
           index++);
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
}

void drawFallback(Canvas& canvas, const Font& font, int x, int y, Color color, int scale) {
    int top = y + (font.baseline - 7) * scale;
    canvas.strokeRect({x, top, kFallbackWidth * scale, 7 * scale}, color, scale);
}

}  // namespace

int measureText(const Font& font, std::string_view text, int scale) {
    int widest = 0;
    forEachLine(text, [&](std::string_view line, int) { widest = std::max(widest, lineWidth(font, line)); });
    return widest * scale;
}

std::string wrapText(const Font& font, std::string_view text, int maxWidth, int scale) {
    std::string out;
    out.reserve(text.size() + 8);
    forEachLine(text, [&](std::string_view line, int index) {
        if (index > 0) out += '\n';
        std::string current;
        std::size_t pos = 0;
        while (pos <= line.size()) {
            std::size_t space = line.find(' ', pos);
            if (space == std::string_view::npos) space = line.size();
            std::string_view word = line.substr(pos, space - pos);
            std::string candidate = current.empty() ? std::string(word) : current + " " + std::string(word);
            if (!current.empty() && lineWidth(font, candidate) * scale > maxWidth) {
                out += current;
                out += '\n';
                current = std::string(word);
            } else {
                current = std::move(candidate);
            }
            pos = space + 1;
        }
        out += current;
    });
    return out;
}

int countLines(std::string_view text) {
    return static_cast<int>(std::count(text.begin(), text.end(), '\n')) + 1;
}

int drawText(Canvas& canvas, const Font& font, std::string_view text, int x, int y, Color color,
             int scale) {
    int endX = x;
    forEachLine(text, [&](std::string_view line, int index) {
        int cx = x;
        int cy = y + index * font.lineHeight * scale;
        std::size_t pos = 0;
        while (pos < line.size()) {
            char32_t cp = decodeUtf8(line, pos);
            if (cp != U' ') {
                if (const Glyph* g = font.find(cp)) {
                    canvas.drawMask({g->width, font.cellHeight, g->rows}, cx, cy, color, scale);
                } else {
                    drawFallback(canvas, font, cx, cy, color, scale);
                }
            }
            cx += advance(font, cp) * scale;
        }
        endX = cx;
    });
    return endX;
}

void drawTextIn(Canvas& canvas, const Font& font, std::string_view text, const Rect& box,
                Color color, Align align, int scale) {
    constexpr int kCapHeight = 7;
    int lines = countLines(text);
    int blockHeight = ((lines - 1) * font.lineHeight + kCapHeight) * scale;
    int capTop = box.y + (box.h - blockHeight) / 2;
    int y = capTop - (font.baseline - kCapHeight) * scale;
    forEachLine(text, [&](std::string_view line, int index) {
        int w = lineWidth(font, line) * scale;
        int x = box.x;
        if (align == Align::Center) x = box.x + (box.w - w) / 2;
        if (align == Align::Right) x = box.right() - w;
        drawText(canvas, font, line, x, y + index * font.lineHeight * scale, color, scale);
    });
}

}  // namespace stubn::gfx
