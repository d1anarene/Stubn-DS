# Architectural decisions

Short records of decisions that shape the project. Newest last.

## D1 — BlocksDS with CMake, pinned to 1.25.0 (2026-12-02)

BlocksDS is the actively maintained, open-source DS SDK with libnds, DSWifi
and Maxmod. Its official CMake toolchain (`$BLOCKSDS/cmake/BlocksDS.cmake`)
lets one CMake tree build both host tests and DS ROMs, which suits a monorepo
better than per-app Makefiles. Docker image and CI pin
`skylyrac/blocksds:slim-v1.25.0`; upgrades are deliberate.

## D2 — C++20, no exceptions, no RTTI, everywhere (2026-12-02)

ARM GCC 16 (BlocksDS) and current Apple Clang/GCC fully support C++20.
Exceptions/RTTI cost code size on the DS; disabling them on the host too
guarantees tested code compiles for the console.

## D3 — Software rendering into 16-bit bitmap backgrounds (2026-12-02)

Both screens use mode 5 BG3 16-bit bitmaps; apps draw with a small software
`Canvas`. Pixel-perfect control, desktop previews and tests from the same
code, trivial presentation (DMA). Trade-off: CPU cost for full redraws; we only
redraw on change and can add hardware sprites for animation later.

## D4 — Own pixel font and artwork (2026-12-02)

A distinctive identity needs its own typography; existing DS fonts lack it and
have unclear licensing. "Stubn Sans" is defined as readable pixel art in C++
and parsed at compile time — no asset pipeline needed.

## D5 — Dependency-free tests (2026-12-02)

A ~100-line harness (`tests/support/test.hpp`) instead of GoogleTest/doctest:
works without exceptions, needs no downloads (CI and offline-friendly), and
the project's test needs are simple. Revisit if we need fixtures/parametrized
tests at scale.

## D6 — Input abstraction mirrors libnds key bits (2026-12-02)

`stubn::ui::Button` uses the same bit values as libnds `KEYPAD_BITS`
(static_assert in `packages/nds`), so the platform layer is a pass-through and
tests can script input easily.

## D7 — Localization as compile-time string tables per app (2026-12-02)

German, Italian, English and South Tyrolean dialect from day one, stored as
`std::string_view` tables in UTF-8. Tests check completeness, glyph coverage
and layout fit. A shared `packages/l10n` will be extracted when a second app
needs it.

## D8 — Matches are a deterministic action log (2026-12-02)

`wattn::Match` records every action on top of the seeded engine. The UI
replays the log with its own pacing, and networking only has to agree on the
log. This removes any separate "sync state" code and lets the same table UI
serve singleplayer, host and client. Trade-off: a modified client could
compute other players' hands from the seed; acceptable for local play among
friends.

## D9 — Host-authoritative protocol over DSWifi multiplayer frames (2026-12-02)

Fixed-size CMD/REPLY frames once per frame (DSWifi's contention-free
multiplayer transfers), state-repeating rather than acknowledgement-driven, so
packet loss needs no retransmission logic. Protocol logic is pure C++ tested
natively with a lossy simulated link; only `NdsRadio` touches DSWifi. Linked
against `dswifi9_noip` with `WIFI_LOCAL_ONLY` (no IP stack: −65 KB code, less
RAM). Local multiplayer runs in DS-compatibility mode on a DSi (DSWifi limit).

## D10 — Settings as a tiny checksummed file via stdio (2026-12-02)

`fatInitDefault()` mounts the card the ROM runs from; afterwards plain stdio
works on DS and desktop alike, so the same `SettingsFile` code is unit-tested
natively. 8-byte versioned blob with checksum; corrupt or foreign data is
ignored. No filesystem (e.g. emulator without SD image) simply means nothing
is remembered.

## D11 — South Tyrolean open Watten as the default, variants as house rules (2026-12-02)

Rules were verified against watten.org (wattn.org), watten-suedtirol.com,
pagat.com and Wikipedia (see docs/games/wattn-rules.md for a per-rule source
table). Defaults follow the South Tyrolean sources: everybody answers trumps
in open Watten, bidding at any time by either team, "es gehen die Vier" when
gestrichen, cutter sees the bottom card. Every regional difference is an
explicit `wattn::Rules` option with its own tests, never a silent mix. The
previously implemented "first trick only" obligation had no source and was
replaced.

