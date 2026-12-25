# Architecture

## Layers

```
apps/kortnen/src/nds/main.cpp      DS entry point: wires hardware to App
apps/kortnen/src/host/preview.cpp  Desktop entry point: scripted input → PNG
          │
apps/kortnen/src (kortnen_core)    App, screens, strings, art — platform independent
          │
packages/ui   (stubn::ui)          tokens, InputFrame, FocusList, buttons
packages/gfx  (stubn::gfx)         Color, Canvas, Stubn Sans font, PNG (host)
packages/audio (stubn::audio)      music/effect requests, on/off switches, UI cues
          │
packages/nds  (stubn::nds)         Display (VRAM, DMA), InputReader, MaxmodAudio — DS only
```

Everything above `packages/nds` compiles on the desktop and runs in unit
tests. The DS-specific code is deliberately thin.

## Rendering model

Each screen is a 256×192 16-bit bitmap background (video mode 5, BG3; VRAM
bank A for the top/main engine, bank C for the bottom/sub engine). Apps draw
into RAM back buffers through `stubn::gfx::Canvas`, in the DS hardware pixel
format (`aBBBBBGGGGGRRRRR`), so presenting a frame is a cache flush plus one
DMA copy per screen during vertical blank.

Screens only redraw when their state changes (`kortnen::Redraw`), so idle
frames cost nothing. A full repaint of both screens copies 192 KiB; the DMA
runs ahead of the LCD scan-out, so no tearing is expected (to be confirmed on
hardware, see HARDWARE_TESTS.md).

Why software rendering instead of tiles/sprites? It keeps every pixel under
our control, lets the identical code produce desktop previews and tests, and
is fast enough for card-game UIs. When animation needs (e.g. many moving
cards at 60 fps) exceed it, hardware sprites can be layered on top of the
bitmap background without changing the rest of the stack.

## Input model

`stubn::ui::InputFrame` is a per-frame snapshot: held/pressed/released/
repeated button masks (bit-compatible with libnds `KEY_*`) and touch state
with edge flags. On the DS, `stubn::nds::InputReader` fills it from
`scanKeys()`/`touchRead()`; in tests, `InputTracker` derives it from scripted
states. UI logic never calls libnds.

`FocusList` gives every group of buttons identical touch and D-pad behaviour:
D-pad moves focus, A activates on press; the stylus presses an item and
activates on release over the same item.

## App structure

`kortnen::App` owns a `Context` (language, later settings) and the screens.
Each frame: `update(InputFrame) → Redraw`, then `draw(top, bottom, Redraw)`.
Screens are plain classes; navigation is an enum switch in `App` — enough for
now, to be revisited when the screen count grows.

## Audio

