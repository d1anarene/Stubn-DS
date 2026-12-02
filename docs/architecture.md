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
          │
packages/nds  (stubn::nds)         Display (VRAM, DMA), InputReader (libnds) — DS only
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
  frame): seat owners, match setup (seed, rules) and up to 20 log entries
  starting at the slowest client's position. In the lobby, where there is no
  log yet, the same space carries the players' names.
- **Clients** answer every CMD frame with a 32-byte REPLY: their token, name, how
  much of the log they have, and at most one pending action tagged with the
  log size it was made against. The host ignores stale actions, so nothing is
  applied twice.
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
