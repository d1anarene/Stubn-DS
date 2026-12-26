#include "stubn/ui/coach.hpp"

#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace stubn::ui {

namespace c = tokens::color;

void Coach::say(CoachMessage message) { queue_.push_back(std::move(message)); }

bool Coach::sayOnce(std::uint16_t key, CoachMessage message) {
    if (seen(key)) return false;
    markSeen(key);
    say(std::move(message));
    return true;
}

Coach::Result Coach::update(const InputFrame& input) {
    Result r;
    ++frame_;
    if (queue_.empty()) {
        touchStarted_ = false;
        return r;
    }
    if (current()->highlight && highlightPulseChanged(frame_)) r.changed = true;
    // A tap must start while the message is visible, so the release of the
    // tap that triggered the message does not dismiss it immediately.
    if (input.touchPressed) touchStarted_ = true;
    const bool tapped = touchStarted_ && input.touchReleased;
    if (input.isPressed(kButtonA | kButtonB) || tapped) {
        queue_.erase(queue_.begin());
        touchStarted_ = false;
        r.dismissed = true;
        r.changed = true;
    }
    return r;
}

void drawCoachPanel(gfx::Canvas& canvas, const gfx::Rect& r, const CoachMessage& m, std::string_view hint) {
    const gfx::Font& font = gfx::fonts::stubnSans();
    canvas.fillRoundRect(r.translated(0, 2), tokens::radius::md, c::feltDark);
    canvas.fillRoundRect(r, tokens::radius::md, tokens::evening::line);
    canvas.fillRoundRect(r.inset(1), tokens::radius::md - 1, tokens::evening::night);

    // Title tab in brass, like the plaque on the title screen.
    int y = r.y + 4;
    if (!m.title.empty()) {
        const int w = gfx::measureText(font, m.title) + 2 * tokens::space::md;
        gfx::Rect tab{r.x + tokens::space::md, y, w, 14};
        canvas.fillRoundRect(tab, tokens::radius::sm, c::brass);
        gfx::drawTextIn(canvas, font, m.title, tab, c::woodDeep);
        y = tab.bottom() + 3;
    }
    const int textW = r.w - 2 * tokens::space::md;
    gfx::drawText(canvas, font, gfx::wrapText(font, m.body, textW), r.x + tokens::space::md, y, c::paper);

    if (!hint.empty()) {
        const int w = gfx::measureText(font, hint) + 9 + tokens::space::sm;
        drawButtonHint(canvas, r.right() - w - tokens::space::md, r.bottom() - 14, "A", hint, tokens::evening::muted, c::red,
                       c::white);
    }
}

void drawHighlight(gfx::Canvas& canvas, const gfx::Rect& r, int frame) {
    const bool bright = (frame / 16) % 2 == 0;
    canvas.strokeRect(r.inset(-3), bright ? c::brass : c::red, 2);
}

}  // namespace stubn::ui
