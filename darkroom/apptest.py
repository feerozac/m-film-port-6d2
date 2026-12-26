#!/usr/bin/env python3
"""The desktop darkroom (app.py) on a made-up card.

    make -C ../ml-dev/filmos/sim out/devtest out/FOSFILMS.BIN && python3 apptest.py

A card with a roll logged as the camera logs it (filmroll.c: write_header,
film_frame_taken), its frames under the names Canon gives them, a frame that is
gone, and the camera's push setting. The roll is found, its frames are found,
one is developed with the real engine, and the card is left as it was.
Python's standard library only, as the app itself.
"""

import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import app  # noqa: E402

SAMPLE = app.REPO / "ml-dev/films/sample/SAMPLE.CR2"
LOG = """# ML film mode roll log (filmroll module)
roll = 007
film = xwkodachrome64
exposures = 36
loaded = 2026-12-20 09:15:02

1  IMG_0012.CR2  2026-12-20 09:16:40  f/2.8
2  IMG_0013.CR2  2026-12-20 09:17:05  f/8
3  IMG_0014.CR2  2026-12-20 09:18:11  f/?

# rewound 2026-12-20 10:00:00 after 3 of 36 frames
"""


def listing(card):
    return sorted((str(p.relative_to(card)), p.stat().st_size, p.stat().st_mtime_ns) for p in card.rglob("*") if p.is_file())


def jpeg_size(path):
    """A whole JPEG's width and height, from its markers; None if it is empty, cut short or no JPEG."""
    d = path.read_bytes()
    if d[:2] != b"\xff\xd8" or d[-2:] != b"\xff\xd9":
        return None
    i, size = 2, None
    while i + 9 <= len(d) and d[i] == 0xFF:
        if d[i + 1] in (0xC0, 0xC1, 0xC2):
            size = int.from_bytes(d[i + 7:i + 9], "big"), int.from_bytes(d[i + 5:i + 7], "big")
        if d[i + 1] == 0xDA:                            # the picture itself follows: more than a blank one takes
            return size if size and len(d) - i > size[0] * size[1] // 100 else None
        i += 2 + int.from_bytes(d[i + 2:i + 4], "big")
    return None


def main():
    fail = 0

    def check(ok, what):
        nonlocal fail
        fail |= not ok
        print(f"{'ok   ' if ok else 'FAIL '} {what}")

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        card, out = tmp / "card", tmp / "prints"
        shots = card / "DCIM/100CANON"
        shots.mkdir(parents=True)
        (shots / "ROLL_007.TXT").write_text(LOG)
        (shots / "ROLL_008.TXT").write_text("# ML film mode roll log\nroll = 008\nfilm = hp5\nexposures = 12\nloaded = 2026-12-21 08:00:00\n")
        shutil.copy(SAMPLE, shots / "IMG_0012.CR2")
        shutil.copy(SAMPLE, shots / "_MG_0013.CR2")         # shot in Adobe RGB
        settings = card / "ML/SETTINGS"
        settings.mkdir(parents=True)
        (settings / "FILMOS.CFG").write_text("filmroll.roll = 7\nfilmroll.push = 2\n")

        rolls = app.scan_card(card)
        check(len(rolls) == 1 and rolls[0]["roll"] == 7, "the roll with frames is found, the one with none is left out")
        roll = rolls[0]
        check(roll["film_name"] == app.FILMS["xwkodachrome64"]["name"] and roll["iso"] == 64 and roll["exposures"] == 36 and roll["rewound"],
              f"its film, speed and length are read: {roll['film_name']}")
        check([(f["no"], f["time"], f["fstop"]) for f in roll["frames"]] ==
              [(1, "2026-12-20 09:16", "2.8"), (2, "2026-12-20 09:17", "8"), (3, "2026-12-20 09:18", "?")],
              "each frame's number, time and aperture are read")
        check([Path(f["path"]).name for f in roll["frames"]] == ["IMG_0012.CR2", "_MG_0013.CR2", ""] and roll["found"] == 2,
              "IMG_0013 is found as _MG_0013, and the deleted frame is not found")
        check(app.card_push(card) == 2, "the camera's push setting is the default")
        (settings / "FILMOS.CFG").write_text("filmroll.push = 9\n")
        check(app.card_push(card) == 2 and app.card_push(tmp) == 0, "a push past the last is the last, and a card without the setting has none")
        (settings / "FILMOS.CFG").write_text("filmroll.roll = 7\nfilmroll.push = 2\n")
        try:
            app.scan_card(tmp)
            check(False, "a folder that is no card is refused")
        except FileNotFoundError as e:
            check("DCIM" in str(e), "a folder that is no card is refused")
        check("shutter" in app.read_exif(shots / "IMG_0012.CR2") and app.read_exif(shots / "ROLL_007.TXT") == {},
              "a RAW's shutter speed is read, and a file that is no RAW gives nothing")

        if not app.ENGINE.is_file():
            sys.exit(f"apptest: no {app.ENGINE}: make -C ml-dev/filmos/sim out/devtest out/FOSFILMS.BIN")
        app.TABLES = tmp / "tables"         # the app's own, if one is open, stays as it is
        app.make_tables()
        before = listing(card)
        # fos_dev.c names a film's table by its place on the shelf
        tables = {p.name: p.stat().st_size for p in app.TABLES.glob("LOOK*.LUT")}
        check(set(tables) == {f"LOOK{i:02d}.LUT" for i in range(len(app.FILMS))} and len(set(tables.values())) == 1 and min(tables.values()) > 0,
              f"a whole colour table under the name of each of the {len(app.FILMS)} films")
        app.develop_roll(roll, 1, out)
        made = sorted(p.name for p in out.rglob("*.jpg"))
        check(made == ["007-01.jpg", "007-02.jpg"] and app.job["done"] == 2 and not app.job["running"], f"both frames develop: {', '.join(made)}")
        sizes = {jpeg_size(p) for p in out.rglob("*.jpg")}
        check(len(sizes) == 1 and None not in sizes and min(sizes)[0] > 1000, f"both prints are whole JPEGs of one size: {sizes}")
        check(len(app.job["errors"]) == 1 and "IMG_0014" in app.job["errors"][0], "the missing frame is named, and does not stop the roll")
        check(listing(card) == before, "nothing on the card is written, moved or removed")
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()
