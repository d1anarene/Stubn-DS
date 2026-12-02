#pragma once

#include "stubn/gfx/canvas.hpp"

namespace stubn::nds {

/// Both DS screens as 16-bit bitmap backgrounds (mode 5, BG3) backed by RAM
/// back buffers. Draw into `top()`/`bottom()`, then call `present()` right
/// after the vertical blank to copy changed screens to VRAM with DMA.
///
/// Only one Display may exist; it owns VRAM banks A (main/top) and C (sub/bottom).
class Display {
public:
    Display();
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    gfx::Canvas& top() { return top_; }
    gfx::Canvas& bottom() { return bottom_; }

    /// Marks screens as changed so the next present() uploads them.
    void invalidate(bool top, bool bottom);
    void invalidateAll() { invalidate(true, true); }

    /// Uploads invalidated screens. Call right after swiWaitForVBlank().
    void present();

private:
    gfx::Canvas top_;
    gfx::Canvas bottom_;
    gfx::Color* topVram_;
    gfx::Color* bottomVram_;
    bool topDirty_ = true;
    bool bottomDirty_ = true;
};

}  // namespace stubn::nds
