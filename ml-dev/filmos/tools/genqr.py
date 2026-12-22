"""The donation links as QR codes for the camera's Support panel:

    python3 genqr.py ../../donate.txt ML/DATA/FOSQR.BIN

donate.txt: up to two lines "Label URL" (lines starting with # are
ignored), and up to four "follow Name @handle", the accounts the panel
lists under the codes. With neither, no file: the panel just says thanks.

FOSQR.BIN: "FOSQ", count, then per code: label[48], url[80], its size in
modules, and the modules row by row, 8 to a byte (most significant first).
Then, if there are accounts: "FOSF", count, and per account name[16],
handle[32]; a camera from before them stops reading at the codes.
Needs segno: python3-segno on Ubuntu (setup_wsl.sh installs it), pip install segno in a venv.
"""

import struct
import sys
from pathlib import Path


def main(src, dst):
    links, follows = [], []
    for line in Path(src).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.split()[0] == "follow":
            _, name, handle = line.split(None, 2)
            follows.append((name, handle.strip()))
            continue
        label, _, url = line.rpartition(" ")
        links.append((label.strip() or "Donate", url))
    links, follows = links[:2], follows[:4]
    out = Path(dst)
    if not links and not follows:
        out.unlink(missing_ok=True)
        print(f"{src}: no links, no {out.name}")
        return
    import segno
    blob = b"FOSQ" + struct.pack("<I", len(links))
    for label, url in links:
        qr = segno.make(url, error="m", micro=False)
        rows = [list(r) for r in qr.matrix]
        n = len(rows)
        bits = [b for r in rows for b in r]
        data = bytes(sum(bits[i + k] << (7 - k) for k in range(8) if i + k < len(bits)) for i in range(0, len(bits), 8))
        blob += label.encode("ascii")[:47].ljust(48, b"\0") + url.encode("ascii")[:79].ljust(80, b"\0")
        blob += struct.pack("<I", n) + data
        print(f"  {label}: {url} ({n} x {n})")
    if follows:
        blob += b"FOSF" + struct.pack("<I", len(follows))
        for name, handle in follows:
            blob += name.encode("ascii")[:15].ljust(16, b"\0") + handle.encode("ascii")[:31].ljust(32, b"\0")
            print(f"  follow {name} {handle}")
    out.write_bytes(blob)


if __name__ == "__main__":
    main(*sys.argv[1:3])
