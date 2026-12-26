#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "app.hpp"
#include "fight.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "test.hpp"

using namespace raafn;
using stubn::gfx::Canvas;
using stubn::gfx::Color;
namespace ui = stubn::ui;

namespace {

const FighterArt& oetzi() {
    return oetziArt;
}

/// Runs `n` frames with player 0 doing `in` (pressed flags only on the first).
Fight::Events run(Fight& fight, Intent in, int n) {
    Fight::Events last;
    for (int i = 0; i < n; ++i) {
        Fight::Events ev = fight.update(in, Intent{});
        for (int f = 0; f < 2; ++f)
            if (ev.toFighter[f] != HitResult::None) last.toFighter[f] = ev.toFighter[f];
        in.punch = in.kick = false;
    }
    return last;
}

Fight closeFight() {
    Fight fight(oetzi(), 0, oetzi(), 1);
    fight.fighter(0).x = 100;
    fight.fighter(1).x = 100 + kMinDistance;
    return fight;
}

}  // namespace

TEST(roster_art_is_complete) {
    CHECK(kRosterSize >= 1);
    for (int i = 0; i < kRosterSize; ++i) {
        const FighterArt& a = *kRoster[i];
        CHECK(a.anchor < a.width);
        CHECK(a.palettes[0] != a.palettes[1]);
        for (int m = 0; m < kMoveCount; ++m) {
            const FighterMove& mv = a.moves[m];
            CHECK(mv.clip.count > 0);
            for (int f = 0; f < mv.clip.count; ++f) CHECK(mv.clip.frames[f].pixels != nullptr);
            CHECK(mv.activeFrame < mv.clip.count);
        }
        CHECK(a.move(Move::Punch).activeFrame >= 0 && a.move(Move::Punch).reach > 0);
        CHECK(a.move(Move::Kick).activeFrame >= 0 && a.move(Move::Kick).reach > 0);
        CHECK(a.move(Move::Idle).clip.loop && !a.move(Move::Ko).clip.loop);
    }
}

TEST(punch_in_reach_hits_once) {
    Fight fight = closeFight();
    Intent punch;
    punch.punch = true;
    Fight::Events ev = run(fight, punch, 60);
    CHECK(ev.toFighter[1] == HitResult::Hit);
    CHECK_EQ(fight.fighter(1).health, kMaxHealth - kPunchDamage);
    CHECK_EQ(fight.fighter(0).health, kMaxHealth);
}

TEST(attacks_out_of_reach_miss) {
    Fight fight(oetzi(), 0, oetzi(), 1);  // start positions are far apart
    Intent kick;
    kick.kick = true;
    run(fight, kick, 60);
    CHECK_EQ(fight.fighter(1).health, kMaxHealth);
}

TEST(blocking_takes_no_damage) {
    Fight fight = closeFight();
    Intent block;
    block.block = true;
    Intent punch;
    punch.punch = true;
    fight.update(Intent{}, block);
    Fight::Events last;
    for (int i = 0; i < 60; ++i) {
        Fight::Events ev = fight.update(i == 0 ? punch : Intent{}, block);
        if (ev.toFighter[1] != HitResult::None) last = ev;
    }
    CHECK(last.toFighter[1] == HitResult::Blocked);
    CHECK_EQ(fight.fighter(1).health, kMaxHealth);
}

TEST(enough_kicks_knock_out) {
    Fight fight = closeFight();
    Intent kick;
    kick.kick = true;
    bool ko = false;
    for (int i = 0; i < 20 && !ko; ++i) {
        fight.fighter(1).x = fight.fighter(0).x + kMinDistance;  // stay in reach despite knock-back
        ko = run(fight, kick, 50).toFighter[1] == HitResult::KnockOut;
    }
    CHECK(ko);
    CHECK(fight.fighter(1).knockedOut());
    CHECK_EQ(fight.fighter(1).health, 0);
}

