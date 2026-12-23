"""Fuji X Weekly film simulation recipes as film stocks for the shelf.

A recipe (fujixweekly.com) is a Fujifilm camera's JPEG settings: a film
simulation to start from, a white balance with a red/blue shift, highlight
and shadow tone, colour, grain, and a typical exposure compensation. Here
the same parameters are translated into an M-Film look, so a recipe loads
like any film stock and the darkroom develops it.

Every number is an artistic starting point, as films.py says of its own:
the simulations are Fujifilm's unpublished renderings and the translation
is "in the style of", tuned by eye against straight-out-of-camera samples.

To add a recipe, copy one of the entries at the bottom: name the
simulation it starts from (SIMS), the white balance and shift, the tone,
colour, grain and exposure settings as the recipe's page lists them, then
give it a description and a label in filmos/tools/catalog.py and rebuild.

Settings that shape fine local detail rather than colour - sharpness,
noise reduction, clarity, the Color Chrome effects - have no close
equivalent in the darkroom; Clarity and Color Chrome lean on contrast and
saturation a hair, the rest are left out.
"""

# The film simulations recipes start from. Saturation, per-channel curve
# slope (display units per stop), pivot (stops), base fog and maximum
# density, and the simulation's hue habits, as films.py models film stocks.
SIMS = {
    # muted documentary colour: quiet reds, steel blues, firm shadows
    "classicchrome": dict(
        sat=0.78, contrast=(0.170, 0.170, 0.165), pivot=(0.02, 0.0, 0.03),
        black=(0.020, 0.020, 0.022), white=(0.955, 0.950, 0.945),
        hues=[("blue", "cyan", 0.08, 0.72), ("red", "orange", 0.05, 0.88)],
    ),
    # Superia-like: punchy curve, cyan-green shadows against warm highlights
    "classicneg": dict(
        sat=0.86, contrast=(0.185, 0.182, 0.178), pivot=(-0.04, 0.01, 0.06),
        black=(0.024, 0.026, 0.028), white=(0.965, 0.955, 0.940),
        hues=[("green", "yellow", 0.12, 0.85), ("blue", "cyan", 0.10, 0.90),
              ("magenta", "red", 0.06, 0.95)],
    ),
    # flat cinema colour: low slope, lifted blacks, gentle highlights
    "eterna": dict(
        sat=0.66, contrast=(0.135, 0.135, 0.132), pivot=(0.0, 0.0, 0.02),
        black=(0.045, 0.045, 0.050), white=(0.900, 0.900, 0.895),
        hues=[("blue", "cyan", 0.05, 0.92)],
    ),
    # the neutral slide-like standard, a base for future recipes
    "provia": dict(
        sat=0.95, contrast=(0.165, 0.165, 0.160), pivot=(0.0, 0.0, 0.0),
        black=(0.025, 0.025, 0.027), white=(0.960, 0.955, 0.950),
        hues=[],
    ),
}

GRAIN = {                               # Fujifilm's Grain Effect -> amplitude, clump size
    None: (0.004, 0.80),                # off: a digital whisper, not plastic
    ("weak", "small"): (0.010, 0.80),
    ("weak", "large"): (0.010, 1.25),
    ("weak", None): (0.010, 1.00),      # older bodies have no size setting
    ("strong", "small"): (0.020, 0.80),
    ("strong", "large"): (0.020, 1.35),
    ("strong", None): (0.020, 1.10),
}


