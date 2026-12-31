# Building

## What is where

| Folder | What |
|---|---|
| `src/` | the menu. `main.cpp` includes the `*.inc` files. `plat_switch.cpp` is the console side, `plat_mac.cpp` the desktop side |
| `lang/` | translations and the list of keys |
| `romfs/` | free assets: the room model, textures, instrument recordings, fonts |
| `isotool/` | the builder page that takes game assets from an ISO |
| `daemon/` | the background service: a patch for sLaunch 2.6.0 and the built files |
| `blender/` | scripts that made the room model and the panels |
| `tools/` | packing and translation tools |
| `demo/` | the desktop build |

## Game files

The menu needs files from the game that are not here. Run `isotool/test.py` to make them from your ISO:

```sh
python3 -m venv tools/venv && tools/venv/bin/pip install numpy pillow
tools/venv/bin/python isotool/test.py "/path/to/game.iso" /tmp/keion
cp -R /tmp/keion/out/. romfs/
```

This leaves out what needs the compiled codec: the background music, the two concert songs and the stickers. To get everything, use the release page and take the files from `slaunch/keion/room.romfs`. Git ignores all of them.

## Console

You need Docker, `lz4`, and [astcenc](https://github.com/ARM-software/astc-encoder/releases) as `tools/bin/astcenc` (or `ASTCENC=/path`).

```sh
git submodule update --init
python3 tools/lang.py build
sh build-switch.sh
```

The results are `shell/main`, `shell/main.npdm` and `shell/room.romfs`. On the card they go to `/slaunch/bin/sMenu/` and `/slaunch/keion/`.

## Desktop (macOS)

SDL2 and FFmpeg are needed. Games, networks and settings are made up.

```sh
sh demo/build.sh
KEION_LANG=en demo/room
```

`demo/room --run "~2 ] ~1 A ~1 !shot"` presses buttons and saves `shot.ppm`. The keys are described at the top of `src/plat_mac.cpp`.

## Release page

```sh
python3 isotool/build.py
```

`isotool/parts/codec.mjs` is compiled from `song.c`, `crilayla.c` and `stick.cpp` by `parts/build.sh`.

## Background service

`daemon/slaunch-v2.6.0-a4b36b7.patch` applies to commit `a4b36b7` of [sLaunch](https://github.com/etonedemid/slaunch). `build-ams.sh` and `build-d.sh` build it inside a devkitPro container with Atmosphère's libraries. `daemon/bin/` holds the files built this way.
