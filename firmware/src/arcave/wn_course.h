/* SPDX-License-Identifier: GPL-3.0-only */
/* The intro in winter (docs/WINTER.md): the title's snow-capped name, holly and lights; the course's land under snow,
 * the far hills' snowy tops, things of Christmas standing where nothing is played, the cave's mouth dressed; the
 * controls lesson's ground. Included by ac_intro.h (after far_layer), only when AC_WINTER is 1; every function is
 * called only while WN is true. Only draws: nothing here is kept or read by the game, and ga and the clip are left as
 * they were found. */

static int32_t far_f1(int32_t u);                /* (ac_intro.h's far hills, after this) */
static int32_t far_f2(int32_t u);

/* ---------------------------------------------------------------- the title */
/* snow lying on a letter of the name at (x, y), scale sc: on each column's top, a cap a pixel wider than the letter's
 * flat tops, its underside in shade so it reads apart from the white letter */
static void wnc_letter_cap(int32_t x, int32_t y, char ch, int32_t sc)
{
    uint32_t g = fnt_glyph((uint32_t)(uint8_t)ch);
    int32_t b, r, top[8], rmin = 8, w = FNT_W[g];
    for (b = 0; b < w && b < 8; b++) {
        for (r = 0; r < 8 && !((FNT_ROW[g][r] << b) & 0x80u); r++) ;
        top[b] = r; rmin = imin(rmin, r);
    }
    for (b = 0; b < w && b < 8; b++) {
        int32_t py, l, rr;
        if (top[b] > rmin + 1) continue;         /* (snow lies on the tops, not down a letter's side) */
        py = y + (top[b] - 2) * sc;
        l = (b == 0 || top[b - 1] > rmin + 1) ? 1 : 0; rr = (b == w - 1 || top[b + 1] > rmin + 1) ? 1 : 0;
        grect(x + b * sc - l, py - 1, sc + l + rr, 1, WNC_SHADE);
        grect(x + b * sc - l, py - 2, sc + l + rr, 1, WNC_SNOW);
        grect(x + b * sc, py - 3, sc, 1, WNC_SNOW);
        if (!l && !rr && ((b + ch) & 1)) gp(x + b * sc + 1, py - 4, WNC_SNOW);   /* (a soft mound here and there) */
    }
}
/* round the name: two strings of lights in the top corners, holly either side of the name; a: how far in (0..256) */
static void wnc_title(int32_t x0, int32_t w, int32_t y, int32_t a, uint32_t tm)
{
    uint32_t a0 = ga;
    if (a <= 0) return;
    galpha(a);
    wn_lights(-3, 1, 84, 2, 20, 7, tm, 3u);
    wn_lights(156, 2, 243, 1, 20, 7, tm, 1u);
    wn_holly(x0 - 13, y + 7);
    wn_holly(x0 + w + 10, y + 7);
    ga = a0;
}

/* ---------------------------------------------------------------- the land */
/* the snow on the ground, column by column (gyc[sx]: the ground's row at sx, for vx0 .. vx1 - 1). Snow Glass: a layer
 * of white, deeper and shallower as it lies, blue shade under it. Frost Opal: under the lit rim a glow of ice going
 * down into the dark. Glints along it, each in its own place of the land */
