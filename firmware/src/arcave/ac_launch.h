/* SPDX-License-Identifier: GPL-3.0-only */
/* THE LAUNCHER (docs/LAUNCHER.md; the pitch: docs/music-room-proposals/launcher/README.md). The music room's one
 * shared loop and its stepping stones made over: an instrument is LIVE (its world generating) or plays a SLAB (a take
 * of its own hits, its world stone and still), never both.
 *
 *   the last bars   every instrument's hits as they are heard live (rm_hit; held sounds with their length) go into
 *                   one ring of LCH_RN hits, the four together: about five bars of the room at its busiest by default
 *   slots           four slots an instrument; in ALL FOUR the bottom row's sixteen keys are the sixteen slots, four
 *                   to an instrument in the boxes' order (ROOTS 1-4, THE GEODE 5-8, MUSHROOM RACK 9-12, CRYSTAL SEAM 13-16).
 *                   A key acts as it is let go; held a second it opens its slab (stage 4)
 *   keeping         REC in ALL FOUR: KEEP LAST n BARS, PICK A SLOT (PRESETS: n 1, 2, 4); a key keeps the last n whole
 *                   bars of its instrument, ending at the last bar line passed, as a slab. A hit less than a 32nd
 *                   before the slab's end belongs to its start (the same note already there: dropped). A full slot
 *                   asks once, KEEP OVER IT?; the key again says yes. REC held with a key: that slot cleared
 *   launching       a slab's key: on the next bar line (or beat, or at once: WHEN TO SWITCH in the room's settings)
 *                   its instrument turns to stone and the slab plays round through its own voices. The same key: live
 *                   again on the next bar line. Another slot of the same instrument: that one. An empty slot: a blip
 *   ambers          REC twice: KEEP AN AMBER, PICK A SLOT: a key keeps its instrument's knobs and settings as they are
 *                   (LX_AMB bytes). Its key: on the next switch the knobs travel there over one bar; the instrument
 *                   is (or goes) live. A knob turned while they travel: that knob stays where it is put
 *   scenes          the top row's eleven keys: held a second, a scene keeps what all four do now (each one's slab
 *                   playing, or the amber it last went to, or live); a tap brings all four there at the next switch.
 *                   A scene does not keep the pool's mix
 *   the editor      a slab's key held and EDIT: the slab on a screen of its own (docs/LAUNCHER.md, THE SLAB EDITOR).
 *                   KNOB 1 and 2 move its start and end, as far as a beat outside what was kept (a slab keeps a beat
 *                   either side of it, its margins, not heard), KNOB 3 slides it along, KNOB 4 VARIANCE (each pass a
 *                   little different), ALGORITHM shifts it round by a 16th, PRESETS moves it up or down the scale, EDIT
 *                   its speed, SELECT a hit and PLAY drops it (or takes it back); OCT- undoes, OCT+ redoes (3 steps).
 *                   REC held a second CLEAR THE SLOT. Each change is heard at once if it plays. HOME: done
 *   the save        the slots live in the bytes the old loop had in the room's part of the save (room_save_t from
 *                   loop_n, 1,538 B: LCH_PX), packed 5 B a hit; the same on the FM-1 and in the browser. When they
 *                   are full a keep is refused and says how many hits would fit
 * Knobs of an instrument that plays a slab change its world underneath (heard when it comes back) and do not wake it.
 * In a shared room (ac_roomnet.h) the launcher rests: every instrument is live, the slots are kept for later. */

#define LCH_QUANT 0                              /* 1: kept hits tidied to the nearest sixteenth; 0: as they were heard */
#define LCH_RN 512                               /* the last bars: hits of the four together (FM-1 and browser alike) */
#define LCH_PX 1538                              /* the slots' bytes: room_save_t from loop_n (2 + 256 x 6) */
#define LX_VER 1u                                /* the slots' format (lch_px[0]) */
#define LX_SCN 4                                 /* lch_px[4..25]: the eleven scenes, 2 B each (stage 2) */
#define LX_TAB 26                                /* lch_px[26..73]: the sixteen slots, 3 B each: type | n hi << 2, n lo, length in 16ths */
#define LX_DAT 74                                /* the slabs and ambers, in slot order */
#define LX_HIT 5                                 /* a slab's hit, packed */
#define LX_AMB 25                                /* an amber (stage 2) */
#define LCH_FLAM 12u                             /* a 32nd: a hit this close before the end belongs to the start */
#define LCH_HOLD_MS 1000                         /* a scene's key held this long: kept; a slot's: let go, it does nothing */
#define LCH_MG TICKS_BEAT                        /* a slab's margins: kept either side of it, not heard (its hits there have
                                                    t >= its length: after it L + x, before it L + LCH_MG + x) */
#define LCH_UNDO 3                               /* the editor's steps back (and forward) */
#define LCH_DROPN ((LCH_PX - LX_DAT) / LX_HIT / 8 + 1)
#define LCH_HELD 0xFFFFu                         /* (a ring's held sound not yet let go) */
#define LCH_NONE 255
enum { LT_EMPTY, LT_SLAB, LT_AMBER };
typedef struct { uint16_t t, len; uint8_t ik, deg, vel, sq; } lph_t;
typedef struct { int16_t s0, s1, sh; int8_t tr, sp, var; uint8_t drop[LCH_DROPN]; } led_t;   /* the editor's changes: start, end
                                                    (16ths of the slab as opened; -4 .. its length + 4), shift, scale, speed, variance, hits dropped */   /* a hit: t the tick heard (ring, mod 65536)
                                                    or the place in the slab; len ticks held (0: a hit); vel 0: empty */
static struct {
    uint8_t off;                                 /* 1: the launcher is off (tests of the room as before: NOLAUNCH) */
    uint8_t cur[RI_N], want[RI_N], del[RI_N];    /* 0 live, 1..4 the slab of that slot playing; want: at the next switch
                                                    (LCH_NONE: nothing waits); del: a slot cleared while it played */
    uint16_t wq[RI_N], td[RI_N];                 /* the switch each waits for: ticks (TICKS_BAR, TICKS_BEAT, 1); an amber's travel, ticks */
    uint8_t keep, n, over, rec_used;             /* keeping: on; bars to keep; a full slot's key pressed once (+1) */
    uint8_t kd, kheld;                           /* a slot's key down (+1), held past LCH_HOLD_MS */
    int32_t kt;                                  /* how long it is down */
    uint32_t start[RI_N];                        /* the tick its slab began on */
    uint32_t lost[RI_N];                         /* the newest tick of a hit the ring let go before its time (0: none) */
    uint16_t rh, said;                           /* the ring's next place; (tests) */
    uint8_t amb[RI_N];                           /* the amber it last went to (slot + 1; 0: none, or a knob moved since) */
    uint8_t sd, sheld, scur;                     /* a scene's key down (+1), held past LCH_HOLD_MS; the last scene brought (+1) */
    int32_t st_ms;                               /* how long that key is down */
    struct { uint8_t on, from[LX_AMB], to[LX_AMB], k[4]; uint32_t t0, dur; } tr[RI_N];   /* knobs travelling to an amber */
    int8_t pbar;                                 /* THE PATH: the bar of it playing (-1: none yet) */
    uint8_t pgo, ovr[RI_N];                      /* it starts at the next bar line; a hand's launch overrules it (until its next change there) */
    uint8_t wr, wbar, rheld;                     /* writing it: 1 waiting for its first bar line, 2 writing; bars written; REC held long (it started) */
    int32_t rec_ms;                              /* how long REC is held */
    uint32_t wstart, ambat[RI_N];                /* the bar line writing starts on; the tick each last went to an amber */
    struct { uint8_t on, s, n, cur, rheld, nu, nr, lastc; uint16_t len16, olen; led_t e, u[LCH_UNDO], r[LCH_UNDO]; int32_t rec_ms, ch_ms; } ed;   /* a slab
                                                    opened: slot, its hits as opened (lch_eo), the hit chosen, the changes; the steps to undo and redo */
#ifdef DINGHY_HOST
    uint32_t steps[RI_N];                        /* (tests) each world's 10 ms steps: frozen, it does not step */
#endif
} lch = {0, {0}, {LCH_NONE, LCH_NONE, LCH_NONE, LCH_NONE}, {0}, {TICKS_BAR, TICKS_BAR, TICKS_BAR, TICKS_BAR}, {TICKS_BAR, TICKS_BAR, TICKS_BAR, TICKS_BAR}, 0, 2};
static lph_t lch_ring[LCH_RN] AC_POOL;
static uint8_t lch_px[LCH_PX];                   /* the slots, as the save keeps them */
static uint8_t lch_eo[LCH_PX - LX_DAT] AC_POOL;          /* a slab opened: its hits as they were when it was opened */

static int lch_on(void)
{
#ifdef DINGHY_HOST
    static int8_t env = -1;
    if (env < 0) env = getenv("NOLAUNCH") ? 1 : 0;
    if (env) return 0;
#endif
    return !lch.off && !rn_act();
}
static int lch_stone(int inst)
{
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 3
    return 0;                                    /* (mutant 3: the live world heard under its slab) */
#endif
    return lch_on() && inst < RI_N && lch.cur[inst];
}
static uint32_t lch_now(void) { return rm.tq8 >> 8; }
static void lch_say(const char *a, const char *b) { rm_say(a, b); }
static const char *lch_sname(int i, int j)       /* "THE GEODE 2": instrument i's slot j (rm_say copies it at once) */
{
    static char b[18];
    int c = 0;
    const char *x = RD[i]->name;
    while (*x && c < 14) b[c++] = *x++;
    b[c++] = ' '; b[c++] = (char)('1' + j); b[c] = 0;
    return b;
}

