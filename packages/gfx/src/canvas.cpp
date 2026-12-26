#include "stubn/gfx/canvas.hpp"

#include <algorithm>

namespace stubn::gfx {

namespace {

// Per-row horizontal inset of a pixel-art rounded corner, indexed by
// [radius][row]. Hand-tuned so small radii look crisp at 1x scale.
constexpr int kCornerInsets[9][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},  // 0
    {1, 0, 0, 0, 0, 0, 0, 0},  // 1
    {1, 0, 0, 0, 0, 0, 0, 0},  // 2
    {2, 1, 0, 0, 0, 0, 0, 0},  // 3
    {2, 1, 0, 0, 0, 0, 0, 0},  // 4: same as 3, keeps edges straight
    {3, 1, 1, 0, 0, 0, 0, 0},  // 5
    {4, 2, 1, 1, 0, 0, 0, 0},  // 6
    {4, 2, 1, 1, 0, 0, 0, 0},  // 7
    {5, 3, 2, 1, 1, 0, 0, 0},  // 8
};

int cornerInset(int radius, int row) {
    radius = std::clamp(radius, 0, 8);
    return row < 8 ? kCornerInsets[radius][row] : 0;
}

}  // namespace

Canvas::Canvas(Color* pixels, int width, int height, int stride)
    : pixels_(pixels),
      width_(width),
      height_(height),
      stride_(stride),
      clip_{0, 0, width, height} {}

Color Canvas::pixel(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
    return pixels_[y * stride_ + x];
}

void Canvas::setPixel(int x, int y, Color c) {
    x -= origin_.x;
    y -= origin_.y;
    if (!clip_.contains({x, y})) return;
    pixels_[y * stride_ + x] = c;
}

void Canvas::setClip(const Rect& r) {
    clip_ = r.intersect(bounds());
}

void Canvas::resetClip() {
    clip_ = bounds();
}

void Canvas::clear(Color c) {
    fillRect(bounds(), c);
}

void Canvas::fillRect(const Rect& r, Color c) {
    Rect a = Rect{r.x - origin_.x, r.y - origin_.y, r.w, r.h}.intersect(clip_);
    if (a.empty()) return;
    for (int y = a.y; y < a.bottom(); ++y) {
        Color* row = pixels_ + y * stride_;
        std::fill(row + a.x, row + a.right(), c);
    }
}

void Canvas::strokeRect(const Rect& r, Color c, int t) {
    fillRect({r.x, r.y, r.w, t}, c);
    fillRect({r.x, r.bottom() - t, r.w, t}, c);
    fillRect({r.x, r.y + t, t, r.h - 2 * t}, c);
    fillRect({r.right() - t, r.y + t, t, r.h - 2 * t}, c);
}

void Canvas::hline(int x, int y, int w, Color c) {
    fillRect({x, y, w, 1}, c);
}

void Canvas::vline(int x, int y, int h, Color c) {
    fillRect({x, y, 1, h}, c);
}

void Canvas::fillRoundRect(const Rect& r, int radius, Color c) {
    radius = std::min({radius, r.w / 2, r.h / 2});
    for (int row = 0; row < r.h; ++row) {
        int fromEdge = std::min(row, r.h - 1 - row);
        int inset = fromEdge < radius ? cornerInset(radius, fromEdge) : 0;
        hline(r.x + inset, r.y + row, r.w - 2 * inset, c);
    }
}

void Canvas::fillCircle(Point topLeft, int diameter, Color c) {
    // Work in half pixels so even diameters are centred between pixels:
    // a row's span is every x with (2x+1-d)^2 + (2y+1-d)^2 <= d^2.
    const int d = diameter;
    for (int y = 0; y < d; ++y) {
        const int dy = 2 * y + 1 - d;
        // Widest span of the same parity as d that stays inside.
        int w = d;
        while (w > 0 && (w - 1) * (w - 1) + dy * dy > d * d) w -= 2;
        if (w <= 0) continue;
        hline(topLeft.x + (d - w) / 2, topLeft.y + y, w, c);
    }
}

void Canvas::drawMask(const Mask16& mask, int x, int y, Color c, int scale) {
    for (int my = 0; my < mask.height; ++my) {
        std::uint16_t bits = mask.rows[my];
        for (int mx = 0; mx < mask.width; ++mx) {
            if (bits & (0x8000u >> mx)) {
                if (scale == 1)
                    setPixel(x + mx, y + my, c);
                else
                    fillRect({x + mx * scale, y + my * scale, scale, scale}, c);
            }
        }
    }
}

