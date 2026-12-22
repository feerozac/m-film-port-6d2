#!/usr/bin/env python3
"""A language's file for the card, ML/DATA/LANG/<FILE>.BIN, from its texts in lang/<code>.txt:
the translations, and the letters they need that the film OS's own fonts (fos_font.c: ASCII) do
not have, drawn for each text font. fos_lang.c says what the file looks like and reads it.

    python3 pack.py FONTS [code ...]    make lang/pack/<FILE>.BIN (all of them, or the ones named)
    python3 pack.py --check             the files in lang/pack are the ones lang/*.txt and the sources
                                        give: every text there, none changed since. Needs no fonts

FONTS is a folder with the fonts the scripts are drawn from, all SIL Open Font License 1.1, as
Google Fonts has them (github.com/google/fonts, ofl/...):
    Prompt-Medium.ttf Prompt-SemiBold.ttf                        Thai
    SofiaSans[wght].ttf SofiaSansCondensed[wght].ttf             Greek, Cyrillic
    NotoSansArabic[wdth,wght].ttf                                Arabic
    NotoSansJP[wght].ttf NotoSansSC[wght].ttf NotoSansTC[wght].ttf NotoSansKR[wght].ttf
Latin letters come from Barlow, in ../../fonts. Needs Pillow with raqm (as mkfont.py), and fontTools.

A language file (lang/<code>.txt) is pairs of lines, the English text as the sources have it and its
translation, a blank line between pairs; # starts a comment line. %d, %s and the like stay as they
are and in the same order; \\n is a line break. extract.py --template writes the English side."""

import struct
import sys
import unicodedata
from pathlib import Path

HERE = Path(__file__).resolve().parent
FILMOS = HERE.parent.parent
LANG = FILMOS / "lang"
PACK = LANG / "pack"
sys.path.insert(0, str(HERE))

import extract as ex    # noqa: E402
import shape            # noqa: E402

# code, file, the language's own name, script, right to left. The order is fos_lang.h's (Canon's menu)
LANGS = [
    ("en", "EN", "English", "latin"), ("de", "DE", "Deutsch", "latin"), ("fr", "FR", "Français", "latin"),
    ("nl", "NL", "Nederlands", "latin"), ("da", "DA", "Dansk", "latin"), ("pt", "PT", "Português", "latin"),
    ("fi", "FI", "Suomi", "latin"), ("it", "IT", "Italiano", "latin"), ("uk", "UK", "Українська", "cyrillic"),
    ("no", "NO", "Norsk", "latin"), ("sv", "SV", "Svenska", "latin"), ("es", "ES", "Español", "latin"),
    ("el", "EL", "Ελληνικά", "greek"), ("ru", "RU", "Русский", "cyrillic"), ("pl", "PL", "Polski", "latin"),
    ("cs", "CS", "Čeština", "latin"), ("hu", "HU", "Magyar", "latin"), ("ro", "RO", "Română", "latin"),
    ("tr", "TR", "Türkçe", "latin"), ("ar", "AR", "العربية", "arabic"), ("th", "TH", "ไทย", "thai"),
    ("zh-CN", "ZHCN", "简体中文", "sc"), ("zh-TW", "ZHTW", "繁體中文", "tc"), ("ko", "KO", "한국어", "kr"),
    ("ja", "JA", "日本語", "jp"),
]
CJK = ("sc", "tc", "kr", "jp")

# the text fonts: name, Barlow's file, pixels, weight, condensed
SLOTS = [
    ("xs", "Barlow-SemiBold.ttf", 13, 600, 0), ("sm", "Barlow-Medium.ttf", 16, 500, 0),
    ("md", "Barlow-Medium.ttf", 20, 500, 0), ("mdb", "Barlow-SemiBold.ttf", 20, 600, 0),
    ("lg", "Barlow-SemiBold.ttf", 27, 600, 0), ("xl", "BarlowCondensed-SemiBold.ttf", 50, 600, 1),
]
FULL = 2                # md: every letter a language uses (FOS_FONT_FULL)
NAMES_SLOT = 3          # mdb draws the languages' names in Settings
CJK_SCALE = 0.95        # a full-width sign beside Barlow's capitals

PUA0 = 0xE000           # Thai marks placed on their letter: one private code point each


def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


def specs(text):
    """The printf directives of a text, in order."""
    import re
    return [m for m in re.findall(r"%[-+ 0#]*\d*(?:\.\d+)?[a-zA-Z%]", text) if m != "%%"]


