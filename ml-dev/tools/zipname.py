#!/usr/bin/env python3
"""The names of M-Film's release zips, in one place (from 0.2.5, after CHDK's):

  mfilm-<model>-<fw>-<version>[-<variant>][_BETA].zip   a camera's       mfilm-eosm-202-0.2.5.zip
                                                                          mfilm-eosm2-103-0.2.5_BETA.zip
                                                                          mfilm-6d-116-0.2.5-nodark.zip
  mfilm-<version>-tables.zip                            the colour tables mfilm-0.2.5-tables.zip

<model> and <fw> are the camera's platform in ml-dev/cameras.txt, lower case (EOSM2.103 -> eosm2-103);
<version> is the VERSION file's; _BETA is on the cameras cameras.txt has as "testing" or "issues".

The older names are still read (parse), so the site keeps finding the zips of releases made before:

  M-Film-<version>-camera-<platform>[-<variant>].zip   0.2.4               M-Film-0.2.4-camera-EOSM.202.zip
  M-Film-camera-<platform>.zip                         before 0.2.4        M-Film-camera-EOSM.202.zip
  M-Film-<version>-tables.zip, M-Film-tables.zip       the tables, the same way

site/assets/js/releases.js reads them the same way (ml-dev/tools/zipnametest.py checks the two agree).

  python3 ml-dev/tools/zipname.py camera <platform> [<variant>]   the name CI gives a camera's zip
  python3 ml-dev/tools/zipname.py tables                          the tables' zip
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BETA = ("testing", "issues")              # the cameras whose zips are marked _BETA

# Matched whole with fullmatch: Python's $ would also take a name ending in a newline, and
# releases.js's /^...$/ doesn't.
NEW_CAMERA = re.compile(r"mfilm-(?P<model>[a-z0-9]+)-(?P<fw>[0-9]+)-(?P<version>[0-9][0-9a-z.]*)"
                        r"(?:-(?P<variant>[a-z]+))?(?P<beta>_BETA)?\.zip")
NEW_TABLES = re.compile(r"mfilm-(?P<version>[0-9][0-9a-z.]*)-tables\.zip")
OLD_CAMERA = re.compile(r"M-Film-(?:(?P<version>[0-9][\w.]*)-)?camera-(?P<platform>[A-Z0-9]+\.[0-9]+)"
                        r"(?:-(?P<variant>[a-z]+))?\.zip")
OLD_TABLES = re.compile(r"M-Film-(?:(?P<version>[0-9][\w.]*)-)?tables\.zip")


def camera(platform, version, status, variant=""):
    """'EOSM2.103', '0.2.5', 'testing' -> 'mfilm-eosm2-103-0.2.5_BETA.zip'"""
    model, fw = platform.split(".")
    if not re.fullmatch(r"[A-Z0-9]+", model) or not fw.isdigit():
        raise ValueError(f"not a platform M-Film builds: {platform}")
    variant = variant.lstrip("-")
    if variant and not re.fullmatch(r"[a-z]+", variant):
        raise ValueError(f"a variant is lower-case letters: {variant}")
    return (f"mfilm-{model.lower()}-{fw}-{version}" + (f"-{variant}" if variant else "")
            + ("_BETA" if status in BETA else "") + ".zip")


def tables(version):
    return f"mfilm-{version}-tables.zip"


def parse(name):
    """A zip's name, new or old -> {"kind": "camera" or "tables", "platform", "version", "variant",
    "beta"}, or None. An old name has no _BETA (beta False), and version None if it didn't say."""
    m = NEW_CAMERA.fullmatch(name)
    if m:
        return {"kind": "camera", "platform": f"{m['model'].upper()}.{m['fw']}", "version": m["version"],
                "variant": m["variant"] or "", "beta": bool(m["beta"])}
    m = NEW_TABLES.fullmatch(name) or OLD_TABLES.fullmatch(name)
    if m:
        return {"kind": "tables", "platform": None, "version": m["version"], "variant": "", "beta": False}
    m = OLD_CAMERA.fullmatch(name)
    if m:
        return {"kind": "camera", "platform": m["platform"], "version": m["version"],
                "variant": m["variant"] or "", "beta": False}
    return None


def statuses():
    """platform -> status, from ml-dev/cameras.txt"""
    out = {}
    for line in (ROOT / "ml-dev/cameras.txt").read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            platform, status = line.split(None, 2)[:2]
            out[platform] = status.partition(":")[0]
    return out


def version():
    return (ROOT / "VERSION").read_text(encoding="utf-8").strip()


def main(argv):
    if argv[:1] == ["tables"] and len(argv) == 1:
        print(tables(version()))
    elif argv[:1] == ["camera"] and len(argv) in (2, 3):
        status = statuses().get(argv[1])
        if status is None:
            sys.exit(f"{argv[1]} isn't in ml-dev/cameras.txt")
        print(camera(argv[1], version(), status, argv[2] if len(argv) == 3 else ""))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
