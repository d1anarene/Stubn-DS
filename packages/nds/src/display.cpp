#include "stubn/nds/display.hpp"

#include <nds.h>

namespace stubn::nds {

namespace {

constexpr int kPixels = gfx::kScreenWidth * gfx::kScreenHeight;
constexpr int kBytes = kPixels * static_cast<int>(sizeof(gfx::Color));

// Back buffers in main RAM, cache-line aligned so DC_FlushRange is exact.
alignas(32) gfx::Color gTopBuffer[kPixels];
alignas(32) gfx::Color gBottomBuffer[kPixels];

void upload(const gfx::Color* src, gfx::Color* vram) {
    // DMA reads main RAM directly, so the data cache must be written back first.
    DC_FlushRange(src, kBytes);
    dmaCopyWords(3, src, vram, kBytes);
}

}  // namespace

Display::Display()
    : top_(gTopBuffer, gfx::kScreenWidth, gfx::kScreenHeight),
      bottom_(gBottomBuffer, gfx::kScreenWidth, gfx::kScreenHeight) {
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    // A 256x256 16-bit bitmap is 128 KiB: exactly one VRAM bank. Rows are 256
    // pixels wide, the same stride as our 256x192 back buffers.
    int mainBg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int subBg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    topVram_ = bgGetGfxPtr(mainBg);
    bottomVram_ = bgGetGfxPtr(subBg);

    // The touchscreen is the bottom LCD; keep the main engine on top.
    lcdMainOnTop();
}

void Display::invalidate(bool top, bool bottom) {
    topDirty_ = topDirty_ || top;
    bottomDirty_ = bottomDirty_ || bottom;
}

void Display::present() {
    if (topDirty_) upload(gTopBuffer, topVram_);
    if (bottomDirty_) upload(gBottomBuffer, bottomVram_);
    topDirty_ = bottomDirty_ = false;
}

}  // namespace stubn::nds
