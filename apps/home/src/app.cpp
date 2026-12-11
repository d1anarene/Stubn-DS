#include "app.hpp"

#include <span>
#include <utility>
#include <vector>

#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "stubn/storage/file.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace home {

namespace {

namespace ui = stubn::ui;
namespace color = stubn::ui::tokens::color;
using gfx::Align;
using gfx::Rect;

constexpr std::uint32_t kAnyMove =
    ui::kButtonLeft | ui::kButtonRight | ui::kButtonUp | ui::kButtonDown;

const gfx::Font& font() {
    return gfx::fonts::stubnSans();
}

/// `text` shortened with "…" so it is at most `maxWidth` pixels wide.
std::string fit(std::string_view text, int maxWidth, int scale = 1) {
    if (gfx::measureText(font(), text, scale) <= maxWidth) return std::string(text);
    const int room = maxWidth - gfx::measureText(font(), "…", scale);
    std::string out;
    for (std::size_t pos = 0; pos < text.size();) {
        const std::size_t start = pos;
        gfx::decodeUtf8(text, pos);
        const std::string next = out + std::string(text.substr(start, pos - start));
        if (gfx::measureText(font(), next, scale) > room) break;
        out = next;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out + "…";
}

Text kindText(Kind k) {
    switch (k) {
        case Kind::Switch:
            return Text::KindSwitch;
        case Kind::Light:
            return Text::KindLight;
        case Kind::Action:
            return Text::KindAction;
        case Kind::Sensor:
            break;
    }
    return Text::KindSensor;
}

bool isTrouble(Status s) {
    return s != Status::Unknown && s != Status::Ok;
}

}  // namespace

App::App(Network& net, std::string dataDir) : net_(net), dataDir_(std::move(dataDir)) {
    if (dataDir_.empty()) return;
    const std::vector<std::uint8_t> s = stubn::storage::readFile(dataDir_ + "/settings.dat");
    if (s.size() == 7 && s[0] == 'S' && s[1] == 'H' && s[2] == 'M' && s[3] == 1 &&
        stubn::storage::checksum16(std::span(s).subspan(0, 5)) ==
            static_cast<std::uint16_t>(s[5] | (s[6] << 8)) &&
        s[4] < static_cast<std::uint8_t>(Language::Count)) {
        lang_ = static_cast<Language>(s[4]);
    }
    const std::vector<std::uint8_t> cfg = stubn::storage::readFile(dataDir_ + "/home.cfg");
    if (!cfg.empty()) {
        loadConfig(std::string_view(reinterpret_cast<const char*>(cfg.data()), cfg.size()));
    } else {
        // No home.cfg: still try the console's own Wi-Fi settings, so the
        // status screen can tell whether Wi-Fi itself works.
        net_.connect({}, {});
    }
}

void App::loadConfig(std::string_view text) {
    config_ = parseConfig(text);
    hasConfig_ = true;
    house_.reset();
    if (!config_.devices.empty()) house_ = std::make_unique<House>(config_, net_);
    focus_ = 0;
    shownDevices_ = false;
    screen_ = Screen::Status;
    net_.connect(config_.wifiSsid, config_.wifiPassword);
}

int App::pages() const {
    if (!house_ || house_->count() == 0) return 1;
    return (house_->count() + kTilesPerPage - 1) / kTilesPerPage;
}

void App::saveSettings() const {
    if (dataDir_.empty()) return;
    std::vector<std::uint8_t> out{'S', 'H', 'M', 1, static_cast<std::uint8_t>(lang_)};
    const std::uint16_t sum = stubn::storage::checksum16(out);
    out.push_back(static_cast<std::uint8_t>(sum));
    out.push_back(static_cast<std::uint8_t>(sum >> 8));
    stubn::storage::writeFile(dataDir_ + "/settings.dat", out);
}

// --- update -----------------------------------------------------------------

Redraw App::update(const ui::InputFrame& in) {
    Redraw r;
    net_.update();
    const Network::Wifi wifi = net_.wifi();
    if (wifi != lastWifi_) {
        lastWifi_ = wifi;
        r = {true, true};
        // The first time Wi-Fi comes up with a clean home.cfg, go straight
        // to the devices: that is what the app is for.
        if (wifi == Network::Wifi::Connected && !shownDevices_ && screen_ == Screen::Status &&
            canShowDevices() && config_.issues.empty()) {
            shownDevices_ = true;
            open(Screen::Devices);
        }
    }
    if (house_ && wifi == Network::Wifi::Connected && house_->update()) r = {true, true};

    Redraw input;
    switch (screen_) {
        case Screen::Status:
            input = updateStatus(in);
            break;
        case Screen::Devices:
            input = updateDevices(in);
            break;
        case Screen::Menu:
            input = updateMenu(in);
            break;
    }
    r.top = r.top || input.top;
    r.bottom = r.bottom || input.bottom;
    return r;
}

void App::open(Screen s) {
    if (s == Screen::Menu && screen_ != Screen::Menu) {
        beforeMenu_ = screen_;
        menuFocus_ = 0;
    }
    if (s == Screen::Devices) shownDevices_ = true;
    if (s == Screen::Status) statusFocus_ = 0;
    screen_ = s;
}

void App::chooseStatus(int i) {
    if (i == 0) {
        net_.connect(config_.wifiSsid, config_.wifiPassword);
    } else if (i == 1) {
        open(Screen::Menu);
    } else if (canShowDevices()) {
        open(Screen::Devices);
    }
}

Redraw App::updateStatus(const ui::InputFrame& in) {
    const int last = canShowDevices() ? 2 : 1;
    if (in.isRepeated(ui::kButtonLeft) && statusFocus_ > 0) {
        --statusFocus_;
        return {false, true};
    }
    if (in.isRepeated(ui::kButtonRight) && statusFocus_ < last) {
        ++statusFocus_;
        return {false, true};
    }
    if (in.isPressed(ui::kButtonA)) {
        chooseStatus(statusFocus_);
        return {true, true};
    }
    if (in.isPressed(ui::kButtonB) && canShowDevices()) {
        open(Screen::Devices);
        return {true, true};
    }
    if (in.isPressed(ui::kButtonStart)) {
        open(Screen::Menu);
        return {true, true};
    }
    if (in.touchPressed) {
        for (int i = 0; i <= last; ++i) {
            if (statusButton(i).contains(in.touch)) {
                statusFocus_ = i;
                chooseStatus(i);
                return {true, true};
            }
        }
    }
    return {};
}

void App::moveFocus(int to) {
    const int n = house_->count();
    focus_ = to < 0 ? 0 : (to >= n ? n - 1 : to);
}

Redraw App::updateDevices(const ui::InputFrame& in) {
    if (in.isPressed(ui::kButtonStart)) {
        open(Screen::Menu);
        return {true, true};
    }
    if (in.isPressed(ui::kButtonSelect)) {
        open(Screen::Status);
        return {true, true};
    }
    if (!house_) return {};
    const int before = focus_;
    if (in.isRepeated(kAnyMove)) {
        // Two columns: left/right step by one, up/down by a row.
        int to = focus_;
        if (in.isRepeated(ui::kButtonLeft)) to -= 1;
        if (in.isRepeated(ui::kButtonRight)) to += 1;
        if (in.isRepeated(ui::kButtonUp)) to -= 2;
        if (in.isRepeated(ui::kButtonDown)) to += 2;
        moveFocus(to);
    }
    if (in.isRepeated(ui::kButtonL)) moveFocus((page() - 1) * kTilesPerPage);
    if (in.isRepeated(ui::kButtonR) && page() + 1 < pages()) {
        moveFocus((page() + 1) * kTilesPerPage);
    }
    if (focus_ != before) return {true, true};

    if (in.isPressed(ui::kButtonA) && house_->activate(focus_)) return {true, true};
    if (in.isRepeated(ui::kButtonX) && house_->dim(focus_, kDimStep)) return {true, true};
    if (in.isRepeated(ui::kButtonY) && house_->dim(focus_, -kDimStep)) return {true, true};

    if (!in.touchPressed) return {};
    if (menuButton().contains(in.touch)) {
        open(Screen::Menu);
        return {true, true};
    }
    if (prevPage().contains(in.touch) && page() > 0) {
        moveFocus((page() - 1) * kTilesPerPage);
        return {true, true};
    }
    if (nextPage().contains(in.touch) && page() + 1 < pages()) {
        moveFocus((page() + 1) * kTilesPerPage);
        return {true, true};
    }
    const int first = page() * kTilesPerPage;
    for (int slot = 0; slot < kTilesPerPage && first + slot < house_->count(); ++slot) {
        const int d = first + slot;
        if (!tile(slot).contains(in.touch)) continue;
        focus_ = d;
        if (house_->device(d).kind == Kind::Light && dimDown(slot).contains(in.touch)) {
            house_->dim(d, -kDimStep);
        } else if (house_->device(d).kind == Kind::Light && dimUp(slot).contains(in.touch)) {
            house_->dim(d, kDimStep);
        } else {
            house_->activate(d);  // Sensors do nothing but get the focus.
        }
        return {true, true};
    }
    return {};
}

void App::chooseMenu(int i) {
    switch (i) {
        case 0:
            open(beforeMenu_ == Screen::Devices && canShowDevices() ? Screen::Devices
                                                                    : Screen::Status);
            break;
        case 1:
            if (house_) house_->refreshAll();
            open(canShowDevices() ? Screen::Devices : Screen::Status);
            break;
        case 2:
            open(Screen::Status);
            break;
        default:
            lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                          static_cast<int>(Language::Count));
            saveSettings();
            break;
    }
}

