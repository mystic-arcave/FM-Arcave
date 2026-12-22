/* SPDX-License-Identifier: GPL-3.0-only */
/* THE DRUM MILL: an instrument for FM-ARCAVE's music room that is LOADED into a place of the room, not built into the
 * firmware (firmware/src/arcave/mi.h; docs/MACHINES.md). Number 23, version 1, for MI_API 4 (EDIT in its own words).
 * Its world, its picture, its keys and its voices are the prototype Ben approved on 2026-12-02
 * (docs/music-room-proposals/rhythm/proto/mill.c), unchanged in what a player sees and hears.
 *
 * Ben, 2026-12-02: "something that is even more of a rhythm machine instrument. With the expected core drum sounds
 * each having their own track able to have their own rhythm and be tweaked. The edit button should let you choose
 * what sound and what rhythm is attached to which drum track. It could be that each core sound is a spinning disc
 * and they alternate so there's interesting patterns of drum sounds turning on and off and swapping."
 *
 * A drum machine. Each key of the bottom row is a drum track: a drum (its sound) and over it a disc with pegs (its
 * rhythm). The disc turns once a bar, and a peg that comes to the top strikes the drum. In the middle a great wheel
 * turns slowly: each track plays only in its own part of that turn, so tracks come in, drop out and take turns.
 * And the discs ride a belt: at SWAP they all move on one drum, so the same rhythms are played by other sounds.
 *
 *   EDIT, a track's key held:   KNOB 1 SOUND   KICK, SNARE, HAT, OPEN HAT, CLAP, TOM, BELL (or nothing)
 *                               KNOB 2 RHYTHM  its disc: FOUR, BACK, OFFS, EIGHTHS, SIXTEENS, THREES, FIVE, CLAVE
 *                               KNOB 3 TUNE    the drum's note
 *                               KNOB 4 PLAYS   its part of the great wheel's turn: ALWAYS, FIRST HALF, SECOND HALF,
 *                                              1ST AND 3RD, 2ND AND 4TH, NOT THE END, THE END, THE START
 *   KNOB 1 TURNS    how long the great wheel takes for a turn: it stands still, 8, 4, 2, 1 bars, half a bar, a beat
 *   KNOB 2 SWAP     how often the discs move on one drum: never, every 8, 4, 2 bars, every bar
 *   KNOB 3 SWING    how late every second sixteenth comes
 *   KNOB 4 PEGS     how many pegs stand up: fewer than the disc has, all of them, or more (soft ghost notes)
 *   SELECT SPEED    the discs turn once in two bars, once a bar, twice a bar
 *   PRESETS         how the pegs strike: MILL (as it was approved), SOFT, HEAVY (the strong beats harder, the weak
 *                   ones softer), SHUFFLE (every second sixteenth at least a triplet's swing late), LOOSE (each hit a
 *                   little harder or softer, by chance)
 *   SEQ             THE MILLER walks round the mill and, every so often, gives the track he comes to a push: a hard
 *                   hit and a short roll after it. Held: KNOB 1 TRACK (where he starts), KNOB 2 EVERY (a beat, half a
 *                   bar, a bar, two bars), KNOB 3 FORCE (how hard), KNOB 4 ROLL (how many softer hits follow, on
 *                   thirty-seconds)
 *   bottom row      lifts that track's disc off its drum, or sets it down again
 *   top row         1-7 a drum by hand; 8 FILL (every peg up until the bar ends); 9 HOME (every disc back on its own
 *                   drum); 10 all discs down; 11 all discs up
 *
 * The clock: the room's clock can go back (a MIDI Start sets it to bar one; a friend's clock or the sync can jump it;
 * after about a day it goes round). Nothing the mill keeps by the clock is trusted then: a FILL is over (and a FILL
 * never has more than a bar left), the belt stands, a roll is cut, SWAP counts on from there, THE MILLER stands.
 *
 * Playing together (friends in one room, ac_roomnet.h): every FM-1 plays the mill itself on the shared clock, with the
 * same layout and knobs, and the keys of both rows reach the friends as presses. Two things are each FM-1's own and
 * can differ: how far SWAP has moved the discs (counted from when each FM-1's mill started counting, and set to 0 by
 * HOME on each), and which cogs are lifted (a press toggles a cog, so a friend who came in after a cog was lifted, or
 * missed a press, has it the other way round). HOME and top keys 10 and 11 set both the same everywhere again. Neither
 * is kept in the save.
 *
 * The rules of a loaded instrument, all kept here: no variables of its own (its world is the ml_t it is handed, its
 * tables are const), nothing of the firmware's by name (everything through a and c), no C library, whole numbers
 * only, and no 64-bit division (a library call on the FM-1's CPU). */
#include "../src/arcave/mi.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the instrument as main has it */
#endif
#if AC_WINTER
#include "wn_mi.h"
#endif
/* (tests: the host build that stands the mill in a place, INSID=23 tests/run_arcave.sh, writes what it does to the
   log as "RH MILL ..." lines, the prototype's trace; the FM-1's file has none of it) */
#if defined AC_TEST_INSID && !defined MM_MODULE
extern int printf(const char *, ...);
#define RH_T(...) printf(__VA_ARGS__)
#else
#define RH_T(...) ((void)0)
#endif

#define ML_CX 120
#define ML_CY 108
#define ML_A(s) (((s) * 20 - 150) * 65536 / 360)     /* a track's place round the ring: from lower left, over the top, to lower right */
#define ML_SLIDE 36u                              /* ticks a disc takes to ride the belt to the next drum */
#define ML_SHIFTS 720720u                         /* SWAP's count goes round at this: every number of tracks, 1 to 16, divides it */
enum { MLK_NONE, MLK_KICK, MLK_SNARE, MLK_HAT, MLK_OPEN, MLK_CLAP, MLK_TOM, MLK_BELL, MLK_N };
enum { MLV_KICK, MLV_SNARE, MLV_HAT, MLV_OPEN, MLV_CLAP, MLV_TOM, MLV_BELL };
enum { MLP_MILL, MLP_SOFT, MLP_HEAVY, MLP_SHUFFLE, MLP_LOOSE, MLP_N };

typedef struct {
    uint8_t lift[MI_NPART];                      /* a hand has that disc off its drum */
    uint8_t ring[MI_NPART];                      /* that track's open hat is ringing (a held note): the step it was held on, + 1 */
    uint32_t swn, sbprev, fill, swt;             /* SWAP: the count it last saw, the period it was counted by; FILL until this tick; the tick of the last move */
    uint8_t slide;                               /* the discs are riding the belt since swt */
    uint8_t inited;
    uint32_t shift;                              /* how many drums on the discs have moved (kept under ML_SHIFTS) */
    uint32_t now;                                /* the clock as the last step saw it (a tick): it going back is seen */
    /* the swing's lines (every second sixteenth comes sw late): the pair of sixteenths the clock is in (its even
       line, the period; 0: none yet) and whether its odd line is still to sound. So the odd line sounds exactly once,
       however SWING, SELECT or a preset move under it */
    uint32_t eidx;
    uint8_t eper, owe;
    /* each track's teeth, worked out once when something they hang on changes (the layout's kinds and rhythms, SWAP's
       shift, PEGS or FILL): the disc over its drum (src), that disc's rhythm, its pegs and ghost pegs, a bit a sixteenth */
    uint8_t src[MI_NPART], rh[MI_NPART];
    uint16_t peg[MI_NPART], ghost[MI_NPART];
    uint8_t kw[MI_NPART], kz[MI_NPART], klvl, kok;   /* what they were worked out for */
    uint32_t kshift;
    /* THE MILLER (SEQ) */
    uint8_t mk;                                  /* SEQ's KNOB 1 as he last saw it, + 1 */
    uint8_t mpos, mat, mfrom, mon;               /* where he looks next; the track he last pushed and the one before; he has pushed once */
    uint8_t roll_n, roll_s, roll_v;              /* the roll still to come: hits, on which track, how hard the next */
    uint32_t mt, roll_t;                         /* the tick of his last push, of the roll's last hit */
    /* the lesson: the room gives back the instrument as the player left it (its layout, its laws), but not the mill's
       own world, so what the lesson does to that (cogs lifted, SWAP's moves, a FILL) is undone here, from what the
       player had when it began, once the lesson has not been heard from for a while */
    uint8_t les, les_lift[MI_NPART];             /* a lesson is on; the player's lifted discs */
    uint32_t les_shift, les_sum;                 /* SWAP's moves; the player's layout, summed (it is back: the lesson is over) */
    uint32_t les_ms;                             /* the room's ms when the lesson last played a frame */
} ml_t;

static const char *const ML_KINDS[MLK_N] = {"NOTHING", "KICK", "SNARE", "HAT", "OPEN HAT", "CLAP", "TOM", "BELL"};
static const char *const ML_TAG[MLK_N] = {"", "KI", "SN", "HH", "OH", "CL", "TM", "BL"};
static const uint8_t ML_SND[MLK_N] = {MI_SILENT, MLV_KICK, MLV_SNARE, MLV_HAT, MLV_OPEN, MLV_CLAP, MLV_TOM, MLV_BELL};
static const uint8_t ML_NOTE[MLK_N] = {0, 0, 0, 0, 0, 0, 0, 0};
static const char *const ML_PRE[MLP_N] = {"MILL", "SOFT", "HEAVY", "SHUFFLE", "LOOSE"};
static const char *const ML_ALGOS[6] = {"YOUR OWN", "FIRST BEAT", "BARE", "CLATTER", "TAKING TURNS", "BROKEN BEAT"};
/* the discs: a bit a sixteenth, bit 0 the bar's first */
static const char *const ML_RN[8] = {"FOUR", "BACK", "OFFS", "EIGHTHS", "SIXTEENS", "THREES", "FIVE", "CLAVE"};
static const uint16_t ML_RM[8] = {0x1111, 0x1010, 0x4444, 0x5555, 0xFFFF, 0x4949, 0x1249, 0x1449};
/* PLAYS: the quarters of the great wheel's turn in which a track is down, bit 0 the first */
static const char *const ML_WN[8] = {"ALWAYS", "FIRST HALF", "SECOND HALF", "1ST AND 3RD", "2ND AND 4TH", "NOT THE END", "THE END", "THE START"};
static const uint8_t ML_WM[8] = {15, 3, 12, 5, 10, 7, 8, 1};
static const char *const ML_EDN[4] = {"SOUND", "RHYTHM", "TUNE", "PLAYS"};   /* (MI_API 4) EDIT's KNOB 1-4 */
static const uint16_t ML_CYC[7] = {0, 3072, 1536, 768, 384, 192, 96};   /* TURNS: ticks to a turn (0: it stands still) */
static const uint16_t ML_SWP[5] = {0, 3072, 1536, 768, 384};            /* SWAP: ticks between moves */
static const uint8_t ML_PER[3] = {48, 24, 12};                          /* SPEED: ticks from peg to peg */
static const uint16_t ML_EVERY[4] = {96, 192, 384, 768};                /* THE MILLER: ticks between pushes */
/* the places of the bar from the weakest: PEGS under the middle takes pegs away in this order, over it ghost pegs
   come up in it */
