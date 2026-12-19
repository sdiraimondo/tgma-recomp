# TGM Ace (Xbox 360) on Linux

An unofficial port of **Tetris the Grand Master Ace** (Xbox 360, Title ID `434107D2`) to native Linux,
using the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) v0.10.0 (static PowerPC→C++
recompilation + Xbox 360 GPU emulation via Vulkan).

> [!IMPORTANT]
> **This repository contains no game code or assets.** You need your own legally obtained copy of the
> Xbox 360 game (`default.xex` + data). Everything derived from it (the recompiled C++, the
> configuration, the executable) is produced locally and must **never** be committed, uploaded or
> shared here.

Status: **version 1.1**. Tested on Linux with an Intel HD 520 GPU (llvmpipe / Vulkan) and X11.
A full play session (title screen → device selection → main menu → in-game Tetris) was validated
with no crash over several minutes.

## Status

| Milestone | Goal | Status |
|---|---|---|
| 1 | The whole executable is recompiled and boots to the title screen | ✅ Done |
| 2 | Stable play: no crash in a multi-minute session | ✅ Done (validated by a user session) |
| 3 | English translation of all in-game text (config-driven) | ✅ Done (v1.1) |
| 4 | Keyboard controls tuned for TGM Ace | ✅ Done |
| 5 | Desktop integration: launcher, saved configuration | ✅ Done |
| 6 | Release: no game file in the repository, reproducible build | ✅ Repository clean; release archives contain no game file |

