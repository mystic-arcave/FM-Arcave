/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin in UNDERSONG (docs/WINTER.md, "UNDERSONG"). Pictures only: its music, its notes, its times and what
 * goes over the link are main's, so an FM-1 with this firmware plays with one that has any other. What a player reads
 * stays as it was: the seats' colours, the keys' colours, the choir's shapes, eyes, heads and mouths, the holes in the
 * walls. Included by ac_duo.h, before anything of it is drawn. WC(w, c): the colour w in winter, c without the skin. */
#if AC_WINTER
#define WC(w, c) w
#define WD_ROCK AC_RGB(24, 46, 72)               /* stalactites far off: ice */

/* the well's own pages (the list, a card, a result, the finale): fairy lights along the top, on into the sides; with
 * trees (the list, a result, the finale: their corners are free), one each side of the rocks */
static void wd_trim(uint32_t tm, int trees)
{
    wn_lights(0, 1, 239, 1, 5, 12, tm, 3u);
#if AC_MX
    if (ac_mx) { wn_lights(-160, 1, -1, 1, 5, 8, tm, 6u); wn_lights(240, 1, 399, 1, 5, 8, tm, 5u); }
#endif
    if (!trees) return;
    wn_drift(1, 23, 87, 2, 3u, WNC_SNOW); wn_drift(217, 239, 87, 2, 8u, WNC_SNOW);
    wn_tree(12, 86, 27, tm, 21u, th->fill); wn_tree(227, 86, 27, tm, 34u, th->fill);
}
/* a ring of the well going by: a garland, its twelve corners the lights */
static void wd_ring(const int32_t *xy, int32_t p, uint32_t id)
{
    int32_t j, r = p > 700 ? 3 : p > 330 ? 2 : 1;
    gpolyline(xy, 12, 1, id & 1u ? WNC_PINE : WNC_FROST);
    for (j = 0; j < 12; j++) grect(xy[2 * j] - r / 2, xy[2 * j + 1] - r / 2, r, r, wn_fairy((int32_t)(id + (uint32_t)j)));
}
/* TWIN ROAD's land on the stage: snow from the horizon down, as rd_land's in the sides; the trees by the road come at
 * you with the beats (wd_road_trees, over the land and under the road's own notes) */
static col_t wd_field(int32_t f) { return mix565(th->bg, WNC_FROST, (uint32_t)(4 + f * 7 / 256)); }
static void wd_road_trees(int32_t now, int32_t l0, int32_t l1, uint32_t tm);
#else
#define WC(w, c) c
#endif