static void wnc_ground(const int16_t *gyc, int32_t camx, int32_t z, uint32_t tm)
{
    int32_t sx;
    uint32_t a0 = ga;
    for (sx = vx0(); sx < vx1(); sx++) {
        int32_t y = gyc[sx], wx = (camx + (sx << 16) / z) >> 8, d;
        if (y >= AC_H || y < -40) continue;
        if (th->fill) {
            d = imax(1, ((5 * 16384 + isin(wx * 640) * 2 + isin(wx * 1730 + 9000)) >> 14) * z >> 8);
            ga = a0; grect(sx, y + 1, 1, d, WNC_SNOW);
            grect(sx, y + 1 + d, 1, imax(1, z >> 7), WNC_SHADE);
            if ((sx ^ y) & 1) gp(sx, y + 1 + d + imax(1, z >> 7), WNC_SHADE);   /* (its foot dithered into the ground) */
        } else {
            ga = a0 * 120u >> 8; gp(sx, y + 1, WNC_ICE);
            ga = a0 * 60u >> 8; gp(sx, y + 2, WNC_FROST);
            ga = a0 * 26u >> 8; gp(sx, y + 3, WNC_FROST);
        }
        ga = a0;
        if (ihash((uint32_t)wx * 3u + 17u) % 41u == 0u && ((camx + ((sx - 1) << 16) / z) >> 8) != wx)
            wn_twinkle(sx, y + (th->fill ? 2 : -1), tm, (uint32_t)wx, th->fill ? WNC_BLUE : WNC_SNOW);
    }
    ga = a0;
}
/* the far hills' snowy tops: over each layer's highest stretches (the same line far_layer draws) */
static void wnc_far(int32_t tlx, int32_t tly, int32_t par256, int32_t base, int which)
{
    int32_t sx, lim = which ? -13 : -9;
    uint32_t a0 = ga;
    col_t c = th->fill ? (which ? HEXC(0x9cb8e4) : HEXC(0xbccfee)) : WNC_ICE;
    if (!th->fill) ga = a0 * (which ? 150u : 96u) >> 8;
    for (sx = vx0(); sx < vx1(); sx++) {
        int32_t u = sx + tlx * par256 / 256, f = which ? far_f2(u) : far_f1(u), y = base - tly * par256 * 12 / 25600 + f, d;
        if (f > lim) continue;
        d = 1 + (lim - f) / 3 + (int32_t)(ihash((uint32_t)u) & 1u);
        if (th->fill) grect(sx, y, 1, d, c);
        else { gp(sx, y, c); if (d > 3) gp(sx, y + d, c); }
    }
    ga = a0;
}
/* a cap of snow on top of a box (signs, the controls box, a flag): from x0 to x1 on row y, and icicles under its foot */
static void wnc_box_snow(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t sd)
{
    wn_drift(x - 1, x + w + 1, y - 1, 2, sd, WNC_SNOW);
    wn_icicles(x + 2, x + w - 2, y + h, sd + 5u, 4, WNC_ICE);
}

/* a line of the race back (its post at world x, race_post's): a candy cane 46 px before it on the land, lights from
 * the cane's top to the post's, over the way Rock rolls */
static void wnc_post_lights(int32_t x, int32_t z, uint32_t tm)
{
    int32_t px = ((Q8(x) - G.camx) * z) >> 16, py = ((land_y(Q8(x)) - G.camy) * z) >> 16;
    int32_t cx = ((Q8(x - 46) - G.camx) * z) >> 16, cy = ((land_y(Q8(x - 46)) - G.camy) * z) >> 16;
    wn_cane(cx - 1, cy + 1, 42, 1);
    wn_lights(cx + 3, cy - 38, px - 2, py - 38, 7, 6, tm, (uint32_t)x);
}

/* ---------------------------------------------------------------- along the course */
/* where nothing is played: no pad, prop, pool, mushroom or line near world x (r its reach), the land not steep, away
 * from the start, the controls box and the cave */
static int wnc_clear(int32_t x, int32_t r)
{
    int32_t i;
    if (x < (G.race ? RACE_END + 90 : CO_XS + 230) || x > CO_L - 170) return 0;
    if (G.race && iabs(x - RACE_START) < r + 70) return 0;
    for (i = 0; i < CO_NPAD; i++) if (iabs(CO_PAD[i].x - x) < r + 30) return 0;
    for (i = 0; i < CO_NPROP; i++) if (iabs(CO_PROP[i].x - x) < r + 34) return 0;
    for (i = 0; i < CO_NPOOL; i++) if (x + r > CO_POOL[i].a - 12 && x - r < CO_POOL[i].b + 12) return 0;
    for (i = 0; i < CO_NSHROOM; i++) if (iabs(CO_SHROOM[i].x - x) < r + CO_SHROOM[i].s * 20 / 256 + 3) return 0;   /* (its cap's reach) */
    return iabs(land_y(Q8(x + r + 4)) - land_y(Q8(x - r - 4))) < Q8(r) * 3 / 4;
}
/* the things that stand in the snow: each 170 px of the land may have one, of a kind its number picks (a tree, a
 * snowman, lights between two poles, presents, two candy canes, a post with a wreath), if it falls where nothing is
 * played. The same for the course and the race (each its own land). Behind all that is played: drawn before it */
