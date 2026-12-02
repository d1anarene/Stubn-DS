#include <vector>

#include "stubn/gfx/font.hpp"
#include "stubn/ui/coach.hpp"
#include "test.hpp"

using namespace stubn;
using namespace stubn::ui;

TEST(wrap_text_respects_width_and_newlines) {
    const auto& f = gfx::fonts::stubnSans();
    std::string w = gfx::wrapText(f, "eins zwei drei vier fuenf sechs", 60);
    int lines = gfx::countLines(w);
    CHECK(lines >= 2);
    CHECK(gfx::measureText(f, w) <= 60);
    CHECK_EQ(gfx::wrapText(f, "a\nb", 100), std::string("a\nb"));
    // An overlong word stays whole on its own line.
    CHECK_EQ(gfx::wrapText(f, "Donaudampfschiff x", 20), std::string("Donaudampfschiff\nx"));
}

TEST(coach_queue_shows_messages_in_order_and_dismisses) {
    Coach coach;
    InputTracker in;
    CHECK(!coach.active());
    coach.say({"A", "first", {}});
    coach.say({"B", "second", {}});
    CHECK(coach.active());
    CHECK_EQ(coach.current()->body, std::string("first"));
    CHECK(coach.update(in.next(kButtonA, false)).dismissed);
    CHECK_EQ(coach.current()->body, std::string("second"));
    coach.update(in.next(0, false));
    CHECK(coach.update(in.next(kButtonB, false)).dismissed);
    CHECK(!coach.active());
}

TEST(coach_tap_must_start_while_message_is_visible) {
    Coach coach;
    InputTracker in;
    in.next(0, true, {10, 10});  // a tap already in progress ...
    coach.say({"", "hello", {}});
    CHECK(!coach.update(in.next(0, false)).dismissed);  // ... its release doesn't count
    coach.update(in.next(0, true, {10, 10}));
    CHECK(coach.update(in.next(0, false)).dismissed);
}

TEST(say_once_only_queues_the_first_time) {
    Coach coach;
    CHECK(coach.sayOnce(7, {"", "tip", {}}));
    CHECK(!coach.sayOnce(7, {"", "tip", {}}));
    CHECK(coach.seen(7));
    coach.resetSeen();
    CHECK(!coach.seen(7));
}

TEST(coach_panel_draws_inside_its_rect) {
    std::vector<gfx::Color> px(256 * 192, 0);
    gfx::Canvas c(px.data(), 256, 192);
    drawCoachPanel(c, {20, 20, 200, 80}, {"Titel", "Ein etwas längerer Text, der umbrochen werden muss.", {}}, "Weiter");
    CHECK_EQ(c.pixel(5, 5), gfx::Color{0});
    CHECK(c.pixel(100, 50) != 0);
    CHECK_EQ(c.pixel(230, 120), gfx::Color{0});
}

TEST_MAIN()
