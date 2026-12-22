#!/usr/bin/env python3
"""The cameras' zips on mfilm.app, for the install page's "Install onto the card" (docs/easy-install.md).

GitHub's release downloads can't be fetched by a web page (no CORS), so the pages workflow copies the
newest release's zips into site/dl/ and this writes their list next to them:

  dl/index.json   {"tag": "v0.2.3", "zips": {"650D.104": {"name": ..., "size": ..., "sha256": ...}, ...}}

The page fetches the zip from dl/, checks its SHA-256 against this list, and writes it onto the card.

  python3 ml-dev/filmos/web/dl.py <dir with the zips> <tag>
"""

import hashlib
import json
import sys
from pathlib import Path

# the zips' names, new (mfilm-eosm-202-0.2.5.zip) and old (M-Film-0.2.4-camera-EOSM.202.zip): ml-dev/tools/zipname.py
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import zipname  # noqa: E402


def main():
    d, tag = Path(sys.argv[1]), sys.argv[2]
    zips = {}
    for f in sorted(d.glob("*.zip")):
        z = zipname.parse(f.name)
        if not z or z["kind"] != "camera" or z["variant"]:     # the tables, and builds for testers, aren't installed
            continue
        if z["platform"] in zips:
            sys.exit(f"two zips for {z['platform']} in {d}: {zips[z['platform']]['name']} and {f.name}")
        zips[z["platform"]] = {"name": f.name, "size": f.stat().st_size,
                               "sha256": hashlib.sha256(f.read_bytes()).hexdigest()}
    if not zips:
        sys.exit(f"no camera zips in {d}")
    (d / "index.json").write_text(json.dumps({"tag": tag, "zips": zips}, indent=1) + "\n", encoding="utf-8")
    print(f"{len(zips)} camera zips of {tag} in {d}")


if __name__ == "__main__":
    main()
