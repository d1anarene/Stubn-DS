#include "sound.hpp"

namespace kortnen {

namespace {
SfxHandler gHandler = nullptr;
bool gEnabled = true;
}

void setSfxEnabled(bool enabled) { gEnabled = enabled; }

void setSfxHandler(SfxHandler handler) { gHandler = handler; }

void playSfx(Sfx sfx) {
    if (gHandler && gEnabled) gHandler(sfx);
}

}  // namespace kortnen
