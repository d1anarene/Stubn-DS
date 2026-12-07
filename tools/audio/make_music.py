#!/usr/bin/env python3
"""Composes the Stubn DS chiptune soundtrack and writes it as XM modules.

All music is original and written as text (see songs.py): melodies as note
tokens, harmony as chord symbols, bass/comping/drums as one-bar pattern
strings. arranger.py turns sections into tracker patterns, xm.py writes the
modules with synthesized chip instruments. Maxmod plays them on the DS
(mmutil packs them into each app's sound bank).

Usage:
    python3 tools/audio/make_music.py assets/music            # write all .xm
    python3 tools/audio/make_music.py assets/music --mp3 DIR  # + previews (ffmpeg)

Notation
    melody   "E5:4 G5:2 r:2 ~:4"   note:rows, r = rest, ~ = hold longer
    chords   "C Am F G7"           one chord per bar; "C-G" splits a bar
    patterns one character per row, the string is one bar long:
             bass/line/comp: 1 3 5 7 8 chord tones (8 = octave), c = chord
             stab, - = key off, . = nothing
             drums: k kick, s snare, n noise (chains); hats: h closed, o open
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from songs import SONGS  # noqa: E402


def render_mp3(xm_path, mp3_path, seconds=None):
    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-i", xm_path]
    if seconds:
        cmd += ["-t", str(seconds)]
    cmd += ["-ac", "2", "-b:a", "160k", mp3_path]
    subprocess.run(cmd, check=True)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    out_dir = argv[1]
    mp3_dir = argv[argv.index("--mp3") + 1] if "--mp3" in argv else None
    for song in SONGS:
        path = os.path.join(out_dir, song.file + ".xm")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = song.build().encode()
        with open(path, "wb") as f:
            f.write(data)
        print(f"wrote {path} ({len(data)} bytes)")
        if mp3_dir:
            os.makedirs(mp3_dir, exist_ok=True)
            mp3 = os.path.join(mp3_dir, song.file.replace("/", "-") + ".mp3")
            render_mp3(path, mp3)
            print(f"rendered {mp3}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
