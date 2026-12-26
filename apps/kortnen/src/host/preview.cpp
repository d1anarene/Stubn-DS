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
#include "art.hpp"
#include "themes.hpp"
#include "host/loop_radio.hpp"
#include "stubn/gfx/png.hpp"
#include "stubn/theme/theme.hpp"
#include "stubn/ui/input.hpp"
#include "stubn/ui/theme.hpp"
#include "wattn_screen.hpp"

namespace {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::kScreenHeight;
using stubn::gfx::kScreenWidth;
using Mode = kortnen::WattnScreen::Mode;

constexpr int kHinge = 12;

struct Console {
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    kortnen::App app;
    stubn::ui::InputTracker tracker;

    explicit Console(kortnen::App::Services s = {}) : app(std::move(s)) { app.draw(topCanvas, bottomCanvas, {true, true}); }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        kortnen::Redraw r = app.update(tracker.next(held, touching, at));
        app.draw(topCanvas, bottomCanvas, r);
    }
    void settle() {
        for (int i = 0; i < 10; ++i) frame(0);
    }
    void press(std::uint32_t button) {
        frame(button);
        frame(0);
    }
    void tap(stubn::gfx::Point p) {
        frame(0, true, p);
        frame(0, false);
        settle();
    }
    void wattnMenu() {
        settle();
        tap(kortnen::TitleScreen::itemRects()[kortnen::TitleScreen::kWattn].center());
    }

