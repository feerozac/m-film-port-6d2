"""The canister labels drawn for M-Film Sony, for the Canon shelf:

    python3 gencans.py <sony art/canisters> ML/DATA/FOSCANS.BIN [--preview out.png] [--keep]

<sony art/canisters> is art/canisters of mfilm-sony-film-simulation (its liveries.py,
render.py and fonts). That drawing code is not part of this repository: like spektrafilm
(THIRD_PARTY.md) it is run on a computer, and only what it makes goes on the card.

Each stock's label is render.label_texture(): the half turn that faces the viewer, the
spool knob up, the light-trap lip on the right. The Canon canister is a whole turn of TW
texels with its own felt lip at about +82 degrees, so the part of the Sony label left of
its lip (+50 degrees there) is spread over the Canon front, from the left edge to just
short of the Canon lip, and the back keeps the label's body colour for fos_film.c to
print the DX code, the barcode and the process on, as it does on every canister.

Colours: the film OS screen has 254 palette entries in ten ramps (fos_gfx.c). Every texel
becomes the ramp and level nearest to it in CIELAB; levels between two entries are
dithered on the screen, so any level of a ramp can be shown.

--keep leaves every label the file already has as it is, byte for byte, and draws only the films it
lacks: another version of Pillow sets the type a hair differently, so drawing them all again changes
every label a little for nothing.

FOSCANS.BIN, little-endian:
  "FOSC", version (1), 0, count (u16), u0, columns, rows (u16 each), 0 (u16)
  count entries of 32 bytes: key[16], offset, size (u32, from the start of the file),
      back ramp, back level, text ramp, text level, leader ramp, leader level (u8,
      levels 0..255), caps (0 steel, 1 black), 0
  then each label, the columns u0.. one after another, top to bottom, as 16-bit words:
      below 0xA000 a texel (ramp << 12 | 12-bit level), 0xF000 | (n - 1) the last
      texel n more times
"""

import argparse
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent

# fos_gfx.c's ramps: lo, hue, light tint, the hue's level (0: straight), palette entries
RAMPS = [
    ("GRAY",    0x040303, 0,        0xFFFCF6,   0, 86),
    ("METAL",   0x050608, 0x878F98, 0xF4F7FA, 150, 22),
    ("AMBER",   0x080402, 0xF4A81C, 0xFFF2D2, 185, 24),
    ("RED",     0x080202, 0xDF262D, 0xFFD8D4, 150, 18),
    ("ORANGE",  0x080302, 0xEA5D1E, 0xFFDEC9, 160, 16),
    ("CRIMSON", 0x060102, 0x9C1320, 0xF6C4C8, 120, 16),
    ("GREEN",   0x020604, 0x13894B, 0xD0F5DF, 140, 18),
    ("VIOLET",  0x040208, 0x5A2D8A, 0xE9DCF7, 120, 16),
    ("BLUE",    0x020508, 0x1E77C6, 0xD5EBFF, 150, 16),
    ("LEADER",  0x050403, 0x4C3B2E, 0xDCCAB6, 130, 22),
]
R_GRAY, R_METAL, R_LEADER = 0, 1, 9
LABEL_RAMPS = range(0, 9)           # the leader's ramp is kept for the leader

TW, TH = 320, 150                   # fos_film.c's texture
U_FRONT = TW // 2
U_LIP = U_FRONT + TW * 82 // 360    # its felt lip; the steel fold starts 7 texels before it
U0 = U_FRONT - TW // 4              # -90 degrees: the left edge seen from the front
U1 = U_LIP - 7                      # where the lip's fold begins
NCOL = U1 - U0


def chan(c, s):
    return (c >> s) & 0xFF


def lerp_rgb(a, b, t, tmax):
    # as fos_gfx.c: integer, truncating toward zero
    return tuple(max(0, min(255, chan(a, s) + int((chan(b, s) - chan(a, s)) * t / tmax))) for s in (16, 8, 0))


def palette():
    """Each ramp's entries, as fos_gfx_init() makes them."""
    out = []
    for name, lo, mid, hi, mid_at, n in RAMPS:
        ents = []
        for i in range(n):
            lv = i * 255 // (n - 1)
            if not mid_at:
                c = lerp_rgb(lo, hi, lv, 255)
            elif lv <= mid_at:
                c = lerp_rgb(lo, mid, lv, mid_at)
            else:
                c = lerp_rgb(mid, hi, lv - mid_at, 255 - mid_at)
            ents.append(c)
        out.append(np.array(ents, dtype=np.float64))
    return out


