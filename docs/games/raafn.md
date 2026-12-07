# Raafn DS — concept

*Raafn* is South Tyrolean for brawling. Raafn DS is a 2D one-on-one fighting
game in which South Tyrol's legends fight it out on the region's landmarks.
It is an original game in the genre, not a copy of an existing one: own
characters, art, moves and rules.

Ötzi trains on the Rosengarten and faces König Laurin in a timed duel.

## Principles

- **Legends, not real public figures.** Characters come from sagas, history
  long past and regional types. Real people are in the game only as guests
  who agreed to it (see "Guest fighters").
- **Humour without contempt.** Every group and language of South Tyrol
  (German, Italian, Ladin) should be able to laugh along; no ethnic
  caricatures.
- **Readable on 256×192.** Fighters are drawn at 2× from small, crisp pixel
  art; poses read as silhouettes.
- **Buttons and touch.** D-pad + A/B/R, and the same moves on the touchscreen.
- Same house rules as Kortnen DS: four languages, original art, fair CPUs,
  deterministic logic tested natively.

## Controls

| Action | Buttons | Touch |
| --- | --- | --- |
| Walk / back off | ◀ ▶ | arrow pads (hold) |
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
the latest jump or attack press for up to six frames.

### Specials, ultimate and combos

Every legend has two specials and an ultimate. The **meter** under the
health bar fills by landing hits, by taking them and by blocking; when it is
full (it flashes and the "Super" button turns red), Y or "Super" unleashes
the ultimate: the fight pauses for its name, then it strikes wherever the
opponent stands. Blocking it in time only costs a little health.

| Legend | X | ↓ + X | Ultimate (Y) |
| --- | --- | --- | --- |
| Ötzi | **Eiszapfen**: thrown icicle, freezes on a hit; duck, jump or block it | **Eispickel**: lunging ice-axe strike that also catches jumpers | **Gletscherzorn**: glacier storm, heavy damage and a long freeze |
| König Laurin | **Seidenfaden**: long silk-thread lash that pulls the opponent in | **Tarnkappe**: invisible for a moment, reappears behind the opponent; the first strike from under the cap hurts more | **Alpenglühen** (*Enrosadira*): the Rosengarten glows, heavy damage, Laurin regains strength |

**Combos:** an attack that hits can be cut short by a stronger one: punch →
kick → special → ultimate. The victim reels long enough for the chain to
land; from the third hit on, hits do a little less damage. The top screen
counts the hits.

On the touchscreen one stylus cannot hold "Hocke" and tap "Spezial" at the
same time, so "Spezial" gives the second special when the fighters are close.
The training room refills the meter so the ultimate can be practised.

The specials reuse the punch and kick poses with simple drawn effects (ice
block, icicle, thread, storm, glow) until they get their own art.

A **character select** comes before every duel and training session; the CPU
takes the other legend. The CPU uses only what a player sees: it ducks
icicles, throws from afar and fires its ultimate when its meter is full.

## Roster (proposal)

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

- `apps/raafn/`: platform-independent `App`, `Fight` rules (integer pixels,
  one update per frame), stage drawing; DS entry point and desktop preview.
- Fighters are text pixel art in `assets/fighters/<id>/`: body parts are
  combined into poses at build time by `tools/fighters/build_fighters.py`
  (paper-doll), poses into moves. The runtime copies full frames and mirrors
  them for a fighter facing left. Second costume by palette swap.
- Shared tooling with the card decks: `tools/pixelart/pixelart.py`.
