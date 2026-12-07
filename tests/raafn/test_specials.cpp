// Specials, the ultimate meter, combos, the character select and the CPU.

#include <string>

#include "app.hpp"
#include "fight.hpp"
#include "stubn/gfx/font.hpp"
#include "test.hpp"

using namespace raafn;
namespace ui = stubn::ui;

namespace {

Fight duelAt(int gap, const FighterArt& left = oetziArt, const FighterArt& right = laurinArt) {
    Fight fight(left, 0, right, 0);
    fight.fighter(0).x = 60;
    fight.fighter(1).x = 60 + gap;
    return fight;
}

/// Runs frames with player 0 doing `in` on the first frame and `hold` after.
Fight::Events run(Fight& fight, Intent in, int n, Intent other = {}, Intent hold = {}) {
    Fight::Events seen;
    for (int i = 0; i < n; ++i) {
        const Fight::Events ev = fight.update(i == 0 ? in : hold, other);
        for (int f = 0; f < 2; ++f) {
            if (ev.toFighter[f] != HitResult::None) seen.toFighter[f] = ev.toFighter[f];
            if (ev.landed[f] != Special::None) seen.landed[f] = ev.landed[f];
            if (ev.started[f] != Special::None) seen.started[f] = ev.started[f];
        }
    }
    return seen;
}

Intent special(bool low = false) {
    Intent in;
    in.special = true;
    in.crouch = low;
    return in;
}

}  // namespace

TEST(legends_have_their_own_specials) {
    CHECK(moveset(oetziArt).special == Special::Shard);
    CHECK(moveset(oetziArt).lowSpecial == Special::Axe);
    CHECK(moveset(oetziArt).ultimate == Special::Blizzard);
    CHECK(moveset(laurinArt).special == Special::Thread);
    CHECK(moveset(laurinArt).lowSpecial == Special::Cap);
    CHECK(moveset(laurinArt).ultimate == Special::Alpenglow);
}

TEST(icicle_flies_and_freezes) {
    Fight fight = duelAt(150);
    const auto ev = run(fight, special(), 60);
    CHECK(ev.started[0] == Special::Shard);
    CHECK(ev.toFighter[1] == HitResult::Hit);
    CHECK(ev.landed[1] == Special::Shard);
    CHECK(fight.fighter(1).health < kMaxHealth);
    // Frozen: the target cannot act for a while.
    Fight again = duelAt(150);
    run(again, special(), 36);
    CHECK(again.fighter(1).frozen > 0);
    Intent walk;
    walk.forward = true;
    const int x = again.fighter(1).x;
    run(again, Intent{}, 5, walk);
    CHECK_EQ(again.fighter(1).x, x);
}

TEST(icicle_can_be_ducked_jumped_or_blocked) {
    Intent duck;
    duck.crouch = true;
    Fight a = duelAt(150);
    run(a, special(), 60, duck);
    CHECK_EQ(a.fighter(1).health, kMaxHealth);
    Intent block;
    block.block = true;
    Fight b = duelAt(150);
    const auto ev = run(b, special(), 60, block);
    CHECK(ev.toFighter[1] == HitResult::Blocked);
    CHECK(b.fighter(1).health > kMaxHealth - 4);
    CHECK_EQ(b.fighter(1).frozen, 0);
}

TEST(only_one_icicle_at_a_time) {
    Fight fight = duelAt(190);
    run(fight, special(), 20);
    CHECK(fight.shot(0).active);
    const auto ev = run(fight, special(), 3);
    CHECK(ev.started[0] == Special::None);
}

TEST(ice_axe_lunges_and_catches_a_jump) {
    Fight fight = duelAt(95);
    Intent jump;
    jump.jump = true;
    const int x = fight.fighter(0).x;
    // The partner jumps just as the axe comes.
    fight.update(Intent{}, jump);
    for (int i = 0; i < 4; ++i) fight.update(Intent{}, Intent{});
    const auto ev = run(fight, special(true), 30);
    CHECK(ev.started[0] == Special::Axe);
    CHECK(fight.fighter(0).x > x);
    CHECK(ev.toFighter[1] == HitResult::Hit);
}

TEST(silk_thread_reaches_far_and_pulls_in) {
    Fight fight = duelAt(105, laurinArt, oetziArt);
    const int gap = fight.fighter(1).x - fight.fighter(0).x;
    const auto ev = run(fight, special(), 20);
    CHECK(ev.toFighter[1] == HitResult::Hit);
    CHECK(fight.fighter(1).x - fight.fighter(0).x < gap);
}

TEST(magic_cap_hides_and_reappears_behind) {
    Fight fight = duelAt(120, laurinArt, oetziArt);
    const auto ev = run(fight, special(true), 2);
    CHECK(ev.started[0] == Special::Cap);
    CHECK(fight.fighter(0).hidden > 0);
    CHECK(fight.fighter(0).x > fight.fighter(1).x);
    // A strike from under the cap reveals Laurin and hurts more.
    run(fight, Intent{}, 20);
    Intent punch;
    punch.punch = true;
    run(fight, punch, 20);
    CHECK_EQ(fight.fighter(0).hidden, 0);
    CHECK(fight.fighter(1).health <= kMaxHealth - kPunchDamage - 3);
}

