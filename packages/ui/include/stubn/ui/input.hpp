#pragma once

#include <cstdint>

#include "stubn/gfx/geometry.hpp"

namespace stubn::ui {

/// Physical buttons. The bit values intentionally match libnds' KEYPAD_BITS so
/// the DS platform layer can pass its key masks through unchanged.
enum Button : std::uint32_t {
    kButtonA = 1u << 0,
    kButtonB = 1u << 1,
    kButtonSelect = 1u << 2,
    kButtonStart = 1u << 3,
    kButtonRight = 1u << 4,
    kButtonLeft = 1u << 5,
    kButtonUp = 1u << 6,
    kButtonDown = 1u << 7,
    kButtonR = 1u << 8,
    kButtonL = 1u << 9,
    kButtonX = 1u << 10,
    kButtonY = 1u << 11,
};

inline constexpr std::uint32_t kAllButtons = 0x0FFF;

/// Platform-independent snapshot of the input state for one frame.
///
/// Touch coordinates are in bottom-screen pixels. While the stylus is down,
/// `touch` is the current position; on the frame the stylus is lifted
/// (`touchReleased`), `touch` holds the last known position, because the
/// hardware reports no position once the pen is up.
struct InputFrame {
    std::uint32_t held = 0;      ///< Buttons currently down.
    std::uint32_t pressed = 0;   ///< Buttons that went down this frame.
    std::uint32_t released = 0;  ///< Buttons that went up this frame.
    std::uint32_t repeated = 0;  ///< `pressed` plus auto-repeat while held.

    bool touching = false;
    bool touchPressed = false;
    bool touchReleased = false;
    gfx::Point touch{};

    constexpr bool isPressed(std::uint32_t buttons) const { return (pressed & buttons) != 0; }
    constexpr bool isHeld(std::uint32_t buttons) const { return (held & buttons) != 0; }
    constexpr bool isRepeated(std::uint32_t buttons) const { return (repeated & buttons) != 0; }
};

/// Derives pressed/released/touch edges from consecutive raw states. Used by
/// tests and desktop tools to script input; the DS layer uses libnds' own edge
/// detection but produces identical frames.
class InputTracker {
public:
    InputFrame next(std::uint32_t heldButtons, bool touching, gfx::Point touch = {});

private:
    std::uint32_t previous_ = 0;
    bool wasTouching_ = false;
    gfx::Point lastTouch_{};
};

}  // namespace stubn::ui
