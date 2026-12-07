#include "sound.hpp"

#include "stubn/audio/audio.hpp"

namespace kortnen {

void playSfx(Sfx sfx) { stubn::audio::playEffect(static_cast<int>(sfx)); }

void installSoundCues() {
    stubn::audio::setCueEffects(static_cast<int>(Sfx::Move), static_cast<int>(Sfx::Click),
                                static_cast<int>(Sfx::Back));
}

}  // namespace kortnen
