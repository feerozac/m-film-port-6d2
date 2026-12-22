#!/usr/bin/env python3
"""Do a language's texts fit where the film OS draws them?

    python3 fitcheck.py th            Thai against English, every scene; exit 1 if a text doesn't fit
    python3 fitcheck.py th de --big   two languages, on the big UI of a low resolution screen too
    python3 fitcheck.py en            English by itself: its lines that are cut or leave their room
    python3 fitcheck.py --coverage    the texts no scene ever draws (they are checked by nobody)
    python3 fitcheck.py th --only home,darkroom    those scenes only

The simulator lists every line of text it draws (FOS_TEXT_TRACE). Each scene runs twice, in English
and in the language (the darkroom's scenes one after the other on a fresh card, as in cardtest.sh), and the two lists are laid side by side: the same line of the
same frame, once in each. A line of the language is a problem when, unlike its English one,

  cut      it did not fit the width it had, and was shortened with an ellipsis
  off      it runs out of the room it is drawn in (the screen, or the clip)
  overlap  it runs into another text on the same line (and no panel was drawn between the two)

A text that is wider than the picture it stands in but touches no other text shows only to the eye:
look at the frames too (FOS_LANG=th ./out/sim scenes/home.txt out/frames/th).

The language files have to be built (tools/i18n/pack.py) before this."""

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools" / "i18n"))
import extract  # noqa: E402

# The runs: lists of scenes run one after the other on one card, each a (scene, what it is run with).
# A darkroom scene works on what the scenes before it left on the card, as in cardtest.sh.
PROBLEMS = [                            # the card of mkcard.sh --problems
    ("prints_none", {}), ("darkroom_problems", {}), ("delete_cancel", {}), ("darkroom_again", {}),
    ("darkroom_again", {"FOS_CAF": "1", "FOS_BATT": "25"}), ("prints", {}),
    ("delete_prints", {}), ("delete_whole", {"FOS_KEEP": "IMG_9999"}), ("delete_whole", {}), ("delete_loaded", {}),
    ("darkroom_rewind", {}), ("darkroom_problems", {"FOS_SIZE": "0", "FOS_STAMP": "1"}), ("prints_sheetless", {}),
]
STOPPED = [("develop_stop_big", {}), ("darkroom_problems", {"FOS_SIZE": "2"}), ("develop_off_big", {})]
REALISTIC = [("darkroom_rewind", {"FOS_MODE": "1"}), ("darkroom_problems", {"FOS_MODE": "1"}), ("prints", {"FOS_MODE": "1"})]
ROLLS = [("darkroom", {}), ("prints", {}), ("darkroom2", {}), ("darkroom_redo", {}), ("prints_cut", {})]      # mkcard.sh
GONE = [("darkroom_problems", {})]      # mkcard.sh --gone
DARK = {s for c in (PROBLEMS, STOPPED, REALISTIC, ROLLS) for s, _ in c}
# the other scenes change nothing on the card; some again with what shows more of their texts
MORE = [
    ("home", {"FOS_MODE": "1"}), ("endroll", {"FOS_MODE": "1"}), ("endroll_dev", {"FOS_MODE": "1"}),
    ("load", {"FOS_MODE": "1"}), ("shelf_roll", {"FOS_MODE": "1"}), ("roll", {"FOS_MODE": "1"}), ("home_end", {"FOS_MODE": "1"}),
    ("pages", {"FOS_MODE": "1", "FOS_FLASH": "1", "FOS_SWIVEL": "1"}), ("flash", {"FOS_FLASH": "1"}),
    ("favorites", {"FOS_RECENT": "0x0a0603"}), ("favorites_full", {"FOS_FAV": "0x05040302", "FOS_FAV2": "0x06"}),
    ("favorites_load", {"FOS_RECENT": "0", "FOS_FAV": "0x0203"}), ("favorites_shelf", {"FOS_RECENT": "0", "FOS_FAV": "0x0201"}),
    ("favorites_hold", {"FOS_STAR_HOLD": "1", "FOS_RECENT": "0x0a0603"}),
]
# a scene that is only right with these set
NEEDS = {"settings_all": {"FOS_FLASH": "1", "FOS_SWIVEL": "1"}}
CARDS = {"problems": ["--problems"], "rolls": [], "gone": ["--gone"]}
EDGE = 4            # a line this near the edge of its room is off it
LINE = 3            # baselines this near are one line of text


