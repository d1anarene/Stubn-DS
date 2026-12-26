#pragma once

// Raafn DS application: title, training room and round duels. Platform
// independent; the DS entry point and the desktop preview drive it.

#include <cstdint>
#include <string>
#include <vector>

#include "duel.hpp"
#include "settings.hpp"
#include "sound.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"
#include "wireless.hpp"

namespace raafn {

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

/// Bottom-screen controls in the arena (touch and buttons).
enum class Pad {
    Left,
    Right,
    Punch,
    Kick,
    Block,
    Back,
    Jump,
    Crouch,
    LowPunch,
    LowKick,
    Special,
    LowSpecial,
    Super,
    Count
};

class App {
public:
    /// `settingsPath`: where to remember language, volumes and the last pick
    /// (empty: nothing is saved, e.g. in tests and previews).
    explicit App(std::string settingsPath = {}, Wireless::Radio* radio = nullptr);

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    enum class Screen { Title, Select, Training, Duel, Lobby };
    static constexpr int kWirelessButton = 6;
    static gfx::Rect lobbyButton(int i) { return {28, 54 + i * 32, 200, 28}; }
    const Wireless& wireless() const { return link_; }
    Screen screen() const { return screen_; }
    Language language() const { return lang_; }
    const Fight& fight() const { return fight_; }

    const raafn::Duel& duel() const { return duel_; }

    static gfx::Rect padRect(Pad p);
    static gfx::Rect titleButton(int i);
    /// Character select: a grid of portraits (legend order), 4 x 3.
    static gfx::Rect fighterCard(int i);
    /// Character select: "Select" next to "Back".
    static gfx::Rect selectButton() { return {174, 4, 76, 25}; }
    static gfx::Rect movesButton() { return {70, 4, 98, 25}; }
    static constexpr int kFighters = kLegendCount;
    /// The legend at roster position `i` (Ötzi first).
    static const FighterArt& rosterArt(int i) { return legendArt(i); }
    int picked() const { return pick_; }
    /// Story uses a fixed route. Duel cycles through the other legends.
    int rival() const;
    bool chapterIntro() const { return intro_; }
    int chapter() const { return chapter_; }
    /// "Next round" / "Rematch" after a duel round.
    static gfx::Rect continueButton() { return {43, 97, 170, 30}; }

private:
    Redraw updateLobby(const stubn::ui::InputFrame& in);
    void drawLobby(gfx::Canvas& top, gfx::Canvas& bottom);
    int localSide() const { return multiplayer_ ? link_.side() : 0; }
    Redraw updateTitle(const stubn::ui::InputFrame& in);
    Redraw updateArena(const stubn::ui::InputFrame& in);
    Redraw updateSelect(const stubn::ui::InputFrame& in);
    void drawSelect(gfx::Canvas& top, gfx::Canvas& bottom);
    void startRound(Screen mode);
    /// Starts a new duel or training session with the next fight track.
    void enterArena(Screen mode);
    void updateMusic();
    void saveSettings();
    void sounds(const Fight::Events& events);
    void drawTitle(gfx::Canvas& top, gfx::Canvas& bottom);
    void drawStage(gfx::Canvas& top, int camera) const;
    int cameraTarget() const;
    void drawArenaTop(gfx::Canvas& top);
    void drawArenaBottom(gfx::Canvas& bottom);

    Wireless link_;
    bool multiplayer_ = false;
    int lobbyFocus_ = 0;
    std::array<Wireless::Radio::HostInfo, 4> hosts_{};
    int hostCount_ = 0;
    unsigned ready_ = 0;
    Screen screen_ = Screen::Title;
    Language lang_ = Language::German;
    int focus_ = 0;
    bool story_ = false;
    bool intro_ = false;
    int chapter_ = 0;
    bool cooldownShown_ = false;
    void leaveArena();
    bool storyWon() const;
    std::vector<gfx::Color> stage_;  ///< Pre-rendered backdrop, kWorldWidth wide.
    int camera_ = 0;                 ///< World x shown at the left screen edge.
    Fight fight_;
    raafn::Duel duel_;
    int impactTicks_ = 0;
    gfx::Point impact_{};
    bool blocked_ = false;
    std::uint32_t padHeld_ = 0;  ///< Bit per Pad shown pressed.
    int koTimer_ = 0;            ///< Frames until the knocked-out partner gets up.
    int fightTrack_ = kFightTracks - 1;
    Screen mode_ = Screen::Duel;  ///< What the character select leads to.
    bool showMoves_ = false;
    int pick_ = 0;   ///< Chosen legend (rosterArt).
    int rival_ = 1;  ///< Next CPU legend (see rival()).
    std::uint32_t tick_ = 0;
    int comboShown_ = 0;  ///< Hits of the last combo, shown for a moment.
    int comboTicks_ = 0;
    int comboSide_ = 0;
    int meterShown_ = -1;
    std::string settingsPath_;
    bool saveFailed_ = false;
};

}  // namespace raafn
