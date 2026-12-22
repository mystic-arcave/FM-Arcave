/* SPDX-License-Identifier: GPL-3.0-only */
/* THE CASCADE: an instrument for FM-ARCAVE's music room that is LOADED into a place of the room, not built into the
 * firmware (firmware/src/arcave/mi.h; docs/MACHINES.md). Number 24, version 2, for MI_API 4 (EDIT in its own words).
 * Version 2 (F1, Ben 2026-12-03: "THE CASCADE gets parameters for EDIT KNOB 2-4"): a stone's THROW, NOTE and RING.
 * Its world, its picture, its keys and its voices are the third preview Ben approved on 2026-12-02
 * (docs/music-room-proposals/drones/proto/cascade3.c, "the beauty pass"), unchanged in what a player sees and hears,
 * with a lesson and these mended: a bowl's note is let go at the step it was held on (PRESETS changing the tuning left
 * it held until the room's 20 s), and a change of PRESETS sings the bowls that sing again in the new notes.
 *
 * Ben, 2026-12-02: "4 streams, each a voice you can control how much is flowing with knob 1-4 and the bottom row of
 * keys ... move stones into the path to move the water around"; then "sound wise it could be more pleasing and the
 * visuals more water like. There can be a sparkle shimmer control."
 *
 * Four streams fall down a cliff, each a voice. At the foot stand nine bowls, each a note. A BOWL SINGS WHILE WATER
 * FALLS INTO IT, in the voice of the stream that fills it. Sixteen stones sit in the cliff: a key pushes its stone
 * out into the water's path, and every drop that lands on it goes to one side or the other. So the knobs say WHO
 * sings, the stones say WHICH NOTES, and no key is a note.
 *
 *   KNOB 1 CHOIR    how much water in the first stream: a voice
 *   KNOB 2 GLASS    the second: glass (FM), an octave or two up
 *   KNOB 3 STRINGS  the third: five saws close together, well behind a filter
 *   KNOB 4 DEEP     the fourth: nearly a sine, always in the bass
 *                   A thin stream is single drops: its bowls drip, and sing only now and then. A full one is a steady note.
 *   bottom row      sixteen stones, four to a row down the cliff. A key puts its stone into the path or takes it
 *                   out again. A SPLITTER sends each drop left or right by chance; a LEFT or RIGHT RAMP sends all of
 *                   them that way (EDIT, KNOB 1, gives a stone its kind; ALGORITHM has ready-made stones)
 *   top row         1-9: a leaf over that bowl (water runs off it to a neighbour). 10: every stone out.
 *                   11: SHAKE, the cliff puts stones in and out as it likes
 *   SELECT          SPARKLE: a drop that falls into a singing bowl may ring a small bell high above the bowl's note,
 *                   and the water and the wet rock glitter. 0: none
 *   PRESETS         the bowls' notes: OPEN, FIFTHS, CLOSE
 *   SEQ             THE TURNING STONE: one stone goes in and out by itself. Held: KNOB 1 WHICH, KNOB 2 EVERY,
 *                   KNOB 3 WIND (which way a splitter's drops lean)
 *   PLAY            the falls run, or FREEZE: every drop hangs where it is and the chord stays
 *   EDIT, a stone's key held (version 2): KNOB 1 WHAT it is; KNOB 2 THROW: 1-3 let 3/4, 1/2 or 1/4 of its drops fall
 *                   straight past, 4 sends every one a column aside (as version 1 did), 5-8 throw 1/4 .. all of them
 *                   two columns; KNOB 3 NOTE: the note the stone rings at; KNOB 4 RING: STILL (it never rings: as
 *                   version 1), then how often and how bright the water knocks a note out of it.
 *                   (The firmware draws KNOB 3 as a note name and KNOB 2 and 4 as bars with a word, so the note went
 *                   on KNOB 3, not on KNOB 2 as the lead first proposed, and the splitter's lean stays WIND, SEQ's.)
 *
 * Six bowls sing at once at most (the room holds eight oscillators for all its instruments: RHO_OSC in ac_room.h): a
 * seventh takes the place of the one that has sung longest. A bowl is held anew at 18 s (the room lets a held note go
 * at 20 s). Playing together, every FM-1 runs its own water from the same knobs and stones: the drops fall by each
 * one's own chance, so the chords are alike, not the same.
 *
 * The rules of a loaded instrument, all kept here: no variables of its own (its world is the ca_t it is handed, its
 * tables are const), nothing of the firmware's by name (everything through a and c), no C library, whole numbers
 * only, and no 64-bit division. */
#include "../src/arcave/mi.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the instrument as main has it */
#endif
#if AC_WINTER
#include "wn_mi.h"
#endif
/* (tests: the host build that stands the cascade in a place, INSID=24 tests/run_arcave.sh, writes what it does to the
   log as "DR ..." lines, the preview's trace (DR_TRACE does the same in a preview's own build); the FM-1's file has
   none of it) */
#if ((defined AC_TEST_INSID && AC_TEST_INSID == 24) || defined DR_TRACE) && !defined MM_MODULE
extern int printf(const char *, ...);
#define DR_T(...) printf(__VA_ARGS__)
#else
#define DR_T(...) ((void)0)
#endif

#define CA_NP 150                                 /* drops in the air at once */
#define CA_NB 9                                   /* bowls, and the columns the water can fall in */
#define CA_MAX 6                                  /* bowls singing at once */
#define CA_CX(c) (20 + (c) * 25)
#define CA_TOP 22
#define CA_BOWL 178
enum { CAK_NONE, CAK_SPLIT, CAK_LEFT, CAK_RIGHT, CAK_N };
static const uint8_t CA_RY[4] = {54, 84, 114, 144};                       /* the four rows of stones */
static const uint8_t CA_SC[4][4] = {{1, 3, 5, 7}, {0, 2, 4, 6}, {1, 3, 5, 7}, {2, 4, 6, 8}};   /* each row's four columns */
static const uint8_t CA_SPR[4] = {1, 3, 5, 7};                            /* the column each stream starts in */
static const uint8_t CA_TUNE[3][CA_NB] = {{0, 3, 5, 7, 8, 10, 11, 13, 14}, {0, 3, 5, 8, 10, 13, 15, 18, 20}, {5, 6, 7, 8, 9, 10, 11, 12, 13}};
static const uint16_t CA_ATT[4] = {600, 1100, 1600, 2000};                 /* a hold's `size`: its attack, ms */
static const uint16_t CA_EVERY[4] = {384, 768, 1536, 3072};

typedef struct { int16_t x, y, vy; uint8_t on, s, c, row; } ca_drop_t;   /* x, y: px * 32; vy: px * 256 in 10 ms */
typedef struct { uint8_t x, y, t, s; } ca_glint_t;
typedef struct {
    ca_drop_t d[CA_NP];
    uint16_t f[CA_NB][4];                        /* what falls into each bowl from each stream, smoothed */
    uint16_t age[CA_NB], acc[4];
    uint32_t wt;                                 /* the water's own clock: it stands still in a FREEZE */
    int32_t pan;
    ca_glint_t g[8];
    uint8_t on[CA_NB], who[CA_NB], deg[CA_NB], quiet[CA_NB], lid[CA_NB], rip[CA_NB], other[CA_NB], pk[CA_NB];   /* on: 1 it sings, 2 it gave its place away; deg: the step it is held on */
    uint8_t fl[CA_NB][5], ld[CA_NB][5];          /* how much water is in each stretch of each column, and whose most of it is */
    uint8_t in[MI_NPART], hit[MI_NPART];         /* a stone is in the path; it was just hit */
    uint8_t rung[MI_NPART];                      /* (version 2) 10 ms steps until the stone may ring again */
    uint8_t gap, gn, psel, ppre, inited;
    /* the lesson: the player's stones and leaves while it runs, given back when it is over */
    uint8_t les, les_in[MI_NPART], les_lid[CA_NB];
    uint32_t les_ms, les_sum;
} ca_t;
static const uint8_t CA_W[5] = {2, 4, 5, 6, 6};  /* drops linger at the top and race at the foot: this evens the count out */
static const uint8_t CA_RGB[4][3] = {{255, 214, 150}, {140, 235, 255}, {255, 160, 195}, {165, 160, 255}};

static const char *const CA_KINDS[CAK_N] = {"NOTHING", "SPLITTER", "LEFT RAMP", "RIGHT RAMP"};
static const uint8_t CA_SND[CAK_N] = {MI_SILENT, MI_SILENT, MI_SILENT, MI_SILENT};
static const char *const CA_BOWLS[3] = {"OPEN", "FIFTHS", "CLOSE"};
static const char *const CA_ALGOS[3] = {"YOUR OWN", "SPLITTERS", "RAMPS AND SPLITTERS"};
static const char *const CA_VOICE[4] = {"CHOIR", "GLASS", "STRINGS", "DEEP"};
/* (MI_API 4) EDIT's words: KNOB 1 the firmware's WHAT; a part's size is its THROW, its quality its RING */
static const char *const CA_EDN[4] = {0, "THROW", "NOTE", "RING"};
static const char *const CA_THROW[8] = {"3/4 PAST", "HALF PAST", "1/4 PAST", "ASIDE", "1/4 FAR", "HALF FAR", "3/4 FAR", "ALL FAR"};
static const char *const CA_RING[8] = {"STILL", "RARE", "SOFT", "NOW AND THEN", "OFTEN", "BRIGHT", "CLEAR", "EVERY DROP"};

