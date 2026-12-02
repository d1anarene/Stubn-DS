# Card art pipeline

Card decks are drawn as text pixel art and converted to C++ by a script, so
the artwork is reviewable in diffs, reproducible, and needs no image tools.

| Where | What |
| --- | --- |
| `assets/cards/<deck>/` | Source art: palette, suit symbols, pips, figures, overlays |
| `tools/cards/build_deck.py` | Converter (Python 3, standard library only) |
| `packages/carddeck/src/<deck>_art.cpp` | Generated palette-indexed sprites (committed) |
| `packages/carddeck/src/<deck>.cpp` | Card layout: frame, index, pips, illustrations |

## Source format

- `palette.txt` — `<char> RRGGBB` fixed colours, plus per-suit colour slots
  (`@herz a=… A=…`) so one figure gets a different costume in every suit.
  `.` is transparent.
- `suit-<suit>.txt` (11×11) — suit symbols (corner index; 2× on number cards).
- `rank-<rank>.txt` — bold 9 px index glyphs.
- `unter.txt`, `ober.txt`, `koenig.txt` — base figures with a `hold X Y`
  header giving where the suit symbol is placed in the figure's hand.
- `anim-<figure>.txt` — animation layers, clips and sequences (below).
- `<figure>-<suit>.txt` — optional detail with `at X Y` (and `layer NAME`),
  giving a figure its own look in one suit.
- `weli.txt`, `ornament.txt` — the Weli and the Ass wreath.

## Animated figures

Unter, Ober and König are living figures. Each is **one** palette-indexed
image shared by all four suits; `palette.txt`'s per-suit slots recolour it at
draw time (palette swapping), so a new suit or theme costs a palette, not a
new image. `anim-<figure>.txt` adds:

- **layers** — a `base` layer re-draws a region of the figure at an offset
  (torso breathing, an arm waving); other layers have their own small frames
  (eyes closing). A layer can follow a `parent` layer.
- **clips** — frames with a duration in milliseconds and an offset, `loop`ed
  or played `once` (the last frame holds).
- **sequences** — `idle`, `selected` (focused in the hand), `played` (just
  landed on the table) and `winning` (wins the trick on show) pick one clip
  per layer. Missing sequences fall back to `idle`.
- `attach symbol LAYER` — the held suit symbol moves with that layer; per-suit
  details (`<figure>-<suit>.txt`) name their layer with `layer NAME`.

Example (Unter):

```text
layer torso 6 0 18 21 base
layer eyes 12 9 6 1 parent torso
clip eyes blink loop
frame 3200
frame 130
S....S
sequence idle torso=breathe eyes=blink
```

At runtime `stubn::gfx::drawFigure` draws base, layers and attachments with
no allocation; `figureKey` changes exactly when the picture changes, so the
game redraws a screen only then (a few times per second at most). All art
of the deck — 9 static sprite sets, three animated figures, four palettes —
is about 8 KB of constant data.

Readability is guaranteed by tests (`tests/carddeck/test_tyrol.cpp`): in no
frame of any sequence may a pixel of the index rows or the card edge change,
idle at tick 0 equals the still picture, and an unchanged key always means an
unchanged picture. Players who prefer still cards switch off
*Darstellung & Ton → Lebende Figuren*; animations never delay the game.

`build_deck.py … --animations DIR` writes an animated GIF per sequence (all
twelve figures, 4×) and a sprite sheet of every layer frame for review
(`make preview` does this too, CI uploads them as artifacts).

![Idle figures](../images/figures-idle.gif)

![Layer frames](../images/figures-sheet.png)

## Other image formats

The tool reads only text pixel art. `load_image` in `build_deck.py` is the
single entry point for images, so a loader for externally drawn PNG sprite
sheets (indexed to `palette.txt`) can be added there later without touching
the rest of the pipeline.

## Workflow

```bash
python3 tools/cards/build_deck.py assets/cards/tyrol --preview /tmp/deck.png
```

writes an enlarged sheet of all composed images for drawing. Then regenerate
the C++ source and look at the cards in context:

```bash
python3 tools/cards/build_deck.py assets/cards/tyrol packages/carddeck/src/tyrol_art.cpp
make preview   # build/preview/deck-*.png: every card at both sizes, 1:1 and 4x
```

CI regenerates the sprites and fails if the committed file differs.

## Adding a deck

A deck is a `stubn::theme::DeckTheme` (names in four languages, a face
drawing function, a suit drawing function). Add its art directory, a layout
file in `packages/carddeck`, and register it in
`apps/kortnen/src/themes.cpp`. Themes are cosmetic and local: game and network
code only see logical card identifiers.