/* ---------------------------------------------------------------- the slots' bytes */
static int lx_type(int s) { return lch_px[LX_TAB + s * 3] & 3; }
static int lx_n(int s) { return (lch_px[LX_TAB + s * 3] >> 2 & 3) << 8 | lch_px[LX_TAB + s * 3 + 1]; }
static int lx_len16(int s) { return lch_px[LX_TAB + s * 3 + 2]; }
static int lx_var(int s) { return lch_px[LX_TAB + s * 3] >> 4 & 7; }   /* VARIANCE 0..7 (the table's spare bits; 0 in older saves) */
static uint32_t lx_ticks(int s) { return (uint32_t)lx_len16(s) * TICKS_STEP; }
static int lx_size(int s) { int t = lx_type(s); return t == LT_SLAB ? lx_n(s) * LX_HIT : t == LT_AMBER ? LX_AMB : 0; }
static int lx_at(int s) { int k, o = LX_DAT; for (k = 0; k < s; k++) o += lx_size(k); return o; }
static int lx_used(void) { return lx_at(16); }
static int lx_free(void) { return LCH_PX - lx_used(); }
static void lx_set(int s, int type, int n, int len16)
{
    uint8_t *e = &lch_px[LX_TAB + s * 3];
    e[0] = (uint8_t)(type | (n >> 8 & 3) << 2); e[1] = (uint8_t)n; e[2] = (uint8_t)len16;
}
static void lx_clear(int s)                      /* its record out, the ones after it moved down */
{
    int o = lx_at(s), z = lx_size(s), u = lx_used(), k;
    for (k = o; k + z < u; k++) lch_px[k] = lch_px[k + z];   /* (the FM-1 has no memmove) */
    for (k = u - z; k < u; k++) lch_px[k] = 0;
    lx_set(s, LT_EMPTY, 0, 0);
}
static uint8_t *lx_make(int s, int type, int n, int len16)   /* room made for it (the slot cleared first); 0: no room */
{
    int o, z, u, k;
    lx_clear(s);
    z = type == LT_SLAB ? n * LX_HIT : LX_AMB;
    if (z > lx_free()) return 0;
    o = lx_at(s); u = lx_used();
    for (k = u - 1; k >= o; k--) lch_px[k + z] = lch_px[k];
    lx_set(s, type, n, len16);
    return &lch_px[o];
}
static void lx_put(uint8_t *p, const lph_t *h)    /* a hit packed: t 11 bits, length 7 (12 ticks), kind 4, degree 6, velocity 6, size 3, quality 3 */
{
    uint32_t t = h->t & 2047u, lq = h->len ? (uint32_t)iclamp(((int32_t)h->len + 6) / 12, 1, 127) : 0u, kind = h->ik & 15u, deg = (uint32_t)imin(h->deg, 63);
    uint32_t v = (uint32_t)iclamp((h->vel + 2) >> 2, 1, 63), sz = h->sq >> 4 & 7u, q = h->sq & 7u;
    p[0] = (uint8_t)t; p[1] = (uint8_t)(t >> 8 | (lq & 31u) << 3); p[2] = (uint8_t)(lq >> 5 | kind << 2 | (deg & 3u) << 6);
    p[3] = (uint8_t)(deg >> 2 | (v & 15u) << 4); p[4] = (uint8_t)(v >> 4 | sz << 2 | q << 5);
}
static void lx_get(const uint8_t *p, int inst, lph_t *h)
{
    uint32_t lq = (uint32_t)(p[1] >> 3) | (uint32_t)(p[2] & 3u) << 5;
    h->t = (uint16_t)(p[0] | (p[1] & 7u) << 8); h->len = (uint16_t)(lq * 12u); h->ik = (uint8_t)(inst << 4 | (p[2] >> 2 & 15u));
    h->deg = (uint8_t)(p[2] >> 6 | (p[3] & 15u) << 2); h->vel = (uint8_t)((p[3] >> 4 | (p[4] & 3u) << 4) << 2); h->sq = (uint8_t)((p[4] >> 2 & 7u) << 4 | p[4] >> 5);
}
static void lx_hit(int s, int k, lph_t *h) { lx_get(&lch_px[lx_at(s) + k * LX_HIT], s / 4, h); }
static int lch_full(int i, int j) { return lx_type(i * 4 + j) != LT_EMPTY; }
static void lx_reset(void)                       /* no slots, nothing kept: as a room new */
{
    int k;
    for (k = 0; k < LCH_PX; k++) lch_px[k] = 0;
    lch_px[0] = LX_VER; lch_px[1] = 1;           /* (keep 2 bars) */
    for (k = LX_SCN; k < LX_TAB; k++) lch_px[k] = 0xFF;   /* (no scenes) */
}

static void lch_let_all(int inst, int slab);
static void lch_log_state(int i, uint32_t at);
static void lch_write_end(void);
static void lch_path_bar_line(uint32_t B);
static void lch_write_bar_line(uint32_t B);
static void lch_path_start(void);
#define AR_SLOT(v) ((v) & 7u)                    /* THE PATH's cell (ar.st, ac_hall.h): its slot (0: water), */
#define AR_JUMP 0x40u                            /* and a drop that jumps (else it glides) */
/* ---------------------------------------------------------------- ambers: an instrument's knobs and settings */
#define LCH_AMBER 0xFD20u                        /* (an amber's colour) */
static void lx_amb_from(int i, uint8_t *a)       /* what an amber keeps of instrument i, as it is now */
{
    const rinst_t *r = &ri[i];
    int k;
    for (k = 0; k < 4; k++) { a[k] = r->k[k]; a[4 + k] = r->lfo[k]; a[8 + k] = r->env[k]; a[12 + k] = r->sq[k]; a[16 + k] = r->ar[k]; }
    a[20] = r->lfo_rate; a[21] = r->lfo_on; a[22] = r->arp; a[23] = r->seq; a[24] = (uint8_t)(r->oct + 2);
}
static void lx_amb_to(int i, const uint8_t *a, int k20)   /* back into instrument i (k20: the twenty that travel too, else only the five that switch) */
{
    rinst_t *r = &ri[i];
    const rdesc_t *d = RD[i];
    static const uint8_t AM[4] = {3, 3, 3, 1};
    int k;
    if (k20) for (k = 0; k < 4; k++) {
        r->k[k] = (uint8_t)imin(a[k], d->kmax[k]); r->lfo[k] = (uint8_t)imin(a[4 + k], 8); r->env[k] = (uint8_t)imin(a[8 + k], 8);
        r->sq[k] = (uint8_t)imin(a[12 + k], d->sqmax[k]); r->ar[k] = (uint8_t)imin(a[16 + k], AM[k]);
    }
    r->lfo_rate = (uint8_t)(a[20] % 6u); r->lfo_on = a[21] & 1u; r->arp = a[22] & 1u; r->seq = a[23] & 1u; r->oct = (int8_t)iclamp((int32_t)a[24] - 2, -2, 2);
}
/* knobs travelling: each step, the twenty that travel part of the way; there at the end. A knob moved by hand meanwhile
   is let be (and the amber no longer what it is at) */
static void lch_travel(int i)
{
    uint8_t a[LX_AMB];
    uint32_t now = lch_now(), p;
    int k;
    if (!lch.tr[i].on) return;
    for (k = 0; k < 4; k++) if (ri[i].k[k] != lch.tr[i].k[k]) { lch.tr[i].from[k] = lch.tr[i].to[k] = ri[i].k[k]; lch.amb[i] = 0; }   /* (turned by hand) */
    p = lch.tr[i].dur ? imin((int32_t)((now - lch.tr[i].t0) * 256u / lch.tr[i].dur), 256) : 256;
    lx_amb_from(i, a);
    for (k = 0; k < 20; k++) a[k] = (uint8_t)((lch.tr[i].from[k] * (256 - (int32_t)p) + lch.tr[i].to[k] * (int32_t)p + 128) / 256);
    lx_amb_to(i, a, 1);
    for (k = 0; k < 4; k++) lch.tr[i].k[k] = ri[i].k[k];
    if (p >= 256) {
        lch.tr[i].on = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  LP amber: %s there at tick %u, knobs %u %u %u %u\n", fm1_ms, RD[i]->name, (unsigned)now, ri[i].k[0], ri[i].k[1], ri[i].k[2], ri[i].k[3]);
#endif
    }
}
static void lch_go_amber(int i, int j, uint32_t at, uint32_t dur)   /* the knobs start for slot j's amber at tick at, there dur ticks on */
{
    const uint8_t *a = &lch_px[lx_at(i * 4 + j)];
    int k;
    lx_amb_from(i, lch.tr[i].from);
    for (k = 0; k < LX_AMB; k++) lch.tr[i].to[k] = a[k];
    for (k = 0; k < 4; k++) lch.tr[i].k[k] = ri[i].k[k];
    lx_amb_to(i, a, 0);                          /* (what switches, at once) */
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 6
    dur = 0;                                     /* (mutant 6: an amber jumps, never travels) */
#endif
    lch.tr[i].t0 = at; lch.tr[i].dur = dur; lch.tr[i].on = 1; lch.amb[i] = (uint8_t)(j + 1); lch.ambat[i] = at;
#ifdef DINGHY_HOST
    printf("%6u ms  LP amber: %s to slot %d from tick %u over %u ticks, knobs %u %u %u %u -> %u %u %u %u\n", fm1_ms, RD[i]->name, j + 1, (unsigned)at, (unsigned)dur,
           lch.tr[i].from[0], lch.tr[i].from[1], lch.tr[i].from[2], lch.tr[i].from[3], a[0], a[1], a[2], a[3]);
#endif
    lch_travel(i);
}
/* an amber kept into slot j of instrument i; 1: kept */
static int lch_keep_amber(int i, int j)
{
    uint8_t *p;
    if (LX_AMB > lx_free() + lx_size(i * 4 + j)) { lch_say("SLOTS FULL:", "CLEAR ONE (REC HELD + KEY)"); snd_ui(55); return 0; }
    if (lch.want[i] == j + 1) lch.want[i] = LCH_NONE;
    if (lch.cur[i] == j + 1) { lch_let_all(i, 1); lch.cur[i] = 0; lch_log_state(i, lch_now()); }   /* (its slab playing: kept over, so live at once) */
    p = lx_make(i * 4 + j, LT_AMBER, 0, 0);
    lx_amb_from(i, p);
    lch.amb[i] = (uint8_t)(j + 1);
    lch_say("AMBER KEPT:", lch_sname(i, j));
#ifdef DINGHY_HOST
    printf("%6u ms  LP kept an amber: %s slot %d, knobs %u %u %u %u, %d B free\n", fm1_ms, RD[i]->name, j + 1, p[0], p[1], p[2], p[3], lx_free());
#endif
    snd_ui(88);
    return 1;
}

/* ---------------------------------------------------------------- the last bars */
/* a hit heard live, into the ring; returns its place + 1 (0: not kept) */
static int lch_take(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, int held)
{
    lph_t *e;
    int i;
    if (!lch_on() || inst >= RI_N || lch.cur[inst]) return 0;
    i = lch.rh; lch.rh = (uint16_t)((i + 1) % LCH_RN);
    e = &lch_ring[i];
    if (e->vel && (uint16_t)(lch_now() - e->t) < 6u * TICKS_BAR) {   /* (a hit still wanted let go: what is older is no longer whole) */
        uint32_t at = lch_now() - (uint16_t)(lch_now() - e->t);
        if (at > lch.lost[e->ik >> 4]) lch.lost[e->ik >> 4] = at;
    }
    e->t = (uint16_t)lch_now(); e->len = held ? LCH_HELD : 0; e->ik = (uint8_t)(inst << 4 | (kind & 15)); e->deg = (uint8_t)iclamp(deg, 0, 40);
    e->vel = (uint8_t)iclamp(vel, 1, 255); e->sq = (uint8_t)(iclamp(size, 0, 7) << 4 | iclamp(qual, 0, 7));
    return i + 1;
}
/* a held sound in the ring let go: its length */
static void lch_let(int inst, int at, uint16_t t0)
{
    lph_t *e;
    if (!at || inst >= RI_N) return;
    e = &lch_ring[at - 1];
    if (e->vel && e->t == t0 && (e->ik >> 4) == inst && e->len == LCH_HELD) e->len = (uint16_t)imax(1, (int32_t)(uint16_t)(lch_now() - t0));
}
/* every bar line: what is older than six bars is forgotten (so a tick counted mod 65536 never comes round again) */
static void lch_age(void)
{
    int k;
    for (k = 0; k < LCH_RN; k++) { lph_t *e = &lch_ring[k]; if (e->vel && (uint16_t)(lch_now() - e->t) > 6u * TICKS_BAR) e->vel = 0; }
}