def recipe(name, iso, sim, short, wb=5500, shift=(0, 0), dr=100, highlight=0, shadow=0,
           colour=0, grain=None, ev=0.0, clarity=0, chrome=0, kind="neg"):
    """An M-Film film entry from a recipe's settings.

    wb         the recipe's white balance in Kelvin (Daylight = 5500; Auto
               is taken as daylight, the film OS meters no scene)
    shift      (red, blue) white balance shift, in Fujifilm's steps
    dr         Dynamic Range: 100, 200 or 400 (DR-Auto = 100)
    highlight, shadow   tone, -2 .. +4 in Fujifilm's steps
    colour     Color, -4 .. +4
    grain      None, "weak,small", "strong,large", "strong" ...
    ev         typical exposure compensation, middle of the recipe's range
    clarity    Clarity; negative softens, positive bites (approximated)
    chrome     Color Chrome Effect: 0 off, 1 weak, 2 strong (approximated)
    """
    base = SIMS[sim]
    r, b = shift
    # the shift moves a channel's curve centre; negative pivot brightens it.
    # One Fujifilm step is a small printing shift, ~1/30 stop
    dk = (wb - 5500) / 1000.0           # a warmer set Kelvin warms the frame
    pivot = (base["pivot"][0] - 0.030 * r - 0.06 * dk,
             base["pivot"][1],
             base["pivot"][2] - 0.030 * b + 0.10 * dk)
    # tone: each step leans on the slope and on where the print clips;
    # DR protects highlights, so it takes the white down a touch
    slope = 0.005 * highlight + 0.005 * shadow + 0.003 * chrome + 0.002 * max(0, clarity)
    contrast = tuple(c + slope for c in base["contrast"])
    dr_soft = {100: 0.0, 200: 0.006, 400: 0.012}[dr]
    white = tuple(min(0.99, w + 0.010 * highlight - dr_soft) for w in base["white"])
    black = tuple(max(0.004, k - 0.006 * shadow) for k in base["black"])
    sat = base["sat"] * (1 + 0.07 * colour) * (1 + 0.015 * chrome)
    g = grain
    if isinstance(g, str):
        parts = [p.strip() for p in g.split(",")]
        g = (parts[0], parts[1] if len(parts) > 1 else None)
    amp, size = GRAIN[g]
    return dict(
        name=name, iso=iso, kind=kind, short=short, process="DIGITAL",
        balance=3200 if wb <= 4000 else 5500, ev=ev, sat=sat,
        contrast=contrast, pivot=pivot, black=black, white=white,
        hues=list(base["hues"]),
        halation=0, hal_thr=0.75,       # a sensor blooms no halation
        grain=amp, grain_size=size, soft=0.6 + 0.1 * max(0, -clarity),
    )


# The pack: Fuji X Weekly's most loved recipes (fujixweekly.com, by Ritchie
# Roesch unless said otherwise), and the simulations they start from as
# plain stocks. Settings are each recipe's page's, X-Trans IV column.
RECIPES = {
    # the all-time most popular recipe: third-era Kodachrome on Classic Chrome
    "xwkodachrome64": recipe(
        "XWeekly Kodachrome 64", 64, "classicchrome", short="XWKodachrome64",
        wb=5500, shift=(2, -5), dr=200, highlight=0, shadow=0.5, colour=2,
        grain="weak,small", ev=0.3, clarity=3, chrome=2,
    ),
    # Lucy Laucht's Positano summers: deep blues on Classic Negative
    "xwpacificblues": recipe(
        "XWeekly Pacific Blues", 200, "classicneg", short="PacificBlues",
        wb=5800, shift=(1, -3), dr=400, highlight=-2, shadow=3, colour=4,
        grain="strong,large", ev=0.8, clarity=-3, chrome=2,
    ),
    # 1935-1960 Kodachrome: bronze skin, cyan skies, darkroom-era contrast
    "xwvintagekodak": recipe(
        "XWeekly Vintage Kodachrome", 100, "classicchrome", short="VintageKodachrome",
        wb=5500, shift=(2, -4), dr=200, highlight=4, shadow=-2, colour=4,
        grain="strong", ev=-0.6, chrome=0,
    ),
    # Reggie Ballesteros' everyday Portra on Classic Chrome
    "xwreggiesportra": recipe(
        "XWeekly Reggie's Portra", 400, "classicchrome", short="ReggiesPortra",
        wb=5500, shift=(2, -4), highlight=-1, shadow=-1, colour=2,
        grain="weak,small", ev=0.0, chrome=2,
    ),
    # Superia 800 on the simulation Fujifilm modelled after Superia
    "xwsuperia800": recipe(
        "XWeekly Superia 800", 800, "classicneg", short="XWSuperia800",
        wb=5500, shift=(-1, -3), dr=400, highlight=-1, shadow=1, colour=-1,
        grain="strong,large", ev=0.5, clarity=-4, chrome=2,
    ),
    # the simulations themselves, to shoot plain or to season to taste
    "classicchrome": recipe(
        "Fujifilm Classic Chrome", 200, "classicchrome", short="ClassicChrome",
        grain="weak,small",
    ),
    "classicneg": recipe(
        "Fujifilm Classic Negative", 400, "classicneg", short="ClassicNeg",
        grain="weak,large",
    ),
    "eterna": recipe(
        "Fujifilm Eterna", 250, "eterna", short="Eterna", kind="cine",
    ),
}
