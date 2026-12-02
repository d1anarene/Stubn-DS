#pragma once

namespace kortnen {

/// Sound effects. The platform installs a handler that plays them (Maxmod on
/// the DS); desktop builds and tests ignore them or record them.
enum class Sfx { Card, Collect, Click, Knock, Turn, Win, Lose, Count };

using SfxHandler = void (*)(Sfx);

void setSfxHandler(SfxHandler handler);
void playSfx(Sfx sfx);
/// Mutes or unmutes all effects (player setting).
void setSfxEnabled(bool enabled);

}  // namespace kortnen