def read_lang(code):
    """{ English: translation } of lang/<code>.txt, as written there."""
    path = LANG / (code + ".txt")
    pairs = {}
    if not path.exists():
        return pairs
    block = []
    lines = path.read_text(encoding="utf-8").split("\n") + [""]
    for no, line in enumerate(lines, 1):
        if line.startswith("#"):
            continue
        if line.strip():
            block.append(line)
            continue
        if not block:
            continue
        if len(block) != 2:
            raise SystemExit("%s:%d: a pair is two lines, this has %d: %r" % (path.name, no, len(block), block[0]))
        if block[0] in pairs:
            raise SystemExit("%s:%d: twice: %r" % (path.name, no, block[0]))
        pairs[block[0]] = block[1]
        block = []
    return pairs


def texts(code, keys, strict=True):
    """[(key bytes, translation str, fonts)] for a language: what its file has for the sources'
    texts. Says what is wrong with the file; with strict, a text without a translation is."""
    pairs = read_lang(code)
    out, bad = [], []
    shown = {ex.show(k): k for k in keys}
    for english, tr in pairs.items():
        if english not in shown:
            bad.append("not a text of the film OS (any more): %r" % english)
        elif specs(english) != specs(tr):
            bad.append("%r: the translation has %s, the text %s" % (english, specs(tr), specs(english)))
        elif "%" in tr.replace("%%", "") and not specs(tr):
            bad.append("%r: a lone %% in the translation" % english)
    for k, e in keys.items():
        tr = pairs.get(ex.show(k))
        if tr is None:
            if strict:
                bad.append("no translation: %r" % ex.show(k))
            continue
        out.append((k, tr, e["fonts"]))
    return out, bad


def to_bytes(text):
    """A translation as the camera has it: our own bytes for the signs fos_font.c has, UTF-8 else."""
    return ex.unshow(text)


# ---------------------------------------------------------------- what the camera is given

def prepare(script, text, thai):
    """A translation ready for the camera: Arabic in its forms, Thai marks as their private signs.
    thai maps (base, tail) to its code point and is added to."""
    if script == "arabic":
        return shape.arabic(text)
    if script == "thai":
        out = []
        for piece in shape.thai_clusters(text):
            if isinstance(piece, str):
                out.append(piece)
            else:
                out.append(piece[0] + "\x00%s\x00%s\x01" % piece)       # resolved once the marks are drawn
                thai.setdefault(piece, None)
        return "".join(out)
    return text


def strings_part(script, items, thai_codes=None):
    """The index and the pool of a language's texts: (index bytes, pool bytes, the prepared texts)."""
    pool = bytearray()
    index = []
    seen = {}
    prepared = []
    for key, tr, fonts in items:
        h = fnv(key)
        if h in seen and seen[h] != key:
            raise SystemExit("two texts with one hash: %r and %r" % (ex.show(key), ex.show(seen[h])))
        seen[h] = key
        text = tr
        if thai_codes is not None:
            text = resolve_thai(text, thai_codes)
        prepared.append((text, fonts))
        index.append((h, len(pool)))
        pool += to_bytes(text) + b"\0"
    index.sort()
    return b"".join(struct.pack("<II", h, off) for h, off in index), pool, prepared


def resolve_thai(text, codes):
    """The marks of a prepared Thai text as the code points given them: base \\0 base \\0 tail \\1 becomes
    base + sign, or the one sign that stands for both where the letter itself changes under them."""
    import re

    def sub(m):
        whole, tail_cp = codes[(m.group(1), m.group(2))]
        return chr(tail_cp) if whole else m.group(1) + chr(tail_cp)
    return re.sub("(.)\x00.\x00([^\x01]*)\x01", sub, text)


# ---------------------------------------------------------------- drawing

def rle(values):
    """As mkfont.py: 0x00-0x7F (count-1) << 4 | value, 1..8 equal values; 0x80 | (count-1), 1..128 zeros."""
    out = bytearray()
    i, n = 0, len(values)
    while i < n:
        v = values[i]
        j = i
        if v == 0:
            while j < n and values[j] == 0 and j - i < 128:
                j += 1
            out.append(0x80 | (j - i - 1))
        else:
            while j < n and values[j] == v and j - i < 8:
                j += 1
            out.append(((j - i - 1) << 4) | v)
        i = j
    return out


