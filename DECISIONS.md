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
