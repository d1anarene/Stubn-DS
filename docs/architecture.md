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

## Build

One CMake project; `NINTENDO_DS` (set by the BlocksDS toolchain file)
decides what gets built. Exceptions and RTTI are disabled for both targets so
host-tested code is guaranteed to compile for the console.
