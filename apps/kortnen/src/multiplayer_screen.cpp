#include "multiplayer_screen.hpp"

#include <string>

#include "art.hpp"
#include "sound.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace kortnen {

namespace {
wattn::net::SessionSeed freshSeed(stubn::crypto::Entropy& entropy, std::uint32_t token) {
    entropy.mix(token);
    wattn::net::SessionSeed s{};
    entropy.draw(s);
    return s;
}
}  // namespace

using stubn::gfx::Canvas;
using stubn::gfx::Rect;
using stubn::ui::FocusList;
using stubn::ui::InputFrame;
using wattn::net::TableMode;
namespace tok = stubn::ui::tokens;
namespace col = stubn::ui::tokens::color;

namespace {

const stubn::gfx::Font& font() { return stubn::gfx::fonts::stubnSans(); }

constexpr Text kModeTexts[] = {Text::ModePartners, Text::ModeOpponents, Text::ModeFour};

std::string seatLine(const Context& ctx, int seat, std::uint32_t token, std::uint32_t me, bool humanSeat,
                     std::string_view name) {
    std::string line = std::to_string(seat + 1) + "  ";
    if (token != 0 && token == me) {
        line += tr(ctx.settings.language, Text::You);
    } else if (token != 0 && !name.empty()) {
        line += name;
    } else if (token != 0) {
        line += std::string(tr(ctx.settings.language, Text::Player)) + " " + std::to_string(seat + 1);
    } else if (humanSeat) {
        line += std::string(tr(ctx.settings.language, Text::Player)) + " " + std::to_string(seat + 1) + " (" +
                std::string(tr(ctx.settings.language, Text::SeatFree)) + ")";
    } else {
        line += tr(ctx.settings.language, Text::Cpu);
    }
    return line;
}

}  // namespace

MultiplayerScreen::MultiplayerScreen(Radio& radio) : radio_(radio), list_(3) {}

Rect MultiplayerScreen::itemRect(int index) {
    constexpr int w = 200;
    return {(stubn::gfx::kScreenWidth - w) / 2, 24 + index * 30, w, 26};
}

int MultiplayerScreen::countItems() const {
    switch (page_) {
        case Page::Menu: return 3;           // host, join, back
        case Page::ChooseMode: return 4;     // three modes, back
        case Page::HostLobby: return 2;      // start, cancel
        case Page::Scan: return foundCount_ + 1;
        case Page::Joining:
        case Page::ClientLobby:
        case Page::Message: return 1;
    }
    return 1;
}

void MultiplayerScreen::go(Page page) {
    page_ = page;
    frames_ = 0;
    list_.setCount(countItems());
    list_.setFocused(0);
}

void MultiplayerScreen::enter() { go(Page::Menu); }

void MultiplayerScreen::showMessage(Text text) {
    message_ = text;
    go(Page::Message);
}

void MultiplayerScreen::stop() {
    radio_.stop();
    hostPort_.reset();
    clientPort_.reset();
    host_.reset();
    client_.reset();
    foundCount_ = 0;
}

