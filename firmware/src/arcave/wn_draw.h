/* SPDX-License-Identifier: GPL-3.0-only */
/* (no variable here may be called a: in a machine that is the firmware's table, wn_mm.h) */
/* The winter skin's things, drawn the same wherever they stand (docs/WINTER.md): a snowflake, falling snow, icicles,
 * snow lying on a ledge, a string of fairy lights, a Christmas tree, a present, a candy cane, a wreath, holly, a
 * snowman, a twinkle. One source for the firmware (ac_winter.h binds it to the game's own drawing) and for the
 * machines in the ledges' slots (firmware/machines/wn_mm.h binds it to mm.h's a->...), so the two can never drift.
 *
 * The rules every one of them keeps:
 *   - it only draws: no state, no sound, nothing kept; where it is in time comes from the clock it is handed (tm, ms)
 *     and from WG_HASH of a number, never from the game's random numbers;
 *   - it leaves the alpha as it found it (the caller sets it before, as for anything drawn);
 *   - "fill" is the look's style: 1 filled shapes (SNOW GLASS), 0 lit lines on black (FROST OPAL).
 * Before including: WN_FN(name) (the name each gets: wn_name in the firmware, wm_name in a machine, for the browser's
 * game and the tests compile both into one file), WN_CTX (a leading parameter and its comma, or nothing), WN_C (the
 * same as an argument), WG_COL, WG_HEX(0xrrggbb), WG_RECT, WG_LINE, WG_DISC, WG_CIRC, WG_PX, WG_HL (x0 .. x1 - 1),
 * WG_POLY, WG_SIN (65536 a turn -> Q14), WG_HASH (0..65535), WG_MAX. All of them are undefined again at the end. */

#ifndef WNC_SNOW
#define WN_565(h) ((uint16_t)(((((h) >> 16) & 255) >> 3) << 11 | ((((h) >> 8) & 255) >> 2) << 5 | (((h) & 255) >> 3)))
#define WNC_SNOW WN_565(0xf4f8ff)
#define WNC_ICE WN_565(0xbfe8ff)
#define WNC_FROST WN_565(0x7fbfe8)
#define WNC_SHADE WN_565(0x9fc4e4)               /* snow in shadow */
#define WNC_RED WN_565(0xf04450)
#define WNC_GREEN WN_565(0x34c070)
#define WNC_PINE WN_565(0x1c8048)
#define WNC_GOLD WN_565(0xffc848)
#define WNC_PINK WN_565(0xff7ac0)
#define WNC_BLUE WN_565(0x6cc8ff)
#define WNC_BARK WN_565(0x9a6a44)
#define WNC_COAL WN_565(0x1c222c)
#define WNC_CARROT WN_565(0xff8a3c)
#define WNC_WIRE WN_565(0x2c3c4c)
#endif

static WG_COL WN_FN(fairy)(int32_t i)                /* the five colours of a string of lights, in its order */
{
    i = ((i % 5) + 5) % 5;
    return i == 0 ? WNC_RED : i == 1 ? WNC_GOLD : i == 2 ? WNC_GREEN : i == 3 ? WNC_BLUE : WNC_PINK;
}

/* a snowflake, r its reach: 0 a dot, 1 a small cross, 2 an eight-armed speck, 3 and up six arms with barbs */
static void WN_FN(flake)(WN_CTX int32_t x, int32_t y, int32_t r, WG_COL c)
{
    int32_t dx, dy, bx, by;
    if (r <= 0) { WG_PX(x, y, c); return; }
    if (r <= 2) {
        WG_HL(x - r, x + r + 1, y, c); WG_RECT(x, y - r, 1, 2 * r + 1, c);
        if (r == 2) { WG_PX(x - 1, y - 1, c); WG_PX(x + 1, y - 1, c); WG_PX(x - 1, y + 1, c); WG_PX(x + 1, y + 1, c); }
        return;
    }
    dx = r * 222 / 256; dy = r / 2;              /* the slanted arms: 30 degrees off the level */
    WG_RECT(x, y - r, 1, 2 * r + 1, c);
    WG_LINE(x - dx, y - dy, x + dx, y + dy, c); WG_LINE(x - dx, y + dy, x + dx, y - dy, c);
    bx = WG_MAX(1, r / 3); by = r * 5 / 8;         /* a barb either side of the upright arm, top and bottom */
    WG_LINE(x, y - by, x - bx, y - by - bx, c); WG_LINE(x, y - by, x + bx, y - by - bx, c);
    WG_LINE(x, y + by, x - bx, y + by + bx, c); WG_LINE(x, y + by, x + bx, y + by + bx, c);
}

