#pragma once

#include "stubn/ui/input.hpp"

namespace stubn::nds {

/// Reads keys and touchscreen through libnds and converts them into a
/// platform-independent InputFrame. Call exactly once per frame.
class InputReader {
public:
    InputReader();
    ui::InputFrame read();

private:
    gfx::Point lastTouch_{};
};

}  // namespace stubn::nds
