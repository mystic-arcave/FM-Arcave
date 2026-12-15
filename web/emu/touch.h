/* SPDX-License-Identifier: GPL-3.0-only */
/* Touch on the drawn screen, the browser build's core (web_host.c includes it after the game; docs/TOUCH.md is the
 * scheme). The page sends every finger and the mouse as it goes down, moves and comes up (web_touch, in the screen's
 * pixels); here each one becomes the FM-1's own controls, pressed, held and turned as a player's hands would: the game
 * itself is not told that a finger played it. What a finger can land on is what the screen named as it drew its last
 * picture (TCH_AT, touch_places.h): the topmost place under the finger, else the nearest small one within a few pixels
 * (two as near as each other: neither, a tap between two things does nothing), else a large one under it.
 *   a finger keeps the place it landed on until it comes up, wherever it slides (off the screen too);
 *   two fingers on one button or key hold it until both are up; a second finger on a knob that is being turned is
 *   left out (the first turns it);
 *   what a finger holds is added to what the panel, the computer's keys or a linked FM-1 hold: letting go of one
 *   never lets go of the other. */

#define TCH_NF 10                                  /* fingers at once */
#define TCH_MAX 96                                /* places on one picture */
#define TCH_TAP_MS 50                             /* a tap holds what it pressed at least this long */
typedef struct { int16_t x, y, w, h; uint8_t kind; uint32_t arg; } tch_place_t;
static tch_place_t tch_b[TCH_MAX], tch_l[TCH_MAX];      /* the picture being drawn, and the last one drawn */
static int32_t tch_bn, tch_ln;
static uint32_t tch_gen;                          /* pictures drawn since the start */
static void tch_add(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t kind, uint32_t arg)
{
    tch_place_t *p;
    if (tch_bn >= TCH_MAX || w <= 0 || h <= 0 || kind == TCH_NONE || gh_on) return;   /* (gh_on: drawn half size, ALL FOUR's boxes) */
    p = &tch_b[tch_bn++];
    p->x = (int16_t)x; p->y = (int16_t)y; p->w = (int16_t)w; p->h = (int16_t)h; p->kind = (uint8_t)kind; p->arg = arg;
}
static void tch_cover(void) { if (!gh_on) tch_bn = 0; }
static void tch_up(int32_t dy) { int32_t i; for (i = 0; i < tch_bn; i++) tch_b[i].y = (int16_t)(tch_b[i].y - dy); }   /* (the picture so far moved up, its places with it) */
static void tch_swap(void)                        /* a picture drawn: its places are the ones a finger finds */
{
    int32_t i;
    for (i = 0; i < tch_bn; i++) tch_l[i] = tch_b[i];
    tch_ln = tch_bn; tch_bn = 0; tch_gen++;
}

/* ---- what the fingers hold, added to what the page holds */
static uint8_t tc_bn[14], tc_kn[27];
static struct { uint8_t on, key, id; uint32_t at; } tc_rel[24];   /* let go at a time: a tap's press, kept long enough */
static int32_t tc_pend[7];                       /* detents waiting to be turned */
static uint8_t tc_one[7];                        /* (a detent a frame) */
static void w_apply(void);
static void tc_hold(int key, int id, int d)
{
    if (key) { if (id < 0 || id > 26) return; tc_kn[id] = (uint8_t)imax(0, tc_kn[id] + d); if (tc_kn[id]) tc_keys |= 1u << id; else tc_keys &= ~(1u << id); }
    else { if (id < 0 || id > 13) return; tc_bn[id] = (uint8_t)imax(0, tc_bn[id] + d); if (tc_bn[id]) tc_btn |= 1u << id; else tc_btn &= ~(1u << id); }
    w_apply();
}
static void tc_let_go(int key, int id, uint32_t t0)   /* let go, but not before a tap's least */
{
    int i;
    if (fm1_ms - t0 >= TCH_TAP_MS) { tc_hold(key, id, -1); return; }
    for (i = 0; i < 24; i++) if (!tc_rel[i].on) { tc_rel[i].on = 1; tc_rel[i].key = (uint8_t)key; tc_rel[i].id = (uint8_t)id; tc_rel[i].at = t0 + TCH_TAP_MS; return; }
    tc_hold(key, id, -1);
}
static void tc_tap(int key, int id) { tc_hold(key, id, 1); tc_let_go(key, id, fm1_ms); }
static void tc_turn(int enc, int32_t n, int one) { if (enc < 0 || enc > 6 || !n) return; tc_pend[enc] += n; if (one) tc_one[enc] = 1; }

/* ---- a finger */
enum { TM_IDLE, TM_PRESS, TM_DRAG, TM_SCROLL, TM_DONE };
typedef struct {
    int32_t pid;                                 /* the page's pointer id */
    uint8_t on, dead, mode, hop;
    tch_place_t pl;                                 /* the place it landed on */
    int32_t x, y, x0, y0, lx, ly;                /* now, where it went down, where it was (x16 screen pixels) */
    uint32_t t0;
    int32_t acc, acc2, ang;                      /* what a drag has gathered towards the next detent */
    int8_t key, btn;                             /* what it holds */
} tch_fing_t;
static tch_fing_t tch_f[TCH_NF];

/* a job over several pictures: a list's knob turned a detent at a time until the wanted line is the selected one, then
 * OK pressed (or held while its finger is) */
