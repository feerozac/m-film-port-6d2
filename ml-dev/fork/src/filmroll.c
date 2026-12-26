/* filmroll: a Canon camera as a film camera (built into this ML fork).
 * Made on the EOS M; 100D, 650D, 700D and others build from the same code.
 *
 * The camera side of the film OS (ml-dev/filmos): rolls, the roll log the
 * PC lab reads, film settings, the viewfinder HUD, and the fos_port_*
 * functions through which the film OS takes the screen and the buttons.
 *
 *  - the film OS is the camera's own interface: the film shelf at start
 *    up, home and its settings pages instead of the Magic Lantern menu.
 *    The ML menu is gone: what used to open it (two-finger tap, long
 *    press on DOWN, modules) opens home.
 *  - an SLR-viewfinder HUD in LiveView: a bar under the picture with the meter's needle,
 *    red LED readout that lights on half-shutter, frame counter, wind
 *  - PLAY opens the prints the camera has developed, never Canon's
 *    playback of undeveloped frames
 *  - a finished roll is developed in the camera (fos_dev.c): its RAWs
 *    become prints in ML/DARKROOM, shown on their own palettes
 *  - manual lenses: the f-stop is dialled in and logged for the lab
 *
 * Loading a roll sets picture style, contrast / saturation / colour tone,
 * white balance and ISO for that stock, and starts a roll log next to the
 * images (DCIM/xxxCANON/ROLL_nnn.TXT) that the PC film lab reads
 * (the desktop darkroom, Darkrooms). Film keys must match films/films.py.
 *
 * Shots are detected by watching the file number, so every frame is
 * logged even in burst mode.
 */

#ifdef MODULE
/* ML/modules/filmos.mo is built for one camera (fork/module/Makefile), so it
 * takes that camera's definitions, as autoexec.bin does */
#include "internals.h"
#include "internals-common.h"
#include "features.h"
#include "consts.h"
#include "gui.h"        /* ahead of dryos.h's gui-common.h, as in autoexec.bin */
#endif
#include <dryos.h>
#include <module.h>
#include <property.h>
#include <menu.h>
#include <config.h>
#include <lens.h>
#include <picstyle.h>
#include <beep.h>
#include <bmp.h>
#include <fio-ml.h>
#include <fileprefix.h>
#include <notify_box.h>
#include <zebra.h>
#include <propvalues.h>
#include <gui-common.h>
#include <tasks.h>
#include <mem.h>
#include <powersave.h>
#include <shoot.h>      /* set_flash_firing */
#ifdef CONFIG_BATTERY_INFO
#include <battery.h>
#endif
extern int is_continuous_af();  /* focus.c: LiveView, the lens on AF and Continuous AF on (#295) */
#ifdef MODULE
/* built as ML/modules/filmos.mo (build_fork.sh --module): the core keeps
 * these three names for its shim (filmhook.c), the module's own go by others */
#define handle_filmroll_keys     fr_handle_keys
#define filmroll_menu_requested  fr_menu_requested
#define filmroll_overlays_active fr_overlays_active
#endif
#include "filmroll.h"
#include "fos.h"
#include "fos_dev.h"
#include "fos_wcopy.h"

#include <stdarg.h>

extern int ml_started;
extern void set_backlight_level(int level);
extern void CancelDateTimer();

/* user settings */
static CONFIG_INT("filmroll.film",      film_sel,         0);
static CONFIG_INT("filmroll.exp",       exp_sel,          0);
static CONFIG_INT("filmroll.hud",       hud_enabled,      1);
static CONFIG_INT("filmroll.focus",     focus_screen,     1);
static CONFIG_INT("filmroll.leds",      leds_on_half,     1);
static CONFIG_INT("filmroll.wind",      wind_mode,        1);   /* 0 off, 1 reminder (2, from before 0.2: locked the shutter; a reminder now) */
static CONFIG_INT("filmroll.playlock",  play_lock,        1);
static CONFIG_INT("filmroll.startup",   startup_picker,   2);   /* 0 off, 1 when no film, 2 always */
static CONFIG_INT("filmroll.bootanim",  boot_anim,        1);
static CONFIG_INT("filmroll.debug",     debug_log,        1);
static CONFIG_INT("filmroll.mode",      film_mode,        0);   /* 0 Basic, 1 Realistic (FS_MODE) */
static CONFIG_INT("filmroll.lens_wide", lens_widest,      6);   /* index into fos_fstops: f/1.8 */
static CONFIG_INT("filmroll.fstop",     manual_fstop,     6);
static CONFIG_INT("filmroll.ap_keys",   aperture_keys,    0);   /* 0 wheel in Av, 1 up/down, 2 menu only */
static CONFIG_INT("filmroll.scr_std",   scr_std,          0);   /* screen colour: 0 Canon, 1 Rec.709 */
static CONFIG_INT("filmroll.scr_sat",   scr_sat,          0);   /* -6..6 */
static CONFIG_INT("filmroll.scr_warm",  scr_warm,         0);
static CONFIG_INT("filmroll.scr_bright", scr_bright,      0);
static CONFIG_INT("filmroll.scr_flip",  scr_flip,         0);   /* 0 Canon's hinge, 1 normal, 2 upside down, 3 mirrored */
static CONFIG_INT("filmroll.expsim",    expsim_set,      -1);   /* LiveView's exposure simulation: 1 on, 0 off, -1 as Canon has it */
static CONFIG_INT("filmroll.hud_style", hud_style,        0);   /* FOS_HUD_*: classic, minimal, rangefinder, clean */
static CONFIG_INT("filmroll.hud_batt",  hud_batt,         1);   /* the battery on the HUD */
static CONFIG_INT("filmroll.size",      print_size,       1);   /* FOS_SIZE_*: the darkroom's prints (S, M, L) */
static CONFIG_INT("filmroll.stamp",     date_stamp,       0);   /* the date in the corner of each print */
static CONFIG_INT("filmroll.push",      push_process,     0);   /* develop rolls pushed this many stops (0..FOS_PUSHES-1) */
static CONFIG_INT("filmroll.recent",    recent_films,     0);   /* the films loaded last (FS_RECENT) */
static CONFIG_INT("filmroll.iso_lock",  iso_lock,         0);   /* the film's ISO held while a roll is in (FS_ISO_LOCK) */
static CONFIG_INT("filmroll.fav",       fav_films,        0);   /* the starred films: the first four (FS_FAV) */
static CONFIG_INT("filmroll.fav_fifth", fav_fifth,        0);   /* and the fifth (FS_FAV2) */
static CONFIG_INT("filmroll.fade",      page_fade,        1);   /* the short fade between screens */
static CONFIG_INT("filmroll.canon_off", canon_hidden,     0);   /* the EOS M: Canon's LiveView graphics kept off the HUD (#67) */
static CONFIG_INT("filmroll.lang",      lang_set,         0);   /* the language: 0 Auto, a FOS_LANG_ + 1 (FS_LANG) */

/* roll state, kept across power cycles */
static CONFIG_INT("filmroll.loaded",    roll_loaded,      0);
static CONFIG_INT("filmroll.roll",      roll_number,      0);
static CONFIG_INT("filmroll.roll_film", roll_film,        0);
static CONFIG_INT("filmroll.roll_exp",  roll_exposures,   36);
static CONFIG_INT("filmroll.shot",      frames_shot,      0);
static CONFIG_INT("filmroll.lastfile",  last_file_number, -1);
static CONFIG_INT("filmroll.logdir",    roll_folder,      0);
static CONFIG_INT("filmroll.needwind",  need_wind,        0);

static char log_path[64];

static volatile int leds_until = 0;     /* keep LEDs lit until this ms clock */
static volatile int hud_dirty = 1;

#define ROLL_FINISHED (roll_loaded && frames_shot >= roll_exposures)
#define ROLL_IN_PROGRESS (roll_loaded && frames_shot < roll_exposures)

static volatile int end_due = 0;        /* the roll was just finished: ms when to ask about it */
static volatile int dev_busy = 0;       /* developing: keep the camera awake */

/* the last frames, for the roll page (also read back from the log) */
static struct { int no; char time[6]; char fstop[6]; } recent[FOS_RECENT];
static int nrecent = 0;
static char loaded_at[20];
static int recent_valid = 0;
static int last_shot_ms = -100000;      /* when poll_frames last saw a new frame */
static volatile int last_key_ms = 0;    /* when a button other than the shutter was last pressed (handle_filmroll_keys) */

/* ---------------------------------------------------------------- debug log */

/* field-test trace in ML/FILMROLL.LOG; turn off in System once things work */
static void dbg(const char *fmt, ...)
{
    if (!debug_log)
        return;

    char buf[192];
    int n = snprintf(buf, sizeof(buf), "%7d  ", get_ms_clock());
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + n, sizeof(buf) - n, fmt, ap);
    va_end(ap);

    FILE *f = FIO_CreateFileOrAppend("ML/FILMROLL.LOG");
    if (!f)
        return;
    my_fprintf(f, "%s\n", buf);
    FIO_CloseFile(f);
}

/* ---------------------------------------------------------------- the watch */

/* Three crashes while a roll developed (6D2, Dec 2026) were Canon's own:
 * ASSERT 0 at TimeCode/TimeCodeMaster.c:467, from an interrupt finding a
 * queue of Canon's full - some task of Canon's had not run for a long
 * stretch. A like crash on a 200D (another film project) came with the
 * port's task stopped for good inside a Canon call. So a watch task looks
 * twice a second, and writes to ML/FILMROLL.LOG, debug log on or off:
 * when ML has caught a Canon assert, what the film OS was in at that
 * moment; and any camera call the film OS has sat in for over 3 s. The
 * film OS notes each call on the way in and out (OP_IN, OP_OUT), and
 * fos_port_sleep notes its working bursts: how long it computes between
 * two rests, the longest burst of the develop being the best measure of
 * how long the least of Canon's tasks can be kept waiting. */
static volatile const char *port_op = "-"; /* the last thing asked of the camera */
static volatile int port_op_ms;
static volatile int port_op_in;         /* 1: still inside the call */
#define OP_IN(what) do { port_op = (what); port_op_in = 1; port_op_ms = get_ms_clock(); } while (0)
#define OP_OUT()    do { port_op_in = 0; } while (0)
static int burst_from;                  /* when the film OS last came back from a rest */
static int burst_max;                   /* its longest working burst this develop */
static int dev_at;                      /* when the develop began */

static void watch_say(const char *what, int now, const char *extra)
{
    FILE *f = FIO_CreateFileOrAppend("ML/FILMROLL.LOG");
    if (!f) return;
    my_fprintf(f, "%7d  %s: %s %s for %d ms; developing %d (%d min); burst %d ms, longest %d;"
               " free %d + %d KB\n", now, what, port_op_in ? "in" : "last in", (const char *) port_op,
               now - port_op_ms, dev_busy, dev_busy ? (now - dev_at) / 60000 : 0,
               now - burst_from, burst_max,
               GetFreeMemForMalloc() / 1024, GetFreeMemForAllocateMemory() / 1024);
    if (extra && extra[0]) my_fprintf(f, "%s\n", extra);
    FIO_CloseFile(f);
}

static void watch_task_fn(void *arg)
{
    (void) arg;
    extern const char *get_assert_msg();
    int assert_said = 0, op_said = 0;
    while (1)
    {
        msleep(500);
        int now = get_ms_clock();
        const char *am = get_assert_msg();
        if (am && am[0] && !assert_said)
        {
            assert_said = 1;
            watch_say("CANON FAILED", now, am);
        }
        if (port_op_in && now - port_op_ms > 3000 && port_op_ms != op_said)
        {
            op_said = port_op_ms;
            watch_say("STUCK", now, 0);
        }
    }
}

/* The camera waiting for a picture, the screen the film OS opens from.
 * On the EOS M that is LiveView; a DSLR (100D, 650D, 700D ...) is mostly
 * shot through its optical viewfinder, so there it is also Canon's shooting
 * screen with LiveView off. */
#if defined(CONFIG_EOSM) || defined(CONFIG_EOSM2)
#define FOS_LV_ONLY 1
#else
#define FOS_LV_ONLY 0
#endif
/* Movie mode as the film OS sees it. On the 50D the movie switch is a menu
 * setting (Live View function settings -> Movie display): once it is on,
 * is_movie_mode() is true for every LiveView frame, recording or not, so the
 * HUD never drew there (#211). Only a recording keeps the screen from the film
 * OS on the 50D. Canon's settings (expsim_step) still follow is_movie_mode(). */
static int film_movie_mode()
{
#ifdef CONFIG_50D
    return RECORDING ? 1 : 0;
#else
    return is_movie_mode();
#endif
}

static int shooting_screen()
{
    return (lv || !FOS_LV_ONLY) && display_idle() && !film_movie_mode();
}

/* Canon's screen is held while the HUD or the plate is up (hud_step), so
 * Canon can't draw over it: always on a DSLR. On the EOS M Canon's LiveView
 * graphics show around the HUD as they always did, its focus frame among
 * them, unless Advanced > Hide Canon's graphics is on: its exposure scale
 * kept coming through the HUD (#67). */
#define HUD_HOLDS (!FOS_LV_ONLY || canon_hidden)

/* Cameras with a dial on top and another on the back: on the film shelf the
 * top one changes shelves and the back one goes along the films (#17). The
 * others have one, which goes along the films. */
#if defined(CONFIG_50D) || defined(CONFIG_60D) || defined(CONFIG_70D) || defined(CONFIG_5D2) || defined(CONFIG_5D3) || defined(CONFIG_6D) || defined(CONFIG_6D2)
#define FOS_TWO_DIALS 1
#else
#define FOS_TWO_DIALS 0
#endif

/* Whether loading a roll may change Canon's settings (picture style, white
 * balance, ISO: apply_film). On DIGIC 4 and 5 that is CONFIG_PROP_REQUEST_CHANGE,
 * all or nothing; the 1300D has it off. DIGIC 6 and later keep the flag on for
 * Magic Lantern's own use but pass every write through a per-camera whitelist
 * (platform property_whitelist.h, prop_write_allow), and the 6D2's allows none
 * of the properties a roll sets: a write is dropped without a word
 * (prop_request_change), so asking is harmless but nothing moves. As on the
 * 1300D, the roll keeps the camera's ISO, white balance and picture style, and
 * the film's look comes when the roll is developed. */
#if defined(CONFIG_PROP_REQUEST_CHANGE) && !defined(CONFIG_DIGIC_678X)
#define FOS_PROP_WRITES 1
#else
#define FOS_PROP_WRITES 0
#endif

/* Canon's live meter reading (AE_VALUE, 1/8 EV). No one has found it on the
 * 6D2 yet, so there the HUD's readout lights the set f-stop and no other: the
 * meter's own needle needs the reading. */
#ifdef AE_VALUE
#define FOS_METER 1
#else
#define FOS_METER 0
#define get_ae_value() 0
#endif

#define DBG_STATE(what) dbg("%s: ml=%d lv=%d idle=%d movie=%d/%d mode=%d gui=%d", what, \
                            ml_started, lv, display_idle(), film_movie_mode(), is_movie_mode(), shooting_mode, CURRENT_GUI_MODE)

/* ---------------------------------------------------------------- log file */

static void update_log_path()
{
    snprintf(log_path, sizeof(log_path), "%s:/DCIM/%03d%s/ROLL_%03d.TXT",
             get_shooting_card()->drive_letter, roll_folder, get_dcim_dir_suffix(),
             roll_number);
}

static void log_append(const char *text)
{
    /* At start-up, filmroll_init runs before the settings are loaded (it logs
     * "roll 0 loaded 0"), so the path wasn't set, and frames shot after a
     * restart before any film OS page was opened had nowhere to go (#17). */
    if (!log_path[0] && roll_loaded)
        update_log_path();
    FILE *f = FIO_CreateFileOrAppend(log_path);
    if (!f)
    {
        NotifyBox(3000, "filmroll: can't write %s", log_path);
        return;
    }
    my_fprintf(f, "%s", text);
    FIO_CloseFile(f);
}