/* ---------------------------------------------------------------- keeping a slab */
static char *lch_end(char *b) { while (*b) b++; return b; }
static char *lch_cat(char *b, const char *x) { while (*x) *b++ = *x++; *b = 0; return b; }   /* (b's end after it) */
static void lch_num(char *b, int v) { char t[6]; int n = 0, m = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 5); while (n) b[m++] = t[--n]; b[m] = 0; }
/* a ring's hit in a slab's margins (the beat before st, if pre; the beat after end, as far as now): its place there + 1, else 0 */
static int lch_mg(const lph_t *e, uint32_t st, uint32_t end, uint32_t now, int pre)
{
    uint32_t L = end - st, b = (uint16_t)(e->t - (uint16_t)(st - LCH_MG)), a = (uint16_t)(e->t - (uint16_t)end);
    if (pre && b < LCH_MG) return (int)(L + LCH_MG + b) + 1;
    if (a < LCH_MG && a < now - end) return (int)(L + a) + 1;
    return 0;
}
/* the last nb whole bars of inst from the ring, as a slab into slot s; 1: kept */
static int lch_keep(int inst, int j)
{
    uint32_t now = lch_now(), end = now - now % TICKS_BAR, st, L;
    int k, n = 0, nb = lch.n, m, s = inst * 4 + j, w, mg = 0, pre;
    uint8_t *p;
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 4
    end -= TICKS_BAR;                            /* (mutant 4: a bar too early) */
#endif
    if (lch.cur[inst]) { lch_say("PLAYING A SLAB:", "NOTHING LIVE TO KEEP"); snd_ui(55); return 0; }
    if (lch.lost[inst] && lch.lost[inst] + (uint32_t)nb * TICKS_BAR >= end) {   /* the ring could not hold all of it: the whole bars it has */
        m = lch.lost[inst] >= end ? 0 : (int)((end - lch.lost[inst] - 1u) / TICKS_BAR);
        nb = m >= 4 ? 4 : m >= 2 ? 2 : m;
        if (!nb) { lch_say("TOO BUSY TO REMEMBER:", "NOT EVEN A WHOLE BAR"); snd_ui(55); return 0; }
    }
    L = (uint32_t)nb * TICKS_BAR; st = end - L;
    pre = !lch.lost[inst] || lch.lost[inst] < st - LCH_MG;   /* (the beat before it whole in the ring: kept as its margin) */
    for (k = 0; k < LCH_RN; k++) { const lph_t *e = &lch_ring[k]; if (e->vel && (e->ik >> 4) == inst) { if ((uint16_t)(e->t - (uint16_t)st) < L) n++; else if (lch_mg(e, st, end, now, pre)) mg++; } }
    if (!n) { lch_say("NOTHING HEARD", nb == 1 ? "IN THE LAST BAR" : "IN THOSE BARS"); snd_ui(55); return 0; }
    if (n > 1000) n = 1000;
    w = lx_size(s);
    if ((n + mg) * LX_HIT > lx_free() + w || n + mg > 1023) mg = 0;   /* (no room for the margins: the slab without them) */
    if (n * LX_HIT > lx_free() + w) {
        static char b[40];
        int fit = (lx_free() + w) / LX_HIT;
        char *e;
        lch_num(b, n); e = lch_cat(lch_end(b), " "); e = lch_cat(e, "HITS"); e = lch_cat(e, ", ");
        lch_num(e, fit); e = lch_end(e); e = lch_cat(e, " "); lch_cat(e, "FIT");
        lch_say("SLOTS FULL:", b); snd_ui(55);
#ifdef DINGHY_HOST
        printf("%6u ms  LP full: %s slot %d wants %d hits, room for %d\n", fm1_ms, RD[inst]->name, j + 1, n, fit);
#endif
        return 0;
    }
    if (lch.cur[inst] == j + 1 || lch.want[inst] == j + 1) { lch.want[inst] = LCH_NONE; }
    p = lx_make(s, LT_SLAB, n + mg, (int)(L / TICKS_STEP));
    n = 0;
    for (k = 0; k < LCH_RN; k++) {                /* oldest first: the ring from its next place round */
        const lph_t *e = &lch_ring[(lch.rh + k) % LCH_RN];
        uint32_t off = (uint16_t)(e->t - (uint16_t)st), len;
        lph_t h;
        int q, dup = 0, g;
        if (!e->vel || (e->ik >> 4) != inst || n >= lx_n(s)) continue;
        if (off >= L) {                          /* (its margins: a beat before and after, not heard) */
            if (!mg || !(g = lch_mg(e, st, end, now, pre))) continue;
            h = *e; h.t = (uint16_t)(g - 1); h.len = e->len == LCH_HELD ? (uint16_t)LCH_MG : (uint16_t)imin(e->len, 1524);
            lx_put(p + n * LX_HIT, &h); n++;
            continue;
        }
        len = e->len == LCH_HELD ? L - off : (uint32_t)imin(e->len, (int32_t)(L - off));   /* (a held sound crossing the cut: cut at the slab's end) */
#if LCH_QUANT || (defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 5)
        off = (off + TICKS_STEP / 2u) / TICKS_STEP * TICKS_STEP % L;
#endif
        if (L - off < LCH_FLAM) {                /* (a 32nd before the cut: the next bar's, so at the start) */
            off = 0;
            if (len) len = imin(len, L);
            for (q = 0; q < n; q++) { lph_t o; lx_get(p + q * LX_HIT, inst, &o); if (o.t < LCH_FLAM && (o.ik & 15u) == (e->ik & 15u) && o.deg == e->deg) dup = 1; }
            if (dup) continue;
        }
        h = *e; h.t = (uint16_t)off; h.len = (uint16_t)len;
        lx_put(p + n * LX_HIT, &h); n++;
    }
    if (n < lx_n(s)) {                           /* (some dropped at the start: the record made shorter) */
        int u = lx_used(), o = (int)(p - lch_px) + n * LX_HIT, z = (lx_n(s) - n) * LX_HIT;
        for (k = o; k + z < u; k++) lch_px[k] = lch_px[k + z];
        for (k = u - z; k < u; k++) lch_px[k] = 0;
        lx_set(s, LT_SLAB, n, (int)(L / TICKS_STEP));
    }
#ifdef DINGHY_HOST
    printf("%6u ms  LP kept %s slot %d at tick %u: %u bars, ticks %u..%u, %d hits, %d B free\n", fm1_ms, RD[inst]->name, j + 1, (unsigned)now, (unsigned)nb, (unsigned)st, (unsigned)end, n, lx_free());
    for (k = 0; k < n; k++) { lph_t h; lx_hit(s, k, &h);
        printf("%6u ms  LP slab %d %d: off %u kind %u deg %u vel %u size %u qual %u len %u\n", fm1_ms, inst, j + 1, (unsigned)h.t, (unsigned)(h.ik & 15u), (unsigned)h.deg, (unsigned)h.vel, (unsigned)(h.sq >> 4), (unsigned)(h.sq & 7u), (unsigned)h.len); }
#endif
    if (nb != lch.n) lch_say(nb == 1 ? "BUSY: ONLY 1 BAR KEPT:" : "BUSY: ONLY 2 BARS KEPT:", lch_sname(inst, j));
    else lch_say(nb == 1 ? "1 BAR KEPT AS A SLAB:" : nb == 2 ? "2 BARS KEPT AS A SLAB:" : "4 BARS KEPT AS A SLAB:", lch_sname(inst, j));
    snd_ui(84);
    return 1;
}