def chains(only):
    plain = [(p.stem, NEEDS.get(p.stem, {})) for p in sorted((HERE / "scenes").glob("*.txt")) if p.stem not in DARK] + MORE
    out = [("problems", plain), ("problems", PROBLEMS), ("problems", STOPPED), ("problems", REALISTIC),
           ("rolls", ROLLS), ("gone", GONE)]
    if only:
        out = [(card, [r for r in runs if r[0] in only]) for card, runs in out]
    return [(card, runs) for card, runs in out if runs]


def fresh(card):
    """The card of the simulator's runs, as mkcard.sh made it (kept, out/cardfit-<kind>)."""
    shutil.rmtree(HERE / "out" / "cardfit", ignore_errors=True)
    shutil.copytree(HERE / "out" / ("cardfit-" + card), HERE / "out" / "cardfit")


# the texts a run wrote into too few bytes: {(sim, language, scene, env): {(file, line, bytes had): bytes needed}}
BYTES = {}


def trace(sim, scene, env, lang):
    """The lines one run draws: a list of frames, each a list of (font, x, y, w, ascent, descent, room, full, maxw, text)."""
    path = HERE / "out" / "fit-trace.txt"
    # the card by a short path, as a camera's are: the film OS keeps paths in small buffers
    e = dict(os.environ, FOS_CARD="out/cardfit/", FOS_TEXT_TRACE=str(path), **env)
    if lang != "en":
        e["FOS_LANG"] = lang
    r = subprocess.run([str(sim), str(HERE / "scenes" / (scene + ".txt")), "-"], env=e, cwd=HERE, capture_output=True)
    if lang != "en" and ("language: %s " % lang).encode() not in r.stderr + r.stdout:
        sys.exit("fitcheck: the simulator did not come up in %s (is its file built? tools/i18n/pack.py)" % lang)
    frames, cur = [], []
    cuts = BYTES.setdefault((str(sim), lang, scene, tuple(sorted(env.items()))), {})
    data = path.read_bytes()
    pos = 0
    while pos < len(data):
        end = data.index(b"\n", pos)
        if data[pos:pos + 1] == b"F":
            frames.append(cur)
            cur = []
            pos = end + 1
            continue
        if data[pos:pos + 1] == b"X":               # a text written into too few bytes: file, line, had, needed
            v = data[pos + 2:end].split()
            cuts.setdefault((v[0].decode(), int(v[1]), int(v[2])), int(v[3]))
            cuts[(v[0].decode(), int(v[1]), int(v[2]))] = max(cuts[(v[0].decode(), int(v[1]), int(v[2]))], int(v[3]))
            pos = end + 1
            continue
        if data[pos:pos + 1] == b"P":               # a panel: x, y, w, h, picture
            v = [int(x) for x in data[pos + 2:end].split()]
            cur.append(("P", v[0], v[1], v[2], v[3], v[4]))
            pos = end + 1
            continue
        bar = data.index(b"|", pos)
        f = data[pos:bar].split()
        n = int(f[14])
        text = data[bar + 1:bar + 1 + n]            # a text may hold a line feed: its length is told
        v = [int(x) for x in f[2:14]]
        cur.append((f[1].decode(), v[0], v[1], v[2], v[3], v[4], tuple(v[5:9]), v[9], v[10], text, v[11]))
        pos = bar + 1 + n + 1
    frames.append(cur)
    return frames


def traces(sim, lang, only):
    """Every run's lines in a language: {(card, chain number, step number, scene, env): frames}."""
    out = {}
    for c, (card, runs) in enumerate(chains(only)):
        fresh(card)
        for i, (scene, env) in enumerate(runs):
            out[(card, c, i, scene, tuple(sorted(env.items())))] = trace(sim, scene, env, lang)
    return out


def box(ev):
    return ev[1], ev[2] - ev[4], ev[1] + ev[3], ev[2] + ev[5]


def meet(a, b):
    return a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]


def off(ev):
    x0, _, x1, _ = ev[6]
    return ev[3] > 0 and (ev[1] < x0 + EDGE - 4 or ev[1] + ev[3] > x1 - EDGE)