void Canvas::drawSprite(const Sprite& sprite, int x, int y, int scale) {
    drawIndexed(sprite.pixels, sprite.width, sprite.height, sprite.width, sprite.palette, x, y,
                scale);
}

void Canvas::drawIndexed(const std::uint8_t* pixels, int width, int height, int stride,
                         const Color* palette, int x, int y, int scale, bool flipX) {
    for (int sy = 0; sy < height; ++sy) {
        const std::uint8_t* px = pixels + sy * stride;
        for (int sx = 0; sx < width; ++sx) {
            const std::uint8_t v = px[flipX ? width - 1 - sx : sx];
            if (v == 0) continue;
            const Color c = palette[v];
            if (scale == 1)
                setPixel(x + sx, y + sy, c);
            else
                fillRect({x + sx * scale, y + sy * scale, scale, scale}, c);
        }
    }
}

void Canvas::drawIndexedScaled(const std::uint8_t* pixels, int width, int height, int stride,
                               const Color* palette, int x, int y, int num, int den, bool flipX) {
    if (num <= 0 || den <= 0) return;
    // Step accumulators instead of a division per pixel: the ARM9 has no divider.
    // Where every column lands, already clipped; then pixels go straight into
    // the rows.
    constexpr int kMaxWidth = 256;  // art wider than the screen is cut off
    std::int16_t edge[kMaxWidth + 1];
    width = std::min(width, kMaxWidth);
    int at = x - origin_.x;
    edge[0] = static_cast<std::int16_t>(std::clamp(at, clip_.x, clip_.right()));
    for (int i = 1, acc = 0; i <= width; ++i) {
        for (acc += num; acc >= den; acc -= den) ++at;
        edge[i] = static_cast<std::int16_t>(std::clamp(at, clip_.x, clip_.right()));
    }
    int y0 = y - origin_.y, yacc = 0;
    for (int sy = 0; sy < height && y0 < clip_.bottom(); ++sy) {
        int y1 = y0;
        for (yacc += num; yacc >= den; yacc -= den) ++y1;
        const int top = std::max(y0, clip_.y), rows = std::min(y1, clip_.bottom()) - top;
        y0 = y1;
        if (rows <= 0) continue;
        Color* const out = pixels_ + top * stride_;
        const std::uint8_t* px = pixels + sy * stride + (flipX ? width - 1 : 0);
        const int step = flipX ? -1 : 1;
        for (int sx = 0; sx < width; ++sx, px += step) {
            if (*px == 0) continue;
            const Color c = palette[*px];
            for (int cx = edge[sx]; cx < edge[sx + 1]; ++cx) {
                Color* p = out + cx;
                for (int r = rows; r > 0; --r, p += stride_) *p = c;
            }
        }
    }
}

void Canvas::fillPattern(const Rect& r, Color a, Color b, int period) {
    Rect area = Rect{r.x - origin_.x, r.y - origin_.y, r.w, r.h}.intersect(clip_);
    if (area.empty() || period <= 0) return;
    // Incremental phase instead of a per-pixel modulo: the ARM9 has no divider.
    int rowPhase = (area.x + area.y) % period;
    for (int y = area.y; y < area.bottom(); ++y) {
        Color* row = pixels_ + y * stride_;
        int phase = rowPhase;
        for (int x = area.x; x < area.right(); ++x) {
            row[x] = phase == 0 ? b : a;
            if (++phase == period) phase = 0;
        }
        if (++rowPhase == period) rowPhase = 0;
    }
}

void Canvas::tint(const Rect& r, Color c, int t) {
    Rect area = Rect{r.x - origin_.x, r.y - origin_.y, r.w, r.h}.intersect(clip_);
    for (int y = area.y; y < area.bottom(); ++y) {
        Color* row = pixels_ + y * stride_;
        for (int x = area.x; x < area.right(); ++x) row[x] = mix(row[x], c, t);
    }
}

void Canvas::drawMaskOutlined(const Mask16& mask, int x, int y, Color fill, Color outline,
                              int scale) {
    drawMask(mask, x - scale, y, outline, scale);
    drawMask(mask, x + scale, y, outline, scale);
    drawMask(mask, x, y - scale, outline, scale);
    drawMask(mask, x, y + scale, outline, scale);
    drawMask(mask, x, y, fill, scale);
}

}  // namespace stubn::gfx