/* ---------------------------------------------------------------- playing */
/* the held sounds of inst let go now (it turns to stone; or its slab stops) */
static void lch_let_all(int inst, int slab)
{
    int k;
    for (k = 0; k < RHO_N; k++) { rhold_t *s = &rhold[k]; if (s->on && s->inst == inst && (slab ? s->end != 0 : s->end == 0)) rhold_let(s, (uint32_t)rm.sub); }
}
/* the slab of inst, the part of it between absolute ticks a (not) and b (heard) */
static void lch_play(int inst, uint32_t a, uint32_t b, uint32_t step)
{
    int s = inst * 4 + lch.cur[inst] - 1, k, n, v;
    uint32_t L, pass;
    int32_t ra, rb, am, bm;
    const uint8_t *p;
    if (lch.cur[inst] < 1 || lx_type(s) != LT_SLAB || !ri[inst].run) return;
    L = lx_ticks(s); n = lx_n(s); p = &lch_px[lx_at(s)]; v = lx_var(s);
    if (!L) return;
    ra = (int32_t)(a - lch.start[inst]); rb = (int32_t)(b - lch.start[inst]);
    if (rb < 0 || rb <= ra) return;
    am = ra < 0 ? -1 : (int32_t)((uint32_t)ra % L); bm = (int32_t)((uint32_t)rb % L);
    if (rb - ra >= (int32_t)L) am = bm;          /* (a whole pass in one step: never, but then once round) */
    pass = (uint32_t)rb / L;
    for (k = 0; k < n; k++) {
        lph_t h;
        int32_t o;
        lx_get(p + k * LX_HIT, inst, &h);
        o = h.t;
        if ((uint32_t)o >= L) continue;          /* (its margins: not heard) */
        if (v) {                                 /* VARIANCE: each pass a little different, the same pass the same */
            uint32_t r = (pass - (am > bm && o > am)) * 2654435761u ^ (uint32_t)(k * 40503 + s * 131);
            r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
            if ((int32_t)(r & 255u) < v * 5) continue;   /* (left out now and then) */
            o = (int32_t)(((uint32_t)o + L + (uint32_t)((int32_t)(r >> 8 & 15u) - 8) * (uint32_t)v / 4u) % L);
            h.vel = (uint8_t)iclamp(h.vel + ((int32_t)(r >> 12 & 63u) - 32) * v / 8, 1, 255);
            if (v > 3 && (int32_t)(r >> 18 & 31u) < v - 3) h.deg = (uint8_t)iclamp(h.deg + ((r >> 23 & 1u) ? 1 : -1), 0, 40);
        }
        if (am < bm ? (o > am && o <= bm) : (o > am || o <= bm)) {
            lch_src = 2;
            rm_play_ev(inst, h.ik & 15u, h.deg, h.vel, h.sq >> 4, h.sq & 7u, h.len, (uint32_t)rm.sub, step);
            lch_src = 0;
        }
    }
}
static void lch_log_state(int i, uint32_t at)
{
#ifdef DINGHY_HOST
    printf("%6u ms  LP state: %s %s at tick %u (bar line %u%s), world steps %u\n", fm1_ms, RD[i]->name, lch.cur[i] ? "plays slab" : "live", (unsigned)at,
           (unsigned)(at / TICKS_BAR), at % TICKS_BAR ? ", off it" : "", (unsigned)lch.steps[i]);
    if (lch.cur[i]) printf("%6u ms  LP slab is slot %u\n", fm1_ms, (unsigned)lch.cur[i]);
#else
    (void)i; (void)at;
#endif
}
/* what waits for inst happens at tick at */
static void lch_switch(int i, uint32_t at)
{
    uint8_t w = lch.want[i];
    lch.want[i] = LCH_NONE;
    if (lch.cur[i]) lch_let_all(i, 1);           /* (its slab's held sounds end with it) */
    if (w && lx_type(i * 4 + w - 1) == LT_AMBER) {   /* an amber: live, and the knobs travel there over a bar */
        if (lch.del[i]) { lx_clear(i * 4 + lch.del[i] - 1); lch.del[i] = 0; }
        lch.cur[i] = 0;
        lch_go_amber(i, w - 1, at, lch.td[i]);
        lch_log_state(i, at);
        return;
    }
    if (!w) {
        if (lch.del[i]) { lx_clear(i * 4 + lch.del[i] - 1); lch.del[i] = 0; }
    } else {
        if (!lch.cur[i]) lch_let_all(i, 0);      /* turning to stone: what its world held is let go */
        lch.start[i] = at;
    }
    lch.cur[i] = w;
    lch_log_state(i, at);
}
/* this 10 ms step of the room: the clock from tick a (not) to b; a switch in it: what waits happens there */
static void lch_step(uint32_t a, uint32_t b, uint32_t step)
{
    uint32_t B = b - b % TICKS_BAR;
    int i;
    if (!lch_on()) return;
    if (B > a && B <= b) lch_path_bar_line(B);
    for (i = 0; i < RI_N; i++) {
        uint32_t q = lch.wq[i] ? lch.wq[i] : TICKS_BAR, at = q <= 1u ? b : b - b % q;
        if (lch.want[i] != LCH_NONE && at > a && at <= b) {
            if (lch.cur[i]) lch_play(i, a, at - 1u, step);   /* (what is before it, as it was) */
            lch_switch(i, at);
            if (lch.cur[i]) lch_play(i, at - 1u, b, step);
        } else if (lch.cur[i]) lch_play(i, a, b, step);
    }
    if (B > a && B <= b) { lch_age(); lch_write_bar_line(B); }
    for (i = 0; i < RI_N; i++) lch_travel(i);
}
/* ---------------------------------------------------------------- THE PATH playing and being written (on bar lines) */
static int ar_cell(int i, int s) { return AR_N && ar.len ? ar.st[i][((s % ar.len) + ar.len) % ar.len] : 0; }
/* at the bar line B, bar s of the path begins: each instrument as its cell has it, unless a hand overrules it */
static void lch_path_bar_line(uint32_t B)
{
    int i, s;
    if (!ar.on || !ar.len || lch.wr == 2) return;
    if (lch.pgo) { lch.pgo = 0; lch.pbar = 0; } else if (lch.pbar < 0) return; else lch.pbar = (int8_t)((lch.pbar + 1) % ar.len);
    s = lch.pbar;
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 7
    s = (s + 1) % ar.len;                        /* (mutant 7: the path a bar ahead of itself) */
#endif
    for (i = 0; i < RI_N; i++) {
        int c = ar_cell(i, s), v = c & 7, pv = ar_cell(i, s - 1) & 7, t = v ? lx_type(i * 4 + v - 1) : LT_EMPTY;
        if (s == 0 || c != ar_cell(i, s - 1)) lch.ovr[i] = 0;
        if (lch.ovr[i]) continue;
        if (t == LT_EMPTY) v = 0;
        if (!v) {                                 /* water: live; and the first bar of water before a gliding drop starts the knobs off */
            int d, n;
            if (lch.cur[i]) { lch.want[i] = 0; lch.wq[i] = TICKS_BAR; }
            if (pv && ar.len > 1) for (d = 1; d < ar.len; d++) {
                int cd = ar_cell(i, s + d), vd = cd & 7;
                if (!vd) continue;
                n = d;
                if (lx_type(i * 4 + vd - 1) == LT_AMBER && !(cd & AR_JUMP) && lch.amb[i] != vd) { lch.want[i] = (uint8_t)vd; lch.wq[i] = TICKS_BAR; lch.td[i] = (uint16_t)(n * TICKS_BAR); }
                break;
            }
            continue;
        }
        if (t == LT_SLAB) { if (lch.cur[i] != v || (pv != v && s != 0)) { lch.want[i] = (uint8_t)v; lch.wq[i] = TICKS_BAR; } continue; }
        /* a drop: there already (glided there over the water before it): nothing; else it jumps, or glides over its first bar */
        if (lch.amb[i] == v && !lch.cur[i] && (pv == 0 || pv == v)) { if (lch.tr[i].on) continue; if (pv == v) continue; }
        if (pv == v && !lch.cur[i]) continue;
        lch.want[i] = (uint8_t)v; lch.wq[i] = TICKS_BAR; lch.td[i] = (c & AR_JUMP) ? 0 : TICKS_BAR;
    }
#ifdef DINGHY_HOST
    printf("%6u ms  LP path bar %d at tick %u: %d %d %d %d%s\n", fm1_ms, s + 1, (unsigned)B, ar_cell(0, s) & 7, ar_cell(1, s) & 7, ar_cell(2, s) & 7, ar_cell(3, s) & 7,
           lch.ovr[0] | lch.ovr[1] | lch.ovr[2] | lch.ovr[3] ? " (a hand overrules)" : "");
#else
    (void)B;
#endif
}
/* writing: at each bar line the bar now beginning, as the switches there left it */
static void lch_write_bar_line(uint32_t B)
{
    int i;
    if (lch.wr == 1 && B >= lch.wstart) {
        lch.wr = 2; lch.wbar = 0; ar.on = 0; lch.pbar = -1; rm.arm = 0;
        for (i = 0; i < RI_N; i++) { int s; for (s = 0; s < AR_N; s++) ar.st[i][s] = 0; }
        lch_say("WRITING THE PATH:", "LAUNCH AWAY. REC: DONE");
    }
    if (lch.wr != 2) return;
    if (lch.wbar >= AR_N) { lch_write_end(); return; }
    for (i = 0; i < RI_N; i++) {
        int v = lch.cur[i] ? lch.cur[i] : (lch.ambat[i] == B && lch.amb[i]) ? lch.amb[i] : 0;
        ar.st[i][lch.wbar] = (uint8_t)(v | (v && !lch.cur[i] && !lch.td[i] ? AR_JUMP : 0));
    }
#ifdef DINGHY_HOST
    printf("%6u ms  LP writing bar %d at tick %u: %d %d %d %d\n", fm1_ms, lch.wbar + 1, (unsigned)B, ar.st[0][lch.wbar], ar.st[1][lch.wbar], ar.st[2][lch.wbar], ar.st[3][lch.wbar]);
#endif
    lch.wbar++;
}
/* a world steps only while it is live */
static int lch_frozen(int inst)
{
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 1
    return 0;                                    /* (mutant 1: muted, not frozen: the world goes on under its slab) */
#endif
    return lch_stone(inst);
}
/* the room's WHEN TO SWITCH, as ticks */
static uint16_t lch_q(void) { return rset.when == 1 ? TICKS_BEAT : rset.when == 2 ? 1u : TICKS_BAR; }

/* ---------------------------------------------------------------- ALL FOUR: the keys, REC, PRESETS */
static void lch_launch(int s)
{
    int i = s / 4, j = s % 4;
    if (lx_type(s) == LT_EMPTY || lch.del[i] == j + 1) {
        lch_say("SLOT EMPTY:", "REC, THEN ITS KEY KEEPS"); snd_ui(48);
#ifdef DINGHY_HOST
        printf("%6u ms  LP key %d: %s slot %d is empty, a blip\n", fm1_ms, s + 1, RD[i]->name, j + 1);
#endif
        return;
    }
    if (lch.want[i] != LCH_NONE && (lch.want[i] == j + 1 || (lch.want[i] == 0 && lch.cur[i] == j + 1))) { lch.want[i] = LCH_NONE; lch_say("SLOT", "NOT AFTER ALL"); snd_ui(64); return; }
    lch.want[i] = lch.cur[i] == j + 1 && lx_type(s) == LT_SLAB ? 0 : (uint8_t)(j + 1);
    lch.wq[i] = lch.want[i] ? lch_q() : TICKS_BAR;   /* (back to live: always on the bar line) */
    lch.td[i] = TICKS_BAR;
    if (ar.on && lch.pbar >= 0) lch.ovr[i] = 1;   /* (THE PATH plays: this hand overrules it here until its next change) */
    lch_say(lch.wq[i] == TICKS_BAR ? "ON THE BAR LINE:" : lch.wq[i] == TICKS_BEAT ? "ON THE BEAT:" : "AT ONCE:",
            !lch.want[i] ? "LIVE AGAIN" : lx_type(s) == LT_AMBER ? "THE KNOBS TO THE AMBER" : "STONE"); snd_ui(76);
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 2
    lch_switch(i, lch_now());                    /* (mutant 2: at once, never on the bar line) */
#endif
#ifdef DINGHY_HOST
    printf("%6u ms  LP key %d: %s slot %d waits for the %s\n", fm1_ms, s + 1, RD[i]->name, j + 1, lch.wq[i] == TICKS_BAR ? "bar line" : lch.wq[i] == TICKS_BEAT ? "beat" : "next step");
#endif
}
static void lch_wipe(int s)
{
    int i = s / 4, j = s % 4;
    if (lx_type(s) == LT_EMPTY) { snd_ui(48); return; }
    if (lch.cur[i] == j + 1) { lch.want[i] = 0; lch.wq[i] = TICKS_BAR; lch.del[i] = (uint8_t)(j + 1); }   /* (playing: live on the bar line, then it is gone) */
    else { lx_clear(s); if (lch.want[i] == j + 1) lch.want[i] = LCH_NONE; }
    if (lch.amb[i] == j + 1) lch.amb[i] = 0;
    lch_say("SLOT", "CLEARED"); snd_ui(55);
#ifdef DINGHY_HOST
    printf("%6u ms  LP wiped %s slot %d\n", fm1_ms, RD[i]->name, j + 1);
#endif
}
static void lch_keep_key(int s)
{
    int i = s / 4, j = s % 4;
    if (lx_type(s) != LT_EMPTY && lch.over != s + 1 && (lch.keep == 2 || !lch.cur[i])) {
        lch.over = (uint8_t)(s + 1); lch_say("KEEP OVER IT?", "THE KEY AGAIN: YES"); snd_ui(64);
#ifdef DINGHY_HOST
        printf("%6u ms  LP key %d: %s slot %d is full, asked\n", fm1_ms, s + 1, RD[i]->name, j + 1);
#endif
        return;
    }
    if (lch.keep == 2 ? lch_keep_amber(i, j) : lch_keep(i, j)) { lch.keep = 0; lch.over = 0; }
}
static void lch_tap(int s) { if (lch.keep) lch_keep_key(s); else lch_launch(s); }
/* REC with an instrument open full screen (Ben 2026-12-03): a tap keeps its last bars as a slab in the first of its four
   slots that is empty; none empty, it says so. REC held: keys 1-4 of the bottom row are its four slots, and a key keeps
   into that one, over what is there. 1 while REC is held (the keys are the slots then, not notes) */
