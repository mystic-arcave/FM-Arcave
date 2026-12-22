/* SPDX-License-Identifier: GPL-3.0-only */
/* MOTH LANTERN: an instrument for FM-ARCAVE's music room that is LOADED into a place of the room, not built into the
 * firmware (firmware/src/arcave/mi.h; docs/MACHINES.md). Number 25, version 2, for MI_API 4 (EDIT in its own words,
 * and a held note's slow swell started where the instrument asks). Its world, its picture, its keys and its voices
 * are the third preview Ben approved on 2026-12-02 (docs/music-room-proposals/drones/proto/moths3.c), unchanged in
 * what a player sees and hears but for two things the preview could not do (the light's swell now in step with the
 * sound's, and CANDLE as loud as the other kinds) and its lesson.
 *
 * Ben, 2026-12-02: "different lantern types which each have a different sound ... the top row of keys should
 * determine how many moths there are, and the moths are determining how high or low ... the last top key is the one
 * that sends the bat ... in the edit screen ... what kind of chord it will play ... the glow of the lantern slowly
 * pulsed with the slow oscillations of the sound"; no harsh high tones; one moth sings ONE note of the chord.
 *
 * Sixteen lanterns hang in a cave. A LANTERN IS A NOTE, A SOUND AND A CHORD: its kind is its sound (six kinds), and
 * EDIT gives it a chord. A key lights it. A MOTH SINGS WHILE IT IS IN A LANTERN'S LIGHT: the first one there takes the
 * chord's first note, the next one the next, so a chord fills as moths arrive. A BIG moth sings its note an octave
 * down, a SMALL one an octave up. The light's soft edge is the envelope: a moth's flight in is the attack.
 *
 *   bottom row      the sixteen lanterns: lit while the key is held (PRESETS WHILE HELD), or a press lights it and the
 *                   next puts it out (STAY LIT)
 *   top row 1-5     the five BIG moths, a key each: awake or asleep under the roof
 *   top row 6-10    the five SMALL moths
 *   top row 11      THE BAT: comes through once. Every moth near its path flees into the dark
 *   KNOB 1 GLOW     how far the lanterns' light reaches
 *   KNOB 2 EDGE     how soft the light's edge is: hard, a note is there at once; soft, it swells
 *   KNOB 3 PULSE    how deep the slow swell of each lantern's sound is. Its light swells with it, in step
 *   KNOB 4 WIND     a draught through the cave (the middle is still)
 *   EDIT, a lantern's key: KNOB 1 KIND (its sound), KNOB 2 LIGHT (its size), KNOB 3 NOTE, KNOB 4 CHORD: ONE NOTE,
 *                   FIFTH, OCTAVE, TRIAD, SUS, SEVENTH, OPEN, NINTH, heard at once, taken from the room's scale
 *   SEQ             THE MOON: a beam that crosses the cave by itself and lights the lanterns it falls on. Held:
 *                   KNOB 1 PACE (4, 8, 16, 32 bars a crossing), KNOB 2 WIDTH
 *   SELECT          SLEEP: how long a moth stays in a light before it has had enough
 *   PRESETS         the lanterns: WHILE HELD, or STAY LIT
 *   PLAY            night, or day (by day the moths sleep under the roof)
 *
 * Six moths sing at once at most: the room holds eight held oscillators (RHO_OSC in ac_room.h) and every voice here
 * is one. When six sing, a newcomer waits; it may take the place of one in a lantern that has two more singers than
 * its own. The room lets a held note go after 20 s: a moth that has sung that long lets go and asks again.
 *
 * The swell: every voice sways its level at its kind's pace (MH_RATE), as deep as PULSE says, and the light is drawn
 * from the same sine. Each lantern's swell is counted from the moment its first singer began (on_ms), and every note
 * held there asks the synth to start its sway at that point of the turn (a->move with a delay below 0, MI_API 4), so
 * light and sound rise and sink together. A firmware older than that starts the sway where it likes: the pace is the
 * same, the step is not.
 *
 * Playing together (friends in one room, ac_roomnet.h): every FM-1 runs the cave itself with the same layout and
 * knobs, and the keys of both rows reach the friends as presses. The moths' flights are each FM-1's own chance, so
 * which moth sings where can differ between friends; which moths are awake is toggled by a press, so a friend who
 * came in later can have it the other way round. Neither is kept in the save.
 *
 * The rules of a loaded instrument, all kept here: no variables of its own (its world is the mh_t it is handed, its
 * tables are const), nothing of the firmware's by name (everything through a and c), no C library, whole numbers
 * only, and no 64-bit division (a library call on the FM-1's CPU). */
#include "../src/arcave/mi.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the instrument as main has it */
#endif
#if AC_WINTER
#include "wn_mi.h"
#endif
/* (tests: the host build that stands the lantern in a place, INSID=25 tests/run_arcave.sh, writes what it does to the
   log as "RH MOTH ..." lines, the preview's trace; the FM-1's file has none of it) */
#if defined AC_TEST_INSID && !defined MM_MODULE
extern int printf(const char *, ...);
#define MH_T(...) printf(__VA_ARGS__)
#else
#define MH_T(...) ((void)0)
#endif

#define MH_N MI_NPART
#define MH_NM 10
#define MH_MAX 6
#define MH_ROOF 20
#define MH_FLOOR 184
enum { MHK_NONE, MHK_CAP, MHK_PAPER, MHK_GLASS, MHK_CANDLE, MHK_JAR, MHK_MOON, MHK_N };
static const uint8_t MH_LY[MH_N] = {78, 108, 64, 128, 92, 58, 116, 74, 134, 84, 60, 120, 96, 68, 126, 82};
#define MH_LX(i) (15 + (i) * 14)
static const uint16_t MH_ATT[8] = {40, 120, 260, 480, 800, 1200, 1600, 2000};      /* a hold's `size`: its attack, ms */
static const uint16_t MH_REL[8] = {300, 700, 1300, 2200, 3400, 4800, 6400, 8000};  /* a hold's `qual`: its release, ms */
static const uint16_t MH_BARS[4] = {4, 8, 16, 32};
/* a chord: its notes above the lantern's own, in HALF semitones, each taken at the nearest step of the room's scale
   (7 is a third, minor or major as the scale has it; 21 a seventh; 31 a tenth) */
static const uint8_t MH_CH[8][4] = {{0, 0, 0, 0}, {0, 14, 0, 0}, {0, 24, 0, 0}, {0, 7, 14, 0}, {0, 10, 14, 0}, {0, 7, 14, 21}, {0, 14, 31, 0}, {0, 7, 14, 28}};
static const uint8_t MH_CN[8] = {1, 2, 2, 3, 3, 4, 3, 4};
static const char *const MH_CNAME[8] = {"ONE NOTE", "FIFTH", "OCTAVE", "TRIAD", "SUS", "SEVENTH", "OPEN", "NINTH"};
static const uint8_t MH_RATE[MHK_N] = {3, 3, 2, 5, 7, 4, 1};     /* each kind's slow swell, tenths of a hertz */

typedef struct {
    int32_t x, y, hd;                            /* Q8 px; its heading, 65536 a turn */
    uint16_t lit_n, away;
    uint8_t st, lamp, voice, deg, tone, spare[3];   /* st: 0 not singing, 1 singing, 3 in a light but silent; lamp + 1; what it holds */
} mh_moth_t;
typedef struct {
    mh_moth_t m[MH_NM];
    uint32_t on_ms[MH_N], ed_sig;                /* when a lantern's first singer began: its swell is counted from there */
    uint8_t lit[MH_N], key[MH_N], latch[MH_N], cnt[MH_N];
    int32_t bat_x, moon_x, pan;
    uint16_t awake;
    uint8_t inited, spare;
    uint16_t vph;                                /* 1 + the swell's point (256 a turn) for the note being held now; 0: none */
    /* the lesson: the room gives back the instrument as the player left it (its layout, its laws), but not the cave's own
       world, so what the lesson does to that (moths woken or sent to sleep, lanterns left lit) is undone here, from
       what the player had when it began, once the lesson has not been heard from for a while */
    uint8_t les, les_latch[MH_N];
    uint16_t les_awake;
    uint32_t les_sum, les_ms;
} mh_t;

static const char *const MH_KINDS[MHK_N] = {"NOTHING", "GLOW-CAP", "PAPER LAMP", "GLASS LAMP", "CANDLE", "FIREFLY JAR", "MOON LAMP"};
static const char *const MH_SOUND[MHK_N] = {"", "CHOIR", "STRINGS", "GLASS", "FLUTE", "HUM", "PURE"};
static const uint8_t MH_SND[MHK_N] = {MI_SILENT, MI_SILENT, MI_SILENT, MI_SILENT, MI_SILENT, MI_SILENT, MI_SILENT};
static const char *const MH_LAMPS[2] = {"WHILE HELD", "STAY LIT"};
static const char *const MH_ALGOS[3] = {"YOUR OWN", "THE CAVE", "ALL CHORDS"};
static const char *const MH_EDN[4] = {"KIND", "LIGHT", "NOTE", "CHORD"};   /* (MI_API 4) EDIT's KNOB 1-4 */

