#pragma once

// Raafn's sounds and music, played through stubn::audio (Maxmod on the DS;
// silent on the desktop unless a test installs a recording backend).

namespace raafn {

/// Sound effects (assets/sfx-raafn); the numbers are the backend's effect ids.
enum class Sfx {
    Move,
    Confirm,
    Back,
    Whoosh,
    Hit,
    HeavyHit,
    Block,
    Ko,
    Round,
    Victory,
    Defeat,
    Ice,
    Magic,
    Super,
    Count
};

/// Music (assets/music/raafn). The menu loops; fight tracks end after about
/// two minutes and the next one follows.
enum class Music { Menu, Fight1, Fight2, Fight3, Count };
inline constexpr int kFightTracks = 3;

}  // namespace raafn
