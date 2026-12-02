#pragma once

#include <algorithm>

namespace stubn::gfx {

struct Point {
    int x = 0;
    int y = 0;

    friend constexpr bool operator==(Point, Point) = default;
};

struct Size {
    int w = 0;
    int h = 0;

    friend constexpr bool operator==(Size, Size) = default;
};

/// Axis-aligned rectangle. `x`/`y` is the top-left pixel; the right and
/// bottom edges are exclusive.
struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr int left() const { return x; }
    constexpr int top() const { return y; }
    constexpr int right() const { return x + w; }
    constexpr int bottom() const { return y + h; }
    constexpr bool empty() const { return w <= 0 || h <= 0; }
    constexpr Point center() const { return {x + w / 2, y + h / 2}; }

    constexpr bool contains(Point p) const {
        return p.x >= x && p.y >= y && p.x < right() && p.y < bottom();
    }

    constexpr Rect inset(int d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
    constexpr Rect inset(int dx, int dy) const { return {x + dx, y + dy, w - 2 * dx, h - 2 * dy}; }
    constexpr Rect translated(int dx, int dy) const { return {x + dx, y + dy, w, h}; }

    constexpr Rect intersect(const Rect& o) const {
        int l = std::max(x, o.x);
        int t = std::max(y, o.y);
        int r = std::min(right(), o.right());
        int b = std::min(bottom(), o.bottom());
        if (r <= l || b <= t) return {l, t, 0, 0};
        return {l, t, r - l, b - t};
    }

    friend constexpr bool operator==(const Rect&, const Rect&) = default;
};

}  // namespace stubn::gfx