static const uint8_t ML_ORD[16] = {15, 13, 11, 9, 7, 5, 3, 1, 14, 10, 6, 2, 12, 4, 8, 0};
static const uint8_t ML_KC[MLK_N][3] = {{0, 0, 0}, {255, 110, 70}, {245, 225, 120}, {120, 220, 255}, {90, 150, 255}, {255, 150, 220}, {200, 150, 100}, {150, 240, 150}};
static const uint8_t ML_RC[8][3] = {{255, 255, 255}, {255, 200, 90}, {120, 230, 200}, {130, 180, 255}, {200, 200, 210}, {255, 130, 130}, {210, 150, 255}, {170, 255, 120}};

static int32_t ml_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int ml_law(const mi_ctx_t *c, int i, int mx) { return (int)ml_clamp((c->k[i] + 8) >> 4, 0, mx); }
static mm_col_t ml_kcol(const mi_ctx_t *c, int kind)
{
    return kind ? MM_RGB(ML_KC[kind][0], ML_KC[kind][1], ML_KC[kind][2]) : c->col[MMC_MUTE];
}
static mm_col_t ml_rcol(int rh) { return MM_RGB(ML_RC[rh & 7][0], ML_RC[rh & 7][1], ML_RC[rh & 7][2]); }
/* a disc's teeth: which places have a peg up and which a ghost peg (PEGS over the middle). Under the middle the pegs
 * on the weakest places of the bar go down first; over it, ghost pegs come up on the weakest empty places first (each
 * drum starts at another of them, rot, so the ghosts of two drums do not all fall together) */
static void ml_teeth1(uint32_t mask, int lvl, int rot, uint16_t *peg, uint16_t *ghost)
{
    int cnt = 0, i, k;
    uint32_t g = 0;
    for (i = 0; i < 16; i++) cnt += (int)(mask >> i & 1u);
    if (lvl < 4) {
        int keep = (cnt * lvl + 3) / 4;
        if (keep < 1) keep = 1;
        for (i = 0; i < 16 && cnt > keep; i++) if (mask >> ML_ORD[i] & 1u) { mask &= ~(1u << ML_ORD[i]); cnt--; }
    } else
        for (i = 0, k = (lvl - 4) * 2; i < 16 && k > 0; i++) { int o = i < 8 ? ML_ORD[(i + rot) & 7] : ML_ORD[i]; if (!(mask >> o & 1u)) { g |= 1u << o; k--; } }
    *peg = (uint16_t)mask; *ghost = (uint16_t)g;
}
/* the place whose disc is over drum s now (the discs have moved shift drums on, over the tracks that are there) */
static int ml_src(const ml_t *w, const mi_inst_t *r, int s)
{
    int occ[MI_NPART], m = 0, i, j = 0;
    for (i = 0; i < MI_NPART; i++) if (r->p[i].what) { if (i == s) j = m; occ[m++] = i; }
    if (!m || !r->p[s].what) return s;
    return occ[((j - (int)(w->shift % (uint32_t)m)) % m + m) % m];
}
/* every track's disc and teeth as they stand, worked out again only when something they hang on has changed */
static void ml_teeth(ml_t *w, const mi_inst_t *r, int lvl)
{
    int s, same = w->kok && w->klvl == lvl && w->kshift == w->shift;
    for (s = 0; s < MI_NPART && same; s++) if (w->kw[s] != r->p[s].what || w->kz[s] != r->p[s].size) same = 0;
    if (same) return;
    for (s = 0; s < MI_NPART; s++) { w->kw[s] = r->p[s].what; w->kz[s] = r->p[s].size; }
    w->klvl = (uint8_t)lvl; w->kshift = w->shift; w->kok = 1;
    for (s = 0; s < MI_NPART; s++) {
        int src = ml_src(w, r, s), rh = r->p[src].size & 7;
        w->src[s] = (uint8_t)src; w->rh[s] = (uint8_t)rh;
        ml_teeth1(ML_RM[rh], lvl, s * 3, &w->peg[s], &w->ghost[s]);
    }
}
static int ml_peg(const ml_t *w, int s, int pos) { return w->peg[s] >> pos & 1u ? 1 : w->ghost[s] >> pos & 1u ? 2 : 0; }
static int ml_weight(int pos) { return pos == 0 ? 5 : pos == 8 ? 4 : !(pos & 3) ? 3 : !(pos & 1) ? 2 : 1; }
static int ml_quarter(const mi_ctx_t *c, uint32_t tick)
{
    uint32_t cyc = ML_CYC[ml_law(c, 0, 6)];
    return cyc ? (int)(tick % cyc / (cyc / 4u)) : 0;
}
/* FILL is on (until the bar's end; a FILL with more than a bar left, the clock having gone back, is over) */
static int ml_filling(const ml_t *w, uint32_t tick) { int32_t d = (int32_t)(w->fill - tick); return d > 0 && d <= 384; }
/* how late every second sixteenth comes, in ticks: SWING (up to a triplet's swing); SHUFFLE from a triplet's swing
   at SWING 0 to half a sixteenth at its top */
static uint32_t ml_swing(const mi_ctx_t *c, uint32_t per)
{
    uint32_t law = (uint32_t)ml_law(c, 2, 8);
    return c->r->preset == MLP_SHUFFLE ? per / 3u + law * per / 48u : law * per / 24u;
}
/* how hard a peg strikes: MILL as approved (the strong places of the bar harder, a ghost soft), and the presets */
static int ml_vel(const mi_ctx_t *c, const mi_api_t *a, int pg, int pos, int s, uint32_t tick)
{
    int vel = pg == 2 ? 60 : 80 + ml_weight(pos) * 30;
    switch (c->r->preset) {
    case MLP_SOFT: vel = vel * 5 / 8; break;
    case MLP_HEAVY: if (pg == 1) vel = ml_weight(pos) * 50 + 5; break;          /* 55 .. 255 */
    case MLP_LOOSE: vel += (int)(a->hash(tick * 16u + (uint32_t)s) % 61u) - 30; break;
    default: break;
    }
    return (int)ml_clamp(vel, 20, 255);
}
static void ml_choke(ml_t *w, const mi_api_t *a, const mi_inst_t *r, int s, uint32_t tick)
{
    (void)tick;
    (void)r;
    if (!w->ring[s]) return;
    a->let(MLV_OPEN, w->ring[s] - 1); w->ring[s] = 0;   /* (the step it was held on: TUNE may have moved the part's since) */
    RH_T("RH MILL choke place %d tick %u\n", s, tick);
}
static void ml_sound(ml_t *w, mi_ctx_t *c, const mi_api_t *a, int s, int vel, uint32_t tick)
{
    mi_inst_t *r = c->r;
    int i;
    if (r->p[s].what == MLK_OPEN) {               /* an open hat is a held note: the next hat (or its own next hit) shuts it */
        ml_choke(w, a, r, s, tick);
        r->fl[s] = 255; a->hold(MLV_OPEN, r->p[s].note, vel, 4, 0); w->ring[s] = (uint8_t)(r->p[s].note + 1u);
        return;
    }
    if (r->p[s].what == MLK_HAT) for (i = 0; i < MI_NPART; i++) ml_choke(w, a, r, i, tick);
    a->strike(s, vel);
}
/* the discs have come to place pos of their turn, at clock tick */
static void ml_fire(ml_t *w, mi_ctx_t *c, const mi_api_t *a, int pos, uint32_t tick)
{
    const mi_inst_t *r = c->r;
    uint32_t sb = ML_SWP[ml_law(c, 1, 4)];
    int lvl = ml_filling(w, tick) ? 8 : ml_law(c, 3, 8), q = ml_quarter(c, tick), s;
    if (sb != w->sbprev) { w->sbprev = sb; w->swn = sb ? tick / sb : 0; }
    else if (sb && tick / sb != w->swn) {        /* (a count gone back, the clock having gone back: counted from there, no move) */
        if ((int32_t)(tick / sb - w->swn) > 0) {
            if (++w->shift >= ML_SHIFTS) w->shift = 0;
            w->swt = tick; w->slide = 1; RH_T("RH MILL swap shift %u tick %u\n", (unsigned)w->shift, tick);
        }
        w->swn = tick / sb;
    }
    ml_teeth(w, r, lvl);
    for (s = 0; s < MI_NPART; s++) {
        int pg, vel;
        if (!r->p[s].what || w->lift[s] || !(ML_WM[r->p[s].qual & 7] >> q & 1)) continue;
        pg = ml_peg(w, s, pos);
        if (!pg) continue;
        vel = ml_vel(c, a, pg, pos, s, tick);
        ml_sound(w, c, a, s, vel, tick);
        RH_T("RH MILL hit place %d sound %s rhythm %s from %d pos %d tick %u vel %d q %d shift %u ghost %d per %u\n",
             s, ML_TAG[r->p[s].what], ML_RN[w->rh[s]], w->src[s], pos, tick, vel, q, (unsigned)w->shift, pg == 2, ML_PER[r->sel % 3u]);
    }
}
/* THE MILLER: on his line of the clock he comes to the next track that has a drum and a disc down on it, from where
 * he last was (or from SEQ's KNOB 1 when it is turned), and gives it a push; the roll follows on thirty-seconds,
 * each hit three quarters as hard as the one before */