/* a twinkle at (x, y): a cross that opens and shuts, each to its own time (ph), dark most of the time */
static void WN_FN(twinkle)(WN_CTX int32_t x, int32_t y, uint32_t tm, uint32_t ph, WG_COL c)
{
    uint32_t per = 1700u + WG_HASH(ph) % 1900u, t = (tm + WG_HASH(ph + 7u) * 3u) % per;
    int32_t r;
    if (t >= 480u) return;
    r = t < 120u ? 0 : t < 360u ? 1 : 0;
    WG_PX(x, y, c);
    if (r) { WG_PX(x - 1, y, c); WG_PX(x + 1, y, c); WG_PX(x, y - 1, c); WG_PX(x, y + 1, c); }
    if (t >= 180u && t < 300u) { WG_PX(x - 2, y, c); WG_PX(x + 2, y, c); WG_PX(x, y - 2, c); WG_PX(x, y + 2, c); }
}

/* snow falling through the box x0 .. x1 - 1, y0 .. y1 - 1: n flakes, each with its own column, speed (about v px/s)
 * and sway, coming round again from the top; big: the largest flake's reach (0: dots only). The same picture for the
 * same tm, seed and box */
static void WN_FN(snow)(WN_CTX uint32_t tm, uint32_t seed, int32_t n, int32_t x0, int32_t x1, int32_t y0, int32_t y1, int32_t v, int32_t big,
                    WG_COL c)
{
    int32_t i, w = x1 - x0, h = y1 - y0;
    if (w <= 0 || h <= 0) return;
    for (i = 0; i < n; i++) {
        uint32_t hh = WG_HASH(seed + (uint32_t)i * 3u), sp = (uint32_t)v * (96u + (hh & 127u)) / 160u;
        int32_t y = (int32_t)(((tm / 8u) * sp / 125u + WG_HASH(seed + (uint32_t)i * 3u + 1u) * (uint32_t)h / 65536u) % (uint32_t)h);
        int32_t x = (int32_t)(WG_HASH(seed + (uint32_t)i * 3u + 2u) * (uint32_t)w / 65536u)
                    + ((WG_SIN((int32_t)(tm * (20u + (hh >> 7 & 15u))) + (int32_t)hh) * (2 + (int32_t)(hh >> 11 & 3u))) >> 14);
        x = ((x % w) + w) % w;
        WN_FN(flake)(WN_C x0 + x, y0 + y, big ? (int32_t)((hh >> 13) % (uint32_t)(big + 1)) : 0, c);
    }
}

/* icicles hanging under a ledge's edge, from x0 to x1 at y (the first row under it), the longest maxlen */
static void WN_FN(icicles)(WN_CTX int32_t x0, int32_t x1, int32_t y, uint32_t seed, int32_t maxlen, WG_COL c)
{
    int32_t x = x0 + (int32_t)(WG_HASH(seed) % 4u), k = 0;
    while (x < x1 - 1) {
        uint32_t hh = WG_HASH(seed + 11u + (uint32_t)k);
        int32_t len = 2 + (int32_t)(hh % (uint32_t)WG_MAX(1, maxlen - 1)), th2 = len * 3 / 5;
        WG_RECT(x, y, 2, th2, c); WG_RECT(x + (int32_t)(hh >> 9 & 1u), y + th2, 1, len - th2, c);
        x += 4 + (int32_t)(hh >> 4 & 7u); k++;
    }
}

/* snow lying on top of something flat: from x0 to x1, its foot at y (the surface's own row), h rows deep, its ends
 * rounded off and a few soft mounds along it */