static void format_now(char *buf, int size)
{
    struct tm now;
    LoadCalendarFromRTC(&now);
    snprintf(buf, size, "%04d-%02d-%02d %02d:%02d:%02d",
             now.tm_year + 1900, now.tm_mon + 1, now.tm_mday,
             now.tm_hour, now.tm_min, now.tm_sec);
}

static void write_header(const char *note)
{
    char when[32];
    char header[320];
    format_now(when, sizeof(when));
    snprintf(header, sizeof(header),
             "# ML film mode roll log (filmroll module)%s\n"
             "roll = %03d\nfilm = %s\nexposures = %d\nloaded = %s\n\n",
             note, roll_number, fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].key, roll_exposures, when);
    log_append(header);
}

/* the roll page wants the loading time and the last frames: after a power
 * cycle they only exist in the log, so read them back once */
static void read_back_log()
{
    recent_valid = 1;
    nrecent = 0;
    loaded_at[0] = 0;
    int size = 0;
    char *buf = (char *) read_entire_file(log_path, &size);
    if (!buf && log_path[1] == ':')
    {
        char alt[64];
        snprintf(alt, sizeof(alt), "%s", log_path);
        if (alt[0] == 'A') alt[0] = 'B';
        else if (alt[0] == 'B') alt[0] = 'A';
        if (alt[0] != log_path[0])
        {
            buf = (char *) read_entire_file(alt, &size);
            if (buf)
            {
                snprintf(log_path, sizeof(log_path), "%s", alt);
            }
        }
    }
    if (!buf)
        return;
    for (char *line = buf; line && *line; )
    {
        char *next = strchr(line, '\n');
        if (next) *next++ = 0;
        if (!strncmp(line, "loaded = ", 9))
            fos_copy(loaded_at, sizeof(loaded_at), line + 9, 16);
        else if (line[0] >= '0' && line[0] <= '9')
        {
            /* "12  IMG_0012.CR2  2026-08-08 09:15:15  f/2.8" */
            char *tok[5];
            int n = 0;
            for (char *p = line; *p && n < 5; )
            {
                while (*p == ' ') p++;
                if (!*p) break;
                tok[n++] = p;
                while (*p && *p != ' ') p++;
                if (*p) *p++ = 0;
            }
            if (n >= 4)
            {
                /* newest first, keep FOS_RECENT */
                for (int i = MIN(nrecent, FOS_RECENT - 1); i > 0; i--)
                    recent[i] = recent[i - 1];
                recent[0].no = atoi(tok[0]);
                fos_copy(recent[0].time, sizeof(recent[0].time), tok[3], 5);
                snprintf(recent[0].fstop, sizeof(recent[0].fstop), "%s",
                         n >= 5 && !strncmp(tok[4], "f/", 2) ? tok[4] + 2 : "?");
                nrecent = MIN(nrecent + 1, FOS_RECENT);
            }
        }
        line = next;
    }
    fio_free(buf);
}

/* ---------------------------------------------------------------- camera settings */

static int iso_to_raw(int iso)
{
    int raw = 72;                       /* ISO 100 */
    for (int i = 100; i < iso; i *= 2)
        raw += 8;                       /* one stop */
    return raw;
}

static void apply_film(int index)
{
    const struct fos_film *f = &fos_films[COERCE(index, 0, fos_nfilms - 1)];

#if !FOS_PROP_WRITES
    /* Magic Lantern can't change Canon's settings on this camera (the 1300D: off in its
     * features.h; the 6D2: no property the roll sets is in its write whitelist, FOS_PROP_WRITES),
     * so the roll keeps the camera's ISO, white balance and picture style: the look comes when the
     * roll is developed. Asking anyway would only wait a second for an answer that never comes. */
    (void)f;
    return;
#endif

    int ps = f->picstyle;
    prop_request_change_wait(PROP_PICTURE_STYLE, &ps, 4, 1000);
    msleep(100);

    /* these change the current picture style, so it must be selected first */
    lens_set_contrast(f->contrast);
    msleep(50);
    lens_set_sharpness(f->sharpness);
    msleep(50);
    if (f->picstyle != PS_MONO)
    {
        lens_set_saturation(f->saturation);
        msleep(50);
        lens_set_color_tone(f->color_tone);
        msleep(50);
    }

    lens_set_kelvin(f->kelvin);
    lens_set_wbs_gm(f->wbs_gm);
    lens_set_wbs_ba(f->wbs_ba);
    lens_set_rawiso(iso_to_raw(f->iso));
}

/* Exposure simulation (Viewfinder > Exposure simulation, #66). On, LiveView
 * shows the exposure the frame will get: at a slow film's ISO (loading a roll
 * sets it) and with a manual lens stopped down, too dark to focus. Off, Canon
 * shows LiveView at a brightness you can focus by, whatever the exposure. It
 * is Canon's own setting (PROP_LIVE_VIEW_VIEWTYPE), which Magic Lantern's
 * ExpSim item sets; that menu is gone (see the top), so it is here. Until it
 * is set here Canon's is left as it is; once it is, it goes back in when it
 * changes, when LiveView starts and after a roll is loaded. The HUD's meter
 * is Canon's reading of the exposure (get_ae_value), not of the picture on
 * the screen; that Canon keeps metering with it off wants checking on a
 * camera (the log has the reading each time it is set). Magic Lantern can't
 * set it on the 600D, 1100D and 1300D (no CONFIG_EXPSIM): there the item isn't shown. */
static volatile int expsim_due = 0;     /* set it at the next chance */

static int expsim_get()
{
#ifdef CONFIG_EXPSIM
    return expsim_set >= 0 ? expsim_set : get_expsim() != 0;
#else
    return -1;
#endif
}

/* ---- flash
 * Canon's Flash firing, from its Flash control menu: whether a flash that is raised or on the hot
 * shoe fires. Magic Lantern reads it (strobo_firing: 0 it fires, 1 it doesn't, 2 the camera decides,
 * in its automatic modes) and sets it with set_flash_firing, as its own Flash / No flash and its
 * Lua API do. It is asked for only when the Flash item is turned in Settings, never by itself, and
 * Canon keeps it: M-Film has no copy. Whether a flash is raised or charged Magic Lantern doesn't
 * know, so the viewfinder says nothing of it. Not tried on a camera yet (the EOS M has no flash of
 * its own). No CONFIG_PROP_REQUEST_CHANGE (the 1300D): the item isn't shown. */
static volatile int flash_due = -1;     /* what to ask for at the next chance: 1 fires, 0 doesn't, -1 nothing */

static int flash_get()
{
#if FOS_PROP_WRITES
    return flash_due >= 0 ? flash_due : strobo_firing != 1;
#else
    return -1;
#endif
}

/* called from the main loop: between pictures, and not on a half-press, as the exposure simulation is */
static void flash_step()
{
#if FOS_PROP_WRITES
    int want = flash_due;
    if (want < 0 || get_halfshutter_pressed() || !job_state_ready_to_take_pic()) return;
    flash_due = -1;
    if ((strobo_firing != 1) == want) return;
    if (strobo_firing == 2)
    {
        dbg("flash: the camera decides in this mode, left as it is");
        return;
    }
    dbg("flash: firing %s asked, Canon's was %d", want ? "on" : "off", strobo_firing);
    set_flash_firing(want ? 0 : 1);
#endif
}

/* called from the main loop */
static void expsim_step()
{
#ifdef CONFIG_EXPSIM
    static int was_lv = 0, tries = 0, wait_until = 0;
    int now = get_ms_clock();
    if (lv && !was_lv)
    {
        expsim_due = 1;
        wait_until = now + 1000;        /* LiveView started: once it has settled */
    }
    was_lv = lv;
    if (!expsim_due) return;
    if (expsim_set < 0)
    {
        expsim_due = 0;
        return;
    }
    /* photo LiveView only (the 5D Mark II's movie display is its own), between pictures,
     * and not on a half-press: not while Canon focuses and meters (a roll just loaded,
     * the first thing done is often to half-press) */
    if (!lv || is_movie_mode() || get_halfshutter_pressed() || !job_state_ready_to_take_pic() || now - wait_until < 0)
        return;
    int want = expsim_set ? 1 : 0;
    if (get_expsim() != want && tries < 5)
    {
        tries++;
        set_expsim(want);
        dbg("expsim: %s, Canon's now %d (try %d), meter %d", want ? "on" : "off", get_expsim(), tries, get_ae_value());
        if (get_expsim() != want)
        {
            wait_until = get_ms_clock() + 1000;
            return;
        }
    }
    expsim_due = 0;
    tries = 0;
#endif
}

/* each frame is saved with a full-size RAW (RAW, or RAW+JPEG), so the
 * darkroom can develop it; a JPEG, mRAW or sRAW alone it can't */
static int saves_raw()
{
    return (pic_quality & 0x60000) && !(pic_quality & 0xF);     /* raw bits, raw size 0 */
}

/* Film is shot blind: the darkroom develops the RAWs, and there is no
 * image review to peek at. ML doesn't change these Canon settings itself
 * (writing the picture quality property can upset Canon's firmware), so
 * it asks for them. RAW+JPEG is fine: the darkroom uses the RAW. */
static void film_capture_check()
{
    if (!roll_loaded) return;
    int raw = saves_raw();
    int review_off = image_review_time == 0;
    if (raw && review_off) return;
    dbg("capture: quality %x, review %d", pic_quality, image_review_time);
    NotifyBox(6000, "Film: in Canon's menu set %s%s%s", raw ? "" : "Image quality RAW",
              !raw && !review_off ? " and " : "", review_off ? "" : "Image review Off");
}

/* ---------------------------------------------------------------- aperture */

/* manual (adapted) lenses report no aperture; the user dials it in instead */
static int lens_is_manual()
{
    return !lens_info.raw_aperture;
}

/* index into fos_fstops for the aperture in use */
static int current_fstop()
{
    if (lens_is_manual())
        return COERCE(manual_fstop, lens_widest, fos_nfstops - 1);

    int f100 = lens_info.aperture * 10;         /* lens_info.aperture is f x10 */
    int best = 0;
    for (int i = 1; i < fos_nfstops; i++)
        if (ABS(fos_fstops[i] - f100) < ABS(fos_fstops[best] - f100))
            best = i;
    return best;
}

static void step_manual_fstop(int dir)
{
    manual_fstop = COERCE(current_fstop() + dir, lens_widest, fos_nfstops - 1);
}

/* ---------------------------------------------------------------- rolls */

/* start a roll: state and log now, camera settings once the film OS has
 * let go of the screen (apply_film blocks for a while) */
static void load_roll(int film, int exposures)
{
    roll_film = COERCE(film, 0, fos_nfilms - 1);
    roll_exposures = exposures;
    roll_folder = get_shooting_card()->folder_number;

    /* next roll number whose log doesn't exist yet, so a reset counter
     * (new settings file, card from another camera) never mixes two rolls */
    for (int tries = 0; tries < 999; tries++)
    {
        roll_number = roll_number % 999 + 1;
        update_log_path();
        if (!is_file(log_path))
        {
            if (log_path[1] == ':')
            {
                char alt[64];
                snprintf(alt, sizeof(alt), "%s", log_path);
                if (alt[0] == 'A') alt[0] = 'B';
                else if (alt[0] == 'B') alt[0] = 'A';
                if (is_file(alt))
                    continue;
            }
            break;
        }
    }
    frames_shot = 0;
    need_wind = 0;
    last_file_number = get_shooting_card()->file_number;
    roll_loaded = 1;
    update_log_path();
    write_header("");

    char when[32];
    format_now(when, sizeof(when));
    fos_copy(loaded_at, sizeof(loaded_at), when, 16);
    nrecent = 0;
    recent_valid = 1;

    hud_dirty = 1;
    dbg("roll %03d loaded: %s, %d exp", roll_number, fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].key, roll_exposures);
}

static void rewind_roll()
{
    if (!roll_loaded) return;
    char when[32], line[80];
    format_now(when, sizeof(when));
    snprintf(line, sizeof(line), "\n# rewound %s after %d of %d frames\n", when, frames_shot, roll_exposures);
    log_append(line);
    roll_loaded = 0;
    need_wind = 0;
    hud_dirty = 1;
    dbg("roll %03d rewound at %d/%d", roll_number, frames_shot, roll_exposures);
}

static void record_frame(int file_number)
{
    if (frames_shot >= roll_exposures)
    {
        beep();
        return;
    }

    frames_shot++;

    char when[32];
    char aperture[8];
    char line[112];
    format_now(when, sizeof(when));
    fos_format_fstop(aperture, sizeof(aperture), current_fstop());
    snprintf(line, sizeof(line), "%d  %s%04d.CR2  %s  f/%s\n",
             frames_shot, get_file_prefix(), file_number, when, aperture);
    log_append(line);

    /* the warning at loading is easy to miss, and then a whole roll can't
     * be developed: say it with each frame */
    if (!saves_raw())
    {
        dbg("frame %d: quality %x, no RAW", frames_shot, pic_quality);
        beep();
        NotifyBox(5000, "Frame %d is a JPEG: the darkroom can't develop it. Set Image quality RAW", frames_shot);
    }

    for (int i = MIN(nrecent, FOS_RECENT - 1); i > 0; i--)
        recent[i] = recent[i - 1];
    recent[0].no = frames_shot;
    fos_copy(recent[0].time, sizeof(recent[0].time), when + 11, 5);
    snprintf(recent[0].fstop, sizeof(recent[0].fstop), "%s", aperture);
    nrecent = MIN(nrecent + 1, FOS_RECENT);

    leds_until = get_ms_clock() + 2500;
    hud_dirty = 1;

    if (frames_shot == roll_exposures)
    {
        need_wind = 0;
        beep_times(2);
        end_due = get_ms_clock() + 1500;        /* then ask: develop it now? */
        return;
    }

    if (wind_mode)
        need_wind = 1;
}

/* log every new file number since the last poll */
static void poll_frames()
{
    if (!roll_loaded)
        return;

    int now = get_shooting_card()->file_number;
    if (now == last_file_number)
        return;

    int prev = last_file_number;
    last_file_number = now;

    int count = now - prev;
    if (count < 0)
        count += 9999;                  /* IMG_9999 -> IMG_0001 */
    if (prev < 0 || count > 50)
        return;                         /* card swap or counter reset: just resync */

    /* Canon started a new folder; start a log there too so each folder
     * develops on its own (frame numbers keep counting). It does that when
     * the file number goes past 9999, so the files up to IMG_9999 of this
     * batch are still in the old folder, and go in its log (#17). */
    int folder = get_shooting_card()->folder_number;
    int first_new = folder == roll_folder ? count + 1   /* none */
                  : now < prev ? 9999 - prev + 1        /* the first after IMG_9999 */
                  : 1;

    last_shot_ms = get_ms_clock();
    dbg("frames: file %d -> %d, logging %d", prev, now, count);
    for (int i = 1; i <= count; i++)
    {
        if (i == first_new)
        {
            roll_folder = folder;
            update_log_path();
            write_header(" - continued from the previous DCIM folder");
        }
        record_frame((prev + i - 1) % 9999 + 1);
    }
}

/* ---------------------------------------------------------------- the film OS host */

static volatile int ui_running = 0;     /* the film OS owns the screen and the buttons */
static volatile int ui_abort = 0;
static volatile int canon_handover = 0; /* the film OS closed with Canon's screen still held, for the HUD or the plate (hud_step) */
/* the bitmap buffer on the screen as we last drew in it (vram_moved); 0 once
 * Canon has its screen back, when its own flips are none of ours */
