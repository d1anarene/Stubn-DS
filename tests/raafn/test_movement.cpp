// Movement: speeds, the backstep, running jumps and strikes on the move.

#include <algorithm>
#include <cstdlib>
#include <string>

#include "app.hpp"
#include "fight.hpp"
#include "test.hpp"

using namespace raafn;
namespace ui = stubn::ui;

namespace {

/// Fighter 0 facing right or, mirrored, left. `forward()` is how far it got
/// toward the opponent.
struct Bout {
    Fight fight;
    int sign;
    int start;

    Bout(bool facingRight, int gap, const FighterArt& art = oetziArt,
         const FighterArt& other = laurinArt)
        : fight(art, 0, other, 0), sign(facingRight ? 1 : -1) {
        place(kWorldWidth / 2 - sign * gap / 2, kWorldWidth / 2 + sign * (gap - gap / 2));
    }
    void place(int own, int opponent) {
        fight.fighter(0).x = start = own;
        fight.fighter(1).x = opponent;
        fight.update({}, {});  // turn to face each other
    }
    Fighter& me() { return fight.fighter(0); }
    int forward() { return (me().x - start) * sign; }
    HitResult run(Intent in, int frames, Intent other = {}) {
        HitResult seen = HitResult::None;
        for (int i = 0; i < frames; ++i) {
            const auto ev = fight.update(in, other);
            if (ev.toFighter[1] != HitResult::None) seen = ev.toFighter[1];
        }
        return seen;
    }
};

Intent make(bool Intent::*a, bool Intent::*b = nullptr, bool Intent::*c = nullptr) {
    Intent in;
    in.*a = true;
    if (b) in.*b = true;
    if (c) in.*c = true;
    return in;
}

const Intent kNone{};
const Intent kForward = make(&Intent::forward);
const Intent kBack = make(&Intent::back);
const Intent kJump = make(&Intent::jump);

const FighterArt& legendWithWalk(int walk) {
    for (int i = 0; i < kLegendCount; ++i)
        if (legend(i).walk == walk) return legendArt(i);
    return oetziArt;
}

/// Lands from a jump started with `takeoff`, holding `hold`; the distance.
int jumpDistance(bool facingRight, int runUp, Intent takeoff, Intent hold) {
    Bout b(facingRight, 178);
    b.run(kForward, runUp);
    b.start = b.me().x;
    b.fight.update(takeoff, {});
    // During the takeoff the feet can still turn round: brake in the air.
    while (b.me().jumpTick > 0)
        b.fight.update(hold.back && b.me().height() == 0 ? kNone : hold, {});
    return b.forward();
}

}  // namespace

TEST(distances_per_speed_class) {
    struct Case {
        int walk, forward, back;
    };
    // 20 frames: three of them to get going.
    for (Case c : {Case{-1, 57, 39}, Case{0, 71, 48}, Case{1, 84, 57}}) {
        for (bool right : {true, false}) {
            Bout ahead(right, 170, legendWithWalk(c.walk));
            ahead.run(kForward, 20);
            CHECK_EQ(ahead.forward(), c.forward);
            Bout away(right, 90, legendWithWalk(c.walk));
            away.run(kBack, 20);
            CHECK_EQ(away.forward(), -c.back);
        }
    }
}

TEST(running_answers_on_the_first_frame_and_stops_within_a_few) {
    for (bool right : {true, false}) {
        Bout b(right, 170);
        b.run(kForward, 1);
        CHECK(b.forward() > 0);
        CHECK(b.me().move == Move::Walk);
        b.run(kForward, 10);
        const int released = b.forward();
        b.run(kNone, 4);
        const int stopped = b.forward();
        CHECK(stopped - released <= 5);
        b.run(kNone, 10);
        CHECK_EQ(b.forward(), stopped);
        // Turning round needs no braking first.
        b.run(kForward, 5);
        const int turn = b.forward();
        b.run(kBack, 1);
        CHECK(b.forward() < turn);
    }
}

