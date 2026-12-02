#include "stubn/carddeck/tyrol.hpp"

#include <array>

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
constexpr Color kPaper = hex(0xFFFDF6);     // white card stock
constexpr Color kWeliGlow = hex(0xFFE9A0);  // the Weli's golden picture
constexpr Color kGrass = hex(0x4F9A62);
constexpr Color kGrassDark = hex(0x2E6B47);

// Suits 0..3: Herz, Schelln, Laab, Oachl. Ranks 0..8: Weli, 7, 8, 9, 10, U, O, K, A.
constexpr int kUnter = 5, kAss = 8;

const std::array<const Sprite*, 4> kSuits{&art::suit_herz, &art::suit_schelln, &art::suit_laab, &art::suit_oachl};
const std::array<const Sprite*, 4> kOrnaments{&art::ornament_herz, &art::ornament_schelln, &art::ornament_laab,
                                              &art::ornament_oachl};
const std::array<std::array<const Sprite*, 4>, 3> kFigures{{
    {&art::unter_herz, &art::unter_schelln, &art::unter_laab, &art::unter_oachl},
    {&art::ober_herz, &art::ober_schelln, &art::ober_laab, &art::ober_oachl},
    {&art::koenig_herz, &art::koenig_schelln, &art::koenig_laab, &art::koenig_oachl},
}};
// Bold 9 px index glyphs with Arabic numerals: readable on the DS screen.
const std::array<const Sprite*, 9> kRanks{&art::rank_w, &art::rank_7, &art::rank_8, &art::rank_9, &art::rank_10,
                                          &art::rank_u, &art::rank_o, &art::rank_k, &art::rank_a};

int clampSuit(int s) { return s >= 0 && s < 4 ? s : 0; }

/// Draws `sprite` centred horizontally in `area`, standing on its bottom
/// edge; taller sprites are cropped at the bottom instead of scaled.
void drawIllustration(Canvas& canvas, const Sprite& sprite, const Rect& area) {
    const Rect saved = canvas.clip();
    canvas.setClip(area.intersect(saved));
    const int x = area.x + (area.w - sprite.width) / 2;
    int y = area.y;
    if (sprite.height + 2 <= area.h) {
        // Room to stand on a strip of meadow, as the old cards show.
        y = area.bottom() - 2 - sprite.height;
        canvas.fillRect({area.x + 2, area.bottom() - 3, area.w - 4, 2}, kGrass);
        canvas.hline(area.x + 3, area.bottom() - 1, area.w - 6, kGrassDark);
    } else if (sprite.height <= area.h) {
        y = area.bottom() - sprite.height;
    }
    canvas.drawSprite(sprite, x, y);
    canvas.setClip(saved);
}

void drawFace(Canvas& canvas, theme::CardFace card, const Rect& r) {
    const int suit = clampSuit(card.rank == 0 ? 1 : card.suit);
    const int rank = card.rank >= 0 && card.rank <= kAss ? card.rank : 1;
    const Sprite& symbol = *kSuits[static_cast<std::size_t>(suit)];

    // White card, strong ink edge. No decorative frame: space goes to the index.
    canvas.fillRoundRect(r, 3, kInk);
    canvas.fillRoundRect(r.inset(1), 2, kPaper);

    // Index: bold rank top-left, full-size suit symbol top-right.
    canvas.drawSprite(*kRanks[static_cast<std::size_t>(rank)], r.x + 3, r.y + 3);
    canvas.drawSprite(symbol, r.right() - 13, r.y + 2);

    // Picture area below the index.
    const Rect area{r.x + 3, r.y + 15, r.w - 6, r.h - 18};
    if (rank >= 1 && rank <= 4) {
        // Number cards: one large suit symbol; the index tells the number.
        canvas.drawSprite(symbol, area.x + (area.w - 22) / 2, area.y + (area.h - 22) / 2, 2);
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
        canvas.drawSprite(symbol, area.x + (area.w - 22) / 2, ornY - 6, 2);
        canvas.setClip(saved);
    } else {
        const int figure = rank - kUnter;  // 0 Unter, 1 Ober, 2 König
        drawIllustration(canvas, *kFigures[static_cast<std::size_t>(figure)][static_cast<std::size_t>(suit)], area);
    }
}

void drawSuit(Canvas& canvas, int suit, int x, int y, int scale) {
    canvas.drawSprite(*kSuits[static_cast<std::size_t>(clampSuit(suit))], x, y, scale);
}

constexpr theme::DeckTheme kTyrol{{"Tirol", "Tirolo", "Tyrol", "Tirol"}, drawFace, drawSuit};

}  // namespace

const theme::DeckTheme& tyrolDeck() { return kTyrol; }

}  // namespace stubn::carddeck