#define WNC_CELL 170
static void wnc_things(int32_t z, int32_t x0, int32_t x1, int32_t wx0, int32_t wx1, uint32_t tm)
{
    static const uint8_t REACH[6] = {13, 11, 30, 12, 8, 7};
    int32_t k;
    if (z > 300) return;
#define WNX(x) (((Q8(x) - G.camx) * z) >> 16)
#define WNY(y) ((((y) - G.camy) * z) >> 16)
#define WNS(v) (((v) * z) >> 8)
    for (k = (wx0 - 40) / WNC_CELL - 1; k <= (wx1 + 40) / WNC_CELL; k++) {
        uint32_t h = ihash((uint32_t)k * 7u + (G.race ? 911u : 0u) + 4400u);
        int32_t kind = (int32_t)(h % 9u), x = k * WNC_CELL + 24 + (int32_t)((h >> 8) % (WNC_CELL - 48)), px, py;
        if (kind > 5) kind = kind == 6 ? 0 : kind == 7 ? 2 : 1;
        if (x + REACH[kind] < wx0 || x - REACH[kind] > wx1 || !wnc_clear(x, REACH[kind])) continue;
        gclip_side(x < x0 ? -1 : x > x1 ? AC_W : 0);
        px = WNX(x); py = WNY(land_y(Q8(x))) + 1;
        if (kind == 0) wn_tree(px, py, WNS(26 + (int32_t)(h >> 20) % 10), tm, h, th->fill);
        else if (kind == 1) wn_snowman(px, py, z * (200 + (int32_t)((h >> 18) % 48u)) >> 8, (h >> 4) & 1u ? 1 : -1, th->fill);
        else if (kind == 2) {                    /* lights between two poles, each pole on its own ground */
            int32_t ax = WNX(x - 24), ay = WNY(land_y(Q8(x - 24))) + 1, bx = WNX(x + 24), by = WNY(land_y(Q8(x + 24))) + 1, ph = WNS(22);
            grect(ax - 1, ay - ph, 2, ph, WNC_BARK); grect(bx - 1, by - ph, 2, ph, WNC_BARK);
            grect(ax - 2, ay - ph - 1, 4, 2, WNC_SNOW); grect(bx - 2, by - ph - 1, 4, 2, WNC_SNOW);
            wn_lights(ax, ay - ph + 1, bx, by - ph + 1, WNS(8), 8, tm, h);
        } else if (kind == 3) {                  /* three presents, one on top */
            wn_gift(px - WNS(6), py, WNS(9), WNS(8), WNC_RED, WNC_GOLD);
            wn_gift(px + WNS(5), py, WNS(10), WNS(11), WNC_GREEN, WNC_RED);
            wn_gift(px - WNS(5), py - WNS(8), WNS(7), WNS(6), WNC_BLUE, WNC_SNOW);
        } else if (kind == 4) { wn_cane(px - 4, py, WNS(18), -1); wn_cane(px + 3, py, WNS(15), 1); }
        else {                                   /* a post with a wreath on it, snow on its top */
            int32_t ph = WNS(25);
            grect(px - 1, py - ph, 3, ph, WNC_BARK); grect(px - 2, py - ph - 2, 5, 2, WNC_SNOW);
            wn_wreath(px + 1, py - ph + WNS(7), imax(3, WNS(6)), tm);
        }
    }
    gclip_xall();
}
/* the cave's mouth: snow on the mountain's steps, a string of lights round the arch, icicles under its top, a wreath
 * over it. cx, cy: the arch's foot in the middle (as ac_intro.h's), yend the land's end (Q8) */
