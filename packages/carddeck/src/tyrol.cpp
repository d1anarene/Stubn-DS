#include "stubn/carddeck/tyrol.hpp"

#include <array>

#include "stubn/gfx/animation.hpp"
#include "tyrol_art.hpp"

namespace stubn::carddeck {

using gfx::Canvas;
using gfx::Color;
using gfx::hex;
using gfx::Rect;
using gfx::Sprite;
namespace art = tyrol_art;

namespace {

constexpr Color kInk = hex(0x2A211C);
constexpr Color kPaper = hex(0xFFF5DD);     // white card stock
constexpr Color kWeliGlow = hex(0xF5D589);  // the Weli's golden picture
// Face cards: each suit's picture gets a light tint and a frame in its colour.
constexpr std::array<Color, 4> kPictureTint{hex(0xFCE7E1), hex(0xFFF2C6), hex(0xE2F1DC), hex(0xF1E5D5)};
constexpr std::array<Color, 4> kSuitInk{hex(0xB8302A), hex(0xC08A18), hex(0x1C6A38), hex(0x6E4424)};

// Suits 0..3: Herz, Schelln, Laab, Oachl. Ranks 0..8: Weli, 7, 8, 9, 10, U, O, K, A.
constexpr int kUnter = 5, kAss = 8;

const std::array<const Sprite*, 4> kSuits{&art::suit_herz, &art::suit_schelln, &art::suit_laab, &art::suit_oachl};
const std::array<const Sprite*, 4> kOrnaments{&art::ornament_herz, &art::ornament_schelln, &art::ornament_laab,
                                              &art::ornament_oachl};
// Bold 11 px index glyphs with Arabic numerals: readable on the DS screen.
const std::array<const Sprite*, 9> kRanks{&art::rank_w, &art::rank_7, &art::rank_8, &art::rank_9, &art::rank_10,
                                          &art::rank_u, &art::rank_o, &art::rank_k, &art::rank_a};

int clampSuit(int s) { return s >= 0 && s < 4 ? s : 0; }

// Two columns of three or four, with the remaining pips on the centre line.
void drawPips(Canvas& canvas, int suit, int count, const Rect& area) {
    const std::array<const Sprite*, 4> pips{&art::pip_herz, &art::pip_schelln, &art::pip_laab, &art::pip_oachl};
    const Sprite& pip = *pips[static_cast<std::size_t>(suit)];
    const int rows = count >= 9 ? 4 : 3;
    const int gap = (area.h - 9) / (rows - 1);
    const int top = area.y + (area.h - (rows - 1) * gap - 7) / 2;
    const int cx = area.x + (area.w - 7) / 2;
    for (int row = 0; row < rows; ++row) {
        const int y = top + row * gap;
        canvas.drawSprite(pip, area.x + 2, y);
        canvas.drawSprite(pip, area.right() - 9, y);
    }
    const int extra = count - 2 * rows;
    if (extra == 1) canvas.drawSprite(pip, cx, top + (rows - 1) * gap / 2);
    if (extra == 2) {
        canvas.drawSprite(pip, cx, top + gap / 2);
        canvas.drawSprite(pip, cx, top + (rows - 1) * gap - gap / 2);
    }
}

gfx::Point placeIllustration(int w, int h, const Rect& area) {
    return {area.x + (area.w - w) / 2, area.y + (area.h > h ? (area.h - h) / 2 : 0)};
}

void drawIllustration(Canvas& canvas, const Sprite& sprite, const Rect& area) {
    const Rect saved = canvas.clip();
    canvas.setClip(area.intersect(saved));
    const gfx::Point p = placeIllustration(sprite.width, sprite.height, area);
    canvas.drawSprite(sprite, p.x, p.y);
    canvas.setClip(saved);
}

/// Unter, Ober or König of `suit` playing `sequence`. The figure is clipped
/// to the picture area, so the index above it never moves or gets covered.
void drawFigure(Canvas& canvas, int figure, int suit, const Rect& area, int sequence, std::uint32_t tick) {
    const art::FigureArt& fa = art::figures[figure];
    const gfx::AnimFigure& anim = *fa.anim;
    const Rect saved = canvas.clip();
    canvas.setClip(area.intersect(saved));
    const gfx::Point p = placeIllustration(anim.width, anim.height, area);
    gfx::Point offsets[gfx::kMaxAnimLayers]{};
    gfx::drawFigure(canvas, anim, art::figurePalette[suit], sequence, tick, p.x, p.y, offsets);
    auto offsetOf = [&](int layer) { return layer >= 0 ? offsets[layer] : gfx::Point{}; };
    const art::Decor& d = fa.decor[suit];
    if (d.sprite) {
        const gfx::Point o = offsetOf(d.layer);
        canvas.drawSprite(*d.sprite, p.x + d.x + o.x, p.y + d.y + o.y);
    }
    const gfx::Point o = offsetOf(fa.holdLayer);
    canvas.drawSprite(*kSuits[static_cast<std::size_t>(suit)], p.x + fa.holdX + o.x, p.y + fa.holdY + o.y);
    canvas.setClip(saved);
}

void drawCard(Canvas& canvas, theme::CardFace card, const Rect& r, int sequence, std::uint32_t tick) {
    const int suit = clampSuit(card.rank == 0 ? 1 : card.suit);
    const int rank = card.rank >= 0 && card.rank <= kAss ? card.rank : 1;
    const Sprite& symbol = *kSuits[static_cast<std::size_t>(suit)];

    // White card, strong ink edge.
    canvas.fillRoundRect(r, 3, kInk);
    canvas.fillRoundRect(r.inset(1), 2, kPaper);

    // Index: bold 11 px rank top-left, full-size suit symbol top-right. Both
    // stand apart from any picture, so every card reads the same way.
    canvas.drawSprite(*kRanks[static_cast<std::size_t>(rank)], r.x + 3, r.y + 3);
    canvas.drawSprite(symbol, r.right() - 14, r.y + 3);

    // Picture area below the index.
    const Rect area{r.x + 3, r.y + 16, r.w - 6, r.h - 19};
    if (rank >= 1 && rank <= 4) {
        drawPips(canvas, suit, rank + 6, area);
    } else if (rank == 0) {
        // The Weli stands out with a golden picture.
        canvas.fillRoundRect(area, 2, kWeliGlow);
        drawIllustration(canvas, art::weli, area);
    } else if (rank == kAss) {
        // The Ass ("Sau"): doubled suit symbol inside a laurel wreath.
        const Sprite& orn = *kOrnaments[static_cast<std::size_t>(suit)];
        const int ornY = area.bottom() - orn.height;
        const Rect saved = canvas.clip();
        canvas.setClip(area.intersect(saved));
        canvas.drawSprite(orn, area.x + (area.w - orn.width) / 2, ornY);
        canvas.drawSprite(symbol, area.x + (area.w - 22) / 2, area.y + (area.h - 22) / 2 - 2, 2);
        canvas.setClip(saved);
    } else {
        // Face cards: the illustrated figure in its own framed, tinted picture.
        canvas.fillRect(area, kSuitInk[static_cast<std::size_t>(suit)]);
        canvas.fillRect(area.inset(1), kPictureTint[static_cast<std::size_t>(suit)]);
        drawFigure(canvas, rank - kUnter, suit, area.inset(1), sequence, tick);  // 0 Unter, 1 Ober, 2 König
    }
}

void drawSuit(Canvas& canvas, int suit, int x, int y, int scale) {
    canvas.drawSprite(*kSuits[static_cast<std::size_t>(clampSuit(suit))], x, y, scale);
}

void drawFace(Canvas& canvas, theme::CardFace card, const Rect& r) { drawCard(canvas, card, r, art::kIdle, 0); }

void drawAnimated(Canvas& canvas, theme::CardFace card, const Rect& r, theme::CardMotion motion,
                  std::uint32_t tick) {
    drawCard(canvas, card, r, static_cast<int>(motion), tick);
}

std::uint32_t animationKey(theme::CardFace card, theme::CardMotion motion, std::uint32_t tick) {
    if (card.rank < kUnter || card.rank >= kAss) return 0;  // only the figures move
    return gfx::figureKey(*art::figures[card.rank - kUnter].anim, static_cast<int>(motion), tick);
}

constexpr theme::DeckTheme kTyrol{{"Tirol", "Tirolo", "Tyrol", "Tirol"}, drawFace, drawSuit, drawAnimated, animationKey};

}  // namespace

const theme::DeckTheme& tyrolDeck() { return kTyrol; }

}  // namespace stubn::carddeck
