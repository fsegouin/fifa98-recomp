# FIFA: Road to World Cup 98 native port

A static recompilation of **FIFA: Road to World Cup 98** for the PlayStation
(Europe, SLES-00914) into a native program, built on a fork of
[psxrecomp](https://github.com/fsegouin/psxrecomp) with
[recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui). It builds and
runs natively on Apple Silicon Macs, and the framework also supports Windows
and Linux.

| | |
|---|---|
| Disc | FIFA - Road to World Cup 98 (Europe) (En,Fr,De,Es,Nl,Sv), single data track |
| Players | 2 |
| Publisher | EA Sports, 1997 |

## What it adds

- **Native code.** The main program is recompiled ahead of time; the match
  and front-end overlays are compiled to native code as they load.
- **Widescreen** (the *Widescreen* mod, on by default, 16:9 or Fit to Window).
  Matches render a genuinely wider view: the pitch, lines, players, stands and
  sky fill the frame. Menus, loading screens and videos stay 4:3.
- **Higher resolution and filtering.** Rendering at the display's resolution,
  PGXP vertex precision and perspective-correct textures, filtered 3D textures
  with sharp HUD and menu text, FXAA and mipmaps, all adjustable in the
  launcher's Display and PGXP pages.

## Legal

You need your own copy of the game. Disc images are never committed (`disc/`,
`*.bin` and `*.cue` are ignored). `generated/` holds the game code translated
from your disc, so it is not published either: every checkout generates it
locally. The build runs on the bundled open-source OpenBIOS; no console BIOS
is needed.

## Building

Requirements: CMake, Ninja, pkg-config, Python 3 and a C/C++ compiler (on
macOS: the Xcode command-line tools and `brew install cmake ninja pkg-config`).

```sh
git clone --recurse-submodules https://github.com/fsegouin/fifa98-recomp.git
cd fifa98-recomp
./psxrecomp/tools/ci/build_emitters.sh
python3 psxrecomp/psxrecomp_cli.py generate --config game.toml --project-root . --disc /path/to/your/game.cue
python3 psxrecomp/psxrecomp_cli.py rebuild --config game.toml --project-root . --build-dir build-release --no-pgo
```

`rebuild` also stages the overlay toolchain beside the program so streamed
overlays become native code. Run `build-release/FIFA98` and pick your disc in
the launcher, or skip the launcher with
`build-release/FIFA98 --no-launcher --disc /path/to/your/game.cue`.

## How the widescreen works

FIFA 98 emits the pitch, stands, boards and markings well past its 512-pixel
screen and leaves them to the GPU's clipping, but it decides per object
whether to draw it against the 4:3 view, and draws its backdrop and
scoreboard for the 4:3 frame. Each change below is inert at 4:3, where the
original code runs unchanged.

| What | Where |
|---|---|
| The per-object screen test that decides which players and objects are drawn | `game.toml`, `[widescreen.cull]` |
| The camera view cone in front of that test (players, goals, stand pieces, markings) | `src/mods/fifa98_player_cull.c` |
| The backdrop behind the stands, the haze above the horizon, and detecting when the 3D match is on screen | `src/mods/fifa98_backdrop.c` |
| The scoreboard, anchored to the wide frame's top-left corner | `src/mods/fifa98_scoreboard.c` |
| Aspect choice and which frames present wide | `src/mods/fifa98_widescreen_plugin.c` |

The mod package that exposes the setting is
`mods/preloaded/packages/fifa98.enhancement.widescreen`.

## Symbols and framework pin

Symbols: `symbols.toml`, then `python3 tools/sync_symbols.py` writes
`psx_symbols.h` (see `psxrecomp/docs/SYMBOLS.md`). The `psxrecomp` submodule
tracks the fork's `ws-cull-bgez-high-half` branch; bump it deliberately.