class Face:
    """One font at one size: draws signs, and says which it has."""

    def __init__(self, path, size, axes=None, language=None, squeeze=1.0):
        from PIL import ImageFont
        from fontTools.ttLib import TTFont
        self.font = ImageFont.truetype(str(path), size)
        self.big = ImageFont.truetype(str(path), 512)
        if axes:
            self.font.set_variation_by_axes(axes)
            self.big.set_variation_by_axes(axes)
        self.scale = size / 512
        self.ascent = self.font.getmetrics()[0]
        self.cmap = TTFont(str(path), lazy=True).getBestCmap()
        self.language = language
        self.squeeze = squeeze

    def has(self, text):
        return all(ord(c) in self.cmap for c in text)

    def image(self, text, pad=0):
        """(L image, x0, y0) of text; x0, y0 from the pen on the baseline."""
        from PIL import Image, ImageDraw
        x0, y0, x1, y1 = self.font.getbbox(text, language=self.language)
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        if not w or not h:
            return None, 0, 0
        img = Image.new("L", (w + 2 * pad, h + 2 * pad), 0)
        ImageDraw.Draw(img).text((pad - x0, pad - y0), text, font=self.font, fill=255, language=self.language)
        if self.squeeze != 1.0:
            nw = max(1, round(img.width * self.squeeze))
            img = img.resize((nw, img.height), Image.LANCZOS)
            x0 = round(x0 * self.squeeze)
        return img, x0 - pad, y0 - self.ascent - pad

    def advance(self, text):
        """In pixels, as the font has it (measured large, as mkfont.py)."""
        return self.big.getlength(text, language=self.language) * self.scale * self.squeeze


