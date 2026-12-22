#!/usr/bin/env python3
"""The texts the film OS shows, read out of its sources: every T("...") and N_("...") in fos_*.c
(fos_lang.h says what the two are), and the fonts each is drawn in.

    python3 extract.py              a count, and every text whose font could not be told
    python3 extract.py --list       every text, its fonts and where it stands
    python3 extract.py --template   the texts as the start of a language file (lang/<code>.txt)

A text's fonts decide which letters a language's file carries in which size (pack.py), so each has
to be told from the source:

  * the statement the text stands in names a font:   fos_text(cv, &fos_font_sm, x, y, T("..."), ...)
  * or it calls one of the functions in FUNCS below:  ui_toast(T("..."))
  * or it puts the text in a variable or a buffer, and a later statement of the same function draws
    that one:   snprintf(b, sizeof(b), T("%d left"), n);  ...  fos_text(cv, &fos_font_xs, x, y, b, ...)
  * or a comment says so:   /* i18n: md sm */   on the line before the statement, or inside it; a
    table of texts gets one before it.

Needs nothing but Python. pack.py and the tests use extract() from here."""

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
FILMOS = HERE.parent.parent
FONTS = ["xs", "sm", "md", "mdb", "lg", "xl"]          # the text fonts, in the order a language file has them

# functions that draw the texts handed to them, and the fonts they draw them in
FUNCS = {
    "ui_toast": ["sm"],
    "ui_sheet": ["lg", "sm", "md"],
    "ui_sheet3": ["lg", "sm", "md"],
    "ui_status_bar": ["xs"],
    "struct hint": ["sm"],
    "preview_caption": ["xs"],
}

# our own bytes in a text (fos_gfx.h, T_DOT ...) and the characters a language file writes for them
EXTRAS = ["·", "°", "×", "–", "—", "’", "…", "•", "‹", "›"]


def macros():
    """The macros a text may be put together from: T_DOT ... and FOS_NAME."""
    out = {}
    for name in ("fos_gfx.h", "fos.h"):
        for m in re.finditer(r'^#define\s+(T_\w+|FOS_NAME)\s+(.+?)\s*(?:/\*.*)?$', (FILMOS / name).read_text(), re.M):
            out[m.group(1)] = m.group(2)
    return out


def c_string(body):
    """The bytes of a C string literal's inside."""
    out = bytearray()
    i = 0
    simple = {"n": 10, "t": 9, "\\": 92, '"': 34, "'": 39, "0": 0}
    while i < len(body):
        c = body[i]
        if c != "\\":
            out += c.encode("utf-8")
            i += 1
            continue
        e = body[i + 1]
        if e == "x":
            m = re.match(r"[0-9a-fA-F]{1,2}", body[i + 2:])
            out.append(int(m.group(0), 16))
            i += 2 + len(m.group(0))
        elif e in simple:
            out.append(simple[e])
            i += 2
        else:
            raise ValueError("escape \\%s" % e)
    return bytes(out)


def blank_comments(src):
    """The source with its comments and the insides of its literals found: returns (code, comments),
    code being src with every comment turned to spaces (the places stay), comments a list of
    (start, text)."""
    out = list(src)
    comments = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and src[j] != c:
                j += 2 if src[j] == "\\" else 1
            i = j + 1
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            j = n if j < 0 else j + 2
            comments.append((i, src[i:j]))
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif src.startswith("//", i):
            j = src.find("\n", i)
            j = n if j < 0 else j
            comments.append((i, src[i:j]))
            for k in range(i, j):
                out[k] = " "
            i = j
        else:
            i += 1
    return "".join(out), comments


