/* SPDX-License-Identifier: GPL-3.0-only */
/* THE LAUNCHER, a playable test of its core (2026-11-30, branch launcher-test; docs/music-room-proposals/launcher/
 * README.md is the pitch, PLAYTEST.md says how to try it). Only stage 1, cut down: no ambers, scenes, path, editing,
 * save or link. Everything here lives in RAM and is gone when the game is left.
 *
 *   the last bars   every instrument's hits as they are heard live (rm_hit, and the held sounds with their length)
 *                   go into a ring of its own: enough for the last 4 whole bars and the one going on
 *   slots, slabs    four slots an instrument; in ALL FOUR the bottom row's sixteen keys are the sixteen slots, four
 *                   to an instrument in the boxes' order (ROOTS 1-4, THE GEODE 5-8, MUSHROOM RACK 9-12, CRYSTAL SEAM 13-16)
 *   keeping         REC in ALL FOUR: KEEP LAST n BARS, PICK A SLOT (PRESETS: n 1, 2, 4); a key keeps the last n whole
 *                   bars, cut on bar lines and ending at the last bar line passed, as a slab in that slot; REC again or
 *                   HOME: not now. A full slot: the key a second time keeps over it. REC held with a key: that slab wiped
 *   launching       a slab's key: the slot waits; on the next bar line its instrument turns to stone (its world stands
 *                   still and silent, its tick frozen) and the slab plays round through its own voices. The same key:
 *                   live again on the next bar line, the world going on from where it stood. Another slab of the same
 *                   instrument: that one, on the bar line. An empty slot: a soft blip
 *   one state       an instrument is live or plays a slab, never both; while the launcher is on the old shared loop
 *                   and the stepping stones are silent, and REC in an instrument or at the pool only points here
 * Knobs of an instrument that plays a slab change its world underneath (heard when it comes back) and do not wake it.
 * In a shared room (ac_roomnet.h) the launcher is off and the room is as before. */

#define LCH_QUANT 0                               /* 1: kept hits tidied to the nearest sixteenth; 0: as they were heard */
#if defined(DINGHY_HOST) || defined(__EMSCRIPTEN__)   /* (the browser and this computer: the test as meant) */
#define LCH_RN 256                               /* hits remembered an instrument: ROOTS makes up to ~51 a bar at 110 BPM,
                                                    so 4 whole bars and the one going on */
#define LCH_HN 1024                              /* hits in all the slabs together (16 slots, ~64 each) */
#else                                            /* (the FM-1: RAM has ~5 KB free, see PLAYTEST.md; cut down so it builds) */
#define LCH_RN 64
#define LCH_HN 256
#endif
#define LCH_HELD 0xFFFFu                          /* (a ring's held sound not yet let go) */
#define LCH_NONE 255
typedef struct { uint16_t t, len; uint8_t kind, deg, vel, sq; } lph_t;   /* t: the tick heard (ring, mod 65536) or the
                                                    place in the slab; len: ticks held (0: a hit); vel 0: an empty place */
static struct {
    uint8_t off;                                 /* 1: the launcher is off (tests of the room as before: NOLAUNCH) */
    uint8_t cur[RI_N], want[RI_N], del[RI_N];    /* 0 live, 1..4 the slab of that slot playing; want: on the next bar
                                                    line (LCH_NONE: nothing waits); del: a slab wiped while it played */
    uint8_t keep, n, over, rec_used;             /* keeping: on; bars to keep; a full slot's key pressed once (+1) */
    uint32_t start[RI_N];                        /* the bar line its slab began on (ticks) */
    uint16_t rh[RI_N], hn;                       /* each ring's next place; hits taken in the slabs' pool */
    struct { uint16_t first, n; uint8_t bars; } sl[RI_N][4];
#ifdef DINGHY_HOST
    uint32_t steps[RI_N];                        /* (tests) each world's 10 ms steps: frozen, it does not step */
#endif
} lch = {0, {0}, {LCH_NONE, LCH_NONE, LCH_NONE, LCH_NONE}, {0}, 0, 2};
static lph_t lch_ring[RI_N][LCH_RN];
static lph_t lch_hit[LCH_HN];
static const char *const LCH_SLOTN[4] = {"1", "2", "3", "4"};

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