Redraw App::updateMenu(const ui::InputFrame& in) {
    if (in.isRepeated(ui::kButtonUp) && menuFocus_ > 0) {
        --menuFocus_;
        return {false, true};
    }
    if (in.isRepeated(ui::kButtonDown) && menuFocus_ + 1 < kMenuItems) {
        ++menuFocus_;
        return {false, true};
    }
    if (in.isPressed(ui::kButtonA)) {
        chooseMenu(menuFocus_);
        return {true, true};
    }
    if (in.isPressed(ui::kButtonB | ui::kButtonStart)) {
        chooseMenu(0);
        return {true, true};
    }
    if (in.touchPressed) {
        for (int i = 0; i < kMenuItems; ++i) {
            if (menuItem(i).contains(in.touch)) {
                menuFocus_ = i;
                chooseMenu(i);
                return {true, true};
            }
        }
    }
    return {};
}

// --- drawing ----------------------------------------------------------------

std::string App::stateText(int d) const {
    const Device& dev = house_->device(d);
    const DeviceState& s = house_->state(d);
    if (dev.kind == Kind::Action) return std::string(tr(lang_, Text::Run));
    if (s.status == Status::Unknown) return std::string(tr(lang_, Text::Asking));
    if (isTrouble(s.status)) return "-";
    if (dev.kind == Kind::Sensor) {
        if (s.value == "on") return std::string(tr(lang_, Text::On));
        if (s.value == "off") return std::string(tr(lang_, Text::Off));
        if (s.unit.empty()) return s.value;
        return s.value + (s.unit == "%" ? "" : " ") + s.unit;
    }
    std::string out(tr(lang_, s.on ? Text::On : Text::Off));
    if (s.on && s.brightness >= 0) out += " " + std::to_string(s.brightness) + "%";
    // Shelly plugs report their power ("1250.4 W").
    if (!s.value.empty() && !s.unit.empty()) out += " · " + s.value + " " + s.unit;
    return out;
}

