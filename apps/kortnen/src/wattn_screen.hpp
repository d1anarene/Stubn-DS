#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "match_port.hpp"
#include "screen.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/coach.hpp"
#include "stubn/theme/theme.hpp"
#include "stubn/ui/focus_list.hpp"
#include "table_guide.hpp"
#include "wattn/cpu.hpp"
#include "wattn/rules.hpp"

namespace kortnen {

/// The Wattn table. The top screen shows the table, the touchscreen the
/// local player's hand and every decision as buttons.
///
/// The screen keeps its own copy of the game and replays the match log at a
/// human pace (CPU "thinking" delays, finished tricks stay visible), so the
/// same code serves singleplayer, network host and network client. A
/// TableGuide (beginner assistant or tutorial) can explain what happens.
class WattnScreen {
public:
    static constexpr int kBubbleTime = 110;  ///< Frames a speech bubble stays visible.
    static constexpr int kHeaderH = 30;      ///< Two-row score header on the top screen.
    static constexpr int kPlayFrames = 9;    ///< Card flying onto the table.
    static constexpr int kCollectFrames = 12;///< Trick sliding to its winner.
    static constexpr int kStatusH = 28;
    static constexpr int kDealStep = 4;       ///< Frames per card dealt into the hand.      ///< Two-line status bar on the touchscreen.

    enum class Mode {
        Waiting,  ///< Someone else is about to act.
        ChooseSchlag,
        ChooseTrump,
        Reveal,
        Play,
        AnswerRaise,
        AnswerRequest,  ///< The other announcer asks for better cards or a Schlagtausch.
        ShowTrick,
        HandResult,
        MatchResult,
        Paused,
        Coaching,  ///< An explanation waits to be read.
    };

    enum PauseItem { kResume, kPauseSettings, kRestart, kSaveExit, kConcede, kToMenu, kPauseItems };
    enum ResultItem { kRematch, kChangeSettings, kResultMenu, kResultItems };

    WattnScreen();

    /// Starts showing the match behind `port` (which must outlive the screen
    /// or the next start()). `guide` (may be null) explains the game; the
    /// tutorial passes its own, normal games get the assistant if enabled.
    void start(MatchPort* port, TableGuide* guide = nullptr);
    /// Convenience: a singleplayer match against CPUs.
    void startLocal(std::uint64_t seed, const wattn::Rules& rules = {});

    struct Outcome {
        Redraw redraw;
        bool exitToMenu = false;
        bool connectionLost = false;
        bool matchEnded = false;  ///< The final result was just shown.
        bool matchWon = false;
        bool settingsChanged = false;  ///< Assistance toggled in the pause menu.
        bool openSettings = false;     ///< Pause menu: in-game settings.
        bool restart = false;          ///< Pause menu: restart the match.
        bool saveAndExit = false;      ///< Pause menu: save and leave.
        bool rematch = false;          ///< Match result: play again.
        bool changeSettings = false;   ///< Match result: new game setup.
    };
    Outcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    Mode mode() const;
    /// The game as currently shown (may lag behind the match log).
    const wattn::Game& game() const { return *view_; }
    int localSeat() const { return port_->localSeat(); }
    ResultCheck resultCheck() const { return port_->resultCheck(); }
    const stubn::ui::Coach& coach() const { return coach_; }
    bool helpOpen() const { return helpOpen_; }
    /// Index of the hand card selected by a first tap (-1 if none).
    int selectedCard() const { return selected_; }

    // Layout, exposed for tests, tutorials and scripted previews.
    static std::array<stubn::gfx::Rect, 2> answerRects();
    static std::array<stubn::gfx::Rect, kPauseItems> pauseRects();
    static stubn::gfx::Rect continueRect();
    static std::array<stubn::gfx::Rect, kResultItems> resultRects();
    /// Tricks completed in the hand shown (for the round result).
    const std::vector<wattn::Trick>& handTricks() const { return handTricks_; }
    /// Waiting for A/tap after a trick (manual confirmation).
    bool awaitingTrickConfirm() const;
    static stubn::gfx::Rect raiseRect();
    /// "Bessere" (X) and "Schlagtausch" (Y) while announcing.
    static std::array<stubn::gfx::Rect, 2> askRects();
    /// Whether the local player can make this request now (its button shows).
    bool humanCanAsk(wattn::Request r) const;
    /// The first trick stays face up in the corner of the team that won it
    /// (ours right, theirs left); where its card `i` lies.
    static stubn::gfx::Rect openTrickRect(bool ours, int i);
    /// Whether the first trick lies there now.
    bool firstTrickOpen() const;
    static stubn::gfx::Rect helpButtonRect();
    static stubn::gfx::Rect coachRect();
    static std::array<stubn::gfx::Rect, wattn::kHandSize> handRects(int count);
    /// Plaque of a seat on the top screen, given its position relative to
    /// the local player (0 = bottom, 1 = left, 2 = top, 3 = right).
    static stubn::gfx::Rect plaqueRect(int pos);
    static stubn::gfx::Rect tableCardRect(int pos);
    stubn::gfx::Rect plaqueOfSeat(int seat) const { return plaqueRect(screenPos(seat)); }

private:
    struct Bubble {
        enum class Kind { None, Schlag, Trump, Raise, Accept, Fold, Concede, AskBetter, AskSwap, Agree, Refuse } kind = Kind::None;
        cards::Rank rank{};
        cards::Suit suit{};
        int timer = 0;
    };

