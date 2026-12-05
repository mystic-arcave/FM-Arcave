/* SPDX-License-Identifier: GPL-3.0-only */
/* NIGHT BLOOM: four knobs turn four petals round a flower, one to a ring, a click a twenty-fourth of a turn. Spores
 * curl in from beyond the screen to their rings; catch each on its petal before it reaches the flower. Machine number
 * 2, one of the three the firmware carried itself until 2026-12-03 (docs/MACHINES.md, "Machine numbers"): now a loaded
 * machine (MM_API 3), the same game, picture, sounds and lesson as it was in ac_mach.h and ac_mtutor.h. The browser's
 * game and the tests compile this very file in (ac_slots.h, MM_TWINS); the FM-1 runs it from its ledge's slot.
 *
 * Moved, not changed: every number, colour, sound and timing is the built-in one's (tests/bloom_test.sh compares a
 * PEBBLE game catch for catch with the one from before the modes). Where it used the firmware's own state it now asks
 * a->fw for it: the jukebox's own clock (MMW_CLOCK) and how long the game was held (MMW_HELD), the frame's game clock
 * (MMW_GAME_MS), the MISS flash (MMW_FLASH), the button lights (MMW_LEDS), the cave's sky (MMW_SKY), a part's age in the
 * tune (MMW_TUNE_AGE), a panned note (MMW_SFX_EX), the lesson page's clock (MMW_PAGE_MS). Its texts are its own, in the
 * seven languages the firmware had them in.
 *
 *   PEBBLE   the game as it always was.
 *   ROCK     the rings join sooner, a spore is six beats on its way instead of seven, the petals a little narrower, the
 *            pace quickens sooner, and a wind turns every petal slowly, each ring's its own way. A catch scores twice.
 *   CRYSTAL  all of that again (five beats, more wind), and one spore in three comes in another ring's colour, a white
 *            diamond round it, showing its own only as it nears the rings. A catch scores three times.
 * HOME is its lesson: KNOB 1 steers the petal onto its spore; each spore on its colour (only shown); SELECT's ring;
 * ALGORITHM's. It keeps nothing of its own in c->keep (its bests and modes are the frame's, by its number). */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#if defined DINGHY_HOST && !defined MM_MODULE
#define NB_LOG(...) printf(__VA_ARGS__)
#else
#define NB_LOG(...) ((void)0)
#endif

