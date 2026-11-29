# Resident Evil 2 — native PC port

A native PC port of *Resident Evil 2 Dual Shock Version* (PlayStation, USA), built from the
decompilation in `Bio2/` and [PsyZ](https://github.com/khasinski/parasite-eve-psyz), a drop-in
replacement for the PlayStation runtime library (Psy-Q) on top of SDL3. It follows the architecture of
the [Parasite Eve II PC port](https://github.com/khasinski/parasite-eve-ii-pc): the same host layer,
settings menu, preferences file, log and crash reports.

## Status

**Pre-alpha, work in progress.** On macOS (Apple silicon) Leon's disc plays from the title screen through
New Game, the intro movie with sound and into the burning street (backgrounds, 3D models, effects,
music, voices), and the attract demos run; the settings menu, internal resolution and the other
Graphics options work. The game code is 64-bit clean as far as the audits went (see
[PORT_64BIT.md](PORT_64BIT.md)). Linux (GCC) builds and runs; later areas, saves, Claire's disc and
Windows are not verified yet.

## What you need

Your own **USA CUE/BIN image** of *Resident Evil 2 Dual Shock Version*: Leon's disc (SLUS-00748) and/or
Claire's disc (SLUS-00756). Game data is not included: the port reads the disc image at run time and
never writes to it.

## Build

Requires Git, CMake 3.21 or newer and a C11 compiler: Clang or GCC (MSVC is not supported, the
decompiled code uses GNU C extensions).

### macOS and Linux

```sh
git clone https://github.com/khasinski/resident-evil-2-pc.git && cd resident-evil-2-pc
git submodule update --init third_party/psyz
git -C third_party/psyz submodule update --init external/SDL
cmake -S . -B build/pc -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/pc --parallel
./build/pc/resident-evil-2-pc "path/to/Resident Evil 2 - Dual Shock Ver. (USA) (Disc 1).cue"
```

On Linux install SDL's build dependencies first (X11/Wayland, ALSA/PulseAudio, EGL/GL development
packages; the list is in `.github/workflows/pc.yml`).

### Windows

The port builds with Clang in [MSYS2](https://www.msys2.org/). The plain Command Prompt has no
compiler, and Visual Studio's MSVC cannot compile the game code.

1. Install MSYS2 and open the **MSYS2 CLANG64** shell from the Start menu.
2. Install the tools:
   ```sh
   pacman -S --needed git mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja
   ```
3. Build in that shell (paths use forward slashes; `C:\Games` is `/c/Games`):
   ```sh
   git clone https://github.com/khasinski/resident-evil-2-pc.git && cd resident-evil-2-pc
   git submodule update --init third_party/psyz
   git -C third_party/psyz submodule update --init external/SDL
   cmake -S . -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
   cmake --build build/pc --parallel
   ./build/pc/resident-evil-2-pc.exe "/c/Games/RE2/Resident Evil 2 (Disc 1).cue"
   ```

`build/pc/resident-evil-2-pc.exe` is self-contained: it can be copied anywhere and started from
Explorer (it then asks for the disc image). Windows support is new: the CI builds it and runs
`--self-test`, gameplay on Windows has not been verified yet.

### Claire

Claire's disc needs its own executable: configure another build directory with `-DBIO2_DISC=2`
(for example `cmake -S . -B build/claire -DBIO2_DISC=2 ...`). As on the PlayStation, each scenario disc
runs its own build of the game code.

Without a disc argument the game uses the image chosen before, or asks for one with a file chooser.
`BIO2_DISC` can name the image instead of the command line.

## Settings menu

Esc (or both stick buttons on a controller) opens the host menu during play; `--host-menu` opens it
alone. Pages and rows are the same as in the Parasite Eve II port:

- **Graphics**: Picture detail (1x-8x internal resolution), Aspect ratio (Classic 4:3, Square pixels,
  Widescreen 16:9), Dithering, Geometry correction, Fullscreen, Antialiasing, Model filtering, Smooth
  lighting.
- **Controls**: keyboard binding of every PlayStation button.
- **Audio**: master volume.
- **Discs**: Leon's (Disc 1) and Claire's (Disc 2) images.

Widescreen shows the original 4:3 room pictures centred with black side regions (RE2's backgrounds
have nothing beyond their edges). `--widescreen 0|1` overrides the saved choice.

Preferences are kept in `settings.ini` in `~/Library/Application Support/resident-evil/resident-evil-2/`
(macOS), `~/.local/share/resident-evil/resident-evil-2/` (Linux) or `%APPDATA%\resident-evil\resident-evil-2\`
(Windows).

**If it does not start:** errors are shown in a window and written to the log: the terminal, or
`resident-evil-2.log` in the preferences folder when started from Finder or a desktop launcher.
**If it crashes:** `resident-evil-2-crash-<start time>.log` is written to the same folder (the newest ten
are kept; on Windows also a `.dmp` minidump). Attach it to a bug report.

## Development switches

| Variable | Effect |
| --- | --- |
| `BIO2_DISC=<image>` | disc image (instead of the command line) |
| `BIO2_CONFIG_DIR=<dir>` | preferences folder |
| `BIO2_LOG=<file>` | write standard output and error to this file |
| `BIO2_MENU_PAGE=<0-3>` | open the host menu on this page (with `--host-menu`) |
| `BIO2_DUMP_MENU=<file.ppm>` | write the painted host menu as a PPM |
| `BIO2_DEBUG_PORT=<port>` | PsyZ's HTTP debug server on 127.0.0.1 (`/screenshot`, `/vram`, `/input`) |
| `BIO2_TEST_CRASH=segv\|abort\|stack\|fpe\|ill` | crash on purpose, to check the crash report |
| `BIO2_AUTOPAD=<vblank>:<buttons>:<frames>;...` | scripted pad input on port 0 (names: start, cross, up...) |
| `BIO2_PAD_CMD=<file>` | interactive input for tools: the file's `<buttons> <frames>` line is pressed at once (`pc/tools/drive.py`) |
| `BIO2_DUMP_FRAME=<vblank>:<file.ppm>` | write the rendered frame (internal resolution) once |
| `BIO2_WAV_DUMP=<file.wav>` | record the mixed audio output |
| `PSYZ_HEADLESS=1` | no window, PsyZ's software rasterizer (tells renderer bugs from game bugs) |

`pc/tools/drive.py` starts the game, drives it (`press`, `wait`) and saves screenshots and VRAM dumps.
`pc/tools/asan_lldb.sh` runs the AddressSanitizer build (`build/pc-asan`) under lldb.

`--validate-discs` checks the configured images and exits. `--self-test` checks the game address
map and the task threads without a disc or window (CI runs it on every platform).

## How it is built

- The game code (`Bio2/prog`, the same 118 compile recipes as the PS1 `Makefile`) is compiled natively
  for a 64-bit host and linked with PsyZ. It is neither an emulator nor a static recompiler.
- All overlays are linked into the executable; their PS1 load areas are offsets inside `psx_ram`, a
  stand-in for the PS1 main RAM, as in the original link map. Enemy overlays are dispatched by id
  (`pc/src/em_ovl.c`).
- 32-bit address words in game data keep their layout: a small address map gives game memory 32-bit
  addresses (`pc/src/adr32.c`, [PORT_64BIT.md](PORT_64BIT.md)).
- The port layer in `pc/src`: host UI and menu (`host_ui.c`, from the Parasite Eve II port), task
  threads (`threads.c`), LIBDS on PsyZ's LIBCD (`libds.c`), the LIBSND sequencer on PsyZ's SPU
  (`libsnd.c`, `spu_voices.c`), GTE inline macros on PsyZ's GTE
  (`gte_inline.c`, with geometry-correction vertices), disc identification (`disc.c`) and crash
  reports (`crash_report.c`). Memory cards are `bu00/` and `bu10/` in the preferences folder.
