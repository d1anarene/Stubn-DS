# Stubn Studio — beats, sampling and vocals on the DS

A small music studio: a step sequencer with built-in sounds, a sampler for the
microphone, and one long vocal track that is streamed from the SD card.

**Status: prototype.** It exists to find out whether the DS and DSi can do
this well (HW-26) before more is built on top.

## Pages (SELECT or the tabs)

| Page | What it does | Buttons |
| --- | --- | --- |
| **Beat** | One bar of 16 steps on 8 tracks: kick, snare, hi-hat, clap, bass, lead, pad and your sample | D-pad step, A on/off, X / Y note, L / R track, B + left/right tempo, B + A clear track |
| **Sample** | Records up to 4 seconds, cuts the silence, makes it loud, and plays it on 12 pads | X record/stop, D-pad pad, A play, L / R octave |
| **Vocal** | Records over the song after a one-bar count-in, up to 10 minutes; a new take replaces the old one | X record/stop, A on/off, left/right shift in 5 ms steps |
| **More** | Language, new song, demo; the top screen shows mixer load, card speed and dropouts | D-pad, A |

START plays and stops on every page. Use headphones for vocals, or the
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
