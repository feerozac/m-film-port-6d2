#!/usr/bin/env python3
"""M-Film Darkroom: develop your rolls on the computer.

A small local web app. It reads an SD card (or any copy of one), finds the
rolls the camera logged (DCIM/*/ROLL_nnn.TXT), and develops each frame's CR2
through the same C darkroom the camera runs (ml-dev/filmos/sim/devtest), so
the prints match the camera's - just minutes instead of half an hour, and no
battery spent. The camera's card state is never written: the camera still
sees the roll as undeveloped, and you can develop there too.

    ./darkroom.sh            builds the engine if needed and opens the app
    python3 app.py           the same, if the engine is already built

Everything stays on this computer: the server listens on 127.0.0.1 only.
"""

import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import zipfile
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent
ENGINE = REPO / "ml-dev" / "filmos" / "sim" / "out" / "devtest"
FILMS_BIN = ENGINE.parent / "FOSFILMS.BIN"     # the films beyond the built-in eight
TABLES = HERE / ".tables"
PORT = 8977


def engine_env(**extra):
    env = os.environ.copy()
    env["FOS_FILMS"] = str(FILMS_BIN)
    env.update(extra)
    return env

# ---------------------------------------------------------------- films

def load_films():
    """key -> dict(name, iso, kind) from the repo's film list; {} if that fails."""
    try:
        sys.path.insert(0, str(REPO / "ml-dev" / "films"))
        from films import FILMS  # noqa: PLC0415
        return {k: dict(name=f["name"], iso=f["iso"], kind=f.get("kind", "neg")) for k, f in FILMS.items()}
    except Exception as e:  # the app still works, with bare film keys
        print(f"films.py not readable ({e}); showing film keys only", file=sys.stderr)
        return {}


FILMS = load_films()

# ---------------------------------------------------------------- the card

FRAME_RE = re.compile(r"^(\d+)\s+(\S+\.(?:CR2|cr2))\s+(\d{4}-\d{2}-\d{2} \d{2}:\d{2}):\d{2}\s+f/(\S+)")


def parse_roll(path):
    """One ROLL_nnn.TXT -> dict; None if it isn't a roll log."""
    roll = dict(log=str(path), roll=0, film="", exposures=0, loaded="", frames=[], rewound=False)
    try:
        text = path.read_text(errors="replace")
    except OSError:
        return None
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("roll ="):
            roll["roll"] = int(line.split("=")[1])
        elif line.startswith("film ="):
            roll["film"] = line.split("=")[1].strip()
        elif line.startswith("exposures ="):
            roll["exposures"] = int(line.split("=")[1])
        elif line.startswith("loaded ="):
            roll["loaded"] = line.split("=", 1)[1].strip()
        elif line.startswith("# rewound"):
            roll["rewound"] = True
        else:
            m = FRAME_RE.match(line)
            if m:
                roll["frames"].append(dict(no=int(m.group(1)), file=m.group(2),
                                           time=m.group(3), fstop=m.group(4)))
    return roll if roll["film"] and roll["frames"] else None


def find_cards():
    """Mounted volumes that look like a camera card (have a DCIM folder)."""
    cards = []
    for root in (Path("/Volumes"), Path("/media") / os.environ.get("USER", ""), Path("/run/media") / os.environ.get("USER", "")):
        if not root.is_dir():
            continue
        try:
            for v in sorted(root.iterdir()):
                try:
                    if (v / "DCIM").is_dir():
                        cards.append(str(v))
                except OSError:
                    pass
        except OSError:
            pass
    return cards


def locate_raw(raws, name):
    """The log's name, or Canon's own name for the same frame - the camera's
    darkroom's rule (fos_lab.c try_frame_prefixes): in Adobe RGB the name's
    first letter is '_' (IMG_0012 -> _MG_0012, a user prefix ABCD0012 ->
    _BCD0012), and some bodies write IMG_/_MG_ whatever the set prefix. So,
    keeping the frame number: the first letter '_', then Canon's own two."""
    name = name.upper()
    p = raws.get(name)
    if p or len(name) != 12 or name[8] != ".":
        return p
    for prefix in ("_" + name[1:4], "IMG_", "_MG_"):
        p = raws.get(prefix + name[4:])
        if p:
            return p
    return None