static struct { uint8_t on, enc, ok, hold, stone; int16_t target, last; uint8_t tries, still; int8_t fing; uint32_t gen; } tch_j;

static int tch_small(const tch_place_t *p) { return (int32_t)p->w * p->h < 240 * 240 / 2; }
/* how far (x16, y16) is from a ring, in sixteenths of a pixel past its band (0: on it) */
static int32_t tch_ring_off(const tch_place_t *p, int32_t x16, int32_t y16)
{
    int32_t dx = x16 - (int32_t)(p->arg & 255u) * 16, dy = y16 - (int32_t)(p->arg >> 8 & 255u) * 16;
    int32_t d = (int32_t)isqrt((uint32_t)(dx * dx + dy * dy)), r = (int32_t)(p->arg >> 16 & 255u) * 16;
    return imax(0, iabs(d - r) - 8 * 16);
}
static int tch_in(const tch_place_t *p, int32_t x, int32_t y)
{
    if (p->kind == TCH_RING) return tch_ring_off(p, x * 16 + 8, y * 16 + 8) == 0;
    return x >= p->x && x < p->x + p->w && y >= p->y && y < p->y + p->h;
}
static int32_t tch_dist(const tch_place_t *p, int32_t x, int32_t y)   /* (x16, y16: in sixteenths of a pixel) */
{
    int32_t l = p->x * 16, t = p->y * 16, r = (p->x + p->w) * 16, b = (p->y + p->h) * 16;
    if (p->kind == TCH_RING) return tch_ring_off(p, x, y);
    int32_t dx = x < l ? l - x : x >= r ? x - r : 0, dy = y < t ? t - y : y >= b ? y - b : 0;
    return imax(dx, dy);
}
#define TCH_REACH 9                               /* a small place is found this many pixels round it */
/* the place at (x16, y16): its index, -1 none, -2 between two (as near the one as the other, within a pixel) */
static int tch_find(int32_t x16, int32_t y16)
{
    int32_t i, b = -1, d1 = 1 << 30, d2 = 1 << 30, x = x16 >> 4, y = y16 >> 4;
    for (i = tch_ln - 1; i >= 0; i--) if (tch_small(&tch_l[i]) && tch_in(&tch_l[i], x, y)) return (int)i;
    for (i = tch_ln - 1; i >= 0; i--) {
        int32_t d;
        if (!tch_small(&tch_l[i]) || tch_l[i].kind == TCH_RING) continue;   /* (a ring's band is its reach already) */
        d = tch_dist(&tch_l[i], x16, y16);
        if (d < d1) { d2 = d1; d1 = d; b = i; } else if (d < d2) d2 = d;
    }
    if (b >= 0 && d1 <= TCH_REACH * 16) {
        if (d2 - d1 < 16) return -2;
        return (int)b;
    }
    for (i = tch_ln - 1; i >= 0; i--) if (tch_in(&tch_l[i], x, y)) return (int)i;
    return -1;
}
static int tch_same(const tch_place_t *a, const tch_place_t *b) { return a->kind == b->kind && a->x == b->x && a->y == b->y && a->w == b->w && a->h == b->h; }

/* an angle, 65536 a turn, as the game's icos/isin have it (y down: clockwise on the screen) */
static int32_t tc_atan2(int32_t y, int32_t x)
{
    float fx = (float)x, fy = (float)y, ax = fx < 0 ? -fx : fx, ay = fy < 0 ? -fy : fy, a, r;
    if (ax < 1e-6f && ay < 1e-6f) return 0;
    r = ax > ay ? ay / ax : ax / ay;
    a = r * (0.7853982f + 0.273f * (1.0f - r));  /* atan on 0..1, to a hundredth of a radian */
    if (ay > ax) a = 1.5707963f - a;
    if (fx < 0) a = 3.1415927f - a;
    if (fy < 0) a = -a;
    return (int32_t)(a * 65536.0f / 6.2831853f) & 0xFFFF;
}
static int32_t tc_wrap(int32_t a) { a &= 0xFFFF; return a >= 32768 ? a - 65536 : a; }

/* ---- the places' own gestures */
static int tc_low_key(int32_t x) { return R_LOW[iclamp(x * 16 / 240, 0, 15)]; }
static int tch_zone_key(int z) { int k; for (k = 0; k < AC_NKEY; k++) if (KEY_ZONE[k] == z) return k; return 0; }
/* TCH_KEYS: the key of the row laid across place p under (x16, y16), clamped to the row's ends */
static int tc_keys_at(const tch_place_t *p, int32_t x16, int32_t y16)
{
    int row = (int)(p->arg & 15u), up = (int)(p->arg >> 4 & 1u), n = row == 0 ? 16 : row == 1 ? 11 : 4, i, k;
    int32_t f = up ? (p->y + p->h) * 16 - y16 : x16 - p->x * 16, span = (up ? p->h : p->w) * 16;
    i = (int)iclamp(f * n / imax(1, span), 0, n - 1);
    if (row == 0) return R_LOW[i];
    if (row == 1) return R_TOP[i];
    (void)k;
    return tch_zone_key(i);
}
static int tc_top_key(int32_t x) { return R_TOP[iclamp(x * 11 / 240, 0, 10)]; }
static void tc_hold_key(tch_fing_t *f, int k) { if (f->key == k) return; if (f->key >= 0) tc_let_go(1, f->key, f->t0); f->key = (int8_t)k; if (k >= 0) { tc_hold(1, k, 1); f->t0 = fm1_ms; } }

