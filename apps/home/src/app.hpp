#pragma once

// Stubn Home: switch lights, run scenes and read sensors from the DS. The
// top screen shows the Wi-Fi state and the chosen device in large type; the
// bottom screen holds the device tiles, the menu or the connection check.
// Platform independent: the DS entry point and the desktop preview drive it
// with a real or a simulated Network.

#include <memory>
#include <string>
#include <string_view>

#include "config.hpp"
#include "house.hpp"
#include "network.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace home {

namespace gfx = stubn::gfx;

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

class App {
public:
    enum class Screen { Status, Devices, Menu };

    /// `dataDir`: folder with home.cfg and settings.dat (empty: nothing is
    /// read or saved, e.g. in tests; use loadConfig()).
    App(Network& net, std::string dataDir = {});

    /// Uses `text` as home.cfg and connects to Wi-Fi.
    void loadConfig(std::string_view text);

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    Screen screen() const { return screen_; }
    Language language() const { return lang_; }
    bool hasConfig() const { return hasConfig_; }
    const Config& config() const { return config_; }
    int focus() const { return focus_; }
    int page() const { return focus_ / kTilesPerPage; }
    int pages() const;
    const House* house() const { return house_.get(); }

    // Bottom-screen layout, for touch and tests.
    static constexpr int kTilesPerPage = 6;
    static gfx::Rect menuButton() { return {4, 3, 64, 26}; }
    static gfx::Rect prevPage() { return {76, 3, 32, 26}; }
    static gfx::Rect nextPage() { return {220, 3, 32, 26}; }
    /// Tile `slot` (0..5) of the current page.
    static gfx::Rect tile(int slot) {
        return {4 + (slot & 1) * 126, 34 + (slot >> 1) * 52, 122, 48};
    }
    static gfx::Rect dimDown(int slot) {
        const gfx::Rect t = tile(slot);
        return {t.x + t.w - 56, t.y + 21, 26, 25};
    }
    static gfx::Rect dimUp(int slot) {
        const gfx::Rect t = tile(slot);
        return {t.x + t.w - 28, t.y + 21, 26, 25};
    }
    /// Status screen: retry Wi-Fi, menu, devices.
    static gfx::Rect statusButton(int i) { return {4 + i * 84, 152, 80, 34}; }
    static constexpr int kStatusButtons = 3;
    /// Menu: back, refresh all, connection, language.
    static gfx::Rect menuItem(int i) { return {28, 34 + i * 38, 200, 32}; }
    static constexpr int kMenuItems = 4;

    /// Brightness step of X/Y and the +/- buttons.
    static constexpr int kDimStep = 10;

private:
    Redraw updateStatus(const stubn::ui::InputFrame& in);
    Redraw updateDevices(const stubn::ui::InputFrame& in);
    Redraw updateMenu(const stubn::ui::InputFrame& in);
    void open(Screen s);
    void chooseStatus(int i);
    void chooseMenu(int i);
    void moveFocus(int to);
    bool canShowDevices() const { return house_ && house_->count() > 0; }

    void drawHeader(gfx::Canvas& c) const;
    void drawDevice(gfx::Canvas& c) const;
    void drawWifi(gfx::Canvas& c) const;
    void drawStatusBottom(gfx::Canvas& c) const;
    void drawDevicesBottom(gfx::Canvas& c) const;
    void drawMenuBottom(gfx::Canvas& c) const;
    void drawTile(gfx::Canvas& c, int slot, int device) const;
    /// What a device shows as its state ("Ein 60%", "21.5 °C", ...).
    std::string stateText(int device) const;

    void saveSettings() const;

    Network& net_;
    std::string dataDir_;
    Language lang_ = Language::German;
    Screen screen_ = Screen::Status;
    Screen beforeMenu_ = Screen::Status;
    Config config_;
    bool hasConfig_ = false;
    std::unique_ptr<House> house_;  ///< Null without devices.
    int focus_ = 0;
    int statusFocus_ = 0;
    int menuFocus_ = 0;
    Network::Wifi lastWifi_ = Network::Wifi::Off;
    bool shownDevices_ = false;  ///< Switched to the tiles once Wi-Fi came up.
};

}  // namespace home
