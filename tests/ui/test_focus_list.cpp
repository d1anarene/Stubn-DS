#include <array>

#include "stubn/ui/focus_list.hpp"
#include "test.hpp"

using namespace stubn::ui;
using stubn::gfx::Rect;

namespace {
const std::array<Rect, 3> kItems{{{0, 0, 100, 20}, {0, 30, 100, 20}, {0, 60, 100, 20}}};
}

TEST(dpad_moves_focus_and_wraps) {
    FocusList list(3);
    InputTracker in;
    CHECK_EQ(list.focused(), 0);
    list.update(in.next(kButtonDown, false), kItems);
    CHECK_EQ(list.focused(), 1);
    list.update(in.next(0, false), kItems);
    list.update(in.next(kButtonUp, false), kItems);
    list.update(in.next(0, false), kItems);
    list.update(in.next(kButtonUp, false), kItems);
    CHECK_EQ(list.focused(), 2);
}

TEST(horizontal_list_uses_left_right) {
    FocusList list(3, FocusList::Axis::Horizontal);
    InputTracker in;
    list.update(in.next(kButtonDown, false), kItems);
    CHECK_EQ(list.focused(), 0);
    list.update(in.next(kButtonRight, false), kItems);
    CHECK_EQ(list.focused(), 1);
}

TEST(a_button_activates_focused_item_on_press) {
    FocusList list(3);
    InputTracker in;
    list.update(in.next(kButtonDown, false), kItems);
    list.update(in.next(0, false), kItems);
    auto r = list.update(in.next(kButtonA, false), kItems);
    CHECK_EQ(r.activated, 1);
    CHECK_EQ(list.pressed(), 1);
    r = list.update(in.next(kButtonA, false), kItems);  // held: no repeat activation
    CHECK_EQ(r.activated, -1);
    r = list.update(in.next(0, false), kItems);
    CHECK_EQ(list.pressed(), -1);
    CHECK(r.changed);
}

TEST(tap_activates_on_release_inside) {
    FocusList list(3);
    InputTracker in;
    auto r = list.update(in.next(0, true, {50, 65}), kItems);
    CHECK_EQ(r.activated, -1);
    CHECK_EQ(list.pressed(), 2);
    CHECK_EQ(list.focused(), 2);
    r = list.update(in.next(0, false), kItems);
    CHECK_EQ(r.activated, 2);
    CHECK_EQ(list.pressed(), -1);
}

TEST(sliding_off_cancels_tap) {
    FocusList list(3);
    InputTracker in;
    list.update(in.next(0, true, {50, 5}), kItems);
    list.update(in.next(0, true, {50, 25}), kItems);  // gap between items
    CHECK_EQ(list.pressed(), -1);
    auto r = list.update(in.next(0, false), kItems);
    CHECK_EQ(r.activated, -1);
}

TEST(sliding_back_on_restores_press) {
    FocusList list(3);
    InputTracker in;
    list.update(in.next(0, true, {50, 5}), kItems);
    list.update(in.next(0, true, {150, 5}), kItems);
    list.update(in.next(0, true, {50, 6}), kItems);
    CHECK_EQ(list.pressed(), 0);
    CHECK_EQ(list.update(in.next(0, false), kItems).activated, 0);
}

TEST(sliding_onto_another_item_does_not_activate_it) {
    FocusList list(3);
    InputTracker in;
    list.update(in.next(0, true, {50, 5}), kItems);
    list.update(in.next(0, true, {50, 35}), kItems);
    CHECK_EQ(list.pressed(), -1);
    CHECK_EQ(list.update(in.next(0, false), kItems).activated, -1);
}

TEST(tap_outside_items_does_nothing) {
    FocusList list(3);
    InputTracker in;
    auto r = list.update(in.next(0, true, {200, 5}), kItems);
    CHECK(!r.changed);
    r = list.update(in.next(0, false), kItems);
    CHECK_EQ(r.activated, -1);
}

TEST(keys_are_ignored_while_touching) {
    FocusList list(3);
    InputTracker in;
    list.update(in.next(0, true, {200, 5}), kItems);
    auto r = list.update(in.next(kButtonDown | kButtonA, true, {200, 5}), kItems);
    CHECK_EQ(list.focused(), 0);
    CHECK_EQ(r.activated, -1);
}

TEST(input_tracker_reports_edges_and_last_touch) {
    InputTracker in;
    InputFrame f = in.next(kButtonA, true, {10, 20});
    CHECK(f.isPressed(kButtonA));
    CHECK(f.touchPressed);
    f = in.next(0, false);
    CHECK((f.released & kButtonA) != 0);
    CHECK(f.touchReleased);
    CHECK_EQ(f.touch, (stubn::gfx::Point{10, 20}));
}

TEST(grid_moves_by_rows_and_columns) {
    std::array<Rect, 9> grid{};
    for (int i = 0; i < 9; ++i) grid[static_cast<std::size_t>(i)] = {(i % 3) * 30, (i / 3) * 30, 25, 25};
    FocusList list(9, FocusList::Axis::Grid, 3);
    InputTracker in;
    list.update(in.next(kButtonDown, false), grid);
    CHECK_EQ(list.focused(), 3);
    list.update(in.next(kButtonRight, false), grid);
    CHECK_EQ(list.focused(), 4);
    list.update(in.next(0, false), grid);
    list.update(in.next(kButtonUp, false), grid);
    list.update(in.next(0, false), grid);
    list.update(in.next(kButtonUp, false), grid);
    CHECK_EQ(list.focused(), 7);  // wraps around
    CHECK_EQ(list.update(in.next(0, true, {35, 65}), grid).activated, -1);
    CHECK_EQ(list.update(in.next(0, false), grid).activated, 7);
}

TEST(set_count_clamps_focus) {
    FocusList list(5, FocusList::Axis::Horizontal);
    list.setFocused(4);
    list.setCount(3);
    CHECK_EQ(list.focused(), 2);
    list.setCount(0);
    CHECK_EQ(list.focused(), 0);
    InputTracker in;
    auto r = list.update(in.next(kButtonRight | kButtonA, false), {});
    CHECK_EQ(r.activated, -1);
}

TEST_MAIN()