The release archives contain the recompiled game code (translated from the game's PowerPC code) but
not the game's data. See [Legal](#legal).

### What works

- Title screen, device-selection dialog, main menu, game-mode selection, options.
- In-game Tetris gameplay (falling pieces, lock, time/total timers).
- Saved settings and save data under `~/.local/share/tgma/<XUID>/434107D2/`.
- English translation of the menus and UI (308 strings), switchable with `config.ini`
  (`language = eng` or `language = jap`; defaults to Japanese when no config is found).

### Known limits

- Rendering goes through the SDK's Xbox 360 GPU emulation (Xenos → Vulkan). On an Intel HD 520
  (or llvmpipe) the frame rate is modest (~10–15 fps under llvmpipe); use a real GPU for smooth
  play.
- An audio device must be reachable (PipeWire/PulseAudio via `/run/user/$UID` sockets); without it
  the game spams guest `read 0x14` and never renders.
- SDL focus: under a bare X server without a window manager, keyboard input can be ignored. Run a
  WM (e.g. `metacity`) before the game when testing under Xvfb.
- Some guest code is still stubbed (import stubs discovered by scanning the guest image data
  sections; see `config/functions.toml`).

## Controls

Keyboard (default bindings, set in `TgmaApp::OnPreSetup`, see also `config/controls.toml`):

| Action | Key |
|---|---|
| Start / confirm | Return |
| Back / cancel | Escape |
| A button (confirm, rotate) | Space |
| B button (cancel) | Backspace |
| X / Y | X / C |
| LB / RB | Q / W |
| LT / RT | A / S |
| Left stick (move / rotate) | Arrow keys |
| Right stick | I / K / J / L |
| D-pad | Shift + Arrow keys |

## Quick start (release archive)

1. Download `tgma-<version>-linux-amd64.tar.gz` from the
   [Releases](https://github.com/sdiraimondo/tgma-rexglue/releases) page and extract it.
2. Run `./run_keyboard.sh`. On the first run, point it at the folder that contains
   `default.xex` (your copy of the game), or set `GAME_ROOT`.

The archive needs an x86-64 CPU and a Vulkan-capable driver (or llvmpipe for software rendering).

## Building from source

Requirements: `git`, `cmake` (3.25 or newer), `ninja`, `clang`/`clang++`, `pkg-config`, and the
SDL3 development packages.

The SDK is **not vendored** here. Clone it next to this project:

```sh
git clone https://github.com/stephane/tgma-rexglue.git tgma
cd tgma

git clone https://github.com/rexglue/rexglue-sdk.git rexglue-sdk
```

Apply the local SDK patches kept in `patches/` (FPSCR init on host threads, `xeXamEnumerate`
error code, Wayland/XCB includes, `__cpp_concepts` for clang 18), then configure and build:

```sh
export LD_LIBRARY_PATH=/home/stephane/local/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH
export CMAKE_ROOT=/home/stephane/local/usr/share/cmake
export PKG_CONFIG_PATH=/tmp/opencode/devprefix/usr/lib/x86_64-linux-gnu/pkgconfig:/tmp/opencode/devprefix/usr/share/pkgconfig
export REXGLUE_DEV_PREFIX=/tmp/opencode/devprefix

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_C_FLAGS="-march=x86-64-v2" -DCMAKE_CXX_FLAGS="-march=x86-64-v2" \
  -DREXSDK_DIR=/tmp/opencode/rexglue-sdk \
  -DCMAKE_PREFIX_PATH="/tmp/opencode/devprefix;/tmp/opencode/vulkan-sdk"
cmake --build build --parallel
```

The code generator writes `generated/default/` from your copy of the game; that directory is never
committed.

Point the build at your game copy and run:

```sh
export GAME_ROOT=/path/to/your/TGM_Ace   # folder that contains default.xex
./run_keyboard.sh --vulkan_device 0      # 0 = Intel HD 520, 1 = llvmpipe
```

Or pass the folder explicitly: `./run_keyboard.sh --game_data_root /path/to/game`.

## Translation (v1.1)

The English translation of `Sakimotor/tgma_eng` is integrated directly into the project
(approach 2: no delta-patch applied to the XEX). It is driven by `config.ini`:

- `language = eng` : English menus and UI (default in the release archive's `config.ini`).
- `language = jap` : original Japanese (v1.0.0 behaviour; default when no config is found).

Search order for `config.ini`: `$TGMA_CONFIG`, then `./config.ini`,
`<exe_dir>/config.ini`, `<exe_dir>/../config.ini`.

The patch runs in `TgmaApp::OnPostLoadXexImage()`, right after `LoadXexImage()` and before the
guest module launches: 294 strings are replaced in place (the slot size is respected; `開始` was
shortened to `Start` because it has a direct code reference), and 14 overflowing strings are
relocated via `SystemHeapAlloc()` with their 15 pointer cells rewritten in big-endian.

All English strings are stored as Shift-JIS byte tables in
`src/tgma_translation_data.{h,cpp}` (generated, committed). No Japanese string is committed.

## Repository layout

- `src/`: the host application (`main.cpp`, `tgma_app.h`, `tgma_translation.*`,
  `tgma_translation_data.*`).
- `config/`: `controls.toml` (keyboard bindings), `functions.toml` (code-generator import
  targets discovered by scanning the guest image).
- `patches/`: local SDK fixes (`git format-patch`) to build the SDK without sudo and to run the
  game (FPSCR, XamEnumerate, Wayland/XCB, `__cpp_concepts`).
- `run.sh`, `run_mnk.sh`, `run_keyboard.sh`: launchers.
- `make_release.sh`: builds the standalone release archive (no game data inside).
- `generated/`, `build/`: recompilés depuis le jeu et artefacts de build — jamais commités.

## Legal

- Tetris the Grand Master Ace is a trademark of its publishers (Arika / Arika Corp., published
  by Microsoft Game Studios for Xbox 360). This project is **not affiliated with, endorsed by or
  sponsored by Arika or Microsoft.**
- The repository contains only original code, configuration values (addresses and import
  targets) and third-party code under its own license. It contains **no** copyrighted game code,
  assets, or keys.
- The release archives contain the **recompiled game code** (a translation of the game's
  PowerPC code), but not the game's data. Using and distributing them is your responsibility,
  under the copyright law of your country.
- Do not open issues or pull requests containing game files, or links to download the game.
- Please support the official release: buy the game.

## Credits

- [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) (BSD-3-Clause) by Tom Clay and
  contributors: the recompiler, the runtime and the Xbox 360 GPU emulation.
- [Xenia Canary](https://github.com/xenia-canary/xenia-canary) (BSD-3-Clause), the reference for
  many Xbox 360 kernel and GPU behaviours used by the SDK.
- [Sakimotor/tgma_eng](https://github.com/Sakimotor/tgma_eng): the English translation patch
  whose strings were ported into this project (no Japanese text is committed here).

See `rexglue-sdk/LICENSE` (after the SDK is cloned) for the SDK's own notices.

## License

The project's own code and documentation are under the BSD 3-Clause License. See [LICENSE](LICENSE).

The ReXGlue SDK is a separate project with its own license (BSD-3-Clause). The game is not part
of this repository and is not covered by this license.
