# Raafn DS — generating the fighter sprites with GPT 6.2 Sol

The Raafn fighters are meant to be redrawn with GPT 6.2 Sol.
This page has the prompts to paste and the rules the results need to meet
before they can become DS sprites.

AI-generated images do not draw on an exact pixel grid: their "pixel art" has
blurred edges, pixels of uneven size and too many colours, and the same
character changes a little from pose to pose. So the pictures are a
starting point. The converter (`tools/fighters/import_sheet.py`) snaps each
sheet to a pixel grid, reduces the colours to the legend's palette and cuts
the frames.

## How to ask

Ask for one legend at a time and use two steps for each:

1. **Reference:** the general block plus the legend's description, asking
   for *one* standing sprite. Repeat until the look is right.
2. **Sheet:** attach the reference picture and ask for the sheet of all
   poses ("same character as in the attached image"). If the poses drift
   too much, ask for the sheet in two halves (rows 1–2, then rows 3–5).

Don't name existing games or their characters in the prompts (the project
makes original art only; see `CLAUDE.md`).

## General block (paste first, every time)

```text
Pixel-art sprite for a 2D fighting game on the Nintendo DS.
Strict pixel art: the character is about 64 pixels tall, every pixel is a
clean square block of the same size (each block 8x8 image pixels), no
anti-aliasing, no blur, no gradients, no dithering, flat colours only, at
most 24 colours, a dark 1-pixel outline around the whole figure.
Side view, the character faces RIGHT, full body, feet visible.
Plain solid magenta background (#FF00FF) everywhere, no ground, no shadow,
no text, no labels, no frame, no watermark.
Warm, slightly humorous storybook style from South Tyrol (Alps), readable
silhouette, strong colours that stand out against a mauve-and-green
mountain sunset.
```

## Sheet block (step 2, after the reference)

```text
Same character as in the attached image, same size, same colours and
proportions in every cell. A sprite sheet: a grid of 4 columns and 5 rows of
equal cells, one pose per cell, the character always facing right, the feet
on the same height in each cell, nothing crossing the cell borders,
magenta background (#FF00FF).
Row 1: fighting stance; same stance slightly lower (breathing); walking step
with legs apart; walking step with legs passing.
Row 2: winding up a punch; punch fully extended; pulling the punch back;
knee raised before a kick.
Row 3: high kick fully extended; recoiling from a hit; guarding with arms up;
crouching low.
Row 4: punching low from the crouch; low sweeping kick along the ground;
tucked in the air mid-jump; falling backwards.
Row 5: knocked out lying down; charging with cupped hands; raising both arms;
thrusting both palms forward.
```

## The legends (add after the general block)

| Legend | Description to paste |
| --- | --- |
| Ötzi | `A Stone Age iceman from the glacier: wiry, grey hair and beard, fur cape and leather leggings, a copper axe at the belt, bare arms.` |
| König Laurin | `A small, proud dwarf king of the Rosengarten: golden crown, white beard, purple cape, orange tunic with roses.` |
| Andreas Hofer | `A Tyrolean innkeeper and folk hero around 1809: broad black felt hat, big black beard, red vest, green braces, white shirt, leather breeches, white stockings, a sabre.` |
| Krampus | `The Alpine Krampus: shaggy dark-brown fur, curved goat horns, wooden-mask-like face with yellow eyes and a long red tongue, cowbells on the belt, a chain and a birch rod.` |
| Schlernhexe | `The witch of the Schlern mountain: pale green-grey skin, long grey hair, tall crooked black-purple pointed hat, dark purple dress, a broom.` |
| Yeti | `A huge friendly-scary yeti: white shaggy fur all over, blue-grey face and hands, big feet, stooped heavy build.` |
| Dolasilla | `Dolasilla, warrior princess of the Ladin Fanes saga: silver helmet and armour, long golden braid, red skirt, a silver bow and a round shield.` |
| Pfeifer Huisele | `A sly sorcerer from Merano folklore: long dark coat, black hat with a red feather, black goatee, a small silver whistle.` |
| Salvan | `Salvan, the wild man of the Dolomite woods: huge brown mane and beard with leaves in it, bare chest, a loincloth of leaves and fur, very muscular.` |
| Sommerfrischler | `A clumsy summer tourist in the Alps: beige bucket hat, sunglasses, sunburnt pink skin, turquoise shirt with yellow flowers, beige shorts, white socks in sandals, two walking poles.` |
| Tatzelwurm | `The Tatzelwurm, an Alpine dragon-worm: long green scaly body with two clawed front paws, cat-like head with a snout, small horns, yellow eyes, fiery breath; it stands upright on its body and tail.` |

**Second costume:** in a mirror match player 2 is recoloured (usually the
clothes). Note which colours to swap, e.g. "red vest → blue vest", or ask
GPT 6.2 Sol for the same reference in a second colour scheme.

## What the converter needs

- One PNG per sheet, the grid of 4 × 5 equal cells, magenta background.
- A note of which legend it is (and the colour swap for the second costume).
- Pixel blocks of even size help most. If they come out uneven, the
  converter still samples each block at its centre, but detail gets lost.

### Rebuild the roster

Each legend's `poses/` directory contains the editable frames, its palette
and move overrides. The original Ötzi PNGs and layouts under `oetzi/source/`
document the earlier design. Rebuild the current game art from the text poses.

```sh
python3 tools/fighters/build_fighters.py assets/fighters apps/raafn/src/fighters_art.cpp
```

For a new PNG, use `tools/fighters/import_sheet.py SHEET LAYOUT FIGHTER_DIR`.
For a 20-pose sheet, list all frame names in the layout's `frames` array,
ending with `ko`, `charge`, `raise` and `release`.

The layout gives the destination size, anchor and sampling scale.
The optional `colors` string limits sampling to a subset of the legend's
palette. Per-pose `anchor`, `ground` and `crop` use source pixels relative
to the top-left of that cell. The `costume` polygon uses destination pixels
and limits mirror-match recolouring to the clothes. The `breath_row` setting
lowers the shoulders by one pixel from the standing frame and keeps the
hips and heels in place. The running strip uses one row of four frames
and `poses/moves.txt` assigns them to Ötzi's movement loop.

## On the DS (for reference)

- Top screen 256 × 192; health bars in the top 31 rows; ground at y = 182.
- On screen a fighter is about 65 × 90 pixels; the converted frames are
  about 64–96 pixels square. Ötzi uses the existing 65 × 60 canvas at
  1.5×. See D21 and D22 before moving to native-size frames.
- The game mirrors a fighter that faces left; the animation timings and the
  reach of punches and kicks are set in `assets/fighters/<id>/fighter.txt`.
- The specials reuse the punch and kick poses with effects drawn by the
  game. Extra poses for specials (Salvan's throw, the Yeti's roar,
  Dolasilla's shield) can come later and need a little code.

## Licence

Ötzi's sheet was made with OpenAI image generation and imported into
the DS palette. See the README's Legal section and decision D24.

## Regular specials

Each fighter's `poses/moves.txt` defines `special` and `low-special` for X and
Down + X. These clips reuse the fighter's existing frames. The combat pose in
`SpecialSpec` still determines reach, attack timing and recovery. Match the
length of each attacking clip to its combat pose, including rounding at 60 Hz.
The host preview writes `raafn-moves-<id>.png` with both moves at ticks 1, 5,
9 and 12, including procedural weapons and particles.

![Ötzi casting the icicle and swinging the ice axe](../images/raafn-moves-oetzi.png)