TEST(every_legend_backs_off_with_its_own_clip) {
    for (int i = 0; i < kLegendCount; ++i) {
        const FighterArt& art = legendArt(i);
        const auto& walk = art.move(Move::Walk).clip;
        const auto& back = art.move(Move::Back).clip;
        CHECK(back.loop && back.count >= 3);
        for (int b = 0; b < back.count; ++b) {
            for (int w = 0; w < walk.count; ++w)
                CHECK(back.frames[b].pixels != walk.frames[w].pixels);
            CHECK(back.frames[b].pixels != art.move(Move::Block).clip.frames[0].pixels);
        }
        for (bool right : {true, false}) {
            Bout b(right, 80, art);
            b.run(kBack, 5);
            CHECK(b.me().move == Move::Back);
            CHECK_EQ(b.me().facingRight, right);  // still facing the opponent
            b.run(kForward, 1);
            CHECK(b.me().move == Move::Walk);
        }
    }
}

TEST(steps_are_as_long_as_the_way_covered) {
    // The feet in the art and the speed belong together. Ötzi bounds (both
    // feet leave the ground) and the Tatzelwurm has no feet.
    for (int i = 0; i < kLegendCount; ++i) {
        const FighterArt& art = legendArt(i);
        const std::string id = art.id;
        if (id == "oetzi" || id == "tatzelwurm") continue;
        const auto feetApart = [&](const std::uint8_t* pixels) {  // centre to centre, x2
            int first = -1, last = 0, gapFrom = 0, gapTo = 0, previous = -1;
            for (int x = 0; x < art.width; ++x) {
                bool ink = false;
                for (int y = art.height - 5; y < art.height; ++y)
                    ink |= pixels[y * art.width + x] != 0;
                if (!ink) continue;
                if (first < 0) first = x;
                if (previous >= 0 && x - previous > gapTo - gapFrom) gapFrom = previous, gapTo = x;
                previous = last = x;
            }
            return (gapTo + last) - (first + gapFrom);
        };
        const GroundSpeed pace = groundSpeed(legend(i).walk);
        const auto check = [&](Move move, int steps, int speed) {
            const auto& clip = art.move(move).clip;
            const int way = static_cast<int>(clipLength(clip)) * speed / steps >> kSubpixelBits;
            const int step = artPx(art, feetApart(clip.frames[0].pixels)) / 2;
            CHECK(std::abs(way - step) <= 6);
        };
        check(Move::Walk, 2, pace.forward);
        check(Move::Back, 1, pace.back);
    }
}

TEST(a_running_jump_carries_its_speed_and_a_standing_jump_goes_straight_up) {
    for (bool right : {true, false}) {
        const int standing = jumpDistance(right, 0, kJump, kNone);
        const int steered = jumpDistance(right, 0, kJump, kForward);
        const int running = jumpDistance(right, 8, make(&Intent::jump, &Intent::forward), kForward);
        const int letGo = jumpDistance(right, 8, make(&Intent::jump, &Intent::forward), kNone);
        const int braked = jumpDistance(right, 8, make(&Intent::jump, &Intent::forward), kBack);
        CHECK_EQ(standing, 0);
        CHECK(steered > 0);
        CHECK(running > 90);
        CHECK(letGo > 90);  // no need to hold the direction
        CHECK(braked > 0 && braked < letGo / 2);
    }
    // Steering alone after a straight takeoff only drifts.
    Bout b(true, 178);
    b.run(kJump, 1);
    b.run(kNone, 3);
    b.run(kForward, 26);
    CHECK(b.forward() > 20 && b.forward() < 60);
}

TEST(aerial_strikes_keep_the_momentum_and_can_hit) {
    for (bool right : {true, false}) {
        for (bool Intent::*button : {&Intent::punch, &Intent::kick}) {
            // Strike at every moment of the flight.
            for (int at = 1; at <= 24; ++at) {
                Bout b(right, 178);
                b.run(kForward, 5);
                b.run(make(&Intent::jump, &Intent::forward), 1);
                bool struck = false;
                for (int i = 1; b.me().jumpTick > 0; ++i) {
                    const int before = b.forward();
                    b.run(i == at ? make(button) : kNone, 1);
                    struck |= isAttack(b.me().move) && b.me().height() > 0;
                    if (b.me().height() > 0) CHECK(b.forward() - before >= 3);
                }
                CHECK(struck);
            }
            // From some distances it lands; far beyond standing reach.
            int hits = 0;
            for (int gap = 60; gap <= 170; gap += 5) {
                Bout b(right, gap);
                b.run(kForward, 3);
                b.run(make(&Intent::jump, &Intent::forward, button), 1);
                hits += b.run(kNone, 40) == HitResult::Hit;
            }
            CHECK(hits >= 3);
        }
    }
}

