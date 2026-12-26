// raafn-preview: renders Raafn DS screens to PNG by feeding scripted input
// into the same App code that runs on the console.
//
// Usage: raafn-preview <output-dir> [scale]

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app.hpp"
#include "stage.hpp"
#include "stubn/gfx/png.hpp"
#include "stubn/ui/input.hpp"

namespace {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::kScreenHeight;
using stubn::gfx::kScreenWidth;
namespace ui = stubn::ui;

constexpr int kHinge = 12;
constexpr int kSuperFlashFrames = raafn::kSuperFlash;

struct Console {
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    raafn::App app;
    ui::InputTracker tracker;

    Console() { app.draw(topCanvas, bottomCanvas, {true, true}); }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        raafn::Redraw r = app.update(tracker.next(held, touching, at));
        app.draw(topCanvas, bottomCanvas, r);
    }
    void frames(int n, std::uint32_t held = 0) {
        for (int i = 0; i < n; ++i) frame(held);
    }

    bool save(const std::string& path, int scale) {
        std::vector<Color> both(kScreenWidth * (2 * kScreenHeight + kHinge),
                                stubn::gfx::hex(0x1A1A1A));
        for (int y = 0; y < kScreenHeight; ++y) {
            for (int x = 0; x < kScreenWidth; ++x) {
                both[y * kScreenWidth + x] = top[y * kScreenWidth + x];
                both[(y + kScreenHeight + kHinge) * kScreenWidth + x] =
                    bottom[y * kScreenWidth + x];
            }
        }
        Canvas c(both.data(), kScreenWidth, 2 * kScreenHeight + kHinge);
        const bool ok = stubn::gfx::writePng(path, c, scale);
        std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
        return ok;
    }
};

