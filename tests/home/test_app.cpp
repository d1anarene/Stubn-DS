// Stubn Home app: screens, buttons and touch against a simulated home, and
// the translated strings.

#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "app.hpp"
#include "host/demo_home.hpp"
#include "strings.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "stubn/storage/file.hpp"
#include "test.hpp"

using namespace home;
namespace ui = stubn::ui;

namespace {

struct Harness {
    FakeNetwork net;
    DemoHome demo;
    std::unique_ptr<App> app;
    ui::InputTracker tracker;
    std::vector<gfx::Color> top = std::vector<gfx::Color>(256 * 192);
    std::vector<gfx::Color> bottom = std::vector<gfx::Color>(256 * 192);
    gfx::Canvas topCanvas{top.data(), 256, 192};
    gfx::Canvas bottomCanvas{bottom.data(), 256, 192};

    explicit Harness(const char* config = kDemoConfig, std::string dir = {}) {
        demo.install(net);
        app = std::make_unique<App>(net, std::move(dir));
        if (config != nullptr) app->loadConfig(config);
        app->draw(topCanvas, bottomCanvas, {true, true});
    }

    void frame(std::uint32_t held = 0, bool touching = false, gfx::Point at = {}) {
        const Redraw r = app->update(tracker.next(held, touching, at));
        app->draw(topCanvas, bottomCanvas, r);
    }
    void press(std::uint32_t button) {
        frame(button);
        frame();
    }
    void tap(gfx::Rect r) {
        frame(0, true, r.center());
        frame(0, false, r.center());
    }
    void frames(int n) {
        for (int i = 0; i < n; ++i) frame();
    }
    /// Index of a device by its configured name.
    int find(const std::string& name) const {
        for (int i = 0; i < app->house()->count(); ++i) {
            if (app->house()->device(i).name == name) return i;
        }
        return -1;
    }
    const DeviceState& state(const std::string& name) const {
        return app->house()->state(find(name));
    }
};

}  // namespace

TEST(connects_with_the_config_and_opens_the_devices) {
    Harness h;
    CHECK_EQ(h.net.connects, 1);
    CHECK_EQ(h.net.ssid, std::string("Stube"));
    CHECK(h.app->screen() == App::Screen::Status);
    h.frame();
    CHECK(h.app->screen() == App::Screen::Devices);
    h.frames(600);
    CHECK(h.state("Stubenlicht").status == Status::Ok);
    CHECK(h.state("Stubenlicht").on);
    CHECK_EQ(h.state("Stubenlicht").brightness, 70);
    CHECK(h.state("Stall").status == Status::Unavailable);
    CHECK_EQ(h.app->pages(), 2);
}

TEST(waits_on_the_status_screen_while_wifi_is_down) {
    Harness h;
    h.net.wifiState = Network::Wifi::Failed;
    h.net.problem = Network::WifiProblem::NotFound;
    h.frames(30);
    CHECK(h.app->screen() == App::Screen::Status);
    CHECK(h.net.requests.empty());
    // Retry by touch, then Wi-Fi comes up: the devices open by themselves.
    h.tap(App::statusButton(0));
    CHECK_EQ(h.net.connects, 2);
    h.net.wifiState = Network::Wifi::Connected;
    h.frame();
    CHECK(h.app->screen() == App::Screen::Devices);
}

TEST(config_problems_keep_the_status_screen_open) {
    Harness h(
        "[wifi]\nssid = Stube\nfarbe = blau\n\n[homeassistant]\nurl = "
        "http://192.168.1.10:8123\ntoken = demo\n\n[device]\nentity = light.stube\n");
    h.frames(5);
    CHECK(h.app->screen() == App::Screen::Status);
    CHECK_EQ(h.app->config().issues.size(), 1u);
    // The devices are still reachable, by button and by touch.
    h.press(ui::kButtonB);
    CHECK(h.app->screen() == App::Screen::Devices);
    h.press(ui::kButtonSelect);
    CHECK(h.app->screen() == App::Screen::Status);
    h.tap(App::statusButton(2));
    CHECK(h.app->screen() == App::Screen::Devices);
}

