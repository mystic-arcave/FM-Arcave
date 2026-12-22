/* SPDX-License-Identifier: GPL-3.0-only */
/* GLOW CAPS: the first mystic machine that is loaded, not built in (firmware/src/arcave/mm.h; docs/MACHINES.md), and the
 * example to start a machine of your own from.
 *
 * Version 3 (2026-12-01) is another game than versions 1 and 2 were, made for MM_API 2 (docs/MACHINE-MUSIC.md): HOLDING is
 * what the player does.
 *
 * Sixteen mushroom caps stand in a row, one for each key of the FM-1's bottom row, in the keyboard's four colours, under
 * the cave's roof. Light gathers on the roof over a cap as an icicle of light, as long as the light will last; a drop
 * falls from it, and then the light pours down on the cap in a thread while the icicle melts away. HOLD the cap's key
 * while the light pours: the cap opens, rises on its stem, sings its note of the tune for as long as it is held (a held
 * note: a->hold) and drinks. The score is the light drunk: a point for every half beat, more for a light drunk to the
 * last drop. A key pressed late still drinks the rest; a key pressed early waits, humming, for the drop.
 * A cap held in the dark only hums, and after a breath it falls asleep until its key is let go: so the hands must
 * follow the light.
 *
 *   PEBBLE   one light at a time, three beats long, on the bar; the first eight lights cost nothing whatever happens,
 *            after that a light of which less than a quarter was drunk takes a heart (five). As lights are drunk: longer
 *            and shorter ones, two overlapping, two together, a long one under the others, quick drops, a light that
 *            wanders to the next cap.
 *   ROCK     two overlapping from the start and all the rest sooner, a shorter warning, a shorter breath, four hearts,
 *            only two free lights, a third of a light to keep the heart; every point twice.
 *   CRYSTAL  everything nearly at once and then a light every beat, three hearts, half a light to keep the heart, and
 *            a cap that falls asleep in the hand takes a heart too: let go in time. Every point three times.
 *
 * The picture moves with the jukebox's tune (a->tune_env, a->beat ...), the knobs, the free buttons and the top row
 * touch the tune (a->nudge), and so does drinking well: see docs/MACHINE-MUSIC.md, "GLOW CAPS".
 * What it keeps (c->keep): byte 0 bit 0, a light has been drunk to the last drop once (the words HOLD ITS KEY are not
 * said any more). Versions 1 and 2 kept nothing, so their eight zero bytes read as "not yet". */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#define GC_NCAP 16
#define GC_LIVE 6                                /* lights that can be coming or pouring at once */
#define GC_NSP 14
#define GC_FALL 192                              /* the drop falls for this long before the light (256 a beat) */
#define GC_TIP 36                                /* the roof's teeth end here; an icicle hangs from there */
#define GC_PX(len) ((len) * 12 / 256)            /* an icicle's length: twelve dots a beat */

/* (tests, tests/run_arcave.sh GCPLAY=n: the game plays itself. 1: every cap held exactly while its light pours; 2: held
   only for the second half of each light; 3: held from its light's start and never let go. GCMODE=n: the game is
   played in mode n whatever the card says) */
#ifdef AC_TEST_GCMODE
#define GC_TESTMODE(c) ((c)->mode = AC_TEST_GCMODE)
#else
#define GC_TESTMODE(c) ((void)0)
#endif
#if defined DINGHY_HOST && !defined MM_MODULE
#define GC_LOG(...) printf(__VA_ARGS__)
#else
#define GC_LOG(...) ((void)0)
#endif

typedef struct { int32_t at, len, got; uint8_t on, cap, from, paid, touched, carried, rsv[2]; } gc_light_t;   /* at: the clock as it starts to pour; from: the cap it wandered from (255: none) */
typedef struct { int16_t x, y, vx, vy, t; uint8_t col, rsv; } gc_spore_t;
typedef struct {
    gc_light_t li[GC_LIVE];
    gc_spore_t sp[GC_NSP];
    uint32_t h[GC_NCAP];                         /* each cap: the note it holds */
    uint8_t st[GC_NCAP];                         /* its key: 0 up, 1 down and the cap awake, 2 down and the cap asleep */
    uint8_t kind[GC_NCAP];                       /* the voice asked for: 0 none, 1 the hum, 2 the open voice */
    int16_t dark[GC_NCAP];                       /* how long it has been held in the dark */
    int16_t open[GC_NCAP];                       /* how far open, 0..256 */
    int16_t pop_t[GC_NCAP];                      /* ms left of its pop */
    int32_t next, last_now;                      /* the clock at the next light's start (0: none set yet), at the last frame */
    int32_t sent, seen, pops, streak;            /* lights sent, ended, drunk by half or more, drunk full in a row */
    int32_t rock, from, hop_t, lastcap;          /* Rock: on which cap, hopped from which, how long ago */
    int32_t fly[2];                              /* the two fireflies' heights (sixteenths of a dot) */
    uint32_t fly_ms, seed;
    uint8_t flags, slept, rsv[2];                /* GS_...; a cap has fallen asleep in this game */
} gc_t;

enum { GS_VARY = 1, GS_TWO = 2, GS_CHORD = 4, GS_LONG = 8, GS_SPARK = 16, GS_WANDER = 32, GS_FAST = 64 };
/* how many lights must have been drunk before each of those comes, in each mode */
static const uint8_t GC_AT[3][7] = {{4, 10, 18, 26, 36, 48, 255}, {0, 0, 5, 12, 20, 28, 40}, {0, 0, 0, 6, 3, 10, 18}};
static const int16_t GC_LEAD[3] = {512, 384, 320};     /* a light is shown this long before it pours */
static const int16_t GC_BREATH[3] = {384, 256, 192};   /* a cap held in the dark stays awake this long */
static const int16_t GC_GRACE[3] = {128, 48, 16};      /* a key that comes late is given this much of what it missed */
static const uint8_t GC_FULL[3] = {12, 14, 15};        /* sixteenths of a light: drunk to the last drop */
static const uint8_t GC_LOSE[3] = {4, 5, 8};           /* fewer than this: gone by, a heart */
static const uint8_t GC_FREE[3] = {8, 2, 1};           /* the first lights of a game cost nothing */
static const uint8_t GC_HEARTS[3] = {5, 4, 3};
static const uint8_t GC_BACK[3] = {5, 10, 0};          /* so many full ones in a row: a heart back */