void App::draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what) {
    if (what.top) {
        top.clear(color::paper);
        drawHeader(top);
        if (screen_ == Screen::Status || !canShowDevices()) {
            drawWifi(top);
        } else {
            drawDevice(top);
        }
    }
    if (what.bottom) {
        switch (screen_) {
            case Screen::Status:
                drawStatusBottom(bottom);
                break;
            case Screen::Devices:
                drawDevicesBottom(bottom);
                break;
            case Screen::Menu:
                drawMenuBottom(bottom);
                break;
        }
    }
}

void App::drawHeader(gfx::Canvas& c) const {
    c.fillRect({0, 0, 256, 20}, color::woodDark);
    c.hline(0, 20, 256, color::woodDeep);
    gfx::drawTextIn(c, font(), "Stubn Home", {6, 0, 120, 20}, color::white, Align::Left);
    std::string wifi;
    gfx::Color dot = color::inkSoft;
    switch (net_.wifi()) {
        case Network::Wifi::Off:
            wifi = tr(lang_, Text::WifiOff);
            break;
        case Network::Wifi::Connecting:
            wifi = tr(lang_, Text::WifiConnecting);
            dot = color::brass;
            break;
        case Network::Wifi::Connected:
            wifi = net_.address();
            dot = color::feltLight;
            break;
        case Network::Wifi::Failed:
            wifi = tr(lang_, Text::WifiFailed);
            dot = color::red;
            break;
    }
    wifi = fit(wifi, 116);
    const int w = gfx::measureText(font(), wifi);
    gfx::drawTextIn(c, font(), wifi, {130, 0, 120, 20}, color::white, Align::Right);
    c.fillRoundRect({250 - w - 12, 6, 8, 8}, 3, dot);
}

