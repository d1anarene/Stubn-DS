#pragma once

// Raafn DS application: title screen and the training room. Platform
// independent; the DS entry point and the desktop preview drive it.

#include <cstdint>
#include <vector>

#include "fight.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace raafn {

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

/// Bottom-screen controls of the training room (touch and buttons).
enum class Pad { Left, Right, Punch, Kick, Block, Back, Count };

class App {
public:
    App();

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    enum class Screen { Title, Training };
    Screen screen() const { return screen_; }
    Language language() const { return lang_; }
    const Fight& fight() const { return fight_; }

    static gfx::Rect padRect(Pad p);
    static gfx::Rect titleButton(int i);

private:
    Redraw updateTitle(const stubn::ui::InputFrame& in);
    Redraw updateTraining(const stubn::ui::InputFrame& in);
    void startTraining();
    void drawTitle(gfx::Canvas& top, gfx::Canvas& bottom);
    void drawTrainingTop(gfx::Canvas& top);
    void drawTrainingBottom(gfx::Canvas& bottom);

    Screen screen_ = Screen::Title;
    Language lang_ = Language::German;
    int focus_ = 0;
    std::vector<gfx::Color> stage_;  ///< Pre-rendered backdrop.
    Fight fight_;
    std::uint32_t padHeld_ = 0;  ///< Bit per Pad shown pressed.
    int koTimer_ = 0;            ///< Frames until the knocked-out partner gets up.
};

}  // namespace raafn