/// Film strips of `legend` on the move, time running down: running, backing
/// off, a running jump with a kick, a running punch. The marks on the ground
/// stay where they are, so a sliding foot shows.
bool saveMovement(const std::string& path, int legend, int scale) {
    constexpr int kCellW = 216, kCellH = 132, kColumns = 4, kRows = 14, kStep = 3;
    std::vector<Color> pixels(kCellW * kColumns * kCellH * kRows, stubn::gfx::hex(0xE8DCC8));
    for (int column = 0; column < kColumns; ++column) {
        raafn::Fight fight(raafn::legendArt(legend), 0, raafn::oetziArt, 1);
        // Backing off starts at the right end of the strip; the others run right.
        fight.fighter(0).x = column == 1 ? 210 : 70;
        fight.fighter(1).x = column == 1 ? 248 : 250;
        for (int n = 0; n < kRows * kStep; ++n) {
            raafn::Intent in;
            in.forward = column != 1;
            in.back = column == 1;
            in.jump = column == 2 && n == 7;
            in.kick = column == 2 && n == 13;
            in.punch = column == 3 && n == 13;
            fight.update(in, {});
            if (n % kStep != 0) continue;
            const int row = n / kStep;
            Canvas cell(pixels.data() + (row * kCellH * kColumns + column) * kCellW, kCellW, kCellH,
                        kCellW * kColumns);
            constexpr int kGround = kCellH - 8;
            cell.setOrigin({36, 0});
            cell.hline(36, kGround, kCellW - 1, stubn::gfx::hex(0x5A4434));
            for (int x = 48; x < 36 + kCellW; x += 16)
                cell.vline(x, kGround, (x & 63) == 0 ? 7 : 4, stubn::gfx::hex(0xD83A28));
            raafn::drawFighter(cell, fight.fighter(0), kGround);
        }
    }
    Canvas sheet(pixels.data(), kCellW * kColumns, kCellH * kRows);
    const bool ok = stubn::gfx::writePng(path, sheet, scale);
    std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <output-dir> [scale]\n", argv[0]);
        return 2;
    }
    const std::string dir = argv[1];
    const int scale = argc > 2 ? std::atoi(argv[2]) : 1;
    bool ok = true;

    // Movement strips: a balanced, a small, a slow, a fast, a big legend and one without feet.
    for (int i : {0, 1, 2, 3, 5, 10})
        ok &= saveMovement(dir + "/raafn-move-" + raafn::legend(i).id + ".png", i, scale);

    Console c;
    ok &= c.save(dir + "/raafn-title.png", scale);
    Console story;
    story.frame(ui::kButtonRight);
    story.frame(ui::kButtonA);
    story.frame(0);
    story.frame(ui::kButtonA);
    ok &= story.save(dir + "/raafn-story.png", scale);
    std::vector<Color> landscape(raafn::kWorldWidth * kScreenHeight);
    Canvas backdrop(landscape.data(), raafn::kWorldWidth, kScreenHeight);
    for (int i = 0; i < static_cast<int>(raafn::Stage::Count); ++i) {
        raafn::drawBackdrop(backdrop, static_cast<raafn::Stage>(i));
        ok &= stubn::gfx::writePng(dir + "/raafn-stage-" + std::to_string(i) + ".png", backdrop, 1);
    }
    Console duel;
    duel.frame(ui::kButtonA);
    duel.frame(0);
    ok &= duel.save(dir + "/raafn-select.png", scale);
    duel.frame(ui::kButtonA);  // Ötzi
    duel.frames(20);
    ok &= duel.save(dir + "/raafn-duel.png", scale);
    for (int i = 0; i < 4000 && !duel.app.duel().roundOver; ++i) duel.frame(0);
    duel.frames(30);
    ok &= duel.save(dir + "/raafn-round-over.png", scale);
    c.frame(ui::kButtonDown);
    c.frame(ui::kButtonA);
    c.frame(0);
    c.frame(ui::kButtonA);  // Ötzi
    c.frames(30);
    c.frames(40, ui::kButtonRight);  // walk toward the partner
    ok &= c.save(dir + "/raafn-training.png", scale);
    c.frame(ui::kButtonA);  // punch
    c.frames(5);
    ok &= c.save(dir + "/raafn-punch.png", scale);
    c.frames(40);
    c.frame(ui::kButtonB);  // kick
    c.frames(10);
    ok &= c.save(dir + "/raafn-kick.png", scale);
    c.frames(45);
    c.frame(ui::kButtonUp);
    c.frames(15);
    ok &= c.save(dir + "/raafn-jump.png", scale);
    c.frames(40);
    c.frame(ui::kButtonDown | ui::kButtonB);
    c.frames(9);
    ok &= c.save(dir + "/raafn-low-kick.png", scale);
    c.frames(45);
    for (int i = 0; i < 20 && !c.app.fight().fighter(1).knockedOut(); ++i) {
        c.frame(ui::kButtonB);
        c.frames(44);
    }
    c.frames(40);
    ok &= c.save(dir + "/raafn-ko.png", scale);

    // Specials: Ötzi's icicle and ultimate; Laurin's silk thread.
    Console s;
    s.frame(ui::kButtonDown);
    s.frame(ui::kButtonA);
    s.frame(0);
    s.frame(ui::kButtonA);
    s.frames(40);
    s.frame(ui::kButtonX);
    s.frames(12);
    ok &= s.save(dir + "/raafn-icicle.png", scale);
    s.frames(26);
    ok &= s.save(dir + "/raafn-frozen.png", scale);
    s.frames(200);
    s.frame(ui::kButtonY);
    s.frames(20);
    ok &= s.save(dir + "/raafn-ultimate.png", scale);
    s.frames(kSuperFlashFrames + 8);
    ok &= s.save(dir + "/raafn-blizzard.png", scale);
    Console l;
    l.frame(ui::kButtonDown);
    l.frame(ui::kButtonA);
    l.frame(ui::kButtonRight);
    l.frame(0);
    l.frame(ui::kButtonA);  // Laurin
    l.frames(30);
    l.frames(12, ui::kButtonRight);
    l.frame(ui::kButtonX);
    l.frames(6);
    ok &= l.save(dir + "/raafn-thread.png", scale);

    // The brawl: every arena's setup screen, then fights with 1 to 3 opponents.
    for (int i = 0; i < raafn::kArenaCount; ++i) {
        const std::string id = std::to_string(i);
        Console b;
        b.frame(ui::kButtonLeft);
        b.frame(ui::kButtonA);
        b.frame(0);
        b.frame(ui::kButtonA);  // Ötzi
        b.frame(0);
        for (int k = 0; k < i; ++k) {
            b.frame(ui::kButtonDown);
            b.frame(ui::kButtonRight);
        }
        ok &= b.save(dir + "/raafn-arena-" + id + ".png", scale);
        b.frame(ui::kButtonA);
        b.frames(20);
        ok &= b.save(dir + "/raafn-brawl-start-" + id + ".png", scale);
        b.frames(20, ui::kButtonRight);
        b.frame(ui::kButtonRight | ui::kButtonUp);
        b.frames(12, ui::kButtonRight);
        b.frame(ui::kButtonRight | ui::kButtonB);
        b.frames(6, ui::kButtonRight);
        ok &= b.save(dir + "/raafn-brawl-kick-" + id + ".png", scale);
        for (int k = 0; k < 40; ++k) {
            b.frame(k & 1 ? ui::kButtonA : ui::kButtonB);
            b.frames(17);
        }
        ok &= b.save(dir + "/raafn-brawl-" + id + ".png", scale);
        for (int k = 0; k < 11000 && !b.app.brawl().over(); ++k)
            b.app.update(b.tracker.next(0, false, {}));
        b.app.draw(b.topCanvas, b.bottomCanvas, {true, true});
        ok &= b.save(dir + "/raafn-brawl-over-" + id + ".png", scale);
    }

    // Every other legend: the select grid, the first special and the ultimate.
    for (int i = 2; i < raafn::kLegendCount; ++i) {
        const std::string id = raafn::legend(i).id;
        const raafn::SpecialKind kind = raafn::specialSpec(raafn::legend(i).moves.special).kind;
        Console g;
        g.frame(ui::kButtonDown);
        g.frame(ui::kButtonA);
        g.frame(0);
        for (int k = 0; k < i; ++k) {
            g.frame(ui::kButtonRight);
            g.frame(0);
        }
        if (i == 6) ok &= g.save(dir + "/raafn-roster.png", scale);
        g.frame(ui::kButtonA);
        g.frames(30);
        g.frames(kind == raafn::SpecialKind::Throw ? 30 : 8, ui::kButtonRight);
        g.frame(ui::kButtonX);
        g.frames(kind == raafn::SpecialKind::Drop ? raafn::kDropDelay - 4 : 7);
        ok &= g.save(dir + "/raafn-special-" + id + ".png", scale);
        g.frames(220);
        g.frame(ui::kButtonY);
        g.frames(kSuperFlashFrames + 6);
        ok &= g.save(dir + "/raafn-ultimate-" + id + ".png", scale);
    }
    // Contact sheets use the actual fight renderer, including timed effects.
    for (int i = 0; i < raafn::kLegendCount; ++i) {
        std::vector<Color> sheet(4 * 192 * 2 * 128);
        Canvas page(sheet.data(), 4 * 192, 2 * 128);
        for (int low = 0; low < 2; ++low) {
            raafn::Fight fight(raafn::legendArt(i), 0, raafn::oetziArt, 1);
            fight.fighter(0).x = 75;
            fight.fighter(1).x =
                low && (raafn::specialSpec(raafn::legend(i).moves.lowSpecial).kind ==
                        raafn::SpecialKind::Teleport)
                    ? 86
                    : 165;
            raafn::Intent input;
            input.special = true;
            input.crouch = low;
            fight.update(input, {});
            int t = 0, col = 0;
            for (int age : {1, 5, 9, 12}) {
                while (t < age) {
                    fight.update({}, {});
                    ++t;
                }
                story.topCanvas.clear(stubn::gfx::hex(0x504660));
                raafn::drawFighter(story.topCanvas, fight.fighter(0));
                raafn::drawEffects(story.topCanvas, fight, t);
                for (int y = 0; y < 128; ++y)
                    for (int x = 0; x < 192; ++x)
                        sheet[(low * 128 + y) * 768 + col * 192 + x] =
                            story.top[(y + 64) * 256 + x];
                ++col;
            }
        }
        ok &= stubn::gfx::writePng(dir + "/raafn-moves-" + raafn::legend(i).id + ".png", page, 1);
    }
    return ok ? 0 : 1;
}