void App::drawWifi(gfx::Canvas& c) const {
    const Network::Wifi wifi = net_.wifi();
    Text state = Text::WifiOff;
    if (wifi == Network::Wifi::Connecting) state = Text::WifiConnecting;
    if (wifi == Network::Wifi::Connected) state = Text::WifiConnected;
    if (wifi == Network::Wifi::Failed) state = Text::WifiFailed;
    std::string title(tr(lang_, state));
    const int scale = gfx::measureText(font(), title, 2) <= 240 ? 2 : 1;
    gfx::drawTextIn(c, font(), title, {8, 30, 240, 26}, color::ink, Align::Left, scale);
    int y = 62;
    if (wifi == Network::Wifi::Connected) {
        gfx::drawTextIn(c, font(), net_.address(), {8, y, 240, 14}, color::inkSoft, Align::Left);
        y += 18;
    }
    if (!config_.wifiSsid.empty()) {
        gfx::drawTextIn(c, font(), fit("WLAN: " + config_.wifiSsid, 240), {8, y, 240, 14},
                        color::inkSoft, Align::Left);
        y += 18;
    }
    if (wifi == Network::Wifi::Failed) {
        const std::string_view advice = wifiAdvice(lang_, net_.wifiProblem());
        if (!advice.empty()) {
            const std::string wrapped = gfx::wrapText(font(), advice, 232);
            const int h = gfx::countLines(wrapped) * 12 + 10;
            c.fillRoundRect({6, y, 244, h}, 4, color::paperShade);
            gfx::drawText(c, font(), wrapped, 12, y + 5, color::ink);
        }
    }
    // What the buttons do.
    const int hy = 176;
    int x = ui::drawButtonHint(c, 6, hy, "A", tr(lang_, Text::Retry), color::inkSoft, color::ink,
                               color::white);
    if (canShowDevices()) {
        ui::drawButtonHint(c, x + 10, hy, "B", tr(lang_, Text::Devices), color::inkSoft, color::ink,
                           color::white);
    }
}