TEST(fighters_stay_on_stage_and_apart) {
    Fight fight(oetzi(), 0, oetzi(), 1);
    Intent fwd;
    fwd.forward = true;
    run(fight, fwd, 400);
    CHECK(fight.fighter(1).x - fight.fighter(0).x >= kMinDistance);
    CHECK(fight.fighter(0).facingRight && !fight.fighter(1).facingRight);
    Intent back;
    back.back = true;
    run(fight, back, 400);  // walking away stops where the screen ends
    CHECK_EQ(fight.fighter(1).x - fight.fighter(0).x, kMaxDistance);
    fight.fighter(0).x = kStageLeft + 60;
    fight.fighter(1).x = kStageLeft + 120;
    run(fight, back, 400);
    CHECK_EQ(fight.fighter(0).x, kStageLeft);
}

TEST(facing_left_mirrors_around_the_feet) {
    std::vector<Color> a(256 * 192, 0), b(256 * 192, 0);
    Canvas ca(a.data(), 256, 192), cb(b.data(), 256, 192);
    Fighter f;
    f.art = &oetzi();
    f.x = 128;
    drawFighter(ca, f);
    f.facingRight = false;
    drawFighter(cb, f);
    // At 3/2 scale the column widths (1, 2, 1, 2...) do not mirror exactly:
    // compare the outline of each row, which may shift by a pixel.
    int painted = 0;
    for (int y = 0; y < 192; ++y) {
        int aMin = 256, aMax = -1, bMin = 256, bMax = -1;
        for (int x = 0; x < 256; ++x) {
            if (ca.pixel(x, y) != 0) aMin = std::min(aMin, x), aMax = std::max(aMax, x), ++painted;
            if (cb.pixel(x, y) != 0) bMin = std::min(bMin, x), bMax = std::max(bMax, x);
        }
        CHECK_EQ(aMax < 0, bMax < 0);
        if (aMax < 0) continue;
        CHECK(std::abs((2 * 128 - aMax) - bMin) <= 2);
        CHECK(std::abs((2 * 128 - aMin) - bMax) <= 2);
    }
    CHECK(painted > 500);
}

TEST(strings_have_glyphs_and_fit) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            std::string_view s = tr(lang, static_cast<Text>(t));
            CHECK(!s.empty());
            for (std::size_t pos = 0; pos < s.size();) {
                const char32_t cp = stubn::gfx::decodeUtf8(s, pos);
                CHECK(cp == U' ' || font.find(cp) != nullptr);
            }
        }
        const int pad = App::padRect(Pad::Punch).w - 8;
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Punch)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Kick)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Block)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Back)) <= App::padRect(Pad::Back).w - 8);
        const std::string language = std::string(tr(lang, Text::LanguageLabel)) + ": " +
                                     std::string(tr(lang, Text::LanguageName));
        CHECK(stubn::gfx::measureText(font, language) <= App::titleButton(4).w - 8);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Tagline)) <= 172);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Sparring)) <= 112);
    }
}

TEST(training_is_playable_by_touch_only) {
    App app;
    ui::InputTracker t;
    auto tap = [&](stubn::gfx::Rect r) {
        const stubn::gfx::Point p{r.x + r.w / 2, r.y + r.h / 2};
        app.update(t.next(0, true, p));
        app.update(t.next(0, false, p));
    };
    tap(App::titleButton(1));
    tap(App::fighterCard(0));  // character select: Ötzi
    CHECK(app.screen() == App::Screen::Training);
    const stubn::gfx::Rect right = App::padRect(Pad::Right);
    for (int i = 0; i < 200; ++i) app.update(t.next(0, true, {right.x + 10, right.y + 10}));
    app.update(t.next(0, false, {right.x + 10, right.y + 10}));
    CHECK(app.fight().fighter(1).x - app.fight().fighter(0).x <= kMinDistance + 2);
    tap(App::padRect(Pad::Punch));
    for (int i = 0; i < 40; ++i) app.update(t.next(0, false));
    CHECK(app.fight().fighter(1).health < kMaxHealth);
    tap(App::padRect(Pad::Back));
    CHECK(app.screen() == App::Screen::Title);
}

