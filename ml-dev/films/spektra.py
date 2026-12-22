"""Film stocks whose colour comes from spektrafilm, Andrea Volpato's physical film model:
https://github.com/andreavolpato/spektrafilm (its film profiles are CC BY-SA 4.0).

spektrafilm builds a film from the maker's data: each layer's spectral sensitivity, its
characteristic curve, its dyes' spectral density, the couplers between the layers. Light is
turned into a spectrum, exposes the three layers, is developed, printed with an enlarger on a
colour paper (a negative) or scanned as it is (a slide), and scanned. The tables these replace
were looks made by eye (Pat David's, filmluts.py, or M-Film's own for Portra 400, Ektar 100 and
Gold 200); these come from the film's own data. Eleven more film stocks are on the shelf only
because spektrafilm has them (FILMS below). They are still not measured against the real film: a
paired shot is what does that (docs/paired-shot.md).

    python spektra.py            # render every film stock below into spektra/ (needs spektrafilm, at COMMIT)
    python spektra.py --check    # are the files in spektra/ the ones spektra.sha256 names? (no spektrafilm needed)

Rendering needs Python 3.13 with spektrafilm installed from its repository at COMMIT
(pip install -e <clone>; the core needs numpy, scipy, colour-science, numba, opt-einsum, pyfftw,
scikit-image, matplotlib, OpenImageIO, rawpy, exiv2, lensfunpy). The build needs none of that: the rendered tables
are in this repository (spektra/<key>.tab, 33 x 33 x 33 RGB bytes over Cineon code, red changing
fastest, as a LOOKnn.LUT after its header) and tools/gentables.py checks each against
spektra.sha256 before it takes it. The licence asks for its notice, unchanged, and a list of
what was changed to travel with the files: spektra/SPEKTRAFILM_LICENSE.txt and
spektra/CHANGELOG.txt, which this writes.

What spektrafilm is asked for is what its own program does by default, with no spatial effects and
nothing random (its "lut_mode"): a negative printed on Kodak Portra Endura; a slide film scanned
as it is; at the exposure its own metering would give a frame (EXPOSURE). Grain and halation stay M-Film's (films.py), as for every film stock, and so does the
softness Darkrooms gives a print; the camera's darkroom has no soften stage.

How it compared with the tables before on ml-dev/films/sample/SAMPLE.CR2 and on a Velvia 100 roll
developed by an EOS M: docs/spektrafilm.md.
"""

import argparse
import hashlib
import sys
from pathlib import Path

REPO = "https://github.com/andreavolpato/spektrafilm"
# spektrafilm at one commit and no other, so the same M-Film source always gives the same colour (as #102 for Film-Luts)
COMMIT = "3bb2c2d2801ff68b92019cf1dbcbb133d60832bc"
DIR = Path(__file__).resolve().parent / "spektra"
SUMS = Path(__file__).resolve().with_name("spektra.sha256")
PAPER = "kodak_portra_endura"             # spektrafilm's own default paper

# The exposure a frame reaches spektrafilm at, in stops, against the darkroom's scanner: the film stock's own offset
# (films.py "ev", which the scanner adds) and the one rendered into its table together. spektrafilm meters a picture
# itself (centre-weighted, its average luminance to 0.184) and prints mid grey as mid grey; the darkroom brings a
# negative's log-average to 0.11 and does not meter a slide (DEVELOPING.md, step 5). These are what spektrafilm's
# own metering asked for, against the darkroom's, on six RAW frames (SAMPLE.CR2 and five Sony A5000 frames, day and
# night), the median: a negative -0.098 against the darkroom's key, a slide -0.324 against its fixed +1 (2026-12-13,
# docs/spektrafilm.md). The tables before (2026-11-17) were set to print as bright as the looks they replaced, 0.30
# to 0.86 stops brighter than this, and that, more than anything else, kept them from looking like spektrafilm.
EXPOSURE = {"negative": -0.098, "positive": -0.324}

# film stock (films.py), and spektrafilm's profile of it. Only the film stocks spektrafilm has a profile of.
STOCKS = [
    ("portra160", "kodak_portra_160"),
    ("portra400", "kodak_portra_400"),
    ("portra800", "kodak_portra_800"),
    ("ektar100", "kodak_ektar_100"),
    ("gold200", "kodak_gold_200"),
    ("pro400h", "fujifilm_pro_400h"),
    ("velvia100", "fujifilm_velvia_100"),
    ("provia100f", "fujifilm_provia_100f"),
    ("kodachrome64", "kodak_kodachrome_64"),
    # on the shelf only from spektrafilm (2026-12-13): spektrafilm's other camera films
    ("portra800p1", "kodak_portra_800_push1"),
    ("portra800p2", "kodak_portra_800_push2"),
    ("ultramax400", "kodak_ultramax_400"),
    ("c200", "fujifilm_c200"),
    ("xtra400", "fujifilm_xtra_400"),
    ("e100", "kodak_ektachrome_100"),
    ("vision50d", "kodak_vision3_50d"),
    ("vision200t", "kodak_vision3_200t"),
    ("vision250d", "kodak_vision3_250d"),
    ("vision500t", "kodak_vision3_500t"),
    ("verita200d", "kodak_verita_200d"),
]


