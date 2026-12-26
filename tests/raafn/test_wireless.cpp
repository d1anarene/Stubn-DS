#include "app.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/net/loop_radio.hpp"
#include "test.hpp"

using namespace raafn;
namespace ui = stubn::ui;
using State = Wireless::State;

namespace {
struct Console {
    stubn::net::LoopRadio radio;
    App app;
    ui::InputTracker input;
    Console(stubn::net::Air& air, int side) : radio(air, side ? 222 : 111, side), app("", &radio) {}
    void tick(unsigned keys = 0) { app.update(input.next(keys, false)); }
    void tap(stubn::gfx::Rect r) {
        app.update(input.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
        tick();
    }
    void select(int pick) {
        tap(App::titleButton(App::kWirelessButton));
        if (pick != 0) tap(App::fighterCard(pick));
        tap(App::selectButton());
        CHECK(app.screen() == App::Screen::Lobby);
    }
};
struct Pair {
    stubn::net::Air air;
    Console host{air, 0}, guest{air, 1};
    void tick(unsigned a = 0, unsigned b = 0) {
        host.tick(a);
        guest.tick(b);
    }
    void connect(int left = 0, int right = 1) {
        host.select(left);
        guest.select(right);
        host.tap(App::lobbyButton(0));
        CHECK(host.app.wireless().state() == State::Hosting);
        guest.tap(App::lobbyButton(1));
        CHECK(guest.app.wireless().state() == State::Scanning);
        guest.tap(App::lobbyButton(0));
        for (int i = 0; i < 14; ++i) tick();
        for (const auto* console : {&host, &guest}) {
            const auto& app = console->app;
            CHECK(app.screen() == App::Screen::Duel);
            CHECK(app.wireless().state() == State::Playing);
            CHECK(app.fight().fighter(0).art == &legendArt(left));
            CHECK(app.fight().fighter(1).art == &legendArt(right));
            CHECK_EQ(app.fight().fighter(1).costume, left == right ? 1 : 0);
        }
    }
};
}  // namespace

TEST(wireless_both_players_control_their_own_fighters) {
    Pair p;
    p.connect(0, 0);
    const int left = p.host.app.fight().fighter(0).x;
    const int right = p.host.app.fight().fighter(1).x;
    for (int i = 0; i < 14; ++i) p.tick(0, ui::kButtonLeft);
    CHECK_EQ(p.host.app.fight().fighter(0).x, left);
    CHECK(p.host.app.fight().fighter(1).x < right);
    p.guest.tap(App::padRect(Pad::Special));
    for (int i = 0; i < 40; ++i) p.tick();
    for (auto* c : {&p.host, &p.guest}) {
        CHECK(c->app.fight().fighter(0).health < kMaxHealth);
        CHECK_EQ(c->app.fight().fighter(1).health, kMaxHealth);
    }
}

TEST(wireless_loss_reordering_and_duplicates_do_not_skip_fight_steps) {
    Pair p;
    p.connect(3, 5);
    std::vector<std::uint8_t> old;
    for (int i = 0; i < 1600; ++i) {
        if (i % 11 == 0) p.air.toHost.clear();
        if (i % 19 == 0 && !p.air.toHost.empty()) p.air.toHost.push_back(p.air.toHost.front());
        p.host.tick(i % 15 == 0 ? ui::kButtonX : ui::kButtonRight);
        if (i % 17 == 0 && !old.empty())
            p.air.hostPacket = old;
        else
            old = p.air.hostPacket;
        if (i % 23 != 0) p.guest.tick(i % 20 == 0 ? ui::kButtonB : ui::kButtonLeft);
        if (p.host.app.duel().roundOver && p.guest.app.duel().roundOver) break;
    }
    for (int i = 0; i < 80; ++i) p.tick();
    CHECK(p.host.app.wireless().state() == State::Playing);
    CHECK(p.guest.app.wireless().state() == State::Playing);
    CHECK(p.host.app.wireless().frame() > 100);
    CHECK_EQ(p.host.app.duel().winner, p.guest.app.duel().winner);
    for (int i = 0; i < 2; ++i)
        CHECK_EQ(p.host.app.fight().fighter(i).health, p.guest.app.fight().fighter(i).health);
}

TEST(wireless_round_and_rematch_require_both_confirmations) {
    Pair p;
    p.connect();
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i < 1200 && !(p.host.app.duel().roundOver && p.guest.app.duel().roundOver);
             ++i)
            p.tick(ui::kButtonRight | (i % 40 == 0 ? ui::kButtonB : 0u));
        CHECK(p.host.app.duel().roundOver && p.guest.app.duel().roundOver);
        CHECK_EQ(p.host.app.duel().wins[0], round + 1);
        CHECK_EQ(p.guest.app.duel().wins[0], round + 1);
        p.tick(ui::kButtonA);
        for (int i = 0; i < 60; ++i) p.tick();
        CHECK(p.host.app.duel().roundOver && p.guest.app.duel().roundOver);
        p.guest.tap(App::continueButton());
        for (int i = 0; i < 20; ++i) p.tick();
        for (auto* c : {&p.host, &p.guest}) {
            CHECK(!c->app.duel().roundOver);
            CHECK_EQ(c->app.duel().wins[0], round == 0 ? 1 : 0);
            CHECK_EQ(c->app.fight().fighter(1).health, kMaxHealth);
            CHECK(c->app.fight().fighter(1).art == &legendArt(1));
        }
    }
}

