// kortnen-preview: renders Kortnen DS screens to PNG on the desktop by feeding
// scripted input into the same App code that runs on the console.
//
// Usage: kortnen-preview <output-dir> [scale]
//
// Each PNG shows the top screen above the bottom screen with a hinge gap,
// like the real console.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app.hpp"
#include "host/loop_radio.hpp"
#include "wattn_screen.hpp"
#include "stubn/gfx/png.hpp"
#include "stubn/ui/input.hpp"
#include "stubn/ui/theme.hpp"

namespace {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::kScreenHeight;
using stubn::gfx::kScreenWidth;

constexpr int kHinge = 12;

struct Console {
    kortnen::LoopRadio* radio = nullptr;
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    kortnen::App app;
    stubn::ui::InputTracker tracker;

    explicit Console(kortnen::Radio* r = nullptr) : app(r) { app.draw(topCanvas, bottomCanvas, {true, true}); }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        kortnen::Redraw r = app.update(tracker.next(held, touching, at));
        app.draw(topCanvas, bottomCanvas, r);
    }
    void press(std::uint32_t button) {
        frame(button);
        frame(0);
    }
    void tap(stubn::gfx::Point p) {
        frame(0, true, p);
        frame(0, false);
    }

    bool save(const std::string& path, int scale) const {
        std::vector<Color> both(kScreenWidth * (2 * kScreenHeight + kHinge),
                                stubn::ui::tokens::color::ink);
        Canvas out{both.data(), kScreenWidth, 2 * kScreenHeight + kHinge};
        for (int y = 0; y < kScreenHeight; ++y) {
            for (int x = 0; x < kScreenWidth; ++x) {
                out.setPixel(x, y, top[y * kScreenWidth + x]);
                out.setPixel(x, y + kScreenHeight + kHinge, bottom[y * kScreenWidth + x]);
            }
        }
        bool ok = stubn::gfx::writePng(path, out, scale);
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
    const int scale = argc > 2 ? std::atoi(argv[2]) : 2;
    bool ok = true;

    Console c;
    ok &= c.save(dir + "/title-de.png", scale);
    c.press(stubn::ui::kButtonDown);
    c.press(stubn::ui::kButtonDown);
    c.frame(stubn::ui::kButtonA);  // hold A: pressed state, language switches on press
    ok &= c.save(dir + "/title-it-pressed.png", scale);
    c.frame(0);
    c.press(stubn::ui::kButtonA);
    ok &= c.save(dir + "/title-en.png", scale);
    c.press(stubn::ui::kButtonA);
    ok &= c.save(dir + "/title-sts.png", scale);
    c.press(stubn::ui::kButtonA);  // back to German
    c.press(stubn::ui::kButtonDown);
    c.press(stubn::ui::kButtonA);
    c.press(stubn::ui::kButtonDown);
    ok &= c.save(dir + "/settings-trumpf.png", scale);
    c.press(stubn::ui::kButtonDown);
    c.press(stubn::ui::kButtonDown);
    ok &= c.save(dir + "/settings-about.png", scale);
    c.press(stubn::ui::kButtonB);
    // Tap "Wattn spielen" with the stylus.
    auto play = kortnen::TitleScreen::itemRects()[kortnen::TitleScreen::kPlay].center();
    c.frame(0, true, play);
    c.frame(0, false);
    // Play through a match, saving the first occurrence of each game mode.
    using Mode = kortnen::WattnScreen::Mode;
    std::vector<std::pair<Mode, std::string>> wanted = {
        {Mode::Coaching, "wattn-coach"},      {Mode::ChooseSchlag, "wattn-schlag"},
        {Mode::Waiting, "wattn-waiting"},
        {Mode::ChooseTrump, "wattn-trump"},   {Mode::Play, "wattn-play"},
        {Mode::ShowTrick, "wattn-trick"},     {Mode::AnswerRaise, "wattn-raise"},
        {Mode::HandResult, "wattn-hand-result"}, {Mode::MatchResult, "wattn-match-result"},
    };
    std::vector<bool> saved(wanted.size(), false);
    int frames = 0;
    bool pausedShot = false;
    bool flightShot = false, collectShot = false;
    Mode previous = Mode::Waiting;
    while (c.app.screen() == kortnen::ScreenId::Wattn && frames < 100000) {
        Mode m = c.app.wattn().mode();
        for (std::size_t i = 0; i < wanted.size(); ++i) {
            // Wait a few frames into Waiting so a speech bubble is visible.
            if (!saved[i] && wanted[i].first == m &&
                (m != Mode::Waiting || c.app.wattn().game().schlag().has_value())) {
                ok &= c.save(dir + "/" + wanted[i].second + ".png", scale);
                saved[i] = true;
            }
        }
        // Mid-animation frames: a card flying in, a trick sliding away.
        if (!flightShot && previous == Mode::Play && m == Mode::Waiting) {
            for (int i = 0; i < 4; ++i) c.frame(0);
            ok &= c.save(dir + "/wattn-anim-play.png", scale);
            flightShot = true;
        }
        if (!collectShot && m == Mode::ShowTrick && saved[5]) {
            for (int i = 0; i < 12; ++i) c.frame(0);  // let the last card land
            c.frame(stubn::ui::kButtonA);             // skip the pause: trick slides away
            for (int i = 0; i < 5; ++i) c.frame(0);
            ok &= c.save(dir + "/wattn-anim-collect.png", scale);
            collectShot = true;
        }
        previous = m;
        if (m == Mode::Play && !pausedShot) {
            pausedShot = true;
            c.press(stubn::ui::kButtonRight);
            ok &= c.save(dir + "/wattn-play-focus.png", scale);
            c.press(stubn::ui::kButtonStart);
            ok &= c.save(dir + "/wattn-paused.png", scale);
            c.press(stubn::ui::kButtonStart);
            c.press(stubn::ui::kButtonSelect);
            ok &= c.save(dir + "/wattn-help.png", scale);
            c.press(stubn::ui::kButtonSelect);
        }
        c.frame(frames % 6 == 0 ? stubn::ui::kButtonA : 0u);
        ++frames;
    }

    // "Watten lernen": save each lesson step and a moment where a move is required.
    {
        Console t;
        t.tap(kortnen::TitleScreen::itemRects()[kortnen::TitleScreen::kLearn].center());
        std::string lastBody;
        int shot = 0;
        bool requiredShot = false;
        for (int f = 0; f < 20000 && t.app.screen() == kortnen::ScreenId::Wattn; ++f) {
            const auto* msg = t.app.wattn().coach().current();
            if (msg && msg->body != lastBody) {
                lastBody = msg->body;
                char name[64];
                std::snprintf(name, sizeof(name), "/tutorial-%02d.png", ++shot);
                ok &= t.save(dir + name, scale);
            }
            if (!requiredShot && !msg && t.app.wattn().mode() == kortnen::WattnScreen::Mode::Play) {
                for (int i = 0; i < 20; ++i) t.frame(0);
                ok &= t.save(dir + "/tutorial-required.png", scale);
                requiredShot = true;
            }
            t.frame(f % 6 == 0 ? stubn::ui::kButtonA : 0u);
        }
    }

    // Multiplayer lobby: two consoles over a simulated radio.
    kortnen::Air air;
    kortnen::LoopRadio hostRadio(air, 111, 0), guestRadio(air, 222, 1);
    Console host(&hostRadio), guest(&guestRadio);
    using kortnen::MultiplayerScreen;
    host.tap(kortnen::TitleScreen::itemRects()[kortnen::TitleScreen::kMultiplayer].center());
    ok &= host.save(dir + "/mp-menu.png", scale);
    host.tap(MultiplayerScreen::itemRect(0).center());
    ok &= host.save(dir + "/mp-mode.png", scale);
    host.tap(MultiplayerScreen::itemRect(2).center());
    guest.tap(kortnen::TitleScreen::itemRects()[kortnen::TitleScreen::kMultiplayer].center());
    guest.tap(MultiplayerScreen::itemRect(1).center());
    for (int i = 0; i < 40; ++i) {
        host.frame(0);
        guest.frame(0);
    }
    ok &= guest.save(dir + "/mp-scan.png", scale);
    guest.tap(MultiplayerScreen::itemRect(0).center());
    for (int i = 0; i < 10; ++i) {
        host.frame(0);
        guest.frame(0);
    }
    ok &= host.save(dir + "/mp-host-lobby.png", scale);
    ok &= guest.save(dir + "/mp-guest-lobby.png", scale);
    return ok ? 0 : 1;
}