static mm_col_t ca_mix(int s, int wh)             /* a stream's colour, wh eighths of the way to the white of water */
{
    int32_t r = CA_RGB[s][0], g = CA_RGB[s][1], b = CA_RGB[s][2];
    if (wh > 8) wh = 8;
    r += (228 - r) * wh / 8; g += (246 - g) * wh / 8; b += (255 - b) * wh / 8;
    return MM_RGB(r, g, b);
}
static mm_col_t ca_col(int s) { return ca_mix(s, 0); }
static int ca_stone(int row, int col) { int k; for (k = 0; k < 4; k++) if (CA_SC[row][k] == col) return row * 4 + k; return -1; }
static int32_t ca_total(const ca_t *w, int b) { return w->f[b][0] + w->f[b][1] + w->f[b][2] + w->f[b][3]; }
static int ca_lead(const ca_t *w, int b) { int s, m = 0; for (s = 1; s < 4; s++) if (w->f[b][s] > w->f[b][m]) m = s; return m; }

static void ca_init(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    ca_t *w = (ca_t *)wv;
    (void)a; (void)c;
    w->inited = 1;
}
static void ca_set(ca_t *w, mi_ctx_t *c, int i, int in, const char *who)
{
    if (!c->r->p[i].what || w->in[i] == in) return;
    w->in[i] = (uint8_t)in;
    DR_T("DR %6u stone %2d %s  (row %d, column %d, %s; %s)\n", (unsigned)c->ms, i + 1, in ? "in " : "out", i / 4 + 1, CA_SC[i / 4][i % 4] + 1, CA_KINDS[c->r->p[i].what], who);
    (void)who;
}
static void ca_stop(ca_t *w, mi_ctx_t *c, const mi_api_t *a, int b, const char *why)
{
    if (w->on[b] == 1) {
        a->let(w->who[b], w->deg[b]);            /* (the step it was held on, whatever PRESETS says now) */
        DR_T("DR %6u off  bowl %d  %-7s after %5u ms  (%s)\n", (unsigned)c->ms, b + 1, CA_VOICE[w->who[b]], (unsigned)w->age[b] * 10u, why);
    }
    (void)c; (void)why;
    w->on[b] = 0; w->age[b] = 0; w->other[b] = 0;
}
static void ca_start(ca_t *w, mi_ctx_t *c, const mi_api_t *a, int b)
{
    int32_t f = ca_total(w, b);
    int i, n = 0, old = -1, s = ca_lead(w, b), att = f >= 1700 ? 0 : f >= 1000 ? 1 : f >= 650 ? 2 : 3;
    for (i = 0; i < CA_NB; i++) if (w->on[i] == 1) { n++; if (old < 0 || w->age[i] > w->age[old]) old = i; }
    if (n >= CA_MAX) {
        a->let(w->who[old], w->deg[old]);
        DR_T("DR %6u way  bowl %d  gives its place away after %u ms\n", (unsigned)c->ms, old + 1, (unsigned)w->age[old] * 10u);
        w->on[old] = 2;
    }
    w->pan = (b - 4) * 16;
    w->deg[b] = CA_TUNE[c->r->preset % 3][b];
    a->hold(s, w->deg[b], f >= 1700 ? 215 : f >= 1000 ? 170 : 125, att, 0);
    w->on[b] = 1; w->who[b] = (uint8_t)s; w->age[b] = 0; w->quiet[b] = 0; w->other[b] = 0;
    DR_T("DR %6u on   bowl %d  %-7s flow %4d  attack %4d ms\n", (unsigned)c->ms, b + 1, CA_VOICE[s], (int)f, CA_ATT[att]);
}
static void ca_hush(ca_t *w, mi_ctx_t *c, const mi_api_t *a, const char *why) { int b; for (b = 0; b < CA_NB; b++) ca_stop(w, c, a, b, why); }

/* the layout as a number: the player's is summed when a lesson begins, and the lesson is over when it is back (the
 * lesson's stones say note 1, which the cascade does not use, so its scene never sums as the player's) */
static uint32_t ca_sum(const mi_inst_t *r, const mi_api_t *a)
{
    uint32_t h = 0x43415343u;
    int s;
    for (s = 0; s < MI_NPART; s++) h = a->hash(h ^ ((uint32_t)r->p[s].what | (uint32_t)r->p[s].size << 8 | (uint32_t)r->p[s].note << 16 | (uint32_t)r->p[s].qual << 24));
    return h;
}
/* the lesson is over: a quarter of a second without a frame of it, and the player's own layout back (the room gives
 * that back when the lesson ends; a topic of the firmware's, LFO or FX, plays on the lesson's scene without a frame of
 * the cascade's lesson, and that is not the end). The player's stones and leaves as they were */