TEST(no_config_uses_the_console_wifi_and_explains) {
    const std::string dir = std::filesystem::temp_directory_path() / "stubn-home-empty";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    Harness h(nullptr, dir);
    CHECK(!h.app->hasConfig());
    CHECK_EQ(h.net.connects, 1);
    CHECK(h.net.ssid.empty());
    h.frames(5);
    CHECK(h.app->screen() == App::Screen::Status);
    // Without devices the Devices button does nothing.
    h.press(ui::kButtonRight);
    h.press(ui::kButtonRight);
    h.press(ui::kButtonA);
    CHECK(h.app->screen() == App::Screen::Menu);
}

TEST(reads_home_cfg_from_the_data_folder) {
    const std::string dir = std::filesystem::temp_directory_path() / "stubn-home-cfg";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const std::string cfg = kDemoConfig;
    stubn::storage::writeFile(
        dir + "/home.cfg",
        std::span(reinterpret_cast<const std::uint8_t*>(cfg.data()), cfg.size()));
    Harness h(nullptr, dir);
    CHECK(h.app->hasConfig());
    CHECK_EQ(h.app->config().devices.size(), 8u);
}

TEST(buttons_switch_and_dim) {
    Harness h;
    h.frames(600);
    // Focus starts on the Stubenlicht (on): A turns it off.
    CHECK_EQ(h.app->focus(), 0);
    h.press(ui::kButtonA);
    h.frames(120);
    CHECK_EQ(h.demo.entities["light.stube"].state, std::string("off"));
    CHECK(!h.state("Stubenlicht").on);
    // X turns it on again a little brighter than nothing.
    h.press(ui::kButtonX);
    h.frames(120);
    CHECK_EQ(h.demo.entities["light.stube"].state, std::string("on"));
    // Down to the sensor: A does nothing.
    h.press(ui::kButtonDown);
    CHECK_EQ(h.app->focus(), 2);
    const std::size_t before = h.net.requests.size();
    h.press(ui::kButtonA);
    h.frames(2);
    bool sent = false;
    for (std::size_t i = before; i < h.net.requests.size(); ++i) {
        sent = sent || h.net.requests[i].rfind("POST", 0) == 0;
    }
    CHECK(!sent);
    // Right: the Kachelofen switch.
    h.press(ui::kButtonRight);
    h.press(ui::kButtonA);
    h.frames(120);
    CHECK_EQ(h.demo.entities["switch.kachelofen"].state, std::string("off"));
    // Down twice: the Shelly plug.
    h.press(ui::kButtonDown);
    CHECK(h.app->house()->device(h.app->focus()).backend == Backend::Shelly);
    h.press(ui::kButtonA);
    h.frames(120);
    CHECK(!h.demo.plugOn);
}

TEST(touch_switches_dims_and_pages) {
    Harness h;
    h.frames(600);
    // The Herrgottswinkel tile (slot 1): tap turns it on.
    h.tap(App::tile(1).inset(10, 4).translated(-30, 0));
    CHECK_EQ(h.app->focus(), 1);
    h.frames(120);
    CHECK_EQ(h.demo.entities["light.winkel"].state, std::string("on"));
    // The Stubenlicht's minus button: 70% -> 60%.
    h.tap(App::dimDown(0));
    h.frames(120);
    CHECK_EQ(h.app->focus(), 0);
    CHECK_EQ(h.state("Stubenlicht").brightness, 60);
    CHECK_EQ(h.demo.entities["light.stube"].state, std::string("on"));
    // The scene tile runs the scene.
    h.tap(App::tile(4));
    h.frames(120);
    CHECK_EQ(h.demo.sceneRuns, 1);
    // Next page, and back.
    h.tap(App::nextPage());
    CHECK_EQ(h.app->page(), 1);
    CHECK_EQ(h.app->focus(), 6);
    h.tap(App::prevPage());
    CHECK_EQ(h.app->page(), 0);
    // Buttons page too.
    h.press(ui::kButtonR);
    CHECK_EQ(h.app->page(), 1);
    h.press(ui::kButtonL);
    CHECK_EQ(h.app->page(), 0);
}

