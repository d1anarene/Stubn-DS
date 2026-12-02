# CLAUDE.md — working on Stubn DS

Guidance for AI assistants (and humans) contributing to this repository.

## Commands

```bash
make test        # configure + build host preset, run ctest (ASan/UBSan, -Werror)
make preview     # render app screens to build/preview/*.png — LOOK at them after UI changes
make ds          # DS ROM with native BlocksDS ($BLOCKSDS must be set)
make ds-docker   # DS ROM inside the pinned Docker toolchain image
```

CMake presets: `host` (build/host) and `ds` (build/ds, BlocksDS toolchain file).

## Ground rules

- **Verify, don't guess.** Check libnds/BlocksDS APIs against the headers in
  `$BLOCKSDS/libs/*/include` or the official docs before using them. Never
  claim a build or feature works without building/testing it.
- **Hardware-independent first.** Game rules, AI, UI state and rendering go in
  platform-independent code that is unit-tested natively. Only
  `packages/nds/` and `apps/*/src/nds/` may include `<nds.h>`.
- **No exceptions, no RTTI** (disabled on both targets). Avoid heap churn in
  per-frame code; the DS has 4 MB RAM and a 67 MHz ARM9 without an FPU or
  hardware divider — avoid `%`/`/` in hot loops and floating point.
- **No speculative abstractions.** Extract shared code into `packages/` when a
  real second use appears. Keep dependencies at zero unless clearly justified
  (record it in DECISIONS.md).
- **Design system.** Use `stubn::ui::tokens` for colors/spacing/sizes; text
  through `stubn::gfx::fonts::stubnSans()`. Touch targets ≥ 24 px. Every
  action must be reachable with buttons *and* touch.
- **Localization.** All user-facing strings go through the app's string table
  in German, Italian, English and South Tyrolean dialect. A test checks every
  string has glyphs in the font and fits its layout.
- **Fair CPU players.** AI code may only read information a human in that seat
  could know (own hand, played cards, announcements).
- **Assets.** Original or properly licensed only. Do not copy assets or code
  from wattn.org or other implementations.

## Workflow

1. Small, focused commits after `make test` (and a DS build when touching DS
   code) pass.
2. Keep `ROADMAP.md` current; record notable choices in `DECISIONS.md`.
3. Anything needing a real console goes into `HARDWARE_TESTS.md`.

## Style

C++20, `.clang-format` (Google-based, 4-space indent, 100 columns).
Namespaces: `stubn::<package>` for packages, app name (e.g. `kortnen`) for apps.
Headers live in `packages/<pkg>/include/stubn/<pkg>/`.