static int32_t nb_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t nb_max(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t nb_abs(int32_t a) { return a < 0 ? -a : a; }
static int32_t nb_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t nb_cos(const mm_api_t *a, int32_t t) { return a->sin(t + 16384); }
/* sin(time * rate + phase): rate in tenths of a radian a second (ac_art.h tsin) */
static int32_t nb_tsin(const mm_api_t *a, uint32_t ms, uint32_t rate10, int32_t phase)
{
    return a->sin((int32_t)(((uint64_t)ms * (rate10 * 1068u)) >> 10) + phase);
}
static int32_t nb_pulse(const mm_api_t *a, uint32_t ms, uint32_t period)   /* 0..256, a slow sine (ac_base.h ipulse) */
{
    return 128 + (a->sin((int32_t)((ms % period) * 65536u / period)) >> 7);
}
static int32_t nb_ease(int32_t t)                /* 0..256 -> 0..256, slow at both ends (ac_base.h ease8) */
{
    t = nb_clamp(t, 0, 256);
    return t < 128 ? (2 * t * t) >> 8 : 256 - ((2 * (256 - t) * (256 - t)) >> 8);
}
static mm_col_t nb_mix(mm_col_t d, mm_col_t s, uint32_t a)   /* d toward s, a 0..32 (ac_base.h mix565) */
{
    uint32_t x = (d | (uint32_t)d << 16) & 0x07E0F81Fu, y = (s | (uint32_t)s << 16) & 0x07E0F81Fu;
    x = (x + (((y - x) * a) >> 5)) & 0x07E0F81Fu;
    return (mm_col_t)(x | x >> 16);
}
#define NB_HEX(h) MM_RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)
#define NB_TH(c) (c)->col
#define NB_TLH(s) ((s) * 8)                      /* a line's height at scale s (ac_base.h TLH) */
static const uint8_t NB_PEN[5] = {0, 2, 4, 7, 9};   /* the pentatonic steps (ac_music.h SC_PEN) */
/* the jukebox's own clock, 96 ticks a beat (ac_mz.h's tr_now_q8() >> 8), and the ticks this game was held */
static uint32_t nb_tk(const mm_api_t *a) { return (uint32_t)a->fw(MMW_CLOCK, 0, 0) >> 8; }
static uint32_t nb_held(const mm_api_t *a) { return (uint32_t)a->fw(MMW_HELD, 0, 0); }
static int nb_dark(const mm_api_t *a) { return (int)(a->fw(MMW_THEME, 0, 1) >> 1 & 1); }
/* a note with its pan (ac_synth.h sfx_ex) */
static void nb_sfx(const mm_api_t *a, int32_t note, int32_t dur, int32_t wave, int32_t vol, int32_t att, int32_t send, int32_t pan, int32_t sweep)
{
    int32_t v[10];
    v[0] = note; v[1] = 0; v[2] = dur; v[3] = wave; v[4] = vol; v[5] = att; v[6] = send; v[7] = 0; v[8] = pan; v[9] = sweep;
    a->fw(MMW_SFX_EX, (intptr_t)v, 0);
}
/* (the wide picture) rows y .. y + h - 1 across both sides (ac_base.h SIDE_RECT) */
static void nb_side_rect(const mm_ctx_t *c, const mm_api_t *a, int32_t y, int32_t h, mm_col_t col)
{
    if (!c->mx) return;
    a->rect(MM_VX0(c), y, c->mx, h, col); a->rect(240, y, c->mx, h, col);
}

/* ---------------------------------------------------------------- its words, a language each (0: the English one) */
static const char *const NB_HELP[7] = {
    "KNOB 1 TURNS THE FIRST PETAL\nSELECT, ALGORITHM, THEN KNOB 2 JOIN AS YOU GO\nCATCH EACH SPORE ON ITS OWN COLOUR\nAN ARROW POINTS TO EACH NEW KNOB",
    "KNOB 1 DREHT DAS ERSTE BLATT\nSELECT, ALGORITHM, DANN KNOB 2 KOMMEN DAZU\nFANG JEDE SPORE MIT IHRER FARBE\nEIN PFEIL ZEIGT AUF JEDEN NEUEN KNOPF",
    "KNOB 1 DREJER DET F\xC3\x98RSTE BLAD\nSELECT, ALGORITHM, S\xC3\x85 KNOB 2 KOMMER TIL\nFANG HVER SPORE MED DENS FARVE\nEN PIL PEGER P\xC3\x85 HVER NY KNAP",
    "KNOB 1 TOURNE LE PREMIER P\xC3\x89TALE\nSELECT, ALGORITHM, PUIS KNOB 2 ARRIVENT ENSUITE\nATTRAPE CHAQUE SPORE AVEC SA COULEUR\nUNE FL\xC3\x88" "CHE MONTRE CHAQUE NOUVEAU BOUTON",
    "KNOB 1 GIRA EL PRIMER P\xC3\x89TALO\nLUEGO LLEGAN SELECT, ALGORITHM Y KNOB 2\nATRAPA CADA ESPORA CON SU COLOR\nUNA FLECHA SE\xC3\x91" "ALA CADA MANDO NUEVO",
    "KNOB 1 \xC4\xB0LK YAPRA\xC4\x9EI \xC3\x87" "EV\xC4\xB0R\xC4\xB0R\nSELECT, ALGORITHM, SONRA KNOB 2 KATILIR\nHER SPORU KEND\xC4\xB0 RENG\xC4\xB0YLE YAKALA\nHER YEN\xC4\xB0 D\xC3\x9C\xC4\x9EMEY\xC4\xB0 B\xC4\xB0R OK G\xC3\x96STER\xC4\xB0R",
    "KNOB 1 DRAAIT HET EERSTE BLAADJE\nSELECT, ALGORITHM, DAN KNOB 2 KOMEN ERBIJ\nVANG ELKE SPORE MET ZIJN EIGEN KLEUR\nEEN PIJL WIJST NAAR ELKE NIEUWE KNOP",
};
/* the lesson's four lines (T_BLOOM_1's first, T_BLOOM_2, T_BLOOM_1's second, T_BLOOM_3 as they were) */
static const char *const NB_W1[7] = {"KNOB 1 TURNS THE FIRST PETAL", "KNOB 1 DREHT DAS ERSTE BLATT", "KNOB 1 DREJER DET F\xC3\x98RSTE BLAD",
    "KNOB 1 TOURNE LE PREMIER P\xC3\x89TALE", "KNOB 1 GIRA EL PRIMER P\xC3\x89TALO", "KNOB 1 \xC4\xB0LK YAPRA\xC4\x9EI \xC3\x87" "EV\xC4\xB0R\xC4\xB0R",
    "KNOB 1 DRAAIT HET EERSTE BLAADJE"};
static const char *const NB_W2[7] = {"CATCH EACH SPORE ON ITS OWN COLOUR", "FANG JEDE SPORE MIT IHRER FARBE", "FANG HVER SPORE MED DENS FARVE",
    "ATTRAPE CHAQUE SPORE AVEC SA COULEUR", "ATRAPA CADA ESPORA CON SU COLOR", "HER SPORU KEND\xC4\xB0 RENG\xC4\xB0YLE YAKALA",
    "VANG ELKE SPORE MET ZIJN EIGEN KLEUR"};
static const char *const NB_W3[7] = {"SELECT, ALGORITHM, THEN KNOB 2 JOIN AS YOU GO", "SELECT, ALGORITHM, DANN KNOB 2 KOMMEN DAZU",
    "SELECT, ALGORITHM, S\xC3\x85 KNOB 2 KOMMER TIL", "SELECT, ALGORITHM, PUIS KNOB 2 ARRIVENT ENSUITE", "LUEGO LLEGAN SELECT, ALGORITHM Y KNOB 2",
    "SELECT, ALGORITHM, SONRA KNOB 2 KATILIR", "SELECT, ALGORITHM, DAN KNOB 2 KOMEN ERBIJ"};
static const char *const NB_W4[7] = {"AN ARROW POINTS TO EACH NEW KNOB", "EIN PFEIL ZEIGT AUF JEDEN NEUEN KNOPF", "EN PIL PEGER P\xC3\x85 HVER NY KNAP",
    "UNE FL\xC3\x88" "CHE MONTRE CHAQUE NOUVEAU BOUTON", "UNA FLECHA SE\xC3\x91" "ALA CADA MANDO NUEVO", "HER YEN\xC4\xB0 D\xC3\x9C\xC4\x9EMEY\xC4\xB0 B\xC4\xB0R OK G\xC3\x96STER\xC4\xB0R",
    "EEN PIJL WIJST NAAR ELKE NIEUWE KNOP"};
/* the game's first seconds, at the foot (T_BLOOM_TUNE: German and French had it; the others said it in English) */
static const char *const NB_TUNE[7] = {"KEYS: SPARKLE  SEQ: HUSH  LFO: BREEZE", "TASTEN: FUNKELN  SEQ: STILLE  LFO: BRISE", 0,
    "TOUCHES : \xC3\x89TINCELLES  SEQ : SILENCE  LFO : BRISE", 0, 0, 0};
static const char *nb_word(const mm_ctx_t *c, const char *const *w) { return c->lang < 7u && w[c->lang] ? w[c->lang] : w[0]; }

/* ---------------------------------------------------------------- the game */
#define NB_MAX 24
static const uint8_t NB_R[4] = {26, 42, 58, 74};   /* drawn in from the frame: the spores have room to be seen coming */
#define NB_ARC 7000                              /* a petal's half width */
/* the four rings' knobs, in the order they join: KNOB 1 (right of the screen), SELECT (left, above), ALGORITHM (left,
 * below), and KNOB 2 only for whoever has caught fifty */
static const uint8_t NB_ENC[4] = {MME_KNOB1, MME_SELECT, MME_ALGORITHM, MME_KNOB2};
static const char *const NB_KNOB[4] = {"KNOB 1", "SELECT\nKNOB", "ALGORITHM\nKNOB", "KNOB 2"};
static const uint8_t NB_JOIN[3][4] = {{0, 6, 28, 58}, {0, 4, 14, 30}, {0, 3, 9, 20}};   /* spores caught before each ring joins */
static const uint16_t NB_FLY[3] = {672, 576, 480}, NB_ARCM[3] = {7000, 6200, 5400};   /* ticks on its way in; a petal's half width */
static const uint8_t NB_HARD[3] = {90, 60, 40}, NB_WIND[3] = {0, 14, 22};   /* caught before every beat brings one; the wind, angle units a tick */
/* each ring is a part of the jukebox's tune: its circle glows as the part sounds, and its knob, turned, leans on that
 * part (the bass, the drums, the arpeggio, the lead) */
static const uint8_t NB_PART[4] = {MMT_BASS, MMT_HAT, MMT_ARP, MMT_LEAD}, NB_NUDGE[4] = {MMN_BASS, MMN_DRUMS, MMN_ARP, MMN_LEAD};
static const mm_col_t NB_COL[4] = {MM_RGB(255, 214, 40), MM_RGB(255, 255, 255), MM_RGB(40, 224, 96), MM_RGB(48, 112, 255)};
static const mm_col_t NB_GLOW[4] = {MM_RGB(255, 214, 40), MM_RGB(255, 80, 170), MM_RGB(40, 224, 96), MM_RGB(48, 112, 255)};
/* where each knob's arrow points from: its tip, its direction (angle units), the middle of its words */
static const int16_t NB_TAG[4][5] = {{226, 28, -8192, 172, 46}, {14, 28, -24576, 58, 46}, {12, 212, 24576, 76, 172}, {232, 40, -2500, 170, 36}};
#define NB_TAG_MS 4200                           /* how long a joining knob's arrow stays */
#define NB_TCH_RING 10                           /* (touch, web/emu/touch_places.h TCH_RING, TCHR: the ring dragged round) */
#define NB_TCHR(cx, cy, r, enc, n) ((uint32_t)(cx) | (uint32_t)(cy) << 8 | (uint32_t)(r) << 16 | (uint32_t)(enc) << 24 | (uint32_t)(n) << 27)

typedef struct {
    int32_t ang[4], hit[4];
    struct { uint32_t born; int16_t a, curl; uint8_t c, on, past, lead; } sp[NB_MAX];   /* lead: bit 0 the first of a new ring's
                                                    colour; bit 1 (CRYSTAL) in disguise, as the ring in bits 4-5 */
    struct { int16_t x, y; uint8_t c; } fl[48];
    uint32_t nfl, last_beat, t0;
    int32_t rings, caught, ring_t, combo;
    uint32_t wind_at, seen;                      /* the tick the wind last blew to; the lead's stamp (or the beat) last seen */
    struct { uint8_t x, y; uint16_t born; } ff[8];   /* fireflies: one for each note of the lead, as high as the note */
    uint8_t nff, rsv[3];
} nb_t;

#ifdef AC_TEST_BDEAF                             /* (tests, BDEAF=1: drawn as with another player's song on, the beat alone) */
#define NB_LIVE(a) 0
#else
#define NB_LIVE(a) ((int)MMT_LIVE((a)->tune_pos()))
#endif
/* how much ring k's part of the tune sounds now, 0..256 (the drums' ring: hat or snare). No jukebox tune: the beat
 * alone, going out through the rings, one a beat */
static int32_t nb_part(const mm_api_t *a, int k)
{
    if (!NB_LIVE(a)) return (nb_tk(a) / 96u & 3u) == (uint32_t)k ? a->beat(72) : 0;
    return nb_max(a->tune_env(NB_PART[k], 48), k == 1 ? a->tune_env(MMT_SNARE, 48) : 0);
}
/* an arrow at (x, y) pointing along ang (bobbing toward where it points), and the words of knob k by it, centred on
 * (lx, ly), each line its own: for a new knob, in the game and in the lesson */
static void nb_tag(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int32_t y, int32_t ang, int32_t lx, int32_t ly, int k, int32_t al, uint32_t tm, int32_t sc)
{
    int32_t bob = (nb_tsin(a, tm, 70, 0) + 16384) * 4 / 32768, len = 10 * sc + 6, dx = nb_cos(a, ang), dy = a->sin(ang), i, xy[6], nl = 1, wmax = 0;
    const char *s = NB_KNOB[k], *p;
    char line[12];
    mm_col_t col = NB_COL[k];
    if (al <= 0) return;
    x += (bob * dx) >> 14; y += (bob * dy) >> 14;
    a->alpha(al);
    for (i = -1; i <= 1; i++)                    /* the shaft, three px thick, and the head */
        a->line(x - ((len * dx) >> 14) + ((i * -dy) >> 14), y - ((len * dy) >> 14) + ((i * dx) >> 14), x - ((6 * dx) >> 14) + ((i * -dy) >> 14), y - ((6 * dy) >> 14) + ((i * dx) >> 14), col);
    xy[0] = x + ((2 * dx) >> 14); xy[1] = y + ((2 * dy) >> 14);
    xy[2] = x - ((9 * dx + 6 * -dy) >> 14); xy[3] = y - ((9 * dy + 6 * dx) >> 14);
    xy[4] = x - ((9 * dx - 6 * -dy) >> 14); xy[5] = y - ((9 * dy - 6 * dx) >> 14);
    a->poly(xy, 3, col);
    for (p = s; *p; p++) if (*p == '\n') nl++;
    for (p = s; *p; ) {                          /* the words: a dark plate, then each line centred */
        int32_t m = 0;
        while (*p && *p != '\n' && m < 11) line[m++] = *p++;
        line[m] = 0; if (*p) p++;
        wmax = nb_max(wmax, a->textw(line, sc));
    }
    a->alpha(al * 200 / 256);
    a->rect(lx - wmax / 2 - 4, ly - nl * NB_TLH(sc) / 2 - 3, wmax + 8, nl * NB_TLH(sc) + 4, NB_TH(c)[MMC_BG]);
    a->alpha(al);
    for (p = s, i = 0; *p; i++) {
        int32_t m = 0;
        while (*p && *p != '\n' && m < 11) line[m++] = *p++;
        line[m] = 0; if (*p) p++;
        a->textc(lx, ly - nl * NB_TLH(sc) / 2 + i * NB_TLH(sc) + sc, line, col, sc);
    }
    a->alpha(256);
}
static void bloom_spawn(nb_t *nb, const mm_ctx_t *c, const mm_api_t *a, uint32_t now, uint32_t seed)
{
    uint32_t i;
    for (i = 0; i < NB_MAX; i++)
        if (!nb->sp[i].on) {
            nb->sp[i].on = 1; nb->sp[i].past = 0; nb->sp[i].lead = 0; nb->sp[i].born = now; nb->sp[i].c = (uint8_t)(a->hash(seed) % (uint32_t)nb->rings);
            nb->sp[i].a = (int16_t)a->hash(seed + 1u); nb->sp[i].curl = (int16_t)((int32_t)(a->hash(seed + 2u) & 0x3FFFu) - 0x2000);
            if (c->mode == MM_CRYSTAL && nb->rings > 1 && a->hash(seed + 3u) % 3u == 0u) {   /* (CRYSTAL) in another ring's colour for now */
                nb->sp[i].lead = (uint8_t)(2u | ((nb->sp[i].c + 1u + a->hash(seed + 4u) % (uint32_t)(nb->rings - 1)) % (uint32_t)nb->rings) << 4);
                NB_LOG("%6u ms  bloom: a spore of ring %d comes in ring %d's colour\n", c->ms, (int)nb->sp[i].c, (int)(nb->sp[i].lead >> 4));
            }
            return;
        }
}
/* a new ring has joined: at once, alone (the others wait while its arrow shows), a spore of its colour, ringed so it
 * cannot be missed, on its way to where the new petal is not yet: a few clicks of the new knob away */
static void bloom_lead(nb_t *nb, uint32_t now, int k)
{
    uint32_t i;
    for (i = 0; i < NB_MAX; i++)
        if (!nb->sp[i].on) {
            int32_t curl = 0x1000, to = nb->ang[k] + 4 * 2731;
            nb->sp[i].on = 1; nb->sp[i].past = 0; nb->sp[i].lead = 1; nb->sp[i].born = (now / 96u) * 96u; nb->sp[i].c = (uint8_t)k;
            nb->sp[i].curl = (int16_t)curl; nb->sp[i].a = (int16_t)(to - curl);
            return;
        }
}
/* a spore's place: it comes in slowly from beyond the screen's corners (seven beats on the way), easing a little as it
 * nears its own ring; there it lingers two thirds of a beat, then falls to the flower. It can be caught all the while it
 * is at its ring: from half a beat before it arrives until it leaves (NB_EARLY .. NB_LINGER) */
#define NB_FAR 182                               /* where it starts: past the corners (the farthest is 174 px out) */
#define NB_EARLY 48
#define NB_LINGER 64
#define NB_OUT 192
static void bloom_pos(const nb_t *nb, const mm_ctx_t *c, uint32_t i, uint32_t now, int32_t *rad, int32_t *ang)
{
    int32_t age = (int32_t)(now - nb->sp[i].born), ring = NB_R[nb->sp[i].c], q, fly = NB_FLY[c->mode];
    if (age <= fly) { q = (fly - age) * 256 / fly; *rad = ring + (NB_FAR - ring) * (3 * q + q * q / 256) / 1024; }
    else if (age <= fly + NB_LINGER) *rad = ring - 3 * (age - fly) / NB_LINGER;
    else *rad = ring - 3 - (ring - 9) * nb_min(NB_OUT, age - fly - NB_LINGER) / NB_OUT;
    *ang = nb->sp[i].a + nb->sp[i].curl * age / fly;
}
/* a game begins (the frame has set the score, the state, the mode and five hearts; the RAM is zero) */
static void bloom_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    nb_t *nb = st;
    uint32_t i, now = nb_tk(a);
#ifdef AC_TEST_BMODE                             /* (tests, BMODE=1|2: every game of NIGHT BLOOM is ROCK's or CRYSTAL's) */
    c->mode = AC_TEST_BMODE;
#endif
    c->lives = 5; nb->t0 = (now / 96u) * 96u; nb->rings = 1; nb->ring_t = NB_TAG_MS;
    for (i = 0; i < 4u; i++) nb->ang[i] = (int32_t)i * 16384 - 16384;
}
static void bloom_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    nb_t *nb = st;
    int32_t dt = c->dt, m = c->mode;
    uint32_t now = nb_tk(a) - nb_held(a) - nb->t0, i, beat2;
    int32_t k, hard = nb->caught >= NB_HARD[m], fly = NB_FLY[m], wind = (int32_t)nb_min((int32_t)(now - nb->wind_at), 24) * NB_WIND[m];
    /* the player's hands on the tune, all of it gentle and none of it needed to score: a key played, glints high in the
     * tune's scale; SEQ, a hush; LFO held, a breeze; a knob turned leans on its ring's own part, a ring to come too */
    if (c->kdown) { a->fw(MMW_KEYSOUND, (intptr_t)c->kdown, 1); a->nudge(MMN_SPARK, 70); }
    if (c->bdown >> MMB_SEQ & 1u) a->nudge(MMN_HUSH, 128);
    if (c->btn >> MMB_LFO & 1u) a->nudge(MMN_OPEN, 40);
    nb->wind_at = now;
    for (k = 0; k < 4; k++) {
        int32_t e = c->enc[NB_ENC[k]];
        if (e) {
            if (k < nb->rings) nb->ang[k] += e * 2731;   /* a click of the knob: a twenty-fourth of a turn */
            a->nudge(NB_NUDGE[k], 32 * nb_abs(e));
        }
        if (k < nb->rings) nb->ang[k] += k & 1 ? -wind : wind;   /* (ROCK, CRYSTAL) the wind */
        if (nb->hit[k] > 0) nb->hit[k] -= dt;
    }
    if (nb->ring_t > 0) nb->ring_t -= dt;
    /* the pace: one ring, a spore every other beat. A new ring starts at that pace too, and only as more are caught
     * does one come now and then between; past ninety caught, every beat and then half beats too */
    beat2 = now / (hard ? 48u : 96u);
    if (beat2 != nb->last_beat) {
        uint32_t r = a->hash(beat2 * 5u + nb->t0);
        int go;
        nb->last_beat = beat2;
        if (hard) go = !(beat2 & 1u) || r < (uint32_t)nb_min(36000, 4000 + (nb->caught - 90) * 600);
        else {
            static const uint16_t CAP[5] = {0, 0, 12000, 18000, 34000};
            int32_t into = nb->caught - NB_JOIN[m][nb->rings - 1];   /* caught since this ring joined */
            go = !(beat2 & 1u) || r < (uint32_t)nb_min(CAP[nb->rings], nb_max(0, into - 4) * 1500) * (2u + (uint32_t)m) / 2u;
        }
        if (go && (nb->rings == 1 || nb->ring_t < NB_TAG_MS - 2400)) bloom_spawn(nb, c, a, beat2 * (hard ? 48u : 96u), beat2 * 11u + nb->t0);
    }
    for (i = 0; i < NB_MAX; i++) {
        int32_t age;
        if (!nb->sp[i].on) continue;
        age = (int32_t)(now - nb->sp[i].born);
        if (!nb->sp[i].past && age >= fly - NB_EARLY) {   /* it is at its ring: is the petal there? */
            int32_t rad, ang, d;
            bloom_pos(nb, c, i, now, &rad, &ang);
            d = (int32_t)(int16_t)(uint16_t)(ang - nb->ang[nb->sp[i].c]);
#ifdef AC_TEST_CATCH                             /* (tests) every spore is caught: the rings arriving one by one */
            if (age >= fly) { d = 0; nb->ang[nb->sp[i].c] = ang; }
#endif
            if (nb_abs(d) < (int32_t)NB_ARCM[m]) {
                int32_t col = nb->sp[i].c;
                nb->sp[i].on = 0; nb->combo++; c->score += (1 + nb->combo / 5) * (1 + m); nb->hit[col] = 220; nb->caught++;
                a->nudge(NB_NUDGE[col], 64);     /* (the ring's own part answers a catch: half a bar of it) */
                NB_LOG("%6u ms  bloom: caught %d on ring %d, score %d\n", c->ms, (int)nb->caught, (int)col, (int)c->score);
                nb_sfx(a, 60 + 12 * (col / 2) + NB_PEN[(col * 2 + ((uint32_t)ang >> 13)) % 5], 700, col & 1 ? MM_TRI : MM_SINE, 3200, 4, 170, (nb_cos(a, ang) * 60) >> 14, 0);
                if (nb->nfl < 48u) {             /* a flower opens where the garden has room */
                    uint32_t s = a->hash(nb->nfl * 3u + nb->t0), e = nb->nfl % 4u;
                    nb->fl[nb->nfl].x = (int16_t)(e < 2u ? 6 + (int32_t)(s * 228u >> 16) : (e == 2u ? 6 + (int32_t)(s & 15u) : 218 + (int32_t)(s & 15u)));
                    nb->fl[nb->nfl].y = (int16_t)(e == 0u ? 28 + (int32_t)(s & 7u) : e == 1u ? 222 + (int32_t)(s & 7u) : 40 + (int32_t)(s * 170u >> 16));
                    nb->fl[nb->nfl].c = (uint8_t)col; nb->nfl++;
                }
                if (nb->rings < 4 && nb->caught >= NB_JOIN[m][nb->rings]) {   /* enough caught: the next ring, and its knob, join in */
                    nb->rings++; nb->ring_t = NB_TAG_MS; a->chime(1);
                    NB_LOG("%6u ms  bloom: ring %d joins at %d caught\n", c->ms, (int)nb->rings - 1, (int)nb->caught);
                    bloom_lead(nb, now, (int)nb->rings - 1);
                }
                continue;
            }
            if (age > fly + NB_LINGER) { nb->sp[i].past = 1; nb->combo = 0; }   /* gone by its ring: it will reach the flower */
        }
        if (nb->sp[i].past && age >= fly + NB_LINGER + NB_OUT) {       /* it reached the flower: a petal falls */
            nb->sp[i].on = 0; c->lives--; a->fw(MMW_FLASH, 300, 0); a->fw(MMW_MSG, MMS_MISS, 0);
            NB_LOG("%6u ms  bloom: a spore reached the flower, %d petals left\n", c->ms, (int)c->lives);
            nb_sfx(a, 43, 400, MM_SAW, 3200, 2, 120, 0, 65200);
            if (c->lives <= 0) {
                NB_LOG("%6u ms  bloom: over, KNOB 1's petal is %d from where it began\n", c->ms, (int)(nb->ang[0] + 16384));
                a->over(); return;
            }
        }
    }
    a->fw(MMW_LEDS, (intptr_t)((now % 96u < 14u ? 1u << MMB_PLAY : 0u) | (a->nudge_level(MMN_HUSH) ? 1u << MMB_SEQ : 0u) | (a->nudge_level(MMN_OPEN) ? 1u << MMB_LFO : 0u)),
          (intptr_t)(1u << MMB_SEQ | 1u << MMB_LFO));   /* (PLAY on the beat; SEQ and LFO lit while their touch lasts, and breathing:
                                                    the two buttons that touch the tune) */
    c->led_keys = c->keys;
}
#if AC_WINTER
/* (the winter skin, docs/WINTER.md: drawn only when WN_ON(a); every spore and petal where, as large and in the colour
 * it was) a spore as a snowflake of its colour: the glow round it as ever, the flake where its solid middle was */