TEST(steering_works_during_an_aerial_strike) {
    for (bool right : {true, false}) {
        const auto fly = [&](Intent hold) {
            Bout b(right, 178);
            b.run(kForward, 5);
            b.run(make(&Intent::jump, &Intent::forward), 1);
            b.run(kNone, 6);
            b.run(make(&Intent::kick), 1);
            while (b.me().height() > 0) b.run(hold, 1);
            return b.forward();
        };
        CHECK(fly(kBack) < fly(kNone) - 15);
    }
}

TEST(direction_jump_and_strike_pressed_nearly_together_all_count) {
    // Offsets of the presses in frames, in any order.
    for (bool right : {true, false}) {
        for (bool Intent::*button : {&Intent::punch, &Intent::kick}) {
            for (int jumpAt = 0; jumpAt <= 3; ++jumpAt) {
                for (int strikeAt = 0; strikeAt <= 6; ++strikeAt) {
                    Bout b(right, 178);
                    bool airborneStrike = false;
                    for (int i = 0; i < 16; ++i) {
                        Intent in = kForward;
                        in.jump = i == jumpAt;
                        in.*button = i == strikeAt;
                        b.fight.update(in, {});
                        airborneStrike |= isAttack(b.me().move) && b.me().height() > 0;
                        if (b.me().jumpTick == 5 && strikeAt <= jumpAt)
                            CHECK(isAttack(b.me().move));  // as soon as it is airborne
                    }
                    CHECK(airborneStrike);
                    CHECK(b.forward() > 30);
                }
            }
        }
    }
}

TEST(jump_and_strike_both_wait_for_the_end_of_an_attack) {
    Bout b(true, 170);
    b.run(make(&Intent::punch), 1);
    const int length = static_cast<int>(clipLength(oetziArt.move(Move::Punch).clip));
    b.run(kForward, length - 5);
    b.run(make(&Intent::forward, &Intent::jump), 1);
    b.run(make(&Intent::forward, &Intent::kick), 1);
    CHECK(b.me().move == Move::Punch);
    b.run(kForward, 3);
    CHECK(b.me().move == Move::Jump);
    b.run(kForward, 3);
    CHECK(b.me().move == Move::Kick && b.me().height() > 0);
}

TEST(a_running_strike_carries_on_and_comes_to_rest) {
    for (bool right : {true, false}) {
        for (bool Intent::*button : {&Intent::punch, &Intent::kick}) {
            Bout b(right, 170);
            b.run(kForward, 8);
            const int start = b.forward();
            b.run(make(&Intent::forward, button), 1);
            CHECK(b.forward() > start);
            b.run(kForward, 11);
            CHECK(isAttack(b.me().move));
            const int rest = b.forward();
            CHECK(rest - start >= 10 && rest - start <= 24);
            CHECK_EQ(b.me().vx, 0);
            b.run(kForward, 1);
            CHECK_EQ(b.forward(), rest);
            // Backing off: a little drift only.
            Bout away(right, 90);
            away.run(kBack, 8);
            const int from = away.forward();
            away.run(make(&Intent::back, button), 12);
            CHECK(away.forward() < from && away.forward() > from - 12);
            CHECK_EQ(away.me().vx, 0);
        }
    }
}

TEST(low_strikes_blocking_and_crouching_stay_planted) {
    for (bool right : {true, false}) {
        for (Intent in :
             {make(&Intent::crouch, &Intent::kick), make(&Intent::crouch, &Intent::punch),
              make(&Intent::block, &Intent::forward), make(&Intent::crouch, &Intent::forward)}) {
            Bout b(right, 170);
            b.run(kForward, 8);
            const int start = b.forward();
            b.run(in, 8);
            CHECK_EQ(b.forward(), start);
        }
    }
}