void App::drawDevice(gfx::Canvas& c) const {
    const int d = focus_;
    const Device& dev = house_->device(d);
    const DeviceState& s = house_->state(d);
    const std::string name = house_->displayName(d);
    const int scale = gfx::measureText(font(), name, 2) <= 240 ? 2 : 1;
    gfx::drawTextIn(c, font(), fit(name, 240, scale), {8, 28, 240, 24}, color::ink, Align::Left,
                    scale);
    std::string sub(tr(lang_, kindText(dev.kind)));
    if (!dev.room.empty()) sub = dev.room + " · " + sub;
    gfx::drawTextIn(c, font(), fit(sub, 240), {8, 54, 240, 14}, color::inkSoft, Align::Left);

    // The state, large.
    const std::string state = stateText(d);
    const bool on =
        dev.kind != Kind::Sensor && dev.kind != Kind::Action && s.on && s.status == Status::Ok;
    const Rect box{8, 74, 240, 44};
    c.fillRoundRect(box, 6, on ? color::brass : color::paperShade);
    const int big = gfx::measureText(font(), state, 3) <= box.w - 16 ? 3 : 2;
    gfx::drawTextIn(c, font(), fit(state, box.w - 16, big), box, color::ink, Align::Center, big);

    int y = 124;
    if (dev.kind == Kind::Light && s.on && s.brightness >= 0) {
        const Rect bar{8, y, 240, 10};
        c.fillRoundRect(bar, 3, color::paperShade);
        c.fillRoundRect({bar.x, bar.y, 8 + (bar.w - 8) * s.brightness / 100, bar.h}, 3,
                        color::brassDark);
        y += 14;
    }
    if (s.busy) {
        gfx::drawTextIn(c, font(), tr(lang_, Text::Sending), {8, y, 240, 14}, color::inkSoft,
                        Align::Left);
        y += 14;
    }
    if (isTrouble(s.status)) {
        gfx::drawTextIn(c, font(), fit(statusText(lang_, s.status), 240), {8, y, 240, 14},
                        color::red, Align::Left);
        y += 14;
    }
    const std::string where =
        dev.backend == Backend::Shelly ? "Shelly " + dev.host : std::string(dev.entity);
    gfx::drawTextIn(c, font(), fit(where, 240), {8, 160, 240, 12}, color::inkSoft, Align::Left);

    // Button hints for this device.
    const int hy = 176;
    int x = 6;
    if (dev.kind != Kind::Sensor) {
        x = ui::drawButtonHint(c, x, hy, "A",
                               tr(lang_, dev.kind == Kind::Action ? Text::Run : Text::HintSwitch),
                               color::inkSoft, color::ink, color::white);
        x += 8;
    }
    if (dev.kind == Kind::Light) {
        x = ui::drawButtonHint(c, x, hy, "X", "+", color::inkSoft, color::ink, color::white);
        x = ui::drawButtonHint(c, x + 4, hy, "Y", "-", color::inkSoft, color::ink, color::white);
        x += 8;
    }
    if (pages() > 1) {
        ui::drawButtonHint(c, x, hy, "R", tr(lang_, Text::Page), color::inkSoft, color::ink,
                           color::white);
    }
}

void App::drawTile(gfx::Canvas& c, int slot, int d) const {
    const Rect t = tile(slot);
    const Device& dev = house_->device(d);
    const DeviceState& s = house_->state(d);
    const bool focused = d == focus_;
    const bool on =
        (dev.kind == Kind::Switch || dev.kind == Kind::Light) && s.on && s.status == Status::Ok;
    gfx::Color fill = color::paper;
    if (on) fill = color::brass;
    if (dev.kind == Kind::Sensor) fill = color::paperShade;
    if (dev.kind == Kind::Action) fill = color::woodLight;
    if (focused) c.fillRoundRect(t, 6, color::white);
    c.fillRoundRect(t.inset(2), 5, color::woodDeep);
    c.fillRoundRect(t.inset(3), 4, fill);

    gfx::drawTextIn(c, font(), fit(house_->displayName(d), t.w - 14),
                    {t.x + 7, t.y + 4, t.w - 14, 14}, color::ink, Align::Left);
    const bool light = dev.kind == Kind::Light;
    const int stateWidth = light ? t.w - 66 : t.w - 14;
    gfx::Color stateColor = isTrouble(s.status) ? color::redDark : color::inkSoft;
    if (on) stateColor = color::ink;
    gfx::drawTextIn(c, font(), fit(stateText(d), stateWidth), {t.x + 7, t.y + 24, stateWidth, 20},
                    stateColor, Align::Left);
    if (s.busy) c.fillRoundRect({t.x + t.w - 11, t.y + 6, 5, 5}, 2, color::red);
    if (light) {
        ui::drawButton(c, dimDown(slot), "-", ui::ButtonVariant::Secondary, {});
        ui::drawButton(c, dimUp(slot), "+", ui::ButtonVariant::Secondary, {});
    }
}