static void WN_FN(drift)(WN_CTX int32_t x0, int32_t x1, int32_t y, int32_t h, uint32_t seed, WG_COL c)
{
    int32_t k, x;
    if (x1 - x0 < 3) return;
    for (k = 0; k < h; k++) {
        int32_t in = k * (k + 1) / 2;
        if (x1 - x0 - 2 * in < 2) break;
        WG_HL(x0 + in, x1 - in, y - k, c);
    }
    for (x = x0 + 5 + (int32_t)(WG_HASH(seed) % 9u), k = 0; x < x1 - 9; k++) {
        uint32_t hh = WG_HASH(seed + 3u + (uint32_t)k);
        int32_t mw = 5 + (int32_t)(hh & 3u);
        WG_HL(x, x + mw, y - h, c);
        if (hh & 8u) WG_HL(x + 1, x + mw - 1, y - h - 1, c);
        x += mw + 6 + (int32_t)(hh >> 5 & 15u);
    }
}

/* a string of n fairy lights hung from (x0, y0) to (x1, y1), sagging by sag in the middle: the wire, and on it the
 * bulbs in the five colours, most lit, a dark one walking along the string, each lit one glinting now and then */
static void WN_FN(lights)(WN_CTX int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t sag, int32_t n, uint32_t tm, uint32_t seed)
{
    int32_t i, px = x0, py = y0;
    for (i = 1; i <= 2 * n; i++) {
        int32_t t = i * 256 / (2 * n), x = x0 + (x1 - x0) * t / 256, y = y0 + (y1 - y0) * t / 256 + sag * 4 * t * (256 - t) / 65536;
        WG_LINE(px, py, x, y, WNC_WIRE);
        if (i & 1) {                             /* a bulb, hanging a dot under the wire */
            int32_t b = i / 2;
            WG_COL c = WN_FN(fairy)(b + (int32_t)(seed % 5u));
            if ((uint32_t)(b + (int32_t)seed) % 7u == (tm / 420u) % 7u) WG_PX(x, y + 1, c);   /* the dark one: its glass only */
            else {
                WG_RECT(x - 1, y + 1, 3, 1, c); WG_RECT(x, y, 1, 3, c);
                if ((tm / 140u + WG_HASH(seed + (uint32_t)b)) % 9u == 0u) WG_PX(x, y + 1, WNC_SNOW);
            }
        }
        px = x; py = y;
    }
}

/* a present standing on (x, y): w wide, h tall, its paper c, its ribbon rib, a bow on top */
static void WN_FN(gift)(WN_CTX int32_t x, int32_t y, int32_t w, int32_t h, WG_COL c, WG_COL rib)
{
    WG_RECT(x - w / 2, y - h, w, h, c);
    WG_RECT(x - 1, y - h, 2, h, rib); WG_HL(x - w / 2, x - w / 2 + w, y - h / 2 - 1, rib);
    WG_RECT(x - 3, y - h - 2, 2, 2, rib); WG_RECT(x + 1, y - h - 2, 2, 2, rib); WG_PX(x - 1, y - h - 1, rib); WG_PX(x, y - h - 1, rib);
}

/* a candy cane standing on (x, y), h tall, its hook to the side dir (-1 left, 1 right): red and white by turns */
static void WN_FN(cane)(WN_CTX int32_t x, int32_t y, int32_t h, int32_t dir)
{
    static const int8_t HOOK[5][2] = {{0, 0}, {1, -2}, {3, -3}, {5, -2}, {6, 0}};
    int32_t k, top = y - h + 3;
    for (k = 0; y - k - 2 >= top; k += 2) WG_RECT(x, y - k - 2, 2, 2, (k / 2) & 1 ? WNC_RED : WNC_SNOW);
    for (k = 0; k < 5; k++) WG_RECT(x + dir * HOOK[k][0], top + HOOK[k][1], 2, 2, k & 1 ? WNC_SNOW : WNC_RED);
}

/* a wreath round (x, y), r its radius: green boughs, red berries, a bow at the foot */
static void WN_FN(wreath)(WN_CTX int32_t x, int32_t y, int32_t r, uint32_t tm)
{
    int32_t i, n = WG_MAX(8, r * 2);
    for (i = 0; i < n; i++) {
        int32_t an = i * 65536 / n, px = x + ((r * WG_SIN(an + 16384) + 8192) >> 14), py = y + ((r * WG_SIN(an) + 8192) >> 14);
        WG_RECT(px - 1, py - 1, 3, 3, i & 1 ? WNC_PINE : WNC_GREEN);
    }
    for (i = 0; i < 4; i++) {
        int32_t an = i * 16384 + 9000, px = x + ((r * WG_SIN(an + 16384) + 8192) >> 14), py = y + ((r * WG_SIN(an) + 8192) >> 14);
        WG_RECT(px, py, 2, 2, (tm / 600u + (uint32_t)i) % 4u ? WNC_RED : WNC_GOLD);
    }
    WG_RECT(x - 4, y + r - 1, 3, 3, WNC_RED); WG_RECT(x + 2, y + r - 1, 3, 3, WNC_RED); WG_RECT(x - 1, y + r, 2, 2, WNC_GOLD);
}

