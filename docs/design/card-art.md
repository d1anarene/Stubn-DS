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
- `<figure>-<suit>.txt` — optional overlay with `at X Y`, giving a figure its
  own details in one suit.
- `weli.txt`, `ornament.txt` — the Weli and the Ass wreath.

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