static void ca_les_end(ca_t *w, mi_ctx_t *c, const mi_api_t *a)
{
    int i;
    if (!w->les || c->ms - w->les_ms < 250u || ca_sum(c->r, a) != w->les_sum) return;
    ca_hush(w, c, a, "the lesson is over");
    for (i = 0; i < MI_NPART; i++) w->in[i] = w->les_in[i];
    for (i = 0; i < CA_NB; i++) w->lid[i] = w->les_lid[i];
    w->les = 0;
    DR_T("DR %6u lesson over: stones ", (unsigned)c->ms);
    for (i = 0; i < MI_NPART; i++) DR_T("%c", w->in[i] ? '1' : '0');
    DR_T(" leaves ");
    for (i = 0; i < CA_NB; i++) DR_T("%c", w->lid[i] ? '1' : '0');
    DR_T("\n");
}
static void ca_step(void *wv, mi_ctx_t *c, const mi_api_t *a)   /* 10 ms */
{
    ca_t *w = (ca_t *)wv;
    const mi_inst_t *r = c->r;
    int32_t wind = (int32_t)r->sq[2] - 4, sel = r->sel > 8 ? 8 : r->sel;
    int i, s, b, g;
    ca_les_end(w, c, a);
    if (w->psel != sel + 1) { w->psel = (uint8_t)(sel + 1); DR_T("DR %6u sparkle %d of 8\n", (unsigned)c->ms, (int)sel); }
    if (w->ppre != r->preset % 3 + 1) {          /* PRESETS: the bowls that sing are sung again in the new notes */
        int was = w->ppre;
        w->ppre = (uint8_t)(r->preset % 3 + 1);
        DR_T("DR %6u bowls %s\n", (unsigned)c->ms, CA_BOWLS[r->preset % 3]);
        if (was) for (b = 0; b < CA_NB; b++) if (w->on[b] == 1) { ca_stop(w, c, a, b, "retuned"); ca_start(w, c, a, b); }
    }
    for (i = 0; i < 8; i++) if (w->g[i].t) w->g[i].t = (uint8_t)(w->g[i].t > 9 ? w->g[i].t - 9 : 0);
    for (i = 0; i < MI_NPART; i++) { if (w->hit[i]) w->hit[i] = (uint8_t)(w->hit[i] > 20 ? w->hit[i] - 20 : 0); if (w->in[i]) c->r->fl[i] = 170; if (w->rung[i]) w->rung[i]--; }
    for (b = 0; b < CA_NB; b++) if (w->rip[b]) w->rip[b] = (uint8_t)(w->rip[b] > 8 ? w->rip[b] - 8 : 0);
    if (c->edit) return;
    if (r->seq && a->cross(CA_EVERY[r->sq[1] & 3u], 0, 0)) ca_set(w, c, r->sq[0] & 15, !w->in[r->sq[0] & 15], "the turning stone");
    for (b = 0; b < CA_NB; b++) if (w->on[b] == 1) { w->age[b]++; if (w->age[b] > 1800) { ca_stop(w, c, a, b, "the room's 20 s"); if (!r->run || ca_total(w, b) >= 500) ca_start(w, c, a, b); } }   /* (in a FREEZE it always comes back: the chord stays) */
    if (!r->run) return;                         /* FREEZE: every drop hangs, and what sings sings on */
    w->wt++;
    if (w->gap) w->gap--;
    for (b = 0; b < CA_NB; b++) if (w->pk[b]) w->pk[b]--;
    /* the springs */
    for (s = 0; s < 4; s++) {
        w->acc[s] = (uint16_t)(w->acc[s] + c->k[s] + (int32_t)(a->rnd() % 24u));
        if (c->k[s] < 4) { w->acc[s] = 0; continue; }
        if (w->acc[s] < 256) continue;
        w->acc[s] -= 256;
        for (i = 0; i < CA_NP; i++) if (!w->d[i].on) {
            ca_drop_t *d = &w->d[i];
            d->on = 1; d->s = (uint8_t)s; d->c = CA_SPR[s]; d->row = 0; d->vy = 40;
            d->x = (int16_t)((CA_CX(d->c) << 5) + (int32_t)(a->rnd() % 192u) - 96); d->y = CA_TOP << 5;
            break;
        }
    }
    /* the drops: down, onto a stone and to one side, or into a bowl */
    for (i = 0; i < CA_NP; i++) {
        ca_drop_t *d = &w->d[i];
        if (!d->on) continue;
        d->vy = (int16_t)(d->vy + 5 > 520 ? 520 : d->vy + 5);
        d->y = (int16_t)(d->y + (d->vy >> 3)); d->x = (int16_t)(d->x + ((CA_CX(d->c) << 5) + (((i * 37) % 9 - 4) << 4) - d->x) / 14);
        if (d->row < 4 && d->y >= (CA_RY[d->row] - 5) << 5) {
            int k = ca_stone(d->row, d->c);
            d->row++;
            if (k >= 0 && w->in[k] && r->p[k].what) {
                const mi_part_t *p = &r->p[k];
                int sz = p->size & 7, q = p->qual & 7;
                w->hit[k] = 255;
                if (sz < 3 && (int32_t)(a->rnd() % 4u) < 3 - sz) {
                    /* THROW 1-3 (version 2): this drop falls straight past the stone */
                } else {
                    int dir = p->what == CAK_LEFT ? -1 : p->what == CAK_RIGHT ? 1 : ((int32_t)(a->rnd() % 100u) < 50 + wind * 11 ? 1 : -1);
                    int far = sz > 3 && (int32_t)(a->rnd() % 4u) < sz - 3;   /* THROW 5-8: two columns (version 2) */
                    int st = far ? 2 : 1;
                    if (d->c + dir * st < 0 || d->c + dir * st >= CA_NB) dir = -dir;
                    d->c = (uint8_t)(d->c + dir * st); d->vy = (int16_t)(far ? -160 : -110);
                }
                if (q && !w->rung[k] && (int32_t)(a->rnd() % 8u) < q) {   /* RING (version 2): the water knocks the stone's NOTE out of it */
                    w->pan = (CA_SC[k / 4][k % 4] - 4) * 16;
                    a->hit(6, p->note, 40 + q * 14, 0, q);
                    w->rung[k] = (uint8_t)(34 - q * 3);
                    DR_T("DR %6u ring stone %d  note %d  ring %d\n", (unsigned)c->ms, k + 1, (int)p->note, q);
                }
            }
        }
        if (d->y >= (CA_BOWL - 2) << 5) {
            b = d->c;
            if (w->lid[b]) {                     /* a leaf: it runs off to a neighbour, once */
                int dir = a->rnd() & 1u ? 1 : -1;
                if (b + dir < 0 || b + dir >= CA_NB) dir = -dir;
                b += dir;
                if (w->lid[b]) { d->on = 0; continue; }
            }
            w->f[b][d->s] = (uint16_t)(w->f[b][d->s] + 128 > 60000 ? 60000 : w->f[b][d->s] + 128);
            w->rip[b] = 255; d->on = 0;
            if (w->on[b] == 1) {                 /* SPARKLE: a drop into a singing bowl may ring a small bell high above its note */
                if (sel && !w->gap && (int32_t)(a->rnd() % 8u) < sel) {
                    ca_glint_t *q = &w->g[w->gn++ & 7];
                    w->pan = (b - 4) * 16 + (int32_t)(a->rnd() % 17u) - 8;
                    a->hit(4, CA_TUNE[r->preset % 3][b], 60 + (int32_t)(a->rnd() % 60u), 0, a->rnd() % 4u == 0);
                    w->gap = (uint8_t)(88 / sel);
                    q->x = (uint8_t)(CA_CX(b) + (int32_t)(a->rnd() % 15u) - 7); q->y = (uint8_t)(CA_BOWL - 8 - (int32_t)(a->rnd() % 70u)); q->t = 255; q->s = d->s;
                    DR_T("DR %6u glint bowl %d\n", (unsigned)c->ms, b + 1);
                }
            } else if (!w->pk[b]) {              /* a bowl that does not sing drips */
                w->pan = (b - 4) * 16;
                a->hit(5, CA_TUNE[r->preset % 3][b], 50 + (int32_t)(a->rnd() % 40u), 0, 0);
                w->pk[b] = 14;
                DR_T("DR %6u drip bowl %d\n", (unsigned)c->ms, b + 1);
            }
        }
    }
#if ((defined AC_TEST_INSID && AC_TEST_INSID == 24) || defined DR_TRACE) && !defined MM_MODULE
    if (w->wt % 100u == 0) {                     /* (tests: how much falls into each bowl, once a second of running water) */
        DR_T("DR %6u flows", (unsigned)c->ms);
        for (b = 0; b < CA_NB; b++) DR_T(" %d", (int)ca_total(w, b));
        DR_T("\n");
    }
#endif
    {                                            /* how much water is where, for the picture */
        uint8_t cnt[CA_NB][5][4];
        for (b = 0; b < CA_NB; b++) for (g = 0; g < 5; g++) for (s = 0; s < 4; s++) cnt[b][g][s] = 0;
        for (i = 0; i < CA_NP; i++) if (w->d[i].on && cnt[w->d[i].c][w->d[i].row][w->d[i].s] < 250) cnt[w->d[i].c][w->d[i].row][w->d[i].s]++;
        for (b = 0; b < CA_NB; b++) for (g = 0; g < 5; g++) {
            int32_t n = 0, m = 0, e;
            for (s = 0; s < 4; s++) { n += cnt[b][g][s]; if (cnt[b][g][s] > cnt[b][g][m]) m = s; }
            e = n * CA_W[g]; if (e > 255) e = 255;
            w->fl[b][g] = (uint8_t)((w->fl[b][g] * 7 + e + (e > w->fl[b][g] ? 7 : 0)) / 8);
            if (n) w->ld[b][g] = (uint8_t)m;
        }
    }
    /* the bowls */
    for (b = 0; b < CA_NB; b++) {
        int32_t f;
        for (s = 0; s < 4; s++) w->f[b][s] = (uint16_t)(w->f[b][s] - (w->f[b][s] + 63) / 64);
        f = ca_total(w, b);
        if (w->on[b]) {
            w->quiet[b] = (uint8_t)(f < 260 ? w->quiet[b] + 1 : 0);
            if (w->quiet[b] > 45) { ca_stop(w, c, a, b, "dry"); continue; }
            if (w->on[b] == 1) {                 /* another stream has the most of it now, and for a while: its voice takes over */
                int ld = ca_lead(w, b);
                w->other[b] = (uint8_t)(ld != w->who[b] && w->f[b][ld] > w->f[b][w->who[b]] * 3 / 2 ? w->other[b] + 1 : 0);
                if (w->other[b] > 60) { ca_stop(w, c, a, b, "another stream fills it"); ca_start(w, c, a, b); }
            }
        } else if (f >= 500) { if (++w->other[b] > 45) ca_start(w, c, a, b); }   /* (a moment, to hear how much is coming) */
        else w->other[b] = 0;
    }
}
static void ca_key(void *wv, mi_ctx_t *c, const mi_api_t *a, int i, int vel)   /* a stone, in or out */
{
    ca_t *w = (ca_t *)wv;
    if (!vel) return;
    ca_set(w, c, i, !w->in[i], "a key"); a->ui(w->in[i] ? 79 : 67);
}
static void ca_top(void *wv, mi_ctx_t *c, const mi_api_t *a, int i)
{
    ca_t *w = (ca_t *)wv;
    int k;
    if (i < CA_NB) { w->lid[i] ^= 1u; DR_T("DR %6u leaf %s bowl %d\n", (unsigned)c->ms, w->lid[i] ? "over" : "off ", i + 1); }
    else if (i == 9) for (k = 0; k < MI_NPART; k++) ca_set(w, c, k, 0, "all out");
    else for (k = 0; k < MI_NPART; k++) ca_set(w, c, k, (int)(a->rnd() % 3u == 0), "shake");
}
static void ca_play(void *wv, mi_ctx_t *c, const mi_api_t *a, int on) { (void)wv; a->ui(on ? 72 : 60); DR_T("DR %6u %s\n", (unsigned)c->ms, on ? "thaw" : "freeze"); (void)c; }
static void ca_layout(void *wv, mi_ctx_t *c, const mi_api_t *a, int n)
{
    mi_part_t *p = c->r->p;
    static const uint8_t K2[MI_NPART] = {CAK_SPLIT, CAK_RIGHT, CAK_SPLIT, CAK_LEFT, CAK_RIGHT, CAK_SPLIT, CAK_SPLIT, CAK_LEFT, CAK_SPLIT, CAK_LEFT, CAK_RIGHT, CAK_SPLIT, CAK_SPLIT, CAK_RIGHT, CAK_LEFT, CAK_SPLIT};
    int s;
    (void)wv; (void)a;
    for (s = 0; s < MI_NPART; s++) { p[s].what = n == 2 ? K2[s] : CAK_SPLIT; p[s].size = 3; p[s].note = (uint8_t)(s % 8u); p[s].qual = 0; }   /* (version 2: THROW ASIDE, RING STILL, as version 1 sounded; a NOTE ready for RING) */
    DR_T("DR %6u layout %s\n", (unsigned)c->ms, CA_ALGOS[n < 3 ? n : 0]);
}
/* its voices: a stream each (0-3), then the SPARKLE's small bell (4), a dry bowl's drip (5) and a stone's RING (6). `size` is a held
 * note's attack (CA_ATT). The four streams are long, slow and soft-edged: nothing in them buzzes */
static void ca_voice(void *wv, mi_ctx_t *c, const mi_api_t *a, int voice, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    const ca_t *w = (const ca_t *)wv;
    int32_t n = a->note(deg), att = CA_ATT[size & 3], pan = w->pan;
    (void)c;
    switch (voice) {
    case 0:                                      /* CHOIR: OO opening to O, behind a low-pass, a slow vibrato coming in late */
        n += 12;
        a->flt(1, n + 33, 10, 0, 100); a->tone(255, 200, 5000, 0); a->move(46, 1400, 7, 14, 0, 0); a->sus(190, 3000);
        a->vo(n, 0, 1500, MIW_VOICE, 5200, att, 0, pan);
        break;
    case 1:                                      /* GLASS: two sines, an octave or two up, never above the top of a piano's middle */
        n += 24; while (n > 88) n -= 12;
        a->tone(8, 28 + vel / 8, 6000, 32); a->move(3, 0, 0, 28, 0, 0); a->sus(180, 3300);
        a->vo(n, 0, 1800, MIW_FM, 2000, att, 0, pan);
        break;
    case 2:                                      /* STRINGS: five saws close together, well behind a filter that sways a little */
        n += 12;
        a->flt(1, n + 29 + vel / 16, 14, 0, 100); a->tone(24, 95, 6000, 0); a->move(2, 0, 0, 0, 7, 0); a->sus(195, 3000);
        a->vo(n, 0, 1500, MIW_SWARM, 3600, att, 0, pan);
        break;
    case 3:                                      /* DEEP: nearly a sine, an octave under the others and never out of the bass, bending a little as it stays */
        n -= 12; while (n > 52) n -= 12;
        a->tone(10, 44 + vel / 8, 7000, 0); a->move(2, 0, 0, 22, 0, 0); a->sus(200, 3300);
        a->vo(n, 0, 1800, MIW_PD, 3000, att, 0, pan / 2);
        break;
    case 4:                                      /* SPARKLE: a small glass bell, two octaves up (qual: a fifth above that) */
        n += 24 + (qual ? 7 : 0); while (n > 98) n -= 12; while (n < 74) n += 12;
        a->tone(34, 4, 450, 56);
        a->vo(n, 0, 520, MIW_FM, 600 + vel * 4, 4, (int32_t)(a->rnd() % 9u) - 4, pan);
        break;
    case 6:                                      /* RING (version 2): a stone the water knocks, at its NOTE; qual 1-7 brighter and longer */
        n += 12; while (n > 86) n -= 12; while (n < 55) n += 12;
        a->tone(30 + qual * 18, 6 + qual * 4, 160 + qual * 40, 48);
        a->vo(n, 0, 120 + qual * 45, MIW_FM, 500 + vel * 4, 2, 0, pan);
        break;
    default:                                     /* a drip (version 3, Ben 2026-12-14: "I don't love the dripping sounds. Try
                                                    something softer"): a round note an octave lower than it was, breathed in
                                                    over 30 ms and settling a little from below, not plucked and sliding */
        n += 12; while (n > 79) n -= 12;
        a->glide(-1, 90); a->tone(16, 0, 200, 0);
        a->vo(n, 0, 380, MIW_PD, 380 + vel * 3, 30, 0, pan);
        break;
    }
}