MultiplayerScreen::Outcome MultiplayerScreen::update(const InputFrame& input, stubn::crypto::Entropy& entropy,
                                                     const wattn::Rules& rules, const std::string& playerName) {
    Outcome out;
    ++frames_;

    // Background work for the current page.
    switch (page_) {
        case Page::HostLobby: {
            const int before = host_->humansJoined();
            const bool wasReady = host_->ready();
            HostPort::pump(*host_, radio_);
            // "Start" lights up once every guest's key and random bytes are in.
            if (host_->humansJoined() != before || host_->ready() != wasReady) out.redraw = {true, true};
            break;
        }
        case Page::Scan:
            if (frames_ % 30 == 1) {
                const int before = foundCount_;
                foundCount_ = radio_.hosts(found_);
                if (foundCount_ != before) {
                    list_.setCount(countItems());
                    out.redraw = {true, true};
                }
            }
            break;
        case Page::Joining:
            switch (radio_.joinState()) {
                case Radio::JoinState::Connected:
                    client_.emplace(radio_.token(), playerName.empty() ? radio_.playerName() : playerName,
                                    freshSeed(entropy, radio_.token()));
                    go(Page::ClientLobby);
                    out.redraw = {true, true};
                    break;
                case Radio::JoinState::Failed:
                    stop();
                    showMessage(Text::ConnectFailed);
                    out.redraw = {true, true};
                    break;
                default:
                    break;
            }
            break;
        case Page::ClientLobby: {
            const int before = client_->humansJoined();
            ClientPort::pump(*client_, radio_);
            if (client_->humansJoined() != before) out.redraw = {true, true};
            if (client_->hostLost() || (client_->heardFromHost() && client_->seat() < 0 &&
                                        client_->hostState() == wattn::net::HostState::Playing)) {
                stop();
                showMessage(Text::ConnectionLost);
                out.redraw = {true, true};
                return out;
            }
            if (client_->match() && client_->seat() >= 0) {
                clientPort_.emplace(*client_, radio_);
                out.startMatch = &*clientPort_;
                return out;
            }
            break;
        }
        default:
            break;
    }

    std::array<Rect, kMaxListedHosts + 1> rects{};
    for (int i = 0; i < list_.count(); ++i) rects[static_cast<std::size_t>(i)] = itemRect(i);
    auto r = list_.update(input, std::span<const Rect>(rects.data(), static_cast<std::size_t>(list_.count())));
    out.redraw.bottom = out.redraw.bottom || r.changed;
    if (page_ == Page::ChooseMode && r.changed) out.redraw.top = true;  // table preview follows focus
    const int last = list_.count() - 1;
    const bool back = input.isPressed(stubn::ui::kButtonB) && !input.touching;
    const int chosen = back ? last : r.activated;
    if (chosen < 0) return out;
    playSfx(Sfx::Click);
    out.redraw = {true, true};

    switch (page_) {
        case Page::Menu:
            if (chosen == 2) {
                out.back = true;
            } else if (!radio_.available()) {
                showMessage(Text::NoWireless);
            } else if (chosen == 0) {
                go(Page::ChooseMode);
            } else {
                radio_.startScan();
                foundCount_ = 0;
                go(Page::Scan);
            }
            break;
        case Page::ChooseMode:
            if (chosen == last) {
                go(Page::Menu);
                break;
            }
            {
                const auto mode = static_cast<TableMode>(chosen);
                host_.emplace(mode, rules, radio_.token(), freshSeed(entropy, radio_.token()));
                host_->setHostName(playerName.empty() ? radio_.playerName() : playerName);
                const int clients = host_->humansNeeded() - 1;
                if (!radio_.startHost(clients)) {
                    stop();
                    showMessage(Text::NoWireless);
                    break;
                }
                go(Page::HostLobby);
            }
            break;
        case Page::HostLobby:
            if (chosen == 0 && host_->start()) {
                radio_.closeLobby();
                hostPort_.emplace(*host_, radio_);
                out.startMatch = &*hostPort_;
            } else if (chosen == 1) {
                stop();
                go(Page::Menu);
            }
            break;
        case Page::Scan:
            if (chosen == last) {
                stop();
                go(Page::Menu);
            } else {
                radio_.join(found_[static_cast<std::size_t>(chosen)].id);
                go(Page::Joining);
            }
            break;
        case Page::Joining:
        case Page::ClientLobby:
            stop();
            go(Page::Menu);
            break;
        case Page::Message:
            go(Page::Menu);
            break;
    }
    return out;
}

void MultiplayerScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    art::drawStubeWall(canvas, 160);
    Rect card{20, 14, canvas.width() - 40, 136};
    canvas.fillRoundRect(card.translated(0, 2), tok::radius::md, col::paperShade);
    canvas.fillRoundRect(card, tok::radius::md, col::ink);
    canvas.fillRoundRect(card.inset(1), tok::radius::md - 1, col::white);

    Text title = Text::Multiplayer;
    std::string body;
    const std::array<std::uint32_t, wattn::kSeats>* tokens = nullptr;
    std::array<std::uint32_t, wattn::kSeats> preview{};
    TableMode mode = TableMode::FourHumans;
    std::uint32_t me = radio_.token();
    switch (page_) {
        case Page::HostLobby:
            title = Text::WaitingForPlayers;
            tokens = &host_->seatTokens();
            mode = host_->mode();
            break;
        case Page::ClientLobby:
            title = Text::WaitingForHost;
            if (client_->heardFromHost()) {
                tokens = &client_->seatTokens();
                mode = client_->mode();
            }
            break;
        case Page::Menu: body = std::string(tr(lang, Text::MultiplayerIntro)); break;
        case Page::ChooseMode:
            // Preview the table for the focused option.
            if (list_.focused() < 3) {
                mode = static_cast<TableMode>(list_.focused());
                preview[0] = me ? me : 1;
                if (!me) me = 1;
                tokens = &preview;
            }
            break;
        case Page::Scan: title = Text::Searching; break;
        case Page::Joining: title = Text::Connecting; break;
        case Page::Message: title = message_; break;
        default: break;
    }
    stubn::gfx::drawTextIn(canvas, font(), tr(lang, title), {card.x, card.y + 8, card.w, 20}, col::red);
    canvas.hline(card.x + 24, card.y + 32, card.w - 48, col::paperShade);

    if (tokens) {
        stubn::gfx::drawTextIn(canvas, font(), tr(lang, kModeTexts[static_cast<int>(mode)]),
                               {card.x, card.y + 38, card.w, 14}, col::inkSoft);
        auto humans = wattn::net::humanSeats(mode);
        for (int s = 0; s < wattn::kSeats; ++s) {
            bool humanSeat = false;
            for (int h : humans) humanSeat = humanSeat || h == s;
            std::string_view name;
            if (page_ == Page::HostLobby) name = host_->seatName(s);
            if (page_ == Page::ClientLobby) name = client_->seatName(s);
            std::string line = seatLine(ctx, s, (*tokens)[static_cast<std::size_t>(s)], me, humanSeat, name);
            const int y = card.y + 58 + s * 17;
            // Partners share a mark: seats 0+2 and 1+3 (circle = my team).
            int mySeat = 0;
            for (int i = 0; i < wattn::kSeats; ++i)
                if ((*tokens)[static_cast<std::size_t>(i)] == me) mySeat = i;
            art::drawTeamMark(canvas, card.x + 23, y + 1, s % 2 == mySeat % 2);
            stubn::gfx::drawText(canvas, font(), line, card.x + 40, y, col::ink);
        }
    } else if (!body.empty()) {
        stubn::gfx::drawTextIn(canvas, font(), body, {card.x, card.y + 40, card.w, 80}, col::ink);
    }
}

void MultiplayerScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    art::drawFelt(canvas);
    using stubn::ui::ButtonVariant;
    auto button = [&](int i, std::string_view label, ButtonVariant v) {
        stubn::ui::drawButton(canvas, itemRect(i), label, v, {list_.focused() == i, list_.pressed() == i});
    };
    switch (page_) {
        case Page::Menu:
            button(0, tr(lang, Text::HostGame), ButtonVariant::Primary);
            button(1, tr(lang, Text::JoinGame), ButtonVariant::Secondary);
            button(2, tr(lang, Text::Back), ButtonVariant::Secondary);
            break;
        case Page::ChooseMode:
            for (int i = 0; i < 3; ++i) button(i, tr(lang, kModeTexts[i]), ButtonVariant::Secondary);
            button(3, tr(lang, Text::Back), ButtonVariant::Secondary);
            break;
        case Page::HostLobby:
            button(0, tr(lang, Text::StartMatch), host_->ready() ? ButtonVariant::Primary : ButtonVariant::Secondary);
            button(1, tr(lang, Text::Cancel), ButtonVariant::Secondary);
            if (!host_->ready()) canvas.tint(itemRect(0).inset(-2), col::feltDark, 110);
            break;
        case Page::Scan:
            for (int i = 0; i < foundCount_; ++i) {
                const auto& h = found_[static_cast<std::size_t>(i)];
                std::string label = (h.name.empty() ? std::string("Kortnen DS") : h.name) + "  " +
                                    std::to_string(h.players) + "/" + std::to_string(h.maxPlayers);
                button(i, label, ButtonVariant::Secondary);
            }
            button(foundCount_, tr(lang, Text::Back), ButtonVariant::Secondary);
            break;
        case Page::Joining:
        case Page::ClientLobby:
            button(0, tr(lang, Text::Cancel), ButtonVariant::Secondary);
            break;
        case Page::Message:
            button(0, tr(lang, Text::HintConfirm), ButtonVariant::Primary);
            break;
    }
}

}  // namespace kortnen
