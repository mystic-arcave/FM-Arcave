/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin of the Arcave's inside (docs/WINTER.md): icicles under the roof and the ledges, snow lying on every
 * floor, a few flakes inside and snow blown in at the door, a Christmas tree with presents on the ground floor where
 * Rock first stands, a snowman by the door, fairy lights from floor to floor and along the roof, a wreath on the
 * jukebox, snow and trimmings on the cabinets, the stall, the well and the scores board, holly on the banner.
 * Until the jukebox is mended (story < 4) the only light is the mushrooms': the fairy lights hang dark (wire and dead
 * bulbs), the tree stands as a dim outline. Included by ac_cave.h, only when AC_WINTER is 1; everything here is asked
 * for only while WN is true. It only draws: it reads the cave (camera, story, the caps' squash) and the clock, keeps
 * nothing, and leaves ga and the clip as it found them. */

#define WNC_DEAD HEXC(0x46525e)                  /* a bulb with no power */

/* a string of fairy lights; on 0: the jukebox not mended, the wire and its bulbs dark */
static void wn_cave_string(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t sag, int32_t n, uint32_t tm, uint32_t seed, int on)
{
    uint32_t a0 = ga;
    int32_t i, px = x0, py = y0;
    for (i = 1; i <= 2 * n; i++) {               /* (wn_lights' own places) */
        int32_t t = i * 256 / (2 * n), x = x0 + (x1 - x0) * t / 256, y = y0 + (y1 - y0) * t / 256 + sag * 4 * t * (256 - t) / 65536;
        if (on) { if (i & 1) { ga = a0 * 9u >> 5; gdisc(x, y + 1, 3, wn_fairy(i / 2 + (int32_t)(seed % 5u))); } }   /* (lit: a soft glow round each) */
        else {
            gline(px, py, x, y, WNC_WIRE);
            if (i & 1) { gp(x, y + 1, WNC_DEAD); gp(x, y + 2, WNC_DEAD); }
        }
        px = x; py = y;
    }
    ga = a0;
    if (on) wn_lights(x0, y0, x1, y1, sag, n, tm, seed);
}

/* the roof: icicles hanging off its ragged line (and its teeth), and strings of lights along it */
static int32_t wn_roof_h(int32_t k) { return 20 + (int32_t)(ihash((uint32_t)(k + 900)) * 16u >> 16); }   /* (cave_draw's own) */
static void wn_cave_roof(int32_t cx, int32_t cy, uint32_t tm, int on)
{
    uint32_t a0 = ga;
    int32_t k, j, ry = CV_ROOF_Y - cy;
    galpha(on ? 200 : 60);
    for (k = (cx + vx0()) / 20 - 2; k <= (cx + vx1()) / 20 + 1; k++) {
        int32_t wx = k * 20, h0 = wn_roof_h(k), h1 = wn_roof_h(k + 1), l = 8 + (int32_t)(ihash((uint32_t)(k + 5)) * 22u >> 16);
        int tooth = ihash((uint32_t)(k + 77)) > 40000u;
        if (wx + 20 < CV_XL || wx > CV_W - 8) continue;
        for (j = 0; j < 2; j++) {
            uint32_t hh = ihash((uint32_t)(k * 7 + j + 50));
            int32_t ix = wx + 4 + j * 9 + (int32_t)(hh & 3u), iy = h0 + (h1 - h0) * (ix - wx) / 20, len = 3 + (int32_t)(hh >> 4) % 8, t2 = len * 3 / 5;
            if (tooth && ix >= wx + 4 && ix <= wx + 14) iy = imax(iy, ix <= wx + 9 ? h0 + l * (ix - wx - 4) / 5 : h0 + l + (h1 - h0 - l) * (ix - wx - 9) / 5);
            ix -= cx; iy += ry + 1;
            grect(ix, iy, 2, t2, WNC_ICE); grect(ix + (int32_t)(hh >> 9 & 1u), iy + t2, 1, len - t2, WNC_ICE);
            if (on) gp(ix, iy, WNC_SNOW);
        }
    }
    galpha(256);
    for (k = (cx + vx0()) / 60 - 2; k <= (cx + vx1()) / 60 + 1; k++) {
        int32_t a = k * 60;
        if (a < CV_XL + 10 || a + 60 > CV_W - 10) continue;
        wn_cave_string(a - cx, ry + wn_roof_h(k * 3) + 3, a + 60 - cx, ry + wn_roof_h(k * 3 + 3) + 3, 10, 5, tm, (uint32_t)k * 3u + 1u, on);
    }
    ga = a0;
}

/* snow lying on the floors (paint over them: the surface where Rock stands is where it was), icicles under the ledges,
 * a cap of snow on each springy cap */
static void wn_cave_floors(int32_t cx, int32_t cy)
{
    uint32_t a0 = ga, i;
    for (i = 0; i < CV_NPLAT; i++) {
        const cv_plat_t *p = &CV_PLAT[i];
        int32_t x, x0 = i ? p->x0 : 4, x1 = i ? p->x1 : CV_W - 4, lc = 0x7fffffff, lit = 0, c;
        if (p->kind == 1) {                      /* a springy cap: its top as cave_draw squashes it */
            int32_t q = cv.sq[i - 4] * 256 / 250, mx = (p->x0 + p->x1) / 2, ry = 9 * (256 - q * 4 / 10) / 256;
            int32_t rx = (p->x1 - p->x0) / 2 * (256 + q * 3 / 10) / 256, ty = p->y + 9 - ry + q * 3 / 256 - ry - cy;
            galpha(story >= 4 ? 256 : 120);
            ghl(mx - cx - rx * 2 / 3, mx - cx + rx * 2 / 3 + 1, ty, WNC_SNOW); ghl(mx - cx - rx / 3, mx - cx + rx / 3 + 1, ty - 1, WNC_SNOW);
            continue;
        }
        if (p->kind) continue;                   /* (the tunnel: not painted) */
        if (x1 < cx + vx0() - 4 || x0 > cx + vx1() + 4) continue;
        for (x = imax(x0, (cx + vx0() - 4) & ~1); x < imin(x1, cx + vx1() + 4); x += 2) {
            int32_t y = (cave_top_q8(i, x << 8) >> 8) - cy, d = 2 + ((isin(x * 900 + (int32_t)i * 7000) + isin(x * 2300 + 5000)) >> 14);
            d = iclamp(d, 1, imin(4, 1 + imin(x - x0, x1 - x) / 4));
            if (!i && (x < 112 || x > CV_W - 112)) d = 1;   /* (the ramps: the boosters' chevrons stay clear) */
            if ((x >> 4) != lc) { lc = x >> 4; lit = cave_light((x & ~15) + 8, p->y); }
            galpha(th->dark ? lit * 110 / 256 : lit); grect(x - cx, y - d, 2, d, WNC_SHADE);
            galpha(lit); ghl(x - cx, x - cx + 2, y - d, WNC_SNOW);
        }
        if (!i) continue;
        for (c = x0 + 10; c < x1 - 10; c += 40) {   /* icicles under it, a stretch at a time, each in its own light */
            if (c + 40 - cx < vx0() || c - cx > vx1()) continue;
            galpha(cave_light(c + 20, p->y) * 170 / 256);
            wn_icicles(c - cx, imin(c + 40, x1 - 10) - cx, p->y + 14 - cy, (uint32_t)(c * 3 + (int32_t)i), 8, WNC_ICE);
        }
    }
    ga = a0;
}

/* a few flakes inside, fewer and fainter than outside, drifting behind Rock (half the camera's way: further back) */
static void wn_cave_flakes(int32_t cx, int32_t cy, int on)
{
    uint32_t a0 = ga;
    int32_t ox = -(((cx / 2) % 240 + 240) % 240), oy = -(((cy / 2) % 240 + 240) % 240);
    galpha(on ? 130 : 60);
    wn_snow(fm1_ms, 7300u, 24, ox, ox + 480, oy, oy + 480, 9, 1, WNC_SNOW);
    ga = a0;
}

/* on the ground floor where Rock first stands (where nothing is played): a Christmas tree with presents under it; by
 * the door outside, a snowman. Each kept to its side of the stage as the stall is (rule 1) */
#define WN_TREE_X 170
#define WN_MAN_X (-167)
static void wn_cave_tree_dark(int32_t x, int32_t y, int32_t h)   /* the tree with no power: its outline, dim, unlit */
{
    int32_t k, tw = imax(2, h / 9), t2 = imax(2, h / 7);
    gbox(x - tw / 2, y - t2, tw, t2, WNC_BARK);
    for (k = 0; k < 3; k++) {                    /* (wn_tree's own tiers) */
        int32_t by = y - t2 - k * h * 22 / 100, hw = h * (34 - 8 * k) / 100, ty = by - h * 38 / 100;
        gline(x - hw, by, x, ty, WNC_PINE); gline(x + hw, by, x, ty, WNC_PINE); ghl(x - hw, x + hw + 1, by, WNC_PINE);
        ghl(x - hw, x - hw + imax(2, hw / 3), by, WNC_SHADE); ghl(x + hw - imax(2, hw / 3) + 1, x + hw + 1, by, WNC_SHADE);
    }
    wn_star(x, y - t2 - 2 * h * 22 / 100 - h * 38 / 100 - 1, 2, WNC_DEAD);
}
static int wn_side_in(int32_t sx, int32_t r)     /* (as cave_shop: off the stage by more than r, drawn in its side only) */
{
#if AC_MX
    if (sx < vx0() - r || sx > vx1() + r) return 0;
    gclip_side(sx < -r || sx > 240 + r ? sx : 120);
    return 1;
#else
    return sx >= -r && sx <= 240 + r;
#endif
}
static void wn_cave_ground(int32_t cx, int32_t cy, uint32_t tm, int on)
{
    static const int16_t GIFT[4][4] = {{-20, 10, 8, 0}, {-11, 7, 11, 1}, {16, 9, 7, 2}, {26, 7, 10, 3}};   /* x, w, h, colours */
    static const col_t WN_GP[4] = {WNC_RED, WNC_BLUE, WNC_GREEN, WNC_GOLD}, WN_GR[4] = {WNC_GOLD, WNC_SNOW, WNC_RED, WNC_RED};
    uint32_t a0 = ga;
    int32_t x = WN_TREE_X - cx, y = CV_GROUND - cy - 1, k;
    if (wn_side_in(x, 40)) {
        galpha(on ? 256 : imax(60, cave_light(WN_TREE_X, CV_GROUND - 20)));
        if (on) { galpha(40 + (tsin(tm, 20, 0) >> 10)); gdisc(x, y - 24, 30, WNC_GOLD); galpha(256); wn_tree(x, y, 48, tm, 7u, th->fill); }
        else wn_cave_tree_dark(x, y, 48);
        for (k = 0; k < 4; k++) wn_gift(x + GIFT[k][0], y + 1, GIFT[k][1], GIFT[k][2], WN_GP[GIFT[k][3]], WN_GR[GIFT[k][3]]);
    }
    gclip_xall();
    x = WN_MAN_X - cx; y = CV_HL_Y - cy - 1;
    if (wn_side_in(x, 30)) {
        galpha(imax(on ? 256 : 120, cave_light(WN_MAN_X, CV_HL_Y - 20)));
        wn_snowman(x, y, 230, 1, th->fill);
    }
    gclip_xall();
    ga = a0;
}

/* the door outside (x, y: its foot, on the screen): snow heaped at its foot, snow falling in the evening in it, and
 * flakes blowing in through it, along the floor of the room */
static void wn_cave_door(int32_t x, int32_t y, uint32_t tm)
{
    uint32_t a0 = ga;
    int32_t k;
    galpha(256);
    wn_snow(tm, 8800u, 5, x - 12, x + 13, y - 28, y - 1, 14, 1, WNC_SNOW);
    for (k = 0; k < 6; k++) {                    /* blown in: out of the arch, along and down to the floor, fading */
        int32_t q = (int32_t)((tm / 6u + (uint32_t)k * 167u) % 1000u);
        galpha(220 * (1000 - q) / 1000);
        wn_flake(x + 4 + q * 40 / 1000, y - 22 + (int32_t)(ihash((uint32_t)k + 40u) % 12u) + q * 14 / 1000 + (tsin(tm, 40, k * 11000) >> 13), k & 1, WNC_SNOW);
    }
    galpha(256);
    wn_drift(x - 22, x + 22, y - 1, 4, 3u, WNC_SNOW);
    ga = a0;
}

/* the jukebox (x, y: its foot on the screen): snow on its dome, a wreath on its front, holly on top */
static void wn_cave_juke(int32_t x, int32_t y, int32_t lit, uint32_t tm)
{
    uint32_t a0 = ga;
    galpha(lit);
    garc(x, y - 35, 17, 16, 32768 + 5000, 65536 - 5000, WNC_SNOW, 1);
    ghl(x - 6, x + 7, y - 52, WNC_SNOW); ghl(x - 3, x + 4, y - 53, WNC_SNOW);
    wn_holly(x, y - 54);
    if (cv.near == 2 && story < 4 && !dlg.on) galpha(lit * 90 / 256);   /* (REPAIR is written over it: the wreath steps back) */
    wn_wreath(x, y - 42, 5, tm);
    ga = a0;
}

/* a cabinet of the firmware's own three (x, y: its foot): snow on its top, and a trimming each: a string of lights
 * round the crystal, a bow on the juice press's neck, holly on the flower's pot */
static void wn_cave_cab(int32_t x, int32_t y, int which, int32_t lit, int on, uint32_t tm)
{
    uint32_t a0 = ga;
    galpha(lit);
    if (which == 0) {
        gline2(x - 5, y - 56, x, y - 65, WNC_SNOW); gline2(x - 1, y - 65, x + 4, y - 56, WNC_SNOW);
        ghl(x - 16, x + 17, y - 6, WNC_SNOW); ghl(x - 13, x + 14, y - 7, WNC_SNOW);
        wn_cave_string(x - 12, y - 45, x + 12, y - 45, 3, 4, tm, 11u, on);
    } else if (which == 1) {
        gellf(x, y - 59, 7, 2, WNC_SNOW, 1);
        ghl(x - 14, x - 2, y - 35, WNC_SNOW); ghl(x + 3, x + 15, y - 35, WNC_SNOW);
        grect(x - 6, y - 39, 4, 3, WNC_RED); grect(x + 2, y - 39, 4, 3, WNC_RED); grect(x - 2, y - 38, 4, 2, WNC_GOLD);
    } else {
        ghl(x - 12, x + 13, y - 13, WNC_SNOW);
        ghl(x - 11, x - 3, y - 27, WNC_SNOW); ghl(x + 3, x + 11, y - 33, WNC_SNOW);
        wn_holly(x, y - 4);
    }
    ga = a0;
}

/* on each machine's ledge, whatever stands there (x, y: the ledge's top at the machine): a candy cane to its left, a
 * present to its right */
static void wn_cave_ledge(int32_t x, int32_t y, int32_t lit)
{
    uint32_t a0 = ga;
    galpha(lit);
    wn_cane(x - 28, y - 1, 18, 1);
    wn_gift(x + 29, y, 9, 7, WNC_RED, WNC_GOLD);
    ga = a0;
}

/* the gift shop's stall (x, y: its foot): snow on the awning, a string of lights along the counter (in its own light) */
static void wn_cave_shop(int32_t x, int32_t y, int on, uint32_t tm)
{
    wn_drift(x - 44, x + 44, y - 79, 3, 9u, WNC_SNOW);
    wn_cave_string(x - 40, y - 21, x + 40, y - 21, 3, 7, tm, 2u, on);
}

/* the well's roof, snow along both its slopes and icicles under its eaves (x, y: its foot) */
static void wn_cave_well(int32_t x, int32_t y)
{
    gline2(x - 34, y - 80, x, y - 102, WNC_SNOW); gline2(x, y - 102, x + 34, y - 80, WNC_SNOW);
    wn_icicles(x - 33, x + 34, y - 77, 5u, 7, WNC_ICE);
}

/* high on the right: snow on the scores board, a string of lights from it to the wall over the tunnel's mouth, a
 * wreath on that wall (the tunnel itself is not painted) */
static void wn_cave_high(int32_t cx, int32_t cy, uint32_t tm, int on)
{
    uint32_t a0 = ga;
    int32_t x = CV_BOARD_X - cx, y = CV_BOARD_Y - cy;
    if (x < vx0() - 60 || x > vx1() + 60) return;
    galpha(imax(110, cave_light(CV_BOARD_X, CV_BOARD_Y - 20)));
    ghl(x - 13, x + 13, y - 35, WNC_SNOW); ghl(x - 10, x + 9, y - 36, WNC_SNOW);
    galpha(256);
    wn_cave_string(x + 12, y - 33, CV_W - 5 - cx, CV_HR_Y - CV_TUN_H - 8 - cy, 6, 3, tm, 4u, on);
    if (on) wn_wreath(CV_W - 12 - cx, CV_HR_Y - CV_TUN_H - 22 - cy, 5, tm);
    ga = a0;
}

/* the banner's holly, a sprig at each end of its top line, only where there is room beside the words */
static void wn_banner_holly(int32_t y, int32_t w, int32_t ha, int32_t hb, int32_t sa, int32_t sb, int note)
{
    int32_t tw = ha ? gtextw(banner.a, sa) : hb <= TLH(sb) ? gtextw(banner.b, sb) : 999, off = note ? 10 : 0;
    int32_t my = y + (ha ? 2 + ha / 2 : 3 + hb / 2);
    if (!note && w / 2 + off - tw / 2 >= 22) wn_holly(120 - w / 2 + 10, my);
    if (w / 2 - off - tw / 2 >= 22) wn_holly(120 + w / 2 - 11, my);
}
