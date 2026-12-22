"""What a language's text is turned into before the camera gets it, for the two scripts that are more
than one letter after another. The camera puts one sign after the next, left to right, and no more
(fos_gfx.c); so here, when the file is made:

Arabic: each letter becomes the form it takes where it stands (alone, first, middle, last: Unicode's
        presentation forms, and the lam-alef pairs). The order stays the order read: the camera
        turns a line round as it draws it, once its numbers are in.
Thai:   the marks over and under a letter become one sign that follows the letter and is drawn
        where the font puts those marks on that letter (pack.py draws them, and gives each a
        private code point; thai_clusters() here finds them).

Needs nothing but Python."""

import re
import unicodedata

# ---------------------------------------------------------------- Arabic

_FORMS = {}         # letter -> {"isolated": cp, "final": cp, "initial": cp, "medial": cp}
_LIGA = {}          # (lam, alef) -> {"isolated": cp, "final": cp}
for _cp in range(0xFE70, 0xFEFD):
    _d = unicodedata.decomposition(chr(_cp)).split()
    if len(_d) == 2 and _d[0] in ("<isolated>", "<final>", "<initial>", "<medial>"):
        _FORMS.setdefault(chr(int(_d[1], 16)), {})[_d[0][1:-1]] = chr(_cp)
    elif len(_d) == 3 and _d[1] == "0644":
        _LIGA.setdefault((chr(0x644), chr(int(_d[2], 16))), {})[_d[0][1:-1]] = chr(_cp)

TATWEEL = "\u0640"


def _is_arabic(ch):
    return "\u0600" <= ch <= "\u06FF" or "\uFE70" <= ch <= "\uFEFC"


def _transparent(ch):
    return unicodedata.category(ch) == "Mn"


def _joins_next(ch):
    """The letter joins to the one after it."""
    return ch == TATWEEL or "initial" in _FORMS.get(ch, {})


def _joins_prev(ch):
    return ch == TATWEEL or "final" in _FORMS.get(ch, {})


def arabic_forms(text):
    """The letters of text as their presentation forms, still in the order they are read."""
    out = []
    s = list(text)
    n = len(s)

    def neighbour(i, step):
        j = i + step
        while 0 <= j < n and _transparent(s[j]):
            j += step
        return s[j] if 0 <= j < n else ""

    i = 0
    while i < n:
        ch = s[i]
        if ch not in _FORMS and ch != TATWEEL:
            out.append(ch)
            i += 1
            continue
        prev = neighbour(i, -1)
        before = bool(prev) and _joins_next(prev)
        nxt = neighbour(i, 1)
        if (ch, nxt) in _LIGA:
            out.append(_LIGA[(ch, nxt)]["final" if before else "isolated"])
            i = s.index(nxt, i + 1) + 1
            continue
        after = bool(nxt) and _joins_prev(nxt)
        if ch == TATWEEL:
            out.append(ch)
        else:
            f = _FORMS[ch]
            if before and after and "medial" in f:
                out.append(f["medial"])
            elif after and "initial" in f:
                out.append(f["initial"])
            elif before and "final" in f:
                out.append(f["final"])
            else:
                out.append(f["isolated"])
        i += 1
    return "".join(out)


def arabic_attached(ch):
    """A form that joins the letter read after it: that one is drawn first, to its left, and this
    one goes on right against it (FOS_XG_ATTACH)."""
    d = unicodedata.decomposition(ch).split()
    return bool(d) and d[0] in ("<initial>", "<medial>")


_SPEC = r"%[-+ 0#]*\d*(?:\.\d+)?[a-zA-Z]"
_NUM = r"(?:%[-+ 0#]*\d*(?:\.\d+)?[dux]|\d+)(?:%%)?"
_TOKEN = re.compile(
    r"(?P<EN>" + _NUM + r"(?:[./:,]" + _NUM + r")*)"
    r"|(?P<L>" + _SPEC + r"|[A-Za-z\u00C0-\u024F\u0370-\u052F][A-Za-z0-9\u00C0-\u024F\u0370-\u052F'\-&+]*)"
    r"|(?P<R>[\u0600-\u06FF\uFE70-\uFEFC])"
    r"|(?P<N>.)", re.S)
_MIRROR = {"(": ")", ")": "(", "[": "]", "]": "[", "<": ">", ">": "<", "«": "»", "»": "«", "‹": "›", "›": "‹"}


def visual(text):
    """A line that is read right to left, in the order it is seen left to right. Numbers, Latin
    words and what printf puts in (%d, %s) keep their own order; a number after a Latin word stays
    with it ("ISO 400"), as Unicode's rules have it."""
    toks = [(m.lastgroup, m.group(0)) for m in _TOKEN.finditer(text)]
    # a number that follows a Latin word is part of what is read left to right
    strong = "R"
    kinds = []
    for kind, _ in toks:
        if kind == "EN" and strong == "L":
            kind = "L"
        elif kind in ("L", "R"):
            strong = kind
        kinds.append(kind)
    # what stands between two such is too; everything else goes with the line
    i = 0
    while i < len(toks):
        if kinds[i] != "N":
            i += 1
            continue
        j = i
        while j < len(toks) and kinds[j] == "N":
            j += 1
        left = kinds[i - 1] if i else "R"
        right = kinds[j] if j < len(toks) else "R"
        if left == "L" and right == "L":
            for k in range(i, j):
                kinds[k] = "L"
        i = j
    # units: a stretch read left to right, a number, or one sign of the line
    units = []
    i = 0
    while i < len(toks):
        if kinds[i] == "L":
            j = i
            while j < len(toks) and kinds[j] == "L":
                j += 1
            units.append("".join(t for _, t in toks[i:j]))
            i = j
        elif kinds[i] == "EN":
            units.append(toks[i][1])
            i += 1
        else:
            units.append(_MIRROR.get(toks[i][1], toks[i][1]))
            i += 1
    return "".join(reversed(units))


def arabic(text):
    """A line of Arabic as the language's file has it: every letter in its form, in the order read.
    (The camera turns a line into the order seen as it draws it, after printf has put its numbers
    in: fos_gfx.c, rtl_visual. visual() above is the same rules, for looking at a line here.)"""
    return arabic_forms(text)


# ---------------------------------------------------------------- Thai

def _thai_mark(ch):
    return ch == "\u0E31" or "\u0E34" <= ch <= "\u0E3A" or "\u0E47" <= ch <= "\u0E4E"


SARA_AM = "\u0E33"


def thai_clusters(text):
    """text as a list of pieces: a str is drawn as it is; a (base, tail) pair is a letter with the
    marks that sit on it (and sara am, which puts a mark on it as well)."""
    out = []
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        j = i + 1
        while j < n and _thai_mark(text[j]):
            j += 1
        if j < n and text[j] == SARA_AM and "\u0E01" <= ch <= "\u0E2E":
            j += 1
        if j > i + 1 and "\u0E01" <= ch <= "\u0E2E":
            out.append((ch, text[i + 1:j]))
        else:
            out.append(text[i:j])
        i = j
    return out
