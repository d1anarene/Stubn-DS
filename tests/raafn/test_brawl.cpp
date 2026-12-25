// The summit brawl: platforms, knockback, lives, rescue, CPU and screens.

#include "app.hpp"
#include "brawl.hpp"
#include "stubn/gfx/font.hpp"
#include "test.hpp"
#include "stubn/ui/input.hpp"

using namespace raafn;
namespace ui = stubn::ui;

namespace {

constexpr int kOne = 1 << kSubpixelBits;

struct Ring {
    Brawl brawl;
    explicit Ring(int arena = 0, int a = 0, int b = 1, int count = 2)
        : brawl([&] {
              const FighterArt* arts[kMaxBrawlers] = {&legendArt(a), &legendArt(b), &legendArt(2),
                                                      &legendArt(3)};
              return Brawl(arena, arts, count);
          }()) {}
    Brawler& me() { return brawl.brawler(0); }
    Brawler& foe() { return brawl.brawler(1); }
    Brawl::Events step(BrawlInput p = {}, BrawlInput q = {}) {
        const BrawlInput in[kMaxBrawlers] = {p, q, {}, {}};
        return brawl.update(in);
    }
    void steps(int n, BrawlInput p = {}) {
        for (int i = 0; i < n; ++i) step(p);
    }
    void put(Brawler& b, int x, int y, bool right = true) {
        b.x = x * kOne;
        b.y = y * kOne;
        b.vx = b.vy = 0;
        b.ground = -1;
        b.facingRight = right;
        b.start(Move::Jump);
    }
    /// Both on the ground, face to face.
    void meet(int x, int gap) {
        put(me(), x, 238);
        put(foe(), x + gap, 238, false);
        steps(6);
    }
};

BrawlInput press(bool BrawlInput::* button) {
    BrawlInput in;
    in.*button = true;
    return in;
}

/// Pixels a kick sends a foe with this much damage before it lands.
int flight(int foeLegend, int percent) {
    Ring r(0, 0, foeLegend);
    r.meet(200, 24);
    r.foe().percent = percent;
    r.step(press(&BrawlInput::kick));
    const int from = r.foe().px();
    int most = 0;
    for (int i = 0; i < 150 && r.foe().lives == kLives; ++i) {
        r.step();
        if (r.foe().present()) most = r.foe().px() - from > most ? r.foe().px() - from : most;
    }
    return r.foe().lives < kLives ? 1000 : most;
}

}  // namespace

TEST(every_platform_can_be_reached_with_two_jumps_and_soft_ones_dropped_through) {
    for (int a = 0; a < kArenaCount; ++a) {
        for (int p = 0; p < arena(a).count; ++p) {
            Ring r(a);
            const Platform& q = r.brawl.platform(p);
            if (q.depth > 0) continue;
            int from = -1;  // the next platform below
            for (int k = 0; k < arena(a).count; ++k) {
                const Platform& o = r.brawl.platform(k);
                if (o.y > q.y && (from < 0 || o.y < r.brawl.platform(from).y)) from = k;
            }
            CHECK(r.brawl.platform(from).y - q.y < 105);
            // Up through it from below, and on top.
            r.put(r.me(), q.x + q.w / 2, q.y + 45);
            r.put(r.foe(), 0, 0);
            r.foe().lives = 3;
            r.step(press(&BrawlInput::jump));
            r.steps(50);
            CHECK_EQ(r.me().ground, p);
            // A tap on "crouch" stays, holding it drops.
            r.steps(4, press(&BrawlInput::down));
            r.steps(5);
            CHECK_EQ(r.me().ground, p);
            r.steps(12, press(&BrawlInput::down));
            CHECK(r.me().ground != p);
        }
    }
}