static int32_t mh_abs(int32_t v) { return v < 0 ? -v : v; }
static int32_t mh_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int mh_idx(const uint16_t *t, int32_t ms) { int i = 0; while (i < 7 && t[i] < ms) i++; return i; }
static int mh_awake(const mh_t *w, int i) { return w->awake >> i & 1; }
static int mh_small(int i) { return i >= 5; }
/* a lantern's full light and its edge, px */
static int32_t mh_r(const mi_ctx_t *c, int i)
{
    int32_t v = 9 + c->k[0] * 20 / 128 + c->r->p[i].size, k = c->r->p[i].what;
    return k == MHK_CANDLE ? v * 3 / 4 : k == MHK_MOON || k == MHK_PAPER ? v * 9 / 8 : v;
}
static int32_t mh_e(const mi_ctx_t *c, int i)
{
    int32_t v = 3 + c->k[1] * 40 / 128, k = c->r->p[i].what;
    return k == MHK_GLASS ? 2 + v / 2 : k == MHK_CAP || k == MHK_MOON ? v * 3 / 2 : v;
}
static mm_col_t mh_lcol(int kind)
{
    return kind == MHK_PAPER ? MM_RGB(255, 140, 110) : kind == MHK_GLASS ? MM_RGB(165, 232, 255) : kind == MHK_CANDLE ? MM_RGB(255, 186, 90)
         : kind == MHK_JAR ? MM_RGB(188, 255, 140) : kind == MHK_MOON ? MM_RGB(214, 204, 255) : MM_RGB(255, 216, 136);
}
/* a note of a lantern's chord, as a step of the room's scale */
static int mh_deg(const mi_api_t *a, int deg, int half)
{
    int k, best = 0, bd = 1000, base = a->note(deg);
    if (!half) return deg;
    for (k = 1; k <= 12; k++) { int d = mh_abs((a->note(deg + k) - base) * 2 - half); if (d < bd) { bd = d; best = k; } }
    return deg + best;
}
/* a moth's note as it sounds: big an octave down, small an octave up, and never in the piercing top */
static int32_t mh_pitch(const mi_api_t *a, int deg, int small)
{
    int32_t n = a->note(deg) + (small ? 12 : -12);
    while (n > 81) n -= 12;
    while (n < 33) n += 12;
    return n;
}
/* where lantern i's slow swell stands, 256 a turn: counted from when its first singer began, at its kind's pace */
static uint32_t mh_turn(const mh_t *w, const mi_ctx_t *c, int i)
{
    return (uint32_t)(c->ms - w->on_ms[i]) % 100000u * MH_RATE[c->r->p[i].what] * 256u / 10000u;   /* (a whole number of turns in 100 s at every pace) */
}

static void mh_init(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    mh_t *w = (mh_t *)wv;
    int i;
    if (w->inited) return;
    for (i = 0; i < MH_NM; i++) {
        uint32_t h = a->hash((uint32_t)i * 2654435761u + 5u);
        w->m[i].x = (int32_t)(20 + i * 22) << 8; w->m[i].y = (int32_t)(150 + h % 30) << 8; w->m[i].hd = (int32_t)(h >> 8 & 0xFFFFu);
    }
    w->awake = 0x63;                             /* two big ones and two small ones to begin with */
    w->inited = 1;
    (void)c;
}
static void mh_let(mh_t *w, mi_ctx_t *c, const mi_api_t *a, int i, const char *why)
{
    mh_moth_t *m = &w->m[i];
    if (m->st == 1) {
        a->let(m->voice, m->deg);
        if (w->cnt[m->lamp - 1]) w->cnt[m->lamp - 1]--;
        MH_T("RH MOTH %6u off  moth %2d  lamp %2d  after %5u ms  (%s)\n", (unsigned)c->ms, i + 1, m->lamp, (unsigned)m->lit_n * 10u, why);
    }
    m->st = 0; m->lamp = 0; m->lit_n = 0;
    (void)why;
}
static int mh_lamp_of(const mh_t *w, int moth) { return w->m[moth].lamp - 1; }
/* the layout as a number: the player's is summed when a lesson begins, and the lesson is over when it is back */
static uint32_t mh_sum(const mi_inst_t *r, const mi_api_t *a)
{
    uint32_t h = 0x4D4F5448u;
    int s;
    for (s = 0; s < MH_N; s++) h = a->hash(h ^ ((uint32_t)r->p[s].what | (uint32_t)r->p[s].size << 8 | (uint32_t)r->p[s].note << 16 | (uint32_t)r->p[s].qual << 24));
    return h;
}
/* the lesson is over: a quarter of a second without a frame of it, and the player's own layout back (the room gives it
 * back when the lesson ends; a topic of the firmware's, LFO or FX, plays on the lesson's first scene without a frame of
 * this lesson, and that is not the end). The cave's own world as the player had it: which moths are awake, which
 * lanterns stay lit; no lantern held, no bat */
