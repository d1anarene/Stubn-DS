#include "stage.hpp"

#include "fight.hpp"

namespace raffn {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::hex;

namespace {

struct Peak {
    int x, top, halfWidth;
};

// Jagged Dolomite towers, left to right: (x, summit y, half width at the foot).
constexpr Peak kPeaks[] = {{-10, 70, 46}, {30, 52, 30},  {58, 40, 22},  {78, 58, 26},
                           {104, 34, 20}, {122, 46, 18}, {142, 30, 24}, {168, 50, 26},
                           {196, 38, 22}, {222, 60, 30}, {262, 48, 40}};
constexpr int kMountainFoot = 132;

/// Height of the massif at column x: the highest peak triangle there.
int ridgeY(int x) {
    int best = kMountainFoot;
    for (const Peak& p : kPeaks) {
        const int d = x > p.x ? x - p.x : p.x - x;
        if (d >= p.halfWidth) continue;
        // Dolomite towers: a gently sloping crown, then sheer walls.
        const int crown = p.halfWidth / 2;
        const int y =
            d < crown ? p.top + d / 3
                      : p.top + crown / 3 + (kMountainFoot - p.top) * 2 * (d - crown) / p.halfWidth;
        if (y < best) best = y;
    }
    return best;
}

}  // namespace

void drawRosengarten(Canvas& canvas) {
    // Sky: evening bands from violet to apricot.
    constexpr Color sky[] = {hex(0x3B2F5E), hex(0x56407A), hex(0x7C5290), hex(0xA9648F),
                             hex(0xD27E86), hex(0xEE9F7E), hex(0xF7C08A), hex(0xFAD9A0)};
    for (int i = 0; i < 8; ++i) canvas.fillRect({0, i * 16, canvas.width(), 16}, sky[i]);

    // Peaks glowing pink on the west (left-lit) faces, shaded on the east.
    const Color lit = hex(0xF08C8C), glow = hex(0xF7B3A0), shade = hex(0xA85A6E),
                rock = hex(0x7A3F5A);
    for (int x = 0; x < canvas.width(); ++x) {
        const int top = ridgeY(x);
        const int prev = ridgeY(x - 1);
        const bool sunny = top <= prev;  // ridge rising toward the right faces the sun
        canvas.vline(x, top, kMountainFoot - top, sunny ? lit : shade);
        canvas.setPixel(x, top, sunny ? glow : rock);
        // Vertical cracks of the towers.
        if ((x & 7) == 3 && top + 8 < kMountainFoot)
            canvas.vline(x, top + 6, (kMountainFoot - top) / 2, rock);
    }

    // Larch meadow and a row of dark pines.
    canvas.fillRect({0, kMountainFoot, canvas.width(), 30}, hex(0x5E8A3E));
    const Color pine = hex(0x2F4F2A);
    for (int x = 4; x < canvas.width(); x += 11) {
        const int h = 10 + ((x * 7) & 7);
        for (int y = 0; y < h; ++y)
            canvas.hline(x - y / 3, kMountainFoot + 14 - h + y, 1 + 2 * (y / 3), pine);
    }

    // Fighting ground: trampled earth with grass edge and pebbles.
    canvas.fillRect({0, kMountainFoot + 22, canvas.width(), canvas.height()}, hex(0x9A7650));
    canvas.hline(0, kMountainFoot + 22, canvas.width(), hex(0x4F7A32));
    canvas.fillRect({0, kGroundY, canvas.width(), canvas.height() - kGroundY}, hex(0x7E5C3C));
    for (int x = 7; x < canvas.width(); x += 23)
        canvas.fillRect({x, kGroundY + 3 + (x & 3), 2, 1}, hex(0x5E4430));
    for (int x = 15; x < canvas.width(); x += 37)
        canvas.fillRect({x, kMountainFoot + 28 + (x & 7), 3, 1}, hex(0x7E5C3C));
}

}  // namespace raffn