## D12 — One Advisor for CPU players and beginner help (2026-12-02)

`wattn::Advisor` turns a PlayerView into a recommendation plus a reason code.
CPU players act on it (with a little randomness), the assistance mode shows
it with a sentence. Advice and computer play can't drift apart, and since the
input is a PlayerView, advice can never use hidden information.

## D13 — Scripted lesson on the real table (2026-12-02)

"Watten lernen" is not a separate slideshow: it is the normal Wattn table
driven by a `Tutorial` that is both a MatchPort (scripted deals and moves) and
a TableGuide (explanations at the moment a concept matters, required moves).
Players learn on exactly the screen they will play on. Deals were designed by
hand and are verified by tests (legal, 5:0, advisor agrees with the lesson's
Schlag/Trumpf choice, completable by buttons and by touch, all texts fit in
four languages).

## D14 — Shared coach infrastructure in packages/ui (2026-12-02)

`stubn::ui::Coach` (message queue with once-only keys), coach panel and
highlight are game-independent and live in packages/ui, so future Kortnen
games get tutorials and contextual help without new UI code.

## D15 — Themes are local, decks are text pixel art (2026-12-02)

Decks, backs and tables are `stubn::theme` structs chosen per console; game
and network code only know logical card ids, so each player sees their own
theme in multiplayer. The default "Tirol" deck follows the traditional
Salzburg/Tyrolean pattern (white cards, two-tone suits, Roman numerals,
costumed figures) but is drawn from scratch. Its source is text pixel art in
`assets/cards/tyrol/`, converted by a dependency-free Python script into a
committed C++ file; CI checks the two match. Art is never scaled at runtime
(figures are cropped on small cards) so it stays crisp on 256×192 screens.

## D16 — Living card figures as layered, palette-swapped clips (2026-12-02)

Face-card figures animate (blink, breathe, wave; idle/selected/played/winning)
through a small generic runtime in `stubn::gfx` (`AnimFigure`: one indexed
base image, region or own-pixel layers with parents, clips, sequences),
authored in the same text pixel-art format and compiled into constant C++ data
by `build_deck.py`. One image per figure serves all suits via palettes, which
also cut the deck's art from ~45 KB to ~8 KB. Screens redraw only when a
figure's `figureKey` changes. Readability comes first and is enforced by
tests: no frame may alter the index rows or the card edge. A setting switches
figures off; animation never blocks game flow. Previews: GIFs and a sprite
sheet from the same tool. PNG import is left as a future loader in one place.

## D17 — Raafn DS: legends, paper-doll fighter art, full frames (2026-12-03)

The fighting game is a second app (`apps/raafn`) on the same packages. Its
cast are legends and regional types; real people appear only as consenting
guests, and there are no ethnic caricatures (the game ships in German and
Italian alike). Fighter art is text pixel art like the decks: body parts are
combined into poses at build time (`tools/fighters/build_fighters.py`), so
one head or torso serves every pose, while the runtime only copies full,
deduplicated frames (≈3 KB each, ≈31 KB for Ötzi) and mirrors them when a
fighter faces left. Fighters are drawn at 2× for readability. Frames reuse
`gfx::AnimFrame`/`AnimClip`; the drawing tools shared by decks and fighters
moved to `tools/pixelart/pixelart.py`. Logic is integer, deterministic and
per frame, which keeps a later wireless mode possible.

## D18 — Monocypher for fair play; nothing secret in the ROM (2026-12-03)

Multiplayer must not trust the other consoles' builds (see
`docs/design/fair-play.md`). That needs a hash, key exchange and
authenticated encryption, and later signatures. We vendor **Monocypher
4.0.2** (`packages/crypto/third_party/monocypher`, CC0 / BSD-2-Clause): one
C file, no allocation, no dependencies, well reviewed and fast on small
CPUs. It is the project's first third-party code; it is wrapped by
`stubn::crypto` so apps never call it directly. The copy comes from the
`pymonocypher` 4.0.2.8 source distribution on PyPI (sha256
`0f5bd735…3389`), because monocypher.org was not reachable from the build
environment; the files are the upstream 4.0.2 sources.