static int ml_next(const ml_t *w, const mi_inst_t *r, int from)
{
    int k, s;
    for (k = 0; k < MI_NPART; k++) { s = (from + k) & 15; if (r->p[s].what && !w->lift[s]) return s; }
    return -1;
}
static void ml_miller(ml_t *w, mi_ctx_t *c, const mi_api_t *a)
{
    const mi_inst_t *r = c->r;
    uint32_t idx;
    int s;
    if (w->mk != (uint8_t)(r->sq[0] + 1u)) { w->mk = (uint8_t)(r->sq[0] + 1u); w->mpos = (uint8_t)(r->sq[0] & 15u); }
    if (a->cross(ML_EVERY[r->sq[1] & 3u], 0, &idx) && (s = ml_next(w, r, w->mpos)) >= 0) {
        uint32_t tick = (idx - 64u) * ML_EVERY[r->sq[1] & 3u];
        int vel = 100 + (int)(r->sq[2] > 8 ? 8 : r->sq[2]) * 19;
        w->mfrom = w->mon ? w->mat : (uint8_t)s; w->mat = (uint8_t)s; w->mon = 1; w->mt = tick;
        w->mpos = (uint8_t)((s + 1) & 15);
        ml_sound(w, c, a, s, vel, tick);
        w->roll_n = (uint8_t)(r->sq[3] > 8 ? 8 : r->sq[3]); w->roll_s = (uint8_t)s; w->roll_v = (uint8_t)vel; w->roll_t = tick;
        RH_T("RH MILL miller place %d tick %u vel %d\n", s, tick, vel);
    }
    if (w->roll_n && (int32_t)((c->tq8 >> 8) - w->roll_t) > 384) w->roll_n = 0;   /* (a roll left over from a bar ago: the clock moved) */
    if (w->roll_n && a->cross(12u, 0, &idx) && (int32_t)((idx - 64u) * 12u - w->roll_t) > 0) {
        uint32_t tick = (idx - 64u) * 12u;
        s = w->roll_s;
        w->roll_n--; w->roll_t = tick; w->roll_v = (uint8_t)ml_clamp(w->roll_v * 3 / 4, 50, 255);
        if (!r->p[s].what || w->lift[s]) { w->roll_n = 0; return; }
        ml_sound(w, c, a, s, w->roll_v, tick);
        RH_T("RH MILL roll place %d tick %u vel %d\n", s, tick, w->roll_v);
    }
}

static void ml_init(void *wv, mi_ctx_t *c, const mi_api_t *a) { ml_t *w = (ml_t *)wv; (void)c; (void)a; w->inited = 1; w->kok = 0; }
static void ml_shut(ml_t *w, const mi_api_t *a, const mi_inst_t *r, uint32_t tick) { int s; for (s = 0; s < MI_NPART; s++) ml_choke(w, a, r, s, tick); }
/* the layout as a number: the player's is summed when a lesson begins, and the lesson is over when it is back */
static uint32_t ml_sum(const mi_inst_t *r, const mi_api_t *a)
{
    uint32_t h = 0x4D494C4Cu;
    int s;
    for (s = 0; s < MI_NPART; s++) h = a->hash(h ^ ((uint32_t)r->p[s].what | (uint32_t)r->p[s].size << 8 | (uint32_t)r->p[s].note << 16 | (uint32_t)r->p[s].qual << 24));
    return h;
}
/* the lesson is over: a quarter of a second without a frame of it, and the player's own layout back (the room gives it
 * back when the lesson ends; a topic of the firmware's, LFO or FX, plays on the lesson's first scene without a frame of
 * the mill's lesson, and that is not the end). The mill's own world as the player had it */
#if defined AC_TEST_INSID && !defined MM_MODULE
static unsigned ml_lifted(const ml_t *w) { unsigned m = 0; int s; for (s = 0; s < MI_NPART; s++) m |= (unsigned)w->lift[s] << s; return m; }
#endif
static void ml_les_end(ml_t *w, const mi_ctx_t *c, const mi_api_t *a)
{
    int s;
    if (!w->les || c->ms - w->les_ms < 250u || ml_sum(c->r, a) != w->les_sum) return;
    ml_shut(w, a, c->r, c->tq8 >> 8);
    for (s = 0; s < MI_NPART; s++) w->lift[s] = w->les_lift[s];
    w->shift = w->les_shift; w->slide = 0; w->fill = 0; w->les = 0;
    RH_T("RH MILL lesson over: lifted %04x shift %u\n", ml_lifted(w), (unsigned)w->shift);
}
/* the room's clock went back (a MIDI Start sets it to bar one; a friend's clock or the sync can jump it; after about a
 * day it goes round): nothing the mill keeps by the clock is trusted. A FILL is over, the belt stands, a roll is cut,
 * SWAP counts from here (no move for the jump itself), THE MILLER stands at his next track, no swing line is owed */
static void ml_back(ml_t *w, uint32_t tick)
{
    RH_T("RH MILL clock back tick %u from %u\n", tick, w->now);
    w->fill = 0; w->slide = 0; w->roll_n = 0; w->mt = tick - 768u;
    w->sbprev = 0xFFFFFFFFu; w->eper = 0;
}
static void ml_step(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    ml_t *w = (ml_t *)wv;
    const mi_inst_t *r = c->r;
    uint32_t per = ML_PER[r->sel % 3u], sw = ml_swing(c, per), idx, tick = c->tq8 >> 8, n, e;
    int s;
    if ((int32_t)(tick - w->now) < 0) ml_back(w, tick);
    w->now = tick;
    ml_les_end(w, c, a);
    for (s = 0; s < MI_NPART; s++) if (w->ring[s] && r->p[s].what != MLK_OPEN) ml_choke(w, a, r, s, tick);   /* (no open hat there now) */
    if (!r->run) { w->eper = 0; return; }
    /* the pair of sixteenths the clock is in (its even line e, its odd line e + 1, sw late). Its odd line is owed
       from the first step in the pair if it is still ahead then, and sounds once, the first step the clock has
       reached it: SWING turned later (more swing) after it sounded does not sound it again, nor does turning it back
       past the clock (less swing) before it sounded leave it out: it sounds at once */
    n = (tick + per * 64u) / per; e = n & ~1u;
    if (w->eper != per || w->eidx != e) {
        if (w->eper && w->eper != per) RH_T("RH MILL speed per %u tick %u\n", per, c->ptq8 >> 8);
        w->eidx = e; w->eper = (uint8_t)per;
        w->owe = (int32_t)((((e + 1u - 64u) * per + sw) << 8) - c->ptq8) > 0;   /* (in 256ths: the clock before may be under 0) */
    }
    if (a->cross(per, 0, &idx) && !(idx & 1u)) ml_fire(w, c, a, (int)(idx & 15u), (idx - 64u) * per);
    if (w->owe) {
        uint32_t t1 = (e + 1u - 64u) * per + sw;   /* the odd line's tick, with the swing as it is now */
        if ((int32_t)(c->tq8 - (t1 << 8)) >= 0) {
            w->owe = 0;
            ml_fire(w, c, a, (int)((e + 1u) & 15u), (int32_t)((t1 << 8) - c->ptq8) > 0 ? t1 : tick);
        }
    }
    if (r->seq) ml_miller(w, c, a); else { w->roll_n = 0; w->mon = 0; w->mk = 0; }
}
static void ml_key(void *wv, mi_ctx_t *c, const mi_api_t *a, int i, int vel)
{
    ml_t *w = (ml_t *)wv;
    if (!vel || !c->r->p[i].what) return;
    w->lift[i] = !w->lift[i];
    if (w->lift[i]) ml_choke(w, a, c->r, i, c->tq8 >> 8);
    a->ui(w->lift[i] ? 60 : 67);
    RH_T("RH MILL lift place %d %d tick %u\n", i, w->lift[i], c->tq8 >> 8);
}
static void ml_top(void *wv, mi_ctx_t *c, const mi_api_t *a, int i)
{
    ml_t *w = (ml_t *)wv;
    int s;
    if (i < 7) {                                 /* a drum by hand: the first track of that sound, or the bare sound */
        for (s = 0; s < MI_NPART; s++) if (c->r->p[s].what == i + 1) { ml_sound(w, c, a, s, 210, c->tq8 >> 8); RH_T("RH MILL hand place %d tick %u\n", s, c->tq8 >> 8); return; }
        a->hit(ML_SND[i + 1], ML_NOTE[i + 1], 210, 4, 0);
    } else if (i == 7) { w->fill = ((c->tq8 >> 8) / 384u + 1u) * 384u; a->ui(79); RH_T("RH MILL fill until %u tick %u\n", w->fill, c->tq8 >> 8); }
    else if (i == 8) { w->shift = 0; w->slide = 0; a->ui(72); RH_T("RH MILL home tick %u\n", c->tq8 >> 8); }
    else for (s = 0; s < MI_NPART; s++) { w->lift[s] = (uint8_t)(i == 10); if (i == 10) ml_choke(w, a, c->r, s, c->tq8 >> 8); }
}
static void ml_play(void *wv, mi_ctx_t *c, const mi_api_t *a, int on) { (void)wv; (void)c; a->ui(on ? 72 : 60); }
static void ml_layout(void *wv, mi_ctx_t *c, const mi_api_t *a, int n)
{
    mi_part_t *p = c->r->p;
    int s;
    ml_shut((ml_t *)wv, a, c->r, c->tq8 >> 8);   /* (a ringing open hat let go: the layout changes under it) */
    for (s = 0; s < MI_NPART; s++) { p[s].what = MLK_NONE; p[s].size = 0; p[s].note = 0; p[s].qual = 0; }
#define ML_P(s_, w_, r_, q_) (p[s_].what = (w_), p[s_].size = (r_), p[s_].qual = (q_), p[s_].note = ML_NOTE[w_])
    switch (n) {
    case 1: ML_P(0, MLK_KICK, 0, 0); ML_P(2, MLK_KICK, 7, 6); ML_P(4, MLK_SNARE, 1, 0); ML_P(6, MLK_CLAP, 1, 4);      /* (every second key: the cogs go all round) */
            ML_P(8, MLK_HAT, 3, 1); ML_P(10, MLK_OPEN, 2, 2); ML_P(12, MLK_TOM, 6, 6); ML_P(14, MLK_BELL, 5, 4); break;
    case 2: ML_P(0, MLK_KICK, 0, 0); ML_P(5, MLK_SNARE, 1, 0); ML_P(10, MLK_HAT, 3, 0); break;
    case 4:                                      /* TAKING TURNS: the kick always, and pairs that share the great wheel's
                                                    turn between them (heard once KNOB 1 turns it) */
            ML_P(0, MLK_KICK, 0, 0); ML_P(2, MLK_SNARE, 1, 1); ML_P(4, MLK_CLAP, 1, 2); ML_P(6, MLK_HAT, 3, 3);
            ML_P(8, MLK_OPEN, 2, 4); ML_P(10, MLK_HAT, 4, 6); ML_P(12, MLK_TOM, 6, 6); ML_P(14, MLK_BELL, 7, 7); break;
    case 5:                                      /* BROKEN BEAT: a kick in threes, the backbeat, busy hats, a clave clap */
            ML_P(0, MLK_KICK, 5, 0); ML_P(3, MLK_SNARE, 1, 0); ML_P(6, MLK_HAT, 4, 5); ML_P(8, MLK_OPEN, 2, 6);
            ML_P(10, MLK_CLAP, 7, 0); ML_P(13, MLK_TOM, 6, 6); break;
    default: ML_P(0, MLK_KICK, 5, 0); ML_P(1, MLK_TOM, 6, 3); ML_P(2, MLK_SNARE, 7, 4); ML_P(3, MLK_BELL, 2, 0); ML_P(4, MLK_HAT, 4, 5);   /* 3 CLATTER */
             ML_P(5, MLK_OPEN, 1, 6); ML_P(8, MLK_CLAP, 6, 2); ML_P(9, MLK_TOM, 5, 1); p[9].note = 8; break;
    }
#undef ML_P
    RH_T("RH MILL layout %d tick %u\n", n, c->tq8 >> 8);
}
/* its voices: the core drum sounds, each made of the waves the FM-1 learned in November 2026, and built in layers as
 * a drum is: a body that falls in pitch, the weight under it, the stick or the wires over it. A drum's pitch does not
 * follow the room's octave (a kick two octaves up is no kick): TUNE moves it by the steps of the scale from where a
 * drum of its kind sits. How hard the peg struck is its TONE and its length (a ghost note is a duller, shorter drum,
 * not only a quieter one). A track's SIZE and QUALITY are its rhythm and its part of the turn: no voice hears them. */
