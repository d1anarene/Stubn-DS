# Raafn DS — concept

*Raafn* is South Tyrolean for brawling. Raafn DS is a 2D one-on-one fighting
game in which South Tyrol's legends fight it out on the region's landmarks.
It is an original game in the genre, not a copy of an existing one: own
characters, art, moves and rules.

Eleven legends fight on the Rosengarten: pick one, train, or take on the
others one by one in timed duels, up to the Tatzelwurm.

## Principles

- **Legends, not real public figures.** Characters come from sagas, history
  long past and regional types. Real people are in the game only as guests
  who agreed to it (see "Guest fighters").
- **Humour without contempt.** Every group and language of South Tyrol
  (German, Italian, Ladin) should be able to laugh along; no ethnic
  caricatures.
- **Readable on 256×192.** Fighters are drawn at 1.5× (the Yeti and the
  Tatzelwurm at 1.75×: they are no humans) from small, crisp pixel art on a stage one and a half screens wide; the camera follows the
  fight. Poses read as silhouettes.
- **Buttons and touch.** D-pad + A/B/R, and the same moves on the touchscreen.
- Same house rules as Kortnen DS: four languages, original art, fair CPUs,
  deterministic logic tested natively.

## Controls

| Action | Buttons | Touch |
| --- | --- | --- |
| Run / guarded backstep | ◀ ▶ | arrow pads (hold) |
| Running jump | ◀ ▶ + ↑ | arrow, then Jump |
| Punch (*Watschn*) | A | "Schlag" |
| Kick | B | "Tritt" |
| Special | X | "Spezial" |
| Second special | ↓ + X | "Spezial" up close |
| Ultimate (full meter) | Y | "Super" |
| Jump / aerial attack | ↑, then A or B in the air | Jump, then Punch or Kick |
| Crouch / guard low | ↓ (hold) | Crouch (hold) |
| Low punch / low kick | ↓ + A / B | Low punch / Low kick |
| Block | R or L (hold) | "Block" (hold) |
| Leave | START / SELECT | "Zurück" |

Crouching ducks a standing punch and guards against low attacks. A standing kick
can catch a crouching opponent. A low attack slips past a standing guard.
Jump early enough to clear a sweep.
Tap the next move just before the current one ends to queue it. The game keeps
the latest attack press and a jump press for up to six frames. If both wait,
the jump goes first and the attack follows as soon as the fighter is in the air.

### Movement

| Walking speed | Forward | Back |
| --- | --- | --- |
| slow (Hofer, Yeti, Salvan, Tatzelwurm) | 3 px/frame | 2 px/frame |
| normal | 3.75 px/frame | 2.5 px/frame |
| fast (Krampus, Dolasilla) | 4.5 px/frame | 3 px/frame |

- **Ground:** full speed on the third frame, a stop within 6 pixels.
  Turning round, blocking and crouching answer at once.
- **Backing off** has its own move: leaning away, guard up, short steps. It only
  looks like a guard; to block, hold Block.
- **Jumps** carry the speed of the run until the landing, also during a punch
  or kick. A jump from a standstill goes straight up. In the air ◀ ▶ brake or
  steer a little (up to 2 px/frame).
- **Running punches and kicks** slide on for about ten frames (10 to 25 pixels
  forward, 4 to 11 back). Low attacks stay planted. A direction that is still
  held resumes on the first free frame.
- A hit, ice, a daze or a throw ends all momentum.
- **Stylus alone:** a jump, punch or kick tapped within 15 frames (a quarter
  of a second) after leaving an arrow pad starts out of the run. Lifting the
  stylus without a tap stops as usual.

The clips are timed to these speeds: one step in the art, times the drawing
scale, is what the fighter covers meanwhile, so a planted foot stays put. If
you change a speed (`groundSpeed` in `fight.hpp`), change the times in
`assets/fighters/<id>/poses/moves.txt` too; a test compares them.
`raafn-preview` draws film strips with ground marks (`raafn-move-<id>.png`).

### Specials, ultimate and combos

Every legend has two specials and an ultimate. The **meter** under the
health bar fills by landing hits, by taking them and by blocking; when it is
full (it flashes and the "Super" button turns red), Y or "Super" unleashes
the ultimate: the fight pauses for its name, then it strikes wherever the
opponent stands. Blocking it in time only costs a little health.

