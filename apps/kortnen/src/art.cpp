#include "art.hpp"

#include <cstdint>
#include <cstring>

#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"

namespace kortnen::art {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::Mask16;
using stubn::gfx::Point;
using stubn::gfx::Rect;
namespace c = stubn::ui::tokens::color;

namespace {

constexpr std::uint16_t row(const char (&bits)[12]) {
    std::uint16_t v = 0;
    for (int i = 0; i < 11; ++i) {
        if (bits[i] == '#') v = static_cast<std::uint16_t>(v | (0x8000u >> i));
    }
    return v;
}

constexpr std::uint16_t kHerz[] = {
    row(".###...###."), row("#####.#####"), row("###########"), row("###########"),
    row("###########"), row(".#########."), row("..#######.."), row("...#####..."),
    row("....###...."), row(".....#....."), row("..........."),
};
constexpr std::uint16_t kSchelln[] = {
    row("....###...."), row("....#.#...."), row("..#######.."), row(".#########."),
    row("###########"), row("###########"), row("#....#....#"), row("###########"),
    row(".#########."), row("..#######.."), row("..........."),
};
constexpr std::uint16_t kLaab[] = {
    row(".....#....."), row("....###...."), row("...#####..."), row("..#######.."),
    row(".#########."), row("###########"), row("###########"), row(".####.####."),
    row("..##.#.##.."), row(".....#....."), row(".....#....."),
};
constexpr std::uint16_t kLaabVein[] = {
    row("..........."), row("..........."), row(".....#....."), row(".....#....."),
    row("...#.#.#..."), row("....###...."), row(".....#....."), row(".....#....."),
    row("..........."), row("..........."), row("..........."),
};
constexpr std::uint16_t kOachl[] = {
    row(".....##...."), row("..#######.."), row(".#########."), row(".#.#.#.#.#."),
    row("..#######.."), row("..#######.."), row("..#######.."), row("..#######.."),
    row("...#####..."), row("....###...."), row(".....#....."),
};
// Inner detail drawn on top of the fill (highlights / cap of the acorn).
constexpr std::uint16_t kSchellnSlot[] = {
    row("..........."), row("..........."), row("..........."), row("..........."),
    row("..........."), row("..........."), row(".####.####."), row("..........."),
    row("..........."), row("..........."), row("..........."),
};
constexpr std::uint16_t kOachlCap[] = {
    row("..........."), row("..#######.."), row(".#########."), row(".#.#.#.#.#."),
    row("..........."), row("..........."), row("..........."), row("..........."),
    row("..........."), row("..........."), row("..........."),
};

}  // namespace

void drawSuit(Canvas& canvas, Suit suit, int x, int y, int scale) {
    switch (suit) {
        case Suit::Herz:
            canvas.drawMaskOutlined({11, 11, kHerz}, x, y, c::red, c::ink, scale);
            canvas.fillRect({x + 2 * scale, y + 1 * scale, scale, 2 * scale}, c::white);
            break;
        case Suit::Schelln:
            canvas.drawMaskOutlined({11, 11, kSchelln}, x, y, c::brass, c::ink, scale);
            canvas.drawMask({11, 11, kSchellnSlot}, x, y, c::ink, scale);
            canvas.fillRect({x + 3 * scale, y + 3 * scale, scale, scale}, c::white);
            break;
        case Suit::Laab:
            canvas.drawMaskOutlined({11, 11, kLaab}, x, y, c::feltLight, c::ink, scale);
            canvas.drawMask({11, 11, kLaabVein}, x, y, c::feltDark, scale);
            break;
        case Suit::Oachl:
            canvas.drawMaskOutlined({11, 11, kOachl}, x, y, c::woodLight, c::ink, scale);
            canvas.drawMask({11, 11, kOachlCap}, x, y, c::woodDark, scale);
            break;
    }
}

void drawStubeWall(Canvas& canvas, int panelTop) {
    const int w = canvas.width();
    const int h = canvas.height();

    // Plaster with a faint diagonal texture.
    canvas.fillPattern({0, 0, w, panelTop}, c::paper, stubn::gfx::mix(c::paper, c::paperShade, 128), 7);

    // Panelling: a dark rail, then vertical Zirbe planks.
    canvas.fillRect({0, panelTop, w, 3}, c::woodDeep);
    canvas.fillRect({0, panelTop + 3, w, 2}, c::woodDark);
    const int plankTop = panelTop + 5;
    constexpr int kPlank = 32;
    for (int x = 0; x < w; x += kPlank) {
        Color face = (x / kPlank) % 2 == 0 ? c::wood : stubn::gfx::mix(c::wood, c::woodLight, 80);
        canvas.fillRect({x, plankTop, kPlank, h - plankTop}, face);
        canvas.vline(x, plankTop, h - plankTop, c::woodDark);
        canvas.vline(x + 1, plankTop, h - plankTop, c::woodLight);
        // A few knots and grain lines, deterministic per plank.
        int grain = x + 9 + (x * 7) % 13;
        canvas.vline(grain, plankTop + 6, 18, stubn::gfx::mix(face, c::woodDark, 90));
        canvas.vline(grain + 6, plankTop + 20, 14, stubn::gfx::mix(face, c::woodDark, 70));
    }
}

void drawFelt(Canvas& canvas) {
    // The felt is redrawn on every animation frame. Render it once and copy
    // it afterwards: one bulk copy is much cheaper on the ARM9 than computing
    // the pattern per pixel.
    constexpr int kW = stubn::gfx::kScreenWidth;
    constexpr int kH = stubn::gfx::kScreenHeight;
    static Color cache[kW * kH];
    static bool ready = false;
    const bool fullScreen = canvas.width() == kW && canvas.height() == kH && canvas.stride() == kW &&
                            canvas.clip() == canvas.bounds();
    if (!fullScreen) {
        canvas.fillPattern(canvas.bounds(), c::felt, stubn::gfx::mix(c::felt, c::feltDark, 110), 4);
        return;
    }
    if (!ready) {
        Canvas cached(cache, kW, kH);
        cached.fillPattern(cached.bounds(), c::felt, stubn::gfx::mix(c::felt, c::feltDark, 110), 4);
        ready = true;
    }
    std::memcpy(canvas.pixels(), cache, sizeof(cache));
}

void drawLogo(Canvas& canvas, int y) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    constexpr int kScale = 3;
    constexpr std::string_view kWord = "KORTNEN";
    const int wordW = stubn::gfx::measureText(font, kWord, kScale);
    constexpr int kBadgeW = 23;
    constexpr int kGap = 6;
    const int totalW = wordW + kGap + kBadgeW;
    const int x = (canvas.width() - totalW) / 2;
    // The font cell starts 2 rows above the capitals.
    const int textY = y - 2 * kScale;

