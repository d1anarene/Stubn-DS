# Stubn DS

Open-source Nintendo DS homebrew games with a shared, South Tyrolean visual
identity — built in a C++ monorepo on [BlocksDS](https://blocksds.skylyrac.net).

*Stubn* is South Tyrolean dialect for *Stube*: the wood-panelled parlour where
people play cards. The Alpenglow menus bring a Dolomite sunset into that room with Zirbe (stone pine)
panelling, cream plaster, green card-table felt, Tyrolean red and brass.

| App | Status |
| --- | --- |
| **Kortnen DS** — traditional card games. First game: **Wattn** (South Tyrolean Watten) | Wattn with CPU players, an interactive lesson (*Watten lernen*), beginner help, and up to four consoles over local wireless |
| **Raafn DS** — South Tyrol's legends brawl (2D fighting game, [concept](docs/games/raafn.md)) | Eleven South Tyrolean legends, from Ötzi and König Laurin to the Krampus, the Schlernhexe and the Tatzelwurm: two specials each, an ultimate that charges while you fight, combos, a timed duel against the CPU and a training room |
| **Stubn Code** — write and run small programs ([guide](docs/apps/stubn-code.md), [language](docs/apps/zirbl.md)) | A code editor with its own tiny language (Zirbl): type on the touchscreen, press START, print, draw and read the buttons; built-in help with examples in four languages |
| **Stubn Home** — the DS as a remote for your home ([guide](docs/apps/stubn-home.md)) | Switch and dim lights, run scenes and read sensors through Home Assistant or straight on Shelly relays, over Wi-Fi; a connection check that says what is wrong (first version, not yet tried on hardware) |
| **Stubn Studio** — beats, sampling and vocals ([guide](docs/apps/stubn-studio.md)) | Step sequencer with built-in sounds, eight patterns chained into songs, a microphone sampler and a vocal track streamed from the SD card (first version, not yet tried on hardware) |

Both games have an original chiptune soundtrack (menu and game tunes, made
with the tools in `tools/audio`), interface sounds, and separate volumes for
music and effects.

<p>
<img src="docs/images/kortnen-title.png" width="256" alt="Kortnen DS title screen">
<img src="docs/images/wattn-play.png" width="256" alt="Choosing a card in Wattn">
<img src="docs/images/wattn-trick.png" width="256" alt="A finished trick">
<img src="docs/images/multiplayer-lobby.png" width="256" alt="Wireless lobby">
<img src="docs/images/tutorial-ranking.png" width="256" alt="Watten lernen: the lesson explains each step">
<img src="docs/images/wattn-help.png" width="256" alt="Beginner help: tips with reasons">
<img src="docs/images/raafn-duel.png" width="256" alt="Raafn DS: Ötzi faces König Laurin on the Rosengarten">
<img src="docs/images/raafn-select.png" width="256" alt="Raafn DS: character select with all eleven legends">
<img src="docs/images/raafn-blizzard.png" width="256" alt="Raafn DS: Ötzi's ultimate freezes the opponent">
<img src="docs/images/code-editor.png" width="256" alt="Stubn Code: the editor with the code keyboard">
<img src="docs/images/code-help.png" width="256" alt="Stubn Code: built-in help with an example to try">
<img src="docs/images/code-run-mountains.png" width="256" alt="Stubn Code: a program drew mountains">
<img src="docs/images/home-devices.png" width="256" alt="Stubn Home: device tiles and the chosen light">
<img src="docs/images/home-wifi-dsi.png" width="256" alt="Stubn Home: the connection screen explains a WPA2 network on a DS">
<img src="docs/images/studio-beat.png" width="256" alt="Stubn Studio: the step sequencer with the bass track">
<img src="docs/images/studio-song.png" width="256" alt="Stubn Studio: arranging patterns into a song">
<img src="docs/images/settings.png" width="256" alt="House rules">
</p>

Targets the original Nintendo DS, DS Lite and DSi (DS mode). Every screen works
with both the touchscreen and the buttons.

## Quick start

```bash
make test          # native unit tests (needs CMake + a C++20 compiler)
make preview       # render screens to build/preview/*.png
make ds-docker     # build the ROM in the pinned BlocksDS Docker image
```

The ROMs land in `build/ds-docker/apps/{kortnen,raafn,code,home,studio}/*.nds` (or `build/ds/…` with a native toolchain via `make ds`); `make dist` copies them to `dist/`. Open it in
[melonDS](https://melonds.kuribo64.net) or copy it to your flashcart.

Full setup (macOS on Apple Silicon, native or Docker): [docs/build.md](docs/build.md).
Testing in emulators and on real consoles: [docs/testing.md](docs/testing.md).

## Wattn announcements

Choose a hand card with the D-pad and confirm with A, or tap it twice.
Vorhand chooses the rank and the dealer chooses the suit. Each caller briefly
sees the other card before the first trick. All five cards stay in hand.
Use the same Kortnen build on all consoles for wireless play (protocol 3).

<img src="docs/images/wattn-schlag.png" width="256" alt="Choosing Schlag from the hand">
<img src="docs/images/wattn-reveal.png" width="256" alt="Dealer's trump card shown to Vorhand">
<img src="docs/images/wattn-hand-result.png" width="256" alt="Opponents on the left, local team on the right">

## DSpico

[Alpenglow](docs/images/alpenglow.png) is a custom theme for
[Pico Launcher](https://github.com/LNH-team/pico-launcher). Run `make pico`
with Pillow 10.1 or later and extract `dist/Alpenglow.zip` at the root of
an already configured microSD card. Merge the `_pico` folders. Select
**Alpenglow** in launcher settings or set the existing `theme` key to
`"alpenglow"` in `/_pico/settings.json`. The preview shows sample labels
and grid placement. Pico Launcher supplies controls and live banner text.

The optional `_pico/icons/user` files also update older ROMs named
`kortnen.nds`, `raafn.nds`, `code.nds` and `home.nds`. Back up any existing
overrides with those names first. New builds include the icons directly.
The launcher's coverflow view (large pictures side by side) does not use ROM
icons. It reads the package's `_pico/covers/user` files, matched by ROM filename.

In Kortnen DS, choose **Look & sound → Card back → Raiffeisen** for a
green-and-white South Tyrolean back with either deck.

## Repository layout

```
apps/        Independently buildable DS applications (apps/kortnen, apps/raafn, apps/code, apps/home, apps/studio)
packages/    Shared C++ libraries
  gfx/         Colors, software canvas, pixel font, PNG export (host+DS)
  ui/          Design tokens, input model, buttons, focus navigation (host+DS)
  nds/         Nintendo DS platform layer: display and input via libnds (DS only)
assets/      Source artwork (icons, fonts) shared across apps
tools/       Docker toolchain image, asset generators
tests/       Native unit tests, one directory per package/app
docs/        Architecture, build, testing, design and game rules
```

Wattn's rules engine and CPU players live in `apps/kortnen/src/wattn/`;
card model and seeded RNG in `apps/kortnen/src/cards/`. They will move to
`packages/` once a second game needs them.

Game and UI logic is platform independent and fully testable on the desktop;
only `packages/nds` and each app's `src/nds/` touch the hardware. See
[docs/architecture.md](docs/architecture.md).

## Project documents

- [ROADMAP.md](ROADMAP.md) — what is done, in progress and next
- [DECISIONS.md](DECISIONS.md) — architectural decision log
- [HARDWARE_TESTS.md](HARDWARE_TESTS.md) — checks that need a real console
- [CLAUDE.md](CLAUDE.md) — conventions for AI-assisted development
- [docs/design/visual-identity.md](docs/design/visual-identity.md) — design system
- [docs/games/wattn-rules.md](docs/games/wattn-rules.md) — Watten rules as implemented, with sources

## Legal

Code is MIT licensed (see [LICENSE](LICENSE)). The project uses original
designs. Ötzi's fighter sheet was made with OpenAI image generation and
processed for the Nintendo DS. See the
[OpenAI Terms of Use](https://openai.com/policies/row-terms-of-use/).
Stubn DS is unaffiliated with Nintendo. Wattn uses public sources for rules
research and original assets and code.