def crop(img, x0, y0):
    """The image without its empty edges: (values 0..15 row by row, w, h, x0, y0)."""
    q = img.point(lambda p: (p * 15 + 127) // 255)
    box = q.getbbox()
    if not box:
        return [], 0, 0, 0, 0
    q = q.crop(box)
    return list(q.tobytes()), q.width, q.height, x0 + box[0], y0 + box[1]


def faces_for(fonts_dir, script, code):
    """The faces a language's signs are drawn from, for each slot: Barlow first, then the script's."""
    barlow = FILMOS / "fonts"
    out = []
    for name, bfile, size, weight, cond in SLOTS:
        faces = [Face(barlow / bfile, size)]
        sofia = Face(fonts_dir / ("SofiaSansCondensed[wght].ttf" if cond else "SofiaSans[wght].ttf"), size, [weight],
                     language=code if code in ("ru", "uk", "el") else "ru")
        thai = Face(fonts_dir / ("Prompt-SemiBold.ttf" if weight >= 600 else "Prompt-Medium.ttf"), size,
                    squeeze=0.86 if cond else 1.0)
        arab = Face(fonts_dir / "NotoSansArabic[wdth,wght].ttf", size, [weight, 75 if cond else 100])
        csize = max(11, round(size * CJK_SCALE))
        cjk = {s: Face(fonts_dir / ("NotoSans%s[wght].ttf" % s.upper()), csize, [weight], squeeze=0.9 if cond else 1.0)
               for s in CJK}
        own = [cjk[script]] if script in CJK else []
        faces += own + [sofia, thai, arab] + [cjk[s] for s in ("jp", "sc", "tc", "kr") if s != script]
        out.append(faces)
    return out


def glyph(faces, ch, whole_px):
    """A sign drawn: dict(w, h, ox, oy, adv16, vals), from the first face that has it."""
    for f in faces:
        if f.has(ch):
            img, x0, y0 = f.image(ch)
            adv = f.advance(ch)
            if img is None:
                vals, w, h, ox, oy = [], 0, 0, 0, 0
            else:
                vals, w, h, ox, oy = crop(img, x0, y0)
            adv16 = int(adv) * 16 if whole_px else round(adv * 16)
            return dict(w=w, h=h, ox=ox, oy=oy, adv=adv16, vals=vals)
    raise SystemExit("no font has U+%04X %r" % (ord(ch), ch))


def thai_tail(face, base, tail):
    """The marks of a Thai letter as a sign of their own, drawn where the font puts them on that
    letter: (whole, glyph). whole: the letter changes under them (its foot goes), so the sign is
    the letter and its marks together."""
    from PIL import ImageChops
    pad = 12
    both, bx, by = face.image(base + tail, pad)
    alone, ax, ay = face.image(base, pad)
    adv_base = int(face.advance(base))
    adv_both = max(adv_base, int(face.advance(base + tail)))
    # the letter alone on the canvas of the two, so that one can be taken from the other
    from PIL import Image
    canvas = Image.new("L", both.size, 0)
    canvas.paste(alone, (ax - bx, ay - by))
    lost = ImageChops.subtract(canvas, both)
    if lost.point(lambda p: 255 if p > 40 else 0).getbbox():
        vals, w, h, ox, oy = crop(both, bx, by)
        return True, dict(w=w, h=h, ox=ox, oy=oy, adv=adv_both * 16, vals=vals)
    rest = ImageChops.subtract(both, canvas)
    vals, w, h, ox, oy = crop(rest, bx, by)
    # it is drawn after the letter: from where the pen is then
    return False, dict(w=w, h=h, ox=ox - adv_base, oy=oy, adv=(adv_both - adv_base) * 16, vals=vals)


def kern_as(ch):
    """The ASCII letter an accented Latin letter is spaced like, 0 for anything else."""
    d = unicodedata.normalize("NFD", ch)
    return ord(d[0]) if len(d) > 1 and d[0].isascii() and d[0].isalpha() else 0


# ---------------------------------------------------------------- one language

def build(fonts_dir, lang, keys, allow_missing=False):
    code, file, own_name, script = lang
    items, bad = texts(code, keys, strict=not allow_missing) if code != "en" else ([], [])
    for b in bad:
        print("%s.txt: %s" % (code, b))
    if bad and not allow_missing:
        raise SystemExit("%s: not made" % code)
    if bad:
        items = [it for it in items if specs(ex.show(it[0])) == specs(it[1])]
    faces = faces_for(fonts_dir, script, code)
    whole_px = script in ("thai", "arabic")

    # the texts as the camera gets them; Thai's marks wait for their code points
    thai = {}
    items = [(k, prepare(script, tr, thai), fonts) for k, tr, fonts in items]
    thai_codes = {}
    tails = {}          # code point -> (base, tail, whole)
    if thai:
        # one code point for each way the fonts draw a tail: the same drawing in every font is one sign
        by_look = {}
        for base, tail in sorted(thai):
            looks = []
            for faces_of in faces:
                face = next(f for f in faces_of if f.has(base + tail.replace(shape.SARA_AM, "")))
                whole, g = thai_tail(face, base, tail)
                looks.append((whole, g["w"], g["h"], g["ox"], g["oy"], g["adv"], bytes(g["vals"])))
            look = (tail, tuple(looks))
            whole = any(l[0] for l in looks)
            if whole:
                look = (base, tail)
            if look not in by_look:
                by_look[look] = PUA0 + len(by_look)
                tails[by_look[look]] = (base, tail, whole)
            thai_codes[(base, tail)] = (whole, by_look[look])
    index, pool, prepared = strings_part(script, items, thai_codes if thai else None)

    # the languages' names, each as its own language writes it
    names = []
    for c, _, name, scr in LANGS:
        names.append(shape.arabic(name) if scr == "arabic" else name)
    name_offs = []
    for n in names:
        name_offs.append(len(pool))
        pool += to_bytes(n) + b"\0"

    # which signs each font needs: beyond ASCII and our own ten
    def beyond(text):
        return {c for c in text if ord(c) > 0x7E and c not in ex.EXTRAS}
    need = [set() for _ in SLOTS]
    for text, fonts in prepared:
        cs = beyond(text)
        need[FULL] |= cs
        for i, s in enumerate(SLOTS):
            if s[0] in fonts or (script not in CJK and i < 5):
                need[i] |= cs
    for n in names:
        need[FULL] |= beyond(n)
        need[NAMES_SLOT] |= beyond(n)

    parts = []
    for i, s in enumerate(SLOTS):
        glyphs = {}
        for ch in sorted(need[i]):
            cp = ord(ch)
            if cp > 0xFFFF:
                raise SystemExit("%s: U+%X is beyond what the file can name" % (code, cp))
            if cp in tails:
                base, tail, whole = tails[cp]
                face = next(f for f in faces[i] if f.has(base))
                was_whole, g = thai_tail(face, base, tail)
                if was_whole != whole:
                    # whole in another font, not in this one: here the letter and its marks drawn together
                    img, x0, y0 = face.image(base + tail)
                    vals, w, h, ox, oy = crop(img, x0, y0)
                    g = dict(w=w, h=h, ox=ox, oy=oy, adv=max(int(face.advance(base)), int(face.advance(base + tail))) * 16, vals=vals)
                g["flags"] = 0 if whole else 1
            else:
                g = glyph(faces[i], ch, whole_px or "\uFE70" <= ch <= "\uFEFC" or "\u0E00" <= ch <= "\u0E7F")
                g["flags"] = 1 if shape.arabic_attached(ch) else 0
            if g["w"] > 255 or g["h"] > 255 or not -128 <= g["ox"] <= 127 or not -128 <= g["oy"] <= 127:
                raise SystemExit("%s: U+%04X is too large for a sign in %s" % (code, cp, s[0]))
            g["kern"] = kern_as(ch)
            glyphs[cp] = g
        bits = bytearray()
        recs = bytearray()
        codes = bytearray()
        for cp in sorted(glyphs):
            g = glyphs[cp]
            w, h, vals = g["w"], g["h"], g["vals"]
            if not w:
                # a space of some kind: a width and no rows, as the fonts' own have it
                w, h, vals = 1, 0, []
            recs += struct.pack("<IBBbbHBB", len(bits), w, h, g["ox"], g["oy"], min(g["adv"], 0xFFFF), g["kern"], g["flags"])
            codes += struct.pack("<H", cp)
            bits += rle(vals)
        parts.append((len(glyphs), codes, recs, bits))

    # the file
    HDR = 164
    body = bytearray()

    def put(data):
        while len(body) & 3:
            body.append(0)
        off = HDR + len(body)
        body.extend(data)
        return off
    o_idx = put(index)
    o_pool = put(pool)
    o_names = put(b"".join(struct.pack("<I", o) for o in name_offs))
    fonts_hdr = bytearray()
    for n, codes, recs, bits in parts:
        if not n:
            fonts_hdr += struct.pack("<IIIII", 0, 0, 0, 0, 0)
            continue
        fonts_hdr += struct.pack("<IIIII", n, put(codes), put(recs), put(bits), len(bits))
    while len(body) & 3:
        body.append(0)
    flags = 1 if script == "arabic" else 0
    tail = struct.pack("<IIIIIII", flags, len(index) // 8, o_idx, o_pool, len(pool), o_names, len(name_offs)) + fonts_hdr + body
    size = 16 + len(tail)
    blob = b"FOSL" + struct.pack("<III", 1, size, fnv(tail)) + tail
    assert len(blob) == size and len(tail) == HDR - 16 + len(body)
    return blob, dict(texts=len(items), glyphs=[p[0] for p in parts], bits=[len(p[3]) for p in parts])


# ---------------------------------------------------------------- checking what is there

def check():
    """The files in lang/pack against lang/*.txt and the sources, without drawing anything."""
    keys = ex.extract()
    bad = 0
    for lang in LANGS:
        code, file, own_name, script = lang
        path = PACK / (file + ".BIN")
        if not path.exists():
            print("%s: no %s" % (code, path.name))
            bad += 1
            continue
        b = path.read_bytes()
        if b[:4] != b"FOSL" or struct.unpack_from("<I", b, 8)[0] != len(b) or struct.unpack_from("<I", b, 12)[0] != fnv(b[16:]):
            print("%s: %s is damaged" % (code, path.name))
            bad += 1
            continue
        flags, nstr, o_idx, o_pool, pool_size = struct.unpack_from("<IIIII", b, 16)
        items, problems = texts(code, keys) if code != "en" else ([], [])
        for p in problems:
            print("%s.txt: %s" % (code, p))
        bad += len(problems)
        have = {struct.unpack_from("<I", b, o_idx + 8 * i)[0]: struct.unpack_from("<I", b, o_idx + 8 * i + 4)[0] for i in range(nstr)}
        want = {fnv(k): tr for k, tr, _ in items}
        if set(have) != set(want):
            print("%s: %s has %d texts, lang/%s.txt and the sources give %d: make it again (pack.py)"
                  % (code, path.name, len(have), code, len(want)))
            bad += 1
            continue
        if script in ("thai",):
            continue            # its marks are code points given as the file is made: compared no further
        for k, tr, _ in items:
            off = o_pool + have[fnv(k)]
            got = b[off:b.index(b"\0", off)]
            if got != to_bytes(prepare(script, tr, {})):
                print("%s: %s has another translation of %r than lang/%s.txt: make it again (pack.py)"
                      % (code, path.name, ex.show(k), code))
                bad += 1
                break
    print("%d languages checked, %d problems" % (len(LANGS), bad))
    return 1 if bad else 0


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if "--check" in sys.argv:
        return check()
    if not args:
        print(__doc__)
        return 2
    fonts_dir = Path(args[0])
    want = args[1:]
    keys = ex.extract()
    PACK.mkdir(parents=True, exist_ok=True)
    for lang in LANGS:
        if want and lang[0] not in want:
            continue
        blob, info = build(fonts_dir, lang, keys, allow_missing="--allow-missing" in sys.argv)
        (PACK / (lang[1] + ".BIN")).write_bytes(blob)
        print("%-6s %-9s %7d bytes  %3d texts  signs %s  bits %s" % (lang[0], lang[1] + ".BIN", len(blob), info["texts"],
              " ".join(str(n) for n in info["glyphs"]), " ".join(str(n) for n in info["bits"])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
