# Notes for AI agents

This is a HOME menu for a modded Nintendo Switch: C++17 and OpenGL ES 2 with libnx, plus a browser page that takes game assets from the user's own PSP ISO.

## Translating (the most common task)

Read [docs/TRANSLATING.md](docs/TRANSLATING.md), then:

1. `python3 tools/lang.py new <code> <Name>`, or for an existing language `python3 tools/lang.py todo <code>`.
2. Edit only the **values** in `lang/<code>.json`. Never edit keys, `lang/keys.json` or `src/`.
3. Look a string up in `src/` when its meaning is unclear: `grep -rn "the text" src`. The girls' lines are in `src/talk.inc`, where the speaker is given next to the line. `src/sysui.inc` holds the system pages.
4. `python3 tools/lang.py check` must print `0 errors`.
5. In the pull request, list the strings you were unsure about.

Work through the file in parts of 100 to 200 strings and check after each part. Keep the values short: they are drawn in small places.

## Changing the code

- New visible text goes into `tr("English text")`. Strings in static tables that `text()` draws whole are translated by `text()` itself, but they must be added to `lang/keys.json` by hand. Then run `python3 tools/lang.py sync`.
- If one English text needs two translations, add a tag to the key: `"Connect##2"`. The tag is never shown.
- Whatever is visible on the screen must be saved in a `*Ser(Ser&)` function. Otherwise the picture jumps when the user returns from a game.
- Never wait for the memory card or a console service on the main thread.
- One frame has 16 ms, and the menu uses about 4 ms of processor time. Keep it that way.

## Never commit

- Anything made from the game: every path in `isotool/game.txt`. `.gitignore` covers these, so do not use `git add -f`.
- ISO files, console firmware files, keys, logs from a console.