static void ml_voice(void *wv, mi_ctx_t *c, const mi_api_t *a, int voice, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    int32_t tr = a->note(deg) - a->note(0), h = vel / 32, d;
    (void)wv; (void)size; (void)qual;
    switch (voice) {
    case MLV_KICK:                                /* 55 Hz. The body falls two octaves into its note in 50 ms, FM's brightness gone in 40 */
        a->glide(22 + h, 50); a->tone(70 + vel / 2, 0, 40, 8); a->vo(33 + tr, 0, 330 + h * 20, MIW_FM, 8000, 0, 0, 0);
        a->glide(10, 90); a->tone(0, 0, 0, 0); a->vo(33 + tr, 0, 420 + h * 20, MIW_FM, 8000, 0, 0, 0);   /* the weight: a plain sine, falling slower */
        a->flt(2, 104, 20, 0, 0); a->vo(100, 0, 6, MIW_NES, 600 + vel * 8, 0, 0, 0);                    /* the beater */
        break;
    case MLV_SNARE:                               /* a shell at 196 Hz, and the wires: wide noise and crackle that last */
        a->glide(5, 30); a->tone(100 + vel / 3, 10, 60, 0); a->vo(55 + tr, 0, 140, MIW_PD, 7000, 0, 0, -6);
        a->flt(2, 98 + h * 2, 12, 0, 0); a->vo(108, 0, 170 + h * 14, MIW_NES, 8000, 0, 0, 8);
        a->tone(255, 180, 160, 0); a->vo(96, 0, 150 + h * 10, MIW_CRACK, 3500, 0, 0, 8);
        break;
    case MLV_HAT:                                 /* six clashing squares through a high band, and a grain of noise on top */
        a->flt(2, 116 + h, 90, 0, 0); a->vo(96 + tr, 0, 30 + h * 7, MIW_METAL, 6500, 0, 0, 20);
        a->flt(2, 122, 30, 0, 0); a->vo(112, 0, 14 + h * 2, MIW_NES, 3000, 0, 0, 20);
        break;
    case MLV_OPEN:                                /* the same metal left to ring: held, so that a hat can shut it */
        if (c->held) a->sus(0, 30);
        a->flt(2, 114 + h, 70, 0, 0); a->vo(96 + tr, 0, 560, MIW_METAL, 6000, 0, 0, 20);
        if (c->held) a->sus(0, 30);
        a->flt(2, 122, 30, 0, 0); a->vo(112, 0, 320, MIW_NES, 1800, 0, 0, 20);
        break;
    case MLV_CLAP:                                /* hands a few milliseconds apart in a band round 1 kHz, the last with the room in it */
        for (d = 0; d < 2; d++) { a->flt(2, 85 + tr + h, 80, 0, 0); a->vo(90, (uint32_t)(d * 13), 11, MIW_NES, 8000, 0, 0, -12); }
        a->flt(2, 85 + tr + h, 80, 0, 0); a->vo(90, 27, 200 + h * 14, MIW_NES, 8000, 0, 0, -12);
        a->flt(2, 88 + tr, 40, 0, 0); a->tone(255, 120, 120, 0); a->vo(88, 27, 150, MIW_CRACK, 5000, 0, 0, -12);
        break;
    case MLV_TOM:                                 /* 110 Hz: a plain sine falling a long way, and a bent one for the skin */
        a->glide(9 + h, 100); a->tone(0, 0, 0, 0); a->vo(45 + tr, 0, 440 + h * 20, MIW_FM, 8000, 0, 0, -14);
        a->glide(9 + h, 100); a->tone(140 + vel / 3, 10, 70, 0); a->vo(45 + tr, 0, 260, MIW_PD, 6000, 0, 0, -14);
        break;
    default:                                     /* MLV_BELL: a cowbell: the clashing squares in a band at 550 Hz, a ring wave for its clang */
        a->flt(2, 79 + tr, 110, 0, 0); a->vo(73 + tr, 0, 280, MIW_METAL, 7500, 0, 0, 14);
        a->tone(100 + vel / 3, 20, 100, 24); a->vo(73 + tr, 0, 220, MIW_RING, 3500, 0, 0, 14);
        break;
    }
}

/* ---- its picture */
static char *ml_cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
/* a point of the ring: ang from the top, clockwise (65536 a turn), rad from the hub */
static void ml_pol(const mi_api_t *a, int32_t cx, int32_t cy, int32_t ang, int32_t rad, int32_t *x, int32_t *y)
{
    *x = cx + ((a->sin(ang & 0xFFFF) * rad + 8192) >> 14); *y = cy - ((a->sin((ang + 16384) & 0xFFFF) * rad + 8192) >> 14);
}
/* x * 65536 / d, x < d, in 32 bits: the factors of two cancelled first (d is three times a power of two, or any
   number under 65536) */
static uint32_t ml_frac16(uint32_t x, uint32_t d)
{
    uint32_t num = 65536u;
    while (!(d & 1u) && !(num & 1u)) { d >>= 1; num >>= 1; }
    return x * num / d;
}
/* The picture: the mill seen from the front. In the middle the great wheel, its four quarters and its hand. Round it
 * the sixteen tracks, key 1 at the lower left, over the top, key 16 at the lower right. Of each track, from the hub
 * outwards: the great wheel's arm (there while the track is down), the drum's name, the drum, and its disc: a cog
 * whose teeth ARE its rhythm, turning so that each tooth meets the drum on its sixteenth. Neighbours turn against
 * each other, as cogs do. A disc off its drum stands further out. At SWAP the discs ride round the ring. With SEQ on,
 * THE MILLER walks round outside the cogs and flashes as he pushes a track. */