static const uint8_t *vram_shown = 0;
static int ui_after = 0;                /* what to do once it has let go */
static const char *ui_left_for = 0;     /* why fos_port_abort had it leave, for the log; 0 if it left by itself */
static int ui_last_mode_poke = 0;
static int ui_last_palette = 0;

enum { AFTER_APPLY = 1, AFTER_CANON_MENU = 2 };

/* buttons, from the GUI task to the film OS task */
#define KEYQ 32
static volatile int keyq[KEYQ];
static volatile int keyq_in = 0, keyq_out = 0;

static void keyq_push(int k)
{
    int next = (keyq_in + 1) % KEYQ;
    if (next != keyq_out)
    {
        keyq[keyq_in] = k;
        keyq_in = next;
    }
}

/* Our palette is fos_pal (RGB). On DIGIC 4 and 5 the bitmap overlay wants
 * Y, Cb, Cr and an opacity code, which we copy from Canon's own white, and
 * one entry is remembered so we notice when other code puts Canon's palette
 * back. On DIGIC 6 and later (FEATURE_VRAM_RGBA) there is no hardware
 * palette: Canon's GUI is an RGBA layer a hardware compositor mixes over
 * LiveView, and Magic Lantern draws by converting an 8-bit canvas of its own
 * into that layer (bmp.c, indexed2rgb, 80 entries). The film OS needs 254
 * colours, so its pages go into the RGBA layer directly through a palette of
 * their own (fos_rgba below), and the screen recomposes with XimrExe(). The
 * same colour pipeline runs on both: RGB -> the screen-colour adjustments ->
 * YUV (fos_screen_yuv), and on RGBA back to RGB (fos_screen_rgb), so System ->
 * Screen colour behaves the same. A palette change must then repaint the
 * screen (on DIGIC 4/5 the hardware recolours it): the canvas is kept in
 * fos_shadow, and palette changes re-convert it (shadow_repaint). */
#ifndef FEATURE_VRAM_RGBA
#define PALETTE_PROBE 200
static uint32_t palette_probe = 0;
#endif

/* a photograph on the screen: its colours in 1..photo_n, at photo_k/256 */
static int photo_mode = 0, photo_n = 0, photo_k = 256;
static uint8_t photo_pal[FOS_PRINT_COLOURS][3];

#ifdef FEATURE_VRAM_RGBA

/* bmp.c's compositor plumbing (bmp.h declares rgb_vram_info; these two
 * only bmp.c itself takes from the stubs) */
extern int XimrExe(void *);
extern struct semaphore *winsys_sem;

static uint32_t fos_rgba[256];          /* the film OS palette, as 0xAARRGGBB */
static uint8_t *fos_shadow = 0;         /* the canvas as last presented (FOS_W x FOS_H) */

/* the top-left of the 720x480 screen inside the RGBA layer (960x540, as
 * bmp.c's conversion loop maps it), in pixels */
static uint32_t *fos_rgba_base()
{
    if (!rgb_vram_info) return 0;
    return (uint32_t *) rgb_vram_info->bitmap_data + BMP_HDMI_OFFSET;
}

/* have the compositor put the layer on the screen, as bmp.c does */
static void fos_rgba_flush()
{
    take_semaphore(winsys_sem, 0);
    XimrExe((void *) XIMR_CONTEXT);
    give_semaphore(winsys_sem);
}

/* all of the layer to transparent black. bmp.c's conversion leaves a pixel
 * alone where the canvas holds 0, so clearing the canvas (clrscr) does not
 * take our pixels off the screen; this does. Canon's own screen comes back
 * with redraw(), as the ML menu's close has it. */
static void fos_rgba_clear()
{
    if (!rgb_vram_info) return;
    memset(rgb_vram_info->bitmap_data, 0, BMP_VRAM_SIZE * 4);
}

/* The HUD or the plate off the shared layer, and nothing of Canon's with it.
 * By the time hud_step sees that a screen of Canon's has come up (ISO, Q, the
 * menu), Canon has drawn it into this same layer, and draws it only once:
 * wiping all of the layer left it blank. So only the pixels that are still as
 * bmp.c's conversion put them there from the canvas go. The canvas goes too,
 * or the next conversion would bring them back. */
extern uint32_t indexed2rgb(uint8_t color);

static void fos_rgba_take_ours()
{
    const uint8_t *canvas = bmp_vram();
    if (rgb_vram_info && canvas)
    {
        canvas -= BMP_HDMI_OFFSET;
        uint32_t *px = (uint32_t *) rgb_vram_info->bitmap_data;
        for (int i = 0; i < BMP_VRAM_SIZE; i++)
            if (canvas[i] && px[i] == indexed2rgb(canvas[i])) px[i] = 0;
    }
    clrscr();                           /* and asks for the recompose (bmp_fill) */
}

static uint32_t fos_rgba_entry(int i)
{
    uint32_t rgb;
    if (!photo_mode)
        rgb = fos_screen_rgb(fos_screen_yuv(i, 255, scr_std, scr_sat, scr_warm, scr_bright), 255);
    else
    {
        const uint8_t *c = i <= photo_n ? photo_pal[i - 1] :
                           i >= FOS_FIXED_BASE && i < FOS_FIXED_BASE + FOS_FIXED_N ? fos_fixed_rgb[i - FOS_FIXED_BASE] : 0;
        uint32_t in = c ? (uint32_t) (c[0] * photo_k >> 8) << 16 | (uint32_t) (c[1] * photo_k >> 8) << 8 | (uint32_t) (c[2] * photo_k >> 8) : 0;
        rgb = fos_screen_rgb(fos_screen_yuv_rgb(in, 255, scr_std, scr_sat, scr_warm, scr_bright), 255);
    }
    return 0xFF000000 | rgb;
}

static void shadow_repaint();

static void palette_ours()
{
    if (!DISPLAY_IS_ON) return;
    fos_rgba[0] = 0;                    /* transparent, as Canon's entry 0 */
    for (int i = 1; i < 255; i++)
        fos_rgba[i] = fos_rgba_entry(i);
    fos_rgba[255] = 0xFF000000;
    shadow_repaint();
}

static void palette_canon()
{
    /* nothing was taken: the film OS wrote pixels, not a palette. Canon
     * repaints its layer when its GUI mode changes (film_ui_close). */
}

#else /* DIGIC 4 and 5: the hardware palette */

static void palette_ours()
{
    if (!DISPLAY_IS_ON) return;
    /* Canon's white tells the opacity and where white sits in luma
     * (its own conversion puts it at 235, not 255) */
    uint32_t white = LCD_Palette[3 * COLOR_WHITE + 2];
    uint32_t opaque = white & 0xFF000000;
    if ((opaque >> 24) < 2) opaque = 0x03000000;
    int white_y = (white >> 16) & 0xFF;
    if (white_y < 180) white_y = 235;
    for (int i = 1; i < 255; i++)
    {
        uint32_t entry;
        if (!photo_mode)
            entry = opaque | fos_screen_yuv(i, white_y, scr_std, scr_sat, scr_warm, scr_bright);
        else
        {
            const uint8_t *c = i <= photo_n ? photo_pal[i - 1] :
                               i >= FOS_FIXED_BASE && i < FOS_FIXED_BASE + FOS_FIXED_N ? fos_fixed_rgb[i - FOS_FIXED_BASE] : 0;
            uint32_t rgb = c ? (uint32_t) (c[0] * photo_k >> 8) << 16 | (uint32_t) (c[1] * photo_k >> 8) << 8 | (uint32_t) (c[2] * photo_k >> 8) : 0;
            entry = opaque | fos_screen_yuv_rgb(rgb, white_y, scr_std, scr_sat, scr_warm, scr_bright);
        }
        if (i == PALETTE_PROBE) palette_probe = entry;
        EngDrvOut(LCD_Palette[3 * i], entry);
        EngDrvOut(LCD_Palette[3 * i + 0x300], entry);
    }
}

static void palette_canon()
{
    for (int i = 1; i < 255; i++)
    {
        EngDrvOut(LCD_Palette[3 * i], LCD_Palette[3 * i + 2]);
        EngDrvOut(LCD_Palette[3 * i + 0x300], LCD_Palette[3 * i + 2]);
    }
}

#endif

/* Canon letting go of the hold on its screen (WINSYS_BMP_DIRTY_BIT_NEG):
 * taken again, so it doesn't draw over ours (#64). Unless it keeps
 * happening: on the 100D (#73) 0.1.6 took it again and again, Canon kept
 * flipping its buffers in answer, and the film OS did nothing but redraw,
 * with Canon still getting the buttons. After a few times in a row the hold
 * is left alone until the camera is restarted, and the camera works as it
 * did on 0.1.5, where the hold was taken once. 1 if it was taken again. */
static int hold_given_up = 0;

static int hold_again(const char *who)
{
    static int times = 0, lost = 0, since = 0;
    if (hold_given_up) return 0;
    int now = get_ms_clock();
    if (!since || now - since > 3000) { since = now ? now : 1; lost = 0; }
    if (++lost > 4)
    {
        hold_given_up = 1;
        dbg("%s: Canon took its screen back %d times in 3 s: this camera doesn't keep the hold, "
            "not taking it again until a restart (#73)", who, lost);
        return 0;
    }
    canon_gui_disable_front_buffer();
    if (times++ % 50 == 0) dbg("%s: Canon took its screen back, held again (seen %d time%s so far)", who, times, times == 1 ? "" : "s");
    return 1;
}

/* Take the display from Canon's GUI the same way the ML menu does:
 * switch Canon to the ML menu GUI mode (LiveView stops drawing its
 * overlays and stops handling keys), wait for it to land, stop Canon from
 * flipping its own bitmap buffer, then turn the bitmap layer back on for
 * us. In that order: ML's menu does the same (piggyback_canon_menu), and
 * 0.1.6, which held the buffer from before the switch so Canon's own menu
 * wouldn't show for a moment outside LiveView (#19), left the 100D with the
 * hold never sticking and the buttons going to Canon (#73). The wait ends
 * as soon as Canon reports the mode, rather than after a fixed 200 ms, so
 * Canon's menu shows for less of a moment than on 0.1.5. On a DSLR shot
 * through its viewfinder the display may be off, and may come on only after
 * Canon reports the mode; the film OS leaves when it finds it off
 * (fos_port_abort). So where it is still off after that wait, it is waited
 * for too, as ML does after asking for Canon's menu (enter_menu_mode): before
 * the hold, so Canon has put its own screen up, and for 1 s at most. */
static void film_ui_open()
{
    NotifyBoxHide();
    if (lv) bmp_off();
    int on_before = DISPLAY_IS_ON, waited = 0;
    SetGUIRequestMode(GUIMODE_ML_MENU);
    int t0 = get_ms_clock(), landed = 0;
    for (int i = 0; i < 30; i++)
    {
        msleep(10);
        if (CURRENT_GUI_MODE == GUIMODE_ML_MENU) { landed = 1; break; }
    }
    msleep(landed ? 50 : 0);                    /* and a moment for its screen to settle */
    if (!DISPLAY_IS_ON)
    {
        int t1 = get_ms_clock();                /* by the clock: a sleep may take longer than asked */
        while (!DISPLAY_IS_ON && get_ms_clock() - t1 < 1000 &&
               !ui_abort && !ml_shutdown_requested && !get_halfshutter_pressed())
            msleep(10);
        waited = get_ms_clock() - t1;
        msleep(DISPLAY_IS_ON ? 50 : 0);
    }
    int on = DISPLAY_IS_ON;
    canon_gui_disable_front_buffer();
    CancelDateTimer();
    clrscr();
    bmp_on();
#ifdef FEATURE_VRAM_RGBA
    /* the pages present into the RGBA layer from here (fos_port_present);
     * the shadow holds the canvas so palette changes can repaint it. Clear
     * the layer so nothing of Canon's shows under the page. */
    if (!fos_shadow)
    {
        fos_shadow = malloc(FOS_W * FOS_H);
        if (!fos_shadow) dbg("film os: no memory for the screen shadow; palette fades will not show");
    }
    if (fos_shadow) memset(fos_shadow, 0, FOS_W * FOS_H);
    fos_rgba_clear();
    fos_rgba_flush();
    /* once: the layer as Canon reports it, against what this port assumes
     * (960 x 540, the screen at +120,+30). A first tester's log says at a
     * glance whether a wrong screen is geometry or something else. */
    static int marv_logged = 0;
    if (!marv_logged && rgb_vram_info)
    {
        marv_logged = 1;
        dbg("film os: RGBA layer %dx%d at %x (opacity %x, flags %x); assumed %dx%d, screen offset %d",
            (int) rgb_vram_info->width, (int) rgb_vram_info->height,
            (uint32_t) (uintptr_t) rgb_vram_info->bitmap_data,
            (uint32_t) (uintptr_t) rgb_vram_info->opacity_data, (uint32_t) rgb_vram_info->flags,
            BMPPITCH, BMP_VRAM_SIZE / BMPPITCH, BMP_HDMI_OFFSET);
    }
#endif
    ui_last_mode_poke = get_ms_clock();
    dbg("film os: open; Canon GUI mode %d (asked %d) after %d ms, hold %s; display %s before, %s at the hold (waited %d ms)",
        CURRENT_GUI_MODE, GUIMODE_ML_MENU, ui_last_mode_poke - t0, hold_given_up ? "given up" : "taken",
        on_before ? "on" : "off", on ? "on" : "off", waited);
}

static void film_ui_close()
{
    /* a page left at once (the shutter button, a Canon dialog) is still on
     * the screen: off it before Canon's palette comes back, or it shows in
     * Canon's colours while the GUI mode changes (#19). In LiveView bmp_off
     * hides it. */
    if (!lv) clrscr();
    palette_canon();
#ifdef FEATURE_VRAM_RGBA
    /* our pixels out of the shared layer before Canon's screen comes back:
     * bmp_off is a stub here, and in LiveView Canon's layer is mostly
     * transparent, so a page left in it would stay on the screen */
    clrscr();
    fos_rgba_clear();
    fos_rgba_flush();
#endif
    if (lv) bmp_off();
    SetGUIRequestMode(0);
    msleep(100);
    /* back to the HUD or the plate: Canon's screen stays held, so it doesn't
     * show between ours (#19, #64). hud_step gives it back if ours doesn't
     * come; Canon's menu (AFTER_CANON_MENU) gets it now. */
    canon_handover = 0;
    if (HUD_HOLDS && hud_enabled && roll_loaded && DISPLAY_IS_ON && !film_movie_mode() && !(ui_after & AFTER_CANON_MENU))
    {
        canon_gui_disable_front_buffer();
        clrscr();
        canon_handover = 1;
        if (lv) bmp_on();
        return;
    }
    vram_shown = 0;
    canon_gui_enable_front_buffer(0);
    clrscr();
    redraw();
    if (lv) bmp_on();
}

static void screen_dim(int on);

/* frame times are kept while the film OS runs and logged when it closes:
 * writing the card in the middle of an animation would stall it */
static struct fos_stat stat_all;