The design deliberately keeps no secrets in the ROM: anything built into a
homebrew ROM can be read out. Instead every console checks the others'
results. The DS has no hardware random number generator, so randomness comes
from a BLAKE2b entropy pool fed with input timing, raw touch readings, the
clock and the console's token. Timers are not used, as other libraries may
own them.

## D19 — Chiptune soundtrack as code, XM modules through Maxmod (2026-12-07)

Both games get music: looping menu and table tunes for Kortnen, a looping
menu tune and fight tunes that end after about two minutes for Raafn. The
DS plays tracker modules cheaply with Maxmod (mixed on the ARM7), so the
tunes are **FastTracker XM** files. They are generated rather than drawn in a
tracker: `tools/audio/xm.py` writes XM (no dependencies), the instruments are
synthesized single-cycle waves (pulse, triangle, saw, bell, noise drums), and
`tools/audio/songs.py` holds every tune as chords, melody and one-character
rhythm patterns. That keeps the music original, reviewable in diffs and
easy to change; each module is 23–35 KB. ffmpeg (libopenmpt) renders MP3
previews with `make_music.py --mp3`.

`stubn::audio` is the platform-independent front: separate switches for music
and effects (a setting in both games), shared navigation cues, and a backend
interface so tests can check which sounds a game asks for. Kortnen saves the
switches with its settings; Raafn has no save file yet, so its switches last
until the console is turned off. Raafn now uses the `arm7_maxmod` core.

Covers: only of pieces in the public domain (composer dead for more than
70 years), with the melody taken from published notation. Popular modern
Blasmusik (e.g. "Böhmischer Traum", "Bozner Bergsteiger", "Rosamunde") is
under copyright and stays out unless the rights holder licenses it; the
brass-band style is written as original pieces instead ("Gartenfest").

## D20 — Stubn Code runs its own tiny language, Zirbl (2026-12-07)

The "code on the DS" app needs an interpreter. Embedding Lua (or MicroPython)
would be a large third-party dependency (C, heap-heavy, error handling via
longjmp) for a prototype whose programs are a few dozen lines. Zirbl is
written for the job instead (`apps/code/src/script.cpp`, about 800 lines):
integers only, one statement per line, `if`/`while`/`for` blocks with `end`,
print and simple drawing, `key()` for the buttons. It compiles to statements
with reverse-Polish expressions and runs a bounded number of steps per frame,
so it follows the project rules (no exceptions, no floats, no per-step heap)
and can never freeze the console. Keywords are English in all four languages,
as in every other programming language; all app texts are translated.
If programs outgrow it (strings, functions, arrays), revisit Lua then.

## D21 — Raafn: a stage wider than the screen, fighters at 3/2 (2026-12-07)

At twice their art size the fighters filled half the screen and the stage
left little room to move. The art is now drawn at 3/2 (nearest neighbour,
columns alternate 1 and 2 pixels wide; `Canvas::drawIndexedScaled` uses step
accumulators, no division per pixel) and the stage is 384 pixels wide with a
camera that follows the middle of the fight at up to 4 pixels per frame.
Fight positions are world pixels; `Canvas::setOrigin` maps them to the screen
while the HUD stays in screen coordinates. The two fighters are never more
than 180 pixels apart, so both are always visible. All distances that came
from the art size (reach, thread, icicle height, jump arc, effects) are
scaled by 3/4. Pre-rendering the backdrop now costs 144 KB instead of 96 KB.
Redrawing the art at a native smaller size would look crisper; that is left
for the new fighter art.

## D22 — Raafn roster: placeholder legends from shared parts, specials as data (2026-12-07)

Nine more legends needed art before the generated sprites replace it. Each new legend
builds on Ötzi (`base oetzi` in its `fighter.txt`): the same arms, legs and
poses, with its own head, torso, K.O. body and palette; hats and horns get
extra rows (`margin`), tails are attached to the torso (`attach`). The
generator composes full frames as before, so the runtime is unchanged.
Cost: about 68 KB of pose data per legend, 770 KB in all; the ROM grows to
1.2 MB and still loads whole into the DS's 4 MB. If real sprites push this
much further, compress the poses (run-length rows) before splitting them out
to NitroFS.