static const uint8_t GC_KEY[GC_NCAP] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};   /* the bottom row */
#define GC_ROW 0x5AD5AD5u                        /* those sixteen keys' bits; the eleven others are the top row */
static int32_t gc_x(int32_t i) { return 15 + i * 14; }
static int32_t gc_y(int32_t i) { return 186 - i * (15 - i) / 4; }   /* a low arch: the middle caps stand higher */

/* the words said over the game, a language each as the help (0: the English) */
enum { GW_HOLD, GW_TWO, GW_CHORD, GW_LONG, GW_SPARK, GW_WANDER, GW_FAST, GW_SLEEP, GW_N };
static const char *const GC_WORD[GW_N][7] = {
    {"HOLD ITS KEY", "HALTE SEINE TASTE", 0, "TIENS SA TOUCHE", 0, 0, 0},
    {"TWO AT A TIME", "ZWEI ZUGLEICH", 0, "DEUX \xC3\x80 LA FOIS", 0, 0, 0},
    {"TOGETHER", "ZUSAMMEN", 0, "ENSEMBLE", 0, 0, 0},
    {"A LONG ONE", "EIN LANGES", 0, "UNE LONGUE", 0, 0, 0},
    {"QUICK DROPS", "SCHNELLE TROPFEN", 0, "GOUTTES VIVES", 0, 0, 0},
    {"CARRY THE LIGHT", "TRAG DAS LICHT", 0, "PORTE LA LUMI\xC3\x88RE", 0, 0, 0},
    {"FASTER", "SCHNELLER", 0, "PLUS VITE", 0, 0, 0},
    {"LET GO IN THE DARK", "IM DUNKELN LOSLASSEN", 0, "L\xC3\x82""CHE DANS LE NOIR", 0, 0, 0},
};
static void gc_say(mm_ctx_t *c, const mm_api_t *a, int32_t w)
{
    const char *t = GC_WORD[w][c->lang < 7 ? c->lang : 0];
    a->say(t ? t : GC_WORD[w][0]);
}

static uint32_t gc_rnd(gc_t *s) { s->seed = s->seed * 1664525u + 1013904223u; return s->seed >> 16; }
static void gc_puff(gc_t *s, int32_t i, uint32_t col, int32_t n)
{
    int32_t k;
    for (k = 0; k < GC_NSP && n > 0; k++)
        if (s->sp[k].t <= 0) {
            s->sp[k].x = (int16_t)(gc_x(i) * 16); s->sp[k].y = (int16_t)((gc_y(i) - 12) * 16);
            s->sp[k].vx = (int16_t)((int32_t)(gc_rnd(s) % 33u) - 16); s->sp[k].vy = (int16_t)(-20 - (int32_t)(gc_rnd(s) % 24u));
            s->sp[k].t = 600; s->sp[k].col = (uint8_t)col; n--;
        }
}
static int32_t gc_busy(const gc_t *s, int32_t cap)
{
    int32_t k;
    for (k = 0; k < GC_LIVE; k++) if (s->li[k].on && s->li[k].cap == cap) return 1;
    return 0;
}
/* a cap for the next light: near the last one (the hand is there), never the same, never one with a light already */
static int32_t gc_pick(gc_t *s, int32_t near, int32_t reach)
{
    int32_t t, cap;
    for (t = 0; t < 12; t++) {
        cap = near + (int32_t)(gc_rnd(s) % (uint32_t)(2 * reach + 1)) - reach;
        if (cap >= 0 && cap < GC_NCAP && cap != near && !gc_busy(s, cap)) return cap;
    }
    for (cap = 0; cap < GC_NCAP; cap++) if (cap != near && !gc_busy(s, cap)) return cap;
    return -1;
}
static void gc_add(gc_t *s, mm_ctx_t *c, int32_t cap, int32_t at, int32_t len, int32_t from)
{
    int32_t k;
    if (cap < 0) return;
    for (k = 0; k < GC_LIVE; k++)
        if (!s->li[k].on) {
            gc_light_t *l = &s->li[k];
            l->on = 1; l->cap = (uint8_t)cap; l->from = (uint8_t)from; l->at = at; l->len = len; l->got = 0; l->paid = 0; l->touched = 0; l->carried = 0;
            s->lastcap = cap; s->sent++;
            GC_LOG("%6u ms  glow caps: light %d for cap %d, %d sixteenths long%s\n", (unsigned)c->ms, (int)s->sent, (int)cap, (int)(len / 64), from < 255 ? ", wandering" : "");
            (void)c;
            return;
        }
}
/* the light whose turn it is at s->next (or none: enough are on their way), and the clock moved on to the turn after */
static void gc_send(gc_t *s, mm_ctx_t *c)
{
    int32_t f = s->flags, m = c->mode, at = s->next, k, on = 0, lng = 0, cap, len, b;
    int32_t max = 1 + !!(f & GS_TWO) + !!(f & GS_CHORD) + !!(f & GS_LONG) + !!(f & GS_FAST);   /* how many at once (PEBBLE: three) */
    uint32_t r = gc_rnd(s);
    s->next += f & GS_FAST ? 256 : f & GS_TWO ? 512 : 1024;
    for (k = 0; k < GC_LIVE; k++) if (s->li[k].on && s->li[k].at + s->li[k].len > at) { on++; lng |= s->li[k].len >= 1536; }
    if (!m && max > 3) max = 3;
    if (on >= max) return;
    if (!s->sent) { gc_add(s, c, 8, at, 768, 255); return; }   /* (a game's first light: three beats, beside Rock) */
    if ((f & GS_LONG) && !lng && s->sent % 7 == 6) { gc_add(s, c, gc_pick(s, s->lastcap, 6), at, m ? 2048 : 1536, 255); return; }
    if ((f & GS_WANDER) && on + 2 <= max && r % 6u == 0u) {   /* two beats on one cap, then two on a neighbour */
        cap = gc_pick(s, s->lastcap, 6);
        if (cap < 0) return;
        b = cap + ((r >> 4 & 1u) ? 1 : -1) * (1 + (int32_t)(r >> 5 & 1u));
        if (b < 0 || b >= GC_NCAP || gc_busy(s, b)) b = cap + (cap < 8 ? 1 : -1);
        gc_add(s, c, cap, at, 512, 255);
        if (!gc_busy(s, b)) gc_add(s, c, b, at + 512, 512, cap);
        return;
    }
    if ((f & GS_SPARK) && r % 4u == 1u) { gc_add(s, c, gc_pick(s, s->lastcap, 3), at, 128, 255); return; }   /* a quick drop */
    len = !(f & GS_VARY) ? 768 : (f & GS_FAST) ? 256 + 256 * (int32_t)((r >> 8) % 3u) : m ? 512 + 256 * (int32_t)(r >> 8 & 1u)
        : (f & GS_TWO) ? 768 + 256 * (int32_t)(r >> 8 & 1u) : 512 + 256 * (int32_t)((r >> 8) % 3u);
    cap = gc_pick(s, s->lastcap, 5);
    gc_add(s, c, cap, at, len, 255);
    if ((f & GS_CHORD) && on + 2 <= max && (r >> 12) % 4u == 0u) gc_add(s, c, gc_pick(s, cap, 4), at, len, 255);   /* two together */
}
/* what has come by now (s->pops); a new thing is said */
static void gc_stage(gc_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t quiet)
{
    int32_t b, f = 0, nw;
    for (b = 0; b < 7; b++) if (s->pops >= GC_AT[c->mode][b]) f |= 1 << b;
    nw = f & ~s->flags;
    s->flags = (uint8_t)f;
    if (quiet || !nw) return;
    for (b = 6; b > 0; b--) if (nw >> b & 1) { gc_say(c, a, GW_TWO + b - 1); break; }
    GC_LOG("%6u ms  glow caps: after %d lights drunk, new 0x%02X\n", (unsigned)c->ms, (int)s->pops, (unsigned)nw);
}
/* a cap's voice: the hum of a cap held in the dark, or the open voice of a cap in the light (the vowel opening from
   U to A, a slow sway coming in) */
