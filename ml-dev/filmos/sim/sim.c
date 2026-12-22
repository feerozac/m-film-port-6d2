/* sim: runs the film OS on a PC with a scripted dial, and saves what the
 * camera screen would show, frame by frame.
 *
 *   ./sim script.txt out/frames/name     (scripts in scenes/)
 *
 * A script line is "<ms> <key>" (key names below) or "<ms> end"; "#" starts
 * a comment. "roll <film> <shot> <exp>" before the first event puts a roll in
 * the camera, and "<ms> roll <film> <shot> <exp>" changes it later, outside the
 * film OS, which goes on holding the copy it took when it opened; "open
 * home|shelf|boot" picks the first screen.
 * Time is simulated: every presented frame costs FRAME_MS, so the result
 * plays at roughly the pace the camera would manage.
 */

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../fos.h"
#include "../fos_ui.h"
#include "../fos_dev.h"

void sim_fonts();             /* fonts.c */
void sim_films();             /* films.c */

#define FRAME_MS 22

static int now_ms;
static int frame_no;
static int frame_dirty;
static int coarse_shown;      /* the frame on the screen has coarse canisters */
static int last_dump = -1000;
static const char *outdir;
static uint8_t screen[FOS_W * FOS_H];

/* An event is a key, or a roll changed outside the film OS: the second has film >= 0 and says the roll
 * the camera is given, which the copy the film OS took when it opened knows nothing about (#237) */
struct ev { int t; int key; int film, shot, exp; };
static struct ev evs[256];
static int nev, next_ev, end_t = 4000;

static int settings[FS_COUNT] = {
    [FS_HUD] = 1, [FS_LEDS] = 1, [FS_FOCUS] = 1, [FS_WIND] = 1,
    [FS_APKEYS] = 0, [FS_LENS_WIDE] = 6, [FS_FSTOP] = 10,
    [FS_STARTUP] = 2, [FS_PLAYLOCK] = 1, [FS_BOOTANIM] = 1, [FS_DEBUG] = 0, [FS_MODE] = 0,
    [FS_FILM] = 0, [FS_EXP] = 0, [FS_SCR_FLIP] = 0, [FS_EXPSIM] = 1,
    [FS_HUD_STYLE] = 0, [FS_HUD_BATT] = 1, [FS_SIZE] = FOS_SIZE_M, [FS_STAMP] = 0, [FS_PUSH] = 0, [FS_RECENT] = 0,
    [FS_FADE] = 1, [FS_CANON_OFF] = -1,
};
static struct fos_roll roll = { 1, 12, 1, 36, 14, 0, "2026-10-21 18:02", 3,
    { { 14, "21:47", "2" }, { 13, "21:40", "2" }, { 12, "21:33", "2.8" } } };

int fos_port_ms() { return now_ms; }

/* the palette on the screen now, 0xRRGGBB; each dumped frame gets a copy */
static uint32_t cur_pal[256];

/* FOS_OVERDRAW (below): the rows "Canon" scribbled on, not painted again yet */
static uint8_t overdrawn_row[FOS_H];
static int overdraw_wait, overdraw_n, overdraw_missed, overdraw_shown;

/* FOS_TEXT_TRACE=file: every line of text drawn, and where each frame ends, for fitcheck.py */
static FILE *trace_file;

static void text_traced(const struct fos_font *f, int x, int y, int w, const uint8_t *px, const int *room, const char *s,
                        int full, int maxw)
{
    /* the pictures drawn in, numbered as they come: the same numbers in every run */
    static const uint8_t *pics[64];
    static int npics;
    int pic = 0;
    while (pic < npics && pics[pic] != px) pic++;
    if (pic == npics && npics < 64) pics[npics++] = px;
    if (!f)             /* a panel */
    {
        fprintf(trace_file, "P %d %d %d %d %d\n", x, y, w, full, pic);
        return;
    }
    static const struct fos_font *const fonts[] = { &fos_font_xs, &fos_font_sm, &fos_font_md, &fos_font_mdb, &fos_font_lg, &fos_font_xl,
                                                    &fos_font_xs_fine, &fos_font_sm_fine, &fos_font_md_fine, &fos_font_mdb_fine };
    static const char *const names[] = { "xs", "sm", "md", "mdb", "lg", "xl", "xs_fine", "sm_fine", "md_fine", "mdb_fine" };
    const char *name = "-";
    for (int i = 0; i < 10; i++) if (f == fonts[i]) name = names[i];
    fprintf(trace_file, "T %s %d %d %d %d %d %d %d %d %d %d %d %d %d|%s\n", name, x, y, w, f->ascent, f->descent,
            room[0], room[1], room[2], room[3], full, maxw, pic, (int) strlen(s), s);
}

