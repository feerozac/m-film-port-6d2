"""Develop the website's photos through the real M-Film colour tables.

    python -I ml-dev/filmos/web/photos/develop-web-photos.py --lab D:/Claude/darkrooms/lab \
        --map  C:/Users/.../mfilm-web-assets/photo-map.json \
        --arw-dir C:/Users/.../mfilm-photo-library/arw-selected \
        --v027 C:/Users/.../mfilm-photo-library/v027-developed-4x3 \
        --darkrooms C:/Users/.../mfilm-web-assets/darkrooms-034

What it makes (paths from site/, the website's root; the colour tables are read from site/fos/tables,
made by ml-dev/filmos/web/build.sh site/fos):
  assets/img/bkk/<film>.jpg, <film>-s.jpg   one Bangkok frame per film, 1600 x 1200 and 480 x 360
  assets/img/compare/<day|night>/<film>.jpg the compare RAWs through every film, plus digital.jpg (no film)
  assets/img/pshot/<film>.jpg               the PowerShot preview frame through the PowerShot films
  assets/data/photos.json                   what app.js reads (films, compare, powershot)
  assets/img/darkrooms/*.webp, shots.json   (--darkrooms) the Darkrooms 0.3.4 screenshots that exist
  photo-review.md (next to this script)     what a person still has to look at (blur, retouch, manual crops)

The develop is the in-camera darkroom's own (lab/darkroom.py: develop + grain), read from the lab folder,
which this script never writes to. Every picture is cut to 4:3 landscape: first what the photo map's
cropNote takes away ("Crop the bottom 20%", "Use the top 55% only"), then the largest 4:3 frame left,
centred. photo-overrides.json next to this script (by RAW name, "DSC05747") gives a crop by hand and boxes to blur:
  {"DSC05747": {"crop": [x0, y0, x1, y1], "blur": [[x0, y0, x1, y1], ...], "note": "..."}}
crop is in fractions of the whole frame, blur in fractions of the 4:3 picture. Also:
"anchor": {"x": 0..1, "y": 0..1} places the 4:3 frame inside the crop (default centre),
"full": true develops that RAW at full size (for a small crop), "reviewed": true clears the review line.
"""

import argparse
import json
import os
import re
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor, as_completed
from datetime import date
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

HERE = Path(__file__).resolve().parent              # ml-dev/filmos/web/photos
ROOT = HERE.parents[3] / 'site'                     # the website's root: pages and assets
assert (ROOT / 'index.html').is_file(), f'not the website root: {ROOT}'
PSHOT_FILMS = ['portra400', 'gold200', 'ektar100', 'superia400', 'hp5', 'trix400', 'cinestill800t', 'velvia50']
BIG, SMALL, CMP, PSHOT = (1600, 1200), (480, 360), (1200, 900), (960, 720)
DARKROOM_SLOTS = {   # slot in the pages: (file in the darkrooms folder, alt text)
    'rolls': ('dr-rolls-034.png', 'Darkrooms 0.3.4: the rolls on the shelf'),
    'picker': ('dr-picker-034.png', 'Darkrooms 0.3.4: choosing the film for a roll'),
    'cans': ('dr-cans-034.png', 'Darkrooms 0.3.4: the film cans'),
    'darkroom': ('dr-darkroom-034.png', 'Darkrooms 0.3.4: the darkroom'),
}

_lab = None


def lab(path, films_dir=None):
    """The lab's modules, imported once per process from its folder (read only). films_dir: the film
    stocks of the M-Film release the tables come from (its ml-dev/films, e.g. git archive v0.2.7), when
    the lab's own films.py is older; the tables' look check says if the two do not match."""
    global _lab
    if _lab is None:
        sys.dont_write_bytecode = True          # no __pycache__ in someone else's folder
        FILMS = None
        if films_dir:
            sys.path.insert(0, str(films_dir))
            before = set(sys.modules)
            from films import FILMS
            for m in set(sys.modules) - before:  # its lut.py etc. are not the lab's
                del sys.modules[m]
            sys.path.remove(str(films_dir))
        sys.path.insert(0, str(path))
        import darkroom
        import develop
        if FILMS is None:
            from films import FILMS
        _lab = (darkroom, develop, FILMS)
    return _lab


# ---------------------------------------------------------------- crops