static void ui_task(int open)
{
    keyq_in = keyq_out = 0;
    ui_abort = 0;
    ui_after = 0;
    ui_left_for = 0;
    film_ui_open();
    DBG_STATE("film os: open");
    memset(&stat_all, 0, sizeof(stat_all));

    int t0 = get_ms_clock();
    fos_ui_run(open);
    int ran = get_ms_clock() - t0, on = DISPLAY_IS_ON, gui = CURRENT_GUI_MODE;
    const char *why = ui_left_for ? ui_left_for : "by itself";

    film_ui_close();
    ui_running = 0;
    hud_dirty = 1;
    dbg("film os: left after %d ms: %s; display %s, Canon GUI mode %d", ran, why, on ? "on" : "off", gui);
    DBG_STATE("film os: closed");
    if (stat_all.frames)
    {
        struct fos_stat *s = &stat_all;
        /* the labels painted in the frames are their time too: a frame that read the card for one
         * is the one that stutters, so it is in the total, the rate and the worst. coarse: the
         * frames whose canisters were drawn coarse (the line fits dbg's 192 with five-figure counts) */
        int n = s->frames, total = s->draw_ms + s->paint_ms + s->present_ms + s->rest_ms;
        dbg("film os: %d frames in %d ms = %d/s; per frame %d ms draw (%d canisters) + %d label paint + %d present + %d rest, worst %d, open %d ms, quality %d, %d coarse",
            n, total, total ? n * 1000 / total : 0, s->draw_ms / n, s->cans_ms / n, s->paint_ms / n, s->present_ms / n,
            s->rest_ms / n, s->worst_ms, s->open_ms, fos_can_quality, s->coarse);
    }
    /* every label painted, the ones painted while the shelf rested too: what one costs on this camera */
    if (stat_all.labels)
        dbg("film os: %d labels painted in %d ms (%d ms of it in the frames)",
            stat_all.labels, stat_all.labels_ms, stat_all.paint_ms);

    if (ui_after & AFTER_APPLY)
    {
        apply_film(roll_film);
        expsim_due = 1;
        beep();
        film_capture_check();
    }
    if (dev_busy)
    {
        /* left in the middle of developing */
        dev_busy = 0;
        powersave_permit();
    }
    screen_dim(0);
    if (ui_after & AFTER_CANON_MENU)
        fake_simple_button(BGMT_MENU);
}

static void open_ui(int screen)
{
    if (ui_running)
        return;
    if (!fos_fonts_ready())
    {
        NotifyBox(5000, "Film OS: ML/DATA/" FOS_FONT_FILE " is missing");
        return;
    }
    ui_running = 1;
    /* the same priority as ML's own menu redraw: Canon's tasks still come
     * first, and the film OS rests between frames */
    task_create("film_os", 0x1a, 0x4000, ui_task, (void *) screen);
}

/* ---- what the film OS asks of the camera (see fos.h) */

int fos_port_ms()
{
    return get_ms_clock();
}

static void ui_overdrawn_check(int at_once);

/* A frame that is late already is not held back by a rest every time. The film OS asks for the least
 * there is then (1 ms), and the least msleep has is one of the camera's 10 ms ticks: on a moving shelf
 * that was 11 ms of every 74 (an EOS M's log: 48 drawing, 12 on the screen, 11 resting, 13 frames a
 * second). The tasks below ours wait for us to rest, so they still get their tick every REST_EVERY
 * ms; the ones above take the processor when they want it, rest or no rest. While a roll develops
 * every rest is kept: that goes on for minutes, and nothing is on the screen to stutter. */
#define REST_EVERY 200
static int rest_due(int ms, int now)
{
    static int rested_at = 0;
    if (ms <= 1 && !dev_busy && now - rested_at < REST_EVERY) return 0;
    rested_at = now;
    return 1;
}

void fos_port_sleep(int ms)
{
    int t_in = get_ms_clock();
    if (dev_busy && burst_from && t_in - burst_from > burst_max) burst_max = t_in - burst_from;
    if (rest_due(ms, t_in)) msleep(ms);
    int now = get_ms_clock();
    /* While a roll develops, one longer rest every other second besides the
     * short ones: the least of Canon's tasks run only while the film OS
     * rests, and in three crashes a queue one of them feeds had filled up
     * (watch_task_fn). 150 of every 2000 ms: a develop ~8% longer. */
    static int last_breath = 0;
    if (dev_busy && now - last_breath > 2000)
    {
        msleep(150);
        last_breath = now = get_ms_clock();
    }
    else if (!dev_busy) last_breath = now;

    /* the Canon dialog under us times out unless poked (CONFIG_MENU_TIMEOUT_FIX) */
    if (lv && now - ui_last_mode_poke > 2000)
    {
        SetGUIRequestMode(GUIMODE_ML_MENU);
        ui_last_mode_poke = now;
    }
    /* other code (ML's powersave, clear overlays) may put Canon's palette
     * back: check one entry every frame, rewrite all of them now and then */
    static int last_wake = 0;
    if (dev_busy && now - last_wake > 5000)
    {
        idle_wakeup_reset_counters(-10);
        last_wake = now;
    }
#ifndef FEATURE_VRAM_RGBA
    uint32_t probe = shamem_read(LCD_Palette[3 * PALETTE_PROBE]);
    if ((probe && probe != palette_probe) || now - ui_last_palette > 1000)
    {
        palette_ours();
        ui_last_palette = now;
    }
#endif
    /* Canon can let go of the hold on its screen by itself (a dialog of its
     * own changing under us): take it again, and look for what it drew now;
     * not on a camera that never keeps it (#73, hold_again) */
    int let_go = !canon_gui_front_buffer_disabled() && hold_again("film os");
    ui_overdrawn_check(let_go);
    burst_from = get_ms_clock();        /* the working burst until the next rest (the watch) */
}

int fos_port_key()
{
    if (keyq_out == keyq_in)
        return FK_NONE;
    int k = keyq[keyq_out];
    keyq_out = (keyq_out + 1) % KEYQ;
    return k;
}

int fos_port_abort()
{
    ui_left_for = ui_abort ? "shutter or REC button" : ml_shutdown_requested ? "power off" :
                  get_halfshutter_pressed() ? "half-press" : !DISPLAY_IS_ON ? "display off" : 0;
    if (ui_left_for)
        return 1;
    /* a Canon dialog took over (low battery, card door...): give the mode
     * request time to land, then let go if Canon keeps something else up */
    static int mismatch_since = 0;
    int now = get_ms_clock();
    if (CURRENT_GUI_MODE == GUIMODE_ML_MENU)
        mismatch_since = 0;
    else if (!mismatch_since)
        mismatch_since = now;
    else if (now - mismatch_since > 1500)
    {
        dbg("film os: Canon GUI mode %d, leaving", CURRENT_GUI_MODE);
        mismatch_since = 0;
        ui_left_for = "Canon's GUI mode";
        return 1;
    }
    return 0;
}

/* Canon drawing over our screen. On some DSLRs Canon keeps drawing its own
 * screen straight onto the one we show, with its buffer held or not: over
 * the top plate on the 50D, 500D, 550D, 600D and 6D (#43 #44 #64 #17), over
 * the film OS on the 60D (its exposure scale, #25 #49), the 550D (its
 * battery icon, #50) and the 600D (#64). Each row we put on the screen
 * leaves a sum of what it holds (the film OS's rows as they're presented,
 * the plate's as they're copied: the two never show at once, so they share
 * it). Every 50 ms half the rows are read back; once a row no longer
 * matches, all of them are, and the rows Canon drew on are put back at
 * once, from what we drew (the film OS's canvas, the plate's rows). If it
 * never matches for 2 s (Canon drawing all the time, or a camera that
 * doesn't read back what we wrote), the check rests for 5 s, then 10, up to
 * a minute, so it can't keep painting without end. The log counts how many
 * times it found Canon's drawing and says on which rows, every 50th time. */
static uint16_t shown_sum[FOS_H];        /* 16 bits a row: 1 KB less at boot, and a 1 in 65,536 miss */

static uint16_t row_sum(const uint8_t *row)
{
    const uint32_t *w = (const uint32_t *) row, *end = w + FOS_W / 4;
    uint32_t a = 0, b = 0;
    /* every other 4 pixels, four of them a turn: the same sum as one a turn, and a third fewer
     * instructions (the loop's own count and branch were as much as its work), on every row put on
     * the screen and on half the rows every 50 ms */
    for (; w + 8 <= end; w += 8)
    {
        a += w[0]; b += a;
        a += w[2]; b += a;
        a += w[4]; b += a;
        a += w[6]; b += a;
    }
    for (; w < end; w += 2) { a += w[0]; b += a; }
    uint32_t h = a ^ (b << 1);
    return (uint16_t) (h ^ (h >> 16));
}

struct overdraw_check { const char *what; int half, in_a_row, rest, resting_until, times; };

/* 1 if the buffer on the screen isn't the one we last drew in: Canon put
 * its other one in front (its screen, not ours, until we draw it there).
 * Logged, so a tester's log tells that apart from Canon drawing over ours;
 * not after Canon had its screen back (vram_shown 0), when flipping its
 * buffers is its own business. */
static int vram_moved(const uint8_t *vram)
{
    static int times = 0;
    if (vram == vram_shown) return 0;
    if (vram_shown && times++ % 50 == 0)
        dbg("screen: Canon put its other buffer on the screen, %x -> %x (seen %d time%s so far)",
            (uint32_t) (uintptr_t) vram_shown, (uint32_t) (uintptr_t) vram, times, times == 1 ? "" : "s");
    vram_shown = vram;
    return 1;
}

/* how many rows of vram Canon has drawn over since their sums were taken:
 * the first and the last in *y0, *y1, each marked in stale (a bit a row)
 * if it is given */
static int overdrawn(struct overdraw_check *o, const uint8_t *vram, uint8_t *stale, int *y0, int *y1)
{
    int now = get_ms_clock();
    if (o->resting_until && now - o->resting_until < 0) return 0;
    o->resting_until = 0;
    o->half ^= 1;
    int y = o->half;
    for (; y < FOS_H; y += 2)
        if (row_sum(vram + y * BMPPITCH) != shown_sum[y])
            break;
    int n = 0;
    if (y < FOS_H)
        for (y = 0; y < FOS_H; y++)
            if (row_sum(vram + y * BMPPITCH) != shown_sum[y])
            {
                if (!n++) *y0 = y;
                *y1 = y;
                if (stale) stale[y >> 3] |= 1 << (y & 7);
            }
    if (!n)
    {
        o->in_a_row = 0;
        o->rest = 0;
        return 0;
    }
    if (++o->in_a_row > 40)
    {
        o->in_a_row = 0;
        o->rest = o->rest ? MIN(o->rest * 2, 60000) : 5000;
        o->resting_until = (now + o->rest) ? now + o->rest : 1;
        dbg("%s: drawn over for 2 s on end (rows %d-%d), not checking for %d s", o->what, *y0, *y1, o->rest / 1000);
        return 0;
    }
    if (o->times++ % 50 == 0)
        dbg("%s: Canon drew over rows %d-%d (%d of them), put back; seen %d time%s so far, logged every 50th",
            o->what, *y0, *y1, n, o->times, o->times == 1 ? "" : "s");
    return n;
}

#ifdef FEATURE_VRAM_RGBA

/* The RGBA layer is shared with Canon outright (the front-buffer hold is a
 * stub here), so instead of reading sums back, the whole screen goes back up
 * from the shadow twice a second, and at once when asked. Half a second is
 * the longest Canon's drawing can show; the paint is some 350 K lookups and
 * 1.4 MB of writes, nothing next to LiveView. */
static void shadow_repaint()
{
    if (!ui_running || !fos_shadow || !DISPLAY_IS_ON) return;
    uint32_t *base = fos_rgba_base();
    if (!base) return;
    for (int y = 0; y < FOS_H; y++)
    {
        const uint8_t *src = fos_shadow + y * FOS_W;
        uint32_t *dst = base + y * BMPPITCH;
        for (int x = 0; x < FOS_W; x++)
            dst[x] = fos_rgba[src[x]];
    }
    fos_rgba_flush();
}

static void ui_overdrawn_check(int at_once)
{
    static int last = 0;
    int now = get_ms_clock();
    if (now - last < 500 && !at_once) return;
    last = now;
    shadow_repaint();
}

void fos_port_present(const uint8_t *rows, int pitch, int y0, int y1)
{
    uint32_t *base = fos_rgba_base();
    if (!base || !DISPLAY_IS_ON)
        return;
    y0 = COERCE(y0, 0, FOS_H);
    y1 = COERCE(y1, y0, FOS_H);
    for (int y = y0; y < y1; y++)
    {
        const uint8_t *src = rows + (y - y0) * pitch;
        if (fos_shadow) memcpy(fos_shadow + y * FOS_W, src, FOS_W);
        uint32_t *dst = base + y * BMPPITCH;
        for (int x = 0; x < FOS_W; x++)
            dst[x] = fos_rgba[src[x]];
    }
    if (y1 > y0)
    {
        OP_IN("refreshing the screen");
        fos_rgba_flush();
        OP_OUT();
    }
}

#else /* DIGIC 4 and 5: the palette bitmap, read-back checks */

static void ui_overdrawn_check(int at_once)
{
    static struct overdraw_check check = { .what = "film os" };
    static int last = 0;
    int now = get_ms_clock();
    if (now - last < 50 && !at_once) return;
    last = now;
    uint8_t *vram = bmp_vram_real();
    if (!vram || !DISPLAY_IS_ON) return;
    int y0, y1;
    if (vram_moved(vram))
    {
        /* all of ours into the buffer now in front; not again within 300 ms,
         * so a camera flipping its buffers every frame (the 100D on 0.1.6,
         * #73) leaves the film OS time for its buttons */
        static int moved_at = 0;
        if (now - moved_at > 300)
        {
            moved_at = now ? now : 1;
            fos_ui_overdrawn(0, FOS_H);
        }
    }
    else if (overdrawn(&check, vram, 0, &y0, &y1))
        fos_ui_overdrawn(y0, y1 + 1);
}

void fos_port_present(const uint8_t *rows, int pitch, int y0, int y1)
{
    uint8_t *vram = bmp_vram_real();
    if (!vram || !DISPLAY_IS_ON)
        return;
    y0 = COERCE(y0, 0, FOS_H);
    y1 = COERCE(y1, y0, FOS_H);
    for (int y = y0; y < y1; y++)
    {
        memcpy(vram + y * BMPPITCH, rows + (y - y0) * pitch, FOS_W);
        shown_sum[y] = row_sum(vram + y * BMPPITCH);
    }
}

#endif /* FEATURE_VRAM_RGBA */

void fos_port_palette()
{
#ifndef FEATURE_VRAM_RGBA
    /* once: Canon's own entries, to check the colour conversion against */
    static int logged = 0;
    if (!logged && debug_log)
    {
        logged = 1;
        dbg("canon palette 1-7: %08x %08x %08x %08x %08x %08x %08x",
            LCD_Palette[3 * 1 + 2], LCD_Palette[3 * 2 + 2], LCD_Palette[3 * 3 + 2], LCD_Palette[3 * 4 + 2],
            LCD_Palette[3 * 5 + 2], LCD_Palette[3 * 6 + 2], LCD_Palette[3 * 7 + 2]);
        dbg("canon palette 8-15: %08x %08x %08x %08x %08x %08x %08x %08x",
            LCD_Palette[3 * 8 + 2], LCD_Palette[3 * 9 + 2], LCD_Palette[3 * 10 + 2], LCD_Palette[3 * 11 + 2],
            LCD_Palette[3 * 12 + 2], LCD_Palette[3 * 13 + 2], LCD_Palette[3 * 14 + 2], LCD_Palette[3 * 15 + 2]);
    }
#endif
    photo_mode = 0;
    palette_ours();
    ui_last_palette = get_ms_clock();
}

void fos_port_photo(const uint8_t (*pal)[3], int n, int k)
{
    photo_n = COERCE(n, 0, FOS_PRINT_COLOURS);
    memcpy(photo_pal, pal, photo_n * 3);
    photo_k = COERCE(k, 0, 256);
    photo_mode = 1;
    palette_ours();
    ui_last_palette = get_ms_clock();
}

void fos_port_log(const char *msg)
{
    dbg("%s", msg);
}

int fos_port_dev_cap()
{
    return 0;
}

/* ---- the card */

const char *fos_port_card()
{
    static char root[8];
    snprintf(root, sizeof(root), "%s:/", get_shooting_card()->drive_letter);
    return root;
}

/* how long the card takes, so a log tells the card's part of a develop from the CPU's: the reads, the
 * seeks and the writes since the last line, said when a file closes once the reads have come to a
 * megabyte (a RAW file) or the writes to a quarter of one (a print's JPEG).  The read's time is in
 * two parts, the card's own and the copy out of the buffer Canon's DMA fills. */