TEST(training_is_playable_by_buttons_only) {
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonDown, false));
    app.update(t.next(ui::kButtonA, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));  // character select: Ötzi
    app.update(t.next(0, false));
    CHECK(app.screen() == App::Screen::Training);
    for (int i = 0; i < 200; ++i) app.update(t.next(ui::kButtonRight, false));
    app.update(t.next(ui::kButtonB, false));
    for (int i = 0; i < 40; ++i) app.update(t.next(0, false));
    CHECK(app.fight().fighter(1).health < kMaxHealth);
    app.update(t.next(ui::kButtonStart, false));
    CHECK(app.screen() == App::Screen::Title);
}

TEST(language_button_cycles_all_languages) {
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonUp, false));
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonA, false));
    }
    CHECK(app.language() == Language::German);
    CHECK(app.screen() == App::Screen::Title);
}

TEST(high_low_defence_and_jump_have_distinct_answers) {
    auto tryMove = [](Intent attack, Intent guard) {
        Fight fight = closeFight();
        // Jump has a short takeoff. Other defences can be held.
        for (int f = 0; f < 8; ++f) {
            fight.update({}, guard);
            guard.jump = false;
        }
        for (int f = 0; f < 22; ++f) {
            auto ev = fight.update(f == 0 ? attack : Intent{}, guard);
            if (ev.toFighter[1] != HitResult::None) return ev.toFighter[1];
        }
        return HitResult::None;
    };
    Intent low, jab, kick, standing, duck, jump;
    low.kick = low.crouch = jab.punch = kick.kick = standing.block = duck.crouch = jump.jump = true;
    CHECK(tryMove(low, standing) == HitResult::Hit);
    CHECK(tryMove(low, duck) == HitResult::Blocked);
    CHECK(tryMove(low, jump) == HitResult::None);
    CHECK(tryMove(jab, duck) == HitResult::None);
    CHECK(tryMove(kick, duck) == HitResult::Hit);
}

TEST(simultaneous_hits_trade_and_can_double_ko) {
    Fight fight = closeFight();
    fight.fighter(0).health = fight.fighter(1).health = kPunchDamage;
    Intent punch;
    punch.punch = true;
    fight.update(punch, punch);
    for (int i = 0; i < 20; ++i) fight.update({}, {});
    CHECK(fight.fighter(0).knockedOut() && fight.fighter(1).knockedOut());
}

TEST(mashing_punches_does_not_lock_the_opponent) {
    for (bool Intent::*low : {&Intent::punch, &Intent::crouch}) {  // high, then low
        Fight fight = closeFight();
        Intent punch, guard;
        punch.punch = punch.*low = true;
        fight.update(punch, {});
        (punch.crouch ? guard.crouch : guard.block) = true;
        int hits = 0, blocked = 0;
        for (int i = 0; i < 120; ++i) {
            // Caught off guard, but holding the right defence from the first hit on.
            const auto ev = fight.update(punch, hits > 0 ? guard : Intent{});
            hits += ev.toFighter[1] == HitResult::Hit;
            blocked += ev.toFighter[1] == HitResult::Blocked;
        }
        CHECK(hits <= 3);
        CHECK(blocked >= 4);
    }
}

TEST(late_inputs_are_buffered_but_early_inputs_expire) {
    Fight fight = closeFight();
    Intent kick, lowPunch;
    kick.kick = true;
    lowPunch.punch = lowPunch.crouch = true;
    fight.update(kick, {});
    fight.update(lowPunch, {});
    const auto length = clipLength(oetzi().move(Move::Kick).clip);
    for (std::uint32_t t = 1; t < length; ++t) fight.update({}, {});
    CHECK(fight.fighter(0).move == Move::Idle);

    fight.update(kick, {});
    for (std::uint32_t t = 1; t < length - 2; ++t) fight.update({}, {});
    fight.update(lowPunch, {});
    CHECK(fight.fighter(0).move == Move::Kick);
    fight.update({}, {});
    fight.update({}, {});
    CHECK(fight.fighter(0).move == Move::LowPunch);
    CHECK_EQ(fight.fighter(0).moveTick, 0u);
}

