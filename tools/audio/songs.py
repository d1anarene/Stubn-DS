"""The Stubn DS soundtrack. Original compositions, written for these games.

Kortnen DS (card game, loops): alpine dance forms in chip sound.
    kortnen/menu   "Stubn"        3/4 Ländler, F major, warm bells
    kortnen/game1  "Kortnrunde"   2/4 polka, G major with a C major trio
    kortnen/game2  "Schneid"      4/4 minor groove, D minor, keygen arps
    kortnen/game3  "Törggelen"    6/8 jig, D major / B minor
    kortnen/game4  "Gartenfest"   Böhmische polka for village band, Bb with an Eb trio

Raafn DS (fighting game): menu loops, fight tracks end after ~2½ minutes.
    raafn/menu     "Raafn!"       heroic E minor anthem
    raafn/fight1   "Rosengarten"  Laurin's garden, A minor, 150 bpm
    raafn/fight2   "Similaun"     the glacier, B minor, galloping, 160 bpm
    raafn/fight3   "Krampuslauf"  D minor with phrygian E flat, bells, 138 bpm
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arranger import Song  # noqa: E402

SONGS = []


def song(*args, **kw):
    s = Song(*args, **kw)
    SONGS.append(s)
    return s


# ===========================================================================
# Kortnen DS
# ===========================================================================

# --- "Stubn": the menu. A slow Ländler in the warm parlour. ----------------
s = song("kortnen/menu", "Stubn", bpm=138, rows_per_bar=12)
WALTZ_BASS = "1.......5..."
WALTZ_COMP = "....c...c..."
WALTZ_HATS = "....h...h..."
s.section("intro", bars=4, chords="F F C7 F", arp="arp", bass=WALTZ_BASS, comp=WALTZ_COMP,
          extra="1...5...8...", volumes={"arp": 16})
s.section("a", bars=16, lead_inst="bell", echo=True,
          chords="F F C7 C7 C7 C7 F F F F7 Bb Bb F C7 F F",
          lead="C5:4 A4:2 C5:2 F5:4 | E5:2 F5:2 A5:4 F5:4 | G5:6 E5:2 C5:4 | Bb4:4 C5:4 E5:4 |"
               "G5:4 Bb5:4 G5:4 | E5:2 F5:2 G5:4 E5:4 | F5:4 A5:4 C6:4 | A5:8 r:4 |"
               "C5:4 A4:2 C5:2 F5:4 | Eb5:4 F5:4 A5:4 | D6:6 C6:2 Bb5:4 | F5:4 G5:2 A5:2 Bb5:4 |"
               "A5:4 C6:2 A5:2 F5:4 | G5:4 Bb5:2 G5:2 E5:4 | F5:12 | r:12",
          bass=WALTZ_BASS, comp=WALTZ_COMP, hats=WALTZ_HATS, drums="k...........")
s.section("b", bars=16, lead_inst="thin", chords="Bb Bb F F C7 C7 F F Bb Bb F Dm Gm C7 F F",
          lead="D5:4 F5:4 Bb5:4 | A5:4 G5:4 F5:4 | C5:4 F5:4 A5:4 | G5:4 F5:4 E5:4 |"
               "E5:4 G5:4 C6:4 | Bb5:4 A5:4 G5:4 | A5:6 G5:2 F5:4 | C5:12 |"
               "D5:4 F5:4 Bb5:4 | D6:4 C6:4 Bb5:4 | A5:4 F5:4 C5:4 | D5:4 F5:4 A5:4 |"
               "Bb5:6 A5:2 G5:4 | E5:4 G5:4 Bb5:4 | A5:4 C6:4 A5:2 G5:2 | F5:8 r:4",
          bass=WALTZ_BASS, comp=WALTZ_COMP, hats=WALTZ_HATS, drums="k...........",
          extra="1...........", extra_inst="bell", extra_octave=6, volumes={"extra": 22})
s.play("intro")
s.loop_here()
s.play("a")
s.play("b")
s.play("a", lead_inst="lead", lead_octave=-1, echo=True)

# --- "Kortnrunde": a polka for playing cards. ------------------------------
s = song("kortnen/game1", "Kortnrunde", bpm=132, rows_per_bar=8)
POLKA_BASS = "1...5..."
POLKA_COMP = "..c...c."
POLKA_DRUMS = "k...k..."
POLKA_FILL = "k.s.ssss"
POLKA_HATS = "..h...h."
s.section("intro", bars=4, chords="G G D7 G", bass=POLKA_BASS, comp=POLKA_COMP,
          drums=POLKA_DRUMS, fill=POLKA_FILL, hats=POLKA_HATS)
s.section("a", bars=16, chords="G G D D D7 D7 G G G G C C G D G G",
          lead="D5:2 B4:1 C5:1 D5:2 G5:2 | F#5:1 G5:1 A5:2 G5:2 D5:2 |"
               "E5:2 C5:1 D5:1 E5:2 A5:2 | G5:1 F#5:1 E5:2 D5:2 r:2 |"
               "C5:2 A4:1 B4:1 C5:2 F#5:2 | E5:1 F#5:1 G5:2 F#5:2 C5:2 |"
               "B4:2 D5:2 G5:2 B5:2 | A5:2 G5:2 G5:2 r:2 |"
               "D5:2 B4:1 C5:1 D5:2 G5:2 | B5:2 A5:1 G5:1 F#5:2 G5:2 |"
               "E5:2 G5:2 C6:2 E5:2 | D5:1 E5:1 F#5:2 G5:2 A5:2 |"
               "B5:2 A5:1 G5:1 D5:2 B4:2 | C5:2 E5:2 F#5:2 A5:2 | G5:2 D5:2 B4:2 D5:2 | G5:4 r:4",
          bass=POLKA_BASS, comp=POLKA_COMP, drums=POLKA_DRUMS, fill=POLKA_FILL, hats=POLKA_HATS)
s.section("trio", bars=16, lead_inst="square", chords="C C G7 G7 G7 G7 C C C C F F C G7 C C",
          lead="E5:4 G5:4 | C6:4 G5:2 E5:2 | F5:4 D5:4 | B4:4 r:2 G4:2 |"
               "D5:2 F5:2 B5:2 A5:2 | G5:2 F5:2 E5:2 D5:2 | E5:4 C5:4 | G5:4 r:4 |"
               "E5:4 G5:4 | C6:4 E6:2 D6:2 | C6:2 A5:2 F5:2 A5:2 | C6:4 r:2 A5:2 |"
               "G5:2 E5:2 C5:2 E5:2 | D5:2 F5:2 B5:2 D6:2 | C6:4 G5:2 E5:2 | C5:4 r:4",
          bass=POLKA_BASS, comp=POLKA_COMP, drums=POLKA_DRUMS, fill=POLKA_FILL, hats=POLKA_HATS,
          extra="1.......", extra_octave=6, volumes={"extra": 20})
s.play("intro")
s.loop_here()
s.play("a")
s.play("a", echo=True, lead_inst="thin")
s.play("trio")
s.play("trio", echo=True)
s.play("a", lead_octave=-1, lead_inst="square")

# --- "Schneid": a cool minor groove (Schneid = nerve, guts). ---------------
s = song("kortnen/game2", "Schneid", bpm=108)
GROOVE_BASS = "1.....1.8...5.7."
GROOVE_DRUMS = "k.....k...s....."
GROOVE_FILL = "k.....k...s.s.ss"
GROOVE_HATS = "h.h.h.h.h.h.h.o."
s.section("intro", bars=4, chords="Dm Dm Bb A", arp="arp", bass=GROOVE_BASS, hats=GROOVE_HATS)
s.section("a", bars=16, lead_inst="thin", arp="arp",
          chords="Dm Dm Bb Bb Gm Gm A A Dm Dm Bb Bb Gm Gm A Dm",
          lead="D5:3 F5:3 A5:2 G5:2 F5:2 E5:2 F5:2 | D5:6 r:2 A4:2 C5:2 D5:2 E5:2 |"
               "F5:3 D5:3 Bb4:2 C5:2 D5:2 F5:4 | G5:6 F5:2 D5:8 |"
               "G5:3 Bb5:3 D6:2 C6:2 Bb5:2 A5:2 G5:2 | Bb5:4 A5:4 G5:4 F5:4 |"
               "E5:3 C#5:3 A4:2 C#5:2 E5:2 G5:4 | A5:8 r:8 |"
               "D5:3 F5:3 A5:2 G5:2 F5:2 E5:2 F5:2 | D5:6 r:2 A4:2 C5:2 D5:2 E5:2 |"
               "F5:3 D5:3 Bb4:2 C5:2 D5:2 F5:4 | G5:6 F5:2 D5:8 |"
               "G5:3 Bb5:3 D6:2 C6:2 Bb5:2 A5:2 G5:2 | Bb5:4 A5:4 G5:4 F5:4 |"
               "E5:3 G5:3 A5:2 C#6:4 E6:4 | D6:8 r:8",
          bass=GROOVE_BASS, drums=GROOVE_DRUMS, fill=GROOVE_FILL, hats=GROOVE_HATS)
s.section("b", bars=8, lead_inst="lead", arp="arp", chords="F C Dm Bb F C Bb A7",
          lead="A5:4 C6:4 A5:2 G5:2 F5:4 | G5:4 E5:4 C5:8 | F5:4 A5:4 D6:6 C6:2 |"
               "Bb5:8 r:4 F5:4 | A5:4 C6:4 F6:4 E6:2 D6:2 | C6:4 G5:4 E5:4 G5:4 |"
               "F5:2 G5:2 A5:2 Bb5:2 D6:4 C6:4 | C#6:8 E6:4 A5:4",
          bass="1...1...5...8...", drums="k.......s.......", fill=GROOVE_FILL,
          hats="h.h.h.h.h.h.h.h.", comp="....c.......c...", comp_inst="pluck")
s.section("break", bars=8, chords="Dm Dm Bb Bb Gm Gm A A", arp="arp", bass=GROOVE_BASS,
          drums="k.......k.......", hats="..h...h...h...h.", extra="1...5...8...5...",
          extra_inst="bell", volumes={"arp": 30})
s.play("intro")
s.loop_here()
s.play("a")
s.play("b")
s.play("a", echo=True)
s.play("break")

# --- "Törggelen": an autumn jig (new wine and chestnuts). ------------------
s = song("kortnen/game3", "Törggelen", bpm=150, rows_per_bar=12)
JIG_BASS = "1.....5....."
JIG_COMP = "..c.c...c.c."
JIG_DRUMS = "k.....k....."
JIG_FILL = "k.....s.s.ss"
JIG_HATS = "h.h.h.h.h.h."
s.section("intro", bars=4, chords="D D A D", bass=JIG_BASS, comp=JIG_COMP, drums=JIG_DRUMS,
          hats=JIG_HATS, fill=JIG_FILL)
s.section("a", bars=16, chords="D D G D D D A A D D G D G A D D",
          lead="F#5:4 A5:2 D6:4 A5:2 | B5:2 A5:2 F#5:2 A5:4 F#5:2 | G5:4 B5:2 D6:4 B5:2 |"
               "A5:2 F#5:2 D5:2 F#5:6 | F#5:4 A5:2 D6:4 C#6:2 | B5:2 A5:2 G5:2 F#5:4 E5:2 |"
               "E5:4 C#5:2 E5:4 A5:2 | G5:2 F#5:2 E5:2 C#5:4 E5:2 |"
               "F#5:4 A5:2 D6:4 A5:2 | B5:2 C#6:2 D6:2 E6:4 D6:2 | B5:4 G5:2 D5:4 G5:2 |"
               "F#5:2 A5:2 D6:2 A5:4 F#5:2 | G5:2 B5:2 D6:2 B5:2 G5:2 B5:2 |"
               "A5:2 C#6:2 E6:2 C#6:2 A5:2 G5:2 | F#5:4 E5:2 D5:4 C#5:2 | D5:8 r:4",
          bass=JIG_BASS, comp=JIG_COMP, drums=JIG_DRUMS, fill=JIG_FILL, hats=JIG_HATS)
s.section("b", bars=16, lead_inst="square", chords="Bm Bm G G D D A A Bm Bm G G Em A D D",
          lead="D6:4 C#6:2 B5:4 F#5:2 | B5:2 C#6:2 D6:2 F#6:4 D6:2 | B5:4 A5:2 G5:4 D5:2 |"
               "G5:2 A5:2 B5:2 D6:6 | A5:4 F#5:2 D5:4 F#5:2 | A5:2 B5:2 A5:2 F#5:6 |"
               "E5:4 F#5:2 G5:4 A5:2 | C#6:6 A5:6 |"
               "D6:4 C#6:2 B5:4 F#5:2 | B5:2 C#6:2 D6:2 F#6:4 D6:2 | G6:4 F#6:2 E6:4 D6:2 |"
               "B5:6 D6:6 | E6:4 D6:2 B5:4 G5:2 | A5:4 C#6:2 E6:4 G5:2 | F#5:4 A5:2 D6:6 | r:12",
          bass=JIG_BASS, comp=JIG_COMP, drums=JIG_DRUMS, fill=JIG_FILL, hats=JIG_HATS,
          arp="arp", volumes={"arp": 14})
s.play("intro")
s.loop_here()
s.play("a")
s.play("b")
s.play("a", echo=True, lead_inst="thin")
s.play("b", echo=True, lead_inst="bell")

# --- "Gartenfest": a Böhmische polka, as the village band plays it. --------
# Flugelhorns in thirds, tuba on the beat, horns on the off-beat; a soft trio
# a fifth lower, then the trio again with cymbals ("Grandioso").
s = song("kortnen/game4", "Gartenfest", bpm=116, rows_per_bar=8)
TUBA = "1...5..."
OFF_THIRD = "..3...3."
OFF_FIFTH = "..5...5."
BAND_DRUMS = "k...k..."
BAND_FILL = "k...s.ss"
BAND_HATS = "..h...h."
BAND_CYMBAL = "..x...x."
BAND = dict(bass=TUBA, bass_inst="tuba", comp=OFF_THIRD, comp_inst="offbeat", extra=OFF_FIFTH,
            extra_inst="offbeat", extra_octave=4, drums=BAND_DRUMS, fill=BAND_FILL,
            hats=BAND_HATS, volumes={"bass": 58, "comp": 24, "extra": 22, "lead": 58,
                                     "second": 40})
s.section("intro", bars=4, chords="Bb F7 F7 Bb", lead_inst="flugel",
          lead="F5:2 F5:1 F5:1 Bb5:2 D6:2 | C6:2 C6:1 C6:1 A5:2 F5:2 |"
               "G5:2 A5:2 Bb5:2 C6:2 | D6:2 Bb5:2 F5:2 r:2", **BAND)
s.section("a", bars=16, chords="Bb Bb F7 F7 F7 F7 Bb Bb Bb Bb7 Eb Eb Bb F7 Bb Bb",
          lead_inst="flugel", second="3", key="Bb",
          lead="F5:2 D5:1 Eb5:1 F5:2 Bb5:2 | D6:2 C6:1 Bb5:1 F5:4 |"
               "Eb5:2 C5:1 D5:1 Eb5:2 A5:2 | C6:2 Bb5:1 A5:1 F5:4 |"
               "G5:2 A5:2 Bb5:2 C6:2 | Eb6:2 D6:1 C6:1 A5:2 F5:2 |"
               "Bb5:2 D6:2 C6:2 Bb5:2 | F5:4 r:4 |"
               "F5:2 D5:1 Eb5:1 F5:2 Bb5:2 | D6:2 C6:1 Bb5:1 Ab5:4 |"
               "G5:2 Bb5:2 Eb6:2 G5:2 | C6:2 Bb5:1 G5:1 Eb5:4 |"
               "D5:2 F5:2 Bb5:2 D6:2 | C6:2 A5:1 Bb5:1 C6:2 Eb6:2 |"
               "D6:2 Bb5:2 F5:2 D5:2 | Bb4:4 r:4", **BAND)
s.section("b", bars=16, chords="F7 F7 Bb Bb F7 F7 Bb Bb Eb Eb Bb Gm C7 F7 Bb Bb",
          lead_inst="tenorhorn", second="3", key="Bb",
          lead="A4:2 C5:2 Eb5:2 F5:2 | G5:2 F5:2 Eb5:2 C5:2 | D5:2 F5:2 Bb5:4 |"
               "Bb5:2 A5:1 Bb5:1 F5:4 | A4:2 C5:2 Eb5:2 F5:2 | A5:2 G5:2 F5:2 Eb5:2 |"
               "D5:2 Eb5:2 F5:2 D5:2 | Bb4:4 r:4 | G5:4 Eb5:2 G5:2 | Bb5:4 G5:4 |"
               "F5:2 D5:2 F5:2 Bb5:2 | D6:4 Bb5:4 | C6:2 Bb5:2 G5:2 E5:2 |"
               "F5:2 A5:2 C6:2 Eb6:2 | D6:2 F5:2 Bb5:2 A5:2 | Bb5:4 r:4", **BAND)
s.section("trio", bars=16, chords="Eb Eb Bb7 Bb7 Bb7 Bb7 Eb Eb Eb Eb7 Ab Ab Eb Bb7 Eb Eb",
          lead_inst="flugel", second="3", key="Eb",
          lead="G5:6 F5:1 G5:1 | Bb5:4 G5:4 | F5:6 Eb5:1 F5:1 | Ab5:4 F5:4 |"
               "D5:2 F5:2 Ab5:2 Bb5:2 | D6:4 C6:2 Ab5:2 | G5:4 Bb5:2 G5:2 | Eb5:4 r:4 |"
               "G5:6 F5:1 G5:1 | Bb5:4 Db6:4 | C6:6 Bb5:1 Ab5:1 | Eb5:4 C6:4 |"
               "Bb5:4 G5:2 Eb5:2 | F5:2 Ab5:2 D6:2 C6:2 | Bb5:4 G5:2 F5:2 | Eb5:4 r:4", **BAND)
s.play("intro")
s.loop_here()
s.play("a")
s.play("a", second="6")
s.play("b")
s.play("b", lead_inst="flugel")
s.play("a")
s.play("trio")
s.play("trio", hats=BAND_CYMBAL, lead_octave=1, second="6")
s.play("trio", hats=BAND_CYMBAL)

# ===========================================================================
# Raafn DS
# ===========================================================================

ROCK_DRUMS = "k...s...k.k.s..."
ROCK_FILL = "k...s...s.s.ssss"
EIGHTH_HATS = "h.h.h.h.h.h.h.h."
OCTAVE_BASS = "1.8.1.8.1.8.1.8."

# --- "Raafn!": the title. Heroic, a bit silly, very proud. -----------------
s = song("raafn/menu", "Raafn!", bpm=140)
s.section("intro", bars=4, chords="Em C G D", arp="arp", bass="1...............",
          bass_inst="pluckbass", hats="h...h...h...h.o.", volumes={"arp": 30})
s.section("verse", bars=8, lead_inst="saw", arp="arp", chords="Em C G D Em C D B",
          lead="E5:4 G5:4 B5:6 A5:2 | G5:6 E5:2 C5:8 | D5:4 G5:4 B5:4 D6:4 | C6:6 B5:2 A5:8 |"
               "B5:4 E6:4 D6:2 B5:2 G5:4 | A5:4 G5:4 E5:4 G5:4 | F#5:4 A5:4 D6:4 C6:4 |"
               "B5:8 D#6:4 F#6:4",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums=ROCK_DRUMS, fill=ROCK_FILL,
          hats=EIGHTH_HATS)
s.section("chorus", bars=8, lead_inst="lead", arp="arp", chords="C D Bm Em Am D G B",
          lead="E6:6 D6:2 C6:4 G5:4 | F#5:6 G5:2 A5:8 | D6:6 C#6:2 B5:4 F#5:4 | G5:4 B5:4 E6:8 |"
               "E6:4 C6:4 A5:4 C6:4 | D6:6 C6:2 A5:8 | B5:4 D6:4 G6:8 | F#6:8 D#6:4 B5:4",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums="k...s...k...s...", fill=ROCK_FILL,
          hats="h.h.o.h.h.h.o.h.", extra="1.5.8.5.1.5.8.5.", extra_inst="pluck",
          volumes={"extra": 22})
s.play("intro")
s.loop_here()
s.play("verse")
s.play("chorus")
s.play("verse", echo=True)
s.play("chorus", echo=True)

# --- "Rosengarten": fight in Laurin's rose garden. -------------------------
s = song("raafn/fight1", "Rosengarten", bpm=150, loop=False)
s.section("intro", bars=4, chords="Am Am F E", arp="arp", bass=OCTAVE_BASS,
          bass_inst="pluckbass", drums="k.......k.......", fill=ROCK_FILL,
          hats=EIGHTH_HATS, volumes={"arp": 30})
s.section("a", bars=8, lead_inst="lead", arp="arp", chords="Am F C G Am F E E",
          lead="A4:2 C5:2 E5:2 A5:4 G5:2 E5:2 C5:2 | F5:4 E5:2 C5:2 A4:8 |"
               "G4:2 C5:2 E5:2 G5:4 E5:2 C5:2 G5:2 | B5:6 A5:2 G5:4 D5:4 |"
               "A5:2 B5:2 C6:4 B5:2 A5:2 E5:4 | F5:2 G5:2 A5:4 C6:4 A5:4 |"
               "G#5:6 E5:2 B4:4 E5:4 | G#5:2 A5:2 B5:4 D6:8",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums=ROCK_DRUMS, fill=ROCK_FILL,
          hats=EIGHTH_HATS)
s.section("b", bars=8, lead_inst="saw", arp="arp", chords="Dm Am F E Dm Am F E",
          lead="D5:4 F5:4 A5:4 D6:4 | C6:6 B5:2 A5:8 | A5:4 C6:4 F6:6 E6:2 | E6:8 r:4 B5:4 |"
               "D6:4 C6:2 A5:2 F5:4 A5:4 | C6:4 E6:4 A6:8 | F6:4 E6:4 D6:4 C6:4 | B5:6 G#5:2 E5:8",
          bass="1.1.1.1.1.1.1.1.", bass_inst="pluckbass", drums="k.k.s...k.k.s...",
          fill=ROCK_FILL, hats=EIGHTH_HATS)
s.section("chorus", bars=8, lead_inst="lead", arp="arp", chords="F G Em Am F G E E",
          lead="A5:6 G5:2 A5:4 C6:4 | B5:6 A5:2 B5:4 D6:4 | E6:4 D6:4 B5:4 G5:4 | A5:12 E5:4 |"
               "A5:6 G5:2 A5:4 C6:4 | D6:6 C6:2 B5:4 G5:4 | G#5:4 B5:4 E6:4 G#6:4 | A6:8 r:8",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums="k...s...k...s...", fill=ROCK_FILL,
          hats="h.h.o.h.h.h.o.h.", extra="1.5.8.5.1.5.8.5.", extra_inst="pluck",
          volumes={"extra": 22})
s.section("break", bars=8, chords="Am F C G Am F E E", arp="arp", bass="1.......1.......",
          bass_inst="bass", hats="....h.......h...", extra="1...5...8...5...", extra_inst="bell",
          volumes={"arp": 34})
s.section("outro", bars=4, chords="Am F E Am", lead_inst="lead", arp="arp",
          lead="A5:16 | C6:16 | B5:8 G#5:8 | A5:12 r:4",
          bass="1.......1.......", bass_inst="pluckbass", drums="k...s...k...s...",
          fill="k...............", hats=EIGHTH_HATS)
s.section("end", bars=1, chords="Am", bass="1...-...........", drums="k...............")
s.play("intro")
s.play("a")
s.play("a", echo=True)
s.play("b")
s.play("chorus")
s.play("break")
s.play("a", lead_inst="saw", echo=True)
s.play("b", echo=True)
s.play("chorus", echo=True)
s.play("chorus", transpose=2, echo=True)
s.play("outro", transpose=2)
s.play("end", transpose=2)

# --- "Similaun": fight on the glacier where Ötzi was found. ----------------
s = song("raafn/fight2", "Similaun", bpm=160, loop=False)
GALLOP = "1.11.11.1.11.11."
s.section("intro", bars=4, chords="Bm G D A", bass=GALLOP, bass_inst="pluckbass",
          drums="k.......k.......", hats="h...h...h...h...", extra="8.......5.......",
          extra_inst="bell")
s.section("a", bars=8, lead_inst="square", arp="arp", chords="Bm G D A Bm G A A",
          lead="F#5:4 B5:4 C#6:2 D6:2 C#6:4 | B5:6 G5:2 D5:8 | F#5:4 A5:4 D6:4 F#6:4 |"
               "E6:6 C#6:2 A5:8 | B5:2 C#6:2 D6:4 C#6:2 B5:2 F#5:4 | G5:4 B5:4 D6:4 G6:4 |"
               "F#6:4 E6:4 C#6:4 A5:4 | E6:12 r:4",
          bass=GALLOP, bass_inst="pluckbass", drums=ROCK_DRUMS, fill=ROCK_FILL, hats=EIGHTH_HATS)
s.section("b", bars=8, lead_inst="lead", arp="arp", chords="Em Bm G A Em Bm G F#",
          lead="G5:4 E5:4 B5:6 A5:2 | B5:4 F#5:4 D5:8 | D6:4 B5:4 G5:4 B5:4 | C#6:6 D6:2 E6:8 |"
               "E6:4 G6:4 F#6:2 E6:2 B5:4 | D6:6 C#6:2 B5:8 | B5:4 D6:4 G6:4 F#6:4 |"
               "F#6:8 A#5:4 C#6:4",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums="k.k.s...k.k.s...", fill=ROCK_FILL,
          hats=EIGHTH_HATS)
s.section("chorus", bars=8, lead_inst="saw", arp="arp", chords="D A Bm G D A G F#",
          lead="A5:4 D6:4 F#6:6 E6:2 | E6:6 C#6:2 A5:8 | B5:4 D6:4 F#6:4 D6:4 |"
               "G6:12 F#6:2 E6:2 | F#6:4 E6:4 D6:4 A5:4 | C#6:4 E6:4 A6:8 | G6:4 F#6:4 D6:4 B5:4 |"
               "A#5:8 C#6:4 F#6:4",
          bass=GALLOP, bass_inst="pluckbass", drums="k...s...k...s...", fill=ROCK_FILL,
          hats="h.h.o.h.h.h.o.h.", extra="8.5.3.5.8.5.3.5.", extra_inst="bell",
          volumes={"extra": 20})
s.section("break", bars=8, chords="Bm G D A Bm G A A", arp="arp", bass="1.......5.......",
          bass_inst="bass", hats="....h.......h...", extra="1.5.8.5.3.5.8.5.", extra_inst="bell",
          volumes={"arp": 30, "extra": 30})
s.section("outro", bars=4, chords="Bm G F# Bm", lead_inst="saw", arp="arp",
          lead="B5:16 | D6:16 | C#6:8 A#5:8 | B5:12 r:4",
          bass=GALLOP, bass_inst="pluckbass", drums="k...s...k...s...", fill="k...............",
          hats=EIGHTH_HATS)
s.section("end", bars=1, chords="Bm", bass="1...-...........", drums="k...............")
s.play("intro")
s.play("a")
s.play("a", echo=True, lead_inst="lead")
s.play("b")
s.play("chorus")
s.play("break")
s.play("a", echo=True)
s.play("b", echo=True)
s.play("chorus", echo=True)
s.play("chorus", transpose=1, echo=True)
s.play("outro", transpose=1)
s.play("end", transpose=1)

# --- "Krampuslauf": the December run of the Krampusse, bells and chains. ---
s = song("raafn/fight3", "Krampuslauf", bpm=138, loop=False)
HEAVY_DRUMS = "k.......s.....k."
HEAVY_FILL = "k.......s.s.s.ss"
CHAIN_HATS = "h.h.h.h.h.h.h.h."
PUMP = "1.1.1.1.1.1.1.1."
s.section("intro", bars=4, chords="Dm Eb Dm Dm", bass=PUMP, bass_inst="pluckbass",
          drums="k...n...k...n...", extra="8...........8...", extra_inst="bell", extra_octave=6)
s.section("a", bars=8, lead_inst="saw", arp="arp", chords="Dm Eb Dm C Dm Eb Bb A",
          lead="D5:2 D5:2 F5:2 D5:2 Eb5:4 D5:4 | G5:4 F5:2 Eb5:2 D5:8 | A5:4 F5:4 D5:4 F5:4 |"
               "E5:6 F5:2 G5:8 | D6:4 A5:4 F5:2 G5:2 A5:4 | Bb5:4 G5:4 Eb5:8 |"
               "D5:4 F5:4 Bb5:4 D6:4 | C#6:8 A5:4 E5:4",
          bass=PUMP, bass_inst="pluckbass", drums=HEAVY_DRUMS, fill=HEAVY_FILL, hats=CHAIN_HATS,
          extra="....n.......n...", extra_inst="noise", volumes={"extra": 26})
s.section("b", bars=8, lead_inst="lead", arp="arp", chords="Gm Dm Eb A Gm Dm Eb A",
          lead="G5:4 Bb5:4 D6:8 | F6:4 E6:2 D6:2 A5:8 | G5:4 Bb5:4 Eb6:6 D6:2 | C#6:8 E6:8 |"
               "G6:4 F6:4 D6:4 Bb5:4 | A5:4 D6:4 F6:8 | Eb6:4 D6:4 Bb5:4 G5:4 | A5:4 C#6:4 E6:4 G6:4",
          bass=OCTAVE_BASS, bass_inst="pluckbass", drums="k...s...k...s...", fill=HEAVY_FILL,
          hats=CHAIN_HATS)
s.section("chorus", bars=8, lead_inst="saw", arp="arp", chords="Bb C Dm Dm Bb C A A",
          lead="F5:4 Bb5:4 D6:6 C6:2 | C6:4 E6:4 G6:8 | F6:6 E6:2 D6:8 | A5:4 D6:4 F6:4 A6:4 |"
               "Bb6:6 A6:2 F6:8 | G6:6 F6:2 E6:8 | C#6:4 E6:4 A6:8 | G6:4 F6:4 E6:4 C#6:4",
          bass=PUMP, bass_inst="pluckbass", drums="k...s...k...s...", fill=HEAVY_FILL,
          hats="h.h.o.h.h.h.o.h.", extra="8.......8.......", extra_inst="bell", extra_octave=6,
          volumes={"extra": 24})
s.section("break", bars=8, chords="Dm Eb Dm Dm Dm Eb Bb A", arp="arp", bass="1.......1.......",
          bass_inst="bass", drums="........n.......", extra="8...5...8...7...",
          extra_inst="bell", extra_octave=6, volumes={"arp": 30, "extra": 30})
s.section("outro", bars=4, chords="Dm Eb A Dm", lead_inst="saw", arp="arp",
          lead="D6:16 | Eb6:16 | C#6:8 E6:8 | D6:12 r:4",
          bass=PUMP, bass_inst="pluckbass", drums=HEAVY_DRUMS, fill="k...............",
          hats=CHAIN_HATS)
s.section("end", bars=1, chords="Dm", bass="1...-...........", drums="k...............",
          extra="8...............", extra_inst="bell", extra_octave=6)
s.play("intro")
s.play("a")
s.play("a", echo=True)
s.play("b")
s.play("chorus")
s.play("break")
s.play("a", echo=True, lead_inst="lead")
s.play("b", echo=True)
s.play("chorus", echo=True)
s.play("chorus", transpose=1, echo=True)
s.play("outro", transpose=1)
s.play("end", transpose=1)