static void mh_les_end(mh_t *w, mi_ctx_t *c, const mi_api_t *a)
{
    int i;
    if (!w->les || c->ms - w->les_ms < 250u || mh_sum(c->r, a) != w->les_sum) return;
    for (i = 0; i < MH_NM; i++) if (w->m[i].st) mh_let(w, c, a, i, "the lesson is over");
    for (i = 0; i < MH_N; i++) { w->key[i] = 0; w->latch[i] = w->les_latch[i]; }
    w->awake = w->les_awake; w->bat_x = 0; w->les = 0;
    MH_T("RH MOTH %6u lesson over: awake %03x\n", (unsigned)c->ms, (unsigned)w->awake);
}
static void mh_step(void *wv, mi_ctx_t *c, const mi_api_t *a)   /* 10 ms */
{
    mh_t *w = (mh_t *)wv;
    const mi_inst_t *r = c->r;
    int32_t wind = (c->k[3] - 64) * 2, sate0 = (4 + r->sel * 3) * 100, sate, mw = 14 + r->sq[1] * 5;
    int i, j, t, night = r->run;
    uint8_t full[MH_N];
    mh_les_end(w, c, a);
    if (c->edit) {                               /* EDIT: the night stands still, and the lantern in hand is heard: its chord, in its sound */
        uint32_t sig;
        int s = 0;
        for (i = 0; i < MH_NM; i++) if (w->m[i].st) mh_let(w, c, a, i, "EDIT");
        while (s < MH_N - 1 && !(r->hand >> s & 1u)) s++;
        sig = 1u + (uint32_t)s + ((uint32_t)r->p[s].what << 8) + ((uint32_t)r->p[s].note << 12) + ((uint32_t)r->p[s].qual << 20);
        if (sig != w->ed_sig && r->p[s].what) {
            int q = r->p[s].qual & 7;
            w->pan = (MH_LX(s) - 120) * 2 / 3;
            for (t = 0; t < MH_CN[q]; t++) a->hit((r->p[s].what - 1) * 2 + (t > 0), mh_deg(a, r->p[s].note, MH_CH[q][t]), 130, 2, 3);
            MH_T("RH MOTH %6u heard  lamp %2d  %-11s %-8s  chord %s\n", (unsigned)c->ms, s + 1, MH_KINDS[r->p[s].what], MH_SOUND[r->p[s].what], MH_CNAME[q]);
        }
        w->ed_sig = sig;
        return;
    }
    w->ed_sig = 0;
    /* THE MOON, and the lanterns: lit by a key, by staying lit, or by the moon's beam on them */
    if (r->seq) { uint32_t per = 384u * MH_BARS[r->sq[0] & 3u]; w->moon_x = 120 + (112 * a->sin((int32_t)(((c->tq8 >> 8) % per) * 65536u / per)) >> 14); }
    for (i = 0; i < MH_N; i++) {
        int on = night && r->p[i].what && (w->key[i] || w->latch[i] || (r->seq && mh_abs(MH_LX(i) - w->moon_x) < mw));
        int32_t v = w->lit[i] + (on ? 10 : -5);
        if (on && !w->lit[i]) MH_T("RH MOTH %6u lamp %2d lit  %-11s %s%s\n", (unsigned)c->ms, i + 1, MH_KINDS[r->p[i].what], MH_CNAME[r->p[i].qual & 7], w->key[i] || w->latch[i] ? "" : "  (the moon)");
        if (!on && w->lit[i] && v <= 0) MH_T("RH MOTH %6u lamp %2d out\n", (unsigned)c->ms, i + 1);
        w->lit[i] = (uint8_t)mh_clamp(v, 0, 255);
        if (w->lit[i]) c->r->fl[i] = w->lit[i];
    }
    if (w->bat_x) { w->bat_x += 3; if (w->bat_x > 270) w->bat_x = 0; }
    for (i = 0; i < MH_N; i++) { j = w->cnt[i]; w->cnt[i] = 0; full[i] = (uint8_t)j; }
    for (i = 0; i < MH_NM; i++) if (w->m[i].st == 1) w->cnt[w->m[i].lamp - 1]++;
    for (i = 0; i < MH_N; i++) full[i] = w->cnt[i] >= MH_CN[r->p[i].qual & 7];
    for (i = 0; i < MH_NM; i++) {
        mh_moth_t *m = &w->m[i];
        int small = mh_small(i), retry = 0;
        int32_t mx = m->x >> 8, my = m->y >> 8, sp = small ? 84 + 7 * (i - 5) : 54 + 5 * i, vx, vy, best = -1, bs = 1 << 30, dx, dy, d2, turn = 0, in = -1, ine = 0, own = m->st == 1 ? m->lamp - 1 : -1, kept = 0;
        sate = sate0 * (8 + (i * 5) % 6) / 10;   /* (each has had enough at its own time) */
        if (!mh_awake(w, i) || !night) {                       /* asleep, or by day: up under the roof, at its own place */
            if (m->st) mh_let(w, c, a, i, !night ? "day" : "asleep");
            m->away = 0;
            m->y += ((MH_ROOF + 4) * 256 - m->y) / 24; m->x += ((20 + i * 22) * 256 - m->x) / 24;
            continue;
        }
        /* the lit lantern it makes for (one whose chord is not full yet, if there is one near), and the light it is in */
        for (j = 0; j < MH_N; j++) {
            int32_t rr, sc;
            if (w->lit[j] < 90) continue;
            dx = MH_LX(j) - mx; dy = MH_LY[j] - my; d2 = dx * dx + dy * dy; rr = mh_r(c, j) + mh_e(c, j);
            if (j == own) { if (d2 < (rr + 5) * (rr + 5)) { in = j; ine = 0; best = j; kept = 1; } continue; }   /* (the light it sings in keeps it) */
            sc = full[j] ? d2 * 4 + 1 : d2;
            if (!kept && sc < bs) { bs = sc; best = j; }
            if (!kept && d2 < rr * rr && (in < 0 || d2 < ine)) { in = j; ine = d2; }
        }
        d2 = 1 << 30;
        if (best >= 0) { dx = MH_LX(best) - mx; dy = MH_LY[best] - my; d2 = dx * dx + dy * dy; }
        m->hd += (int32_t)(a->rnd() % 3401u) - 1700;
        vx = a->sin(m->hd + 16384); vy = a->sin(m->hd);
        if (m->away) { m->away--; if (best >= 0) turn = ((vx * (MH_LY[best] - my) - vy * (MH_LX(best) - mx)) > 0 ? -1 : 1) * 2400; }
        else if (best >= 0 && d2 < 170 * 170) {
            int32_t rr = mh_r(c, best), ring = 5 + rr * (4 + i % 4) / 10;   /* (each keeps its own distance: they circle the lantern) */
            turn = ((vx * (MH_LY[best] - my) - vy * (MH_LX(best) - mx)) > 0 ? 1 : -1) * (d2 < ring * ring ? -1100 : 1500);
            if (d2 < rr * rr) sp = sp * 2 / 3;                     /* in the full light it dawdles */
        }
        m->hd += turn;
        vx = a->sin(m->hd + 16384); vy = a->sin(m->hd);
        m->x += (vx * sp >> 14) + wind; m->y += vy * sp >> 14;
        if (wind) { if (m->x < 2 << 8) m->x = 237 << 8; if (m->x > 238 << 8) m->x = 3 << 8; }   /* (the draught takes it out one side and in the other) */
        else { if (m->x < 6 << 8) { m->x = 6 << 8; m->hd = 32768 - m->hd; } if (m->x > 234 << 8) { m->x = 234 << 8; m->hd = 32768 - m->hd; } }
        if (m->y < (MH_ROOF + 12) << 8) { m->y = (MH_ROOF + 12) << 8; m->hd = -m->hd; }
        if (m->y > MH_FLOOR << 8) { m->y = MH_FLOOR << 8; m->hd = -m->hd; }
        mx = m->x >> 8; my = m->y >> 8;
        if (w->bat_x && mh_abs(mx - w->bat_x) < 34 && mh_abs(my - 96) < 46) m->away = 300;
        /* its note: in a lantern's light it sings a note of that lantern's chord */
        if (m->st && (in < 0 || in != m->lamp - 1)) mh_let(w, c, a, i, in < 0 ? (m->lamp && w->lit[m->lamp - 1] < 90 ? "the lamp is out" : "out of the light") : "into another light");
        if (m->st) {
            m->lit_n++;
            if (m->st == 1 && m->lit_n > 1800) mh_let(w, c, a, i, "the room's 20 s");
            else if ((int32_t)m->lit_n > sate) m->away = 300;
            else if (m->st == 3 && m->lit_n % 60u == 0u) { m->st = 0; retry = 1; }   /* (silent in a light: it asks again now and then) */
        }
        if (!m->st && in >= 0 && !m->away) {            /* (one that has had enough passes through other lights without a sound) */
            int32_t e = mh_e(c, in), att = e * 2560 / sp, rel = 1000 + e * 2560 * 3 / sp;
            int q = r->p[in].qual & 7, n = 0, old = -1, tone = -1, used, voice, deg, pass, big = 0;
            for (pass = 0; pass < 2 && tone < 0; pass++)   /* the chord's first note nobody sings here; else the first nobody of its own size sings */
                for (t = 0; t < MH_CN[q] && tone < 0; t++) {
                    for (used = 0, j = 0; j < MH_NM; j++) if (w->m[j].st == 1 && w->m[j].lamp == in + 1 && w->m[j].tone == t && (!pass || mh_small(j) == small)) used = 1;
                    if (!used) tone = t;
                }
            m->lamp = (uint8_t)(in + 1); if (!retry) m->lit_n = 0;
            voice = (r->p[in].what - 1) * 2 + small; deg = tone < 0 ? 0 : mh_deg(a, r->p[in].note, MH_CH[q][tone]);
            for (j = 0; j < MH_NM; j++) if (w->m[j].st == 1) {
                n++;
                if (w->m[j].voice == voice && w->m[j].deg == deg) tone = -1;   /* (one voice, one note: the room knows a held sound by the pair) */
            }
            if (tone >= 0 && n >= MH_MAX) {             /* six sing already: it may have the place of one in a lantern that has two more singers than its own. Else it waits */
                for (j = 1; j < MH_N; j++) if (w->cnt[j] > w->cnt[big]) big = j;
                if (w->cnt[big] >= w->cnt[in] + 2) { for (j = 0; j < MH_NM; j++) if (w->m[j].st == 1 && w->m[j].lamp == big + 1 && (old < 0 || w->m[j].lit_n > w->m[old].lit_n)) old = j; }
                if (old < 0) tone = -1;
            }
            if (tone < 0) m->st = 3;
            else {
                if (old >= 0) {
                    a->let(w->m[old].voice, w->m[old].deg);
                    if (w->cnt[mh_lamp_of(w, old)]) w->cnt[mh_lamp_of(w, old)]--;
                    MH_T("RH MOTH %6u way  moth %2d  gives its place away after %u ms\n", (unsigned)c->ms, old + 1, (unsigned)w->m[old].lit_n * 10u);
                    w->m[old].st = 3;
                }
                if (!w->cnt[in]) w->on_ms[in] = c->ms;  /* (the lantern's first singer: its swell starts here) */
                w->cnt[in]++;
                w->pan = (MH_LX(in) - 120) * 2 / 3;
                m->voice = (uint8_t)voice; m->deg = (uint8_t)deg; m->tone = (uint8_t)tone;
                w->vph = (uint16_t)(1u + (mh_turn(w, c, in) & 255u));   /* (its voice starts its sway there) */
                a->hold(voice, deg, 170, mh_idx(MH_ATT, att), mh_idx(MH_REL, rel));
                w->vph = 0;
                m->st = 1;
                MH_T("RH MOTH %6u on   moth %2d %-5s  lamp %2d  %-11s %-8s  %s note %d of %d  midi %d  attack %4d ms  release %4d ms  swell %u\n", (unsigned)c->ms, i + 1, small ? "SMALL" : "BIG",
                     in + 1, MH_KINDS[r->p[in].what], MH_SOUND[r->p[in].what], MH_CNAME[q], tone + 1, MH_CN[q], (int)mh_pitch(a, deg, small), MH_ATT[mh_idx(MH_ATT, att)], MH_REL[mh_idx(MH_REL, rel)], (unsigned)(mh_turn(w, c, in) & 255u));
            }
        }
    }
    {                                            /* (version 2, R3, Ben: the top row's key of each moth lit while it sings in
                                                    a light; the others dark. MI_API 5's a->lights:
                                                    on an older firmware the row stays dark, as in version 1) */
        uint32_t k = 0; int n;
        for (n = 0; n < MH_NM; n++) if (w->m[n].st == 1) k |= 1u << n;
        if (a->api >= 5u) a->lights(k);
    }
}
static void mh_key(void *wv, mi_ctx_t *c, const mi_api_t *a, int i, int vel)   /* a lantern */
{
    mh_t *w = (mh_t *)wv;
    if (c->edit) return;
    if (c->r->preset == 1) { if (vel) { w->latch[i] ^= 1u; a->ui(w->latch[i] ? 84 : 72); } }
    else { w->key[i] = vel > 0; w->latch[i] = 0; if (vel) a->ui(84); }
    MH_T("RH MOTH %6u key %s lamp %d\n", (unsigned)c->ms, vel ? "down" : "up  ", i + 1);
}
static void mh_top(void *wv, mi_ctx_t *c, const mi_api_t *a, int i)
{
    mh_t *w = (mh_t *)wv;
    if (i == 10) { w->bat_x = 1; MH_T("RH MOTH %6u bat\n", (unsigned)c->ms); return; }
    w->awake ^= (uint16_t)(1u << i);
    a->ui(mh_awake(w, i) ? (i < 5 ? 60 : 84) : (i < 5 ? 55 : 79));
    MH_T("RH MOTH %6u %s  moth %2d %s\n", (unsigned)c->ms, mh_awake(w, i) ? "wakes" : "sleeps", i + 1, i < 5 ? "BIG" : "SMALL");
}
static void mh_play(void *wv, mi_ctx_t *c, const mi_api_t *a, int on) { (void)wv; (void)c; a->ui(on ? 72 : 60); }
static void mh_layout(void *wv, mi_ctx_t *c, const mi_api_t *a, int n)
{
    mi_part_t *p = c->r->p;
    static const uint8_t K1[MH_N] = {MHK_CAP, MHK_PAPER, MHK_GLASS, MHK_CAP, MHK_CANDLE, MHK_JAR, MHK_CAP, MHK_MOON, MHK_PAPER, MHK_GLASS, MHK_CAP, MHK_CANDLE, MHK_JAR, MHK_PAPER, MHK_MOON, MHK_CAP};
    static const uint8_t Q2[MH_N] = {3, 1, 6, 3, 2, 4, 5, 1, 3, 7, 3, 1, 4, 6, 2, 3};
    int s;
    (void)wv; (void)a;
    for (s = 0; s < MH_N; s++) { p[s].what = K1[s]; p[s].note = (uint8_t)s; p[s].size = (uint8_t)(1 + (s * 3) % 4); p[s].qual = n == 2 ? Q2[s] : 0; }
    MH_T("RH MOTH %6u layout %d\n", (unsigned)c->ms, n);
}
/* its voices: a lantern kind's sound, big (even) or small (odd). `size` is the attack (MH_ATT), `qual` the release
   (MH_REL). Every one is soft: behind a low-pass, or with little TONE. PULSE is each one's slow swell: a held note
   begun by a moth starts its sway where its lantern's light stands (w->vph), so the two go together */
