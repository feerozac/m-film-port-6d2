/* Flash probe: test builds only (build_fork.sh <camera> --flash-probe). No release has it.
 *
 * M-Film wants to draw a flash symbol in the viewfinder only when a flash is really ready to fire
 * (#284). Magic Lantern knows Canon's Flash firing setting (strobo_firing), but nothing in it says
 * whether a pop-up flash is raised, or charged. Canon's firmware does tell its own screens, through
 * properties: this listens to the ones Magic Lantern has names for, and writes each change to
 * ML/FLASHLOG.TXT with the time, beside the half-presses and the pictures taken. Someone with a
 * pop-up flash raises it, half-presses, takes a picture, lowers it, and sends the file: the
 * property that follows the flash is the one the symbol can use.
 *
 * It only listens: it asks the camera for nothing and changes no setting. The handlers are in
 * autoexec.bin, not in the film OS module, because a module's handlers only hear the properties
 * the core registered at start-up (no camera here has CONFIG_UNREGISTER_PROP, property.c). They
 * run in Canon's property task, where nothing may be written to the card: they copy the value
 * into a ring, and the probe's own task writes it out. */

#include <dryos.h>
#include <property.h>
#include <propvalues.h>
#include <fio-ml.h>
#include <tasks.h>
#include <shoot.h>
#include "fos_version.h"

#define FP_RING   48            /* changes kept until the task writes them */
#define FP_BYTES  24            /* of each value (PROP_STROBO_SETTING has 22) */
#define FP_EACH   200           /* changes of one property written as they come; after them, one a second */
#define FP_LINES  1500          /* lines in all, then it stops: values that never rest mustn't fill the card */

struct fp_change
{
    uint32_t id;
    uint32_t ms;
    uint16_t len;
    uint16_t same;              /* how many times the value before this one came again */
    uint8_t  slow;              /* the first one after FP_EACH: from here once a second at most */
    uint8_t  b[FP_BYTES];
};

static struct fp_change fp_ring[FP_RING];
static volatile unsigned fp_put, fp_got;        /* the property task adds, the probe's task takes */
static volatile unsigned fp_lost;

/* the last value kept of each property: one that is sent again and again unchanged is written once,
 * and one that never rests is written once a second after its first FP_EACH changes */
#define FP_PROPS 8
static struct { uint32_t id; uint32_t ms; uint16_t len; uint16_t same; uint16_t count; uint8_t b[FP_BYTES]; } fp_last[FP_PROPS];

static void fp_note(unsigned id, const void *buf, unsigned len)
{
    unsigned n = len < FP_BYTES ? len : FP_BYTES;
    int slot = -1;
    for (int i = 0; i < FP_PROPS; i++)
    {
        if (fp_last[i].id == id) { slot = i; break; }
        if (!fp_last[i].id && slot < 0) slot = i;
    }
    if (slot < 0) return;       /* more properties than places: not with the eight below */
    uint32_t now = get_ms_clock();
    int known = fp_last[slot].id == id;
    if (known && fp_last[slot].len == len && !memcmp(fp_last[slot].b, buf, n))
    {
        if (fp_last[slot].same < 0xFFFF) fp_last[slot].same++;
        return;
    }
    if (known && fp_last[slot].count >= FP_EACH && now - fp_last[slot].ms < 1000) return;
    unsigned at = fp_put;
    if (at - fp_got >= FP_RING) { fp_lost++; return; }
    struct fp_change *c = &fp_ring[at % FP_RING];
    c->id = id;
    c->ms = now;
    c->len = len;
    c->same = known ? fp_last[slot].same : 0;
    c->slow = known && fp_last[slot].count == FP_EACH;
    memset(c->b, 0, FP_BYTES);
    memcpy(c->b, buf, n);
    fp_put = at + 1;

    fp_last[slot].id = id;
    fp_last[slot].ms = now;
    fp_last[slot].len = len;
    fp_last[slot].same = 0;
    if (fp_last[slot].count <= FP_EACH) fp_last[slot].count++;
    memcpy(fp_last[slot].b, c->b, FP_BYTES);
}

/* Canon's flash properties, as Magic Lantern's property.h names them */
PROP_HANDLER(PROP_STROBO_FIRING)            { fp_note(property, buf, len); }    /* 0 fires, 1 doesn't, 2 the camera decides */
PROP_HANDLER(PROP_STROBO_ETTLMETER)         { fp_note(property, buf, len); }
PROP_HANDLER(PROP_STROBO_CURTAIN)           { fp_note(property, buf, len); }
PROP_HANDLER(PROP_STROBO_AECOMP)            { fp_note(property, buf, len); }
PROP_HANDLER(PROP_STROBO_SETTING)           { fp_note(property, buf, len); }
PROP_HANDLER(PROP_STROBO_REDEYE)            { fp_note(property, buf, len); }
PROP_HANDLER(PROP_POPUP_BUILTIN_FLASH)      { fp_note(property, buf, len); }
PROP_HANDLER(PROP_STROBO_CHARGE_INFO_MAYBE) { fp_note(property, buf, len); }