TEST(menu_by_buttons_and_touch) {
    const std::string dir = std::filesystem::temp_directory_path() / "stubn-home-menu";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    {
        Harness h(kDemoConfig, dir);
        h.frames(10);
        h.press(ui::kButtonStart);
        CHECK(h.app->screen() == App::Screen::Menu);
        h.press(ui::kButtonB);
        CHECK(h.app->screen() == App::Screen::Devices);
        h.tap(App::menuButton());
        CHECK(h.app->screen() == App::Screen::Menu);
        // Language, by touch: saved.
        h.tap(App::menuItem(3));
        CHECK(h.app->language() == Language::Italian);
        // Connection opens the status screen.
        h.press(ui::kButtonUp);
        h.press(ui::kButtonA);
        CHECK(h.app->screen() == App::Screen::Status);
        // Refresh all goes back to the devices.
        h.tap(App::statusButton(1));
        h.tap(App::menuItem(1));
        CHECK(h.app->screen() == App::Screen::Devices);
    }
    Harness again(kDemoConfig, dir);
    CHECK(again.app->language() == Language::Italian);
}

TEST(strings_have_glyphs_and_fit) {
    const auto& font = gfx::fonts::stubnSans();
    auto glyphs = [&](std::string_view s) {
        for (std::size_t pos = 0; pos < s.size();) {
            const char32_t cp = gfx::decodeUtf8(s, pos);
            CHECK(cp == U' ' || cp == U'\n' || font.find(cp) != nullptr);
        }
    };
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            const std::string_view s = tr(lang, static_cast<Text>(t));
            CHECK(!s.empty());
            glyphs(s);
        }
        for (int p = 1; p <= static_cast<int>(Network::WifiProblem::CannotConnect); ++p) {
            const std::string_view s = wifiAdvice(lang, static_cast<Network::WifiProblem>(p));
            CHECK(!s.empty());
            glyphs(s);
            // Fits the advice box on the top screen.
            CHECK(gfx::countLines(gfx::wrapText(font, s, 232)) <= 5);
        }
        for (int p = 1; p < static_cast<int>(ConfigProblem::Count); ++p) {
            const std::string_view s = configProblemText(lang, static_cast<ConfigProblem>(p));
            CHECK(!s.empty());
            glyphs(s);
            const std::string line = std::string(tr(lang, Text::Line)) + " 999: " + std::string(s);
            CHECK(gfx::measureText(font, line) <= 240);
        }
        for (int s = static_cast<int>(Status::Unavailable); s <= static_cast<int>(Status::Failed);
             ++s) {
            const std::string_view text = statusText(lang, static_cast<Status>(s));
            CHECK(!text.empty());
            glyphs(text);
            CHECK(gfx::measureText(font, text) <= 240);
        }
        CHECK(gfx::measureText(font, tr(lang, Text::Menu)) <= App::menuButton().w - 8);
        for (Text t : {Text::Retry, Text::Menu, Text::Devices}) {
            CHECK(gfx::measureText(font, tr(lang, t)) <= App::statusButton(0).w - 8);
        }
        const std::string language = std::string(tr(lang, Text::LanguageLabel)) + ": " +
                                     std::string(tr(lang, Text::LanguageName));
        CHECK(gfx::measureText(font, language) <= App::menuItem(0).w - 8);
        for (Text t : {Text::Back, Text::RefreshAll, Text::Connection}) {
            CHECK(gfx::measureText(font, tr(lang, t)) <= App::menuItem(0).w - 8);
        }
        CHECK(gfx::measureText(font, std::string(tr(lang, Text::Page)) + " 5/5") <= 108);
        const std::string help = gfx::wrapText(font, tr(lang, Text::ConfigHelp), 240);
        CHECK(gfx::countLines(help) <= 6);
    }
}

TEST(touch_targets_are_big_enough) {
    for (int s = 0; s < App::kTilesPerPage; ++s) {
        CHECK(App::dimDown(s).h >= 24 && App::dimDown(s).w >= 24);
        CHECK(App::dimUp(s).h >= 24 && App::dimUp(s).w >= 24);
        CHECK(App::tile(s).bottom() <= 192);
    }
    CHECK(App::menuButton().h >= 24);
    CHECK(App::prevPage().h >= 24);
    CHECK(App::statusButton(App::kStatusButtons - 1).right() <= 256);
    CHECK(App::menuItem(App::kMenuItems - 1).bottom() <= 192);
}

TEST_MAIN()
