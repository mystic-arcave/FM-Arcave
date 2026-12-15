/* SPDX-License-Identifier: GPL-3.0-only */
/* Touch on the drawn screen, the half that comes before the game (web_host.c includes it before arcave.c): the kinds
 * of touchable place, and how each one's argument is packed. Every screen of the game names its touchable places
 * where it draws them, with TCH_AT(x, y, w, h, kind, arg) (x, y: the top left corner, in the screen's 240 x 240
 * pixels) and TCH_COVER() (what is drawn from here on lies over everything before it: the places under it are gone).
 * On the FM-1 and in the host tests TCH_AT and TCH_COVER are nothing at all (ac_base.h): their arguments are never even
 * worked out, so a screen may measure its words for them (gtextw ...) at no cost. What a finger does on each kind is
 * web/emu/touch.h; the scheme, screen by screen, is docs/TOUCH.md. */
enum {
    TCH_NONE,
    TCH_BTN,      /* a button, held while the finger is on it                      arg: BTN_ id */
    TCH_KEY,      /* a key, held while touched; a finger slid onto the next key plays it (as stirring the keys on the
                    panel does)                                                    arg: key 0..26 | TCHK_ONLY: no sliding */
    TCH_ENC,      /* a knob: dragged along (or round) it, a detent every so many pixels   arg: TCHE(enc, px, flags) */
    TCH_LINE,     /* a line of a list: a tap goes to it (the knob that moves the list, a detent at a time, until the
                    line is the selected one) and presses OK; a drag up or down scrolls      arg: TCHL(...) */
    TCH_SWIPE,    /* a page: a tap, a swipe to the left and one to the right each a button      arg: TCHS(tap, left, right) */
    TCH_ROLL,     /* the course and the cave: the ground pushed to roll Rock, the air above him tapped to jump
                                                                                   arg: TCHXY(Rock's middle on the screen) */
    TCH_ROAD,     /* CRYSTAL ROAD's road: the lane under the finger is played                    arg: the lanes, 4 8 16 */
    TCH_GEODE,    /* the geode's shell: its rim knocked part by part, dragged round to spin; inside, the stones flicked
                                                                                   arg: cx | cy << 8 | r << 16 */
    TCH_STONE,    /* a stone afloat in the pool: in hand, dragged near or far (its level) and left or right   arg: 0..3 */
    TCH_RING,     /* a ring turned by a knob (NIGHT BLOOM's petals, the jukebox's glass): a finger on the ring (within
                    8 pixels of it) drags it round, clockwise clockwise. Its place is the ring's square; only the ring
                    itself is touched, so rings inside each other each answer for their own   arg: TCHR(...) */
    TCH_KEYS,     /* a row of keys laid across the place (a picture that is its keys): where across (or up) the finger
                    is picks the key, held while it stays, stroked as it slides     arg: TCHKS(row, up, typed) */
    TCH_LINK,     /* a page of the site, opened by the page itself in a new tab as the finger goes down (the game does
                    nothing with it: the finger is dead to it; web/emu/panel.js)     arg: 1 the manual online (the Hat's
                    QR code, ac_rhat.h). The page knows the place's kind only, so 1 is the one link there is */
    TCH_N
};
#define TCHK_ONLY 0x100u                          /* TCH_KEY: a key typed, not stroked (no sliding on to the next) */
/* TCH_ENC: enc (ENC_), px a detent (1..255), flags */
#define TCHE_V 1u                                 /* up and down (up: clockwise); else left and right (right: clockwise) */
#define TCHE_NEG 2u                               /* the other way round */
#define TCHE_ONE 4u                               /* a detent a frame at most (a knob the game reads only for its sign) */
#define TCHE_TAP 8u                               /* a tap is a detent too (the way TCHE_NEG says) */
#define TCHE_ROT 16u                              /* round the place's middle: px is degrees a detent, clockwise clockwise */
#define TCHE_TAPB 32u                            /* a tap is the button TCHEB names (a page that also scrolls) */
#define TCHE(enc, px, fl) ((uint32_t)(enc) | (uint32_t)(px) << 4 | (uint32_t)(fl) << 12)
#define TCHEB(enc, px, fl, btn) (TCHE(enc, px, (fl) | TCHE_TAPB) | (uint32_t)(btn) << 20)
/* TCH_LINE: the line's number in its list, whether it is the selected one, the knob that moves the selection (a detent:
 * the next line), the knob a drag up or down turns (7: none; the same knob: the list scrolls), the button that is OK
 * (15: none, a tap only selects), flags */
#define TCHL_HOLD 1u                              /* a finger held still on it holds OK down (ERASE EVERYTHING: three seconds) */
#define TCHL_BACK 2u                              /* a swipe to the right is OCT- (a value back), to the left OK */
#define TCHL(id, sel, menc, denc, ok, fl) ((uint32_t)(id) | (uint32_t)((sel) ? 1 : 0) << 8 | (uint32_t)(menc) << 9 | (uint32_t)(denc) << 12 | (uint32_t)(ok) << 15 | (uint32_t)(fl) << 19)
#define TCH_NOENC 7
#define TCH_NOBTN 15
/* TCH_SWIPE: buttons + 1 (0: nothing) for a tap, a swipe to the left, a swipe to the right */
#define TCHS(tap, left, right) ((uint32_t)(tap) | (uint32_t)(left) << 5 | (uint32_t)(right) << 10)
#define TCHB1(b) ((b) + 1)
/* TCH_RING: its middle, its radius, its knob, how many detents of it make a whole turn of the ring (1..31; NIGHT
 * BLOOM: 24, the jukebox's rings 8, 12, 16, 24) */
#define TCHR(cx, cy, r, enc, n) ((uint32_t)(cx) | (uint32_t)(cy) << 8 | (uint32_t)(r) << 16 | (uint32_t)(enc) << 24 | (uint32_t)(n) << 27)
/* TCH_KEYS: which keys (0 the bottom row's 16, 1 the top row's 11, 2 the four colour zones (each zone's first key)),
 * laid left to right, or (up) bottom to top; typed: no stroking on to the next */
#define TCHKS(row, up, typed) ((uint32_t)(row) | (uint32_t)((up) ? 1 : 0) << 4 | (uint32_t)((typed) ? 1 : 0) << 5)
#define TCHXY(x, y) ((uint32_t)((x) < -1000 ? 24 : (x) > 1000 ? 2024 : (x) + 1024) | (uint32_t)((y) < -1000 ? 24 : (y) > 1000 ? 2024 : (y) + 1024) << 12)

static int tch_zone_key(int z);                 /* (the first key of colour zone z, for a place that is a colour's key) */
static void tch_add(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t kind, uint32_t arg);
static void tch_cover(void);
static void tch_up(int32_t dy);
#define TCH_AT(x, y, w, h, kind, arg) tch_add((x), (y), (w), (h), (kind), (arg))
#define TCH_COVER() tch_cover()
#define TCH_UP(dy) tch_up(dy)
#define TCH_COVER_IF(cond) do { if (cond) tch_cover(); } while (0)
#define TCH_IF(cond, kind) ((cond) ? (kind) : TCH_NONE)   /* a place that is there only sometimes (TCH_NONE: not added) */
