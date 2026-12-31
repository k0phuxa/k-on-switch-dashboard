# K-ON! Dashboard for Nintendo Switch

A custom HOME menu for a modded Nintendo Switch, styled after the light music club room from **K-ON!**. It replaces the stock HOME screen: your games are cakes on the tea table, the settings live inside a synthesizer, and the girls walk around the room.

![The tea table with games](docs/screenshots/table.jpg)

> **You need your own copy of the PSP game *K-ON! Houkago Live!!*.**
> The characters, voices and music come from that game and are **not** in this repository or in the releases. The builder page takes them from your own ISO, on your own computer.

Unofficial, free, made by a fan. Not connected with Nintendo, Kakifly, Houbunsha, Kyoto Animation, TBS, Pony Canyon or SEGA.

## What it does

| | |
|---|---|
| ![Synthesizer](docs/screenshots/synth.jpg) | **Every setting is in the synthesizer**: brightness, Wi-Fi, Bluetooth, sound, sleep, storage, controllers, profiles, downloads. The keys really play. |
| ![Blackboard](docs/screenshots/board.jpg) | **The blackboard keeps your statistics**: hours per week, a calendar, records. |
| ![Tape deck](docs/screenshots/deck.jpg) | **The boombox plays music** from the memory card. |
| ![Album](docs/screenshots/album.jpg) | **The album** shows your screenshots and videos, sorted by day. |
| ![Whiteboard](docs/screenshots/whiteboard.jpg) | **The whiteboard** has the club's plan for today, countdowns, your notes and a page to draw on. |
| ![Stage](docs/screenshots/stage.jpg) | **The instruments play**: guitar with a chord chooser, bass, drums, and a small rhythm concert with two songs. |
| ![Sofa corner](docs/screenshots/corner.jpg) | **The girls live their own life**: they walk, chat, drink tea and feed the turtle. |

All screenshots are from a real console.

- Pressing HOME in a game brings back the same picture of the room in about a second.
- Day, sunset and evening follow the clock. There are seasonal things, a photo booth, and references to the episodes.
- English and Russian, switched in the synthesizer: *room → Menu language*. [Adding a language](docs/TRANSLATING.md) takes one text file.

## Before you install

Please read this part.

- The console must already run [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere). This project does not mod a console and does not help to run pirated games.
- It has been tested on **one** console: a Switch Lite with firmware 22.5.0 and Atmosphère 1.11.2. Other models and versions may or may not work.
- Only files on the memory card change. The console's own storage is not touched, and deleting one folder brings the stock menu back.
- Custom firmware can get a console banned from Nintendo's online services. That risk is yours.
- Keep a copy of your memory card. There is no warranty of any kind.

## Install

1. Download the zip from [Releases](../../releases) and unpack it.
2. Open **Build the menu.html** in a recent Chrome, Edge or Firefox.
3. Drop your ISO of *K-ON! Houkago Live!!* (the ordinary Japanese version) on the page and wait a few minutes. It works offline and sends nothing anywhere.
4. Download the finished `keion-menu-sd.zip`.
5. Turn the console off and connect its memory card to the computer.
6. If the card has the folder `atmosphere/contents/0100000000001000`, move it to the computer. It is an old theme or another menu.
7. Unpack `keion-menu-sd.zip` into the root of the card and agree to **merge** folders. On a Mac, do not choose "Replace": it deletes everything else in the folder.
8. Turn the console on as usual.

Do not share the finished `keion-menu-sd.zip`: it contains parts of the game.

## Remove

On the console, walk to the door and choose **Bring back the stock menu**.

Or turn the console off and delete this folder from the card:

```
atmosphere/contents/0100000000001000
```

That is enough in any situation, even with a black screen. To leave no traces, also delete `slaunch` (unless you use sLaunch itself) and `switch/keion-room`.

**Before you update the firmware or Atmosphère**, bring the stock menu back first.

## Controls

| Button | Action |
|---|---|
| D-pad or stick | choose a game |
| A | start |
| B | return to the open game |
| L and R | walk around the room |
| X | another shelf: all, recent, favorites |
| Y | add to favorites |
| + | game menu |
| ZR | photo booth |
| HOME | from a game to the room; in the room, back to the table |

Touch works everywhere. Try dragging things, or picking up a girl and carrying her to another place.

## If something goes wrong

**The menu does not appear.** Wait half a minute. Then hold the power button for 12 seconds and turn the console on again. After three failed starts in a row the menu steps aside for the stock one. If it does not, delete the folder above.

**The page says it is another version of the game.** A complete Japanese `.iso` is needed. Convert `.cso` to `.iso` first. Translated versions have not been tested.

**Something crashed on the console.** Open an issue and say what you pressed. Log files are in `slaunch/daemon.log`, `slaunch/daemon.trace.prev`, `switch/keion-room/log.txt` and `switch/keion-room/trace.txt`. They can contain game names, your profile name and the console's local address, so look through them before you attach them.

## Building from source

See [docs/BUILDING.md](docs/BUILDING.md).

## Licenses

The code is under [GPL-3.0](LICENSE), because the menu's background service is a modified [sLaunch](https://github.com/etonedemid/slaunch). Pictures, sounds and fonts have their own licenses, listed in [CREDITS.md](CREDITS.md).

*K-ON!* and *K-ON! Houkago Live!!* belong to their owners. If you are one of them and want something removed, open an issue and it will be taken down.