static uint32_t gc_voice(const mm_api_t *a, int32_t key, int32_t kind)
{
    int32_t n = a->key_note(key);
    if (kind == 2) { a->tone(235, 30, 500, 0); a->move(48, 300, 9, 0, 0, 0); return a->hold(n, MM_VOICE, 4200, 30, 500, 210, 420, 100); }
    return a->hold(n, MM_TRI, 1300, 50, 300, 190, 260, 40);
}

static void gc_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    gc_t *s = (GC_TESTMODE(c), st);
    if (c->mode > MM_CRYSTAL) c->mode = MM_PEBBLE;
    s->seed = c->ms * 2654435761u + 1u; s->rock = 7; s->from = 7; s->hop_t = 1000; s->lastcap = 7;
    s->last_now = (int32_t)c->beat_q8;
    c->lives = GC_HEARTS[c->mode];
    gc_stage(s, c, a, 1);
}
static void gc_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    gc_t *s = (GC_TESTMODE(c), st);
    int32_t now = (int32_t)c->beat_q8, dq = now - s->last_now, m = c->mode > MM_CRYSTAL ? 0 : c->mode, mult = 1 + m, k, i, ndrink = 0, lng = 0;
    uint32_t keys = c->keys, lit = 0, coming = 0, drinks = 0, p;
    s->last_now = now;
    if (dq < 0) dq = 0;
    if (dq > 96) dq = 96;
    if (!s->next || s->next - now > 4096 || now - s->next > 2048) {   /* the first light, or the tune was changed: on a beat
                                                    some three beats on, and on the tune's bar where it says where that is */
        for (k = 0; k < GC_LIVE; k++) s->li[k].on = 0;
        s->next = ((now >> 8) + 3) << 8;
        p = a->tune_pos();
        if (MMT_LIVE(p)) s->next = ((now >> 8) + 4 - (int32_t)(MMT_STEP(p) >> 2) + (MMT_STEP(p) >> 2 > 1u ? 4 : 0)) << 8;
    }
    while (s->next - now <= GC_LEAD[m]) gc_send(s, c);
    s->hop_t += c->dt;
    for (i = 0; i < GC_NCAP; i++) if (s->pop_t[i] > 0) s->pop_t[i] = (int16_t)(s->pop_t[i] - c->dt);
    for (k = 0; k < GC_NSP; k++)
        if (s->sp[k].t > 0) {
            s->sp[k].t = (int16_t)(s->sp[k].t - c->dt);
            s->sp[k].x = (int16_t)(s->sp[k].x + s->sp[k].vx * c->dt / 16); s->sp[k].y = (int16_t)(s->sp[k].y + s->sp[k].vy * c->dt / 16);
        }
    /* the knobs, the free buttons and the top row play with the tune (never needed to score): each knob leans on a part
       of it, a button gives one a push, FX held rests the drums, a top key scatters glints */
    {
        static const uint8_t KNOB[7] = {MMN_SPARK, MMN_OPEN, MMN_BASS, MMN_ARP, MMN_LEAD, MMN_DRUMS, MMN_HUSH};   /* SELECT, ALGORITHM, KNOB 1-4, PRESETS */
        static const uint8_t BTN[6][2] = {{MMB_ARP, MMN_ARP}, {MMB_SEQ, MMN_DRUMS}, {MMB_ENV, MMN_OPEN}, {MMB_LFO, MMN_LEAD}, {MMB_EDIT, MMN_BASS}, {MMB_SAVE, MMN_SPARK}};
        for (k = 0; k < 7; k++) { int32_t e = c->enc[k] < 0 ? -c->enc[k] : c->enc[k]; if (e) a->nudge(KNOB[k], 44 * (e > 3 ? 3 : e)); }
        for (k = 0; k < 6; k++) if (c->bdown >> BTN[k][0] & 1u) a->nudge(BTN[k][1], 150);
        if (c->bdown >> MMB_SCL & 1u) a->nudge((int32_t)(gc_rnd(s) % 5u), 150);   /* SEL: one of the five parts, whichever */
        if (((c->btn | c->bdown) >> MMB_FX & 1u) && a->nudge_level(MMN_HUSH) < 100) a->nudge(MMN_HUSH, 30);
        for (k = 0; k < MM_NKEY; k++)
            if ((c->kdown >> k & 1u) && !(GC_ROW >> k & 1u)) { a->sfx(a->key_note(k) + 12, 0, 160, MM_TRI, 1300, 4, 70); a->nudge(MMN_SPARK, 70); }
    }
    /* where the light is, and where it is coming */
    for (k = 0; k < GC_LIVE; k++) {
        gc_light_t *l = &s->li[k];
        if (!l->on) continue;
        if (now >= l->at) lit |= 1u << l->cap; else if (l->at - now <= GC_LEAD[m]) coming |= 1u << l->cap;
        if (now >= l->at && now - dq < l->at && m == MM_PEBBLE && !(c->keep[0] & 1u) && s->seen < 3) gc_say(c, a, GW_HOLD);
    }