static int lch_ri_rec(int i, uint32_t low)
{
    int j;
    if (!lch_on()) { if (BDOWN(BTN_REC)) { lch_say("PLAYING TOGETHER:", "THE LAUNCHER RESTS"); snd_ui(64); } return 0; }
    if (BDOWN(BTN_REC)) lch.rec_used = 0;
    if (BHELD(BTN_REC)) { for (j = 0; j < 4; j++) if (low >> j & 1u) { lch.rec_used = 1; lch_keep(i, j); } return 1; }
    if ((in.bup >> BTN_REC & 1u) && !lch.rec_used) {
        for (j = 0; j < 4 && lch_full(i, j); j++) ;
        if (j < 4) lch_keep(i, j);
        else {
            lch_say("NO FREE SLAB:", "HOLD REC + TAP KEY 1-4"); snd_ui(55);
#ifdef DINGHY_HOST
            printf("%6u ms  LP no free slab: %s\n", fm1_ms, RD[i]->name);
#endif
        }
    }
    return 0;
}
/* ---------------------------------------------------------------- THE SLAB EDITOR: a slab's key held and EDIT */
static int ed_dropped(int k) { return lch.ed.e.drop[k >> 3] >> (k & 7) & 1; }
/* a hit of the slab as opened: where it is on the slab as it was kept (its margins before 0 and from its length on) */
static int32_t ed_pos(const lph_t *h)
{
    uint32_t OL = (uint32_t)lch.ed.olen * TICKS_STEP;
    return h->t >= OL + LCH_MG ? (int32_t)h->t - (int32_t)(OL + 2u * LCH_MG) : (int32_t)h->t;
}
/* the opened slab made again from its hits as they were, with every change so far; into its slot at once. What lies
   within a beat of the new start and end is kept as its margins (not with its speed changed) */
static void lch_ed_make(void)
{
    const led_t *E = &lch.ed.e;
    int s = lch.ed.s, k, n = 0, i = s / 4, pass;
    int32_t a = E->s0 * (int32_t)TICKS_STEP, w = (E->s1 - E->s0) * (int32_t)TICKS_STEP, sh, o;
    uint32_t L = E->sp > 0 ? (uint32_t)w * 2u : E->sp < 0 ? (uint32_t)w / 2u : (uint32_t)w;
    uint8_t *p = 0;
    sh = (E->sh % (w / (int32_t)TICKS_STEP) + w / (int32_t)TICKS_STEP) % (w / (int32_t)TICKS_STEP) * (int32_t)TICKS_STEP;
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 8
    sh = 0;                                      /* (mutant 8: the shift ignored) */
#endif
    for (pass = 0; pass < 2; pass++) {           /* (counted, then written) */
        for (k = 0; k < lch.ed.n; k++) {
            lph_t h;
            lx_get(lch_eo + k * LX_HIT, i, &h);
            if (ed_dropped(k)) continue;
            o = ed_pos(&h) - a;
            if (o >= 0 && o < w) {
                uint32_t t = (uint32_t)((o + sh) % w);
                if (E->sp > 0) { t *= 2u; h.len = (uint16_t)imin(h.len * 2, 1524); } else if (E->sp < 0) { t /= 2u; h.len = (uint16_t)(h.len / 2); }
                h.t = (uint16_t)t; if (h.len && h.t + h.len > L) h.len = (uint16_t)(L - h.t);
                h.deg = (uint8_t)iclamp((int32_t)h.deg + E->tr, 0, 40);
            } else if (!E->sp && o >= -(int32_t)LCH_MG && o < w + (int32_t)LCH_MG) {
                h.t = (uint16_t)(o < 0 ? (int32_t)L + 2 * (int32_t)LCH_MG + o : o);
                h.deg = (uint8_t)iclamp((int32_t)h.deg + E->tr, 0, 40);
            } else continue;
            if (pass) lx_put(p + n * LX_HIT, &h);
            n++;
        }
        if (!pass) { lx_clear(s); p = lx_make(s, LT_SLAB, n, (int)(L / TICKS_STEP)); if (!p) return; n = 0; }   /* (never short: no bigger than it was) */
    }
    lch_px[LX_TAB + s * 3] = (uint8_t)((lch_px[LX_TAB + s * 3] & 15u) | (uint32_t)E->var << 4);
    lch.ed.len16 = (uint16_t)(L / TICKS_STEP);
#ifdef DINGHY_HOST
    printf("%6u ms  LP slab opened: %s slot %d now 16ths %d..%d of it, shift %d, scale %+d, speed %d, variance %d: %d hits, %u 16ths long\n", fm1_ms, RD[i]->name, s % 4 + 1,
           (int)E->s0, (int)E->s1, (int)E->sh, (int)E->tr, (int)E->sp, (int)E->var, n, (unsigned)lch.ed.len16);
    for (k = 0; k < n; k++) { lph_t h; lx_hit(s, k, &h); printf("%6u ms  LP edited %d %d: off %u kind %u deg %u vel %u len %u\n", fm1_ms, i, s % 4 + 1, (unsigned)h.t, (unsigned)(h.ik & 15u), (unsigned)h.deg, (unsigned)h.vel, (unsigned)h.len); }
#endif
}
static void lch_ed_open(int s)
{
    int k, n = lx_n(s);
    const uint8_t *p = &lch_px[lx_at(s)];
    led_t *E = &lch.ed.e;
    if (lx_type(s) == LT_EMPTY) { lch_say("SLOT EMPTY:", "NOTHING TO OPEN"); snd_ui(48); return; }
    if (lx_type(s) == LT_AMBER) { lch_say("AN AMBER:", "ITS KEY SENDS THE KNOBS"); snd_ui(48); return; }
    for (k = 0; k < n * LX_HIT; k++) lch_eo[k] = p[k];
    for (k = 0; k < LCH_DROPN; k++) E->drop[k] = 0;
    lch.ed.on = 1; lch.ed.s = (uint8_t)s; lch.ed.n = (uint8_t)imin(n, 255); lch.ed.cur = 0; lch.ed.olen = lch.ed.len16 = (uint16_t)lx_len16(s);
    E->s0 = 0; E->s1 = (int16_t)lch.ed.olen; E->sh = 0; E->tr = 0; E->sp = 0; E->var = (int8_t)lx_var(s);
    lch.ed.rheld = 0; lch.ed.nu = lch.ed.nr = 0; lch.ed.lastc = 0; lch.keep = 0; lch.over = 0;
    snd_ui(79);
#ifdef DINGHY_HOST
    printf("%6u ms  LP slab opened: %s slot %d, %d hits, %u 16ths\n", fm1_ms, RD[s / 4]->name, s % 4 + 1, n, (unsigned)lch.ed.olen);
#endif
}
/* before a change by control c: the state as it was, a step to undo (a run of one control's turns is one step) */
static void lch_ed_step(int c)
{
    int k;
    if (c == lch.ed.lastc && lch.ed.ch_ms < 800) { lch.ed.ch_ms = 0; return; }
    if (lch.ed.nu == LCH_UNDO) for (k = 1; k < LCH_UNDO; k++) lch.ed.u[k - 1] = lch.ed.u[k];
    else lch.ed.nu++;
    lch.ed.u[lch.ed.nu - 1] = lch.ed.e; lch.ed.nr = 0; lch.ed.lastc = (uint8_t)c; lch.ed.ch_ms = 0;
}
/* OCT- (back) or OCT+ (forward): a step undone or done again */
static int lch_ed_undo(int fwd)
{
    led_t *from = fwd ? lch.ed.r : lch.ed.u, *to = fwd ? lch.ed.u : lch.ed.r;
    uint8_t *nf = fwd ? &lch.ed.nr : &lch.ed.nu, *nt = fwd ? &lch.ed.nu : &lch.ed.nr;
    int k;
    if (!*nf) { lch_say(fwd ? "REDO:" : "UNDO:", "NOTHING THERE"); snd_ui(48); return 0; }
    if (*nt == LCH_UNDO) for (k = 1; k < LCH_UNDO; k++) to[k - 1] = to[k];
    else (*nt)++;
    to[*nt - 1] = lch.ed.e; lch.ed.e = from[--*nf]; lch.ed.lastc = 0;
    lch_say(fwd ? "REDO" : "UNDO", "");
    snd_ui(fwd ? 76 : 64);
#ifdef DINGHY_HOST
    printf("%6u ms  LP slab %s: %d back, %d forward\n", fm1_ms, fwd ? "redo" : "undo", lch.ed.nu, lch.ed.nr);
#endif
    return 1;
}
static void lch_ed_tick(int32_t dt, int home_tap)
{
    int32_t kn[4], k, ch = 0, olen = lch.ed.olen, mg = (int32_t)(LCH_MG / TICKS_STEP);
    int s = lch.ed.s, i = s / 4;
    led_t *E = &lch.ed.e;
    if (home_tap) { lch.ed.on = 0; lch_say("SLAB", "DONE"); snd_ui(67);
#ifdef DINGHY_HOST
        printf("%6u ms  LP slab closed\n", fm1_ms);
#endif
        return; }
    lch.ed.ch_ms += dt;
    for (k = 0; k < 4; k++) { kn[k] = in.enc[ENC_KNOB1 + k]; in.enc[ENC_KNOB1 + k] = 0; }
    if (BDOWN(BTN_REC)) { lch.ed.rec_ms = 0; lch.ed.rheld = 0; }
    if (BHELD(BTN_REC) && !lch.ed.rheld && (lch.ed.rec_ms += dt) >= LCH_HOLD_MS) {   /* CLEAR THE SLOT */
        lch.ed.rheld = 1; lch.ed.on = 0; lch.rec_used = 1;   /* (REC let go after: nothing more) */
        if (lch.cur[i] == s % 4 + 1) { lch_let_all(i, 1); lch.cur[i] = 0; lch_log_state(i, lch_now()); }
        if (lch.want[i] == s % 4 + 1) lch.want[i] = LCH_NONE;
        lx_clear(s); lch_say("THE SLOT", "CLEARED"); snd_ui(55);
#ifdef DINGHY_HOST
        printf("%6u ms  LP slab cleared: %s slot %d\n", fm1_ms, RD[i]->name, s % 4 + 1);
#endif
        return;
    }
    if (BDOWN(BTN_OCT_DOWN) || BDOWN(BTN_OCT_UP)) ch = lch_ed_undo(BDOWN(BTN_OCT_UP));
    if (kn[0]) { lch_ed_step(1); E->s0 = (int16_t)iclamp(E->s0 + kn[0], imax(-mg, E->s1 - 64), E->s1 - 1); ch = 1; }
    if (kn[1]) { lch_ed_step(2); E->s1 = (int16_t)iclamp(E->s1 + kn[1], E->s0 + 1, imin(olen + mg, E->s0 + 64)); ch = 1; }
    if (kn[2]) {                                 /* SLIDE: both ends, the length kept */
        int32_t d = iclamp(kn[2], -mg - E->s0, olen + mg - E->s1);
        if (d) { lch_ed_step(3); E->s0 = (int16_t)(E->s0 + d); E->s1 = (int16_t)(E->s1 + d); ch = 1; }
    }
    if (kn[3]) { lch_ed_step(4); E->var = (int8_t)iclamp(E->var + kn[3], 0, 7); ch = 1; }
    if (in.enc[ENC_ALGORITHM]) { lch_ed_step(5); E->sh = (int16_t)(E->sh + in.enc[ENC_ALGORITHM]); in.enc[ENC_ALGORITHM] = 0; ch = 1; }
    if (in.enc[ENC_PRESETS]) { lch_ed_step(6); E->tr = (int8_t)iclamp(E->tr + in.enc[ENC_PRESETS], -20, 20); in.enc[ENC_PRESETS] = 0; ch = 1; }
    if (BDOWN(BTN_EDIT)) {                       /* SPEED: as kept, double length (half as fast), half length (twice as fast) */
        int sp = E->sp == 0 ? 1 : E->sp > 0 ? -1 : 0, w = E->s1 - E->s0;
        if ((sp > 0 && w * 2 > 64) || (sp < 0 && w < 2)) sp = 0;
        lch_ed_step(7); E->sp = (int8_t)sp; ch = 1;
        lch_say("SPEED", sp > 0 ? "HALF AS FAST" : sp < 0 ? "TWICE AS FAST" : "AS KEPT");
    }
    if (in.enc[ENC_SELECT] && lch.ed.n) { lch.ed.cur = (uint8_t)((lch.ed.cur + lch.ed.n + (in.enc[ENC_SELECT] > 0 ? 1 : -1)) % lch.ed.n); in.enc[ENC_SELECT] = 0; snd_ui(72); }
    if (BDOWN(BTN_PLAY) && lch.ed.n) { lch_ed_step(8); E->drop[lch.ed.cur >> 3] ^= (uint8_t)(1u << (lch.ed.cur & 7)); ch = 1; snd_ui(ed_dropped(lch.ed.cur) ? 55 : 79); }
    in.bdown &= ~(1u << BTN_PLAY | 1u << BTN_EDIT | 1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP);
    if (lch.ed.nu) led_btn_want |= 1u << BTN_OCT_DOWN;
    if (lch.ed.nr) led_btn_want |= 1u << BTN_OCT_UP;
    if (ch) lch_ed_make();
}

