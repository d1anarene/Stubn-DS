#pragma once

#include <array>
#include <optional>

#include "screen.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/focus_list.hpp"
#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

namespace kortnen {

/// A singleplayer match of Wattn: the human in seat 0 with a CPU partner
/// against two CPU opponents. The top screen shows the table, the
/// touchscreen shows the hand and every decision as buttons.
class WattnScreen {
public:
    static constexpr int kHuman = 0;
    static constexpr int kCpuDelay = 30;    ///< Frames before a CPU acts.
    static constexpr int kTrickDelay = 75;  ///< Frames a finished trick stays visible.
    static constexpr int kBubbleTime = 110; ///< Frames a speech bubble stays visible.

    enum class Mode {
        Waiting,       ///< A CPU is about to act.
        ChooseSchlag,
        ChooseTrump,
        Play,
        AnswerRaise,
        ShowTrick,
        HandResult,
        MatchResult,
        Paused,
    };

    WattnScreen();

    /// Starts a new match. The human is Vorhand in the first hand.
    void start(std::uint64_t seed, const wattn::Rules& rules = {});

    struct Outcome {
        Redraw redraw;
        bool exitToMenu = false;
    };
    Outcome update(const stubn::ui::InputFrame& input);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    Mode mode() const;
    const wattn::Game& game() const { return *game_; }

    // Layout, exposed for tests and scripted previews.
    static std::array<stubn::gfx::Rect, 9> schlagRects();
    static std::array<stubn::gfx::Rect, 4> trumpRects();
    static std::array<stubn::gfx::Rect, 2> answerRects();
    static std::array<stubn::gfx::Rect, 2> pauseRects();
    static stubn::gfx::Rect continueRect();
    static stubn::gfx::Rect raiseRect();
    static std::array<stubn::gfx::Rect, wattn::kHandSize> handRects(int count);

private:
    struct Bubble {
        enum class Kind { None, Schlag, Trump, Raise, Accept, Fold } kind = Kind::None;
        cards::Rank rank{};
        cards::Suit suit{};
        int timer = 0;
    };

    void apply(int seat, const wattn::Action& action, Redraw& redraw);
    void onHumanTurnStart();
    bool humanCanRaise() const;

    std::optional<wattn::Game> game_;
    std::array<wattn::CpuPlayer, wattn::kSeats> cpus_;
    std::array<Bubble, wattn::kSeats> bubbles_{};
    int timer_ = 0;
    bool showTrick_ = false;
    bool paused_ = false;
    bool humanTurn_ = false;
    bool raisePressed_ = false;
    bool raiseTouch_ = false;

    stubn::ui::FocusList schlag_;
    stubn::ui::FocusList trump_;
    stubn::ui::FocusList hand_;
    stubn::ui::FocusList answer_;
    stubn::ui::FocusList continue_;
    stubn::ui::FocusList pause_;
};

}  // namespace kortnen