def scan_card(card):
    """Every roll on the card, newest first, each frame located on disk."""
    card = Path(card).expanduser()
    dcim = card / "DCIM"
    if not dcim.is_dir():
        raise FileNotFoundError(f"no DCIM folder in {card}")
    raws = {}
    for folder in sorted(dcim.iterdir()):
        if folder.is_dir():
            for f in folder.iterdir():
                if f.suffix.lower() == ".cr2":
                    raws[f.name.upper()] = f
    rolls = []
    for log in sorted(dcim.glob("*/ROLL_*.TXT")) + sorted(dcim.glob("*/roll_*.txt")):
        r = parse_roll(log)
        if not r:
            continue
        film = FILMS.get(r["film"], {})
        r["film_name"] = film.get("name", r["film"])
        r["iso"] = film.get("iso", 0)
        r["kind"] = film.get("kind", "neg")
        found = 0
        for fr in r["frames"]:
            p = locate_raw(raws, fr["file"])
            fr["path"] = str(p) if p else ""
            found += 1 if p else 0
        r["found"] = found
        rolls.append(r)
    rolls.sort(key=lambda r: r["roll"], reverse=True)
    return rolls


def card_push(card):
    """The camera's own Push process setting, as the develop default."""
    cfg = Path(card).expanduser() / "ML" / "SETTINGS" / "FILMOS.CFG"
    try:
        for line in cfg.read_text(errors="replace").splitlines():
            if "filmroll.push" in line and "=" in line:
                return max(0, min(2, int(line.split("=")[1])))
    except (OSError, ValueError):
        pass
    return 0

def read_exif(path):
    """Shutter, shooting ISO and focal length from the CR2's EXIF (a CR2 is a
    little-endian TIFF, its IFDs near the start); {} when anything about the
    file is unexpected - the contact strip then just shows less."""
    try:
        with open(path, "rb") as f:
            data = f.read(65536)
        if data[:4] != b"II*\0":
            return {}
        def u16(o): return int.from_bytes(data[o:o + 2], "little")
        def u32(o): return int.from_bytes(data[o:o + 4], "little")
        def entries(off):
            for i in range(u16(off)):
                e = off + 2 + 12 * i
                yield u16(e), u16(e + 2), e + 8      # tag, type, value offset
        def rational(vo):
            p = u32(vo)
            return u32(p), u32(p + 4)
        exif_off = next((u32(vo) for tag, typ, vo in entries(u32(4)) if tag == 0x8769), 0)
        if not exif_off:
            return {}
        out = {}
        for tag, typ, vo in entries(exif_off):
            if tag == 0x829A and typ == 5:           # ExposureTime
                n, d = rational(vo)
                if n and d:
                    out["shutter"] = (f"1/{round(d / n)}" if n < d
                                      else f"{n // d}s" if n % d == 0 else f"{n / d:.1f}s")
            elif tag == 0x8827 and typ == 3:         # ISOSpeedRatings
                out["iso"] = u16(vo)
            elif tag == 0x920A and typ == 5:         # FocalLength
                n, d = rational(vo)
                if d:
                    out["flen"] = f"{round(n / d)}mm"
        return out
    except Exception:
        return {}

# ---------------------------------------------------------------- the job

job = dict(running=False, roll=0, film="", film_iso=0, push=0, done=0, total=0,
           current="", out="", errors=[], prints=[])
job_lock = threading.Lock()


def make_tables():
    """The films' colour tables, from this repo's own film list (0.3 s)."""
    if TABLES.is_dir():
        shutil.rmtree(TABLES)
    TABLES.mkdir(parents=True)
    subprocess.run([str(ENGINE), "-T", str(TABLES)], check=True, env=engine_env())