/* ---------------------------------------------------------------- writing THE PATH: REC held in ALL FOUR */
static void lch_write_start(void)
{
    uint32_t tk = lch_now(), bar = (tk / TICKS_BAR + 1u) * TICKS_BAR;
    if (rset.countin) { if (bar - tk < TICKS_BEAT * 2u) bar += TICKS_BAR; rm.arm = bar; }   /* (COUNT-IN: clicked in, two beats at least) */
    lch.wr = 1; lch.wstart = bar; lch.keep = 0; lch.over = 0;
    lch_say("THE PATH:", rset.countin ? "AFTER THE COUNT" : "FROM THE NEXT BAR LINE"); snd_ui(84);
#ifdef DINGHY_HOST
    printf("%6u ms  LP path: writing from tick %u\n", fm1_ms, (unsigned)bar);
#endif
}
static void lch_write_end(void)
{
    if (lch.wr == 2 && lch.wbar) {
        ar.len = lch.wbar; ar.cs = 0; ar.on = 1; lch_path_start();
        rm_say_n("THE PATH WRITTEN, BARS", ar.len); snd_chime(0);
    } else { rm_say("THE PATH", "NOTHING WRITTEN"); snd_ui(67); }
#ifdef DINGHY_HOST
    printf("%6u ms  LP path: written, %d bars, it plays from the next bar line\n", fm1_ms, lch.wr == 2 ? lch.wbar : 0);
#endif
    lch.wr = 0; rm.arm = 0;
}

/* ---------------------------------------------------------------- scenes: the top row */
#define LCH_NSCN 11
static uint32_t lx_scene(int n) { return (uint32_t)lch_px[LX_SCN + n * 2] | (uint32_t)lch_px[LX_SCN + n * 2 + 1] << 8; }   /* 4 bits an instrument; 0xFFFF: none */
static int lch_at_amber(int i)                   /* the amber it went to, if its knobs are still all as the amber has them (+1) */
{
    uint8_t a[LX_AMB];
    const uint8_t *p;
    int k, j = lch.amb[i] - 1;
    if (j < 0 || lx_type(i * 4 + j) != LT_AMBER || lch.tr[i].on) return lch.tr[i].on ? lch.amb[i] : 0;
    lx_amb_from(i, a); p = &lch_px[lx_at(i * 4 + j)];
    for (k = 0; k < LX_AMB; k++) if (a[k] != p[k]) return 0;
    return j + 1;
}
static void lch_scene_keep(int n)
{
    uint32_t v = 0;
    int i;
    for (i = 0; i < RI_N; i++) {
        int w = lch.want[i] != LCH_NONE ? lch.want[i] : lch.cur[i] ? lch.cur[i] : lch_at_amber(i);   /* (what waits counts as what it does) */
        v |= (uint32_t)(w & 15) << (i * 4);
    }
    lch_px[LX_SCN + n * 2] = (uint8_t)v; lch_px[LX_SCN + n * 2 + 1] = (uint8_t)(v >> 8);
    lch.scur = (uint8_t)(n + 1);
    {
        static char b[24];
        char *e = lch_cat(b, "SCENE");
        e = lch_cat(e, " "); lch_num(e, n + 1);
        lch_say(b, "KEPT: WHAT ALL FOUR DO NOW");
    }
    snd_ui(88);
#ifdef DINGHY_HOST
    printf("%6u ms  LP scene %d kept: %u %u %u %u\n", fm1_ms, n + 1, (unsigned)(v & 15u), (unsigned)(v >> 4 & 15u), (unsigned)(v >> 8 & 15u), (unsigned)(v >> 12 & 15u));
#endif
}
static void lch_scene_go(int n, uint16_t q)      /* all four to scene n at the next switch of q ticks */
{
    uint32_t v = lx_scene(n);
    int i;
    if (v == 0xFFFFu) { lch_say("SCENE EMPTY:", "HOLD ITS KEY TO KEEP ONE"); snd_ui(48);
#ifdef DINGHY_HOST
        printf("%6u ms  LP scene %d is empty, a blip\n", fm1_ms, n + 1);
#endif
        return; }
    for (i = 0; i < RI_N; i++) {
        int w = (int)(v >> (i * 4) & 15u), t = w >= 1 && w <= 4 ? lx_type(i * 4 + w - 1) : LT_EMPTY;
        if (t == LT_EMPTY) w = 0;               /* (its slot cleared since: live) */
        if (!w) { lch.want[i] = lch.cur[i] ? 0 : LCH_NONE; lch.wq[i] = TICKS_BAR; continue; }
        if (t == LT_SLAB && lch.cur[i] == w) { lch.want[i] = LCH_NONE; continue; }   /* (already) */
        lch.want[i] = (uint8_t)w; lch.wq[i] = q; lch.td[i] = TICKS_BAR;
    }
    if (ar.on && lch.pbar >= 0) for (i = 0; i < RI_N; i++) lch.ovr[i] = 1;
    lch.scur = (uint8_t)(n + 1);
    lch_say(q == TICKS_BAR ? "ON THE BAR LINE:" : q == TICKS_BEAT ? "ON THE BEAT:" : "AT ONCE:", "ALL FOUR TO THE SCENE"); snd_ui(76);
#ifdef DINGHY_HOST
    printf("%6u ms  LP scene %d: %u %u %u %u waits\n", fm1_ms, n + 1, (unsigned)(v & 15u), (unsigned)(v >> 4 & 15u), (unsigned)(v >> 8 & 15u), (unsigned)(v >> 12 & 15u));
#endif
}
static void lch_scenes(uint32_t top, int32_t dt)  /* the top row in ALL FOUR: a tap brings, held a second keeps */
{
    int n;
    for (n = 0; n < LCH_NSCN; n++) if (top >> n & 1u) {
        if (lch.sd && lch.sd != n + 1 && !lch.sheld) lch_scene_go(lch.sd - 1, lch_q());
        lch.sd = (uint8_t)(n + 1); lch.st_ms = 0; lch.sheld = 0;
    }
    if (lch.sd) {
        if (!(in.keys >> R_TOP[lch.sd - 1] & 1u)) { if (!lch.sheld) lch_scene_go(lch.sd - 1, lch_q()); lch.sd = 0; }
        else if (!lch.sheld && (lch.st_ms += dt) >= LCH_HOLD_MS) { lch.sheld = 1; lch_scene_keep(lch.sd - 1); }
    }
}

/* in ALL FOUR, before the chosen one gets the controls: the bottom row (taken here), REC, PRESETS while keeping.
   returns 1 when HOME's tap was taken (keeping put away) */
