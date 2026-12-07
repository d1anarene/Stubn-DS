// The code editor's text buffer.

#include <string>

#include "editor.hpp"
#include "test.hpp"

using namespace scode;

TEST(typing_and_newline_keep_indentation) {
    TextBuffer b;
    b.insert("for i = 1 to 3");
    b.newline();
    CHECK_EQ(b.row(), 1);
    CHECK_EQ(b.lines()[1], std::string("  "));  // one step deeper after `for`
    b.insert("print i");
    b.newline();
    CHECK_EQ(b.lines()[2], std::string("  "));  // same depth
    CHECK_EQ(b.text(), std::string("for i = 1 to 3\n  print i\n  "));
}

TEST(newline_splits_and_backspace_joins) {
    TextBuffer b;
    b.setText("abcdef");
    b.moveTo(0, 3);
    b.newline();
    CHECK_EQ(b.text(), std::string("abc\ndef"));
    CHECK_EQ(b.row(), 1);
    CHECK_EQ(b.column(), 0);
    b.backspace();
    CHECK_EQ(b.text(), std::string("abcdef"));
    CHECK_EQ(b.column(), 3);
}

TEST(utf8_characters_move_as_one) {
    TextBuffer b;
    b.insert("aä");
    CHECK_EQ(b.column(), 2);
    b.left();
    CHECK_EQ(b.column(), 1);
    b.right();
    b.backspace();
    CHECK_EQ(b.text(), std::string("a"));
    CHECK_EQ(charCount("Grüß"), 4u);
    CHECK_EQ(byteOffset("Grüß", 3), 4u);
}

TEST(lines_are_limited) {
    TextBuffer b;
    std::string full(TextBuffer::kMaxColumns, 'x');
    CHECK(b.insert(full));
    CHECK(!b.insert("y"));
    b.setText(std::string(100, 'z') + "\nshort");
    CHECK_EQ(b.lines()[0].size(), TextBuffer::kMaxColumns);
    CHECK_EQ(b.lines().size(), 2u);
    // Joining two long lines would overflow: backspace does nothing.
    b.setText(full + "\n" + full);
    b.moveTo(1, 0);
    b.backspace();
    CHECK_EQ(b.lines().size(), 2u);
}

TEST(cursor_moves_across_lines) {
    TextBuffer b;
    b.setText("long line\nab\nlonger line");
    b.moveTo(0, 7);
    b.down();
    CHECK_EQ(b.column(), 2);  // clamped
    b.down();
    CHECK_EQ(b.column(), 7);  // remembered column
    b.up();
    b.up();
    b.up();
    CHECK_EQ(b.row(), 0);
    b.home();
    b.left();
    CHECK_EQ(b.row(), 0);
    b.moveTo(1, 2);
    b.right();
    CHECK_EQ(b.row(), 2);
    CHECK_EQ(b.column(), 0);
    b.left();
    CHECK_EQ(b.row(), 1);
    CHECK_EQ(b.column(), 2);
    b.moveTo(99, 99);
    CHECK_EQ(b.row(), 2);
    b.end();
    CHECK_EQ(b.column(), 11);
}

TEST_MAIN()
