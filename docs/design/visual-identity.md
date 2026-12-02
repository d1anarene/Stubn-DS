# Stubn DS visual identity

*Stubn* (dialect for *Stube*) is the warm, wood-panelled parlour of a South
Tyrolean farmhouse, where cards are played after dinner. Every Stubn DS screen
should feel like sitting in that room: tactile, warm, legible, a little
playful. Modern retro: crisp pixel art at 1:1, no blur, no gradients except
dithered textures, generous spacing.

![Title screen](../images/kortnen-title.png)

## Screens

- **Top screen = the wall.** Cream plaster above Zirbe (stone-pine) panelling.
  Information, scores, the "story" of the game.
- **Bottom screen = the table.** Green felt. Everything you touch.

In a card game the top screen becomes the **card table seen from above**
(felt with a wooden rim and a score header) and the touchscreen holds **your
hand and every decision** as large buttons.

![Wattn table](../images/wattn-trick.png)

## Cards

The default deck **Tirol** follows the look of the traditional Salzburg /
Tyrolean pattern that Watten is played with — drawn from scratch as pixel art,
not copied from any printed deck:

- white card stock with the thin black frame line of the old decks;
- two-tone suit symbols: half-bright/half-dark Herz and Laab, a yellow and red
  Oachl under a fringed green cap, a yellow-red-green Schelln;
- number cards with Roman numerals (VII–X) and two columns of pips joined by a
  golden stalk with red tendrils;
- Unter, Ober and König as full figures in colourful costumes on a strip of
  meadow — the Unter carries his suit low, the Ober raises it high, the König
  holds it before his chest. Each suit has its own colours and details
  (hair, beard, pipe, edelweiss, gold chain, evergreen sprig);
- the Ass ("Sau") as a doubled suit symbol in a laurel wreath, and the Weli as
  a crowned bell in a wreath;
- backs with a diamond lattice and a Kortnen "K" medallion.

A corner index (rank top-left, small suit top-right) stays on every card so
cards remain readable at 256×192. Artwork is never scaled: on the small table
cards (36×50 px) figures are cropped at the feet, hand cards are 42×60 px. The
simpler original deck remains available as **Schlicht**. Cards you may not
play are tinted toward the felt; the focused card rises 8 px inside a brass
ring. How the art is made: [card-art.md](card-art.md).

![Tirol deck](../images/deck-tyrol.png)

## Color tokens (`stubn::ui::tokens::color`)

| Token | Hex | Use |
| --- | --- | --- |
| `ink` | `#2A211C` | Text, outlines |
| `inkSoft` | `#5C4A3E` | Secondary text |
| `paper` | `#F4EAD5` | Plaster, secondary buttons, cards |
| `paperShade` | `#E6D7B8` | Paper shadows, dividers |
| `white` | `#FFFBF2` | Highlights, text on red |
| `woodLight`/`wood`/`woodDark`/`woodDeep` | `#E0B47E` `#BF8550` `#7E4F2C` `#4E2F1B` | Panelling, footers, lips |
| `feltLight`/`felt`/`feltDark` | `#3E8A63` `#2D6B4B` `#1D4A33` | Table surfaces |
| `red`/`redDark` | `#C8352E` `#8E211D` | Primary actions, Herz, logo shadow |
| `brass`/`brassDark` | `#E8B64C` `#A87A22` | Focus ring, plaques, Schelln |

Colors are stored in the DS 15-bit format; values are rounded to 5 bits per
channel.

## Typography

**Stubn Sans** — original proportional pixel font (`packages/gfx/src/font_stubn_sans.cpp`):
11-px cell, 7-px capitals, 5-px x-height, 12-px line height. Covers ASCII,
German (ÄÖÜäöüß) and Italian (àèéìíòóù …) letters. Headlines use integer
scaling (logo: 3×). Never scale by non-integers.

## Spacing and sizes

Spacing scale `xs 2 · sm 4 · md 8 · lg 12 · xl 16 · xxl 24` px. Corner radii
3 (small) and 5 (medium). Touch targets at least 24 px tall; standard button
28 px.

## Components

- **Button** — ink outline, face, 3-px lip in a darker shade. Pressing sinks
  the face into the lip. Primary = red with white text (one per screen);
  Secondary = paper with ink text.
- **Focus ring** — 2-px brass ring around the focused control. Always visible
  when using buttons so physical navigation is never ambiguous.
- **Footer hints** — dark wood strip on the bottom screen with D-pad / (A) /
  (B) badges explaining controls in the current language.
- **Suit symbols** — Herz (red), Schelln (brass), Laab (green), Oachl
  (wood): the four suits of the German-suited deck used for Watten, drawn as
  11×11 pixel art with ink outlines.

## Teaching and help

- **Team colours** — red = your team, green = the others: stripes on seat
  plaques, dots in the header, lobby markers.
- **Announcer chips** — on the plaque corner: "?" while announcing, then the
  called rank (Schlag) or suit (Trumpf). The dealer keeps the little deck.
- **Role ribbons** — hand cards show *Guater*, *Rechter* or *Blinde* on a red/
  wood band; other trumps get a brass frame.
- **Tip star** — a small brass star marks the recommended choice (help on).
- **Coach panel** (`stubn::ui::drawCoachPanel`) — paper card with a brass
  title tab on the touchscreen above the hand; the table stays visible and a
  pulsing frame (`drawHighlight`) points at what is being explained.
- **Status bar** — two lines at the top of the touchscreen: what's happening,
  why a trick was won, or what the inspected card can do. The "?" button
  (or SELECT) opens a fuller explanation on the top screen.

![Lesson step](../images/tutorial-ranking.png) ![Required move](../images/tutorial-move.png)

## Motion (planned)

Short, snappy, physical: cards slide with ease-out over 6–10 frames, buttons
respond on the same frame, nothing blocks input for more than a few frames.