def _film(name, iso, kind, short, balance=5500, halation=None):
    """A film stock that is on the shelf only because spektrafilm has it: its colour is the table, so the look's
    own colour (what the darkroom mixes when there is no table) is a plain print, as filmluts.py gives its stocks.
    Grain by box speed, as filmluts.grain_for, for any speed; the glow as there, fainter on a cine negative, whose
    rem-jet backing stops most of it."""
    import math
    steps = math.log2(iso / 25)
    amount = 0.006 + 0.0045 * steps
    f = dict(name=name, iso=iso, kind=kind, short=short, balance=balance, ev=0.0, sat=1.0,
             contrast=(0.18, 0.18, 0.18), pivot=(0.0, 0.0, 0.0), black=(0.03,) * 3, white=(0.96,) * 3,
             halation=0.01, hal_thr=0.93, grain=round(amount, 4), grain_size=round(0.7 + 0.11 * steps, 2), soft=0.7)
    if kind == "slide":
        f.update(slide=True, contrast=(0.22,) * 3, black=(0.015,) * 3, white=(0.98,) * 3, halation=0.01, soft=0.5,
                 grain=round(amount * 0.7, 4))
    if kind == "cine":
        f.update(halation=0.01, process="ECN-2")
    if halation is not None:
        f.update(halation=halation)
    return f


# The film stocks above that films.py takes from here. A pushed Portra 800 is the film shot at 1600 or 3200 and
# developed longer: spektrafilm has it as its own profile, and the shelf has it as its own film stock at that speed.
FILMS = {
    "portra800p1": _film("Kodak Portra 800 Push 1", 1600, "neg", "Portra800P1"),
    "portra800p2": _film("Kodak Portra 800 Push 2", 3200, "neg", "Portra800P2"),
    "ultramax400": _film("Kodak UltraMax 400", 400, "neg", "UltraMax400"),
    "c200": _film("Fujifilm C200", 200, "neg", "C200"),
    "xtra400": _film("Fujifilm X-TRA 400", 400, "neg", "XTRA400"),
    "e100": _film("Kodak Ektachrome E100", 100, "slide", "E100"),
    "vision50d": _film("Kodak Vision3 50D", 50, "cine", "Vision3-50D"),
    "vision200t": _film("Kodak Vision3 200T", 200, "cine", "Vision3-200T", balance=3200),
    "vision250d": _film("Kodak Vision3 250D", 250, "cine", "Vision3-250D"),
    "vision500t": _film("Kodak Vision3 500T", 500, "cine", "Vision3-500T", balance=3200),
    "verita200d": _film("Kodak Verita 200D", 200, "cine", "Verita200D"),
}
KEYS = [k for k, _ in STOCKS]
GRID = 33


def path(key):
    return DIR / f"{key}.tab"


def sums():
    """{film stock: the SHA-256 of its rendered table}, from spektra.sha256."""
    out = {}
    for line in SUMS.read_text(encoding="ascii").splitlines():
        if line.strip() and not line.startswith("#"):
            digest, name = line.split(None, 1)
            out[name.strip()] = digest
    return out


def problems():
    """Why the rendered tables can't be used: ["portra400.tab: ..."], [] when they all can."""
    try:
        pinned = sums()
    except OSError:
        return [f"no {SUMS.name}"]
    out = []
    for key in KEYS:
        name = path(key).name
        if not path(key).is_file():
            out.append(f"{name}: missing")
        elif name not in pinned:
            out.append(f"{name}: {SUMS.name} has no line for it")
        elif hashlib.sha256(path(key).read_bytes()).hexdigest() != pinned[name]:
            out.append(f"{name}: not the table {SUMS.name} names")
        elif path(key).stat().st_size != GRID ** 3 * 3:
            out.append(f"{name}: not a table ({path(key).stat().st_size} bytes)")
    extra = sorted(set(pinned) - {path(k).name for k in KEYS})
    out += [f"{name}: in {SUMS.name}, and no film stock has it" for name in extra]
    return out


def body(key):
    """The rendered table of a film stock, as the bytes after a LOOKnn.LUT's header."""
    return path(key).read_bytes()


# ---------------------------------------------------------------- rendering (needs spektrafilm)

