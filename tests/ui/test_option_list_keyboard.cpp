#include <vector>

#include "stubn/ui/keyboard.hpp"
#include "stubn/ui/option_list.hpp"
#include "test.hpp"

using namespace stubn;
using namespace stubn::ui;

namespace {
std::vector<OptionRow> rows(int n) {
    std::vector<OptionRow> r;
    for (int i = 0; i < n; ++i) r.push_back({"Option", "x"});
    r.push_back({"Start", "", true, true});
    return r;
}
}  // namespace

TEST(option_list_changes_values_with_dpad_and_activates_actions) {
    OptionList list({4, 30, 248, 140});
    auto r = rows(3);
    InputTracker in;
    auto e = list.update(in.next(kButtonRight, false), r);
    CHECK_EQ(e.row, 0);
    CHECK_EQ(e.delta, 1);
    list.update(in.next(0, false), r);
    e = list.update(in.next(kButtonLeft, false), r);
    CHECK_EQ(e.delta, -1);
    list.update(in.next(0, false), r);
    for (int i = 0; i < 3; ++i) {
        list.update(in.next(kButtonDown, false), r);
        list.update(in.next(0, false), r);
    }
    e = list.update(in.next(kButtonA, false), r);
    CHECK(e.activated);
    CHECK_EQ(e.row, 3);
}

TEST(option_list_touch_halves_and_scrolling) {
    OptionList list({4, 30, 248, 80});  // only 3 rows visible
    auto r = rows(9);
    CHECK_EQ(list.visibleRows(), 3);
    InputTracker in;
    const gfx::Rect row1 = list.rowRect(1);
    list.update(in.next(0, true, {row1.x + 5, row1.center().y}), r);
    auto e = list.update(in.next(0, false), r);
    CHECK_EQ(e.row, 1);
    CHECK_EQ(e.delta, -1);
    list.update(in.next(0, true, {row1.right() - 5, row1.center().y}), r);
    e = list.update(in.next(0, false), r);
    CHECK_EQ(e.delta, 1);
    list.update(in.next(0, true, list.scrollDownRect().center()), r);
    list.update(in.next(0, false), r);
    CHECK_EQ(list.scroll(), 3);
    // D-pad to the last row scrolls along.
    for (int i = 0; i < 20; ++i) {
        list.update(in.next(kButtonDown, false), r);
        list.update(in.next(0, false), r);
    }
    CHECK(list.focused() >= list.scroll() && list.focused() < list.scroll() + 3);
}

TEST(disabled_rows_do_nothing) {
    OptionList list({4, 30, 248, 140});
    std::vector<OptionRow> r{{"A", "x", false}};
    InputTracker in;
    CHECK_EQ(list.update(in.next(kButtonRight, false), r).row, -1);
}

TEST(keyboard_types_deletes_and_confirms) {
    Keyboard kb({4, 80, 242, 100}, 12);
    InputTracker in;
    // Tap Q (shifted: capital), then W (lower case after the first letter).
    kb.update(in.next(0, true, kb.keyRect(0, 0).center()));
    kb.update(in.next(0, false));
    kb.update(in.next(0, true, kb.keyRect(0, 1).center()));
    kb.update(in.next(0, false));
    CHECK_EQ(kb.text(), std::string("Qw"));
    // Umlaut via D-pad: from W, two steps left wrap to Ü (row 0, last column).
    for (int i = 0; i < 2; ++i) {
        kb.update(in.next(kButtonLeft, false));
        kb.update(in.next(0, false));
    }
    kb.update(in.next(kButtonA, false));
    kb.update(in.next(0, false));
    CHECK_EQ(kb.text(), std::string("Qwü"));
    kb.update(in.next(kButtonB, false));
    kb.update(in.next(0, false));
    CHECK_EQ(kb.text(), std::string("Qw"));  // the whole two-byte ü is removed
    auto r = kb.update(in.next(kButtonStart, false));
    CHECK(r.done);
}

TEST(keyboard_respects_max_length) {
    Keyboard kb({4, 80, 242, 100}, 3);
    InputTracker in;
    for (int i = 0; i < 6; ++i) {
        kb.update(in.next(kButtonA, false));
        kb.update(in.next(0, false));
    }
    CHECK(kb.text().size() <= 3);
}

TEST_MAIN()
