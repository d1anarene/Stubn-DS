# Raafn DS — brief for the fighter sprites

This brief is for whoever draws the real Raafn fighters (Astra). The game
runs today with placeholder art: Ötzi and König Laurin were drawn by hand,
and the nine newer legends reuse Ötzi's body with their own head, torso and
colours. Everything below can be replaced one legend at a time; the game
picks up new art without code changes, unless a point says otherwise.

References in the repository:

- `docs/images/oetzi-moves.gif`: every move of the current Ötzi
- `docs/images/raafn-duel.png`, `raafn-select.png`: how the fighters look in the game
- `assets/fighters/oetzi/`: the current art as text files (one character per pixel)
- `docs/games/raafn.md`: who the legends are and what their specials do

## Where the sprites appear

- **Top screen of the DS, 256 × 192 pixels**, two fighters facing each
  other on a stage that scrolls sideways. The top 31 pixels hold health
  bars; the ground line is at y = 182.
- On screen a fighter is about **65 × 90 pixels** (standing, without a hat).
  The two fighters are at most 180 pixels apart, so both always fit.
- The background is a sunset mountain scene in mauve, rose and green-grey.
  A dark outline around the figure keeps it readable against it.
- **Select screen:** the bottom screen shows a 58 × 46 crop of each
  legend's standing pose (head and shoulders). The top screen shows the
  full figure.

## Size: one decision first

| | Option A: keep the current size | Option B: draw at screen size (recommended) |
| --- | --- | --- |
| Canvas per frame | 65 × 60 | about 96 × 96 |
| On screen | scaled 1.5× | 1:1, exactly as drawn |
| Look | pixel columns alternate 1 and 2 pixels wide; fine detail turns uneven | crisp pixel art |
| Work | fewer pixels per frame | more than twice the pixels per frame |
| Memory | fits as it is | needs compression in the game (I add it) |

With option B, every pixel Astra draws is one pixel on the DS. All frames
of one legend use the same canvas size; a wider canvas is fine for the
Tatzelwurm or for big hats.

## Technical rules

1. **Draw facing right.** The game mirrors the sprite when the fighter faces
   left. Anything held in one hand (sabre, whistle, rod) switches hands then.
   That is normal in 2D fighting games.
2. **Same canvas and baseline for every frame.** The soles sit on the same
   row in every standing frame. Mark the x of the point between the feet
   (the "anchor"). The game places that point on the fighter's position.
   For a jump, draw the pose only: the game moves the fighter up.
3. **Transparent background** (PNG with alpha, or one colour named as
   transparent).
4. **Colours:** up to **32 per legend**. The DS has 15-bit colour, so
   values snap to steps of 8 (e.g. #F8C098 instead of #FDC39A). Plain
   colours, no soft gradients.
5. **Second costume:** in a mirror match (both players pick the same legend)
   player 2 is recoloured. Name which colours change (usually the clothes)
   and give their alternatives, e.g. "red vest → blue vest".
6. **File format:** a PNG sheet per legend with one frame per cell in a
   fixed grid, plus a list of frame names in order. An Aseprite file is
   welcome too. I convert either into the game's format; she does not need
   to touch code or text files.
7. **Original art only:** no traced or borrowed sprites (repository rule).

## What one legend needs

Seventeen poses. The game combines them into eleven moves. The timings are
today's values and can change if the animation needs it.

| Pose | What it shows |
| --- | --- |
| `stand`, `breathe` | fighting stance, and the same slightly lower (idle loop) |
| `stride`, `pass` | walking: legs apart, legs passing |
| `coil` | winding up before a punch or kick (also the recovery after a hit) |
| `strike`, `recover` | punch fully out, and pulling back |
| `chamber`, `kick` | knee raised, and the kick out |
| `hit` | recoiling from a hit |
| `block` | arms up guarding |
| `crouch` | ducking low (also the crouch guard) |
| `jab-low` | punch from the crouch |
| `sweep` | low kick along the ground |
| `jump` | tucked in the air |
| `fall`, `ko` | falling over, and lying knocked out (wider than tall) |

| Move | Frames (milliseconds) | Hits on |
| --- | --- | --- |
| idle | stand 520, breathe 420 (loop) | |
| walk | stride 85, stand 65, pass 85, breathe 65 (loop) | |
| punch | coil 50, strike 65, recover 65, stand 50 | strike |
| kick | coil 65, chamber 85, kick 85, chamber 85, stand 85 | kick |
| low punch | crouch 50, jab-low 65, crouch 100 | jab-low |
| low kick | crouch 65, coil 65, sweep 85, crouch 135 | sweep |
| jump | crouch 50, jump 100, chamber 180, jump 150, crouch 50 | |
| hit | hit 70, coil 65 | |
| K.O. | hit 100, fall 140, ko 900 | |
| block, crouch | one pose held | |

How far the fist or foot reaches in `strike`, `kick`, `jab-low` and `sweep`
sets the reach in the game. I measure it from her frames.

**Optional, later:** the specials reuse the punch and kick poses, with the
effects (icicles, hail, lashes, shields, storms) drawn by the game as simple
shapes. If Astra wants poses of their own (Salvan's throw, the Yeti's roar,
Dolasilla's shield, Huisele whistling), up to three extra poses per legend
are welcome. I add the code for them when they arrive. The same goes for
effect sprites (icicle, snowball, arrow, hail cloud, about 16 × 16) and for
a dedicated select-screen portrait.

## The legends

| Legend | Style | Look (open to her ideas) |
| --- | --- | --- |
| Ötzi | balanced | Iceman: grey beard, fur and leather, ice axe |
| König Laurin | trickster | dwarf king: crown, purple cape, rose motifs |
| Andreas Hofer | strong, slow | black broad hat, big black beard, red vest, green braces, sabre |
| Krampus | fast | dark fur, horns, long red tongue, chains, bells, birch rod |
| Schlernhexe | zoner | witch of the Schlern: pointed hat, grey hair, broom |
| Yeti | heavyweight | white fur, blue-grey face, huge |
| Dolasilla | quick | Fanes warrior princess: silver armour, golden braid, bow, shield |
| Pfeifer Huisele | sorcerer | dark coat, hat with a red feather, goatee, whistle |
| Salvan | grappler | wild man of the woods: mane, beard, leaves, tree trunk |
| Sommerfrischler | comic relief | summer tourist: bucket hat, sunglasses, sunburn, flowery shirt, walking poles |
| Tatzelwurm | final boss | dragon-like worm with front paws, green scales, fire; does not have to stand like a person |

Characters come from legends, not real people. Humour should not mock any
group (see the principles in `docs/games/raafn.md`).

## Suggested order

1. **One legend completely** (e.g. Andreas Hofer), so the whole path from
   her file to the DS is tried once before the bulk of the work.
2. Ötzi and König Laurin (on the title screen and the first to be seen).
3. The others in any order; the Tatzelwurm last, since it needs the most
   special treatment.

## To agree before starting

- Option A or B (size).
- **Credit and licence for her art.** The code is MIT; the art's licence
  is not settled. Agree on one (e.g. "all rights reserved, used in Stubn DS"
  or a Creative Commons licence) and how she is credited in the game and
  the README.
- Whether she wants to see and approve the converted sprites on the DS
  (melonDS) before they are committed.
