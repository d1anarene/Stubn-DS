# Building Stubn DS

Two targets share one CMake tree:

| Preset | Output | Toolchain |
| --- | --- | --- |
| `host` | unit tests, `kortnen-preview` | your system compiler (Clang/GCC, C++20) |
| `ds` | `build/ds/apps/kortnen/kortnen.nds` | BlocksDS 1.25.0 (ARM GCC 16) |

## macOS (Apple Silicon)

### 1. Host tools

```bash
xcode-select --install
brew install cmake
```

`make test` and `make preview` now work.

### 2a. DS toolchain via Docker (recommended to start)

Install [Docker Desktop](https://docs.docker.com/get-docker/). The official
BlocksDS images are multi-arch (amd64 and arm64), so they run natively on
Apple Silicon.

```bash
make ds-docker
```

This builds `stubn-ds-toolchain:blocksds-1.25.0` from `tools/docker/Dockerfile`
(the official `skylyrac/blocksds:slim-v1.25.0` image plus CMake) on first use,
then compiles the ROM inside it. Your checkout is mounted at `/work`; the
ROM is written to `build/ds-docker/apps/kortnen/kortnen.nds` (a separate build
directory from native builds, because CMake caches absolute paths).

### 2b. Native DS toolchain (faster incremental builds)

BlocksDS supports macOS on AArch64 through the Wonderful toolchain
([official instructions](https://blocksds.skylyrac.net/docs/setup/macos/)):

1. Install the Wonderful toolchain following
   <https://wonderful.asie.pl/wiki/doku.php?id=getting_started>.
2. Enable the BlocksDS repository and install the SDK:

   ```bash
   export PATH=/opt/wonderful/bin:$PATH
   wf-pacman -Syu wf-tools
   wf-config repo enable blocksds
   wf-pacman -Syu
   wf-pacman -S blocksds-toolchain
   ```

3. In every shell where you build (or in `~/.zshrc`):

   ```bash
   source /opt/wonderful/bin/wf-env
   ```

   This sets `BLOCKSDS`, `BLOCKSDSEXT` and `WONDERFUL_TOOLCHAIN`.

4. Build:

   ```bash
   make ds
   ```

Native installs follow the rolling `wf-pacman` version. CI and the Docker image
pin BlocksDS 1.25.0; if a native build behaves differently, compare with
`make ds-docker` first.

## Linux

Same as macOS: install CMake and a C++20 compiler, then either Docker
(`make ds-docker`) or the native BlocksDS packages
(<https://blocksds.skylyrac.net/docs/setup/linux/>).

## How the DS build works

`CMakePresets.json` points the `ds` preset at
`$BLOCKSDS/cmake/BlocksDS.cmake`, the official BlocksDS CMake toolchain. It
compiles ARM9 code for the ARM946E-S (Thumb mode via `NDS_ARCH_THUMB=ON`),
links libnds, and `nds_create_rom()` calls `ndstool` to combine our ARM9 binary
with BlocksDS' default ARM7 binary, the banner icon (`apps/kortnen/icon.png`)
and title strings into a `.nds` file.

## Editor setup

Both presets export `compile_commands.json` into their build directory. For
clangd or VS Code's C/C++ extension, point it at `build/host` while working on
shared code, or `build/ds` while working on DS-only code.

## Assets

- Edit `assets/icons/<app>-icon.txt` (32×32 pixels, ≤ 16 colors) and run
  `make icons`. Commit both the transparent PNG for BlocksDS and the 4-bit
  BMP for Pico Launcher. The first palette entry is transparent.
- Sound effects: synthesized by `python3 tools/audio/make_sfx.py assets/sfx`
  (original sounds, no samples). The build packs `assets/sfx/*.wav` with
  `mmutil` into a Maxmod sound bank (`SFX_<NAME>` ids) and embeds it with `bin2c`.
- Doc screenshots: `make preview`, then
  `python3 tools/png_compress.py build/preview/<file>.png docs/images/<file>.png`.
