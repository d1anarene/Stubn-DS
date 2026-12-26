#include "stubn/ui/option_list.hpp"

#include <algorithm>

#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace stubn::ui {

namespace c = tokens::evening;

namespace {
constexpr int kArrowW = 22;

constexpr std::uint16_t kLeftRows[] = {0b0010000000000000, 0b0110000000000000, 0b1110000000000000,
                                       0b0110000000000000, 0b0010000000000000};
constexpr std::uint16_t kRightRows[] = {0b1000000000000000, 0b1100000000000000, 0b1110000000000000,
                                        0b1100000000000000, 0b1000000000000000};
constexpr std::uint16_t kUpRows[] = {0b0010000000000000, 0b0111000000000000, 0b1111100000000000};
constexpr std::uint16_t kDownRows[] = {0b1111100000000000, 0b0111000000000000, 0b0010000000000000};
}  // namespace

OptionList::OptionList(gfx::Rect area, int rowHeight, int gap) : area_(area), rowHeight_(rowHeight), gap_(gap) {}

int OptionList::visibleRows() const { return std::max(1, (area_.h + gap_) / (rowHeight_ + gap_)); }

gfx::Rect OptionList::rowRect(int row) const {
    return {area_.x, area_.y + (row - scroll_) * (rowHeight_ + gap_), area_.w - kArrowW - 4, rowHeight_};
}

gfx::Rect OptionList::scrollUpRect() const { return {area_.right() - kArrowW, area_.y, kArrowW, rowHeight_}; }

gfx::Rect OptionList::scrollDownRect() const {
    return {area_.right() - kArrowW, area_.y + (visibleRows() - 1) * (rowHeight_ + gap_), kArrowW, rowHeight_};
}

void OptionList::setFocused(int row, int count) {
    focused_ = std::clamp(row, 0, std::max(0, count - 1));
    keepVisible(count);
}

void OptionList::keepVisible(int count) {
    const int vis = visibleRows();
    if (focused_ < scroll_) scroll_ = focused_;
    if (focused_ >= scroll_ + vis) scroll_ = focused_ - vis + 1;
    scroll_ = std::clamp(scroll_, 0, std::max(0, count - vis));
}

int OptionList::hit(gfx::Point p, int count) const {
    for (int i = scroll_; i < std::min(count, scroll_ + visibleRows()); ++i)
        if (rowRect(i).contains(p)) return i;
    return -1;
}

OptionList::Event OptionList::update(const InputFrame& input, std::span<const OptionRow> rows) {
    Event e;
    const int count = static_cast<int>(rows.size());
    if (count == 0) return e;
    const int before = focused_, scrollBefore = scroll_;
    const auto& row = [&](int i) -> const OptionRow& { return rows[static_cast<std::size_t>(i)]; };

    // Touch.
    if (input.touchPressed) {
        const bool scrollable = count > visibleRows();
        if (scrollable && scrollUpRect().contains(input.touch)) {
            scroll_ = std::max(0, scroll_ - visibleRows());
            focused_ = std::clamp(focused_, scroll_, scroll_ + visibleRows() - 1);
        } else if (scrollable && scrollDownRect().contains(input.touch)) {
            scroll_ = std::min(count - visibleRows(), scroll_ + visibleRows());
            focused_ = std::clamp(focused_, scroll_, scroll_ + visibleRows() - 1);
        } else {
            pressedRow_ = hit(input.touch, count);
            if (pressedRow_ >= 0) focused_ = pressedRow_;
        }
    }
    if (pressedRow_ >= 0) {
        const bool inside = rowRect(pressedRow_).contains(input.touch);
        const bool was = touchOnRow_;
        touchOnRow_ = input.touching && inside;
        if (was != touchOnRow_) e.changed = true;
        if (input.touchReleased) {
            if (inside && row(pressedRow_).enabled) {
                e.row = pressedRow_;
                if (row(pressedRow_).value.empty()) {
                    e.activated = true;
                } else {
                    e.delta = input.touch.x < rowRect(pressedRow_).center().x ? -1 : 1;
                }
            }
            pressedRow_ = -1;
            touchOnRow_ = false;
        }
    } else if (!input.touching) {
        // Buttons.
        if (input.isRepeated(kButtonUp)) focused_ = (focused_ + count - 1) % count;
        if (input.isRepeated(kButtonDown)) focused_ = (focused_ + 1) % count;
        if (focused_ != before) {
            keepVisible(count);
            audio::cue(audio::Cue::Move);
        }
        const OptionRow& r = row(focused_);
        if (r.enabled) {
            if (r.value.empty()) {
                if (input.isPressed(kButtonA)) {
                    e.row = focused_;
                    e.activated = true;
                }
            } else {
                int delta = 0;
                if (input.isRepeated(kButtonLeft)) delta = -1;
                if (input.isRepeated(kButtonRight) || input.isPressed(kButtonA)) delta = 1;
                if (delta != 0) {
                    e.row = focused_;
                    e.delta = delta;
                }
            }
        }
    }
    e.changed = e.changed || e.row >= 0 || focused_ != before || scroll_ != scrollBefore;
    return e;
}