    bool save(const std::string& path, int scale) {
        app.draw(topCanvas, bottomCanvas, {true, true});
        std::vector<Color> both(kScreenWidth * (2 * kScreenHeight + kHinge), stubn::ui::tokens::color::ink);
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

/// Every card of every deck theme at hand and table size, plus the backs.
bool deckSheets(const std::string& dir) {
    namespace art = kortnen::art;
    constexpr int kGap = 4;
    constexpr int kCols = 9;
    const int w = kGap + kCols * (art::kHandCardW + kGap);
    const int h = kGap + 4 * (art::kHandCardH + kGap) + 4 * (art::kTableCardH + kGap) + art::kHandCardH + kGap;
    bool ok = true;
    for (int d = 0; d < kortnen::themes::deckCount(); ++d) {
        std::vector<Color> px(static_cast<std::size_t>(w * h));
        Canvas canvas{px.data(), w, h};
        stubn::theme::drawTable(canvas, kortnen::themes::table(0));
        const auto& deck = kortnen::themes::deck(d);
        int y = kGap;
        for (int size = 0; size < 2; ++size) {
            const int cw = size == 0 ? art::kHandCardW : art::kTableCardW;
            const int ch = size == 0 ? art::kHandCardH : art::kTableCardH;
            for (int suit = 0; suit < 4; ++suit, y += ch + kGap) {
                for (int rank = 1; rank <= 8; ++rank) {
                    deck.draw(canvas, {suit, rank}, {kGap + (rank - 1) * (cw + kGap), y, cw, ch});
                }
                if (suit == 1) deck.draw(canvas, {1, 0}, {kGap + 8 * (cw + kGap), y, cw, ch});
            }
        }
        for (int b = 0; b < kortnen::themes::backCount(); ++b) {
            kortnen::themes::back(b).draw(canvas, {kGap + b * (art::kHandCardW + kGap), y, art::kHandCardW, art::kHandCardH});
        }
        for (int s = 0; s < 4; ++s) deck.drawSuit(canvas, s, w - 4 * 26 + s * 26, y + 4, 2);
        // Native 1:1 (as on the console) and 4x nearest-neighbour for review.
        for (const int s : {1, 4}) {
            const std::string path = dir + "/deck-" + std::to_string(d) + (s == 1 ? "" : "-4x") + ".png";
            const bool written = stubn::gfx::writePng(path, canvas, s);
            std::printf("%s %s\n", written ? "wrote" : "FAILED", path.c_str());
            ok &= written;
        }
    }
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <output-dir> [scale]\n", argv[0]);
        return 2;
    }
    const std::string dir = argv[1];
    const int scale = argc > 2 ? std::atoi(argv[2]) : 2;
    bool ok = deckSheets(dir);

    // Menus.
    {
        Console c;
        c.settle();
        ok &= c.save(dir + "/title-de.png", scale);
        c.wattnMenu();
        ok &= c.save(dir + "/wattn-menu.png", scale);
        c.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kNew].center());
        ok &= c.save(dir + "/setup-start.png", scale);
        c.press(stubn::ui::kButtonDown);  // wraps to "Name"
        c.press(stubn::ui::kButtonDown);
        ok &= c.save(dir + "/setup-difficulty.png", scale);
        c.press(stubn::ui::kButtonUp);
        c.press(stubn::ui::kButtonA);  // name entry
        c.settle();
        ok &= c.save(dir + "/name-entry.png", scale);
        c.press(stubn::ui::kButtonStart);
        c.settle();
        for (int i = 0; i < 14; ++i) c.press(stubn::ui::kButtonDown);  // "Darstellung & Ton"
        for (int i = 0; i < 3; ++i) c.press(stubn::ui::kButtonUp);  // "Guater vom Weli"
        c.press(stubn::ui::kButtonRight);
        ok &= c.save(dir + "/setup-weli-guater.png", scale);
        for (int i = 0; i < 3; ++i) c.press(stubn::ui::kButtonDown);
        c.press(stubn::ui::kButtonA);
        c.settle();
        ok &= c.save(dir + "/appearance.png", scale);
    }

    // A match: save the first occurrence of each game mode.
    {
        Console c;
        c.wattnMenu();
        c.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kNew].center());
        c.press(stubn::ui::kButtonA);
        c.settle();
        std::vector<std::pair<Mode, std::string>> wanted = {
            {Mode::Coaching, "wattn-coach"},          {Mode::ChooseSchlag, "wattn-schlag"},
            {Mode::Waiting, "wattn-waiting"},         {Mode::ChooseTrump, "wattn-trump"},
            {Mode::Play, "wattn-play"},               {Mode::ShowTrick, "wattn-trick"},
            {Mode::AnswerRaise, "wattn-raise"},       {Mode::HandResult, "wattn-hand-result"},
            {Mode::MatchResult, "wattn-match-result"}, {Mode::Reveal, "wattn-reveal"},
            {Mode::AnswerRequest, "wattn-request"},
        };
        std::vector<bool> saved(wanted.size(), false);
        bool extras = false;
        bool openTrick[2] = {false, false};  // lying with them, with us
        for (int f = 0; f < 400000 && c.app.screen() == kortnen::ScreenId::Wattn; ++f) {
            const Mode m = c.app.wattn().mode();
            for (std::size_t i = 0; i < wanted.size(); ++i) {
                if (!saved[i] && wanted[i].first == m &&
                    (m != Mode::Waiting || c.app.wattn().game().schlag().has_value()) &&
                    (m != Mode::ShowTrick || c.app.wattn().game().lastTrick().count == 4)) {
                    if (m == Mode::ShowTrick)
                        for (int k = 0; k < 14; ++k) c.frame(0);  // let the last card land
                    ok &= c.save(dir + "/" + wanted[i].second + ".png", scale);
                    saved[i] = true;
                }
            }
            const auto& w = c.app.wattn();
            if (m == Mode::Play && w.firstTrickOpen() && w.game().trick().count > 0) {
                const bool ours = kortnen::wattn::teamOf(w.handTricks()[0].winner) == 0;
                if (!openTrick[ours]) {
                    openTrick[ours] = true;
                    ok &= c.save(dir + (ours ? "/wattn-first-trick-us.png" : "/wattn-first-trick-them.png"), scale);
                }
            }
            if (m == Mode::Play && !extras) {
                extras = true;
                c.press(stubn::ui::kButtonRight);
                ok &= c.save(dir + "/wattn-play-focus.png", scale);
                c.press(stubn::ui::kButtonStart);
                ok &= c.save(dir + "/wattn-paused.png", scale);
                c.press(stubn::ui::kButtonStart);
                c.press(stubn::ui::kButtonSelect);
                ok &= c.save(dir + "/wattn-help.png", scale);
                c.press(stubn::ui::kButtonSelect);
            }
            if (m == Mode::MatchResult) break;
            c.frame(f % 6 == 0 ? stubn::ui::kButtonA : 0u);
        }
    }

    // "Watten lernen": each lesson step and a moment where a move is required.
    {
        Console t;
        t.wattnMenu();
        t.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kLearn].center());
        std::string lastBody;
        int shot = 0;
        bool requiredShot = false;
        for (int f = 0; f < 40000 && t.app.wattn().mode() != Mode::MatchResult; ++f) {
            const auto* msg = t.app.wattn().coach().current();
            if (msg && t.app.wattn().mode() == Mode::Coaching && msg->body != lastBody) {
                lastBody = msg->body;
                char name[64];
                std::snprintf(name, sizeof(name), "/tutorial-%02d.png", ++shot);
                ok &= t.save(dir + name, scale);
            }
            if (!requiredShot && !msg && t.app.wattn().mode() == Mode::Play) {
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
    kortnen::App::Services hs, gs;
    hs.radio = &hostRadio;
    gs.radio = &guestRadio;
    Console host(hs), guest(gs);
    using kortnen::MultiplayerScreen;
    host.wattnMenu();
    host.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kMultiplayer].center());
    ok &= host.save(dir + "/mp-menu.png", scale);
    host.tap(MultiplayerScreen::itemRect(0).center());
    ok &= host.save(dir + "/mp-mode.png", scale);
    host.tap(MultiplayerScreen::itemRect(2).center());
    guest.wattnMenu();
    guest.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kMultiplayer].center());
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

    // A networked match to the end: the guest's verdict on the result.
    {
        kortnen::Air air2;
        kortnen::LoopRadio hr(air2, 333, 0), gr(air2, 444, 1);
        kortnen::App::Services h2, g2;
        h2.radio = &hr;
        g2.radio = &gr;
        Console h(h2), g(g2);
        h.wattnMenu();
        h.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kMultiplayer].center());
        h.tap(MultiplayerScreen::itemRect(0).center());
        h.tap(MultiplayerScreen::itemRect(0).center());  // two as partners
        g.wattnMenu();
        g.tap(kortnen::WattnMenuScreen::itemRects()[kortnen::WattnMenuScreen::kMultiplayer].center());
        g.tap(MultiplayerScreen::itemRect(1).center());
        for (int i = 0; i < 40; ++i) {
            h.frame(0);
            g.frame(0);
        }
        g.tap(MultiplayerScreen::itemRect(0).center());
        for (int i = 0; i < 60; ++i) {
            h.frame(0);
            g.frame(0);
        }
        h.tap(MultiplayerScreen::itemRect(0).center());  // start
        if (h.app.screen() != kortnen::ScreenId::Wattn) {
            std::fprintf(stderr, "networked match did not start\n");
            return 1;
        }
        auto done = [](Console& c) {
            return c.app.screen() == kortnen::ScreenId::Wattn && c.app.wattn().mode() == Mode::MatchResult;
        };
        for (int f = 0; f < 800000 && !(done(h) && done(g)); ++f) {
            h.frame(!done(h) && f % 8 == 0 ? stubn::ui::kButtonA : 0u);
            g.frame(!done(g) && f % 8 == 4 ? stubn::ui::kButtonA : 0u);
        }
        for (int i = 0; i < 60; ++i) {
            h.frame(0);
            g.frame(0);
        }
        ok &= g.save(dir + "/mp-guest-result.png", scale);
    }
    return ok ? 0 : 1;
}
