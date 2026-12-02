#pragma once

#include <span>

#include "stubn/gfx/geometry.hpp"
#include "stubn/ui/input.hpp"

namespace stubn::ui {

/// Navigation state for a linear group of tappable items (a menu, a row of
/// buttons). Handles both input methods with identical results:
///
/// * D-pad moves the focus along the list's axis (wrapping around), A
///   activates the focused item.
/// * Touch presses an item; lifting the stylus over the same item activates
///   it, sliding off cancels — like buttons on a phone.
///
/// The item rectangles are passed in on every update so layouts can change.
class FocusList {
public:
    enum class Axis { Vertical, Horizontal };

    struct Result {
        int activated = -1;    ///< Index activated this frame, or -1.
        bool changed = false;  ///< Visual state changed; redraw needed.
    };

    explicit FocusList(int count, Axis axis = Axis::Vertical);

    Result update(const InputFrame& input, std::span<const gfx::Rect> items);

    int count() const { return count_; }
    int focused() const { return focused_; }
    /// Item currently held down (by stylus or the A button), or -1.
    int pressed() const { return pressed_; }

    void setFocused(int index);

private:
    int count_;
    Axis axis_;
    int focused_ = 0;
    int pressed_ = -1;
    int touchOrigin_ = -1;
};

}  // namespace stubn::ui