void OptionList::draw(gfx::Canvas& canvas, std::span<const OptionRow> rows) const {
    const gfx::Font& font = gfx::fonts::stubnSans();
    const int count = static_cast<int>(rows.size());
    for (int i = scroll_; i < std::min(count, scroll_ + visibleRows()); ++i) {
        const OptionRow& r = rows[static_cast<std::size_t>(i)];
        const gfx::Rect rr = rowRect(i);
        const bool focused = i == focused_;
        if (r.value.empty()) {
            drawButton(canvas, rr, r.label, r.primary ? ButtonVariant::Primary : ButtonVariant::Secondary,
                       {focused, pressedRow_ == i && touchOnRow_});
        } else {
            if (focused) canvas.fillRoundRect(rr.inset(-1), tokens::radius::md + 2, c::mint);
            canvas.fillRoundRect(rr, tokens::radius::md, focused ? c::mint : c::line);
            canvas.fillRoundRect(rr.inset(1), tokens::radius::md - 1, focused ? c::active : c::raised);
            gfx::drawTextIn(canvas, font, r.label, {rr.x + 8, rr.y, rr.w / 2, rr.h}, c::muted, gfx::Align::Left);
            // Value with arrows on the right half.
            const gfx::Rect val{rr.x + rr.w / 2, rr.y, rr.w / 2 - 6, rr.h};
            const int cy = rr.y + (rr.h - 5) / 2;
            canvas.drawMask({3, 5, kLeftRows}, val.x, cy, r.enabled ? c::mint : c::line);
            canvas.drawMask({3, 5, kRightRows}, val.right() - 3, cy, r.enabled ? c::mint : c::line);
            gfx::drawTextIn(canvas, font, r.value, {val.x + 6, val.y, val.w - 12, val.h}, r.enabled ? c::text : c::muted);
        }
        if (!r.enabled) canvas.tint(rr, c::night, 120);
    }
    if (count > visibleRows()) {
        const gfx::Rect up = scrollUpRect(), down = scrollDownRect();
        canvas.fillRoundRect(up, tokens::radius::sm, scroll_ > 0 ? c::raised : c::night);
        canvas.drawMask({5, 3, kUpRows}, up.center().x - 2, up.center().y - 1, c::text);
        canvas.fillRoundRect(down, tokens::radius::sm, scroll_ + visibleRows() < count ? c::raised : c::night);
        canvas.drawMask({5, 3, kDownRows}, down.center().x - 2, down.center().y - 1, c::text);
        // Position indicator between the arrows.
        const int trackY = up.bottom() + 3, trackH = down.y - 3 - trackY;
        canvas.fillRect({up.center().x - 1, trackY, 3, trackH}, c::night);
        const int thumbH = std::max(6, trackH * visibleRows() / count);
        const int thumbY = trackY + (trackH - thumbH) * scroll_ / std::max(1, count - visibleRows());
        canvas.fillRect({up.center().x - 1, thumbY, 3, thumbH}, c::mint);
    }
}

}  // namespace stubn::ui
