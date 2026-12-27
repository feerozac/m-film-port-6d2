"""Film stock definitions for the lab.

Every number here is an artistic starting point, not measured data.
Tune each stock by comparing against real scans of that film.

Keys
  balance     colour temperature the film is balanced for (K). Daylight
              film = 5500, tungsten film = 3200.
  slide       reversal film: no lab scanner exposure correction.
  ev          exposure offset in stops (negative film likes extra light).
  sat         saturation in linear light, 1.0 = unchanged.
  contrast    curve slope per channel, in display units per stop.
  pivot       per-channel shift of the curve centre, in stops. Small
              differences between channels give colour crossovers
              (e.g. warm highlights with cool shadows).
  black/white per-channel base fog and maximum density of the print.
  hues        selective hue tweaks: (from, toward, amount, chroma_mult).
  halation    strength of the glow round bright highlights, beside them.
  hal_thr     the luminance it starts above (1.0 = white at the scanner's
              exposure); 0.75 where a stock gives none.
  hal_tint    its colour, red green blue; (1.0, 0.28, 0.06) where a stock
              gives none.
  grain       grain amplitude in display units at mid-tones.
  grain_size  grain clump size in pixels of the frame's short side: Darkrooms reads it
              against the frame's short side, so a print 1/n of that has clumps 1/n as wide.
  soft        optical softness (gaussian sigma, full-res pixels). Darkrooms
              only, from its own copy of this table: the camera's darkroom
              has no soften stage and nothing in this repository reads it
              (DEVELOPING.md, "The fine detail, and a stage that was not
              added").
  mono        channel mix for black and white stocks (acts like a filter).
  kind        neg, slide, xpro, bw, cine or print: the shelf it stands on in
              the camera.
  short       the film in folder names ("Sep0906 Portra400").
  lut         a .cube under luts/ for the colour (lut_space: its input),
              used when luts/ has no <key>.*.cube of its own. The rest of
              the entry still gives halation and grain (and softness, for
              Darkrooms), and the colour when the file is missing.

The stocks in filmluts.py (colour from the Film-Luts collection) are
added at the end, then those in spektra.py's FILMS (colour from spektrafilm).
"""

import re

from filmluts import FILMS as FILM_LUTS
from spektra import FILMS as SPEKTRA

