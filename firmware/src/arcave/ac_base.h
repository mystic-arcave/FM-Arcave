/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: the ground everything stands on. Integer maths, a 240 x 240 picture in RAM that is compared with
 * the last one sent (only what changed goes to the screen), drawing, the pixel font, the panel read once a frame.
 *
 * The platform under it (Dinghy's platform.c on the FM-1, tests/host.c on a computer, web/emu/web_host.c in a
 * browser) supplies: fm1_ms, fm1_in, fm1_input_edges, fm1_input_note_edges, fm1_enc_take, fm1_led_key,
 * fm1_led_key_glow, fm1_led_key_breathe, fm1_play_led, lcd_blit, lcd_sync, midi_get, midi_send, settings_load, settings_save, blob_load, blob_save, bank_at, bank_erase, bank_write, bank_runs, bank_mark (the machine bank: ac_slots.h). */
#include "arcave_tab.h"

#define AC_W 240
#define AC_H 240
/* the wide picture (the browser's BIG SCREEN, docs/WIDE.md). The stage is x 0..239, what an FM-1 shows, and every
 * coordinate keeps that meaning. A build may give the picture a margin at each side: AC_MX the largest (0 on the FM-1
 * and in the host tests unless they ask, 160 in the browser), ac_mx the one in use now (0..AC_MX, set by the page).
 * Drawing then reaches x vx0() .. vx1() - 1. A row of the picture is AC_FBW long, the stage starts AC_MX into it.
 * Rule 1: with any margin the stage is pixel for pixel what margin 0 draws. Rule 2: the margin changes what is drawn,
 * never what happens (no physics, timing, random number, save byte or MIDI message may depend on it). A screen that
 * fills its sides says so each frame with AC_SIDES(); the sides of one that does not are black (ac_present) */
#ifndef AC_MX
#define AC_MX 0
#endif
#define AC_FBW (AC_W + 2 * AC_MX)
#if AC_MX
static int32_t ac_mx;                            /* the margin in use: 0..AC_MX */
static uint8_t ac_sides;                         /* this frame's screen drew its sides */
#define AC_SIDES() (ac_sides = 1)
#define AC_SIDES_OFF() (ac_sides = 0)            /* (a page over the whole stage: the scene under it no longer fills the sides) */
#else
#define ac_mx 0
#define AC_SIDES() ((void)0)
#define AC_SIDES_OFF() ((void)0)
#endif
static inline int32_t vx0(void) { return -ac_mx; }        /* the left edge of what is drawn */
static inline int32_t vx1(void) { return AC_W + ac_mx; }  /* one past its right edge (AC_W with no margin) */
#define FBP(x, y) (&fb_px[(y) * AC_FBW + AC_MX + (x)])   /* the picture's pixel at stage (x, y) */
#define TAU16 65536                             /* angles: 65536 = a full turn */
#define Q8(x) ((int32_t)((x) * 256))
#define AC_POOL __attribute__((section(".pool")))

typedef uint16_t col_t;
#define AC_RGB(r, g, b) ((col_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define HEXC(h) AC_RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)

/* the winter skin (docs/WINTER.md; a branch of its own, never pushed). AC_WINTER 1, this branch's default: the build
 * carries it. -DAC_WINTER=0 builds FM-ARCAVE as main has it, byte for byte (tests/winter_same.sh holds it to that).
 * WN: the winter look is the one on now (the settings' LOOK: FROST OPAL or SNOW GLASS). With BLACK OPAL or SLOW GLASS
 * chosen there the game is drawn and sounds as it always did, its songs too. The skin only ever draws and sounds: it
 * keeps no state of its own, takes no random number of the game's (ac_rnd) and changes nothing that is saved but the
 * look's number (arcave.c's v->look: bit 0 the style as ever, bit 1 "not the winter one") */
#ifndef AC_WINTER
#define AC_WINTER 1
#endif
#if AC_WINTER
static volatile uint8_t wn_classic;              /* (set_look, ac_menu.h) */
#define WN (!wn_classic)
#else
#define WN 0
#endif

/* ---------------------------------------------------------------- maths */
static int32_t isin(int32_t a)                   /* a: 65536 a turn -> Q14 */
{
    uint32_t u = (uint32_t)a & 0xFFFFu, q = u >> 14, p = u & 16383u, i, f;
    int32_t v;
    if (q & 1u) p = 16384u - p;                  /* the way back down */
    i = p >> 6; f = p & 63u;
    v = i >= 256u ? AC_SIN[256] : AC_SIN[i] + (((AC_SIN[i + 1] - AC_SIN[i]) * (int32_t)f) >> 6);
    return (q & 2u) ? -v : v;
}
static int32_t icos(int32_t a) { return isin(a + 16384); }
#define RAD16(r_q10) ((int32_t)(((int64_t)(r_q10) * 10430) >> 10))   /* radians (Q10) -> angle units */

