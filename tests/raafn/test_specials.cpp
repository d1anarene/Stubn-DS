// Specials, the ultimate meter, combos, the character select and the CPU.

#include <string>

#include "app.hpp"
#include "fight.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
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
    Fight fight = duelAt(71);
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
    Fight fight = duelAt(79, laurinArt, oetziArt);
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

TEST(every_super_animates_before_impact_without_advancing_the_opponent) {
    for (int i = 0; i < kLegendCount; ++i) {
        Fight fight = duelAt(110, legendArt(i));
        Fighter& caster = fight.fighter(0);
        const Fighter& target = fight.fighter(1);
        caster.meter = kMaxMeter;
        Intent input;
        input.ultimate = true;
        fight.update(input, {});
        const auto targetTick = target.moveTick;
        const auto* last = caster.frame().pixels;
        int transitions = 0;
        for (int tick = 1; tick < kSuperFlash; ++tick) {
            fight.update({}, {});
            CHECK(caster.move == Move::Super);
            CHECK_EQ(target.moveTick, targetTick);
            CHECK_EQ(target.health, kMaxHealth);
            if (caster.frame().pixels != last) ++transitions;
            last = caster.frame().pixels;
        }
        CHECK(transitions >= 3);
        const auto impact = fight.update({}, {});
        CHECK(impact.landed[1] == legend(i).moves.ultimate);
        CHECK(caster.move != Move::Super);
        CHECK(fight.effectTicks() > 0);
    }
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
        const Intent in =
            fight.fighter(0).connected && fight.fighter(0).move == Move::Punch ? kick : Intent{};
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
    // The CPU sends the roster in turn, never the own legend.
    CHECK(std::string(app.fight().fighter(1).art->id) == "hofer");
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
    tap(App::fighterCard(0));  // the first tap picks, the second fights
    CHECK(app.screen() == App::Screen::Select);
    CHECK_EQ(app.picked(), 0);
    tap(App::fighterCard(0));
    CHECK(app.screen() == App::Screen::Training);
    CHECK(std::string(app.fight().fighter(0).art->id) == "oetzi");
    // The grid: down moves a row, "Select" confirms.
    app.update(t.next(ui::kButtonStart, false));
    app.update(t.next(0, false));
    tap(App::titleButton(1));
    app.update(t.next(ui::kButtonDown, false));
    app.update(t.next(0, false));
    CHECK_EQ(app.picked(), 4);
    tap(App::selectButton());
    CHECK(std::string(app.fight().fighter(0).art->id) == "hexe");
}

TEST(every_legend_has_art_names_and_specials) {
    for (int i = 0; i < kLegendCount; ++i) {
        const Legend& l = legend(i);
        CHECK(std::string(legendArt(i).id) == l.id);
        CHECK(&legendOf(legendArt(i)) == &l);
        CHECK(specialSpec(l.moves.special).kind != SpecialKind::None);
        CHECK(!isUltimate(l.moves.special));
        CHECK(specialSpec(l.moves.lowSpecial).kind != SpecialKind::None);
        CHECK(!isUltimate(l.moves.lowSpecial));
        CHECK(isUltimate(l.moves.ultimate));
        for (int lang = 0; lang < static_cast<int>(Language::Count); ++lang)
            CHECK(fighterName(static_cast<Language>(lang), l.id) != std::string_view(l.id) ||
                  std::string(l.id) != "hexe");
    }
}