/* a sprig of holly at (x, y): two leaves and three berries */
static void WN_FN(holly)(WN_CTX int32_t x, int32_t y)
{
    WG_HL(x - 6, x - 1, y, WNC_GREEN); WG_HL(x - 5, x - 2, y - 1, WNC_GREEN); WG_HL(x - 5, x - 2, y + 1, WNC_PINE);
    WG_HL(x + 2, x + 7, y, WNC_GREEN); WG_HL(x + 3, x + 6, y - 1, WNC_GREEN); WG_HL(x + 3, x + 6, y + 1, WNC_PINE);
    WG_RECT(x - 1, y - 1, 2, 2, WNC_RED); WG_RECT(x + 1, y, 2, 2, WNC_RED); WG_RECT(x, y + 1, 2, 2, WNC_RED);
}

/* a star of four long points and four short, r its reach (a tree's top, a glint) */
static void WN_FN(star)(WN_CTX int32_t x, int32_t y, int32_t r, WG_COL c)
{
    int32_t d = WG_MAX(1, r / 2);
    WG_HL(x - r, x + r + 1, y, c); WG_RECT(x, y - r, 1, 2 * r + 1, c);
    WG_LINE(x - d, y - d, x + d, y + d, c); WG_LINE(x - d, y + d, x + d, y - d, c);
    if (r >= 3) WG_RECT(x - 1, y - 1, 3, 3, c);
}

/* a Christmas tree standing on (x, y), h tall: a trunk, three tiers of boughs with snow on their tips, lights of the
 * five colours twinkling, a gold star. fill 0: its outline lit on black */
static void WN_FN(tree)(WN_CTX int32_t x, int32_t y, int32_t h, uint32_t tm, uint32_t seed, int fill)
{
    int32_t k, tw = WG_MAX(2, h / 9), th2 = WG_MAX(2, h / 7), xy[6], i;
    WG_RECT(x - tw / 2, y - th2, tw, th2, WNC_BARK);
    for (k = 0; k < 3; k++) {                    /* from the lowest tier up: each narrower, each over the one below */
        int32_t by = y - th2 - k * h * 22 / 100, hw = h * (34 - 8 * k) / 100, ty = by - h * 38 / 100;
        xy[0] = x - hw; xy[1] = by; xy[2] = x + hw; xy[3] = by; xy[4] = x; xy[5] = ty;
        if (fill) WG_POLY(xy, 3, k & 1 ? WNC_GREEN : WNC_PINE);
        else {
            WG_POLY(xy, 3, WG_HEX(0x000000));
            WG_LINE(xy[0], by, x, ty, WNC_GREEN); WG_LINE(xy[2], by, x, ty, WNC_GREEN); WG_HL(xy[0], xy[2] + 1, by, WNC_GREEN);
        }
        WG_HL(xy[0], xy[0] + WG_MAX(2, hw / 3), by, WNC_SNOW); WG_HL(xy[2] - WG_MAX(2, hw / 3) + 1, xy[2] + 1, by, WNC_SNOW);   /* snow on the tips */
        for (i = 0; i < 3 - k + (h >= 40); i++) {  /* its lights, inside the tier */
            uint32_t hh = WG_HASH(seed + (uint32_t)(k * 9 + i));
            int32_t ly = by - 2 - (int32_t)(hh % (uint32_t)WG_MAX(1, (by - ty) * 5 / 8)), lw = hw * (ly - ty) / WG_MAX(1, by - ty) - 2;
            int32_t lx = lw > 0 ? x - lw + (int32_t)((hh >> 5) % (uint32_t)(2 * lw + 1)) : x;
            WG_COL c = WN_FN(fairy)((int32_t)(hh >> 3));
            if ((tm / 380u + hh) % 5u) { WG_RECT(lx, ly, 2, 2, c); if ((tm / 190u + hh) % 7u == 0u) WG_PX(lx, ly, WNC_SNOW); }
            else WG_PX(lx, ly, c);
        }
    }
    WN_FN(star)(WN_C x, y - th2 - 2 * h * 22 / 100 - h * 38 / 100 - 1, (tm / 500u) & 1u ? 3 : 2, WNC_GOLD);
}

