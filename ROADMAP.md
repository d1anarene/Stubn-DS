# Roadmap

Status legend: ✅ done · 🔄 in progress · ⏳ next · 💤 later.
Milestones are internal checkpoints; work continues across them.

- ✅ Alpenglow inside all four apps, hand-based calls and private card exchange
  in Wattn protocol 3, opponents on the left in results (HW-23)
- ✅ Alpenglow Pico Launcher theme and four transparent ROM icons (HW-24)

## M1 — Toolchain, monorepo, bootable ROM ✅

- ✅ Inspect environment; BlocksDS 1.25.0 via official Docker image (amd64/arm64)
- ✅ Monorepo layout: `apps/`, `packages/`, `assets/`, `tools/`, `tests/`, `docs/`
- ✅ One CMake tree, presets `host` and `ds` (official BlocksDS CMake toolchain)
- ✅ `make test / preview / ds / ds-docker`; pinned toolchain Docker image
- ✅ Native unit tests with sanitizers (own minimal harness)
- ✅ `packages/gfx`: canvas, colors, Stubn Sans pixel font (DE/IT/EN), PNG export
- ✅ `packages/ui`: design tokens, input model, FocusList (touch + D-pad), buttons, hints
- ✅ `packages/nds`: bitmap display with DMA present, input reader
- ✅ Kortnen DS: title screen, touch + button navigation, 4 languages, Info page
- ✅ Banner icon and UTF-8 title in the ROM header; ROM verified with `ndstool -i`
- ✅ Desktop previews of screens (`kortnen-preview`)
- ✅ Docs: README, CLAUDE.md, build, testing (melonDS, DSpico), architecture, design
- ✅ GitHub Actions: Linux + macOS native tests, DS ROM artifact, screen previews

## M2 — Watten rules engine ✅

- ✅ Rules research (wattn.org unreachable from the dev environment; public sources) →
  `docs/games/wattn-rules.md` incl. open questions
- ✅ Card model: German-suited 33-card deck incl. Weli; seeded xorshift RNG
- ✅ Deal 3+2, Schlag by Vorhand, Trumpf by dealer; Guater > Rechter > Blinde > trumps > led suit
- ✅ Trumpfzwang (Rechter/Guater exempt), raising/folding, gespannt, match to 15
- ✅ House-rule options (target, base value, obligation scope, Guater on/off)
- ✅ 20 rule tests + 500 random full matches checking invariants

## M3 — CPU players ✅

- ✅ `PlayerView`: CPUs only see their own hand, public announcements and played cards
- ✅ Heuristic CPU: Schlag/trump choice, sure-winner detection, raising, answering raises
- ✅ Tests: 200 CPU matches without illegal moves; CPU team beats random play 200/200

## M4 — Singleplayer Wattn 🔄

- ✅ Original card faces and backs
- ✅ Table on top screen (seats, trick, score/contract header, speech bubbles)
- ✅ Hand and decisions on touchscreen: Schlag grid, trump buttons, raise (X / tap),
  accept/fold, results; pause menu (Start)
- ✅ Full matches playable with buttons only and with touch only (tested end-to-end)
- ✅ Card animations (play, collect trick)
- ✅ Card ranking help for the current contract (shown while paused)
- ✅ Language remembered on the card (`/data/kortnen/settings.dat`, FAT via DLDI)
- ✅ Sound effects (Maxmod): synthesized originals, card/collect/knock/turn/win/lose/click
- ✅ Chiptune music: menu tune and four table tunes (a new one each match), one of
  them a Böhmische polka in brass-band style;
  separate Musik / Geräusche volumes (off, 1–10, saved); sounds for D-pad
  navigation and going back
- ✅ Settings page with house rules (target 11/15/18, Trumpfzwang scope, Guater), saved; hosts share theirs
- ✅ Statistics (matches played/won), saved with the settings (v3, older files upgrade)
- ✅ CPU difficulty levels (three, chosen per game)

## M5 — Local wireless multiplayer ✅ (pending hardware verification)

- ✅ Match = deterministic action log; table UI replays it (same UI for local/host/client)
- ✅ Host-authoritative protocol (96-byte CMD / 32-byte REPLY), stale-intent protection
- ✅ Native tests: full matches over 0/30/50 % packet loss, disconnect → CPU takeover
- ✅ `NdsRadio` over DSWifi local multiplayer (no router), `dswifi9_noip`, ARM7 dswifi+maxmod core
- ✅ Multiplayer menu, table-mode choice with seat preview, host lobby, scan/join, guest lobby
- ✅ Seat modes: Human+CPU vs CPU+CPU (singleplayer), Human+Human vs CPU+CPU,
  Human+CPU vs Human+CPU, four humans
- ✅ End-to-end test: two complete apps play a full match over a simulated radio
- ⏳ Verify on 2× DSi (HW-8, HW-9) and in melonDS multi-instance
- ✅ Player names from the DS firmware, exchanged in the lobby and shown at the table

## M7 — Learn to play Wattn ✅ (pending melonDS/hardware check)

- ✅ Rules verified against watten.org (wattn.org), watten-suedtirol.com, pagat, Wikipedia;
  per-rule source table and regional variants in docs/games/wattn-rules.md