TEST(cpu_of_every_legend_uses_its_specials_and_ultimate) {
    for (int i = 0; i < kLegendCount; ++i) {
        Fight fight(oetziArt, 0, legendArt(i), 0);
        Duel duel;
        const Moveset& m = legend(i).moves;
        bool special = false, ultimate = false;
        for (int n = 0; n < 5000 && !(special && ultimate); ++n) {
            // The player walks to and fro and punches now and then.
            Intent p;
            p.forward = n % 300 < 120;
            p.back = n % 300 >= 200;
            p.punch = n % 97 == 0;
            const auto ev = fight.update(p, duel.opponent(fight));
            special |= ev.started[1] == m.special || ev.started[1] == m.lowSpecial;
            ultimate |= ev.started[1] == m.ultimate;
            for (int f = 0; f < 2; ++f) {  // keep the fight going
                if (fight.fighter(f).knockedOut()) fight.fighter(f).start(Move::Idle);
                if (fight.fighter(f).health < 30) fight.fighter(f).health = kMaxHealth;
            }
        }
        CHECK(special);
        CHECK(ultimate);
    }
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
    app.update(t.next(ui::kButtonRight, false));  // play Laurin: the CPU is Hofer
    app.update(t.next(0, false));
    app.update(t.next(ui::kButtonA, false));
    CHECK(std::string(app.fight().fighter(1).art->id) == "hofer");
    bool icicle = false;
    bool ultimate = false;
    for (int i = 0; i < 6000 && !app.duel().complete(); ++i) {
        // Stay back, so the CPU has a reason to reach out with the sabre,
        // and block, so the rounds last until its meter is full.
        app.update(t.next(i % 200 < 100 ? std::uint32_t{ui::kButtonLeft} : ui::kButtonR, false));
        icicle |= app.fight().fighter(1).special == Special::Sabre;
        ultimate |= app.fight().superBy() == 1;
        if (app.duel().roundOver) {
            app.update(t.next(ui::kButtonA, false));
            app.update(t.next(0, false));
        }
    }
    CHECK(icicle);
    CHECK(ultimate);
}

TEST(move_list_accepts_touch_and_buttons_without_selecting_a_hidden_card) {
    App app;
    ui::InputTracker input;
    app.update(input.next(ui::kButtonA, false));
    app.update(input.next(0, false));
    const auto button = App::movesButton();
    app.update(input.next(0, true, {button.x + 5, button.y + 5}));
    app.update(input.next(0, false));
    const auto card = App::fighterCard(0);
    app.update(input.next(0, true, {card.x + 5, card.y + 5}));
    CHECK(app.screen() == App::Screen::Select);
    app.update(input.next(ui::kButtonRight, false));
    CHECK_EQ(app.picked(), 1);
    app.update(input.next(ui::kButtonB, false));
    CHECK(app.screen() == App::Screen::Select);
    app.update(input.next(ui::kButtonX, false));
    app.update(input.next(ui::kButtonA, false));
    CHECK(app.screen() == App::Screen::Duel);
    CHECK(app.fight().fighter(0).art == &laurinArt);
}

TEST(profile_text_fits_both_ds_screens) {
    const auto& font = gfx::fonts::stubnSans();
    auto fits = [&](std::string_view text, int width, int lines) {
        const auto wrapped = gfx::wrapText(font, text, width);
        CHECK(!text.empty());
        CHECK(gfx::measureText(font, wrapped) <= width);
        CHECK(gfx::countLines(wrapped) <= lines);
        for (std::size_t pos = 0; pos < text.size();) {
            const auto cp = gfx::decodeUtf8(text, pos);
            CHECK(cp == U' ' || font.find(cp) != nullptr);
        }
    };
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const auto lang = static_cast<Language>(l);
        for (int i = 0; i < kLegendCount; ++i) {
            fits(fighterBio(lang, i), 146, 5);
            const auto& m = legend(i).moves;
            for (Special s : {m.special, m.lowSpecial, m.ultimate})
                fits(specialDescription(lang, s), 236, 2);
        }
    }
}

