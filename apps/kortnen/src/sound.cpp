#include "sound.hpp"

namespace kortnen {

namespace {
SfxHandler gHandler = nullptr;
}

void setSfxHandler(SfxHandler handler) { gHandler = handler; }

void playSfx(Sfx sfx) {
    if (gHandler) gHandler(sfx);
}

}  // namespace kortnen