/* ---- its picture */
static int32_t ca_y0(int g) { return g == 0 ? CA_TOP : CA_RY[g - 1] - 5; }
static int32_t ca_y1(int g) { return g == 4 ? CA_BOWL + 3 : CA_RY[g] - 5; }
static void ca_draw(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    const ca_t *w = (const ca_t *)wv;
    const mi_inst_t *r = c->r;
    static const uint8_t HW[8] = {9, 9, 9, 8, 8, 7, 5, 3};            /* a bowl's half width, row by row down */
    mm_col_t ice = MM_RGB(200, 230, 255), white = MM_RGB(236, 248, 255), text = c->col[MMC_TEXT];
    int32_t sel = r->sel > 8 ? 8 : r->sel, wt = (int32_t)w->wt;
    int32_t xy[8];
    int i, j, s, b, g, row, k;
    for (i = 0; i < 11; i++) a->rect(0, 13 + i * 17, 240, 17, MM_RGB(4 + (10 - i), 9 + (10 - i) * 2, 18 + (10 - i) * 3));   /* the cliff by night, lighter where the moon reaches */
    for (i = 0; i < 9; i++) { a->alpha(18 + (i * 37) % 22); a->line(0, 30 + i * 17 + (i * 5) % 7, 240, 24 + i * 17 + (i * 11) % 9, MM_RGB(50, 90, 115)); }
    for (i = 0; i < 12; i++) {                                         /* ledges: a lit edge over a shadow */
        uint32_t h = a->hash((uint32_t)i * 7919u + 3u);
        int32_t x = (int32_t)(h % 220u), y = 30 + (int32_t)((h >> 8) % 140u), wd = 10 + (int32_t)((h >> 16) % 22u);
        a->alpha(46); a->rect(x, y, wd, 1, MM_RGB(90, 140, 165)); a->alpha(70); a->rect(x + 1, y + 1, wd, 2, MM_RGB(2, 5, 10));
    }
#if AC_WINTER
    if (WI_ON(c)) {                                                    /* (the winter skin, docs/WINTER.md: the cliff in snow and ice, the water, the stones and the bowls as they are) */
        for (i = 0; i < 12; i++) {                                     /* (snow on the ledges, ice under them) */
            uint32_t h = a->hash((uint32_t)i * 7919u + 3u);
            int32_t x = (int32_t)(h % 220u), y = 30 + (int32_t)((h >> 8) % 140u), wd = 10 + (int32_t)((h >> 16) % 22u);
            a->alpha(170); wi_drift(a, x, x + wd, y, 2, (uint32_t)i, WNC_SHADE); a->alpha(120); wi_icicles(a, x + 1, x + wd, y + 1, (uint32_t)i * 3u, 6, WNC_FROST);
        }
        a->alpha(150);
        if (WI_FALL(c)) wi_snow(a, c->ms, 61u, 22, 0, 240, 20, 186, 10, 1, WNC_ICE);
        a->alpha(256);
    }
#endif
    for (i = 0; i < 12 + sel * 5; i++) {                               /* wet rock, glinting: the more SPARKLE, the more of it */
        uint32_t h = a->hash((uint32_t)i * 1237u + 11u);
        int32_t al = 40 + sel * 8 + (a->sin((int32_t)(c->ms * (30u + i % 9u)) + i * 4000) * (30 + sel * 10) >> 14);
        if (al <= 0) continue;
        a->alpha(al > 255 ? 255 : al); a->rect((int32_t)(h % 236u) + 2, 26 + (int32_t)((h >> 8) % 150u), 1, 1, MM_RGB(170, 225, 245));
    }
    for (b = 0; b < CA_NB; b++) {                                      /* a singing bowl glows, and its light climbs the water */
        int32_t x = CA_CX(b), br;
        if (w->on[b] != 1) continue;
        br = a->sin((int32_t)(c->ms * 40u) + b * 9000) >> 11;         /* -8..8 */
        a->alpha(14 + br / 2); a->disc(x, CA_BOWL - 6, 24, ca_col(w->who[b]));
        a->alpha(22 + br); a->disc(x, CA_BOWL - 2, 16, ca_col(w->who[b]));
        a->alpha(34 + br); a->disc(x, CA_BOWL + 1, 11, ca_mix(w->who[b], 2));
    }
    for (b = 0; b < CA_NB; b++)                                        /* the water: strands running down, as wide as there is water */
        for (g = 0; g < 5; g++) {
            int32_t fl = w->fl[b][g], wd = fl >= 40 ? 7 : fl >= 24 ? 5 : fl >= 12 ? 3 : fl >= 6 ? 2 : 0;
            int32_t y0 = ca_y0(g), y1 = ca_y1(g), ab = fl * 6 > 256 ? 256 : fl * 6, ld = w->ld[b][g] & 3;
            if (!wd) continue;
            a->alpha(ab * 13 >> 8); a->rect(CA_CX(b) - wd / 2 - 2, y0, wd + 4, y1 - y0, r->run ? ca_col(ld) : ice);   /* its haze */
            for (j = 0; j < wd; j++) {
                int32_t xo = j - wd / 2, ce = wd / 2 - (xo < 0 ? -xo : xo), wh = wd <= 2 ? 3 + j * 3 : ce == 0 ? 1 : 2 + ce * 2;
                int32_t sp = 70 + (int32_t)(a->hash((uint32_t)(j + b * 5)) % 5u) * 14 + g * 25, sc = wt * sp / 100, ph = (((y0 - sc) % 5) + 5) % 5, y;
                mm_col_t col = r->run ? ca_mix(ld, wh) : ice;
                for (y = y0 - ph; y < y1; y += 5) {
                    uint32_t h = a->hash((uint32_t)((y - sc + (1 << 20)) / 5) * 131u + (uint32_t)(j * 17 + b * 977 + g * 31));
                    int32_t al = 70 + (int32_t)(h & 127u), ya = y < y0 ? y0 : y, yb = y + 5 > y1 ? y1 : y + 5;
                    int32_t wav = (a->sin(y * 900 + wt * 300 + b * 7000) * 2 + 16384) >> 15;
                    if ((h >> 8) % 7u == 0) al = 250;                  /* a fleck of foam */
                    if (wd > 2 && ce == 0) al = al * 5 / 8;            /* the edges thinner */
                    a->alpha(al * ab >> 8); a->rect(CA_CX(b) + xo + wav, ya, 1, yb - ya, (h >> 8) % 7u == 0 ? white : col);
                }
            }
        }
    a->alpha(256);
    for (row = 0; row < 4; row++)                                      /* the stones, and the water going over them */
        for (k = 0; k < 4; k++) {
            int n = row * 4 + k, what = r->p[n].what, col = CA_SC[row][k];
            int32_t x = CA_CX(col), y = CA_RY[row];
            mm_col_t st = MM_RGB(98, 114, 130), lit = MM_RGB(190, 215, 230), moss = MM_RGB(80, 180, 120);
            if (!what) continue;
            if (!w->in[n]) {                                           /* back in the cliff: a hollow */
                a->alpha(120); a->arc(x, y, 6, 4, 0, 65536, MM_RGB(2, 6, 12), 1); a->alpha(70); a->arc(x, y + 1, 6, 4, 0, 32768, MM_RGB(80, 125, 150), 0); a->alpha(256);
            } else {
                if (w->hit[n]) {                                       /* water arching off it to the side it goes */
                    int32_t dir;
                    for (dir = -1; dir <= 1; dir += 2) {
                        if ((what == CAK_LEFT && dir > 0) || (what == CAK_RIGHT && dir < 0) || col + dir < 0 || col + dir >= CA_NB) continue;
                        a->alpha(w->hit[n] * 3 / 8); a->arc(x + 12 * dir, y - 2, 12, 6, 32768, 65536, r->run ? ca_mix(w->ld[col][row] & 3, 5) : ice, 0);
                    }
                    a->alpha(256);
                }
                if (what == CAK_SPLIT) {
                    a->disc(x, y, 6, st); a->disc(x - 1, y - 1, 4, MM_RGB(120, 138, 154)); a->arc(x, y, 6, 6, 32768, 65536, lit, 0); a->rect(x - 4, y + 3, 5, 2, moss); a->rect(x + 2, y + 4, 3, 1, moss);
                } else {                                               /* a ramp: a slab tipped to the side it sends to */
                    int32_t dir = what == CAK_LEFT ? -1 : 1;
                    xy[0] = x - 8 * dir; xy[1] = y - 5; xy[2] = x + 8 * dir; xy[3] = y + 5; xy[4] = x + 8 * dir; xy[5] = y + 9; xy[6] = x - 8 * dir; xy[7] = y - 1;
                    a->poly(xy, 4, st); a->line(x - 8 * dir, y - 5, x + 8 * dir, y + 5, lit);
                }
#if AC_WINTER
                if (WI_ON(c)) {                                        /* (snow on a stone, till the water comes over it) */
                    a->alpha(256 - w->hit[n]);
                    if (what == CAK_SPLIT) { a->rect(x - 3, y - 7, 7, 2, WNC_SNOW); a->rect(x - 5, y - 5, 4, 1, WNC_SNOW); a->rect(x + 2, y - 5, 4, 1, WNC_SNOW); }
                    else for (j = 0; j < 2; j++) a->line(x - 7, y - 6 - j + (what == CAK_LEFT ? 9 : 0), x + 7, y - 6 - j + (what == CAK_LEFT ? 0 : 9), WNC_SNOW);
                    a->alpha(256);
                }
#endif
                if (w->hit[n]) {                                       /* foam on its head, spray off it */
                    a->alpha(w->hit[n] * 3 / 4); a->arc(x, y - 4, 5, 3, 32768, 65536, white, 1);
                    for (j = 0; j < 4; j++) { uint32_t h = a->hash((uint32_t)(n * 31 + j * 7) + (uint32_t)(wt / 4)); a->rect(x - 9 + (int32_t)(h % 19u), y - 6 - (int32_t)((h >> 5) % 7u), 1, 1, white); }
                    a->alpha(256);
                }
            }
            if (c->edit && (r->hand >> n & 1)) a->box(x - 10, y - 10, 21, 21, text);
        }
    for (i = 0; i < CA_NP; i++) {                                      /* the drops themselves */
        const ca_drop_t *d = &w->d[i];
        int32_t x, y, len;
        if (!d->on) continue;
        x = d->x >> 5; y = d->y >> 5; len = 2 + (d->vy > 0 ? d->vy / 90 : 0);
        a->alpha(r->run ? 100 : 170); a->rect(x, y - len, 1, len, r->run ? ca_mix(d->s, 3) : ice);
        a->alpha(256); a->rect(x, y, 1, 2, r->run ? ca_mix(d->s, 7) : white);
        if (sel && (uint32_t)(i * 7 + wt / 6) % (uint32_t)(42 - sel * 4) == 0) { a->alpha(210); a->rect(x - 1, y, 3, 1, white); a->rect(x, y - 1, 1, 3, white); a->alpha(256); }
    }
    a->rect(0, 13, 240, 6, MM_RGB(7, 16, 26));                         /* the lip of the cliff, and the four springs welling over it */
    for (i = 0; i < 24; i++) a->rect(i * 10, 19, 10, (int32_t)(a->hash((uint32_t)i + 77u) % 3u), MM_RGB(7, 16, 26));
#if AC_WINTER
    if (WI_ON(c)) { a->rect(0, 13, 240, 2, WNC_SNOW); wi_drift(a, 0, 240, 15, 1, 6u, WNC_SNOW); wi_icicles(a, 0, 240, 19, 8u, 9, WNC_FROST); }
#endif
    for (s = 0; s < 4; s++) {
        int32_t x = CA_CX(CA_SPR[s]), wd = 2 + c->k[s] / 22;
        a->alpha(90); a->rect(x - 7, 15, 15, 2, MM_RGB(60, 100, 125)); a->alpha(256);
        if (c->k[s] >= 4) { a->alpha(70); a->disc(x, CA_TOP - 1, wd + 3, ca_col(s)); a->alpha(230); a->rect(x - wd / 2 - 1, 17, wd + 2, 5, r->run ? ca_mix(s, 6) : ice); a->alpha(256); }
    }
    a->rect(0, 188, 240, 12, MM_RGB(6, 20, 36));                       /* the pool at the foot */
#if AC_WINTER
    if (WI_ON(c)) for (i = 0; i < 6; i++) { int32_t x = 4 + i * 41 + (i * 13) % 9; a->alpha(200); a->rect(x, 197, 22, 2, WNC_SHADE); a->rect(x + 2, 196, 18, 1, WNC_SNOW); }   /* (ice adrift on it) */
#endif
    for (i = 0; i < 3; i++) {
        int32_t x;
        a->alpha(46 - i * 8);
        for (x = -((wt / (5 + i * 2) + i * 9) % 30); x < 240; x += 30) a->rect(x, 190 + i * 4, 13 - i * 2, 1, MM_RGB(100, 160, 200));
    }
    a->alpha(256);
    for (b = 0; b < CA_NB; b++) {                                      /* the bowls */
        int32_t x = CA_CX(b), lv = ca_total(w, b) / 260;
        int sing = w->on[b] == 1;
        mm_col_t bc = sing ? ca_mix(w->who[b], 2) : w->on[b] ? MM_RGB(120, 130, 140) : MM_RGB(84, 108, 126);
        if (lv > 7) lv = 7;
        if (sing) {                                                    /* its light on the pool, and rings going out */
            a->alpha(50); a->rect(x - 7, 189, 15, 11, ca_col(w->who[b]));
            for (j = 0; j < 2; j++) { int32_t rr = (wt / 4 + j * 11 + b * 5) % 22; a->alpha(120 - rr * 5); a->arc(x, 193, 6 + rr, 2 + rr / 5, 0, 65536, ca_mix(w->who[b], 4), 0); }
        }
        a->alpha(200);
        for (k = 8 - lv; k < 8 && lv > 0; k++) a->rect(x - HW[k], CA_BOWL + k, HW[k] * 2 + 1, 1, r->run ? ca_mix(ca_lead(w, b), 3) : ice);
        a->alpha(256);
        a->arc(x, CA_BOWL, 10, 9, 0, 32768, bc, 1);
        a->alpha(150); a->arc(x, CA_BOWL, 10, 2, 32768, 65536, sing ? white : MM_RGB(150, 178, 196), 0); a->alpha(256);
        if (w->rip[b]) {
            a->alpha(w->rip[b]); a->arc(x, CA_BOWL + 7 - lv, 2 + (255 - w->rip[b]) / 36, 1, 0, 65536, white, 0);
            if (w->rip[b] > 90) for (j = 0; j < 3; j++) { uint32_t h = a->hash((uint32_t)(b * 13 + j * 5) + (uint32_t)(wt / 3)); a->rect(x - 8 + (int32_t)(h % 17u), CA_BOWL - 2 - (int32_t)((h >> 5) % 8u), 1, 1, white); }
            a->alpha(256);
        }
        if (sing) for (j = 0; j < 3; j++) {                            /* motes of its light rising */
            int32_t up = (wt / 2 + j * 23 + b * 7) % 64;
            a->alpha(200 - up * 3); a->rect(x + (a->sin(up * 1500 + j * 20000) >> 12), CA_BOWL - 6 - up, 1, 1, ca_mix(w->who[b], 5));
        }
        a->alpha(256);
        if (w->lid[b]) { xy[0] = x - 11; xy[1] = CA_BOWL - 1; xy[2] = x; xy[3] = CA_BOWL - 6; xy[4] = x + 11; xy[5] = CA_BOWL - 1; xy[6] = x; xy[7] = CA_BOWL + 2; a->poly(xy, 4, MM_RGB(80, 180, 120)); }
    }
    for (i = 0; i < 10; i++) {                                         /* mist drifting over the pool */
        uint32_t h = a->hash((uint32_t)i * 311u + 5u);
        int32_t x = (int32_t)((h % 280u + (uint32_t)(c->ms / (60u + (uint32_t)(i % 3) * 25u))) % 280u) - 20;
        a->alpha(12 + (i % 3) * 5); a->disc(x, 185 + (i % 3) * 3 + (a->sin((int32_t)(c->ms * 9u) + i * 7000) >> 13), 7 + i % 4, MM_RGB(160, 205, 230));
    }
    for (i = 0; i < 8; i++) {                                          /* SPARKLE: a star where a bell rang */
        const ca_glint_t *q = &w->g[i];
        int32_t n = q->t > 150 ? 3 : q->t > 70 ? 2 : 1;
        if (!q->t) continue;
        a->alpha(q->t); a->rect(q->x - n, q->y, n * 2 + 1, 1, white); a->rect(q->x, q->y - n, 1, n * 2 + 1, white);
        a->alpha(q->t / 3); a->disc(q->x, q->y, n + 2, ca_mix(q->s & 3, 3));
    }
    a->alpha(256);
    if (!r->run) a->fit(120, 26, 200, "FROZEN", ice, 1);
}
static void ca_small(void *wv, mi_ctx_t *c, const mi_api_t *a)   /* as it stands in the room: four threads of water and a row of bowls */
{
    const ca_t *w = (const ca_t *)wv;
    int s, b;
    for (s = 0; s < 4; s++) if (c->k[s] >= 4) { a->alpha(170); a->rect(c->x - 18 + s * 12, c->y - 46, 1, 38, ca_col(s)); a->alpha(256); }
#if AC_WINTER
    if (WI_ON(c)) { a->rect(c->x - 24, c->y - 48, 49, 2, WNC_SNOW); wi_icicles(a, c->x - 24, c->x + 25, c->y - 46, 4u, 7, WNC_FROST); }
#endif
    for (b = 0; b < CA_NB; b++) a->rect(c->x - 26 + b * 6, c->y - 8, 4, 3, w->on[b] == 1 ? ca_col(w->who[b]) : c->col[MMC_RIM]);
}