static void nb_wn_spore(const mm_api_t *a, int32_t x, int32_t y, int32_t r, mm_col_t col)
{
    a->disc(x, y, 1, col); wm_flake(a, x, y, r, col);
}
/* a catch: flakes bursting out of the petal, as the bloom's light fades (hit 220 .. 0 ms) */
static void nb_wn_burst(const mm_api_t *a, int32_t x, int32_t y, int32_t hit, mm_col_t col)
{
    int32_t i, r = 10 + (220 - hit) * 12 / 220;
    a->alpha(nb_min(256, hit * 2));
    for (i = 0; i < 6; i++) {
        int32_t an = i * 10923 + 5461;
        wm_flake(a, x + ((r * nb_cos(a, an)) >> 14), y + ((r * a->sin(an)) >> 14), 2, i & 1 ? WNC_SNOW : col);
    }
    a->alpha(256);
}
/* a little frost flower of the garden: the four arms as ever, and four short ones between */
static void nb_wn_frost(const mm_api_t *a, int32_t x, int32_t y, int32_t s, mm_col_t col)
{
    int32_t d = nb_max(1, s * 2 / 3);
    a->px(x - d, y - d, col); a->px(x + d, y - d, col); a->px(x - d, y + d, col); a->px(x + d, y + d, col);
}
/* snow falling, far behind what is played: small, slow, faint (fainter than any spore, and not in a spore's colours) */
static void nb_wn_snow(const mm_ctx_t *c, const mm_api_t *a, uint32_t tm, int32_t y0, int32_t y1, int32_t n, int32_t al, mm_col_t col)
{
    a->alpha(al);
    wm_snow(a, tm, 1201u, n, 0, 240, y0, y1, 7, 1, col);
    if (c->mx > 4) { wm_snow(a, tm, 1301u, c->mx / 10 + 1, MM_VX0(c), -1, y0, y1, 7, 1, col); wm_snow(a, tm, 1401u, c->mx / 10 + 1, 241, MM_VX1(c), y0, y1, 7, 1, col); }
    a->alpha(256);
}
#endif
/* (the wide picture) NIGHT BLOOM's sides: the garden's night goes on. Soft lights drifting far out in the rings'
 * colours (on the start card as bright as its own four; in a game very faint) and, on the start card, its stars */