static int read_bytes, read_calls, seek_calls, write_bytes, write_calls;
static uint64_t read_us, copy_us, seek_us, write_us;

void *fos_port_open(const char *path, int write)
{
    /* the path names its card; fos_lab looks on the other one itself */
    if (!path || !*path) return 0;
    OP_IN(write ? "creating a file" : "opening a file");
    void *f = write ? FIO_CreateFile(path) : FIO_OpenFile(path, O_RDONLY | O_SYNC);
    OP_OUT();
    return f;
}

/* Canon reads files by DMA: into memory the CPU caches, it goes through
 * an uncached buffer. Taken at start (card_buffer), while there is memory
 * for it: on a 5D Mark II, asked for only when the darkroom first read a
 * roll's log, it wasn't there, and every read came back empty (#10). */
#ifdef FEATURE_FILMOS_CORE
#define BOUNCE (256 * 1024)     /* a RAW chunk (192 KB, fos_dev.c) in one read; a quarter of it if there is no room */
#else
#define BOUNCE (64 * 1024)
#endif
static uint8_t *bounce = 0;
static int bounce_size = 0;

static int card_buffer()
{
    for (int size = BOUNCE; !bounce && size >= 4096; size /= 4)
    {
        bounce = fio_malloc(size);
        if (bounce) bounce_size = size;
        else dbg("read: no %d-byte buffer for card reads", size);
    }
    return bounce != 0;
}

static int card_read(void *f, void *buf, int size);

int fos_port_read(void *f, void *buf, int size)
{
    OP_IN("reading the card");
    int got = card_read(f, buf, size);
    OP_OUT();
    if (got > 0) read_bytes += got;
    read_calls++;
    return got;
}

static int card_read(void *f, void *buf, int size)
{
    if (buf != CACHEABLE(buf))
    {
        uint64_t t0 = get_us_clock();
        int got = FIO_ReadFile(f, buf, size);
        read_us += get_us_clock() - t0;
        return got;
    }
    if (!card_buffer()) return -1;
    int done = 0;
    while (done < size)
    {
        int n = MIN(size - done, bounce_size);
        uint64_t t0 = get_us_clock();
        int got = FIO_ReadFile(f, UNCACHEABLE(bounce), n);
        uint64_t t1 = get_us_clock();
        read_us += t1 - t0;
        if (got <= 0) break;
        /* in words whatever buf's alignment: memcpy would read the uncached buffer a byte at a time */
        fos_wcopy((uint8_t *) buf + done, UNCACHEABLE(bounce), got);
        copy_us += get_us_clock() - t1;
        done += got;
        if (got < n) break;
    }
    return done;
}

int fos_port_write(void *f, const void *buf, int size)
{
    uint64_t t0 = get_us_clock();
    OP_IN("writing the card");
    int put = FIO_WriteFile(f, buf, size);
    OP_OUT();
    write_us += get_us_clock() - t0;
    if (put > 0) write_bytes += put;
    write_calls++;
    return put;
}

int fos_port_seek(void *f, int offset)
{
    uint64_t t0 = get_us_clock();
    OP_IN("seeking the card");
    int at = FIO_SeekSkipFile(f, offset, SEEK_SET);
    OP_OUT();
    seek_us += get_us_clock() - t0;
    seek_calls++;
    return at == offset ? 0 : -1;
}

void fos_port_close(void *f)
{
    OP_IN("closing a file");
    if (f) FIO_CloseFile(f);
    OP_OUT();
    if (read_bytes >= 1024 * 1024)
    {
        int ms = (int) (read_us / 1000), all = (int) ((read_us + copy_us + seek_us) / 1000);
        dbg("card: %d KB read in %d ms: card %d ms in %d reads (%d KB/s), copy %d ms, %d seeks %d ms",
            read_bytes / 1024, all, ms, read_calls, ms > 0 ? (int) ((int64_t) read_bytes / ms * 1000 / 1024) : 0,
            (int) (copy_us / 1000), seek_calls, (int) (seek_us / 1000));
        read_bytes = read_calls = seek_calls = 0;
        read_us = copy_us = seek_us = 0;
    }
    if (write_bytes >= 256 * 1024)
    {
        int ms = (int) (write_us / 1000);
        dbg("card: %d KB written in %d ms, %d writes (%d KB/s)", write_bytes / 1024, ms, write_calls,
            ms > 0 ? (int) ((int64_t) write_bytes / ms * 1000 / 1024) : 0);
        write_bytes = write_calls = 0;
        write_us = 0;
    }
}

/* FOS_TRY_LJDEC: off in every build.  The first camera test of this (EOS M 2.0.2, 2026-12-19) stopped
 * the darkroom at the first frame: the log ends at the frame's "dev: ... raw" line with none of the
 * lines below, the film OS no longer answered its keys, and the camera had to be switched off.  So one
 * of the steps before the first line never came back; each now says so before it starts, for a build
 * made on purpose to find which.  No build registers it until that is known and put right. */
#if defined(FEATURE_FILMOS_CORE) && defined(FOS_TRY_LJDEC)
/* Canon's own lossless JPEG decoder, a test of M-Film Core on the EOS M 2.0.2: the engine that wrote
 * the CR2 can read it back, which ML's mlv_play and pic_view already do for lossless MLV and DNG
 * frames (modules/silent/lossless.c, the addresses there).  The darkroom asks for it on the first two
 * frames it develops after the camera starts, at 14 and then 16 bits, and compares what it wrote with
 * its own decode as that goes along; the print is still made from its own decode.  Nothing here waits
 * forever: a decode that has not finished in 10 s is left alone, its memory with it, and not asked for
 * again until the camera restarts. */
#include <exmem.h>
#include <raw.h>

struct ljdec_args
{
    void *address;
    int depth_type;
    int is_not_16bpp;
    int x_2;
    int x_1;
    int x_mul;
    int y_2;
    int ysize_raw;
    int y_mul;
};

static void (*ljdec_setup)(struct ljdec_args *args, void (*read_cbr)(int *), void (*done_cbr)(int *), int *ctx, int *a5);
static void (*ljdec_start)(struct memSuite *src);
static void (*ljdec_cleanup)(void);
static struct semaphore *ljdec_sem;
static int ljdec_off;                       /* no decoder, or one that did not finish */
static struct memSuite *ljdec_dst;
static const uint8_t *ljdec_out;
static int ljdec_bpp;

static void ljdec_done(int *ctx) { (void) ctx; give_semaphore(ljdec_sem); }
static void ljdec_read(int *ctx) { (void) ctx; }

/* a suite of one block of size bytes: shoot memory, or one of the RAW buffers if that is too broken up */
static struct memSuite *ljdec_block(int size, int *srm)
{
    *srm = 0;
    struct memSuite *m = shoot_malloc_suite_contig(size);
    if (m) return m;
    m = srm_malloc_suite(1);
    if (m && (int) GetSizeOfMemoryChunk(GetFirstChunkFromSuite(m)) >= size) { *srm = 1; return m; }
    if (m) srm_free_suite(m);
    return 0;
}

static int ljdec_dst_srm;

static int ljdec_decode(const char *path, int off, int len, int w, int h, int bpp, int *read_ms_out, int *dec_ms)
{
    if (ljdec_off || ljdec_dst || len <= 0 || w <= 0 || h <= 0 || (w & 7)) return -1;
    if (!ljdec_setup)
    {
        if (!is_camera("EOSM", "2.0.2")) { ljdec_off = 1; return -1; }
        ljdec_setup   = (void *) 0xFF42DBD0;
        ljdec_start   = (void *) 0xFF42DC98;
        ljdec_cleanup = (void *) 0xFF42DDFC;
        ljdec_sem = create_named_semaphore("fos_ljdec", SEM_CREATE_LOCKED);
        if (!ljdec_sem) { ljdec_off = 1; return -1; }
    }
    int out_size = bpp == 16 ? w * h * 2 : w * h * 14 / 8;
    int src_srm = 0;
    int t0 = get_ms_clock();
    dbg("ljpeg: asking for a %d KB block for the RAW strip", len / 1024);
    struct memSuite *src = ljdec_block(len, &src_srm);
    if (!src) { dbg("ljpeg: no %d KB block for the RAW strip", len / 1024); return -1; }
    dbg("ljpeg: got it (%s); asking for a %d KB block for the decoded frame", src_srm ? "a RAW buffer" : "shoot memory", out_size / 1024);
    struct memSuite *dst = ljdec_block(out_size, &ljdec_dst_srm);
    if (!dst)
    {
        dbg("ljpeg: no %d KB block for the decoded frame", out_size / 1024);
        if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
        return -1;
    }
    void *in = GetMemoryAddressOfMemoryChunk(GetFirstChunkFromSuite(src));
    void *out = GetMemoryAddressOfMemoryChunk(GetFirstChunkFromSuite(dst));
    int got = -1;
    dbg("ljpeg: got it (%s); reading the strip to %x, the frame goes to %x", ljdec_dst_srm ? "a RAW buffer" : "shoot memory", in, out);
    FILE *f = FIO_OpenFile(path, O_RDONLY | O_SYNC);
    if (f)
    {
        if (FIO_SeekSkipFile(f, off, SEEK_SET) == off) got = FIO_ReadFile(f, in, len);
        FIO_CloseFile(f);
    }
    int t1 = get_ms_clock();
    if (got != len)
    {
        dbg("ljpeg: read %d of %d bytes", got, len);
        if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
        if (ljdec_dst_srm) srm_free_suite(dst); else shoot_free_suite(dst);
        return -1;
    }
    struct ljdec_args a;
    memset(&a, 0, sizeof(a));
    a.address = out;
    a.depth_type = 4;
    a.is_not_16bpp = bpp == 16 ? 0 : 1;
    a.x_1 = w;
    a.ysize_raw = h;
    int ctx = 0;
    dbg("ljpeg: read; setting Canon's decoder up");
    ljdec_setup(&a, ljdec_read, ljdec_done, &ctx, &ctx);
    dbg("ljpeg: set up; starting it");
    ljdec_start(src);
    dbg("ljpeg: started; waiting for it");
    if (take_semaphore(ljdec_sem, 10000) != 0)
    {
        /* still running, or never started: its memory may still be written, so it is not given back */
        ljdec_off = 1;
        dbg("ljpeg: Canon's decoder did not finish in 10 s (%d bits); not asked again", bpp);
        return -1;
    }
    ljdec_cleanup();
    if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
    int t2 = get_ms_clock();
    dbg("ljpeg: %d KB strip read in %d ms, Canon's decoder %d ms, %d x %d at %d bits", len / 1024, t1 - t0, t2 - t1, w, h, bpp);
    ljdec_dst = dst;
    ljdec_out = out;
    ljdec_bpp = bpp;
    *read_ms_out = t1 - t0;
    *dec_ms = t2 - t1;
    return 0;
}

/* sample i of what the decoder wrote, in memory order: 16 bits, or Canon's 14 packed 8 to 14 bytes */
static int ljdec_px(int i)
{
    if (!ljdec_out || i < 0) return -1;
    if (ljdec_bpp == 16) return ((const uint16_t *) ljdec_out)[i];
    const struct raw_pixblock *p = (const struct raw_pixblock *) (ljdec_out + (i >> 3) * 14);
    switch (i & 7)
    {
        case 0: return p->a;
        case 1: return p->b_lo | (p->b_hi << 12);
        case 2: return p->c_lo | (p->c_hi << 10);
        case 3: return p->d_lo | (p->d_hi << 8);
        case 4: return p->e_lo | (p->e_hi << 6);
        case 5: return p->f_lo | (p->f_hi << 4);
        case 6: return p->g_lo | (p->g_hi << 2);
        default: return p->h;
    }
}

static void ljdec_release(void)
{
    if (ljdec_dst)
    {
        if (ljdec_dst_srm) srm_free_suite(ljdec_dst); else shoot_free_suite(ljdec_dst);
    }
    ljdec_dst = 0;
    ljdec_out = 0;
}

static const struct fos_hwdec ljdec = { ljdec_decode, ljdec_px, ljdec_release };
#endif

/* A DCIM folder holds up to 9999 frames; a folder whose entries go round in
 * a circle (a card damaged by a power cut) would keep the film OS listing it
 * for ever, so it stops well past that (#266) */
#define LIST_MAX 20000
static int listed_size;

int fos_port_list(const char *dir, int (*fn)(void *ctx, const char *name, int is_dir), void *ctx)
{
    char path[FIO_MAX_PATH_LENGTH];
    int len = snprintf(path, sizeof(path), "%s", dir);
    if (len > 0 && len < (int) sizeof(path) - 1 && path[len - 1] != '/') strcat(path, "/");
    struct fio_file file;
    struct fio_dirent *d = FIO_FindFirstEx(path, &file);
    if (IS_ERROR(d)) return -1;
    int n = 0, seen = 0;
    do
    {
        if (++seen > LIST_MAX)
        {
            dbg("list: %s has more than %d entries, stopped there", dir, LIST_MAX);
            break;
        }
        if (file.name[0] == '.') continue;
        n++;
        listed_size = (file.mode & ATTR_DIRECTORY) ? 0 : (int) file.size;
        if (!fn(ctx, file.name, (file.mode & ATTR_DIRECTORY) != 0)) break;
    }
    while (FIO_FindNextEx(d, &file) == 0);
    FIO_FindClose(d);
    return n;
}

int fos_port_listed_size()
{
    return listed_size;
}

int fos_port_size(const char *path)
{
    uint32_t size = 0;
    if (!path || !*path || FIO_GetFileSize(path, &size) != 0) return -1;
    return (int) size;
}

int fos_port_mkdir(const char *path)
{
    if (!path || !*path) return -1;
    if (is_dir(path)) return 0;

    char sub[FIO_MAX_PATH_LENGTH];
    int len = snprintf(sub, sizeof(sub), "%s", path);
    if (len <= 0 || len >= (int) sizeof(sub)) return -1;

    /* Strip trailing slashes */
    while (len > 0 && (sub[len - 1] == '/' || sub[len - 1] == '\\'))
    {
        sub[--len] = 0;
    }

    /* Create parent directories recursively */
    for (char *p = sub + 1; *p; p++)
    {
        if (*p == '/' || *p == '\\')
        {
            char c = *p;
            *p = 0;
            if (p - sub > 2 || (p - sub == 2 && sub[1] != ':'))
            {
                if (!is_dir(sub))
                {
                    FIO_CreateDirectory(sub);
                }
            }
            *p = c;
        }
    }
    FIO_CreateDirectory(sub);
    return is_dir(sub) ? 0 : -1;
}

/* Canon's FIO_RemoveFile, for a file or an empty folder. Whether it takes a
 * folder on every camera isn't known, so what counts is that the path is
 * gone afterwards, as a folder and as a file. */
int fos_port_remove(const char *path)
{
    OP_IN("removing a file");
    FIO_RemoveFile(path);
    OP_OUT();
    if (is_dir(path)) return -1;
    FILE *f = FIO_OpenFile(path, O_RDONLY | O_SYNC);
    if (f) FIO_CloseFile(f);
    return f ? -1 : 0;
}

void *fos_port_alloc(int size)
{
    OP_IN("taking memory");
    void *p = tmp_malloc(size);
    OP_OUT();
    if (!p) dbg("alloc: %d bytes failed", size);
    return p;
}

void fos_port_free(void *p)
{
    OP_IN("giving memory back");
    if (p) free(p);
    OP_OUT();
}

/* memory that stays, for the chosen language's file: cached, as the fonts' is */
void *fos_port_keep(int size)
{
    void *p = malloc(size);
    if (!p) dbg("keep: %d bytes failed", size);
    return p;
}

void fos_port_unkeep(void *p)
{
    if (p) free(p);
}