static void ml_draw(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    ml_t *w = (ml_t *)wv;
    const mi_inst_t *r = c->r;
    uint32_t per = ML_PER[r->sel % 3u], tick = c->tq8 >> 8, cyc = ML_CYC[ml_law(c, 0, 6)];
    int32_t ph = (int32_t)(c->tq8 % (per * 16u * 256u) / per);          /* where the discs are in their turn: 256 a tooth */
    int32_t sago = (int32_t)(tick - w->swt), slide = w->slide && sago >= 0 && sago < (int32_t)ML_SLIDE ? (int32_t)((ML_SLIDE - (uint32_t)sago) * 256u / ML_SLIDE) : 0;   /* 256: just left */
    int lvl = ml_filling(w, tick) ? 8 : ml_law(c, 3, 8), q = ml_quarter(c, tick), s, i, first = -1, occ[MI_NPART], m = 0;
    int32_t x, y, x1, y1, kick = 0;
    mm_col_t rim = c->col[MMC_RIM], txt = c->col[MMC_TEXT], mute = c->col[MMC_MUTE];
    ml_teeth(w, r, lvl);
    a->rect(0, 13, 240, 187, c->col[MMC_PANEL]);
#if AC_WINTER
    if (WI_ON(c)) {                              /* (the winter skin, docs/WINTER.md: a mill in the snow; the cogs, the drums and the words as they are) */
        if (WI_FALL(c)) wi_snow(a, c->ms, 51u, 26, 0, 240, 13, 196, 12, 1, WNC_FROST);
        wi_drift(a, 0, 240, 199, 3, 9u, WNC_SNOW);
        wi_tree(a, 20, 197, 38, c->ms, 5u, WI_FILL(c)); wi_gift(a, 38, 197, 9, 8, WNC_RED, WNC_GOLD);
        wi_snowman(a, 219, 197, 220, -1, WI_FILL(c)); wi_gift(a, 200, 197, 8, 6, WNC_BLUE, WNC_SNOW);
        if (!c->edit) for (i = 0; i < 6; i++) {  /* (the great wheel a snowflake: six arms, turning with it) */
            int32_t ha = i * 65536 / 6 + (cyc ? (int32_t)ml_frac16(c->tq8 % (cyc * 256u), cyc * 256u) : 0), j;
            ml_pol(a, ML_CX, ML_CY, ha, 20, &x, &y); a->alpha(110); a->line(ML_CX, ML_CY, x, y, WNC_ICE);
            ml_pol(a, ML_CX, ML_CY, ha, 13, &x, &y);
            for (j = -1; j <= 1; j += 2) { ml_pol(a, ML_CX, ML_CY, ha + j * 2600, 19, &x1, &y1); a->line(x, y, x1, y1, WNC_ICE); }
        }
        a->alpha(256);
    }
#endif
    for (s = 0; s < MI_NPART; s++) if (r->p[s].what) { occ[m++] = s; if (r->p[s].what == MLK_KICK && r->fl[s] > kick) kick = r->fl[s]; }
    /* the great wheel: it swells with the kick; its quarters, the one it is in bright; its hand */
    if (kick) { a->alpha(kick * 60 / 256); a->disc(ML_CX, ML_CY, 16 + kick / 28, ml_kcol(c, MLK_KICK)); a->alpha(256); }
    for (i = 0; i < 96; i++) {
        int qi = i / 24;
        if (i % 24 == 0 || i % 24 == 23) continue;
        ml_pol(a, ML_CX, ML_CY, i * 65536 / 96 + 341, 30, &x, &y);
        if (qi == q) a->rect(x - 1, y - 1, 3, 3, txt); else a->rect(x, y, 1, 1, rim);
    }
    if (!c->edit) {
        int32_t ha = cyc ? (int32_t)ml_frac16(c->tq8 % (cyc * 256u), cyc * 256u) : 0;
        ml_pol(a, ML_CX, ML_CY, ha, 26, &x, &y); a->line(ML_CX, ML_CY, x, y, cyc ? txt : mute);
        a->disc(ML_CX, ML_CY, 3, cyc ? txt : mute);
    }
    for (s = 0; s < MI_NPART; s++) {
        int32_t A = ML_A(s), Aw = A, hot = r->fl[s], p, up, rw, dir = (s & 1) ? -1 : 1;
        int kind = r->p[s].what, rh, win, hand = c->edit && (r->hand >> s & 1);
        mm_col_t kc, rc;
        if (!kind) {                             /* a bare axle */
            ml_pol(a, ML_CX, ML_CY, A, 76, &x, &y); a->rect(x - 1, y - 1, 2, 2, mute);
            if (hand) a->arc(x, y, 13, 13, 0, 65536, txt, 1);
            continue;
        }
        rh = w->rh[s]; win = ML_WM[r->p[s].qual & 7];
        up = w->lift[s] || !(win >> q & 1);      /* off its drum: by a hand, or by the great wheel */
        kc = ml_kcol(c, kind); rc = ml_rcol(rh);
        if (first < 0 && hand) first = s;
        if (!up) { ml_pol(a, ML_CX, ML_CY, A, 34, &x, &y); ml_pol(a, ML_CX, ML_CY, A, 43, &x1, &y1); a->line(x, y, x1, y1, hot > 120 ? txt : rim); }   /* the arm */
        ml_pol(a, ML_CX, ML_CY, A, 51, &x, &y);
        a->text(x - a->textw(ML_TAG[kind], 1) / 2, y - 3, ML_TAG[kind], up ? mute : kc, 1);
        ml_pol(a, ML_CX, ML_CY, A, 62, &x, &y);  /* the drum: it glows and throws a ring when it is struck */
        if (hot) {
            a->alpha(hot * 170 / 256); a->disc(x, y, 6, kc);
            a->alpha(hot * 200 / 256); a->arc(x, y, 4 + (255 - hot) / 14, 4 + (255 - hot) / 14, 0, 65536, kc, 1); a->alpha(256);
        }
        a->disc(x, y, 3, hot > 150 ? txt : kc);
        if (slide && m > 1) {                    /* on the belt: it left the drum before this one */
            int j = 0, d;
            for (i = 0; i < m; i++) if (occ[i] == s) j = i;
            d = ML_A(occ[(j + m - 1) % m]) - A; d = ((d + 32768) & 0xFFFF) - 32768;
            Aw = A + d * slide / 256;
        }
        rw = up || slide ? 82 : 76;
        ml_pol(a, ML_CX, ML_CY, Aw, rw, &x, &y);
        a->alpha(w->lift[s] ? 30 : up ? 50 : 90); a->disc(x, y, 8, rc);
        a->alpha(w->lift[s] ? 80 : up ? 140 : 256);
        a->arc(x, y, 8, 8, 0, 65536, rc, 1);
        for (p = 0; p < 16; p++) {               /* its teeth */
            int pg = ml_peg(w, s, (int)p);
            int32_t ang, tx, ty, bx, by;
            if (!pg) continue;
            ang = Aw + 32768 + dir * (p * 256 - ph) * 16;
            ml_pol(a, x, y, ang, 8, &bx, &by); ml_pol(a, x, y, ang, pg == 2 ? 10 : 12, &tx, &ty);
            a->line(bx, by, tx, ty, rc);
            if (pg == 1) a->rect(tx - 1, ty - 1, 2, 2, rc);
        }
        a->alpha(256);
        a->disc(x, y, 2, up ? mute : kc);
        if (hand) a->arc(x, y, 14, 14, 0, 65536, txt, 1);
    }
    if (r->seq && !c->edit) {                    /* THE MILLER: from the track he last pushed on to the next, over his time */
        uint32_t every = ML_EVERY[r->sq[1] & 3u], go = !w->mon ? 0 : (int32_t)(tick - w->mt) >= 0 ? tick - w->mt : every;   /* (his push ahead of the clock: it went back) */
        int nx = ml_next(w, r, w->mon ? w->mpos : r->sq[0] & 15), at = w->mon ? w->mat : nx;
        int32_t a0, d, mx, my;
        if (at >= 0) {
            if (nx < 0) nx = at;
            a0 = ML_A(at); d = ML_A(nx) - a0; d = ((d + 32768) & 0xFFFF) - 32768;
            if (go > every) go = every;
            ml_pol(a, ML_CX, ML_CY, a0 + (int32_t)(d * (int32_t)go / (int32_t)every), 95, &mx, &my);
            if (my < 17) my = 17;
            if (w->mon && go < 48u) { a->alpha(256 - (int32_t)go * 5); a->arc(mx, my, 4 + (int32_t)go / 8, 4 + (int32_t)go / 8, 0, 65536, txt, 1); a->alpha(256); }
            a->disc(mx, my, 3, w->mon && go < 24u ? txt : c->col[MIC_OWN]);
            a->rect(mx - 1, my - 1, 2, 2, c->col[MMC_BG]);
#if AC_WINTER
            if (WI_ON(c)) wi_hat(a, mx, my - 3 < 20 ? 20 : my - 3, 3);   /* (the miller in Santa's hat) */
#endif
        }
    }
    if (c->edit && first >= 0) {                 /* EDIT: the track in hand, spelled out in the hub */
        a->fit(ML_CX, ML_CY - 13, 56, ML_KINDS[r->p[first].what], ml_kcol(c, r->p[first].what), 1);
        a->fit(ML_CX, ML_CY - 3, 56, ML_RN[r->p[first].size & 7], ml_rcol(r->p[first].size & 7), 1);
        a->fit(ML_CX, ML_CY + 7, 56, ML_WN[r->p[first].qual & 7], txt, 1);
    } else if (c->edit) { a->fit(ML_CX, ML_CY - 8, 56, "KNOB 1:", txt, 1); a->fit(ML_CX, ML_CY + 2, 56, "A SOUND", txt, 1); }
    if (w->shift) { char b[12], *e = ml_cat(b, "SWAP "); e[0] = (char)('0' + w->shift / 10 % 10); e[1] = (char)('0' + w->shift % 10); e[2] = 0; a->fit(ML_CX, 188, 44, b, mute, 1); }
}
/* as it stands in the room: a small ring of cogs round where the great wheel would be, each flashing as its drum is struck */
static void ml_small(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    const ml_t *w = (const ml_t *)wv;
    const mi_inst_t *r = c->r;
    int32_t x = c->x, y = c->y, s;
    for (s = 0; s < MI_NPART; s++) {
        int32_t cx, cy;
        ml_pol(a, x, y - 22, ML_A(s), 18, &cx, &cy);
        if (!r->p[s].what) continue;
#if AC_WINTER
        if (WI_ON(c)) a->rect(cx - 1, cy - 4, 3, 1, WNC_SNOW);
#endif
        a->arc(cx, cy, 3, 3, 0, 65536, w->lift[s] ? c->col[MMC_MUTE] : r->fl[s] > 100 ? c->col[MMC_TEXT] : c->col[MIC_OWN], 1);
    }
}

/* ---- its lesson: the mill itself, played by the lesson. A step's first frame sets its whole scene (the firmware also
 * asks for that alone, with c->t 0, for the steps before a topic out of the middle), so every topic starts the same.
 * Nine steps at most: the room's head counts them in one figure ("HOW TO PLAY  1/9") */
