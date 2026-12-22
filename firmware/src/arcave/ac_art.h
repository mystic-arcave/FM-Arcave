/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's two looks and the things drawn everywhere: the sky, a mushroom, the rock, the Hat. */

typedef struct {
    col_t bg, ground, rim, bands[5], far1, far2, far_stem, rock, rock_rim, eye, pupil, moss, text, caps[5], stem,
          mount, mrim, pad, mute, hat, hat_eye, hat_pupil, hat_rim, panel;
    uint8_t fill, dark;
} look_t;
#if AC_WINTER
#define AC_NLOOK 4
#else
#define AC_NLOOK 2
#endif
static const look_t LOOKS[AC_NLOOK] = {
#if AC_WINTER
    {   /* Frost Opal (Black Opal in winter): lit lines on black, snow white and ice blue, the five colours a string of
           fairy lights (red, green, ice, gold, pink); the Hat's line Santa's red */
        HEXC(0x000000), HEXC(0x000000), HEXC(0xe6f4ff),
        {HEXC(0x8fd0f5), HEXC(0x5a9ae8), HEXC(0x3868c0), HEXC(0xe04858), HEXC(0x40b870)},
        HEXC(0x0f2a44), HEXC(0x1a2f6a), HEXC(0x46586a), HEXC(0x0a1420), HEXC(0xbfe8ff), HEXC(0xbfe8ff), HEXC(0x000000),
        HEXC(0xf4f8ff), HEXC(0xffffff),
        {HEXC(0xff4654), HEXC(0x38d47c), HEXC(0x6cc8ff), HEXC(0xffc848), HEXC(0xff7ac0)},
        HEXC(0xdfeaf2), HEXC(0x000000), HEXC(0x5a9ae8), HEXC(0xffffff), HEXC(0x8e9cae),
        HEXC(0x000000), HEXC(0x0a1420), HEXC(0x6cc8ff), HEXC(0xff4654), HEXC(0x0a1220), 0, 1,
    },
    {   /* Snow Glass (Slow Glass in winter): filled shapes, snow on the ground under a cold blue dusk, the Hat red */
        HEXC(0x081428), HEXC(0x081428), HEXC(0xf4f8ff),
        {HEXC(0x7fa8dc), HEXC(0x5a84c4), HEXC(0x3f66a8), HEXC(0x2a4a88), HEXC(0x1a3468)},
        HEXC(0x4a70b4), HEXC(0x2c4c8c), HEXC(0xa8c0e0), HEXC(0xbfe0f8), 0, HEXC(0x081428), HEXC(0xf4f8ff),
        HEXC(0xffffff), HEXC(0xf4f8ff),
        {HEXC(0xe8404c), HEXC(0x2fb86a), HEXC(0xf6c048), HEXC(0x8ad0ff), HEXC(0xf08ab0)},
        HEXC(0xf4f8ff), HEXC(0x061024), HEXC(0xe8404c), HEXC(0xf6c048), HEXC(0x9ab0d0),
        HEXC(0xe8404c), HEXC(0x081428), HEXC(0xf6c048), 0, HEXC(0x10204a), 1, 0,
    },
#endif
    {   /* Black Opal: dark, lit lines on black */
        HEXC(0x000000), HEXC(0x000000), HEXC(0x7fe6d2),
        {HEXC(0x18969f), HEXC(0x5668e6), HEXC(0x963ede), HEXC(0xe248c8), HEXC(0x7fe6d2)},
        HEXC(0x0f3138), HEXC(0x23296a), HEXC(0x3a4650), HEXC(0x0c1216), HEXC(0x7fe6d2), HEXC(0x7fe6d2), HEXC(0x000000),
        HEXC(0x18969f), HEXC(0xffffff),
        {HEXC(0xe248c8), HEXC(0x963ede), HEXC(0x18c0c8), HEXC(0x7fe6d2), HEXC(0x5668e6)},
        HEXC(0xb9c6cc), HEXC(0x000000), HEXC(0x963ede), HEXC(0xffffff), HEXC(0x8e99a6),
        HEXC(0x000000), HEXC(0x7fe6d2), HEXC(0x000000), HEXC(0x7fe6d2), HEXC(0x0b1418), 0, 1,
    },
    {   /* Slow Glass: light, filled shapes under a dusk sky */
        HEXC(0x0a0920), HEXC(0x0a0920), HEXC(0xe9e2d0),
        {HEXC(0x6a4cc8), HEXC(0x4a30a8), HEXC(0x34209a), HEXC(0x241a6e), HEXC(0x1a1650)},
        HEXC(0x3a2a9c), HEXC(0x231a72), HEXC(0x8a7ad0), HEXC(0xe9e2d0), 0, HEXC(0x0a0920), HEXC(0xe9e2d0),
        HEXC(0xf2b45a), HEXC(0xe9e2d0),
        {HEXC(0xf2b45a), HEXC(0xe9e2d0), HEXC(0xf08a6a), HEXC(0xc8a0f0), HEXC(0xf2b45a)},
        HEXC(0xe9e2d0), HEXC(0x06061a), HEXC(0xf2b45a), HEXC(0xf2b45a), HEXC(0x9a94c8),
        HEXC(0xe9e2d0), HEXC(0x0a0920), HEXC(0xf2b45a), 0, HEXC(0x14123c), 1, 0,
    },
};
static const look_t *th = &LOOKS[0];
/* (2026-12-15, Ben: an instrument of the music room that is not heard "should be shown in black and white") a colour's
   grey, as bright; and the look all in greys (bw_on, into g, while something is drawn; bw_off after it) */