static const char *fp_name(uint32_t id)
{
    switch (id)
    {
        case PROP_STROBO_FIRING:            return "firing";
        case PROP_STROBO_ETTLMETER:         return "ettl meter";
        case PROP_STROBO_CURTAIN:           return "curtain";
        case PROP_STROBO_AECOMP:            return "flash comp";
        case PROP_STROBO_SETTING:           return "setting";
        case PROP_STROBO_REDEYE:            return "red-eye";
        case PROP_POPUP_BUILTIN_FLASH:      return "pop-up";
        case PROP_STROBO_CHARGE_INFO_MAYBE: return "charge?";
    }
    return "?";
}

static int fp_lines;                    /* written since power on */

static void fp_line(FILE *f, const char *line)
{
    char buf[200];
    int n = snprintf(buf, sizeof(buf), "%7d  %s\n", get_ms_clock(), line);
    fp_lines++;
    FIO_WriteFile(f, buf, n);
}

/* one change, as "at <ms>: <id> <name> len <n>: <its 32-bit words> <the bytes left over>" */
static void fp_change_line(FILE *f, const struct fp_change *c)
{
    char line[160];
    int n = snprintf(line, sizeof(line), "at %d: %08x %s len %d:", (int) c->ms, (unsigned) c->id, fp_name(c->id), c->len);
    int i = 0, end = c->len < FP_BYTES ? c->len : FP_BYTES;
    for (; i + 4 <= end; i += 4)        /* as the numbers they are (the camera is little-endian) */
        n += snprintf(line + n, sizeof(line) - n, " %08x",
                      (unsigned) (c->b[i] | c->b[i + 1] << 8 | c->b[i + 2] << 16 | (uint32_t) c->b[i + 3] << 24));
    for (; i < end; i++)                /* and what is left over, byte by byte */
        n += snprintf(line + n, sizeof(line) - n, " %02x", c->b[i]);
    if (c->same)
        snprintf(line + n, sizeof(line) - n, "  (the value before came %d more times)", c->same);
    fp_line(f, line);
    if (c->slow)
    {
        snprintf(line, sizeof(line), "%08x %s changes all the time: from here it is written once a second at most", (unsigned) c->id, fp_name(c->id));
        fp_line(f, line);
    }
}

static void fp_task()
{
    msleep(4000);                       /* the camera is up, and the first values are in */
    int headed = 0, half = -1, mode = -1, live = -1, file = -1, said_lost = 0;
    char line[160];
    for (;; msleep(50))
    {
        if (fp_lines > FP_LINES)        /* enough: keep the ring empty, write nothing more */
        {
            fp_got = fp_put;
            continue;
        }
        int h = get_halfshutter_pressed() ? 1 : 0;
        int fno = get_shooting_card()->file_number;
        int lost = fp_lost;
        if (headed && fp_got == fp_put && h == half && shooting_mode == mode && lv == live && fno == file
            && lost == said_lost)
            continue;
        FILE *f = FIO_CreateFileOrAppend("ML/FLASHLOG.TXT");
        if (!f) continue;
        if (!headed)
        {
            headed = 1;
            snprintf(line, sizeof(line), "flash probe: %s %s, M-Film %s, built %s %s",
                     camera_model, firmware_version, MFILM_VERSION, __DATE__, __TIME__);
            fp_line(f, line);
        }
        while (fp_got != fp_put)
        {
            struct fp_change c = fp_ring[fp_got % FP_RING];
            fp_got++;
            fp_change_line(f, &c);
        }
        if (lost != said_lost)
        {
            snprintf(line, sizeof(line), "%d changes came faster than they could be kept", lost - said_lost);
            fp_line(f, line);
            said_lost = lost;
        }
        if (shooting_mode != mode || lv != live)
        {
            mode = shooting_mode;
            live = lv;
            snprintf(line, sizeof(line), "mode %d, LiveView %s, Canon's Flash firing %d", mode, live ? "on" : "off", (int) strobo_firing);
            fp_line(f, line);
        }
        if (h != half)
        {
            if (h || half >= 0) fp_line(f, h ? "half-press" : "half-press let go");
            half = h;
        }
        if (fno != file)
        {
            if (file >= 0)
            {
                snprintf(line, sizeof(line), "picture %04d taken", fno);
                fp_line(f, line);
            }
            file = fno;
        }
        if (fp_lines > FP_LINES)
            fp_line(f, "line limit reached: nothing more is written until the camera is switched off and on");
        FIO_CloseFile(f);
    }
}

TASK_CREATE("flashprobe", fp_task, 0, 0x1f, 0x1000);