def develop_roll(roll, push, outdir):
    short = re.sub(r"[^A-Za-z0-9]+", "", roll["film_name"].split(" ", 1)[-1]) or roll["film"]
    out = Path(outdir).expanduser() / f"Roll {roll['roll']:03d} {short}"
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy(roll["log"], out / Path(roll["log"]).name)
    with job_lock:
        job.update(running=True, roll=roll["roll"], film=roll["film_name"],
                   film_iso=roll["iso"], push=push, done=0,
                   total=len([f for f in roll["frames"] if f["path"]]),
                   current="", out=str(out), errors=[], prints=[])
    try:
        for fr in roll["frames"]:
            if not fr["path"]:
                with job_lock:
                    job["errors"].append(f"frame {fr['no']}: {fr['file']} is not on the card")
                continue
            name = f"{roll['roll']:03d}-{fr['no']:02d}.jpg"
            with job_lock:
                job["current"] = f"frame {fr['no']} · {fr['file']}"
            env = engine_env(FOS_LUT_DIR=str(TABLES), FOS_SIZE="2", FOS_JPEG=str(out / name),
                             FOS_PUSH=str(push), FOS_FRAME=str(fr["no"]),
                             FOS_DATE=fr["time"], FOS_FSTOP=fr["fstop"])
            with tempfile.NamedTemporaryFile(suffix=".fop", delete=False) as t:
                fop = t.name
            try:
                p = subprocess.run([str(ENGINE), "-f", roll["film"], fr["path"], fop],
                                   env=env, capture_output=True, text=True, timeout=300)
                if p.returncode != 0:
                    err = (p.stderr or p.stdout).strip().splitlines()
                    with job_lock:
                        job["errors"].append(f"frame {fr['no']}: {err[-1] if err else 'failed'}")
                else:
                    with job_lock:
                        job["done"] += 1
                        job["prints"].append(dict(name=name, no=fr["no"], time=fr["time"],
                                                  fstop=fr["fstop"], **read_exif(fr["path"])))
            finally:
                try:
                    os.unlink(fop)
                except OSError:
                    pass
    except Exception as e:
        with job_lock:
            job["errors"].append(str(e))
    finally:
        with job_lock:
            job.update(running=False, current="")

# ---------------------------------------------------------------- the server

