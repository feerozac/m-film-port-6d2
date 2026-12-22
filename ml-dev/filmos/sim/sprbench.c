/* sprbench: a canister drawn (fos_can_draw) against the same canister put as a sprite (fos_spr_put),
 * and put at another size (fos_spr_put_scaled) against the sprite picked pixel by pixel.
 *   ./out/sprbench draw|put|none N      (count instructions with qemu-arm on the ARM build) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../fos_ui.h"
#include "../fos_spr.h"
void sim_fonts(); void sim_films();
void *fos_port_alloc(int size) { return malloc(size); }
void fos_port_free(void *p) { free(p); }
int fos_port_get(int s) { return 0; }
void fos_port_set(int s, int v) {}
void fos_port_action(int a, int x, int y) {}
void fos_port_roll(struct fos_roll *r) { r->loaded = 0; }
void fos_port_clock(char *b, int n) { snprintf(b, n, "09:41"); }
int fos_port_battery(int *exact) { if (exact) *exact = 1; return 82; }
int fos_port_ms() { return 0; }
void fos_port_sleep(int ms) {}
int fos_port_key() { return 0; }
int fos_port_abort() { return 1; }
void fos_port_present(const uint8_t *r, int p, int a, int b) {}
void fos_port_palette() {}
int fos_port_lens_manual() { return 1; }
const char *fos_port_lens_name() { return ""; }
const char *fos_port_version() { return ""; }
void fos_port_stat(const struct fos_stat *s) { }
void fos_port_log(const char *m) {}
void fos_port_photo(const uint8_t (*pal)[3], int n, int k) {}
int fos_port_dev_cap() { return 0; }
/* fos_spr_put_scaled against the same thing done the slow way: every screen pixel picks the pixel
 * that stands inv / 65536 as far from the point, and takes it where the sprite has one (what a
 * plain put of the sprite writes, the short gaps it carries along included). Smaller and larger,
 * with a light and without, inside a clip the canister crosses on every side; nothing may be
 * written outside the clip. */
static int scaled_ok(struct fos_canvas *c, const struct fos_spr *s, const uint8_t *bg)
{
    static uint8_t want[FOS_W * FOS_H], on0[FOS_W * FOS_H], on1[FOS_W * FOS_H], dim[256];
    static const int scales[] = { 64, 150, 207, 255, 257, 300, 1024 };
    for (int i = 0; i < 256; i++) dim[i] = i ^ 0x55;
    /* the sprite put on two plain grounds: a pixel is the sprite's where they agree */
    memset(c->px, 0, sizeof on0); fos_spr_put(c, s, s->ox, s->oy, 0); memcpy(on0, c->px, sizeof on0);
    memset(c->px, 1, sizeof on1); fos_spr_put(c, s, s->ox, s->oy, 0); memcpy(on1, c->px, sizeof on1);
    int ok = 1;
    for (unsigned k = 0; k < 2 * sizeof scales / sizeof *scales; k++)
    {
        int scale = scales[k / 2], px = 360, py = 270, x = 351 + 7 * (int)k, y = 262 + (int)k;
        const uint8_t *remap = k & 1 ? dim : 0;
        int inv = 65536 * 256 / scale;
        c->cx0 = 330; c->cx1 = 390 + 5 * (int)k; c->cy0 = 200; c->cy1 = 280;
        memcpy(c->px, bg, sizeof want); memcpy(want, bg, sizeof want);
        for (int yy = c->cy0; yy < c->cy1; yy++)
            for (int xx = c->cx0; xx < c->cx1; xx++)
            {
                int sx = px + (int)(((long long)(xx - x) * inv) >> 16);
                int sy = py + (int)(((long long)(yy - y) * inv) >> 16);
                if (sx < 0 || sx >= FOS_W || sy < 0 || sy >= FOS_H) continue;
                uint8_t v = on0[sy * FOS_W + sx];
                if (v == on1[sy * FOS_W + sx]) want[yy * FOS_W + xx] = remap ? remap[v] : v;
            }
        fos_spr_put_scaled(c, s, x, y, px, py, scale, remap);
        if (memcmp(c->px, want, sizeof want))
        {
            fprintf(stderr, "scaled put differs at scale %d%s\n", scale, remap ? " with a light" : "");
            ok = 0;
        }
    }
    c->cx0 = 0; c->cx1 = FOS_W; c->cy0 = 0; c->cy1 = FOS_H;
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t a[FOS_W * FOS_H], b[FOS_W * FOS_H];
    static struct fos_canvas c;
    const char *mode = argc > 1 ? argv[1] : "put";
    int n = argc > 2 ? atoi(argv[2]) : 10;
    fos_gfx_init(); sim_fonts(); sim_films();
    fos_canvas_init(&c, a, FOS_W, FOS_W, FOS_H);
    cv = &c; ui_bg = b;
    for (int y = 0; y < FOS_H; y++) memset(b + y * FOS_W, FC(RAMP_GRAY, 11 + y / 40), FOS_W);
    memcpy(a, b, sizeof a);
    struct fos_can *can = ui_can(0);
    struct fos_can_pose p = { .cx8 = 360 << 8, .floor_y = 270, .scale = 256, .rot = 0, .light = 256, .leader = 256, .reflect = 0 };
    fos_can_draw(&c, can, &p);
    struct fos_spr *s = fos_spr_take(&c, b, 0, 0, FOS_W, FOS_H);
    fprintf(stderr, "sprite %dx%d at %d,%d: %d bytes\n", s->w, s->h, s->ox, s->oy, s->size);
    /* check: put on the backdrop gives the drawn picture back */
    static uint8_t d[FOS_W * FOS_H];
    memcpy(d, a, sizeof a); memcpy(a, b, sizeof a);
    fos_spr_put(&c, s, s->ox, s->oy, 0);
    fprintf(stderr, "put == draw: %s\n", memcmp(a, d, sizeof a) ? "NO" : "yes");
    if (argc > 3) { FILE *f = fopen(argv[3], "wb"); fwrite(a, 1, sizeof a, f); fclose(f); }
    fprintf(stderr, "scaled put == picked sprite: %s\n", scaled_ok(&c, s, b) ? "yes" : "NO");
    memcpy(a, b, sizeof a);
    for (int i = 0; i < n; i++)
    {
        if (!strcmp(mode, "draw")) { p.cx8 = (300 + i) << 8; fos_can_draw(&c, can, &p); }
        else if (!strcmp(mode, "put")) fos_spr_put(&c, s, s->ox - 60 + i, s->oy, 0);
    }
    return 0;
}
