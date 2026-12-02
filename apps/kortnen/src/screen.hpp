#pragma once

#include "settings.hpp"
#include <string>

#include "strings.hpp"

namespace kortnen {

/// Which screens need to be redrawn after an update.
struct Redraw {
    bool top = false;
    bool bottom = false;

    bool any() const { return top || bottom; }
    Redraw& operator|=(Redraw o) {
        top = top || o.top;
        bottom = bottom || o.bottom;
        return *this;
    }
};

enum class ScreenId { Title, WattnMenu, GameSetup, Name, Appearance, Wattn, Multiplayer };

/// Where a menu wants to go next.
enum class Nav {
    None,
    Back,          ///< Previous screen.
    WattnMenu,
    NewGame,       ///< Game setup before a new match.
    GameDefaults,  ///< Game setup as default settings (from the Wattn menu).
    Name,
    Appearance,
    StartGame,
    Continue,
    Tutorial,
    Multiplayer,
    Title,
};

/// State shared by all screens.
struct Context {
    Settings settings;
    std::string firmwareName;  ///< Name from the DS user settings.
    bool hasSave = false;      ///< A saved singleplayer match exists.
    bool canSave = false;      ///< A filesystem is available for saving.

    /// The name shown for the local player.
    std::string playerName() const { return settings.playerName.empty() ? firmwareName : settings.playerName; }
};

struct MenuOutcome {
    Redraw redraw;
    Nav nav = Nav::None;
    bool settingsChanged = false;
};

}  // namespace kortnen