Apps ask `stubn::audio` for effects (`playEffect(id)`) and music
(`playMusic(track, loop)`); the numbers are each app's own `Sfx` and `Music`
enums. The package keeps the music and effects switches and the current
track, and forwards to a `Backend`: `stubn::nds::MaxmodAudio` on the DS
(the app hands it its sound bank and the bank ids per enum value), nothing on
the desktop, and a recorder in tests. Asking again for the track that is
already playing does nothing, so screens can request their music every time
they are entered. One-shot tracks (Raafn's fight tunes) report
`musicFinished()` so the app can start the next.

`FocusList`, `OptionList` and the name keyboard play the shared `Cue::Move`
when the D-pad moves the focus; apps map the cues to their own effects.

Music is authored as code: `tools/audio/songs.py` describes every tune
(chords, melody, patterns) and `make_music.py` writes FastTracker XM modules
to `assets/music/<app>/`, which mmutil packs into the app's sound bank with
the WAV effects from `make_sfx.py`.

## Wattn: engine, match log and the table

```
wattn::Game     rules engine: deterministic from a seed, validates every action
wattn::Match    Game + log of actions (and "next hand"); runs CPU seats on the authority
MatchPort       where the match lives: LocalPort, HostPort, ClientPort
WattnScreen     keeps its own copy of the Game and replays the log at a human pace
```

Because the engine is deterministic, the log *is* the match: any console that
applies the same entries to a Game built from the same seed sees the same
state. The table UI never mutates the match directly; it submits the local
player's action to its port and waits for it to appear in the log. CPU players
receive only a `PlayerView` (own hand, public announcements, played cards).

## Local wireless multiplayer

```
WattnScreen ─ HostPort ─ net::HostSession ─┐            ┌─ net::ClientSession ─ ClientPort ─ WattnScreen
                                           Radio (DSWifi local multiplayer, no router)
```

- **Host = authority.** It owns the `Match`, runs the CPU seats and validates
  every action. Each frame it broadcasts one 96-byte packet (multiplayer CMD
  frame): seat owners, rules, up to 12 log entries starting at the slowest
  client's position and one encrypted *private block* for one guest in turn.
  In the lobby the same space rotates through three pages: names; the host's
  public key and commitments of seats 0–1; commitments of seats 2–3.
- **Clients** answer every CMD frame with a 32-byte REPLY: their token, how
  much of the log they have, at most one pending action tagged with the log
  size it was made against, and a rotating 16-byte chunk (name, public key
  halves, commitment, sealed random bytes). The host ignores stale actions,
  so nothing is applied twice.
- **Fair play (protocol 3, `docs/design/fair-play.md`).** Nobody picks the
  shuffle: every console commits to 16 random bytes (`BLAKE2b(token ‖ bytes)`)
  and the guests reveal theirs to the host, encrypted, only after every
  commitment is on the table; the seed is a hash over all of them. Guests
  never get the seed during the match. Their replica `Match` holds only
  their own cards (sent in the private block, XChaCha20-Poly1305 with an
  X25519 session key) and placeholders for everyone else; other players'
  cards arrive when they are played. The two callers also receive the
  counterpart's exact card in their private block after both calls. The
  client requests its current deal until it has replayed the hand. In Blindwatten the announcements stay
  hidden in the log (`0xFF`) until the hand is over, the trick winner rides
  along with each card, and only the two announcers get the values,
  privately. When the match is over and everyone has the whole log, the host
  reveals all random bytes. Each guest checks them against the commitments,
  replays the whole match with full knowledge (deals, legality of every
  move, every CPU decision via `Match::cpuSeed`, the final score) and shows
  *Ergebnis bestätigt* or *Ergebnis nicht bestätigt*; it reports its verdict
  back so the host shows the same line.
- **Lobby convergence.** A guest commits only once it knows its seat and the
  host's commitment; the host shows a commitment only for the roster epoch
  (a counter of seat changes) it was made for, and starts only when every
  guest's 7-bit digest of the commitments it has seen matches. If a
  commitment changes after a guest has revealed, that guest draws new bytes
  (the host could otherwise steer the seed through an accomplice).
- **Randomness:** the DS has no hardware RNG. `stubn::crypto::Entropy`
  (BLAKE2b pool) is fed with input edges and their frame numbers, raw
  touch-screen readings, the clock and the console token.
- **Loss tolerance** comes for free: every frame repeats the current state, so
  a dropped packet is simply superseded. Tests run full matches with 50 %
  packet loss and check every console ends with an identical log and score.
- **Disconnects:** after 3 s of silence the host gives the seat to a CPU and
  play continues; clients that lose the host return to the menu with a message.
- `Radio` hides the hardware: `NdsRadio` (DSWifi, `WIFI_LOCAL_ONLY`, linked
  against `dswifi9_noip`), `NullRadio` on the desktop and `LoopRadio` (several
  simulated consoles) in tests and previews.

Table modes: the host always sits in seat 0. *Two as partners* gives the
second human seat 2, *two as opponents* seat 1, *four players* fills all
seats; remaining seats are CPUs.

## Build

One CMake project; `NINTENDO_DS` (set by the BlocksDS toolchain file)
decides what gets built. Exceptions and RTTI are disabled for both targets so
host-tested code is guaranteed to compile for the console.