#define ML_AT(ms_) (c->t >= (ms_) && c->t - c->dt < (ms_))
enum { ML_LK = 4, ML_LS = 7, ML_LH = 10, ML_LE = 12 };   /* the lesson's kick, snare and hat, and the empty track EDIT fills */
static void ml_lscene(ml_t *w, mi_ctx_t *c, const mi_api_t *a, int layout)
{
    mi_inst_t *r = c->r;
    int s;
    a->open(0, 0, 0);
    if (layout) a->layout(layout);
    else {                                       /* the lesson's own three, up where the caption leaves them in sight:
                                                    the kick on key 5 (FOUR), the snare on 8 (BACK), the hat on 11 (EIGHTHS) */
        for (s = 0; s < MI_NPART; s++) { r->p[s].what = MLK_NONE; r->p[s].size = 0; r->p[s].note = 0; r->p[s].qual = 0; }
        r->p[ML_LK].what = MLK_KICK; r->p[ML_LS].what = MLK_SNARE; r->p[ML_LS].size = 1; r->p[ML_LH].what = MLK_HAT; r->p[ML_LH].size = 3;
        a->changed();
    }
    r->k[0] = 0; r->k[1] = 0; r->k[2] = 0; r->k[3] = 4; r->sel = 1; r->preset = MLP_MILL; r->seq = 0; r->run = 1;
    for (s = 0; s < MI_NPART; s++) w->lift[s] = 0;
    w->shift = 0; w->slide = 0; w->fill = 0;
}
static void ml_press(void *wv, mi_ctx_t *c, const mi_api_t *a, int i) { ml_key(wv, c, a, i, 200); ml_key(wv, c, a, i, 0); }
static void ml_lesson(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    ml_t *w = (ml_t *)wv;
    mi_inst_t *r = c->r;
    int first = c->t - c->dt <= 0, s;
    if (!w->les) {
        for (s = 0; s < MI_NPART; s++) w->les_lift[s] = w->lift[s];
        w->les_shift = w->shift; w->les_sum = ml_sum(r, a); w->les = 1;
        ml_shut(w, a, r, c->tq8 >> 8);
    }
    w->les_ms = c->ms;
    switch (c->step) {
    case 0:                                      /* a kick, a snare, a hat, named as they play */
        if (first) {
            for (s = 0; s < 4; s++) { r->lfo[s] = 0; r->env[s] = 4; }
            r->arp = 0; r->oct = 0; r->sq[0] = 0; r->sq[1] = 2; r->sq[2] = 4; r->sq[3] = 2;
            ml_lscene(w, c, a, 0);
        }
        a->icon(MII_LOW);
        if (ML_AT(1200)) a->label(ML_KINDS[MLK_KICK]);
        if (ML_AT(2800)) a->label(ML_KINDS[MLK_SNARE]);
        if (ML_AT(4400)) a->label(ML_KINDS[MLK_HAT]);
        break;
    case 1:                                      /* one track at a time: its cog's teeth, its rhythm's name */
        if (first) { ml_lscene(w, c, a, 0); w->lift[ML_LS] = w->lift[ML_LH] = 1; }
        a->icon(MII_NONE);
        if (ML_AT(300)) a->label(ML_RN[0]);
        if (ML_AT(2700)) { w->lift[ML_LK] = 1; w->lift[ML_LS] = 0; a->label(ML_RN[1]); }
        if (ML_AT(5100)) { w->lift[ML_LS] = 1; w->lift[ML_LH] = 0; a->label(ML_RN[3]); }
        if (ML_AT(7300)) w->lift[ML_LK] = w->lift[ML_LS] = 0;
        break;
    case 2:                                      /* the kick's key lifts its cog and sets it down; the hat's the same */
        if (first) ml_lscene(w, c, a, 0);
        a->icon(MII_LOW);
        if (ML_AT(1200) || ML_AT(3200)) ml_press(wv, c, a, ML_LK);
        if (ML_AT(4400) || ML_AT(6200)) ml_press(wv, c, a, ML_LH);
        break;
    case 3:                                      /* drums by hand, then a FILL */
        if (first) ml_lscene(w, c, a, 0);
        a->icon(MII_TOP);
        if (ML_AT(700)) { ml_top(wv, c, a, 0); a->label(ML_KINDS[MLK_KICK]); }
        if (ML_AT(1300)) { ml_top(wv, c, a, 3); a->label(ML_KINDS[MLK_OPEN]); }
        if (ML_AT(1900)) { ml_top(wv, c, a, 4); a->label(ML_KINDS[MLK_CLAP]); }
        if (ML_AT(2500)) { ml_top(wv, c, a, 6); a->label(ML_KINDS[MLK_BELL]); }
        if (ML_AT(3400)) { ml_top(wv, c, a, 7); a->label("FILL"); }
        break;
    case 4:                                      /* EDIT: the empty track 13 made a BELL on the cog FIVE, tuned, given a part
                                                    (no labels: the hub spells the track in hand out) */
        if (first) { ml_lscene(w, c, a, 0); a->open(1, 0, 0); r->hand = 1u << ML_LK; }
        a->icon(c->t < 1200 ? MII_BTN + MMB_EDIT : c->t < 2000 ? MII_LOW : c->t < 3200 ? MII_K1 : c->t < 4400 ? MII_K2
              : c->t < 5600 ? MII_K3 : c->t < 7000 ? MII_K4 : MII_BTN + MMB_PLAY);
        if (ML_AT(1300)) r->hand = 1u << ML_LE;
        if (ML_AT(2100)) { r->p[ML_LE].what = MLK_BELL; r->p[ML_LE].size = 0; r->p[ML_LE].qual = 0; a->strike(ML_LE, 150); }
        if (ML_AT(3300)) r->p[ML_LE].size = 6;
        if (ML_AT(4500) || ML_AT(5000)) { r->p[ML_LE].note = (uint8_t)(r->p[ML_LE].note + 2); a->strike(ML_LE, 150); }
        if (ML_AT(5700)) r->p[ML_LE].qual = 3;
        if (ML_AT(7100)) { r->run = 1; a->ui(72); }
        break;
    case 5:                                      /* PEGS down, up into ghost teeth, back; then SWING */
        if (first) ml_lscene(w, c, a, 0);
        a->icon(c->t < 4300 ? MII_K4 : MII_K3);
        if (ML_AT(900)) r->k[3] = 1;
        if (ML_AT(2300)) r->k[3] = 8;
        if (ML_AT(3700)) r->k[3] = 4;
        if (ML_AT(4500)) r->k[2] = 8;
        break;
    case 6:                                      /* TAKING TURNS, and the great wheel set turning: two bars a turn */
        if (first) ml_lscene(w, c, a, 4);
        a->icon(MII_K1);
        if (ML_AT(800)) r->k[0] = 3;
        break;
    case 7:                                      /* SWAP every bar; then HOME */
        if (first) ml_lscene(w, c, a, 0);
        a->icon(c->t < 5800 ? MII_K2 : MII_TOP);
        if (ML_AT(600)) r->k[1] = 4;
        if (ML_AT(6000)) { r->k[1] = 0; ml_top(wv, c, a, 8); a->label("HOME"); }
        break;
    default:                                     /* SPEED, two PRESETS, and THE MILLER */
        if (first) { ml_lscene(w, c, a, 0); r->sq[0] = 0; r->sq[1] = 1; r->sq[2] = 6; r->sq[3] = 3; }
        a->icon(c->t < 2300 ? MII_SELECT : c->t < 5300 ? MII_PRESETS : MII_BTN + MMB_SEQ);
        if (ML_AT(700)) r->sel = 2;
        if (ML_AT(1800)) r->sel = 1;
        if (ML_AT(2500)) { r->preset = MLP_HEAVY; a->label(ML_PRE[MLP_HEAVY]); }
        if (ML_AT(3700)) { r->preset = MLP_SHUFFLE; a->label(ML_PRE[MLP_SHUFFLE]); }
        if (ML_AT(4900)) { r->preset = MLP_MILL; a->label(ML_PRE[MLP_MILL]); }
        if (ML_AT(5500)) { r->seq = 1; a->label("THE MILLER"); }
        break;
    }
}
#undef ML_AT
/* the captions: English, Deutsch, Dansk, Français, Español, Türkçe, Nederlands (ac_text.h L_EN..L_NL). As the firmware's
 * own packs do (firmware/lang/<tag>.po), "KNOB 1" and the names on the screen (TURNS, SWAP, SWING, PEGS, SOUND, RHYTHM,
 * TUNE, PLAYS, the drums' names, EDIT, PLAY, SELECT, PRESETS, SEQ, HOME, FILL) stay as the FM-1 and the screen say them */