static col_t grey565(col_t c)
{
    uint32_t r = c >> 11 & 31u, g = c >> 5 & 63u, b = c & 31u, l = (r * 2u * 77u + g * 150u + b * 2u * 29u) >> 8;
    return (col_t)(l >> 1 << 11 | l << 5 | l >> 1);
}
static const look_t *bw_was;                     /* (the look in colour, while it is off) */
static void bw_on(look_t *g)
{
    col_t *c = (col_t *)(void *)g;
    uint32_t i;
    if (bw_was) return;
    *g = *th;
    for (i = 0; i < (uint32_t)(__builtin_offsetof(look_t, fill) / sizeof(col_t)); i++) c[i] = grey565(c[i]);
    bw_was = th; th = g;
}
static void bw_off(void) { if (bw_was) { th = bw_was; bw_was = 0; } }
static col_t bw_c(col_t c) { return bw_was ? grey565(c) : c; }   /* (a colour that is not the look's) */
static uint8_t look_i;

/* sin(time * rate + phase): rate in tenths of a radian a second, phase in angle units -> Q14 */
static int32_t tsin(uint32_t ms, uint32_t rate10, int32_t phase)
{
    return isin((int32_t)(((uint64_t)ms * (rate10 * 1068u)) >> 10) + phase);
}

#if AC_WINTER
#include "ac_winter.h"
#endif