def note_crop(note):
    """(x0, y0, x1, y1) in fractions the cropNote leaves, and what a person still has to do."""
    n = (note or '').strip()
    box = [0.0, 0.0, 1.0, 1.0]
    todo = []
    m = re.search(r'Use the (top|bottom|left|right) (half|\d+%) only', n, re.I)
    if m:
        f = 0.5 if m.group(2) == 'half' else int(m.group(2)[:-1]) / 100
        side = m.group(1).lower()
        box = {'top': [0, 0, 1, f], 'bottom': [0, 1 - f, 1, 1], 'left': [0, 0, f, 1], 'right': [1 - f, 0, 1, 1]}[side]
    for side, pct in re.findall(r'Crop the (top|bottom|left|right) (\d+)%', n, re.I):
        f = int(pct) / 100
        side = side.lower()
        if side == 'top': box[1] = max(box[1], f)
        if side == 'bottom': box[3] = min(box[3], 1 - f)
        if side == 'left': box[0] = max(box[0], f)
        if side == 'right': box[2] = min(box[2], 1 - f)
    if re.search(r'Crop to ', n): todo.append('manual crop')
    if re.search(r'retouch|crop or|crop from the bottom|crop the bottom or|crop the bottom if|crop the right edge if', n, re.I): todo.append('check crop/retouch')
    if re.search(r'plate|blur', n, re.I): todo.append('plates to blur')
    if re.search(r'phone numbers|billboard|face', n, re.I) and 'check crop/retouch' not in todo: todo.append('check text/faces')
    return box, todo


def fit43(w, h, box, anchor=None):
    """The largest 4:3 rectangle in box (fractions of w x h), in pixels; centred unless anchored."""
    x0, y0, x1, y1 = box[0] * w, box[1] * h, box[2] * w, box[3] * h
    bw, bh = x1 - x0, y1 - y0
    if bw / bh > 4 / 3:
        cw, ch = bh * 4 / 3, bh
    else:
        cw, ch = bw, bw * 3 / 4
    a = anchor or {}
    cx = x0 + (bw - cw) * a.get('x', 0.5)
    cy = y0 + (bh - ch) * a.get('y', 0.5)
    return tuple(int(round(v)) for v in (cx, cy, cx + cw, cy + ch))


