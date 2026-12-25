#include "app.hpp"

#include <array>
#include <cstdint>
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

namespace {

namespace eve = stubn::ui::tokens::evening;

/// 12x12 icons, '#' = ink.
using IconRows = std::array<std::uint16_t, 12>;
constexpr IconRows iconRows(const char* art) {
    IconRows rows{};
    int row = 0;
    int col = 0;
    for (const char* p = art; *p != '\0'; ++p) {
        if (*p == '/') {
            ++row;
            col = 0;
            continue;
        }
        if (*p == '#') rows[row] = static_cast<std::uint16_t>(rows[row] | (0x8000u >> col));
        ++col;
    }
    return rows;
}

constexpr IconRows kBulb = iconRows(
    "...######.../..########../.##########./.##########./.##########./..########../"
    "...######.../....####..../............/....####..../............/.....##.....");
constexpr IconRows kPower = iconRows(
    ".....##...../..#..##..#../.##..##..##./##...##...##/#....##....#/#..........#/"
    "#..........#/##........##/.##......##./..########../....####..../............");
constexpr IconRows kStar = iconRows(
    ".....##...../.....##...../....####..../############/.##########./..########../"
    "...######.../..###..###../..##....##../.##......##./.#........#./............");
constexpr IconRows kThermo = iconRows(
    ".....##...../....#..#..../....#..#..../....#..#..../....#..#..../....####..../"
    "....####..../...######.../..########../..########../...######.../....####....");
constexpr IconRows kWifi = iconRows(
    "...######.../.##......##./#..######..#/..##....##../.#..####..#./...##..##.../"
    ".....##...../.....##...../............/............/............/............");

gfx::Mask16 mask(const IconRows& rows) {
    return {12, 12, rows.data()};
}

gfx::Mask16 iconFor(Kind k) {
    switch (k) {
        case Kind::Light:
            return mask(kBulb);
        case Kind::Switch:
            return mask(kPower);
        case Kind::Action:
            return mask(kStar);
        case Kind::Sensor:
            break;
    }
    return mask(kThermo);
}

/// The colour of a kind of device.
gfx::Color accentFor(Kind k) {
    switch (k) {
        case Kind::Light:
            return eve::lamp;
        case Kind::Switch:
            return eve::mint;
        case Kind::Action:
            return eve::violet;
        case Kind::Sensor:
            break;
    }
    return eve::sky;
}

void hint(gfx::Canvas& c, int& x, int y, std::string_view badge, std::string_view label) {
    x = ui::drawButtonHint(c, x, y, badge, label, eve::muted, eve::line, eve::text) + 10;
}

}  // namespace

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
    if (s.on && s.brightness >= 0) return std::to_string(s.brightness) + " %";
    std::string out(tr(lang_, s.on ? Text::On : Text::Off));
    // Shelly plugs report their power ("1250.4 W").
    if (!s.value.empty() && !s.unit.empty()) out += " · " + s.value + " " + s.unit;
    return out;
}

