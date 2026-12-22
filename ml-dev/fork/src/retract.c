/* Lens retract probe: test builds only (build_fork.sh EOSM.202 --core --retract-probe). No release has it.
 *
 * The EF 50mm f/1.8 STM focuses by moving its whole optical unit forward, and it stays where it was
 * when the camera is turned off: focused close, the front stands out of the barrel. Canon's bodies
 * from 2015 on pull such a lens back in ("Retract lens on power off"); the EOS M does not (#284).
 *
 * This tries it. Canon's GUI task is handed the power-off request, and filmroll.c shows it to
 * retract_event before Canon sees it. With that lens on, in LiveView, the request is held there while
 * the probe's own task drives the lens towards infinity, where this lens is shortest, with the
 * commands of Magic Lantern's rack focus (lens_focus). Then the request goes on to Canon as it came.
 * It is held for RT_HOLD ms at most, whatever the lens or the task does, and once in a power-on.
 *
 * Only this one lens, only in LiveView with nothing being taken or recorded, only with autofocus on
 * at the lens. With Canon's Continuous AF on, Magic Lantern does not drive a lens, and nor does this.
 *
 * Why it is not in an ordinary build: nobody has tried holding Canon's GUI task for a second at that
 * moment, or sending a lens its commands just before the camera shuts down. If Canon's firmware is not
 * content with it, the camera may hang as it turns off: battery out, and this build off the card.
 *
 * What happened goes to ML/RETRACT.TXT, written while the request is still held (the camera is
 * still fully up then): the request, the lens, each step with the distance and position the lens
 * reported after it, and why it stopped. */

#include <dryos.h>
#include <property.h>
#include <propvalues.h>
#include <fio-ml.h>
#include <tasks.h>
#include <lens.h>
#include <shoot.h>
#include <gui-common.h>
#include "fos_version.h"

#define RT_LENS     "EF50mm f/1.8 STM"
#define RT_DRIVE    1500        /* ms the lens is driven for at most */
#define RT_HOLD     2500        /* ms the power-off request is held at most: the drive, and the file */
#define RT_STEPS    60          /* commands at most */
#define RT_INFINITY 0xFFFF      /* the distance a lens reports at infinity (focus.c) */

extern int is_manual_focus();
extern int is_continuous_af();

struct rt_step { uint16_t ms; int8_t dir; uint8_t ok; uint16_t dist; int16_t pos; };

static struct rt_step rt_steps[RT_STEPS];
static int rt_nsteps;
static volatile int rt_go;          /* the request's code, for the task */
static volatile int rt_done;        /* the task has finished with it */
static volatile int rt_released;    /* the request has gone on to Canon: the card is not touched after that */
static int rt_tried;                /* once in a power-on */
static const char *rt_why;

static void rt_line(FILE *f, const char *line)
{
    FIO_WriteFile(f, line, strlen(line));
}

/* towards infinity, a step at a time, until the lens says it is there and no longer moves */
static void rt_drive()
{
    int t0 = get_ms_clock();
    int dir = 1, turned = 0, right = 0, still = 0;
    rt_why = "the time was up";
    while (rt_nsteps < RT_STEPS && get_ms_clock() - t0 < RT_DRIVE)
    {
        int d1 = lens_info.focus_dist, p1 = lens_info.focus_pos;
        if (!lv) { rt_why = "LiveView went off"; break; }
        int ok = lens_focus(1, 3 * dir, 1, 0);
        msleep(20);                 /* the lens reports where it is a moment after it has moved */
        int d2 = lens_info.focus_dist, p2 = lens_info.focus_pos;
        struct rt_step *s = &rt_steps[rt_nsteps++];
        s->ms = (uint16_t) (get_ms_clock() - t0);
        s->dir = (int8_t) dir;
        s->ok = (uint8_t) ok;
        s->dist = (uint16_t) d2;
        s->pos = (int16_t) p2;
        if (!ok) { rt_why = "Canon did not confirm a step"; break; }
        still = p2 == p1 ? still + 1 : 0;
        if (d2 > d1) right = 1;     /* the distance rose: this is the way, and it is never turned from */
        if (d2 == RT_INFINITY && still >= 2) { rt_why = "at infinity, and the lens no longer moves"; break; }
        /* the wrong way: the distance fell, or the lens stands at its near end. Turned once only */
        if (!turned && !right && d2 != RT_INFINITY && (d2 < d1 || still >= 2))
        {
            dir = -dir;
            turned = 1;
            still = 0;
        }
        else if (still >= 3) { rt_why = "the lens no longer moves"; break; }
    }
    if (rt_nsteps >= RT_STEPS) rt_why = "all its steps were used";
}

