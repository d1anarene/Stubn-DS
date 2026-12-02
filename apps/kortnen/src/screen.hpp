#pragma once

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

enum class ScreenId { Title, Wattn, Multiplayer, About };

/// State shared by all screens.
struct Context {
    Language language = Language::German;
};

}  // namespace kortnen
