/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin in the firmware (docs/WINTER.md): wn_draw.h's things bound to the game's own drawing, and the three
 * the whole game shares, drawn in winter: the sky's snow, Santa's hat on the Hat, Rock and the mushrooms frozen.
 * Included by ac_art.h, and only when AC_WINTER is 1. Everything here is asked for only while WN is true. */

#define WN_FN(n) wn_##n
#define WN_CTX
#define WN_C
#define WG_MAX(p, q) imax(p, q)
#define WG_COL col_t
#define WG_HEX(h) HEXC(h)
#define WG_RECT(x, y, w, h, c) grect(x, y, w, h, c)
#define WG_LINE(x0, y0, x1, y1, c) gline(x0, y0, x1, y1, c)
#define WG_DISC(x, y, r, c) gdisc(x, y, r, c)
#define WG_CIRC(x, y, r, c) gcirc(x, y, r, c)
#define WG_PX(x, y, c) gp(x, y, c)
#define WG_HL(x0, x1, y, c) ghl(x0, x1, y, c)
#define WG_POLY(xy, n, c) gpoly(xy, n, c)
#define WG_SIN(a) isin(a)
#define WG_HASH(x) ihash(x)
#include "wn_draw.h"

/* the sky's snow: far flakes, small and slow, over the whole picture; drawn with the sky, behind everything.
 * wn_snow_near: the near ones, larger and faster, for a scene to draw last over its land. The stage's flakes are the
 * same at any margin (docs/WIDE.md rule 1); each side has its own, laid out over the widest margin, so a narrower one
 * only shows fewer of them. sd: the scene's own number, so two scenes do not snow alike */
static void wn_snow_box(uint32_t sd, int32_t n, int32_t v, int32_t big, col_t c)
{
    wn_snow(fm1_ms, sd, n, 0, AC_W, 0, AC_H, v, big, c);
#if AC_MX
    wn_snow(fm1_ms, sd + 400u, n * AC_MX / AC_W + 1, -AC_MX, 0, 0, AC_H, v, big, c);
    wn_snow(fm1_ms, sd + 800u, n * AC_MX / AC_W + 1, AC_W, AC_W + AC_MX, 0, AC_H, v, big, c);
#endif
}
static void wn_snow_far(void)
{
    uint32_t a0 = ga;
    ga = a0 * 150u >> 8; wn_snow_box(4100u, 26, 11, 0, WNC_ICE);
    ga = a0 * 215u >> 8; wn_snow_box(5200u, 16, 19, 1, WNC_SNOW);
    ga = a0;
}
static void wn_snow_near(void) { wn_snow_box(6300u, 9, 34, 2, WNC_SNOW); }

/* a mushroom, frozen: snow lying on its cap, icicles under the cap's edge, a glint. Over mush_draw's own (the same
 * place and size) */
static void wn_mush(int32_t x, int32_t y, int32_t s)
{
#define MS(v) (((v) * s) / 256)
    if (s < 96) { ghl(x - MS(11), x + MS(11) + 1, y + MS(-28), WNC_SNOW); if (s >= 60) ghl(x - MS(13), x + MS(13) + 1, y + MS(-28) + 1, WNC_SNOW); return; }
    gellf(x, y + MS(-22), imax(2, MS(12)), imax(2, MS(6)), WNC_SNOW, 1);
    grect(x + MS(-13), y + MS(-15), imax(1, MS(2)), imax(2, MS(5)), WNC_ICE);
    grect(x + MS(-5), y + MS(-15), imax(1, MS(2)), imax(2, MS(3)), WNC_ICE);
    grect(x + MS(7), y + MS(-15), imax(1, MS(2)), imax(2, MS(6)), WNC_ICE);
    grect(x + MS(13), y + MS(-15), imax(1, MS(1)), imax(2, MS(3)), WNC_ICE);
    wn_twinkle(x + MS(-8), y + MS(-25), fm1_ms, (uint32_t)(x * 31 + y), WNC_SNOW);
#undef MS
}

/* Rock, frozen: two strokes of ice shine on him, and, when he is large enough to see them, three snowflakes that
 * hang about him and glint. Over rock_draw's stone and under what he wears and his eyes */
static void wn_rock(int32_t x, int32_t y, int32_t z, int32_t a)
{
    int32_t s = isin(a), c = icos(a), i;
    uint32_t a0 = ga;
#define RX(px, py) (x + ((((px) * c - (py) * s) >> 6) * z >> 16))
#define RY(px, py) (y + ((((px) * s + (py) * c) >> 6) * z >> 16))
    if (z >= 150) {
        ga = a0 * 150u >> 8;
        gline(RX(-6, -1), RY(-6, -1), RX(-3, -5), RY(-3, -5), WNC_ICE);
        if (z >= 240) gline(RX(-4, 1), RY(-4, 1), RX(0, -5), RY(0, -5), WNC_ICE);
        ga = a0;
    }
#undef RX
#undef RY
    if (z < 220) return;
    for (i = 0; i < 3; i++) {                    /* (each on its own slow way round him, further out than his rim) */
        uint32_t hh = ihash((uint32_t)i * 37u + 5u);
        int32_t an = (int32_t)(fm1_ms * (5u + (uint32_t)i * 2u)) + (int32_t)hh, rr = (13 + i * 2) * z / 256;
        int32_t fx = x + ((rr * icos(an)) >> 14), fy = y - (3 * z >> 8) + ((rr * isin(an) * 3 / 4) >> 14);
        if ((fm1_ms / 300u + hh) % 4u == 0u) continue;
        ga = a0 * (uint32_t)(120 + ipulse(fm1_ms + hh, 1300u) * 136 / 256) >> 8;
        wn_flake(fx, fy, z >= 500 ? 3 : z >= 300 ? 2 : 1, WNC_SNOW);
    }
    ga = a0;
}
