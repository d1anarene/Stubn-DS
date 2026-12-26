#pragma once

// The built-in sounds, synthesized with integer maths at start-up: no
// samples to license and nothing to store in the ROM.

#include "engine.hpp"

namespace studio {

/// Computes all built-in samples. Safe to call more than once.
void buildKit();

/// Tracks 0..6: kick, snare, hi-hat, clap, bass, lead, pad.
Instrument kitInstrument(int track);
/// Metronome for the count-in.
Instrument kitClick();

/// Patterns A to C and an eight-bar song, so the first press of Play makes
/// music.
void loadDemo(Engine& engine);
/// Empties all patterns; the song is one bar of pattern A.
void clearSong(Engine& engine);
/// Note a track starts with when a step is switched on.
int defaultNote(int track);
/// Tracks where the note matters (not the drums).
constexpr bool isPitched(int track) {
    return track >= 4;
}

}  // namespace studio
