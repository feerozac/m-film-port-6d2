/* graintest: the grain the darkroom draws is the film stock's.
 *
 *   ./out/graintest
 *
 * A film stock's look gives a strength (grain) and a clump width (grain_size). The print's
 * grain has to be as strong at every clump width, its clumps as wide as Darkrooms draws them
 * -- grain_size against the frame's short side, so wider on a bigger print -- and a clump must
 * not turn into a pattern of its own (no alternation: #104).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../fos.h"
#include "../fos_dev.h"
#include "../fos_gfx.h"

/* the camera's port, as far as a test needs it: memory, which check_no_room can have run out
 * after a number of allocations, as a camera with too little free does, and what is still held */
static int alloc_left = -1, alloc_refused, alloc_live;
void *fos_port_alloc(int size)
{
    if (alloc_left == 0) { alloc_refused++; return NULL; }
    if (alloc_left > 0) alloc_left--;
    void *p = malloc(size);
    if (p) alloc_live++;
    return p;
}
void  fos_port_free(void *p) { if (p) alloc_live--; free(p); }
void  fos_port_log(const char *msg) { (void) msg; }
int   fos_port_ms(void) { return 0; }
int   fos_port_dev_cap(void) { return 0; }
void  fos_dev_test_sample(int x, int y, int v) { (void) x; (void) y; (void) v; }

#define W 720
#define H 160

static uint8_t print[H * W * 3];
static int fail;

/* the film stock's grain that lands the strength chain on 2400, which is what these checks were
 * read at */
#define STOCK_GRAIN 0.021226112f

static void ok(const char *what, int pass, const char *detail)
{
    if (!pass) fail = 1;
    printf("%s  %s%s%s\n", pass ? "ok  " : "FAIL", what, *detail ? ": " : "", detail);
}

/* Darkrooms' grain profile, read off its own prints of the same frames at 2736 x 1824 and
 * 5472 x 3648 (three film stocks at both sizes): at u = lag / clump, how much a pixel's grain
 * agrees with the one u clumps along. It is the same shape at every film stock and every size. */
static const double RHO[][2] = {
    { 0.0, 1.000 }, { 0.5, 0.887 }, { 0.667, 0.761 }, { 0.75, 0.699 }, { 1.0, 0.653 },
    { 1.333, 0.442 }, { 1.5, 0.400 }, { 2.0, 0.242 }, { 2.5, 0.104 }, { 3.0, 0.088 },
    { 3.5, 0.060 }, { 4.0, 0.039 }, { 5.0, 0.008 }, { 6.0, 0.002 }, { 8.0, 0.0 }
};

static double rho(double u)
{
    unsigned n = sizeof(RHO) / sizeof(RHO[0]);
    if (u <= RHO[0][0]) return RHO[0][1];
    for (unsigned i = 1; i < n; i++)
        if (u <= RHO[i][0])
            return RHO[i - 1][1] + (RHO[i][1] - RHO[i - 1][1]) *
                   (u - RHO[i - 1][0]) / (RHO[i][0] - RHO[i - 1][0]);
    return 0.0;
}

/* The font blob the camera reads, and what the loader has to refuse. tex_glyph and draw_glyph walk
 * a glyph's runs to the w * h pixels it claims, so a glyph pointing past its bits, or whose runs
 * cannot reach that many pixels, is read past the font: the loader has to turn both away. The
 * shipped blob is checked too, so a bound that refuses a good font is caught here rather than on a
 * camera drawing nothing. */
/* where out/FOSFONT.BIN is, from the way this was run: beside the binary */
static char font_blob[600];

