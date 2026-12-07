#include "stubn/ui/focus_list.hpp"

#include "stubn/audio/audio.hpp"

namespace stubn::ui {

namespace {

int hitTest(std::span<const gfx::Rect> items, gfx::Point p) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].contains(p)) return static_cast<int>(i);
    }
    return -1;
}

}  // namespace

FocusList::FocusList(int count, Axis axis, int columns)
    : count_(count), axis_(axis), columns_(columns < 1 ? 1 : columns) {}

void FocusList::setCount(int count) {
    count_ = count < 0 ? 0 : count;
    if (focused_ >= count_) focused_ = count_ > 0 ? count_ - 1 : 0;
    pressed_ = -1;
    touchOrigin_ = -1;
}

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
        auto step = [&](int delta) { focused_ = ((focused_ + delta) % count_ + count_) % count_; };
        if (axis_ == Axis::Vertical) {
            if (input.isRepeated(kButtonUp)) step(-1);
            if (input.isRepeated(kButtonDown)) step(1);
        } else {
            if (input.isRepeated(kButtonLeft)) step(-1);
            if (input.isRepeated(kButtonRight)) step(1);
        }
        if (axis_ == Axis::Grid) {
            if (input.isRepeated(kButtonUp)) step(-columns_);
            if (input.isRepeated(kButtonDown)) step(columns_);
        }
        if (focused_ != before) {
            pressed_ = -1;
            audio::cue(audio::Cue::Move);  // moving with the D-pad clicks softly
        }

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
