#!/usr/bin/env python3
"""Push processing (Settings > Push process), on the sample RAW.

    make out/devtest out/tables/TABLES.txt && python3 pushtest.py

A pushed roll is developed longer (fos_dev.c: cin_build, push_grain, setup of
the slide's exposure). This holds what the README says of it:

  - a stop, and a second one, each raise a negative's contrast: darker shadows,
    brighter highlights, and the middle of the picture within LIMIT of where it was
  - each stop makes the grain coarser
  - a slide comes up one stop a push besides, a negative does not
  - no push is the print there always was, and more than two stops is two

Contrast is read with the grain and glow off (FOS_BARE), the grain as what
turning them on adds. Needs numpy and Pillow.
"""

import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
RAW = HERE.parents[1] / "films/sample/SAMPLE.CR2"
NEGATIVES = ["portra400", "superia400", "hp5", "nocturne3200"]
SLIDE = "velvia50"
LIMIT = 8           # levels of 255 the middle may move over two stops


def main():
    fail = 0

    def check(ok, what):
        nonlocal fail
        fail |= not ok
        print(f"{'ok   ' if ok else 'FAIL '} {what}")

    with tempfile.TemporaryDirectory() as tmp:
        # by a short name: the darkroom keeps paths in 128 bytes, as on a card
        os.symlink(RAW, Path(tmp) / "frame.CR2")

        def develop(film, push, bare=False):
            """The Medium print's levels, the scanner's multiplier and the JPEG itself."""
            env = {k: v for k, v in os.environ.items() if not k.startswith("FOS_")}
            env.update(FOS_FILMS=str(HERE / "out/FOSFILMS.BIN"), FOS_LUT_DIR=str(HERE / "out/tables"),
                       FOS_SIZE="1", FOS_JPEG="print.jpg")
            if push is not None:
                env["FOS_PUSH"] = str(push)
            if bare:
                env["FOS_BARE"] = "1"
            r = subprocess.run([str(HERE / "out/devtest"), "-f", film, "frame.CR2", "o.fop"], cwd=tmp, env=env,
                               capture_output=True, text=True)
            if r.returncode:
                sys.exit(f"pushtest: devtest did not develop {film}: {r.stderr.strip()}")
            jpeg = Path(tmp) / "print.jpg"
            return (np.asarray(Image.open(jpeg).convert("L"), np.float64),
                    int(re.search(r"mul (\d+)", r.stderr).group(1)), jpeg.read_bytes())

        for film in NEGATIVES:
            low, mid, high, grain, mul = [], [], [], [], []
            for push in (0, 1, 2):
                bare, m, _ = develop(film, push, bare=True)
                full, _, _ = develop(film, push)
                p = np.percentile(bare, [5, 50, 95])
                low.append(p[0]), mid.append(p[1]), high.append(p[2])
                grain.append(float((full - bare).std())), mul.append(m)
            say = lambda v, d=0: " → ".join(f"{x:.{d}f}" for x in v)       # noqa: E731
            check(low[0] > low[1] > low[2] and high[0] < high[1] < high[2],
                  f"{film}: each stop darkens the shadows ({say(low)}) and lifts the highlights ({say(high)})")
            check(abs(mid[2] - mid[0]) <= LIMIT, f"{film}: the middle stays put ({say(mid)}, limit {LIMIT})")
            check(grain[1] > grain[0] * 1.15 and grain[2] > grain[1] * 1.1, f"{film}: each stop coarsens the grain ({say(grain, 1)})")
            check(mul[0] == mul[1] == mul[2], f"{film}: a negative's exposure is left to the scanner")

        mul = [develop(SLIDE, push)[1] for push in (0, 1, 2)]
        check(abs(mul[1] / mul[0] - 2) < 0.01 and abs(mul[2] / mul[0] - 4) < 0.02,
              f"{SLIDE}: a slide comes up a stop a push (x{mul[1] / mul[0]:.2f}, x{mul[2] / mul[0]:.2f})")
        check(develop("hp5", None)[2] == develop("hp5", 0)[2], "no push is the print there always was, byte for byte")
        check(develop("hp5", 2)[2] == develop("hp5", 9)[2], "more than two stops is two")
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()
