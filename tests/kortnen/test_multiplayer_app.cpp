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
    Console(Air& air, std::uint32_t token, int link) : radio(air, token, link), app(services(&radio)) {}
    static App::Services services(Radio* r) {
        App::Services s;
        s.radio = r;
        return s;
    }
    void settle() {
        for (int i = 0; i < 10; ++i) step(0);
    }
    void openMultiplayer() {
        settle();
        tap(TitleScreen::itemRects()[TitleScreen::kWattn].center());
        settle();
        tap(WattnMenuScreen::itemRects()[WattnMenuScreen::kMultiplayer].center());
        settle();
    }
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

    host.openMultiplayer();
    host.tap(MultiplayerScreen::itemRect(0).center());  // host a game
    CHECK(host.app.multiplayer().page() == MultiplayerScreen::Page::ChooseMode);
    host.tap(MultiplayerScreen::itemRect(0).center());  // two as partners
    CHECK(host.app.multiplayer().page() == MultiplayerScreen::Page::HostLobby);

    guest.openMultiplayer();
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
    // Keys and committed random bytes need a few more frames.
    for (int i = 0; i < 60; ++i) {
        host.step(0);
        guest.step(0);
    }

    host.tap(MultiplayerScreen::itemRect(0).center());  // start
    host.settle();
    CHECK(host.app.screen() == ScreenId::Wattn);
    for (int i = 0; i < 10; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK(guest.app.screen() == ScreenId::Wattn);
    CHECK_EQ(guest.app.wattn().localSeat(), 2);

    // Both players mash A (and sometimes Right) until the match ends.
    int frames = 0;
    auto finished = [](Console& c) {
        return c.app.screen() != ScreenId::Wattn || c.app.wattn().mode() == WattnScreen::Mode::MatchResult;
    };
    while ((!finished(host) || !finished(guest)) && frames < 800000) {
        std::uint32_t b = frames % 8 == 0 ? kButtonA : (frames % 101 == 0 ? kButtonRight : 0u);
        host.step(finished(host) ? 0u : b);
        guest.step(finished(guest) ? 0u : (frames % 8 == 4 ? kButtonA : 0u));
        ++frames;
    }
    CHECK(frames < 800000);
    CHECK(host.app.wattn().mode() == WattnScreen::Mode::MatchResult);
    CHECK(guest.app.wattn().mode() == WattnScreen::Mode::MatchResult);
    CHECK_EQ(host.app.wattn().game().scores()[0], guest.app.wattn().game().scores()[0]);
    // The guest replays the match from the revealed random bytes and tells the host.
    for (int i = 0; i < 60; ++i) {
        host.step(0);
        guest.step(0);
    }
    CHECK(guest.app.wattn().resultCheck() == ResultCheck::Confirmed);
    CHECK(host.app.wattn().resultCheck() == ResultCheck::Confirmed);
}

TEST(guest_sees_connection_lost_when_host_leaves) {
    Air air;
    Console host(air, 111, 0), guest(air, 222, 1);
    host.openMultiplayer();
    host.tap(MultiplayerScreen::itemRect(0).center());
    host.tap(MultiplayerScreen::itemRect(2).center());  // four players
    guest.openMultiplayer();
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
