// raffn-preview: renders Raffn DS screens to PNG by feeding scripted input
// into the same App code that runs on the console.
//
// Usage: raffn-preview <output-dir> [scale]

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app.hpp"
#include "stubn/gfx/png.hpp"
#include "stubn/ui/input.hpp"

namespace {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::kScreenHeight;
using stubn::gfx::kScreenWidth;
namespace ui = stubn::ui;

constexpr int kHinge = 12;

struct Console {
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    raffn::App app;
    ui::InputTracker tracker;

    Console() { app.draw(topCanvas, bottomCanvas, {true, true}); }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        raffn::Redraw r = app.update(tracker.next(held, touching, at));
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

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <output-dir> [scale]\n", argv[0]);
        return 2;
    }
    const std::string dir = argv[1];
    const int scale = argc > 2 ? std::atoi(argv[2]) : 1;
    bool ok = true;

    Console c;
    ok &= c.save(dir + "/raffn-title.png", scale);
    c.frame(ui::kButtonA);
    c.frames(30);
    c.frames(40, ui::kButtonRight);  // walk toward the partner
    ok &= c.save(dir + "/raffn-training.png", scale);
    c.frame(ui::kButtonA);  // punch
    c.frames(5);
    ok &= c.save(dir + "/raffn-punch.png", scale);
    c.frames(40);
    c.frame(ui::kButtonB);  // kick
    c.frames(8);
    ok &= c.save(dir + "/raffn-kick.png", scale);
    for (int i = 0; i < 20 && !c.app.fight().fighter(1).knockedOut(); ++i) {
        c.frame(ui::kButtonB);
        c.frames(30);
    }
    c.frames(40);
    ok &= c.save(dir + "/raffn-ko.png", scale);
    return ok ? 0 : 1;
}
