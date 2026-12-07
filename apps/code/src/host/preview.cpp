// code-preview: renders Stubn Code screens to PNG by feeding scripted input
// into the same App code that runs on the console.
//
// Usage: code-preview <output-dir> [scale]

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app.hpp"
#include "examples.hpp"
#include "help.hpp"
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
    scode::App app;
    ui::InputTracker tracker;

    Console() { app.draw(topCanvas, bottomCanvas, {true, true}); }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        scode::Redraw r = app.update(tracker.next(held, touching, at));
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

    // Editor with the first example; then each example running.
    Console c;
    c.frames(2);
    ok &= c.save(dir + "/code-editor.png", scale);
    const char* names[] = {"hello", "table", "colors", "mountains", "stars", "steer"};
    for (int i = 0; i < scode::kExamples; ++i) {
        Console e;
        e.frame(ui::kButtonSelect);
        e.frame(0);
        if (i == 0) ok &= e.save(dir + "/code-menu.png", scale);
        for (int k = 0; k < i / 2; ++k) e.frame(ui::kButtonDown), e.frame(0);
        if (i % 2 == 1) e.frame(ui::kButtonRight), e.frame(0);
        e.frame(ui::kButtonA);
        e.frame(0);
        e.frame(ui::kButtonStart);
        e.frames(i == 5 ? 10 : 120);
        if (i == 5) e.frames(40, ui::kButtonRight), e.frames(30, ui::kButtonUp);
        ok &= e.save(dir + "/code-run-" + names[i] + ".png", scale);
    }
    // Help chapters.
    Console help;
    help.frame(0, true, scode::App::helpButton().center());
    help.frame(0, false, scode::App::helpButton().center());
    ok &= help.save(dir + "/code-help.png", scale);
    for (int p = 1; p < scode::kHelpPages; ++p) {
        help.frame(ui::kButtonR);
        help.frame(0);
        ok &= help.save(dir + "/code-help-" + std::to_string(p + 1) + ".png", scale);
    }
    // A typo: the editor marks the line.
    Console t;
    t.app.buffer().setText("x = 1\nprnt x\n");
    t.frame(ui::kButtonStart);
    t.frame(0);
    ok &= t.save(dir + "/code-error.png", scale);
    return ok ? 0 : 1;
}
