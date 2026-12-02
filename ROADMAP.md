# Roadmap

Status legend: ✅ done · 🔄 in progress · ⏳ next · 💤 later.
Milestones are internal checkpoints; work continues across them.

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

## M2 — Watten rules engine 🔄

- ⏳ Research South Tyrolean Watten rules; write `docs/games/wattn-rules.md`
- ⏳ Card model: German-suited 33-card deck incl. Weli
- ⏳ Rules: deal, announce Schlag/Trumpf, trick-taking with Rechter/Linker (as researched),
  Kritische if applicable, scoring, Bieten/Gehen (raising), game to target points
- ⏳ Deterministic RNG (seeded) for tests and replays
- ⏳ Exhaustive native tests incl. full simulated games

## M3 — CPU players 💤
- Information-set-safe player view (only what a human in that seat knows)
- Rule-based heuristic CPU (announcing, playing, raising/folding)
- Simulation harness: CPU vs CPU tournaments to tune difficulty

## M4 — Singleplayer Wattn 💤
- Card rendering package (original German-suited card art)
- Table layout: hand on touchscreen, trick and score on top screen
- Game setup (seat configuration human/CPU), round flow, score sheet
- Animations (deal, play, collect), sound effects (Maxmod)
- Settings + save data (language, stats)

## M5 — Local wireless multiplayer 💤
- DSWifi local (ad-hoc/NiFi-style) networking, host/join lobby
- Deterministic lockstep protocol over the rules engine, tested natively
- All four seat configurations from the vision
- melonDS multi-instance tests; hardware tests on 2× DSi

## M6 — Polish and more games 💤
- Animation, sound, accessibility passes
- Further traditional games (e.g. Perlaggen, Bieten, Jass variants)
- Extract shared packages (cards, l10n, storage, net, audio) as needed

## Known limitations / blockers

- No emulator in the development container: on-device/emulator behaviour is
  verified via desktop previews; melonDS and hardware checks are listed in
  HARDWARE_TESTS.md.
