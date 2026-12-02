#pragma once

#include "settings.hpp"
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

enum class ScreenId { Title, Wattn, Multiplayer, Settings };

/// State shared by all screens.
struct Context {
    Settings settings;
};

}  // namespace kortnen
