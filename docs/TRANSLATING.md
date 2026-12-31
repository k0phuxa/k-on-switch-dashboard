# Adding a language

The menu has English and Russian. The English texts are written in the code, and every other language is one JSON file in `lang/`. You need no Switch, no compiler and no C++.

## Steps

```sh
python3 tools/lang.py new de Deutsch   # creates lang/de.json, every value still in English
# ... translate the values in lang/de.json ...
python3 tools/lang.py check            # must report 0 errors
python3 tools/lang.py todo de          # what is still missing or identical to English
```

Then open a pull request.

An unfinished file is fine: a missing string is shown in English.

## The file

```json
{
 "_language": "Deutsch",
 "_plural": "two",
 "Brightness": "Helligkeit",
 "played ": "gespielt ",
 "Connect##2": "Verbinden"
}
```

- **The key is the English text. Never change it.** Translate only the value.
- `_language` is the name shown in the menu, in the language itself.
- `_plural`: `two` for languages like English or German (1 game, 2 games), `three` for languages like Russian or Ukrainian (1, 2–4, 5+). See below.

## Rules

1. **Keep placeholders.** `%s`, `%d`, `%.1f` and `%%` must stay, in the same order. A translation with different ones is rejected.
2. **Keep spaces at the ends.** `"played "` is followed by a number, so its translation also ends with a space.
3. **`##something` belongs only to the key.** It separates English texts that look the same but need different words elsewhere. Do not copy it into the value. Common ones: `##many` (the form after 5, 6, 7…), `##date` ("5 January", which is genitive in many languages), `##until` ("… until New Year"), `##object` (accusative).
4. **Keep it short.** The text is drawn on tags, buttons and a small LCD screen. Aim for the length of the English text, at most about a third longer.
5. **Tone.** Simple and friendly, like classmates talking. Settings are plain and exact.
6. **Names.** Yui, Mio, Ritsu, Mugi, Azusa, Sawako, Nodoka, Ui, Ton-chan and Giita: use the usual spelling of your language's K-ON! community. Leave HTT, Wi-Fi, Bluetooth and NFC as they are.

### Plurals

Counted words come as separate keys:

| Key | `two` | `three` |
|---|---|---|
| `" game"` | 1 | 1, 21, 31… |
| `" games"` | everything else | 2–4, 22–24… |
| `" games##many"` | not used, repeat the plural | 0, 5–20, 25–30… |

If your language needs other rules, open an issue. They are in `nW()` in `src/boardcore.inc`.

## Seeing it on the console

Put the file on the memory card as `/switch/keion-room/lang/de.json`, then choose it in the synthesizer: *room → Menu language*. A file on the card also overrides a built-in language, so you can fix one line and look at it without building anything.

## Letters

The fonts in `romfs/fonts` cover Latin, Cyrillic and Japanese. Languages with other scripts need a font under an open license (OFL or similar). Please open an issue first.

## Translating with an AI agent

Point it at [AGENTS.md](../AGENTS.md). Read the result yourself before the pull request, above all the girls' lines and the short labels.