TEST(meter_fills_by_fighting_and_powers_the_ultimate) {
    Fight fight = duelAt(kMinDistance);
    Intent ult;
    ult.ultimate = true;
    auto ev = run(fight, ult, 3);
    CHECK(ev.started[0] == Special::None);  // empty meter: nothing
    Intent punch;
    punch.punch = true;
    run(fight, punch, 20);
    CHECK(fight.fighter(0).meter > 0);
    CHECK(fight.fighter(1).meter > 0);  // taking hits charges too
    fight.fighter(0).meter = kMaxMeter;
    ev = run(fight, ult, 1);
    CHECK(ev.started[0] == Special::Blizzard);
    CHECK(fight.superFlash() > 0);
    CHECK_EQ(fight.fighter(0).meter, 0);
    const int health = fight.fighter(1).health;
    ev = run(fight, Intent{}, kSuperFlash + 2);
    CHECK(ev.landed[1] == Special::Blizzard);
    CHECK(fight.fighter(1).health <= health - 20);
    CHECK(fight.fighter(1).frozen > 0);
}

TEST(blocking_an_ultimate_only_chips) {
    Fight fight = duelAt(kMinDistance, laurinArt, oetziArt);
    fight.fighter(0).meter = kMaxMeter;
    fight.fighter(0).health = 50;
    Intent block;
    block.block = true;
    run(fight, Intent{}, 2, block, Intent{});
    Intent ult;
    ult.ultimate = true;
    const auto ev = run(fight, ult, kSuperFlash + 2, block);
    CHECK(ev.toFighter[1] == HitResult::Blocked);
    CHECK(fight.fighter(1).health >= kMaxHealth - 10);
    CHECK(fight.fighter(0).health > 50);  // the Alpenglow restores Laurin
}

TEST(punch_kick_special_chain_into_a_combo) {
    Fight fight = duelAt(kMinDistance + 4);
    Intent punch;
    punch.punch = true;
    Intent kick;
    kick.kick = true;
    fight.update(punch, Intent{});
    int hits = 0;
    int maxCombo = 0;
    for (int i = 0; i < 40; ++i) {
        // Press kick as soon as the punch landed (a real player mashes).
        const Intent in = fight.fighter(0).connected && fight.fighter(0).move == Move::Punch
                              ? kick
                              : Intent{};
        const auto ev = fight.update(in, Intent{});
        if (ev.toFighter[1] == HitResult::Hit) ++hits;
        if (fight.fighter(1).combo > maxCombo) maxCombo = fight.fighter(1).combo;
    }
    CHECK_EQ(hits, 2);
    CHECK_EQ(maxCombo, 2);
}

TEST(character_select_by_buttons_and_touch) {
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonA, false));
    CHECK(app.screen() == App::Screen::Select);
    app.update(t.next(ui::kButtonRight, false));
    app.update(t.next(0, false));
    CHECK_EQ(app.picked(), 1);
    app.update(t.next(ui::kButtonA, false));
    CHECK(app.screen() == App::Screen::Duel);
    CHECK(std::string(app.fight().fighter(0).art->id) == "laurin");
    CHECK(std::string(app.fight().fighter(1).art->id) == "oetzi");
    app.update(t.next(ui::kButtonStart, false));
    app.update(t.next(0, false));
    // Touch: the training room with Ötzi; B on the select returns to the title.
    const auto tap = [&](stubn::gfx::Rect r) {
        app.update(t.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
        app.update(t.next(0, false));
    };
    tap(App::titleButton(1));
    CHECK(app.screen() == App::Screen::Select);
    app.update(t.next(ui::kButtonB, false));
    CHECK(app.screen() == App::Screen::Title);
    app.update(t.next(0, false));
    tap(App::titleButton(1));
    tap(App::fighterCard(0));
    CHECK(app.screen() == App::Screen::Training);
    CHECK(std::string(app.fight().fighter(0).art->id) == "oetzi");
}

TEST(specials_and_super_work_by_touch) {
    App app;
    ui::InputTracker t;
    const auto tap = [&](stubn::gfx::Rect r) {
        app.update(t.next(0, true, {r.x + r.w / 2, r.y + r.h / 2}));
        app.update(t.next(0, false));
    };
    tap(App::titleButton(1));
    tap(App::fighterCard(0));
    for (int i = 0; i < 30; ++i) app.update(t.next(0, false));
    tap(App::padRect(Pad::Special));  // far away: the icicle
    for (int i = 0; i < 6; ++i) app.update(t.next(0, false));
    CHECK(app.fight().shot(0).active);
    for (int i = 0; i < 220; ++i) app.update(t.next(0, false));  // training refills the meter
    CHECK_EQ(app.fight().fighter(0).meter, kMaxMeter);
    tap(App::padRect(Pad::Super));
    CHECK(app.fight().superFlash() > 0);
}

TEST(cpu_uses_specials_and_its_ultimate) {
    App app;
    ui::InputTracker t;
    app.update(t.next(ui::kButtonA, false));
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonRight, false));  // play Laurin: the CPU is Ötzi
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));
    bool icicle = false;
    bool ultimate = false;
    for (int i = 0; i < 6000 && !app.duel().complete(); ++i) {
        // Stay back, so the CPU has a reason to throw.
        app.update(t.next(i % 200 < 100 ? std::uint32_t{ui::kButtonLeft} : 0u, false));
        icicle |= app.fight().shot(1).active;
        ultimate |= app.fight().superBy() == 1;
        if (app.duel().roundOver) {
            app.update(t.next(ui::kButtonA, false));
            app.update(t.next(0, false));
        }
    }
    CHECK(icicle);
    CHECK(ultimate);
}

TEST(new_labels_fit) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        const int pad = App::padRect(Pad::Special).w - 8;
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Special)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Super)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::ChooseFighter)) <= 160);
        for (Special s : {Special::Shard, Special::Axe, Special::Thread, Special::Cap,
                          Special::Blizzard, Special::Alpenglow}) {
            CHECK(stubn::gfx::measureText(font, specialName(lang, s)) <= 110);
            CHECK(stubn::gfx::measureText(font, specialName(lang, s)) * 2 <= 200);  // banner
        }
    }
}

TEST_MAIN()