TEST(a_held_direction_resumes_after_the_strike) {
    for (bool right : {true, false}) {
        for (Intent hold : {kForward, kBack}) {
            Bout b(right, 120);
            b.run(hold, 4);
            Intent strike = hold;
            strike.kick = true;
            b.run(strike, 1);
            const int length = static_cast<int>(clipLength(oetziArt.move(Move::Kick).clip));
            b.run(hold, length - 1);
            CHECK(b.me().move == Move::Kick);
            const int before = b.forward();
            b.run(hold, 1);
            CHECK(b.me().move == (hold.forward ? Move::Walk : Move::Back));
            CHECK(hold.forward ? b.forward() > before : b.forward() < before);
        }
    }
}

TEST(hits_and_ice_cancel_the_momentum) {
    for (bool right : {true, false}) {
        // In the air: struck, frozen or dazed fighters fall straight down.
        for (int kind = 0; kind < 3; ++kind) {
            Bout b(right, 178);
            b.run(kForward, 5);
            b.run(make(&Intent::jump, &Intent::forward), 1);
            b.run(kForward, 8);
            CHECK(b.me().vx != 0);
            if (kind == 0) b.me().stun = 12;
            if (kind == 1) b.me().frozen = 12;
            if (kind == 2) b.me().stun = b.me().dazed = 12;
            const int at = b.forward();
            b.run(kForward, 10);
            CHECK_EQ(b.forward(), at);
            CHECK_EQ(b.me().vx, 0);
        }
        // A real punch into a running opponent.
        Bout b(right, 100);
        const Intent punch = make(&Intent::punch);
        HitResult hit = HitResult::None;
        for (int i = 0; i < 60 && hit != HitResult::Hit; ++i) {
            const int gap = std::abs(b.fight.fighter(1).x - b.me().x);
            hit = b.fight.update(gap < 60 ? punch : kNone, kForward).toFighter[1];
        }
        CHECK(hit == HitResult::Hit);
        CHECK_EQ(b.fight.fighter(1).vx, 0);
        const int x = b.fight.fighter(1).x;
        b.run(kNone, 6, kForward);
        CHECK_EQ(b.fight.fighter(1).x, x);
    }
    // Thrown by Salvan while running at him.
    Bout t(true, 50, legendArt(8), oetziArt);
    t.fight.update(make(&Intent::special), kForward);
    for (int i = 0; i < 20 && t.fight.fighter(1).stun == 0; ++i) t.fight.update({}, kForward);
    CHECK(t.fight.fighter(1).dazed == 0 && t.fight.fighter(1).stun > 0);
    CHECK_EQ(t.fight.fighter(1).vx, 0);
}

TEST(edges_and_distance_limits_hold_at_full_speed) {
    // Both players mash everything, for every pairing of speeds.
    std::uint32_t seed = 7;
    const auto random = [&] { return (seed = seed * 1664525u + 1013904223u) >> 16; };
    for (int walk0 = -1; walk0 <= 1; ++walk0) {
        for (int walk1 = -1; walk1 <= 1; ++walk1) {
            Fight fight(legendWithWalk(walk0), 0, legendWithWalk(walk1), 0);
            Intent in[2];
            for (int n = 0; n < 6000; ++n) {
                for (Intent& i : in) {
                    if (random() % 12 == 0) {
                        const auto way = random() % 5;
                        i.forward = way < 2;
                        i.back = way == 2 || way == 3;
                    }
                    i.jump = random() % 25 == 0;
                    i.punch = random() % 30 == 0;
                    i.kick = random() % 30 == 0;
                }
                const bool order = fight.fighter(0).x < fight.fighter(1).x;
                fight.update(in[0], in[1]);
                const int a = fight.fighter(0).x, b = fight.fighter(1).x;
                CHECK(a >= kStageLeft && a <= kStageRight && b >= kStageLeft && b <= kStageRight);
                CHECK(std::abs(a - b) >= kMinDistance && std::abs(a - b) <= kMaxDistance);
                CHECK_EQ(a < b, order);  // nobody runs or jumps through the other
                for (int f = 0; f < 2; ++f) {
                    fight.fighter(f).health = kMaxHealth;
                }
            }
        }
    }
    for (bool right : {true, false}) {  // a running jump into the edge stops there
        Bout b(right, 100);
        const int edge = right ? kStageLeft : kStageRight;
        b.place(edge + b.sign * 40, edge + b.sign * 140);
        b.run(kBack, 5);
        b.run(make(&Intent::back, &Intent::jump), 1);
        b.run(kBack, 40);
        CHECK_EQ(b.me().x, edge);
    }
}