def srgb_to_lab(rgb):
    """rgb 0..1, (..., 3) -> CIELAB (D65)."""
    c = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    m = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    xyz = c @ m.T / np.array([0.95047, 1.0, 1.08883])
    f = np.where(xyz > 216 / 24389, np.cbrt(xyz), (24389 / 27 * xyz + 16) / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


class Inks:
    """Every (ramp, 12-bit level) a texel can be, at 64 steps a ramp, with its colour as the
    dither shows it: between the two palette entries either side, mixed."""

    STEP = 64

    def __init__(self):
        pal = palette()
        keys, cols = [], []
        for r in LABEL_RAMPS:
            ents = pal[r]
            n = len(ents)
            for lv in range(0, 4096, self.STEP):
                pos = lv * (n - 1) / 4095
                i = min(int(pos), n - 2)
                f = pos - i
                cols.append((ents[i] * (1 - f) + ents[i + 1] * f) / 255)
                keys.append(r << 12 | lv)
            keys.append(r << 12 | 4095)
            cols.append(ents[-1] / 255)
        self.keys = np.array(keys, dtype=np.uint16)
        self.lab = srgb_to_lab(np.array(cols))
        self.pal = pal

    def nearest(self, rgb):
        """rgb (N, 3) 0..1 -> texels (N,)."""
        lab = srgb_to_lab(rgb)
        out = np.empty(len(lab), dtype=np.uint16)
        for i in range(0, len(lab), 4096):
            d = ((lab[i:i + 4096, None, :] - self.lab[None, :, :]) ** 2).sum(-1)
            out[i:i + 4096] = self.keys[d.argmin(1)]
        return out

    def colour(self, texels):
        """texels -> rgb 0..1, for the preview."""
        r = texels >> 12
        lv = (texels & 0xFFF).astype(np.float64)
        out = np.zeros(texels.shape + (3,))
        for ramp in np.unique(r):
            ents = self.pal[ramp]
            n = len(ents)
            m = r == ramp
            pos = lv[m] * (n - 1) / 4095
            i = np.minimum(pos.astype(int), n - 2)
            f = (pos - i)[:, None]
            out[m] = (ents[i] * (1 - f) + ents[i + 1] * f) / 255
        return out


def to_level8(texel):
    return int(round((texel & 0xFFF) * 255 / 4095))


def label_columns(render, liv):
    """The Sony label as NCOL x TH of rgb, the Canon front's columns."""
    tex = render.label_texture(liv)                     # TEX_H x TEX_W, the half turn by the body
    h, w = tex.shape[:2]
    s_lip = render.S(1.0)                               # where the Sony lip starts, 0..1 of the half turn
    wl = int(round(s_lip * w))
    img = Image.fromarray((np.clip(tex[:, :wl], 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")
    img = img.resize((NCOL, TH), Image.BOX)             # the area under each texel, averaged
    return np.asarray(img, dtype=np.float64) / 255.0    # TH x NCOL x 3


def encode(texels):
    """Columns (NCOL x TH, column-major) -> the words described at the top."""
    flat = texels.T.reshape(-1) if texels.shape[0] == TH else texels.reshape(-1)
    words, prev, run = [], None, 0
    for t in flat:
        t = int(t)
        if t == prev and run < 4096:
            run += 1
            continue
        if run:
            words.append(0xF000 | (run - 1))
            run = 0
        words.append(t)
        prev = t
    if run:
        words.append(0xF000 | (run - 1))
    return struct.pack("<%dH" % len(words), *words)


def decode(blob):
    words = struct.unpack("<%dH" % (len(blob) // 2), blob)
    out = []
    for w in words:
        if w >= 0xF000:
            out += [out[-1]] * ((w & 0xFFF) + 1)
        else:
            out.append(w)
    return np.array(out, dtype=np.uint16)


def labels_in(path):
    """The labels a FOSCANS.BIN has: {key: (its entry's ramps, levels and caps, its words)}."""
    data = Path(path).read_bytes()
    magic, version, _, count, u0, ncol, rows, _ = struct.unpack_from("<4sBBHHHHH", data)
    if (magic, version, u0, ncol, rows) != (b"FOSC", 1, U0, NCOL, TH):
        sys.exit(f"{path}: not a FOSCANS.BIN of this layout")
    out = {}
    for i in range(count):
        key, off, size, *look = struct.unpack_from("<16sII8B", data, 16 + 32 * i)
        out[key.rstrip(b"\0").decode("ascii")] = (look, data[off:off + size])
    return out


def canon_keys():
    """The films in the Canon shelf's order: the built-in ones, then FOSFILMS.BIN's."""
    sys.path.insert(0, str(HERE))
    import genfilms                                     # noqa: E402
    keys = genfilms.builtin_keys()
    keys += [k for k in genfilms.FILMS if k not in keys]
    return keys


# The eleven film stocks on the shelf only from spektrafilm (films/spektra.py, #260) have no livery in the Sony
# art yet. Theirs are below, in liveries.py's terms (lv: that module, passed in, not copied). They follow the
# labels catalog.py paints for them, not photographs of the real cartridges as the Sony art's do; once the Sony
# art has its own, those take their place.
#
# So are the ten that only this fork has: five Fuji X Weekly recipes and three Fujifilm film simulations
# (films/fujirecipes.py), and the two of the Night Series (films/films.py). No cartridge of these exists to draw
# from. A recipe's is drawn after the film it is made to look like and says X WEEKLY RECIPE along the edge, with
# the recipe's own settings from its page on fujixweekly.com as the small print; a simulation's says so too. The
# words are plain type: no logo of Fuji X Weekly's or Fujifilm's is on them.
def liveries(lv):
    """The liveries of the film stocks the Sony art has none for, in liveries.py's terms (lv: that module)."""
    L, t, tt, band, WHITE, INK, K_RED = lv.L, lv.t, lv.tt, lv.band, lv.WHITE, lv.INK, lv.K_RED

    def portra_push(push, ei):
        """Portra 800's cartridge, marked with the push it was shot at."""
        liv = lv.kodak_pro("PORTRA 800", "#262321")
        parts = [q for q in liv["parts"] if not (q[0] == "text" and q[1][0][0] == "Color Negative Film")]
        liv["parts"] = parts + [t(f"PUSH {push}   EI {ei}", "#E1AB03", 0.78, 0.94, "B", fill=0.70)]
        return liv

    def vision3(num, code, accent):
        """A motion picture negative respooled into a cartridge: Kodak's grey, the stock's colour, ECN-2."""
        grey = "#3A3B3D"
        return L(grey, [
            band(accent, 0.0, 0.16), t(f"{code}   135-36", INK, 0.03, 0.13, "B"),
            t("KODAK", WHITE, 0.21, 0.33, "B", fill=0.62, track=0.06),
            t("VISION3", accent, 0.36, 0.56, "CX", fill=0.72),
            t(num, WHITE, 0.58, 0.80, "B", fill=0.74),
            t("COLOR NEGATIVE FILM   ECN-2", WHITE, 0.84, 0.93, "M"),
        ] + lv.knob_strip(accent, "ECN-2", INK), "e6")

    def edge(words, num, colour, ink):
        """The strip along the far edge of the fork's own stocks: what it is, and its speed."""
        return [band(colour, 0.0, 0.17), t(words, ink, 0.035, 0.135, "B", maxa=0.62),
                t(num, ink, 0.02, 0.15, "B", a=0.95, align="r", fill=0.74)]

    recipe = "X WEEKLY RECIPE"
    simulation = "FILM SIMULATION"
    return {
        "portra800p1": portra_push(1, 1600),
        "portra800p2": portra_push(2, 3200),
        "ultramax400": L("#F2B11B", [
            tt([("DX", "#22170F", "B"), ("400  36", "#22170F", "B")], 0.03, 0.17, fill=0.58),
            band("#1F4E9C", 0.22, 0.62),
            t("ULTRAMAX", WHITE, 0.26, 0.42, "B", fill=0.70),
            t("400", "#F2B11B", 0.44, 0.60, "B", fill=0.74),
            band(K_RED, 0.62, 0.68),
            t("Kodak", "#22170F", 0.72, 0.95, "B", fill=0.66, italic=True),
        ]),
        "c200": L("#1E8C4A", [
            band(WHITE, 0.0, 0.40), tt([("36", "#1C2420", "B"), ("CA135", "#1C2420", "M")], 0.02, 0.13, fill=0.66, gap=0.5),
            t("200", "#1C2420", 0.15, 0.37, "B", fill=0.78, italic=True),
            band("#C8202E", 0.40, 0.48),
            t("C200", WHITE, 0.52, 0.72, "B", fill=0.70),
            t("FUJICOLOR", WHITE, 0.75, 0.86, "SB"), t("FUJIFILM", WHITE, 0.88, 0.98, "B"),
        ]),
        "xtra400": L("#2F8A45", [
            band("#E5E3E6", 0.0, 0.25), tt([("36", "#1E1F1E", "B"), ("400", "#1E1F1E", "B")], 0.03, 0.24, fill=0.70, italic=True, gap=0.6),
            band("#C8202E", 0.25, 0.35),
            t("X-TRA", "#C8202E", 0.38, 0.59, "B", fill=0.70, italic=True, stroke=(WHITE, 0.05)),
            t("SUPERIA", WHITE, 0.62, 0.82, "B", fill=0.68), t("FUJIFILM", WHITE, 0.86, 0.98, "B"),
        ]),
        "e100": L("#141414", [
            band("#EF7D22", 0.0, 0.16), t("Kodak Professional", INK, 0.03, 0.14, "B", fill=0.60),
            t("EKTACHROME", WHITE, 0.22, 0.34, "M", track=0.04),
            t("E100", WHITE, 0.40, 0.76, "B", fill=0.72, maxa=0.60),
            t("COLOR REVERSAL FILM", "#EF7D22", 0.80, 0.88, "M"),
        ] + lv.knob_strip("#EF7D22", "E-6", INK), "e6"),
        "vision50d": vision3("50D", "5203", "#F0B429"),
        "vision200t": vision3("200T", "5213", "#3F7FD6"),
        "vision250d": vision3("250D", "5207", "#EF7D22"),
        "vision500t": vision3("500T", "5219", "#8D5BD6"),
        "verita200d": L("#E6E6E8", [
            band("#C8202E", 0.0, 0.16), t("5206   135-36", WHITE, 0.03, 0.13, "B"),
            t("KODAK", INK, 0.21, 0.33, "B", fill=0.62, track=0.06),
            t("VERITA", "#C8202E", 0.36, 0.58, "CX", fill=0.72),
            t("200D", INK, 0.60, 0.80, "B", fill=0.74),
            t("COLOR NEGATIVE FILM   ECN-2", INK, 0.84, 0.93, "M"),
        ] + lv.knob_strip("#C8202E", "ECN-2", WHITE), "e6"),
        # ---- Fuji X Weekly recipes
        "xwkodachrome64": L("#F4B21A", edge(recipe, "64", "#231A14", "#F4B21A") + [
            ("diag", "#D8281E", 0.17, 0.40, 11),
            t("CLASSIC CHROME   R+2 B-5   DR200", "#231A14", 0.43, 0.51, "B"),
            band("#C8201C", 0.55, 0.87),
            t("Kodachrome", WHITE, 0.58, 0.84, "B", fill=0.70),
            t("DAYLIGHT", "#231A14", 0.895, 0.975, "B"),
        ], "e6"),
        "xwpacificblues": L("#1C66B4", edge(recipe, "200", WHITE, "#123E78") + [
            ("grad", "#8CC4EE", "#1E77C6", 0.17, 0.52), ("grad", "#1E6AB4", "#0B2A52", 0.52, 1.0),
            ("disc", "#FFFFFF", 0.80, 0.35, 0.10),
            t("PACIFIC", WHITE, 0.23, 0.49, "CX", fill=0.76, maxa=0.62),
            band("#D5EBFF", 0.52, 0.545),
            t("BLUES", WHITE, 0.58, 0.84, "CX", fill=0.76, maxa=0.62),
            t("CLASSIC NEG   5800K R+1 B-3   DR400", "#D5EBFF", 0.89, 0.97, "M"),
        ]),
        "xwvintagekodak": L("#EDB53A", edge(recipe, "100", "#7E1420", "#F6DFA6") + [
            t("KODACHROME", "#7E1420", 0.22, 0.50, "SX", fill=0.74),
            band("#231A14", 0.54, 0.565), band("#7E1420", 0.585, 0.80),
            t("VINTAGE", "#F6DFA6", 0.61, 0.775, "SR", fill=0.74, track=0.10),
            band("#231A14", 0.82, 0.845),
            t("CLASSIC CHROME   R+2 B-4   DR200", "#231A14", 0.885, 0.965, "M"),
        ], "e6", caps="steel"),
        "xwreggiesportra": L("#ECE9E2", edge(recipe, "400", "#E1AB1A", "#231F1C") + [
            t("Reggie's", "#231F1C", 0.20, 0.42, "SI", fill=0.80, maxa=0.60),
            t("PORTRA", "#C8302A", 0.44, 0.76, "SR", fill=0.76, track=0.05),
            t("CLASSIC CHROME   R+2 B-4", "#231F1C", 0.80, 0.875, "M"),
            band("#E1AB1A", 0.91, 1.0),
        ]),
        "xwsuperia800": L("#17904A", edge(recipe, "36", WHITE, "#1C2420") + [
            band(WHITE, 0.17, 0.42), t("800", "#1C2420", 0.17, 0.41, "B", fill=0.80, italic=True),
            band("#6A3AA0", 0.42, 0.52),
            t("SUPERIA", WHITE, 0.55, 0.80, "B", fill=0.72),
            t("CLASSIC NEG   R-1 B-3   DR400", WHITE, 0.85, 0.94, "M"),
        ]),
        # ---- Fujifilm's film simulations
        "classicchrome": L("#2C2D30", edge(simulation, "200", "#17181A", "#E6E8EA") + [
            t("CLASSIC", WHITE, 0.21, 0.43, "CM", fill=0.76, track=0.08),
            ("grad", "#F2F4F6", "#8A9198", 0.46, 0.78),
            t("CHROME", "#17181A", 0.49, 0.75, "CX", fill=0.80, track=0.04),
            t("FUJIFILM", WHITE, 0.84, 0.95, "B"),
        ]),
        "classicneg": L("#13743E", edge(simulation, "400", "#E8E6DC", "#17201A") + [
            t("CLASSIC", WHITE, 0.21, 0.43, "CM", fill=0.76, track=0.08),
            band("#17201A", 0.46, 0.76), band("#D8402A", 0.76, 0.79),
            t("NEGATIVE", "#E8E6DC", 0.49, 0.73, "CX", fill=0.80),
            t("FUJIFILM", WHITE, 0.84, 0.95, "B"),
        ]),
        "eterna": L("#26282C", edge(simulation, "250", "#3C7FC0", WHITE) + [
            ("squares", "#8F979F", 0.20, 0.26, 13),
            t("ETERNA", WHITE, 0.33, 0.62, "M", fill=0.74, track=0.14),
            t("CINEMA", "#7DB6E8", 0.66, 0.78, "B", fill=0.80, track=0.10),
            ("squares", "#8F979F", 0.92, 0.98, 13),
        ], "e6"),
        # ---- the Night Series, M-Film's own
        "nocturne3200": L("#0C0A12", edge("M-FILM NIGHT SERIES", "36", "#5A2D8A", WHITE) + [
            ("grad", "#3A1D62", "#0C0A12", 0.17, 0.62),
            ("disc", "#F4A81C", 0.13, 0.29, 0.06), ("disc", "#FFF2D2", 0.13, 0.29, 0.03),
            ("disc", "#F4A81C", 0.86, 0.25, 0.04), ("disc", "#FFF2D2", 0.86, 0.25, 0.02),
            t("NOCTURNE", WHITE, 0.38, 0.62, "CX", fill=0.80),
            t("3200", "#F4A81C", 0.64, 0.87, "B", fill=0.78),
            t("TUNGSTEN   COLOR NEGATIVE", "#C8B4E4", 0.90, 0.97, "M"),
        ]),
        "nighthawk3200": L("#0B0B0C", edge("M-FILM NIGHT SERIES", "36", "#F4A81C", "#0B0B0C") + [
            ("poly", "#4A4B4E", [(0.40, 0.17), (0.60, 0.17), (0.96, 0.62), (0.04, 0.62)]),
            ("poly", "#77787C", [(0.45, 0.17), (0.55, 0.17), (0.74, 0.62), (0.26, 0.62)]),
            t("NIGHTHAWK", WHITE, 0.36, 0.60, "CX", fill=0.80),
            t("3200", "#F4A81C", 0.64, 0.87, "B", fill=0.78),
            t("PANCHROMATIC   BLACK & WHITE", "#C9C9CC", 0.90, 0.97, "M"),
        ], "bw"),
    }



def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("art", help="art/canisters of mfilm-sony-film-simulation")
    ap.add_argument("out", help="FOSCANS.BIN")
    ap.add_argument("--preview", help="a PNG of every label as it will be on the screen")
    ap.add_argument("--only", default="", help="draw only these films, by key, with commas; with --keep the file's others stay")
    ap.add_argument("--keep", action="store_true", help="leave the labels the file already has, draw only the others")
    a = ap.parse_args()

    sys.path.insert(0, str(Path(a.art).resolve()))
    import render                                       # noqa: E402
    import liveries as lv                               # noqa: E402
    LIVERIES = dict(liveries(lv), **lv.LIVERIES)        # the Sony art's own first

    keys = canon_keys()
    kept = labels_in(a.out) if a.keep else {}
    if a.only:
        only = a.only.split(",")
        unknown = [k for k in only if k not in keys]
        if unknown:
            sys.exit("--only: no such film: " + ", ".join(unknown))
        kept = {k: v for k, v in kept.items() if k not in only}
        keys = [k for k in keys if k in only or k in kept]
    missing = [k for k in keys if k not in LIVERIES and k not in kept]
    if missing:
        print("no Sony label for:", ", ".join(missing), "(they keep the painted one)", file=sys.stderr)
    keys = [k for k in keys if k in LIVERIES or k in kept]

    inks = Inks()
    entries, blobs, previews = [], [], []
    for key in keys:
        if key in kept:
            look, blob = kept[key]
            entries.append((key, look[0] << 12 | look[1], look[2] << 12 | look[3], (look[4], look[5]), look[6]))
            blobs.append(blob)
            if a.preview:
                previews.append(inks.colour(decode(blob).reshape(NCOL, TH).T))
            continue
        liv = LIVERIES[key]
        cols = label_columns(render, liv)
        tex = inks.nearest(cols.reshape(-1, 3)).reshape(TH, NCOL)
        blob = encode(tex.T.copy())                     # column-major
        assert np.array_equal(decode(blob), tex.T.reshape(-1)), key
        body = np.array([int(liv["body"].lstrip("#")[i:i + 2], 16) / 255 for i in (0, 2, 4)])
        back = int(inks.nearest(body[None])[0])
        luma = 0.2126 * body[0] + 0.7152 * body[1] + 0.0722 * body[2]
        text = (R_GRAY << 12 | 4095 * 18 // 255) if luma > 0.45 else (R_GRAY << 12 | 4095 * 236 // 255)
        film = liv.get("film", "c41")
        leader = {"c41": (R_LEADER, 120), "e6": (R_LEADER, 52), "bw": (R_GRAY, 84)}[film]
        caps = 1 if liv.get("caps", "black") == "black" else 0
        back, text = (v & 0xF000 | to_level8(v) for v in (back, text))
        entries.append((key, back, text, leader, caps))
        blobs.append(blob)
        if a.preview:
            previews.append(inks.colour(tex))
        print("%-14s %5d bytes" % (key, len(blob)))

    head = struct.Struct("<4sBBHHHHH")
    ent = struct.Struct("<16sII8B")
    off = head.size + ent.size * len(entries)
    out = bytearray(head.pack(b"FOSC", 1, 0, len(entries), U0, NCOL, TH, 0))
    for (key, back, text, leader, caps), blob in zip(entries, blobs):
        kb = key.encode("ascii")
        assert len(kb) < 16, key
        out += ent.pack(kb, off, len(blob), back >> 12, back & 0xFF, text >> 12, text & 0xFF,
                        leader[0], leader[1], caps, 0)
        off += len(blob)
    for blob in blobs:
        out += blob
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    Path(a.out).write_bytes(bytes(out))
    print("->", a.out, len(out), "bytes,", len(entries), "labels" + (f", {len(kept)} of them kept" if kept else ""))

    if a.preview:
        cols_n = 12
        rows_n = (len(previews) + cols_n - 1) // cols_n
        sheet = np.full((rows_n * (TH + 8) + 8, cols_n * (NCOL + 8) + 8, 3), 0.05)
        for i, p in enumerate(previews):
            y, x = 8 + (i // cols_n) * (TH + 8), 8 + (i % cols_n) * (NCOL + 8)
            sheet[y:y + TH, x:x + NCOL] = p
        Image.fromarray((sheet * 255 + 0.5).astype(np.uint8)).save(a.preview)
        print("->", a.preview)


if __name__ == "__main__":
    main()