#if AC_WINTER
#define SKY_STAR (WN ? HEXC(0x9fd8ff) : HEXC(0x7fe6d2))   /* (a star in three of the sky: ice blue in winter) */
#else
#define SKY_STAR HEXC(0x7fe6d2)
#endif
static void sky_draw(void)
{
    static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
#if AC_WINTER
    static const col_t GLASS0[8] = {AC_RGB(10, 12, 52), AC_RGB(20, 18, 92), AC_RGB(44, 28, 140), AC_RGB(82, 48, 172),
                                   AC_RGB(132, 72, 186), AC_RGB(190, 100, 172), AC_RGB(232, 140, 136), AC_RGB(242, 180, 90)};
    /* (Snow Glass) a cold dusk: deep blue overhead, paler down to a faint peach where the sun went */
    static const col_t GLASSW[8] = {AC_RGB(8, 20, 52), AC_RGB(14, 34, 84), AC_RGB(24, 54, 120), AC_RGB(42, 82, 156),
                                    AC_RGB(72, 118, 188), AC_RGB(120, 160, 214), AC_RGB(176, 200, 232), AC_RGB(236, 216, 208)};
    const col_t *GLASS = WN ? GLASSW : GLASS0;
#else
    static const col_t GLASS[8] = {AC_RGB(10, 12, 52), AC_RGB(20, 18, 92), AC_RGB(44, 28, 140), AC_RGB(82, 48, 172),
                                   AC_RGB(132, 72, 186), AC_RGB(190, 100, 172), AC_RGB(232, 140, 136), AC_RGB(242, 180, 90)};
#endif
    uint32_t i, x, y;
    if (th->dark) {
        gclear(0);
        for (i = 0; i < 46u; i++) {
            uint32_t h = ihash(i + 7u);
            *FBP(ihash(i) * 240u >> 16, ihash(i + 90u) * 150u >> 16) =
                h > 45875u ? SKY_STAR : h > 19660u ? HEXC(0x8a94a0) : 0xFFFFu;
        }
#if AC_MX
        for (i = 0; i < 62u; i++) {              /* (the wide picture) as many again in each side, as thick: where they are
                                                    does not hang on the margin, which only shows more or less of them */
            uint32_t h = ihash(i + 3007u);
            int32_t sx = (int32_t)(ihash(i + 3000u) * (uint32_t)AC_MX >> 16), sy = (int32_t)(ihash(i + 3090u) * 150u >> 16);
            sx = (i & 1u) ? AC_W + sx : -1 - sx;
            if (sx >= vx0() && sx < vx1()) *FBP(sx, sy) = h > 45875u ? SKY_STAR : h > 19660u ? HEXC(0x8a94a0) : 0xFFFFu;
        }
#endif
#if AC_WINTER
        if (WN) wn_snow_far();
#endif
        return;
    }
    for (y = 0; y < AC_H; y++) {
        uint32_t f = AC_SKYF[y], k = f >> 8, fr = f & 255u;
        col_t *p = FBP(0, y);
        for (x = 0; x < AC_W; x++) p[x] = GLASS[k + (fr > BAYER[(y & 3u) * 4u + (x & 3u)] * 16u + 8u ? 1u : 0u)];
#if AC_MX
        {   /* (the wide picture) the sides in the same glass: the dither's columns go on as they would (x & 3) */
            int32_t sx;
            for (sx = vx0(); sx < 0; sx++) p[sx] = GLASS[k + (fr > BAYER[(y & 3u) * 4u + ((uint32_t)sx & 3u)] * 16u + 8u ? 1u : 0u)];
            for (sx = AC_W; sx < vx1(); sx++) p[sx] = GLASS[k + (fr > BAYER[(y & 3u) * 4u + ((uint32_t)sx & 3u)] * 16u + 8u ? 1u : 0u)];
        }
#endif
    }
#if AC_WINTER
    if (WN) wn_snow_far();
#else
#endif
}

/* a mushroom standing at (x, y), s = size Q8 (256: a 34 px cap), glow 0..256 */
static void mush_draw(int32_t x, int32_t y, int32_t s, col_t cap, col_t stem, int32_t glow)
{
    uint32_t a0 = ga;
#define MS(v) (((v) * s) / 256)
    if (glow > 0 && a0 >= 8u) {
        ga = (a0 * (uint32_t)(26 + (26 * glow >> 8))) >> 8; gdisc(x, y + MS(-16), MS(30), cap);
        ga = (a0 * (uint32_t)(41 + (31 * glow >> 8))) >> 8; gdisc(x, y + MS(-16), MS(21), cap);
        ga = a0;
    }
    grect(x + MS(-3), y + MS(-16), imax(1, MS(6)), imax(1, MS(17)), stem);
    gellf(x, y + MS(-15), imax(1, MS(17)), imax(1, MS(13)), cap, 1);
    if (s >= 96) {
        grect(x + MS(-9), y + MS(-21), imax(1, MS(3)), imax(1, MS(3)), stem);
        grect(x + MS(3), y + MS(-24), imax(1, MS(3)), imax(1, MS(3)), stem);
        grect(x + MS(8), y + MS(-19), imax(1, MS(2)), imax(1, MS(2)), stem);
    }
#undef MS
#if AC_WINTER
    if (WN) wn_mush(x, y, s);
#endif
}

