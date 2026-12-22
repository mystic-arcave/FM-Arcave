/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin of the music room's hall and THE POOL (docs/WINTER.md, wn_room.h): included by ac_hall.h, only when
 * AC_WINTER is 1; asked for only while WN is true; it only draws. */

/* THE POOL, frozen over: a bank of snow round it, the marks of skates on the ice, a tree in each far corner, a snowman
 * and a present in the near ones. The stones are curling stones (wnr_stone) */
WR_FN wnr_pool(void)
{
    static const int8_t SK[5][4] = {{40, -30, 34, 9}, {-44, 6, 40, 12}, {20, 34, 46, 10}, {-20, -48, 30, 8}, {60, 14, 26, 14}};
    int32_t k;
    galpha(80);
    for (k = 0; k < 5; k++) garc(120 + SK[k][0], 104 + SK[k][1], SK[k][2], SK[k][3], k * 9000, k * 9000 + 22000, WNC_ICE, 0);
    galpha(256);
    garc(120, 104, 113, 85, 0, 65536, WNC_SNOW, 1);
    for (k = 0; k < 14; k++) {
        int32_t a = k * 4681 + (int32_t)(ihash((uint32_t)k + 21u) & 2047u);
        if (iabs(icos(a)) > 3500) gellf(120 + ((114 * icos(a)) >> 14), 104 + ((86 * isin(a)) >> 14), 5 + (k & 3), 2, WNC_SNOW, 0);   /* (clear of QUIET and LOUD) */
    }
    wn_tree(15, 54, 32, rm.t, 5u, th->fill); wn_tree(225, 54, 32, rm.t, 9u, th->fill);
    wn_snowman(17, 172, 200, 1, th->fill);
    wn_gift(224, 172, 12, 10, WNC_RED, WNC_GOLD); wn_gift(213, 174, 8, 7, WNC_GREEN, WNC_SNOW);
}
WR_FN wnr_stone(int32_t x, int32_t y) { grect(x - 4, y - 3, 9, 3, WNC_SNOW); grect(x - 2, y - 1, 5, 2, WNC_SHADE); }

/* the hall's own things (cx: the camera) */
#define HX(x) ((x) - cx)
static int32_t wnr_roof(int32_t wx) { int32_t d = wx - RH_W / 2; return 14 + d * d / 3400; }
WR_FN wnr_hall_back(int32_t cx)            /* behind what stands in it: the snow, the lights, the tree, the snowman */
{
    int32_t k;
    for (k = 0; k < 44; k++) {
        uint32_t h = ihash((uint32_t)k * 3u + 611u);
        int32_t x = HX((int32_t)(ihash((uint32_t)k + 9u) % RH_W) + (tsin(rm.t, 9, k * 7000) >> 11)), y = 26 + (int32_t)((rm.t * (9u + (h & 7u)) / 1000u + h) % 156u);
        if (x < vx0() - 2 || x >= vx1() + 2) continue;      /* (one just outside still reaches in: rule 1) */
        galpha(110 + (k & 3) * 40); wn_flake(x, y, k % 3 == 0, k & 1 ? WNC_SNOW : WNC_ICE);
    }
    galpha(256);
    for (k = 0; k < 9; k++) {
        int32_t wx = 10 + k * 60;
        if (HX(wx) > vx1() || HX(wx + 60) < vx0()) continue;
        wn_icicles(HX(wx), HX(wx + 58), wnr_roof(wx + 30), (uint32_t)k + 40u, 8, WNC_FROST);
        wn_lights(HX(wx), wnr_roof(wx), HX(wx + 60), wnr_roof(wx + 60), 7, 5, rm.t, (uint32_t)k * 3u);
    }
    if (HX(324) > vx0() - 30 && HX(324) < vx1() + 30) {
        wn_tree(HX(323), RH_FLOOR, 50, rm.t, 5u, th->fill);
        wn_gift(HX(313), RH_FLOOR, 9, 8, WNC_RED, WNC_GOLD); wn_gift(HX(334), RH_FLOOR, 8, 6, WNC_BLUE, WNC_SNOW);
    }
    wn_snowman(HX(71), RH_FLOOR, 200, 1, th->fill);
    wn_gift(HX(238), RH_FLOOR, 10, 9, WNC_GREEN, WNC_RED);
}
/* a chime as a bauble: lit or not, where and about as large as the crystal it stands for */
WR_FN wnr_chime(int32_t x, int32_t y, col_t c, int lit)
{
    if (lit) { galpha(70); gdisc(x, y, 12, c); galpha(256); gdisc(x, y + 1, 6, c); gcirc(x, y + 1, 6, th->text); }
    else { gdisc(x, y + 1, 6, th->bg); galpha(190); gcirc(x, y + 1, 6, c); galpha(256); }
    grect(x - 2, y - 8, 5, 3, WNC_GOLD); gline(x - 3, y, x - 1, y - 2, WNC_SNOW);
}
#undef HX
