# Testing

Testing happens at three levels, from fastest to slowest.

## 1. Native unit tests (every change)

```bash
make test
```

Runs every `tests/**/test_*.cpp` as a CTest test, built with AddressSanitizer,
UndefinedBehaviorSanitizer and `-Werror`. These cover rendering primitives,
the font, input/focus handling and app behaviour (navigation, localization,
layout fits). The same tests run on Linux and macOS in CI.

Writing tests: see `tests/support/test.hpp` (`TEST`, `CHECK`, `CHECK_EQ`,
`TEST_MAIN`). App tests drive `kortnen::App` with scripted input through
`stubn::ui::InputTracker` — the same code the console runs.

## 2. Screen previews (every UI change)

```bash
make preview
open build/preview   # macOS
```

`kortnen-preview` feeds scripted button presses and taps into the real app
and writes PNGs showing both screens. Because rendering is pure software into
a 16-bit framebuffer, the previews are pixel-identical to the console output
(apart from LCD color response). CI uploads them as the `screen-previews`
artifact.

## 3. Emulator: melonDS

[melonDS](https://melonds.kuribo64.net) is the most accurate DS emulator and
runs natively on Apple Silicon.

1. Download melonDS for macOS from <https://melonds.kuribo64.net/downloads.php>.
2. *System → Emu settings → DS-mode*: leave "Use external BIOS/firmware files"
   **off**; melonDS' built-in FreeBIOS boots homebrew directly.
3. *File → Open ROM…* → `build/ds/apps/kortnen/kortnen.nds`.
4. The mouse acts as the stylus on the bottom screen. Default keys are
   configurable under *Config → Input and hotkeys*.

Checklist for each release candidate:

- [ ] Boots to the title screen with no garbage on either screen.
- [ ] D-pad moves the brass focus ring; A activates; B goes back.
- [ ] Clicking/tapping buttons activates on release; dragging off cancels.
- [ ] Language button cycles Deutsch → Italiano → English → Südtirolerisch.
- [ ] No tearing or flicker when navigating quickly.

Tutorial checklist (Title → *Watten lernen*):

- [ ] Every lesson message fits its panel; A and a tap both continue.
- [ ] Only the requested move works; other cards/buttons are dimmed.
- [ ] The lesson finishes 5:0 and returns to the title screen.

Local wireless multiplayer (later milestones) can be tested with several
melonDS instances (*System → Multiplayer → Launch new instance*).

## 4. Real hardware

The authoritative test. See [HARDWARE_TESTS.md](../HARDWARE_TESTS.md) for the
current list of checks that need a console.

### DSpico flashcart

1. Format the microSD card as FAT32 and set it up with the DSpico firmware and
   launcher as described by the DSpico project documentation.
2. Copy `kortnen.nds` to the card (e.g. `/stubn/kortnen.nds`).
3. Insert the DSpico into the DS/DSi game card slot and launch the ROM from
   the DSpico menu.

Kortnen DS does not access the SD card yet, so no DLDI patching is needed.
When save files arrive, the ROM will use DLDI (DS mode) or the DSi SD slot,
and this section will document both.

### Reporting results

Record outcomes in `HARDWARE_TESTS.md` with console model, cartridge, ROM
version (shown on the title screen plaque) and date.

## Publishing a release

1. Set the version in `CMakeLists.txt` and give it a section `## <version>` in
   `CHANGELOG.md` (move the entries from "Unreleased" there).
2. Merge, then tag that commit: `git tag v0.9.0 && git push origin v0.9.0`.
   A suffix (`v0.9.0-rc1`) makes it a pre-release of the same version.
3. `.github/workflows/release.yml` runs the tests, builds the four ROMs and
   creates a **draft** release with them, checksums and the changelog section.
   Try the ROMs, then press *Publish* on GitHub.

A tag that does not match the version stops the workflow. Started by hand from
the Actions tab it only rehearses: build and notes, no release.
