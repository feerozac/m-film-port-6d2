# Third-party software

- **Magic Lantern** (GPL-2.0): the camera side builds on it. https://magiclantern.fm
- **The colour tables of 53 film stocks** are adapted from film emulation tables by **Pat David**
  (https://patdavid.net), shared under **CC BY-SA 4.0**.
  See [The film colour tables](#the-film-colour-tables-cc-by-sa-40) below: they are not under GPL-2.0.
- **The colour tables of 20 film stocks** are derived from **spektrafilm** by **Andrea Volpato**
  (https://github.com/andreavolpato/spektrafilm), whose film profiles are shared under **CC BY-SA 4.0**.
  See [The tables from spektrafilm](#the-tables-from-spektrafilm-cc-by-sa-40) below: they are not under GPL-2.0.
- **Film-Luts** by Yahia Angelo (MIT License, below): the export of G'MIC's built-in film tables that the
  build downloads those tables from, https://github.com/YahiaAngelo/Film-Luts, at one commit:
  `af957b631a304e6be94778b96cb3395de3438e9f` (`COMMIT` in `ml-dev/films/filmluts.py`; each table it takes is
  checked against its SHA-256 in `ml-dev/films/filmluts.sha256`). Its `.cube` files are *not* in this
  repository: the camera build (`ml-dev/films/getluts.py`) and Darkrooms download them.
- **mlinstall** by petabyt (GPL-2.0), https://github.com/petabyt/mlinstall, release 1.1.2: only in the 1300D's
  zip, in the folder `mlinstall-for-your-computer`, unchanged, with its licence and its source at that release
  (with the libraries it is built from). Magic Lantern makes no `ML-SETUP.FIR` for the 1300D, so the camera is set
  up from a computer with it. `ml-dev/tools/mlinstall.sh` puts it there, each program checked against its SHA-256.
- **Barlow** font family (SIL Open Font License 1.1): `ml-dev/filmos/fonts/OFL.txt`.
- **The languages' letters** in `ml-dev/filmos/lang/pack/*.BIN` (the zips' `ML/DATA/LANG`) are drawn, as small pictures of
  each letter the texts use, from Barlow and from **Sofia Sans** and **Sofia Sans Condensed** by the Sofia Sans Project
  Authors (Greek, Cyrillic), **Prompt** by Cadson Demak (Thai), **Noto Sans Arabic** by the Noto Project Authors and
  **Noto Sans JP, SC, TC and KR** by Adobe (Japanese, Chinese, Korean), all under the SIL Open Font License 1.1:
  `ml-dev/filmos/lang/fonts/OFL-*.txt`. The fonts themselves are not in this repository or its zips;
  `ml-dev/filmos/tools/i18n/getfonts.sh` fetches them from Google Fonts for `pack.py`, which makes those files.
- **Noto Sans Thai** by the Noto Project Authors (SIL Open Font License 1.1), its Thai subset only, for mfilm.app's Thai text:
  `site/assets/fonts/noto-sans-thai-thai.woff2`, from Google Fonts; its licence: `site/assets/fonts/OFL-NotoSansThai.txt`.
- **The canister labels** in `ml-dev/filmos/cans/FOSCANS.BIN` are drawn from the canister art of M-Film for Sony
  (HNGSeries/mfilm-sony-film-simulation, `art/canisters`, at commit `ef504855e87a441f942663a215089490313a335f`;
  same project, same owner). Its drawing scripts (GPL-3.0) and fonts (Barlow and Liberation, SIL Open Font
  License 1.1) were run once on a computer by `ml-dev/filmos/tools/gencans.py`, and only the labels it made, in
  the camera's own colours, are in this repository and its zips: no code or font of it is. HNGSeries made that art
  and releases these labels under this repository's GPL-2.0 as well. See `ml-dev/filmos/cans/README.md`.
- **The Fuji X Weekly recipes** in `ml-dev/films/fujirecipes.py` are the published settings of five film simulation
  recipes from [Fuji X Weekly](https://fujixweekly.com/) by Ritchie Roesch, Pacific Blues after Lucy Laucht's pictures and
  Reggie's Portra by Reggie Ballesteros, translated by M-Film into its own film model:
  [Kodachrome 64](https://fujixweekly.com/2020/05/27/my-fujifilm-x100v-kodachrome-64-film-simulation-recipe/),
  [Pacific Blues](https://fujixweekly.com/2022/08/04/fujifilm-x-e4-x-trans-iv-film-simulation-recipe-pacific-blues/),
  [Vintage Kodachrome](https://fujixweekly.com/2017/10/21/my-fujifilm-x100f-vintage-kodachrome-film-simulation-recipe/),
  [Reggie's Portra](https://fujixweekly.com/2022/06/11/fujifilm-x-trans-iv-film-simulation-recipe-reggies-portra/) and
  [Fujicolor Superia 800](https://fujixweekly.com/2020/07/27/fujifilm-x100v-film-simulation-recipe-fujicolor-superia-800/).
  No picture, text or logo of the site's is here, and their canister labels are M-Film's own drawings. Not affiliated with
  or endorsed by Fuji X Weekly.
- Film names and box art are descriptive and made for this project; they are not affiliated with or endorsed
  by Kodak, Fujifilm, CineStill, Ilford, Agfa or others. Those names, and the looks of their boxes, are
  trademarks of their owners, used only to say which film a stock imitates. "Canon" and "EOS M" are trademarks of Canon Inc.;
  this project is not affiliated with Canon. Canon firmware is not included.

## The film colour tables (CC BY-SA 4.0)

**What they are.** For 53 of the 59 film stocks listed in `ml-dev/films/filmluts.py`, the colour comes from a film
emulation table that G'MIC credits to Pat David, who published them in 2013
(https://patdavid.net/2013/08/film-emulation-presets-in-gmic-gimp/). His site states: "Unless otherwise noted,
this work by Pat David is licensed under a Creative Commons Attribution-ShareAlike 4.0 International License",
which he explains as "you are free to share and adapt my works in any way you'd like (even commercially),
provided you give me credit and that any changes you make to my works will be licensed under the same
conditions", and asks: "Please attribute me as: 'Pat David' with a link to this site, https://patdavid.net"
(https://patdavid.net/about/). (The other six of them, Portra 160 and 800, Pro 400H, Velvia 100, Provia 100F and
Kodachrome 64, take their colour from spektrafilm instead: see below.) The same tables are in the RawTherapee Film Simulation Collection, which its
README gives as CC BY-SA 4.0 and which credits Pat David, Pavlov Dmitry and Michael Ezra without saying who
made which table.

**How they reach M-Film, and what was changed.** G'MIC has the tables built in, compressed. Film-Luts is an
export of G'MIC's tables as `.cube` files, 13 points a side. M-Film's build resamples each one to 33 points a
side over Cineon code and gives its input the tone curve of a finished photo (`ml-dev/films/lut.py`,
`ml-dev/filmos/tools/genfilms.py`, `ml-dev/filmos/tools/gentables.py`).

**Which files.** The tables made that way: `ML/DARKROOM/LOOKnn.LUT` on the card for those 53 film stocks, and the
same files in `mfilm-<version>-tables.zip`. `TABLES.txt` in that zip lists every table and marks these ones `lut`. The
tables it marks `spektrafilm` are the next section's. The other tables there are mixed from M-Film's own film model
and are part of M-Film.

**Their licence.** Those table files are licensed under the Creative Commons Attribution-ShareAlike 4.0
International licence, https://creativecommons.org/licenses/by-sa/4.0/, and not under GPL-2.0. They are data
the program reads, kept apart from it, and they are not encrypted or locked. You may copy, share and change
them, for any purpose, if you credit Pat David as above, link the licence, say what you changed, and share
your version under the same licence. Credit: "Pat David", https://patdavid.net.

**What they are not.** Pat David describes these tables as his approximations, made by eye from examples
online, of "a very popular set of film emulation presets that are available commercially", and has said that
some "were likely also reverse-generated from other color curve packages". They are looks, not measurements
of the films they are named after. A Creative Commons licence passes on only the rights its licensor has.

The pictures developed with these tables (`ML/SAMPLES` on the card, `docs/films` and `docs/samples` here) are
M-Film's own prints of M-Film's own photo, made through them.

## The tables from spektrafilm (CC BY-SA 4.0)

**What they are.** For 20 film stocks (Kodak Portra 160, 400 and 800, Portra 800 pushed one and two stops, Ektar 100,
Gold 200, UltraMax 400, Kodachrome 64, Ektachrome E100, Vision3 50D, 200T, 250D and 500T, Verita 200D, Fujifilm Pro
400H, C200, X-TRA 400, Velvia 100 and Provia 100F), the colour comes from spektrafilm, a physical model of colour film by Andrea
Volpato, https://github.com/andreavolpato/spektrafilm, at one commit: `3bb2c2d2801ff68b92019cf1dbcbb133d60832bc`
(`COMMIT` in `ml-dev/films/spektra.py`). spektrafilm builds each film from its maker's data (each layer's spectral
sensitivity and characteristic curve, its dyes' spectral density) and develops, prints and scans it. Its film
profiles are licensed CC BY-SA 4.0 by their author, and so is anything that encodes them, such as a table; its
licence notice is in `ml-dev/films/spektra/SPEKTRAFILM_LICENSE.txt`, unchanged. spektrafilm's program, which is
GPL-3.0, is not part of M-Film: it was run once on a computer to make the tables, and M-Film ships only them.

**What was changed, and by whom.** The M-Film project rendered each film's profile through spektrafilm (a negative
printed on Kodak Portra Endura paper and the print scanned, a slide film scanned as it is, with no spatial effects
and nothing random), at the exposure spektrafilm's own metering gives a frame (as measured against the darkroom's), and sampled it at 33 points a side over Cineon code. The
tables are in this repository (`ml-dev/films/spektra/*.tab`, each checked against `ml-dev/films/spektra.sha256`);
`ml-dev/films/spektra/CHANGELOG.txt` says how each was made, film by film. The build puts each behind the header of
the film stock's `ML/DARKROOM/LOOKnn.LUT` (`ml-dev/filmos/tools/gentables.py`).

**Which files.** Those 20 `LOOKnn.LUT` on the card and in `mfilm-<version>-tables.zip`, which `TABLES.txt` marks
`spektrafilm`. Every zip carries `SPEKTRAFILM_LICENSE.txt` and `SPEKTRAFILM_CHANGELOG.txt` beside them.

**Their licence.** Those table files are licensed under CC BY-SA 4.0,
https://creativecommons.org/licenses/by-sa/4.0/, and not under GPL-2.0. Credit: "Derived from spektrafilm by Andrea
Volpato, https://github.com/andreavolpato/spektrafilm, licensed CC BY-SA 4.0. Modified by the M-Film project." You
may copy, share and change them, for any purpose, if you keep that credit, link the licence, say what you changed,
and share your version under the same licence. Their author also asks that they not be sold on their own as a
LUT pack, and that his name and spektrafilm's not be used to brand a product without asking.

**What they are not.** They come from the films' published data, not from looking at pictures, but they are not
measurements of the films either: no film stock on M-Film's shelf is measured against the real film yet.

## Film-Luts licence

Film-Luts' own notice. Its maintainer writes that he "does not claim ownership of the LUTs", so this covers his
export and packaging, and the terms above apply to the tables.

```
MIT License

Copyright (c) 2024 Yahia

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