/* CRYSTAL ROAD (a loaded machine since stage M4, firmware/machines/road.c): the lane under (x, y) on the road, seen in
 * its perspective, of L lanes (the place's argument); its lowest key. The road's measures as road.c draws it (GH_YH,
 * GH_YS, GH_HW) and its lanes as ac_mach.h's gh_key_lane cuts the keyboard */
#define TCR_YH 84
#define TCR_YS 190
#define TCR_HW 116
static int tc_road_key(int32_t x, int32_t y, uint32_t L)
{
    int32_t p = iclamp((y - TCR_YH) * 256 / (TCR_YS - TCR_YH), 0, 300), half = 12 + (TCR_HW - 12) * p / 256, u, i, k, best = -1, bd = 1 << 30;
    u = (x - 120) * 256 / imax(1, half);
    if (u < -300 || u > 300 || L < 1u || L > 16u) return -1;
    for (i = 0; i < (int32_t)L; i++) {
        int32_t lo = 999, hi = -1, d;
        for (k = 0; k < AC_NKEY; k++) if (gh_key_lane((int)k, (int)L) == i) { lo = imin(lo, gh_key_x((int)k)); hi = imax(hi, gh_key_x((int)k)); }
        d = iabs(((lo + hi) / 2 - 120) * 256 / TCR_HW - u);
        if (d < bd) { bd = d; best = i; }
    }
    for (k = 0; k < AC_NKEY; k++) if (gh_key_lane((int)k, (int)L) == best) return (int)k;
    return -1;
}

static void tc_roll_drag(tch_fing_t *f, int32_t dx)   /* the ground pushed: KNOB 1, a detent every 4 pixels */
{
    int32_t n;
    f->acc += dx;
    n = f->acc / (4 * 16); f->acc -= n * 4 * 16;
    tc_turn(ENC_KNOB1, n, 0);
}

static void tc_down(tch_fing_t *f)
{
    const tch_place_t *p = &f->pl;
    int32_t x = f->x >> 4, y = f->y >> 4, i;
    f->key = f->btn = -1; f->mode = TM_PRESS; f->acc = f->acc2 = 0; f->hop = 0;
    for (i = 0; i < TCH_NF; i++)                   /* a knob already being turned: the first finger turns it */
        if (&tch_f[i] != f && tch_f[i].on && !tch_f[i].dead && tch_same(&tch_f[i].pl, p) && (p->kind == TCH_ENC || p->kind == TCH_STONE || p->kind == TCH_GEODE || p->kind == TCH_LINE || p->kind == TCH_RING)) { f->dead = 1; return; }
    switch (p->kind) {
    case TCH_BTN: f->btn = (int8_t)(p->arg & 15u); tc_hold(0, f->btn, 1); break;
    case TCH_KEY: tc_hold_key(f, (int)(p->arg & 31u)); break;
    case TCH_ENC:
        if ((p->arg >> 12) & TCHE_ROT) f->ang = tc_atan2(f->y - (p->y + p->h / 2) * 16, f->x - (p->x + p->w / 2) * 16);
        break;
    case TCH_ROLL: {
        int32_t ry = (int32_t)(p->arg >> 12 & 4095u) - 1024;
        if (y < ry - 6) {                        /* the air over Rock: a hop, a big one high above him; which key: where across */
            tc_hold_key(f, y < ry - 56 ? tc_top_key(x) : tc_low_key(x));
            f->hop = 1;
        }
        break;
    }
    case TCH_ROAD: tc_hold_key(f, tc_road_key(x, y, p->arg)); break;
    case TCH_KEYS: tc_hold_key(f, tc_keys_at(p, f->x, f->y)); break;
    case TCH_LINK: f->dead = 1; break;           /* (the page opens it; the game is not touched: the Hat's page stays) */
    case TCH_RING: f->ang = tc_atan2(f->y - (int32_t)(p->arg >> 8 & 255u) * 16, f->x - (int32_t)(p->arg & 255u) * 16); break;
    case TCH_GEODE: {
        int32_t cx = (int32_t)(p->arg & 255u), cy = (int32_t)(p->arg >> 8 & 255u), r = (int32_t)(p->arg >> 16 & 255u);
        int32_t dx = f->x - cx * 16, dy = f->y - cy * 16, d = (int32_t)isqrt((uint32_t)(dx * dx + dy * dy)) / 16;
        f->ang = tc_atan2(dy, dx);
        if (iabs(d - r) <= 16) {                 /* the rim: the part there knocked (a bottom key), the shell as it is turned now */
            int32_t s = ((f->ang - ge.theta - 16384) & 0xFFFF) / 4096;
            tc_hold_key(f, R_LOW[iclamp(s, 0, 15)]);
            f->acc2 = 1;                         /* (on the rim: a drag round it spins the shell) */
        } else if (d < r - 16) tc_hold_key(f, tc_top_key(x));   /* inside: the stones flicked that way (a top key) */
        else f->dead = 1;
        break;
    }
    case TCH_STONE:                               /* in hand: SELECT round to it */
        tch_j.on = 1; tch_j.stone = 1; tch_j.enc = ENC_SELECT; tch_j.ok = TCH_NOBTN; tch_j.hold = 0; tch_j.target = (int16_t)(p->arg & 3u);
        tch_j.tries = 0; tch_j.still = 0; tch_j.fing = -1; tch_j.gen = tch_gen - 1; tch_j.last = -1;   /* (a quick tap too: on until it is in hand) */
        break;
    case TCH_LINE: {
        uint32_t a = p->arg;
        int menc = (int)(a >> 9 & 7u), denc = (int)(a >> 12 & 7u);
        if (denc != TCH_NOENC && denc != menc && !(a >> 8 & 1u)) {   /* (a drag turns another knob: on this line, so go there first) */
            tch_j.on = 1; tch_j.stone = 0; tch_j.enc = (uint8_t)menc; tch_j.ok = TCH_NOBTN; tch_j.hold = 0; tch_j.target = (int16_t)(a & 255u);
            tch_j.tries = 0; tch_j.still = 0; tch_j.fing = -1; tch_j.gen = tch_gen - 1; tch_j.last = -1;
        }
        break;
    }
    default: break;
    }
}