/* a hit heard live, into its instrument's ring; returns its place + 1 (0: not kept) */
static int lch_take(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, int held)
{
    lph_t *e;
    int i;
    if (!lch_on() || rm.tut || inst >= RI_N || lch.cur[inst]) return 0;
    i = lch.rh[inst]; lch.rh[inst] = (uint16_t)((i + 1) % LCH_RN);
    e = &lch_ring[inst][i];
#ifdef DINGHY_HOST
    if (e->vel && (uint16_t)(lch_now() - e->t) < 5u * TICKS_BAR) printf("%6u ms  LP ring full: %s lost a hit %u ticks old\n", fm1_ms, RD[inst]->name, (unsigned)(uint16_t)(lch_now() - e->t));
#endif
    e->t = (uint16_t)lch_now(); e->len = held ? LCH_HELD : 0; e->kind = (uint8_t)kind; e->deg = (uint8_t)iclamp(deg, 0, 40);
    e->vel = (uint8_t)iclamp(vel, 1, 255); e->sq = (uint8_t)(iclamp(size, 0, 7) << 4 | iclamp(qual, 0, 7));
    return i + 1;
}
/* a held sound in the ring let go: its length */
static void lch_let(int inst, int at, uint16_t t0)
{
    lph_t *e;
    if (!at || inst >= RI_N) return;
    e = &lch_ring[inst][at - 1];
    if (e->vel && e->t == t0 && e->len == LCH_HELD) e->len = (uint16_t)imax(1, (int32_t)(uint16_t)(lch_now() - t0));
}
/* every bar line: what is older than six bars is forgotten (so a tick counted mod 65536 never comes round again) */
static void lch_age(void)
{
    int i, k;
    for (i = 0; i < RI_N; i++) for (k = 0; k < LCH_RN; k++) { lph_t *e = &lch_ring[i][k]; if (e->vel && (uint16_t)(lch_now() - e->t) > 6u * TICKS_BAR) e->vel = 0; }
}