def _spektrafilm_root():
    import spektrafilm
    root = Path(spektrafilm.__file__).resolve().parents[2]
    if not (root / "SPEKTRAFILM_LICENSE.txt").is_file():
        sys.exit(f"spektra.py: spektrafilm is not installed from a clone ({root}): pip install -e <clone at {COMMIT[:12]}>")
    import subprocess
    head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    if head != COMMIT:
        sys.exit(f"spektra.py: the spektrafilm installed is at {head or 'an unknown commit'}, not {COMMIT}")
    return root


def _render(profile, lin, ev):
    import numpy as np
    from spektrafilm import init_params, simulate
    p = init_params(film_profile=profile, print_profile=PAPER)
    p.io.scan_film = bool(p.film.is_positive)          # a slide film is scanned as it is, as spektrafilm's own program does
    p.debug.lut_mode = True                            # no spatial effects, nothing random, no exposure of its own
    p.io.input_color_space, p.io.input_cctf_decoding = "sRGB", False
    p.io.output_color_space, p.io.output_cctf_encoding = "sRGB", True
    return np.clip(simulate(np.asarray(lin, np.float64) * 2.0 ** ev, p), 0, 1)


def render():
    import numpy as np
    import lut
    root = _spektrafilm_root()
    positives = _positives()
    g = np.arange(GRID, dtype=np.float32) / (GRID - 1)
    b, gg, r = np.meshgrid(g, g, g, indexing="ij")              # red changes fastest, as the camera's grid
    grid = lut.decode(np.stack([r, gg, b], -1).reshape(-1, 3), "cineon").reshape(GRID * GRID, GRID, 3)
    DIR.mkdir(exist_ok=True)
    log = []
    from films import FILMS as ALL
    for key, profile in STOCKS:
        ev = EXPOSURE["positive" if profile in positives else "negative"] - ALL[key].get("ev", 0.0)
        rgb = _render(profile, grid, ev).reshape(-1, 3)
        path(key).write_bytes((rgb * 255 + 0.5).astype(np.uint8).tobytes())
        how = "scanned as it is" if profile in positives else f"printed on {PAPER}"
        log.append(f"{key}.tab  from {profile}, {how}, at {ev:+.3f} EV")
        print(log[-1], flush=True)
    (DIR / "SPEKTRAFILM_LICENSE.txt").write_bytes((root / "SPEKTRAFILM_LICENSE.txt").read_bytes())
    write_notes(log)
    print(f"{len(STOCKS)} tables in {DIR}, sums in {SUMS.name}")


CHANGES = """What M-Film changed in making these files from spektrafilm's profiles

Derived from spektrafilm by Andrea Volpato, {repo}, licensed CC BY-SA 4.0 (SPEKTRAFILM_LICENSE.txt).
Modified by the M-Film project, https://github.com/HNGSeries/mfilm-canon-film-simulation.

Each .tab here is spektrafilm's rendering, at commit {commit}, of one film profile, sampled at
33 x 33 x 33 points over Cineon code (linear sRGB in, sRGB out, 8 bits), with spektrafilm's lut_mode:
no spatial effects, nothing random. A negative is printed on Kodak Portra Endura and the print scanned;
a slide film is scanned as it is. The exposure is set so that, with the film stock's own offset in the
darkroom, a frame reaches spektrafilm as spektrafilm's own metering would bring it (a negative {neg:+.3f} EV
against the darkroom's key, a slide {pos:+.3f} EV); the number after each table below is what is rendered
into it. M-Film puts each one, behind an 8-byte header, in the film stock's
LOOKnn.LUT (ml-dev/filmos/tools/gentables.py; TABLES.txt marks them "spektrafilm").

{log}
"""


def write_notes(log):
    """CHANGELOG.txt (what was changed, as the licence asks) and spektra.sha256."""
    (DIR / "CHANGELOG.txt").write_text(CHANGES.format(repo=REPO, commit=COMMIT, log="\n".join(log), neg=EXPOSURE["negative"], pos=EXPOSURE["positive"]), encoding="utf-8")
    lines = ["# SHA-256 of each table rendered from spektrafilm (spektra.py writes it; tools/gentables.py checks it)"]
    lines += [f"{hashlib.sha256(path(k).read_bytes()).hexdigest()}  {path(k).name}" for k in KEYS]
    SUMS.write_text("\n".join(lines) + "\n", encoding="ascii")


def _positives():
    from spektrafilm import init_params
    return {p for _, p in STOCKS if init_params(film_profile=p, print_profile=PAPER).film.is_positive}


def main():
    ap = argparse.ArgumentParser(description="The film stocks whose colour comes from spektrafilm.")
    ap.add_argument("--check", action="store_true", help="only check the rendered tables against spektra.sha256")
    a = ap.parse_args()
    if not a.check:
        render()
    bad = problems()
    if bad:
        sys.exit("spektra.py: the rendered tables:\n  " + "\n  ".join(bad))
    print(f"{len(KEYS)} tables rendered from spektrafilm at {COMMIT[:12]}, each the one {SUMS.name} names")


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    main()
