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

The default deck **Tirol** is drawn from scratch as pixel art in the spirit of
the traditional Salzburg / Tyrolean pattern, with **readability at the native
256×192 resolution as the first goal**:

- warm ivory card stock with a strong ink edge, no decorative frame;
- a bold index on every card: 11 px rank glyphs with 2 px strokes and Arabic
  numerals (7–10, U, O, K, A, W) top-left, the full 11 px suit symbol
  top-right — on face cards too, independent of the illustration;
- suits that differ in silhouette *and* colour: red heart pointing down, green
  leaf pointing up, round gold bell with a red band and green base, upright red-and-gold
  acorn in a green cup;
- number cards carry seven to ten 7 px pips arranged around a centre line;
- Unter, Ober and König keep their personality: costumed figures in a framed
  picture tinted in their suit's colour (Unter holds his suit low, Ober
  raises it, König holds it before his chest). They are the base of the
  figure animations. The Ass sits in a laurel wreath;
  the Weli on a golden picture so it is recognised instantly;
- backs with a diamond lattice and a Kortnen "K" medallion.

Cards are 40×56 px on the table and 46×64 px in the hand (up from 36×50 and
42×60; five hand cards still fit side by side). Artwork is drawn 1:1 or at
integer scale only, never interpolated. The previous simple deck remains
available as **Schlicht**. `make preview` writes `deck-0.png` (native 1:1) and
`deck-0-4x.png` (4× nearest neighbour). How the art is made:
[card-art.md](card-art.md).

![Tirol deck, native 1:1](../images/deck-tyrol.png)

![Tirol deck, 4× nearest neighbour](../images/deck-tyrol-4x.png)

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

### Evening palette (`stubn::ui::tokens::evening`)

The games live in the warm Stube by day. Tool apps such as Stubn Home show
the same room **in the evening**: dark blue-grey surfaces with lamp light
for whatever is switched on. Each kind of thing has one colour, so a tile's
state can be read from across the room.

| Token | Hex | Use |
| --- | --- | --- |
| `night` | `#141A2A` | Screen background |
| `raised` | `#222B42` | Cards, tiles, buttons |
| `line` | `#35405E` | Borders, empty bars, badges |
| `text` / `muted` | `#EEF1F7` `#8E99B4` | Text, secondary text |
| `lamp` / `lampDeep` | `#FFC254` `#C98A1E` | Lights that are on, the main action |
| `mint` | `#5CD6A0` | Switches that are on, Wi-Fi connected |
| `sky` | `#6CB8FF` | Sensors |
| `violet` | `#B592FF` | Scenes and scripts |
| `alert` | `#FF6B6B` | Errors |

Used by Stubn Home and Stubn Code. Buttons here are flat rounded pills
(`ui::drawPill`, no wooden lip), focus is a 2-px white ring, and text on
`lamp`/`mint` is `night`. In the Zirbl editor the syntax colours come from
the same palette: keywords `sky`, text in quotes `mint`, numbers `lamp`,
comments `muted`.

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

## Teams

Teams are never told apart by colour alone: the local player's team has a
**red circle**, the opponents a **blue diamond** (header, name plaques, trick
history, multiplayer lobby). Red/blue also stays distinct for red-green colour
blindness. Card-strength ribbons (*Guater*, *Rechter*, *Blinde*) and the trump
frame on hand cards are a beginner aid and appear only with assistance on.