static void lch_free(int inst, int slot)          /* a slab out of the pool, the ones after it moved down */
{
    uint16_t f = lch.sl[inst][slot].first, n = lch.sl[inst][slot].n;
    int i, j;
    if (!n) return;
    for (i = f; i + n < lch.hn; i++) lch_hit[i] = lch_hit[i + n];   /* (the FM-1 has no memmove) */
    lch.hn = (uint16_t)(lch.hn - n);
    for (i = 0; i < RI_N; i++) for (j = 0; j < 4; j++) if (lch.sl[i][j].n && lch.sl[i][j].first > f) lch.sl[i][j].first = (uint16_t)(lch.sl[i][j].first - n);
    lch.sl[inst][slot].n = 0; lch.sl[inst][slot].first = 0; lch.sl[inst][slot].bars = 0;
}
/* the last n whole bars of inst's ring, as a slab into slot. 1: kept */
static int lch_keep(int inst, int slot)
{
    uint32_t now = lch_now(), end = now - now % TICKS_BAR, st, L = (uint32_t)lch.n * TICKS_BAR;
    int k, n = 0;
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 4
    end -= TICKS_BAR;                            /* (mutant 4: a bar too early) */
#endif
    st = end - L;
    if (lch.cur[inst]) { rm_say("PLAYING A SLAB:", "NOTHING LIVE TO KEEP"); snd_ui(55); return 0; }
    for (k = 0; k < LCH_RN; k++) { const lph_t *e = &lch_ring[inst][k]; if (e->vel && (uint16_t)(e->t - (uint16_t)st) < L) n++; }
    if (!n) { rm_say("NOTHING HEARD", lch.n == 1 ? "IN THE LAST BAR" : "IN THOSE BARS"); snd_ui(55); return 0; }
    lch_free(inst, slot);
    if (lch.hn + n > LCH_HN) { rm_say("NO ROOM:", "WIPE A SLAB (REC HELD + KEY)"); snd_ui(55); return 0; }
    lch.sl[inst][slot].first = lch.hn; lch.sl[inst][slot].n = (uint16_t)n; lch.sl[inst][slot].bars = lch.n;
    for (k = 0; k < LCH_RN; k++) {                /* oldest first: the ring from its next place round */
        const lph_t *e = &lch_ring[inst][(lch.rh[inst] + k) % LCH_RN];
        uint32_t off = (uint16_t)(e->t - (uint16_t)st), len;
        lph_t *h;
        if (!e->vel || off >= L) continue;
        len = e->len == LCH_HELD ? L - off : imin(e->len, (int32_t)(L - off));   /* (a held sound crossing the cut: cut at the slab's end) */
#if LCH_QUANT || (defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 5)
        off = (off + TICKS_STEP / 2u) / TICKS_STEP * TICKS_STEP % L;
#endif
        h = &lch_hit[lch.hn++];
        *h = *e; h->t = (uint16_t)off; h->len = (uint16_t)len;
    }
#ifdef DINGHY_HOST
    printf("%6u ms  LP kept %s slot %d at tick %u: %u bars, ticks %u..%u, %d hits\n", fm1_ms, RD[inst]->name, slot + 1, (unsigned)now, (unsigned)lch.n, (unsigned)st, (unsigned)end, n);
    for (k = 0; k < n; k++) { const lph_t *h = &lch_hit[lch.sl[inst][slot].first + k];
        printf("%6u ms  LP slab %d %d: off %u kind %u deg %u vel %u size %u qual %u len %u\n", fm1_ms, inst, slot + 1, (unsigned)h->t, (unsigned)h->kind, (unsigned)h->deg, (unsigned)h->vel, (unsigned)(h->sq >> 4), (unsigned)(h->sq & 7u), (unsigned)h->len); }
#endif
    {
        static char b[28];
        int m = 0;
        const char *s = RD[inst]->name;
        while (*s && m < 14) b[m++] = *s++;
        b[m++] = ' '; b[m++] = 'S'; b[m++] = 'L'; b[m++] = 'O'; b[m++] = 'T'; b[m++] = ' '; b[m++] = (char)('1' + slot); b[m] = 0;
        rm_say(lch.n == 1 ? "1 BAR KEPT:" : lch.n == 2 ? "2 BARS KEPT:" : "4 BARS KEPT:", b);
    }
    snd_ui(84);
    return 1;
}