/* ---- its lesson: the cascade itself, played by the lesson. A step's first frame sets its whole scene (the firmware
 * also asks for that alone, with c->t 0, for the steps before a topic out of the middle), so every topic starts the
 * same; the water already falling is left to fall. Nine steps at most: the room's head counts them in one figure */
#define CA_AT(ms_) (c->t >= (ms_) && c->t - c->dt < (ms_))
static void ca_lscene(ca_t *w, mi_ctx_t *c, const mi_api_t *a, int k1, int k2, int k3, int k4)
{
    mi_inst_t *r = c->r;
    int s;
    a->open(0, 0, 0);
    for (s = 0; s < MI_NPART; s++) { r->p[s].what = CAK_SPLIT; r->p[s].size = 3; r->p[s].note = 1; r->p[s].qual = 0; w->in[s] = 0; }   /* (version 2: RING STILL; note 1 marks the lesson's scene, ca_sum) */
    a->changed();
    for (s = 0; s < CA_NB; s++) w->lid[s] = 0;
    r->k[0] = (uint8_t)k1; r->k[1] = (uint8_t)k2; r->k[2] = (uint8_t)k3; r->k[3] = (uint8_t)k4;
    r->sel = 0; r->preset = 0; r->seq = 0; r->run = 1; r->sq[0] = 0; r->sq[1] = 0; r->sq[2] = 4; r->sq[3] = 0;
}
static void ca_press(void *wv, mi_ctx_t *c, const mi_api_t *a, int i) { ca_key(wv, c, a, i, 200); ca_key(wv, c, a, i, 0); }
static void ca_lesson(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    ca_t *w = (ca_t *)wv;
    mi_inst_t *r = c->r;
    int first = c->t - c->dt <= 0, s;
    if (!w->les) {                               /* the player's stones and leaves kept; the bowls hushed, the cliff dry */
        for (s = 0; s < MI_NPART; s++) w->les_in[s] = w->in[s];
        for (s = 0; s < CA_NB; s++) w->les_lid[s] = w->lid[s];
        w->les_sum = ca_sum(r, a); w->les = 1;
        ca_hush(w, c, a, "a lesson");
        for (s = 0; s < CA_NP; s++) w->d[s].on = 0;
        for (s = 0; s < CA_NB; s++) { w->f[s][0] = w->f[s][1] = w->f[s][2] = w->f[s][3] = 0; }
        DR_T("DR %6u lesson\n", (unsigned)c->ms);
    }
    w->les_ms = c->ms;
    if (first) DR_T("DR %6u lesson step %d\n", (unsigned)c->ms, (int)c->step + 1);
    switch (c->step) {
    case 0:                                      /* the CHOIR stream, falling into its bowl */
        if (first) {
            for (s = 0; s < 4; s++) { r->lfo[s] = 0; r->env[s] = 4; }
            r->arp = 0; r->oct = 0;
            ca_lscene(w, c, a, 4, 0, 0, 0);
        }
        a->icon(MII_K1);
        if (CA_AT(2500)) a->label(CA_VOICE[0]);
        break;
    case 1:                                      /* STRINGS and DEEP join; GLASS, one click, sings softly, and split by its
                                                    stone it is too few drops for a bowl: they drip */
        if (first) ca_lscene(w, c, a, 4, 0, 0, 0);
        a->icon(c->t < 2400 ? MII_K3 : c->t < 4200 ? MII_K4 : c->t < 7200 ? MII_K2 : MII_LOW);
        if (CA_AT(600)) { r->k[2] = 4; a->label(CA_VOICE[2]); }
        if (CA_AT(2600)) { r->k[3] = 3; a->label(CA_VOICE[3]); }
        if (CA_AT(4400)) { r->k[1] = 1; a->label(CA_VOICE[1]); }
        if (CA_AT(7400)) ca_press(wv, c, a, 1);
        break;
    case 2:                                      /* a stone into the CHOIR's water, then one further down */
        if (first) ca_lscene(w, c, a, 4, 0, 0, 0);
        a->icon(MII_LOW);
        if (CA_AT(1500)) ca_press(wv, c, a, 0);
        if (CA_AT(5000)) ca_press(wv, c, a, 5);
        break;
    case 3:                                      /* EDIT: the first stone a LEFT RAMP, then a RIGHT RAMP */
        if (first) { ca_lscene(w, c, a, 4, 0, 0, 0); w->in[0] = 1; }
        /* (EDIT stands the water still: each ramp then gets four seconds of running water) */
        a->icon(c->t < 1200 || (c->t >= 6600 && c->t < 7000) ? MII_BTN + MMB_EDIT : c->t < 2400 || (c->t >= 6600 && c->t < 7800) ? MII_K1 : MII_NONE);
        if (CA_AT(700) || CA_AT(6600)) { a->open(1, 0, 0); r->hand = 1u; }
        if (CA_AT(1500)) { r->p[0].what = CAK_LEFT; a->label(CA_KINDS[CAK_LEFT]); DR_T("DR %6u stone  1 is a LEFT RAMP (the lesson)\n", (unsigned)c->ms); }
        if (CA_AT(7400)) { r->p[0].what = CAK_RIGHT; a->label(CA_KINDS[CAK_RIGHT]); DR_T("DR %6u stone  1 is a RIGHT RAMP (the lesson)\n", (unsigned)c->ms); }
        if (CA_AT(2300) || CA_AT(8200)) { a->open(0, 0, 0); r->run = 1; }   /* (open(1) stopped PLAY; shut, it runs again as EDIT's button has it) */
        break;
    case 4:                                      /* a leaf over a bowl and off again; SHAKE; every stone out */
        if (first) { ca_lscene(w, c, a, 4, 0, 4, 0); w->in[0] = 1; }
        a->icon(MII_TOP);
        if (CA_AT(1500)) { ca_top(wv, c, a, 0); a->label("LEAF"); }
        if (CA_AT(4000)) ca_top(wv, c, a, 0);
        if (CA_AT(5000)) { ca_top(wv, c, a, 10); a->label("SHAKE"); }
        if (CA_AT(8000)) ca_top(wv, c, a, 9);
        break;
    case 5:                                      /* SPARKLE: a little, then all of it */
        if (first) { ca_lscene(w, c, a, 5, 0, 4, 0); w->in[2] = 1; }
        a->icon(MII_SELECT);
        if (CA_AT(1500)) r->sel = 3;
        if (CA_AT(4500)) r->sel = 8;
        break;
    case 6:                                      /* PRESETS: the same water in other notes */
        if (first) { ca_lscene(w, c, a, 4, 0, 4, 0); w->in[0] = 1; w->in[2] = 1; }
        a->icon(MII_PRESETS);
        if (CA_AT(2000)) { r->preset = 1; a->label(CA_BOWLS[1]); }
        if (CA_AT(4500)) { r->preset = 2; a->label(CA_BOWLS[2]); }
        if (CA_AT(7000)) { r->preset = 0; a->label(CA_BOWLS[0]); }
        break;
    case 7:                                      /* FREEZE and thaw */
        if (first) { ca_lscene(w, c, a, 4, 0, 4, 3); w->in[0] = 1; }
        a->icon(MII_BTN + MMB_PLAY);
        if (CA_AT(2000)) { r->run = 0; ca_play(wv, c, a, 0); }
        if (CA_AT(5500)) { r->run = 1; ca_play(wv, c, a, 1); }
        break;
    default:                                     /* SEQ: THE TURNING STONE, then WIND to the right */
        if (first) ca_lscene(w, c, a, 4, 0, 0, 0);
        a->icon(MII_BTN + MMB_SEQ);
        if (CA_AT(800)) { r->seq = 1; a->label("THE TURNING STONE"); }
        if (CA_AT(5500)) { r->sq[2] = 8; a->label("WIND"); }
        break;
    }
}
#undef CA_AT
/* the captions: English, Deutsch, Dansk, Français, Español, Türkçe, Nederlands (ac_text.h L_EN..L_NL). As the firmware's
 * own packs do (firmware/lang/<tag>.po), "KNOB 1" and the names on the screen (CHOIR, GLASS, STRINGS, DEEP, SPLITTER,
 * LEFT RAMP, RIGHT RAMP, EDIT, ALGORITHM, SHAKE, SELECT, SPARKLE, PRESETS, OPEN, FIFTHS, CLOSE, PLAY, FREEZE, SEQ,
 * WHICH, EVERY, WIND) stay as the FM-1 and the screen say them */
