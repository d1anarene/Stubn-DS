#pragma once

#include <array>
#include <optional>

#include "match_port.hpp"
#include "screen.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/focus_list.hpp"
#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

namespace kortnen {

/// The Wattn table. The top screen shows the table, the touchscreen the
/// local player's hand and every decision as buttons.
///
/// The screen keeps its own copy of the game and replays the match log at a
/// human pace (CPU "thinking" delays, finished tricks stay visible), so the
/// same code serves singleplayer, network host and network client.
class WattnScreen {
public:
    static constexpr int kCpuDelay = 30;    ///< Frames before a CPU acts.
    static constexpr int kTrickDelay = 75;  ///< Frames a finished trick stays visible.
    static constexpr int kBubbleTime = 110; ///< Frames a speech bubble stays visible.
    static constexpr int kPlayFrames = 9;    ///< Card flying onto the table.
    static constexpr int kCollectFrames = 12;///< Trick sliding to its winner.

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

    /// Starts showing the match behind `port` (which must outlive the screen
    /// or the next start()).
    void start(MatchPort* port);
    /// Convenience: a singleplayer match against CPUs.
    void startLocal(std::uint64_t seed, const wattn::Rules& rules = {});

    struct Outcome {
        Redraw redraw;
        bool exitToMenu = false;
        bool connectionLost = false;
        bool matchEnded = false;  ///< The final result was just shown.
        bool matchWon = false;
    };
    Outcome update(const stubn::ui::InputFrame& input);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    Mode mode() const;
    /// The game as currently shown (may lag behind the match log).
    const wattn::Game& game() const { return *view_; }
    int localSeat() const { return port_->localSeat(); }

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

    void showEntry(const wattn::LogEntry& entry, Redraw& redraw);
    void submit(const wattn::Action& action, Redraw& redraw);
    void onHumanTurnStart();
    bool humanCanRaise() const;
    bool caughtUp() const;
    std::string seatName(const Context& ctx, int seat) const;
    int screenPos(int seat) const;

    LocalPort local_;
    MatchPort* port_ = nullptr;
    std::optional<wattn::Game> view_;
    std::size_t shown_ = 0;       ///< Log entries applied to view_.
    std::size_t submittedAt_ = 0; ///< Log size when we last submitted (+1), 0 = none.
    std::array<Bubble, wattn::kSeats> bubbles_{};

    /// Card movement on the top screen. While running, input and log replay wait.
    struct Animation {
        enum class Kind { None, Play, Collect } kind = Kind::None;
        int frame = 0;
        int frames = 0;
    };
    Animation anim_{};
    int timer_ = 0;
    bool showTrick_ = false;
    bool paused_ = false;
    bool humanTurn_ = false;
    bool raisePressed_ = false;
    bool raiseTouch_ = false;
    bool resultSound_ = false;  ///< Win/lose jingle already played for this result.

    stubn::ui::FocusList schlag_;
    stubn::ui::FocusList trump_;
    stubn::ui::FocusList hand_;
    stubn::ui::FocusList answer_;
    stubn::ui::FocusList continue_;
    stubn::ui::FocusList pause_;
};

}  // namespace kortnen