static void font_checks(void)
{
    char b[200];
    static uint8_t blob[1 << 20], bad[1 << 20];
    FILE *fp = fopen(font_blob, "rb");
    if (!fp) { ok("the font blob is where the card keeps it", 0, font_blob); return; }
    int size = (int) fread(blob, 1, sizeof(blob), fp);
    fclose(fp);
    if (size == (int) sizeof(blob)) { ok("the font blob fits the buffer", 0, "1 MB or larger"); return; }

    int loaded = fos_fonts_load(blob, size);
    ok("the shipped font blob loads", loaded == 1, font_blob);
    if (!loaded) return;

    /* everything taken from the good blob is taken now: a refused blob zeroes the slot it was
     * reading and leaves the fonts after it pointing into the refused copy, so the live fonts cannot
     * be asked for offsets once a refusal has happened */
    size_t goff = (size_t) ((const uint8_t *) fos_font_xs.glyphs - blob);
    /* where xs's bits end: the glyph table starts there, so the distance is the bitmap and the
     * padding after it, not the gap to the next font, which also holds this one's glyphs, lut and
     * kerning. It is 4272 here, and the bitmap itself 4270 */
    size_t bits_xs = (size_t) ((const uint8_t *) fos_font_xs.glyphs - (const uint8_t *) fos_font_xs.bits);
    size_t lo = (size_t) ((const uint8_t *) fos_font_xs.lut - blob);
    size_t nglyphs_xs = (size_t) ((const uint8_t *) fos_font_xs.lut - (const uint8_t *) fos_font_xs.glyphs) / 8;
    struct fos_glyph *g;

    /* a glyph pointing past its bitmap */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].off = 0xFFFF;
    snprintf(b, sizeof(b), "a glyph at 0xFFFF in a %d byte bitmap", (int) bits_xs);
    int r = fos_fonts_load(bad, size);
    ok("a glyph past its bitmap is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a glyph whose runs cannot reach the pixels it claims */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].w = 255; g[1].h = 255;
    snprintf(b, sizeof(b), "a glyph claiming 255 by 255 pixels in %d bytes", (int) bits_xs);
    r = fos_fonts_load(bad, size);
    ok("a glyph whose runs cannot reach its pixels is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a glyph of no width: it never advances a column, so every reader of its runs walks off the
     * end rather than stopping. Its rows are left as they were, so this is not a space glyph, whose
     * width is the thing that is real about it */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].w = 0;
    snprintf(b, sizeof(b), "a glyph of no width and %d rows, at %d", (int) g[1].h, (int) g[1].off);
    r = fos_fonts_load(bad, size);
    ok("a glyph of no width is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a refusal that happens after nine fonts have been read: every slot has to come back zero, or
     * the fonts the live-view HUD draws through point into the blob, which the caller frees. The last
     * font's own header is 20 bytes before its bits, and its kerning count is its third word */
    memcpy(bad, blob, size);
    {
        uint32_t *hdr = (uint32_t *) (void *) ((uint8_t *) bad + (size_t) ((const uint8_t *) fos_font_lsm.bits - blob) - 20);
        hdr[2] = 0x40000;                 /* 262144 kerning pairs: not a font any camera carries */
    }
    static const struct fos_font *slots[] = { &fos_font_xs, &fos_font_sm, &fos_font_md, &fos_font_mdb,
                                             &fos_font_lg, &fos_font_xl, &fos_font_num, &fos_font_lbig,
                                             &fos_font_lname, &fos_font_lsm,
                                             &fos_font_xs_fine, &fos_font_sm_fine, &fos_font_mdb_fine };
    r = fos_fonts_load(bad, size);
    int left = 0;                        /* counted after the refusal, which is the whole point */
    for (unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) if (slots[i]->lut) left++;
    snprintf(b, sizeof(b), "refused in the last of ten fonts: %d of %d fonts still point at the blob",
             left, (int) (sizeof(slots) / sizeof(slots[0])));
    ok("a refusal leaves no font pointing at the blob", r == 0 && left == 0, b);
    fos_fonts_load(blob, size);

    /* and a lut naming a glyph the font has not got: nglyphs is one past the end of them */
    if (nglyphs_xs < 255)
    {
        memcpy(bad, blob, size);
        bad[lo] = (uint8_t) nglyphs_xs;
        snprintf(b, sizeof(b), "a lut naming glyph %d of %d", (int) nglyphs_xs, (int) nglyphs_xs);
        r = fos_fonts_load(bad, size);
        ok("a lut naming a glyph that is not there is refused", r == 0, b);
        fos_fonts_load(blob, size);
    }
    else
        ok("a lut naming a glyph that is not there is refused", 1, "skipped: this font has 255 glyphs");
}

/* the grain drawn: its strength in levels, and how much a pixel's grain agrees with the one
 * beside it (the clump's width) and with the one two along */
static void measure(int mono, int c, int level, double *strength, double *r1, double *r2)
{
    fos_dev_test_grain(print, W, H, c, W, STOCK_GRAIN, mono, level);
    double m = 0, v = 0, c1 = 0, c2 = 0;
    long n = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) m += print[3 * (y * W + x) + 1], n++;
    m /= n;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            double a = print[3 * (y * W + x) + 1] - m;
            v += a * a;
            if (x + 1 < W) c1 += a * (print[3 * (y * W + x + 1) + 1] - m);
            if (x + 2 < W) c2 += a * (print[3 * (y * W + x + 2) + 1] - m);
        }
    v /= n;
    *strength = sqrt(v);
    *r1 = c1 / (v * n);
    *r2 = c2 / (v * n);
}

/* the mean and the variance of a field's green channel */
static void mean_var(const uint8_t *p, int w, int h, double *m, double *v)
{
    double s = 0, q = 0;
    long n = (long) w * h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) s += p[3 * (y * w + x) + 1];
    s /= n;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) { double a = p[3 * (y * w + x) + 1] - s; q += a * a; }
    *m = s; *v = q / n;
}

/* A field wide enough for the large print and as tall as one: a copy of a band's rows comes back at a
 * multiple of the band's height, and the large print is 1,824 rows, so a 700 row field could not see
 * the copies at 1,024 and 1,536 rows that the review found (#236, review). */
#define WF 1832
#define FW_MAX 2736
static uint8_t platef[WF * FW_MAX * 3];

/* the grain's clump: how much a pixel agrees with the one beside it and with the one two along, and
 * with the one below and the one two below.  Both ways, because a read that steps its texture every
 * row keeps the clump along the row and loses the one down the print, and that is what a flat wall
 * then shows as banding. */
static void clump_of(const uint8_t *p, int w, int h, double m,
                     double *x1, double *x2, double *y1, double *y2)
{
    double s1 = 0, s2 = 0, t1 = 0, t2 = 0, v = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            double a = p[3 * (y * w + x) + 1] - m;
            v += a * a;
            if (x + 1 < w) s1 += a * (p[3 * (y * w + x + 1) + 1] - m);
            if (x + 2 < w) s2 += a * (p[3 * (y * w + x + 2) + 1] - m);
            if (y + 1 < h) t1 += a * (p[3 * ((y + 1) * w + x) + 1] - m);
            if (y + 2 < h) t2 += a * (p[3 * ((y + 2) * w + x) + 1] - m);
        }
    *x1 = s1 / v; *x2 = s2 / v; *y1 = t1 / v; *y2 = t2 / v;
}

/* the largest agreement the field holds with itself at any lag past the clump, along the row or down
 * the print.  The grain itself is under 0.1 there, a texture that comes back is near 1, and a row
 * that steps its texture by a pixel reads what the grain reads at its neighbour.  A sample of the
 * lines keeps the scan cheap. */