void fos_port_roll(struct fos_roll *r)
{
    if (roll_loaded && !recent_valid)
    {
        update_log_path();
        read_back_log();
    }
    memset(r, 0, sizeof(*r));
    r->loaded = roll_loaded;
    r->number = roll_number;
    r->film = COERCE(roll_film, 0, fos_nfilms - 1);
    r->exposures = roll_exposures;
    r->shot = frames_shot;
    r->need_wind = need_wind;
    snprintf(r->loaded_at, sizeof(r->loaded_at), "%s", loaded_at);
    r->nrecent = nrecent;
    for (int i = 0; i < nrecent && i < FOS_RECENT; i++)
    {
        r->recent[i].no = recent[i].no;
        memcpy(r->recent[i].time, recent[i].time, sizeof(r->recent[i].time));
        memcpy(r->recent[i].fstop, recent[i].fstop, sizeof(r->recent[i].fstop));
    }
}

/* Screen orientation on the swivel screens (60D, 600D, 650D, 700D, 70D, #49).
 * Canon turns the whole screen, its own and ours, by the hinge's switch. A
 * broken switch leaves it the wrong way round, and Canon's menu has nothing
 * to set it by hand; ML's Display menu does it once, until the switch says
 * otherwise. With an orientation set here, Canon's NormalDisplay /
 * ReverseDisplay / MirrorDisplay put it back whenever the camera changes it
 * (Canon's 0 normal, 1 reverse, 2 mirror, as in ML's display_orientation_toggle).
 * Back on Auto, the screen goes back to the way Canon last turned it. */
#if defined(CONFIG_VARIANGLE_DISPLAY) && defined(DISPLAY_ORIENTATION)
#define CAN_FLIP 1
extern void NormalDisplay();
extern void ReverseDisplay();
extern void MirrorDisplay();

static void flip_to(int o)
{
    if (o == 0) NormalDisplay();
    else if (o == 1) ReverseDisplay();
    else MirrorDisplay();
}

static void flip_step(int now_please)
{
    static int canon_had = -1, we_set = -1, last = 0, times = 0;
    if (!DISPLAY_IS_ON) return;
    int o = DISPLAY_ORIENTATION;
    if (o < 0 || o > 2) return;
    if (!scr_flip)
    {
        /* back to Auto: the way Canon last turned it */
        if (canon_had >= 0 && o != canon_had) flip_to(canon_had);
        canon_had = we_set = -1;
        return;
    }
    int want = COERCE(scr_flip - 1, 0, 2);
    if (o == want) return;
    int now = get_ms_clock();
    if (!now_please && last && now - last < 300) return;   /* give Canon's change time to land */
    last = now ? now : 1;
    /* not the way we last set it: Canon turned it, and that is the hinge's
     * latest word (the first time, its word from before). Auto goes back to that */
    if (o != we_set) canon_had = o;
    if (times++ < 20) dbg("screen: orientation %d (Canon's %d), set %d", o, canon_had, want);
    we_set = want;
    flip_to(want);
}
#else
#define CAN_FLIP 0
static void flip_step(int now_please) { (void) now_please; }
#endif

static int *setting_var(int s)
{
    switch (s)
    {
        case FS_HUD:        return &hud_enabled;
        case FS_LEDS:       return &leds_on_half;
        case FS_FOCUS:      return &focus_screen;
        case FS_WIND:       return &wind_mode;
        case FS_APKEYS:     return &aperture_keys;
        case FS_LENS_WIDE:  return &lens_widest;
        case FS_FSTOP:      return &manual_fstop;
        case FS_STARTUP:    return &startup_picker;
        case FS_PLAYLOCK:   return &play_lock;
        case FS_BOOTANIM:   return &boot_anim;
        case FS_DEBUG:      return &debug_log;
        case FS_MODE:       return &film_mode;
        case FS_FILM:       return &film_sel;
        case FS_EXP:        return &exp_sel;
        case FS_SCR_STD:    return &scr_std;
        case FS_SCR_SAT:    return &scr_sat;
        case FS_SCR_WARM:   return &scr_warm;
        case FS_SCR_BRIGHT: return &scr_bright;
        case FS_SCR_FLIP:   return &scr_flip;
        case FS_EXPSIM:     return &expsim_set;
        case FS_HUD_STYLE:  return &hud_style;
        case FS_HUD_BATT:   return &hud_batt;
        case FS_SIZE:       return &print_size;
        case FS_STAMP:      return &date_stamp;
        case FS_PUSH:       return &push_process;
        case FS_RECENT:     return &recent_films;
        case FS_ISO_LOCK:   return &iso_lock;
        case FS_FAV:        return &fav_films;
        case FS_FAV2:       return &fav_fifth;
        case FS_FADE:       return &page_fade;
        case FS_CANON_OFF:  return &canon_hidden;
        case FS_LANG:       return &lang_set;
    }
    return 0;
}

/* The language of Canon's own menu, for Settings > Language: Auto. Canon keeps it in a property that
 * Magic Lantern names and nothing in it reads; which number is which language is not known yet, so
 * this only writes the number in the log (the handler is heard only in a build whose film OS is in
 * autoexec.bin), and Auto is English until the numbers are. */
#ifdef FEATURE_FILMOS_CORE
static int canon_lang = -1;
PROP_HANDLER(PROP_LANGUAGE)
{
    canon_lang = buf[0];
}
#else
#define canon_lang (-1)
#endif

static int cam_lang()
{
    static int said = -2;
    if (canon_lang != said)
    {
        said = canon_lang;
        dbg("language: Canon's menu language is %d", canon_lang);
    }
    return -1;
}

int fos_port_get(int s)
{
    int *v = setting_var(s);
    if (s == FS_FSTOP) return current_fstop();
    if (s == FS_SCR_FLIP && !CAN_FLIP) return -1;
    if (s == FS_EXPSIM) return expsim_get();
    if (s == FS_FLASH) return flash_get();
    if (s == FS_CAM_LANG) return cam_lang();
    if (s == FS_CAF) return is_continuous_af() ? 1 : 0;
#if !FOS_PROP_WRITES
    if (s == FS_ISO_LOCK) return -1;                    /* the 1300D, 6D2: Magic Lantern can't set the ISO */
#endif
    if (s == FS_WIND) return wind_mode ? 1 : 0;
    if (s == FS_HUD_STYLE) return COERCE(hud_style, 0, FOS_HUD_STYLES - 1);
    if (s == FS_SIZE) return COERCE(print_size, 0, FOS_SIZES - 1);
    if (s == FS_PUSH) return COERCE(push_process, 0, FOS_PUSHES - 1);
    if (s == FS_CANON_OFF && !FOS_LV_ONLY) return -1;   /* a DSLR always holds Canon's screen under ours */
    return v ? *v : 0;
}

void fos_port_set(int s, int value)
{
    int *v = setting_var(s);
    if (v) *v = value;
    hud_dirty = 1;
    if (s == FS_SCR_FLIP) flip_step(1);
    if (s == FS_EXPSIM) expsim_due = 1;
    if (s == FS_FLASH) flash_due = value ? 1 : 0;
    /* screen colour: the whole film OS changes at once */
    if (s == FS_SCR_STD || s == FS_SCR_SAT || s == FS_SCR_WARM || s == FS_SCR_BRIGHT)
    {
        palette_ours();
        ui_last_palette = get_ms_clock();
    }
}

/* The screen's backlight to its lowest while the darkroom works by itself
 * (INFO on the developing screen), as Magic Lantern's own power saving dims
 * it in LiveView. It is Canon's LCD brightness setting, which the camera
 * keeps: so what it was goes into a file on the card before it is turned
 * down, and comes back when the film OS closes or, had the camera lost
 * power meanwhile (a battery run flat by a long roll), when it next starts. */
#define DIM_FILE "ML/SETTINGS/FILMDIM.BIN"
static int dim_saved = 0;               /* the brightness from before, 0: not dimmed */

static void screen_dim(int on)
{
    if (on && !dim_saved && backlight_level > 1)
    {
        uint8_t level = (uint8_t) backlight_level;
        FILE *f = FIO_CreateFile(DIM_FILE);
        if (!f) return;                 /* nowhere to keep it: not dimmed */
        FIO_WriteFile(f, &level, 1);
        FIO_CloseFile(f);
        dim_saved = level;
        OP_IN("dimming the screen");
        set_backlight_level(1);
        OP_OUT();
        dbg("screen: dimmed from %d", dim_saved);
    }
    else if (!on && dim_saved)
    {
        set_backlight_level(COERCE(dim_saved, 1, 7));
        FIO_RemoveFile(DIM_FILE);
        dbg("screen: brightness back to %d", dim_saved);
        dim_saved = 0;
    }
}

/* at start: the camera went off dimmed */
static void screen_dim_recover()
{
    int size = 0;
    uint8_t *level = (uint8_t *) read_entire_file(DIM_FILE, &size);
    if (!level) return;
    if (size >= 1 && level[0] >= 2 && level[0] <= 7) dim_saved = level[0];
    fio_free(level);
    if (dim_saved) screen_dim(0);
    else FIO_RemoveFile(DIM_FILE);
}

void fos_port_action(int action, int a, int b)
{
    switch (action)
    {
        case FA_LOAD:
            if (ROLL_IN_PROGRESS) rewind_roll();
            load_roll(a, fos_exposure_choices[COERCE(b, 0, FOS_NEXP - 1)]);
            ui_after |= AFTER_APPLY;
            break;
        case FA_REWIND:
            rewind_roll();
            break;
        case FA_BUSY:
            OP_IN("asking about powersave");
            if (a && !dev_busy) powersave_prohibit();
            if (!a && dev_busy) powersave_permit();
            OP_OUT();
            if (a && !dev_busy)
            {
                /* the watch's measures start afresh with each develop */
                dev_at = get_ms_clock();
                burst_from = dev_at;
                burst_max = 0;
            }
            dev_busy = a;
            dbg("darkroom: %s; memory free: malloc %d KB, AllocateMemory %d KB", a ? "developing" : "done",
                GetFreeMemForMalloc() / 1024, GetFreeMemForAllocateMemory() / 1024);
            if (!a) dbg("darkroom: longest working burst %d ms", burst_max);
            break;
        case FA_DIM:
            screen_dim(a);
            break;
        case FA_REAPPLY:
            if (roll_loaded) ui_after |= AFTER_APPLY;
            break;
        case FA_CANON_MENU:
            ui_after |= AFTER_CANON_MENU;
            break;
    }
}

void fos_port_clock(char *buf, int size)
{
    /* screens ask every frame; the RTC is read once a second */
    static char cached[8];
    static int last = -100000;
    int now_ms = get_ms_clock();
    if (now_ms - last > 1000)
    {
        struct tm now;
        LoadCalendarFromRTC(&now);
        snprintf(cached, sizeof(cached), "%02d:%02d", now.tm_hour, now.tm_min);
        last = now_ms;
    }
    snprintf(buf, size, "%s", cached);
}

int fos_port_lens_manual()
{
    return lens_is_manual();
}

const char *fos_port_lens_name()
{
    return lens_info.name[0] ? lens_info.name : "Lens";
}

/* M-Film's version (VERSION at the top of the repository; build_fork.sh writes fos_version.h) */
#if defined(__has_include)
#if __has_include("fos_version.h")
#include "fos_version.h"
#endif
#endif
#ifndef MFILM_VERSION
#define MFILM_VERSION "dev"
#endif

const char *fos_port_model()
{
    /* "Canon EOS 650D": as the camera reports itself */
    return camera_model[0] ? camera_model : "Canon camera";
}

const char *fos_port_version()
{
    return MFILM_VERSION;
}

/* The battery. The LP-E6 cameras' battery reports its charge (Magic Lantern
 * reads it once a second: battery.c); on the others Canon gives the level of
 * its own icon and nothing finer (0 nearly flat, 1 low, more: fine), which
 * Magic Lantern's own LiveView bar draws as 5, 30 and 100 %. */
int fos_port_battery(int *exact)
{
    int bars = battery_level_bars;
    if (exact) *exact = 0;
#ifdef CONFIG_BATTERY_INFO
    int pct = GetBatteryLevel();
    if (pct > 0 && pct <= 100)          /* 0 until the battery has answered */
    {
        if (exact) *exact = 1;
        return pct;
    }
#endif
    return bars == 0 ? 5 : bars == 1 ? 30 : 100;
}


void fos_port_stat(const struct fos_stat *s)
{
    stat_all.frames += s->frames;
    stat_all.draw_ms += s->draw_ms;
    stat_all.present_ms += s->present_ms;
    stat_all.rest_ms += s->rest_ms;
    stat_all.cans_ms += s->cans_ms;
    stat_all.paint_ms += s->paint_ms;
    stat_all.labels += s->labels;
    stat_all.labels_ms += s->labels_ms;
    stat_all.coarse += s->coarse;
    if (s->worst_ms > stat_all.worst_ms) stat_all.worst_ms = s->worst_ms;
    if (s->open_ms) stat_all.open_ms = s->open_ms;
}

/* ---------------------------------------------------------------- viewfinder HUD */

static volatile int hud_showing = 0;    /* HUD drawn on the LiveView screen */

static int hud_visible()
{
    return hud_enabled && roll_loaded && lv && display_idle() && !film_movie_mode() && !ui_running;
}

/* a DSLR shooting through the viewfinder: the back screen shows Canon's
 * settings display, and the top plate (fos_hud_plate) goes over it */
static int plate_visible()
{
    return !FOS_LV_ONLY && hud_enabled && roll_loaded && !lv && display_is_on() && display_idle()
        && !film_movie_mode() && !ui_running;
}

/* Magic Lantern's own LiveView overlays never draw: the film OS (or
 * Canon's clean screen) is all you see */
int filmroll_overlays_active()
{
    return 1;
}

/* the HUD draws with Canon's palette */
static struct fos_hud_palette hud_pal;

static void hud_palette_init()
{
    hud_pal.clear = COLOR_EMPTY;
    hud_pal.black = COLOR_BLACK;
    hud_pal.white = COLOR_WHITE;
    hud_pal.red = COLOR_RED;
    hud_pal.dark_red = COLOR_DARK_RED;
    for (int i = 0; i <= 100; i++)
        hud_pal.gray[i] = COLOR_GRAY(i);
}

/* the shutter speed as the LEDs show it: 1/125 is 125, slow ones keep the " */
static void shutter_led(char *buf, int size)
{
    if (!lens_info.raw_shutter)
    {
        snprintf(buf, size, "--");
        return;
    }
    const char *s = lens_format_shutter(lens_info.raw_shutter);
    int n = 0;
    for (; *s && n < size - 1; s++)
        if ((*s >= '0' && *s <= '9') || *s == '.' || *s == '"')
            buf[n++] = *s;
    buf[n] = 0;
}

static int hud_stale = 0;               /* some rows are stale, nothing else changed: copy just those */

#if !FOS_LV_ONLY
/* On a DSLR the HUD and the plate are put together off-screen, a band of
 * rows at a time, and only the rows that differ from what is on the screen
 * go to it. Drawn straight onto the screen, each redraw showed for a moment
 * what it starts with: the plate's black, then its digits, the HUD's strip
 * without its scale. The plate was redrawn so every 400 ms for its blink,
 * and on each of Canon's overdraws: the meter and the settings flickering
 * to black and back (#44, #64). Rows Canon drew over, or that were wiped,
 * are stale: they go to the screen whatever their sum. The EOS M draws its
 * HUD straight onto the screen as before: its boot memory is short
 * (MEMORY.md), and no flicker has been reported there. */
#define BAND 48                         /* rows at a time: 34 KB, from malloc the first time */
static uint8_t *band;
static uint32_t *put_sum;               /* each row as we last put it on the screen, all its pixels (in band's block) */
static uint8_t *stale;                  /* a bit a row (in band's block) */

static void hud_all_stale()
{
    if (stale) memset(stale, 0xFF, FOS_H / 8);
}