TEST(new_labels_fit) {
    const auto& font = stubn::gfx::fonts::stubnSans();
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        const int pad = App::padRect(Pad::Special).w - 8;
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Special)) <= pad);
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Super)) <= pad - 14);  // badge
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::Special)) <= pad - 14);
        for (Text t : {Text::LowPunch, Text::LowKick, Text::Jump, Text::Crouch}) {
            const Pad where = t == Text::Jump     ? Pad::Jump
                              : t == Text::Crouch ? Pad::Crouch
                                                  : Pad::LowPunch;
            CHECK(stubn::gfx::measureText(font, tr(lang, t)) <= App::padRect(where).w - 6);
        }
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::ChooseFighter)) <= 160);
        for (int s = 1; s < kSpecialCount; ++s) {
            const auto name = specialName(lang, static_cast<Special>(s));
            CHECK(!name.empty());
            CHECK(stubn::gfx::measureText(font, name) <= 110);  // select panel
            for (std::size_t pos = 0; pos < name.size();) {
                const char32_t cp = stubn::gfx::decodeUtf8(name, pos);
                CHECK(cp == U' ' || font.find(cp) != nullptr);
            }
        }
        for (int i = 0; i < kLegendCount; ++i) {
            const auto name = fighterName(lang, legend(i).id);
            CHECK(stubn::gfx::measureText(font, name) <= 114);  // select panel at 1x
            for (std::size_t pos = 0; pos < name.size();) {
                const char32_t cp = stubn::gfx::decodeUtf8(name, pos);
                CHECK(cp == U' ' || font.find(cp) != nullptr);
            }
        }
        CHECK(stubn::gfx::measureText(font, tr(lang, Text::NextRival)) <= 160);
    }
}

TEST_MAIN()

TEST(regular_special_visuals_follow_their_own_clips_and_keep_combat_timing) {
    for (int i = 0; i < kLegendCount; ++i) {
        const auto& art = legendArt(i);
        for (bool low : {false, true}) {
            const auto move = low ? moveset(art).lowSpecial : moveset(art).special;
            // A missed lunge stays live across its active frames. Test first-frame
            // contact in range, where attackDone must latch on the first hit.
            const bool lunge = specialSpec(move).kind == SpecialKind::Lunge;
            Fight fight = duelAt(lunge ? kMinDistance : 130, art);
            const auto& visual = art.move(low ? Move::LowSpecial : Move::Special).clip;
            const auto& combat = art.move(specialSpec(move).pose);
            CHECK(visual.count >= 3);
            CHECK(!visual.loop);
            CHECK(fight.update(special(low), {}).started[0] == move);
            const auto& fighter = fight.fighter(0);
            CHECK(&fighter.frame() == visual.frames);
            const bool attack = isAttack(fighter.move);
            if (attack) CHECK_EQ(clipLength(visual), clipLength(combat.clip));
            const auto ticks = move == Special::Burrow ? 12u : clipLength(visual);
            for (unsigned t = 1; t < ticks; ++t) {
                fight.update({}, {});
                CHECK(&fighter.frame() == &visual.frames[stubn::gfx::clipFrame(visual, t)]);
                if (attack)
                    CHECK(fighter.attackDone ==
                          (stubn::gfx::clipFrame(combat.clip, t) >= combat.activeFrame));
            }
        }
    }
}

TEST(fanes_shield_survives_releasing_the_special_and_repels_low_attacks) {
    const auto& dolasilla = legendArt(6);
    auto fight = duelAt(kMinDistance, dolasilla);
    const int duration = specialSpec(Special::Shield).stun;
    Intent down;
    down.crouch = true;
    run(fight, special(true), 6, {}, down);
    run(fight, {}, 6);
    CHECK_EQ(fight.fighter(0).shield, duration - 11);
    Intent sweep;
    sweep.kick = sweep.crouch = true;
    fight.update({}, sweep);
    const auto ev = run(fight, {}, 10);
    CHECK(ev.toFighter[0] == HitResult::Blocked);
    CHECK_EQ(fight.fighter(0).health, kMaxHealth);
    CHECK(fight.fighter(1).stun > 0);
    run(fight, {}, duration - 23);
    CHECK_EQ(fight.fighter(0).shield, 1);
    fight.update({}, {});
    CHECK_EQ(fight.fighter(0).shield, 0);
    CHECK(fight.fighter(0).move == Move::Idle);
    fight = duelAt(100, dolasilla);
    fight.update(special(true), {});
    Intent walk;
    walk.forward = true;
    fight.update(walk, {});
    CHECK_EQ(fight.fighter(0).shield, 0);
}
