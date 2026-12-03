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
    return *kRoster[0];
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
    int painted = 0;
    for (int y = 0; y < 192; ++y) {
        for (int x = 2; x < 254; ++x) {
            // Pixel column c (scaled) right of the anchor maps to the one left of it.
            const int mirrored = 2 * 128 + kArtScale - 1 - x;
            CHECK_EQ(ca.pixel(x, y), cb.pixel(mirrored, y));
            painted += ca.pixel(x, y) != 0;
        }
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
        CHECK(stubn::gfx::measureText(font, language) <= App::titleButton(1).w - 8);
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
    tap(App::titleButton(0));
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
    app.update(t.next(ui::kButtonA, false));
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
    app.update(t.next(ui::kButtonDown, false));
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        app.update(t.next(0, false));
        app.update(t.next(ui::kButtonA, false));
    }
    CHECK(app.language() == Language::German);
    CHECK(app.screen() == App::Screen::Title);
}

TEST_MAIN()
