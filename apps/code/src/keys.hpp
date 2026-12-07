#pragma once

// On-screen keyboard for code: digits, lower-case letters, the operators
// Zirbl uses and cursor keys. D-pad moves the focus, A types, touch types
// directly.

#include <string_view>

#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace scode {

namespace gfx = stubn::gfx;

class CodeKeys {
public:
    enum class Action { None, Type, Shift, Space, Enter, Delete, Left, Up, Down, Right };

    struct Result {
        Action action = Action::None;
        std::string_view text;  ///< For Type.
        bool redraw = false;
    };

    static constexpr int kRows = 5;
    static constexpr int kColumns = 12;

    explicit CodeKeys(gfx::Rect area) : area_(area) {}

    /// D-pad focus, A and touch. The caller decides whether the D-pad goes
    /// to the keyboard (`dpad`).
    Result update(const stubn::ui::InputFrame& in, bool dpad);
    void draw(gfx::Canvas& canvas) const;

    bool shifted() const { return shift_; }
    void setShift(bool on) { shift_ = on; }
    /// After typing a letter the one-shot shift turns itself off.
    void typed() { shift_ = false; }

    /// Key at (row, column); columns of the bottom row are its keys in
    /// order (Aa, space, enter, delete, left, up, down, right).
    gfx::Rect keyRect(int row, int col) const;
    static int columns(int row) { return row < kRows - 1 ? kColumns : 8; }

private:
    Result press(int row, int col) const;
    std::string_view label(int row, int col) const;
    int hit(gfx::Point p, int& col) const;

    gfx::Rect area_;
    bool shift_ = false;
    int row_ = 1;
    int col_ = 0;
    int pressedRow_ = -1;
    int pressedCol_ = -1;
};

}  // namespace scode
