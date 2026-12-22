#!/usr/bin/env python3
"""The release zips' names (zipname.py), and that the site reads them as it does (site/assets/js/releases.js):

  - every camera CI builds gets mfilm-<model>-<fw>-<version>[_BETA].zip, _BETA exactly on the cameras
    cameras.txt has as testing or issues, and the name reads back as the same platform
  - the tables' zip, the -nodark test build, and the older names (0.2.4's M-Film-<version>-camera-...,
    and before it M-Film-camera-...) still read as what they are; anything else is no zip of ours
  - dl.py lists a release's camera zips under their platforms, new or old, and leaves out the tables
    and the builds for testers
  - the page's parseZip and cameraZip agree with all of it (node, ml-dev/filmos/web/zipnametest.mjs)

  python3 ml-dev/tools/zipnametest.py
"""

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import zipname  # noqa: E402

fails = 0


def check(what, got, want):
    global fails
    ok = got == want
    fails += not ok
    print(f"{'ok  ' if ok else 'FAIL'} {what}" + ("" if ok else f": got {got!r}, want {want!r}"))


def main():
    status = zipname.statuses()
    built = {p: s for p, s in status.items() if s in ("working", "issues", "testing")}
    v = "0.2.5"

    # the names given, as approved (9 Dec 2026)
    for platform, want in [("EOSM.202", "mfilm-eosm-202-0.2.5.zip"), ("5D3.113", "mfilm-5d3-113-0.2.5.zip"),
                           ("EOSM2.103", "mfilm-eosm2-103-0.2.5_BETA.zip"),
                           ("1300D.110", "mfilm-1300d-110-0.2.5_BETA.zip"),
                           ("1200D.102", "mfilm-1200d-102-0.2.5_BETA.zip"), ("6D.116", "mfilm-6d-116-0.2.5.zip"),
                           ("700D.115", "mfilm-700d-115-0.2.5_BETA.zip"),
                           ("70D.112", "mfilm-70d-112-0.2.5.zip")]:      # working since #58
        check(f"{platform} -> {want}", zipname.camera(platform, v, status[platform]), want)
    check("6D.116 for testing, no darkroom", zipname.camera("6D.116", v, status["6D.116"], "-nodark"),
          "mfilm-6d-116-0.2.5-nodark.zip")
    check("a testing camera's -nodark", zipname.camera("1300D.110", v, "testing", "nodark"),
          "mfilm-1300d-110-0.2.5-nodark_BETA.zip")
    check("the tables", zipname.tables(v), "mfilm-0.2.5-tables.zip")

    # _BETA on exactly the testing and issues cameras, and every name reads back as its own camera
    beta = sorted(p for p, s in built.items() if zipname.camera(p, v, s).endswith("_BETA.zip"))
    check("_BETA on the testing and issues cameras", beta,
          sorted(p for p, s in built.items() if s in ("testing", "issues")))
    names = {p: zipname.camera(p, v, s) for p, s in built.items()}
    check("no two cameras share a name", len(set(names.values())), len(names))
    back = {p: zipname.parse(n) for p, n in names.items()}
    check("every camera's name reads back as its platform", {p: z and z["platform"] for p, z in back.items()},
          {p: p for p in names})
    check("and as a camera of 0.2.5, no variant",
          all(z["kind"] == "camera" and z["version"] == v and z["variant"] == "" for z in back.values()), True)

    cases = {
        "mfilm-eosm-202-0.2.5.zip": {"kind": "camera", "platform": "EOSM.202", "version": "0.2.5", "variant": "", "beta": False},
        "mfilm-eosm2-103-0.2.5_BETA.zip": {"kind": "camera", "platform": "EOSM2.103", "version": "0.2.5", "variant": "", "beta": True},
        "mfilm-5d3-123-0.2.5.zip": {"kind": "camera", "platform": "5D3.123", "version": "0.2.5", "variant": "", "beta": False},
        "mfilm-1300d-110-0.2.5_BETA.zip": {"kind": "camera", "platform": "1300D.110", "version": "0.2.5", "variant": "", "beta": True},
        "mfilm-6d-116-0.2.5-nodark.zip": {"kind": "camera", "platform": "6D.116", "version": "0.2.5", "variant": "nodark", "beta": False},
        "mfilm-1300d-110-0.2.5-nodark_BETA.zip": {"kind": "camera", "platform": "1300D.110", "version": "0.2.5", "variant": "nodark", "beta": True},
        "mfilm-0.2.5-tables.zip": {"kind": "tables", "platform": None, "version": "0.2.5", "variant": "", "beta": False},
        "mfilm-0.10.12-tables.zip": {"kind": "tables", "platform": None, "version": "0.10.12", "variant": "", "beta": False},
        "M-Film-0.2.4-camera-EOSM.202.zip": {"kind": "camera", "platform": "EOSM.202", "version": "0.2.4", "variant": "", "beta": False},
        "M-Film-0.2.4-camera-EOSM2.103.zip": {"kind": "camera", "platform": "EOSM2.103", "version": "0.2.4", "variant": "", "beta": False},
        "M-Film-0.2.4-camera-6D.116-nodark.zip": {"kind": "camera", "platform": "6D.116", "version": "0.2.4", "variant": "nodark", "beta": False},
        "M-Film-camera-EOSM.202.zip": {"kind": "camera", "platform": "EOSM.202", "version": None, "variant": "", "beta": False},
        "M-Film-camera-650D.104.zip": {"kind": "camera", "platform": "650D.104", "version": None, "variant": "", "beta": False},
        "M-Film-0.2.4-tables.zip": {"kind": "tables", "platform": None, "version": "0.2.4", "variant": "", "beta": False},
        "M-Film-tables.zip": {"kind": "tables", "platform": None, "version": None, "variant": "", "beta": False},
        # not ours, or not a name we make
        "Darkrooms-windows-x64.zip": None,
        "mfilm-eosm-202-0.2.5-full.zip.sig": None,
        "mfilm-EOSM-202-0.2.5.zip": None,
        "mfilm-eosm-202-0.2.5_beta.zip": None,
        "mfilm-eosm-2.0.2-0.2.5.zip": None,
        "M-Film-0.2.4-camera-EOSM.202.zip.txt": None,
        "M-Film-0.2.4-camera-.zip": None,
        "mfilm-tables.zip": None,
        # whole names only: a newline after one isn't the name (Python's $ alone would take it)
        "mfilm-eosm-202-0.2.5.zip\n": None,
        "M-Film-0.2.4-camera-EOSM.202.zip\n": None,
        "mfilm-0.2.5-tables.zip\n": None,
    }
    for name, want in cases.items():
        check(f"reads {name}", zipname.parse(name), want)

    # dl.py: a release's camera zips under their platforms, new and old names alike
    with tempfile.TemporaryDirectory() as t:
        d = Path(t)
        files = ["mfilm-eosm-202-0.2.5.zip", "mfilm-eosm2-103-0.2.5_BETA.zip", "M-Film-0.2.4-camera-650D.104.zip",
                 "M-Film-camera-60D.111.zip", "mfilm-0.2.5-tables.zip", "M-Film-0.2.4-tables.zip",
                 "mfilm-6d-116-0.2.5-nodark.zip", "notes.zip"]
        for f in files:
            (d / f).write_bytes(f.encode())
        r = subprocess.run([sys.executable, str(ROOT / "ml-dev/filmos/web/dl.py"), str(d), "v0.2.5"],
                           capture_output=True, text=True)
        check("dl.py runs", r.returncode, 0)
        idx = json.loads((d / "index.json").read_text(encoding="utf-8")) if r.returncode == 0 else {"zips": {}}
        check("dl.py lists the cameras, new and old names", {p: z["name"] for p, z in idx["zips"].items()},
              {"EOSM.202": "mfilm-eosm-202-0.2.5.zip", "EOSM2.103": "mfilm-eosm2-103-0.2.5_BETA.zip",
               "650D.104": "M-Film-0.2.4-camera-650D.104.zip", "60D.111": "M-Film-camera-60D.111.zip"})
        (d / "M-Film-0.2.4-camera-EOSM.202.zip").write_bytes(b"old")
        r = subprocess.run([sys.executable, str(ROOT / "ml-dev/filmos/web/dl.py"), str(d), "v0.2.5"],
                           capture_output=True, text=True)
        check("dl.py stops at two zips for one camera", r.returncode != 0 and "two zips for EOSM.202" in r.stderr, True)

    # the page: the same reading, in site/assets/js/releases.js
    node = shutil.which("node")
    if not node:
        check("node, for site/assets/js/releases.js", "missing", "found")
    else:
        # a release as 0.2.5's will be: the tables and the -nodark builds first, then every camera's zip
        release = ["mfilm-0.2.5-tables.zip", "mfilm-6d-116-0.2.5-nodark.zip",
                   "mfilm-1300d-110-0.2.5-nodark_BETA.zip"] + sorted(names.values())
        assets = [{"name": n, "browser_download_url": "https://example.invalid/" + n} for n in release]
        r = subprocess.run([node, str(ROOT / "ml-dev/filmos/web/zipnametest.mjs")],
                           input=json.dumps({"cases": cases, "assets": assets, "platforms": sorted(names)}),
                           capture_output=True, text=True, encoding="utf-8")
        sys.stdout.write(r.stdout)
        if r.stderr:
            sys.stdout.write(r.stderr)
        check("site/assets/js/releases.js agrees", r.returncode, 0)

    print(f"{fails} failed" if fails else "all ok")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