static void bloom_sides(const mm_ctx_t *c, const mm_api_t *a, uint32_t tm, int title)
{
    uint32_t k, i;
    int dk = nb_dark(a);
    if (!c->mx) return;
    for (k = 0; k < 4u; k++) {                   /* two lights a side, 90 px and more out: they never reach the stage */
        int32_t d = 90 + (int32_t)(a->hash(k + 1700u) % 50u), r = title ? 66 : 54;
        int32_t gx = ((k & 1u) ? 240 + d : -1 - d) + ((nb_tsin(a, tm, 3 + k, (int32_t)k * 11000) * 12) >> 14);
        int32_t gy = 50 + (int32_t)(k / 2u) * 130 + ((nb_tsin(a, tm, 4 + k, (int32_t)k * 7000) * 14) >> 14);
        a->fw(MMW_CLIPSIDE, gx, 0);
        for (i = 0; i < 6u; i++) { a->alpha(title ? (dk ? 18 : 26) : (dk ? 7 : 10)); a->disc(gx, gy, r * (6 - (int32_t)i) / 6, NB_GLOW[(k + 1u) % 4u]); }
    }
    a->fw(MMW_CLIPSIDE, 120, 0);
    if (title)
        for (i = 0; i < 56u; i++) {              /* stars, twinkling, as thick as on the stage */
            uint32_t h = a->hash(i * 7u + 1703u);
            a->alpha(90 + ((nb_tsin(a, tm, 20 + (h & 15u), (int32_t)h) + 16384) >> 8));
            a->px((int32_t)a->fw(MMW_SIDE, (intptr_t)i, 1707), (int32_t)((h >> 8) % 240u), dk ? NB_HEX(0xffffff) : NB_HEX(0x8a5aa0));
        }
    a->alpha(256);
}
/* its start card: the garden at night in all its colours. A sky from deep blue to plum, four soft lights drifting in
 * the rings' colours, the four rings with their petals turning, spores of every colour curling in to them and bursting,
 * and the game's own flower in the middle */