FILMS = {
    "portra400": dict(
        name="Kodak Portra 400", iso=400, kind="neg", short="Portra400", balance=5500, ev=0.3, sat=0.85,
        contrast=(0.165, 0.17, 0.158), pivot=(-0.15, 0.0, 0.1),
        black=(0.03, 0.026, 0.028), white=(0.97, 0.955, 0.92),
        hues=[("orange", "red", 0.06, 1.05), ("green", "yellow", 0.12, 0.85),
              ("blue", "cyan", 0.08, 0.85)],
        halation=0.01, hal_thr=0.97, grain=0.014, grain_size=0.95, soft=0.7,
    ),
    "cinestill800t": dict(
        name="CineStill 800T", iso=800, kind="cine", short="CineStill800T", balance=3200, ev=0.0, sat=0.95,
        contrast=(0.18, 0.18, 0.172), pivot=(-0.05, 0.0, -0.05),
        black=(0.02, 0.032, 0.045), white=(0.97, 0.96, 0.95),
        hues=[("cyan", "blue", 0.1, 1.0), ("red", "orange", 0.08, 1.05)],
        halation=0.01, hal_thr=0.96, grain=0.026, grain_size=1.4, soft=0.8,
    ),
    "ektar100": dict(
        name="Kodak Ektar 100", iso=100, kind="neg", short="Ektar100", balance=5500, ev=0.0, sat=1.25,
        contrast=(0.19, 0.19, 0.186), pivot=(-0.05, 0.0, 0.05),
        black=(0.025, 0.02, 0.025), white=(0.98, 0.97, 0.95),
        hues=[("red", "magenta", 0.05, 1.1), ("blue", "blue", 0.0, 1.15)],
        halation=0.01, hal_thr=0.96, grain=0.009, grain_size=0.8, soft=0.5,
    ),
    "gold200": dict(
        name="Kodak Gold 200", iso=200, kind="neg", short="Gold200", balance=5500, ev=0.2, sat=1.08,
        contrast=(0.185, 0.18, 0.168), pivot=(-0.25, -0.05, 0.2),
        black=(0.035, 0.028, 0.022), white=(0.98, 0.95, 0.86),
        hues=[("yellow", "orange", 0.1, 1.1), ("green", "yellow", 0.15, 0.9)],
        halation=0.01, hal_thr=0.96, grain=0.016, grain_size=1.1, soft=0.7,
    ),
    "superia400": dict(
        name="Fujicolor Superia 400", iso=400, kind="neg", short="Superia400", balance=5500, ev=0.1, sat=1.05,
        contrast=(0.18, 0.183, 0.178), pivot=(0.05, -0.1, 0.0),
        black=(0.022, 0.036, 0.032), white=(0.96, 0.97, 0.95),
        hues=[("green", "cyan", 0.18, 1.05), ("red", "magenta", 0.06, 1.0),
              ("yellow", "green", 0.06, 0.95)],
        halation=0.01, hal_thr=0.91, hal_tint=(1.0, 0.59, 0.46), grain=0.02, grain_size=1.2, soft=0.7,
    ),
    "velvia50": dict(
        name="Fujichrome Velvia 50", iso=50, kind="slide", short="Velvia50", balance=5500, slide=True, ev=-0.3, sat=1.45,
        contrast=(0.25, 0.25, 0.25), pivot=(0.0, 0.0, -0.05),
        black=(0.01, 0.01, 0.015), white=(0.98, 0.98, 0.98),
        hues=[("green", "green", 0.0, 1.15), ("blue", "magenta", 0.06, 1.15),
              ("red", "magenta", 0.06, 1.1)],
        halation=0.01, hal_thr=0.93, grain=0.007, grain_size=0.7, soft=0.5,
    ),
    "hp5": dict(
        name="Ilford HP5 Plus 400", iso=400, kind="bw", short="HP5", balance=5500, ev=0.2,
        mono=(0.30, 0.60, 0.10),
        contrast=(0.175,), pivot=(0.0,), black=(0.03,), white=(0.96,),
        halation=0.01, hal_thr=0.93, grain=0.028, grain_size=1.3, soft=0.7,
    ),
    "trix400": dict(
        name="Kodak Tri-X 400", iso=400, kind="bw", short="TriX400", balance=5500, ev=0.0,
        mono=(0.42, 0.48, 0.10),
        contrast=(0.205,), pivot=(0.1,), black=(0.02,), white=(0.97,),
        halation=0.01, hal_thr=0.93, grain=0.036, grain_size=1.3, soft=0.6,
    ),
}

# CineStill 400T: the colour from your own LUT, luts/cinestill400t.slog3.cube
# (a Resolve LUT for S-Log3 footage, so the lab hands it S-Log3). Daylight
# balance, so the LUT gets the white balance it was graded for; 3200 gives
# the tungsten film's blue in daylight. Without the file, a softer 800T.
FILMS["cinestill400t"] = dict(
    name="CineStill 400T", iso=400, kind="cine", short="CineStill400T", balance=5500, ev=0.0, sat=0.95,
    contrast=(0.175, 0.175, 0.168), pivot=(-0.05, 0.0, -0.05),
    black=(0.02, 0.03, 0.04), white=(0.97, 0.96, 0.95),
    hues=[("cyan", "blue", 0.1, 1.0), ("red", "orange", 0.08, 1.05)],
    halation=0.01, hal_thr=0.96, grain=0.022, grain_size=1.3, soft=0.75,
    lut="cinestill400t.slog3.cube", lut_space="slog3",
)