/* every snprintf of the film OS comes here (cutcheck.h): one that had to drop bytes is listed */
#undef snprintf
int sim_snprintf(const char *file, int line, char *b, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(b, n, fmt, ap);
    va_end(ap);
    if (trace_file && r >= 0 && (size_t) r >= n)
    {
        const char *name = strrchr(file, '/');
        fprintf(trace_file, "X %s %d %d %d\n", name ? name + 1 : file, line, (int) n, r + 1);
    }
    return r;
}
#define snprintf(b, n, ...) sim_snprintf(__FILE__, __LINE__, b, n, __VA_ARGS__)

static void dump()
{
    char path[512];
    if (trace_file) fprintf(trace_file, "F %d\n", frame_no);
    /* a frame that shows a scribble still there (FOS_OVERDRAW) */
    for (int y = 0; y < FOS_H; y++) if (overdrawn_row[y]) { overdraw_shown++; break; }
    if (!strcmp(outdir, "-")) { frame_no++; last_dump = now_ms; return; }   /* measuring only */
    snprintf(path, sizeof(path), "%s/f_%05d_%06d.idx", outdir, frame_no, now_ms);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fwrite(screen, 1, sizeof(screen), f);
    fclose(f);
    snprintf(path, sizeof(path), "%s/f_%05d_%06d.pal", outdir, frame_no++, now_ms);
    f = fopen(path, "wb");
    if (f) { fwrite(cur_pal, 4, 256, f); fclose(f); }
    last_dump = now_ms;
}

/* FOS_OVERDRAW=1: "Canon" scribbles on the screen every 700 ms, as the 60D
 * and 550D do, and the port tells the film OS which rows (fos_ui_overdrawn),
 * as the camera's check does. The film OS puts them back at once, or in a
 * screen change with its next frames: every scribbled row must be painted
 * again within three frames, or the screen on show doesn't repaint all of itself. */
static void overdraw_step()
{
    static int on = -1, last = 0;
    if (on < 0) on = getenv("FOS_OVERDRAW") != 0;
    if (!on) return;
    if (overdraw_wait && --overdraw_wait == 0)
    {
        int y0 = -1, y1 = -1;
        for (int y = 0; y < FOS_H; y++) if (overdrawn_row[y]) { if (y0 < 0) y0 = y; y1 = y; }
        if (y0 >= 0)
        {
            overdraw_missed++;
            fprintf(stderr, "[%6d ms] overdraw: rows %d-%d not painted again\n", now_ms, y0, y1);
            memset(overdrawn_row, 0, sizeof(overdrawn_row));
        }
    }
    if (overdraw_wait || now_ms - last < 700) return;
    last = now_ms;
    int y0 = 40 + (overdraw_n * 97) % 360, x0 = 60 + (overdraw_n * 151) % 480;
    for (int y = y0; y < y0 + 30; y++)
    {
        memset(&screen[y * FOS_W + x0], 255, 160);
        overdrawn_row[y] = 1;
    }
    overdraw_n++;
    overdraw_wait = 3;
    fos_ui_overdrawn(y0, y0 + 30);
}

/* FOS_QUALITY=0: the canisters as a camera that can't keep up draws them (fos_can_quality: 0 is no
 * reflection, no filtering, and coarse while the shelf moves). The simulator's frames take no time
 * to draw, so the film OS would have them at their best again: held here, before every frame */
static void hold_quality()
{
    static int q = -2;
    if (q == -2) q = getenv("FOS_QUALITY") ? atoi(getenv("FOS_QUALITY")) : -1;
    if (q >= 0) fos_can_quality = q;
}

void fos_port_sleep(int ms)
{
    hold_quality();
    /* FOS_FULL=1: every frame redrawn whole, to check the partial redraws */
    static int full = -1;
    if (full < 0) full = getenv("FOS_FULL") != 0;
    if (full) ui_clobbered = 1;
    overdraw_step();
    if (frame_dirty)
    {
        now_ms += FRAME_MS;
        if (now_ms - last_dump >= 30) dump();
        frame_dirty = 0;
    }
    now_ms += ms;
}

int fos_port_key()
{
    while (next_ev < nev && evs[next_ev].t <= now_ms)
    {
        struct ev e = evs[next_ev++];
        if (e.film < 0) return e.key;
        roll.loaded = 1; roll.film = e.film; roll.shot = e.shot; roll.exposures = e.exp;
    }
    return FK_NONE;
}

int fos_port_abort()
{
    return now_ms > end_t;
}

