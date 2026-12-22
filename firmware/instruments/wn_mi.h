/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin in a loaded instrument of the music room (docs/WINTER.md): the things the firmware and the machines
 * draw (../src/arcave/wn_draw.h), bound to mi.h's a->... An instrument includes this after mi.h, inside #if AC_WINTER,
 * and calls them with a first, under the names wi_...: wi_flake(a, x, y, 2, WNC_SNOW).
 *
 * WI_ON(c): the winter look is the one on now; WI_FILL(c): its style, 1 filled shapes. WI_FALL(c): snow may
 * fall too (not in ALL FOUR's boxes, where a picture sends only what changed to the screen). They are bits 7, 6 and 5 of
 * c->tsize (the text size, 0 to 2, everywhere else), which main's firmware never sets: a file built here shows the
 * instrument as it always was there, and with BLACK OPAL or SLOW GLASS chosen in the winter firmware's settings.
 * The rules of wn_draw.h hold here too: only draw, nothing kept, never a->rnd, the alpha left as found. */
#ifndef WN_MI_H
#define WN_MI_H
#define WI_ON(c) ((c)->tsize >> 7 & 1)
#define WI_FILL(c) ((c)->tsize >> 6 & 1)
#define WI_FALL(c) (WI_ON(c) && !((c)->tsize >> 5 & 1))
#define WN_FN(n) wi_##n
#define WN_CTX const mi_api_t *a,
#define WN_C a,
#define WG_COL mm_col_t
#define WG_HEX(h) MM_RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)
#define WG_RECT(x, y, w, h, c) a->rect(x, y, w, h, c)
#define WG_LINE(x0, y0, x1, y1, c) a->line(x0, y0, x1, y1, c)
#define WG_DISC(x, y, r, c) a->disc(x, y, r, c)
#define WG_CIRC(x, y, r, c) a->arc(x, y, r, r, 0, 65536, c, 0)
#define WG_PX(x, y, c) a->rect(x, y, 1, 1, c)
#define WG_HL(x0, x1, y, c) a->rect(x0, y, (x1) - (x0), 1, c)
#define WG_POLY(xy, n, c) a->poly(xy, n, c)
#define WG_SIN(a_) a->sin(a_)
#define WG_HASH(x) a->hash(x)
static int32_t wi_max_(int32_t p, int32_t q) { return p > q ? p : q; }
#define WG_MAX(p, q) wi_max_(p, q)
#include "../src/arcave/wn_draw.h"
/* Santa's hat: its brim's middle at (x, y), w its half width, its tip to the right */
static void wi_hat(const mi_api_t *a, int32_t x, int32_t y, int32_t w)
{
    int32_t xy[6], h = w * 3 / 2;
    xy[0] = x - w + 1; xy[1] = y; xy[2] = x + w - 1; xy[3] = y; xy[4] = x + w; xy[5] = y - h;
    a->poly(xy, 3, WNC_RED);
    a->rect(x - w, y - 1, 2 * w + 1, 2, WNC_SNOW);
    a->disc(x + w, y - h, 1, WNC_SNOW);
}
#endif