TEST(jump_takeoff_buffers_an_aerial_attack) {
    Fight fight = closeFight();
    Intent jump, punch;
    jump.jump = punch.punch = true;
    fight.update(jump, {});
    fight.update(punch, {});
    CHECK(fight.fighter(0).move == Move::Jump);
    CHECK_EQ(fight.fighter(0).height(), 0);
    fight.update({}, {});
    fight.update({}, {});
    CHECK(fight.fighter(0).move == Move::Punch);
    CHECK(fight.fighter(0).height() > 0);
}

TEST(jump_moves_sideways_and_lands_after_an_aerial_attack) {
    Fight fight(oetziArt, 0, laurinArt, 0);
    Intent jump, forward;
    jump.jump = forward.forward = true;
    fight.update(jump, {});
    const int start = fight.fighter(0).x;
    for (int i = 0; i < 12; ++i) fight.update(forward, {});
    CHECK(fight.fighter(0).height() > 18);
    CHECK(fight.fighter(0).x > start);
    Intent attack;
    attack.kick = true;
    fight.update(attack, {});
    CHECK(fight.fighter(0).move == Move::Kick);
    run(fight, {}, 60);
    CHECK_EQ(fight.fighter(0).height(), 0);
    CHECK(fight.fighter(0).move == Move::Idle);
}

TEST(duel_scores_at_the_bell_and_replays_ties) {
    Duel duel;
    duel.remaining = 1;
    duel.judge(52, 52);
    CHECK(duel.roundOver && duel.winner == -1);
    duel.nextRound();
    duel.remaining = 1;
    duel.judge(53, 52);
    CHECK(duel.winner == 0 && duel.wins[0] == 1);
    duel.judge(53, 0);
    CHECK(!duel.complete());
    duel.nextRound();
    duel.judge(0, 10);
    CHECK(duel.wins[1] == 1);
    duel.nextRound();
    duel.judge(10, 0);
    CHECK(duel.complete() && duel.winner == 0);
}

TEST(duel_can_end_and_restart_by_touch_or_button) {
    App app;
    ui::InputTracker input;
    app.update(input.next(ui::kButtonA, false));
    app.update(input.next(0, false));
    app.update(input.next(ui::kButtonA, false));  // Ötzi
    CHECK(app.screen() == App::Screen::Duel);
    CHECK(std::string(app.fight().fighter(0).art->id) == "oetzi");
    CHECK(std::string(app.fight().fighter(1).art->id) == "laurin");
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i <= Duel::kRoundTicks && !app.duel().roundOver; ++i)
            app.update(input.next(0, false));
        CHECK(app.duel().roundOver);
        CHECK(app.fight().fighter(0).knockedOut());
        CHECK_EQ(app.duel().wins[1], round + 1);
        CHECK(app.duel().complete() == (round == 1));
        if (round == 1)
            app.update(input.next(ui::kButtonA, false));
        else {
            const auto r = App::continueButton();
            app.update(input.next(0, true, {r.x + 5, r.y + 5}));
        }
    }
    CHECK(!app.duel().roundOver && app.duel().wins[1] == 0);
    CHECK_EQ(app.fight().fighter(0).health, kMaxHealth);
}

TEST(low_attacks_and_jump_are_reachable_with_buttons_and_one_stylus) {
    App app;
    ui::InputTracker tracker;
    auto tap = [&](stubn::gfx::Rect r) {
        app.update(tracker.next(0, true, {r.x + 8, r.y + 9}));
        app.update(tracker.next(0, false));
    };
    tap(App::titleButton(1));
    tap(App::fighterCard(0));
    struct Action {
        Pad pad;
        Move move;
        std::uint32_t buttons;
    };
    for (Action a : {Action{Pad::LowKick, Move::LowKick, ui::kButtonDown | ui::kButtonB},
                     Action{Pad::LowPunch, Move::LowPunch, ui::kButtonDown | ui::kButtonA},
                     Action{Pad::Jump, Move::Jump, ui::kButtonUp}}) {
        tap(App::padRect(a.pad));
        CHECK(app.fight().fighter(0).move == a.move);
        for (int i = 0; i < 60; ++i) app.update(tracker.next(0, false));
        app.update(tracker.next(a.buttons, false));
        CHECK(app.fight().fighter(0).move == a.move);
        for (int i = 0; i < 60; ++i) app.update(tracker.next(0, false));
    }
}

