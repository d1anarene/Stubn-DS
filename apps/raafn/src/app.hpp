#pragma once

// Raafn DS application: title, training room and round duels. Platform
// independent; the DS entry point and the desktop preview drive it.

#include <cstdint>
#include <vector>

#include "duel.hpp"
#include "sound.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace raafn {

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

/// Bottom-screen controls in the arena (touch and buttons).
enum class Pad { Left, Right, Punch, Kick, Block, Back, Jump, Crouch, LowPunch, LowKick, Count };

class App {
public:
    App();

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    enum class Screen { Title, Training, Duel };
    Screen screen() const { return screen_; }
    Language language() const { return lang_; }
    const Fight& fight() const { return fight_; }

    const raafn::Duel& duel() const { return duel_; }

    static gfx::Rect padRect(Pad p);
    static gfx::Rect titleButton(int i);
    /// "Next round" / "Rematch" after a duel round.
    static gfx::Rect continueButton() { return {43, 97, 170, 30}; }

private:
    Redraw updateTitle(const stubn::ui::InputFrame& in);
    Redraw updateArena(const stubn::ui::InputFrame& in);
    void startRound(Screen mode);
    /// Starts a new duel or training session with the next fight track.
    void enterArena(Screen mode);
    void updateMusic();
    void sounds(const Fight::Events& events);
    void drawTitle(gfx::Canvas& top, gfx::Canvas& bottom);
    void drawArenaTop(gfx::Canvas& top);
    void drawArenaBottom(gfx::Canvas& bottom);

    Screen screen_ = Screen::Title;
    Language lang_ = Language::German;
    int focus_ = 0;
    std::vector<gfx::Color> stage_;  ///< Pre-rendered backdrop.
    Fight fight_;
    raafn::Duel duel_;
    int impactTicks_ = 0;
    gfx::Point impact_{};
    bool blocked_ = false;
    std::uint32_t padHeld_ = 0;  ///< Bit per Pad shown pressed.
    int koTimer_ = 0;            ///< Frames until the knocked-out partner gets up.
    int fightTrack_ = kFightTracks - 1;
};

}  // namespace raafn
