// home-preview: renders Stubn Home screens to PNG by feeding scripted input
// into the same App code that runs on the console, against a simulated home.
//
// Usage: home-preview <output-dir> [scale]

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "app.hpp"
#include "host/demo_home.hpp"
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
    home::FakeNetwork net;
    home::DemoHome demo;
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    std::unique_ptr<home::App> app;
    ui::InputTracker tracker;

    explicit Console(const char* config = home::kDemoConfig) {
        demo.install(net);
        app = std::make_unique<home::App>(net);
        if (config != nullptr) app->loadConfig(config);
        app->draw(topCanvas, bottomCanvas, {true, true});
    }

    void frame(std::uint32_t held, bool touching = false, stubn::gfx::Point at = {}) {
        const home::Redraw r = app->update(tracker.next(held, touching, at));
        app->draw(topCanvas, bottomCanvas, r);
    }
    void frames(int n, std::uint32_t held = 0) {
        for (int i = 0; i < n; ++i) frame(held);
    }
    void press(std::uint32_t b) {
        frame(b);
        frame(0);
    }
    void tap(stubn::gfx::Point p) {
        frame(0, true, p);
        frame(0, false, p);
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

    // Wi-Fi comes up, every device has answered: the tiles.
    Console c;
    c.frames(600);
    ok &= c.save(dir + "/home-devices.png", scale);
    // The sensor in focus, then a light dimmed with +.
    c.press(ui::kButtonDown);
    ok &= c.save(dir + "/home-sensor.png", scale);
    c.press(ui::kButtonUp);
    c.tap(home::App::dimDown(0).center());
    c.frames(60);
    ok &= c.save(dir + "/home-light.png", scale);
    // Second page and an unavailable device.
    c.press(ui::kButtonR);
    c.frames(30);
    c.press(ui::kButtonRight);
    ok &= c.save(dir + "/home-page2.png", scale);
    // Menu.
    c.tap(home::App::menuButton().center());
    ok &= c.save(dir + "/home-menu.png", scale);

    // Wi-Fi problems.
    Console wpa;
    wpa.net.wifiState = home::Network::Wifi::Failed;
    wpa.net.problem = home::Network::WifiProblem::NeedsDsi;
    wpa.frames(2);
    ok &= wpa.save(dir + "/home-wifi-dsi.png", scale);

    // No home.cfg on the card.
    Console none(nullptr);
    none.net.wifiState = home::Network::Wifi::Connecting;
    none.frames(2);
    ok &= none.save(dir + "/home-no-config.png", scale);

    // Mistakes in home.cfg.
    Console bad(
        "[wifi]\nssid = Stube\ncolour = blue\n\n[homeassistant]\nurl = "
        "https://ha.local\n\n[device]\nname = Lampe\n");
    bad.frames(2);
    ok &= bad.save(dir + "/home-config-problems.png", scale);
    return ok ? 0 : 1;
}