TEST(double_jump_then_rescue_leap_then_nothing_until_landing) {
    Ring r;
    r.put(r.foe(), 180, 238);
    r.steps(5);
    r.put(r.me(), 320, 238);
    r.steps(5);
    CHECK(!r.me().airborne());
    r.step(press(&BrawlInput::jump));
    r.steps(12);
    CHECK(r.me().airJump);
    r.step(press(&BrawlInput::jump));
    CHECK(!r.me().airJump && r.me().vy < -1000);
    r.steps(12);
    const int vy = r.me().vy;
    r.step(press(&BrawlInput::jump));
    CHECK(r.me().vy >= vy);  // no third jump
    CHECK(r.step(press(&BrawlInput::special)).leapt[0]);
    CHECK(r.me().leapt && r.me().vy < -1500);
    r.steps(10);
    CHECK(!r.step(press(&BrawlInput::special)).leapt[0]);
    r.step(press(&BrawlInput::kick));
    CHECK(r.me().move == Move::Jump);
    r.steps(140);
    CHECK(!r.me().airborne() && r.me().airJump && !r.me().leapt);
}

TEST(knockback_grows_with_damage_and_weight_matters) {
    CHECK(flight(0, 0) < 70);
    CHECK(flight(0, 40) > flight(0, 0) + 20);
    CHECK(flight(0, 80) > flight(0, 40) + 20);
    CHECK_EQ(flight(0, 180), 1000);          // out of the arena
    CHECK(flight(5, 60) < flight(0, 60));    // the Yeti is heavy
    CHECK(flight(3, 60) > flight(0, 60));    // Krampus is light
}

TEST(both_directions_are_alike) {
    Ring a, b;
    a.meet(240, 24);
    b.put(b.me(), 272, 238, false);
    b.put(b.foe(), 248, 238, true);
    b.steps(6);
    a.foe().percent = b.foe().percent = 50;
    a.step(press(&BrawlInput::kick));
    b.step(press(&BrawlInput::kick));
    for (int i = 0; i < 60; ++i) {
        a.step();
        b.step();
        const int d = (a.foe().px() - 264) + (b.foe().px() - 248);
        CHECK(d >= -1 && d <= 1);
        CHECK_EQ(a.foe().vy, b.foe().vy);
    }
}

TEST(leaving_the_arena_costs_a_life_and_the_last_one_standing_wins) {
    Ring r;
    r.foe().percent = 88;
    for (int life = kLives; life > 0; --life) {
        CHECK_EQ(r.foe().lives, life);
        r.put(r.foe(), 30, 380);
        r.foe().stun = 60;
        bool fell = false;
        for (int i = 0; i < 40 && !fell; ++i) fell = r.step().fell[1];
        CHECK(fell);
        CHECK_EQ(r.foe().percent, 0);
        if (life == 1) break;
        CHECK(!r.foe().present());
        r.steps(kRespawnTicks);
        CHECK(r.foe().present() && r.foe().safe > 100);
    }
    CHECK(r.brawl.over());
    CHECK_EQ(r.brawl.winner(), 0);
}

TEST(when_time_runs_out_lives_then_damage_decide) {
    for (int mode = 0; mode < 3; ++mode) {
        Ring r;
        r.me().percent = 40;
        r.foe().percent = mode == 0 ? 20 : 40;
        if (mode == 1) r.foe().lives = 2;
        for (int i = 0; i < kBrawlTicks && !r.brawl.over(); ++i) r.step();
        CHECK(r.brawl.over());
        CHECK_EQ(r.brawl.remaining(), 0);
        CHECK_EQ(r.brawl.winner(), mode == 0 ? 1 : (mode == 1 ? 0 : -1));
    }
}

TEST(coming_back_nobody_can_be_hit_until_they_strike) {
    Ring r;
    r.meet(200, 24);
    r.foe().safe = 100;
    r.step(press(&BrawlInput::kick));
    r.steps(30);
    CHECK_EQ(r.foe().percent, 0);
    r.step({}, press(&BrawlInput::punch));
    for (int i = 0; i < 20; ++i) r.step();
    CHECK_EQ(r.foe().safe, 0);
}

TEST(ledges_are_climbed_unless_steering_away) {
    for (int a = 0; a < kArenaCount; ++a) {
        for (int side : {-1, 1}) {
            Ring r(a);
            const Platform& p = r.brawl.platform(0);
            const int x = side < 0 ? p.x - 12 : p.x + p.w + 12;
            r.put(r.me(), x, p.y - 10);
            r.steps(30);
            CHECK_EQ(r.me().ground, 0);
            r.put(r.me(), x, p.y - 10);
            BrawlInput away;
            (side < 0 ? away.left : away.right) = true;
            r.steps(30, away);
            CHECK(r.me().airborne());
        }
    }
}