The 33 specials are not 33 pieces of code: each is a row in a table
(`SpecialSpec`) of a few kinds — projectile, hail drop, lunge, lash, daze,
throw, teleport, shield, pact, ultimate — with damage, reach, speed,
freeze, daze, knock-back, cooldown and a look for the drawn effect. The CPU
reasons per kind, from spacing and visible poses only. Legends differ in
walking speed and power (damage in percent). New legends are a table row,
names in four languages and art.

## D23 — Stubn Home on the DS: scan first, poll everything (2026-12-11)

The DS layer (`apps/home/src/nds/network_nds.cpp`) scans for the network
named in `home.cfg` before connecting, instead of handing the name straight
to dswifi. Only the scan tells us the network's security. That lets the app
say "this network uses WPA2, only a DSi can do that" on an original DS,
instead of failing without a reason. Without `[wifi]` it uses the
console's saved networks (`Wifi_AutoConnect`), and says so if there are
none.

Nothing blocks the frame loop:
- sockets are non-blocking (`FIONBIO`)
- connect, send and receive are checked with `poll(…, 0)`
- the only possible stall is a DNS lookup when `home.cfg` names a host
  instead of an IP address, and the guide asks for addresses

The screens are platform-independent (`home::App`) and tested against a
simulated home (`host/demo_home.hpp`), like the other apps. Stubn Sans gained
a degree sign for °C.

## D24 — Raafn: import a finished PNG sheet per legend (2026-12-11)

Ötzi's 17 base poses and four running frames come from sheets made with
OpenAI image generation. The importer keys out the background and
registers the poses in the existing
65 × 60 frame at 1.5×. Foot placement and the four melee contact poses are
aligned to the existing anchor and reach. Full frames in `poses/` take
precedence for that legend after inheritance is resolved, so the descendants
continue to use the original shared body parts.

