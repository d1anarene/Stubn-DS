// End-to-end: complete Kortnen apps on several "consoles" talk through a
// simulated radio — lobby, match start, and a full match driven by input.

#include <cstring>
#include <deque>
#include <vector>

#include "app.hpp"
#include "host/loop_radio.hpp"
#include "radio.hpp"
#include "test.hpp"
#include "wattn/net.hpp"

using namespace kortnen;
using namespace stubn::ui;

namespace {

struct Console {
    LoopRadio radio;
    App app;
    InputTracker in;
    Console(Air& air, std::uint32_t token, int link) : radio(air, token, link), app(&radio) {}
    void step(std::uint32_t held, bool touching = false, stubn::gfx::Point p = {}) {
        app.update(in.next(held, touching, p));
    }
    void tap(stubn::gfx::Point p) {
        step(0, true, p);
        step(0, false);
    }
};

}  // namespace

TEST(two_consoles_play_a_full_match_as_partners) {
    Air air;
    Console host(air, 111, 0), guest(air, 222, 1);

    host.tap(TitleScreen::itemRects()[TitleScreen::kMultiplayer].center());
    host.tap(MultiplayerScreen::itemRect(0).center());  // host a game
    CHECK(host.app.multiplayer().page() == MultiplayerScreen::Page::ChooseMode);
    host.tap(MultiplayerScreen::itemRect(0).center());  // two as partners
    CHECK(host.app.multiplayer().page() == MultiplayerScreen::Page::HostLobby);

    guest.tap(TitleScreen::itemRects()[TitleScreen::kMultiplayer].center());
    guest.tap(MultiplayerScreen::itemRect(1).center());  // join
    CHECK(guest.app.multiplayer().page() == MultiplayerScreen::Page::Scan);
    for (int i = 0; i < 40; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK_EQ(guest.app.multiplayer().itemCount(), 2);  // one host + back
    guest.tap(MultiplayerScreen::itemRect(0).center());
    for (int i = 0; i < 10; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK(guest.app.multiplayer().page() == MultiplayerScreen::Page::ClientLobby);

    host.tap(MultiplayerScreen::itemRect(0).center());  // start
    CHECK(host.app.screen() == ScreenId::Wattn);
    for (int i = 0; i < 10; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK(guest.app.screen() == ScreenId::Wattn);
    CHECK_EQ(guest.app.wattn().localSeat(), 2);

    // Both players mash A (and sometimes Right) until the match ends.
    int frames = 0;
    while ((host.app.screen() == ScreenId::Wattn || guest.app.screen() == ScreenId::Wattn) && frames < 400000) {
        std::uint32_t b = frames % 8 == 0 ? kButtonA : (frames % 101 == 0 ? kButtonRight : 0u);
        if (host.app.screen() == ScreenId::Wattn) host.step(b);
        if (guest.app.screen() == ScreenId::Wattn) guest.step(frames % 8 == 4 ? kButtonA : 0u);
        ++frames;
    }
    CHECK(frames < 400000);
    CHECK(host.app.screen() == ScreenId::Title);
}

TEST(guest_sees_connection_lost_when_host_leaves) {
    Air air;
    Console host(air, 111, 0), guest(air, 222, 1);
    host.tap(TitleScreen::itemRects()[TitleScreen::kMultiplayer].center());
    host.tap(MultiplayerScreen::itemRect(0).center());
    host.tap(MultiplayerScreen::itemRect(2).center());  // four players
    guest.tap(TitleScreen::itemRects()[TitleScreen::kMultiplayer].center());
    guest.tap(MultiplayerScreen::itemRect(1).center());
    for (int i = 0; i < 40; ++i) {
        host.step(0);
        guest.step(0);
    }
    guest.tap(MultiplayerScreen::itemRect(0).center());
    for (int i = 0; i < 10; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK(guest.app.multiplayer().page() == MultiplayerScreen::Page::ClientLobby);
    host.tap(MultiplayerScreen::itemRect(1).center());  // host cancels
    for (int i = 0; i < wattn::net::kTimeoutFrames + 10; ++i) guest.step(0);
    CHECK(guest.app.multiplayer().page() == MultiplayerScreen::Page::Message);
}

TEST_MAIN()