static double worst_lag(const uint8_t *p, int w, int h, int from, int to, double m, int along)
{
    int lines = along ? h : w, step = lines / 48 > 0 ? lines / 48 : 1;
    double worst = -1;
    for (int d = from; d <= to; d++)
    {
        double s = 0, a2 = 0, b2 = 0;
        if (along)
            for (int y = 0; y < h; y += step)
                for (int x = 0; x + d < w; x++)
                {
                    double a = p[3 * (y * w + x) + 1] - m, b = p[3 * (y * w + x + d) + 1] - m;
                    s += a * b; a2 += a * a; b2 += b * b;
                }
        else
            for (int x = 0; x < w; x += step)
                for (int y = 0; y + d < h; y++)
                {
                    double a = p[3 * (y * w + x) + 1] - m, b = p[3 * ((y + d) * w + x) + 1] - m;
                    s += a * b; a2 += a * a; b2 += b * b;
                }
        double c = s / sqrt(a2 * b2 + 1e-9);
        if (c > worst) worst = c;
    }
    return worst;
}

/* A row of the field against the row below it: what the plate's band seam breaks, and what the
 * plate's own height fold must not */
static double row_agree(const uint8_t *p, int w, int h, int y, double m)
{
    double s = 0, a2 = 0, b2 = 0;
    for (int x = 0; x < w; x++)
    {
        double a = p[3 * (y * w + x) + 1] - m, b = p[3 * ((y + 1) * w + x) + 1] - m;
        s += a * b; a2 += a * a; b2 += b * b;
    }
    return s / sqrt(a2 * b2 + 1e-9);
}

/* The largest agreement the field holds with itself at any lag past the clump in both directions at
 * once.  The scans along the axes cannot see a copy that comes back along a diagonal, and a band of
 * rows is the whole texture translated, so its copy of the band above it lands at a band height down
 * and the shift between their two offsets along.  A sample of the lines keeps the scan cheap, and the
 * drawn grain is scanned the same way, so the two numbers are read alike. */
static double worst_lag_2d(const uint8_t *p, int w, int h, int dxmax, int dymin, int dymax, double m)
{
    int sy = h / 16 > 0 ? h / 16 : 1, sx = w / 128 > 0 ? w / 128 : 1;
    double worst = -1;
    for (int dy = dymin; dy <= dymax; dy += 2)
        for (int dx = 8; dx <= dxmax; dx += 2)
        {
            double s = 0, a2 = 0, b2 = 0;
            for (int y = 0; y + dy < h; y += sy)
                for (int x = 0; x + dx < w; x += sx)
                {
                    double a = p[3 * (y * w + x) + 1] - m, b = p[3 * ((y + dy) * w + x + dx) + 1] - m;
                    s += a * b; a2 += a * a; b2 += b * b;
                }
            double c = s / sqrt(a2 * b2 + 1e-9);
            if (c > worst) worst = c;
        }
    return worst;
}

/* The largest agreement the field holds with itself at the lags a band's copies come back on.  A band
 * is the whole texture read with a translation and, on every other band, a reflection, so the copies of
 * the bands below it land at a multiple of the band's height and at the distance between their offsets
 * along, either way round.  Measured at the print's own width and height, at every multiple of the band,
 * step 1 in both directions, and through the same lags for the drawn grain, which is what makes the two
 * numbers comparable (#236, review). */
static int copy_at_dx, copy_at_dy;      /* where the worst lag was, for the message */
static double copy_worst(const uint8_t *p, int w, int h, int pw, int ph, int bh, double m)
{
    double worst = -1;
    int rows = ph < h ? ph : h;
    for (int dy = bh; dy + 8 <= rows; dy += bh)
        for (int dx = 8 - pw; dx <= pw - 8; dx++)
        {
            /* a sample of the columns and rows the print still has at this lag, so every lag is read
             * from as many points as any other: the far corner of the window holds a few pixels over,
             * and a correlation of those alone reads 1.000 on anything */
            int cols = pw - (dx < 0 ? -dx : dx);
            if (cols < 64 || rows - dy < 16) continue;      /* too small an overlap to read anything from */
            int sx = cols / 48 > 0 ? cols / 48 : 1, sy = (rows - dy) / 16 > 0 ? (rows - dy) / 16 : 1;
            double s = 0, a2 = 0, b2 = 0;
            for (int y = 0; y + dy < rows; y += sy)
                for (int x = dx < 0 ? -dx : 0; x + dx < pw; x += sx)
                {
                    double a = p[3 * (y * w + x) + 1] - m, b = p[3 * ((y + dy) * w + x + dx) + 1] - m;
                    s += a * b; a2 += a * a; b2 += b * b;
                }
            if (a2 < 1e-6 || b2 < 1e-6) continue;
            double c = s / sqrt(a2 * b2);
            if (c > worst) { worst = c; copy_at_dx = dx; copy_at_dy = dy; }
        }
    return worst;
}

/* The plate's checks, for one print's width.  The sizes it asks for have to fit what the camera had
 * free and reach past the print's width; its strength and its clump have to be the drawn grain's,
 * along the row and down the print both; no lag inside the print may read back as a repeat, along the
 * axes or on a diagonal; the row where two bands meet has to be the one place the clump breaks, and
 * the plate's own height edge has to meet itself; and the sums it goes into hold have to fit the cell
 * (#188, the tester's frames; #236, review). */