static int lch_fw(uint32_t low, uint32_t top, int home_tap, int32_t dt)
{
    int s;
    if (!lch_on()) { lch.kd = 0; lch.sd = 0; lch.ed.on = 0; return 0; }
    if (lch.ed.on) { lch_ed_tick(dt, home_tap); return home_tap; }
    lch_scenes(top, dt);
    if (home_tap && lch.keep) { lch.keep = 0; lch.over = 0; lch_say("KEEP", "NOT NOW"); snd_ui(67); return 1; }
    if (BDOWN(BTN_REC)) { lch.rec_used = 0; lch.rec_ms = 0; }
    if (BHELD(BTN_REC)) {
        for (s = 0; s < 16; s++) if (low >> s & 1u) { lch_wipe(s); lch.rec_used = 1; }
        lch.kd = 0;
        if (!lch.rec_used && !lch.wr && (lch.rec_ms += dt) >= LCH_HOLD_MS) { lch.rec_used = 1; lch_write_start(); }
    } else {
        if ((in.bup >> BTN_REC & 1u) && !lch.rec_used && lch.wr) { lch_write_end(); lch.rec_used = 1; }
        if ((in.bup >> BTN_REC & 1u) && !lch.rec_used) {
            lch.keep = (uint8_t)((lch.keep + 1) % 3); lch.over = 0;   /* (REC: a slab; REC again: an amber; a third time: not now) */
            if (lch.keep) rm.note_t = 0; else lch_say("KEEP", "NOT NOW");
            snd_ui(lch.keep == 1 ? 84 : lch.keep == 2 ? 88 : 67);
        }
        for (s = 0; s < 16; s++) if (low >> s & 1u) {   /* a key down: it acts as it is let go (held: opened) */
            if (lch.kd && lch.kd != s + 1 && !lch.kheld) lch_tap(lch.kd - 1);
            lch.kd = (uint8_t)(s + 1); lch.kt = 0; lch.kheld = 0;
        }
        if (lch.kd) {
            int k = R_LOW[lch.kd - 1];
            if (BDOWN(BTN_EDIT)) { lch_ed_open(lch.kd - 1); lch.kd = 0; in.bdown &= ~(1u << BTN_EDIT); }   /* (held with EDIT: THE SLAB EDITOR) */
            else if (!(in.keys >> k & 1u)) { if (!lch.kheld) lch_tap(lch.kd - 1); lch.kd = 0; }
            else if (!lch.kheld && (lch.kt += dt) >= LCH_HOLD_MS) lch.kheld = 1;   /* (held a second and let go: nothing) */
        }
    }
    if (lch.keep == 1 && in.enc[ENC_PRESETS]) {
        static const uint8_t NB[3] = {1, 2, 4};
        int k = lch.n == 1 ? 0 : lch.n == 2 ? 1 : 2;
        k = iclamp(k + (in.enc[ENC_PRESETS] > 0 ? 1 : -1), 0, 2); lch.n = NB[k]; lch_px[1] = (uint8_t)k; in.enc[ENC_PRESETS] = 0;
        rm.note_t = 0; snd_ui(70 + k * 3);
    }
    return 0;
}
/* the bottom row's lights in ALL FOUR: a slab lit, one playing bright on the beat, one waiting blinking, keeping:
   the slots that would take it blinking */
static void lch_leds(int chosen)
{
    int s;
    uint32_t blink = (rm.t / 160u) & 1u, beat = (rm.tq8 >> 8) % TICKS_BEAT < 30u;
    if (!lch_on()) return;
    for (s = 0; s < LCH_NSCN; s++) {             /* the scenes: kept dim, the last brought lit */
        uint32_t m = 1u << R_TOP[s];
        led_key_want &= ~m; led_key_dim_want &= ~m;
        if (lch.sd == s + 1 && !lch.sheld) { if (blink) led_key_want |= m; }
        else if (lch.scur == s + 1 && lx_scene(s) != 0xFFFFu) led_key_want |= m;
        else if (lx_scene(s) != 0xFFFFu) led_key_dim_want |= m;
    }
    for (s = 0; s < 16; s++) {
        int i = s / 4, j = s % 4, full = lx_type(s) != LT_EMPTY;
        uint32_t m = 1u << R_LOW[s];
        led_key_want &= ~m; led_key_dim_want &= ~m;
        if (lch.keep && (chosen == RI_MIX || chosen == i) && (!full || lch.over == s + 1)) { if (blink) led_key_want |= m; continue; }
        if (lch.want[i] != LCH_NONE && (lch.want[i] == j + 1 || (lch.want[i] == 0 && lch.cur[i] == j + 1))) { if (blink) led_key_want |= m; else led_key_dim_want |= m; }
        else if (lch.cur[i] == j + 1) { if (beat) led_key_want |= m; else led_key_dim_want |= m; }
        else if (full) led_key_dim_want |= m;
    }
}
/* ---------------------------------------------------------------- ALL FOUR: the pictures */
#define LCH_RED 0xE0A4u
#define LCH_STONE 0x8410u
#define LCH_STONE_D 0x31A6u
/* a slab's hits on a strip at (sx, sy), pos: where it is (ticks), or -1 */
static void lch_strip(int s, int32_t sx, int32_t sy, int32_t sw, int32_t shh, int32_t pos, col_t line)
{
    uint32_t L = lx_ticks(s);
    int k, n = lx_n(s);
    if (!L) return;
    grect(sx, sy, sw, shh, LCH_STONE_D); gbox(sx, sy, sw, shh, LCH_STONE); gbox(sx + 1, sy + 1, sw - 2, shh - 2, 0x4A49u);
    for (k = 1; (uint32_t)k * TICKS_BAR < L; k++) { galpha(120); grect(sx + 1 + (int32_t)(k * TICKS_BAR * (uint32_t)(sw - 2) / L), sy + 2, 1, shh - 4, LCH_STONE); galpha(256); }   /* (its bar lines) */
    for (k = 0; k < n; k++) {
        lph_t e;
        int32_t hx, hy, hw;
        int lit;
        lx_hit(s, k, &e);
        if (e.t >= L) continue;                  /* (its margins) */
        hx = sx + 2 + (int32_t)(e.t * (uint32_t)(sw - 5) / L); hy = sy + shh - 6 - (int32_t)e.deg * (shh - 10) / 40;
        hw = e.len ? imax(2, (int32_t)(e.len * (uint32_t)(sw - 5) / L)) : 2;
        lit = pos >= 0 && (uint32_t)pos >= e.t && (uint32_t)pos < e.t + (e.len ? e.len : 24u);
        galpha(lit ? 256 : 110 + e.vel / 2); grect(hx, hy, imin(hw, sx + sw - 2 - hx), 2, lit ? th->text : 0xC618u); galpha(256);
    }
    if (pos >= 0) grect(sx + 2 + (int32_t)((uint32_t)pos * (uint32_t)(sw - 5) / L), sy + 2, 1, shh - 4, line);   /* (where it is) */
}
/* a box whose instrument plays a slab: grey stone over its still world; the slab's hits on a strip, a line going along */
static void lch_box_stone(int who, int32_t x, int32_t y, int32_t h)
{
    int s = who * 4 + lch.cur[who] - 1;
    uint32_t L;
    if (!lch_on() || lch.cur[who] < 1 || lx_type(s) != LT_SLAB) return;
    galpha(150); grect(x, y, 118, h, LCH_STONE_D); galpha(256);
    L = lx_ticks(s);
    lch_strip(s, x + 9, y + h / 2 - 22, 100, 44, (int32_t)((lch_now() - lch.start[who]) % (L ? L : 1u)), ri_col(who));   /* (clear of the loudness bar at either edge) */
    {
        char b[32], *e = lch_cat(b, "SLAB");
        e = lch_cat(e, " "); lch_num(e, lch.cur[who]);
        gtext(x + 12, y + h / 2 - 19, b, 0xC618u, 1);
    }
}
/* a box's four slots, small marks on its inner edge (toward the middle, clear of the dish): empty, a slab, playing,
   waiting; keeping: the ones that would take it blink red */