/* the pixels of a row in [x0, x1) pairs, to tell when it changed */
static uint32_t span_sum(const uint8_t *row, const int *x, int n)
{
    uint32_t a = 1, b = 0;
    for (int i = 0; i < n; i += 2)
    {
        int j = x[i], end = x[i + 1];
        for (; j < end && (j & 3); j++) { a += row[j]; b += a; }
        for (; j + 4 <= end; j += 4) { a += *(const uint32_t *) (row + j); b += a; }
        for (; j < end; j++) { a += row[j]; b += a; }
    }
    return a ^ (b << 16) ^ (b >> 16);
}

/* What Canon drew on LiveView while it had let go of its screen, wiped
 * around the HUD: its own parts stay as they are and go back from band
 * (all stale). clrscr() would show LiveView without the HUD until then,
 * and on the 50D that came ten times a second: in LiveView with Canon's
 * display not the clean one, ML's own kill-flicker gives Canon its screen
 * back every 100 ms (powersave.c), and hud_step takes it again. */
static void hud_wipe_around()
{
    uint8_t *vram = bmp_vram();
    if (!vram) return;
    if (!band) { clrscr(); return; }        /* drawn straight onto the screen anyway */
    for (int y = 0; y < FOS_H; y++)
    {
        int x[4], n = fos_hud_spans(COERCE(hud_style, 0, FOS_HUD_STYLES - 1), y, x), at = 0;
        uint8_t *row = vram + y * BMPPITCH;
        for (int i = 0; i < n; i += 2)
        {
            if (x[i] > at) memset(row + at, hud_pal.clear, x[i] - at);
            at = x[i + 1];
        }
        if (at < FOS_W) memset(row + at, hud_pal.clear, FOS_W - at);
    }
}
#else
static void hud_all_stale() {}
static void hud_wipe_around() { clrscr(); }     /* drawn straight onto the screen: all of it again (hud_dirty) */
#endif

/* The HUD (plate 0) or the plate onto the screen: the rows that changed and
 * the stale ones, or every row (all). only_stale: nothing on it changed, so
 * only the bands with stale rows need putting together. Returns how many
 * rows it copied, -1 if it drew straight onto the screen (no memory). */
static int hud_put(const struct fos_hud *h, int plate, int all, int only_stale)
{
    uint8_t *vram = bmp_vram();
    if (!vram) return 0;
#if FOS_LV_ONLY
    (void) plate; (void) all; (void) only_stale;
    fos_hud_draw(vram, BMPPITCH, h, &hud_pal);
    return -1;
#else
    static int no_band = 0;
    if (!band && !no_band)
    {
        band = malloc(BAND * FOS_W + FOS_H * sizeof(uint32_t) + FOS_H / 8);
        if (band)
        {
            put_sum = (uint32_t *) (band + BAND * FOS_W);
            stale = (uint8_t *) (put_sum + FOS_H);
            hud_all_stale();
        }
        else
        {
            no_band = 1;
            dbg("hud: no memory to put it together off-screen, drawing it straight onto the screen");
        }
    }
    if (!band)
    {
        if (plate) fos_hud_plate(vram, BMPPITCH, h, &hud_pal);
        else fos_hud_draw(vram, BMPPITCH, h, &hud_pal);
        return -1;
    }

    if (vram_moved(vram)) hud_all_stale();
    int copied = 0;
    for (int y0 = 0; y0 < FOS_H; y0 += BAND)
    {
        int n = MIN(BAND, FOS_H - y0);
        if (only_stale && !all)
        {
            int any = 0;
            for (int y = y0; y < y0 + n; y += 8) any |= stale[y >> 3];
            if (!any) continue;
        }
        memset(band, hud_pal.clear, n * FOS_W);
        if (plate) fos_hud_plate_rows(band, FOS_W, y0, n, h, &hud_pal);
        else fos_hud_draw_rows(band, FOS_W, y0, n, h, &hud_pal);
        for (int y = y0; y < y0 + n; y++)
        {
            int x[4] = { 0, FOS_W }, nx = plate ? 2 : fos_hud_spans(h->style, y, x);
            const uint8_t *src = band + (y - y0) * FOS_W;
            uint32_t sum = span_sum(src, x, nx);
            uint8_t bit = 1 << (y & 7);
            if (!all && !(stale[y >> 3] & bit) && sum == put_sum[y]) continue;
            uint8_t *dst = vram + y * BMPPITCH;
            for (int i = 0; i < nx; i += 2)
                memcpy(dst + x[i], src + x[i], x[i + 1] - x[i]);
            put_sum[y] = sum;
            stale[y >> 3] &= ~bit;
            if (plate) shown_sum[y] = row_sum(dst);     /* for the check, as it reads back */
            copied++;
        }
    }
    return copied;
#endif
}

#if !FOS_LV_ONLY
/* The top plate's watchdog (Canon drawing over our screen, above): checked
 * every 50 ms while the plate is up, from hud_step and the main loop. */
static volatile int plate_on_screen = 0;

static void plate_sums()
{
    uint8_t *vram = bmp_vram();
    if (!vram) return;
    for (int y = 0; y < FOS_H; y++)
        shown_sum[y] = row_sum(vram + y * BMPPITCH);
}

/* 1 if Canon drew over the plate: its rows are stale, for hud_step to put back */
static int plate_overdrawn()
{
    static struct overdraw_check check = { .what = "hud: the plate" };
    /* not up, or about to be drawn or put back anyway: the main loop's check
     * between hud_steps calls hud_step, whose own check would otherwise find
     * the same rows again, count them twice and read the screen twice */
    if (!plate_on_screen || hud_dirty || hud_stale) return 0;
    uint8_t *vram = bmp_vram();
    int y0, y1;
    if (!vram || !overdrawn(&check, vram, stale, &y0, &y1)) return 0;
    if (stale) hud_stale = 1;
    else hud_dirty = 1;                             /* drawn straight onto the screen: all of it again */
    return 1;
}
#endif

static void hud_draw(int lit, int blink, int plate, int all, int only_stale)
{
    struct fos_hud h;
    memset(&h, 0, sizeof(h));
    h.lit = lit;
    h.blink = blink;
    h.fstop = current_fstop();
    h.widest = lens_is_manual() ? lens_widest : 0;
    if (lit && FOS_METER)
    {
        int ev8 = get_ae_value();               /* meter reading, 1/8 EV, + = too bright */
        h.meter = 1;
        h.want = h.fstop + (ev8 * 3 + (ev8 >= 0 ? 4 : -4)) / 8;
    }
    if (!FOS_METER)
    {
        /* no live meter reading on this camera (the 6D2): the HUD leaves the
         * scale out instead of showing one the needle never lands on */
        h.meter = -1;
    }
    shutter_led(h.shutter, sizeof(h.shutter));
    h.frame = frames_shot + 1;
    h.exposures = roll_exposures;
    h.finished = ROLL_FINISHED;
    h.need_wind = need_wind;
    h.focus_screen = focus_screen;
    h.film = fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].name;
    h.iso = fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].box_iso;
    h.style = COERCE(hud_style, 0, FOS_HUD_STYLES - 1);
    h.flash = get_ms_clock() - leds_until < 0;
    h.batt = hud_batt ? fos_port_battery(&h.batt_exact) : -1;
    int put = hud_put(&h, plate, all, only_stale);
#if !FOS_LV_ONLY
    if (put < 0 && plate) plate_sums();
#else
    (void) put;
#endif
}

static void hud_clear()
{
    uint8_t *vram = bmp_vram();
    if (vram)
        fos_hud_clear(vram, BMPPITCH, COERCE(hud_style, 0, FOS_HUD_STYLES - 1), &hud_pal);
    hud_all_stale();
}

/* one HUD refresh; called from the main loop */
static void hud_step()
{
    static int last_sig = -1;
    static int last_all = 0;
    static int drawn = 0;
    static int was_visible = -1;
    static int plate_drawn = 0;

    int plate = plate_visible();
    int visible = hud_visible() || plate;
    if (visible * 2 + plate != was_visible)
    {
        dbg("hud: visible %d plate %d (enabled %d roll %d lv %d movie %d ui %d)",
            visible, plate, hud_enabled, roll_loaded, lv, film_movie_mode(), ui_running);
        was_visible = visible * 2 + plate;
        hud_all_stale();                    /* someone else's screen was there */
    }
    hud_showing = visible;

    /* On a DSLR Canon keeps drawing its own screen (the settings display, or
     * its LiveView overlays) and flipping it over ours: the two flicker in
     * turn, and a change of aperture or shutter brings Canon's back. While the
     * HUD or the plate is up, stop Canon flipping its buffer, as the ML menu
     * does, and wipe what it left. Canon gets the screen back as soon as ours
     * goes (a Canon menu, playback, the display off). The film OS's own pages
     * take the buffer themselves (film_ui_open), and leave it held for ours
     * when they close (film_ui_close). The EOS M does the same where it is
     * asked to (HUD_HOLDS). */
    /* Canon's screen comes back only once ours has been gone a moment: the
     * display isn't idle for a blink while a frame is taken, and giving the
     * screen back then (and taking it again) flashed Canon's screen, and its
     * picture of the frame, over ours (#17). The film OS's pages take the
     * screen at once, and so does anything that isn't a blink. */
    static int canon_held = 0, gone_since = 0;
    if (canon_handover && !ui_running)      /* once the film OS has gone, or the hold would be dropped below */
    {
        canon_handover = 0;
        canon_held = 1;
        dbg("hud: Canon's screen still held from the film OS");
    }
    if (visible && HUD_HOLDS)
    {
        gone_since = 0;
        if (!canon_held)
        {
            canon_gui_disable_front_buffer();
            if (!plate) clrscr();           /* the plate covers all of it */
#ifdef FEATURE_VRAM_RGBA
            /* the hold is a stub here (the layer is shared outright): what
             * Canon has drawn goes, and ours comes with the next refresh */
            fos_rgba_clear();
            ml_refresh_display_needed = 1;
#endif
            canon_held = 1;
            hud_all_stale();
            hud_dirty = 1;
            dbg("hud: Canon's screen held");
        }
        else if (!canon_gui_front_buffer_disabled() && hold_again("hud"))
        {
            /* Canon let go of the hold by itself, and would draw over ours
             * from now on (#64): taken again, and all of ours put back. On a
             * camera that never keeps it (#73) the overdraw check alone puts
             * back what Canon draws, as on 0.1.5. */
            if (!plate) hud_wipe_around();
            hud_all_stale();
            hud_stale = 1;
            hud_dirty |= FOS_LV_ONLY;       /* drawn straight onto the screen there */
        }
    }
    else if (canon_held)
    {
        int now = get_ms_clock();
        if (!gone_since)
        {
            gone_since = now ? now : 1;
            if (!visible) dbg("hud: ours gone, Canon's screen still held (lv %d idle %d on %d gui %d job %d half %d)",
                lv, display_idle(), DISPLAY_IS_ON, CURRENT_GUI_MODE, lens_info.job_state, get_halfshutter_pressed());
        }
        /* and while a frame is being taken and saved (job_state), or just was:
         * the screen comes back to ours by itself, so Canon's needn't show for
         * the second or so in between (#17) */
        int saving = lens_info.job_state != 0;
        int shooting = saving || get_halfshutter_pressed() || now - last_shot_ms < 2500;
        /* a button (Q, MENU, INFO, the dial...) pressed as ours went, or since: that's
         * Canon's screen being asked for, not a blink, so it gets it at once */
        int asked = last_key_ms && last_key_ms - gone_since > -200;
        /* however long that takes: a slow card kept the 6D saving for more than
         * the 4 s this waited at most, and Canon's screen showed until it was
         * done (#17). 20 s at most, should the camera never say it has finished. */
        int longest = saving ? 20000 : 4000;
        int unasked = visible && !HUD_HOLDS;        /* the EOS M's setting turned off */
#ifdef FEATURE_VRAM_RGBA
        /* nothing holds Canon's screen back here: one that is up while no frame
         * is being taken is being looked at, so it is repainted at once */
        if (!visible && !shooting && DISPLAY_IS_ON && !display_idle()) asked = 1;
#endif
        if (ui_running || asked || unasked || (now - gone_since > 700 && !shooting) || now - gone_since > longest)
        {
            dbg("hud: Canon's screen given back after %d ms%s", now - gone_since,
                ui_running ? " (to the film OS)" : asked ? " (a button)" : unasked ? " (not hidden any more)" :
                now - gone_since > longest ? " (waited long enough)" : "");
            canon_held = 0;
            gone_since = 0;
#ifdef FEATURE_VRAM_RGBA
            /* ours out of the shared layer, and Canon's screen back with a
             * redraw of our own (the ML menu's close does the same; the
             * enable below only redraws if its dirty bit held, and the 6D2's
             * is a stand-in address). Canon has to be asked: ours may have
             * gone over a part of its screen, or wiped it before. Outside
             * LiveView Magic Lantern's redraw left Canon out on these
             * cameras: apply_fork.py has it repaint the dialog on top. */
            if (!ui_running) { fos_rgba_take_ours(); redraw(); }
#endif
            if (!ui_running) { vram_shown = 0; canon_gui_enable_front_buffer(1); }
            if (unasked) hud_dirty = 1;
        }
    }

    /* the plate off (LiveView on, or a Canon menu over it): hand the screen back */
    if (plate_drawn && !plate)
    {
#ifdef FEATURE_VRAM_RGBA
        if (!ui_running) fos_rgba_take_ours();      /* not all of the layer: Canon's screen is in it by now */
#elif !FOS_LV_ONLY
        uint8_t *vram = bmp_vram();
        if (vram && display_idle() && !ui_running) fos_hud_plate_clear(vram, BMPPITCH, &hud_pal);
#endif
        plate_drawn = 0;
#if !FOS_LV_ONLY
        plate_on_screen = 0;
#endif
        hud_all_stale();
        last_sig = -1;
    }

    if (!visible)
    {
        /* HUD switched off or roll rewound: wipe it once we're back on the LiveView screen */
        if (drawn && (!hud_enabled || !roll_loaded) && lv && display_idle() && !ui_running)
        {
            hud_clear();
            drawn = 0;
#ifdef FEATURE_VRAM_RGBA
            /* the conversion leaves 0-pixels alone: the layer keeps the HUD
             * until it is wiped itself */
            fos_rgba_clear();
            ml_refresh_display_needed = 1;
#endif
        }
        last_sig = -1;
        return;
    }
    drawn = 1;
#if !FOS_LV_ONLY
    plate_overdrawn();
#endif

    int now = get_ms_clock();
    /* A dial turned: the readout lights for a moment, as a camera's does when
     * its shutter or aperture is changed. With "LEDs on half-press" it stayed
     * dim until the shutter button was pressed, so a change only showed
     * clearly once a picture was taken (#23).
     * Only for a value the photographer sets (the shutter in M and Tv, the
     * aperture in M and Av), or one that changed as a button or dial was used:
     * the camera's own metering changing them is not a dial. */
    static int seen_shutter = -1, seen_fstop = -1, dial_until = 0;
    int fstop_now = current_fstop();
    int by_hand = last_key_ms && now - last_key_ms < 600;
    int shutter_set = shooting_mode == SHOOTMODE_M || shooting_mode == SHOOTMODE_TV || by_hand;
    int fstop_set = shooting_mode == SHOOTMODE_M || shooting_mode == SHOOTMODE_AV || by_hand;
    if (seen_shutter >= 0 && ((lens_info.raw_shutter != seen_shutter && shutter_set) || (fstop_now != seen_fstop && fstop_set)))
        dial_until = now + 2000;
    seen_shutter = lens_info.raw_shutter;
    seen_fstop = fstop_now;
    int lit = !leds_on_half || get_halfshutter_pressed() || now < leds_until || now - dial_until < 0;
    int blink = (now / 400) % 2;
    int ev8 = lit ? get_ae_value() : 0;

    int sig = lit | blink << 1 | need_wind << 2 | (frames_shot & 0xFF) << 3
            | lens_info.raw_shutter << 11 | (ev8 & 0xFF) << 19 | (current_fstop() & 0x1F) << 27;
    if (now - leds_until < 0) sig ^= 0x400;     /* the clean viewfinder's count goes when this does */

    /* put together on change (the rows that changed go to the screen), the
     * stale rows put back, and every second all of it, to win over Canon's
     * overlays where the check doesn't see them */
    int changed = sig != last_sig || hud_dirty;
    int all = now - last_all > 1000;
    if (changed || all || hud_stale)
    {
        hud_dirty = 0;
        hud_stale = 0;
        last_sig = sig;
        if (all || FOS_LV_ONLY) last_all = now;     /* the EOS M draws all of it each time */
#ifdef FEATURE_VRAM_RGBA
        /* once a second, what Canon drew around the HUD goes too (in
         * LiveView its overlays land in the same layer; the hold that would
         * stop them is a stub here) */
        if (all && !plate) fos_rgba_clear();
#endif
        hud_draw(lit, blink, plate, all, !changed);
#ifdef FEATURE_VRAM_RGBA
        /* ours over whatever Canon drew in the shared layer, now that rows
         * changed: bmp.c's task converts the canvas and recomposes. The blink
         * bit in sig lands here every 400 ms anyway, so the HUD reasserts
         * itself at that beat without converting the screen 20 times a
         * second while nothing moves. */
        ml_refresh_display_needed = 1;
#endif
        plate_drawn = plate;
#if !FOS_LV_ONLY
        plate_on_screen = plate;
#endif
    }
}