| Legend | Style | X | ↓ + X | Ultimate (Y) |
| --- | --- | --- | --- | --- |
| Ötzi | balanced | **Eiszapfen**: thrown icicle, freezes; duck, jump or block it | **Eispickel**: lunging ice-axe strike, catches jumpers | **Gletscherzorn**: glacier storm, long freeze |
| König Laurin | trickster | **Seidenfaden**: long silk lash that pulls in | **Tarnkappe**: invisible, reappears behind; the first strike hurts more | **Alpenglühen** (*Enrosadira*): Laurin regains strength |
| Andreas Hofer | strong, slow | **Säbelhieb**: heavy sabre slash, knocks back | **Bartramme**: charging headbutt | **Schützensalve**: the Schützen fire a volley |
| Krampus | fast | **Kettenpeitsche**: the longest lash | **Rutenhieb**: low birch-rod rush, block it crouching | **Glockengetöse**: bells that leave the opponent dazed |
| Schlernhexe | zoner | **Hagelwolke**: a cloud over the opponent, hail a moment later: walk away or block | **Besensturz**: diving broom rush, catches jumpers | **Schlerngewitter**: thunderstorm, dazes |
| Yeti | heavyweight | **Schneeball**: big, slow, knocks back | **Urschrei**: roar that dazes anyone on the ground nearby: jump it | **Lawine**: avalanche, freezes |
| Dolasilla | quick | **Silberpfeil**: fast arrow at head height: duck it | **Fanes-Schild**: turns every attack from the front and throws the attacker back | **Sturmangriff**: the Fanes charge |
| Pfeifer Huisele | sorcerer | **Zauberpfiff**: whistle that makes the opponent dance: jump it | **Teufelspakt**: some health for half a meter | **Teufelstanz**: a long dance with the devil |
| Salvan | grappler | **Bergwurf**: unblockable grab, throws over his shoulder: jump or keep away | **Baumstamm**: low tree-trunk sweep | **Felssturz**: rockfall |
| Sommerfrischler | comic relief | **Wanderstöcke**: walking-pole poke from afar | **Sonnencreme**: low squirt, the opponent slips: jump it | **Selfie-Blitz**: dazzling flash |
| Tatzelwurm | final boss | **Feueratem**: burst of fire | **Eingraben**: burrows, comes up behind | **Feuersturm**: firestorm |

Legends differ in walking speed and power. Dazed fighters (notes or stars
over the head) cannot act for a moment.

**Combos:** an attack that hits can be cut short by a stronger one: punch →
kick → special → ultimate. The victim reels long enough for the chain to
land; from the third hit on, hits do a little less damage. The top screen
counts the hits.

On the touchscreen one stylus cannot hold "Hocke" and tap "Spezial" at the
same time, so "Spezial" gives the second special when the fighters are close.
The training room refills the meter so the ultimate can be practised.

All eleven legends have full-body poses and a three-stage Super animation.
The character select screen shows a short biography, health, power and speed.
Press X or tap the moves button to see both specials and the Super, including
their controls, effects and damage before blocking or combo reductions.
Use the D-pad to compare fighters. X or B returns to the portraits.

A **character select** (a grid of portraits: tap to pick, tap again or
*Auswählen* to fight) comes before every duel and training session. In
duels the CPU sends the legends in turn: a win brings the next one, ending
with the Tatzelwurm; a defeat the rematch. The CPU uses only what a player
sees: it ducks shots, guards against jump-ins, meets runners with a kick, walks out from under hail clouds, uses its specials
when the spacing suits them and fires its ultimate when its meter is full.

## Roster ideas (first proposal)

