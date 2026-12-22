/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin of the music room (docs/WINTER.md; Ben, 2026-12-22): the four instruments the firmware
 * carries (the hall and THE POOL: wn_hall.h). Included by ac_room.h's end, only when AC_WINTER is 1; each is asked
 * for only while WN is true. It only draws: it reads the room and its clock (rm.t) and keeps nothing.
 *
 * Two things are the room's own here:
 *   - an instrument that is not heard is drawn in black and white (bw_on): so is its snow (WR), and its lights are out;
 *   - no snow falls in ALL FOUR's boxes (gh_on): a picture there sends only what changed to the screen
 *     (tests/roomcost_test.sh), and falling snow would change every row of it. What lies still is drawn there too. */
#define WR(c) bw_c(c)
/* (the shapes in a colour that greys: one call each, for the room in the FM-1's image) */
#ifdef DINGHY_HOST
#define WR_FN static __attribute__((noinline)) void
#define WR_INT static __attribute__((noinline)) int
#else
#define WR_FN static __attribute__((noinline, minsize)) void
#define WR_INT static __attribute__((noinline, minsize)) int
#endif
WR_FN wrr(int32_t x, int32_t y, int32_t w, int32_t h, col_t c) { grect(x, y, w, h, bw_c(c)); }
WR_FN wrl(int32_t x0, int32_t y0, int32_t x1, int32_t y1, col_t c) { gline(x0, y0, x1, y1, bw_c(c)); }
#define WN_WATER(c) (WN ? WNC_FROST : (c))         /* (the pool's water: ice) */

/* falling snow behind an instrument's picture, blown along by dx pixels, h0 rows down from the head */
WR_FN wnr_snow(uint32_t sd, int32_t n, int32_t dx, int32_t h0)
{
    int32_t i;
    uint32_t a0 = ga;
    if (gh_on) return;
    ga = a0 * 170u >> 8;
    for (i = 0; i < n; i++) {
        uint32_t h = ihash(sd + (uint32_t)i * 3u);
        int32_t x = (int32_t)(h % 240u) + dx * (int32_t)(2u + (h >> 9 & 1u)) / 2, y = (int32_t)((rm.t * (10u + (h >> 11 & 7u)) / 1000u + ihash(sd + (uint32_t)i * 3u + 1u)) % (uint32_t)h0);
        x = ((x % 240) + 240) % 240;
        wn_flake(x, 15 + y, (int32_t)(h >> 10 & 1u), WR(WNC_ICE));
    }
    ga = a0;
}
WR_FN wnr_lights(int32_t y, int32_t sag, int32_t n, uint32_t sd) { if (!bw_was) wn_lights(0, y, AC_W, y, sag, n, rm.t, sd); }

/* THE GEODE: a glass bauble with snow in it. In: before its parts; out: over them (the gold cap, snow on the glass) */
WR_FN wnr_geode_in(int32_t cx, int32_t cy, int32_t R)
{
    int32_t q = R * 5 / 8;
    /* (its flakes step together, 7 times a second: the pictures between send no snow; tests/roomcost_test.sh) */
    if (!gh_on) wn_snow(rm.t - rm.t % 143u, 71u, R > 40 ? 16 : 5, cx - q, cx + q, cy - q, cy + q, 14, R > 40, WR(WNC_SHADE));
}
WR_FN wnr_geode_out(int32_t cx, int32_t cy, int32_t R)
{
    int32_t k, big = R > 40, w = big ? 6 : 3;
    for (k = -4; k <= 4; k++) {                  /* (the snow does not turn with the shell) */
        int32_t a = 49152 + k * 1300;
        gdisc(cx + (((R + 1) * icos(a)) >> 14), cy + (((R + 1) * isin(a)) >> 14), (big ? 4 : 2) - iabs(k) / 2, WR(WNC_SNOW));
    }
    wrr(cx - w, cy - R - w - 1, 2 * w + 1, w, WNC_GOLD);
    gcirc(cx, cy - R - w - 3, big ? 3 : 1, WR(WNC_GOLD));
}