static void mh_voice(void *wv, mi_ctx_t *c, const mi_api_t *a, int voice, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    const mh_t *w = (const mh_t *)wv;
    int kind = 1 + (voice >> 1) % (MHK_N - 1), small = voice & 1;
    int32_t n = mh_pitch(a, deg, small), att = MH_ATT[size & 7], rel = MH_REL[qual & 7] * 3 / 5, pan = w->pan;   /* (version
                                                    3, Ben 2026-12-14: its sustain and release "a bit too long": each release
                                                    three fifths of its light's, each sustain a little lower) */
    int32_t dp = c->k[2], rate = dp ? MH_RATE[kind] : 0, tr = dp * 120 / 128, fs = dp * 9 / 128, lv,
            del = c->held && w->vph ? -(int32_t)w->vph : 0;   /* (MI_API 4: below 0, the sway starts at -1 - del of 256 a turn) */
    (void)vel;
    if (!c->held) { att = 200; }
    switch (kind) {
    case MHK_CAP:                                /* CHOIR: a voice, OO opening a little */
        a->flt(1, n + 28, 10, 0, 100); a->tone(255, 205, att + 2500, 0); a->move(rate, del, dp ? 4 : 0, tr, fs, 0); a->sus(190, rel);
        lv = small ? 3600 : 10400; a->vo(n, 0, 1500, MIW_VOICE, lv, att, 0, pan);
        break;
    case MHK_PAPER:                              /* STRINGS: five saws a little apart, well behind a filter */
        a->flt(1, n + 24, 14, 0, 100); a->tone(20, 80, att + 3000, 0); a->move(rate, del, 0, tr, fs, 0); a->sus(195, rel);
        lv = small ? 5600 : 5000; a->vo(n, 0, 1500, MIW_SWARM, lv, att, 0, pan);
        break;
    case MHK_GLASS:                              /* GLASS: a sine with a little of a second one an octave up in it */
        a->flt(1, n + 34, 6, 0, 100); a->tone(4, 22, att + 2500, 32); a->move(rate, del, 0, tr, fs, 0); a->sus(180, rel);
        lv = small ? 1300 : 1000; a->vo(n, 0, 1500, MIW_FM, lv, att, 0, pan);
        break;
    case MHK_CANDLE:                             /* FLUTE: a reed pipe with breath in it. The pipe is only breath in a loop, so its
                                                    breath (TONE) is its loudness: the preview's 50 left it 2.5 to 3.5 dB under
                                                    the others, and its level (9000, 11000) was over the 8000 a loaded
                                                    instrument's a->vo is held to, so raising that did nothing. 100: as loud as
                                                    the middle of the other five, big and small (tests/moths_level.py) */
        a->flt(1, n + 31, 6, 0, 100); a->tone(80, 100, att + 1200, 0); a->move(rate, del, dp ? 5 : 0, tr, fs, 0); a->sus(190, rel);
        lv = 8000; a->vo(n, 0, 1500, MIW_PIPE, lv, att, 0, pan);
        break;
    case MHK_JAR:                                /* HUM: a saw and the square under it, nearly shut */
        a->flt(1, n + 17, 22, 0, 100); a->tone(150, 150, 0, 0); a->move(rate, del, 0, tr, fs + (dp ? 2 : 0), 0); a->sus(200, rel);
        lv = small ? 3400 : 3800; a->vo(n, 0, 1500, MIW_SUB, lv, att, 0, pan);
        break;
    default:                                     /* PURE: nearly a sine */
        a->tone(4, 26, att + 1500, 0); a->move(rate, del, 0, tr, 0, 0); a->sus(200, rel);
        lv = small ? 2200 : 1600; a->vo(n, 0, 1500, MIW_PD, lv, att, 0, pan);
        break;
    }
}

/* ---- its picture */
/* how far a lantern's light is down in its slow swell just now, 0..256 (the sound's level falls by PULSE at the crest):
   the same sine at the same point as its voices' sway (mh_turn) */