| Fighter | Style | Special ideas |
| --- | --- | --- |
| **Ötzi** ✅ | balanced, for beginners | copper axe throw, arrow shot, "Thawing out" |
| **Andreas Hofer** | strong, slow | sabre strike, Schützen volley, beard ram |
| **König Laurin** ✅ | trickster | invisibility cap, rose tendrils, dwarf strike |
| **Yeti** | heavyweight | snowball, avalanche, roar that stuns (a wink at a famous mountaineer's yeti search; the mountaineer himself does not appear) |
| **Krampus** | fast, aggressive | chain whip, birch rod, bell din |
| **Schlernhexe** | zoner | hail cloud, broom dive, thunderstorm |
| **Pfeifer Huisele** | sorcerer | devil's pact, whistle that makes the opponent dance |
| **Dolasilla** | quick, precise | silver arrows, shield, charge (Ladin Fanes saga) |
| **Salvan** (wild man) | grappler | throws, tree-trunk swing |
| **Sommerfrischler** | comic relief | walking poles, sun-cream squirt, selfie flash |
| **Tatzelwurm** | boss | fire breath, tail sweep, burrow |

### Guest fighters

Friends of the project with their own following, included with their
consent:

| Guest | Idea |
| --- | --- |
| **Opa Walter & Moidl** (by Buonomemes) | a duo: Opa Walter fights, Moidl steps in for assists |
| **Sergej** (Opa Walter's companion, by Buonomemes) | his own fighter |
| **Buonomemes** himself | can appear more than once: commentator lines between rounds, cameos on stages |
| **Raffael "Virtuoso" Federico** | MMA fighter: the technical grappler (takedowns, combos, submission hold) |
| **Wolfgang "Araneus" Dibiasi** | biologist: spider-themed moves (web, cross-spider jump, "field study" taunt) |

Rules for guests:

1. A written OK from each person (a message is enough) before their fighter
   is published, and the promise that they see the fighter first and can
   ask for changes or removal at any time.
2. The repository is public: only names, looks and moves they approve; no
   private data.
3. Still needed from each: fighter name, look (hair, beard, typical
   clothes, trademark; a photo to draw from is welcome), 2–3 signature moves
   or running gags, optionally a victory line (dialect welcome).

## Stages

Rosengarten at sunset ✅ (training room), Bozner Lauben, Sellajoch, a
Törggele parlour, the glacier where Ötzi was found, Schlern (the witches'
home).

## Modes

1. Training room ✅: practise against a passive sparring partner.
2. Duel ✅: first to two round wins. A K.O. ends the round early. At 45 seconds,
   the fighter with more health wins. A tie replays the round. Laurin chooses moves
   from visible poses and distance at intervals. After the match, select Rematch.
3. Planned: story ladder through the stages ending with the Tatzelwurm.
4. Planned: two consoles over local wireless (each needs the ROM). Fighting games
   need tight timing, so this comes after the CPU mode works well.

## Technology

- `apps/raafn/`: platform-independent `App`, `Fight` rules (integer pixels
  plus a fixed-point remainder, one update per frame), stage drawing; DS entry point and desktop preview.
- Fighters are text pixel art in `assets/fighters/<id>/`: body parts are
  combined into poses at build time by `tools/fighters/build_fighters.py`
  (paper-doll), poses into moves. The runtime copies full frames and mirrors
  them for a fighter facing left. Second costume by palette swap.
- `tools/fighters/derive_steps.py` made the in-between running steps and the
  backstep from each legend's finished poses; the results are ordinary poses.
- Shared tooling with the card decks: `tools/pixelart/pixelart.py`.

## Summit brawl ("Gipfelsturm")

A mode of its own next to the duel, with the same legends and controls: up to
three CPU opponents on floating platforms. Code: `brawl.cpp` (rules),
`brawl_cpu.cpp`, `brawl_draw.cpp`, `app_brawl.cpp` (screens).

- **Damage counts up** in percent. The more a legend has, the further every hit
  sends it. Whoever leaves the arena loses one of three lives; the last one left
  wins. After three minutes, lives and then damage decide.
- **Jumping:** jump again in the air. After that, Special is a *rescue leap*
  (or Up + Special at any time); then only steering is left until the landing.
  Ledges just missed are climbed unless the player steers away.
- **Wooden ledges:** jump up through them, hold Down to drop. Down also falls
  faster.
- **Strikes:** Punch is quick and weak, Kick sends far, the low kick sends up.
- **Guard** wears down while held and with every hit; when it breaks, its owner
  is dazed.
- **Super** strikes everyone nearby instead of a single opponent.
- After a fall nobody can be hit for two seconds, or until they strike.

| Arena | Platforms |
|---|---|
| Rosengarten | one island, three ledges |
| Seilbahn | a broad summit, a ledge, and the cabin that carries riders out over the edge |
| Reschensee | two shores and the drowned church tower between them |

Legends are drawn at half their size in the duel and run at half its speed, so
the steps still match the ground. Heavy legends fly less far.