- ✅ Fixes: bidding any time by either team, "es gehen die Vier" when gestrichen, Aufgeben,
  cutter sees the bottom card; unsourced "first trick only" obligation replaced
- ✅ Variant options with tests: who answers trumps, Weli as lowest trump, Weli/Schell-Ass
  Guater, Guater lead, fold points, dealer peek; settings page offers the common ones
- ✅ Tests for special cards, full ranking, bidding, Vier, dealer rotation, announcement order
- ✅ Shared components: `stubn::gfx::wrapText`, `stubn::ui::Coach`, coach panel, highlight
- ✅ Table clarity: team colours, announcer chips, trick pips, labelled contract, role ribbons,
  trick explanations, tap-to-inspect, raise out of turn
- ✅ Beginner assistance (pause menu toggle): tips with reasons via the shared Advisor,
  once-only concept explanations, help overlay (SELECT / ?)
- ✅ "Watten lernen": scripted two-hand lesson teaching teams, dealing, announcing, choosing
  Schlag/Trumpf, ranking, special cards, tricks, Trumpf zugeben, bidding and scoring;
  completable by buttons and by touch (tested in all four languages)
- ⏳ Play the lesson in melonDS and on DSi (HW-12)

## M8 — Gameplay UX, match configuration and polish 🔄
- ✅ Wattn menu: new game, continue, local multiplayer, learn, settings, back
- ✅ Game setup (name, CPU difficulty, 11/15/18, open/Blindwatten, CPU speed,
  trick confirmation, assistance, house rules), saved on the SD card
- ✅ Header with match score, target, stakes, trick score, tricks still
  needed, Schlag/Trumpf (hidden in Blindwatten); cards left per player
- ✅ CPU speeds slow/normal/fast/instant; manual or timed trick confirmation
- ✅ Round result with trick history; match result with rematch/settings/menu
- ✅ Pause menu with settings, restart, save & exit, concede, main menu;
  save games validated by replay, broken/incompatible saves handled
- ✅ Theme system (`packages/theme`): deck, back and table per player, local only
- ✅ "Tirol" deck in the style of the Salzburg pattern (`packages/carddeck`,
  text pixel art → generated sprites, CI check); lattice backs and a green Raiffeisen back
- ✅ Animations: cards dealt into the hand, cards flying to the table, tricks
  sliding to the winner, screen fades, pressed-button feedback
- ✅ Readability pass: bold Arabic index, 11 px suit symbols with distinct
  silhouettes/colours, counted pips on number cards, golden Weli, larger
  cards (40×56 table, 46×64 hand)
- ✅ Living figures: layered, palette-swapped animation (idle, selected,
  played, winning) with GIF/sprite-sheet previews; setting to switch off
- ⏳ melonDS/hardware check of menus, saving, the deck and figure animation (HW-13)

## M9 — Raafn DS: fighting game with South Tyrolean legends 🔄

Concept and roster: `docs/games/raafn.md`.

- ✅ Second app `apps/raafn` (own ROM, desktop preview, tests)
- ✅ Fighter pipeline: text pixel-art body parts → poses → moves
  (`tools/fighters/build_fighters.py`), GIF and pose-sheet previews; shared
  `tools/pixelart` module with the card decks
- ✅ Ötzi: idle, walk, punch, kick, hit, block, K.O.; second costume by palette swap
- ✅ Fight rules: reach-based hits, block, health, K.O., stage bounds, facing
- ✅ Training room on the Rosengarten stage; buttons and touch; four languages
- ⏳ melonDS/hardware check: frame rate and controls (HW-14)
- ✅ Duel against König Laurin: two round wins, 45-second clock and rematch
- ✅ Jump, aerial attacks, crouch and low strikes with button and touch controls
- ✅ Sound: menu tune, three fight tunes that end and hand over, hit/block/
  whoosh/K.O./round/result effects, navigation sounds, Musik/Geräusche switches
- ✅ Game speed independent of drawing time (60 fight steps per second)
- ✅ Character select; specials (two per legend), ultimate meter, combos;
  CPU uses them