# The Night Series: M-Film's own stocks for night street photography, EI 3200.
# Nocturne is a tungsten colour negative: streetlamps and neon render true, its
# shadows lift murky and a touch blue, and lamps bloom (hal_thr below the other
# colour stocks). Nighthawk is a red-forward panchromatic B&W: lamplit faces
# come up bright, the night sky stays ink, the grain is bold but not Delta-coarse.
FILMS["nocturne3200"] = dict(
    name="M-Film Nocturne 3200", iso=3200, kind="neg", short="Nocturne3200", balance=3200, ev=0.3, sat=0.92,
    contrast=(0.162, 0.168, 0.156), pivot=(-0.08, 0.0, -0.04),
    black=(0.034, 0.033, 0.042), white=(0.96, 0.95, 0.93),
    hues=[("red", "orange", 0.10, 1.10), ("cyan", "blue", 0.12, 1.05),
          ("green", "cyan", 0.10, 0.90)],
    halation=0.01, hal_thr=0.88, grain=0.042, grain_size=1.5, soft=0.85,
)
FILMS["nighthawk3200"] = dict(
    name="M-Film Nighthawk 3200", iso=3200, kind="bw", short="Nighthawk3200", balance=5500, ev=0.3,
    mono=(0.46, 0.44, 0.10),
    contrast=(0.21,), pivot=(0.12,), black=(0.015,), white=(0.97,),
    halation=0.01, hal_thr=0.90, grain=0.05, grain_size=1.55, soft=0.7,
)

# The Portrait Series: M-Film's own stock for deep skin (South Asian, African),
# with OM System's colour science as the compass. Deep skin lives in the dark
# orange and red-brown hues: those are held in place and enriched (never pushed
# toward magenta, which turns deep skin ashy, nor toward yellow, which goes
# sallow). A third of a stop of extra exposure and a lifted, warm-floored toe
# keep the shadow side of a face open; the red curve is the gentlest of the
# three so skin grades smoothly; the shoulder rolls off golden (blue white
# lowest) so the sheen on skin glows instead of clipping. The OM signature:
# blues deepened cyan-to-blue and enriched, greens calmed toward yellow so
# foliage never competes with a face.
FILMS["dhaka400"] = dict(
    name="M-Film Dhaka 400", iso=400, kind="neg", short="Dhaka400", balance=5500, ev=0.4, sat=0.98,
    contrast=(0.152, 0.162, 0.158), pivot=(-0.2, -0.02, 0.06),
    black=(0.038, 0.03, 0.026), white=(0.952, 0.942, 0.912),
    hues=[("red", "orange", 0.05, 1.06), ("orange", "orange", 0.0, 1.14),
          ("yellow", "orange", 0.08, 1.02), ("green", "yellow", 0.12, 0.85),
          ("cyan", "blue", 0.12, 1.10), ("blue", "blue", 0.0, 1.18)],
    halation=0.01, hal_thr=0.95, grain=0.013, grain_size=0.9, soft=0.65,
)

FILMS.update(FILM_LUTS)
FILMS.update(SPEKTRA)       # the film stocks on the shelf only from spektrafilm (spektra.py)

from fujirecipes import RECIPES         # noqa: E402  (Fuji X Weekly recipes as stocks)
FILMS.update(RECIPES)

# What a film stock stands for, where it is not a real camera film that can be measured against a roll of
# itself (#120). OWN: M-Film's own inventions, which stand for no real film. IMPRESSION: infrared film, which a
# Canon with its infrared filter in place does not record as the film does, so no look built from its frame can
# match. Every other film stock is "in the style of" its film until a paired shot measures it (states.py).
OWN = {"cinestill400t", "nocturne3200", "nighthawk3200", "dhaka400"}
IMPRESSION = {"hie", "ir400"}


def short_name(key):
    """'Portra400': the film's name without brand, spaces or punctuation."""
    f = FILMS[key]
    if "short" in f:
        return f["short"]
    name = f["name"].split(" ", 1)[1] if " " in f["name"] else f["name"]
    return re.sub(r"[^A-Za-z0-9]", "", name)

