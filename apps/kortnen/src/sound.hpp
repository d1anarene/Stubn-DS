#pragma once

// Kortnen's sounds and music, played through stubn::audio (Maxmod on the DS;
// silent on the desktop unless a test installs a recording backend).

namespace kortnen {

/// Sound effects; the numbers are the backend's effect ids.
enum class Sfx { Card, Collect, Click, Knock, Turn, Win, Lose, Move, Back, Count };

/// Music tracks (assets/music/kortnen); the numbers are the backend's track ids.
enum class Music { Menu, Game1, Game2, Game3, Game4, Count };
inline constexpr int kGameTracks = 4;

void playSfx(Sfx sfx);
/// Maps the shared interface cues (move, confirm, back) to Kortnen's effects.
void installSoundCues();

}  // namespace kortnen
