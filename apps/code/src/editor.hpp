#pragma once

// Text buffer with a cursor for the code editor. Lines are UTF-8; the
// cursor column is a byte offset that always sits on a character boundary.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace scode {

class TextBuffer {
public:
    static constexpr std::size_t kMaxLines = 400;
    /// Characters (code points) per line: what fits on the top screen.
    static constexpr std::size_t kMaxColumns = 38;

    TextBuffer() : lines_(1) {}

    void setText(std::string_view text);
    std::string text() const;

    const std::vector<std::string>& lines() const { return lines_; }
    int row() const { return row_; }
    /// Byte offset of the cursor in the current line.
    std::size_t col() const { return col_; }
    /// Cursor column in characters (for drawing).
    int column() const;

    /// Inserts a character or short UTF-8 string at the cursor. Returns false
    /// if the line is full.
    bool insert(std::string_view s);
    /// Splits the line at the cursor, keeping the indentation (one step
    /// deeper after a line that opens a block).
    bool newline();
    /// Deletes the character before the cursor, joining lines at column 0.
    void backspace();

    void left();
    void right();
    void up();
    void down();
    void home();
    void end();
    void moveTo(int row, int column);

private:
    std::vector<std::string> lines_;
    int row_ = 0;
    std::size_t col_ = 0;
    int wantColumn_ = 0;  ///< Remembered column for up/down.
};

/// Number of characters (code points) in a UTF-8 string.
std::size_t charCount(std::string_view s);
/// Byte offset of character `column` in `s` (clamped to the end).
std::size_t byteOffset(std::string_view s, int column);

}  // namespace scode