#ifdef AC_TEST_GCPLAY
    keys &= ~GC_ROW;
    for (k = 0; k < GC_LIVE; k++) {
        gc_light_t *l = &s->li[k];
        if (!l->on || now < l->at) continue;
        if (AC_TEST_GCPLAY == 2 && now < l->at + l->len / 2) continue;
        keys |= 1u << GC_KEY[l->cap];
    }
    if (AC_TEST_GCPLAY == 3) for (i = 0; i < GC_NCAP; i++) if (s->st[i]) keys |= 1u << GC_KEY[i];
#endif
    /* the caps: a key down wakes its cap, which sings for as long as it is held, openly in the light and humming in the
       dark; held in the dark for longer than a breath it falls asleep. The firmware lets every note go when the game is
       held (REC's question, HOME): a handle that died so is held anew here while its key is still down */
    for (i = 0; i < GC_NCAP; i++) {
        int32_t key = GC_KEY[i], want;
        if (!(keys >> key & 1u)) {
            if (s->h[i]) a->let(s->h[i]);
            s->h[i] = 0; s->st[i] = 0; s->kind[i] = 0; s->dark[i] = 0;
            continue;
        }
        if (!s->st[i]) { s->st[i] = 1; s->dark[i] = 0; if (i != s->rock) { s->from = s->rock; s->rock = i; s->hop_t = 0; } }
        if (s->st[i] != 1) continue;
        if (lit >> i & 1u) s->dark[i] = 0;
        else if (!(coming >> i & 1u) && (s->dark[i] = (int16_t)(s->dark[i] + dq)) > GC_BREATH[m]) {
            s->st[i] = 2; s->streak = 0;
            if (s->h[i]) a->let(s->h[i]);
            s->h[i] = 0; s->kind[i] = 0;
            GC_LOG("%6u ms  glow caps: cap %d fell asleep\n", (unsigned)c->ms, (int)i);
            if (!s->slept) { s->slept = 1; gc_say(c, a, GW_SLEEP); }
            if (m == MM_CRYSTAL) {               /* CRYSTAL: let go in time, or a heart */
                a->sfx(43, 0, 220, MM_SAW, 2200, 2, 60);
                if (--c->lives <= 0) { a->over(); return; }
            }
            continue;
        }
        want = lit >> i & 1u ? 2 : 1;
        if (s->kind[i] != want || (s->h[i] && !a->holding(s->h[i]))) {
            if (s->h[i]) a->let(s->h[i]);
            s->h[i] = gc_voice(a, key, want); s->kind[i] = (uint8_t)want;
        }
    }
    /* the lights: drunk while their cap is awake under them, a point for every half beat; and a light run dry */
    for (k = 0; k < GC_LIVE; k++) {
        gc_light_t *l = &s->li[k];
        int32_t lo, hi, n, six;
        if (!l->on) continue;
        i = l->cap;
        lo = now - dq > l->at ? now - dq : l->at; hi = now < l->at + l->len ? now : l->at + l->len;
        if (now >= l->at && l->from < 255 && !l->carried) {   /* a wandering light arrives: carried, if both caps were held */
            l->carried = 1;
            if (s->st[i] == 1 && s->st[l->from] == 1) {
                l->carried = 2; c->score += 3 * mult; a->nudge(MMN_LEAD, 140);
                gc_puff(s, i, (uint32_t)(MMC_ZONE0 + c->zone[GC_KEY[i]]), 3);
                GC_LOG("%6u ms  glow caps: the light carried from cap %d to cap %d\n", (unsigned)c->ms, (int)l->from, (int)i);
            }
        }
        if (hi > lo && s->st[i] == 1) {
            if (!l->touched) { l->touched = 1; n = lo - l->at; l->got += n < GC_GRACE[m] ? n : GC_GRACE[m]; }
            l->got += hi - lo;
            if (l->got > l->len) l->got = l->len;
            n = l->got / 128 - l->paid;
            if (n > 0) { c->score += n * mult; l->paid = (uint8_t)(l->paid + n); }
            drinks |= 1u << i; ndrink++; lng |= l->len >= 1536;
        }
        if (now < l->at + l->len) continue;
        l->on = 0; s->seen++;
        six = l->got * 16 / l->len;
        if (six >= GC_FULL[m]) {                 /* to the last drop: more points, spores, a chime, glints in the tune */
            c->score += (l->len < 256 ? 1 : 2 + l->len / 512) * mult;
            s->pops++; s->streak++; s->pop_t[i] = 320;
            gc_puff(s, i, (uint32_t)(MMC_ZONE0 + c->zone[GC_KEY[i]]), 4);
            a->sfx(a->key_note(GC_KEY[i]) + 12, 0, 200, MM_SINE, 1700, 3, 110);
            a->nudge(MMN_SPARK, 110);
            if (!(c->keep[0] & 1u)) { c->keep[0] |= 1u; a->keep_changed(); }
            if (GC_BACK[m] && !(s->streak % GC_BACK[m]) && c->lives < GC_HEARTS[m]) { c->lives++; a->sfx(84, 60, 260, MM_SINE, 1800, 3, 120); }
        } else if (six >= GC_LOSE[m]) { s->streak = 0; if (six >= 8) s->pops++; }
        else {
            s->streak = 0;
            if (s->seen > GC_FREE[m]) {
                if (m) a->sfx(43, 0, 220, MM_SAW, 2200, 2, 60); else a->sfx(48, 0, 260, MM_TRI, 1800, 6, 60);
                c->lives--;
            }
        }
        GC_LOG("%6u ms  glow caps: light on cap %d ran dry, %d sixteenths of it drunk%s, %d hearts, %d points\n", (unsigned)c->ms, (int)i, (int)six,
               six >= GC_FULL[m] ? " (full)" : six >= GC_LOSE[m] ? "" : s->seen > GC_FREE[m] ? " (a heart)" : " (free)", (int)c->lives, (int)c->score);
        if (c->lives <= 0) { a->over(); return; }
        gc_stage(s, c, a, 0);
    }
    /* drinking leans on the tune: it opens (more with more caps drinking), and a long light drunk brings the bass up */
    if (ndrink && a->nudge_level(MMN_OPEN) < (ndrink > 4 ? 224 : ndrink * 56)) a->nudge(MMN_OPEN, 14);
    if (lng && a->nudge_level(MMN_BASS) < 140) a->nudge(MMN_BASS, 10);
    for (i = 0; i < GC_NCAP; i++) {              /* each cap opening and closing; the lights */
        int32_t want = drinks >> i & 1u ? 256 : s->st[i] == 1 ? 90 : 0, d = c->dt * 2;
        s->open[i] = (int16_t)(s->open[i] < want ? (s->open[i] + d > want ? want : s->open[i] + d) : (s->open[i] - d < want ? want : s->open[i] - d));
        if (lit >> i & 1u) c->led_keys |= 1u << GC_KEY[i]; else if (coming >> i & 1u) c->led_glow |= 1u << GC_KEY[i];
    }
}