PAGE = r"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>M-Film Darkroom</title>
<style>
:root { --bg:#16100e; --panel:#221813; --ink:#e8ddd2; --dim:#a08d7c; --red:#c8401e; --amber:#e0a458; }
* { box-sizing:border-box; margin:0; }
body { background:var(--bg); color:var(--ink); font:15px/1.5 -apple-system,"Segoe UI",sans-serif; padding:24px; max-width:1100px; margin:0 auto; }
h1 { font-size:22px; letter-spacing:.14em; font-weight:600; }
h1 small { color:var(--red); letter-spacing:.2em; }
p.sub { color:var(--dim); margin:4px 0 20px; }
.bar { display:flex; gap:10px; flex-wrap:wrap; margin-bottom:22px; }
input[type=text] { flex:1; min-width:240px; background:var(--panel); color:var(--ink); border:1px solid #3a2c22; border-radius:8px; padding:10px 12px; font-size:15px; }
button { background:var(--red); color:#fff; border:0; border-radius:8px; padding:10px 18px; font-size:15px; cursor:pointer; }
button:disabled { opacity:.45; cursor:default; }
button.quiet { background:#3a2c22; }
.roll { background:var(--panel); border:1px solid #3a2c22; border-radius:12px; padding:16px 18px; margin-bottom:14px; }
.roll .head { display:flex; gap:14px; align-items:baseline; flex-wrap:wrap; }
.roll b { font-size:17px; }
.roll .film { color:var(--amber); }
.roll .meta { color:var(--dim); font-size:13px; }
.roll .act { display:flex; gap:10px; align-items:center; margin-top:10px; flex-wrap:wrap; }
select { background:#3a2c22; color:var(--ink); border:0; border-radius:8px; padding:8px 10px; font-size:14px; }
.warn { color:var(--amber); font-size:13px; }
.err { color:#e07050; font-size:13px; white-space:pre-wrap; }
#prog { display:none; background:var(--panel); border:1px solid #3a2c22; border-radius:12px; padding:16px 18px; margin-bottom:14px; }
.track { background:#0f0a08; border-radius:6px; height:10px; overflow:hidden; margin:10px 0; }
.fill { background:var(--red); height:100%; width:0; transition:width .3s; }
.grid { display:grid; grid-template-columns:repeat(auto-fill,minmax(150px,1fr)); gap:10px; margin-top:12px; }
.grid img { width:100%; border-radius:6px 6px 0 0; display:block; }
.pr { background:#0f0a08; border-radius:6px; }
.pr .row { display:flex; justify-content:space-between; align-items:center; padding:4px 8px 0; }
.pr .row span { color:var(--ink); font-size:12px; }
.pr .exp { color:var(--dim); font-size:11px; padding:1px 8px 5px; letter-spacing:.02em; }
a.save { color:var(--amber); font-size:12px; text-decoration:none; }
a.save:hover { text-decoration:underline; }
.saveall { margin-top:10px; }
.out { color:var(--dim); font-size:13px; word-break:break-all; }
.empty { color:var(--dim); padding:30px 0; text-align:center; }
a { color:var(--amber); }
#view { display:none; position:fixed; inset:0; background:rgba(12,7,5,.96); z-index:10; flex-direction:column; align-items:center; justify-content:center; gap:14px; }
#view.on { display:flex; }
#view img { max-width:92vw; max-height:80vh; border-radius:8px; box-shadow:0 10px 60px rgba(0,0,0,.7); }
#view .vbar { display:flex; gap:18px; align-items:center; color:var(--dim); font-size:14px; }
#view .vbar b { color:var(--ink); font-weight:500; }
.vbtn { background:#3a2c22; color:var(--ink); border:0; border-radius:8px; padding:8px 16px; font-size:18px; cursor:pointer; line-height:1; }
.vbtn:disabled { opacity:.3; cursor:default; }
#vclose { position:absolute; top:18px; right:22px; background:none; border:0; color:var(--dim); font-size:26px; cursor:pointer; }
@media (max-width:600px) { #view img { max-height:70vh; } }
</style></head><body>
<h1>M-FILM <small>DARKROOM</small></h1>
<p class="sub">Develop your rolls on this computer - the same darkroom the camera runs, minutes instead of half an hour.</p>
<div class="bar">
  <input id="card" type="text" placeholder="the SD card, e.g. /Volumes/EOS_DIGITAL">
  <button id="scan">Look on the card</button>
</div>
<div id="prog"></div>
<div id="rolls"><div class="empty">Put the card in (or point at a copied card folder) and press &ldquo;Look on the card&rdquo;.</div></div>
<div id="view">
  <button id="vclose" title="close (Esc)">&times;</button>
  <img id="vimg" alt="">
  <div class="vbar">
    <button class="vbtn" id="vprev" title="previous (&larr;)">&lsaquo;</button>
    <span><b id="vname"></b> &middot; <span id="vcount"></span></span>
    <a class="save" id="vsave" href="#" download>Save</a>
    <button class="vbtn" id="vnext" title="next (&rarr;)">&rsaquo;</button>
  </div>
</div>
<script>
const $ = s => document.querySelector(s);
let rolls = [], defPush = 0, polling = null, lastPrints = [], vIdx = -1;

$('#card').value = localStorage.getItem('card') || '/Volumes/EOS_DIGITAL';

async function api(path, body) {
  const r = await fetch(path, body ? {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify(body)} : {});
  const j = await r.json();
  if (!r.ok) { const e = new Error(j.error || r.statusText); e.cards = j.cards; throw e; }
  return j;
}

function esc(s) { return s.replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); }

function show() {
  if (!rolls.length) { $('#rolls').innerHTML = '<div class="empty">No rolls on this card yet - shoot one first.</div>'; return; }
  $('#rolls').innerHTML = rolls.map((r, i) => `
    <div class="roll">
      <div class="head">
        <b>Roll ${String(r.roll).padStart(3,'0')}</b>
        <span class="film">${esc(r.film_name)}</span>
        <span class="meta">${r.frames.length} of ${r.exposures} frames · loaded ${esc(r.loaded)}${r.rewound ? ' · rewound' : ' · still in the camera'}</span>
      </div>
      ${r.found < r.frames.length ? `<div class="warn">${r.frames.length - r.found} frame(s) listed in the log are not on the card.</div>` : ''}
      <div class="act">
        <label class="meta">Push</label>
        <select id="push${i}">
          <option value="0" ${defPush==0?'selected':''}>none</option>
          <option value="1" ${defPush==1?'selected':''}>+1 stop</option>
          <option value="2" ${defPush==2?'selected':''}>+2 stops</option>
        </select>
        <button onclick="develop(${i})" ${r.found ? '' : 'disabled'}>Develop ${r.found} frames</button>
      </div>
    </div>`).join('');
}

async function scan(tried) {
  const card = $('#card').value.trim();
  localStorage.setItem('card', card);
  $('#rolls').innerHTML = '<div class="empty">Looking&hellip;</div>';
  try {
    const j = await api('/api/scan', {card});
    rolls = j.rolls; defPush = j.push;
    show();
  } catch (e) {
    if (e.cards && e.cards.length && !tried) {   // a card is mounted elsewhere - use it
      $('#card').value = e.cards[0];
      return scan(true);
    }
    const extra = e.cards && e.cards.length
      ? `<br>Cards found: ${e.cards.map(esc).join(', ')}` : '';
    $('#rolls').innerHTML = `<div class="empty err">${esc(e.message)}${extra}</div>`;
  }
}

async function develop(i) {
  const r = rolls[i];
  try {
    await api('/api/develop', {card: $('#card').value.trim(), roll: r.roll, push: +$(`#push${i}`).value});
    poll();
  } catch (e) { alert(e.message); }
}

async function poll() {
  if (polling) return;
  polling = setInterval(async () => {
    const j = await api('/api/progress');
    lastPrints = j.prints;
    const p = $('#prog');
    p.style.display = 'block';
    const pct = j.total ? Math.round(100 * j.done / j.total) : 0;
    const ei = j.film_iso << j.push;
    p.innerHTML = `
      <b>Roll ${String(j.roll).padStart(3,'0')}</b> <span class="film">${esc(j.film)}</span>
      <span class="meta">${j.film_iso ? `ISO ${j.film_iso}` : ''}${j.push ? ` · pushed +${j.push} (EI ${ei})` : ''}</span>
      <span class="meta">${j.running ? esc(j.current) : (j.done ? 'developed' : '')}</span>
      <div class="track"><div class="fill" style="width:${pct}%"></div></div>
      <div class="meta">${j.done} of ${j.total} prints</div>
      ${j.errors.length ? `<div class="err">${j.errors.map(esc).join('\n')}</div>` : ''}
      <div class="out">saved in ${esc(j.out)}</div>
      <div class="grid">${j.prints.map((pr, k) => { const u = '/api/print/' + encodeURIComponent(pr.name); return `
        <div class="pr">
          <a href="${u}" onclick="return openView(${k})"><img src="${u}"></a>
          <div class="row"><span>#${String(pr.no).padStart(2,'0')} · ${esc((pr.time || '').slice(11))}</span><a class="save" href="${u}?dl=1" download>Save</a></div>
          <div class="exp">${esc(expLine(pr))}</div>
        </div>`; }).join('')}</div>
      ${!j.running && j.prints.length ? '<div class="saveall"><button class="quiet" onclick="location.href=\'/api/zip\'">Save all as zip</button></div>' : ''}`;
    if (!j.running) { clearInterval(polling); polling = null; }
  }, 700);
}

function expLine(pr) {
  return [pr.shutter, pr.fstop && pr.fstop !== '?' ? 'f/' + pr.fstop : null,
          pr.iso ? 'ISO ' + pr.iso : null, pr.flen].filter(Boolean).join(' · ');
}

function openView(i) {
  vIdx = i;
  viewShow();
  return false;               // the thumbnail link stays a plain link without JS
}

function viewShow() {
  const pr = lastPrints[vIdx];
  if (!pr) return;
  const u = '/api/print/' + encodeURIComponent(pr.name);
  $('#vimg').src = u;
  $('#vname').textContent = pr.name;
  const exp = expLine(pr);
  $('#vcount').textContent = `frame ${vIdx + 1} of ${lastPrints.length}` + (exp ? ` · ${exp}` : '');
  $('#vsave').href = u + '?dl=1';
  $('#vprev').disabled = vIdx <= 0;
  $('#vnext').disabled = vIdx >= lastPrints.length - 1;
  $('#view').classList.add('on');
}

function viewStep(d) {
  const i = vIdx + d;
  if (i >= 0 && i < lastPrints.length) { vIdx = i; viewShow(); }
}

function viewClose() { $('#view').classList.remove('on'); }

$('#vprev').onclick = () => viewStep(-1);
$('#vnext').onclick = () => viewStep(1);
$('#vclose').onclick = viewClose;
$('#view').onclick = e => { if (e.target.id === 'view') viewClose(); };
document.addEventListener('keydown', e => {
  if (!$('#view').classList.contains('on')) return;
  if (e.key === 'ArrowLeft') viewStep(-1);
  else if (e.key === 'ArrowRight') viewStep(1);
  else if (e.key === 'Escape') viewClose();
});

$('#scan').onclick = scan;
api('/api/progress').then(j => { if (j.running || j.prints.length) poll(); });
</script></body></html>
"""


class Handler(BaseHTTPRequestHandler):
    def _json(self, obj, code=200):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _cross_site(self):
        sfs = self.headers.get("Sec-Fetch-Site")
        return sfs is not None and sfs not in ("same-origin", "none")

    def do_GET(self):
        if self.path == "/":
            body = PAGE.encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/api/progress":
            with job_lock:
                self._json(dict(job))
        elif self.path.startswith("/api/print/"):
            name, _, query = self.path[len("/api/print/"):].partition("?")
            name = os.path.basename(name)
            with job_lock:
                out = job["out"]
            p = Path(out) / name
            if not out or not p.is_file() or p.suffix != ".jpg":
                self._json(dict(error="no such print"), 404)
                return
            data = p.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "image/jpeg")
            self.send_header("Content-Length", str(len(data)))
            if query == "dl=1":
                self.send_header("Content-Disposition", f'attachment; filename="{name}"')
            self.end_headers()
            self.wfile.write(data)
        elif self.path == "/api/zip":
            with job_lock:
                out, prints, running = job["out"], list(job["prints"]), job["running"]
            if not out or not prints or running:
                self._json(dict(error="no finished roll to save"), 404)
                return
            buf = io.BytesIO()
            with zipfile.ZipFile(buf, "w", zipfile.ZIP_STORED) as z:
                for pr in prints:
                    name = pr["name"]
                    p = Path(out) / name
                    if p.is_file():
                        z.write(p, name)
            data = buf.getvalue()
            self.send_response(200)
            self.send_header("Content-Type", "application/zip")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Content-Disposition", f'attachment; filename="{Path(out).name}.zip"')
            self.end_headers()
            self.wfile.write(data)
        else:
            self._json(dict(error="not found"), 404)

    def do_POST(self):
        if self._cross_site():
            self._json(dict(error="cross-site request refused"), 403)
            return
        try:
            n = int(self.headers.get("Content-Length", 0))
            req = json.loads(self.rfile.read(n) or b"{}")
        except (ValueError, json.JSONDecodeError):
            self._json(dict(error="bad request"), 400)
            return
        if self.path == "/api/scan":
            try:
                rolls = scan_card(req.get("card", ""))
                self._json(dict(rolls=rolls, push=card_push(req.get("card", ""))))
            except FileNotFoundError as e:
                cards = find_cards()
                if cards:
                    self._json(dict(error=str(e), cards=cards), 400)
                else:
                    self._json(dict(error=str(e) + " - and no mounted volume has one. Is the card "
                                    "in a card reader? (A camera on a USB cable does not show up "
                                    "as a disk.)"), 400)
            except Exception as e:
                self._json(dict(error=str(e)), 400)
        elif self.path == "/api/develop":
            with job_lock:
                if job["running"]:
                    self._json(dict(error="a roll is already developing"), 409)
                    return
            try:
                rolls = scan_card(req.get("card", ""))
                roll = next(r for r in rolls if r["roll"] == int(req.get("roll", -1)))
            except StopIteration:
                self._json(dict(error="no such roll"), 404)
                return
            except Exception as e:
                self._json(dict(error=str(e)), 400)
                return
            push = max(0, min(2, int(req.get("push", 0))))
            outdir = req.get("out") or str(Path.home() / "Pictures" / "M-Film")
            threading.Thread(target=develop_roll, args=(roll, push, outdir), daemon=True).start()
            self._json(dict(ok=True))
        else:
            self._json(dict(error="not found"), 404)

    def log_message(self, *a):
        pass


def main():
    if not ENGINE.is_file() or not FILMS_BIN.is_file():
        print(f"the engine is not built yet: run  make -C {ENGINE.parent.parent} out/devtest out/FOSFILMS.BIN",
              file=sys.stderr)
        print("(or start the app with ./darkroom.sh, which builds it)", file=sys.stderr)
        sys.exit(1)
    make_tables()
    srv = None
    for port in range(PORT, PORT + 10):
        try:
            srv = ThreadingHTTPServer(("127.0.0.1", port), Handler)
            break
        except OSError:
            print(f"port {port} is in use (the darkroom already open in another window?), trying {port + 1}",
                  file=sys.stderr)
    if not srv:
        print(f"no free port between {PORT} and {PORT + 9}; is the darkroom already running?", file=sys.stderr)
        sys.exit(1)
    url = f"http://127.0.0.1:{port}"
    print(f"M-Film Darkroom: {url}  (Ctrl-C stops it)")
    threading.Timer(0.4, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