static int32_t mh_swell(const mh_t *w, const mi_ctx_t *c, const mi_api_t *a, int i)
{
    if (!w->cnt[i] || !c->k[2]) return 0;
    return (a->sin((int32_t)(mh_turn(w, c, i) & 255u) << 8) + 16384) * c->k[2] / 16384;   /* 0..256 at full PULSE */
}
static void mh_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void mh_draw(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    const mh_t *w = (const mh_t *)wv;
    const mi_inst_t *r = c->r;
    mm_col_t rock = MM_RGB(16, 16, 34), far = MM_RGB(22, 20, 48), text = c->col[MMC_TEXT];
    int32_t xy[8];
    int i, k;
    for (i = 0; i < 47; i++)                                           /* the cave's air: deep blue above, violet below */
        a->rect(0, 13 + i * 4, 240, 4, r->run ? MM_RGB(5 + i / 2, 6 + i / 5, 20 + i * 2 / 3) : MM_RGB(46 + i * 2 / 3, 56 + i / 2, 84 + i / 2));
    for (i = 0; i < 6; i++) {                                          /* far stones standing */
        int32_t x = 10 + i * 44 + (i * 17) % 13, h = 30 + (i * 37) % 34;
        xy[0] = x - 13; xy[1] = 200; xy[2] = x + 13; xy[3] = 200; xy[4] = x + 2; xy[5] = 200 - h; a->poly(xy, 3, r->run ? far : MM_RGB(70, 78, 104));
    }
#if AC_WINTER
    if (WI_ON(c)) {                                                    /* (the winter skin, docs/WINTER.md: snow on the far stones, snow falling; the light, the lanterns and the moths as they are) */
        for (i = 0; i < 6; i++) {
            int32_t x = 10 + i * 44 + (i * 17) % 13, h = 30 + (i * 37) % 34;
            xy[0] = x + 2; xy[1] = 200 - h; xy[2] = x + 5; xy[3] = 200 - h * 2 / 3; xy[4] = x - 3; xy[5] = 200 - h * 2 / 3; a->alpha(130); a->poly(xy, 3, WNC_SHADE);
        }
        a->alpha(190);
        if (WI_FALL(c)) wi_snow(a, c->ms, 81u, 26, 0, 240, 20, 196, 12, 1, WNC_ICE);
        a->alpha(256);
    }
#endif
    if (r->seq && r->run) {                                            /* THE MOON's beam, slanting in */
        int32_t mw = 14 + r->sq[1] * 5;
        xy[0] = w->moon_x - mw / 2 + 30; xy[1] = 13; xy[2] = w->moon_x + mw / 2 + 30; xy[3] = 13; xy[4] = w->moon_x + mw; xy[5] = 200; xy[6] = w->moon_x - mw; xy[7] = 200;
        a->alpha(30); a->poly(xy, 4, MM_RGB(190, 215, 255)); a->alpha(256);
    }
    for (i = 0; i < MH_N; i++) {                                       /* the lanterns' light: soft rings, swelling with the sound */
        int32_t x = MH_LX(i), y = MH_LY[i], rr = mh_r(c, i), e = mh_e(c, i), sw = mh_swell(w, c, a, i), lv, fl;
        mm_col_t lc = mh_lcol(r->p[i].what);
        if (!w->lit[i] || !r->p[i].what) continue;
        fl = r->p[i].what == MHK_CANDLE ? (a->sin((int32_t)(c->ms * 700u) + i * 9000) >> 11) : 0;
        lv = w->lit[i] * (256 - sw * 5 / 8) / 256;                     /* (down to three eighths at the bottom of a full swell) */
        rr = rr - sw * 4 / 256;
        a->alpha(lv * (20 + fl) / 255); a->disc(x, y, rr + e, lc);
        a->alpha(lv * (24 + fl) / 255); a->disc(x, y, rr + e * 2 / 3, lc);
        a->alpha(lv * (30 + fl) / 255); a->disc(x, y, rr + e / 3, lc);
        a->alpha(lv * (40 + fl) / 255); a->disc(x, y, rr, lc);
        a->alpha(lv * 60 / 255); a->disc(x, y, 6, lc);
        a->alpha(lv * 40 / 255); a->rect(x - rr, 192, rr * 2, 2, lc); a->rect(x - rr / 2, 191, rr, 1, lc);   /* its light on the floor */
        a->alpha(256);
    }
    for (i = 0; i < 30; i++) {                                         /* dust in the air: it shows where a light is */
        uint32_t h = a->hash((uint32_t)i * 977u + 3u);
        int32_t x = (int32_t)(h % 236u) + 2, y = 30 + (int32_t)((h >> 8) % 150u) + (a->sin((int32_t)(c->ms * 9u) + i * 4000) >> 12), b = 30;
        for (k = 0; k < MH_N; k++) if (w->lit[k] && mh_abs(x - MH_LX(k)) < 24 && mh_abs(y - MH_LY[k]) < 24) b = 150;
        a->alpha(b + (a->sin((int32_t)(c->ms * (20u + i % 7u)) + i * 5000) >> 9)); a->rect(x, y, 1, 1, MM_RGB(220, 225, 255));
    }
    a->alpha(256);
    for (i = 0; i < 9; i++) {                                          /* the roof, and what hangs from it */
        int32_t x = i * 30 - 6 + (i * 13) % 9, d = 8 + (i * 29) % 15;
        xy[0] = x - 16; xy[1] = 13; xy[2] = x + 16; xy[3] = 13; xy[4] = x + 2; xy[5] = 13 + d;
        a->poly(xy, 3, rock);
    }
    a->rect(0, 13, 240, 5, rock);
#if AC_WINTER
    if (WI_ON(c)) { a->alpha(200); wi_icicles(a, 0, 240, 18, 14u, 9, WNC_FROST); a->alpha(256); }
#endif
    for (i = 0; i < 7; i++) a->disc(i * 42 - 4 + (i * 17) % 11, 209, 16 + (i * 7) % 9, rock);   /* the floor */
#if AC_WINTER
    if (WI_ON(c)) for (i = 0; i < 7; i++) { int32_t fr = 16 + (i * 7) % 9; for (k = 0; k < 3; k++) a->arc(i * 42 - 4 + (i * 17) % 11, 209, fr - k, fr - k, 36000, 62300, k == 2 ? WNC_SHADE : WNC_SNOW, 1); }   /* (snow on it) */
#endif
    for (i = 0; i < 8; i++) {                                          /* small things glowing on it */
        int32_t x = 9 + i * 31 + (i * 11) % 7;
        a->alpha(110 + (a->sin((int32_t)(c->ms * 30u) + i * 9000) >> 8)); a->rect(x, 194, 1, 3, MM_RGB(120, 220, 200)); a->rect(x - 1, 193, 3, 1, MM_RGB(160, 255, 230));
    }
    a->alpha(256);
    for (i = 0; i < MH_N; i++) {                                       /* the lanterns, each kind its own shape */
        int32_t x = MH_LX(i), y = MH_LY[i], kd = r->p[i].what, lit = w->lit[i];
        mm_col_t lc = mh_lcol(kd), dim = MM_RGB(70, 74, 110);
        if (!kd) continue;
        a->alpha(80); a->line(x, 17, x, y - 7, MM_RGB(120, 130, 170));
        a->alpha(lit ? 256 : 150);
        if (kd == MHK_CAP) { a->arc(x, y - 1, 7, 6, 32768, 65536, lit ? lc : dim, 1); a->arc(x, y - 1, 5, 4, 32768, 65536, lit ? lc : dim, 1); a->rect(x - 7, y - 1, 15, 1, lit ? lc : dim); a->rect(x, y, 1, 5, MM_RGB(210, 205, 190)); }
        else if (kd == MHK_PAPER) { a->disc(x, y, 6, lit ? lc : dim); a->rect(x - 2, y - 8, 5, 2, MM_RGB(150, 60, 50)); a->rect(x - 2, y + 6, 5, 2, MM_RGB(150, 60, 50)); a->alpha(90); a->rect(x - 5, y - 3, 11, 1, rock); a->rect(x - 6, y, 13, 1, rock); a->rect(x - 5, y + 3, 11, 1, rock); }
        else if (kd == MHK_GLASS) { a->box(x - 4, y - 5, 9, 11, lit ? lc : dim); a->rect(x - 2, y - 8, 5, 3, lit ? lc : dim); a->rect(x, y - 5, 1, 11, lit ? lc : dim); a->rect(x - 5, y + 6, 11, 1, lit ? lc : dim); }
        else if (kd == MHK_CANDLE) { a->rect(x - 2, y, 4, 7, MM_RGB(232, 226, 208)); a->rect(x - 4, y + 7, 8, 1, dim); xy[0] = x - 2; xy[1] = y; xy[2] = x; xy[3] = y - 7 - (lit ? a->sin((int32_t)(c->ms * 500u)) >> 13 : 0); xy[4] = x + 2; xy[5] = y; if (lit) a->poly(xy, 3, lc); }
        else if (kd == MHK_JAR) {
            a->box(x - 4, y - 5, 9, 12, lit ? MM_RGB(150, 190, 170) : dim); a->rect(x - 3, y - 7, 7, 2, lit ? MM_RGB(150, 190, 170) : dim);
            if (lit) for (k = 0; k < 3; k++) a->rect(x - 2 + ((a->sin((int32_t)(c->ms * (40u + 13u * k)) + i * 3000) + 16384) * 5 >> 15), y - 3 + ((a->sin((int32_t)(c->ms * (31u + 17u * k)) + k * 20000) + 16384) * 8 >> 15), 1, 1, lc);
        } else { a->disc(x, y, 6, lit ? lc : dim); a->alpha(256); a->disc(x + 3, y - 2, 5, r->run ? MM_RGB(12, 11, 30) : MM_RGB(58, 66, 94)); }
        a->alpha(256);
        if (lit > 60 && kd != MHK_MOON && kd != MHK_JAR && kd != MHK_CANDLE) { a->alpha(lit * (256 - mh_swell(w, c, a, i) / 2) / 256); a->disc(x, y + 1, 2, text); a->alpha(256); }
#if AC_WINTER
        if (WI_ON(c)) {                                                /* (a cap of snow on the lantern) */
            int32_t t = kd == MHK_CAP ? 7 : kd == MHK_PAPER || kd == MHK_GLASS ? 9 : kd == MHK_JAR ? 8 : kd == MHK_CANDLE ? 0 : 7, hw = kd == MHK_CAP ? 4 : 3;
            a->alpha(lit ? 256 : 170);
            if (t) { a->rect(x - hw, y - t, 2 * hw + 1, 2, WNC_SNOW); a->rect(x - hw + 1, y - t - 1, 2 * hw - 1, 1, WNC_SNOW); }
            a->alpha(256);
        }
#endif
        if (c->edit && (r->hand >> i & 1)) a->box(x - 9, y - 11, 19, 21, text);
    }
    for (i = 0; i < MH_NM; i++) {                                      /* the moths: five big ones, five small ones */
        const mh_moth_t *m = &w->m[i];
        int small = mh_small(i);
        int32_t mx = m->x >> 8, my = m->y >> 8, ws = small ? 4 : 8, up = (small ? 2 : 4) + (a->sin((int32_t)(c->ms * (small ? 1500u : 800u)) + i * 7000) * (small ? 2 : 4) >> 14),
                vx = a->sin(m->hd + 16384) >> 11, vy = a->sin(m->hd) >> 11;
        mm_col_t mc = small ? MM_RGB(190, 230, 255) : MM_RGB(255, 196, 150), m2 = small ? MM_RGB(120, 170, 230) : MM_RGB(205, 120, 110);
        if (!mh_awake(w, i) || !r->run) {                              /* folded up under the roof, each at its own top key's place */
            a->alpha(120); xy[0] = mx; xy[1] = my - 1; xy[2] = mx - ws / 2; xy[3] = my + ws / 2 + 1; xy[4] = mx + ws / 2; xy[5] = my + ws / 2 + 1; a->poly(xy, 3, m2); a->alpha(256);
            continue;
        }
        if (m->st == 1) {                                              /* singing: a glow about it, and a ring going out */
            int32_t ph = (int32_t)((c->ms / 30u + (uint32_t)i * 9u) % 24u);
            a->alpha(60); a->disc(mx, my, small ? 7 : 11, mc);
            a->alpha(90 - ph * 3); a->arc(mx, my, ws + ph / 2, ws + ph / 2, 0, 65536, mc, 0);
        }
        a->alpha(70); a->rect(mx - vx, my - vy, 1, 1, mc); a->alpha(40); a->rect(mx - vx * 2, my - vy * 2, 1, 1, mc);   /* the dust off its wings */
        a->alpha(m->st == 1 ? 256 : m->st ? 200 : 150);
        xy[0] = mx; xy[1] = my; xy[2] = mx - ws; xy[3] = my - up; xy[4] = mx - ws * 2 / 3; xy[5] = my + 2; a->poly(xy, 3, mc);
        xy[0] = mx; xy[1] = my; xy[2] = mx + ws; xy[3] = my - up; xy[4] = mx + ws * 2 / 3; xy[5] = my + 2; a->poly(xy, 3, mc);
        if (!small) {                                                  /* a big one's hind wings, and an eye on each wing */
            xy[0] = mx; xy[1] = my + 1; xy[2] = mx - 5; xy[3] = my + 2 + up / 2; xy[4] = mx - 2; xy[5] = my + 5; a->poly(xy, 3, m2);
            xy[0] = mx; xy[1] = my + 1; xy[2] = mx + 5; xy[3] = my + 2 + up / 2; xy[4] = mx + 2; xy[5] = my + 5; a->poly(xy, 3, m2);
            a->rect(mx - 5, my - up / 2, 1, 1, m2); a->rect(mx + 5, my - up / 2, 1, 1, m2);
        }
        a->alpha(256);
        a->rect(mx, my - 1, 1, small ? 3 : 5, text);
    }
    if (w->bat_x) {                                                    /* THE BAT */
        int32_t x = w->bat_x - 15, y = 96 + (a->sin(w->bat_x * 500) >> 10), fl = a->sin((int32_t)(c->ms * 1500u)) >> 11;
        mm_col_t bc = MM_RGB(84, 60, 130);
        xy[0] = x; xy[1] = y; xy[2] = x - 15; xy[3] = y - 7 + fl; xy[4] = x - 8; xy[5] = y + 3; a->poly(xy, 3, bc);
        xy[0] = x; xy[1] = y; xy[2] = x + 15; xy[3] = y - 7 + fl; xy[4] = x + 8; xy[5] = y + 3; a->poly(xy, 3, bc);
        a->disc(x, y, 3, bc); a->rect(x - 2, y - 5, 1, 3, bc); a->rect(x + 2, y - 5, 1, 3, bc);
#if AC_WINTER
        if (WI_ON(c)) wi_hat(a, x, y - 4, 3);
#endif
    }
    a->alpha(256);
    if (c->edit) {                                                     /* EDIT: what the lantern in hand is */
        char b[64];
        int s = 0;
        while (s < MH_N - 1 && !(r->hand >> s & 1u)) s++;
        b[0] = 0; mh_cat(b, MH_KINDS[r->p[s].what]);
        if (r->p[s].what) { mh_cat(b, ": "); mh_cat(b, MH_SOUND[r->p[s].what]); }
        a->rect(0, 150, 240, 50, MM_RGB(8, 8, 22));
        a->fit(120, 156, 228, b, text, 2);
        b[0] = 0; mh_cat(b, "KNOB 4 CHORD: "); mh_cat(b, MH_CNAME[r->p[s].qual & 7]);
        a->fit(120, 178, 228, b, mh_lcol(r->p[s].what), 2);
    } else if (!r->run) a->fit(120, 30, 200, "DAY", c->col[MMC_MUTE], 1);
}
static void mh_sm(void *wv, mi_ctx_t *c, const mi_api_t *a)   /* as it stands in the room: a few lanterns on threads, a dot where one is lit */
{
    const mh_t *w = (const mh_t *)wv;
    int i;
    for (i = 0; i < 6; i++) {
        int32_t x = c->x - 22 + i * 9, y = c->y - 44 + (i * 11) % 22;
        a->line(x, c->y - 50, x, y, c->col[MMC_RIM]);
#if AC_WINTER
        if (WI_ON(c)) a->rect(x - 1, y - 3, 3, 1, WNC_SNOW);
#endif
        a->disc(x, y, 2, w->lit[i * 2] || w->lit[i * 2 + 1] ? c->col[MIC_OWN] : c->col[MMC_RIM]);
    }
}

