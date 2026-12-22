#!/usr/bin/env python3
"""mfilm.app's sitemap.xml, for search engines: every page, each camera family's install and try page, and each
film's own page. Films come from site/assets/js/data.js and the families from site/assets/js/app.js, so a new
film or family is in the next deploy's sitemap by itself (pages.yml runs this).

  sitemap.py [site dir]      default: site; writes <site dir>/sitemap.xml
"""

import json
import re
import sys
from pathlib import Path
from xml.sax.saxutils import escape

BASE = "https://mfilm.app/"


def urls(site):
    data = (site / "assets/js/data.js").read_text(encoding="utf-8")
    films = json.loads(re.search(r"window\.MF_FILMS = (\[.*?\]);", data, re.S).group(1))
    app = (site / "assets/js/app.js").read_text(encoding="utf-8")
    block = re.search(r"const FAMILIES = \{(.*?)\n\};", app, re.S).group(1)
    families = re.findall(r"\n  (\w+): \{", block)
    if not films or not families:
        sys.exit("sitemap.py: no films or no camera families found")
    pages = sorted((p.name for p in site.glob("*.html") if p.name not in ("404.html", "film.html")),
                   key=lambda n: (n != "index.html", n))
    out = ["" if p == "index.html" else p for p in pages]
    out += [f"{page}?cam={f}" for page in ("install.html", "try.html") for f in families]
    out += [f"film.html?f={f['k']}" for f in films]
    return out


def main():
    site = Path(sys.argv[1] if len(sys.argv) > 1 else "site")
    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">']
    lines += [f"  <url><loc>{escape(BASE + u)}</loc></url>" for u in urls(site)]
    lines.append("</urlset>")
    (site / "sitemap.xml").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"sitemap.xml: {len(lines) - 3} addresses")


if __name__ == "__main__":
    main()