static void tc_move(tch_fing_t *f)
{
    const tch_place_t *p = &f->pl;
    int32_t x = f->x >> 4, y = f->y >> 4, dx = f->x - f->lx, dy = f->y - f->ly, tx = f->x - f->x0, ty = f->y - f->y0;
    uint32_t a = p->arg;
    switch (p->kind) {
    case TCH_KEY:                                 /* a key stroked: the next key the finger comes onto */
        if (!(a & TCHK_ONLY)) {
            int i = tch_find(f->x, f->y);
            if (i >= 0 && tch_l[i].kind == TCH_KEY && !(tch_l[i].arg & TCHK_ONLY)) tc_hold_key(f, (int)(tch_l[i].arg & 31u));
        }
        break;
    case TCH_ENC: {
        uint32_t fl = a >> 12;
        int32_t px = (int32_t)(a >> 4 & 255u), n;
        if (fl & TCHE_ROT) {
            int32_t an = tc_atan2(f->y - (p->y + p->h / 2) * 16, f->x - (p->x + p->w / 2) * 16);
            f->acc += tc_wrap(an - f->ang); f->ang = an;
            n = f->acc / (imax(1, px) * 65536 / 360); f->acc -= n * (imax(1, px) * 65536 / 360);
        } else {
            f->acc += (fl & TCHE_V) ? -dy : dx;
            n = f->acc / (imax(1, px) * 16); f->acc -= n * imax(1, px) * 16;
        }
        if (n) f->mode = TM_DRAG;
        tc_turn((int)(a & 15u), (fl & TCHE_NEG) ? -n : n, (fl & TCHE_ONE) != 0);
        break;
    }
    case TCH_LINE: {
        int denc = (int)(a >> 12 & 7u);
        if (f->mode == TM_PRESS && denc != TCH_NOENC && iabs(ty) > 8 * 16 && iabs(ty) > iabs(tx)) { f->mode = TM_SCROLL; f->acc = ty; }
        else if (f->mode == TM_SCROLL) f->acc += dy;
        if (f->mode == TM_SCROLL) {              /* up: the next line (or the letter on, the value up) */
            int32_t n = -f->acc / (14 * 16);
            f->acc += n * 14 * 16;
            tc_turn(denc, n, 1);
        }
        break;
    }
    case TCH_ROLL:
        if (!f->hop && f->mode != TM_DRAG && ty < -20 * 16 && iabs(ty) * 2 > iabs(tx) * 3 && fm1_ms - f->t0 < 300u) {
            tc_hold_key(f, tc_low_key(x)); f->hop = 1;   /* a flick up off the ground: a hop */
        }
        if (iabs(tx) > 6 * 16 || f->mode == TM_DRAG) { if (f->mode != TM_DRAG) { f->mode = TM_DRAG; dx = tx; } tc_roll_drag(f, dx); }
        break;
    case TCH_ROAD: { int k = tc_road_key(x, y, a); if (k >= 0) tc_hold_key(f, k); break; }
    case TCH_KEYS: if (!(a >> 5 & 1u)) tc_hold_key(f, tc_keys_at(p, f->x, f->y)); break;   /* (stroked along the row) */
    case TCH_RING: {                             /* the ring follows the finger round: a detent every so many degrees */
        int32_t an = tc_atan2(f->y - (int32_t)(a >> 8 & 255u) * 16, f->x - (int32_t)(a & 255u) * 16), step = 65536 / imax(1, (int32_t)(a >> 27 & 31u)), n;
        f->acc += tc_wrap(an - f->ang); f->ang = an;
        n = f->acc / step; f->acc -= n * step;
        if (n) f->mode = TM_DRAG;
        tc_turn((int)(a >> 24 & 7u), n, 0);
        break;
    }
    case TCH_GEODE:
        if (f->acc2) {                           /* round the rim: SPIN, a detent every 24 degrees (clockwise: forwards) */
            int32_t cx = (int32_t)(a & 255u), cy = (int32_t)(a >> 8 & 255u), an = tc_atan2(f->y - cy * 16, f->x - cx * 16), n;
            f->acc += tc_wrap(an - f->ang); f->ang = an;
            if (f->mode != TM_DRAG && iabs(f->acc) > 20 * 65536 / 360) { f->mode = TM_DRAG; tc_hold_key(f, -1); }
            if (f->mode == TM_DRAG) { n = f->acc / (24 * 65536 / 360); f->acc -= n * (24 * 65536 / 360); tc_turn(ENC_KNOB1, n, 0); }
        }
        break;
    case TCH_STONE: {                             /* near (down): louder, its own KNOB; across: PRESETS, once it is in hand */
        int32_t n, i = (int32_t)(a & 3u);
        f->acc += dy; n = f->acc / (7 * 16); f->acc -= n * 7 * 16;
        tc_turn(ENC_KNOB1 + (int)i, n, 0);
        if (mx.sel == i) { f->acc2 += dx; n = f->acc2 / (9 * 16); f->acc2 -= n * 9 * 16; tc_turn(ENC_PRESETS, n, 1); }
        if (n || iabs(ty) > 6 * 16) f->mode = TM_DRAG;
        break;
    }
    default: break;
    }
}

