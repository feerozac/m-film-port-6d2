# M-Film Canon's languages

The film OS speaks the 25 languages of Canon's own menu (English plus 24). Settings > Language
picks one. Auto is to follow the camera's menu language; until the numbers Canon gives each
language are confirmed on a camera, Auto shows English and the log says which number it saw.

## How it works

* Every text in the sources is English, marked `T("...")` (shown translated), `N_("...")`
  (a text kept in a table, translated where it is shown) or `TN(n, "one", "many")`
  (`fos_lang.h`). The English is the key.
* Each language is one file on the card, `ML/DATA/LANG/<FILE>.BIN` (`lang/pack/`, made by
  `pack.py`): its translations, and the letters they need that the film OS's own fonts
  (ASCII and a few signs) do not have, drawn in each text size. `fos_lang.c` reads it and
  says what the file looks like.
* Thai marks are placed at pack time (one private-use sign per mark on its letter). Arabic
  letters are turned into the form they take where they stand, in the order read; the camera
  turns each line round as it draws it (`rtl_visual` in `fos_gfx.c`), and draws it untracked.
* A date is written as the language's `D MMM YYYY` says (`D` day, `M` month number,
  `MMM` month name, `YYYY` year): Japanese has `YYYY年M月D日`.

## Change a translation

1. Edit `lang/<code>.txt`: pairs of lines, the English and under it the translation, a blank
   line between pairs. Keep `%d`, `%s`, `%03d` in the same order, ` — ` where the English has
   one (some screens break the line there), and the key names (SET, PLAY, INFO, MENU).
2. `bash getfonts.sh /tmp/fonts` once, then `python3 pack.py /tmp/fonts <code>`.
3. `cd ../../sim && python3 fitcheck.py <code>` (add `--big` for the 1100D's big UI).
4. Commit the `.txt` and the `.BIN` together. `python3 pack.py --check` (no fonts needed)
   says whether every file in `lang/pack` is the one its `.txt` and the sources give.

## Add or change an English text

A new `T("...")` needs a line in every language file, or `pack.py --check` fails.
`python3 extract.py --list` shows every text and the fonts it is drawn in; one whose font
cannot be told from the source needs an `/* i18n: sm */` comment.

## What fitcheck.py checks

It runs the simulator's scenes in English and in the language, and reports a line that,
unlike its English one:

* **cut**: was shortened with an ellipsis;
* **off**: comes within 4 px of leaving its room;
* **overlap**: meets another text on the same line of the same picture;
* **bytes**: did not fit the buffer it was written into (`sim/cutcheck.h`).

`--coverage` lists the texts no scene draws. Width limits worth knowing: a preview line
(`sm`) has 236 px, about 30 Latin letters; the shelf's hint row holds six labels of about
45 letters together; a home-row title (`lg`) has 314 px.

## Translations

All 24 were written by Claude (an AI) from the English and M-Film Sony's translations, and
have not been read by native speakers. Corrections are welcome: change the `.txt` file.