TEST(solid_ground_cannot_be_entered_from_below_or_the_side) {
    for (int a = 0; a < kArenaCount; ++a) {
        for (int x = 60; x < 460; x += 9) {
            Ring r(a);
            r.put(r.me(), x, 330);
            r.me().vy = -2400;
            BrawlInput in;
            in.right = (x & 1) != 0;
            in.left = !in.right;
            for (int i = 0; i < 40; ++i) {
                r.step(in);
                for (int k = 0; k < r.brawl.platformCount(); ++k) {
                    const Platform& p = r.brawl.platform(k);
                    if (p.depth == 0 || !r.me().present()) continue;
                    const bool in_ = r.me().px() > p.x - 5 && r.me().px() < p.x + p.w + 5 &&
                                     r.me().py() > p.y + 1 && r.me().py() < p.y + p.depth;
                    CHECK(!in_);
                }
            }
        }
    }
}

TEST(the_guard_stops_strikes_but_breaks_when_held_too_long) {
    Ring r;
    r.meet(200, 24);
    const BrawlInput block = press(&BrawlInput::block);
    r.step({}, block);
    HitResult seen = HitResult::None;
    for (int i = 0; i < 25; ++i) {
        const auto ev = r.step(i == 0 ? press(&BrawlInput::kick) : BrawlInput{}, block);
        if (ev.to[1] != HitResult::None) seen = ev.to[1];
    }
    CHECK(seen == HitResult::Blocked);
    CHECK_EQ(r.foe().percent, 0);
    for (int i = 0; i < kMaxGuard && r.foe().dazed == 0; ++i) r.step({}, block);
    CHECK(r.foe().dazed > 60);
}

TEST(mashing_punches_does_not_lock_an_opponent) {
    Ring r;
    r.meet(170, 24);
    int hits = 0;
    for (int i = 0; i < 300; ++i) {
        const auto ev = r.step(i % 2 ? press(&BrawlInput::punch) : BrawlInput{});
        hits += ev.to[1] == HitResult::Hit;
    }
    CHECK(hits >= 1 && hits <= 6);
}

TEST(the_cable_car_carries_whoever_stands_on_it) {
    Ring r(1);
    const Platform& cabin = r.brawl.platform(1);
    r.put(r.me(), cabin.x + 30, cabin.y - 4);
    r.steps(10);
    CHECK_EQ(r.me().ground, 1);
    const int offset = r.me().px() - cabin.x;
    int left = 999, right = 0;
    for (int i = 0; i < 1400; ++i) {
        r.step();
        CHECK_EQ(r.me().ground, 1);
        CHECK_EQ(r.me().py(), cabin.y);
        CHECK_EQ(r.me().px() - cabin.x, offset);
        left = cabin.x < left ? cabin.x : left;
        right = cabin.x > right ? cabin.x : right;
    }
    CHECK(left <= kCableLeft && right >= kCableRight);
}

TEST(every_special_works_in_the_brawl) {
    for (int l = 0; l < kLegendCount; ++l) {
        for (int which = 0; which < 3; ++which) {
            Ring r(0, l, l == 0 ? 1 : 0);
            r.meet(210, 24);
            r.me().meter = kMaxMeter;
            BrawlInput in;
            in.special = which < 2;
            in.down = which == 1;
            in.ultimate = which == 2;
            const Moveset& m = moveset(*r.me().art);
            const Special sp = which == 0 ? m.special : (which == 1 ? m.lowSpecial : m.ultimate);
            CHECK(r.step(in).started[0] == sp);
            bool landed = false;
            for (int i = 0; i < 90; ++i) landed |= r.step().landed[1] == sp;
            const SpecialKind kind = specialSpec(sp).kind;
            const bool strikes = kind != SpecialKind::Teleport && kind != SpecialKind::Shield &&
                                 kind != SpecialKind::Pact;
            if (landed != strikes) std::printf("  %s, special %d\n", r.me().art->id, which);
            CHECK_EQ(landed, strikes);
            if (kind == SpecialKind::Pact) CHECK_EQ(r.me().percent, 10);
        }
    }
}