void App::drawDevicesBottom(gfx::Canvas& c) const {
    c.clear(color::wood);
    ui::drawButton(c, menuButton(), tr(lang_, Text::Menu), ui::ButtonVariant::Secondary, {});
    if (pages() > 1) {
        ui::drawButton(c, prevPage(), "<", ui::ButtonVariant::Secondary, {});
        ui::drawButton(c, nextPage(), ">", ui::ButtonVariant::Secondary, {});
        const std::string label = std::string(tr(lang_, Text::Page)) + " " +
                                  std::to_string(page() + 1) + "/" + std::to_string(pages());
        gfx::drawTextIn(c, font(), label, {108, 3, 112, 24}, color::white);
    }
    const int first = page() * kTilesPerPage;
    for (int slot = 0; slot < kTilesPerPage && first + slot < house_->count(); ++slot) {
        drawTile(c, slot, first + slot);
    }
}

void App::drawStatusBottom(gfx::Canvas& c) const {
    c.clear(color::paper);
    int y = 8;
    auto line = [&](std::string_view text, gfx::Color col) {
        const std::string wrapped = gfx::wrapText(font(), text, 240);
        gfx::drawText(c, font(), wrapped, 8, y, col);
        y += gfx::countLines(wrapped) * 12 + 2;
    };
    if (!hasConfig_) {
        line(tr(lang_, Text::NoConfig), color::red);
        y += 4;
        line(tr(lang_, Text::ConfigHelp), color::ink);
    } else if (!config_.issues.empty()) {
        line(tr(lang_, Text::ConfigProblems), color::red);
        int shown = 0;
        for (const ConfigIssue& issue : config_.issues) {
            if (++shown > 8) break;
            line(std::string(tr(lang_, Text::Line)) + " " + std::to_string(issue.line) + ": " +
                     std::string(configProblemText(lang_, issue.problem)),
                 color::ink);
        }
    } else {
        line(tr(lang_, Text::ConfigOk), color::ink);
    }
    if (hasConfig_ && config_.devices.empty()) line(tr(lang_, Text::NoDevices), color::red);
    if (hasConfig_ && !config_.devices.empty()) {
        line(std::string(tr(lang_, Text::Devices)) + ": " + std::to_string(config_.devices.size()),
             color::inkSoft);
    }

    const Text labels[kStatusButtons] = {Text::Retry, Text::Menu, Text::Devices};
    for (int i = 0; i < kStatusButtons; ++i) {
        if (i == 2 && !canShowDevices()) continue;
        ui::drawButton(c, statusButton(i), tr(lang_, labels[i]),
                       i == 0 ? ui::ButtonVariant::Primary : ui::ButtonVariant::Secondary,
                       {statusFocus_ == i, false});
    }
}

void App::drawMenuBottom(gfx::Canvas& c) const {
    c.clear(color::wood);
    gfx::drawTextIn(c, font(), tr(lang_, Text::Menu), {0, 6, 256, 20}, color::white);
    const std::string language = std::string(tr(lang_, Text::LanguageLabel)) + ": " +
                                 std::string(tr(lang_, Text::LanguageName));
    const std::string labels[kMenuItems] = {std::string(tr(lang_, Text::Back)),
                                            std::string(tr(lang_, Text::RefreshAll)),
                                            std::string(tr(lang_, Text::Connection)), language};
    for (int i = 0; i < kMenuItems; ++i) {
        ui::drawButton(c, menuItem(i), labels[i],
                       i == 0 ? ui::ButtonVariant::Primary : ui::ButtonVariant::Secondary,
                       {menuFocus_ == i, false});
    }
}

}  // namespace home