/* the held sounds of inst let go now (it turns to stone; or its slab stops) */
static void lch_let_all(int inst, int slab)
{
    int k;
    for (k = 0; k < RHO_N; k++) { rhold_t *s = &rhold[k]; if (s->on && s->inst == inst && (slab ? s->end != 0 : s->end == 0)) rhold_let(s, (uint32_t)rm.sub); }
}
/* the slab of inst, the part of it between absolute ticks a (not) and b (heard) */
static void lch_play(int inst, uint32_t a, uint32_t b, uint32_t step)
{
    int sl = lch.cur[inst] - 1, k;
    uint32_t L, f;
    int32_t ra, rb, am, bm;
    if (sl < 0 || !lch.sl[inst][sl].n || !ri[inst].run) return;
    L = (uint32_t)lch.sl[inst][sl].bars * TICKS_BAR; f = lch.sl[inst][sl].first;
    ra = (int32_t)(a - lch.start[inst]); rb = (int32_t)(b - lch.start[inst]);
    if (rb < 0 || rb <= ra) return;
    am = ra < 0 ? -1 : (int32_t)((uint32_t)ra % L); bm = (int32_t)((uint32_t)rb % L);
    for (k = 0; k < lch.sl[inst][sl].n; k++) {
        const lph_t *h = &lch_hit[f + k];
        int32_t o = h->t;
        if (am < bm ? (o > am && o <= bm) : (o > am || o <= bm)) {
            lch_src = 2;
            rm_play_ev(inst, h->kind, h->deg, h->vel, h->sq >> 4, h->sq & 7u, h->len, (uint32_t)rm.sub, step);
            lch_src = 0;
        }
    }
}
/* this 10 ms step of the room: the clock from tick a (not) to b; a bar line in it: what waits happens there */
static void lch_step(uint32_t a, uint32_t b, uint32_t step)
{
    uint32_t B = b - b % TICKS_BAR;
    int i;
    if (!lch_on()) return;
    if (B > a && B <= b) {                       /* a bar line */
        for (i = 0; i < RI_N; i++) if (lch.cur[i]) lch_play(i, a, B - 1u, step);   /* (what is before it, as it was) */
        for (i = 0; i < RI_N; i++) {
            uint8_t w = lch.want[i];
            if (w == LCH_NONE) continue;
            lch.want[i] = LCH_NONE;
            if (lch.cur[i]) lch_let_all(i, 1);     /* (its slab's held sounds end with it) */
            if (!w) {
                if (lch.del[i]) { lch_free(i, lch.del[i] - 1); lch.del[i] = 0; }
            } else {
                if (!lch.cur[i]) lch_let_all(i, 0);   /* turning to stone: what its world held is let go */
                lch.start[i] = B;
            }
            lch.cur[i] = w;
#ifdef DINGHY_HOST
            printf("%6u ms  LP state: %s %s at tick %u (bar line %u), world steps %u\n", fm1_ms, RD[i]->name, w ? "plays slab" : "live", (unsigned)B, (unsigned)(B / TICKS_BAR), (unsigned)lch.steps[i]);
            if (w) printf("%6u ms  LP slab is slot %u\n", fm1_ms, (unsigned)w);
#endif
        }
        lch_age();
        for (i = 0; i < RI_N; i++) if (lch.cur[i]) lch_play(i, B - 1u, b, step);
    } else
        for (i = 0; i < RI_N; i++) if (lch.cur[i]) lch_play(i, a, b, step);
}
/* a world steps only while it is live */
static int lch_frozen(int inst)
{
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 1
    return 0;                                    /* (mutant 1: muted, not frozen: the world goes on under its slab) */
#endif
    return lch_stone(inst);
}

/* ---------------------------------------------------------------- ALL FOUR: the keys, REC, PRESETS */
static void lch_say_n(void) { rm.note_t = 0; }   /* (keeping: the line at the foot says it, lch_keep_draw) */
static void lch_launch(int s)
{
    int i = s / 4, j = s % 4;
    if (!lch.sl[i][j].n || lch.del[i] == j + 1) { rm_say("SLOT EMPTY:", "REC, THEN THE KEY KEEPS INTO IT"); snd_ui(48);
#ifdef DINGHY_HOST
        printf("%6u ms  LP key %d: %s slot %d is empty, a blip\n", fm1_ms, s + 1, RD[i]->name, j + 1);
#endif
        return; }
    if (lch.want[i] != LCH_NONE && (lch.want[i] == j + 1 || (lch.want[i] == 0 && lch.cur[i] == j + 1))) { lch.want[i] = LCH_NONE; rm_say("SLOT", "NOT AFTER ALL"); snd_ui(64); return; }
    lch.want[i] = lch.cur[i] == j + 1 ? 0 : (uint8_t)(j + 1);
    rm_say(lch.want[i] ? "ON THE BAR LINE:" : "ON THE BAR LINE:", lch.want[i] ? "STONE" : "LIVE AGAIN"); snd_ui(76);
#if defined(DINGHY_HOST) && defined(LCH_MUT) && LCH_MUT == 2
    { uint32_t b = lch_now(); lch.cur[i] = lch.want[i]; lch.start[i] = b; lch.want[i] = LCH_NONE;   /* (mutant 2: at once, not on the bar line) */
      printf("%6u ms  LP state: %s %s at tick %u (bar line %u), world steps %u\n", fm1_ms, RD[i]->name, lch.cur[i] ? "plays slab" : "live", (unsigned)b, (unsigned)(b / TICKS_BAR), (unsigned)lch.steps[i]); }
#endif
#ifdef DINGHY_HOST
    printf("%6u ms  LP key %d: %s slot %d waits for the bar line\n", fm1_ms, s + 1, RD[i]->name, j + 1);
#endif
}
static void lch_wipe(int s)
{
    int i = s / 4, j = s % 4;
    if (!lch.sl[i][j].n) { snd_ui(48); return; }
    if (lch.cur[i] == j + 1) { lch.want[i] = 0; lch.del[i] = (uint8_t)(j + 1); }   /* (playing: live on the bar line, then it is gone) */
    else { lch_free(i, j); if (lch.want[i] == j + 1) lch.want[i] = LCH_NONE; }
    rm_say("SLAB", "WIPED"); snd_ui(55);
#ifdef DINGHY_HOST
    printf("%6u ms  LP wiped %s slot %d\n", fm1_ms, RD[i]->name, j + 1);
#endif
}
static void lch_keep_key(int s)
{
    int i = s / 4, j = s % 4;
    if (lch.sl[i][j].n && lch.over != s + 1 && !lch.cur[i]) { lch.over = (uint8_t)(s + 1); rm_say("SLOT FULL:", "THE KEY AGAIN KEEPS OVER IT"); snd_ui(64);
#ifdef DINGHY_HOST
        printf("%6u ms  LP key %d: %s slot %d is full, asked\n", fm1_ms, s + 1, RD[i]->name, j + 1);
#endif
        return; }
    if (lch_keep(i, j)) { lch.keep = 0; lch.over = 0; }
}
/* in ALL FOUR, before the chosen one gets the controls: the bottom row (taken here), REC, PRESETS while keeping.
   returns 1 when HOME's tap was taken (keeping put away) */