- ✅ Remembers language, volumes and the last legend (`/data/raafn/settings.dat`)
- ✅ **Full roster**: eleven legends with full-body poses, two specials and an ultimate each (data-driven, decision D22),
  CPU tactics and names in four languages:
  - ✅ Andreas Hofer: strong and slow (sabre, beard ram, Schützen volley)
  - ✅ Krampus: fast (chain whip, low birch-rod rush, bell din that dazes)
  - ✅ Schlernhexe: zoner (hail cloud, broom dive, Schlern storm)
  - ✅ Yeti: heavyweight (snowball, roar that dazes, avalanche)
  - ✅ Dolasilla: quick (silver arrows, Fanes shield, Fanes charge)
  - ✅ Pfeifer Huisele: sorcerer (whistle that makes you dance, devil's pact, devil's dance)
  - ✅ Salvan, the wild man: grappler (throw, tree-trunk sweep, rockfall)
  - ✅ Sommerfrischler: comic relief (walking poles, sun cream, selfie flash)
  - ✅ Tatzelwurm: final boss of the CPU line-up (fire breath, burrow, firestorm)
  - ✅ Character select: grid with portraits; duels send the roster in turn
    (a win brings the next legend, a defeat the rematch)
  - ✅ Ötzi's 17-pose sheet, four-frame run and reusable PNG importer
    (`docs/design/fighter-sprites.md`)
  - ✅ Revised sprites, animated Supers, profiles and move guides for all eleven
  - ✅ Separate visual clips for all 22 regular specials and weapon effects

  - ✅ Movement: speeds matched to the stride, guarded backstep, momentum in
    jumps and strikes, sizes checked (decision D25)
  - ⏳ Movement checked on hardware (HW-22)
  - ✅ Summit brawl: platforms, knockback, lives, up to 4 legends, 3 arenas (D26)
  - ⏳ Summit brawl checked on hardware (HW-25)
  - ✅ Stylus alone: the arrow is remembered for a jump, punch or kick
  - ⏳ Balance pass on hardware (HW-19)
- ✅ Six-chapter Story with Bozner Lauben, Törggele parlour, Sellajoch,
  the Ötzi glacier and Schlern after the Rosengarten
- ✅ Separate touch buttons for both specials at any distance
- ⏳ Guest fighters once their details and written consent are in
- ✅ Two consoles over local wireless with rematches (physical test pending, HW-28)

## M10 — Fair play and ratings ⏳

Design: `docs/design/fair-play.md` (verify results, not builds).

- ✅ `packages/crypto` (Monocypher 4.0.2, decision D18); ⏳ speed measured on the DS (HW-15)
- ✅ Wattn protocol v2: commit–reveal seed, encrypted private hands,
  Blindwatten announcements hidden until the hand is over, replay
  verification at match end with *Ergebnis bestätigt / nicht bestätigt*
  (closes v1's hand leak: guests received the seed)
- ⏳ Identities, signed match records, gossip, Elo ladder of your circle
- ✅ Raafn lockstep inputs and state checksums
- ⏳ Signed checkpoints against leaving to dodge a loss

## M11 — Stubn Code: write and run code on the DS 🔄

Guide: `docs/apps/stubn-code.md`; language decision D20.

- ✅ Zirbl interpreter: integers, if/else/while/for, print, cls/color,
  plot/rect/line, wait, rnd/abs/key; errors with line numbers in four languages
- ✅ Editor with code keyboard, syntax colours, auto-indent; buttons and touch
- ✅ Run screen (stop at any time), menu with six examples, undo, language;
  program saved on the card
- ✅ Built-in help: eight chapters in four languages with examples to try;
  language reference `docs/apps/zirbl.md` (its examples run in the tests)
- ⏳ melonDS/hardware check (HW-17)
- ⏳ Several named files, `input`, sound, strings/arrays/functions, sharing
  over local wireless

## M12 — Stubn Home: switch the house from the DS 🔄

Design and setup: `docs/apps/stubn-home.md`.

- ✅ Core: `home.cfg` parser, HTTP client (non-blocking, chunked, limits),
  JSON reader, SHA-256 + digest login, device model with polling and
  commands; Home Assistant REST and Shelly Gen2 RPC; tested against
  simulated servers
- ✅ DS layer with dswifi (WPA2 on DSi, open/WEP on DS), screens in four
  languages (connection check with advice, device tiles, details on the top
  screen), ROM `home.nds`
- ⏳ Rooms, climate and covers, Gen1 Shelly; hardware check

## M13 — Stubn Studio: make music on the DS 🔄

Guide: `docs/apps/stubn-studio.md`.

- ✅ Prototype: software mixer, 8-track step sequencer, synthesized sounds,
  microphone sampler, vocal track streamed to and from the card
- ✅ Real ROM run in DeSmuME (py-desmume): boots, plays, buttons and touch;
  sound identical to the desktop mixer
- ⏳ Microphone, card speed and DSi mode on hardware (HW-26)
- ⏳ Then: several patterns and song arrangement, piano roll, mixer page,
  effects, sample slicing, WAV export

## M6 — Polish and more games 💤
- Animation, sound, accessibility passes
- Further traditional games (e.g. Perlaggen, Bieten, Jass variants)
- Extract shared packages (cards, l10n, storage, net, audio) as needed
- Optional: Blind Watten variant

## Next up

1. Stubn Home: check on a DS and a DSi against a real Home Assistant (HW-20)
2. Hardware/melonDS pass (HARDWARE_TESTS.md), fix findings
3. Raafn story and wireless playtests (HW-27 and HW-28), Stubn Code files and sound
4. Optional house rules: Schlagtausch, Schönere, Nichts ansagen, Blind Watten
5. Extract `packages/cards`, `packages/l10n` when a second app needs them

## Known limitations / blockers

- `py-desmume` (PyPI) boots the ROMs in the development container, but without
  an SD card, microphone input or DSi mode; everything else is verified via
  desktop previews; melonDS and hardware checks are listed in
  HARDWARE_TESTS.md.
- melonDS is not available in the development container; the tutorial was
  verified by end-to-end tests and rendered previews.