static void check_plate(int pw, int clump)
{
    char b[200];
    double m, v, sd, sd_d, x1, x2, y1, y2, x1d, x2d, y1d, y2d;
    int w, h, max, raw;

    fos_dev_test_plate_size(pw, 4, &w, &h);
    snprintf(b, sizeof(b), "a %d wide print at a clump of %d/256 px asks %d x %d, %.0f KB of the 1,720 the camera has",
             pw, clump, w, h, (double) (size_t) w * h * 4 * sizeof(int16_t) / 1024.0);
    ok("the plate reaches past the print's width and fits the memory",
       w >= pw && (w % 256) == 0 && (h & (h - 1)) == 0 && h >= 32
       && (long) w * h * 4 * (long) sizeof(int16_t) <= 1720 * 1024, b);

    /* the drawn grain of this print width: the reference for the strength and for both clumps */
    unsetenv("FOS_PLATE");
    unsetenv("FOS_PLATE_ORIGIN");
    fos_dev_test_plate_reset();
    fos_dev_test_grain(platef, pw, WF, clump, pw, STOCK_GRAIN, 0, 120);
    mean_var(platef, pw, WF, &m, &v);
    sd_d = sqrt(v);
    clump_of(platef, pw, WF, m, &x1d, &x2d, &y1d, &y2d);

    setenv("FOS_PLATE", "1", 1);
    setenv("FOS_PLATE_ORIGIN", "0", 1);
    fos_dev_test_plate_reset();
    fos_dev_test_grain(platef, pw, WF, clump, pw, STOCK_GRAIN, 0, 120);
    mean_var(platef, pw, WF, &m, &v);
    sd = sqrt(v);
    clump_of(platef, pw, WF, m, &x1, &x2, &y1, &y2);

    snprintf(b, sizeof(b), "plated, clump 1 px: %.2f levels against the drawn %.2f", sd, sd_d);
    ok("the plate's strength is the drawn grain's", fabs(sd - sd_d) < 0.25, b);

    snprintf(b, sizeof(b), "%.3f %.3f along against the drawn %.3f %.3f, %.3f %.3f down against %.3f %.3f",
             x1, x2, x1d, x2d, y1, y2, y1d, y2d);
    ok("the plate's clump is the drawn grain's both ways",
       fabs(x1 - x1d) < 0.06 && fabs(x2 - x2d) < 0.06 && fabs(y1 - y1d) < 0.06 && fabs(y2 - y2d) < 0.06, b);

    /* a repeat reads 1 where a texture comes back.  The tiles this replaces read 0.83 along the row
     * and 0.56 down the print, half the grain's variance coming back; nothing inside the print may */
    {
        double wr = worst_lag(platef, pw, WF, 16, pw - 64, m, 1);
        double wd = worst_lag(platef, pw, WF, 16, WF / 2, m, 0);
        double wnear = worst_lag_2d(platef, pw, WF, w / 2, 8, h - 2, m);
        int ph = pw * 2 / 3;                        /* the print these checks are read on: 720 x 480 */
        double wcp = copy_worst(platef, pw, WF, pw, ph, h, m);
        double dr, dd, dnear, dcp, md, vd;
        unsetenv("FOS_PLATE");              /* the drawn grain's own lags, for the bound to be its */
        fos_dev_test_plate_reset();
        fos_dev_test_grain(platef, pw, WF, clump, pw, STOCK_GRAIN, 0, 120);
        mean_var(platef, pw, WF, &md, &vd);
        dr = worst_lag(platef, pw, WF, 16, pw - 64, md, 1);
        dd = worst_lag(platef, pw, WF, 16, WF / 2, md, 0);
        dnear = worst_lag_2d(platef, pw, WF, w / 2, 8, h - 2, md);
        dcp = copy_worst(platef, pw, WF, pw, ph, h, md);
        snprintf(b, sizeof(b), "the worst lag past the clump: %.3f along the row and %.3f down the print"
                 ", against the drawn grain's own %.3f and %.3f", wr, wd, dr, dd);
        /* the plate may read no worse than the drawn grain itself does at a lag, which is what a
         * repeat would show as and what the estimate's own wander is worth */
        ok("no lag inside the print reads back as a repeat", wr < dr + 0.08 && wd < dd + 0.08, b);

        /* and nothing nearer than a band, along a diagonal: a band's own rows are the texture and the
         * texture's own clump is the grain's, so a copy that came back inside a band would read as the
         * pixel beside it does (#236, review) */
        snprintf(b, sizeof(b), "inside a band %.3f against the drawn grain's own %.3f, over the same %d by %d scan",
                 wnear, dnear, w / 2, h);
        ok("no copy comes back nearer than a band", wnear < dnear + 0.08, b);
        /* and the copies a band's rows leave in the bands below it, at every multiple of the band's
         * height and at the distance between the offsets along, both directions, against the drawn
         * grain through the same lags.  The first form of the offsets, the bit reversed numbers scaled
         * by 42, put a pair of bands sixteen apart at exactly 42 columns for every band, which left
         * copies of every row at (-42, 1,024) and (-126, 1,536) reading 1.000 on a flat field; a hash
         * that does not repeat and a mirrored read leave the drawn grain's own level (#236, review) */
        snprintf(b, sizeof(b), "a band's copies: %.3f at %d rows and %d columns over a print of %d rows at"
                 " every %d, against the drawn grain's own %.3f through the same lags (the drawn one's worst"
                 " at %d, %d)", wcp, copy_at_dy, copy_at_dx, ph, h, dcp, copy_at_dx, copy_at_dy);
        /* Every pair of bands is a rigid read of one texture, so one lag to a pair holds a copy of it, and
         * no arrangement of offsets or mirrors can empty that out: what they decide is where the lags
         * fall.  The bit reversed offsets scaled by 42 put a pair sixteen bands apart at 42 columns for
         * every band, so a flat field read exactly 1.000 there and the copies came as a ladder; the hash
         * and the mirrored read put the worst copy of a Large print at 0.986 there, and on a developed
         * frame, where the grain is weighted by the picture, the reviewer read the ladder's 0.288 down to
         * the grain's own 0.089.  This holds the flat field's worst off an exact repeat, and reports the
         * lag and both numbers, which is what a regression here would show in (#236, review) */
        ok("no band's copy of another is an exact repeat", wcp < 0.995, b);
    }

    /* The widest sum a plate holds is at a clump of a draw a pixel, where the blend is one draw and
     * reaches the whole of a draw's range: the one place storing it could leave its 16-bit cell.  The
     * check is on the sum the build made, before the shift that stores it.  A check on the stored
     * value alone fails at exactly 32,768 in the cell and passes a wrapped sum of any other size,
     * which is what the first form of it did (#236, review).  The cell holds the sum to 65,534, so
     * what is checked here is the fit of the taps, which is what the comment above the shift claims:
     * a table fitted to sum to anything but 256 leaves the sum wider than a draw's own range.  The
     * plate is asked for again here, the lags above having taken it away to measure the drawn. */
    setenv("FOS_PLATE", "1", 1);
    setenv("FOS_PLATE_ORIGIN", "0", 1);
    fos_dev_test_plate_reset();
    fos_dev_test_grain(platef, pw, WF, 0, pw, STOCK_GRAIN, 0, 120);
    raw = fos_dev_test_plate_raw();
    max = fos_dev_test_plate_max();
    snprintf(b, sizeof(b), "the widest sum the build made is %d, which its cell holds as %d of the 32,767 it has",
             raw, max);
    ok("the plate's sums fit the cell they go into", raw <= 32768 && max <= 32767, b);

    /* The row where two bands meet, and the row where the read runs off the plate's own height.  A
     * band is the whole texture translated, so the column offset changes at every band boundary: the
     * clump breaks there, one row to a boundary, and nowhere else.  The read's fold in the height is
     * not a break: the plate's near edge holds the draws its other edge holds, so the rows there meet
     * as the rows inside it do.  The origin is put 17 rows along, so that the two rows differ, as they
     * do on a camera, where the origin comes from the frame's seed (#236, review). */
    {
        double mp, vp, seam = 0, near = 0, inside = 0, wrap = 0;
        int nseam = 0, nnear = 0, ninside = 0, nwrap = 0;
        setenv("FOS_PLATE_ORIGIN", "0,17", 1);
        fos_dev_test_plate_reset();
        fos_dev_test_grain(platef, pw, WF, clump, pw, STOCK_GRAIN, 0, 120);
        mean_var(platef, pw, WF, &mp, &vp);
        for (int y = 0; y + 1 < WF; y++)
        {
            /* the row below y, in the band that starts there: r tells it and the two rows about it
             * apart, which is what says the break is one row thick and not a hole */
            int r = (y + 1) % h;
            double a = row_agree(platef, pw, WF, y, mp);
            if (r == 0) { seam += a; nseam++; }                     /* the boundary of two bands */
            else if (r == 1 || r == h - 1) { near += a; nnear++; }  /* the rows on either side of it */
            else if ((y + 18) % h == 0) { wrap += a; nwrap++; }     /* the read's own height edge */
            else if (y % 5 == 0) { inside += a; ninside++; }
        }
        seam /= nseam; near /= nnear; inside /= ninside; wrap /= nwrap;
        snprintf(b, sizeof(b), "%d bands over %d rows: %.3f across the %d rows where they meet, %.3f at the"
                 " rows on either side of them, %.3f inside them, and %.3f across the plate's own height edge",
                 WF / h, WF, seam, nseam, near, inside, wrap);
        /* held under the rows inside a band rather than required to break: a seam that the offsets or
         * the read fix would read at the inside value, and a check that required the break would fail
         * the day that happened (#236, review).  The copies above are what catch a seam getting worse */
        ok("the rows about the band's edge hold under the rows inside it, and read as they do",
           seam < inside + 0.1 && fabs(near - inside) < 0.1, b);
        snprintf(b, sizeof(b), "the plate's edges meet themselves down the print: %.3f across them against"
                 " %.3f inside", wrap, inside);
        ok("the plate's edges meet themselves down the print", fabs(wrap - inside) < 0.25, b);
    }

    unsetenv("FOS_PLATE");              /* the rest of the suite measures the drawn grain */
    unsetenv("FOS_PLATE_ORIGIN");
    fos_dev_test_plate_reset();
}