static int lch_fw(uint32_t low, int home_tap)
{
    int s;
    if (!lch_on()) return 0;
    if (home_tap && lch.keep) { lch.keep = 0; lch.over = 0; rm_say("KEEP", "NOT NOW"); snd_ui(67); return 1; }
    if (BDOWN(BTN_REC)) lch.rec_used = 0;
    if (BHELD(BTN_REC)) { for (s = 0; s < 16; s++) if (low >> s & 1u) { lch_wipe(s); lch.rec_used = 1; } }
    else {
        if ((in.bup >> BTN_REC & 1u) && !lch.rec_used) {
            lch.keep = !lch.keep; lch.over = 0;
            if (lch.keep) lch_say_n(); else rm_say("KEEP", "NOT NOW");
            snd_ui(lch.keep ? 84 : 67);
        }
        for (s = 0; s < 16; s++) if (low >> s & 1u) { if (lch.keep) lch_keep_key(s); else lch_launch(s); }
    }
    if (lch.keep && in.enc[ENC_PRESETS]) {
        static const uint8_t NB[3] = {1, 2, 4};
        int k = lch.n == 1 ? 0 : lch.n == 2 ? 1 : 2;
        k = iclamp(k + (in.enc[ENC_PRESETS] > 0 ? 1 : -1), 0, 2); lch.n = NB[k]; in.enc[ENC_PRESETS] = 0;
        lch_say_n(); snd_ui(70 + k * 3);
    }
    return 0;
}
/* the bottom row's lights in ALL FOUR: a slab lit, one playing bright on the beat, one waiting blinking, keeping:
   the empty slots that would take it blinking */