/* one light's icicle, drop and thread over cap i: d the clock since it began to pour (negative: still coming), top the
   cap's top, drunk: its cap is drinking it */
static void gc_light_draw(mm_ctx_t *c, const mm_api_t *a, int32_t i, int32_t d, int32_t len, int32_t lead, int32_t top, int32_t drunk)
{
    int32_t x = gc_x(i), full = GC_PX(len), n;
    mm_col_t col = c->col[MMC_ZONE0 + c->zone[GC_KEY[i]]];
    if (full > 100) full = 100;
    if (full < 5) full = 5;
    if (d < 0) {                                 /* gathering: the icicle grows, then its drop falls */
        n = lead > GC_FALL ? (lead + d) * full / (lead - GC_FALL) : full;
        if (n > full) n = full;
        if (n < 1) return;
        a->alpha(150); a->rect(x - 2, GC_TIP, 5, n, col);
        a->alpha(256); a->rect(x, GC_TIP, 1, n, c->col[MMC_TEXT]);
        if (d >= -GC_FALL) { n = GC_TIP + full + (top - GC_TIP - full) * (GC_FALL + d) / GC_FALL; a->disc(x, n, 2, c->col[MMC_TEXT]); }
        return;
    }
    n = full * (len - d) / len;                  /* pouring: the icicle melts as the light is used up */
    a->alpha(256);
    a->rect(x - 2, GC_TIP, 5, n, col); a->rect(x - 1, GC_TIP, 3, n, c->col[MMC_TEXT]);
    if (GC_TIP + n >= top) return;
    if (drunk) { a->alpha(150); a->rect(x - 1, GC_TIP + n, 3, top - GC_TIP - n, col); a->alpha(256); a->rect(x, GC_TIP + n, 1, top - GC_TIP - n, c->col[MMC_TEXT]); }
    else { a->alpha(90 + (int32_t)(c->ms >> 5 & 1u) * 50); a->rect(x, GC_TIP + n, 1, top - GC_TIP - n, c->col[MMC_TEXT]); a->alpha(256); }
}
static void gc_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    gc_t *s = (GC_TESTMODE(c), st);
    int32_t now = (int32_t)c->beat_q8, i, k, m = c->mode > MM_CRYSTAL ? 0 : c->mode, play = c->state == MM_PLAY;
    int32_t x0 = MM_VX0(c), x1 = MM_VX1(c);     /* (MMF_SIDES: the picture's edges; 0 and 240 on an FM-1) */
    /* the tune (the jukebox's own clock, not the game's, which stands still while the game is held): with another
       player than the jukebox's tune only the beat is there, and the picture lives on that */
    uint32_t pos = a->tune_pos();
    int32_t live = (int32_t)MMT_LIVE(pos), beat = a->beat(48), kick = live ? a->tune_env(MMT_KICK, 40) : beat / 2,
            snare = a->tune_env(MMT_SNARE, 40), hat = live ? a->tune_env(MMT_HAT, 20) : 0, dms = (int32_t)(c->ms - s->fly_ms);
    int32_t dcap = -1, dd = 0, rise;             /* (under the cards: one light after another, for show) */
    static const uint8_t MOSS[4][2] = {{38, 74}, {96, 104}, {152, 66}, {206, 96}};
    s->fly_ms = c->ms;
    if (dms < 0 || dms > 100) dms = 100;
    if (!play) { dcap = (int32_t)(a->hash((uint32_t)now >> 10) % GC_NCAP); dd = (now & 1023) - 384; }
    a->alpha(256);
    a->rect(x0, 0, x1 - x0, 240, c->col[MMC_BG]);
    for (k = 0; k < 4; k++) {                    /* moss glowing far back on the wall, a patch for each of the tune's four
                                                    chords: the one that sounds is lit, and swells as the chord comes */
        int32_t on = live && (int32_t)MMT_CHORD(pos) == k;
        a->alpha(on ? 30 + a->tune_env(MMT_PAD, 192) * 34 / 256 + beat / 16 : 9 + (live ? 0 : beat / 20));
        a->disc(MOSS[k][0], MOSS[k][1], on ? 19 : 15, c->col[MMC_CAP0 + (k + 1) % 5]);
    }
    for (i = 0; i < 26; i++) {                   /* spores hanging in the dark, each breathing in its own time; they glint on
                                                    the hat and sink a dot on the kick */
        uint32_t h = a->hash((uint32_t)i * 97u + 5u);
        a->alpha(40 + (a->sin((int32_t)(c->ms * 9u + h)) + 16384) * 60 / 32768 + (i & 1 ? hat * 140 / 256 : beat / 6));
        a->rect((int32_t)(h % 240u), 40 + (int32_t)((h >> 8) % 112u) + (kick > 128), 1, 1, c->col[MMC_CAP0 + i % 5]);
    }
    for (i = 0; c->mx && i < 36; i++) {          /* as many again in each side, placed over the widest side (160) so they
                                                    stand still whatever c->mx is; the edges keep the rest out */
        uint32_t h = a->hash((uint32_t)i * 89u + 1007u);
        int32_t d = (int32_t)(h % 160u);
        a->alpha(40 + (a->sin((int32_t)(c->ms * 9u + h)) + 16384) * 60 / 32768 + (i & 1 ? hat * 140 / 256 : beat / 6));
        a->rect(i & 1 ? 240 + d : -1 - d, 40 + (int32_t)((h >> 8) % 112u) + (kick > 128), 1, 1, c->col[MMC_CAP0 + i % 5]);
    }