static const mi_step_t CA_STEPS[9] = {
    {8500, {"THE CASCADE: FOUR STREAMS FALL DOWN A CLIFF INTO NINE BOWLS, EACH BOWL A NOTE. A BOWL SINGS WHILE WATER FALLS INTO IT. KNOB 1 IS THE CHOIR STREAM.",
     "THE CASCADE: VIER BÄCHE FALLEN EINE KLIPPE HINAB IN NEUN SCHALEN, JEDE SCHALE EIN TON. EINE SCHALE SINGT, SOLANGE WASSER HINEINFÄLLT. KNOB 1 IST DER BACH CHOIR.",
     "THE CASCADE: FIRE STRØMME FALDER NED AD EN KLIPPE I NI SKÅLE, HVER SKÅL EN TONE. EN SKÅL SYNGER, MENS DER FALDER VAND I DEN. KNOB 1 ER STRØMMEN CHOIR.",
     "THE CASCADE : QUATRE RUISSEAUX TOMBENT D'UNE FALAISE DANS NEUF BOLS, CHAQUE BOL UNE NOTE. UN BOL CHANTE TANT QUE L'EAU Y TOMBE. KNOB 1 EST LE RUISSEAU CHOIR.",
     "THE CASCADE: CUATRO CHORROS CAEN POR UN ACANTILADO EN NUEVE CUENCOS, CADA CUENCO UNA NOTA. UN CUENCO CANTA MIENTRAS CAE AGUA EN ÉL. KNOB 1 ES EL CHORRO CHOIR.",
     "THE CASCADE: DÖRT DERE BİR UÇURUMDAN DOKUZ KASEYE DÖKÜLÜR, HER KASE BİR NOTA. İÇİNE SU DÜŞTÜKÇE KASE ŞARKI SÖYLER. KNOB 1, CHOIR DERESİDİR.",
     "THE CASCADE: VIER STROMEN VALLEN VAN EEN KLIF IN NEGEN KOMMEN, ELKE KOM EEN NOOT. EEN KOM ZINGT ZOLANG ER WATER IN VALT. KNOB 1 IS DE STROOM CHOIR."}, 0},
    {11000, {"KNOB 1 TO 4: HOW MUCH WATER IN EACH STREAM, AND EACH STREAM IS A VOICE: CHOIR, GLASS, STRINGS, DEEP. A THIN STREAM SINGS SOFTLY; SPLIT BY A STONE, ITS DROPS ARE TOO FEW AND ITS BOWLS DRIP.",
     "KNOB 1 BIS 4: WIE VIEL WASSER IN JEDEM BACH, UND JEDER BACH IST EINE STIMME: CHOIR, GLASS, STRINGS, DEEP. EIN DÜNNER BACH SINGT LEISE; VON EINEM STEIN GETEILT, SIND ES ZU WENIGE TROPFEN, UND SEINE SCHALEN TROPFEN NUR.",
     "KNOB 1 TIL 4: HVOR MEGET VAND DER ER I HVER STRØM, OG HVER STRØM ER EN STEMME: CHOIR, GLASS, STRINGS, DEEP. EN TYND STRØM SYNGER SAGTE; DELT AF EN STEN ER DER FOR FÅ DRÅBER, OG DENS SKÅLE DRYPPER BARE.",
     "KNOB 1 À 4 : LA QUANTITÉ D'EAU DE CHAQUE RUISSEAU, ET CHAQUE RUISSEAU EST UNE VOIX : CHOIR, GLASS, STRINGS, DEEP. UN RUISSEAU MINCE CHANTE DOUCEMENT ; PARTAGÉ PAR UNE PIERRE, IL A TROP PEU DE GOUTTES ET SES BOLS NE FONT QUE GOUTTER.",
     "KNOB 1 A 4: CUÁNTA AGUA LLEVA CADA CHORRO, Y CADA CHORRO ES UNA VOZ: CHOIR, GLASS, STRINGS, DEEP. UN CHORRO FINO CANTA SUAVE; PARTIDO POR UNA PIEDRA, SUS GOTAS SON POCAS Y SUS CUENCOS SOLO GOTEAN.",
     "KNOB 1-4: HER DEREDE NE KADAR SU OLDUĞU, VE HER DERE BİR SESTİR: CHOIR, GLASS, STRINGS, DEEP. İNCE BİR DERE YUMUŞAKÇA SÖYLER; BİR TAŞLA BÖLÜNÜNCE DAMLALARI AZ KALIR VE KASELERİ YALNIZCA DAMLAR.",
     "KNOB 1 TOT 4: HOEVEEL WATER ER IN ELKE STROOM ZIT, EN ELKE STROOM IS EEN STEM: CHOIR, GLASS, STRINGS, DEEP. EEN DUNNE STROOM ZINGT ZACHT; GEDEELD DOOR EEN STEEN ZIJN ER TE WEINIG DRUPPELS EN DRUPPEN ZIJN KOMMEN ALLEEN."}, 0},
    {8500, {"A KEY OF THE BOTTOM ROW PUSHES ITS STONE INTO THE WATER, AND THE SAME KEY TAKES IT OUT. A SPLITTER SENDS EACH DROP LEFT OR RIGHT: NOW TWO BOWLS SING, HALF THE WATER EACH.",
     "EINE TASTE DER UNTEREN REIHE SCHIEBT IHREN STEIN INS WASSER, DIESELBE TASTE NIMMT IHN WIEDER HERAUS. EIN SPLITTER SCHICKT JEDEN TROPFEN NACH LINKS ODER RECHTS: JETZT SINGEN ZWEI SCHALEN.",
     "EN TANGENT I NEDERSTE RÆKKE SKUBBER SIN STEN UD I VANDET, OG SAMME TANGENT TAGER DEN UD IGEN. EN SPLITTER SENDER HVER DRÅBE TIL VENSTRE ELLER HØJRE: NU SYNGER TO SKÅLE.",
     "UNE TOUCHE DU BAS POUSSE SA PIERRE DANS L'EAU, ET LA MÊME TOUCHE LA RETIRE. UN SPLITTER ENVOIE CHAQUE GOUTTE À GAUCHE OU À DROITE : DEUX BOLS CHANTENT, CHACUN LA MOITIÉ DE L'EAU.",
     "UNA TECLA DE ABAJO EMPUJA SU PIEDRA AL AGUA, Y LA MISMA TECLA LA SACA. UN SPLITTER MANDA CADA GOTA A LA IZQUIERDA O A LA DERECHA: AHORA CANTAN DOS CUENCOS, CADA UNO CON MEDIA AGUA.",
     "ALT SIRADAKİ BİR TUŞ TAŞINI SUYUN İÇİNE İTER, AYNI TUŞ ONU GERİ ÇEKER. BİR SPLITTER HER DAMLAYI SOLA YA DA SAĞA YOLLAR: ŞİMDİ İKİ KASE ŞARKI SÖYLER, SUYUN YARISI HER BİRİNE.",
     "EEN TOETS VAN DE ONDERSTE RIJ DUWT ZIJN STEEN IN HET WATER, EN DEZELFDE TOETS HAALT HEM ERUIT. EEN SPLITTER STUURT ELKE DRUPPEL NAAR LINKS OF RECHTS: NU ZINGEN TWEE KOMMEN, ELK DE HELFT."}, 0},
    {12000, {"A STONE IS A SPLITTER, A LEFT RAMP OR A RIGHT RAMP. EDIT, ITS KEY HELD, KNOB 1: WHICH IT IS. A RAMP SENDS ALL ITS WATER ONE WAY. ALGORITHM HAS READY-MADE STONES.",
     "EIN STEIN IST EIN SPLITTER, EINE LEFT RAMP ODER EINE RIGHT RAMP. EDIT, SEINE TASTE GEHALTEN, KNOB 1: WELCHES. EINE RAMPE SCHICKT ALL IHR WASSER IN EINE RICHTUNG. ALGORITHM HAT FERTIGE STEINE.",
     "EN STEN ER EN SPLITTER, EN LEFT RAMP ELLER EN RIGHT RAMP. EDIT, MED DENS TANGENT HOLDT, KNOB 1: HVILKEN. EN RAMPE SENDER AL SIT VAND ÉN VEJ. ALGORITHM HAR FÆRDIGE STENE.",
     "UNE PIERRE EST UN SPLITTER, UNE LEFT RAMP OU UNE RIGHT RAMP. EDIT, SA TOUCHE TENUE, KNOB 1 : LAQUELLE. UNE RAMPE ENVOIE TOUTE SON EAU D'UN SEUL CÔTÉ. ALGORITHM A DES PIERRES TOUTES PRÊTES.",
     "UNA PIEDRA ES UN SPLITTER, UNA LEFT RAMP O UNA RIGHT RAMP. EDIT, CON SU TECLA PULSADA, KNOB 1: CUÁL ES. UNA RAMPA MANDA TODA SU AGUA A UN LADO. ALGORITHM TIENE PIEDRAS YA HECHAS.",
     "BİR TAŞ BİR SPLITTER, BİR LEFT RAMP YA DA BİR RIGHT RAMP OLUR. EDIT, TUŞU BASILIYKEN, KNOB 1: HANGİSİ OLDUĞU. BİR RAMPA BÜTÜN SUYUNU TEK YÖNE YOLLAR. ALGORITHM'DE HAZIR TAŞLAR VAR.",
     "EEN STEEN IS EEN SPLITTER, EEN LEFT RAMP OF EEN RIGHT RAMP. EDIT, ZIJN TOETS VASTGEHOUDEN, KNOB 1: WELKE. EEN HELLING STUURT AL ZIJN WATER ÉÉN KANT OP. ALGORITHM HEEFT KANT-EN-KLARE STENEN."}, 0},
    {9500, {"THE TOP ROW: KEYS 1 TO 9 LAY A LEAF OVER THAT BOWL, AND ITS WATER RUNS OFF TO A NEIGHBOUR. KEY 11 IS SHAKE: THE CLIFF MOVES ITS STONES AS IT LIKES. KEY 10 TAKES EVERY STONE OUT.",
     "DIE OBERE REIHE: TASTE 1 BIS 9 LEGEN EIN BLATT ÜBER DIESE SCHALE, UND IHR WASSER LÄUFT ZUR NACHBARIN. TASTE 11 IST SHAKE: DIE KLIPPE VERSETZT IHRE STEINE NACH LUST. TASTE 10 NIMMT ALLE STEINE HERAUS.",
     "ØVERSTE RÆKKE: TANGENT 1 TIL 9 LÆGGER ET BLAD OVER DEN SKÅL, OG DENS VAND LØBER OVER TIL NABOEN. TANGENT 11 ER SHAKE: KLIPPEN FLYTTER SINE STENE, SOM DEN VIL. TANGENT 10 TAGER ALLE STENE UD.",
     "LA RANGÉE DU HAUT : LES TOUCHES 1 À 9 POSENT UNE FEUILLE SUR CE BOL, ET SON EAU COULE CHEZ LE VOISIN. LA 11 EST SHAKE : LA FALAISE BOUGE SES PIERRES À SA GUISE. LA 10 RETIRE TOUTES LES PIERRES.",
     "LA FILA DE ARRIBA: LAS TECLAS 1 A 9 PONEN UNA HOJA SOBRE ESE CUENCO, Y SU AGUA RESBALA AL VECINO. LA 11 ES SHAKE: EL ACANTILADO MUEVE SUS PIEDRAS A SU ANTOJO. LA 10 SACA TODAS LAS PIEDRAS.",
     "ÜST SIRA: 1-9 ARASI TUŞLAR O KASENİN ÜSTÜNE BİR YAPRAK KOYAR, SUYU KOMŞUSUNA AKAR. 11. TUŞ SHAKE'TİR: UÇURUM TAŞLARINI DİLEDİĞİ GİBİ OYNATIR. 10. TUŞ BÜTÜN TAŞLARI ÇIKARIR.",
     "DE BOVENSTE RIJ: TOETS 1 TOT 9 LEGGEN EEN BLAD OVER DIE KOM, EN ZIJN WATER LOOPT NAAR DE BUURKOM. TOETS 11 IS SHAKE: DE KLIF VERZET ZIJN STENEN NAAR WENS. TOETS 10 HAALT ALLE STENEN ERUIT."}, 0},
    {8000, {"SELECT IS SPARKLE: A DROP THAT FALLS INTO A SINGING BOWL MAY RING A SMALL BELL, HIGH ABOVE THE BOWL'S NOTE. IT IS THE WATER THAT RINGS: MORE WATER, MORE BELLS.",
     "SELECT IST SPARKLE: EIN TROPFEN, DER IN EINE SINGENDE SCHALE FÄLLT, KANN EIN KLEINES GLÖCKCHEN LÄUTEN, HOCH ÜBER DEM TON DER SCHALE. MEHR WASSER, MEHR GLÖCKCHEN.",
     "SELECT ER SPARKLE: EN DRÅBE, DER FALDER I EN SYNGENDE SKÅL, KAN RINGE MED EN LILLE KLOKKE, HØJT OVER SKÅLENS TONE. DET ER VANDET, DER RINGER: MERE VAND, FLERE KLOKKER.",
     "SELECT EST SPARKLE : UNE GOUTTE QUI TOMBE DANS UN BOL QUI CHANTE PEUT FAIRE SONNER UNE PETITE CLOCHE, BIEN AU-DESSUS DE SA NOTE. C'EST L'EAU QUI SONNE : PLUS D'EAU, PLUS DE CLOCHES.",
     "SELECT ES SPARKLE: UNA GOTA QUE CAE EN UN CUENCO QUE CANTA PUEDE TOCAR UNA CAMPANITA, MUY POR ENCIMA DE SU NOTA. ES EL AGUA LA QUE SUENA: MÁS AGUA, MÁS CAMPANITAS.",
     "SELECT, SPARKLE'DIR: ŞARKI SÖYLEYEN BİR KASEYE DÜŞEN DAMLA, KASENİN NOTASININ ÇOK ÜSTÜNDE KÜÇÜK BİR ÇAN ÇALABİLİR. ÇALAN SUDUR: DAHA ÇOK SU, DAHA ÇOK ÇAN.",
     "SELECT IS SPARKLE: EEN DRUPPEL DIE IN EEN ZINGENDE KOM VALT, KAN EEN KLEIN BELLETJE LATEN KLINKEN, HOOG BOVEN DE NOOT VAN DE KOM. MEER WATER, MEER BELLETJES."}, 0},
    {9000, {"PRESETS: THE BOWLS' NOTES. OPEN, FIFTHS, CLOSE. THE SAME WATER IN THE SAME BOWLS, ANOTHER CHORD.",
     "PRESETS: DIE TÖNE DER SCHALEN. OPEN, FIFTHS, CLOSE. DASSELBE WASSER IN DENSELBEN SCHALEN, EIN ANDERER AKKORD.",
     "PRESETS: SKÅLENES TONER. OPEN, FIFTHS, CLOSE. DET SAMME VAND I DE SAMME SKÅLE, EN ANDEN AKKORD.",
     "PRESETS : LES NOTES DES BOLS. OPEN, FIFTHS, CLOSE. LA MÊME EAU DANS LES MÊMES BOLS, UN AUTRE ACCORD.",
     "PRESETS: LAS NOTAS DE LOS CUENCOS. OPEN, FIFTHS, CLOSE. LA MISMA AGUA EN LOS MISMOS CUENCOS, OTRO ACORDE.",
     "PRESETS: KASELERİN NOTALARI. OPEN, FIFTHS, CLOSE. AYNI KASELERDE AYNI SU, BAŞKA BİR AKOR.",
     "PRESETS: DE NOTEN VAN DE KOMMEN. OPEN, FIFTHS, CLOSE. HETZELFDE WATER IN DEZELFDE KOMMEN, EEN ANDER AKKOORD."}, 0},
    {7500, {"PLAY: FREEZE. EVERY DROP HANGS WHERE IT IS, AND THE CHORD STAYS. PLAY AGAIN AND THE WATER FALLS ON.",
     "PLAY: FREEZE. JEDER TROPFEN BLEIBT HÄNGEN, WO ER IST, UND DER AKKORD BLEIBT. NOCH EINMAL PLAY, UND DAS WASSER FÄLLT WEITER.",
     "PLAY: FREEZE. HVER DRÅBE HÆNGER, HVOR DEN ER, OG AKKORDEN BLIVER. PLAY IGEN, OG VANDET FALDER VIDERE.",
     "PLAY : FREEZE. CHAQUE GOUTTE RESTE SUSPENDUE OÙ ELLE EST, ET L'ACCORD RESTE. ENCORE PLAY, ET L'EAU RETOMBE.",
     "PLAY: FREEZE. CADA GOTA SE QUEDA COLGADA DONDE ESTÁ, Y EL ACORDE SIGUE. OTRA VEZ PLAY, Y EL AGUA VUELVE A CAER.",
     "PLAY: FREEZE. HER DAMLA OLDUĞU YERDE ASILI KALIR VE AKOR SÜRER. YENİDEN PLAY, SU DÜŞMEYE DEVAM EDER.",
     "PLAY: FREEZE. ELKE DRUPPEL BLIJFT HANGEN WAAR HIJ IS, EN HET AKKOORD BLIJFT. NOG EENS PLAY, EN HET WATER VALT VERDER."}, 0},
    {9500, {"SEQ: THE TURNING STONE, ONE STONE GOING IN AND OUT BY ITSELF. SEQ HELD: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (WHERE A SPLITTER'S DROPS LEAN). NOW YOU!",
     "SEQ: THE TURNING STONE, EIN STEIN, DER VON SELBST HINEIN- UND HERAUSGEHT. SEQ GEHALTEN: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (WOHIN DIE TROPFEN EINES SPLITTERS NEIGEN). JETZT DU!",
     "SEQ: THE TURNING STONE, ÉN STEN, DER SELV GÅR UD OG IND. SEQ HOLDT: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (HVOR EN SPLITTERS DRÅBER HÆLDER HEN). NU ER DET DIG!",
     "SEQ : THE TURNING STONE, UNE PIERRE QUI ENTRE ET SORT TOUTE SEULE. SEQ TENU : KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (OÙ PENCHENT LES GOUTTES D'UN SPLITTER). À TOI !",
     "SEQ: THE TURNING STONE, UNA PIEDRA QUE ENTRA Y SALE SOLA. SEQ PULSADO: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (HACIA DÓNDE SE INCLINAN LAS GOTAS DE UN SPLITTER). ¡TE TOCA!",
     "SEQ: THE TURNING STONE, KENDİ KENDİNE GİRİP ÇIKAN BİR TAŞ. SEQ BASILIYKEN: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (SPLITTER'IN DAMLALARININ EĞİLDİĞİ YÖN). ŞİMDİ SEN!",
     "SEQ: THE TURNING STONE, ÉÉN STEEN DIE VANZELF ERIN EN ERUIT GAAT. SEQ VASTGEHOUDEN: KNOB 1 WHICH, KNOB 2 EVERY, KNOB 3 WIND (WAAR DE DRUPPELS VAN EEN SPLITTER HEEN NEIGEN). NU JIJ!"}, 0},
};
/* HOME held: the lesson in topics (their names in English, as every instrument's are: ac_rtutor.h) */
static const mi_topic_t CA_TOPICS[7] = {{"STREAMS AND BOWLS", 0, 2}, {"STONES AND RAMPS", 2, 2}, {"THE TOP ROW", 4, 1}, {"SPARKLE", 5, 1},
                                        {"THE BOWLS' NOTES", 6, 1}, {"FREEZE", 7, 1}, {"SEQ: TURNING STONE", 8, 1}};