/* ---- its lesson: the cave itself, played by the lesson. A step's first frame sets its whole scene (the firmware also
 * asks for that alone, with c->t 0, for the steps before a topic out of the middle), so every topic starts the same.
 * Nine steps at most: the room's head counts them in one figure ("HOW TO PLAY  1/9"). The lantern it shows is key 7,
 * a GLOW-CAP in THE CAVE's layout; it lights lanterns by setting w->key, as a held key does, and lets them go itself */
#define MH_AT(ms_) (c->t >= (ms_) && c->t - c->dt < (ms_))
enum { MH_LL = 6 };                              /* the lesson's lantern: key 7 */
static void mh_lscene(mh_t *w, mi_ctx_t *c, const mi_api_t *a, uint16_t awake)
{
    mi_inst_t *r = c->r;
    int i;
    a->open(0, 0, 0);
    a->layout(1);
    r->k[0] = 4; r->k[1] = 4; r->k[2] = 3; r->k[3] = 4; r->sel = 3; r->preset = 0; r->seq = 0; r->run = 1;
    for (i = 0; i < MH_N; i++) { w->key[i] = 0; w->latch[i] = 0; }
    w->awake = awake; w->bat_x = 0;
}
static void mh_lesson(void *wv, mi_ctx_t *c, const mi_api_t *a)
{
    mh_t *w = (mh_t *)wv;
    mi_inst_t *r = c->r;
    int first = c->t - c->dt <= 0, i;
    if (!w->les) {
        for (i = 0; i < MH_N; i++) w->les_latch[i] = w->latch[i];
        w->les_awake = w->awake; w->les_sum = mh_sum(r, a); w->les = 1;
        for (i = 0; i < MH_NM; i++) if (w->m[i].st) mh_let(w, c, a, i, "the lesson");
    }
    w->les_ms = c->ms;
    switch (c->step) {
    case 0:                                      /* a lantern lit: the moths come into its light and sing */
        if (first) {
            for (i = 0; i < 4; i++) { r->lfo[i] = 0; r->env[i] = 4; }
            r->arp = 0; r->oct = 0; r->sq[0] = 1; r->sq[1] = 2;
            mh_lscene(w, c, a, 0x63);
        }
        a->icon(MII_LOW);
        if (MH_AT(400)) { w->key[MH_LL] = 1; a->label(MH_KINDS[MHK_CAP]); }
        break;
    case 1:                                      /* each kind its own sound: four lanterns one after another */
        if (first) mh_lscene(w, c, a, 0x3FF);
        a->icon(MII_LOW);
        if (MH_AT(300)) { w->key[8] = 1; a->label(MH_KINDS[MHK_PAPER]); }
        if (MH_AT(2500)) { w->key[8] = 0; w->key[9] = 1; a->label(MH_KINDS[MHK_GLASS]); }
        if (MH_AT(4700)) { w->key[9] = 0; w->key[11] = 1; a->label(MH_KINDS[MHK_CANDLE]); }
        if (MH_AT(6900)) { w->key[11] = 0; w->key[12] = 1; a->label(MH_KINDS[MHK_JAR]); }
        break;
    case 2:                                      /* the top row: the small ones to sleep (only the low note), then the big ones */
        if (first) { mh_lscene(w, c, a, 0x63); w->key[MH_LL] = 1; }
        a->icon(MII_TOP);
        if (MH_AT(2000)) { mh_top(wv, c, a, 5); mh_top(wv, c, a, 6); a->label("BIG"); }
        if (MH_AT(5500)) { mh_top(wv, c, a, 5); mh_top(wv, c, a, 6); mh_top(wv, c, a, 0); mh_top(wv, c, a, 1); a->label("SMALL"); }
        break;
    case 3:                                      /* THE BAT through a full light */
        if (first) { mh_lscene(w, c, a, 0x3FF); w->key[MH_LL] = 1; w->key[9] = 1; }
        a->icon(MII_TOP);
        if (MH_AT(3200)) { mh_top(wv, c, a, 10); a->label("THE BAT"); }
        break;
    case 4:                                      /* EDIT: the lantern made a PAPER LAMP, its light bigger, its note higher, a chord */
        if (first) { mh_lscene(w, c, a, 0x3FF); a->open(1, 0, 0); r->hand = 1u << MH_LL; }
        a->icon(c->t < 1500 ? MII_BTN + MMB_EDIT : c->t < 2600 ? MII_LOW : c->t < 3800 ? MII_K1 : c->t < 5000 ? MII_K2 : c->t < 6200 ? MII_K3 : MII_K4);
        if (MH_AT(2700)) r->p[MH_LL].what = MHK_PAPER;
        if (MH_AT(3900)) r->p[MH_LL].size = 6;
        if (MH_AT(5100)) r->p[MH_LL].note = (uint8_t)(r->p[MH_LL].note + 2);
        if (MH_AT(6300)) { r->p[MH_LL].qual = 1; a->label(MH_CNAME[1]); }
        if (MH_AT(7600)) { r->p[MH_LL].qual = 3; a->label(MH_CNAME[3]); }
        if (MH_AT(8900)) { r->p[MH_LL].qual = 5; a->label(MH_CNAME[5]); }
        break;
    case 5:                                      /* the chord fills as the moths come */
        if (first) { mh_lscene(w, c, a, 0x3FF); r->p[MH_LL].qual = 3; a->changed(); }
        a->icon(MII_LOW);
        if (MH_AT(400)) { w->key[MH_LL] = 1; a->label(MH_CNAME[3]); }
        break;
    case 6:                                      /* GLOW wide and narrow; EDGE soft and hard */
        if (first) { mh_lscene(w, c, a, 0x3FF); w->key[MH_LL] = 1; }
        a->icon(c->t < 4500 ? MII_K1 : MII_K2);
        if (MH_AT(1500)) r->k[0] = 8;
        if (MH_AT(3300)) r->k[0] = 2;
        if (MH_AT(5000)) r->k[1] = 8;
        if (MH_AT(7200)) r->k[1] = 0;
        break;
    case 7:                                      /* PULSE all the way; WIND to one side, and still again */
        if (first) { mh_lscene(w, c, a, 0x3FF); w->key[MH_LL] = 1; }
        a->icon(c->t < 4800 ? MII_K3 : MII_K4);
        if (MH_AT(1000)) r->k[2] = 8;
        if (MH_AT(5000)) r->k[3] = 8;
        if (MH_AT(7800)) r->k[3] = 4;
        break;
    default:                                     /* SELECT, PRESETS (STAY LIT), THE MOON, PLAY (day and night) */
        if (first) mh_lscene(w, c, a, 0x3FF);
        a->icon(c->t < 2400 ? MII_SELECT : c->t < 4800 ? MII_PRESETS : c->t < 7400 ? MII_BTN + MMB_SEQ : MII_BTN + MMB_PLAY);
        if (MH_AT(800)) { r->sel = 0; a->label("SLEEP"); }
        if (MH_AT(2600)) { r->preset = 1; a->label(MH_LAMPS[1]); }
        if (MH_AT(3000)) { mh_key(wv, c, a, MH_LL, 200); mh_key(wv, c, a, MH_LL, 0); }
        if (MH_AT(5000)) { r->seq = 1; a->label("THE MOON"); }
        if (MH_AT(7600)) { r->run = 0; a->label("DAY"); }
        if (MH_AT(9200)) { r->run = 1; a->label("NIGHT"); }
        break;
    }
}
#undef MH_AT
/* the captions: English, Deutsch, Dansk, Français, Español, Türkçe, Nederlands (ac_text.h L_EN..L_NL). As the firmware's
 * own packs do (firmware/lang/<tag>.po), "KNOB 1" and the names on the screen (GLOW, EDGE, PULSE, WIND, SELECT, SLEEP,
 * PRESETS, WHILE HELD, STAY LIT, SEQ, PLAY, EDIT, the lanterns' names) stay as the FM-1 and the screen say them */