def alone(fl, at, found):
    """A frame with no English one to hold it against: every line that is cut, off, or meets another."""
    text = [ev for ev in fl if ev[0] != "P" and ev[3]]
    for b in text:
        if b[7]:
            found.setdefault(("cut", b[9]), (at, "%d px wide, %d to be had (font %s)" % (b[7], b[8], b[0])))
        if off(b):
            found.setdefault(("off", b[9]), (at, "x %d..%d in a room of %d..%d (font %s)"
                                             % (b[1], b[1] + b[3], b[6][0], b[6][2], b[0])))
    panels = [(i, (p[1], p[2], p[1] + p[3], p[2] + p[4]), p[5]) for i, p in enumerate(fl) if p[0] == "P"]
    place = {id(ev): i for i, ev in enumerate(fl)}
    for n, a in enumerate(text):
        for b in text[n + 1:]:
            if a[10] != b[10] or abs(a[2] - b[2]) > LINE or a[9] == b[9] or not meet(box(a), box(b)):
                continue
            ba, bb = box(a), box(b)
            both = (max(ba[0], bb[0]), max(ba[1], bb[1]), min(ba[2], bb[2]), min(ba[3], bb[3]))
            if any(place[id(a)] < k < place[id(b)] and pic == a[10] and meet(r, both) for k, r, pic in panels):
                continue
            found.setdefault(("overlap", a[9], b[9]),
                             (at, "%s x %d..%d meets %s x %d..%d (y %d, %d)"
                              % (a[0], ba[0], ba[2], b[0], bb[0], bb[2], a[2], b[2])))


def compare(en, lg, where, found):
    """The problems of a run, added to found: {(kind, text...): (where, detail)}."""
    if len(en) != len(lg):
        found.setdefault(("order", where), (where, "%d frames in English, %d in the language" % (len(en), len(lg))))
    seen = set()
    for no, (fe, fl) in enumerate(zip(en, lg)):
        key = (tuple(fe), tuple(fl))
        if key in seen:
            continue
        seen.add(key)
        at = "%s frame %d" % (where, no)
        if len(fe) != len(fl) or any(a[0] != b[0] for a, b in zip(fe, fl)):
            # (a panel's place in the list counts too.) Not the English lines one for one, as when a
            # sentence that English breaks in two fits one line here: this frame is judged on its own
            alone(fl, at, found)
            continue
        for a, b in zip(fe, fl):
            if a[0] == "P":
                continue
            if b[7] and not a[7]:
                found.setdefault(("cut", b[9]), (at, "%d px wide, %d to be had (font %s) | %s" % (b[7], b[8], b[0], show(a[9]))))
            if off(b) and not off(a):
                found.setdefault(("off", b[9]), (at, "x %d..%d in a room of %d..%d (font %s) | %s"
                                                 % (b[1], b[1] + b[3], b[6][0], b[6][2], b[0], show(a[9]))))
        text = [i for i in range(len(fl)) if fl[i][0] != "P" and fl[i][3]]
        panels = [(i, (p[1], p[2], p[1] + p[3], p[2] + p[4]), p[5]) for i, p in enumerate(fl) if p[0] == "P"]
        boxes_e = {i: box(fe[i]) for i in text}
        boxes_l = {i: box(fl[i]) for i in text}
        for n, i in enumerate(text):
            for j in text[n + 1:]:
                # on one line of one picture: lines of text one above the other are apart by design, and
                # one drawn across another has a panel under it (a sheet over the hints, a toast)
                if fl[i][10] != fl[j][10] or abs(fl[i][2] - fl[j][2]) > LINE:
                    continue
                if not meet(boxes_l[i], boxes_l[j]) or meet(boxes_e[i], boxes_e[j]):
                    continue
                if fl[i][9] == fl[j][9] or fe[i][9] == fe[j][9]:
                    continue
                # a panel drawn between the two, where they meet: the first is under it
                both = (max(boxes_l[i][0], boxes_l[j][0]), max(boxes_l[i][1], boxes_l[j][1]),
                        min(boxes_l[i][2], boxes_l[j][2]), min(boxes_l[i][3], boxes_l[j][3]))
                if any(i < k < j and pic == fl[i][10] and meet(r, both) for k, r, pic in panels):
                    continue
                found.setdefault(("overlap", fl[i][9], fl[j][9]),
                                 (at, "%s x %d..%d meets %s x %d..%d (y %d, %d) | %s | %s"
                                  % (fl[i][0], boxes_l[i][0], boxes_l[i][2], fl[j][0], boxes_l[j][0], boxes_l[j][2],
                                     fl[i][2], fl[j][2], show(fe[i][9]), show(fe[j][9]))))


