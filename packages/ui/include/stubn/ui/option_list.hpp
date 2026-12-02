#pragma once

#include <span>
#include <string>
#include <string_view>

#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace stubn::ui {

/// One row of an OptionList.
struct OptionRow {
    std::string label;
    std::string value;  ///< Empty for action rows (buttons).
    bool enabled = true;
    bool primary = false;  ///< Action row drawn as primary button.
};

/// A vertical, scrollable list of settings ("Label   ◀ value ▶") and action
/// rows, for configuration screens of any game.
///
/// D-pad Up/Down moves, Left/Right changes the focused value, A changes it
/// forward or activates an action row. Touch: tap the left half of a value
/// row to go back, the right half to go forward; tap an action row to
/// activate it; ▲/▼ arrows scroll when the list is longer than the area.
class OptionList {
public:
    struct Event {
        int row = -1;        ///< Row affected, or -1.
        int delta = 0;       ///< -1 / +1 for value rows.
        bool activated = false;  ///< Action row pressed.
        bool changed = false;    ///< Redraw needed.
    };

    explicit OptionList(gfx::Rect area, int rowHeight = 24, int gap = 3);

    Event update(const InputFrame& input, std::span<const OptionRow> rows);
    void draw(gfx::Canvas& canvas, std::span<const OptionRow> rows) const;

    int focused() const { return focused_; }
    void setFocused(int row, int count);
    int scroll() const { return scroll_; }
    /// Screen rectangle of a row (may be outside the area when scrolled out).
    gfx::Rect rowRect(int row) const;
    gfx::Rect scrollUpRect() const;
    gfx::Rect scrollDownRect() const;
    int visibleRows() const;

private:
    void keepVisible(int count);
    int hit(gfx::Point p, int count) const;

    gfx::Rect area_;
    int rowHeight_;
    int gap_;
    int focused_ = 0;
    int scroll_ = 0;
    int pressedRow_ = -1;
    bool touchOnRow_ = false;
};

}  // namespace stubn::ui