/* the rock: lumpy, flat-bottomed when upright */
static const int8_t ROCK_P[9][2] = {{-8, 5}, {-9, -1}, {-6, -6}, {-1, -8}, {5, -7}, {9, -2}, {8, 5}, {3, 7}, {-4, 7}};
#define ROCK_RM Q8(7.6)
static int32_t rock_rad(int32_t a)               /* how far the rock reaches down when turned by a -> Q8 */
{
    int32_t s = isin(a), c = icos(a), m = 0, i;
    for (i = 0; i < 9; i++) {
        int32_t v = (ROCK_P[i][0] * s + ROCK_P[i][1] * c) >> 6;
        if (v > m) m = v;
    }
    return m;
}
/* Rock's eyes alone, at screen (x, y), zoom z (Q8), turned by a; eyes 0..256 (how open) */
static void rock_eyes(int32_t x, int32_t y, int32_t z, int32_t a, int32_t eyes, col_t eye, col_t pupil)
{
    int32_t s = isin(a), c = icos(a), e;
    if (eyes < 15) return;
    for (e = -1; e <= 1; e += 2) {
        int32_t ex = x + ((((e * 34 * c + 10 * s) / 10) >> 6) * z >> 16), ey = y + ((((e * 34 * s - 10 * c) / 10) >> 6) * z >> 16);
        gellf(ex, ey, imax(1, (23 * z) / 2560), imax(1, (imax(40, 200 * eyes / 256) * z) / 25600), eye, 0);
        if (eyes > 102 && z >= 200)
            gellf(ex + (4 * z) / 2560, ey, imax(1, (8 * z) / 2560), imax(1, (130 * eyes / 256 * z) / 25600), pupil, 0);
    }
}
/* at screen (x, y), zoom z (Q8), turned by a; eyes 0..256 (how open) */
static void rock_draw(int32_t x, int32_t y, int32_t z, int32_t a, int32_t eyes, col_t body, col_t rim, int has_rim,
                      col_t moss, col_t eye, col_t pupil)
{
    static const int8_t MOSS[4][3] = {{-50, -70, 26}, {-10, -86, 30}, {30, -80, 26}, {60, -64, 20}};   /* tenths */
    int32_t s = isin(a), c = icos(a), xy[18], i;
#define RX(px, py) (x + ((((px) * c - (py) * s) >> 6) * z >> 16))
#define RY(px, py) (y + ((((px) * s + (py) * c) >> 6) * z >> 16))
    for (i = 0; i < 4; i++)
        gdisc(x + ((((MOSS[i][0] * c - MOSS[i][1] * s) / 10) >> 6) * z >> 16), y + ((((MOSS[i][0] * s + MOSS[i][1] * c) / 10) >> 6) * z >> 16),
              imax(1, (MOSS[i][2] * z) / 2560), moss);
    for (i = 0; i < 9; i++) { xy[2 * i] = RX(ROCK_P[i][0], ROCK_P[i][1]); xy[2 * i + 1] = RY(ROCK_P[i][0], ROCK_P[i][1]); }
    gpoly(xy, 9, body);
    if (has_rim) gpolyline(xy, 9, 1, rim);
#if AC_WINTER
    if (WN) wn_rock(x, y, z, a);
#endif
    rock_eyes(x, y, z, a, eyes, eye, pupil);
#undef RX
#undef RY
}