static const mi_step_t MH_STEPS[9] = {
    {9000, {"MOTH LANTERN: SIXTEEN LANTERNS HANG IN A CAVE, ONE ON EACH KEY OF THE BOTTOM ROW. A KEY LIGHTS ITS LANTERN, AND A MOTH THAT FLIES INTO THE LIGHT SINGS ITS NOTE.",
     "MOTH LANTERN: SECHZEHN LATERNEN HÄNGEN IN EINER HÖHLE, EINE AUF JEDER TASTE DER UNTEREN REIHE. EINE TASTE ZÜNDET IHRE LATERNE AN, UND EINE MOTTE, DIE INS LICHT FLIEGT, SINGT IHREN TON.",
     "MOTH LANTERN: SEKSTEN LYGTER HÆNGER I EN HULE, ÉN PÅ HVER TANGENT I NEDERSTE RÆKKE. EN TANGENT TÆNDER SIN LYGTE, OG EN MØL, DER FLYVER IND I LYSET, SYNGER DENS TONE.",
     "MOTH LANTERN : SEIZE LANTERNES PENDENT DANS UNE GROTTE, UNE SUR CHAQUE TOUCHE DU BAS. UNE TOUCHE ALLUME SA LANTERNE, ET UN PAPILLON DE NUIT QUI ENTRE DANS SA LUMIÈRE CHANTE SA NOTE.",
     "MOTH LANTERN: DIECISÉIS FAROLILLOS CUELGAN EN UNA CUEVA, UNO EN CADA TECLA DE LA FILA DE ABAJO. UNA TECLA ENCIENDE SU FAROLILLO, Y UNA POLILLA QUE ENTRA EN SU LUZ CANTA SU NOTA.",
     "MOTH LANTERN: BİR MAĞARADA ON ALTI FENER ASILI, ALT SIRANIN HER TUŞUNDA BİR TANE. BİR TUŞ FENERİNİ YAKAR, IŞIĞA UÇAN BİR GECE KELEBEĞİ ONUN NOTASINI SÖYLER.",
     "MOTH LANTERN: ZESTIEN LANTAARNS HANGEN IN EEN GROT, ÉÉN OP ELKE TOETS VAN DE ONDERSTE RIJ. EEN TOETS STEEKT ZIJN LANTAARN AAN, EN EEN MOT DIE HET LICHT IN VLIEGT ZINGT ZIJN NOOT."}, 0},
    {9000, {"EACH KIND OF LANTERN HAS ITS OWN SOUND: GLOW-CAP A CHOIR, PAPER LAMP STRINGS, GLASS LAMP GLASS, CANDLE A FLUTE, FIREFLY JAR A HUM, MOON LAMP A PURE TONE.",
     "JEDE LATERNENART HAT IHREN EIGENEN KLANG: GLOW-CAP EIN CHOR, PAPER LAMP STREICHER, GLASS LAMP GLAS, CANDLE EINE FLÖTE, FIREFLY JAR EIN SUMMEN, MOON LAMP EIN REINER TON.",
     "HVER SLAGS LYGTE HAR SIN EGEN LYD: GLOW-CAP ET KOR, PAPER LAMP STRYGERE, GLASS LAMP GLAS, CANDLE EN FLØJTE, FIREFLY JAR EN SUMMEN, MOON LAMP EN REN TONE.",
     "CHAQUE SORTE DE LANTERNE A SON PROPRE SON : GLOW-CAP UN CHŒUR, PAPER LAMP DES CORDES, GLASS LAMP DU VERRE, CANDLE UNE FLÛTE, FIREFLY JAR UN BOURDONNEMENT, MOON LAMP UN SON PUR.",
     "CADA CLASE DE FAROLILLO TIENE SU PROPIO SONIDO: GLOW-CAP UN CORO, PAPER LAMP CUERDAS, GLASS LAMP CRISTAL, CANDLE UNA FLAUTA, FIREFLY JAR UN ZUMBIDO, MOON LAMP UN TONO PURO.",
     "HER FENER TÜRÜNÜN KENDİ SESİ VAR: GLOW-CAP BİR KORO, PAPER LAMP YAYLILAR, GLASS LAMP CAM, CANDLE BİR FLÜT, FIREFLY JAR BİR UĞULTU, MOON LAMP SAF BİR TON.",
     "ELKE SOORT LANTAARN HEEFT ZIJN EIGEN KLANK: GLOW-CAP EEN KOOR, PAPER LAMP STRIJKERS, GLASS LAMP GLAS, CANDLE EEN FLUIT, FIREFLY JAR EEN GEZOEM, MOON LAMP EEN ZUIVERE TOON."}, 0},
    {9000, {"THE TOP ROW IS THE MOTHS. KEYS 1 TO 5 WAKE THE BIG ONES OR SEND THEM TO SLEEP: THEY SING LOW. KEYS 6 TO 10 ARE THE SMALL ONES: THEY SING HIGH.",
     "DIE OBERE REIHE SIND DIE MOTTEN. TASTE 1 BIS 5 WECKEN DIE GROSSEN ODER SCHICKEN SIE SCHLAFEN: SIE SINGEN TIEF. TASTE 6 BIS 10 SIND DIE KLEINEN: SIE SINGEN HOCH.",
     "ØVERSTE RÆKKE ER MØLLENE. TANGENT 1 TIL 5 VÆKKER DE STORE ELLER SENDER DEM I SENG: DE SYNGER DYBT. TANGENT 6 TIL 10 ER DE SMÅ: DE SYNGER HØJT.",
     "LA RANGÉE DU HAUT, CE SONT LES PAPILLONS. LES TOUCHES 1 À 5 RÉVEILLENT OU ENDORMENT LES GRANDS : ILS CHANTENT GRAVE. LES TOUCHES 6 À 10 SONT LES PETITS : ILS CHANTENT AIGU.",
     "LA FILA DE ARRIBA SON LAS POLILLAS. LAS TECLAS 1 A 5 DESPIERTAN O DUERMEN A LAS GRANDES: CANTAN GRAVE. LAS TECLAS 6 A 10 SON LAS PEQUEÑAS: CANTAN AGUDO.",
     "ÜST SIRA KELEBEKLERDİR. 1-5 ARASI TUŞLAR BÜYÜKLERİ UYANDIRIR YA DA UYUTUR: PES SÖYLERLER. 6-10 ARASI TUŞLAR KÜÇÜKLERDİR: TİZ SÖYLERLER.",
     "DE BOVENSTE RIJ ZIJN DE MOTTEN. TOETS 1 TOT 5 WEKKEN DE GROTE OF STUREN ZE SLAPEN: ZE ZINGEN LAAG. TOETS 6 TOT 10 ZIJN DE KLEINE: ZE ZINGEN HOOG."}, 0},
    {8000, {"KEY 11 OF THE TOP ROW SENDS THE BAT. EVERY MOTH NEAR ITS PATH FLEES INTO THE DARK, AND COMES BACK WHEN IT HAS GONE.",
     "TASTE 11 DER OBEREN REIHE SCHICKT DIE FLEDERMAUS. JEDE MOTTE NAHE IHREM WEG FLIEHT INS DUNKEL UND KOMMT ZURÜCK, WENN SIE FORT IST.",
     "TANGENT 11 I ØVERSTE RÆKKE SENDER FLAGERMUSEN. HVER MØL NÆR DENS VEJ FLYGTER UD I MØRKET OG KOMMER TILBAGE, NÅR DEN ER VÆK.",
     "LA TOUCHE 11 DU HAUT ENVOIE LA CHAUVE-SOURIS. CHAQUE PAPILLON PRÈS DE SON CHEMIN FUIT DANS LE NOIR, ET REVIENT QUAND ELLE EST PARTIE.",
     "LA TECLA 11 DE ARRIBA ENVÍA EL MURCIÉLAGO. CADA POLILLA CERCA DE SU CAMINO HUYE A LA OSCURIDAD, Y VUELVE CUANDO SE HA IDO.",
     "ÜST SIRADA 11. TUŞ YARASAYI GÖNDERİR. YOLUNA YAKIN HER KELEBEK KARANLIĞA KAÇAR, YARASA GİDİNCE GERİ GELİR.",
     "TOETS 11 VAN DE BOVENSTE RIJ STUURT DE VLEERMUIS. ELKE MOT DICHT BIJ ZIJN PAD VLUCHT HET DONKER IN, EN KOMT TERUG ALS HIJ WEG IS."}, 0},
    {10000, {"EDIT, THEN A LANTERN'S KEY: KNOB 1 ITS KIND, KNOB 2 HOW BIG ITS LIGHT IS, KNOB 3 ITS NOTE, KNOB 4 ITS CHORD. EVERY CHANGE IS HEARD AT ONCE.",
     "EDIT, DANN DIE TASTE EINER LATERNE: KNOB 1 IHRE ART, KNOB 2 WIE GROSS IHR LICHT IST, KNOB 3 IHR TON, KNOB 4 IHR AKKORD. JEDE ÄNDERUNG HÖRST DU SOFORT.",
     "EDIT, SÅ EN LYGTES TANGENT: KNOB 1 DENS SLAGS, KNOB 2 HVOR STORT DENS LYS ER, KNOB 3 DENS TONE, KNOB 4 DENS AKKORD. HVER ÆNDRING HØRES MED DET SAMME.",
     "EDIT, PUIS LA TOUCHE D'UNE LANTERNE : KNOB 1 SA SORTE, KNOB 2 LA TAILLE DE SA LUMIÈRE, KNOB 3 SA NOTE, KNOB 4 SON ACCORD. CHAQUE CHANGEMENT S'ENTEND TOUT DE SUITE.",
     "EDIT, Y LUEGO LA TECLA DE UN FAROLILLO: KNOB 1 SU CLASE, KNOB 2 EL TAMAÑO DE SU LUZ, KNOB 3 SU NOTA, KNOB 4 SU ACORDE. CADA CAMBIO SE OYE AL INSTANTE.",
     "EDIT, SONRA BİR FENERİN TUŞU: KNOB 1 TÜRÜ, KNOB 2 IŞIĞININ BOYU, KNOB 3 NOTASI, KNOB 4 AKORU. HER DEĞİŞİKLİK HEMEN DUYULUR.",
     "EDIT, DAN DE TOETS VAN EEN LANTAARN: KNOB 1 ZIJN SOORT, KNOB 2 HOE GROOT ZIJN LICHT IS, KNOB 3 ZIJN NOOT, KNOB 4 ZIJN AKKOORD. ELKE VERANDERING HOOR JE METEEN."}, 0},
    {10000, {"A CHORD FILLS AS THE MOTHS COME: THE FIRST ONE IN THE LIGHT SINGS ITS FIRST NOTE, THE NEXT ONE THE NEXT. SIX MOTHS SING AT ONCE AT MOST.",
     "EIN AKKORD FÜLLT SICH, WENN DIE MOTTEN KOMMEN: DIE ERSTE IM LICHT SINGT SEINEN ERSTEN TON, DIE NÄCHSTE DEN NÄCHSTEN. HÖCHSTENS SECHS MOTTEN SINGEN ZUGLEICH.",
     "EN AKKORD FYLDES, NÅR MØLLENE KOMMER: DEN FØRSTE I LYSET SYNGER DENS FØRSTE TONE, DEN NÆSTE DEN NÆSTE. HØJST SEKS MØL SYNGER PÅ ÉN GANG.",
     "UN ACCORD SE REMPLIT À MESURE QUE LES PAPILLONS ARRIVENT : LE PREMIER DANS LA LUMIÈRE CHANTE SA PREMIÈRE NOTE, LE SUIVANT LA SUIVANTE. SIX CHANTENT ENSEMBLE AU PLUS.",
     "UN ACORDE SE LLENA SEGÚN LLEGAN LAS POLILLAS: LA PRIMERA EN LA LUZ CANTA SU PRIMERA NOTA, LA SIGUIENTE LA SIGUIENTE. COMO MUCHO CANTAN SEIS A LA VEZ.",
     "KELEBEKLER GELDİKÇE AKOR DOLAR: IŞIKTAKİ İLK KELEBEK İLK NOTAYI, SONRAKİ SONRAKİNİ SÖYLER. EN ÇOK ALTI KELEBEK AYNI ANDA SÖYLER.",
     "EEN AKKOORD VULT ZICH ALS DE MOTTEN KOMEN: DE EERSTE IN HET LICHT ZINGT ZIJN EERSTE NOOT, DE VOLGENDE DE VOLGENDE. HOOGSTENS ZES MOTTEN ZINGEN TEGELIJK."}, 0},
    {9000, {"KNOB 1 GLOW: HOW FAR THE LIGHT REACHES. KNOB 2 EDGE: WITH A HARD EDGE A NOTE IS THERE AT ONCE, WITH A SOFT ONE IT SWELLS IN SLOWLY.",
     "KNOB 1 GLOW: WIE WEIT DAS LICHT REICHT. KNOB 2 EDGE: BEI EINEM HARTEN RAND IST EIN TON SOFORT DA, BEI EINEM WEICHEN SCHWILLT ER LANGSAM AN.",
     "KNOB 1 GLOW: HVOR LANGT LYSET NÅR. KNOB 2 EDGE: MED EN SKARP KANT ER EN TONE DER MED DET SAMME, MED EN BLØD SVULMER DEN LANGSOMT FREM.",
     "KNOB 1 GLOW : JUSQU'OÙ VA LA LUMIÈRE. KNOB 2 EDGE : AVEC UN BORD NET, UNE NOTE EST LÀ TOUT DE SUITE ; AVEC UN BORD DOUX, ELLE MONTE LENTEMENT.",
     "KNOB 1 GLOW: HASTA DÓNDE LLEGA LA LUZ. KNOB 2 EDGE: CON UN BORDE DURO UNA NOTA ESTÁ AHÍ AL INSTANTE; CON UNO SUAVE CRECE DESPACIO.",
     "KNOB 1 GLOW: IŞIĞIN NE KADAR UZAĞA ULAŞTIĞI. KNOB 2 EDGE: KESKİN KENARDA NOTA HEMEN GELİR, YUMUŞAK KENARDA YAVAŞÇA KABARIR.",
     "KNOB 1 GLOW: HOE VER HET LICHT REIKT. KNOB 2 EDGE: MET EEN HARDE RAND IS EEN NOOT ER METEEN, MET EEN ZACHTE ZWELT HIJ LANGZAAM AAN."}, 0},
    {9000, {"KNOB 3 PULSE: EACH LANTERN'S SOUND SWELLS AND SINKS SLOWLY, AND ITS LIGHT WITH IT. KNOB 4 WIND: A DRAUGHT CARRIES THE MOTHS THROUGH THE LIGHTS.",
     "KNOB 3 PULSE: DER KLANG JEDER LATERNE SCHWILLT LANGSAM AN UND AB, UND IHR LICHT MIT IHM. KNOB 4 WIND: EIN LUFTZUG TRÄGT DIE MOTTEN DURCH DIE LICHTER.",
     "KNOB 3 PULSE: HVER LYGTES LYD SVULMER OG SYNKER LANGSOMT, OG DENS LYS MED DEN. KNOB 4 WIND: ET TRÆK BÆRER MØLLENE GENNEM LYSENE.",
     "KNOB 3 PULSE : LE SON DE CHAQUE LANTERNE ENFLE ET RETOMBE LENTEMENT, ET SA LUMIÈRE AVEC LUI. KNOB 4 WIND : UN COURANT D'AIR PORTE LES PAPILLONS À TRAVERS LES LUMIÈRES.",
     "KNOB 3 PULSE: EL SONIDO DE CADA FAROLILLO CRECE Y BAJA DESPACIO, Y SU LUZ CON ÉL. KNOB 4 WIND: UNA CORRIENTE LLEVA A LAS POLILLAS A TRAVÉS DE LAS LUCES.",
     "KNOB 3 PULSE: HER FENERİN SESİ YAVAŞÇA KABARIR VE İNER, IŞIĞI DA ONUNLA. KNOB 4 WIND: BİR HAVA AKIMI KELEBEKLERİ IŞIKLARIN İÇİNDEN TAŞIR.",
     "KNOB 3 PULSE: DE KLANK VAN ELKE LANTAARN ZWELT LANGZAAM AAN EN AF, EN ZIJN LICHT MEE. KNOB 4 WIND: EEN TOCHT DRAAGT DE MOTTEN DOOR DE LICHTEN."}, 0},
    {10500, {"SELECT SLEEP: HOW LONG A MOTH STAYS IN A LIGHT. PRESETS: LANTERNS WHILE HELD OR STAY LIT. SEQ: THE MOON LIGHTS LANTERNS BY ITSELF. PLAY: NIGHT OR DAY. NOW YOU!",
     "SELECT SLEEP: WIE LANGE EINE MOTTE IN EINEM LICHT BLEIBT. PRESETS: LATERNEN WHILE HELD ODER STAY LIT. SEQ: DER MOND ZÜNDET LATERNEN VON SELBST AN. PLAY: NACHT ODER TAG. JETZT DU!",
     "SELECT SLEEP: HVOR LÆNGE EN MØL BLIVER I ET LYS. PRESETS: LYGTER WHILE HELD ELLER STAY LIT. SEQ: MÅNEN TÆNDER LYGTER AF SIG SELV. PLAY: NAT ELLER DAG. NU ER DET DIG!",
     "SELECT SLEEP : COMBIEN DE TEMPS UN PAPILLON RESTE DANS UNE LUMIÈRE. PRESETS : LANTERNES WHILE HELD OU STAY LIT. SEQ : LA LUNE ALLUME DES LANTERNES TOUTE SEULE. PLAY : NUIT OU JOUR. À TOI !",
     "SELECT SLEEP: CUÁNTO SE QUEDA UNA POLILLA EN UNA LUZ. PRESETS: FAROLILLOS WHILE HELD O STAY LIT. SEQ: LA LUNA ENCIENDE FAROLILLOS SOLA. PLAY: NOCHE O DÍA. ¡TE TOCA!",
     "SELECT SLEEP: BİR KELEBEĞİN BİR IŞIKTA NE KADAR KALDIĞI. PRESETS: FENERLER WHILE HELD YA DA STAY LIT. SEQ: AY FENERLERİ KENDİ YAKAR. PLAY: GECE YA DA GÜNDÜZ. ŞİMDİ SEN!",
     "SELECT SLEEP: HOE LANG EEN MOT IN EEN LICHT BLIJFT. PRESETS: LANTAARNS WHILE HELD OF STAY LIT. SEQ: DE MAAN STEEKT ZELF LANTAARNS AAN. PLAY: NACHT OF DAG. NU JIJ!"}, 0},
};
/* HOME held: the lesson in topics (their names in English, as every instrument's are: ac_rtutor.h) */
static const mi_topic_t MH_TOPICS[6] = {{"LANTERNS AND MOTHS", 0, 2}, {"THE TOP ROW", 2, 2}, {"EDIT: CHORDS", 4, 2}, {"GLOW AND EDGE", 6, 1},
                                        {"PULSE AND WIND", 7, 1}, {"SLEEP, MOON, DAY", 8, 1}};