static void bloom_title_bg(const mm_ctx_t *c, const mm_api_t *a, uint32_t tm, int32_t beat)
{
    static const int16_t GL[4][3] = {{36, 74, 70}, {206, 70, 66}, {40, 196, 70}, {204, 190, 74}};
    int32_t y, k, i, cx = 120, cy = 126, dk = nb_dark(a);
    mm_col_t top = dk ? NB_HEX(0x0c0630) : NB_HEX(0xfff2d4), bot = dk ? NB_HEX(0x52125a) : NB_HEX(0xffc4e4);
#if AC_WINTER
    int wn = WN_ON(a);
    if (wn) { top = dk ? NB_HEX(0x040a26) : NB_HEX(0x1e3a74); bot = dk ? NB_HEX(0x1a2e66) : NB_HEX(0xc4dcf4); }   /* (a winter night: deep blue to ice) */
#endif
    for (y = 0; y < 240; y++) { a->rect(0, y, 240, 1, nb_mix(top, bot, (uint32_t)(y * 32 / 240))); nb_side_rect(c, a, y, 1, nb_mix(top, bot, (uint32_t)(y * 32 / 240))); }
    bloom_sides(c, a, tm, 1);                    /* (the sides' own lights and stars, under the stage's) */
    for (k = 0; k < 4; k++) {                    /* the four lights */
        int32_t gx = GL[k][0] + ((nb_tsin(a, tm, 3 + k, k * 16000) * 12) >> 14), gy = GL[k][1] + ((nb_tsin(a, tm, 4 + k, k * 9000) * 10) >> 14);
        for (i = 0; i < 6; i++) { a->alpha(dk ? 18 : 26); a->disc(gx, gy, GL[k][2] * (6 - i) / 6, NB_GLOW[k]); }
    }
    for (i = 0; i < 40; i++) {                   /* stars, twinkling */
        uint32_t h = a->hash((uint32_t)i * 7u + 3u);
        a->alpha(90 + ((nb_tsin(a, tm, 20 + (h & 15u), (int32_t)h) + 16384) >> 8));
#if AC_WINTER
        if (wn) { a->px((int32_t)(h % 240u), (int32_t)((h >> 8) % 240u), NB_HEX(0xffffff)); continue; }
#endif
        a->px((int32_t)(h % 240u), (int32_t)((h >> 8) % 240u), dk ? NB_HEX(0xffffff) : NB_HEX(0x8a5aa0));
    }
#if AC_WINTER
    if (wn) {                                    /* snow falling; a tree and a snowman in the corners over the card's foot */
        nb_wn_snow(c, a, tm, 0, 204, 26, 150, WNC_SNOW);
        wm_tree(a, 20, 202, 40, tm, 7u, 1); wm_snowman(a, 220, 202, 300, -1, 1);
    }
#endif
    for (k = 0; k < 4; k++) {                    /* the rings and their petals, turning slowly, each its own way */
        int32_t r = NB_R[k], pa = (int32_t)(tm * (uint32_t)(3 + k * 2)) * (k & 1 ? -1 : 1);
        a->alpha(120 + nb_part(a, k) * 120 / 256); a->arc(cx, cy, r, r, 0, 65536, NB_COL[k], 1);   /* (each ring glows as its part sounds) */
        a->alpha(256);
        a->arc(cx, cy, r - 1, r - 1, pa - NB_ARC, pa + NB_ARC, NB_COL[k], 1);
        a->arc(cx, cy, r + 1, r + 1, pa - NB_ARC, pa + NB_ARC, NB_COL[k], 1);
        a->arc(cx, cy, r + 3, r + 3, pa - NB_ARC + 900, pa + NB_ARC - 900, NB_COL[k], 1);
    }
    for (i = 0; i < 10; i++) {                   /* spores curling in to their rings, a burst as each arrives */
        uint32_t per = 2600u + (uint32_t)i * 170u, ph = (tm + (uint32_t)i * 977u) % per, cc = (uint32_t)i % 4u;
        int32_t q = (int32_t)(ph * 256u / per), rad = NB_R[cc] + (150 - NB_R[cc]) * (256 - q) / 256, ang = i * 6554 + q * 40;
        int32_t x = cx + ((rad * nb_cos(a, ang)) >> 14), yy = cy + ((rad * a->sin(ang)) >> 14);
#if AC_WINTER
        if (wn && q < 236) { a->alpha(150); a->disc(x, yy, 6, NB_COL[cc]); a->alpha(256); nb_wn_spore(a, x, yy, 4, NB_COL[cc]); a->px(x, yy, NB_HEX(0xffffff)); continue; }
#endif
        if (q < 236) { a->alpha(150); a->disc(x, yy, 6, NB_COL[cc]); a->alpha(256); a->disc(x, yy, 3, NB_COL[cc]); a->px(x, yy, NB_HEX(0xffffff)); }
        else { a->alpha((256 - q) * 12); a->arc(x, yy, 6 + (q - 236), 6 + (q - 236), 0, 65536, NB_COL[cc], 1); a->alpha(256); }
    }
    for (k = 0; k < 5; k++) {                    /* the flower in the middle, as in the game: five petals (its lives) */
        int32_t an = k * 13107 + (int32_t)(tm * 2u);
        a->disc(cx + (((7 + beat / 64) * nb_cos(a, an)) >> 14), cy + (((7 + beat / 64) * a->sin(an)) >> 14), 4, NB_TH(c)[MMC_CAP0]);
    }
    a->disc(cx, cy, 4 + beat / 100, NB_TH(c)[MMC_PAD]);
    a->alpha(256);
}
/* The garden and the music (docs/MACHINE-MUSIC.md, "NIGHT BLOOM and the music"): none of it is a rule of the game, all
 * of it follows the transport and what the tune is heard to do. A soft light in the sky for each chord; stars that glint
 * with the hat; a firefly for each note of the lead; each ring's circle glowing with its own part; the garden's little
 * flowers breathing with theirs and leaning with the bass; the flower in the middle on the beat and the bass */
static void bloom_music_sky(const mm_ctx_t *c, const mm_api_t *a, uint32_t tk, uint32_t pos, int32_t live)
{
    static const uint8_t GL[4][2] = {{36, 74}, {206, 70}, {40, 196}, {204, 190}};
    uint32_t ch = live ? MMT_CHORD(pos) : tk / 384u & 3u, seed = live ? a->tune_stamp(MMT_HAT) >> 8 : tk / 96u, i;
    int32_t open = a->nudge_level(MMN_OPEN), spark = a->nudge_level(MMN_SPARK), hush = a->nudge_level(MMN_HUSH);
    int32_t al = 10 + (live ? a->tune_env(MMT_PAD, 192) : a->beat(96)) / 16 + open / 20, r = 46 + open / 6, e = live ? a->tune_env(MMT_HAT, 40) : a->beat(48) / 2;
    mm_col_t tx = NB_TH(c)[MMC_TEXT];
    for (i = 0; i < 3u; i++) { a->alpha(al); a->disc(GL[ch][0], GL[ch][1], r * (3 - (int32_t)i) / 3, NB_GLOW[ch]); }   /* the chord's light */
    if (spark) e = nb_max(e, 60 + spark / 2);
    for (i = 0; e > 0 && i < 4u + (uint32_t)spark / 24u; i++) {   /* the hat's stars (the keys' sparkle: more of them, as crosses) */
        uint32_t h = a->hash(seed * 7u + i);
        int32_t x = 4 + (int32_t)(h % 232u), y = 4 + (int32_t)((h >> 8) % 232u);
        a->alpha(e); a->px(x, y, tx);
        if (spark) { a->alpha(e / 2); a->px(x - 1, y, tx); a->px(x + 1, y, tx); a->px(x, y - 1, tx); a->px(x, y + 1, tx); }
    }
    if (hush) {                                  /* the hush: a moon out, between the hearts and the score */
        a->alpha(nb_min(256, hush * 3)); a->disc(120, 13, 7, NB_TH(c)[MMC_PAD]); a->alpha(256); a->disc(123, 11, 6, NB_TH(c)[MMC_BG]);
    }
    a->alpha(256);
}
/* the lead's fireflies: a new one for each note heard (no tune: one a beat), across the screen as the bar goes, as
 * high as the note; each rises a little and is gone in a beat and a half */
static void bloom_fireflies(nb_t *nb, const mm_ctx_t *c, const mm_api_t *a, uint32_t tk, uint32_t pos, int32_t live)
{
    uint32_t w = live ? a->tune_stamp(MMT_LEAD) : tk / 96u, i;
    if (w != nb->seen) {
        nb->seen = w;
        if (!live || a->fw(MMW_TUNE_AGE, MMT_LEAD, 0) < 96) {
            uint32_t h = a->hash(w), k = nb->nff++ & 7u;
            nb->ff[k].x = (uint8_t)(live ? 10u + MMT_STEP(pos) * 14u + (h & 7u) : 20u + (tk / 96u & 3u) * 62u + (h & 15u));
            nb->ff[k].y = (uint8_t)(214 - (live ? a->tune_height(MMT_LEAD) : (int32_t)(h >> 8 & 255u)) * 176 / 256);
            nb->ff[k].born = (uint16_t)tk;
        }
    }
    for (i = 0; i < 8u; i++) {
        int32_t age = (int32_t)(uint16_t)(tk - nb->ff[i].born), x = nb->ff[i].x, y = nb->ff[i].y - age / 12;
        if (!nb->ff[i].y) continue;
        if (age >= 144) { nb->ff[i].y = 0; continue; }
        a->alpha(256 - age * 256 / 144); a->px(x, y, NB_TH(c)[MMC_TEXT]);
#if AC_WINTER
        if (WN_ON(a)) { a->alpha(220 - age * 220 / 144); a->px(x - 1, y, WNC_GOLD); a->px(x + 1, y, WNC_GOLD); a->px(x, y - 1, WNC_GOLD); a->px(x, y + 1, WNC_GOLD); continue; }   /* (little gold stars) */
#endif
        a->alpha(220 - age * 220 / 144); a->px(x - 1, y, NB_HEX(0xff50aa)); a->px(x + 1, y, NB_HEX(0xff50aa)); a->px(x, y - 1, NB_HEX(0xff50aa)); a->px(x, y + 1, NB_HEX(0xff50aa));
    }
    a->alpha(256);
}
static void bloom_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    nb_t *nb = st;
    uint32_t tk = nb_tk(a), now = tk - nb_held(a) - nb->t0, i, tm = (uint32_t)a->fw(MMW_GAME_MS, 0, 0), pos = a->tune_pos();
    int32_t cx = 120, cy = 126, k, live = NB_LIVE(a), beat = MMT_REST(pos) ? 0 : a->beat(50), m = c->mode, fly = NB_FLY[m], arc = NB_ARCM[m];
    int32_t bass = live ? a->tune_env(MMT_BASS, 96) : 0, lean = ((a->tune_height(MMT_BASS) - 128) * bass) >> 13, part[4], fl;
    const mm_col_t *th = NB_TH(c);
