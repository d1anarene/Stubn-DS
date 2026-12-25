# Stubn DS visual identity

*Stubn* (dialect for *Stube*) is the warm, wood-panelled parlour of a South
Tyrolean farmhouse, where cards are played after dinner. The Alpenglow theme connects all four apps
with a violet sky, dark blue panels and mint focus rings. Kortnen keeps its
pine window frame, brass trim, ivory cards and a deep green felt table.

![Title screen](../images/kortnen-title.png)

## Screens

- **Top screen = the wall.** Sunset over the Dolomites above pine panelling.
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
- backs with a diamond lattice and a Kortnen "K" medallion or a green Raiffeisen motif.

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
| `paper` | `#F4EAD5` | Card stock and warm text |
| `paperShade` | `#E6D7B8` | Paper shadows, dividers |
| `white` | `#FFFBF2` | Highlights, text on red |
| `woodLight`/`wood`/`woodDark`/`woodDeep` | `#E0B47E` `#BF8550` `#7E4F2C` `#4E2F1B` | Panelling and trim |
| `feltLight`/`felt`/`feltDark` | `#3E8A63` `#2D6B4B` `#1D4A33` | Table surfaces |
| `red`/`redDark` | `#C8352E` `#8E211D` | Herz, logo shadow |
| `brass`/`brassDark` | `#E8B64C` `#A87A22` | Plaques, Schelln |

Colors are stored in the DS 15-bit format; values are rounded to 5 bits per
channel.

### Evening palette (`stubn::ui::tokens::evening`)

All four apps use the same evening palette. Home reserves warm lamp light
for devices that are on. Raafn uses two distinct life bars. Code uses a
subdued version of the mountain scene below the last line of source.

| Token | Hex | Use |
| --- | --- | --- |
| `night` | `#101830` | Screen background |
| `raised` | `#242E51` | Cards, tiles, buttons |
| `line` | `#495782` | Borders, empty bars, badges |
| `text` / `muted` | `#F8F8FF` `#B9BFE9` | Text, secondary text |
| `lamp` / `lampDeep` | `#FFCA71` `#C98A1E` | Lights that are on |
| `mint` | `#65FFDC` | Focus, primary pills, Wi-Fi connected |
| `sky` | `#79CEFF` | Sensors |
| `violet` | `#C4A1FF` | Scenes and scripts |
| `alert` | `#FF8191` | Errors |

The game buttons use rose red for the main action. Home and Code use
mint pills with dark text. In the Zirbl editor the syntax colours come from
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

- **Buttons** use rounded indigo surfaces and a contrasting edge. Pressing
  a button darkens its face.
- **Focus** follows physical navigation with a mint outline.
- **Footer hints** use a dark strip with D-pad and key badges.
- **Suit symbols** — Herz (red), Schelln (brass), Laab (green), Oachl
  (wood): the four suits of the German-suited deck used for Watten, drawn as
  11×11 pixel art with ink outlines.

## Teaching and help

- **Team colours** — red = your team, blue = the others: stripes on seat
  plaques, dots in the header, lobby markers.
- **Announcer chips** — on the plaque corner: "?" while announcing, then the
  called rank (Schlag) or suit (Trumpf). The dealer keeps the little deck.
- **Role ribbons** — hand cards show *Guater*, *Rechter* or *Blinde* on a red/
  wood band; other trumps get a brass frame.
- **Tip star** — a small brass star marks the recommended choice (help on).
- **Coach panel** (`stubn::ui::drawCoachPanel`) — midnight panel with a brass
  title tab on the touchscreen above the hand; the table stays visible and a
  pulsing frame (`drawHighlight`) points at what is being explained.
- **Status bar** — two lines at the top of the touchscreen: what's happening,
  why a trick was won, or what the inspected card can do. The "?" button
  (or SELECT) opens a fuller explanation on the top screen.

![Lesson step](../images/tutorial-ranking.png) ![Required move](../images/tutorial-move.png)

## Motion

The two announcers see the other caller’s card for 108 frames before
the opening lead. The hand stays visible and both players keep all five cards.

## Teams

Teams are never told apart by colour alone: the local player's team has a
**red circle**, the opponents a **blue diamond** (header, name plaques, trick
history, multiplayer lobby). Red/blue also stays distinct for red-green colour
blindness. Card-strength ribbons (*Guater*, *Rechter*, *Blinde*) and the trump
frame on hand cards are a beginner aid and appear only with assistance on.