static void wnc_cave(int32_t cx, int32_t cy, int32_t yend, int32_t z, uint32_t tm)
{
    static const int16_t STEP[4][2] = {{5, -42}, {1, -92}, {13, -150}, {7, -232}};
    int32_t i, px = 0, py = 0;
    for (i = 0; i < 4; i++) {
        int32_t x = WNX(CO_L + STEP[i][0]), y = WNY(yend + Q8(STEP[i][1]));
        ghl(x - WNS(4), x + WNS(5), y, WNC_SNOW); ghl(x - WNS(3), x + WNS(3), y - 1, WNC_SNOW);
        wn_icicles(x - WNS(3), x + WNS(4), y + 1, (uint32_t)i * 9u, WNS(6), WNC_ICE);
    }
    for (i = 0; i <= 14; i++) {                  /* the lights, on a wire round the arch, a hand's width out from it */
        int32_t a = 32768 + i * 32768 / 14, x = cx + ((WNS(25) * icos(a) + 8192) >> 14), y = cy + ((WNS(40) * isin(a) + 8192) >> 14);
        col_t c = wn_fairy(i);
        if (i) gline(px, py, x, y, WNC_WIRE);
        if (((uint32_t)i + tm / 300u) % 7u == 0u) gp(x, y + 1, c);   /* (the dark one, walking round) */
        else { grect(x - 1, y + 1, 3, 1, c); grect(x, y, 1, 3, c); if ((tm / 140u + ihash((uint32_t)i)) % 9u == 0u) gp(x, y + 1, WNC_SNOW); }
        px = x; py = y;
    }
    wn_icicles(cx - WNS(9), cx + WNS(9), cy - WNS(34) + 2, 77u, imax(3, WNS(6)), WNC_ICE);
    wn_wreath(cx, cy - WNS(52), imax(4, WNS(7)), tm);
#undef WNX
#undef WNY
#undef WNS
}

/* ---------------------------------------------------------------- the controls lesson */
/* the lesson's ground (ac_tutor.h's tu_ground: a piece 4 px long from (x, y0) to (x + 4, y1)), its snow under the
 * line; wx: the piece's place in the scene, for its glints */
static void wnc_tu_ground(int32_t x, int32_t y0, int32_t y1, int32_t wx, uint32_t tm)
{
    int32_t i;
    uint32_t a0 = ga;
    for (i = 0; i < 4; i++) {
        int32_t y = y0 + (y1 - y0) * i / 4;
        if (th->fill) { grect(x + i, y + 1, 1, 4 + ((wx + i) / 7 & 1), WNC_SNOW); gp(x + i, y + 5 + ((wx + i) / 7 & 1), WNC_SHADE); }
        else { ga = a0 * 120u >> 8; gp(x + i, y + 1, WNC_ICE); ga = a0 * 50u >> 8; gp(x + i, y + 2, WNC_FROST); ga = a0; }
    }
    if (ihash((uint32_t)wx * 5u + 3u) % 9u == 0u) wn_twinkle(x + 2, y0 + (th->fill ? 2 : -1), tm, (uint32_t)wx, th->fill ? WNC_BLUE : WNC_SNOW);
}
/* snow falling through the band y0 .. y1 - 1 of the picture, the stage and each side its own (as wn_snow_box) */
static void wnc_snow_band(uint32_t sd, int32_t n, int32_t y0, int32_t y1, int32_t v, int32_t big)
{
    wn_snow(fm1_ms, sd, n, 0, AC_W, y0, y1, v, big, WNC_SNOW);
#if AC_MX
    wn_snow(fm1_ms, sd + 400u, n * AC_MX / AC_W + 1, -AC_MX, 0, y0, y1, v, big, WNC_SNOW);
    wn_snow(fm1_ms, sd + 800u, n * AC_MX / AC_W + 1, AC_W, AC_W + AC_MX, y0, y1, v, big, WNC_SNOW);
#endif
}
