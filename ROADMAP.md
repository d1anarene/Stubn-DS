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
- ⏳ Card animations (deal, play, collect trick)
- ⏳ Sound effects (Maxmod)
- ⏳ Settings + save data (language, house rules, statistics)
- ⏳ Seat configuration screen and difficulty levels
- ⏳ Help screen explaining the card ranking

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
