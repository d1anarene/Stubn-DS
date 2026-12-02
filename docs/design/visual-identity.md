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

Original German-suited card faces: cream paper, ink outline, corner index
(W, 7–10, U, O, K, A) in the suit's colour with a small suit symbol, a large
centre symbol, and a paper band for picture cards and the Weli. Backs are red
with a brass frame. Table cards are 36×50 px, hand cards 42×60 px. Cards you
may not play are tinted toward the felt; the focused card rises 8 px inside a
brass ring.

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