static void lch_box_slots(int who, int32_t x, int32_t y, int32_t h, int right, int bottom, int chosen)
{
    int j;
    int32_t my = bottom ? y + 3 : y + h - 9, mx0 = right ? x + 46 : x + 4;
    uint32_t blink = (rm.t / 160u) & 1u, beat = (rm.tq8 >> 8) % TICKS_BEAT < 30u;
    if (!lch_on()) return;
    for (j = 0; j < 4; j++) {
        int32_t sx = mx0 + j * 18;
        int s = who * 4 + j, t = lx_type(s), full = t != LT_EMPTY;
        int waits = lch.want[who] != LCH_NONE && (lch.want[who] == j + 1 || (lch.want[who] == 0 && lch.cur[who] == j + 1));
        int keepme = lch.keep && (chosen == RI_MIX || chosen == who) && (!full || lch.over == s + 1);
        grect(sx - 1, my - 1, 16, 8, th->bg);
        if (keepme) { if (blink || lch.over == s + 1) grect(sx, my, 14, 6, LCH_RED); gbox(sx, my, 14, 6, LCH_RED); continue; }
        if (lch.cur[who] == j + 1) { grect(sx, my, 14, 6, (waits && blink) ? LCH_STONE : ri_col(who)); if (beat) gbox(sx - 1, my - 1, 16, 8, th->text); }
        else if (waits) { grect(sx, my, 14, 6, blink ? th->text : t == LT_AMBER ? LCH_AMBER : LCH_STONE); }
        else if (t == LT_AMBER) { grect(sx + 2, my, 10, 6, LCH_AMBER); if (lch.amb[who] == j + 1) gbox(sx - 1, my - 1, 16, 8, lch.tr[who].on && blink ? th->text : LCH_AMBER); }
        else if (full) { grect(sx, my, 14, 6, LCH_STONE); gbox(sx, my, 14, 6, 0xC618u); }
        else { galpha(150); gbox(sx, my, 14, 6, th->mute); galpha(256); }
    }
}
/* THE SLAB EDITOR's screen: over all of ALL FOUR */
static char *lch_kv(char *e, const char *k, int v, int sign)   /* "  KEY v" onto e */
{
    e = lch_cat(lch_cat(e, "  "), k); e = lch_cat(e, sign ? (v < 0 ? " -" : " +") : " ");
    lch_num(e, iabs(v)); return lch_end(e);
}
static void lch_ed_draw(void)
{
    const led_t *E = &lch.ed.e;
    int s = lch.ed.s, i = s / 4, k, n;
    uint32_t L = lx_ticks(s);
    int32_t pos = -1, mg = (int32_t)(LCH_MG / TICKS_STEP), span = lch.ed.olen + 2 * mg, bx = 8, by = 138, bw = 224;
    char b[80], *e;
    if (!lch.ed.on) return;
    gclear(th->bg);
    e = lch_cat(b, RD[i]->name); e = lch_cat(e, "  SLAB "); lch_num(e, s % 4 + 1);
    gtextc(120, 4, b, ri_col(i), 2);
    e = b; if (E->s0 < 0) *e++ = '-';
    lch_num(e, iabs(E->s0 + 1)); e = lch_end(e); e = lch_cat(e, " TO "); lch_num(e, E->s1); e = lch_end(e);
    e = lch_kv(e, "SHIFT", E->sh, 0); e = lch_kv(e, "SCALE", E->tr, 1); lch_kv(e, "VARIANCE", E->var, 0);
    gfit(120, 24, 236, b, th->text, 1);
    if (lch.cur[i] == s % 4 + 1 && L) pos = (int32_t)((lch_now() - lch.start[i]) % L);
    if (lx_type(s) == LT_SLAB) lch_strip(s, 8, 36, 224, 94, pos, ri_col(i));
    /* the slab as it was opened, a beat either side: the part in it now lit, the chosen hit marked, dropped ones red */
    grect(bx, by, bw, 16, LCH_STONE_D);
    galpha(60); grect(bx, by, mg * bw / span, 16, th->mute); grect(bx + (mg + lch.ed.olen) * bw / span, by, mg * bw / span, 16, th->mute); galpha(256);
    galpha(90); grect(bx + (E->s0 + mg) * bw / span, by, (E->s1 - E->s0) * bw / span, 16, ri_col(i)); galpha(256);
    gbox(bx + (E->s0 + mg) * bw / span, by, (E->s1 - E->s0) * bw / span, 16, ri_col(i));
    n = lch.ed.n;
    for (k = 0; k < n; k++) {
        lph_t h;
        int32_t hx;
        lx_get(lch_eo + k * LX_HIT, i, &h);
        hx = bx + (int32_t)((ed_pos(&h) + mg * (int32_t)TICKS_STEP) * (bw - 2) / (span * (int32_t)TICKS_STEP));
        grect(hx, by + 4 + (int32_t)(h.deg % 8u), 2, 2, ed_dropped(k) ? LCH_RED : th->text);
        if (k == lch.ed.cur) gbox(hx - 2, by - 2, 6, 20, th->pad);
    }
    gtextc(120, by + 19, "A BEAT EITHER SIDE, THE SLAB LIT", th->mute, 1);
    e = lch_kv(b, "UNDO", lch.ed.nu, 0); e = lch_kv(e, "REDO", lch.ed.nr, 0);
    lch_cat(lch_cat(e, "  SPEED "), E->sp > 0 ? "HALF" : E->sp < 0 ? "DOUBLE" : "AS KEPT");
    gtextc(120, by + 31, b + 2, th->text, 1);
    gfit(120, 182, 236, "KNOB 1 2: START END  3: SLIDE", th->mute, 1);
    gfit(120, 192, 236, "KNOB 4: VARIANCE  ALGORITHM: SHIFT", th->mute, 1);
    gfit(120, 202, 236, "PRESETS: SCALE  EDIT: SPEED", th->mute, 1);
    gfit(120, 212, 236, "PLAY DROPS A HIT  OCT- UNDO  OCT+ REDO", th->mute, 1);
    gfit(120, 224, 236, "REC HELD: CLEAR   HOME: DONE", th->mute, 1);
    TCH_AT(AC_W / 2, 200, AC_W / 2, 10, TCH_BTN, BTN_EDIT);
    TCH_AT(0, 210, AC_W / 2, 10, TCH_BTN, BTN_PLAY);
    TCH_AT(AC_W / 2, 210, AC_W / 4, 10, TCH_BTN, BTN_OCT_DOWN);
    TCH_AT(AC_W * 3 / 4, 210, AC_W / 4, 10, TCH_BTN, BTN_OCT_UP);
    TCH_AT(0, 222, AC_W, 14, TCH_BTN, BTN_HOME);
}
/* keeping: the lines at the foot */
static void lch_keep_draw(void)
{
    const char *t = lch.keep == 2 ? "KEEP AN AMBER: PICK A SLOT" : lch.n == 1 ? "KEEP LAST 1 BAR: PICK A SLOT" : lch.n == 2 ? "KEEP LAST 2 BARS: PICK A SLOT" : "KEEP LAST 4 BARS: PICK A SLOT";
    int32_t w;
    char b[60], *e;
    if (!lch_on() || !lch.keep) return;
    e = lch_cat(b, "ROOM FOR"); e = lch_cat(e, " "); lch_num(e, lx_free() / LX_HIT); e = lch_end(e); e = lch_cat(e, " "); lch_cat(e, "MORE HITS");
    w = imax(gtextw(t, 1), gtextw(b, 1)) + 12;
    grect(120 - w / 2, 204, w, 24, th->panel); gbox(120 - w / 2, 204, w, 24, lch.keep == 2 ? LCH_AMBER : LCH_RED);
    gtextc(120, 207, t, th->text, 1);
    gtextc(120, 217, b, th->mute, 1);
    gtextc(120, 230, lch.keep == 2 ? "REC AGAIN, HOME: NOT NOW" : "PRESETS: 1 2 4 BARS  REC: AN AMBER", th->mute, 1);
}

/* ---------------------------------------------------------------- the pool's LIVE key; clearing; THE PATH (stage 3) */
static void lch_live(int i)                      /* its slab stops on the bar line (nothing waits: nothing to do) */
{
    if (!lch_on()) { rm_say("PLAYING TOGETHER:", "THE LAUNCHER RESTS"); snd_ui(55); return; }
    if (!lch.cur[i]) { lch.want[i] = LCH_NONE; rm_say(RD[i]->name, "IS LIVE"); return; }
    lch.want[i] = 0; lch.wq[i] = TICKS_BAR; rm_say(RD[i]->name, "LIVE ON THE BAR LINE");
}
static void lch_clear_all(void)
{
    int i;
    for (i = 0; i < RI_N; i++) { if (lch.cur[i]) lch_let_all(i, 1); lch.cur[i] = 0; lch.want[i] = LCH_NONE; lch.del[i] = 0; }
    { uint8_t n = lch_px[1]; lx_reset(); lch_px[1] = n; }
    lch.keep = 0; lch.over = 0;
}
static int lch_path_any(void) { int l, s; for (l = 0; l < RI_N; l++) for (s = 0; s < ar.len; s++) if (ar.st[l][s] & 7u) return 1; return 0; }
static void lch_path_start(void) { int i; lch.pgo = 1; lch.pbar = -1; for (i = 0; i < RI_N; i++) lch.ovr[i] = 0; }
static void lch_path_rest(void) { lch.pgo = 0; lch.pbar = -1; }
static int32_t lch_path_bar(void) { return ar.on && lch.wr != 2 ? lch.pbar : lch.wr == 2 ? lch.wbar - 1 : -1; }
static const char *lch_path_says(void)
{
    static char b[40];
    if (lch.wr == 1) return "WRITING FROM THE NEXT BAR LINE";
    if (lch.wr == 2) { char *e = lch_cat(b, "WRITING: BAR"); e = lch_cat(e, " "); lch_num(e, lch.wbar); return b; }
    return ar.on ? "THE PATH PLAYS" : "THE PATH RESTS";
}
/* a cell of the path drawn at (cx, cy): water, a stone (its slab's hits glinting), a drop (an amber), or a slot now empty */
static void lch_path_cell(int l, int v, int jump, int32_t cx, int32_t cy, int on, col_t c)
{
    int s = l * 4 + v - 1, t = v ? lx_type(s) : LT_EMPTY;
    char b[3] = {(char)('0' + v), 0, 0};
    (void)jump;
    if (!v) { galpha(90); garc(cx, cy, 6, 3, 0, 65536, c, 0); galpha(256); return; }   /* open water */
    if (t == LT_SLAB) {
        uint32_t L = lx_ticks(s);
        int k, n = lx_n(s);
        gellf(cx, cy, 10, 8, on ? c : LCH_STONE_D, 0); garc(cx, cy, 10, 8, 0, 65536, on ? th->text : LCH_STONE, 0);
        for (k = 0; k < n && L; k++) { lph_t h; lx_hit(s, k, &h); gp(cx - 8 + (int32_t)(h.t * 16u / L), cy - 2 + (int32_t)(h.deg % 4u), on ? th->bg : 0xC618u); }   /* (its hits: glints along it) */
        gtextc(cx, cy + 9, b, c, 1);
    } else if (t == LT_AMBER) {                  /* a drop: an amber's colour, a point on top; J: it jumps */
        gdisc(cx, cy + 1, 6, on ? th->text : LCH_AMBER); gline(cx - 4, cy - 2, cx, cy - 9, LCH_AMBER); gline(cx + 4, cy - 2, cx, cy - 9, LCH_AMBER);
        if (jump) { b[1] = 'J'; b[2] = 0; }
        gtextc(cx, cy + 9, b, c, 1);
    } else {                                     /* a slot empty now: hollow */
        galpha(110); garc(cx, cy, 10, 8, 0, 65536, th->mute, 0); galpha(256);
        gtextc(cx, cy + 9, b, th->mute, 1);
    }
}
/* (tests: the ADVANCED worst case, ac_adv.h) every slot as full as the bytes allow, slot 1 of each playing */
static __attribute__((unused)) void lch_test_fill(void)
{
    int s, k, per = (LCH_PX - LX_DAT) / LX_HIT / 16;
    lx_reset();
    for (s = 0; s < 16; s++) {
        uint8_t *p = lx_make(s, LT_SLAB, per, 64);
        for (k = 0; p && k < per; k++) {
            lph_t h;
            h.t = (uint16_t)(k * 4 * TICKS_BAR / per); h.len = 0; h.ik = (uint8_t)((s / 4) << 4 | (1 + (k * 7) % 13) % ri_nsnd(s / 4));
            h.deg = (uint8_t)((k * 5) % 14); h.vel = (uint8_t)(120 + (k * 37) % 120); h.sq = 3u << 4 | 3u;
            lx_put(p + k * LX_HIT, &h);
        }
    }
    for (s = 0; s < RI_N; s++) { lch.cur[s] = 1; lch.start[s] = lch_now() - lch_now() % TICKS_BAR; lch.want[s] = LCH_NONE; }
}
/* (tests) every slot: its type, hits, length, and a sum of its bytes */
static __attribute__((unused)) void lch_log_slots(const char *when)
{
#ifdef DINGHY_HOST
    int k, b;
    for (k = 0; k < 16; k++) {
        uint32_t h = 2166136261u;
        for (b = 0; b < lx_size(k); b++) h = (h ^ lch_px[lx_at(k) + b]) * 16777619u;
        if (lx_type(k)) printf("%6u ms  LP slots %s: %s %d: %s, %d hits, %d 16ths, sum %08x\n", fm1_ms, when, RD[k / 4]->name, k % 4 + 1, lx_type(k) == LT_SLAB ? "slab" : "amber", lx_n(k), lx_len16(k), (unsigned)h);
        if (lx_type(k) == LT_SLAB) for (b = 0; b < lx_n(k); b++) { lph_t e; lx_hit(k, b, &e); printf("%6u ms  LP slot hit %s %d %d: off %u kind %u deg %u vel %u size %u qual %u len %u\n", fm1_ms, when, k / 4, k % 4 + 1, (unsigned)e.t, (unsigned)(e.ik & 15u), (unsigned)e.deg, (unsigned)e.vel, (unsigned)(e.sq >> 4), (unsigned)(e.sq & 7u), (unsigned)e.len); }
    }
    printf("%6u ms  LP slots %s: %d B used of %d\n", fm1_ms, when, lx_used(), LCH_PX);
#else
    (void)when;
#endif
}