void fos_port_present(const uint8_t *rows, int pitch, int y0, int y1)
{
    for (int y = y0; y < y1; y++)
    {
        memcpy(&screen[y * FOS_W], &rows[(y - y0) * pitch], FOS_W);
        overdrawn_row[y] = 0;
    }
    frame_dirty = 1;
    coarse_shown = ui_coarse;
}

/* the palette as the camera would show it: through the screen colour
 * settings and Canon's conversion, and back */
void fos_port_palette()
{
    char path[512];
    if (!strcmp(outdir, "-")) return;
    uint32_t pal[256];
    for (int i = 0; i < 256; i++)
        pal[i] = i == 0 || i == 255 ? fos_pal[i] :
            settings[FS_SCR_STD] == 1 ? fos_pal[i] :   /* Rec.709: what a BT.601 screen shows is not modelled */
            fos_screen_rgb(fos_screen_yuv(i, 235, 0, settings[FS_SCR_SAT], settings[FS_SCR_WARM], settings[FS_SCR_BRIGHT]), 235);
    memcpy(cur_pal, pal, sizeof(cur_pal));
    frame_dirty = 1;
    snprintf(path, sizeof(path), "%s/../../pal.bin", outdir);
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(pal, 4, 256, f); fclose(f); }
}

void fos_port_photo(const uint8_t (*pal)[3], int n, int k)
{
    for (int i = 1; i < 255; i++)
    {
        const uint8_t *c = i <= n ? pal[i - 1] : i >= FOS_FIXED_BASE && i < FOS_FIXED_BASE + FOS_FIXED_N ?
                           fos_fixed_rgb[i - FOS_FIXED_BASE] : (const uint8_t *) "\0\0\0";
        uint32_t rgb = (uint32_t) (c[0] * k >> 8) << 16 | (uint32_t) (c[1] * k >> 8) << 8 | (uint32_t) (c[2] * k >> 8);
        cur_pal[i] = settings[FS_SCR_STD] == 1 ? rgb :
            fos_screen_rgb(fos_screen_yuv_rgb(rgb, 235, 0, settings[FS_SCR_SAT], settings[FS_SCR_WARM], settings[FS_SCR_BRIGHT]), 235);
    }
    frame_dirty = 1;
}

void fos_port_log(const char *msg) { fprintf(stderr, "[%6d ms] %s\n", now_ms, msg); }
int  fos_port_dev_cap() { return 12; }

void *fos_port_alloc(int size) { return malloc(size); }
void fos_port_free(void *p) { free(p); }

void fos_port_roll(struct fos_roll *r) { *r = roll; }
int  fos_port_get(int s)
{
    /* the screen orientation is only on swivel screens: not on the EOS M, unless FOS_SWIVEL=1 */
    if (s == FS_SCR_FLIP && !getenv("FOS_SWIVEL")) return -1;
    /* Canon's Flash firing: not shown, as on a camera Magic Lantern can't set it on, unless FOS_FLASH=1 or 0 */
    if (s == FS_FLASH && !getenv("FOS_FLASH")) return -1;
    /* exposure simulation: FOS_NOEXPSIM=1 is a camera Magic Lantern can't set it on (600D, 1100D, 1300D) */
    if (s == FS_EXPSIM && getenv("FOS_NOEXPSIM")) return -1;
    /* Canon's Continuous AF moving the lens: FOS_CAF=1, as a camera in LiveView with it on (#295) */
    if (s == FS_CAF) return getenv("FOS_CAF") ? atoi(getenv("FOS_CAF")) : 0;
    /* the camera's own language: FOS_CAM_LANG=th, as a camera whose menu is in Thai; not known without */
    if (s == FS_CAM_LANG)
    {
        const char *code = getenv("FOS_CAM_LANG");
        for (int i = 0; code && i < FOS_NLANG; i++)
            if (!strcmp(code, fos_lang_code(i))) return i;
        return -1;
    }
    return s >= 0 && s < FS_COUNT ? settings[s] : 0;
}
void fos_port_set(int s, int v)
{
    if (s >= 0 && s < FS_COUNT) settings[s] = v;
    /* the starred films are written as a pair, the second last: cardtest reads them here */
    if (s == FS_FAV2) fprintf(stderr, "[%6d ms] favorites 0x%x 0x%x\n", now_ms, settings[FS_FAV], settings[FS_FAV2]);
    /* the manual lens' aperture and widest stop, as index into fos_fstops: cardtest reads them here (#269) */
    if (s == FS_FSTOP || s == FS_LENS_WIDE) fprintf(stderr, "[%6d ms] lens: aperture %d widest %d\n", now_ms, settings[FS_FSTOP], settings[FS_LENS_WIDE]);
    if (s == FS_SCR_STD || s == FS_SCR_SAT || s == FS_SCR_WARM || s == FS_SCR_BRIGHT) fos_port_palette();
    if (s == FS_FLASH) fprintf(stderr, "[%6d ms] flash firing %s\n", now_ms, v ? "on" : "off");
}