static void rt_task()
{
    for (;; msleep(20))
    {
        int code = rt_go;
        if (!code || rt_done) continue;
        char line[160];
        int live = lv ? 1 : 0, mf = is_manual_focus(), caf = is_continuous_af();
        int d0 = lens_info.focus_dist, p0 = lens_info.focus_pos;
        const char *skip = 0;
        if (strcmp(lens_info.name, RT_LENS)) skip = "another lens";
        else if (!lv) skip = "not in LiveView";
        else if (mf) skip = "the lens is switched to MF";
        else if (caf) skip = "Canon's Continuous AF is on (Canon's menu: Continuous AF, Disable)";
        else if (lens_info.job_state) skip = "a picture is being taken";
        else if (RECORDING) skip = "a movie is being recorded";
        else if (d0 == RT_INFINITY) skip = "the lens is at infinity already";
        int t0 = get_ms_clock();
        if (!skip) rt_drive();
        int took = get_ms_clock() - t0;

        /* too late (a step that Canon left unanswered for seconds): the camera is turning off by now */
        FILE *f = rt_released ? 0 : FIO_CreateFileOrAppend("ML/RETRACT.TXT");
        if (f)
        {
            snprintf(line, sizeof(line), "M-Film " MFILM_VERSION " lens retract probe: power-off request %d\r\n", code);
            rt_line(f, line);
            snprintf(line, sizeof(line), "lens '%s' id %d, LiveView %d, MF %d, Continuous AF %d, distance %d cm, position %d\r\n",
                     lens_info.name, lens_info.lens_id, live, mf, caf, d0, p0);
            rt_line(f, line);
            for (int i = 0; i < rt_nsteps; i++)
            {
                struct rt_step *s = &rt_steps[i];
                snprintf(line, sizeof(line), "  step %d at %d ms: %s, %s, distance %d cm, position %d\r\n", i + 1, s->ms,
                         s->dir > 0 ? "forward" : "back", s->ok ? "confirmed" : "NOT confirmed", s->dist, s->pos);
                rt_line(f, line);
            }
            if (skip) snprintf(line, sizeof(line), "not driven: %s\r\n\r\n", skip);
            else snprintf(line, sizeof(line), "driven for %d ms, %d steps, stopped because %s; distance %d cm, position %d\r\n\r\n",
                          took, rt_nsteps, rt_why, lens_info.focus_dist, lens_info.focus_pos);
            rt_line(f, line);
            FIO_CloseFile(f);
        }
        rt_done = 1;
    }
}

TASK_CREATE("retract", rt_task, 0, 0x1e, 0x1000);

/* every GUI event, from filmroll.c, in Canon's GUI task, before Canon has it. Always 1: the event
 * goes on to Canon as it came */
int retract_event(struct event *event)
{
    if (event->type != 0) return 1;
    if (event->param != GMT_GUICMD_START_AS_CHECK && event->param != GMT_GUICMD_LOCK_OFF) return 1;
    if (rt_tried) return 1;
    rt_tried = 1;
    rt_go = event->param;
    /* held here until the task is done, or the time is up: then on to Canon whatever happened */
    for (int waited = 0; !rt_done && waited < RT_HOLD; waited += 20) msleep(20);
    rt_released = 1;
    return 1;
}