TEST(cpu_players_finish_brawls_without_falling_by_themselves) {
    for (int a = 0; a < kArenaCount; ++a) {
        for (int n = 2; n <= kMaxBrawlers; ++n) {
            Ring r(a, a, a + 4, n);
            BrawlCpu cpus[kMaxBrawlers] = {BrawlCpu(11), BrawlCpu(222), BrawlCpu(3333),
                                           BrawlCpu(44444)};
            int percent[kMaxBrawlers]{};
            int falls = 0, unforced = 0;
            for (int i = 0; i < kBrawlTicks && !r.brawl.over(); ++i) {
                BrawlInput in[kMaxBrawlers];
                for (int k = 0; k < n; ++k) {
                    in[k] = cpus[k].play(r.brawl, k);
                    percent[k] = r.brawl.brawler(k).percent;
                }
                const auto ev = r.brawl.update(in);
                for (int k = 0; k < n; ++k) {
                    falls += ev.fell[k];
                    unforced += ev.fell[k] && percent[k] < 15;
                }
            }
            CHECK(r.brawl.over());
            CHECK(falls >= 3);
            CHECK(unforced * 5 <= falls);
        }
    }
}

TEST(the_screens_lead_into_a_brawl_by_buttons_and_by_touch) {
    for (bool touch : {false, true}) {
        App app;
        ui::InputTracker t;
        const auto act = [&](std::uint32_t button, stubn::gfx::Rect r) {
            if (touch) app.update(t.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
            else app.update(t.next(button, false));
            app.update(t.next(0, false));
        };
        if (!touch) act(ui::kButtonRight, {});
        act(ui::kButtonA, App::titleButton(5));
        CHECK(app.screen() == App::Screen::Select);
        act(ui::kButtonA, App::selectButton());
        CHECK(app.screen() == App::Screen::ArenaSelect);
        act(ui::kButtonDown, App::arenaButton(1));
        act(ui::kButtonRight, App::rivalsButton(1));
        act(ui::kButtonA, App::selectButton());
        CHECK(app.screen() == App::Screen::Brawl);
        CHECK_EQ(app.brawl().arenaIndex(), 1);
        CHECK_EQ(app.brawl().count(), 3);
        act(ui::kButtonUp, App::padRect(Pad::Jump));
        CHECK(app.brawl().brawler(0).airborne());
        for (int i = 0; i < 8; ++i) app.update(t.next(0, false));
        act(ui::kButtonUp, App::padRect(Pad::Jump));
        CHECK(!app.brawl().brawler(0).airJump);
        for (int i = 0; i < 8; ++i) app.update(t.next(0, false));
        act(ui::kButtonX, App::padRect(Pad::Special));  // the rescue leap
        CHECK(app.brawl().brawler(0).leapt || app.brawl().brawler(0).percent > 0);
        act(ui::kButtonStart, App::padRect(Pad::Back));
        CHECK(app.screen() == App::Screen::ArenaSelect);
        act(ui::kButtonB, App::padRect(Pad::Back));
        CHECK(app.screen() == App::Screen::Select);
    }
}

TEST(brawl_texts_fit_and_targets_are_large_enough) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    const auto width = [&](Language l, Text t, int scale = 1) {
        return stubn::gfx::measureText(font, tr(l, t), scale);
    };
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        const Language l = static_cast<Language>(i);
        CHECK(width(l, Text::BrawlMode) <= 102);
        CHECK(width(l, Text::DuelMode) <= App::titleButton(0).w - 8);
        for (Text a : {Text::ArenaRosengarten, Text::ArenaCableCar, Text::ArenaReschen})
            CHECK(width(l, a, 2) <= 196);
        CHECK(width(l, Text::Rivals) <= 88);
        CHECK(width(l, Text::Fight) <= App::selectButton().w - 8);
        CHECK(width(l, Text::LeapHint) <= 178);  // in the arena, next to "Back"
        CHECK(width(l, Text::BrawlWon, 2) <= 250);
        CHECK(width(l, Text::BrawlLost, 2) <= 250);
    }
    CHECK(App::titleButton(5).h >= 24 && App::titleButton(0).right() < App::titleButton(5).x);
    for (int i = 0; i < 3; ++i)
        CHECK(App::arenaButton(i).h >= 24 && App::rivalsButton(i).h >= 24);
    CHECK(App::arenaButton(2).bottom() < App::rivalsButton(0).y);
}

TEST_MAIN()
