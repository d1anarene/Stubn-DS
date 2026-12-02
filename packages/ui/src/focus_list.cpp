#include "stubn/ui/focus_list.hpp"

namespace stubn::ui {

namespace {

int hitTest(std::span<const gfx::Rect> items, gfx::Point p) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].contains(p)) return static_cast<int>(i);
    }
    return -1;
}

}  // namespace

FocusList::FocusList(int count, Axis axis) : count_(count), axis_(axis) {}

void FocusList::setFocused(int index) {
    if (index >= 0 && index < count_) focused_ = index;
}

FocusList::Result FocusList::update(const InputFrame& input, std::span<const gfx::Rect> items) {
    Result result;
    const int before = focused_;
    const int pressedBefore = pressed_;

    // Touch takes priority: while the stylus is down, keys don't move focus.
    if (input.touchPressed) {
        touchOrigin_ = hitTest(items, input.touch);
        if (touchOrigin_ >= 0) focused_ = touchOrigin_;
    }
    if (touchOrigin_ >= 0) {
        bool inside = items[static_cast<std::size_t>(touchOrigin_)].contains(input.touch);
        if (input.touching) {
            pressed_ = inside ? touchOrigin_ : -1;
        } else if (input.touchReleased) {
            if (inside) result.activated = touchOrigin_;
            pressed_ = -1;
            touchOrigin_ = -1;
        }
    } else if (!input.touching && count_ > 0) {
        const std::uint32_t prev = axis_ == Axis::Vertical ? kButtonUp : kButtonLeft;
        const std::uint32_t next = axis_ == Axis::Vertical ? kButtonDown : kButtonRight;
        if (input.isRepeated(prev)) focused_ = (focused_ + count_ - 1) % count_;
        if (input.isRepeated(next)) focused_ = (focused_ + 1) % count_;
        if (focused_ != before) pressed_ = -1;

        if (input.isPressed(kButtonA)) {
            pressed_ = focused_;
            result.activated = focused_;
        } else if (!input.isHeld(kButtonA)) {
            pressed_ = -1;
        }
    }

    result.changed = result.activated >= 0 || focused_ != before || pressed_ != pressedBefore;
    return result;
}

}  // namespace stubn::ui