TEST(run_jump_and_strike_with_the_dpad_and_buttons_or_touch_pads) {
    for (bool touch : {false, true}) {
        App app;
        ui::InputTracker t;
        app.update(t.next(ui::kButtonDown, false));
        app.update(t.next(ui::kButtonA, false));
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonA, false));
        CHECK(app.screen() == App::Screen::Training);
        const auto press = [&](std::uint32_t button, Pad pad) {
            const auto r = App::padRect(pad);
            if (touch)
                app.update(t.next(ui::kButtonRight, true, {r.x + r.w / 2, r.y + r.h / 2}));
            else
                app.update(t.next(ui::kButtonRight | button, false));
        };
        const Fighter& me = app.fight().fighter(0);
        press(ui::kButtonUp, Pad::Jump);
        app.update(t.next(ui::kButtonRight, false));
        press(ui::kButtonB, Pad::Kick);
        for (int i = 0; i < 4; ++i) app.update(t.next(ui::kButtonRight, false));
        CHECK(me.height() > 0);
        CHECK(me.move == Move::Kick);
        const int x = me.x;
        app.update(t.next(ui::kButtonRight, false));
        CHECK(me.x - x >= 3);
    }
}

TEST(the_stylus_alone_can_run_and_jump_or_strike) {
    struct Result {
        int way;  // since the tap, toward the arrow
        Move move;
    };
    // Holds an arrow, lifts the stylus for `pause` frames, taps `pad`.
    const auto play = [](Pad arrow, int pause, Pad pad, int frames) {
        App app;
        ui::InputTracker t;
        const auto touch = [&](stubn::gfx::Rect r) {
            app.update(t.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
        };
        touch(App::titleButton(1));
        app.update(t.next(0, false));
        touch(App::fighterCard(0));
        app.update(t.next(0, false));
        CHECK(app.screen() == App::Screen::Training);
        for (int i = 0; i < 6; ++i) touch(App::padRect(arrow));
        for (int i = 0; i < pause; ++i) app.update(t.next(0, false));
        const Fighter& me = app.fight().fighter(0);
        const int from = me.x;
        if (pad != Pad::Count) touch(App::padRect(pad));
        const Move move = me.move;
        for (int i = 0; i < frames; ++i) app.update(t.next(0, false));
        return Result{(me.x - from) * (arrow == Pad::Right ? 1 : -1), move};
    };
    for (Pad arrow : {Pad::Left, Pad::Right}) {
        for (int pause : {1, 8, 14}) {
            CHECK(play(arrow, pause, Pad::Jump, 20).way > 40);
            for (Pad strike : {Pad::Punch, Pad::Kick}) {
                const Result r = play(arrow, pause, strike, 12);
                CHECK(isAttack(r.move));
                CHECK(r.way >= (arrow == Pad::Right ? 12 : 5) && r.way <= 24);
            }
        }
        CHECK_EQ(play(arrow, 16, Pad::Jump, 20).way, 0);    // forgotten
        CHECK_EQ(play(arrow, 8, Pad::Count, 20).way, 0);    // lifting alone stops
        CHECK_EQ(play(arrow, 8, Pad::LowKick, 12).way, 0);  // low ones stay planted
        CHECK_EQ(play(arrow, 8, Pad::Block, 12).way, 0);
    }
}

TEST_MAIN()
