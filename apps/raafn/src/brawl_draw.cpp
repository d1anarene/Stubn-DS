#include "brawl.hpp"
#include "stage.hpp"
#include "stubn/ui/theme.hpp"

namespace raafn {
namespace {

using gfx::Canvas;
using gfx::Color;
using gfx::hex;
using gfx::Rect;
namespace glow = stubn::ui::tokens::evening;

/// Runs `draw` as if the ground (kGroundY) were at `y`.
template <typename F>
void grounded(Canvas& c, int y, F&& draw) {
    const gfx::Point o = c.origin();
    c.setOrigin({o.x, o.y + kGroundY - y});
    draw();
    c.setOrigin(o);
}

void drawRock(Canvas& c, const Platform& p) {
    // Turf on a block of pale limestone that tapers to a point far below.
    constexpr int kDepth = 46;
    for (int r = 4; r < kDepth; ++r) {
        const int inset = r < p.depth ? (r >> 2) + ((r >> 1) & 1)
                                      : 6 + (r - p.depth) * (r - p.depth) / 7 + (r * 5 & 3);
        const int w = p.w - 2 * inset;
        if (w <= 0) break;
        const int lit = w >> 2;
        c.hline(p.x + inset, p.y + r, lit, hex(r < 14 ? 0xC98FA0 : 0x9A6A8C));
        c.hline(p.x + inset + lit, p.y + r, w - lit, hex(r < 14 ? 0x7E5A86 : 0x55406E));
    }
    for (int x = p.x + 20; x < p.x + p.w - 20; x += 31)  // cracks
        c.vline(x, p.y + 7 + (x & 3), 8 + (x & 7), hex(0x55406E));
    c.fillRect({p.x, p.y, p.w, 5}, hex(0x3E7A5E));
    c.hline(p.x + 1, p.y, p.w - 2, hex(0x9BE0A0));
    for (int x = p.x + 3; x < p.x + p.w - 4; x += 9) c.vline(x, p.y + 5, 2 + (x & 1), hex(0x3E7A5E));
}

void drawLedge(Canvas& c, const Platform& p) {
    // A larch balcony: easy to tell from solid ground.
    c.fillRect({p.x, p.y, p.w, 5}, hex(0xA8663E));
    c.hline(p.x, p.y, p.w, hex(0xFFD08A));
    c.hline(p.x, p.y + 5, p.w, hex(0x4A2C38));
    for (int x = p.x + 5; x < p.x + p.w - 4; x += 11) c.vline(x, p.y + 1, 4, hex(0x7C4634));
    for (int side : {p.x + 4, p.x + p.w - 7}) c.fillRect({side, p.y + 6, 3, 5}, hex(0x7C4634));
}

void drawGondola(Canvas& c, const Platform& p) {
    const int middle = p.x + p.w / 2;
    c.vline(middle, p.y - 34, 34, hex(0x8C93B8));
    c.vline(middle + 1, p.y - 34, 34, hex(0x30365C));
    c.fillRect({middle - 9, p.y - 37, 20, 4}, hex(0x30365C));
    c.fillRoundRect({p.x + 5, p.y + 3, p.w - 10, 29}, 5, hex(0x9C2F48));
    c.fillRoundRect({p.x + 6, p.y + 3, p.w - 12, 26}, 4, glow::ember);
    for (int k = 0; k < 3; ++k)
        c.fillRect({p.x + 10 + k * 15, p.y + 9, 13, 10}, hex(0xFFE2A8));
    c.hline(p.x + 7, p.y + 23, p.w - 14, hex(0xFFFFFF));
    c.fillRect({p.x, p.y, p.w, 4}, hex(0xE9ECFF));
    c.hline(p.x, p.y + 4, p.w, hex(0x30365C));
}

void drawTower(Canvas& c, const Platform& p) {
    // The church tower in the lake: spire, belfry, stone shaft.
    const int x = p.x + p.w / 2;
    for (int r = 0; r < 44; ++r) c.hline(x - 1 - (r >> 2), p.y - 84 + r, 3 + (r >> 2) * 2, hex(0x6E3550));
    c.vline(x, p.y - 92, 9, hex(0xFFD08A));
    c.hline(x - 2, p.y - 89, 5, hex(0xFFD08A));
    c.fillRect({x - 13, p.y - 40, 27, 170}, hex(0x8F7E9C));
    c.fillRect({x + 5, p.y - 40, 9, 170}, hex(0x5F5276));
    for (int y : {-32, -14, 22, 52}) {
        c.fillRect({x - 7, p.y + y, 5, 11}, hex(0x2A2142));
        c.fillRect({x + 2, p.y + y, 5, 11}, hex(0x2A2142));
    }
    for (int y = p.y - 36; y < p.y + 126; y += 9) c.hline(x - 13 + (y & 7), y, 5, hex(0xA999B2));
}

void drawWater(Canvas& c, std::uint32_t tick) {
    constexpr int kLevel = 306;
    const int left = c.origin().x, right = left + gfx::kScreenWidth;
    c.fillRect({left, kLevel, right - left, 200}, hex(0x23366B));
    c.hline(left, kLevel, right - left, hex(0xFFA6A0));
    const int drift = static_cast<int>((tick >> 3) & 31);
    for (int row = 0; row < 7; ++row)
        for (int x = (left & ~31) + (row * 13 & 31) + (row & 1 ? drift : -drift); x < right; x += 32)
            c.hline(x, kLevel + 5 + row * 7, 9 + row, hex(row < 3 ? 0x7C6FA8 : 0x3D5590));
}

void drawBrawler(Canvas& c, const Brawl& brawl, int i, std::uint32_t tick) {
    const Brawler& b = brawl.brawler(i);
    if (!b.present()) return;
    if (b.hidden > 0 && ((b.hidden & 6) != 0 || b.vanished == Special::Burrow)) return;
    if (b.safe > 0 && (tick & 4) != 0) return;  // blinking: cannot be hit
    const FighterArt& art = *b.art;
    const gfx::AnimFrame& fr = b.frame();
    const int x = b.px(), y = b.py();
    const int left = b.facingRight ? art.anchor - fr.dx : art.width - 1 - art.anchor + fr.dx;
    c.drawIndexedScaled(fr.pixels, art.width, art.height, art.width, art.palettes[b.costume & 1],
                        x - brawlPx(art, left), y + brawlPx(art, fr.dy) - brawlPx(art, art.height),
                        art.scale, 8, !b.facingRight);
    const int top = y - brawlPx(art, 60);
    if (b.frozen > 0) {
        c.strokeRect({x - 14, top - 2, 29, y - top + 3}, hex(0xA8E8F0));
        for (int k = 0; k < 4; ++k) c.hline(x - 10 + k * 5, top + 4 + k * 9, 6, hex(0xE8FBFF));
    }
    if (b.dazed > 0) {
        for (int k = 0; k < 3; ++k) {
            const int phase = static_cast<int>((tick >> 2) + static_cast<unsigned>(k) * 3) & 7;
            c.fillRect({x - 10 + (phase < 4 ? phase : 8 - phase) * 5, top - 3 + (k & 1) * 3, 3, 3},
                       hex(0xFFE299));
        }
    }
    const int dir = b.facingRight ? 1 : -1;
    if (b.shield > 0) c.fillRoundRect({x + dir * 12 - 3, y - 36, 6, 26}, 3, hex(0xFFE08A));
    if (b.guarding()) {  // the guard wears down: the bar shows how much is left
        const int h = 4 + b.guard / 6;
        c.fillRect({x + dir * 14 - 1, y - 20 - h / 2, 3, h}, b.guard > 45 ? glow::sky : glow::alert);
    }
    const SpecialSpec& s = specialSpec(b.special);
    if (s.kind == SpecialKind::Lash && b.attackDone && b.moveTick < 16) {
        const SpecialLook look = specialLook(b.special);
        const int length = (s.reach >> 1) - 8;
        const Rect r{dir > 0 ? x + 8 : x - 8 - length, y - (isLowAttack(b.move) ? 10 : 29), length, 2};
        c.fillRect(r, look.main);
        c.hline(r.x, r.y + 2, r.w, look.edge);
    }
    if (s.kind == SpecialKind::Daze && b.moveTick < 16) {
        const int r = 6 + static_cast<int>(b.moveTick) * 3;
        for (int side : {-1, 1}) c.vline(x + side * r, y - 36, 24, hex(0xFFE299));
    }
    if (s.kind == SpecialKind::Pact && b.moveTick < 30)
        for (int k = 0; k < 5; ++k)
            c.fillRect({x - 12 + k * 5, y - 10 - ((static_cast<int>(tick) + k * 5) & 7), 2, 10},
                       hex(k & 1 ? 0xFFB03A : 0xD83A28));
    if (b.leapt && b.vy < 0)  // the rescue leap leaves a trail
        for (int k = 0; k < 4; ++k)
            c.fillRect({x - 6 + (k * 5 & 11), y + 4 + k * 7, 3, 5}, brawlerColor(i));
    // Whose legend is it? A pointer in the player's colour.
    for (int k = 0; k < 4; ++k) c.hline(x - 3 + k, top - 9 + k, 7 - 2 * k, brawlerColor(i));
}

}  // namespace

Color brawlerColor(int i) {
    constexpr Color kColors[kMaxBrawlers] = {glow::mint, glow::alert, glow::lamp, glow::violet};
    return kColors[i & 3];
}

void drawBrawl(Canvas& c, const Brawl& brawl, std::uint32_t tick) {
    const Arena& a = arena(brawl.arenaIndex());
    if (brawl.arenaIndex() == 2) {
        drawTower(c, brawl.platform(2));
        drawWater(c, tick);
    }
    if (a.gondola >= 0) {
        // The cable falls one pixel in eight.
        for (int x = c.origin().x & ~7; x < c.origin().x + gfx::kScreenWidth; x += 8)
            c.hline(x, cableY(x - 32) - 38, 8, hex(0x30365C));
    }
    for (int i = 0; i < brawl.platformCount(); ++i) {
        const Platform& p = brawl.platform(i);
        if (p.depth > 0) drawRock(c, p);
        else if (i == a.gondola) drawGondola(c, p);
        else drawLedge(c, p);
    }
    for (int i = brawl.count() - 1; i >= 0; --i) drawBrawler(c, brawl, i, tick);
    for (int i = 0; i < brawl.count(); ++i) {
        const BrawlShot& s = brawl.shot(i);
        if (!s.active) continue;
        const int ground = s.dir == 0 ? s.y : s.y + specialSpec(s.kind).height;
        grounded(c, ground, [&] { drawShot(c, {true, s.x, s.dir, s.age, s.kind}, tick); });
    }
    if (brawl.superFlash() > 0 && brawl.superBy() >= 0) {
        const Brawler& b = brawl.brawler(brawl.superBy());
        const SpecialLook look = specialLook(b.special);
        const int age = kSuperFlash - brawl.superFlash();
        for (int k = 0; k < 10; ++k) {
            const int phase = (age + k * 5) % 16;
            const int x = b.px() + (k & 1 ? -1 : 1) * (16 - phase) * (1 + (k & 3));
            c.fillRect({x, b.py() - 8 - phase * 3, 3, 5}, k & 2 ? look.main : look.edge);
        }
    }
    if (brawl.effectTicks() > 0)
        grounded(c, brawl.effectY(), [&] {
            drawImpact(c, brawl.effect(), brawl.effectTicks(), brawl.effectX(), brawl.effectDir());
        });
}

void drawArenaBackdrop(Canvas& c, int index) {
    if (index == 1) drawSchlern(c);
    else if (index == 2) drawReschen(c);
    else drawRosengarten(c);
    // Evening mist hides the valley floor: nothing down there to stand on.
    for (int y = 132; y < c.height(); ++y)
        c.hline(0, y, c.width(), gfx::mix(hex(0x4A3A78), hex(0x141A38), (y - 132) * 256 / 60));
    for (int k = 0; k < 9; ++k)
        c.fillRoundRect({k * 47 - 12, 126 + (k * 5 & 7), 62, 13}, 6, hex(0x4A3A78));
}

}  // namespace raafn