static uint32_t isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}
static uint32_t ihash(uint32_t x)                /* 0..65535, the same every time for the same x */
{
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x & 0xFFFFu;
}
static uint32_t ac_rng_s = 0x1234ABCDu;
static uint32_t ac_rnd(void) { ac_rng_s ^= ac_rng_s << 13; ac_rng_s ^= ac_rng_s >> 17; ac_rng_s ^= ac_rng_s << 5; return ac_rng_s; }
static int32_t iclamp(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
static int32_t iabs(int32_t v) { return v < 0 ? -v : v; }
static int32_t imin(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t imax(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t smooth8(int32_t a, int32_t b, int32_t x)   /* smoothstep, 0..256 */
{
    int32_t t;
    if (b == a) return x >= b ? 256 : 0;
    t = iclamp(((x - a) * 256) / (b - a), 0, 256);
    return (t * t * (768 - 2 * t)) >> 16;
}
static int32_t ease8(int32_t t)                  /* 0..256 -> 0..256, slow at both ends */
{
    t = iclamp(t, 0, 256);
    return t < 128 ? (2 * t * t) >> 8 : 256 - ((2 * (256 - t) * (256 - t)) >> 8);
}
static int32_t ipulse(uint32_t ms, uint32_t period_ms)   /* 0..256, a slow sine */
{
    return 128 + (isin((int32_t)((ms % period_ms) * 65536u / period_ms)) >> 7);
}

/* ---------------------------------------------------------------- the picture */
static col_t fb_px[AC_FBW * AC_H] AC_POOL;       /* what the game draws (rows AC_FBW long: the stage and its sides) */
static col_t fb_prev[AC_FBW * AC_H] AC_POOL;     /* what the screen shows */
#define AC_TXROWS 30                             /* (32 until 2026-12-15: a whole picture is eight bands either way, and
                                                    1,920 B of the pool are the room's) */
static void (*ac_mid)(void);                     /* (2026-12-11) between the parts of a picture: what must not wait for it (ac_remote.h: a save coming in) */
static col_t fb_tx[2][AC_FBW * AC_TXROWS] AC_POOL; /* a band on its way to the screen (two: one may still be going out) */
static uint8_t fb_txi, fb_all = 1;
/* (2026-12-08) the time since the last frame as it really was, to 250 ms. The game's own frames count at most 60 ms
 * of it (arcave_frame: a long picture slows the game, it never jumps); music played from the main loop may not slow,
 * so the music room's clock (rm_frame) and the MUSIC ROOM LOOP outside it (pz_frame) go by this */
static int32_t ac_real_dt;
static uint16_t ac_ft[2];                        /* its recent average, in eighths of a ms: [0] any screen, [1] the music room's
                                                    ALL FOUR; not while the settings, the profile or a sheet is up (ABOUT's last page) */
/* (2026-12-08, Ben's FM-1 with all four playing: "S 70/85% F 97/193") and where a picture's time goes, in eighths of a
 * thousandth of it, the same two screens: [.][0] the music room's steps (rm_frame: its instruments moved), [.][1] the
 * picture drawn and sent. ABOUT's last page: M and D, in percent. ac_acc_us: this picture's microseconds of each so
 * far (the FM-1's timer; nothing measures it on the host or in the browser) */
static uint16_t ac_fs[2][2];
static uint32_t ac_acc_us[2];
#if defined DINGHY_HOST || defined __EMSCRIPTEN__
#define AC_TK() 0u
#define AC_TK_US(d_) 0u
#else
#define AC_TK() fm1_ticks()
#define AC_TK_US(d_) ((uint32_t)(d_) / FM1_TICKS_PER_US)
#endif
/* x / 2^k exactly as C divides it (towards 0), by shifts. The FM-1 is built for size, and its compiler then keeps the
 * divide instruction even for a division by 256; in a loop gone round thousands of times every 10 ms that is most of
 * the time (ROOTS' step, ac_roots.h) */
_Static_assert((-1 >> 1) == -1, "sdp2: a negative number shifted right must keep its sign");
static inline int32_t sdp2(int32_t x, int k) { return (x + (int32_t)((uint32_t)(x >> 31) >> (32 - k))) >> k; }
static uint32_t ga = 32;                         /* the ink's strength for everything drawn: 0..32 */
static int32_t gclip_y0 = 0, gclip_y1 = AC_H;
#if AC_MX
/* (the wide build) the columns drawn: the whole picture, or narrowed to one side for drawing that reaches across a
 * stage edge from the side and must leave the stage as margin 0 has it (rule 1) */
static int32_t gclip_x0 = 0, gclip_x1 = AC_W;
static void gclip_x(int32_t a, int32_t b) { gclip_x0 = imax(a, vx0()); gclip_x1 = imin(b, vx1()); }
static void gclip_xall(void) { gclip_x0 = vx0(); gclip_x1 = vx1(); }
/* kept to the side x is in (no narrowing when x is on the stage) */
static void gclip_side(int32_t x) { if (x < 0) gclip_x(vx0(), 0); else if (x >= AC_W) gclip_x(AC_W, vx1()); else gclip_xall(); }
static void ac_wide(int32_t m) { ac_mx = iclamp(m, 0, AC_MX); gclip_xall(); fb_all = 1; }
/* everything drawn moved this far along x (0 but while a scene draws a side as a screen of its own: the screen beside
 * the stage, AC_W to the left or right, its own culls and all; ECHO STEPS, ac_duoplace.h) */
static int32_t g_ox;
#else
#define gclip_x(a, b) ((void)0)
#define gclip_xall() ((void)0)
#define gclip_side(x) ((void)0)
#endif

static inline col_t mix565(col_t d, col_t s, uint32_t a)
{
    uint32_t dd = (d | (uint32_t)d << 16) & 0x07E0F81Fu, ss = (s | (uint32_t)s << 16) & 0x07E0F81Fu;
    dd = (dd + (((ss - dd) * a) >> 5)) & 0x07E0F81Fu;
    return (col_t)(dd | dd >> 16);
}
static int32_t gam = 256;                        /* (2026-12-01) every galpha this much of itself: words fading in together */
__attribute__((noinline)) static void galpha(int32_t a256) { ga = (uint32_t)iclamp(((a256 * gam >> 8) + 4) >> 3, 0, 32); }
static void gamul(int32_t m) { gam = iclamp(m, 0, 256); galpha(256); }
/* (ALL FOUR, 2026-11-30) half size into a box: while gh_on, everything drawn lands at half its size in the box
 * gh_x0..gh_x1 - 1, gh_y0..gh_y1 - 1 of the stage, the stage's (gh_sx, gh_sy) (both even) at the box's corner: an
 * instrument's own picture, small. Solid ink covers every pixel it touches (a line one pixel wide stays a line);
 * see-through ink only its even rows' and columns' (as strong as at full size, not four times over). Text is left
 * out (too small to read), and so are touch places. Only the stage's own columns are drawn (a wide picture's sides,
 * and what reaches across from them, are not: rule 1). Out of line: gp is copied into every caller */
static uint8_t gh_on;                            /* 1: half size; 2: whole size, gh_sy rows down */
static void ghl(int32_t x0, int32_t x1, int32_t y, col_t c);
static int32_t gh_x0, gh_y0, gh_x1, gh_y1, gh_sx, gh_sy;
__attribute__((noinline)) static void gh_span(int32_t x0, int32_t x1, int32_t y, col_t c)   /* the stage's x0 .. x1 - 1 in its row y, halved */
{
    col_t *p;
    int32_t a, b, ry = y - gh_sy;
    if (gh_on == 2u) { gh_on = 0; ghl(x0, x1, y + gh_sy, c); gh_on = 2; return; }   /* (2026-12-15: whole size, gh_sy rows further
                                                    down: ALL FOUR's box of knobs on its way in and out) */
    if (!ga || (ga < 32u && (ry & 1)) || y < gclip_y0 || y >= gclip_y1) return;
#if AC_MX
    x0 = imax(x0, imax(gclip_x0, 0)); x1 = imin(x1, imin(gclip_x1, AC_W));
#else
    x0 = imax(x0, 0); x1 = imin(x1, AC_W);
#endif
    if (x0 >= x1) return;
    y = gh_y0 + (ry >> 1);
    if (y < gh_y0 || y >= gh_y1) return;
    x0 -= gh_sx; x1 -= gh_sx;
    a = ga < 32u ? (x0 + 1) >> 1 : x0 >> 1; b = (x1 + 1) >> 1;
    a = imax(a + gh_x0, gh_x0); b = imin(b + gh_x0, gh_x1);
    if (a >= b) return;
    p = FBP(a, y);
    if (ga >= 32u) for (; a < b; a++) *p++ = c;
    else for (; a < b; a++, p++) *p = mix565(*p, c, ga);
}

#ifdef AC_PXCOUNT
/* (host only, PXCOUNT=1 in tests/run_arcave.sh: what a frame costs) pixels written solid and blended (galpha under
 * 256), and how many blended layers each pixel got: where see-through lights pile on one another */
static uint32_t pxc_solid, pxc_blend, pxc_discs;   /* (pxc_discs: see-through discs of radius 8 or more on the screen) */
static uint8_t pxc_depth[AC_FBW * AC_H];
static void pxc_span(const col_t *p, int32_t n)
{
    int32_t i, o = (int32_t)(p - fb_px);
    if (n <= 0) return;
    if (ga >= 32u) { pxc_solid += (uint32_t)n; return; }
    pxc_blend += (uint32_t)n;
    for (i = 0; i < n; i++) if (pxc_depth[o + i] < 255u) pxc_depth[o + i]++;
}
#define PXC_SPAN(p, n) pxc_span((p), (n))
#else
#define PXC_SPAN(p, n) ((void)0)
#endif
static void gclear(col_t c)
{
    uint32_t i;
    for (i = 0; i < AC_FBW * AC_H; i++) fb_px[i] = c;
}
static void gp(int32_t x, int32_t y, col_t c)
{
    if (gh_on) { gh_span(x, x + 1, y, c); return; }
#if AC_MX
    x += g_ox;
    if (x >= gclip_x0 && x < gclip_x1 && y >= gclip_y0 && y < gclip_y1) {
        col_t *p = FBP(x, y);
#else
    if ((uint32_t)x < AC_W && y >= gclip_y0 && y < gclip_y1) {
        col_t *p = &fb_px[y * AC_W + x];
#endif
        PXC_SPAN(p, 1);
        *p = ga >= 32u ? c : mix565(*p, c, ga);
    }
}
static void ghl(int32_t x0, int32_t x1, int32_t y, col_t c)   /* x0 .. x1 - 1 */
{
    col_t *p;
    if (y < gclip_y0 || y >= gclip_y1) return;
    if (gh_on) { gh_span(x0, x1, y, c); return; }
#if AC_MX
    x0 += g_ox; x1 += g_ox;
    if (x0 < gclip_x0) x0 = gclip_x0;
    if (x1 > gclip_x1) x1 = gclip_x1;
    if (x0 >= x1 || !ga) return;
    p = FBP(x0, y);
#else
    if (x0 < 0) x0 = 0;
    if (x1 > AC_W) x1 = AC_W;
    if (x0 >= x1 || !ga) return;
    p = &fb_px[y * AC_W + x0];
#endif
    PXC_SPAN(p, x1 - x0);
    if (ga >= 32u) for (; x0 < x1; x0++) *p++ = c;
    else for (; x0 < x1; x0++, p++) *p = mix565(*p, c, ga);
}
static void grect(int32_t x, int32_t y, int32_t w, int32_t h, col_t c)
{
    int32_t j;
    for (j = 0; j < h; j++) ghl(x, x + w, y + j, c);
}
static void gbox(int32_t x, int32_t y, int32_t w, int32_t h, col_t c)   /* an outline */
{
    ghl(x, x + w, y, c); ghl(x, x + w, y + h - 1, c);
    grect(x, y + 1, 1, h - 2, c); grect(x + w - 1, y + 1, 1, h - 2, c);
}
static void gline(int32_t x0, int32_t y0, int32_t x1, int32_t y1, col_t c)
{
    int32_t dx = iabs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -iabs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 1200;
    if ((x0 < -400 && x1 < -400) || (x0 > 640 && x1 > 640) || (y0 < -400 && y1 < -400) || (y0 > 640 && y1 > 640)) return;
    while (n--) {
        int32_t e2 = 2 * err;
        gp(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void gline2(int32_t x0, int32_t y0, int32_t x1, int32_t y1, col_t c)   /* two pixels wide */
{
    gline(x0, y0, x1, y1, c);
    if (iabs(x1 - x0) > iabs(y1 - y0)) gline(x0, y0 + 1, x1, y1 + 1, c);
    else gline(x0 + 1, y0, x1 + 1, y1, c);
}
static void gdisc(int32_t cx, int32_t cy, int32_t r, col_t c)
{
    int32_t y;
    if (r <= 0) { if (r == 0) gp(cx, cy, c); return; }
#ifdef AC_PXCOUNT
    if (ga < 32u && r >= 8 && cx + r >= 0 && cx - r < AC_W && cy + r >= 0 && cy - r < AC_H) pxc_discs++;
#endif
    for (y = -r; y <= r; y++) {
        int32_t w = (int32_t)isqrt((uint32_t)(r * r - y * y));
        ghl(cx - w, cx + w + 1, cy + y, c);
    }
}
/* an ellipse, filled; part: 0 whole, 1 the upper half only */
static void gellf(int32_t cx, int32_t cy, int32_t rx, int32_t ry, col_t c, int part)
{
    int32_t y;
    if (rx <= 0 || ry <= 0) return;
    for (y = -ry; y <= (part ? 0 : ry); y++) {
        int32_t w = (int32_t)(isqrt((uint32_t)((ry * ry - y * y) * 256)) * (uint32_t)rx / (uint32_t)(ry * 16));
        ghl(cx - w, cx + w + 1, cy + y, c);
    }
}
/* an arc of an ellipse as short lines: angles in turn units, a0 < a1 */
static void garc(int32_t cx, int32_t cy, int32_t rx, int32_t ry, int32_t a0, int32_t a1, col_t c, int thick)
{
    int32_t n = iclamp((imax(rx, ry) * iabs(a1 - a0)) / (65536 * 2 / 3) + 4, 4, 48), k, px = 0, py = 0;
    for (k = 0; k <= n; k++) {
        int32_t a = a0 + (a1 - a0) * k / n, x = cx + ((rx * icos(a) + 8192) >> 14), y = cy + ((ry * isin(a) + 8192) >> 14);
        if (k) { if (thick) gline2(px, py, x, y, c); else gline(px, py, x, y, c); }
        px = x; py = y;
    }
}
static void gcirc(int32_t cx, int32_t cy, int32_t r, col_t c) { garc(cx, cy, r, r, 0, 65536, c, 0); }

/* a filled shape with up to 48 corners (even-odd): the hat, the rock, the mountain */
#define GPOLY_MAX 64                     /* (the Hat with its moving brim: 58 points) */
static void gpoly(const int32_t *xy, int32_t n, col_t c)
{
    int32_t y0 = 100000, y1 = -100000, i, y;
    if (n < 3 || n > GPOLY_MAX) return;
    for (i = 0; i < n; i++) { y0 = imin(y0, xy[2 * i + 1]); y1 = imax(y1, xy[2 * i + 1]); }
    y0 = imax(y0, gclip_y0); y1 = imin(y1, gclip_y1 - 1);
    for (y = y0; y <= y1; y++) {
        int32_t xs[GPOLY_MAX], m = 0, j, k;
        for (i = 0, j = n - 1; i < n; j = i++) {
            int32_t ya = xy[2 * i + 1], yb = xy[2 * j + 1];
            if ((ya <= y && yb > y) || (yb <= y && ya > y))
                xs[m++] = xy[2 * i] + (xy[2 * j] - xy[2 * i]) * (y - ya) / (yb - ya);
        }
        for (i = 1; i < m; i++) {                /* few crossings: an insertion sort */
            int32_t v = xs[i];
            for (k = i; k > 0 && xs[k - 1] > v; k--) xs[k] = xs[k - 1];
            xs[k] = v;
        }
        for (i = 0; i + 1 < m; i += 2) ghl(xs[i], xs[i + 1] + 1, y, c);
    }
}
static void gpolyline(const int32_t *xy, int32_t n, int closed, col_t c)
{
    int32_t i;
    for (i = 0; i + 1 < n; i++) gline(xy[2 * i], xy[2 * i + 1], xy[2 * i + 2], xy[2 * i + 3], c);
    if (closed && n > 2) gline(xy[2 * n - 2], xy[2 * n - 1], xy[0], xy[1], c);
}
/* the whole picture toward black: f 0 (as it is) .. 256 (black), in eight steps as the screen would show a fade */
static void gfade(int32_t f)
{
    uint32_t i, a = (uint32_t)iclamp((f + 16) >> 5, 0, 8) * 4u;
    if (!a) return;
    if (a >= 32u) { gclear(0); return; }
    for (i = 0; i < AC_FBW * AC_H; i++) if (fb_px[i]) fb_px[i] = mix565(fb_px[i], 0, a);
}
/* a veil over the picture: every pixel a part of the way to c (the pause menu's glass) */
static void gveil(col_t c, uint32_t a32)
{
    uint32_t i;
    for (i = 0; i < AC_FBW * AC_H; i++) fb_px[i] = mix565(fb_px[i], c, a32);
}
/* the picture as it stands, enlarged z times (Q8, 256 and up) about (cx, cy): the camera going in. Done in place:
 * every pixel is read from one nearer the middle, so the rows and columns are gone through from the edges inward */
static void gzoom_row(int32_t y, int32_t sy, int32_t cx, int32_t inv)
{
    const col_t *s = FBP(0, sy);                 /* (stage x; the sides too, read the same way from nearer the middle) */
    col_t *d = FBP(0, y);
    int32_t x;
    for (x = vx0(); x < cx; x++) d[x] = s[cx - (((cx - x) * inv) >> 16)];
    for (x = vx1() - 1; x > cx; x--) d[x] = s[cx + (((x - cx) * inv) >> 16)];
    d[cx] = s[cx];                               /* (the middle column too: left as it was, it showed as a tear) */
}
static void gzoom(int32_t cx, int32_t cy, int32_t z)
{
    int32_t y, inv;
    if (z <= 256) return;
    inv = (1 << 24) / z;
    cx = iclamp(cx, 0, AC_W - 1); cy = iclamp(cy, 0, AC_H - 1);
    for (y = 0; y < cy; y++) gzoom_row(y, cy - (((cy - y) * inv) >> 16), cx, inv);
    for (y = AC_H - 1; y > cy; y--) gzoom_row(y, cy + (((y - cy) * inv) >> 16), cx, inv);
    gzoom_row(cy, cy, cx, inv);
}

/* ---------------------------------------------------------------- the font */
static uint32_t utf8_next(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = *p++;
    if (c >= 0xE0u && p[0] && p[1]) { c = (c & 15u) << 12 | (p[0] & 63u) << 6 | (p[1] & 63u); p += 2; }
    else if (c >= 0xC0u && p[0]) { c = (c & 31u) << 6 | (p[0] & 63u); p++; }
    *s = (const char *)p;
    return c;
}
static uint32_t fnt_glyph(uint32_t cp)
{
    uint32_t lo = 0, hi = FNT_N;
    if (cp >= 'a' && cp <= 'z') cp -= 32u;
    else if (cp >= 0xE0u && cp <= 0xFEu && cp != 0xF7u) cp -= 32u;   /* à -> À ... */
    else if (cp == 0x153u) cp = 0x152u;          /* œ */
    while (lo < hi) {
        uint32_t m = (lo + hi) >> 1;
        if (FNT_CP[m] == cp) return m;
        if (FNT_CP[m] < cp) lo = m + 1u; else hi = m;
    }
    return fnt_glyph('?');
}
/* the PLAY button in a line of text (PB in a string): the green button as it is on the panel, PLAY over a line over
 * STOP. At the smallest scale there is no room for the words: a green key with its line */
#define CP_PLAY 0xE000u
#define PB "\xEE\x80\x80"
#define PLAY_GREEN HEXC(0x35d05c)
static int32_t gtextw(const char *s, int32_t sc);
/* the button's size: its own letters at half the text's size, rounded up from 3 on (so it stands taller than the line),
 * and at size 2 the same letters in a roomier key */
static int32_t play_big;                         /* > 0: the button at this size whatever the text's (the first time it is shown) */
static int32_t play_u(int32_t sc) { return play_big ? play_big : sc >= 3 ? (sc + 1) / 2 : 1; }
static int32_t play_m(int32_t sc) { return !play_big && sc == 2 ? 2 : play_u(sc); }   /* its margin, and the gaps round its line */
static int32_t play_w(int32_t sc) { return sc == 1 && !play_big ? 11 : gtextw("PLAY", play_u(sc)) + 2 * play_m(sc) + 2 * play_u(sc); }
static int32_t glyph_adv(uint32_t cp, int32_t sc) { return cp == CP_PLAY ? play_w(sc) + sc : (FNT_W[fnt_glyph(cp)] + 1) * sc; }
static int32_t gtextw(const char *s, int32_t sc)
{
    int32_t w = 0;
    while (*s) w += glyph_adv(utf8_next(&s), sc);
    return w ? w - sc : 0;
}
static int32_t gtext(int32_t x, int32_t y, const char *s, col_t c, int32_t sc);
static void play_draw(int32_t x, int32_t y, int32_t sc)   /* y: the capitals' top of the line it stands in */
{
    int32_t u = play_u(sc), m = play_m(sc), w = play_w(sc), h, top;
    if (sc == 1 && !play_big) { grect(x, y - 1, w, 7, PLAY_GREEN); grect(x + 2, y + 2, w - 4, 1, 0); return; }
    h = 11 * u + 4 * m; top = y + (5 * sc - h) / 2;
    grect(x + u, top, w - 2 * u, h, PLAY_GREEN); grect(x, top + u, w, h - 2 * u, PLAY_GREEN);   /* (its corners off) */
    gtext(x + m + u, top + m, "PLAY", 0, u);
    grect(x + m + u, top + 5 * u + 2 * m, w - 2 * m - 2 * u, u, 0);
    gtext(x + m + u, top + 6 * u + 3 * m, "STOP", 0, u);
}
/* text with its capitals' top at y (accents reach 2 * sc above); returns the x after it */
static int32_t gtext(int32_t x, int32_t y, const char *s, col_t c, int32_t sc)
{
    if (gh_on == 1u) return x + gtextw(s, sc);         /* (half size: no text) */
    while (*s) {
        uint32_t cp = utf8_next(&s), g, r, b;
        if (cp == CP_PLAY) { play_draw(x, y, sc); x += play_w(sc) + sc; continue; }
        g = fnt_glyph(cp);
        for (r = 0; r < 8u; r++) {
            uint32_t row = FNT_ROW[g][r];
            for (b = 0; row; b++, row = (row << 1) & 0xFFu)
                if (row & 0x80u) {
                    if (sc == 1) gp(x + (int32_t)b, y + (int32_t)r - 2, c);
                    else grect(x + (int32_t)b * sc, y + ((int32_t)r - 2) * sc, sc, sc, c);
                }
        }
        x += (FNT_W[g] + 1) * sc;
    }
    return x;
}
static void gtextc(int32_t cx, int32_t y, const char *s, col_t c, int32_t sc) { gtext(cx - gtextw(s, sc) / 2, y, s, c, sc); }
static void gtextr(int32_t xr, int32_t y, const char *s, col_t c, int32_t sc) { gtext(xr - gtextw(s, sc), y, s, c, sc); }

/* text broken into lines of at most w pixels, at most `shown` characters of it (a typewriter; -1: all).
 * align 0 left, 1 centre. Returns the number of lines; *total gets the character count. '\n' breaks a line; a word
 * wider than the line is cut. With max_lines > 0 it stops after that many and *rest points at what is left. */
static int32_t gtext_wrap(int32_t x, int32_t y, int32_t w, const char *s, col_t c, int32_t sc, int32_t lh,
                          int32_t shown, int align, int32_t *total, int draw, int32_t max_lines, const char **rest)
{
    int32_t lines = 0, count = 0;
    while (*s && !(max_lines > 0 && lines >= max_lines)) {
        const char *p = s, *brk = 0, *end;
        int32_t lw = 0, n = 0, nb = 0;
        char buf[64];
        while (*p && *p != '\n') {
            const char *q = p;
            uint32_t cp = utf8_next(&q);
            int32_t gw = glyph_adv(cp, sc);
            if (lw + gw - sc > w && (brk || p > s)) break;
            if (cp == ' ') brk = p;
            lw += gw;
            p = q;
        }
        end = (*p && *p != '\n' && brk) ? brk : p;
        for (p = s; p < end && n < 60; ) {       /* this line, cut at what is shown so far */
            const char *q = p;
            utf8_next(&q);
            if (shown >= 0 && count + nb >= shown) break;
            while (p < q) buf[n++] = *p++;
            nb++;
        }
        buf[n] = 0;
        for (p = s; p < end; ) { utf8_next(&p); count++; }
        if (draw && n) {
            if (align == 1) gtextc(x + w / 2, y + lines * lh, buf, c, sc);
            else gtext(x, y + lines * lh, buf, c, sc);
        }
        lines++;
        s = end;
        while (*s == ' ') s++;
        if (*s == '\n') s++;
    }
    if (total) *total = count;
    if (rest) *rest = s;
    return lines;
}

/* ---------------------------------------------------------------- the size of the text
 * Three sizes (the settings): 0 small, the first build's; 1 medium, about twice that, the default; 2 large.
 * The game asks for text by kind (1 small print, 2 what is said, 3 names) and gets a scale; where a line must
 * stay one line it is shrunk until it fits, and a block is wrapped and measured, so every size lays out. */
static uint8_t tsize = 1;
/* the screen shown large (the browser emulator's BIG SCREEN): the text one size smaller than the setting says (small
 * stays small). The setting itself is unchanged: the settings show it, the save keeps it, and leaving BIG SCREEN gives
 * it back. Text is laid out with tsz(), never tsize */
static uint8_t tsize_down;
static uint32_t tsz(void) { return tsize > tsize_down ? (uint32_t)(tsize - tsize_down) : 0u; }
static int32_t ts(int32_t kind, int32_t cap)
{
    static const uint8_t M[3][3] = {{1, 2, 3}, {2, 3, 4}, {3, 4, 4}};
    int32_t a = M[tsz() % 3u][iclamp(kind, 1, 3) - 1];
    return cap && a > cap ? cap : a;
}
#define TLH(a) ((a) * 8)                         /* a line's height at scale a: accents, capitals, a gap */
/* one line, centred on cx (and kept on the screen), its capitals' top at y, shrunk until no wider than w; the scale used */
static int32_t gfit(int32_t cx, int32_t y, int32_t w, const char *s, col_t c, int32_t a)
{
    int32_t tw;
    while (a > 1 && gtextw(s, a) > w) a--;
    tw = gtextw(s, a);
    gtext(tw >= AC_W - 4 ? (AC_W - tw) / 2 : iclamp(cx - tw / 2, 2, AC_W - 2 - tw), y, s, c, a);
    return a;
}
static int32_t gblock_h(int32_t w, const char *s, int32_t a) { return gtext_wrap(0, 0, w, s, 0, a, TLH(a), -1, 0, 0, 0, 0, 0) * TLH(a); }
/* a wrapped block with its top at y (room for the first line's accents included); its height */
static int32_t gblock(int32_t x, int32_t y, int32_t w, const char *s, col_t c, int32_t a, int align)
{
    return gtext_wrap(x, y + 2 * a, w, s, c, a, TLH(a), -1, align, 0, 1, 0, 0) * TLH(a);
}
/* (the wide picture) SIDE_RECT(y, h, c): rows y .. y + h - 1 across both sides, not the stage (a band behind words, a
 * page's background, on to the picture's edges). AC_SIDES_BG(c): a page plain to the edges in c, and its sides drawn
 * this frame (call it before what the page draws: whatever runs past the stage's edges then shows). Nothing on the FM-1 */
#if AC_MX
static void side_rect(int32_t y, int32_t h, col_t c) { grect(vx0(), y, -vx0(), h, c); grect(AC_W, y, vx1() - AC_W, h, c); }
#define SIDE_RECT(y, h, c) side_rect(y, h, c)
#define AC_SIDES_BG(c) (side_rect(0, AC_H, (c)), AC_SIDES())
static uint8_t gfoot_framed;                     /* (a page whose sides are a frame of its own, the shop's shutters: its feet
                                                    stay on the stage) */
#else
#define SIDE_RECT(y, h, c) ((void)0)
#define AC_SIDES_BG(c) ((void)0)
#endif
/* a block centred at the foot of the screen, on a cleared strip (what is under it would spoil it); its top. (The wide
 * picture: the strip runs on across the sides, as every band behind words does) */
static int32_t gfoot(int32_t bottom, const char *s, col_t c, col_t bg, int32_t a)
{
    int32_t h = gblock_h(232, s, a), y = bottom - h;
    grect(0, y - 2, AC_W, h + 3, bg);
#if AC_MX
    if (!gfoot_framed) side_rect(y - 2, h + 3, bg);
#endif
    gblock(4, y, 232, s, c, a, 1);
    return y;
}

/* ---------------------------------------------------------------- to the screen: only the rows and columns that changed */
#ifdef DINGHY_HOST
#include <time.h>
#include <stdlib.h>
static uint32_t ac_sent;                         /* (ROOMCOST: the pixels sent to the screen so far) */
static uint64_t room_cost_draw, room_cost_tone, room_cost_tick, room_cost_send;   /* (ROOMCOST, arcave.c: this computer's time drawing the room) */
static uint64_t room_cost_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; }
#endif
#if AC_MX
/* (the wide build) the whole row, sides and all, in the picture's own columns (0..AC_FBW-1; the stage at AC_MX): the
 * page shows the middle 240 + 2 * ac_mx of them. A screen that did not draw its sides this frame gets them black */
static void ac_present(void)
{
    int32_t y = 0;
    if (!ac_sides) {
        int32_t j, i;
        for (j = 0; j < AC_H; j++) {
            col_t *p = &fb_px[j * AC_FBW];
            for (i = 0; i < AC_MX; i++) p[i] = p[AC_MX + AC_W + i] = 0;
        }
    }
    ac_sides = 0;
    while (y < AC_H) {
        int32_t x0 = AC_FBW, x1 = -1, y0, rows = 0, r;
        col_t *tx;
        for (; y < AC_H; y++) {
            const col_t *a = &fb_px[y * AC_FBW], *b = &fb_prev[y * AC_FBW];
            int32_t i;
            if (fb_all) { x0 = 0; x1 = AC_FBW - 1; break; }
            for (i = 0; i < AC_FBW && a[i] == b[i]; i++) ;
            if (i < AC_FBW) { int32_t j; for (j = AC_FBW - 1; a[j] == b[j]; j--) ; x0 = i; x1 = j; break; }
        }
        if (y >= AC_H) break;
        y0 = y;
        for (rows = 1, y++; rows < AC_TXROWS && y < AC_H; rows++, y++) {
            const col_t *a = &fb_px[y * AC_FBW], *b = &fb_prev[y * AC_FBW];
            int32_t i, j;
            if (fb_all) continue;
            for (i = 0; i < AC_FBW && a[i] == b[i]; i++) ;
            if (i >= AC_FBW) break;
            for (j = AC_FBW - 1; a[j] == b[j]; j--) ;
            if (i < x0) x0 = i;
            if (j > x1) x1 = j;
        }
        fb_txi ^= 1u;
        tx = fb_tx[fb_txi];
        for (r = 0; r < rows; r++) {
            const col_t *a = &fb_px[(y0 + r) * AC_FBW + x0];
            col_t *b = &fb_prev[(y0 + r) * AC_FBW + x0], *o = &tx[r * (x1 - x0 + 1)];
            int32_t i;
            for (i = 0; i <= x1 - x0; i++) { col_t v = a[i]; b[i] = v; o[i] = (col_t)(v >> 8 | v << 8); }
        }
#ifdef DINGHY_HOST
        ac_sent += (uint32_t)((x1 - x0 + 1) * rows);   /* (ROOMCOST: the pixels a picture sends to the screen) */
#endif
        lcd_blit((uint32_t)x0, (uint32_t)y0, (uint32_t)(x1 - x0 + 1), (uint32_t)rows, tx);
        if (ac_mid) ac_mid();
    }
    fb_all = 0;
}
#else
/* a part of the picture on its way to the screen */
static void ac_send(int32_t x0, int32_t x1, int32_t y0, int32_t rows)
{
    col_t *tx;
    int32_t r;
    fb_txi ^= 1u;
    tx = fb_tx[fb_txi];                          /* the other buffer may still be going out */
    for (r = 0; r < rows; r++) {
        const col_t *a = &fb_px[(y0 + r) * AC_W + x0];
        col_t *b = &fb_prev[(y0 + r) * AC_W + x0], *o = &tx[r * (x1 - x0 + 1)];
        int32_t i;
        for (i = 0; i <= x1 - x0; i++) { col_t v = a[i]; b[i] = v; o[i] = (col_t)(v >> 8 | v << 8); }
    }
#ifdef DINGHY_HOST
    ac_sent += (uint32_t)((x1 - x0 + 1) * rows);   /* (ROOMCOST: the pixels a picture sends to the screen) */
#endif
    lcd_blit((uint32_t)x0, (uint32_t)y0, (uint32_t)(x1 - x0 + 1), (uint32_t)rows, tx);
    if (ac_mid) ac_mid();
}
#define AC_SPLIT 64                              /* a band goes out as two parts when that leaves out more pixels than this (a part more costs the FM-1 about as much) */
static void ac_present(void)
{
    int32_t y = 0;
    while (y < AC_H) {
        int32_t x0 = AC_W, x1 = -1, y0, rows = 0, r, la = -1, rb = AC_W;
        /* find the next changed row */
        for (; y < AC_H; y++) {
            const col_t *a = &fb_px[y * AC_W], *b = &fb_prev[y * AC_W];
            int32_t i;
            if (fb_all) { x0 = 0; x1 = AC_W - 1; break; }
            for (i = 0; i < AC_W && a[i] == b[i]; i++) ;
            if (i < AC_W) { int32_t j; for (j = AC_W - 1; a[j] == b[j]; j--) ; x0 = i; x1 = j; break; }
        }
        if (y >= AC_H) break;
        y0 = y;
        /* the band: following changed rows, the span the widest of them */
        for (rows = 1, y++; rows < AC_TXROWS && y < AC_H; rows++, y++) {
            const col_t *a = &fb_px[y * AC_W], *b = &fb_prev[y * AC_W];
            int32_t i, j;
            if (fb_all) continue;
            for (i = 0; i < AC_W && a[i] == b[i]; i++) ;
            if (i >= AC_W) break;
            for (j = AC_W - 1; a[j] == b[j]; j--) ;
            if (i < x0) x0 = i;
            if (j > x1) x1 = j;
        }
        /* (2026-12-08, the picture's cost) changes at both sides and nothing between (ALL FOUR's boxes side by side,
           two players' halves): the still middle is not sent. la: the left side's last changed column; rb: the right
           side's first. Looked for from the middle outwards, given up as soon as too little would be left out. */
        if (!fb_all && x0 < AC_W / 2 && x1 >= AC_W / 2) {
            la = x0; rb = x1;
            for (r = 0; r < rows && (rb - la - 1) * rows > AC_SPLIT; r++) {
                const col_t *a = &fb_px[(y0 + r) * AC_W], *b = &fb_prev[(y0 + r) * AC_W];
                int32_t i;
                for (i = AC_W / 2 - 1; i > la && a[i] == b[i]; i--) ;
                la = i;
                for (i = AC_W / 2; i < rb && a[i] == b[i]; i++) ;
                rb = i;
            }
        }
        if (la >= 0 && (rb - la - 1) * rows > AC_SPLIT) { ac_send(x0, la, y0, rows); ac_send(rb, x1, y0, rows); }
        else ac_send(x0, x1, y0, rows);
    }
    fb_all = 0;
#ifdef DINGHY_HOST
    {   /* (every test, every picture: nothing that changed was left out of what went to the screen) */
        int32_t i;
        for (i = 0; i < AC_W * AC_H; i++) if (fb_px[i] != fb_prev[i]) {
            printf("FAIL the picture: a changed pixel at %d,%d was not sent to the screen\n", (int)(i % AC_W), (int)(i / AC_W));
            fflush(stdout); abort();
        }
    }
#endif
}
#endif

/* ---------------------------------------------------------------- the panel, read once a frame */
#define AC_NKEY 27
static const uint8_t KEY_IS_SHARP[AC_NKEY] = {0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0};
/* the keyboard in four colours (yellow, white, green, blue), the groups every game with four lanes or bays uses: four
 * keys of the bottom row each; of the top row three, two, three, three (its 6th key, between white and green, is
 * green, and its 9th, between green and blue, blue) */
static const uint8_t KEY_ZONE[AC_NKEY] = {0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3};
static struct {
    uint32_t keys, kdown, kup;                   /* the 27 keys: held, pressed, let go (bit 0 = F3) */
    uint32_t btn, bdown, bup;                    /* the buttons, bit = BTN_... */
    int32_t enc[8];                              /* detents turned this frame, by ENC_... */
    int32_t any_knob;                            /* all seven together */
    int32_t hikey;                               /* the highest key pressed this frame, -1 none */
    int32_t hop;                                 /* a key pressed this frame as a hop: -1 none, else its strength of 256:
                                                    the bottom row a medium one, the top row a big one, wherever along it */
} in;
#define HOP_MID 128                              /* (what the middle key gave when the hop grew along the keyboard) */
#define HOP_BIG 236                              /* (and the third key from the top) */
static uint32_t in_prev_keys;

static void ac_input(void)
{
    uint32_t rel = 0, k, e;
    in.keys = fm1_in.notes & ((1u << AC_NKEY) - 1u);
    in.kdown = (in.keys & ~in_prev_keys) | (fm1_input_note_edges() & ((1u << AC_NKEY) - 1u));
    in.kup = in_prev_keys & ~in.keys;
    in_prev_keys = in.keys;
    in.btn = fm1_in.buttons;
    in.bdown = fm1_input_edges(&rel);
    in.bup = rel;
    in.any_knob = 0;
    for (e = 0; e < 7u; e++) { in.enc[e] = fm1_enc_take(e); in.any_knob += in.enc[e]; }
    in.hikey = -1;
    in.hop = -1;
    for (k = 0; k < AC_NKEY; k++)
        if (in.kdown >> k & 1u) { in.hikey = (int32_t)k; in.hop = (KEY_IS_SHARP[k] || in.hop == HOP_BIG) ? HOP_BIG : HOP_MID; }
}
#define BDOWN(b) (in.bdown >> (b) & 1u)
/* touch on the drawn screen (the browser build: web/emu/touch.h, docs/TOUCH.md). Each screen names its touchable places
 * where it draws them: TCH_AT(x, y, w, h, kind, arg), and TCH_COVER() where what follows lies over all of it. On the
 * FM-1 they are nothing: not a byte, their arguments never worked out (web/emu/touch_places.h has the kinds). Never put
 * one under an if of its own: a place that is there only sometimes says so in its kind, TCH_IF(cond, kind), and a
 * cover TCH_COVER_IF(cond) (an if with nothing in it still moved the FM-1's code about: 42 bytes in mach_draw) */
#ifndef TCH_AT
#define TCH_AT(x, y, w, h, kind, arg)
#define TCH_COVER()
#define TCH_COVER_IF(cond)
#endif
#define BHELD(b) (in.btn >> (b) & 1u)

/* the battery. The platform gives the raw reading of the FM-1's battery divider (batt_raw, 0..1023, -1: none, as in a
 * browser). The scale is in those raw counts, set on Ben's FM-1 (2026-12-11): freshly charged (charge light green),
 * unplugged and running, it read 622 (about 4.01 V taken as half the cell into 3.3 V); 615 and up is 100 %, so a full
 * battery shows full for a while. Empty stays where it was (527, about 3.40 V by that sum), not yet measured on a nearly
 * flat FM-1 (the ABOUT page's last line shows the raw number, for that). A reading far outside a cell's range (under 434
 * or over 728, about 2.8 / 4.7 V) counts as no battery, so a wrong guess shows nothing rather than a false alarm.
 * Low: 15 % and under, until it is over 20. */
#define BATT_FULL 615
#define BATT_EMPTY 527
static uint8_t batt_low;
static int32_t batt_pct(void)
{
    int32_t p;
    if (batt_raw < 434 || batt_raw > 728) return -1;
    p = iclamp((batt_raw - BATT_EMPTY) * 100 / (BATT_FULL - BATT_EMPTY), 0, 100);
    if (p <= 15) batt_low = 1; else if (p > 20) batt_low = 0;
    return p;
}
/* a battery, its right edge at x: an outline, its nub, a bar for the level; the number beside it if asked for */
static void batt_draw(int32_t x, int32_t y, int32_t pct, int num, col_t ok, col_t low)
{
    col_t c = batt_low ? low : ok;
    gbox(x - 17, y, 15, 8, c); grect(x - 2, y + 2, 2, 4, c);
    if (pct > 0) grect(x - 15, y + 2, imax(1, 11 * pct / 100), 4, c);
    if (num) {
        char b[6]; int32_t n = 0;
        if (pct >= 100) b[n++] = '1';
        if (pct >= 10) b[n++] = (char)('0' + pct / 10 % 10);
        b[n++] = (char)('0' + pct % 10); b[n++] = '%'; b[n] = 0;
        gtextr(x - 20, y + 1, b, c, 1);
    }
}

/* the lights: set what should be lit each frame; only changes reach the panel */
static uint32_t led_key_want, led_key_dim_want, led_btn_want, led_key_now, led_key_dim_now, led_btn_now;
static uint8_t led_play_breathe, led_play_now = 255;   /* PLAY: its green light, breathing when it is wanted */
static uint32_t led_breathe_want, led_breathe_now;      /* buttons that breathe (bit = BTN_...): "press me" */
static void ac_leds_begin(void) { led_key_want = led_key_dim_want = led_btn_want = 0; led_play_breathe = 0; led_breathe_want = 0; }
static void ac_leds_end(void)
{
    uint32_t k;
    for (k = 0; k < AC_NKEY; k++) {
        if ((led_key_want ^ led_key_now) >> k & 1u) fm1_led_key(KEY_LED(k), (int)(led_key_want >> k & 1u));
        if ((led_key_dim_want ^ led_key_dim_now) >> k & 1u) fm1_led_key_glow(KEY_LED(k), (int)(led_key_dim_want >> k & 1u));
    }
    {   /* PLAY shows green, never white: lit when asked for, a slow breath when it waits to be pressed */
        uint8_t m = (led_btn_want >> BTN_PLAY & 1u) ? 1u : led_play_breathe ? 2u : 0u;
        if (m != led_play_now) { fm1_play_led(m); led_play_now = m; }
        led_btn_want &= ~(1u << BTN_PLAY);
    }
    led_breathe_want &= ~led_btn_want & ~(1u << BTN_PLAY);       /* (lit outranks breathing; PLAY has its own) */
    for (k = 0; k < 14u; k++) {
        if ((led_btn_want ^ led_btn_now) >> k & 1u) fm1_led_key(k, (int)(led_btn_want >> k & 1u));
        if ((led_breathe_want ^ led_breathe_now) >> k & 1u) fm1_led_key_breathe(k, (int)(led_breathe_want >> k & 1u));
    }
    led_breathe_now = led_breathe_want;
    led_key_now = led_key_want; led_key_dim_now = led_key_dim_want; led_btn_now = led_btn_want;
}