static void tc_up(tch_fing_t *f, int cancel)
{
    const tch_place_t *p = &f->pl;
    int32_t tx = f->x - f->x0, ty = f->y - f->y0, still = iabs(tx) < 12 * 16 && iabs(ty) < 12 * 16;
    uint32_t a = p->arg;
    if (f->key >= 0) tc_let_go(1, f->key, f->t0);
    if (f->btn >= 0) tc_let_go(0, f->btn, f->t0);
    f->key = f->btn = -1;
    if (tch_j.on && tch_j.fing == (int8_t)(f - tch_f)) { if (tch_j.hold == 2) tc_hold(0, tch_j.ok, -1); tch_j.on = 0; }
    if (cancel || f->dead) return;
    switch (p->kind) {
    case TCH_ENC:
        if (f->mode != TM_DRAG && still && ((a >> 12) & TCHE_TAP)) tc_turn((int)(a & 15u), ((a >> 12) & TCHE_NEG) ? -1 : 1, 1);
        else if (f->mode != TM_DRAG && still && ((a >> 12) & TCHE_TAPB)) tc_tap(0, (int)(a >> 20 & 15u));
        break;
    case TCH_SWIPE: {
        int b = 0;
        if (iabs(tx) > 30 * 16 && iabs(tx) > iabs(ty)) b = (int)(tx < 0 ? a >> 5 & 31u : a >> 10 & 31u);
        else if (still) b = (int)(a & 31u);
        if (b) tc_tap(0, b - 1);
        break;
    }
    case TCH_LINE:
        if (f->mode == TM_PRESS) {
            if (((a >> 19) & TCHL_BACK) && iabs(tx) > 30 * 16 && iabs(tx) > iabs(ty)) {
                if (tx > 0) tc_tap(0, BTN_OCT_DOWN); else if ((a >> 15 & 15u) != TCH_NOBTN) tc_tap(0, (int)(a >> 15 & 15u));
            } else if (still) {                  /* a tap: to the line, then OK */
                tch_j.on = 1; tch_j.stone = 0; tch_j.enc = (uint8_t)(a >> 9 & 7u); tch_j.ok = (uint8_t)(a >> 15 & 15u); tch_j.hold = 0;
                tch_j.target = (int16_t)(a & 255u); tch_j.tries = 0; tch_j.still = 0; tch_j.fing = -1; tch_j.gen = tch_gen - 1; tch_j.last = -1;
            }
        }
        break;
    default: break;
    }
}

/* the line selected now in the list whose knob is enc (-1: none drawn) */
static int tc_line_sel(int enc)
{
    int32_t i;
    for (i = tch_ln - 1; i >= 0; i--) if (tch_l[i].kind == TCH_LINE && (tch_l[i].arg >> 8 & 1u) && (int)(tch_l[i].arg >> 9 & 7u) == enc) return (int)(tch_l[i].arg & 255u);
    return -1;
}

/* before each of the game's frames: the taps' presses let go, the knobs' detents handed over, a list's job stepped */
static void tc_preframe(void)
{
    int32_t e, i;
    for (i = 0; i < 24; i++) if (tc_rel[i].on && (int32_t)(fm1_ms - tc_rel[i].at) >= 0) { tc_rel[i].on = 0; tc_hold(tc_rel[i].key, tc_rel[i].id, -1); }
    for (e = 0; e < 7; e++) {
        int32_t n = tc_pend[e];
        if (!n) { tc_one[e] = 0; continue; }
        if (tc_one[e]) n = n > 0 ? 1 : -1;
        w_enc[e] += n; tc_pend[e] -= n;
    }
    for (i = 0; i < TCH_NF; i++) {
        tch_fing_t *f = &tch_f[i];
        if (!f->on || f->dead) continue;
        if (f->pl.kind == TCH_LINE && f->mode == TM_PRESS && ((f->pl.arg >> 19) & TCHL_HOLD) && fm1_ms - f->t0 > 450u
            && iabs(f->x - f->x0) < 12 * 16 && iabs(f->y - f->y0) < 12 * 16) {   /* held still: to the line, OK held */
            uint32_t a = f->pl.arg;
            f->mode = TM_DONE;
            tch_j.on = 1; tch_j.stone = 0; tch_j.enc = (uint8_t)(a >> 9 & 7u); tch_j.ok = (uint8_t)(a >> 15 & 15u); tch_j.hold = 1;
            tch_j.target = (int16_t)(a & 255u); tch_j.tries = 0; tch_j.still = 0; tch_j.fing = (int8_t)i; tch_j.gen = tch_gen - 1; tch_j.last = -1;
        }
    }
    if (tch_j.on && tch_j.hold != 2 && tch_j.gen != tch_gen) {   /* a list: a detent a picture until the line is reached */
        int cur = tch_j.stone ? (scene == SC_ROOM && rm.focus == RI_MIX ? mx.sel : -1) : tc_line_sel(tch_j.enc);
        tch_j.gen = tch_gen;
        if (cur < 0 || tch_j.tries++ > 40) tch_j.on = 0;
        else if (cur == tch_j.target) {
            if (tch_j.ok != TCH_NOBTN) { if (tch_j.hold) { tc_hold(0, tch_j.ok, 1); tch_j.hold = 2; } else { tc_tap(0, tch_j.ok); tch_j.on = 0; } }
            else tch_j.on = 0;
        } else {
            if (cur == tch_j.last && ++tch_j.still > 3) tch_j.on = 0;   /* (it goes no further: the end of what may be chosen) */
            else { if (cur != tch_j.last) tch_j.still = 0; tch_j.last = (int16_t)cur; w_enc[tch_j.enc & 7u] += tch_j.stone ? 1 : (tch_j.target > cur ? 1 : -1); }
        }
    }
}