/* ---------------------------------------------------------------- keys */

/* while the film OS is up it gets the dial and the buttons; anything it
 * doesn't use goes on to Canon, like the ML menu does */
static int ui_key(struct event *event, int key)
{
    int dir = 0;
    switch (key)
    {
        case MODULE_KEY_PRESS_HALFSHUTTER:
        case MODULE_KEY_PRESS_FULLSHUTTER:
        case MODULE_KEY_REC:
            ui_abort = 1;               /* back to the camera, ready to shoot */
            return 1;
        case MODULE_KEY_UNPRESS_HALFSHUTTER:
        case MODULE_KEY_UNPRESS_FULLSHUTTER:
            return 1;                   /* Canon must see the shutter let go */

        case MODULE_KEY_WHEEL_LEFT:     dir = FOS_TWO_DIALS ? FK_DIAL_L : FK_WHEEL_L; break;    /* the top dial, or the only one */
        case MODULE_KEY_WHEEL_RIGHT:    dir = FOS_TWO_DIALS ? FK_DIAL_R : FK_WHEEL_R; break;
        case MODULE_KEY_WHEEL_UP:       dir = FK_WHEEL_L; break;
        case MODULE_KEY_WHEEL_DOWN:     dir = FK_WHEEL_R; break;

        case MODULE_KEY_PRESS_LEFT:     keyq_push(FK_LEFT); return 0;
        case MODULE_KEY_PRESS_RIGHT:    keyq_push(FK_RIGHT); return 0;
        case MODULE_KEY_PRESS_UP:       keyq_push(FK_UP); return 0;
        case MODULE_KEY_PRESS_DOWN:     keyq_push(FK_DOWN); return 0;
        case MODULE_KEY_UNPRESS_UDLR:
            keyq_push(FK_RELEASE | FK_LEFT);
            keyq_push(FK_RELEASE | FK_RIGHT);
            keyq_push(FK_RELEASE | FK_UP);
            keyq_push(FK_RELEASE | FK_DOWN);
            return 0;

        case MODULE_KEY_PRESS_SET:
        case MODULE_KEY_Q:
        case MODULE_KEY_JOY_CENTER:     keyq_push(FK_SET); return 0;
        case MODULE_KEY_UNPRESS_SET:    return 0;
        case MODULE_KEY_MENU:           keyq_push(FK_MENU); return 0;
        case MODULE_KEY_INFO:           keyq_push(FK_INFO); return 0;
        case MODULE_KEY_PLAY:           keyq_push(FK_PLAY); return 0;
        case MODULE_KEY_TRASH:
        case MODULE_KEY_TOUCH_2_FINGER: keyq_push(FK_HOME); return 0;

        case 0:
            return 1;                   /* not a button: Canon's business */
        default:
            return 0;
    }

    /* newer firmware may group several wheel clicks into one event */
    int count = MAX(1, MIN(event->arg, 8));
    for (int i = 0; i < count; i++)
        keyq_push(dir);
    return 0;
}

static unsigned int lv_key(unsigned int key)
{
    /* what used to open the Magic Lantern menu opens home instead */
    if (key == MODULE_KEY_TRASH || key == MODULE_KEY_TOUCH_2_FINGER)
    {
        if (shooting_screen())
        {
            dbg("key: home");
            open_ui(FOS_OPEN_HOME);
        }
        return 0;
    }

    /* PLAY: the developed prints, never Canon's playback of what the
     * darkroom hasn't seen yet */
    if (key == MODULE_KEY_PLAY && play_lock && shooting_screen())
    {
        dbg("key: PLAY -> prints");
        open_ui(FOS_OPEN_PRINTS);
        return 0;
    }

    /* only on the plain LiveView screen: never steal keys from Canon's menus or dialogs */
    if (!lv || !roll_loaded || !display_idle())
        return 1;

    if (key == MODULE_KEY_PRESS_HALFSHUTTER || key == MODULE_KEY_UNPRESS_HALFSHUTTER)
        hud_dirty = 1;

    /* aperture ring for manual lenses: the wheel in Av mode (where it has
     * nothing to adjust without a lens), or up/down if the user prefers */
    if (lens_is_manual() && !ROLL_FINISHED)
    {
        int dir = 0;
        if (aperture_keys == 0 && shooting_mode == SHOOTMODE_AV)
            dir = (key == MODULE_KEY_WHEEL_RIGHT) ? 1 : (key == MODULE_KEY_WHEEL_LEFT) ? -1 : 0;
        else if (aperture_keys == 1)
            dir = (key == MODULE_KEY_PRESS_UP) ? 1 : (key == MODULE_KEY_PRESS_DOWN) ? -1 : 0;
        if (dir)
        {
            step_manual_fstop(dir);
            leds_until = get_ms_clock() + 2000;
            hud_dirty = 1;
            return 0;
        }
    }

    if (ROLL_FINISHED)
    {
        if (key == MODULE_KEY_PRESS_SET)
        {
            open_ui(FOS_OPEN_END);
            return 0;
        }
        return 1;
    }

    if (need_wind)
    {
        if (key == MODULE_KEY_PRESS_SET)
        {
            need_wind = 0;
            leds_until = get_ms_clock() + 1500;
            hud_dirty = 1;
            return 0;
        }
    }

    return 1;
}

int handle_filmroll_keys(struct event *event)
{
#ifdef FEATURE_FILMOS_RETRACT
    /* test builds only (retract.c): the power-off request is held there while the lens is pulled in */
    extern int retract_event(struct event *event);
    retract_event(event);
#endif
    int key = module_translate_key(event->param, MODULE_KEY_PORTABLE);
    if (key && key != MODULE_KEY_PRESS_HALFSHUTTER && key != MODULE_KEY_UNPRESS_HALFSHUTTER &&
        key != MODULE_KEY_PRESS_FULLSHUTTER && key != MODULE_KEY_UNPRESS_FULLSHUTTER)
    {
        int now = get_ms_clock();
        last_key_ms = now ? now : 1;
    }
    if (ui_running)
    {
#ifdef BGMT_UNPRESS_LEFT
        /* the EOS M reports each direction's release on its own, and the
         * portable key codes have no name for those */
        switch (event->param)
        {
            case BGMT_UNPRESS_LEFT:  keyq_push(FK_RELEASE | FK_LEFT);  return 0;
            case BGMT_UNPRESS_RIGHT: keyq_push(FK_RELEASE | FK_RIGHT); return 0;
            case BGMT_UNPRESS_UP:    keyq_push(FK_RELEASE | FK_UP);    return 0;
            case BGMT_UNPRESS_DOWN:  keyq_push(FK_RELEASE | FK_DOWN);  return 0;
        }
#endif
        return ui_key(event, key);
    }

    if (!key)
        return 1;

    /* newer firmware may group several wheel clicks into one event */
    int count = 1;
    if (key == MODULE_KEY_WHEEL_LEFT || key == MODULE_KEY_WHEEL_RIGHT)
        count = MAX(1, event->arg);

    int pass = 1;
    for (int i = 0; i < count; i++)
        pass = lv_key(key);
    return pass;
}

/* ---------------------------------------------------------------- the ML menu, replaced */

#ifdef MODULE
int filmroll_menu_requested()
{
    if (shooting_screen())
        open_ui(FOS_OPEN_HOME);
    return 1;
}
#else
void filmroll_menu_requested()
{
    if (shooting_screen())
        open_ui(FOS_OPEN_HOME);
}
#endif

static void filmroll_init()
{
    if (roll_loaded)
        update_log_path();
    fos_ui_init();
    hud_palette_init();
    /* above the film OS's 0x1a, so it still looks while the film OS works */
    task_create("film_watch", 0x19, 0x2000, watch_task_fn, 0);
    dbg("init: M-Film " MFILM_VERSION ", fork build %s %s, roll %d loaded %d shot %d/%d, startup %d hud %d",
        __DATE__, __TIME__, roll_number, roll_loaded, frames_shot, roll_exposures,
        startup_picker, hud_enabled);
}

/* The film OS's fonts are a file on the card (see fos_gfx.h): kept in
 * memory taken after boot, not in autoexec.bin */
static void load_fonts()
{
    int size = 0;
    uint8_t *raw = read_entire_file("ML/DATA/" FOS_FONT_FILE, &size);
    if (!raw)
    {
        dbg("fonts: ML/DATA/%s not found", FOS_FONT_FILE);
        return;
    }
    uint8_t *blob = malloc(size);       /* cached memory, for drawing */
    if (blob)
    {
        memcpy(blob, raw, size);
        if (!fos_fonts_load(blob, size))
        {
            free(blob);
            blob = 0;
        }
    }
    fio_free(raw);
    dbg("fonts: %d bytes, %s", size, blob ? "loaded" : "not usable");
}

/* the films beyond the built-in ones, from the card; the file stays in
 * memory (the films point into it) */
static void load_films()
{
    int size = 0;
    uint8_t *raw = read_entire_file("ML/DATA/" FOS_FILM_FILE, &size);
    if (!raw)
    {
        dbg("films: ML/DATA/%s not found, the built-in ones only", FOS_FILM_FILE);
        return;
    }
    uint8_t *blob = malloc(size);
    if (blob)
    {
        memcpy(blob, raw, size);
        if (!fos_films_load(blob, size))
        {
            free(blob);
            blob = 0;
        }
    }
    fio_free(raw);
#if defined(FEATURE_FILMOS_CORE) && defined(FOS_TRY_LJDEC)
    fos_dev_hwdec(&ljdec);              /* Canon's decoder, tried on the first two frames developed */
#endif
    dbg("films: %d (%d bytes, %s)", fos_nfilms, size, blob ? "loaded" : "not usable");
}

/* the film OS is the camera's start screen */
static void startup_task()
{
    /* wait (up to ~15 s) for ML to finish booting and LiveView to settle */
    for (int i = 0; i < 150; i++)
    {
        if (ml_started && shooting_screen())
            break;
        if (i % 10 == 0 && ml_started)
            DBG_STATE("startup waiting");
        msleep(100);
    }
    msleep(300);

    DBG_STATE("startup check");
    if (!ml_started || !shooting_screen())
    {
        dbg("startup: not on the shooting screen, film OS skipped");
        return;
    }
    int shelf = startup_picker == 2 || (startup_picker == 1 && !ROLL_IN_PROGRESS);
    if (boot_anim && startup_picker)
        open_ui(shelf ? FOS_OPEN_BOOT : FOS_OPEN_BOOT_LV);
    else if (shelf)
        open_ui(FOS_OPEN_SHELF);
}

/* Film ISO: Locked (FS_ISO_LOCK), as M-Film for Sony has it. A film has one speed, so while a roll is
 * in the camera the ISO goes back to the film's whenever it is turned, a second after, between
 * pictures and not on a half-press; Canon's Auto ISO too. Free leaves it to the hand, as before. */
static void iso_lock_step()
{
#if FOS_PROP_WRITES
    static int wait_until = 0, logged = 0;
    if (!iso_lock || !roll_loaded || ROLL_FINISHED || ui_running) return;
    const struct fos_film *f = &fos_films[COERCE(roll_film, 0, fos_nfilms - 1)];
    int want = iso_to_raw(f->iso), now = get_ms_clock();
    if (lens_info.raw_iso == want) { wait_until = now + 1000; return; }
    if (now - wait_until < 0 || film_movie_mode() || get_halfshutter_pressed() || !job_state_ready_to_take_pic()) return;
    if (logged++ < 20) dbg("iso lock: raw ISO %d, back to the film's %d (raw %d)", lens_info.raw_iso, f->iso, want);
    lens_set_rawiso(want);
    NotifyBox(2000, "ISO locked to the film: %d", f->box_iso);
    wait_until = now + 1000;
#endif
}

/* Canon's AF method (FlexiZone - Single, - Multi, Face+Tracking on the EOS M), as it stands and
 * whenever it changes, in the log. Magic Lantern follows it (lv_af_system, propvalues.c) and nothing
 * in it sets it; which number is which on a given camera is not written down anywhere. A Focus area
 * item in Settings would have to ask Canon for one of them, and must only ever ask for a number
 * this log has shown that camera to give. Only read here. */
static void af_method_log()
{
    static int was = -1000;
    int now = lv_af_system;
    if (now == was) return;
    was = now;
    dbg("af: Canon's AF method is %d", now);
}

/* Everything runs from one task that waits for ML to finish booting, so
 * nothing touches Canon's GUI state before it exists: start screen first,
 * then frame logging and the HUD. */
static void filmroll_task()
{
    while (!ml_started)
        msleep(100);
    dbg("main: started");

    load_fonts();
    fos_ui_lang();
    load_films();
    dbg("read: %s", card_buffer() ? "card buffer ready" : "no card buffer: the darkroom can't read the card");
    screen_dim_recover();
    startup_task();
    film_capture_check();

    int last_alive = 0;
    TASK_LOOP
    {
        poll_frames();

        /* the roll has just been finished: once the camera is quiet, ask
         * whether to develop it now or load a new one first */
        if (end_due && get_ms_clock() > end_due && ROLL_FINISHED)
        {
            if (!ui_running && shooting_screen() && !get_halfshutter_pressed() && job_state_ready_to_take_pic())
            {
                end_due = 0;
                dbg("roll %03d finished: asking", roll_number);
                open_ui(FOS_OPEN_END);
            }
        }
        else if (end_due && !ROLL_FINISHED) end_due = 0;
        if (k % 2 == 0)
        {
            hud_step();                     /* every 100 ms */
            flip_step(0);
            expsim_step();
            flash_step();
            iso_lock_step();
            af_method_log();
        }
#if !FOS_LV_ONLY
        else if (plate_overdrawn())
            hud_step();                     /* Canon drew over the plate: at once */
#endif

        int now = get_ms_clock();
        if (now - last_alive > 60000)
        {
            dbg("main: alive, roll %d loaded %d shot %d/%d file %d",
                roll_number, roll_loaded, frames_shot, roll_exposures, last_file_number);
            last_alive = now;
        }
        msleep(50);
    }
}

#ifndef MODULE
INIT_FUNC("filmroll", filmroll_init);
TASK_CREATE("film_main", filmroll_task, 0, 0x1e, 0x2000);
#else
#include "filmos_mod.h"
#endif