def finish(img, crop, blurs, size):
    """Cut to 4:3, blur the boxes, resize."""
    im = img.crop(crop)
    for b in blurs or []:
        W, H = im.size
        r = tuple(int(round(v)) for v in (b[0] * W, b[1] * H, b[2] * W, b[3] * H))
        part = im.crop(r)
        rad = max(8, min(part.size) // 3)
        part = part.resize((max(1, part.width // 12), max(1, part.height // 12)), Image.BILINEAR).resize(part.size, Image.BILINEAR)
        im.paste(part.filter(ImageFilter.GaussianBlur(rad // 3)), r)
    return im.resize(size, Image.LANCZOS)


# ---------------------------------------------------------------- one RAW, many films (in a worker)

def develop_job(job):
    """job: lab, tables, raw, half, crop box, anchor, blurs, list of (film key or 'digital', [(path, size), ...])."""
    darkroom, develop, FILMS = lab(job['lab'], job.get('films_dir'))
    tables = darkroom.Tables(job['tables'])
    raw = job['raw']
    frame = None
    done = []
    for key, outs in job['films']:
        if key == 'digital':
            arr = develop.load_digital(raw, half=job['half'])
            img = develop.to_image(np.clip(arr, 0, 1))
        else:
            film = FILMS[key]
            if frame is None:
                frame = darkroom.open_frame(raw, half=job['half'])
            arr = darkroom.develop(frame, film, tables.table(key, film))
            if film.get('grain'):
                rng = np.random.default_rng(develop.seed_for(raw, key))
                img = develop.to_image(np.clip(develop.grain(arr.astype(np.float32) / 255, film, max(arr.shape[:2]) / develop.FULL_WIDTH, rng), 0, 1))
            else:
                img = Image.fromarray(arr)
        crop = fit43(img.width, img.height, job['box'], job.get('anchor'))
        for path, size in outs:
            Path(path).parent.mkdir(parents=True, exist_ok=True)
            finish(img, crop, job.get('blur'), tuple(size)).save(path, quality=84 if size[0] <= 600 else 86, optimize=True, progressive=True)
        done.append(key)
    return Path(raw).stem, done


# ---------------------------------------------------------------- the plan

def rel(p):
    return Path(p).resolve().relative_to(ROOT).as_posix()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--lab', required=True, help='the Darkrooms lab folder (read only)')
    ap.add_argument('--map', required=True, help='photo-map.json')
    ap.add_argument('--arw-dir', required=True)
    ap.add_argument('--v027', help='v027-developed-4x3 (b_<film>.jpg) for the films already developed')
    ap.add_argument('--tables', default=str(ROOT / 'fos/tables'))
    ap.add_argument('--films', help="the release's ml-dev/films folder (film stocks), if newer than the lab's")
    ap.add_argument('--overrides', default=str(HERE / 'photo-overrides.json'))
    ap.add_argument('--darkrooms', help='folder of the Darkrooms 0.3.4 screenshots')
    ap.add_argument('--only', help='comma list of film keys and/or compare,powershot')
    ap.add_argument('--full', action='store_true', help='develop at full size (slower); default half size')
    ap.add_argument('--workers', type=int, default=max(1, (os.cpu_count() or 2) - 1))
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()

    darkroom, develop, FILMS = lab(a.lab, a.films)
    tables = darkroom.Tables(a.tables)           # there, or say so now
    pm = json.loads(Path(a.map).read_text(encoding='utf-8'))
    ov = json.loads(Path(a.overrides).read_text(encoding='utf-8')) if Path(a.overrides).is_file() else {}
    only = set(a.only.split(',')) if a.only else None
    arw = lambda name: str(Path(a.arw_dir) / name)
    img = ROOT / 'assets/img'

    def source(entry):
        stem = Path(entry['sourceArw']).stem
        box, todo = note_crop(entry.get('cropNote'))
        o = ov.get(stem, {})
        if 'crop' in o: box = o['crop']; todo = [t for t in todo if t != 'manual crop']
        if o.get('blur'): todo = [t for t in todo if t != 'plates to blur']
        if o.get('reviewed'): todo = []
        return stem, box, o.get('anchor'), o.get('blur'), todo

    jobs, review, films_out = [], [], {}
    missing = [f['filmKey'] for f in pm['films'] if f['filmKey'] not in FILMS]
    if missing:
        raise SystemExit(f'films the lab does not know: {missing} (pass --films)')
    keys = [f['filmKey'] for f in pm['films']]
    if set(keys) != set(FILMS) or len(keys) != len(set(keys)):
        raise SystemExit(f'the photo map must have each film once: missing {sorted(set(FILMS) - set(keys))}, '
                         f'unknown {sorted(set(keys) - set(FILMS))}, twice {sorted({k for k in keys if keys.count(k) > 1})}')
    for f in pm['films']:
        tables.table(f['filmKey'], FILMS[f['filmKey']])   # the table is the one made for this look

    for f in pm['films']:
        k = f['filmKey']
        stem, box, anchor, blur, todo = source(f)
        films_out[k] = {'src': rel(img / f'bkk/{k}.jpg'), 'small': rel(img / f'bkk/{k}-s.jpg'),
                        'scene': f.get('scene'), 'time': f.get('timeOfDay'), 'raw': f['sourceArw']}
        if todo and not f.get('alreadyDeveloped'):
            review.append((k, stem, f.get('cropNote'), todo))
        if only and k not in only:
            continue
        if f.get('alreadyDeveloped'):
            films_out[k]['v027'] = True
            src = Path(a.v027 or '') / f'b_{k}.jpg'
            if not a.v027 or not src.is_file():
                raise SystemExit(f'{k}: already developed, but {src} is not there')
            if not a.dry_run:
                with Image.open(src) as im:
                    im = im.convert('RGB')
                    im.resize(BIG, Image.LANCZOS).save(img / f'bkk/{k}.jpg', quality=86, optimize=True, progressive=True)
                    im.resize(SMALL, Image.LANCZOS).save(img / f'bkk/{k}-s.jpg', quality=84, optimize=True, progressive=True)
            continue
        jobs.append(dict(raw=arw(f['sourceArw']), box=box, anchor=anchor, blur=blur,
                         films=[(k, [(str(img / f'bkk/{k}.jpg'), BIG), (str(img / f'bkk/{k}-s.jpg'), SMALL)])]))

    all_keys = [f['filmKey'] for f in pm['films']]
    compare = {}
    for entry, scene in zip(pm['compareBase'], ['day', 'night']):
        stem, box, anchor, blur, todo = source(entry)
        if todo:
            review.append((f'compare {scene}', stem, entry.get('cropNote'), todo))
        out = img / 'compare' / scene
        compare[scene] = {'raw': entry['sourceArw'], 'scene': entry.get('scene'), 'digital': rel(out / 'digital.jpg'),
                          'films': {k: rel(out / f'{k}.jpg') for k in all_keys}}
        if only and 'compare' not in only:
            continue
        keys = ['digital'] + all_keys
        for i in range(0, len(keys), 8):
            jobs.append(dict(raw=arw(entry['sourceArw']), box=box, anchor=anchor, blur=blur,
                             films=[(k, [(str(out / f'{k}.jpg'), CMP)]) for k in keys[i:i + 8]]))

    ps = pm['powershotPreview']
    stem, box, anchor, blur, todo = source(ps)
    if todo:
        review.append(('powershot', stem, ps.get('cropNote'), todo))
    pshot = {'raw': ps['sourceArw'], 'scene': ps.get('scene'), 'films': {k: rel(img / f'pshot/{k}.jpg') for k in PSHOT_FILMS}}
    if not only or 'powershot' in only:
        jobs.append(dict(raw=arw(ps['sourceArw']), box=box, anchor=anchor, blur=blur,
                         films=[(k, [(str(img / f'pshot/{k}.jpg'), PSHOT)]) for k in PSHOT_FILMS]))

    for j in jobs:
        if not Path(j['raw']).is_file():
            raise SystemExit(f'no RAW: {j["raw"]}')
        j.update(lab=a.lab, films_dir=a.films, tables=a.tables,
                 half=not (a.full or ov.get(Path(j['raw']).stem, {}).get('full')))
    n = sum(len(j['films']) for j in jobs)
    print(f'{len(jobs)} RAW jobs, {n} pictures to develop, {a.workers} workers; {len(review)} to review')
    if a.dry_run:
        for j in jobs:
            print(Path(j['raw']).name, [k for k, _ in j['films']], j['box'])
        return

    (img / 'bkk').mkdir(parents=True, exist_ok=True)
    failed = []
    with ProcessPoolExecutor(max_workers=a.workers) as ex:
        futs = {ex.submit(develop_job, j): j for j in jobs}
        for i, fut in enumerate(as_completed(futs), 1):
            j = futs[fut]
            try:
                stem, done = fut.result()
                print(f'[{i}/{len(jobs)}] {stem}: {", ".join(done)}', flush=True)
            except Exception as e:
                failed.append((Path(j['raw']).name, [k for k, _ in j['films']], repr(e)))
                print(f'[{i}/{len(jobs)}] FAILED {Path(j["raw"]).name}: {e!r}', flush=True)
    if failed:   # photos.json would point at pictures that were not made: keep the old one
        for r, ks, e in failed:
            print(f'failed: {r}: {ks}: {e}', file=sys.stderr)
        raise SystemExit(f'{len(failed)} RAW jobs failed; assets/data/photos.json left as it was')

    data = ROOT / 'assets/data'
    data.mkdir(parents=True, exist_ok=True)
    tables_ver = (Path(a.tables) / 'TABLES.txt').read_text(encoding='utf-8').splitlines()[0][:80]
    (data / 'photos.json').write_text(json.dumps({
        'generated': date.today().isoformat(), 'by': 'ml-dev/filmos/web/photos/develop-web-photos.py', 'tables': tables_ver,
        'films': films_out, 'compare': compare, 'powershot': pshot}, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')

    shots = None
    if a.darkrooms:
        shots = {}
        out = img / 'darkrooms'
        out.mkdir(parents=True, exist_ok=True)
        for slot, (name, alt) in DARKROOM_SLOTS.items():
            src = Path(a.darkrooms) / name
            if not src.is_file():
                continue
            with Image.open(src) as im:
                im = im.convert('RGB')
                if im.width > 1600:
                    im = im.resize((1600, round(im.height * 1600 / im.width)), Image.LANCZOS)
                dst = out / f'{slot}-034.webp'
                im.save(dst, quality=86, method=6)
                shots[slot] = {'src': rel(dst), 'w': im.width, 'h': im.height, 'alt': alt, 'version': '0.3.4'}
        (out / 'shots.json').write_text(json.dumps(shots, indent=1) + '\n', encoding='utf-8')

    lines = ['# Photos to look at', '', f'Made by develop-web-photos.py on {date.today().isoformat()}.',
             'Each line: what the photo map asks that a script cannot check. Fix by adding the RAW to',
             'photo-overrides.json (crop, blur boxes, or "reviewed": true) and run again with --only.', '']
    for k, stem, note, todo in review:
        lines.append(f'- **{k}** ({stem}): {", ".join(todo)}. Note: {note}')
    if not review:
        lines.append('- Nothing left: every note is handled in photo-overrides.json.')
    if a.darkrooms:
        lines += ['', '## Darkrooms screenshots', '',
                  f'- in the pages: {", ".join(shots) or "none"}',
                  f'- still mock-ups: {", ".join(s for s in DARKROOM_SLOTS if s not in shots)}']
    (HERE / 'photo-review.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print(f'done: {n} pictures; review list {HERE / "photo-review.md"}')


if __name__ == '__main__':
    main()
