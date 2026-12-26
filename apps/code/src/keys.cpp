#include "keys.hpp"

#include <array>

#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"

namespace scode {

namespace {

namespace e = stubn::ui::tokens::evening;
using stubn::ui::kButtonA;
using stubn::ui::kButtonDown;
using stubn::ui::kButtonLeft;
using stubn::ui::kButtonRight;
using stubn::ui::kButtonUp;

using KeyRow = std::array<std::string_view, CodeKeys::kColumns>;

constexpr std::array<KeyRow, 4> kLower{{
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "(", ")"},
    {"q", "w", "e", "r", "t", "z", "u", "i", "o", "p", "=", "+"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", "<", ">", "-"},
    {"y", "x", "c", "v", "b", "n", "m", ",", "\"", "*", "/", "%"},
}};
constexpr std::array<KeyRow, 4> kUpper{{
    {"!", "?", "#", ":", ";", "'", ".", "_", "&", "ä", "ö", "ü"},
    {"Q", "W", "E", "R", "T", "Z", "U", "I", "O", "P", "=", "+"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", "<", ">", "-"},
    {"Y", "X", "C", "V", "B", "N", "M", ",", "\"", "*", "/", "%"},
}};

// Bottom row: span of each key in letter-key widths.
constexpr int kSpans[] = {2, 3, 2, 1, 1, 1, 1, 1};
constexpr CodeKeys::Action kBottom[] = {
    CodeKeys::Action::Shift,  CodeKeys::Action::Space, CodeKeys::Action::Enter,
    CodeKeys::Action::Delete, CodeKeys::Action::Left,  CodeKeys::Action::Up,
    CodeKeys::Action::Down,   CodeKeys::Action::Right,
};

void drawArrow(gfx::Canvas& cv, gfx::Point base, int dx, int dy, gfx::Color col) {
    // Filled triangle, 4 px long; its tip is 3 px from `base` along (dx, dy).
    for (int i = 0; i < 4; ++i) {
        if (dx != 0) {
            cv.vline(base.x + dx * (3 - i), base.y - i, 2 * i + 1, col);
        } else {
            cv.hline(base.x - i, base.y + dy * (3 - i), 2 * i + 1, col);
        }
    }
}

}  // namespace

gfx::Rect CodeKeys::keyRect(int row, int col) const {
    const int kw = area_.w / kColumns;
    const int kh = area_.h / kRows;
    if (row < kRows - 1) return {area_.x + col * kw, area_.y + row * kh, kw - 2, kh - 2};
    int x = area_.x;
    for (int i = 0; i < col; ++i) x += kSpans[i] * kw;
    return {x, area_.y + row * kh, kSpans[col] * kw - 2, kh - 2};
}

std::string_view CodeKeys::label(int row, int col) const {
    if (row < kRows - 1) {
        return (shift_ ? kUpper
                       : kLower)[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
    }
    return col == 0 ? "Aa" : "";
}

CodeKeys::Result CodeKeys::press(int row, int col) const {
    Result r;
    r.redraw = true;
    if (row < kRows - 1) {
        r.action = Action::Type;
        r.text = label(row, col);
    } else {
        r.action = kBottom[col];
    }
    return r;
}

int CodeKeys::hit(gfx::Point p, int& col) const {
    for (int row = 0; row < kRows; ++row) {
        for (int k = 0; k < columns(row); ++k) {
            const gfx::Rect r = keyRect(row, k);
            // Count the 2 px gaps to the key on their left/top.
            if (p.x >= r.x && p.x < r.x + r.w + 2 && p.y >= r.y && p.y < r.y + r.h + 2) {
                col = k;
                return row;
            }
        }
    }
    return -1;
}

CodeKeys::Result CodeKeys::update(const stubn::ui::InputFrame& in, bool dpad) {
    Result r;
    if (dpad) {
        int row = row_;
        int col = col_;
        // Keep the horizontal position when moving between the bottom row
        // (wide keys) and the letter rows.
        const auto centre = [&](int rr, int cc) {
            const gfx::Rect k = keyRect(rr, cc);
            return k.x + k.w / 2;
        };
        const auto nearest = [&](int rr, int x) {
            int best = 0;
            int bestDist = 1 << 20;
            for (int k = 0; k < columns(rr); ++k) {
                const int d = centre(rr, k) > x ? centre(rr, k) - x : x - centre(rr, k);
                if (d < bestDist) {
                    bestDist = d;
                    best = k;
                }
            }
            return best;
        };
        if (in.isRepeated(kButtonLeft)) col = col > 0 ? col - 1 : columns(row) - 1;
        if (in.isRepeated(kButtonRight)) col = col + 1 < columns(row) ? col + 1 : 0;
        if (in.isRepeated(kButtonUp) || in.isRepeated(kButtonDown)) {
            const int x = centre(row, col);
            row = in.isRepeated(kButtonUp) ? (row + kRows - 1) % kRows : (row + 1) % kRows;
            col = nearest(row, x);
        }
        if (row != row_ || col != col_) {
            row_ = row;
            col_ = col;
            r.redraw = true;
        }
    }
    if (in.isPressed(kButtonA)) {
        pressedRow_ = row_;
        pressedCol_ = col_;
        r = press(row_, col_);
    }
    if (in.released & kButtonA) {
        pressedRow_ = -1;
        r.redraw = true;
    }
    if (in.touchPressed) {
        int col = 0;
        const int row = hit(in.touch, col);
        if (row >= 0) {
            row_ = row;
            col_ = col;
            pressedRow_ = row;
            pressedCol_ = col;
            r = press(row, col);
        }
    }
    if (in.touchReleased && pressedRow_ >= 0) {
        pressedRow_ = -1;
        r.redraw = true;
    }
    return r;
}

void CodeKeys::draw(gfx::Canvas& cv) const {
    const gfx::Font& font = gfx::fonts::stubnSans();
    for (int row = 0; row < kRows; ++row) {
        for (int col = 0; col < columns(row); ++col) {
            const gfx::Rect k = keyRect(row, col);
            const bool pressed = row == pressedRow_ && col == pressedCol_;
            const bool special =
                row == kRows - 1 || (row > 0 && col >= 10) || (row == 3 && col >= 7);
            const bool shifted = row == kRows - 1 && col == 0 && shift_;
            gfx::Color face = special ? e::dusk : row == 0 ? e::active : e::raised;
            if (shifted) face = e::mint;
            if (pressed) face = e::line;
            const gfx::Color ink = shifted && !pressed ? e::night : row == 0 ? e::mint : e::text;
            const bool focused = row == row_ && col == col_;
            if (focused) {
                cv.fillRoundRect(k, 6, e::mint);
                cv.fillRoundRect(k.inset(2), 4, face);
            } else {
                cv.fillRoundRect(k, 5, face);
            }
            const gfx::Rect face2 = k;
            const gfx::Point m{face2.x + face2.w / 2, face2.y + face2.h / 2};
            if (row < kRows - 1 || col == 0) {
                gfx::drawTextIn(cv, font, label(row, col), face2, ink);
            } else {
                switch (kBottom[col]) {
                    case Action::Space:
                        cv.hline(m.x - 10, m.y + 3, 21, e::muted);
                        break;
                    case Action::Enter:
                        cv.vline(m.x + 5, m.y - 4, 6, e::text);
                        cv.hline(m.x - 3, m.y + 1, 9, e::text);
                        drawArrow(cv, {m.x - 4, m.y + 1}, -1, 0, e::text);
                        break;
                    case Action::Delete:
                        drawArrow(cv, {m.x - 3, m.y}, -1, 0, e::alert);
                        cv.fillRect({m.x - 3, m.y - 1, 8, 3}, e::alert);
                        break;
                    case Action::Left:
                        drawArrow(cv, {m.x + 1, m.y}, -1, 0, e::text);
                        break;
                    case Action::Right:
                        drawArrow(cv, {m.x - 2, m.y}, 1, 0, e::text);
                        break;
                    case Action::Up:
                        drawArrow(cv, {m.x, m.y + 1}, 0, -1, e::text);
                        break;
                    case Action::Down:
                        drawArrow(cv, {m.x, m.y - 2}, 0, 1, e::text);
                        break;
                    default:
                        break;
                }
            }
        }
    }
}

}  // namespace scode