#if AC_WINTER
    int wn = WN_ON(a), wf = WN_FILL(a);
#endif
    if (c->state == MM_TITLE) { bloom_title_bg(c, a, c->ms, 256 - nb_min(256, (int32_t)(tk % 96u) * 256 / 50)); return; }
    a->fw(MMW_SKY, 0, 0);
    bloom_sides(c, a, tm, 0);
#if AC_WINTER
    if (wn) {                                    /* far behind it all: snow falling, a snowman and a tree in the low right corner (where
                                                    no knob's arrow points; once the first seconds' words are gone), snow lying at the foot */
        nb_wn_snow(c, a, tm, 0, 240, 18, wf ? 150 : 90, wf ? WNC_FROST : WNC_ICE);
        fl = nb_clamp(((int32_t)tm - 8600) / 4, 0, wf ? 230 : 170);
        if (fl) { a->alpha(fl); wm_snowman(a, 200, 239, 230, -1, wf); wm_tree(a, 225, 239, 34, tm, 3u, wf); a->alpha(256); }
        wm_drift(a, 0, 240, 239, 2, 11u, wf ? WNC_SNOW : WNC_SHADE);
        if (c->mx) { wm_drift(a, MM_VX0(c), 0, 239, 2, 12u, wf ? WNC_SNOW : WNC_SHADE); wm_drift(a, 240, MM_VX1(c), 239, 2, 13u, wf ? WNC_SNOW : WNC_SHADE); }
    }
#endif
    bloom_music_sky(c, a, tk, pos, live);
    for (k = 0; k < 4; k++) part[k] = nb_part(a, k);
    for (i = 0; i < nb->nfl; i++) {              /* the garden so far: faint, flat little flowers, each breathing with its
                                                    ring's part of the tune, all leaning with the bass */
        mm_col_t col = NB_COL[nb->fl[i].c];
        int32_t e = part[nb->fl[i].c], x = nb->fl[i].x + lean, y = nb->fl[i].y, s = 2 + ((nb_tsin(a, tm, 20, (int32_t)i * 7000) + 16384) >> 14) + e / 100;
        a->alpha(80 + e / 3);
        a->px(x - s, y, col); a->px(x + s, y, col); a->px(x, y - s, col); a->px(x, y + s, col); a->px(nb->fl[i].x, y, col);
#if AC_WINTER
        if (wn) nb_wn_frost(a, x, y, s, col);    /* (a frost flower) */
#endif
        a->alpha(256);
    }
    bloom_fireflies(nb, c, a, tk, pos, live);
    for (k = 0; k < 4; k++) {
        mm_col_t col = NB_COL[k];
        int32_t lv = a->nudge_level(NB_NUDGE[k]);   /* (the knob's lean on its part) */
        int32_t fresh = (k == nb->rings - 1 && nb->ring_t > 0) ? nb->ring_t : 0, on_ = nb->hit[k] > 0 || (fresh && (fresh / 150) % 2);
        if (k >= nb->rings) {                    /* (a ring to come: only its ghost, while its knob leans on the tune) */
            if (lv) { a->alpha(lv / 3); a->arc(cx, cy, NB_R[k], NB_R[k], 0, 65536, col, 1); a->alpha(256); }
            continue;
        }
        a->alpha(fresh ? 200 : 96 + part[k] * 130 / 256); a->arc(cx, cy, NB_R[k], NB_R[k], 0, 65536, col, 1);
        a->touch(cx - NB_R[k] - 8, cy - NB_R[k] - 8, 2 * NB_R[k] + 16, 2 * NB_R[k] + 16, NB_TCH_RING, (int32_t)NB_TCHR(cx, cy, NB_R[k], NB_ENC[k], 24));   /* (touch: the ring dragged round, its petal with it) */
        a->alpha(256);
        a->arc(cx, cy, NB_R[k] - 1, NB_R[k] - 1, nb->ang[k] - arc, nb->ang[k] + arc, on_ ? th[MMC_TEXT] : col, 1);
        a->arc(cx, cy, NB_R[k] + 1, NB_R[k] + 1, nb->ang[k] - arc, nb->ang[k] + arc, on_ ? th[MMC_TEXT] : col, 1);
        a->arc(cx, cy, NB_R[k] + 3, NB_R[k] + 3, nb->ang[k] - arc + 900, nb->ang[k] + arc - 900, col, 1);
        if (lv) {                                /* (its outer layer, while the lean lasts) */
            a->alpha(nb_min(256, lv * 2));
            a->arc(cx, cy, NB_R[k] + 5, NB_R[k] + 5, nb->ang[k] - arc + 1800, nb->ang[k] + arc - 1800, th[MMC_TEXT], 1);
            a->arc(cx, cy, NB_R[k] + 6, NB_R[k] + 6, nb->ang[k] - arc + 2600, nb->ang[k] + arc - 2600, col, 1);
            a->alpha(256);
        }
        if (nb->hit[k] > 0) { a->alpha(nb->hit[k]); a->disc(cx + ((NB_R[k] * nb_cos(a, nb->ang[k])) >> 14), cy + ((NB_R[k] * a->sin(nb->ang[k])) >> 14), 9, col); a->alpha(256); }
#if AC_WINTER
        if (wn && nb->hit[k] > 0) nb_wn_burst(a, cx + ((NB_R[k] * nb_cos(a, nb->ang[k])) >> 14), cy + ((NB_R[k] * a->sin(nb->ang[k])) >> 14), nb->hit[k], col);   /* (a burst of flakes) */
#endif
    }
    for (i = 0; i < NB_MAX; i++) {
        int32_t rad, ang, x, y, age, mask;
        mm_col_t col;
        if (!nb->sp[i].on) continue;
        bloom_pos(nb, c, i, now, &rad, &ang);
        age = (int32_t)(now - nb->sp[i].born);
        mask = (nb->sp[i].lead & 2u) && age < fly * 5 / 8;   /* (CRYSTAL) still in its disguise: its own colour five eighths of the way in */
        col = NB_COL[mask ? nb->sp[i].lead >> 4 : nb->sp[i].c];
        x = cx + ((rad * nb_cos(a, ang)) >> 14); y = cy + ((rad * a->sin(ang)) >> 14);
        if ((nb->sp[i].lead & 1u) && !nb->sp[i].past) {   /* the new colour's first: a ring round it, pulsing, and a bigger glow */
            int32_t p = nb_pulse(a, tm, 600);
            a->alpha(110 + p * 146 / 256); a->arc(x, y, 12 + p * 4 / 256, 12 + p * 4 / 256, 0, 65536, col, 1);
            a->alpha(60); a->disc(x, y, 10, col);
        }
        a->alpha(nb->sp[i].past ? 50 : 130 + (nb_tsin(a, tm, 50, (int32_t)i * 9000) >> 10)); a->disc(x, y, 7, col); a->alpha(256);
#if AC_WINTER
        if (wn) nb_wn_spore(a, x, y, 4, nb->sp[i].past ? th[MMC_MUTE] : col);   /* (a snowflake of its colour) */
        else
#endif
        a->disc(x, y, 3, nb->sp[i].past ? th[MMC_MUTE] : col);
        if (!nb->sp[i].past) a->px(x, y, th[MMC_TEXT]);
        if (nb->sp[i].lead & 2u) {               /* a white diamond says "not what it seems"; as it shows its colour, a ring opens */
            int32_t f = age - fly * 5 / 8;
            if (mask) { a->line(x - 10, y, x, y - 10, th[MMC_TEXT]); a->line(x, y - 10, x + 10, y, th[MMC_TEXT]); a->line(x + 10, y, x, y + 10, th[MMC_TEXT]); a->line(x, y + 10, x - 10, y, th[MMC_TEXT]); }
            else if (f < 40) { a->alpha(256 - f * 6); a->arc(x, y, 8 + f / 3, 8 + f / 3, 0, 65536, col, 1); a->alpha(256); }
        }
    }
    for (k = 0; k < 5; k++) {                    /* the flower: a petal for each life (out on the beat, and with the bass) */
        int32_t an = k * 13107 + (int32_t)(tm * 2u), on = k < c->lives;
        a->alpha(on ? 256 : 50);
        a->disc(cx + (((7 + beat / 64 + bass / 100) * nb_cos(a, an)) >> 14), cy + (((7 + beat / 64 + bass / 100) * a->sin(an)) >> 14), 4, on ? th[MMC_CAP0] : th[MMC_MUTE]);
    }
    a->alpha(256); a->disc(cx, cy, 4 + beat / 100, th[MMC_PAD]);
    if (nb->ring_t > 0) {                        /* a new ring: an arrow to its knob, in the ring's own colour */
        const int16_t *t = NB_TAG[nb->rings - 1];
        nb_tag(c, a, t[0], t[1], t[2], t[3], t[4], (int)nb->rings - 1, nb_min(256, nb_min(nb->ring_t, NB_TAG_MS - nb->ring_t + 150) * 256 / 300), tm, 2);
    }
    if ((int32_t)tm < 9000) {                    /* the game's first seconds: what touches the tune, at the foot */
        a->alpha(nb_min(256, nb_min((int32_t)tm, 9000 - (int32_t)tm) / 3)); a->fit(120, 229, 236, nb_word(c, NB_TUNE), th[MMC_MUTE], 1); a->alpha(256);
    }
    fl = (int32_t)a->fw(MMW_FLASH, -1, 0);       /* (a petal fell: the MISS flash) */
    if (fl > 0) { a->alpha(fl * 110 / 300); a->rect(0, 0, 240, 240, th[MMC_CAP0]); nb_side_rect(c, a, 0, 240, th[MMC_CAP0]); a->alpha(256); }
}

