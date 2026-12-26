# Changelog

## Unreleased

### Kortnen DS
- Schlagtausch: before announcing, ask the other announcer to swap (Y).
- Bessere: ask for new cards for both announcers (X). The other one may refuse.
- The first trick stays open on the table until the hand is over.
- New setting: which trump is the Guater when the Weli is the Rechter (none,
  7 … Ass). Schlagtausch and Bessere can be switched off, too.
- Wireless play needs this version on all consoles (protocol 4). Saved matches
  still load.

### Raafn DS
- New mode "Gipfelsturm" (summit brawl): up to three CPU opponents on floating
  platforms, damage in percent, knockback, three lives, double jump and rescue
  leap; arenas Rosengarten, Seilbahn and Reschensee.
- Fighters run half as fast again, and their steps match the ground they
  cover: no more sliding feet.
- Backing off is a guarded backstep of its own for all eleven legends.
- Momentum: a running jump carries its speed to the landing, also with a punch
  or kick on the way; punches and kicks out of a run slide on for a moment.
- Direction, jump and attack pressed (nearly) together all count.
- With the stylus alone: a jump, punch or kick tapped right after an arrow
  still starts out of the run.
- Strikes hit during their whole active pose; kicks right after the takeoff no
  longer pass over a standing opponent; punches no longer lock an opponent.
- Faster rushes, icicles, snowballs and sun cream; the CPU copes with runners
  and jump-ins and uses running jumps.
- The Yeti and the Tatzelwurm are bigger than people, with a longer reach.

### Stubn Studio (new, prototype)
- Step sequencer with eight tracks, seven built-in sounds and a demo song.
- Sampler: record up to four seconds with the microphone and play it on pads
  or in the beat.
- Vocal track: record over the song with a count-in, streamed to the SD card.

### All apps
- Alpenglow look: violet evening sky, dark blue panels, mint focus.
- Transparent ROM icons and a matching Pico Launcher theme (`make pico`).
- The theme package has covers for all four apps, for Pico Launcher's coverflow view.

### Kortnen DS
- Schlag and trumps are called with a card from the hand; the two callers then
  briefly see each other's card. Wireless protocol 3: all consoles need the
  same version.
- A green Raiffeisen card back.
- Help and tutorial name the other team's real colour: blue, not green.
- Dialect: "Nuis Spiel", "Nui unfongen".

## 0.9.0 — release candidate (2026-12-07)

First feature-complete version of both games; waiting for the melonDS and
hardware checks in `HARDWARE_TESTS.md` before 1.0.

### Kortnen DS
- Wattn against fair CPU players (three difficulty levels), Blindwatten,
  house rules, "Watten lernen" lesson and beginner help.
- Local wireless play for up to four consoles; protocol 2 checks every
  result on every console (commit-reveal deal, private hands encrypted).
- Chiptune soundtrack: menu tune and four table tunes (one of them a
  Böhmische polka), a new one every match.
- Separate volumes for music and effects (off, 1–10), saved; sounds for
  menu navigation and going back.

### Raafn DS
- A wider Rosengarten stage (one and a half screens) with a camera that
  follows the fight; smaller fighters (1.5× instead of 2×) with more room.
- Eleven legends: Andreas Hofer, Krampus, Schlernhexe, Yeti, Dolasilla,
  Pfeifer Huisele, Salvan, the Sommerfrischler and the Tatzelwurm join Ötzi
  and König Laurin, each with two specials and an ultimate (placeholder art).
- Character select with portraits; duels send the legends in turn: a win
  brings the next one, a defeat the rematch.
- Specials: Eiszapfen, Eispickel, Gletscherzorn (Ötzi); Seidenfaden,
  Tarnkappe, Alpenglühen (Laurin). Ultimate meter that fills while fighting;
  combos (punch → kick → special → ultimate) with a hit counter.
- CPU opponent that ducks icicles, uses specials and its ultimate.
- Fight steps stay at 60 per second even when drawing is slow.
- Menu tune and three fight tunes that end and hand over; fight sounds.
- Remembers language, volumes and the last legend.
- New touch controller on the bottom screen: a D-pad cross, round punch
  and kick buttons, a Super button that fills with the meter.

### Stubn Code (new, prototype)
- A small code editor for the DS with its own language, Zirbl: type on the
  touchscreen or with the buttons, START runs the program.
- Programs print, draw (pixels, rectangles, lines, 16 colours), wait and
  read the buttons; errors name the line in four languages.
- Six examples (hello, times table, colours, mountains, stars, steering),
  undo, and the program is kept on the card.
- Dark editor in the evening palette with syntax colours.
- Built-in help ("Hilfe"): eight short chapters in four languages, each with
  an example to try; full language reference in `docs/apps/zirbl.md`.

### Stubn Home (new, first version)
- The DS as a remote for Home Assistant and Shelly Gen2 relays over Wi-Fi:
  switch lights and plugs, dim lights, run scenes, read sensors.
- Devices come from `home.cfg` on the card. A connection screen explains
  what is wrong: no file, mistakes with line numbers, network not found,
  WPA2 on an original DS, wrong password.
- Six device tiles per page on the touchscreen, the chosen device large on
  the top screen; buttons and touch for everything; four languages.

### Known limitations
- Special moves reuse the punch and kick poses with simple drawn effects
  until they get their own art.
- Not yet verified on real consoles (see `HARDWARE_TESTS.md`).