static void lch_leds(int chosen)
{
    int s;
    uint32_t blink = (rm.t / 160u) & 1u, beat = (rm.tq8 >> 8) % TICKS_BEAT < 30u;
    if (!lch_on()) return;
    for (s = 0; s < 16; s++) {
        int i = s / 4, j = s % 4, full = lch.sl[i][j].n != 0;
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
/* a box whose instrument plays a slab: grey stone over its still world; the slab's hits on a strip, a line going along */
static void lch_box_stone(int who, int32_t x, int32_t y, int32_t h)
{
    int sl = lch.cur[who] - 1, k;
    uint32_t L, f, pos;
    int32_t sx = x + 6, sw = 106, sy = y + h / 2 - 22, shh = 44;
    if (!lch_on() || sl < 0 || !lch.sl[who][sl].n) return;
    galpha(150); grect(x, y, 118, h, LCH_STONE_D); galpha(256);
    L = (uint32_t)lch.sl[who][sl].bars * TICKS_BAR; f = lch.sl[who][sl].first;
    pos = (lch_now() - lch.start[who]) % L;
    grect(sx, sy, sw, shh, LCH_STONE_D); gbox(sx, sy, sw, shh, LCH_STONE); gbox(sx + 1, sy + 1, sw - 2, shh - 2, 0x4A49u);
    for (k = 1; k < lch.sl[who][sl].bars; k++) { galpha(120); grect(sx + 1 + (int32_t)(k * TICKS_BAR * (uint32_t)(sw - 2) / L), sy + 2, 1, shh - 4, LCH_STONE); galpha(256); }   /* (its bar lines) */
    for (k = 0; k < lch.sl[who][sl].n; k++) {
        const lph_t *e = &lch_hit[f + k];
        int32_t hx = sx + 2 + (int32_t)(e->t * (uint32_t)(sw - 5) / L), hy = sy + shh - 6 - (int32_t)e->deg * (shh - 10) / 40, hw = e->len ? imax(2, (int32_t)(e->len * (uint32_t)(sw - 5) / L)) : 2;
        int lit = pos >= e->t && pos < e->t + (e->len ? e->len : 24u);
        galpha(lit ? 256 : 110 + e->vel / 2); grect(hx, hy, hw, 2, lit ? th->text : 0xC618u); galpha(256);
    }
    grect(sx + 2 + (int32_t)(pos * (uint32_t)(sw - 5) / L), sy + 2, 1, shh - 4, ri_col(who));   /* (where it is) */
    {
        char b[8] = "SLAB ";
        b[5] = (char)('1' + sl); b[6] = 0;
        gtext(sx + 3, sy + 3, b, 0xC618u, 1);
    }
}
/* a box's four slots, small marks on its inner edge (toward the middle, clear of the dish): empty, a slab, playing,
   waiting; keeping: the empty ones that would take it blink red */
static void lch_box_slots(int who, int32_t x, int32_t y, int32_t h, int right, int bottom, int chosen)
{
    int j;
    int32_t my = bottom ? y + 3 : y + h - 9, mx0 = right ? x + 46 : x + 4;
    uint32_t blink = (rm.t / 160u) & 1u, beat = (rm.tq8 >> 8) % TICKS_BEAT < 30u;
    if (!lch_on()) return;
    for (j = 0; j < 4; j++) {
        int32_t sx = mx0 + j * 18;
        int full = lch.sl[who][j].n != 0, s = who * 4 + j;
        int waits = lch.want[who] != LCH_NONE && (lch.want[who] == j + 1 || (lch.want[who] == 0 && lch.cur[who] == j + 1));
        int keepme = lch.keep && (chosen == RI_MIX || chosen == who) && (!full || lch.over == s + 1);
        grect(sx - 1, my - 1, 16, 8, th->bg);
        if (keepme) { if (blink || lch.over == s + 1) grect(sx, my, 14, 6, LCH_RED); gbox(sx, my, 14, 6, LCH_RED); continue; }
        if (lch.cur[who] == j + 1) { grect(sx, my, 14, 6, (waits && blink) ? LCH_STONE : ri_col(who)); if (beat) gbox(sx - 1, my - 1, 16, 8, th->text); }
        else if (waits) { grect(sx, my, 14, 6, blink ? th->text : LCH_STONE); }
        else if (full) { grect(sx, my, 14, 6, LCH_STONE); gbox(sx, my, 14, 6, 0xC618u); }
        else { galpha(150); gbox(sx, my, 14, 6, th->mute); galpha(256); }
    }
}
/* keeping: the line at the foot */
static void lch_keep_draw(void)
{
    const char *t = lch.n == 1 ? "KEEP LAST 1 BAR: PICK A SLOT" : lch.n == 2 ? "KEEP LAST 2 BARS: PICK A SLOT" : "KEEP LAST 4 BARS: PICK A SLOT";
    int32_t w;
    if (!lch_on() || !lch.keep) return;
    w = gtextw(t, 1) + 12;
    grect(120 - w / 2, 214, w, 14, th->panel); gbox(120 - w / 2, 214, w, 14, LCH_RED);
    gtextc(120, 217, t, th->text, 1);
    gtextc(120, 229, "PRESETS: 1 2 4 BARS   REC: NOT NOW", th->mute, 1);
}
