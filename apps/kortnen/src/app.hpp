#pragma once

#include <cstdint>

#include "menus.hpp"
#include "multiplayer_screen.hpp"
#include "radio.hpp"
#include "savegame.hpp"
#include "screen.hpp"
#include "settings.hpp"
#include "sound.hpp"
#include "stubn/crypto/crypto.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"
#include "tutorial.hpp"
#include "wattn_screen.hpp"

namespace kortnen {

/// The whole application, independent of the platform: feed it one
/// InputFrame per frame and draw when it reports changes.
class App {
public:
    /// Platform services; all optional. They must outlive the App.
    struct Services {
        Radio* radio = nullptr;                ///< Local wireless (null: none).
        const SettingsFile* settings = nullptr;///< Preferences on the SD card.
        const SaveFile* save = nullptr;        ///< Saved singleplayer match.
        std::string firmwareName;              ///< The DS user's name.
    };

    App() : App(Services{}) {}
    explicit App(Services services);

    /// Advances one frame. Returns which screens must be redrawn.
    Redraw update(const stubn::ui::InputFrame& input);
    /// Adds platform noise (timer values, raw touch readings, the clock) to
    /// the randomness behind multiplayer sessions. The DS has no hardware RNG.
    void mixEntropy(std::uint32_t noise) { entropy_.mix(noise); }
    void draw(stubn::gfx::Canvas& top, stubn::gfx::Canvas& bottom, Redraw which) const;

    ScreenId screen() const { return screen_; }
    const Context& context() const { return ctx_; }
    const WattnScreen& wattn() const { return wattn_; }
    const MultiplayerScreen& multiplayer() const { return multiplayer_; }
    const GameSetupScreen& gameSetup() const { return setup_; }
    const AppearanceScreen& appearance() const { return appearance_; }
    const NameScreen& nameScreen() const { return name_; }

    /// Screen fade (0 = none … 16 = black) for the platform to apply as
    /// master brightness during screen changes.
    int fadeLevel() const;

    void saveSettings() const;

private:
    Redraw go(ScreenId next);
    Redraw handleNav(Nav nav);
    Redraw enterMatch();
    Redraw startLocalGame();
    Redraw continueGame();
    void applyPersonalSettings();
    void updateMusic();

    Services services_;
    NullRadio noRadio_;
    Radio& radio_;
    Context ctx_;
    ScreenId screen_ = ScreenId::Title;
    ScreenId setupReturn_ = ScreenId::WattnMenu;      ///< Where GameSetup's Back leads.
    ScreenId appearanceReturn_ = ScreenId::Title;     ///< Where Appearance's Back leads.
    TitleScreen title_;
    WattnMenuScreen wattnMenu_;
    GameSetupScreen setup_;
    NameScreen name_;
    AppearanceScreen appearance_;
    WattnScreen wattn_;
    MultiplayerScreen multiplayer_;
    Tutorial tutorial_;
    LocalPort local_;
    bool networkGame_ = false;
    bool tutorialGame_ = false;
    std::uint64_t frames_ = 0;
    int gameTrack_ = kGameTracks - 1;  ///< Table tune of the current match (the first match gets 0).
    stubn::crypto::Entropy entropy_;  ///< Fed with input timing every frame.
    int fade_ = 0;  ///< Frames left in the current fade-in.
};

}  // namespace kortnen