/* No room for the plate: the camera's own case, where the memory free is less than the plate asks
 * (the 6D's 1.7 MB against the pair's 2.07 MB), so every frame there takes this road.  At each
 * allocation the build makes, the camera says no: the grain is then drawn, byte for byte as with no
 * plate, and what the build had already got is given back.  Under ASan (graintest-san) a read of the
 * plate it let go, or one it never got, stops the test as well. */
static uint8_t room_drawn[H * W * 3], room_got[H * W * 3];
static void check_no_room(void)
{
    char b[200];
    unsetenv("FOS_PLATE");
    unsetenv("FOS_PLATE2");
    fos_dev_test_plate_reset();
    fos_dev_test_grain(room_drawn, W, H, 256, W, STOCK_GRAIN, 0, 120);

    setenv("FOS_PLATE", "8", 1);              /* the camera's sizes */
    setenv("FOS_PLATE2", "257", 1);
    setenv("FOS_PLATE_ORIGIN", "0", 1);
    int refused = 0, same = 1, held = 0, built = 0;
    for (int k = 0; k < 16; k++)
    {
        fos_dev_test_plate_reset();
        int live = alloc_live;
        alloc_left = k; alloc_refused = 0;
        fos_dev_test_grain(room_got, W, H, 256, W, STOCK_GRAIN, 0, 120);
        alloc_left = -1;
        if (!alloc_refused) { built = 1; break; }   /* the build had all it asked for */
        refused++;
        if (memcmp(room_got, room_drawn, sizeof(room_got))) same = 0;
        if (alloc_live != live) held = 1;          /* a failed build keeps nothing */
    }
    fos_dev_test_plate_reset();
    unsetenv("FOS_PLATE");
    unsetenv("FOS_PLATE2");
    unsetenv("FOS_PLATE_ORIGIN");

    snprintf(b, sizeof(b), "refused at %d of the build's allocations: %s, %s", refused,
             same ? "the drawn grain each time" : "a print not the drawn grain's",
             held ? "and memory still held" : "nothing held");
    ok("with no room for the plate, the grain is drawn and nothing is kept", built && refused > 0 && same && !held, b);
}