#if AC_WINTER
    if (WN_ON(a)) {                              /* (the winter skin, docs/WINTER.md: snow in the cave; every cap, light, key and its colour as they are) */
        a->alpha(150); wm_snow(a, c->ms, 91u, 20, 0, 240, 40, 204, 12, 1, WNC_FROST); a->alpha(256);
        for (i = 0; c->mx && i < 2; i++) {       /* (the sides: a tree, a snowman, presents) */
            int32_t sx = i ? 240 : -c->mx;
            a->alpha(170); wm_snow(a, c->ms, 95u + (uint32_t)i, c->mx / 6, sx, sx + c->mx, 40, 204, 12, 1, WNC_ICE); a->alpha(256);
            if (c->mx >= 50) {
                wm_tree(a, i ? 268 : -30, 206, 64, c->ms, 5u + (uint32_t)i, WN_FILL(a));
                wm_gift(a, i ? 286 : -12, 206, 11, 10, i ? WNC_BLUE : WNC_RED, WNC_GOLD);
            }
            if (c->mx >= 90) wm_snowman(a, i ? 312 : -70, 206, 300, i ? -1 : 1, WN_FILL(a));
        }
    }
#endif
    for (k = 0; k < 2; k++) {                    /* two fireflies: one flies at the height of the tune's lead, one at its
                                                    arpeggio's, and each flares as its part sounds */
        int32_t part = k ? MMT_ARP : MMT_LEAD, env = live ? a->tune_env(part, 60) : beat / 3,
                want = (live ? 140 - a->tune_height(part) * 84 / 256 : 98 + a->sin((int32_t)(c->ms * (5u + 2u * (uint32_t)k))) * 30 / 16384) * 16,
                x = 120 + a->sin((int32_t)(c->ms * (3u + (uint32_t)k)) + k * 21000) * (96 - 20 * k) / 16384;
        if (!s->fly[k]) s->fly[k] = want;
        s->fly[k] += (want - s->fly[k]) * dms / 160;
        a->alpha(50 + env * 150 / 256); a->disc(x, s->fly[k] / 16, 2 + env / 90, c->col[k ? MMC_CAP2 : MMC_CAP4]);
        a->alpha(256); a->rect(x, s->fly[k] / 16, 1 + !k, 1 + !k, c->col[MMC_TEXT]);
    }
    a->alpha(256);
    a->rect(x0, 0, x1 - x0, 30, c->col[MMC_PANEL]);   /* the roof, a tooth of it over each cap; the teeth glint on the snare */
    a->line(x0, 30, x1 - 1, 30, c->col[MMC_RIM]);
    for (i = 0; i < GC_NCAP; i++) {
        a->rect(gc_x(i) - 2, 31, 5, 2, c->col[MMC_PANEL]); a->rect(gc_x(i) - 1, 33, 3, 2, c->col[MMC_PANEL]);
        a->rect(gc_x(i), 35, 1, 1, c->col[MMC_RIM]);
    }
    if (snare > 0) { a->alpha(snare); for (i = 0; i < GC_NCAP; i++) a->rect(gc_x(i), 34, 1, 2, c->col[MMC_TEXT]); a->alpha(256); }