The optional importer uses Pillow. The normal build and previews still use
only the Python standard library. See the
[OpenAI Terms of Use](https://openai.com/policies/row-terms-of-use/) for the
terms governing output from the image service.

## D25 — Raafn: momentum, a backstep, and speeds tied to the art (2026-12-25)

**Speed and stride.** One step in the art covers 26 to 37 art pixels, about 50
on screen, but the run clip allowed it only 9 frames at 2.5 pixels: the feet
slid by half. Speeds went up by half (3 / 3.75 / 4.5 pixels per frame), and
every legend's clip is now timed so that a step takes as long as the way it
covers. Two in-between poses per step keep the planted foot near its mark.
Ötzi bounds: his feet are off the ground in the long stride.

**Fixed point.** `Fighter::x` stays an integer for all rules and drawing.
`vx` and the remainder `subX` count 1/256 pixel; only shifts and adds. The
magnitude is shifted, not the signed value, so left and right are exactly
alike.

**Momentum** belongs to the fighter, not to the move. That is what lets a
strike continue a running jump. Grounded strikes lose it linearly (a rest is
reached exactly, and the length of the slide is easy to foresee); low attacks,
rushes and defence drop it. Steering in the air stops at 2 pixels per frame, so
a jump from a standstill never becomes a running jump. Fighters still cannot
jump over each other.

**Arrow memory.** One stylus cannot hold an arrow and tap another pad. The app
remembers the arrow for 15 frames and passes it on (`Intent::running`) only with
a jump, punch or kick. Keeping the fighter running meanwhile would overshoot by
50 pixels at every release. The touch layout is unchanged.

**Two buffers.** Jump and attack wait separately. An attack up to three frames
old still gives way to a jump, so the order of nearly simultaneous presses
does not matter.

**Consequences for the balance:**
- Strikes and rushes now hit during the whole active pose, not only on its
  first frame: at up to 9 pixels per frame of closing speed the fist passed
  through opponents.
- A strike from the air reaches a standing opponent from any height of the
  jump. Before, a kick pressed right after the takeoff always missed.
- Rushes cover 5 instead of 3 pixels per frame, faster than any run. The slower
  shots gained 1 pixel per frame (icicle 6, snowball 4, sun cream 5), so
  nobody overtakes their own shot or walks away from one.
- Punches could be repeated forever: the stun was as long as the punch. From
  the third hit of a combo on it is 9 instead of 14 frames. Real chains (punch,
  kick, special, ultimate) still connect.
- The CPU looks again sooner up close, meets runners with a kick, guards
  against jump-ins, often leaves a reel with its guard up, and uses running
  jumps itself. Simple scripted opponents over 660 rounds: running and
  kicking wins 20 % (before 12 %), running and punching 67 % (before 99 %).

**The backstep** (`move back`) is derived from each legend's block pose by
`tools/fighters/derive_steps.py`: weight on the rear leg, leaning away, one
foot lifted. The script bends finished sprites, so all eleven keep their style;
its output is committed as ordinary poses that can be retouched.

**Sizes.** The Yeti was hardly taller than a man, and the Tatzelwurm, the final
boss, was one of the smallest. `scale` in `fighter.txt` sets the drawing scale
in quarters: both are drawn at 7/4 instead of 6/4, and their reach grows with
them (a kick from 57 to 66 pixels). Laurin stays the smallest: he is a dwarf king.
The poses now take 1.14 MB (before 0.92 MB) and the ROM 1.6 MB.

## D26 — Raafn: the summit brawl is a mode with its own rules (2026-12-25)

**Separate from the duel.** Knockback, platforms, four players and passing
through each other contradict nearly every rule in `Fight`. `Brawl` shares the
art, the specials' table and the drawn effects, not the rules. The duel is
unchanged.

**One size, no zoom.** Zooming the camera would mean scaling the background in
software every frame. Legends are drawn at half the duel's size, the camera
only moves, and a coloured dot shows who is out of view.

**Third jump on Special.** Special after the second jump works with one stylus;
a button combination alone would not.

**Balance.** Power counts half in the brawl because weight and reach already
favour the strong legends. In simulated CPU matches most legends win 30 to 70 %;
the Tatzelwurm (83 %) and the Schlernhexe (22 %) stand out. The CPU does not use
every special well, so this says little about human players.

**Scaled sprites** are written straight into the rows instead of one clipped
rectangle per pixel: about 2.5 times fewer instructions, which also helps the duel.

## D27 — Stubn Studio: a software mixer on the ARM9 (2026-12-26)

The DS can mix 16 channels in hardware, but starting notes from the ARM9 goes
through a message queue to the ARM7, so timing can wobble, and there are no
effects. Stubn Studio mixes in software instead and plays the result through
one Maxmod stereo stream. Steps land on the exact sample, tests check the very
samples the console plays, and effects and WAV export can use the same code.
The cost is processor time: about 14 % (at most 20 %) for the demo song in
DeSmuME, which is not cycle-accurate; HW-26 measures it on the console.

The microphone uses libnds' driver, which reads the 16-bit codec in DSi mode
and the 12-bit converter otherwise. It runs at half the output rate from the
same clock. Sounds are synthesized at start-up, so there is nothing to license.

## D28 — Kortnen: requests between the announcers (2026-12-26)

Schlagtausch and better cards ("Bessere") are ordinary actions in the match
log, answered with the existing accept/fold. So saves, replays, the CPU and the
fair-play check need no second mechanism. A player asks on their own turn to
announce; asking out of turn would need a pause before every hand. An agreed
request takes back a Schlag that was already named (sources and details:
docs/games/wattn-rules.md).

New cards come from the rest of the committed shuffle, not from new random
numbers. Only their owner gets them, in the encrypted private block, and checks
them when the match is replayed. In Blindwatten a Schlag that was taken back
stays hidden until the hand is over. This needs wireless protocol 4; the log
window shrank from 12 to 9 entries per packet to make room. The final reveal
packet fills its whole body, so house rules must stay in the header.

The Guater over the Weli is stored as a rank (none, 7 … Ass) because houses
differ. Saved matches from before go on without the new requests.

## DSpico artwork

Use Pico Launcher's [custom theme format](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Themes.md)
so existing navigation and loading stay with the launcher. Pillow is only
needed to regenerate the optional theme package. The pinned ndstool
reorders BMP palettes and treats their first color as opaque. Generate
alpha PNGs for ROMs and indexed BMPs for Pico from the same pixel grids.
