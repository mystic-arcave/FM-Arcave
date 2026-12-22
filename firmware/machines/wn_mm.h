/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin in a machine (docs/WINTER.md): the same things the firmware draws (../src/arcave/wn_draw.h: a
 * snowflake, falling snow, icicles, lying snow, fairy lights, a tree, a present, a candy cane, a wreath, holly, a
 * snowman, a twinkle), bound to mm.h's a->... A machine includes this after mm.h, inside #if AC_WINTER, and calls them
 * with a first, under the names wm_...: wm_flake(a, x, y, 2, WNC_SNOW).
 *
 * WN_ON(a): the winter look is the one on now. It is bit 2 of what the firmware answers to MMW_THEME with y 1; a firmware
 * without the skin never sets it, so a machine built here shows its game there as it always was. A machine asks once a frame (it keeps no variables of its own).
 * The rules of wn_draw.h hold here too: only draw, nothing kept, never a->rnd (it is the game's), the alpha left as found. */
#ifndef WN_MM_H
#define WN_MM_H
#ifdef MM_XIP
#define WN_ON(a) 1
#else
#define WN_ON(a) ((int)((a)->fw(MMW_THEME, 0, 1) >> 2 & 1))
#endif
#define WN_FILL(a) ((int)((a)->fw(MMW_THEME, 0, 1) & 1))   /* the look's style: 1 filled shapes, 0 lit lines on black */
#ifdef MM_XIP
/* (NIGHT BLOOM inside the FM-1's own image: the firmware's copies of these serve, a->... is the same drawing) */
#define wm_flake(a_, ...) wn_flake(__VA_ARGS__)
#define wm_twinkle(a_, ...) wn_twinkle(__VA_ARGS__)
#define wm_snow(a_, ...) wn_snow(__VA_ARGS__)
#define wm_icicles(a_, ...) wn_icicles(__VA_ARGS__)
#define wm_drift(a_, ...) wn_drift(__VA_ARGS__)
#define wm_lights(a_, ...) wn_lights(__VA_ARGS__)
#define wm_gift(a_, ...) wn_gift(__VA_ARGS__)
#define wm_cane(a_, ...) wn_cane(__VA_ARGS__)
#define wm_wreath(a_, ...) wn_wreath(__VA_ARGS__)
#define wm_holly(a_, ...) wn_holly(__VA_ARGS__)
#define wm_star(a_, ...) wn_star(__VA_ARGS__)
#define wm_tree(a_, ...) wn_tree(__VA_ARGS__)
#define wm_snowman(a_, ...) wn_snowman(__VA_ARGS__)
#define wm_fairy wn_fairy
#else
#define WN_FN(n) wm_##n
#define WN_CTX const mm_api_t *a,
#define WN_C a,
#define WG_COL mm_col_t
#define WG_HEX(h) MM_RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)
#define WG_RECT(x, y, w, h, c) a->rect(x, y, w, h, c)
#define WG_LINE(x0, y0, x1, y1, c) a->line(x0, y0, x1, y1, c)
#define WG_DISC(x, y, r, c) a->disc(x, y, r, c)
#define WG_CIRC(x, y, r, c) a->circ(x, y, r, c)
#define WG_PX(x, y, c) a->px(x, y, c)
#define WG_HL(x0, x1, y, c) a->hline(x0, x1, y, c)
#define WG_POLY(xy, n, c) a->poly(xy, n, c)
#define WG_SIN(a_) a->sin(a_)
#define WG_HASH(x) a->hash(x)
static int32_t wm_max_(int32_t p, int32_t q) { return p > q ? p : q; }
#define WG_MAX(p, q) wm_max_(p, q)
#include "../src/arcave/wn_draw.h"
#endif
#endif