/* the Hat: a wizard's hat with one eye, and no body under it */
static int16_t HAT_XY[25][2], HAT_CURL[25][2];   /* the crown, corner to corner over the top; the curl */
static int32_t hat_n;
static void hat_init(void)
{
    static const int16_t Q[4][6] = {{-52, 2, -34, -9, -20, -8}, {-20, -8, -10, -42, 6, -66}, {6, -66, 18, -40, 22, -8}, {22, -8, 38, -9, 52, 2}};
    int32_t i, k;
    hat_n = 0;
    for (i = 0; i < 4; i++)
        for (k = 0; k < 6; k++) {                /* a curve as six short lines */
            int32_t t = k * 256 / 6, u = 256 - t;
            HAT_XY[hat_n][0] = (int16_t)((u * u * Q[i][0] + 2 * u * t * Q[i][2] + t * t * Q[i][4]) >> 16);
            HAT_XY[hat_n][1] = (int16_t)((u * u * Q[i][1] + 2 * u * t * Q[i][3] + t * t * Q[i][5]) >> 16);
            hat_n++;
        }
    HAT_XY[hat_n][0] = 52; HAT_XY[hat_n][1] = 2; hat_n++;
    for (k = 0; k <= 24; k++) {                  /* the curl at the tip */
        int32_t a = 32768 + k * 57344 / 24, rr = 11 * 24 - k * 8;
        HAT_CURL[k][0] = (int16_t)(17 + ((rr * icos(a)) >> 14) / 24);
        HAT_CURL[k][1] = (int16_t)(-64 + ((rr * isin(a)) >> 14) / 24);
    }
}
/* the Hat's brim, moving (brand kit, wave D; Ben 2026-12-01): its lower edge, from the right corner to the left, as
 * one even curve that sags a little under the middle, a point every 3 units, the same left and right. A wave rises and
 * falls along it, running out from the middle to both corners (3 units high, one wave every 4 s, 40 units long), and
 * fading to nothing at the corners, which stay still. Now and then a sharp point pokes down on one side: the time is
 * cut in slots of 2.6 s, about every other slot has one, its place and side picked from the slot's number, and it goes
 * down and back in over the first 1.6 s of the slot. Everything comes from fm1_ms, so every Hat on the screen, at any
 * size, moves alike. Writes the points to xy (x, y pairs), returns how many (33). */
#define HAT_BRIM_N 33
static int32_t hat_brim(int32_t *xy, int32_t x, int32_t y, int32_t s)
{
    uint32_t ms = fm1_ms, slot = ms / 2600u, h = slot * 2654435761u, ph = ms % 2600u;
    int32_t ph0 = (int32_t)((ms % 4000u) * 65536u / 4000u), j, m = 0, xk = 0, env = 0;
    if (((h >> 13) & 1u) && ph < 1600u) {
        xk = (13 + 3 * (int32_t)((h >> 17) % 10u)) * (((h >> 23) & 1u) ? 1 : -1);   /* on the grid of the points */
        env = (256 - (icos((int32_t)(ph * 65536u / 1600u)) >> 6)) / 2;         /* 0, up to 256, back to 0: soft */
    }
    for (j = 49; j >= -49; j -= 3) {
        int32_t ax = iabs(j), tp = 2704 - ax * ax;                  /* 2704 = 52 * 52: 0 at the corners */
        int32_t py = 2 * 16 + 9 * 16 * tp / 2704;                   /* in sixteenths of a unit */
        int32_t dy = ((3 * 16 * tp / 2704) * isin(ax * 65536 / 40 - ph0)) >> 14;
        int32_t d = 7 - iabs(j - xk);
        if (env && d > 0) dy += 5 * 16 * d / 7 * env / 256;         /* the sharp point: straight sides, one corner */
        xy[2 * m] = x + (j * s) / 256; xy[2 * m + 1] = y + (((py + dy) * s) / 256 + 8) / 16; m++;
    }
    return m;
}
/* (HATS ON, ac_idle.h) the Hat leans: x moves by y's height over him * hat_lean / 256 (0: upright, everywhere else) */
static int16_t hat_lean;
#define HAT_LX(px, py) ((px) - (((py) - y) * hat_lean >> 8))
#if AC_WINTER
/* (the winter skin) the Hat as Santa's hat: the same crown and the same moving brim, so he sits and looks where he always
 * did; the brim is the white fur, the crown red, and in place of the curl the tip has fallen over to the right with a
 * white bobble on its end. col fills the crown (red in the filled look, the dark of the lit-line look), rim is its line */