/* The plate the camera builds in two passes, a row of draws blended along and then seven rows down,
 * and read a run at a time by pointer, holds and gives what plate_px's 49 draws a cell and plate_at's
 * fold a cell did, to the byte: mono and colour, a draw a pixel up to the widest clump, over the
 * shadows, the mid tones and the highlights, and from the frame's own origin, so the bands' mirrored
 * reads and the wraps at the plate's width are all in it (FOS_PLATE_SLOW is the old way) */
static uint8_t fast_px[H * W * 3], slow_px[H * W * 3];
static void check_plate_fast(void)
{
    char b[200];
    static const int cs[] = { 0, 128, 384, 640 }, lv[] = { 30, 120, 220 };
    int cases = 0, differ = 0;
    setenv("FOS_PLATE", "8", 1);
    for (int m = 0; m < 2; m++)
        for (unsigned i = 0; i < sizeof(cs) / sizeof(cs[0]); i++)
            for (unsigned l = 0; l < sizeof(lv) / sizeof(lv[0]); l++)
            {
                unsetenv("FOS_PLATE_SLOW");
                fos_dev_test_plate_reset();
                fos_dev_test_grain(fast_px, W, H, cs[i], W, STOCK_GRAIN, m, lv[l]);
                setenv("FOS_PLATE_SLOW", "1", 1);
                fos_dev_test_plate_reset();
                fos_dev_test_grain(slow_px, W, H, cs[i], W, STOCK_GRAIN, m, lv[l]);
                cases++;
                if (memcmp(fast_px, slow_px, sizeof(fast_px))) differ++;
            }
    unsetenv("FOS_PLATE_SLOW");
    unsetenv("FOS_PLATE");
    fos_dev_test_plate_reset();
    snprintf(b, sizeof(b), "%d of %d prints differ", differ, cases);
    ok("the plate built in two passes and read in runs is the plate cell by cell", differ == 0, b);
}

