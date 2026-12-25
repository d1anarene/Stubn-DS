#include "stubn/ui/keyboard.hpp"

#include <array>

#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace stubn::ui {

namespace c = tokens::color;

namespace {

// Letters as UTF-8 strings; the last row holds special keys.
constexpr std::array<std::array<std::string_view, 11>, 3> kUpper{{
    {"Q", "W", "E", "R", "T", "Z", "U", "I", "O", "P", "Ü"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", "Ö", "Ä"},
    {"Y", "X", "C", "V", "B", "N", "M", "-", ".", "'", "ß"},
}};
constexpr std::array<std::array<std::string_view, 11>, 3> kLower{{
    {"q", "w", "e", "r", "t", "z", "u", "i", "o", "p", "ü"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", "ö", "ä"},
    {"y", "x", "c", "v", "b", "n", "m", "-", ".", "'", "ß"},
}};

enum Special { kShift, kSpace, kDelete, kOk };
constexpr int kSpecialSpans[] = {3, 4, 2, 2};  // width in letter keys

}  // namespace

Keyboard::Keyboard(gfx::Rect area, std::size_t maxBytes) : area_(area), maxBytes_(maxBytes) {}

int Keyboard::columns(int row) { return row < 3 ? 11 : 4; }

gfx::Rect Keyboard::keyRect(int row, int col) const {
    const int kw = area_.w / 11;
    const int kh = area_.h / kRows;
    if (row < 3) return {area_.x + col * kw, area_.y + row * kh, kw - 2, kh - 2};
    int x = area_.x;
    for (int i = 0; i < col; ++i) x += kSpecialSpans[i] * kw;
    return {x, area_.y + 3 * kh, kSpecialSpans[col] * kw - 2, kh - 2};
}

std::string_view Keyboard::keyLabel(int row, int col) const {
    if (row < 3) return (shift_ ? kUpper : kLower)[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
    switch (col) {
        case kShift: return "Aa";
        case kSpace: return "___";
        case kDelete: return "<";
        default: return "OK";
    }
}

void Keyboard::backspace() {
    if (text_.empty()) return;
    std::size_t n = text_.size() - 1;
    while (n > 0 && (static_cast<unsigned char>(text_[n]) & 0xC0) == 0x80) --n;  // whole UTF-8 char
    text_.resize(n);
}

Keyboard::Result Keyboard::press(int row, int col) {
    Result r;
    r.changed = true;
    if (row < 3) {
        std::string_view s = keyLabel(row, col);
        if (text_.size() + s.size() <= maxBytes_) text_ += s;
        if (shift_ && !text_.empty()) shift_ = false;  // capitalise the first letter only
    } else {
        switch (col) {
            case kShift: shift_ = !shift_; break;
            case kSpace:
                if (text_.size() < maxBytes_ && !text_.empty()) text_ += ' ';
                break;
            case kDelete: backspace(); break;
            case kOk: r.done = true; break;
        }
    }
    return r;
}

Keyboard::Result Keyboard::update(const InputFrame& input) {
    Result r;
    if (input.touchPressed) {
        for (int row = 0; row < kRows; ++row)
            for (int col = 0; col < columns(row); ++col)
                if (keyRect(row, col).contains(input.touch)) {
                    pressedRow_ = row;
                    pressedCol_ = col;
                    row_ = row;
                    col_ = col;
                    r.changed = true;
                }
    }
    if (pressedRow_ >= 0 && input.touchReleased) {
        if (keyRect(pressedRow_, pressedCol_).contains(input.touch)) {
            Result p = press(pressedRow_, pressedCol_);
            r.done = p.done;
        }
        pressedRow_ = pressedCol_ = -1;
        r.changed = true;
        return r;
    }
    if (input.touching) return r;
    const int oldRow = row_, oldCol = col_;
    if (input.isRepeated(kButtonUp)) row_ = (row_ + kRows - 1) % kRows;
    if (input.isRepeated(kButtonDown)) row_ = (row_ + 1) % kRows;
    if (row_ != oldRow) {
        // Keep roughly the same horizontal position between letter and special rows.
        const int x = keyRect(oldRow, oldCol).center().x;
        col_ = 0;
        for (int c = 0; c < columns(row_); ++c)
            if (keyRect(row_, c).x <= x) col_ = c;
    }
    if (input.isRepeated(kButtonLeft)) col_ = (col_ + columns(row_) - 1) % columns(row_);
    if (input.isRepeated(kButtonRight)) col_ = (col_ + 1) % columns(row_);
    r.changed = row_ != oldRow || col_ != oldCol;
    if (r.changed) audio::cue(audio::Cue::Move);
    if (input.isPressed(kButtonA)) {
        Result p = press(row_, col_);
        r.changed = true;
        r.done = p.done;
    }
    if (input.isRepeated(kButtonB)) {
        backspace();
        r.changed = true;
    }
    if (input.isPressed(kButtonStart)) r.done = true;
    return r;
}

void Keyboard::draw(gfx::Canvas& canvas, std::string_view okLabel) const {
    const gfx::Font& font = gfx::fonts::stubnSans();
    for (int row = 0; row < kRows; ++row) {
        for (int col = 0; col < columns(row); ++col) {
            const gfx::Rect k = keyRect(row, col);
            const bool focused = row == row_ && col == col_;
            const bool pressed = row == pressedRow_ && col == pressedCol_;
            std::string_view label = row == 3 && col == kOk ? okLabel : keyLabel(row, col);
            const bool special = row == 3;
            if (focused) canvas.fillRoundRect(k.inset(-1), tokens::radius::sm + 1, tokens::evening::mint);
            canvas.fillRoundRect(k.translated(0, pressed ? 1 : 0), tokens::radius::sm,
                                 special && col == kOk ? tokens::evening::ember : (pressed ? tokens::evening::line : tokens::evening::raised));
            gfx::drawTextIn(canvas, font, label, k.translated(0, pressed ? 1 : 0),
                            c::white);
        }
    }
}

}  // namespace stubn::ui