/* ---- from the page: a finger (or the mouse) down 0, moved 1, up 2, lost 3, at (x16, y16) in sixteenths of a pixel.
 * Answers what it landed on (its kind), 0 nothing, 255 between two things or a knob another finger turns */
EXPORT int32_t web_touch(int32_t pid, uint32_t ph, int32_t x16, int32_t y16)
{
    int32_t i;
    tch_fing_t *f = 0;
    for (i = 0; i < TCH_NF; i++) if (tch_f[i].on && tch_f[i].pid == pid) f = &tch_f[i];
    if (ph == 0u) {
        int j;
        if (f) tc_up(f, 1), f->on = 0;
        for (i = 0; i < TCH_NF && !f; i++) if (!tch_f[i].on) f = &tch_f[i];
        if (!f) return 0;
        j = tch_find(x16, y16);
        f->pid = pid; f->on = 1; f->dead = 0; f->x = f->x0 = f->lx = x16; f->y = f->y0 = f->ly = y16; f->t0 = fm1_ms;
        f->key = f->btn = -1;
        if (j < 0) { f->dead = 1; f->pl.kind = TCH_NONE; return j == -2 ? 255 : 0; }
        f->pl = tch_l[j];
        tc_down(f);
        return f->dead ? 255 : f->pl.kind;
    }
    if (!f) return 0;
    f->lx = f->x; f->ly = f->y; f->x = x16; f->y = y16;
    if (ph == 1u) { if (!f->dead) tc_move(f); return f->dead ? 255 : f->pl.kind; }
    if (!f->dead) tc_move(f);
    tc_up(f, ph == 3u);
    f->on = 0;
    return 0;
}
/* the places on the last picture, for the page (the pointer's shape, an outline under the mouse, the first tap shown):
 * how many, then x, y, w, h, kind of each */
static int16_t tch_out[1 + TCH_MAX * 5];
EXPORT int16_t *web_touch_places(void)
{
    int32_t i;
    tch_out[0] = (int16_t)tch_ln;
    for (i = 0; i < tch_ln; i++) { tch_out[1 + i * 5] = tch_l[i].x; tch_out[2 + i * 5] = tch_l[i].y; tch_out[3 + i * 5] = tch_l[i].w; tch_out[4 + i * 5] = tch_l[i].h; tch_out[5 + i * 5] = tch_l[i].kind; }
    return tch_out;
}
EXPORT uint32_t web_touch_gen(void) { return tch_gen; }
EXPORT uint32_t web_touch_arg(uint32_t i) { return i < (uint32_t)tch_ln ? tch_l[i].arg : 0u; }
/* (tests through the page) place i of the last picture: 0 x | y << 8 | w << 16 | h << 24 (each 0..255), 1 its kind |
 * how many places << 8, 2 its argument */
EXPORT uint32_t web_touch_pl(uint32_t i, uint32_t what)
{
    const tch_place_t *p = &tch_l[i < TCH_MAX ? i : 0];
    if (what == 1u) return (i < (uint32_t)tch_ln ? p->kind : 0u) | (uint32_t)tch_ln << 8;
    if (what == 2u) return i < (uint32_t)tch_ln ? p->arg : 0u;
    return (uint32_t)iclamp(p->x, 0, 255) | (uint32_t)iclamp(p->y, 0, 255) << 8 | (uint32_t)iclamp(p->w, 0, 255) << 16 | (uint32_t)iclamp(p->h, 0, 255) << 24;
}
/* (tests) straight to a screen, as the game itself would open it: 1 the jukebox's lamp, 2 the dish (a song again), 3
 * the scores board, 4 the dish's effects page, 5 the profile's card, 6 the upgrades, 7 HELLO, 8 UNDERSONG (the well),
 * 9 the room's settings, 10 HOW IT WORKS in the room, 11 the jukebox's lamp's hint page, 12 the cave, Rock at the well */