void fos_port_action(int a, int x, int y)
{
    fprintf(stderr, "[%6d ms] action %d (%d, %d)\n", now_ms, a, x, y);
    if (a == FA_LOAD)
    {
        roll.loaded = 1; roll.number++; roll.film = x; roll.exposures = fos_exposure_choices[y];
        roll.shot = 0; roll.nrecent = 0;
        strcpy(roll.loaded_at, "2026-10-22 09:41");
    }
    if (a == FA_REWIND) roll.loaded = 0;
    if (a == FA_BUSY) fprintf(stderr, "[%6d ms] %s\n", now_ms, x ? "busy: developing" : "busy: done");
    if (a == FA_DIM) fprintf(stderr, "[%6d ms] screen %s\n", now_ms, x ? "dimmed" : "bright again");
}

void fos_port_clock(char *buf, int size) { snprintf(buf, size, "09:41"); }
/* FOS_BATT=<percent>: the battery; FOS_BATT_LEVELS=1: a camera that knows three levels only */
int  fos_port_battery(int *exact)
{
    int pct = getenv("FOS_BATT") ? atoi(getenv("FOS_BATT")) : 82;
    if (exact) *exact = !getenv("FOS_BATT_LEVELS");
    if (getenv("FOS_BATT_LEVELS")) pct = pct <= 10 ? 5 : pct <= 40 ? 30 : 100;
    return pct;
}
int  fos_port_lens_manual() { return 1; }
const char *fos_port_lens_name() { return "Manual lens"; }
#ifndef MFILM_VERSION
#define MFILM_VERSION "dev"
#endif
const char *fos_port_version() { return MFILM_VERSION; }
/* the labels painted, said as the simulator ends: its clock stands still while one is painted, so
 * how many is all it can say of them (cardtest.sh: the shelf entered again) */
static int labels_painted;
/* and the frames whose canisters were coarse (cardtest.sh: the shelf coarse while it moves) */
static int coarse_frames;
void fos_port_stat(const struct fos_stat *s) { labels_painted += s->labels; coarse_frames += s->coarse; }