int main(int argc, char **argv)
{
    char b[200];
    (void) argc;
    /* FOSFONT.BIN, from wherever this was run: beside the binary, or under the repository root. The
     * first that opens is the one the checks read, and whichever it settles on is printed with them,
     * so a run that cannot find the blob says which name it used */
    static char beside[600];
    static const char *cand[] = { beside, "FOSFONT.BIN", "out/FOSFONT.BIN", "ml-dev/filmos/sim/out/FOSFONT.BIN" };
    if (argv && argv[0] && strrchr(argv[0], '/'))
    {
        snprintf(beside, sizeof(beside), "%s", argv[0]);
        char *slash = strrchr(beside, '/');
        snprintf(slash + 1, sizeof(beside) - (size_t) (slash + 1 - beside), "FOSFONT.BIN");
    }
    for (unsigned i = 0; i < sizeof(cand) / sizeof(cand[0]); i++)
    {
        if (!cand[i][0]) continue;
        FILE *t = fopen(cand[i], "rb");
        if (t) { fclose(t); snprintf(font_blob, sizeof(font_blob), "%s", cand[i]); break; }
    }
    if (!font_blob[0]) snprintf(font_blob, sizeof(font_blob), "%s", cand[3]);
    static const int mono[2] = { 0, 1 };
    /* the clumps, in 1/256 of a print pixel: a draw a pixel, then a quarter of one and up */
    static const int cs[] = { 0, 64, 128, 256, 384, 512, 640 };

    /* the strength is the film stock's at every clump */
    for (int m = 0; m < 2; m++)
    {
        double s0, r1, r2, s, a1, a2;
        measure(mono[m], 0, 120, &s0, &r1, &r2);
        for (unsigned i = 1; i < sizeof(cs) / sizeof(cs[0]); i++)
        {
            measure(mono[m], cs[i], 120, &s, &a1, &a2);
            snprintf(b, sizeof(b), "%s clump of %d/256 of a pixel: %.2f levels against %.2f at a draw a pixel",
                     mono[m] ? "mono" : "colour", cs[i], s, s0);
            ok("the same strength", s > s0 * 0.85 && s < s0 * 1.15, b);
        }
    }

    /* and the clump drawn is Darkrooms': its agreement with the pixel beside it and with the one
     * two along is the profile read off Darkrooms' prints at that clump, from a quarter of a pixel
     * to a pixel and a half (#104) */
    for (unsigned i = 1; i < sizeof(cs) / sizeof(cs[0]) && cs[i] <= 384; i++)
    {
        double s, a1, a2, sd = cs[i] / 256.0;
        measure(0, cs[i], 120, &s, &a1, &a2);
        double want1 = rho(1.0 / sd), want2 = rho(2.0 / sd);
        snprintf(b, sizeof(b), "clump %.2f px: %.3f against Darkrooms' %.3f at one, %.3f against %.3f at two",
                 sd, a1, want1, a2, want2);
        ok("the clump is the one Darkrooms draws", fabs(a1 - want1) < 0.06 && fabs(a2 - want2) < 0.06, b);
    }

    /* the clumps are the film stock's: a wider one agrees more with its neighbour */
    for (int m = 0; m < 2; m++)
    {
        double s, a1, a2, prev = -1;
        /* from a clump of a third of a pixel up: below that the grain is one draw a pixel and cannot
         * be finer, so there is nothing there to widen */
        for (int c = 96; c <= 384; c += 32)
        {
            measure(mono[m], c, 120, &s, &a1, &a2);
            snprintf(b, sizeof(b), "%s, %d/256 of a pixel: %.3f (was %.3f at less)", mono[m] ? "mono" : "colour", c, a1, prev);
            ok("clumps wider with the size", a1 > prev, b);
            prev = a1;
        }
    }

    /* the weight the grain is added by is the lab's, strongest in the mid tones:
     * 160/247 at 40, 206/247 at 190 (#104, #186) */
    {
        double s40, s96, s190, d1, d2;
        measure(0, 1, 40, &s40, &d1, &d2);
        measure(0, 1, 96, &s96, &d1, &d2);
        measure(0, 1, 190, &s190, &d1, &d2);
        snprintf(b, sizeof(b), "40: %.2f, 96: %.2f, 190: %.2f levels", s40, s96, s190);
        ok("the weight is a dome over the tones", s96 > s40 * 1.4 && s96 > s190 * 1.1, b);
        snprintf(b, sizeof(b), "%.2f levels against the mid tones' %.2f, the lab's 160/247", s40, s96);
        ok("the weight over the shadows is the lab's", fabs(s40 - s96 * 160.0 / 247.0) < s96 * 0.05, b);
        snprintf(b, sizeof(b), "%.2f levels against the mid tones' %.2f, the lab's 206/247", s190, s96);
        ok("the weight at 190 is the lab's", fabs(s190 - s96 * 206.0 / 247.0) < s96 * 0.05, b);
    }

    /* and a clump is not a pattern: no alternation of the grain */
    for (int m = 0; m < 2; m++)
        for (int c = 0; c <= 768; c += 32)
        {
            double s, a1, a2;
            measure(mono[m], c, 120, &s, &a1, &a2);
            if (a2 <= -0.05)
            {
                snprintf(b, sizeof(b), "%s, %d/256 of a pixel: %.3f at two", mono[m] ? "mono" : "colour", c, a2);
                ok("no alternation", 0, b);
            }
        }
    ok("no alternation", 1, "every clump 0..1.5 pixels agrees with the one two along");

    /* the looks map: a coarser stock's grain is wider on every print, on a print a third of
     * the frame wide as wide as the stock's, and wider on a bigger print */
    {
        const struct fos_look *fast = 0, *slow = 0;
        for (int i = 0; i < fos_nlooks; i++)
        {
            if (!strcmp(fos_looks[i].key, "trix400")) fast = &fos_looks[i];
            if (!strcmp(fos_looks[i].key, "ektar100")) slow = &fos_looks[i];
        }
        if (!fast || !slow) ok("two film stocks to compare", 0, "trix400 and ektar100 are not in fos_looks");
        else
        {
            int f, s;
            f = fos_dev_test_grain_clump(fast, 1728, 3456);
            s = fos_dev_test_grain_clump(slow, 1728, 3456);
            snprintf(b, sizeof(b), "trix400 %d/256 of a pixel, ektar100 %d/256, on a third of the frame", f, s);
            ok("the coarser stock's grain is wider", f > s, b);

            int f3 = fos_dev_test_grain_clump(fast, 2592, 3456), s3 = fos_dev_test_grain_clump(slow, 2592, 3456);
            snprintf(b, sizeof(b), "large: trix400 %d/256 of a pixel, ektar100 %d/256", f3, s3);
            ok("a bigger print shows the same grain wider", f3 > f && s3 > s, b);

            /* the clump's width goes with the print's, one to one */
            snprintf(b, sizeof(b), "a third of the frame %d/256, half of it %d/256 (1.5 times)", f, f3);
            ok("in step with the print's width", (f3 * 10 > f * 14 && f3 * 10 < f * 16), b);

            snprintf(b, sizeof(b), "a print smaller than a twelfth of the frame: %d/256 of a pixel",
                     fos_dev_test_grain_clump(slow, 400, 3456));
            ok("no clump at all where the print can't show it", fos_dev_test_grain_clump(slow, 400, 3456) <= 26, b);
        }
    }

    /* The scale a frame is divided by comes from the body's own name now, and the
     * computer build has no camera configured: without the lookup every frame
     * would be divided by the fallback, the EOS M's, which is 13.9 per cent out
     * for a 6D (#132). */
    {
        ok("a 6D's name takes its own scale", fos_dev_test_white_for("Canon EOS 6D") == 15490, "15490");
        ok("an alias is the same body", fos_dev_test_white_for("Canon EOS Rebel T3i") == 13584, "the 600D's 13584");
        ok("the padding a body writes is trimmed", fos_dev_test_white_for("Canon EOS 6D    ") == 15490, "15490");
        ok("a name we do not know leaves the build's scale", fos_dev_test_white_for("Canon EOS 9D") == 0, "0");
        ok("a damaged name is not a body", fos_dev_test_white_for("Ca") == 0, "0");
    }

    /* The sensor's colours are per camera too, in the chain beside the scale, and the
     * computer build has no camera configured: the frame's name has to take it to the
     * ones its body has (#132). */
    {
        const float (*sixd)[3] = fos_dev_test_xyz_for("Canon EOS 6D");
        const float (*eosm)[3] = fos_dev_test_xyz_for("Canon EOS M");
        snprintf(b, sizeof(b), "the 6D's %.4f against the EOS M's %.4f",
                 sixd ? (double) sixd[0][0] : -1.0, eosm ? (double) eosm[0][0] : -1.0);
        ok("the frame's name takes its own sensor's colours",
           sixd && eosm && sixd[0][0] > 0.70 && eosm[0][0] > 0.65 && sixd[0][0] != eosm[0][0], b);
        ok("an unknown body leaves the build's own colours", fos_dev_test_xyz_for("Canon EOS 9D") == 0, "0");
    }

    /* the camera's folds, which the simulator never takes: the width's is a shift and a loop, so it
     * is held to the modulo over every width a print can ask for, and the height's is a mask, which
     * is the modulo only because the height is a power of two */
    {
        int bad = 0, tried = 0;
        static const int ws[] = { 256, 512, 768, 1024, 2048, 2816, 4096 };
        for (unsigned i = 0; i < sizeof(ws) / sizeof(ws[0]); i++)
            for (int x = -255; x < 6000; x++, tried++)
                if (fos_dev_test_fold_x(x, ws[i]) != ((x % ws[i]) + ws[i]) % ws[i]) bad++;
        snprintf(b, sizeof(b), "%d of %d differ from the modulo, over widths 256 to 4096", bad, tried);
        ok("the plate's fold is the modulo", bad == 0, b);
    }

    /* the same checks with the grain drawn into a plate: the camera's own pair of 256 and 285, one
     * plate on its own, and a smaller pair whose second plate, 127, is awkwardly sized as well --
     * so the one run of this test covers the plate, and CI does not have to set anything */
    check_plate(720, 256);             /* the screen print at the clump the suite is read at */
    check_plate(720, 102);             /* and at its own clump, four tenths of a pixel, where a copy
                                        * coming back would be sharpest */
    check_plate(2736, 256);            /* the large print's, which asks a wider plate */
    check_plate(2736, 1024);           /* and the large print's own clump, four pixels */
    /* Below the width Darkrooms' own smallest print comes to -- half the sensor each way, which is
     * the camera's Large -- the paper cannot resolve the grain, and a pixel averages several clumps,
     * so the grain is drawn in proportion to the print's width: a print that small used to carry as
     * much grain as the Large, which reads as coarse grain (#104, #186). Both draws come through the
     * strength the camera draws with, so the law cannot be missing there and pass here. The same
     * clump both times: only the width is under test. */
    {
        double s[2] = { 0, 0 };
        const int w[2] = { 720, 320 };
        for (int i = 0; i < 2; i++)
        {
            fos_dev_test_grain(print, w[i], H, 179, 1824, STOCK_GRAIN, 0, 120);
            double m = 0, v = 0;
            long n = 0;
            for (int y = 0; y < H; y++)
                for (int x = 0; x < w[i]; x++)
                {
                    double t = print[3 * (y * w[i] + x) + 1];
                    m += t; v += t * t; n++;
                }
            m /= n; v = v / n - m * m;
            s[i] = sqrt(v);
        }
        snprintf(b, sizeof(b), "%.2f levels at 320 against %.2f at 720, %.3f of it against the width's %.3f",
                 s[1], s[0], s[1] / s[0], 320.0 / 720.0);
        ok("a print below Darkrooms' size carries the grain its width does",
           fabs(s[1] / s[0] - 320.0 / 720.0) < 0.03, b);

        /* and the width it is measured against is the camera's Large print, in the frame's own
         * orientation: read the frame's short side where the print's width goes and every print
         * under the Large is scaled by the wrong number, which no other check here would see */
        snprintf(b, sizeof(b), "6D 3:2 %d and %d, a 2:1 crop %d and %d",
                 fos_dev_test_grain_half_w(5472, 3648, 0), fos_dev_test_grain_half_w(5472, 3648, 1),
                 fos_dev_test_grain_half_w(5472, 2736, 0), fos_dev_test_grain_half_w(5472, 2736, 1));
        ok("the reference is the Large print's own width",
           fos_dev_test_grain_half_w(5472, 3648, 0) == 2736 && fos_dev_test_grain_half_w(5472, 3648, 1) == 1824 &&
           fos_dev_test_grain_half_w(5472, 2736, 0) == 2736 && fos_dev_test_grain_half_w(5472, 2736, 1) == 1368, b);
    }

    /* The chain's own number, not a ratio of two draws: a uniform error in the strength leaves every
     * other check here passing. This is the value the rest of the suite's numbers were read at
     * (#188, review). */
    {
        int s = fos_dev_test_grain_strength(STOCK_GRAIN);
        snprintf(b, sizeof(b), "STOCK_GRAIN with no spread comes to %d, against the 2400 the rest of the suite's numbers were read at", s);
        ok("the strength's absolute scale is the one the checks were read at", s == 2400, b);
    }
    check_no_room();
    check_plate_fast();
    font_checks();

    printf("graintest: %s\n", fail ? "failed" : "all passed");
    return fail;
}