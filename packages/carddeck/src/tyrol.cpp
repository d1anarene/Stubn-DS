#include "stubn/carddeck/tyrol.hpp"

#include <array>

#include "stubn/gfx/font.hpp"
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
constexpr Color kTendril = hex(0xC8352E);   // red vine of the number cards
constexpr Color kStalk = hex(0xE8B830);     // golden centre stalk
constexpr Color kGrass = hex(0x4F9A62);
constexpr Color kGrassDark = hex(0x2E6B47);

// Suits 0..3: Herz, Schelln, Laab, Oachl. Ranks 0..8: Weli, 7, 8, 9, 10, U, O, K, A.
constexpr int kUnter = 5, kAss = 8;

const std::array<const Sprite*, 4> kSuits{&art::suit_herz, &art::suit_schelln, &art::suit_laab, &art::suit_oachl};
const std::array<const Sprite*, 4> kPips{&art::pip_herz, &art::pip_schelln, &art::pip_laab, &art::pip_oachl};
const std::array<const Sprite*, 4> kOrnaments{&art::ornament_herz, &art::ornament_schelln, &art::ornament_laab,
                                              &art::ornament_oachl};
const std::array<std::array<const Sprite*, 4>, 3> kFigures{{
    {&art::unter_herz, &art::unter_schelln, &art::unter_laab, &art::unter_oachl},
    {&art::ober_herz, &art::ober_schelln, &art::ober_laab, &art::ober_oachl},
    {&art::koenig_herz, &art::koenig_schelln, &art::koenig_laab, &art::koenig_oachl},
}};
// Roman numerals on the number cards, as on the traditional pattern.
constexpr std::array<const char*, 9> kLabels{"W", "VII", "VIII", "IX", "X", "U", "O", "K", "A"};

int clampSuit(int s) { return s >= 0 && s < 4 ? s : 0; }

/// Number cards: two columns of pips joined by a golden stalk with red
/// tendrils, like the Salzburg pattern. `left`/`right` pips per column.
void drawNumber(Canvas& canvas, const Sprite& pip, const Rect& area, int left, int right) {
    constexpr int kSize = 7;
    const int inset = area.w >= 34 ? 3 : 1;
    const int xl = area.x + inset;
    const int xr = area.right() - inset - kSize;
    const int cx = area.x + area.w / 2 - 1;
    const int rows = left > right ? left : right;
    const int step = (area.h - 1 - kSize) / (rows - 1);
    const int top = area.y + 1 + (area.h - 1 - kSize - step * (rows - 1)) / 2;
    auto rowY = [&](int count, int i) {
        // Shorter columns sit between the rows of the longer one.
        return count == rows ? top + i * step : top + i * step + step / 2;
    };
    // Stalk and tendrils first, pips on top.
    canvas.fillRect({cx, top + 2, 2, step * (rows - 1) + 4}, kStalk);
    canvas.vline(cx - 1, top + 2, step * (rows - 1) + 4, kInk);
    canvas.vline(cx + 2, top + 2, step * (rows - 1) + 4, kInk);
    for (int side = 0; side < 2; ++side) {
        const int count = side == 0 ? left : right;
        for (int i = 0; i < count; ++i) {
            const int y = rowY(count, i) + kSize / 2;
            if (side == 0)
                canvas.hline(xl + kSize - 1, y, cx - 1 - (xl + kSize - 1), kTendril);
            else
                canvas.hline(cx + 3, y, xr + 1 - (cx + 3), kTendril);
            canvas.setPixel(side == 0 ? cx - 3 : cx + 4, y - 1, kTendril);
        }
    }
    for (int i = 0; i < left; ++i) canvas.drawSprite(pip, xl, rowY(left, i));
    for (int i = 0; i < right; ++i) canvas.drawSprite(pip, xr, rowY(right, i));
}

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
    const auto& font = gfx::fonts::stubnSans();

    // White card with the thin black frame line of the traditional decks.
    canvas.fillRoundRect(r, 3, kInk);
    canvas.fillRoundRect(r.inset(1), 2, kPaper);
    canvas.strokeRect(r.inset(2), kInk);

    // Index: rank top-left, suit pip top-right, cut into the frame line.
    const char* label = kLabels[static_cast<std::size_t>(rank)];
    const int labelW = gfx::measureText(font, label);
    canvas.fillRect({r.x + 2, r.y + 2, labelW + 2, 9}, kPaper);
    canvas.fillRect({r.right() - 11, r.y + 2, 9, 9}, kPaper);
    gfx::drawText(canvas, font, label, r.x + 3, r.y + 1, kInk);
    canvas.drawSprite(*kPips[static_cast<std::size_t>(suit)], r.right() - 10, r.y + 3);

    // Picture area below the index.
    const Rect area{r.x + 3, r.y + 12, r.w - 6, r.h - 15};
    const Sprite& pip = *kPips[static_cast<std::size_t>(suit)];
    switch (rank) {
        case 1: drawNumber(canvas, pip, area, 4, 3); return;
        case 2: drawNumber(canvas, pip, area, 4, 4); return;
        case 3: drawNumber(canvas, pip, area, 5, 4); return;
        case 4: drawNumber(canvas, pip, area, 5, 5); return;
        default: break;
    }
    if (rank == 0) {
        drawIllustration(canvas, art::weli, area);
    } else if (rank == kAss) {
        // The Ass ("Sau"): doubled suit symbol inside a laurel wreath.
        const Sprite& orn = *kOrnaments[static_cast<std::size_t>(suit)];
        const int ornY = area.bottom() - orn.height;
        const Rect saved = canvas.clip();
        canvas.setClip(area.intersect(saved));
        canvas.drawSprite(orn, area.x + (area.w - orn.width) / 2, ornY);
        canvas.drawSprite(*kSuits[static_cast<std::size_t>(suit)], area.x + (area.w - 22) / 2, ornY - 6, 2);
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