static int key_of(const char *s)
{
    static const struct { const char *n; int k; } names[] = {
        { "left", FK_LEFT }, { "right", FK_RIGHT }, { "up", FK_UP }, { "down", FK_DOWN },
        { "wl", FK_WHEEL_L }, { "wr", FK_WHEEL_R }, { "dl", FK_DIAL_L }, { "dr", FK_DIAL_R }, { "set", FK_SET }, { "menu", FK_MENU },
        { "info", FK_INFO }, { "play", FK_PLAY }, { "home", FK_HOME },
    };
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (!strcmp(s, names[i].n)) return names[i].k;
    fprintf(stderr, "unknown key %s\n", s);
    exit(1);
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: sim script outdir\n"); return 1; }
    outdir = argv[2];
    if (strcmp(outdir, "-")) mkdir(outdir, 0755);
    if (getenv("FOS_MODE")) settings[FS_MODE] = atoi(getenv("FOS_MODE"));     /* 1: Realistic */
    /* FOS_RECENT=0x040201: the films loaded last, newest in the low byte, each film + 1 */
    if (getenv("FOS_RECENT")) settings[FS_RECENT] = (int) strtol(getenv("FOS_RECENT"), 0, 0);
    /* FOS_FAV=0x0603: the starred films, the first in the low byte, each film + 1 (the fifth: FOS_FAV2) */
    if (getenv("FOS_FAV")) settings[FS_FAV] = (int) strtol(getenv("FOS_FAV"), 0, 0);
    if (getenv("FOS_FAV2")) settings[FS_FAV2] = (int) strtol(getenv("FOS_FAV2"), 0, 0);
    /* FOS_STAR_HOLD=1: the shelf as a camera with no trash button has it (the EOS M): DOWN held stars */
    if (getenv("FOS_STAR_HOLD")) fos_star_hold = atoi(getenv("FOS_STAR_HOLD"));
    if (getenv("FOS_HUD_STYLE")) settings[FS_HUD_STYLE] = atoi(getenv("FOS_HUD_STYLE"));
    if (getenv("FOS_FLASH")) settings[FS_FLASH] = atoi(getenv("FOS_FLASH")) != 0;
    if (getenv("FOS_SIZE")) settings[FS_SIZE] = atoi(getenv("FOS_SIZE"));
    if (getenv("FOS_STAMP")) settings[FS_STAMP] = atoi(getenv("FOS_STAMP"));
    if (getenv("FOS_PUSH")) settings[FS_PUSH] = atoi(getenv("FOS_PUSH"));
    if (getenv("FOS_FADE")) settings[FS_FADE] = atoi(getenv("FOS_FADE"));
    int open = FOS_OPEN_SHELF;
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 1; }
    char line[256];
    int hold = 0;
    while (fgets(line, sizeof(line), f))
    {
        char a[64], b[64];
        int t, n1, n2, n3, n4;
        if (line[0] == '#' || line[0] == '\n') continue;
        /* roll <film> <shot> <exposures> [<number>]: the roll in the camera */
        int nr = sscanf(line, "roll %d %d %d %d", &n1, &n2, &n3, &n4);
        if (nr >= 3)
        {
            roll.loaded = 1; roll.film = n1; roll.shot = n2; roll.exposures = n3;
            if (nr == 4) roll.number = n4;
            continue;
        }
        if (!strncmp(line, "noroll", 6)) { roll.loaded = 0; continue; }
        if (sscanf(line, "open %63s", a) == 1)
        {
            open = !strcmp(a, "home") ? FOS_OPEN_HOME : !strcmp(a, "boot") ? FOS_OPEN_BOOT :
                   !strcmp(a, "darkroom") ? FOS_OPEN_DARKROOM : !strcmp(a, "prints") ? FOS_OPEN_PRINTS :
                   !strcmp(a, "end") ? FOS_OPEN_END : FOS_OPEN_SHELF;
            continue;
        }
        if (sscanf(line, "%d %63s", &t, b) == 2)
        {
            if (!strcmp(b, "end")) { end_t = t; continue; }
            if (!strcmp(b, "hold")) { hold = 1; continue; }     /* the next key is held (below) */
            /* "<ms> roll <film> <shot> <exposures>": the camera's roll changes here, outside the film
             * OS, which goes on holding the copy it took when it opened */
            int rf, rs, re2;
            if (!strcmp(b, "roll") && sscanf(line, "%d roll %d %d %d", &t, &rf, &rs, &re2) == 4)
            {
                evs[nev].t = t; evs[nev].key = FK_NONE; evs[nev].film = rf;
                evs[nev].shot = rs; evs[nev].exp = re2; nev++;
                continue;
            }
            int k = key_of(b);
            evs[nev].t = t; evs[nev].key = k; evs[nev].film = -1; nev++;
            /* the dial's presses come with a release, like on the camera;
             * "hold" before a key keeps it down for 1.5 s */
            if (k >= FK_LEFT && k <= FK_DOWN)
            {
                evs[nev].t = t + (hold ? 1500 : 110); evs[nev].key = k | FK_RELEASE; evs[nev].film = -1; nev++;
            }
            hold = 0;
        }
    }
    fclose(f);
    for (int i = 1; i < nev; i++)
        for (int j = i; j > 0 && evs[j].t < evs[j - 1].t; j--)
        {
            struct ev tmp = evs[j]; evs[j] = evs[j - 1]; evs[j - 1] = tmp;
        }
    if (getenv("FOS_TEXT_TRACE") && (trace_file = fopen(getenv("FOS_TEXT_TRACE"), "w")) != 0) fos_text_trace = text_traced;
    fos_ui_init();
    sim_fonts();
    /* FOS_LANG=th: Settings > Language as set to Thai (a code of fos_lang.h); the files are on the card */
    for (int i = 0; getenv("FOS_LANG") && i < FOS_NLANG; i++)
        if (!strcmp(getenv("FOS_LANG"), fos_lang_code(i))) settings[FS_LANG] = i + 1;
    fos_ui_lang();
    sim_films();
    fos_port_palette();
    hold_quality();
    fos_ui_run(open);
    if (frame_dirty) dump();
    fprintf(stderr, "%d frames, %d ms\n", frame_no, now_ms);
    if (labels_painted) fprintf(stderr, "labels: %d painted\n", labels_painted);
    if (coarse_frames) fprintf(stderr, "coarse: %d frames, the last one shown %s\n", coarse_frames, coarse_shown ? "coarse" : "whole");
    if (overdraw_n) fprintf(stderr, "overdraw: %d scribbles, %d not painted again, %d frames showed one\n", overdraw_n, overdraw_missed, overdraw_shown);
    return 0;
}