TEST_MAIN()

TEST(story_runs_six_chapters_with_retries_and_a_final_boss) {
    for (int pick = 0; pick < App::kFighters; ++pick) {
        App app;
        ui::InputTracker tracker;
        auto tap = [&](stubn::gfx::Rect r) {
            app.update(tracker.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
            app.update(tracker.next(0, false));
        };
        tap(App::titleButton(5));
        if (pick != 0) tap(App::fighterCard(pick));
        tap(App::selectButton());
        auto round = [&](int loser) {
            // Force a KO to exercise the real judge and transition code.
            const_cast<Fight&>(app.fight()).fighter(loser).health = 0;
            app.update(tracker.next(0, false));
            CHECK(app.duel().roundOver);
            CHECK_EQ(app.duel().winner, 1 - loser);
            tap(App::continueButton());
        };
        for (int chapter = 0; chapter < 6; ++chapter) {
            CHECK(app.chapterIntro());
            CHECK_EQ(app.chapter(), chapter);
            CHECK_EQ(app.duel().remaining, Duel::kRoundTicks);
            const int opponent = app.rival();
            if (chapter == 5) {
                CHECK_EQ(opponent, 10);
                CHECK_EQ(app.fight().fighter(1).costume, pick == 10 ? 1 : 0);
            } else
                CHECK(opponent != pick);
            tap(App::continueButton());
            CHECK(!app.chapterIntro());
            CHECK(app.duel().remaining < Duel::kRoundTicks);
            if (chapter == 2) {
                round(0);
                round(0);
                CHECK_EQ(app.chapter(), chapter);
                CHECK_EQ(app.rival(), opponent);
                CHECK_EQ(app.duel().wins[1], 0);
            }
            round(1);
            round(1);
        }
        CHECK(app.screen() == App::Screen::Title);
    }
}

TEST(story_copy_fits_the_bottom_screen) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        const auto lang = static_cast<Language>(i);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Story)) <= App::titleButton(5).w - 8);
        for (auto t : {Text::Roses, Text::Tracks, Text::Ember, Text::Bell, Text::Ice, Text::Beast,
                       Text::Ending}) {
            const auto body = stubn::gfx::wrapText(font, tr(lang, t), 232);
            CHECK(stubn::gfx::countLines(body) * font.lineHeight <= 40);
        }
    }
}

TEST(touch_special_choice_is_independent_of_distance) {
    for (auto pad : {Pad::Special, Pad::LowSpecial}) {
        for (bool close : {false, true}) {
            App app;
            ui::InputTracker t;
            auto tap = [&](stubn::gfx::Rect r) {
                app.update(t.next(0, true, {r.x + 5, r.y + 5}));
                app.update(t.next(0, false));
            };
            tap(App::titleButton(1));
            tap(App::selectButton());
            for (int i = 0; i < 60; ++i) app.update(t.next(close ? ui::kButtonRight : 0u, false));
            tap(App::padRect(pad));
            CHECK(app.fight().fighter(0).special ==
                  (pad == Pad::Special ? Special::Shard : Special::Axe));
            for (int i = 0; i < 180 && app.fight().fighter(0).cooldown > 0; ++i) {
                auto redraw = app.update(t.next(0, false));
                if (app.fight().fighter(0).cooldown == 0) CHECK(redraw.bottom);
            }
            CHECK_EQ(app.fight().fighter(0).cooldown, 0);
        }
    }
}
