#pragma once

#include <bitset>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "stubn/gfx/canvas.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/input.hpp"

namespace stubn::ui {

/// Something on screen a coach message points at.
struct Highlight {
    bool topScreen = true;
    gfx::Rect rect{};
};

/// One explanation shown to the player.
struct CoachMessage {
    std::string title;
    std::string body;
    std::optional<Highlight> highlight;
};

/// A queue of explanations for tutorials and contextual help, independent of
/// any particular game. Messages are shown one at a time; the player
/// dismisses each with A, B or a tap. `sayOnce` keeps track of which tips a
/// player has already seen, so help appears when a concept first matters
/// rather than all up front.
class Coach {
public:
    static constexpr std::size_t kMaxKeys = 256;

    void say(CoachMessage message);
    /// Queues `message` only the first time `key` is used. Returns true if queued.
    bool sayOnce(std::uint16_t key, CoachMessage message);
    bool seen(std::uint16_t key) const { return key < kMaxKeys && seen_[key]; }
    void markSeen(std::uint16_t key) {
        if (key < kMaxKeys) seen_[key] = true;
    }

    /// A message is waiting for the player.
    bool active() const { return !queue_.empty(); }
    const CoachMessage* current() const { return queue_.empty() ? nullptr : &queue_.front(); }

    struct Result {
        bool dismissed = false;  ///< The current message was closed this frame.
        bool changed = false;    ///< Something visible changed (redraw).
    };
    /// Handles input while a message is shown. Advances the highlight pulse.
    Result update(const InputFrame& input);

    /// Frame counter for animating highlights.
    int frame() const { return frame_; }
    void clear() { queue_.clear(); }
    void resetSeen() { seen_.reset(); }

private:
    std::vector<CoachMessage> queue_;
    std::bitset<kMaxKeys> seen_;
    bool touchStarted_ = false;
    int frame_ = 0;
};

/// Draws a coach message as a paper card with a brass title tab inside `r`.
/// The body is wrapped to fit. `hint` (e.g. "(A) Weiter") is shown bottom right.
void drawCoachPanel(gfx::Canvas& canvas, const gfx::Rect& r, const CoachMessage& message,
                    std::string_view hint);

/// A pulsing brass frame around `r`; `frame` drives the pulse.
void drawHighlight(gfx::Canvas& canvas, const gfx::Rect& r, int frame);

/// True on frames where a pulsing highlight changes appearance.
constexpr bool highlightPulseChanged(int frame) { return frame % 16 == 0; }

}  // namespace stubn::ui