    void showEntry(const wattn::LogEntry& entry, Redraw& redraw, const Context& ctx);
    void submit(const wattn::Action& action, Redraw& redraw);
    void onHumanTurnStart(const Context& ctx);
    bool humanCanRaise() const;
    bool allowed(const wattn::Action& a) const;
    bool caughtUp() const;
    std::string seatName(Language lang, int seat) const;
    int screenPos(int seat) const;
    TableGuide* activeGuide(const Context& ctx);
    TableGuide::Env env(const Context& ctx, const SeatNamer& namer);
    void handleCard(const stubn::ui::InputFrame& input, Outcome& out);
    void handleRaiseButton(const stubn::ui::InputFrame& input, Outcome& out);
    void handleAskButtons(const stubn::ui::InputFrame& input, Outcome& out);

    // Drawing helpers (wattn_screen_draw.cpp).
    void drawHeader(stubn::gfx::Canvas& canvas, Language lang) const;
    void drawPlaques(stubn::gfx::Canvas& canvas, Language lang) const;
    void drawTrick(stubn::gfx::Canvas& canvas) const;
    void drawFirstTrick(stubn::gfx::Canvas& canvas) const;
    void drawBubbles(stubn::gfx::Canvas& canvas, Language lang) const;
    void drawResult(stubn::gfx::Canvas& canvas, Language lang) const;
    void drawMatchResult(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawTrickHistory(stubn::gfx::Canvas& canvas, Language lang) const;
    void drawCardCounts(stubn::gfx::Canvas& canvas) const;
    // Living card figures: which motion a card shows and for how long.
    stubn::theme::CardMotion tableMotion(const wattn::Trick& t, int i, std::uint32_t& tick) const;
    stubn::theme::CardMotion handMotion(int i, std::uint32_t& tick) const;
    std::uint32_t tableAnimKey() const;
    std::uint32_t handAnimKey() const;
    void applyPace(const Context& ctx);
    bool knowsContract() const;
    void drawHelpOverlay(stubn::gfx::Canvas& canvas, Language lang) const;
    std::string statusText(Language lang, bool assist) const;
    void drawHand(stubn::gfx::Canvas& canvas, const std::optional<wattn::Advice>& tip) const;
    void drawDecisions(stubn::gfx::Canvas& canvas, Language lang, const std::optional<wattn::Advice>& tip,
                       bool assist) const;
    std::optional<wattn::Advice> visibleTip(const Context& ctx) const;
    std::optional<stubn::gfx::Rect> requiredRect() const;

    LocalPort local_;
    MatchPort* port_ = nullptr;
    TableGuide* tutorial_ = nullptr;
    Assistant assistant_;
    stubn::ui::Coach coach_;
    std::optional<wattn::Game> view_;
    std::size_t shown_ = 0;        ///< Log entries applied to view_.
    std::size_t submittedAt_ = 0;  ///< Log size when we last submitted (+1), 0 = none.
    std::array<Bubble, wattn::kSeats> bubbles_{};

    /// Card movement on the top screen. While running, input and log replay wait.
    struct Animation {
        enum class Kind { None, Play, Collect, Deal } kind = Kind::None;
        int frame = 0;
        int frames = 0;
    };
    Animation anim_{};
    void startDeal();
    int timer_ = 0;
    std::uint32_t ticks_ = 0;           ///< Frames since the screen started.
    std::array<std::uint32_t, wattn::kSeats> landedAt_{};  ///< When each seat's card landed.
    std::uint32_t trickShownAt_ = 0;
    std::uint32_t topAnimKey_ = 0, bottomAnimKey_ = 0;
    ResultCheck shownCheck_ = ResultCheck::None;  ///< Fair-play verdict on screen.
    bool showTrick_ = false;
    bool paused_ = false;
    bool helpOpen_ = false;
    bool humanTurn_ = false;
    bool raisePressed_ = false;
    bool raiseTouch_ = false;
    int askTouch_ = -1;    ///< Request button the touch started on.
    int askPressed_ = -1;  ///< Request button held down.
    bool resultSound_ = false;  ///< Win/lose jingle already played for this result.
    bool handAnnounced_ = false;///< Guide was told about the current hand.
    bool assistOn_ = true;      ///< Cached from settings for drawing.
    int selected_ = -1;
    std::string trickLine_;     ///< Why the last trick went to its winner.
    std::vector<wattn::Trick> handTricks_;
    // Pace (from the player's settings, applied every frame).
    int cpuDelay_ = 48;
    int trickDelay_ = 75;
    bool manualTricks_ = false;
    bool animate_ = true;

    std::optional<cards::Card> counterpart_;
    int revealFrames_ = 0;
    stubn::ui::FocusList hand_;
    stubn::ui::FocusList answer_;
    stubn::ui::FocusList continue_;
    stubn::ui::FocusList pause_;
    stubn::ui::FocusList results_;
};

}  // namespace kortnen
