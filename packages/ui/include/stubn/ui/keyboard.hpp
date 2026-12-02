#pragma once

#include <string>
#include <string_view>

#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace stubn::ui {

/// On-screen keyboard for short texts such as player names. German layout
/// (QWERTZ with umlauts). D-pad moves, A types, B deletes, START confirms;
/// touch types directly. Text is UTF-8, limited to `maxBytes`.
class Keyboard {
public:
    struct Result {
        bool changed = false;
        bool done = false;  ///< OK pressed.
    };

    Keyboard(gfx::Rect area, std::size_t maxBytes);

    void setText(std::string_view text) { text_ = std::string(text); }
    const std::string& text() const { return text_; }

    Result update(const InputFrame& input);
    void draw(gfx::Canvas& canvas, std::string_view okLabel) const;

    /// Rectangle of the key at (row, column) — for tests.
    gfx::Rect keyRect(int row, int col) const;
    static constexpr int kRows = 4;
    static int columns(int row);

private:
    std::string_view keyLabel(int row, int col) const;
    Result press(int row, int col);
    void backspace();

    gfx::Rect area_;
    std::size_t maxBytes_;
    std::string text_;
    bool shift_ = true;
    int row_ = 0;
    int col_ = 0;
    int pressedRow_ = -1;
    int pressedCol_ = -1;
};

}  // namespace stubn::ui