def literal_spans(code):
    """(start, end) of every string and character literal in code."""
    spans = []
    i, n = 0, len(code)
    while i < n:
        c = code[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and code[j] != c:
                j += 2 if code[j] == "\\" else 1
            spans.append((i, j + 1))
            i = j + 1
        else:
            i += 1
    return spans


def font_names(text):
    out = []
    for m in re.finditer(r"\bfos_font_(\w+)", text):
        f = m.group(1).replace("_fine", "")
        if f in FONTS and f not in out:
            out.append(f)
    return out


def func_fonts(text):
    out = []
    for name, fonts in FUNCS.items():
        if re.search(r"\b" + name.replace(" ", r"\s+") + r"\b", text):
            out += [f for f in fonts if f not in out]
    return out


def extract(files=None):
    """{ key bytes: { "fonts": [...], "where": [(file, line)], "unknown": [(file, line)] } }, in the
    order the texts come in the sources."""
    mac = macros()
    if files is None:
        files = sorted(p for p in FILMOS.glob("fos_*.c") if p.name != "fos_font.c")
    keys = {}
    for path in files:
        src = path.read_text(encoding="utf-8")
        code, comments = blank_comments(src)
        spans = literal_spans(code)
        in_lit = [False] * (len(code) + 1)
        for a, b in spans:
            for k in range(a, b):
                in_lit[k] = True
        # where statements end: a ; outside a literal. A function's end (a } in the first column)
        # ends the reach of a variable
        semis = [i for i, c in enumerate(code) if c == ";" and not in_lit[i]]
        fn_ends = [m.start() for m in re.finditer(r"^}", code, re.M)]
        notes = [(pos, re.search(r"i18n:\s*([\w\s]+?)\s*(?:\*/|$)", text).group(1).split())
                 for pos, text in comments if re.search(r"i18n:", text)]
        # a note for a whole function, before it: from there to the function's end
        fn_notes = [(pos, min([e for e in fn_ends if e > pos], default=len(code)),
                     re.search(r"i18n-fn:\s*([\w\s]+?)\s*(?:\*/|$)", text).group(1).split())
                    for pos, text in comments if re.search(r"i18n-fn:", text)]

        for m in re.finditer(r"\b(T|N_)\s*\(", code):
            if in_lit[m.start()]:
                continue
            # the literals and macros up to the closing bracket
            i = m.end()
            value = bytearray()
            ok = False
            while True:
                while code[i].isspace():
                    i += 1
                if code[i] == '"':
                    j = i + 1
                    while code[j] != '"':
                        j += 2 if code[j] == "\\" else 1
                    value += c_string(code[i + 1:j])
                    i = j + 1
                    ok = True
                    continue
                mm = re.match(r"[A-Za-z_]\w*", code[i:])
                if mm and mm.group(0) in mac:
                    sub = mac[mm.group(0)]
                    for lit in re.finditer(r'"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*)', sub):
                        if lit.group(2):
                            value += c_string(re.match(r'"(.*)"', mac[lit.group(2)]).group(1))
                        else:
                            value += c_string(lit.group(1))
                    i += mm.end()
                    ok = True
                    continue
                break
            line = code.count("\n", 0, m.start()) + 1
            if not ok or code[i] != ")":
                if m.group(1) == "T":
                    continue            # T(a variable): the text was marked where it was written
                raise SystemExit("%s:%d: N_() wants a text" % (path.name, line))

            # the statement it stands in
            s0 = max([s for s in semis if s < m.start()], default=-1) + 1
            s1 = min([s for s in semis if s > m.start()], default=len(code))
            stmt = code[s0:s1]
            fonts = font_names(stmt) or func_fonts(stmt)
            lead = s0 + len(stmt) - len(stmt.lstrip())      # where the statement's first word is
            for pos, f in notes:
                # a note inside the statement, or on its own before the statement's first word
                if s0 <= pos < s1 or (pos < lead and not code[pos:lead].strip()):
                    fonts = f
            for pos, end, f in fn_notes:
                if pos < m.start() < end and not fonts:
                    fonts = f
            if not fonts:
                # the variable or buffer the text goes into, drawn by a later statement
                var = None
                before = code[s0:m.start()]
                mv = re.search(r"\b(?:snprintf|strcpy|strncpy)\s*\(\s*([A-Za-z_]\w*)", before)
                if mv:
                    var = mv.group(1)
                else:
                    mv = re.search(r"([A-Za-z_]\w*)(?:\s*\[[^\]]*\])*\s*=(?!=)", before)
                    if mv:
                        var = mv.group(1)
                if var:
                    end = min([e for e in fn_ends if e > m.start()], default=len(code))
                    k = s1
                    while k < end:
                        nxt = min([s for s in semis if s > k], default=end)
                        st = code[k:nxt]
                        if re.search(r"\b" + var + r"\b", st):
                            fonts += [f for f in (font_names(st) or func_fonts(st)) if f not in fonts]
                        k = nxt + 1
            e = keys.setdefault(bytes(value), {"fonts": [], "where": [], "unknown": []})
            e["where"].append((path.name, line))
            if fonts:
                e["fonts"] += [f for f in fonts if f not in e["fonts"]]
            else:
                e["unknown"].append((path.name, line))
    # the films' descriptions that are not in the sources: the catalogue's, under the name on the shelf
    sys.path[:0] = [str(FILMOS / "tools"), str(FILMOS.parent / "films")]
    from catalog import DESC
    for name, desc in DESC.items():
        e = keys.setdefault(unshow(desc), {"fonts": [], "where": [], "unknown": []})
        e["where"].append(("catalog.py", name))
        if "sm" not in e["fonts"]:
            e["fonts"].append("sm")
    for e in keys.values():
        e["fonts"].sort(key=FONTS.index)
    return keys


def show(key):
    """A key as a language file writes it: our bytes as the characters they draw, a line break as \\n."""
    out = []
    for b in key:
        if 0x80 <= b <= 0x89:
            out.append(EXTRAS[b - 0x80])
        elif b == 10:
            out.append("\\n")
        else:
            out.append(chr(b))
    return "".join(out)


def unshow(text):
    """The bytes of a language file's line as the camera has them: the other way round."""
    out = bytearray()
    for ch in text.replace("\\n", "\n"):
        if ch in EXTRAS:
            out.append(0x80 + EXTRAS.index(ch))
        else:
            out += ch.encode("utf-8")
    return bytes(out)


def main():
    keys = extract()
    if "--template" in sys.argv:
        for k in keys:
            print(show(k))
            print(show(k))
            print()
        return 0
    bad = 0
    for k, e in keys.items():
        if "--list" in sys.argv:
            print("%-14s %s    %s" % (" ".join(e["fonts"]), show(k), " ".join("%s:%s" % w for w in e["where"][:3])))
        for w in e["unknown"]:
            if not e["fonts"]:
                print("%s:%d: no font known for \"%s\" (see the top of extract.py)" % (w[0], w[1], show(k)))
                bad += 1
    print("%d texts, %d words" % (len(keys), sum(len(show(k).split()) for k in keys)), file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