void App::draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what) {
    if (what.top) {
        top.clear(eve::night);
        drawHeader(top);
        if (screen_ == Screen::Status || !canShowDevices()) {
            drawWifi(top);
        } else {
            drawDevice(top);
        }
    }
    if (what.bottom) {
        ui::drawDusk(bottom);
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
    c.fillRect({0, 0, 256, 24}, eve::dusk);
    c.hline(8, 23, 66, eve::mint);
    gfx::drawTextIn(c, font(), "Stubn Home", {8, 4, 88, 16}, eve::text, Align::Left);
    std::string wifi;
    gfx::Color dot = eve::muted;
    switch (net_.wifi()) {
        case Network::Wifi::Off:
            wifi = tr(lang_, Text::WifiOff);
            break;
        case Network::Wifi::Connecting:
            wifi = tr(lang_, Text::WifiConnecting);
            dot = eve::lamp;
            break;
        case Network::Wifi::Connected:
            wifi = net_.address();
            dot = eve::mint;
            break;
        case Network::Wifi::Failed:
            wifi = tr(lang_, Text::WifiFailed);
            dot = eve::alert;
            break;
    }
    wifi = fit(wifi, 128);
    const int w = gfx::measureText(font(), wifi) + 28;
    const Rect chip{248 - w, 4, w, 16};
    c.fillRoundRect(chip, 8, eve::night);
    c.drawMask(mask(kWifi), chip.x + 6, chip.y + 4, dot);
    gfx::drawTextIn(c, font(), wifi, {chip.x + 20, chip.y, w - 24, 16}, eve::text, Align::Left);
}

void App::drawWifi(gfx::Canvas& c) const {
    const Network::Wifi wifi = net_.wifi();
    Text state = Text::WifiOff;
    gfx::Color accent = eve::muted;
    if (wifi == Network::Wifi::Connecting) state = Text::WifiConnecting, accent = eve::lamp;
    if (wifi == Network::Wifi::Connected) state = Text::WifiConnected, accent = eve::mint;
    if (wifi == Network::Wifi::Failed) state = Text::WifiFailed, accent = eve::alert;

    // Big Wi-Fi sign in a coloured circle.
    c.fillRoundRect({8, 30, 44, 44}, 22, accent);
    c.drawMask(mask(kWifi), 18, 44, eve::night, 2);
    const std::string_view title = tr(lang_, state);
    if (gfx::measureText(font(), title, 2) <= 188) {
        gfx::drawTextIn(c, font(), title, {62, 32, 188, 24}, eve::text, Align::Left, 2);
    } else {
        const std::string wrapped = gfx::wrapText(font(), title, 188);
        gfx::drawText(c, font(), wrapped, 62, gfx::countLines(wrapped) > 1 ? 32 : 38, eve::text);
    }
    std::string detail = wifi == Network::Wifi::Connected ? net_.address() : std::string();
    if (!config_.wifiSsid.empty()) {
        detail = detail.empty() ? config_.wifiSsid : config_.wifiSsid + " · " + detail;
    }
    if (!detail.empty()) {
        gfx::drawTextIn(c, font(), fit(detail, 188), {62, 58, 188, 14}, eve::muted, Align::Left);
    }
    if (wifi == Network::Wifi::Failed) {
        const std::string_view advice = wifiAdvice(lang_, net_.wifiProblem());
        if (!advice.empty()) {
            const std::string text = gfx::wrapText(font(), advice, 224);
            const int h = gfx::countLines(text) * 12 + 14;
            c.fillRoundRect({8, 86, 240, h}, 8, eve::raised);
            c.fillRect({8, 92, 3, h - 12}, eve::alert);
            gfx::drawText(c, font(), text, 18, 93, eve::text);
        }
    }
    int x = 8;
    hint(c, x, 176, "A", tr(lang_, Text::Retry));
    if (canShowDevices()) hint(c, x, 176, "B", tr(lang_, Text::Devices));
}

void App::drawDevice(gfx::Canvas& c) const {
    const int d = focus_;
    const Device& dev = house_->device(d);
    const DeviceState& s = house_->state(d);
    const gfx::Color accent = accentFor(dev.kind);
    const bool on =
        (dev.kind == Kind::Switch || dev.kind == Kind::Light) && s.on && s.status == Status::Ok;
    const bool lit = on || dev.kind == Kind::Sensor || dev.kind == Kind::Action;

    // A compact device badge with a live state ring.
    c.fillRoundRect({6, 28, 48, 48}, 16, lit ? accent : eve::line);
    c.fillRoundRect({7, 29, 46, 46}, 15, eve::night);
    c.fillRoundRect({8, 30, 44, 44}, 14, lit ? accent : eve::raised);
    c.drawMask(iconFor(dev.kind), 18, 40, lit ? eve::night : eve::muted, 2);

    const std::string name = house_->displayName(d);
    const int scale = gfx::measureText(font(), name, 2) <= 188 ? 2 : 1;
    gfx::drawTextIn(c, font(), fit(name, 188, scale), {62, 32, 188, 24}, eve::text, Align::Left,
                    scale);
    std::string sub(tr(lang_, kindText(dev.kind)));
    if (!dev.room.empty()) sub = dev.room + " · " + sub;
    gfx::drawTextIn(c, font(), fit(sub, 188), {62, 58, 188, 14}, eve::muted, Align::Left);

    // The state, large, on a card.
    const Rect card{8, 84, 240, 64};
    c.fillRoundRect(card, 10, eve::line);
    c.fillRoundRect(card.inset(1), 9, eve::raised);
    // A small sunset beside short readings. Lights follow their actual level.
    if (!isTrouble(s.status) && gfx::measureText(font(), stateText(d), 3) < 122) {
        const int sun = dev.kind == Kind::Light && on ? 112 - s.brightness * 18 / 100 : 96;
        c.fillCircle({193, sun}, 21, lit ? accent : eve::line);
        for (int i = 0; i < 3; ++i) c.hline(191, sun + 11 + i * 4, 25, eve::raised);
        for (int i = 0; i < 22; ++i) {
            c.hline(176 - i, 108 + i, 2 * i + 1, eve::line);
            c.hline(176 + i / 2, 108 + i, i / 2 + 1, eve::violet);
            c.hline(214 - i, 108 + i, 2 * i + 1, eve::night);
        }
        c.hline(154, 130, 82, eve::raised);
        c.hline(173, 98, 5, eve::muted);
        c.vline(175, 96, 5, eve::muted);
    }
    if (isTrouble(s.status)) {
        // No state to show: the card explains why.
        const std::string why = gfx::wrapText(font(), statusText(lang_, s.status), card.w - 32);
        gfx::drawText(c, font(), why, card.x + 16, card.y + 32 - gfx::countLines(why) * 6,
                      eve::alert);
    } else {
        const std::string state = stateText(d);
        const int big = gfx::measureText(font(), state, 3) <= card.w - 32 ? 3 : 2;
        const gfx::Color stateColor = on || dev.kind == Kind::Sensor ? accent : eve::text;
        gfx::drawTextIn(c, font(), fit(state, card.w - 32, big),
                        {card.x + 16, card.y + 8, card.w - 32, 36}, stateColor, Align::Left, big);
        if (dev.kind == Kind::Light) {
            const Rect bar{card.x + 16, card.y + 48, card.w - 32, 6};
            c.fillRoundRect(bar, 3, eve::line);
            if (on && s.brightness > 0) {
                c.fillRoundRect({bar.x, bar.y, 6 + (bar.w - 6) * s.brightness / 100, bar.h}, 3,
                                eve::lamp);
            }
        }
    }

    int y = 154;
    if (s.busy) {
        gfx::drawTextIn(c, font(), tr(lang_, Text::Sending), {8, y, 240, 14}, eve::muted,
                        Align::Left);
    } else {
        const std::string where =
            dev.backend == Backend::Shelly ? "Shelly " + dev.host : std::string(dev.entity);
        gfx::drawTextIn(c, font(), fit(where, 240), {8, y, 240, 14}, eve::muted, Align::Left);
    }

    int x = 8;
    if (dev.kind != Kind::Sensor) {
        hint(c, x, 176, "A", tr(lang_, dev.kind == Kind::Action ? Text::Run : Text::HintSwitch));
    }
    if (dev.kind == Kind::Light) {
        hint(c, x, 176, "Y", "-");
        hint(c, x, 176, "X", "+");
    }
    if (pages() > 1) hint(c, x, 176, "R", tr(lang_, Text::Page));
}

void App::drawTile(gfx::Canvas& c, int slot, int d) const {
    const Rect t = tile(slot);
    const Device& dev = house_->device(d);
    const DeviceState& s = house_->state(d);
    const gfx::Color accent = accentFor(dev.kind);
    const bool on =
        (dev.kind == Kind::Switch || dev.kind == Kind::Light) && s.on && s.status == Status::Ok;
    const gfx::Color face = on ? gfx::mix(eve::night, accent, 44) : eve::raised;
    const gfx::Color ink = eve::text;
    const gfx::Color soft = on ? accent : eve::muted;

    if (d == focus_) {
        c.fillRoundRect(t, 10, eve::mint);
        c.fillRoundRect(t.inset(2), 8, face);
    } else {
        c.fillRoundRect(t.inset(1), 9, eve::line);
        c.fillRoundRect(t.inset(2), 8, face);
    }
    c.drawMask(iconFor(dev.kind), t.x + 8, t.y + 7, accent);
    gfx::drawTextIn(c, font(), fit(house_->displayName(d), t.w - 32),
                    {t.x + 24, t.y + 6, t.w - 32, 14}, ink, Align::Left);

    const bool light = dev.kind == Kind::Light;
    const int stateWidth = light ? t.w - 68 : t.w - 16;
    gfx::Color stateColor = dev.kind == Kind::Sensor ? eve::sky : soft;
    if (dev.kind == Kind::Action) stateColor = eve::violet;
    if (isTrouble(s.status)) stateColor = eve::alert;
    gfx::drawTextIn(c, font(), fit(stateText(d), stateWidth), {t.x + 8, t.y + 26, stateWidth, 18},
                    stateColor, Align::Left);
    if (s.busy) c.fillRoundRect({t.x + t.w - 12, t.y + 8, 5, 5}, 2, eve::lamp);
    if (light) {
        const gfx::Color btn = on ? gfx::mix(accent, eve::night, 165) : eve::line;
        for (const Rect& b : {dimDown(slot), dimUp(slot)}) {
            c.fillRoundRect(b.inset(1), 8, btn);
        }
        gfx::drawTextIn(c, font(), "-", dimDown(slot), ink);
        gfx::drawTextIn(c, font(), "+", dimUp(slot), ink);
    }
}

void App::drawDevicesBottom(gfx::Canvas& c) const {
    ui::drawPill(c, menuButton(), tr(lang_, Text::Menu), ui::PillVariant::Secondary, {});
    if (pages() > 1) {
        ui::drawPill(c, prevPage(), "<",
                     page() > 0 ? ui::PillVariant::Secondary : ui::PillVariant::Quiet, {});
        ui::drawPill(c, nextPage(), ">",
                     page() + 1 < pages() ? ui::PillVariant::Secondary : ui::PillVariant::Quiet,
                     {});
        // One dot per page.
        const int n = pages();
        const int w = n * 12 - 4;
        const int x0 = 164 - w / 2;
        for (int p = 0; p < n; ++p) {
            c.fillRoundRect({x0 + p * 12, 13, 8, 8}, 4, p == page() ? eve::mint : eve::line);
        }
    }
    const int first = page() * kTilesPerPage;
    for (int slot = 0; slot < kTilesPerPage && first + slot < house_->count(); ++slot) {
        drawTile(c, slot, first + slot);
    }
}

void App::drawStatusBottom(gfx::Canvas& c) const {
    // What home.cfg says, on a card as tall as its text.
    struct Line {
        std::string text;
        gfx::Color color;
    };
    std::vector<Line> lines;
    auto add = [&](std::string_view text, gfx::Color col) {
        lines.push_back({gfx::wrapText(font(), text, 224), col});
    };
    if (!hasConfig_) {
        add(tr(lang_, Text::NoConfig), eve::alert);
        add(tr(lang_, Text::ConfigHelp), eve::text);
    } else if (!config_.issues.empty()) {
        add(tr(lang_, Text::ConfigProblems), eve::alert);
        int shown = 0;
        for (const ConfigIssue& issue : config_.issues) {
            if (++shown > 7) break;
            add(std::string(tr(lang_, Text::Line)) + " " + std::to_string(issue.line) + ": " +
                    std::string(configProblemText(lang_, issue.problem)),
                eve::text);
        }
    } else {
        add(tr(lang_, Text::ConfigOk), eve::mint);
    }
    if (hasConfig_ && config_.devices.empty()) add(tr(lang_, Text::NoDevices), eve::alert);
    if (hasConfig_ && !config_.devices.empty()) {
        add(std::string(tr(lang_, Text::Devices)) + ": " + std::to_string(config_.devices.size()),
            eve::muted);
    }
    int h = 12;
    for (const Line& l : lines) h += gfx::countLines(l.text) * 12 + 4;
    const Rect card{6, 6, 244, h < 138 ? h : 138};
    c.fillRoundRect(card, 10, eve::raised);
    c.setClip(card);
    int y = card.y + 8;
    for (const Line& l : lines) {
        gfx::drawText(c, font(), l.text, card.x + 10, y, l.color);
        y += gfx::countLines(l.text) * 12 + 4;
    }
    c.resetClip();

    const Text labels[kStatusButtons] = {Text::Retry, Text::Menu, Text::Devices};
    for (int i = 0; i < kStatusButtons; ++i) {
        if (i == 2 && !canShowDevices()) continue;
        ui::drawPill(c, statusButton(i), tr(lang_, labels[i]),
                     i == 0 ? ui::PillVariant::Primary : ui::PillVariant::Secondary,
                     {statusFocus_ == i, false});
    }
}

void App::drawMenuBottom(gfx::Canvas& c) const {
    gfx::drawTextIn(c, font(), tr(lang_, Text::Menu), {0, 6, 256, 20}, eve::muted);
    const std::string language = std::string(tr(lang_, Text::LanguageLabel)) + ": " +
                                 std::string(tr(lang_, Text::LanguageName));
    const std::string labels[kMenuItems] = {std::string(tr(lang_, Text::Back)),
                                            std::string(tr(lang_, Text::RefreshAll)),
                                            std::string(tr(lang_, Text::Connection)), language};
    for (int i = 0; i < kMenuItems; ++i) {
        ui::drawPill(c, menuItem(i), labels[i],
                     i == 0 ? ui::PillVariant::Primary : ui::PillVariant::Secondary,
                     {menuFocus_ == i, false});
    }
}

}  // namespace home
