#!/usr/bin/env python3
"""Composes the Stubn DS chiptune soundtrack and writes it as XM modules.

All music is original and written as text (see songs.py): melodies as note
tokens, harmony as chord symbols, bass/comping/drums as one-bar pattern
strings. arranger.py turns sections into tracker patterns, xm.py writes the
modules with synthesized chip instruments. Maxmod plays them on the DS
(mmutil packs them into each app's sound bank).

Usage:
    python3 tools/audio/make_music.py assets/music            # write all .xm
    python3 tools/audio/make_music.py assets/music --mp3 DIR  # + titled MP3 previews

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


GAMES = {"kortnen": "Kortnen DS", "raafn": "Raafn DS"}


def render_mp3(xm_path, mp3_path, title, album, track):
    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-i", xm_path, "-ac", "2", "-b:a", "160k",
           "-metadata", f"title={title}", "-metadata", f"album={album}",
           "-metadata", "artist=Stubn DS", "-metadata", f"track={track}", mp3_path]
    subprocess.run(cmd, check=True)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    out_dir = argv[1]
    mp3_dir = argv[argv.index("--mp3") + 1] if "--mp3" in argv else None
    tracks = {}
    for song in SONGS:
        path = os.path.join(out_dir, song.file + ".xm")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = song.build().encode()
        with open(path, "wb") as f:
            f.write(data)
        print(f"wrote {path} ({len(data)} bytes)")
        if mp3_dir:
            os.makedirs(mp3_dir, exist_ok=True)
            game = song.file.split("/")[0]
            tracks[game] = tracks.get(game, 0) + 1
            album = GAMES.get(game, game)
            name = f"{album} - {tracks[game]:02d} {song.title}"
            mp3 = os.path.join(mp3_dir, name + ".mp3")
            render_mp3(path, mp3, song.title, album, tracks[game])
            print(f"rendered {mp3}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