#if AC_WINTER
    if (WN_ON(a)) for (i = 0; i < GC_NCAP - 1; i++) wm_icicles(a, gc_x(i) + 4, gc_x(i) + 11, 31, (uint32_t)i * 7u, 6, WNC_FROST);   /* (ice between the teeth, not over a cap) */
#endif
    for (k = 0; k < MMN_N; k++) {                /* seven glow-worms in the roof: each lit while its nudge is on the tune */
        int32_t lv = a->nudge_level(k);
        a->alpha(lv ? 110 + lv * 146 / 255 : 60);
        a->disc(84 + k * 12, 14, lv ? 2 + lv / 100 : 1, c->col[lv ? MMC_CAP0 + k % 5 : MMC_MUTE]);
    }
    a->alpha(256);
    a->rect(x0, 206, x1 - x0, 34, c->col[MMC_PANEL]);   /* the ground they stand in, on to the edges: its rim thumps with the
                                                    kick, and a glow runs along it where the bass is */
    a->line(x0, 206, x1 - 1, 206, c->col[MMC_RIM]);
#if AC_WINTER
    if (WN_ON(a)) { wm_drift(a, -4, 244, 206, 2, 21u, WNC_SNOW); if (c->mx) { wm_drift(a, x0, 1, 206, 2, 22u, WNC_SNOW); wm_drift(a, 239, x1, 206, 2, 23u, WNC_SNOW); } }
#endif
    if (kick > 0) { a->alpha(kick * 200 / 256); a->rect(x0, 204, x1 - x0, 2, c->col[MMC_RIM]); }
    if (live && a->tune_env(MMT_BASS, 96) > 0) {
        a->alpha(a->tune_env(MMT_BASS, 96));
        a->rect(10 + a->tune_height(MMT_BASS) * 190 / 256, 207, 30, 2, c->col[MMC_CAP1]);
    }
    a->alpha(256);
    for (k = 0; play && k < GC_LIVE; k++) {      /* a wandering light's way along the roof, a bead on it going over */
        const gc_light_t *l = &s->li[k];
        int32_t j, xa, xb;
        if (!l->on || l->from == 255 || l->at - now > GC_LEAD[m] + 512) continue;
        xa = gc_x(l->from); xb = gc_x(l->cap);
        a->alpha(150); a->line(xa, 32, xb, 32, c->col[MMC_TEXT]);
        j = 512 - (l->at - now); j = j < 0 ? 0 : j > 512 ? 512 : j;
        a->alpha(256); a->disc(xa + (xb - xa) * j / 512, 32, 2, c->col[MMC_TEXT]);
    }
    for (i = 0; i < GC_NCAP; i++) {
        int32_t x = gc_x(i), key = GC_KEY[i], r, d = 9999, len = 0, open, asleep, held, drink, pop, y, lit, coming;
        mm_col_t col = c->col[MMC_ZONE0 + c->zone[key]];
        if (play) {
            for (k = 0; k < GC_LIVE; k++)
                if (s->li[k].on && s->li[k].cap == i && s->li[k].at - now <= GC_LEAD[m] && (d == 9999 || now - s->li[k].at > d)) { d = now - s->li[k].at; len = s->li[k].len; }
            open = s->open[i]; asleep = s->st[i] == 2; held = s->st[i] == 1;
        } else {
            if (i == dcap && dd < 512) { d = dd; len = 512; }
            asleep = 0; held = d != 9999 && d >= 0; open = held ? (d < 64 ? d * 4 : 256) : 0;
        }
        lit = d != 9999 && d >= 0; coming = d != 9999 && d < 0; drink = lit && held;
        pop = play && s->pop_t[i] > 0 ? s->pop_t[i] : 0;
        y = gc_y(i) - open * 8 / 256;
        r = 6 + open * 3 / 256 + pop / 80;
        if (d != 9999) gc_light_draw(c, a, i, d, len, play ? GC_LEAD[m] : 384, y - r, drink);
        a->alpha(256);
        a->rect(x - 1, y, 3, 206 - y, c->col[MMC_MUTE]);                              /* its stem */
        /* its key in the ground: an outline when its light is coming, full while it pours, and sunk while it is held */
        k = 212 + 2 * (c->state == MM_PLAY && (c->keys >> key & 1u));
        if (lit) { a->rect(x - 5, k, 11, 14, col); a->box(x - 5, k, 11, 14, c->col[MMC_TEXT]); }
        else if (coming) { a->alpha(120 + beat / 2); a->box(x - 5, k, 11, 14, col); }
        else { a->alpha(play && (c->keys >> key & 1u) ? 200 : 70); a->box(x - 5, k, 11, 14, c->col[MMC_MUTE]); }
        /* the cap: dim and breathing with the beat when nothing is asked of it, brighter as its light comes, full in
           the light; grey when asleep; flickering when its breath in the dark is running out */
        if (asleep) { a->alpha(256); col = c->col[MMC_MUTE]; }
        else if (drink || pop) a->alpha(256);
        else if (held && play && s->dark[i] > GC_BREATH[m] / 2) a->alpha(c->ms >> 6 & 1u ? 230 : 110);
        else if (lit || held) a->alpha(215);
        else if (coming) a->alpha(150 + beat / 4);
        else a->alpha(92 + beat / 4 + (live ? a->tune_env(i & 1 ? MMT_ARP : MMT_LEAD, 30) / 10 : 0));
        a->disc(x, y, r, col);
        a->alpha(256);
        a->rect(x - r - 1, y + 1, 2 * r + 3, r + 1, c->col[MMC_BG]);                  /* (a dome: the disc's lower half goes) */
        a->rect(x - 1, y + 1, 3, r + 1, c->col[MMC_MUTE]);
#if AC_WINTER
        if (WN_ON(a)) {                          /* (snow on the cap; a cap that drinks has shaken it off) */
            a->alpha(drink ? 0 : asleep ? 110 : 220);
            a->rect(x - r / 2, y - r, r / 2 * 2 + 1, 2, WNC_SNOW); a->rect(x - r / 2 - 1, y - r + 2, 3, 1, WNC_SNOW); a->rect(x + r / 2 - 1, y - r + 2, 3, 1, WNC_SNOW);
            a->alpha(256);
        }
#endif
        if (drink) { a->alpha(130 + beat / 3); a->arc(x, y, r + 3 + beat / 100, r + 3 + beat / 100, 32768, 65536, c->col[MMC_TEXT], 0); a->alpha(256); }
        else if (held) a->arc(x, y, r + 1, r + 1, 32768, 65536, c->col[MMC_TEXT], 0);   /* the key held: a rim of light */
    }
    for (k = 0; k < GC_NSP; k++)
        if (s->sp[k].t > 0) { a->alpha(s->sp[k].t * 256 / 600); a->rect(s->sp[k].x / 16, s->sp[k].y / 16, 2, 2, c->col[s->sp[k].col]); }
    a->alpha(256);
    {   /* Rock, on the cap last held (under the cards: on the cap that is shown): a hop of a fifth of a second from the one
           before, and up with the cap as it rises */
        int32_t t = s->hop_t > 200 ? 200 : s->hop_t, to = play || c->state == MM_OVER ? s->rock : 7, fr = play ? s->from : to, x, y;
        rise = play ? s->open[to] * 8 / 256 : 0;
        if (!play) t = 200;
        x = gc_x(fr) + (gc_x(to) - gc_x(fr)) * t / 200;
        y = gc_y(fr) + (gc_y(to) - rise - gc_y(fr)) * t / 200 - 16 - t * (200 - t) / 500 - (play ? s->open[to] * 3 / 256 : 0);
        a->rock(x, y, 420, (int32_t)c->ms * 6, 256);
    }
}

