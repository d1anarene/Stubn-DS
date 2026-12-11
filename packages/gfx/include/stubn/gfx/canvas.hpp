#pragma once

#include <cstdint>

#include "stubn/gfx/color.hpp"
#include "stubn/gfx/geometry.hpp"

namespace stubn::gfx {

/// Screen size of one Nintendo DS LCD.
inline constexpr int kScreenWidth = 256;
inline constexpr int kScreenHeight = 192;

/// A 1-bit image: `rows[y]` holds up to 16 pixels, bit 15 is the leftmost.
/// Used for icons and other pixel-art shapes that are tinted at draw time.
struct Mask16 {
    int width;
    int height;
    const std::uint16_t* rows;
};

/// A palette-indexed image: `pixels` holds width*height palette indices,
/// row by row; index 0 is transparent. Used for multi-colour pixel art such
/// as card illustrations (see tools/cards/build_deck.py).
struct Sprite {
    int width;
    int height;
    const std::uint8_t* pixels;
    const Color* palette;
};

/// Software renderer over a 16-bit pixel buffer that the canvas does not own.
///
/// All drawing is clipped to the current clip rectangle (initially the whole
/// buffer). The pixel format is the DS hardware format, so on the console the
/// buffer can be copied to VRAM as-is.
class Canvas {
public:
    Canvas(Color* pixels, int width, int height, int stride);
    Canvas(Color* pixels, int width, int height) : Canvas(pixels, width, height, width) {}

    int width() const { return width_; }
    int height() const { return height_; }
    int stride() const { return stride_; }
    Rect bounds() const { return {0, 0, width_, height_}; }
    Color* pixels() { return pixels_; }
    const Color* pixels() const { return pixels_; }

    Color pixel(int x, int y) const;
    void setPixel(int x, int y, Color c);

    /// World-to-screen offset: every drawing call below draws at (x, y) -
    /// origin. Lets a camera scroll over a scene larger than the screen.
    /// The clip rectangle and pixel() stay in screen coordinates.
    void setOrigin(Point origin) { origin_ = origin; }
    Point origin() const { return origin_; }

    void setClip(const Rect& r);
    void resetClip();
    const Rect& clip() const { return clip_; }

    void clear(Color c);
    void fillRect(const Rect& r, Color c);
    void strokeRect(const Rect& r, Color c, int thickness = 1);
    void hline(int x, int y, int w, Color c);
    void vline(int x, int y, int h, Color c);

    /// Rectangle with pixel-art rounded corners (radius 0..8).
    void fillRoundRect(const Rect& r, int radius, Color c);
    /// Filled disc of `diameter` pixels whose bounding box starts at `topLeft`.
    void fillCircle(Point topLeft, int diameter, Color c);

    /// Draws the set bits of `mask` at (x, y), each scaled to `scale` pixels.
    void drawMask(const Mask16& mask, int x, int y, Color c, int scale = 1);

    /// Draws `sprite` with its top-left corner at (x, y), each pixel scaled to
    /// `scale` x `scale` screen pixels (integer scaling keeps pixel art crisp).
    void drawSprite(const Sprite& sprite, int x, int y, int scale = 1);

    /// Draws `width` x `height` palette indices read with row `stride` (index
    /// 0 transparent). Lets animation layers reuse parts of a larger image.
    /// `flipX` mirrors the image horizontally (e.g. a fighter facing left).
    void drawIndexed(const std::uint8_t* pixels, int width, int height, int stride, const Color* palette, int x,
                     int y, int scale = 1, bool flipX = false);

    /// Like drawIndexed, but each source pixel covers `num`/`den` screen
    /// pixels (nearest neighbour; e.g. 3/2 draws columns 1, 2, 1, 2 wide).
    void drawIndexedScaled(const std::uint8_t* pixels, int width, int height, int stride,
                           const Color* palette, int x, int y, int num, int den,
                           bool flipX = false);

    /// Blends every pixel in `r` toward `c` by `t`/256 (e.g. to dim an area).
    void tint(const Rect& r, Color c, int t);

    /// Draws `mask` with a 1-pixel (times `scale`) outline around it.
    void drawMaskOutlined(const Mask16& mask, int x, int y, Color fill, Color outline,
                          int scale = 1);

    /// Fills `r` with `a`, plus diagonal lines of `b` every `period` pixels.
    void fillPattern(const Rect& r, Color a, Color b, int period);

private:
    Color* pixels_;
    int width_;
    int height_;
    int stride_;
    Rect clip_;
    Point origin_{0, 0};
};

}  // namespace stubn::gfx