/* ---------------------------------------------------------------- HOME: its lesson (as ac_mtutor.h drew it) */
#define NB_SLIDE 80                              /* the hands come in from the sides, and go out (ac_tutor.h TU_SLIDE) */
static int32_t nb_in(int32_t u) { return u < 300 ? NB_SLIDE * (300 - u) / 300 * (300 - u) / 300 : 0; }   /* a hand coming in */
static int32_t nb_out(int32_t u, int32_t ms) { return u > ms - 300 ? NB_SLIDE * (u - ms + 300) / 300 * (u - ms + 300) / 300 : 0; }
static int32_t nb_ramp(int32_t u, int32_t lo, int32_t hi) { return nb_ease(nb_clamp((u - lo) * 256 / nb_max(1, hi - lo), 0, 256)); }
static void nb_ring(const mm_ctx_t *c, const mm_api_t *a, int32_t cx, int32_t cy, int32_t r, int32_t ang, mm_col_t col, int32_t hit, int32_t al)
{
    a->alpha(96 * al / 256); a->arc(cx, cy, r, r, 0, 65536, col, 1);
    a->alpha(al);
    a->arc(cx, cy, r - 1, r - 1, ang - NB_ARC, ang + NB_ARC, hit ? NB_TH(c)[MMC_TEXT] : col, 1);
    a->arc(cx, cy, r + 1, r + 1, ang - NB_ARC, ang + NB_ARC, hit ? NB_TH(c)[MMC_TEXT] : col, 1);
    a->arc(cx, cy, r + 3, r + 3, ang - NB_ARC + 900, ang + NB_ARC - 900, col, 1);
    a->alpha(256);
}
static void nb_spore(const mm_api_t *a, int32_t cx, int32_t cy, int32_t r, int32_t ang, mm_col_t col)
{
    int32_t x = cx + ((r * nb_cos(a, ang)) >> 14), y = cy + ((r * a->sin(ang)) >> 14);
#if AC_WINTER
    if (WN_ON(a)) { a->alpha(110); a->disc(x, y, 6, col); a->alpha(256); nb_wn_spore(a, x, y, 3, col); return; }   /* (a snowflake of its colour) */
#endif
    a->alpha(110); a->disc(x, y, 6, col); a->alpha(256); a->disc(x, y, 2, col);
}
/* a spore coming in from far to ring r, slowing a little near it (as in the game), arriving at t1 */
static int32_t nb_in_r(int32_t u, int32_t t0, int32_t t1, int32_t r)
{
    int32_t q = nb_clamp(t1 - u, 0, t1 - t0) * 256 / (t1 - t0);
    return r + (130 - r) * (3 * q + q * q / 256) / 1024;
}
#define MB_A(k) l->v[k]                          /* the petals' angles (65536 a turn), the first three rings */
#define MB_I l->v[3]                             /* which of the step's spores is coming, how long it has been coming */
#define MB_T l->v[4]
#define MB_HIT l->v[5]                           /* ms since it was caught (-1: not yet) */
#define MB_BLOOM l->v[6]                         /* the flowers in the garden */
#define MB_IN 2200                               /* a spore takes this long to come in to its ring; there it waits */
static const int16_t MB_R[3] = {14, 25, 36};
static const int32_t MB_SP[4][2] = {{8000, 8000}, {30000, 45536}, {20000, 20000}, {40000, 40000}};   /* each step's spores */
static const uint16_t MB_MS[4] = {3600, 3600, 3800, 3800};
static int mb_ring(int32_t step) { return step < 2 ? 0 : (int)step - 1; }
static void nb_les_start(void *ls, mm_ctx_t *c, const mm_api_t *a)
{
    static const int8_t BLOOMED[4] = {0, 1, 3, 4};
    mm_lesson_t *l = c->les;
    int32_t s = l->step;
    (void)ls; (void)a;
    if (s == 0) MB_A(0) = -16384;
    if (s == 2) MB_A(1) = -16384;
    if (s == 3) MB_A(2) = -16384;
    MB_I = 0; MB_T = 0; MB_HIT = -1; MB_BLOOM = BLOOMED[s];
    l->goal = s == 1 ? 2 : 1;
}
static void nb_les_live(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    mm_lesson_t *l = c->les;
    int32_t s = l->step, r = mb_ring(s), k;
    (void)ls;
    if (MB_HIT >= 0) {
        MB_HIT += dt;
        if (MB_HIT >= 500 && l->phase == MML_TRY && MB_I + 1 < l->goal) { MB_I++; MB_T = 0; MB_HIT = -1; }   /* the next spore */
        return;
    }
    MB_T += dt;
    if (l->phase != MML_TRY) return;
    for (k = 0; k <= r; k++)                     /* each ring's knob turns its petal, a twenty-fourth of a turn a click */
        if (c->enc[NB_ENC[k]]) { MB_A(k) += c->enc[NB_ENC[k]] * 2731; l->kev = 0; }
    if (MB_T >= MB_IN * 2 / 3 && nb_abs((int16_t)(MB_A(r) - MB_SP[s][MB_I])) < NB_ARC) {   /* on its petal: caught */
        MB_HIT = 0; MB_BLOOM++; l->prog++;
        a->snd(72 + NB_PEN[MB_BLOOM % 5], 0, 600, MM_SINE, 3000, 4, 170);
    }
}
/* the demo's catches, as they sound (WATCH only): {step, ms} */
static void nb_les_tick(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    static const int16_t EV[5][2] = {{0, 2600}, {1, 1300}, {1, 3000}, {2, 3000}, {3, 3000}};
    const mm_lesson_t *l = c->les;
    int k;
    (void)ls; (void)dt;
    if (l->phase != MML_WATCH) return;
    for (k = 0; k < 5; k++)
        if (EV[k][0] == l->step && MM_AT(l, EV[k][1])) a->snd(72 + NB_PEN[k % 5], 0, 600, MM_SINE, 3000, 4, 170);
}
static int nb_les_scene(void *ls, mm_ctx_t *c, const mm_api_t *a, mm_scene_t *sc)
{
    mm_lesson_t *l = c->les;
    int32_t step = l->step, u = sc->u, cx = 120, cy = 40, n = 0, k, a1 = -16384, a2 = -16384, a3 = -16384, w2 = 0, w3 = 0, hit1 = 0, hit2 = 0, hit3 = 0, bloomed = 0;
    int lv = l->phase == MML_TRY || l->phase == MML_DONE;
    uint32_t tm = (uint32_t)a->fw(MMW_PAGE_MS, 0, 0);
    const mm_col_t *th = NB_TH(c);
    (void)ls;
    /* where the petals are: turned toward each spore before it arrives */
    if (step == 0) a1 = -16384 + (8000 + 16384) * nb_ramp(u, 500, 2200) / 256;
    else if (step == 1) a1 = 8000 + (30000 - 8000) * nb_ramp(u, 300, 1100) / 256 + (45536 - 30000) * nb_ramp(u, 1700, 2700) / 256;
    else a1 = 45536;
    if (step >= 2) { w2 = step == 2 ? nb_ramp(u, 0, 600) : 256; a2 = step == 2 ? -16384 + (20000 + 16384) * nb_ramp(u, 800, 2400) / 256 : 20000; }
    if (step == 3) { w3 = nb_ramp(u, 0, 600); a3 = -16384 + (-16384 + 40000) * nb_ramp(u, 800, 2400) / 256; }
    if (lv) { a1 = MB_A(0); a2 = MB_A(1); a3 = MB_A(2); w2 = step >= 2 ? 256 : 0; w3 = step == 3 ? 256 : 0; u = 100000; }   /* (none of the demo's spores) */
    a->alpha(140); for (k = 0; k < 18; k++) a->px((int32_t)(a->hash((uint32_t)k * 7u + 1u) % 240u), (int32_t)(a->hash((uint32_t)k * 3u + 9u) % 76u), th[MMC_MUTE]); a->alpha(256);
#if AC_WINTER
    if (WN_ON(a)) {                              /* snow falling far behind, snow lying at the foot, holly in a corner */
        nb_wn_snow(c, a, tm, 0, 78, 10, 90, WN_FILL(a) ? WNC_FROST : WNC_ICE);
        wm_drift(a, 0, 240, 78, 2, 21u, WN_FILL(a) ? WNC_SNOW : WNC_SHADE);
        if (c->mx) { wm_drift(a, MM_VX0(c), 0, 78, 2, 22u, WN_FILL(a) ? WNC_SNOW : WNC_SHADE); wm_drift(a, 240, MM_VX1(c), 78, 2, 23u, WN_FILL(a) ? WNC_SNOW : WNC_SHADE); }
        wm_holly(a, 230, 71);
    }
#endif
    if (c->mx) { a->alpha(140); for (k = 0; k < 24; k++) a->px((int32_t)a->fw(MMW_SIDE, k, 1901), (int32_t)(a->hash((uint32_t)k * 3u + 1909u) % 76u), th[MMC_MUTE]); a->alpha(256); }   /* (the sides' own) */
    /* the garden: a flower for each spore caught so far in the loop */
    bloomed = lv ? MB_BLOOM : step == 0 ? (u >= 2600) : step == 1 ? 1 + (u >= 1300) + (u >= 3000) : step == 2 ? 3 + (u >= 3000) : 4 + (u >= 3000);
    for (k = 0; k < bloomed; k++) {
        int32_t x = k < 3 ? 14 + k * 18 : 190 + (k - 3) * 18, y = k & 1 ? 66 : 14;
        mm_col_t col = NB_COL[k == 3 ? 1 : k == 4 ? 2 : 0];
        a->alpha(60); a->disc(x, y, 6, col); a->alpha(256);
        a->px(x - 3, y, col); a->px(x + 3, y, col); a->px(x, y - 3, col); a->px(x, y + 3, col); a->rect(x - 1, y - 1, 3, 3, col);
#if AC_WINTER
        if (WN_ON(a)) nb_wn_frost(a, x, y, 4, col);   /* (a frost flower) */
#endif
    }
    /* the spores and their catches */
    if (step == 0) { if (u < 2600) nb_spore(a, cx, cy, nb_in_r(u, 200, 2600, MB_R[0]), 8000, NB_COL[0]); else hit1 = u < 2850; }
    if (step == 1) {
        if (u < 1300) nb_spore(a, cx, cy, nb_in_r(u, -800, 1300, MB_R[0]), 30000, NB_COL[0]); else if (u < 1550) hit1 = 1;
        if (u < 3000) nb_spore(a, cx, cy, nb_in_r(u, 800, 3000, MB_R[0]), 45536, NB_COL[0]); else if (u < 3250) hit1 = 1;
    }
    if (step == 2) { if (u < 3000) { if (u > 700) nb_spore(a, cx, cy, nb_in_r(u, 700, 3000, MB_R[1]), 20000, NB_COL[1]); } else hit2 = u < 3250; }
    if (step == 3) { if (u < 3000) { if (u > 700) nb_spore(a, cx, cy, nb_in_r(u, 700, 3000, MB_R[2]), 40000, NB_COL[2]); } else hit3 = u < 3250; }
    if (lv) {                                    /* your turn: the player's petals, and the spore coming or waiting */
        int r = mb_ring(step);
        int32_t ang = MB_SP[step][MB_I], rr = MB_T < MB_IN ? nb_in_r(MB_T, 0, MB_IN, MB_R[r] + 5) : MB_R[r] + 5 + (nb_tsin(a, tm, 50, 0) >> 13);
        a1 = MB_A(0); a2 = MB_A(1); a3 = MB_A(2);
        w2 = step >= 2 ? 256 : 0; w3 = step == 3 ? 256 : 0; bloomed = MB_BLOOM;
        if (MB_HIT < 0) nb_spore(a, cx, cy, rr, ang, NB_COL[r]);
        else if (MB_HIT < 250) { if (r == 0) hit1 = 1; else if (r == 1) hit2 = 1; else hit3 = 1; }
    }
    nb_ring(c, a, cx, cy, MB_R[0], a1, NB_COL[0], hit1, 256);
    if (hit1) { a->alpha(160); a->disc(cx + ((MB_R[0] * nb_cos(a, a1)) >> 14), cy + ((MB_R[0] * a->sin(a1)) >> 14), 8, NB_COL[0]); a->alpha(256); }
    if (w2) {
        nb_ring(c, a, cx, cy, MB_R[1], a2, NB_COL[1], hit2, w2);
        if (hit2) { a->alpha(160); a->disc(cx + ((MB_R[1] * nb_cos(a, a2)) >> 14), cy + ((MB_R[1] * a->sin(a2)) >> 14), 8, NB_COL[1]); a->alpha(256); }
    }
    if (w3) {
        nb_ring(c, a, cx, cy, MB_R[2], a3, NB_COL[2], hit3, w3);
        if (hit3) { a->alpha(160); a->disc(cx + ((MB_R[2] * nb_cos(a, a3)) >> 14), cy + ((MB_R[2] * a->sin(a3)) >> 14), 8, NB_COL[2]); a->alpha(256); }
    }
    for (k = 0; k < 5; k++) {                    /* the flower in the middle */
        int32_t an = k * 13107 + (int32_t)(tm * 2u);
        a->disc(cx + ((6 * nb_cos(a, an)) >> 14), cy + ((6 * a->sin(an)) >> 14), 3, th[MMC_CAP0]);
    }
    a->disc(cx, cy, 3, th[MMC_PAD]);
    /* the arrow to the knob that joins, as in the game: KNOB 1 at the start, SELECT, ALGORITHM */
    {
        int32_t ta = lv ? (step == 1 ? 0 : 256) : step == 0 ? nb_min(256, nb_max(0, 1800 - u) * 256 / 300) : (step == 2 || step == 3) ? nb_min(nb_ramp(u, 0, 300), nb_max(0, 2600 - u) * 256 / 300) : 0;
        if (step == 0) nb_tag(c, a, 228, 10, -8192, 192, 18, 0, ta, tm, 1);
        if (step == 2) nb_tag(c, a, 12, 10, -24576, 36, 22, 1, ta, tm, 1);
        if (step == 3) nb_tag(c, a, 12, 70, 24576, 40, 50, 2, ta, tm, 1);
    }
    sc->lit = 0;
    if (lv) { sc->glow = step < 2 ? 1u << MMK_K1 : step == 2 ? 1u << MMK_SELECT : 1u << MMK_ALGO; sc->n = 0; return 0; }
    /* the hands: the right hand on KNOB 1 throughout; the left on SELECT for the second ring, ALGORITHM for the third */
    sc->hand[n].kind = MMH_PINCH; sc->hand[n].a = MMK_K1; sc->hand[n].side = 1;
    sc->hand[n].f = (step == 0 && u > 500 && u < 2200) || (step == 1 && ((u > 300 && u < 1100) || (u > 1700 && u < 2700)));
    sc->hand[n].sl = step == 0 ? nb_in(u) : step == 3 ? nb_out(u, MB_MS[3]) : 0; n++;
    if (step == 2) { sc->hand[n].kind = MMH_PINCH; sc->hand[n].a = MMK_SELECT; sc->hand[n].side = -1; sc->hand[n].f = u > 800 && u < 2400; sc->hand[n].sl = nb_max(nb_in(u - 300), nb_out(u, MB_MS[2])); n++; }
    if (step == 3) { sc->hand[n].kind = MMH_PINCH; sc->hand[n].a = MMK_ALGO; sc->hand[n].side = -1; sc->hand[n].f = u > 800 && u < 2400; sc->hand[n].sl = nb_max(nb_in(u - 300), nb_out(u, MB_MS[3])); n++; }
    sc->n = n;
    return 0;
}
static const mm_tutor_t NB_LESSON = {
    4, 1u << 1, {0, 0}, 0, 0,                    /* four steps; the second only shown (each spore on its colour) */
    {3600, 3600, 3800, 3800},
    {NB_W1, 0, NB_W2, 0, NB_W3, 0, NB_W4, 0},
    0, 0, nb_les_tick, 0, nb_les_start, nb_les_live, nb_les_scene, 0,
};

/* its sign on the cabinet (the firmware draws the three's own cabinets; this is for a page that shows the sign): a
 * flower in its rings */
static const uint8_t NB_SIGN[32] = {
    0x07, 0xE0, 0x18, 0x18, 0x20, 0x04, 0x41, 0x82, 0x46, 0x62, 0x88, 0x11, 0x91, 0x89, 0x92, 0x49,
    0x92, 0x49, 0x91, 0x89, 0x88, 0x11, 0x46, 0x62, 0x41, 0x82, 0x20, 0x04, 0x18, 0x18, 0x07, 0xE0,
};

MM_MACHINE(bloom) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(nb_t), 2, 101, 0, 0,   /* (101: the winter skin's file of version 1, docs/WINTER.md: an FM-1 that
                                                    holds main's takes this one as newer, and says so on its card) */
#else
    MM_MAGIC, MM_API, sizeof(nb_t), 2, 1, 0, 0,
#endif
    4, 5, 8, MMF_SIDES | MMF_MODES | MMF_TUTOR,  /* its colour (the fifth), five petals, a ticket every 8 points */
    "NIGHT BLOOM", NB_HELP, NB_SIGN,
    bloom_start, bloom_tick, bloom_draw,
    &NB_LESSON,
};
