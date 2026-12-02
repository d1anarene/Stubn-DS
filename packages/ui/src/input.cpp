#include "stubn/ui/input.hpp"

namespace stubn::ui {

InputFrame InputTracker::next(std::uint32_t heldButtons, bool touching, gfx::Point touch) {
    InputFrame f;
    f.held = heldButtons;
    f.pressed = heldButtons & ~previous_;
    f.released = previous_ & ~heldButtons;
    f.repeated = f.pressed;
    f.touching = touching;
    f.touchPressed = touching && !wasTouching_;
    f.touchReleased = !touching && wasTouching_;
    if (touching) lastTouch_ = touch;
    f.touch = lastTouch_;
    previous_ = heldButtons;
    wasTouching_ = touching;
    return f;
}

}  // namespace stubn::ui
