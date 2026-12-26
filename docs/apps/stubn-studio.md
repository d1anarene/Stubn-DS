# Stubn Studio — beats, sampling and vocals on the DS

A small music studio: a step sequencer with built-in sounds, a sampler for the
microphone, and one long vocal track that is streamed from the SD card.

**Status: first version, not yet tried on a console** (HW-26, HW-27).

## Pages (SELECT or the tabs)

| Page | What it does | Buttons |
| --- | --- | --- |
| **Beat** | Eight patterns, A to H: one bar of 16 steps on 8 tracks (kick, snare, hi-hat, clap, bass, lead, pad and your sample). START loops the pattern; choosing another one switches at the next bar | D-pad step, A on/off, X / Y note, L / R track, B + left/right tempo, B + A clear track, B + L / R pattern, B + down/up copy/paste |
| **Song** | Up to 64 bars, each playing one pattern. Tap a bar, then letters. The top screen shows the whole song with the vocal below it | D-pad bar, X / Y its pattern, A insert, B delete, L / R start/end, START plays from the bar |
| **Sample** | Records up to 4 seconds, cuts the silence, makes it loud, and plays it on 12 pads | X record/stop, D-pad pad, A play, L / R octave |
| **Vocal** | Records over the song after a one-bar count-in, up to 10 minutes; a new take replaces the old one | X record/stop, A on/off, left/right shift in 5 ms steps |
| **More** | Language, copy and paste pattern, new song, demo; the top screen shows mixer load, card speed and dropouts | D-pad, A |

START plays and stops on every page: the song on *Song* and *Vocal*, otherwise
the pattern without the vocal. The song ends after its last bar. It goes on
from the top while a take is recorded, or up to the bar in which a longer
vocal ends.

Use headphones for vocals, or the
microphone records the beat as well.

## Files

`/data/stubn-studio/`: `song.dat` (saved by itself), `sample.wav` and
`vocal.wav` (16-bit mono, 16,364 Hz; any audio program opens them).

## How it works

- `Engine` is a software mixer: 12 voices, linear interpolation, 32,728 Hz
  stereo. It runs in the sound interrupt on the DS and directly in tests and
  in `studio-preview`, with identical output.
- The mixer plays one frame every 1024 bus ticks and the microphone takes one
  sample every 2048, so a take cannot drift against the song.
- `MicCapture` uses the play position to put sample 0 of a take on the song's
  first beat. Only the fixed delay of the hardware remains; *Shift* corrects it.
- The card is only touched by the main loop, with two seconds of buffer in
  both directions. After a stall the vocal skips ahead and stays in time.