/* ROOTS: ice along the roof between the roots, snow in the wind */
WR_FN wnr_roots(int32_t drift)
{
    wnr_snow(1500u, 26, drift >> 6, 182);
    wn_icicles(0, AC_W, 17, 90u, 7, WR(WNC_FROST));
    wrr(0, 14, AC_W, 1, WNC_SNOW); wrr(0, 15, AC_W, 1, WNC_SNOW);
}
/* what hangs on a root, as things off a Christmas tree; the same place, size and colour: 1 a candy, 2 a bauble,
 * 3 a jingle bell, 4 a snowman, 5 a snowflake (ac_roots.h's ROO_ kinds; 4 and 5 whole, the others over what is there) */
WR_INT wnr_pod(int32_t x, int32_t y, int32_t r, int kind, col_t c)
{
    int32_t k;
    if (kind == 4) {
        gdisc(x, y - r * 2 / 3, imax(1, r / 2), WR(WNC_SNOW)); gdisc(x, y + 2, r + 1, WR(WNC_SNOW));
        grect(x - r / 2 - 1, y - r / 3, 2 * (r / 2) + 3, 2, c);                                 /* (scarf and hat its colour) */
        grect(x - r / 2, y - r * 2 / 3 - imax(1, r / 2) - 1, 2 * (r / 2) + 1, 2, c);
        wrr(x, y + 1, 1, 1, WNC_COAL); wrr(x, y + 4, 1, 1, WNC_COAL);
        return 1;
    }
    if (kind == 5) { wn_flake(x, y, r + 3, c); gdisc(x, y, imax(1, r / 3), WR(WNC_SNOW)); return 1; }
    if (kind == 1) for (k = -r; k <= r; k += 4) wrl(x - r / 2, y + k + 1, x + r / 2, y + k - 1, WNC_SNOW);
    else if (kind == 2) { wrr(x - 2, y - r - 1, 5, 2, WNC_GOLD); wrl(x - r / 2, y + 1, x - r / 3, y - r / 3 + 1, WNC_SNOW); }
    else { wrr(x - 3, y - r - 1, 3, 2, WNC_RED); wrr(x + 1, y - r - 1, 3, 2, WNC_RED); wrr(x, y - r, 1, 1, WNC_GOLD); }
    return 1;
}

/* MUSHROOM RACK: its two legs candy canes, ice under the shelf; snow on a cap */
WR_FN wnr_rack(int32_t plank, int32_t net)
{
    int32_t y;
    wnr_snow(1700u, 22, 0, 154);
    for (y = plank; y < net + 3; y += 3) { col_t c = WR((y / 3) & 1 ? WNC_RED : WNC_SNOW); grect(3, y, 3, 3, c); grect(AC_W - 6, y, 3, 3, c); }
    wn_icicles(8, AC_W - 8, plank + 2, 33u, 5, WR(WNC_FROST));
}
WR_FN wnr_cap(int32_t cx, int32_t y, int twin, int32_t hw)
{
    int32_t k, w = twin ? imax(1, hw / 3) : imax(2, hw * 5 / 8), d = twin ? imax(2, hw / 2 + 1) : 0;
    for (k = twin ? 0 : 1; k < 2; k++) {
        int32_t x = cx + (k ? d : -d);
        wrr(x - w + 1, y, x + w - (x - w + 1), 1, WNC_SNOW); wrr(x - w, y + 1, x + w + 1 - (x - w), 1, WNC_SNOW);
    }
}

/* CRYSTAL SEAM: snow lying along the rock (xy: its n points), a string of lights under the roof */
WR_FN wnr_seam(const int32_t *xy, int32_t n)
{
    int32_t i, k;
    for (i = 0; i + 1 < n; i++) for (k = 0; k < 3; k++) wrl(xy[2 * i], xy[2 * i + 1] - k + 1, xy[2 * i + 2], xy[2 * i + 3] - k + 1, k == 0 ? WNC_SHADE : WNC_SNOW);
}