/* a snowman standing on (x, y), s his size (256: 30 px tall): three balls, coal eyes and buttons, a carrot, a red
 * scarf, twig arms, a small black hat with a red band. fill 0: his outline lit on black. facing: -1 left, 1 right */
static void WN_FN(snowman)(WN_CTX int32_t x, int32_t y, int32_t s, int32_t facing, int fill)
{
#define WS(v) (((v) * s) / 256)
    int32_t r0 = WG_MAX(3, WS(9)), r1 = WG_MAX(2, WS(7)), r2 = WG_MAX(2, WS(5));
    int32_t y0 = y - r0, y1 = y0 - r0 - r1 + WG_MAX(1, WS(3)), y2 = y1 - r1 - r2 + WG_MAX(1, WS(2));
    WG_LINE(x - r1, y1, x - r1 - WS(7), y1 - WS(5), WNC_BARK); WG_LINE(x + r1, y1, x + r1 + WS(7), y1 - WS(6), WNC_BARK);
    if (fill) { WG_DISC(x, y0, r0, WNC_SNOW); WG_DISC(x, y1, r1, WNC_SNOW); WG_DISC(x, y2, r2, WNC_SNOW); }
    else {
        WG_DISC(x, y0, r0, WG_HEX(0x000000)); WG_CIRC(x, y0, r0, WNC_SNOW);
        WG_DISC(x, y1, r1, WG_HEX(0x000000)); WG_CIRC(x, y1, r1, WNC_SNOW);
        WG_DISC(x, y2, r2, WG_HEX(0x000000)); WG_CIRC(x, y2, r2, WNC_SNOW);
    }
    WG_RECT(x - r2, y2 + r2 - 1, 2 * r2 + 1, WG_MAX(2, WS(3)), WNC_RED);              /* the scarf, its end hanging */
    WG_RECT(x - facing * (r2 - 1), y2 + r2, 2, WG_MAX(3, WS(6)), WNC_RED);
    WG_PX(x + facing * 1 - 1, y2 - 1, fill ? WNC_COAL : WNC_SNOW); WG_PX(x + facing * 1 + 2, y2 - 1, fill ? WNC_COAL : WNC_SNOW);
    WG_HL(x + facing * 2 + (facing < 0 ? -3 : 0), x + facing * 2 + (facing < 0 ? 0 : 3) + 1, y2 + 1, WNC_CARROT);
    WG_PX(x, y1 - 2, fill ? WNC_COAL : WNC_SNOW); WG_PX(x, y1 + 1, fill ? WNC_COAL : WNC_SNOW);
    WG_HL(x - r2 - 1, x + r2 + 2, y2 - r2 + 1, fill ? WNC_COAL : WNC_ICE);            /* the hat: its brim, its crown, its band */
    WG_RECT(x - r2 + 1, y2 - r2 - WG_MAX(3, WS(5)) + 1, 2 * r2 - 1, WG_MAX(3, WS(5)), fill ? WNC_COAL : WG_HEX(0x000000));
    if (!fill) { WG_HL(x - r2 + 1, x + r2, y2 - r2 - WG_MAX(3, WS(5)) + 1, WNC_ICE); WG_RECT(x - r2 + 1, y2 - r2 - WG_MAX(3, WS(5)) + 1, 1, WG_MAX(3, WS(5)), WNC_ICE); WG_RECT(x + r2 - 1, y2 - r2 - WG_MAX(3, WS(5)) + 1, 1, WG_MAX(3, WS(5)), WNC_ICE); }
    WG_HL(x - r2 + 1, x + r2, y2 - r2, WNC_RED);
#undef WS
}

#undef WN_FN
#undef WN_CTX
#undef WN_C
#undef WG_COL
#undef WG_HEX
#undef WG_RECT
#undef WG_LINE
#undef WG_DISC
#undef WG_CIRC
#undef WG_PX
#undef WG_HL
#undef WG_POLY
#undef WG_SIN
#undef WG_HASH
#undef WG_MAX