def show(b):
    """A text as drawn, for reading: our own bytes as their characters, the rest as the UTF-8 it is."""
    out, i = [], 0
    while i < len(b):
        c = b[i]
        n = 1 if c < 0xC0 else 2 if c < 0xE0 else 3 if c < 0xF0 else 4
        if 0x80 <= c <= 0x89:
            out.append(extract.EXTRAS[c - 0x80])
        elif 0xE000 <= (ord(b[i:i + n].decode("utf-8", "replace")[0]) if n > 1 else 0) <= 0xF8FF:
            out.append("\u25cc")            # a Thai mark's own code: no character to show
        else:
            out.append(b[i:i + n].decode("utf-8", "replace"))
        i += n
    return "".join(out).replace("\n", "\\n")


def coverage(drawn):
    """The texts of the sources that no run drew."""
    never = []
    for key in extract.extract():
        k = bytes(key)
        pat = re.escape(k)
        pat = re.sub(rb"%[-+ 0#]*\d*(?:\\\.\d+)?[a-zA-Z]", b".*?", pat)
        rx = re.compile(pat + rb"(?:\x86)?$", re.S)
        # a text may be a part of the line drawn (a hint row's label, a sentence put together): found in it too
        if not any(rx.match(d) for d in drawn) and not any(k in d for d in drawn):
            never.append(k)
    return never


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    big = "--big" in sys.argv
    only = None
    if "--only" in sys.argv:
        names = sys.argv[sys.argv.index("--only") + 1]
        only = set(names.split(","))
        args.remove(names)
    cover = "--coverage" in sys.argv
    if not args and not cover:
        sys.exit(__doc__)
    sims = ["out/sim"] + (["out/sim-big"] if big else [])
    subprocess.run(["make", "-s"] + sims, cwd=HERE, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for card, how in CARDS.items():
        subprocess.run(["./mkcard.sh"] + how, cwd=HERE, check=True, env=dict(os.environ, CARD="out/cardfit-" + card),
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    bad = 0
    english = {sim: traces(HERE / sim, "en", only) for sim in sims}
    if cover:
        drawn = {ev[9] for runs in english.values() for fr in runs.values() for f in fr for ev in f if ev[0] != "P"}
        never = coverage(drawn)
        print("%d texts are drawn by no scene:" % len(never))
        for k in never:
            print("   ", show(k))
    for lang in args:
        found = {}
        if lang == "en":
            # English against nothing: its own lines that are cut or run out of their room
            for sim in sims:
                for run, en in english[sim].items():
                    where = run[3] + "".join(" %s=%s" % kv for kv in run[4]) + (" (big UI)" if sim.endswith("big") else "")
                    for no, fr in enumerate(en):
                        for ev in fr:
                            if ev[0] == "P":
                                continue
                            if ev[7]:
                                found.setdefault(("cut", ev[9]), ("%s frame %d" % (where, no), "%d px wide, %d to be had (font %s)" % (ev[7], ev[8], ev[0])))
                            if off(ev):
                                found.setdefault(("off", ev[9]), ("%s frame %d" % (where, no), "x %d..%d in a room of %d..%d (font %s)"
                                                                  % (ev[1], ev[1] + ev[3], ev[6][0], ev[6][2], ev[0])))
        for sim in sims if lang != "en" else []:
            theirs = traces(HERE / sim, lang, only)
            for run, en in english[sim].items():
                where = run[3] + "".join(" %s=%s" % kv for kv in run[4]) + (" (big UI)" if sim.endswith("big") else "")
                compare(en, theirs[run], where, found)
                # a text cut where English's is whole: the bytes it is written into are too few
                had = BYTES.get((str(HERE / sim), "en", run[3], run[4]), {})
                for (file, line, n), need in sorted(BYTES.get((str(HERE / sim), lang, run[3], run[4]), {}).items()):
                    if (file, line, n) not in had:
                        old = found.get(("bytes", file, line))
                        if not old or old[2] < need:
                            found[("bytes", file, line)] = (where, "%s:%d writes into %d bytes a text of %d" % (file, line, n, need), need)
        kinds = {}
        for key in found:
            kinds[key[0]] = kinds.get(key[0], 0) + 1
        print("%s: %s" % (lang, ", ".join("%d %s" % (n, k) for k, n in sorted(kinds.items())) or "every text fits"))
        for key, (at, detail, *_) in sorted(found.items(), key=lambda kv: (kv[0][0], kv[1][0])):
            texts = " | ".join(show(t) for t in key[1:] if isinstance(t, bytes))
            print("  %-7s %s\n          %s\n          at %s" % (key[0], texts, detail, at))
        bad += len(found)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