static const mi_step_t ML_STEPS[9] = {
    {8000, {"THE DRUM MILL: EACH KEY OF THE BOTTOM ROW IS A DRUM TRACK, A DRUM WITH A COG OVER IT. THE COG TURNS ONCE A BAR, AND EVERY TOOTH THAT COMES ROUND STRIKES THE DRUM.",
     "THE DRUM MILL: JEDE TASTE DER UNTEREN REIHE IST EINE TROMMELSPUR, EINE TROMMEL MIT EINEM ZAHNRAD DARÜBER. DAS RAD DREHT SICH EINMAL PRO TAKT, UND JEDER ZAHN, DER VORBEIKOMMT, SCHLÄGT DIE TROMMEL.",
     "THE DRUM MILL: HVER TANGENT I NEDERSTE RÆKKE ER ET TROMMESPOR, EN TROMME MED ET TANDHJUL OVER SIG. HJULET DREJER ÉN GANG PR. TAKT, OG HVER TAND, DER KOMMER FORBI, SLÅR PÅ TROMMEN.",
     "THE DRUM MILL : CHAQUE TOUCHE DU BAS EST UNE PISTE DE BATTERIE, UN TAMBOUR SOUS UNE ROUE DENTÉE. LA ROUE FAIT UN TOUR PAR MESURE, ET CHAQUE DENT QUI PASSE FRAPPE LE TAMBOUR.",
     "THE DRUM MILL: CADA TECLA DE LA FILA DE ABAJO ES UNA PISTA DE BATERÍA, UN TAMBOR CON UNA RUEDA DENTADA ENCIMA. LA RUEDA GIRA UNA VEZ POR COMPÁS, Y CADA DIENTE QUE PASA GOLPEA EL TAMBOR.",
     "THE DRUM MILL: ALT SIRADAKİ HER TUŞ BİR DAVUL KANALIDIR, ÜSTÜNDE ÇARK OLAN BİR DAVUL. ÇARK HER ÖLÇÜDE BİR KEZ DÖNER VE GELEN HER DİŞ DAVULA VURUR.",
     "THE DRUM MILL: ELKE TOETS VAN DE ONDERSTE RIJ IS EEN DRUMSPOOR, EEN TROMMEL MET EEN TANDWIEL EROVER. HET WIEL DRAAIT ÉÉN KEER PER MAAT, EN ELKE TAND DIE LANGSKOMT SLAAT OP DE TROMMEL."}, 0},
    {8500, {"THE TEETH ARE THE RHYTHM. LISTEN TO ONE TRACK AT A TIME: THE KICK'S COG HAS FOUR TEETH, THE SNARE'S TWO, THE HAT'S EIGHT. A TOOTH IS A HIT.",
     "DIE ZÄHNE SIND DER RHYTHMUS. HÖR EINE SPUR NACH DER ANDEREN: DAS RAD DER KICK HAT VIER ZÄHNE, DAS DER SNARE ZWEI, DAS DER HAT ACHT. EIN ZAHN IST EIN SCHLAG.",
     "TÆNDERNE ER RYTMEN. LYT TIL ÉT SPOR AD GANGEN: KICKENS HJUL HAR FIRE TÆNDER, SNARENS TO, HATTENS OTTE. EN TAND ER ET SLAG.",
     "LES DENTS SONT LE RYTHME. ÉCOUTE UNE PISTE À LA FOIS : LA ROUE DU KICK A QUATRE DENTS, CELLE DE LA SNARE DEUX, CELLE DU HAT HUIT. UNE DENT, UN COUP.",
     "LOS DIENTES SON EL RITMO. ESCUCHA UNA PISTA CADA VEZ: LA RUEDA DEL KICK TIENE CUATRO DIENTES, LA DEL SNARE DOS, LA DEL HAT OCHO. UN DIENTE ES UN GOLPE.",
     "DİŞLER RİTİMDİR. KANALLARI TEK TEK DİNLE: KICK'İN ÇARKINDA DÖRT DİŞ VAR, SNARE'İNKİNDE İKİ, HAT'İNKİNDE SEKİZ. HER DİŞ BİR VURUŞTUR.",
     "DE TANDEN ZIJN HET RITME. LUISTER NAAR ÉÉN SPOOR TEGELIJK: HET WIEL VAN DE KICK HEEFT VIER TANDEN, DAT VAN DE SNARE TWEE, DAT VAN DE HAT ACHT. EEN TAND IS EEN SLAG."}, 0},
    {7500, {"A KEY OF THE BOTTOM ROW LIFTS ITS TRACK'S COG OFF THE DRUM, AND THAT TRACK GOES QUIET. THE SAME KEY SETS THE COG DOWN AGAIN, AND IT PLAYS ON.",
     "EINE TASTE DER UNTEREN REIHE HEBT DAS RAD IHRER SPUR VON DER TROMMEL, UND DIE SPUR SCHWEIGT. DIESELBE TASTE SETZT DAS RAD WIEDER AUF, UND ES SPIELT WEITER.",
     "EN TANGENT I NEDERSTE RÆKKE LØFTER SPORETS HJUL AF TROMMEN, OG SPORET TIER. SAMME TANGENT SÆTTER HJULET NED IGEN, OG DET SPILLER VIDERE.",
     "UNE TOUCHE DU BAS SOULÈVE LA ROUE DE SA PISTE, ET LA PISTE SE TAIT. LA MÊME TOUCHE REPOSE LA ROUE SUR LE TAMBOUR, ET ELLE REJOUE.",
     "UNA TECLA DE ABAJO LEVANTA DEL TAMBOR LA RUEDA DE SU PISTA, Y ESA PISTA CALLA. LA MISMA TECLA VUELVE A BAJAR LA RUEDA, Y SIGUE SONANDO.",
     "ALT SIRADAKİ BİR TUŞ, KANALININ ÇARKINI DAVULDAN KALDIRIR VE O KANAL SUSAR. AYNI TUŞ ÇARKI GERİ İNDİRİR, KANAL YENİDEN ÇALAR.",
     "EEN TOETS VAN DE ONDERSTE RIJ TILT HET WIEL VAN ZIJN SPOOR VAN DE TROMMEL, EN DAT SPOOR ZWIJGT. DEZELFDE TOETS ZET HET WIEL WEER NEER, EN HET SPEELT VERDER."}, 0},
    {7500, {"THE TOP ROW: KEYS 1 TO 7 PLAY A DRUM BY HAND. KEY 8 IS A FILL TO THE END OF THE BAR. 9 IS HOME, 10 SETS EVERY COG DOWN, 11 LIFTS THEM ALL.",
     "DIE OBERE REIHE: TASTE 1 BIS 7 SPIELEN EINE TROMMEL VON HAND. TASTE 8 IST EIN FILL BIS ZUM ENDE DES TAKTS. 9 IST HOME, 10 SETZT ALLE RÄDER AUF, 11 HEBT SIE ALLE.",
     "ØVERSTE RÆKKE: TANGENT 1 TIL 7 SPILLER PÅ EN TROMME MED HÅNDEN. TANGENT 8 ER ET FILL TIL TAKTENS SLUTNING. 9 ER HOME, 10 SÆTTER ALLE HJUL NED, 11 LØFTER DEM ALLE.",
     "LA RANGÉE DU HAUT : LES TOUCHES 1 À 7 JOUENT UN TAMBOUR À LA MAIN. LA 8 EST UN FILL JUSQU'À LA FIN DE LA MESURE. 9 EST HOME, 10 POSE TOUTES LES ROUES, 11 LES SOULÈVE TOUTES.",
     "LA FILA DE ARRIBA: LAS TECLAS 1 A 7 TOCAN UN TAMBOR A MANO. LA 8 ES UN FILL HASTA EL FINAL DEL COMPÁS. LA 9 ES HOME, LA 10 BAJA TODAS LAS RUEDAS, LA 11 LAS LEVANTA TODAS.",
     "ÜST SIRA: 1-7 ARASI TUŞLAR BİR DAVULU ELLE ÇALAR. 8. TUŞ ÖLÇÜNÜN SONUNA DEK BİR FILL'DİR. 9 HOME'DUR, 10 BÜTÜN ÇARKLARI İNDİRİR, 11 HEPSİNİ KALDIRIR.",
     "DE BOVENSTE RIJ: TOETS 1 TOT 7 SPELEN EEN TROMMEL MET DE HAND. TOETS 8 IS EEN FILL TOT HET EIND VAN DE MAAT. 9 IS HOME, 10 ZET ALLE WIELEN NEER, 11 TILT ZE ALLEMAAL."}, 0},
    {9000, {"EDIT OPENS THE MILL. HOLD A TRACK'S KEY, THEN: KNOB 1 SOUND, KNOB 2 RHYTHM (ITS COG), KNOB 3 TUNE, KNOB 4 PLAYS (ITS PART OF THE GREAT WHEEL'S TURN). PLAY: HEAR IT WHILE OPEN.",
     "EDIT ÖFFNET DIE MÜHLE. HALTE DIE TASTE EINER SPUR, DANN: KNOB 1 SOUND, KNOB 2 RHYTHM (IHR RAD), KNOB 3 TUNE, KNOB 4 PLAYS (IHR TEIL DER RUNDE DES GROSSEN RADS). PLAY: HÖREN, WÄHREND ES OFFEN IST.",
     "EDIT ÅBNER MØLLEN. HOLD ET SPORS TANGENT, SÅ: KNOB 1 SOUND, KNOB 2 RHYTHM (DETS HJUL), KNOB 3 TUNE, KNOB 4 PLAYS (DETS DEL AF DET STORE HJULS OMGANG). PLAY: HØR DET, MENS DET ER ÅBENT.",
     "EDIT OUVRE LE MOULIN. TIENS LA TOUCHE D'UNE PISTE, PUIS : KNOB 1 SOUND, KNOB 2 RHYTHM (SA ROUE), KNOB 3 TUNE, KNOB 4 PLAYS (SA PART DU TOUR DE LA GRANDE ROUE). PLAY : ÉCOUTE, TOUJOURS OUVERT.",
     "EDIT ABRE EL MOLINO. MANTÉN LA TECLA DE UNA PISTA, Y LUEGO: KNOB 1 SOUND, KNOB 2 RHYTHM (SU RUEDA), KNOB 3 TUNE, KNOB 4 PLAYS (SU PARTE DE LA VUELTA DE LA GRAN RUEDA). PLAY: ESCUCHA CON TODO ABIERTO.",
     "EDIT DEĞİRMENİ AÇAR. BİR KANALIN TUŞUNU TUT, SONRA: KNOB 1 SOUND, KNOB 2 RHYTHM (ÇARKI), KNOB 3 TUNE, KNOB 4 PLAYS (BÜYÜK ÇARKIN TURUNDAKİ PAYI). PLAY: AÇIKKEN DİNLE.",
     "EDIT OPENT DE MOLEN. HOUD DE TOETS VAN EEN SPOOR VAST, DAN: KNOB 1 SOUND, KNOB 2 RHYTHM (ZIJN WIEL), KNOB 3 TUNE, KNOB 4 PLAYS (ZIJN DEEL VAN DE RONDE VAN HET GROTE WIEL). PLAY: LUISTER TERWIJL HET OPEN IS."}, 0},
    {8500, {"KNOB 4 PEGS: UNDER THE MIDDLE THE COGS LOSE TEETH, THE WEAK ONES FIRST; OVER IT, SOFT GHOST TEETH GROW. KNOB 3 SWING: EVERY SECOND SIXTEENTH COMES LATE.",
     "KNOB 4 PEGS: UNTER DER MITTE VERLIEREN DIE RÄDER ZÄHNE, DIE SCHWACHEN ZUERST; DARÜBER WACHSEN LEISE GEISTERZÄHNE. KNOB 3 SWING: JEDES ZWEITE SECHZEHNTEL KOMMT SPÄTER.",
     "KNOB 4 PEGS: UNDER MIDTEN MISTER HJULENE TÆNDER, DE SVAGE FØRST; OVER DEN VOKSER DER BLØDE SPØGELSESTÆNDER FREM. KNOB 3 SWING: HVER ANDEN SEKSTENDEDEL KOMMER SENT.",
     "KNOB 4 PEGS : SOUS LE MILIEU, LES ROUES PERDENT DES DENTS, LES FAIBLES D'ABORD ; AU-DESSUS POUSSENT DE DOUCES DENTS FANTÔMES. KNOB 3 SWING : UNE DOUBLE-CROCHE SUR DEUX ARRIVE EN RETARD.",
     "KNOB 4 PEGS: POR DEBAJO DEL CENTRO LAS RUEDAS PIERDEN DIENTES, LOS DÉBILES PRIMERO; POR ENCIMA CRECEN SUAVES DIENTES FANTASMA. KNOB 3 SWING: UNA SEMICORCHEA DE CADA DOS LLEGA TARDE.",
     "KNOB 4 PEGS: ORTANIN ALTINDA ÇARKLAR DİŞ KAYBEDER, ÖNCE ZAYIF OLANLAR; ÜSTÜNDE YUMUŞAK HAYALET DİŞLER ÇIKAR. KNOB 3 SWING: HER İKİNCİ ONALTILIK GEÇ GELİR.",
     "KNOB 4 PEGS: ONDER HET MIDDEN VERLIEZEN DE WIELEN TANDEN, DE ZWAKKE EERST; ERBOVEN GROEIEN ZACHTE SPOOKTANDEN. KNOB 3 SWING: ELKE TWEEDE ZESTIENDE KOMT LAAT."}, 0},
    {9000, {"KNOB 1 TURNS THE GREAT WHEEL IN THE MIDDLE. EACH TRACK PLAYS ONLY IN ITS OWN PART OF THE TURN (PLAYS, IN EDIT), SO TRACKS COME IN, DROP OUT AND TAKE TURNS.",
     "KNOB 1 TURNS DREHT DAS GROSSE RAD IN DER MITTE. JEDE SPUR SPIELT NUR IN IHREM TEIL DER RUNDE (PLAYS, IN EDIT): SPUREN KOMMEN, GEHEN UND WECHSELN SICH AB.",
     "KNOB 1 TURNS DREJER DET STORE HJUL I MIDTEN. HVERT SPOR SPILLER KUN I SIN DEL AF OMGANGEN (PLAYS, I EDIT), SÅ SPOR KOMMER IND, FALDER UD OG SKIFTES.",
     "KNOB 1 TURNS FAIT TOURNER LA GRANDE ROUE DU MILIEU. CHAQUE PISTE NE JOUE QUE DANS SA PART DU TOUR (PLAYS, DANS EDIT) : LES PISTES ENTRENT, SORTENT ET SE RELAIENT.",
     "KNOB 1 TURNS HACE GIRAR LA GRAN RUEDA DEL CENTRO. CADA PISTA SOLO SUENA EN SU PARTE DE LA VUELTA (PLAYS, EN EDIT): LAS PISTAS ENTRAN, SALEN Y SE TURNAN.",
     "KNOB 1 TURNS ORTADAKİ BÜYÜK ÇARKI DÖNDÜRÜR. HER KANAL YALNIZCA TURUN KENDİ PAYINDA ÇALAR (EDIT'TE PLAYS): KANALLAR GİRER, ÇIKAR, SIRAYLA ÇALAR.",
     "KNOB 1 TURNS DRAAIT HET GROTE WIEL IN HET MIDDEN. ELK SPOOR SPEELT ALLEEN IN ZIJN DEEL VAN DE RONDE (PLAYS, IN EDIT): SPOREN KOMEN ERIN, VALLEN WEG EN WISSELEN ELKAAR AF."}, 0},
    {9000, {"KNOB 2 SWAP: EVERY FEW BARS THE COGS RIDE ON TO THE NEXT DRUM, SO EACH RHYTHM IS PLAYED BY ANOTHER SOUND. TOP KEY 9, HOME, SENDS EVERY COG BACK TO ITS OWN DRUM.",
     "KNOB 2 SWAP: ALLE PAAR TAKTE FAHREN DIE RÄDER ZUR NÄCHSTEN TROMMEL, SO SPIELT EIN ANDERER SOUND JEDEN RHYTHMUS. OBERE TASTE 9, HOME, SCHICKT JEDES RAD ZURÜCK ZU SEINER TROMMEL.",
     "KNOB 2 SWAP: MED FÅ TAKTERS MELLEMRUM KØRER HJULENE VIDERE TIL NÆSTE TROMME, SÅ HVER RYTME SPILLES AF EN ANDEN LYD. ØVERSTE TANGENT 9, HOME, SENDER HVERT HJUL HJEM TIL SIN EGEN TROMME.",
     "KNOB 2 SWAP : TOUTES LES QUELQUES MESURES, LES ROUES PASSENT AU TAMBOUR SUIVANT, ET CHAQUE RYTHME CHANGE DE SON. LA TOUCHE 9 DU HAUT, HOME, RENVOIE CHAQUE ROUE À SON TAMBOUR.",
     "KNOB 2 SWAP: CADA POCOS COMPASES LAS RUEDAS PASAN AL TAMBOR SIGUIENTE, Y CADA RITMO LO TOCA OTRO SONIDO. LA TECLA 9 DE ARRIBA, HOME, DEVUELVE CADA RUEDA A SU TAMBOR.",
     "KNOB 2 SWAP: BİRKAÇ ÖLÇÜDE BİR ÇARKLAR SONRAKİ DAVULA GEÇER, BÖYLECE HER RİTMİ BAŞKA BİR SES ÇALAR. ÜST SIRADA 9. TUŞ, HOME, HER ÇARKI KENDİ DAVULUNA GERİ GÖNDERİR.",
     "KNOB 2 SWAP: OM DE PAAR MATEN RIJDEN DE WIELEN DOOR NAAR DE VOLGENDE TROMMEL, ZODAT ELK RITME DOOR EEN ANDER GELUID KLINKT. BOVENSTE TOETS 9, HOME, STUURT ELK WIEL TERUG NAAR ZIJN EIGEN TROMMEL."}, 0},
    {9000, {"SELECT: HOW FAST THE COGS TURN. PRESETS: HOW THE TEETH STRIKE. SEQ WAKES THE MILLER: HE WALKS ROUND AND GIVES A TRACK A PUSH, A HARD HIT AND A ROLL. NOW YOU!",
     "SELECT: WIE SCHNELL DIE RÄDER DREHEN. PRESETS: WIE DIE ZÄHNE SCHLAGEN. SEQ WECKT DEN MÜLLER: ER GEHT RUNDUM UND GIBT EINER SPUR EINEN STOSS, EINEN HARTEN SCHLAG UND EINEN WIRBEL. JETZT DU!",
     "SELECT: HVOR HURTIGT HJULENE DREJER. PRESETS: HVORDAN TÆNDERNE SLÅR. SEQ VÆKKER MØLLEREN: HAN GÅR RUNDT OG GIVER ET SPOR ET PUF, ET HÅRDT SLAG OG EN HVIRVEL. NU ER DET DIG!",
     "SELECT : LA VITESSE DES ROUES. PRESETS : LA FAÇON DONT LES DENTS FRAPPENT. SEQ RÉVEILLE LE MEUNIER : IL FAIT LE TOUR ET POUSSE UNE PISTE, UN COUP FORT PUIS UN ROULEMENT. À TOI !",
     "SELECT: LO RÁPIDO QUE GIRAN LAS RUEDAS. PRESETS: CÓMO GOLPEAN LOS DIENTES. SEQ DESPIERTA AL MOLINERO: DA VUELTAS Y EMPUJA UNA PISTA, UN GOLPE FUERTE Y UN REDOBLE. ¡TE TOCA!",
     "SELECT: ÇARKLARIN DÖNÜŞ HIZI. PRESETS: DİŞLERİN NASIL VURDUĞU. SEQ DEĞİRMENCİYİ UYANDIRIR: DOLAŞIR VE BİR KANALI İTER, SERT BİR VURUŞ, ARDINDAN BİR RULO. ŞİMDİ SEN!",
     "SELECT: HOE SNEL DE WIELEN DRAAIEN. PRESETS: HOE DE TANDEN SLAAN. SEQ WEKT DE MOLENAAR: HIJ LOOPT ROND EN GEEFT EEN SPOOR EEN DUW, EEN HARDE SLAG EN EEN ROFFEL. NU JIJ!"}, 0},
};
/* HOME held: the lesson in topics (their names in English, as every instrument's are: ac_rtutor.h) */
static const mi_topic_t ML_TOPICS[7] = {{"DRUMS, COGS, TEETH", 0, 2}, {"THE TWO ROWS", 2, 2}, {"EDIT: A TRACK", 4, 1}, {"PEGS AND SWING", 5, 1},
                                        {"TURNS: GREAT WHEEL", 6, 1}, {"SWAP AND HOME", 7, 1}, {"SEQ: THE MILLER", 8, 1}};

MI_INSTRUMENT(mill) = {
#if AC_WINTER
    MI_MAGIC, 4u, sizeof(ml_t), 23, 101, 0, 0,   /* (the winter skin's file: main's version and 100, docs/WINTER.md) */
#else
    MI_MAGIC, 4u, sizeof(ml_t), 23, 1, 0, 0,     /* MI_API 4 (EDIT's words); its number (23 is THE DRUM MILL), its version */
#endif
    "THE DRUM MILL", "MILL", "DM",
    {"TURNS", "SWAP", "SWING", "PEGS"}, {6, 4, 8, 8}, {0, 0, 0, 4}, {0, 0, 0, 1},
    "SPEED", 2, 1, MLK_N, MLP_N,
    "SEQ: THE MILLER", {"TRACK", "EVERY", "FORCE", "ROLL"}, {15, 3, 8, 8}, {0, 2, 4, 2},
    ML_KINDS, ML_SND, ML_PRE, ML_ALGOS, 6, 9, 7, 0, ML_STEPS, ML_TOPICS,
    ml_init, ml_step, ml_draw, ml_small, ml_key, ml_top, ml_layout, ml_play, ml_voice, ml_lesson,
    ML_EDN, ML_RN, ML_WN,
};