static const char *const GC_HELP[7] = {
    "LIGHT GATHERS ON THE ROOF OVER A CAP, THEN POURS DOWN ON IT. HOLD THAT CAP'S KEY WHILE THE LIGHT POURS: THE CAP OPENS, SINGS AND DRINKS. LET GO WHEN THE LIGHT RUNS DRY: A CAP HELD IN THE DARK FALLS ASLEEP. THE KNOBS PLAY WITH THE TUNE.",
    "LICHT SAMMELT SICH AN DER DECKE \xC3\x9C""BER EINEM HUT UND RINNT DANN AUF IHN HERAB. HALTE SEINE TASTE, SOLANGE DAS LICHT RINNT: DER HUT \xC3\x96""FFNET SICH, SINGT UND TRINKT. LASS LOS, WENN DAS LICHT VERSIEGT: EIN HUT, DER IM DUNKELN GEHALTEN WIRD, SCHL\xC3\x84""FT EIN. DIE KN\xC3\x96PFE SPIELEN MIT DER MUSIK.",
    0,
    "LA LUMI\xC3\x88RE S'AMASSE AU PLAFOND AU-DESSUS D'UN CHAPEAU, PUIS COULE SUR LUI. TIENS SA TOUCHE TANT QUE LA LUMI\xC3\x88RE COULE : LE CHAPEAU S'OUVRE, CHANTE ET BOIT. L\xC3\x82""CHE QUAND LA LUMI\xC3\x88RE TARIT : UN CHAPEAU TENU DANS LE NOIR S'ENDORT. LES BOUTONS JOUENT AVEC LA MUSIQUE.",
    0, 0, 0,                                     /* (Dansk, Español, Türkçe, Nederlands: on hold, the English is shown) */
};
static const uint8_t GC_SIGN[32] = {
    0x07, 0xE0, 0x1F, 0xF8, 0x3F, 0xFC, 0x7B, 0xDE, 0x7F, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFE,
    0x03, 0xC0, 0x03, 0xC0, 0x03, 0xC0, 0x03, 0xC0, 0x03, 0xC0, 0x07, 0xE0, 0x07, 0xE0, 0x00, 0x00,
};
MM_MACHINE(glowcaps) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(gc_t), 16, 104, 0, 0,   /* (the winter skin's file: main's version and 100, docs/WINTER.md) */
#else
    MM_MAGIC, MM_API, sizeof(gc_t), 16, 4, 0, 0,   /* version 4 (F1, 2026-12-03): EDIT is its own (the bass nudge); 3 (2026-12-01):
                                                    the holding game, for MM_API 2 */
#endif
    3, 5, 40, MMF_SIDES | MMF_MODES | MMF_EDIT,  /* the fourth of the five colours; five hearts (the game sets its mode's own);
                                                    a ticket for every 40 points; it draws its sides; three difficulties; EDIT
                                                    nudges the bass (firmware before MM_REV 3 still opens UPGRADES there) */
    "GLOW CAPS", GC_HELP, GC_SIGN,
    gc_start, gc_tick, gc_draw,
};