static void wn_hat_draw(int32_t x, int32_t y, int32_t s, col_t col, col_t eye, col_t pupil, int32_t open, int32_t glance,
                        int has_rim, col_t rim, int32_t draw)
{
    static const int8_t FLOP[6][2] = {{6, -66}, {15, -69}, {24, -65}, {31, -56}, {35, -46}, {37, -38}};
    static const int8_t FLOP2[5][2] = {{13, -48}, {19, -56}, {24, -53}, {28, -45}, {30, -38}};
    int32_t xy[2 * GPOLY_MAX], fur[2 * GPOLY_MAX], i, n, hn = hat_n, fn = 0;
    uint32_t a0 = ga;
    col_t furc = th->dark ? WNC_SNOW : rim;
#define HS(v) (((v) * s) / 256)
    int32_t bx = x + HS(36), by = y + HS(-31), br = imax(2, HS(8));
    for (i = 0; i < hat_n; i++) { xy[2 * i] = x + HS(HAT_XY[i][0]); xy[2 * i + 1] = y + HS(HAT_XY[i][1]); }
    hn += hat_brim(xy + 2 * hat_n, x, y, s);
    for (i = 0; i < hn; i++)                     /* the fur: the brim's two wings, straight across under the crown, its lower edge */
        if (i <= 6 || i >= 18) { fur[2 * fn] = xy[2 * i]; fur[2 * fn + 1] = xy[2 * i + 1]; fn++; }
    if (!has_rim) ga = (a0 * (uint32_t)draw) >> 8;
    if (has_rim != 2) {
        gpoly(xy, hn, col);
        for (i = 0; i < 16; i++) {               /* the tip fallen over: a tube from the crown's point to the bobble */
            int32_t k = i / 3, f = i % 3, k2 = imin(k + 1, 5);
            gdisc(x + HS(FLOP[k][0] * (3 - f) + FLOP[k2][0] * f) / 3, y + HS((FLOP[k][1] + 5) * (3 - f) + (FLOP[k2][1] + 5) * f) / 3, imax(1, HS(5)), col);
        }
        if (has_rim) ga = (a0 * (uint32_t)draw) >> 8;   /* (a hat whose line draws itself: its fur comes in with the line) */
        gpoly(fur, fn, WNC_SNOW); gdisc(bx, by, br, WNC_SNOW);
        if (has_rim) ga = a0;
    }
    if (!has_rim) ga = a0;
    else {
        n = (hn + 1) * draw / 256;               /* the line draws itself: the crown in its colour, the fur white */
        for (i = 0; i < n && i < hn; i++) {
            int32_t j = (i + 1) % hn;
            gline(xy[2 * i], xy[2 * i + 1], xy[2 * j], xy[2 * j + 1], i >= 6 && i < 18 ? rim : furc);
        }
        if (draw >= 128) gline(xy[12], xy[13], xy[36], xy[37], furc);   /* (the fur's upper edge, across the crown's foot) */
        n = 5 * draw / 256;
        for (i = 0; i < n; i++) {
            gline(x + HS(FLOP[i][0]), y + HS(FLOP[i][1]), x + HS(FLOP[i + 1][0]), y + HS(FLOP[i + 1][1]), rim);
            if (i < 4) gline(x + HS(FLOP2[i][0]), y + HS(FLOP2[i][1]), x + HS(FLOP2[i + 1][0]), y + HS(FLOP2[i + 1][1]), rim);
        }
        if (draw >= 230) {
            gcirc(bx, by, br, furc);
        }
    }
    if (open > 0) {                              /* an almond eye, as ever */
        int32_t k, up = 13 * open / 256, dn = 10 * open / 256;
        for (k = -15; k <= 15; k++) {
            int32_t f = 225 - k * k, y0 = -3 - up * f / 450, y1 = -3 + dn * f / 450, yy;
            for (yy = HS(y0 * 4) / 4; yy <= HS(y1 * 4) / 4; yy++) ghl(x + HS(k), x + HS(k + 1) + (s > 256), y + yy, eye);
        }
        if (open > 90) gellf(x + HS(glance * 6 / 256), y + HS(-4), imax(1, HS(9) / 2), imax(1, HS(6 * open / 256)), pupil, 0);
    }
#undef HS
}
#endif
/* s: size Q8; open, draw: 0..256; glance: -256..256; has_rim: drawn as a line (Black Opal) */
static void hat_draw(int32_t x, int32_t y, int32_t s, col_t col, col_t eye, col_t pupil, int32_t open, int32_t glance,
                     int has_rim, col_t rim, int32_t draw)
{
    int32_t xy[2 * GPOLY_MAX], i, n, hn = hat_n;
    uint32_t a0 = ga;
#if AC_WINTER
    if (WN) { wn_hat_draw(x, y, s, col, eye, pupil, open, glance, has_rim, rim, draw); return; }
#endif
#define HS(v) (((v) * s) / 256)
    for (i = 0; i < hat_n; i++) { xy[2 * i] = x + HS(HAT_XY[i][0]); xy[2 * i + 1] = y + HS(HAT_XY[i][1]); }
    hn += hat_brim(xy + 2 * hat_n, x, y, s);
    if (hat_lean) for (i = 0; i < hn; i++) xy[2 * i] = HAT_LX(xy[2 * i], xy[2 * i + 1]);
    if (!has_rim) ga = (a0 * (uint32_t)draw) >> 8;
    if (has_rim != 2) gpoly(xy, hn, col);
    if (!has_rim) {
        for (i = 0; i <= 24; i++) gdisc(HAT_LX(x + HS(HAT_CURL[i][0]), y + HS(HAT_CURL[i][1])), y + HS(HAT_CURL[i][1]), imax(1, HS(3)), col);
        ga = a0;
    } else {
        n = (hn + 1) * draw / 256;            /* the line draws itself */
        for (i = 0; i < n && i < hn; i++) {
            int32_t j = (i + 1) % hn;
            gline(xy[2 * i], xy[2 * i + 1], xy[2 * j], xy[2 * j + 1], rim);
        }
        n = 24 * draw / 256;
        for (i = 0; i < n; i++)
            gline(HAT_LX(x + HS(HAT_CURL[i][0]), y + HS(HAT_CURL[i][1])), y + HS(HAT_CURL[i][1]), HAT_LX(x + HS(HAT_CURL[i + 1][0]), y + HS(HAT_CURL[i + 1][1])), y + HS(HAT_CURL[i + 1][1]), rim);
    }
    if (open > 0) {                              /* an almond eye */
        int32_t k, up = 13 * open / 256, dn = 10 * open / 256, ex = x;
        x = HAT_LX(x, y - HS(4));                /* (leaning: the eye goes with the crown) */
        for (k = -15; k <= 15; k++) {
            int32_t f = 225 - k * k, y0 = -3 - up * f / 450, y1 = -3 + dn * f / 450, yy;
            for (yy = HS(y0 * 4) / 4; yy <= HS(y1 * 4) / 4; yy++) ghl(x + HS(k), x + HS(k + 1) + (s > 256), y + yy, eye);
        }
        if (open > 90) gellf(x + HS(glance * 6 / 256), y + HS(-4), imax(1, HS(9) / 2), imax(1, HS(6 * open / 256)), pupil, 0);
        x = ex;
    }
#undef HS
}
#undef HAT_LX