MI_INSTRUMENT(cascade) = {
#if AC_WINTER
    MI_MAGIC, 4u, sizeof(ca_t), 24, 103, 0, 0,   /* (the winter skin's file: main's version and 100, docs/WINTER.md) */
#else
    MI_MAGIC, 4u, sizeof(ca_t), 24, 3, 0, 0,     /* MI_API 4 (EDIT's words); its number (24 is THE CASCADE), its version (2: THROW, NOTE, RING;
                                                    3: softer drips, shorter sustains and releases, Ben 2026-12-14) */
#endif
    "THE CASCADE", "CASCAD", "CA",
    {"CHOIR", "GLASS", "STRINGS", "DEEP"}, {8, 8, 8, 8}, {4, 0, 0, 0}, {0, 0, 0, 0},
    "SPARKLE", 8, 3, CAK_N, 3,
    "SEQ: TURNING STONE", {"WHICH", "EVERY", "WIND", "-"}, {15, 3, 8, 1}, {0, 1, 4, 0},
    CA_KINDS, CA_SND, CA_BOWLS, CA_ALGOS, 3, 9, 7, 0, CA_STEPS, CA_TOPICS,
    ca_init, ca_step, ca_draw, ca_small, ca_key, ca_top, ca_layout, ca_play, ca_voice, ca_lesson,
    CA_EDN, CA_THROW, CA_RING,
};