EXPORT void web_touch_goto(uint32_t n)
{
    if (n == 1u || n == 11u) { scene = SC_LAMP; lamp_reset(); if (n == 11u) { lp.hint = 1; lp.t = 0; } }
    else if (n == 2u) { scene = SC_DISH; dish_reset(1); }
    else if (n == 3u) sheet_open(SH_SCORES);
    else if (n == 4u) sheet_open(SH_FX);
    else if (n == 5u) { if (!pf_named()) { const char *s = "ROCKY"; int k; for (k = 0; s[k]; k++) pf.name[k] = s[k]; pf.name[k] = 0; pf.flags |= PF_NAMED; } pu_open(PU_CARD, 0); }
    else if (n == 6u) pu_open(PU_SHOP, 0);
    else if (n == 7u) { pu_open(PU_NAME, 0); pu.on = PU_HELLO; pu.t = 0; }
    else if (n == 8u) { to_cave(0); story = 4; scene = SC_DUO; duo_enter(); }
    else if (n == 9u && scene == SC_ROOM) rsm_open();
    else if (n == 10u && scene == SC_ROOM) rhat_call(RI_WALK);   /* (the Hat's list, as HOME held on the floor) */
    else if (n == 13u) { to_cave(0); story = 4; scene = SC_ADV; adv_open(0); }   /* (F8 stage 8) the advanced dish, empty */
    else if (n == 12u) { to_cave(0); story = 4; scene = SC_CAVE; cv.x = Q8(CV_WELL_X + 8); cv.y = cave_floor_q8(cv.x) - rock_rad(cv.th); cv.vx = cv.vy = 0; }
}
/* (tests) the game as a finger sees it: 0 the settings (on | the selected line << 8), 1 the profile's screen (which |
 * the name's place << 8 | its length << 16), 2 Rock on the course (x in pixels), 3 Rock in the cave (x), 4 the pool
 * (the stone in hand | levels << 8, four bits each), 5 the geode (its knobs: SPIN | WEIGHT << 8 ...), 6 the buttons
 * fingers hold, 7 CRYSTAL ROAD's notes caught, 8 the name's first four letters, 9 the room (which is open | EDIT << 8 |
 * the shell's speed << 16), 10 the keys fingers hold, 11 how far the geode's shell has turned (65536 a turn), 12 the pool's mutes (a bit each), 13 NIGHT BLOOM's first petal (its angle, 65536 a turn) | its rings << 24, 14 a lesson (its step | phase << 4 |
 * how much is done << 8 | the sheet << 20 | the steps done << 24), 15 the lamp's four rings (a byte each), 16 the dish
 * (stage | BPM << 4 | effect 1 << 16 | effect 4 << 20 | the lamp's hint page << 24 | the scene << 28), 24 the advanced dish (on | tab << 4 | track << 8 |
 * SONG's row << 12 | VOICE's row << 16 | bar << 20 | step << 24 | the cards << 28), 25 its tempo x 10 | swing << 16 | the track's TONE << 24, 17 a sheet (which |
 * its page << 8) and the profile's screens (which << 16 | the card's line << 20 | the shelf << 24), 18 JUICE WORKS (the first
 * two taps | the glasses down << 8 | the tickets << 16), 21 the well (its state | how far the bucket is down << 8), 20 UNDERSONG (this one's dial | state << 8 | game << 12 | the
 * list's line << 16 | the card's page << 20 | who is ready << 24 | the seat << 28), 19 the room (what is open | its settings << 8 | their line << 9 |
 * the quick mix << 13 | a lesson << 14 | HOW IT WORKS << 15 | its row << 16 | scatter << 22 | EDIT << 23 | the pool's menu
 * << 24 | the COUNT-IN << 25 (the METRONOME's place before F1) | the lesson's step << 27), 22 the keys' octave + 1 | UNDERSONG's emotes (a bit a seat
 * singing << 4, "yay!" << 8, their Rock seen drawn << 12) | the buttons lit << 16, 23 the keys lit (a bit a key) | the open
 * instrument's octave + 2 << 28 */
