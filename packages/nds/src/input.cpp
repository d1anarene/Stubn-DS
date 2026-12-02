#include "stubn/nds/input.hpp"

#include <nds.h>

namespace stubn::nds {

namespace {
constexpr bool same(ui::Button ours, KEYPAD_BITS theirs) {
    return static_cast<std::uint32_t>(ours) == static_cast<std::uint32_t>(theirs);
}
}  // namespace

static_assert(same(ui::kButtonA, KEY_A) && same(ui::kButtonB, KEY_B) &&
                  same(ui::kButtonSelect, KEY_SELECT) && same(ui::kButtonStart, KEY_START) &&
                  same(ui::kButtonRight, KEY_RIGHT) && same(ui::kButtonLeft, KEY_LEFT) &&
                  same(ui::kButtonUp, KEY_UP) && same(ui::kButtonDown, KEY_DOWN) &&
                  same(ui::kButtonR, KEY_R) && same(ui::kButtonL, KEY_L) &&
                  same(ui::kButtonX, KEY_X) && same(ui::kButtonY, KEY_Y),
              "stubn::ui::Button must mirror libnds KEYPAD_BITS");

InputReader::InputReader() {
    // Delay and rate in scanKeys() calls (frames): ~1/4 s, then 10 per second.
    keysSetRepeat(15, 6);
}

ui::InputFrame InputReader::read() {
    scanKeys();
    const std::uint32_t held = keysHeld();
    const std::uint32_t down = keysDown();
    const std::uint32_t up = keysUp();

    ui::InputFrame f;
    f.held = held & ui::kAllButtons;
    f.pressed = down & ui::kAllButtons;
    f.released = up & ui::kAllButtons;
    f.repeated = keysDownRepeat() & ui::kAllButtons;
    f.touching = (held & KEY_TOUCH) != 0;
    f.touchPressed = (down & KEY_TOUCH) != 0;
    f.touchReleased = (up & KEY_TOUCH) != 0;
    if (f.touching) {
        touchPosition tp;
        touchRead(&tp);
        lastTouch_ = {tp.px, tp.py};
    }
    f.touch = lastTouch_;
    return f;
}

}  // namespace stubn::nds