    // Straight-down drop shadow in Tyrolean red, then the ink wordmark.
    stubn::gfx::drawText(canvas, font, kWord, x, textY + kScale, c::red, kScale);
    stubn::gfx::drawText(canvas, font, kWord, x, textY, c::ink, kScale);

    // "DS" badge aligned to the cap height (7 * 3 = 21 px).
    Rect badge{x + wordW + kGap, y + 1, kBadgeW, 19};
    canvas.fillRoundRect(badge.translated(0, 2), 4, c::redDark);
    canvas.fillRoundRect(badge, 4, c::red);
    stubn::gfx::drawTextIn(canvas, font, "DS", badge, c::white);
}

const char* rankLabel(cards::Rank rank) {
    static constexpr const char* kLabels[] = {"W", "7", "8", "9", "10", "U", "O", "K", "A"};
    return kLabels[static_cast<int>(rank)];
}

namespace {

Color suitInk(Suit s) {
    switch (s) {
        case Suit::Herz: return c::red;
        case Suit::Schelln: return c::brassDark;
        case Suit::Laab: return c::felt;
        case Suit::Oachl: default: return c::woodDark;
    }
}

}  // namespace

void drawCard(Canvas& canvas, cards::Card card, const Rect& r) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    canvas.fillRoundRect(r, 3, c::ink);
    canvas.fillRoundRect(r.inset(1), 2, c::white);

    const bool face = card.rank >= cards::Rank::Unter;
    const bool big = r.w >= kHandCardW;
    const Color ink = suitInk(card.suit);

    // Picture cards and the Weli get a coloured band behind the symbol.
    if (face || card.isWeli()) {
        Rect band{r.x + 3, r.y + 14, r.w - 6, r.h - 18};
        canvas.fillRect(band, c::paper);
        canvas.hline(band.x, band.y, band.w, ink);
        canvas.hline(band.x, band.bottom() - 1, band.w, ink);
    }

    // Corner index: label top-left, small suit top-right.
    stubn::gfx::drawText(canvas, font, rankLabel(card.rank), r.x + 3, r.y + 1, ink);
    drawSuit(canvas, card.suit, r.right() - 13, r.y + 3);

    // Centre symbol.
    const int scale = 2;
    const int sym = 11 * scale;
    int sx = r.x + (r.w - sym) / 2;
    int sy = r.y + 15 + (r.h - 15 - sym) / 2;
    drawSuit(canvas, card.suit, sx, sy - (face && big ? 4 : 0), scale);
    if (face && big) {
        stubn::gfx::drawTextIn(canvas, font, rankLabel(card.rank), {r.x, r.bottom() - 15, r.w, 11}, c::ink);
    }
    if (card.isWeli() && big) {
        stubn::gfx::drawTextIn(canvas, font, "Weli", {r.x, r.bottom() - 15, r.w, 11}, c::redDark);
    }
}

void drawCardBack(Canvas& canvas, const Rect& r) {
    canvas.fillRoundRect(r, 3, c::ink);
    canvas.fillRoundRect(r.inset(1), 2, c::white);
    Rect inner = r.inset(3);
    canvas.fillPattern(inner, c::red, c::redDark, 3);
    canvas.strokeRect(inner, c::brass);
    Point center = inner.center();
    canvas.fillRect({center.x - 3, center.y - 3, 7, 7}, c::brass);
    canvas.fillRect({center.x - 1, center.y - 1, 3, 3}, c::red);
}

Rect drawFooter(Canvas& canvas, int height) {
    Rect r{0, canvas.height() - height, canvas.width(), height};
    canvas.fillRect(r, c::woodDeep);
    canvas.hline(0, r.y, r.w, c::woodDark);
    return r;
}

}  // namespace kortnen::art