EXPORT uint32_t web_peek(uint32_t i)
{
    switch (i) {
    case 0: return mn.on | (uint32_t)mn.sel << 8 | (uint32_t)mn.about << 16 | (uint32_t)mn.sure << 20;
    case 1: return pu.on | (uint32_t)pu.cur << 8 | (uint32_t)pu.len << 16 | (uint32_t)(pf.flags & PF_NAMED ? 1 : 0) << 24;
    case 2: return (uint32_t)(G.r.x >> 8) | (uint32_t)G.phase << 24;
    case 3: return (uint32_t)(cv.x >> 8) | (uint32_t)(cv.y >> 8) << 16;
    case 4: return mx.sel | (uint32_t)rmx[0].lvl << 8 | (uint32_t)rmx[1].lvl << 12 | (uint32_t)rmx[2].lvl << 16 | (uint32_t)rmx[3].lvl << 20 | (uint32_t)rmx[mx.sel & 3u].pan << 24;
    case 5: return ri[RI_GEODE].k[0] | (uint32_t)ri[RI_GEODE].k[1] << 8 | (uint32_t)ri[RI_GEODE].k[2] << 16 | (uint32_t)ri[RI_GEODE].k[3] << 24;
    case 6: return tc_btn;
    case 10: return tc_keys;
    case 11: return (uint32_t)ge.theta & 0xFFFFu;
    case 13: { const nb_t *b = (const nb_t *)(const void *)mm_state;   /* (NIGHT BLOOM runs in the machines' frame since M2: its state is theirs) */
        return mm_cur() == &mm_machine_bloom ? (uint32_t)b->ang[0] | (uint32_t)b->rings << 24 : 0u; }
    case 14: return (uint32_t)tp.step | (uint32_t)tp.phase << 4 | (uint32_t)iclamp(tp.prog, 0, 4095) << 8 | (uint32_t)sh.on << 20 | tp.done << 24;
    case 15: return (uint32_t)lp.pos[0] | (uint32_t)lp.pos[1] << 8 | (uint32_t)lp.pos[2] << 16 | (uint32_t)lp.pos[3] << 24;
    case 16: return (uint32_t)ds.stage | (uint32_t)imin(ds.bpm, 4095) << 4 | (uint32_t)take_fx[0] << 16 | (uint32_t)take_fx[3] << 20 | (uint32_t)(lp.hint ? 1 : 0) << 24 | (uint32_t)scene << 28;
    case 17: return (uint32_t)sh.on | (uint32_t)sh.scroll << 8 | (uint32_t)pu.on << 16 | (uint32_t)pu.sel << 20 | (uint32_t)pu.cat << 24;
    case 18: { const jw_t *j = (const jw_t *)(const void *)mm_state;   /* (JUICE WORKS runs in the machines' frame since M3: its state is theirs) */
        uint32_t v = mm_cur() == &mm_machine_juice ? (uint32_t)j->valve[0] | (uint32_t)j->valve[1] << 4 | (uint32_t)(j->has[0] | j->has[1] << 1 | j->has[2] << 2 | j->has[3] << 3) << 8 : 0u;
        return v | (uint32_t)pf.tickets << 16; }
    case 19: return (uint32_t)rm.focus | (uint32_t)rsm.on << 8 | (uint32_t)rsm.row << 9 | (uint32_t)rq.on << 13 | (uint32_t)rhat.on << 14 | (uint32_t)(rhat.on && rhat.st == RHS_LIST) << 15 | (uint32_t)rhat.row << 16 | (uint32_t)rm.menu << 22 | (uint32_t)rm.edit << 23 | (uint32_t)mx.menu << 24 | (uint32_t)(rset.countin & 1u) << 25 | (uint32_t)(rhat.page & 15) << 27;
    case 20: { int k; uint32_t v = (uint32_t)du.dial[du.seat & 3u] | (uint32_t)du.state << 8 | (uint32_t)du.mission << 12 | (uint32_t)du.cur << 16 | (uint32_t)du.page << 20; for (k = 0; k < 2; k++) v |= (uint32_t)(du.ready[k] ? 1 : 0) << (24 + k); return v | (uint32_t)(du.seat & 3u) << 28; }
    case 21: return (uint32_t)cv.wl | (uint32_t)cv.low << 8;
    case 22: { int k; uint32_t v = (uint32_t)(kb_oct + 1) | (uint32_t)du.emo_seen << 12 | (led_btn_now & 0xFFFFu) << 16;
        for (k = 0; k < 4; k++) v |= (uint32_t)(du.emo_t[k] > 0) << (4 + k) | (uint32_t)du.emo_k[k] << (8 + k); return v; }
    case 23: return (led_key_now & 0x7FFFFFFu) | (uint32_t)(ri[rm.focus & 3u].oct + 2) << 28;
    case 12: return (uint32_t)(rmx[0].mute | rmx[1].mute << 1 | rmx[2].mute << 2 | rmx[3].mute << 3);
    case 30: return (uint32_t)mxl[0] | (uint32_t)mxl[1] << 4 | (uint32_t)mxl[2] << 8 | (uint32_t)mxl[3] << 12 | (uint32_t)(sy_ear ? 1 : 0) << 16
                  | (uint32_t)mn.mix << 17 | (uint32_t)story << 20 | (uint32_t)scene << 24;   /* (2026-12-01) the SOUND MIXER, the story, the scene */
    case 31: return (uint32_t)(cv.camx >> 8) & 0xFFFFu;   /* (2026-12-01) the cave's camera: where Rock comes out of the music room */
    case 32: return (uint32_t)idl.ph | (uint32_t)idl.quiet << 8;   /* (0.32) HATS ON: where the Hat is (IDL_...) | ms of nothing << 8 */
    case 7: return (uint32_t)(mc.which == MACH_MM && mm_cur() == &mm_machine_road ? ((const rd_t *)mm_state)->hits : 0) | (uint32_t)gh_mode << 16 | (uint32_t)(mus_track % JUKE_N) << 20;   /* (CRYSTAL ROAD's notes caught: its RAM, road.c) */
    case 8: return (uint32_t)(uint8_t)pu.buf[0] | (uint32_t)(uint8_t)pu.buf[1] << 8 | (uint32_t)(uint8_t)pu.buf[2] << 16 | (uint32_t)(uint8_t)pu.buf[3] << 24;
    case 9: return (uint32_t)rm.focus | (uint32_t)(rm.edit ? 1 : 0) << 8 | (uint32_t)ge.omega << 16;
    case 24: return (uint32_t)(scene == SC_ADV) | (uint32_t)adv.tab << 4 | (uint32_t)adv.trk << 8 | (uint32_t)adv.srow << 12 | (uint32_t)adv.row << 16
                    | (uint32_t)adv.bar << 20 | (uint32_t)(adv.step & 15u) << 24 | (uint32_t)(adv.help ? 1 : 0) << 28;   /* (F8 stage 8) the advanced dish */
    case 25: return (uint32_t)av.bpm10 | (uint32_t)av.head[2] << 16 | (uint32_t)av.set[adv.trk][7] << 24;   /* ... its tempo, swing, the track's TONE */
    }
    return 0;
}