MI_INSTRUMENT(moths) = {
#if AC_WINTER
    MI_MAGIC, 4u, sizeof(mh_t), 25, 103, 0, 0,   /* (the winter skin's file: main's version and 100, docs/WINTER.md) */
#else
    MI_MAGIC, 4u, sizeof(mh_t), 25, 3, 0, 0,     /* MI_API 4 (EDIT's words, the swell's start; on MI_API 5 its top row's lights too); its
                                                    number (25 is MOTH LANTERN), its version (2: R3, the lit keys; 3: shorter sustains and releases, Ben 2026-12-14) */
#endif
    "MOTH LANTERN", "MOTHS", "MO",
    {"GLOW", "EDGE", "PULSE", "WIND"}, {8, 8, 8, 8}, {4, 4, 3, 4}, {0, 0, 0, 1},
    "SLEEP", 8, 3, MHK_N, 2,
    "SEQ: THE MOON", {"PACE", "WIDTH", "-", "-"}, {3, 8, 1, 1}, {2, 3, 0, 0},
    MH_KINDS, MH_SND, MH_LAMPS, MH_ALGOS, 3, 9, 6, 0, MH_STEPS, MH_TOPICS,
    mh_init, mh_step, mh_draw, mh_sm, mh_key, mh_top, mh_layout, mh_play, mh_voice, mh_lesson,
    MH_EDN, 0, MH_CNAME,
};