TEST(wireless_short_stall_recovers_and_disconnect_times_out) {
    Pair p;
    p.connect();
    for (int i = 0; i < 40; ++i) p.host.tick();
    CHECK(p.host.app.wireless().stalled());
    const auto timer = p.host.app.duel().remaining;
    for (int i = 0; i < 20; ++i) p.host.tick();
    CHECK_EQ(p.host.app.duel().remaining, timer);
    for (int i = 0; i < 35; ++i) p.tick();
    CHECK(!p.host.app.wireless().stalled());
    CHECK(p.host.app.duel().remaining < timer);
    p.host.tick(ui::kButtonStart);
    CHECK(!p.air.hostUp);
    CHECK(p.host.app.screen() == App::Screen::Title);
    for (int i = 0; i < Wireless::kTimeout + 12; ++i) p.guest.tick();
    CHECK(p.guest.app.screen() == App::Screen::Lobby);
    CHECK(p.guest.app.wireless().state() == State::Lost);
    p.guest.tick(ui::kButtonB);
    CHECK(p.guest.app.wireless().state() == State::Off);
}

TEST(wireless_corrupt_state_stops_the_duel) {
    Pair p;
    p.connect();
    CHECK(!p.air.toHost.empty());
    p.air.toHost.front().second[12] ^= 1;
    p.host.tick();
    CHECK(p.host.app.wireless().state() == State::Mismatch);
    CHECK(!p.air.hostUp);
}

TEST(wireless_lobby_navigation_and_localized_labels) {
    stubn::net::Air air;
    Console c(air, 0);
    for (unsigned key :
         {ui::kButtonDown, ui::kButtonRight, ui::kButtonA, ui::kButtonA, ui::kButtonA}) {
        c.tick(key);
        c.tick();
    }
    CHECK(air.hostUp);
    c.tap(App::padRect(Pad::Back));
    CHECK(!air.hostUp);
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        auto lang = static_cast<Language>(i);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Local)) <=
              App::titleButton(App::kWirelessButton).w - 8);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Training)) <= App::titleButton(1).w - 8);
        CHECK(stubn::gfx::countLines(stubn::gfx::wrapText(font, tr(lang, Text::LocalHelp), 212)) *
                  font.lineHeight <=
              39);
    }
}
TEST(wireless_button_inputs_match_local_controls_on_both_sides) {
    struct Action {
        unsigned keys;
        Move move;
    };
    for (const auto action :
         {Action{ui::kButtonA, Move::Punch}, Action{ui::kButtonB, Move::Kick},
          Action{ui::kButtonUp, Move::Jump}, Action{ui::kButtonDown, Move::Crouch},
          Action{ui::kButtonL, Move::Block}, Action{ui::kButtonDown | ui::kButtonA, Move::LowPunch},
          Action{ui::kButtonDown | ui::kButtonB, Move::LowKick}}) {
        Pair p;
        p.connect(0, 0);
        for (int i = 0; i < 6; ++i) p.tick(action.keys, action.keys);
        for (auto* c : {&p.host, &p.guest})
            for (int i = 0; i < 2; ++i) CHECK(c->app.fight().fighter(i).move == action.move);
    }
    Pair p;
    p.connect(0, 0);
    for (int i = 0; i < 8; ++i) p.tick(ui::kButtonX, ui::kButtonDown | ui::kButtonX);
    for (auto* c : {&p.host, &p.guest}) {
        CHECK(c->app.fight().fighter(0).special == Special::Shard);
        CHECK(c->app.fight().fighter(1).special == Special::Axe);
    }
}

TEST(wireless_rehost_ignores_previous_match_packets) {
    Pair p;
    p.connect();
    const auto stale = p.air.toHost.front();
    p.tick(ui::kButtonStart, ui::kButtonStart);
    p.tick();
    p.connect(2, 3);
    auto delayed = stale;
    delayed.second[12] ^= 1;
    p.air.toHost.push_front(delayed);
    for (int i = 0; i < 50; ++i) p.tick();
    CHECK(p.host.app.wireless().state() == State::Playing);
    CHECK(p.guest.app.wireless().state() == State::Playing);
    CHECK(p.host.app.wireless().frame() > 45);
}

TEST_MAIN()
