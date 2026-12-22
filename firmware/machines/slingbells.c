/* SPDX-License-Identifier: GPL-3.0-only */
/* SLING BELLS: a loaded mystic machine (firmware/src/arcave/mm.h; docs/MACHINES.md), number 18. A sling game under
 * water, in the jellyfish's world: a jellyfish's body is called its bell, and here the bells ring.
 *
 * A big jellyfish hangs at the left and holds Rock in two of its tentacles. The KNOBS pull Rock back against them, as
 * a finger would drag him: KNOB 1 to 4 left and right, SELECT and PRESETS up and down (ALGORITHM stays the jukebox's:
 * another song, and every bell follows its scale). The further back, the harder the throw, and the pull plays a run of
 * notes up the tune's scale as the tentacles tighten. ANY KEY lets go: the jellyfish gives its swimming stroke and
 * Rock flies the other way, singing the key's note. The key also gives Rock its colour (the keyboard's four).
 *
 * In the reef lie little jellyfish asleep, on stones, on cairns of stones, on shelves of the rock. Wake them all: touch
 * one with Rock, or knock the stones from under it, or send a stone rolling into it. Big jellyfish float in between:
 * Rock bounces off their bells, harder than he came, and each one rings its note of the tune. Every bounce and every
 * sleeper woken in one sling counts one higher than the last. A sleeper woken by a Rock of its own colour counts
 * double, and so does everything in a sling let go ON THE BEAT (the big jellyfish beats time).
 *
 * While Rock is under way he can still be played: a KEY is a hop (a swimming stroke of his own, straight up), and
 * KNOB 1 to 4 spin him, which rolls him on along the ground or a shelf when he lands, either way. Both are counted out
 * for each sling (the arrows and the bar at the bottom left).
 *
 * A sling that wakes nobody costs a heart. A reef all awake brings the next one; a reef woken with one sling gives a
 * heart back. After the last reef every bell rings and the game is won.
 *
 *   PEBBLE   six reefs, five hearts, the first half second and more of the throw shown as an arc, two hops, the first two misses cost nothing
 *   ROCK     eight reefs, four hearts, half the arc; the jellyfish sways Rock to and fro in time, and is still for a
 *            moment on each beat: let go on the beat and the throw goes where the arc says. One hop, one free miss.
 *            Every point twice.
 *   CRYSTAL  eight reefs, three hearts, only the arc's first dots, a wider sway, bells that drift. Every point three
 *            times.
 *
 * How it is made. Everything round is a disc: Rock, the stones, the sleepers, the bells. A step is 1/256 s, in whole
 * numbers (places in 1/256 dot, speeds in 1/256 dot a second). A stone lies still (asleep) until something hits it
 * hard enough or what it lay on moves; then it falls, rolls and knocks the others, and lies still again when it has
 * come to rest. Each reef is a short list of things let down from above until they touch (sb_drop), so a cairn or a
 * pile is just its stones named from the bottom up.
 * Its cabinet in the cave is its own (MMF_CAB, sb_cabinet): a big jellyfish on its tentacles in a tide pool, slinging a
 * pebble at two little bells. A firmware from before MM_REV 4 (0.31) stands it in the plain cabinet with its sign.
 * What it keeps (c->keep): byte 0 bit 0 a sling has been let go once, bit 1 a hop or a roll has been made once (the
 * words that tell of them are not shown any more). */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#define SB_NB 24                                 /* discs: Rock is the first */
#define SB_NR 4                                  /* shelves and posts of the rock */
#define SB_NSP 18
#define SB_GY 208                                /* the sea floor */
#define SB_TOP 28                                /* the roof */
#define SB_RR 7                                  /* Rock's size */
#define SB_AX 46                                 /* where the tentacles hold Rock with nothing pulled */
#define SB_AY 134
#define SB_PULL 144                              /* the furthest pull, in quarter dots (36 dots) */
#define SB_CLICK 6                               /* a click of a knob, in quarter dots */
#define SB_G 300                                 /* the fall: dots a second, every second */
#define SB_Q(px) ((int32_t)(px) * 256)
#define SB_V(pxs) ((int32_t)(pxs) * 256)

/* (tests, tests/run_arcave.sh. SBPLAY=1: the game plays itself, each sling the one of some hundreds tried that wakes
   the most; 2: it lets go of a weak pull every time, which wakes nobody; 3: as 1, but it drags
   Rock to its pull click by click and lets go on the beat, as a hand would (the film). SBMODE=n: played in mode n) */
#ifdef AC_TEST_SBMODE
#define SB_TESTMODE(c) ((c)->mode = AC_TEST_SBMODE)
#else
#define SB_TESTMODE(c) ((void)0)
#endif
#if defined DINGHY_HOST && !defined MM_MODULE
#define SB_LOG(...) printf(__VA_ARGS__)
#else
#define SB_LOG(...) ((void)0)
#endif

/* touch places (web/emu/touch_places.h; a knob in an argument is mm.h's MME_) */
#define SB_TCH_ENC 3
#define SB_TCH_KEYS 11
#define SB_TCHE(enc, px, fl) ((uint32_t)(enc) | (uint32_t)(px) << 4 | (uint32_t)(fl) << 12)
#define SB_TCHKS(row, up, typed) ((uint32_t)(row) | (uint32_t)((up) ? 1 : 0) << 4 | (uint32_t)((typed) ? 1 : 0) << 5)

enum { SBK_NONE, SBK_ROCK, SBK_STONE, SBK_SLEEP, SBK_BELL, SBK_FREE };
enum { SBP_AIM, SBP_FLY, SBP_BACK, SBP_CLEAR, SBP_WIN };
typedef struct {
    int32_t x, y, vx, vy;                        /* 1/256 dot, 1/256 dot a second */
    uint32_t sup;                                /* a stone or sleeper at rest: the stones it lies on, a bit each */
    int16_t hx, hy;                              /* a bell: where it floats */
    int16_t t, still;                            /* a bell: ms left of its ring; a woken sleeper: ms since; a stone: steps it has lain quiet */
    uint8_t kind, r, awake, key, zone, hits, sp, rsv;   /* awake: it moves (Rock: under way); key: its note's key; sp: it
                                                    lay on something that does not move, this step */
} sb_body_t;
typedef struct { int16_t x0, y0, x1, y1; } sb_rect_t;
typedef struct { int16_t x, y, vx, vy, t; uint8_t col, rsv; } sb_spark_t;
typedef struct {
    sb_body_t b[SB_NB];
    sb_rect_t rc[SB_NR];
    sb_spark_t sp[SB_NSP];
    int32_t px, py;                              /* the pull, quarter dots from the tentacles' rest */
    int32_t ang, spin;                           /* Rock: how far turned; the spin still in him (1/256 dot a second) */
    int32_t acc, ph, pt;                         /* time not yet stepped; SBP_..., ms in it */
    int32_t reef, nreef, left, par;              /* which reef, of how many; sleepers still asleep, and at its start */
    int32_t slings, chain, freed, gain;          /* this reef's slings; this sling's count, its woken; points not yet paid */
    int32_t rest, hops, roll, misses;            /* ms Rock has lain still; hops and roll left this sling; free misses left */
    int32_t squash, clack, miss_t, tens;         /* ms: the big bell's stroke, since a knock, a miss's flash; the pull's last note */
    int32_t pop_x, pop_y, pop_t, pop_v;          /* the points just made, rising where they were made */
    int32_t bx, by;                              /* where Rock lay when the sling was over */
    uint32_t voice, seed, ms;
    int16_t trail[8][2];
    int32_t trail_t;
    uint8_t nb, nr, zone, onbeat, mode, said, rsv[2];
#ifdef AC_TEST_SBPLAY
    int32_t tx, ty, aim;                         /* (tests, SBPLAY=3: the pull it is dragging Rock to) */
#endif
} sb_t;

static const uint8_t SB_HEARTS[3] = {5, 4, 3}, SB_NREEF[3] = {6, 8, 8}, SB_HOPS[3] = {2, 1, 1}, SB_ROLL[3] = {30, 22, 16};
static const uint8_t SB_FREE[3] = {2, 1, 0}, SB_DOTS[3] = {9, 5, 3}, SB_BOB[3] = {2, 3, 4};
static const int16_t SB_SWAY[3] = {0, 910, 1640};   /* how far the jellyfish sways the pull, 65536 a turn (5 and 9 degrees) */
static const uint8_t SB_ZKEY[4] = {0, 7, 13, 20};   /* each colour's first key */

/* the reefs: things let down in order. A shelf: its corner, width, height. A bell: its middle, its size. A stone: where
   across, its size, from what height (0: the roof). A sleeper: where across, from what height */
enum { SB_END, SB_SHELF, SB_BELL, SB_STONE, SB_SLEEPER };
static const uint8_t SB_REEF[] = {
    /* 0  two cairns */
    SB_STONE, 142, 8, 0, SB_SLEEPER, 142, 0, SB_STONE, 196, 9, 0, SB_STONE, 196, 7, 0, SB_SLEEPER, 196, 0, SB_END,
    /* 1  a bell, a shelf behind it */
    SB_BELL, 126, 96, 12, SB_SHELF, 184, 128, 52, 6, SB_SLEEPER, 212, 0, SB_STONE, 152, 8, 0, SB_STONE, 152, 7, 0,
    SB_SLEEPER, 152, 0, SB_END,
    /* 2  a pile */
    SB_STONE, 138, 8, 0, SB_STONE, 154, 8, 0, SB_STONE, 170, 8, 0, SB_STONE, 146, 7, 0, SB_STONE, 162, 7, 0,
    SB_SLEEPER, 154, 0, SB_STONE, 206, 9, 0, SB_SLEEPER, 206, 0, SB_SLEEPER, 228, 0, SB_END,
    /* 3  a post, and two behind it under a bell */
    SB_SHELF, 148, 150, 8, 58, SB_SLEEPER, 152, 0, SB_STONE, 184, 8, 0, SB_SLEEPER, 184, 0, SB_STONE, 216, 8, 0,
    SB_STONE, 216, 7, 0, SB_SLEEPER, 216, 0, SB_BELL, 224, 84, 12, SB_END,
    /* 4  an overhang: two under it, to be rolled at */
    SB_SHELF, 162, 152, 74, 6, SB_SLEEPER, 190, 170, SB_SLEEPER, 224, 170, SB_STONE, 204, 8, 0, SB_SLEEPER, 204, 0, SB_END,
    /* 5  two bells as stairs to a high shelf */
    SB_BELL, 112, 164, 11, SB_BELL, 158, 112, 12, SB_SHELF, 194, 76, 42, 6, SB_SLEEPER, 206, 0, SB_SLEEPER, 226, 0,
    SB_STONE, 190, 9, 100, SB_STONE, 190, 8, 100, SB_STONE, 190, 7, 100, SB_SLEEPER, 190, 100, SB_END,
    /* 6  the great pile */
    SB_STONE, 134, 8, 0, SB_STONE, 150, 8, 0, SB_STONE, 166, 8, 0, SB_STONE, 182, 8, 0, SB_STONE, 198, 8, 0,
    SB_STONE, 142, 8, 0, SB_STONE, 158, 8, 0, SB_STONE, 174, 8, 0, SB_STONE, 190, 8, 0,
    SB_SLEEPER, 150, 0, SB_SLEEPER, 166, 0, SB_SLEEPER, 182, 0, SB_SLEEPER, 226, 0, SB_END,
    /* 7  the gate: a wall to be cleared, a shelf behind it, a bell over it */
    SB_SHELF, 124, 136, 8, 72, SB_SHELF, 170, 124, 66, 6, SB_BELL, 150, 72, 11, SB_SLEEPER, 128, 0, SB_SLEEPER, 192, 0,
    SB_SLEEPER, 222, 0, SB_STONE, 204, 8, 140, SB_SLEEPER, 204, 140, SB_END,
};

/* a few letters the words need (the firmware's font has them) */
#define U_AG "\xC3\x80"
#define U_AA "\xC3\x81"
#define U_AC "\xC3\x82"
#define U_AU "\xC3\x84"
#define U_AR "\xC3\x85"
#define U_AE "\xC3\x86"
#define U_CC "\xC3\x87"
#define U_EG "\xC3\x88"
#define U_EA "\xC3\x89"
#define U_EC "\xC3\x8A"
#define U_OA "\xC3\x93"
#define U_OU "\xC3\x96"
#define U_OS "\xC3\x98"
#define U_UU "\xC3\x9C"
#define U_GB "\xC4\x9E"
#define U_ID "\xC4\xB0"
#define U_SC "\xC5\x9E"
/* the words said in the game, a language each as the help (English, Deutsch, Dansk, Français, Español, Türkçe,
   Nederlands) */
enum { SBW_PULL, SBW_GO, SBW_FLY, SBW_BEAT, SBW_COLOUR, SBW_ONE, SBW_CLEAR, SBW_WIN, SBW_AGAIN, SBW_N };
static const char *const SB_WORD[SBW_N][7] = {
    {"TURN THE KNOBS: PULL BACK", "KN" U_OU "PFE DREHEN: ZUR" U_UU "CKZIEHEN", "DREJ KNAPPERNE: TR" U_AE "K TILBAGE", "TOURNE LES BOUTONS : TIRE EN ARRI" U_EG "RE",
     "GIRA LOS MANDOS: TIRA HACIA ATR" U_AA "S", "D" U_UU U_GB "MELER" U_ID " " U_CC "EV" U_ID "R: GER" U_ID " " U_CC "EK", "DRAAI AAN DE KNOPPEN: TREK TERUG"},
    {"PRESS A KEY: LET GO", "TASTE DR" U_UU "CKEN: LOSLASSEN", "TRYK P" U_AR " EN TANGENT: SLIP", "APPUIE SUR UNE TOUCHE : L" U_AC "CHE",
     "PULSA UNA TECLA: SUELTA", "B" U_ID "R TU" U_SC "A BAS: BIRAK", "DRUK OP EEN TOETS: LAAT LOS"},
    {"KEY: HOP   KNOBS: ROLL", "TASTE: H" U_UU "PFEN   KN" U_OU "PFE: ROLLEN", "TANGENT: HOP   KNAPPER: RUL", "TOUCHE : SAUT   BOUTONS : ROULE",
     "TECLA: SALTO   MANDOS: RUEDA", "TU" U_SC ": ZIPLA   D" U_UU U_GB "MELER: YUVARLAN", "TOETS: SPRING   KNOPPEN: ROL"},
    {"ON THE BEAT", "IM TAKT", "I TAKT", "EN RYTHME", "A COMP" U_AA "S", "R" U_ID "T" U_ID "MDE", "OP DE MAAT"},
    {"SAME COLOUR", "GLEICHE FARBE", "SAMME FARVE", "M" U_EC "ME COULEUR", "MISMO COLOR", "AYNI RENK", "ZELFDE KLEUR"},
    {"ONE SLING!", "EIN WURF!", "ET KAST!", "UN SEUL LANCER !", "UN SOLO TIRO!", "TEK ATI" U_SC "!", "EEN WORP!"},
    {"THE REEF IS AWAKE", "DAS RIFF IST WACH", "REVET ER V" U_AR "GENT", "LE R" U_EA "CIF EST R" U_EA "VEILL" U_EA, "EL ARRECIFE DESPIERTA", "RES" U_ID "F UYANDI",
     "HET RIF IS WAKKER"},
    {"EVERY BELL RINGS", "ALLE GLOCKEN KLINGEN", "ALLE KLOKKER RINGER", "TOUTES LES CLOCHES SONNENT", "TODAS LAS CAMPANAS SUENAN",
     "B" U_UU "T" U_UU "N " U_CC "ANLAR " U_CC "ALIYOR", "ALLE KLOKKEN LUIDEN"},
    {"TRY AGAIN", "NOCH MAL", "PR" U_OS "V IGEN", "ENCORE UNE FOIS", "OTRA VEZ", "TEKRAR DENE", "NOG EEN KEER"},
};
static const char *sb_word(const mm_ctx_t *c, int32_t w)
{
    const char *t = SB_WORD[w][c->lang < 7 ? c->lang : 0];
    return t ? t : SB_WORD[w][0];
}

static int32_t sb_abs(int32_t v) { return v < 0 ? -v : v; }
static int32_t sb_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t sb_sqrt(int32_t v)
{
    int32_t r = 0, b = 1 << 30;
    if (v <= 0) return 0;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}
static uint32_t sb_rnd(sb_t *s) { s->seed = s->seed * 1664525u + 1013904223u; return s->seed >> 16; }
static void sb_puff(sb_t *s, int32_t x, int32_t y, uint32_t col, int32_t n)
{
    int32_t k;
    for (k = 0; k < SB_NSP && n > 0; k++)
        if (s->sp[k].t <= 0) {
            s->sp[k].x = (int16_t)(x * 16); s->sp[k].y = (int16_t)(y * 16);
            s->sp[k].vx = (int16_t)((int32_t)(sb_rnd(s) % 49u) - 24); s->sp[k].vy = (int16_t)(-8 - (int32_t)(sb_rnd(s) % 30u));
            s->sp[k].t = 600; s->sp[k].col = (uint8_t)col; n--;
        }
}

/* ---------------------------------------------------------------- a reef is built */
/* would a disc of size r with its middle at x, y (1/256 dot) lie in the floor, a shelf, a stone or a sleeper? */
static int32_t sb_blocked(const sb_t *s, int32_t x, int32_t y, int32_t r)
{
    int32_t k, dx, dy, rs;
    if (y + SB_Q(r) > SB_Q(SB_GY)) return 1;
    for (k = 0; k < s->nr; k++) {
        const sb_rect_t *rc = &s->rc[k];
        dx = (x - sb_clamp(x, SB_Q(rc->x0), SB_Q(rc->x1))) >> 4; dy = (y - sb_clamp(y, SB_Q(rc->y0), SB_Q(rc->y1))) >> 4;
        if (dx * dx + dy * dy < (r << 4) * (r << 4)) return 1;
    }
    for (k = 1; k < s->nb; k++) {
        const sb_body_t *q = &s->b[k];
        if (q->kind != SBK_STONE && q->kind != SBK_SLEEP) continue;
        dx = (q->x - x) >> 4; dy = (q->y - y) >> 4; rs = (r + q->r) << 4;
        if (sb_abs(dx) < rs && sb_abs(dy) < rs && dx * dx + dy * dy < rs * rs) return 1;
    }
    return 0;
}
/* a stone or a sleeper let down at x from y0 until it touches: its place in the list, or -1 */
static int32_t sb_drop(sb_t *s, int32_t kind, int32_t x, int32_t r, int32_t y0)
{
    sb_body_t *b;
    int32_t y;
    if (s->nb >= SB_NB) return -1;
    if (y0 < SB_TOP + r) y0 = SB_TOP + r;
    for (y = SB_Q(y0); !sb_blocked(s, SB_Q(x), y + 64, r); y += 64) { }
    b = &s->b[s->nb];
    b->kind = (uint8_t)kind; b->r = (uint8_t)r; b->x = SB_Q(x); b->y = y; b->vx = b->vy = 0; b->awake = 0; b->sup = 0; b->t = 0; b->still = 0;
    return s->nb++;
}
/* the stones at rest that disc i lies on: those under it that it touches */
static uint32_t sb_sup(const sb_t *s, int32_t i)
{
    const sb_body_t *p = &s->b[i];
    uint32_t m = 0;
    int32_t j, dx, dy, rs;
    for (j = 1; j < s->nb; j++) {
        const sb_body_t *q = &s->b[j];
        if (j == i || q->kind != SBK_STONE || q->awake || q->y <= p->y) continue;
        dx = (q->x - p->x) >> 4; dy = (q->y - p->y) >> 4; rs = ((p->r + q->r) << 4) + 24;
        if (sb_abs(dx) < rs && dy < rs && dx * dx + dy * dy < rs * rs) m |= 1u << j;
    }
    return m;
}
static void sb_build(sb_t *s, int32_t reef)
{
    const uint8_t *p = SB_REEF;
    int32_t k, n = 0;
    for (k = 0; k < reef; k++) { while (*p != SB_END) p += *p == SB_SHELF ? 5 : *p == SB_SLEEPER ? 3 : 4; p++; }
    for (k = 1; k < SB_NB; k++) s->b[k].kind = SBK_NONE;
    s->b[0].kind = SBK_ROCK; s->b[0].r = SB_RR; s->b[0].awake = 0; s->b[0].vx = s->b[0].vy = 0;
    s->nb = 1; s->nr = 0;
    for (; *p != SB_END; p += *p == SB_SHELF ? 5 : *p == SB_SLEEPER ? 3 : 4) {
        if (*p == SB_SHELF && s->nr < SB_NR) {
            sb_rect_t *rc = &s->rc[s->nr++];
            rc->x0 = p[1]; rc->y0 = p[2]; rc->x1 = (int16_t)(p[1] + p[3]); rc->y1 = (int16_t)(p[2] + p[4]);
        } else if (*p == SB_BELL && s->nb < SB_NB) {
            sb_body_t *b = &s->b[s->nb++];
            b->kind = SBK_BELL; b->r = p[3]; b->hx = p[1]; b->hy = p[2]; b->x = SB_Q(p[1]); b->y = SB_Q(p[2]); b->awake = 0; b->sup = 0; b->t = 0; b->hits = 0;
            b->key = (uint8_t)sb_clamp((200 - p[2]) / 6, 0, 26); b->zone = (uint8_t)((s->nb + reef) % 5);   /* the higher it floats, the higher its note */
        } else if (*p == SB_STONE) sb_drop(s, SBK_STONE, p[1], p[2], p[3]);
        else if (*p == SB_SLEEPER) {
            k = sb_drop(s, SBK_SLEEP, p[1], 6, p[2]);
            if (k >= 0) { s->b[k].zone = (uint8_t)((n + reef) & 3); s->b[k].key = (uint8_t)(SB_ZKEY[s->b[k].zone] + (n * 2) % 6); n++; }
        }
    }
    for (k = 1; k < s->nb; k++) if (s->b[k].kind == SBK_STONE || s->b[k].kind == SBK_SLEEP) s->b[k].sup = sb_sup(s, k);
    s->left = s->par = n; s->slings = 0; s->reef = reef;
}

/* ---------------------------------------------------------------- what happens (a 0: tried, not played: no sound) */
static void sb_let_voice(sb_t *s, const mm_api_t *a) { if (a && s->voice) a->let(s->voice); s->voice = 0; }
/* a bell's note: an FM bell that dies away by itself */
static void sb_ring(const mm_api_t *a, int32_t key, int32_t up, uint32_t vol)
{
    int32_t n = a->key_note(sb_clamp(key, 0, 26)) + 12 * up;
    uint32_t h;
    a->tone(150, 16, 500, 56);                   /* bright as it is struck; its second pitch three and a half times the note's */
    h = a->hold(n, MM_FM, vol, 2, 800, 0, 400, 130);
    if (h) a->let_in(h, 800); else a->sfx(n, 0, 500, MM_SINE, vol, 2, 130);
}
/* something struck something hard, at speed v: a stone's clack, low in the tune's scale (the bigger the lower), Rock's
   thud; and Rock's own note ends */
static void sb_knock(sb_t *s, const mm_api_t *a, int32_t i, int32_t v)
{
    int32_t vol;
    if (!a) return;
    if (i == 0) sb_let_voice(s, a);
    if (s->clack > 0) return;
    s->clack = 45;
    vol = sb_clamp(500 + (v >> 8) * 9, 500, 2600);
    if (i) a->sfx(a->key_note(2 * (9 - sb_clamp(s->b[i].r, 4, 9))) - 12, 0, 70, MM_TRI, (uint32_t)vol, 1, 30);
    else a->sfx(a->key_note(0) - 12, 0, 110, MM_SINE, (uint32_t)vol, 1, 20);
}
/* sleeper i wakes (rock: touched by Rock himself): it swims up and away singing, and is counted */
static void sb_free(sb_t *s, const mm_api_t *a, int32_t i, int32_t rock)
{
    sb_body_t *b = &s->b[i];
    int32_t fly = s->b[0].awake, same = fly && b->zone == s->zone, pts, n;
    b->kind = SBK_FREE; b->t = 0; b->sup = 0; b->vx = b->vy = 0;
    s->left--; s->freed++;
    if (fly) { s->chain++; pts = 10 * s->chain * (1 + s->mode) << (s->onbeat + same); } else pts = 10 * (1 + s->mode);
    s->gain += pts;
    if (!a) return;
    n = b->key;
    a->sfx(a->key_note(n), 0, 260, MM_SINE, 2600, 3, 120);
    a->sfx(a->key_note(sb_clamp(n + 4, 0, 26)), 90, 260, MM_SINE, 2300, 3, 120);
    a->sfx(a->key_note(sb_clamp(n + 7, 0, 26)), 180, 340, MM_SINE, 2300, 3, 140);
    if (same) a->sfx(a->key_note(n) + 24, 270, 420, MM_TRI, 1500, 3, 160);
    a->nudge(MMN_OPEN, 90);
    if (s->chain >= 3) a->nudge(MMN_ARP, 120);
    sb_puff(s, b->x >> 8, b->y >> 8, (uint32_t)(MMC_ZONE0 + b->zone), same ? 6 : 4);
    s->pop_x = b->x >> 8; s->pop_y = (b->y >> 8) - 10; s->pop_t = 900; s->pop_v = pts;
    if (same) s->said |= 1u << SBW_COLOUR;
    SB_LOG("%6u ms  sling bells: sleeper %d woken %s, %d in this sling%s, %d points, %d left\n", (unsigned)s->ms, (int)i,
           rock ? "by Rock" : fly ? "by a stone or its perch gone" : "by the rubble", (int)s->chain, same ? ", its own colour" : "", (int)pts, (int)s->left);
    (void)rock;
}

/* ---------------------------------------------------------------- a step of 1/256 s */
/* disc i against the floor, the walls, the roof and the shelves */
static void sb_bounds(sb_t *s, const mm_api_t *a, int32_t i)
{
    sb_body_t *b = &s->b[i];
    int32_t r = SB_Q(b->r), r4 = b->r << 4, e = i ? 50 : 105, fr = i ? 6 : 8, k, hit = 0;
    if (b->y + r > SB_Q(SB_GY)) {
        b->y = SB_Q(SB_GY) - r;
        if (b->vy > 0) { hit = b->vy; b->vy = -(b->vy * e >> 8); if (b->vy > -SB_V(10)) b->vy = 0; }
        b->vx -= b->vx >> fr; b->sp = 1;
    }
    if (b->x < r) { b->x = r; if (b->vx < 0) { if (-b->vx > hit) hit = -b->vx; b->vx = -(b->vx * e >> 8); } }
    if (b->x > SB_Q(240) - r) { b->x = SB_Q(240) - r; if (b->vx > 0) { if (b->vx > hit) hit = b->vx; b->vx = -(b->vx * e >> 8); } }
    if (b->y < SB_Q(SB_TOP) + r) { b->y = SB_Q(SB_TOP) + r; if (b->vy < 0) { if (-b->vy > hit) hit = -b->vy; b->vy = -(b->vy * e >> 8); } }
    for (k = 0; k < s->nr; k++) {
        const sb_rect_t *rc = &s->rc[k];
        int32_t dx = (b->x - sb_clamp(b->x, SB_Q(rc->x0), SB_Q(rc->x1))) >> 4, dy = (b->y - sb_clamp(b->y, SB_Q(rc->y0), SB_Q(rc->y1))) >> 4, d, nx, ny, vn;
        if (dx >= r4 || dx <= -r4 || dy >= r4 || dy <= -r4) continue;
        d = dx * dx + dy * dy;
        if (!d) { b->y = SB_Q(rc->y0) - r; if (b->vy > 0) b->vy = 0; b->sp = 1; continue; }   /* (its middle inside: up and out) */
        if (d >= r4 * r4) continue;
        d = sb_sqrt(d); if (d < 1) d = 1;
        nx = dx * 256 / d; ny = dy * 256 / d;    /* out of the shelf */
        b->x += nx * (r4 - d) >> 4; b->y += ny * (r4 - d) >> 4;
        vn = (b->vx * nx + b->vy * ny) >> 8;
        if (vn < 0) { if (-vn > hit) hit = -vn; b->vx -= ((256 + e) * vn >> 8) * nx >> 8; b->vy -= ((256 + e) * vn >> 8) * ny >> 8; }
        if (ny < -180) { b->sp = 1; b->vx -= b->vx >> fr; if (sb_abs(b->vy) < SB_V(10)) b->vy = 0; }   /* (on top of it) */
    }
    if (hit > SB_V(50)) sb_knock(s, a, i, hit);
}
/* disc i, which moves, against disc j */
static void sb_pair(sb_t *s, const mm_api_t *a, int32_t i, int32_t j)
{
    sb_body_t *p = &s->b[i], *q = &s->b[j];
    int32_t dx, dy, rs, d, nx, ny, pen, vn, mi, mj, k;
    if (q->kind == SBK_NONE || q->kind == SBK_FREE || (q->kind == SBK_ROCK && !q->awake)) return;
    if (q->awake && j < i) return;               /* (two that move: once) */
    dx = (q->x - p->x) >> 4; dy = (q->y - p->y) >> 4; rs = (p->r + q->r) << 4;
    if (dx >= rs || dx <= -rs || dy >= rs || dy <= -rs) return;
    d = dx * dx + dy * dy;
    if (d >= rs * rs) return;
    if (q->kind == SBK_SLEEP) {                  /* a sleeper: Rock's touch wakes it, or a stone that is still going */
        if (i == 0 || sb_abs(p->vx) + sb_abs(p->vy) > SB_V(30)) sb_free(s, a, j, i == 0);
        return;
    }
    d = sb_sqrt(d);
    if (d < 1) { d = 1; dx = 0; dy = 1; }
    nx = dx * 256 / d; ny = dy * 256 / d; pen = rs - d;   /* from i toward j */
    vn = ((q->awake ? q->vx - p->vx : -p->vx) * nx + (q->awake ? q->vy - p->vy : -p->vy) * ny) >> 8;   /* below 0: closing */
    if (q->kind == SBK_BELL) {                   /* a bell: Rock leaves it harder than he came (three times a sling), and it rings */
        p->x -= nx * pen >> 4; p->y -= ny * pen >> 4;
        if (vn < 0) {
            int32_t out = -vn * (i == 0 && q->hits < 3 ? 235 : 128) >> 8;
            if (i == 0 && q->hits < 3 && out < SB_V(200)) out = SB_V(200);
            if (ny > 180 && out < SB_V(20)) { out = 0; p->sp = 1; }   /* (come to rest on top of it) */
            p->vx += (vn - out) * nx >> 8; p->vy += (vn - out) * ny >> 8;
            if (q->t < 250) {
                q->t = 400;
                if (i == 0) {
                    if (q->hits < 3) { q->hits++; s->chain++; s->gain += 2 * (1 + s->mode); }
                    if (a) { sb_ring(a, q->key, 0, 3000); a->nudge(MMN_SPARK, 80); sb_puff(s, q->x >> 8, q->y >> 8, q->zone % 5u + MMC_CAP0, 3); }
                    if (a) SB_LOG("%6u ms  sling bells: Rock off bell %d (its %d. time), %d in this sling\n", (unsigned)s->ms, (int)j, (int)q->hits, (int)s->chain);
                } else if (a) sb_ring(a, q->key, 0, 1200);
            }
        }
        return;
    }
    if (!q->awake) {                             /* a stone at rest: knocked awake by a hard blow, else it stands as the rock does */
        if (-vn > SB_V(45)) {
            q->awake = 1; q->still = 0; q->sup = 0;
            if (i == 0) { s->gain += 1 + s->mode; if (a) SB_LOG("%6u ms  sling bells: Rock knocks stone %d\n", (unsigned)s->ms, (int)j); }
        } else {
            p->x -= nx * pen >> 4; p->y -= ny * pen >> 4;
            if (vn < 0) { p->vx += ((256 + 40) * vn >> 8) * nx >> 8; p->vy += ((256 + 40) * vn >> 8) * ny >> 8; }
            if (ny > 180) { p->sp = 1; p->vx -= p->vx >> (i ? 6 : 8); }
            return;
        }
    }
    mi = p->r * p->r * (i == 0 ? 2 : 1); mj = q->r * q->r * (j == 0 ? 2 : 1);   /* Rock is the heavier */
    p->x -= nx * pen * mj / (mi + mj) >> 4; p->y -= ny * pen * mj / (mi + mj) >> 4;
    q->x += nx * pen * mi / (mi + mj) >> 4; q->y += ny * pen * mi / (mi + mj) >> 4;
    if (vn < 0) {
        k = -vn * (256 + 70) >> 8;
        p->vx -= (k * mj / (mi + mj)) * nx >> 8; p->vy -= (k * mj / (mi + mj)) * ny >> 8;
        q->vx += (k * mi / (mi + mj)) * nx >> 8; q->vy += (k * mi / (mi + mj)) * ny >> 8;
        if (-vn > SB_V(50)) sb_knock(s, a, i, -vn);
    }
}
static void sb_step(sb_t *s, const mm_api_t *a)
{
    int32_t i, j, t;
    for (i = 0; i < s->nb; i++) {
        sb_body_t *b = &s->b[i];
        if (!b->awake) continue;
        if (i == 0) {                            /* Rock: his spin rolls him on where he lies on something, and a little in the water */
            t = sb_clamp(s->spin, b->sp ? -SB_V(5) : -SB_V(1), b->sp ? SB_V(5) : SB_V(1));
            b->vx += t; s->spin -= t;
            b->vx -= b->vx >> 10; b->vy -= b->vy >> 10;
        } else { b->vx -= b->vx >> 9; b->vy -= b->vy >> 9; }
        b->sp = 0;
        b->vy += SB_G;
        b->x += b->vx >> 8; b->y += b->vy >> 8;
        sb_bounds(s, a, i);
    }
    for (i = 0; i < s->nb; i++) if (s->b[i].awake) for (j = 0; j < s->nb; j++) if (j != i) sb_pair(s, a, i, j);
    for (i = 1; i < s->nb; i++) {
        sb_body_t *b = &s->b[i];
        if (b->kind == SBK_STONE && b->awake) {  /* a stone come to rest on what does not move lies still again */
            if (b->sp && sb_abs(b->vx) + sb_abs(b->vy) < SB_V(12)) {
                if (++b->still > 80) { b->awake = 0; b->vx = b->vy = 0; b->sup = sb_sup(s, i); }
            } else b->still = 0;
        } else if ((b->kind == SBK_STONE || b->kind == SBK_SLEEP) && b->sup) {   /* what it lay on has moved: it falls */
            for (j = 1; j < s->nb; j++)
                if ((b->sup >> j & 1u) && (s->b[j].kind != SBK_STONE || s->b[j].awake)) {
                    if (b->kind == SBK_SLEEP) sb_free(s, a, i, 0); else { b->awake = 1; b->still = 0; b->sup = 0; }
                    break;
                }
        }
    }
}

/* ---------------------------------------------------------------- the sling */
/* the pull as the jellyfish holds it now, 1/256 dot from the rest: swayed in time (ROCK and CRYSTAL), still on the beat */
static void sb_pull(const sb_t *s, const mm_ctx_t *c, const mm_api_t *a, int32_t *dx, int32_t *dy)
{
    int32_t th = SB_SWAY[s->mode] * a->sin((int32_t)(c->beat_q8 * 128u)) / 16384, sn = a->sin(th), cs = a->sin(th + 16384);
    *dx = (s->px * cs - s->py * sn) >> 8; *dy = (s->px * sn + s->py * cs) >> 8;
}
/* let go: Rock leaves the other way, as fast as he was pulled far */
static void sb_launch(sb_t *s, const mm_api_t *a, int32_t dx, int32_t dy, int32_t key, int32_t zone, int32_t onbeat)
{
    sb_body_t *r = &s->b[0];
    int32_t k;
    r->x = SB_Q(SB_AX) + dx; r->y = SB_Q(SB_AY) + dy; r->vx = -dx * 85 / 9; r->vy = -dy * 85 / 9; r->awake = 1; r->sp = 0;
    s->ph = SBP_FLY; s->pt = 0; s->chain = 0; s->freed = 0; s->rest = 0; s->spin = 0;
    s->hops = SB_HOPS[s->mode]; s->roll = SB_ROLL[s->mode]; s->zone = (uint8_t)zone; s->onbeat = (uint8_t)onbeat; s->slings++; s->squash = 320;
    for (k = 1; k < s->nb; k++) s->b[k].hits = 0;
    for (k = 0; k < 8; k++) { s->trail[k][0] = (int16_t)(r->x >> 8); s->trail[k][1] = (int16_t)(r->y >> 8); }
    if (!a) return;
    sb_let_voice(s, a);
    a->fw(MMW_WHOOSH, 0, 0);
    a->tone(40, 210, 500, 0); a->move(60, 120, 22, 0, 0, 0);   /* Rock's own voice, the key's note: the vowel opens, a sway comes in */
    s->voice = a->hold(a->key_note(key) + 12, MM_VOICE, 2300, 20, 300, 170, 260, 90);
    if (onbeat) a->nudge(MMN_LEAD, 110);
    SB_LOG("%6u ms  sling bells: let go, pulled %d,%d, speed %d,%d, key %d (colour %d)%s\n", (unsigned)s->ms, (int)(dx >> 8), (int)(dy >> 8),
           (int)(r->vx >> 8), (int)(r->vy >> 8), (int)key, (int)zone, onbeat ? ", on the beat" : "");
}
#ifdef AC_TEST_SBPLAY
/* (tests) the sling of some hundreds that wakes the most, tried on a copy of the reef; 0: none wakes anybody */
/* one sling tried on a copy: 0 if it wakes nobody, else how good it is. sh: the bells moved that many dots (they bob and
   drift while Rock flies, and the copy holds them still) */
static int32_t sb_try(const sb_t *s, int32_t dx, int32_t dy, int32_t sh)
{
    sb_t t = *s;
    int32_t n, q, k;
    for (k = 1; k < t.nb; k++) if (t.b[k].kind == SBK_BELL) { t.b[k].x += SB_Q(sh) * (s->mode == MM_CRYSTAL ? 2 : 0); t.b[k].y += SB_Q(sh); }
    sb_launch(&t, 0, dx, dy, 12, 9, 0);
    for (n = 0, q = 0; n < 2300 && q < 140 && t.left; n++) {
        sb_step(&t, 0);
        q = t.b[0].sp && sb_abs(t.b[0].vx) + sb_abs(t.b[0].vy) < SB_V(14) ? q + 1 : 0;
    }
    return t.freed ? t.freed * 1000 + t.chain * 10 - n / 100 : 0;
}
static int32_t sb_solve(sb_t *s, const mm_ctx_t *c, const mm_api_t *a, int32_t still)
{
    int32_t x, y, q, dx, dy, best = 0, bx = 0, by = 0, th = still ? 0 : SB_SWAY[s->mode] * a->sin((int32_t)(c->beat_q8 * 128u)) / 16384, sn = a->sin(th), cs = a->sin(th + 16384);
    for (y = -SB_PULL; y <= SB_PULL; y += 10)
        for (x = -SB_PULL; x <= SB_PULL; x += 10) {
            if (x * x + y * y > SB_PULL * SB_PULL || x * x + y * y < 60 * 60) continue;
            dx = (x * cs - y * sn) >> 8; dy = (x * sn + y * cs) >> 8;
            q = sb_try(s, dx, dy, 0);
            if (q <= best) continue;
            if (!sb_try(s, dx, dy, 3) || !sb_try(s, dx, dy, -3)) continue;   /* (one that the bells' bobbing cannot spoil) */
            best = q; bx = x; by = y;
        }
    if (best) { s->px = bx; s->py = by; }
    return best;
}
#endif

/* ---------------------------------------------------------------- the game */
static void sb_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sb_t *s = (SB_TESTMODE(c), st);
    if (c->mode > MM_CRYSTAL) c->mode = MM_PEBBLE;
    s->mode = c->mode; s->seed = c->ms * 2654435761u + 1u; s->ms = c->ms;
    s->nreef = SB_NREEF[s->mode]; s->misses = SB_FREE[s->mode];
    c->lives = SB_HEARTS[s->mode];
    sb_build(s, 0);
    s->px = -60; s->py = 36; s->ph = SBP_AIM; s->tens = -1;
    SB_LOG("%6u ms  sling bells: %s, %d reefs, %d hearts; reef 1: %d sleepers, %d discs\n", (unsigned)c->ms, c->mode == MM_CRYSTAL ? "CRYSTAL" : c->mode ? "ROCK" : "PEBBLE",
           (int)s->nreef, (int)c->lives, (int)s->left, (int)s->nb - 1);
    (void)a;
}
/* the sling is over: Rock lies still (or has been under way too long) */
static void sb_land(sb_t *s, mm_ctx_t *c, const mm_api_t *a)
{
    sb_body_t *r = &s->b[0];
    r->awake = 0; r->vx = r->vy = 0; s->spin = 0;
    sb_let_voice(s, a);
    s->bx = r->x >> 8; s->by = r->y >> 8;
    s->ph = SBP_BACK; s->pt = 0;
    SB_LOG("%6u ms  sling bells: the sling is over at %d,%d: %d woken, %d left, %d hearts\n", (unsigned)c->ms, (int)s->bx, (int)s->by, (int)s->freed, (int)s->left, (int)c->lives);
#if defined DINGHY_HOST && !defined MM_MODULE     /* (tests: nothing lies inside anything else, or outside the water) */
    {
        int32_t i, j;
        for (i = 0; i < s->nb; i++) {
            const sb_body_t *p = &s->b[i];
            if (p->kind != SBK_ROCK && p->kind != SBK_STONE && p->kind != SBK_SLEEP) continue;
            if (p->x < SB_Q(p->r) - 256 || p->x > SB_Q(240 - p->r) + 256 || p->y > SB_Q(SB_GY - p->r) + 256 || p->y < SB_Q(SB_TOP))
                printf("%6u ms  sling bells: WRONG, disc %d out of the water at %d,%d\n", (unsigned)c->ms, (int)i, (int)(p->x >> 8), (int)(p->y >> 8));
            for (j = i + 1; j < s->nb; j++) {
                const sb_body_t *q = &s->b[j];
                int32_t dx = (p->x - q->x) >> 8, dy = (p->y - q->y) >> 8, rr = p->r + q->r - 3;
                if ((q->kind == SBK_STONE || q->kind == SBK_SLEEP) && dx * dx + dy * dy < rr * rr)
                    printf("%6u ms  sling bells: WRONG, discs %d and %d lie in each other (%d,%d)\n", (unsigned)c->ms, (int)i, (int)j, (int)dx, (int)dy);
            }
        }
    }
#endif
    if (s->freed || !s->left) return;
    if (s->misses > 0) {                         /* a miss that costs nothing yet */
        s->misses--; a->say(sb_word(c, SBW_AGAIN)); a->sfx(a->key_note(4) - 12, 0, 240, MM_TRI, 1700, 6, 60);
        SB_LOG("%6u ms  sling bells: nobody woken, free (%d more)\n", (unsigned)c->ms, (int)s->misses);
        return;
    }
    c->lives--; s->miss_t = 260;
    a->say((const char *)a->fw(MMW_TEXT, MMS_MISS, 0)); a->sfx(43, 0, 240, MM_SAW, 2200, 2, 60);
    SB_LOG("%6u ms  sling bells: nobody woken, a heart: %d left\n", (unsigned)c->ms, (int)c->lives);
    if (c->lives <= 0) a->over();
}
static void sb_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sb_t *s = (SB_TESTMODE(c), st);
    sb_body_t *r = &s->b[0];
    int32_t h = c->enc[MME_KNOB1] + c->enc[MME_KNOB2] + c->enc[MME_KNOB3] + c->enc[MME_KNOB4], v = c->enc[MME_SELECT] + c->enc[MME_PRESETS];
    int32_t key = -1, k, n, dx = 0, dy = 0, d, mult, steps, bf = (int32_t)(c->beat_q8 & 255u), onbeat = bf < 44 || bf > 212;
    s->ms = c->ms; s->mode = c->mode > MM_CRYSTAL ? 0 : c->mode; mult = 1 + s->mode;
    for (k = 0; k < MM_NKEY; k++) if (c->kdown >> k & 1u) key = k;
    s->pt += c->dt;
    if (s->clack > 0) s->clack -= c->dt;
    if (s->squash > 0) s->squash -= c->dt;
    if (s->miss_t > 0) s->miss_t -= c->dt;
    if (s->pop_t > 0) s->pop_t -= c->dt;
    for (k = 0; k < SB_NSP; k++)
        if (s->sp[k].t > 0) {
            s->sp[k].t = (int16_t)(s->sp[k].t - c->dt);
            s->sp[k].x = (int16_t)(s->sp[k].x + s->sp[k].vx * c->dt / 16); s->sp[k].y = (int16_t)(s->sp[k].y + s->sp[k].vy * c->dt / 16);
        }
    for (k = 1; k < s->nb; k++) {
        sb_body_t *b = &s->b[k];
        if (b->kind == SBK_BELL) {               /* the bells bob in time (CRYSTAL: and drift) */
            if (b->t > 0) b->t = (int16_t)(b->t - c->dt);
            b->y = SB_Q(b->hy) + a->sin((int32_t)(c->beat_q8 * 128u) + k * 9000) * SB_BOB[s->mode] / 64;
            b->x = SB_Q(b->hx) + (s->mode == MM_CRYSTAL ? a->sin((int32_t)(c->beat_q8 * 32u) + k * 21000) * 10 / 64 : 0);
        } else if (b->kind == SBK_FREE) {        /* the woken swim up and away, a stroke a beat */
            b->t = (int16_t)(b->t + c->dt);
            b->y -= c->dt * (30 + a->beat(64) / 4) * 256 / 1000;
            if (b->y < SB_Q(SB_TOP - 12) || b->t > 6000) b->kind = SBK_NONE;
        }
    }
    switch (s->ph) {
    case SBP_AIM:
#ifdef AC_TEST_SBPLAY
        if (AC_TEST_SBPLAY == 3) {               /* (the film: it finds its sling, drags Rock there click by click, lets go on the beat) */
            if (!s->aim && s->pt > 500) {
                int32_t ox = s->px, oy = s->py;
                n = sb_solve(s, c, a, 1); s->tx = s->px; s->ty = s->py; s->px = ox; s->py = oy; s->aim = 1;
                SB_LOG("%6u ms  sling bells: tried: %s (pull %d,%d)\n", (unsigned)c->ms, n ? "a sling that wakes" : "none wakes anybody", (int)s->tx / 4, (int)s->ty / 4);
            } else if (s->aim == 1 && s->pt / 45 != (s->pt - c->dt) / 45) {
                if (s->pt > 4500 || (sb_abs(s->tx - s->px) <= 3 && sb_abs(s->ty - s->py) <= 3)) { s->px = s->tx; s->py = s->ty; s->aim = 2; }
                else if (sb_abs(s->tx - s->px) > 3) h = s->tx > s->px ? 1 : -1;
                else v = s->ty > s->py ? -1 : 1;
            } else if (s->aim == 2 && bf < 24) { key = 12; s->aim = 0; }
        } else if (s->pt > 600 && s->pt - c->dt <= 600) {
            if (AC_TEST_SBPLAY == 2) { s->px = -8; s->py = -30; key = 12; }
            else { n = sb_solve(s, c, a, 0); SB_LOG("%6u ms  sling bells: tried: %s (pull %d,%d)\n", (unsigned)c->ms, n ? "a sling that wakes" : "none wakes anybody", (int)s->px / 4, (int)s->py / 4); key = 12; }
        }
#endif
        if (h || v) {                            /* the knobs drag him: never further than the tentacles stretch */
            s->px += SB_CLICK * h; s->py -= SB_CLICK * v;
            d = sb_sqrt(s->px * s->px + s->py * s->py);
            if (d > SB_PULL) { s->px = s->px * SB_PULL / d; s->py = s->py * SB_PULL / d; d = SB_PULL; }
            n = d * 13 / SB_PULL;
            if (n != s->tens) { s->tens = n; a->sfx(a->key_note(2 * n), 0, 130, MM_TRI, 1300, 2, 70); }   /* the tentacles' note */
            SB_LOG("%6u ms  sling bells: pulled to %d,%d\n", (unsigned)c->ms, (int)s->px, (int)s->py);
        }
        sb_pull(s, c, a, &dx, &dy);
        r->x = SB_Q(SB_AX) + dx; r->y = SB_Q(SB_AY) + dy; r->awake = 0;
        if (key >= 0) {
            if (s->px * s->px + s->py * s->py < 24 * 24) a->key_voice(key, a->key_note(key));   /* (nothing pulled: only its note) */
            else {
                sb_launch(s, a, dx, dy, key, c->zone[key], onbeat);
                if (onbeat) a->say(sb_word(c, SBW_BEAT));
                if (!(c->keep[0] & 1u)) { c->keep[0] |= 1u; a->keep_changed(); }
            }
        }
        break;
    case SBP_FLY:
        if (key >= 0 && s->pt > 60) {
            if (s->hops > 0) {                   /* a hop: a stroke of his own, straight up */
                s->hops--; r->vy = (r->vy > 0 ? 0 : r->vy / 2) - SB_V(190); s->rest = 0;
                a->sfx(a->key_note(key) + 12, 0, 200, MM_SINE, 2200, 2, 110);
                sb_puff(s, r->x >> 8, (r->y >> 8) + 6, MMC_TEXT, 3);
                if (!(c->keep[0] & 2u)) { c->keep[0] |= 2u; a->keep_changed(); }
                SB_LOG("%6u ms  sling bells: a hop at %d,%d (%d left)\n", (unsigned)c->ms, (int)(r->x >> 8), (int)(r->y >> 8), (int)s->hops);
            } else a->key_voice(key, a->key_note(key));
        }
        if (h && s->roll > 0) {                  /* the knobs spin him: it rolls him on where he lies */
            n = sb_abs(h) > s->roll ? s->roll : sb_abs(h);
            s->roll -= n; s->spin = sb_clamp(s->spin + (h < 0 ? -n : n) * SB_V(22), -SB_V(260), SB_V(260)); s->rest = 0;
            a->ui(60 + (s->roll & 7));
            if (!(c->keep[0] & 2u)) { c->keep[0] |= 2u; a->keep_changed(); }
            SB_LOG("%6u ms  sling bells: spun %d (%d left)\n", (unsigned)c->ms, (int)(h < 0 ? -n : n), (int)s->roll);
        }
        if (r->sp && !s->spin && sb_abs(r->vx) + sb_abs(r->vy) < SB_V(14)) s->rest += c->dt; else s->rest = 0;
        if (s->rest > 550 || s->pt > 10000) sb_land(s, c, a);
        break;
    case SBP_BACK:
        if (s->pt >= 450) { s->ph = SBP_AIM; s->pt = 0; s->tens = -1; }
        break;
    case SBP_CLEAR:
        if (s->pt >= 1700) {
            r->awake = 0; s->spin = 0; sb_let_voice(s, a);
            if (s->reef + 1 >= s->nreef) {       /* the last reef: every bell rings */
                s->ph = SBP_WIN; s->pt = 0; s->gain += 30 * mult * c->lives;
                a->say(sb_word(c, SBW_WIN)); a->chime(1);
                for (k = 0; k < 8; k++) a->sfx(a->key_note(k * 3 + 2), (uint32_t)k * 110u, 500, MM_SINE, 2000, 3, 150);
                SB_LOG("%6u ms  sling bells: every reef awake, %d hearts left\n", (unsigned)c->ms, (int)c->lives);
            } else {
                s->bx = r->x >> 8; s->by = r->y >> 8;
                sb_build(s, s->reef + 1); s->ph = SBP_BACK; s->pt = 0;
                SB_LOG("%6u ms  sling bells: reef %d: %d sleepers, %d discs\n", (unsigned)c->ms, (int)s->reef + 1, (int)s->left, (int)s->nb - 1);
            }
        }
        break;
    default:
        if (s->pt >= 2600) { c->score += s->gain; s->gain = 0; a->over(); return; }
        break;
    }
    if (c->lives <= 0) return;
    s->acc += c->dt * 256; steps = s->acc / 1000; s->acc -= steps * 1000;
    if (steps > 14) steps = 14;                  /* (a long frame: the water runs slow rather than the stones jump) */
    for (k = 0; k < steps; k++) sb_step(s, a);
    if (r->awake) {
        s->ang += ((r->vx >> 8) * c->dt * (r->sp ? 3 : 1) + (s->spin >> 8) * c->dt) / 2;   /* (on the ground: as a wheel of his size turns) */
        if ((s->trail_t += c->dt) >= 30) {
            s->trail_t = 0;
            for (k = 7; k > 0; k--) { s->trail[k][0] = s->trail[k - 1][0]; s->trail[k][1] = s->trail[k - 1][1]; }
            s->trail[0][0] = (int16_t)(r->x >> 8); s->trail[0][1] = (int16_t)(r->y >> 8);
        }
    }
    c->score += s->gain; s->gain = 0;
    if (!s->left && s->ph < SBP_CLEAR) {         /* the reef is awake: in one sling a heart comes back */
        n = s->slings <= 1 && s->par >= 2;
        c->score += (n ? 50 : s->slings <= s->par ? 20 : 0) * mult;
        if (n && c->lives < SB_HEARTS[s->mode]) c->lives++;
        a->say(sb_word(c, n ? SBW_ONE : SBW_CLEAR));
        for (k = 0; k < 4; k++) a->sfx(a->key_note(10 + k * 4), 150u + (uint32_t)k * 100u, 380, MM_SINE, 2200, 3, 140);
        a->nudge(MMN_OPEN, 200);
        s->ph = SBP_CLEAR; s->pt = 0;
        SB_LOG("%6u ms  sling bells: reef %d awake in %d sling%s (%d sleepers), %d points, %d hearts\n", (unsigned)c->ms, (int)s->reef + 1, (int)s->slings,
               s->slings == 1 ? "" : "s", (int)s->par, (int)c->score, (int)c->lives);
    }
    /* the keys' lights: any key lets go (they glow); the colours that still sleep are lit */
    if (s->ph == SBP_AIM || (s->ph == SBP_FLY && s->hops > 0)) {
        c->led_glow |= (1u << MM_NKEY) - 1u;
        if (s->ph == SBP_AIM)
            for (k = 1; k < s->nb; k++)
                if (s->b[k].kind == SBK_SLEEP) for (n = 0; n < MM_NKEY; n++) if (c->zone[n] == s->b[k].zone) c->led_keys |= 1u << n;
    }
}

/* ---------------------------------------------------------------- the picture */
/* a jellyfish: its bell (the top of an ellipse rx by ry at x, y), its rim, n tentacles of length len swaying */
static void sb_jelly(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int32_t y, int32_t rx, int32_t ry, mm_col_t col, int32_t al, int32_t n, int32_t len, uint32_t salt)
{
    int32_t k, j, xy[8];
    a->alpha(al * 150 / 256);
    for (k = 0; k < n; k++) {
        int32_t tx = x - rx + 2 + (2 * rx - 4) * k / (n > 1 ? n - 1 : 1);
        for (j = 0; j < 4; j++) { xy[2 * j] = tx + (j ? a->sin((int32_t)(c->ms * 40u + salt + (uint32_t)(k * 9000 + j * 14000))) * 2 / 16384 : 0); xy[2 * j + 1] = y + 1 + len * j / 3; }
        a->polyline(xy, 4, 0, col);
    }
    a->alpha(al * 200 / 256);
    a->ell(x, y, rx, ry, col, 1);
    a->alpha(al * 90 / 256);
    a->ell(x - rx / 4, y - ry / 3, rx / 2, ry / 2, c->col[MMC_TEXT], 1);
    a->alpha(al);
    a->hline(x - rx, x + rx + 1, y, col);
    for (k = 0; k < 4 && rx > 7; k++) a->rect(x - rx + 1 + (2 * rx - 3) * k / 3, y + 1, 2, 1, col);
}
#if AC_WINTER
/* (the winter skin, docs/WINTER.md: a sea under the ice. Drawn only when WN_ON(a); every disc, shelf and line of the game
 * where, as large and in the colour it is) Santa's hat: its brim's middle at (x, y), w its half width, its tip to the right */
static void sb_wn_hat(const mm_api_t *a, int32_t x, int32_t y, int32_t w)
{
    int32_t xy[6], h = w * 3 / 2;
    xy[0] = x - w + 1; xy[1] = y; xy[2] = x + w - 1; xy[3] = y; xy[4] = x + w; xy[5] = y - h;
    a->poly(xy, 3, WNC_RED);
    a->rect(x - w, y - 1, 2 * w + 1, w > 5 ? 3 : 2, WNC_SNOW);
    a->disc(x + w, y - h, w > 5 ? 2 : 1, WNC_SNOW);
}
/* the sea's own winter, behind all that is played: flakes sinking slowly, lights on the weed, snow lying on the floor,
 * the roof a sheet of ice; in the wide picture's sides a tree and a snowman on the sea floor */
static void sb_wn_sea(const mm_ctx_t *c, const mm_api_t *a)
{
    static const uint8_t WX[4] = {84, 118, 176, 234}, WH[4] = {40, 26, 48, 36};
    int32_t x0 = MM_VX0(c), x1 = MM_VX1(c), k, j;
    a->alpha(110);
    wm_snow(a, c->ms, 180u, 20, 0, 240, SB_TOP + 4, SB_GY - 2, 7, 1, WNC_ICE);
    if (c->mx) {
        wm_snow(a, c->ms, 580u, c->mx / 8 + 1, x0, -3, SB_TOP + 4, SB_GY - 2, 7, 1, WNC_ICE);
        wm_snow(a, c->ms, 980u, c->mx / 8 + 1, 243, x1, SB_TOP + 4, SB_GY - 2, 7, 1, WNC_ICE);
    }
    for (k = 0; k < 4; k++)                      /* (small and dim: nothing here is to be hit) */
        for (j = 8; j < WH[k]; j += 9) {
            a->alpha((c->ms / 500u + (uint32_t)(k * 3 + j)) % 5u ? 150 : 60);
            a->rect(WX[k] + a->sin((int32_t)(c->ms * 12u) + k * 14000 + j * 900) * (2 + j / 14) / 16384, SB_GY - j, 2, 2, wm_fairy(k + j));
        }
    a->alpha(256);
    a->hline(x0, x1, SB_TOP, WNC_ICE); a->hline(x0, x1, SB_TOP - 1, WNC_SNOW);
    wm_icicles(a, 0, 240, SB_TOP + 1, 18u, 4, WNC_ICE);
    wm_drift(a, 0, 240, SB_GY - 1, 2, 18u, WNC_SNOW);
    if (!c->mx) return;
    wm_icicles(a, x0, 0, SB_TOP + 1, 19u, 6, WNC_ICE); wm_icicles(a, 240, x1, SB_TOP + 1, 20u, 6, WNC_ICE);
    wm_drift(a, x0, 0, SB_GY - 1, 2, 19u, WNC_SNOW); wm_drift(a, 240, x1, SB_GY - 1, 2, 20u, WNC_SNOW);
    if (c->mx < 34) return;
    wm_tree(a, x0 / 2, SB_GY, c->mx < 80 ? c->mx * 3 / 4 : 60, c->ms, 18u, WN_FILL(a));
    wm_snowman(a, 240 + c->mx / 2, SB_GY, c->mx < 70 ? c->mx * 4 : 280, -1, WN_FILL(a));
}
#endif
/* the arc of the throw as it would go with nothing in the way but the rock: n dots, 1/16 s apart */
static void sb_arc(const sb_t *s, const mm_ctx_t *c, const mm_api_t *a, int32_t dx, int32_t dy, int32_t n, int32_t al)
{
    int32_t x = SB_Q(SB_AX) + dx, y = SB_Q(SB_AY) + dy, vx = -dx * 85 / 9, vy = -dy * 85 / 9, k, j, q;
    for (k = 0; k < n; k++) {
        for (j = 0; j < 16; j++) {
            vx -= vx >> 10; vy -= vy >> 10; vy += SB_G; x += vx >> 8; y += vy >> 8;
            if (y > SB_Q(SB_GY - SB_RR) || y < SB_Q(SB_TOP + SB_RR) || x > SB_Q(240 - SB_RR) || x < SB_Q(SB_RR)) return;
            for (q = 0; q < s->nr; q++)
                if (x > SB_Q(s->rc[q].x0 - SB_RR) && x < SB_Q(s->rc[q].x1 + SB_RR) && y > SB_Q(s->rc[q].y0 - SB_RR) && y < SB_Q(s->rc[q].y1 + SB_RR)) return;
        }
        a->alpha(al - al * k / (2 * n + 4));
        if (k % 3 == 2) a->rect((x >> 8) - 1, (y >> 8) - 1, 3, 3, c->col[MMC_TEXT]); else a->rect((x >> 8) - 1, (y >> 8) - 1, 2, 2, c->col[MMC_TEXT]);
    }
}
/* ---------------------------------------------------------------- its cabinet in the cave (MMF_CAB) */
/* A big jellyfish is the cabinet: it stands on its tentacles in a little tide pool on the ledge, its glass bell
 * breathing at the song's tempo, its eyes on the pebble. Two of its tentacles hold a pebble in a sling: every four
 * seconds they pull it back and let it fly, it arcs up and rings one of the two little bells floating beside it, left
 * and right by turns (the little bell lights in one of the keyboard's colours and a ring of light goes out), and drops
 * into the pool with a splash. Bubbles rise. Dark (no power yet): its outline, the pool empty, nothing moves.
 * Only c->ms, c->bpm_q8 and c->col are read (mm.h: nothing that sounds or keeps). Inside x - 22 .. x + 22, y - 62 .. y */
#define SBC_T 4000u                              /* one sling of the cabinet's, ms */
static void sb_cab_bell(const mm_api_t *a, int32_t x, int32_t y, mm_col_t col, mm_col_t eye, int32_t al)
{
    a->alpha(al * 200 / 256); a->ell(x, y, 5, 4, col, 1);
    a->alpha(al); a->hline(x - 5, x + 6, y, col); a->px(x - 2, y - 2, eye); a->px(x + 1, y - 2, eye);
    a->alpha(al * 150 / 256); a->px(x - 3, y + 2, col); a->px(x, y + 3, col); a->px(x + 3, y + 2, col);
}
static void sb_cabinet(const mm_cab_t *k, const mm_ctx_t *c, const mm_api_t *a)
{
    int32_t x = k->x, y = k->y, lit = k->lit, on = k->on, i, j, xy[8], br = 0, t = 0, side = 1, px = 0, py = 0, look = 0;
    int32_t ph = 0, ht = 0;                      /* the sling's part: 0 none (dark), 1 pulled back, 2 in flight, 3 falling, 4 a new pebble */
    uint32_t tm = c->ms, n = 0;
    mm_col_t jc = on ? c->col[MMC_CAP3] : c->col[MMC_RIM], panel = c->col[MMC_PANEL], text = c->col[MMC_TEXT], dim = c->col[MMC_RIM];
    int32_t bx = x, by = y - 37, rx, ry, hx = 0, hy = 0, sx = x, sy = y - 15;
    if (on) {
        uint32_t bq = c->bpm_q8 ? c->bpm_q8 : 120u * 256u;
        br = a->sin((int32_t)(((tm % 60000u) * bq / 60000u) & 511u) * 128) >> 13;   /* -2..2: a breath every two beats */
        t = (int32_t)(tm % SBC_T); n = tm / SBC_T; side = (n & 1u) ? -1 : 1;
        hx = x + side * 17; hy = y - 56 + ((a->sin((int32_t)tm * 25 + side * 20000) * 2) >> 14);
        sx = x - side * 2;
        if (t < 1700) { ph = 1; px = sx - side * t * 9 / 1700; py = sy + t * 5 / 1700; look = -side; }   /* pulled back, slowly */
        else if (t < 2300) {                     /* in flight: up and over to the little bell */
            int32_t u = (t - 1700) * 256 / 600, x0 = sx - side * 9, y0 = sy + 5;
            ph = 2; px = x0 + (hx - x0) * u / 256; py = y0 + (hy + 5 - y0) * u / 256 - 16 * 4 * u * (256 - u) / 65536; look = side;
        } else if (t < 3000) {                   /* rung: it falls back into the pool */
            int32_t u = (t - 2300) * 256 / 700;
            ph = 3; ht = t - 2300; px = hx - side * u * 7 / 256; py = hy + 5 + (y - 6 - hy - 5) * u * u / 65536; look = side;
        } else { ph = 4; ht = t - 3000; }        /* a new pebble rises out of the pool into the sling */
    }
    rx = 17 + br / 2; ry = 14 - br / 2; by += br > 0 ? 0 : -br / 2;
    if (on) { a->alpha(lit * (40 + (br + 2) * 6) / 256); a->disc(x, y - 36, 22, jc); }   /* its glow */
    /* the pool: a shallow stone bowl, water in it */
    a->alpha(lit);
    a->rect(x - 21, y - 6, 43, 6, panel); a->box(x - 21, y - 6, 43, 6, jc);
    if (on) {
        a->alpha(lit * 120 / 256); a->rect(x - 19, y - 4, 39, 3, jc);
        a->alpha(lit);
        for (i = 0; i < 6; i++) a->px(x - 18 + i * 7 + ((a->sin((int32_t)tm * 30 + i * 11000) * 2) >> 14), y - 4, text);
        if ((ph == 3 && ht > 600) || (ph == 4 && ht < 300)) {   /* (the splash) */
            int32_t q = ph == 3 ? ht - 600 : ht + 100;
            a->alpha(lit * (400 - q) / 400); a->circ(hx - side * 7, y - 5, 2 + q / 80, text);
        }
    }
    /* the tentacles: six from the rim down into the pool, swaying (the outer two curl out as feet; the middle two
       are the sling, drawn over the bell) */
    for (i = 0; i < 6; i++) {
        int32_t tx = bx - rx + 3 + (2 * rx - 6) * i / 5, foot = i == 0 ? -4 : i == 5 ? 4 : 0;
        if (on && (i == 2 || i == 3)) continue;
        for (j = 0; j < 4; j++) {
            int32_t sw = on ? (a->sin((int32_t)tm * 40 + i * 9000 + j * 14000) * (1 + j)) >> 14 : 0;
            xy[2 * j] = tx + sw + foot * j / 3; xy[2 * j + 1] = by + 1 + (y - 5 - by - 1) * j / 3;
        }
        a->alpha(lit * 170 / 256); a->polyline(xy, 4, 0, jc);
    }
    /* the two little bells, bobbing; the one rung lights in a key's colour and sends out a ring */
    for (i = -1; i <= 1; i += 2) {
        int32_t lx = x + i * 17, ly = y - 56 + (on ? (a->sin((int32_t)tm * 25 + i * 20000) * 2) >> 14 : 0);
        mm_col_t bc = jc;
        if (ph == 3 && i == side) {
            bc = c->col[MMC_ZONE0 + (n * 3u + (uint32_t)(i + 1)) % 4u];
            a->alpha(lit * (700 - ht) / 700); a->circ(lx, ly, 6 + ht / 230, bc);
        }
        sb_cab_bell(a, lx, ly, bc, on ? text : dim, lit);
    }
    /* the bell: glass over the panel, a rim of light, a shine, its eyes on the pebble */
    a->alpha(lit * 230 / 256); a->ell(bx, by, rx, ry, jc, 1);
    a->alpha(lit * (on ? 200 : 256) / 256); a->ell(bx, by, rx - 2, ry - 2, panel, 1);
    a->alpha(lit * 70 / 256); a->ell(bx, by, rx - 4, ry - 4, jc, 1);
    a->alpha(lit * 110 / 256); a->ell(bx - rx / 3, by - ry / 2, rx / 4, ry / 4, text, 1);
    a->alpha(lit); a->hline(bx - rx, bx + rx + 1, by, jc);
    for (i = 0; i < 5; i++) a->rect(bx - rx + 2 + (2 * rx - 5) * i / 4, by + 1, 2, 1, jc);   /* (its frill) */
    for (i = -1; i <= 1; i += 2) {
        int32_t ex = bx + i * 5, ey = by - 6;
        if (on && (tm % 4700u) > 140u) {         /* open, looking where the pebble is (a blink now and then) */
            a->rect(ex - 1, ey - 1, 3, 3, text);
            a->px(ex + look, ey + (ph == 2 || ph == 3 ? -1 : 0), panel);
        } else a->hline(ex - 1, ex + 2, ey, on ? text : dim);
    }
#if AC_WINTER
    if (WN_ON(a)) {                              /* (Santa's hat on the bell, snow on the pool's rim) */
        a->alpha(lit); sb_wn_hat(a, bx, by - ry + 2, 6);
        wm_drift(a, x - 21, x - 8, y - 7, 1, 3u, WNC_SNOW); wm_drift(a, x + 9, x + 22, y - 7, 1, 4u, WNC_SNOW);
    }
#endif
    if (!on) { a->alpha(256); return; }
    /* the sling's two tentacles and the pebble, in front of the glass */
    for (i = 0; i < 2; i++) {
        int32_t tx = bx - 3 + i * 6;
        a->alpha(lit * 190 / 256);
        if (ph == 1) a->line2(tx, by + 1, px - 2 + i * 4, py - 1, jc);
        else if (ph == 4) a->line2(tx, by + 1, sx - 2 + i * 4, y - 7 - (y - 6 - sy) * ht / 1000, jc);
        else {                                   /* let go: they swing loose */
            for (j = 0; j < 4; j++) { xy[2 * j] = tx + ((a->sin((int32_t)tm * 90 + i * 16000 + j * 12000) * (1 + j)) >> 14); xy[2 * j + 1] = by + 1 + 7 * j; }
            a->polyline(xy, 4, 0, jc);
        }
    }
    if (ph == 4) { px = sx; py = y - 6 - (y - 6 - sy) * ht / 1000; }
    if (ph == 2)                                 /* (its trail in flight) */
        for (j = 1; j <= 3; j++) {
            int32_t u = (t - 1700 - j * 45) * 256 / 600, x0 = sx - side * 9, y0 = sy + 5;
            if (u < 0) break;
            a->alpha(lit * (4 - j) * 50 / 256);
            a->rect(x0 + (hx - x0) * u / 256 - 1, y0 + (hy + 5 - y0) * u / 256 - 16 * 4 * u * (256 - u) / 65536 - 1, 2, 2, text);
        }
    if (ph != 3 || ht < 650) { a->alpha(lit); a->disc(px, py, 3, dim); a->circ(px, py, 3, text); a->px(px - 1, py - 1, text); }
    a->alpha(256);
}
#undef SBC_T

static void sb_draw_game(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sb_t *s = (SB_TESTMODE(c), st);
    const sb_body_t *r = &s->b[0];
    int32_t play = c->state == MM_PLAY, x0 = MM_VX0(c), x1 = MM_VX1(c), i, k, dx, dy, xy[10];
    uint32_t pos = a->tune_pos();
    int32_t live = (int32_t)MMT_LIVE(pos), beat = a->beat(48), kick = live ? a->tune_env(MMT_KICK, 40) : beat / 2,
            hat = live ? a->tune_env(MMT_HAT, 20) : 0, m = c->mode > MM_CRYSTAL ? 0 : c->mode;
    int32_t held = play ? s->ph == SBP_AIM || s->ph == SBP_BACK : c->state == MM_TITLE, rx, ry, by, bx, sq;
    mm_col_t jc = c->col[MMC_CAP3];
#if AC_WINTER
    int wn = WN_ON(a);
#endif
    if (!s->nb) { s->mode = (uint8_t)m; sb_build(s, 0); s->nreef = SB_NREEF[m]; }   /* (under the start card: the first reef, for show) */
    if (!play && c->state == MM_TITLE) {         /* ... and the jellyfish swinging Rock, the arc with him */
        s->px = -92 + a->sin((int32_t)(c->ms * 14u)) * 30 / 16384; s->py = 56 + a->sin((int32_t)(c->ms * 9u)) * 40 / 16384; s->ph = SBP_AIM;
    }
    /* the water, shafts of light through it, weed at the back, things adrift */
    a->alpha(256);
    a->rect(x0, 0, x1 - x0, 240, c->col[MMC_BG]);
    for (k = 0; k < 3; k++) {
        int32_t sx = 70 + k * 62 + a->sin((int32_t)(c->ms * 5u) + k * 20000) * 6 / 16384;
        xy[0] = sx; xy[1] = SB_TOP; xy[2] = sx + 16 + 4 * k; xy[3] = SB_TOP; xy[4] = sx - 26 + 4 * k; xy[5] = SB_GY; xy[6] = sx - 54; xy[7] = SB_GY;
        a->alpha(12 + (live && (int32_t)MMT_CHORD(pos) % 3 == k ? 8 + a->tune_env(MMT_PAD, 192) / 24 : 0));
        a->poly(xy, 4, c->col[MMC_TEXT]);
    }
    for (k = 0; k < 6; k++) {
        static const uint8_t WX[6] = {84, 104, 118, 176, 210, 234}, WH[6] = {44, 60, 30, 52, 70, 40};
        int32_t j;
        a->alpha(256);
        for (j = 0; j < WH[k]; j += 6) {
            int32_t xa = WX[k] + a->sin((int32_t)(c->ms * 12u) + k * 7000 + j * 900) * (2 + j / 14) / 16384,
                    xb = WX[k] + a->sin((int32_t)(c->ms * 12u) + k * 7000 + (j + 6) * 900) * (2 + (j + 6) / 14) / 16384;
            a->line2(xa, SB_GY - j, xb, SB_GY - j - 6, c->col[MMC_PANEL]);
        }
    }
    for (i = 0; i < 24 + (c->mx ? 36 : 0); i++) {   /* (the sides' own are placed over the widest side, so they stand still) */
        uint32_t hh = a->hash((uint32_t)i * 97u + 11u);
        int32_t px = i < 24 ? (int32_t)((hh + c->ms / 90u) % 240u) : ((i & 1) ? 240 + (int32_t)(hh % 160u) : -1 - (int32_t)(hh % 160u));
        a->alpha(36 + (a->sin((int32_t)(c->ms * 9u + hh)) + 16384) * 50 / 32768 + (i & 1 ? hat * 120 / 256 : beat / 8));
        a->rect(px, SB_TOP + 6 + (int32_t)((hh >> 8) % 170u), 1, 1, c->col[MMC_CAP0 + i % 5]);
    }
    /* the roof and the floor, on to the edges; the floor's rim thumps with the kick */
    a->alpha(256);
    a->rect(x0, 0, x1 - x0, SB_TOP, c->col[MMC_PANEL]); a->hline(x0, x1, SB_TOP, c->col[MMC_RIM]);
    for (i = 0; i < 15; i++) a->rect(6 + i * 16, SB_TOP + 1, 6 - (i & 1) * 2, 1 + (i % 3), c->col[MMC_PANEL]);
    a->rect(x0, SB_GY, x1 - x0, 240 - SB_GY, c->col[MMC_PANEL]); a->hline(x0, x1, SB_GY, c->col[MMC_RIM]);
    if (kick > 0) { a->alpha(kick * 180 / 256); a->rect(x0, SB_GY - 2, x1 - x0, 2, c->col[MMC_RIM]); a->alpha(256); }
#if AC_WINTER
    if (wn) sb_wn_sea(c, a);
#endif
    for (k = 0; k < s->nr; k++) {
        const sb_rect_t *rc = &s->rc[k];
        a->rect(rc->x0, rc->y0, rc->x1 - rc->x0, rc->y1 - rc->y0, c->col[MMC_PANEL]);
        a->box(rc->x0, rc->y0, rc->x1 - rc->x0, rc->y1 - rc->y0, c->col[MMC_RIM]);
        a->hline(rc->x0 + 1, rc->x1 - 1, rc->y0 + 1, c->col[MMC_MUTE]);
#if AC_WINTER
        if (wn) {                                /* (snow lying on it, inside its own edge; icicles under a shelf, not a post) */
            a->rect(rc->x0, rc->y0, rc->x1 - rc->x0, 2, WNC_SNOW);
            if (rc->y1 < SB_GY - 6) wm_icicles(a, rc->x0 + 1, rc->x1 - 1, rc->y1, (uint32_t)k * 5u, 4, WNC_ICE);
        }
#endif
    }
    /* the bells, the stones, the sleepers and the woken */
    for (i = 1; i < s->nb; i++) {
        const sb_body_t *b = &s->b[i];
        int32_t x = b->x >> 8, y = b->y >> 8;
        if (b->kind == SBK_BELL) {
            int32_t ring = b->t > 0 ? b->t : 0, pr = b->r + ring / 80 + beat / 100;
            sb_jelly(c, a, x, y + 3, pr, pr - 1 + beat / 120, c->col[MMC_CAP0 + b->zone % 5], 256, 5, 12 + b->r / 2, (uint32_t)i * 5000u);
            if (ring) { a->alpha(ring * 256 / 400); a->circ(x, y, b->r + 4 + (400 - ring) / 40, c->col[MMC_TEXT]); }
            a->alpha(256);
            a->rect(x - 4, y - 2, 2, 2, c->col[MMC_BG]); a->rect(x + 3, y - 2, 2, 2, c->col[MMC_BG]);   /* its eyes */
#if AC_WINTER
            if (wn) {                            /* (a string of lights for its frill, holly on top) */
                for (k = 0; k < 5; k++) a->rect(x - pr + 1 + (2 * pr - 3) * k / 4, y + 4, 2, 2, (c->ms / 400u + (uint32_t)k) % 5u ? wm_fairy(k + i) : WNC_WIRE);
                wm_holly(a, x, y + 5 - pr);
            }
#endif
        } else if (b->kind == SBK_STONE) {
            a->alpha(256);
            a->disc(x, y, b->r, c->col[MMC_MUTE]); a->circ(x, y, b->r, c->col[MMC_RIM]);
            a->alpha(110); a->arc(x, y, b->r - 3, b->r - 3, 36000, 52000, c->col[MMC_TEXT], 0);
#if AC_WINTER
            if (wn) { a->alpha(256); a->ell(x, y - b->r + 2, b->r - 3, 2, WNC_SNOW, 1); a->hline(x - b->r + 4, x + b->r - 3, y - b->r + 5, WNC_SHADE); }   /* (snow on its top) */
#endif
        } else if (b->kind == SBK_SLEEP) {
            sb_jelly(c, a, x, y + 3, b->r, b->r + 1, c->col[MMC_ZONE0 + b->zone], 170 + beat / 8, 3, 4, (uint32_t)i * 3000u);
            a->alpha(256);
            a->hline(x - 4, x - 1, y, c->col[MMC_BG]); a->hline(x + 2, x + 5, y, c->col[MMC_BG]);   /* its eyes, shut */
#if AC_WINTER
            if (wn) sb_wn_hat(a, x, y + 3 - b->r, 3);   /* (a nightcap: Santa's) */
#endif
            a->alpha(90 + (int32_t)((c->ms / 4u + (uint32_t)i * 300u) % 1024u) / 8);
            a->text(x + 5, y - 13 - (int32_t)((c->ms / 60u + (uint32_t)i * 5u) % 8u), "Z", c->col[MMC_TEXT], 1);
        } else if (b->kind == SBK_FREE) {
            int32_t wx = x + a->sin((int32_t)(b->t * 60)) * 4 / 16384;
            sb_jelly(c, a, wx, y + 3, b->r + 1, b->r + 2 - beat / 90, c->col[MMC_ZONE0 + b->zone], 256, 3, 7, (uint32_t)i * 3000u);
            a->alpha(256);
            a->rect(wx - 3, y - 1, 2, 2, c->col[MMC_BG]); a->rect(wx + 2, y - 1, 2, 2, c->col[MMC_BG]);
#if AC_WINTER
            if (wn) sb_wn_hat(a, wx, y + 2 - b->r, 3);
#endif
        }
    }
    /* the big jellyfish and Rock in its tentacles; its bell squeezes as it lets go, and beats time */
    sb_pull(s, c, a, &dx, &dy);
    sq = play && s->squash > 0 ? s->squash : 0;
    bx = SB_AX; by = SB_AY - 40 + a->sin((int32_t)(c->ms * 20u)) * 2 / 16384;
    rx = 22 + sq / 40 + beat / 80; ry = 19 - sq / 50 + beat / 100;
    a->alpha(256);
    if (held) {                                  /* two tentacles down to Rock, taut */
        int32_t hx = SB_AX + (dx >> 8), hy = SB_AY + (dy >> 8);
        if (play && s->ph == SBP_BACK) { hx = SB_AX + (dx >> 8) * s->pt / 450; hy = SB_AY - 14 + ((dy >> 8) + 14) * s->pt / 450; }
        a->line2(bx - 12, by + 2, hx - 5, hy - 2, jc); a->line2(bx + 12, by + 2, hx + 5, hy - 2, jc);
        if (c->state == MM_PLAY || c->state == MM_TITLE) sb_arc(s, c, a, dx, dy, play && s->ph == SBP_AIM ? SB_DOTS[m] : play ? 0 : 12, 190 + beat * 66 / 256);
        if (!play || s->ph == SBP_AIM) { a->alpha(256); a->rock(hx, hy, 230, s->ang + (dx + dy) * 2, 256); }
        else if (s->pt > 200) { a->alpha((s->pt - 200) * 256 / 250); a->rock(hx, hy, 230, s->ang, 256); }
    } else {                                     /* loose, swinging after the stroke */
        for (k = -1; k <= 1; k += 2) {
            int32_t j;
            for (j = 0; j < 4; j++) { xy[2 * j] = bx + k * 12 + a->sin((int32_t)(c->ms * 70u) + j * 12000 + k * 8000) * (j * (2 + sq / 60)) / 16384; xy[2 * j + 1] = by + 2 + j * 10; }
            a->polyline(xy, 4, 0, jc);
        }
    }
    sb_jelly(c, a, bx, by, rx, ry, jc, 256, 6, 9, 777u);
    a->alpha(256);
#if AC_WINTER
    if (wn) sb_wn_hat(a, bx, by - ry + 3, 9);
#endif
    {   /* its eyes, on Rock */
        int32_t ex = sb_clamp(((r->x >> 8) - bx) / 24, -2, 2), ey = sb_clamp(((r->y >> 8) - by) / 30, -1, 2);
        a->disc(bx - 7, by - 7, 3, c->col[MMC_TEXT]); a->disc(bx + 7, by - 7, 3, c->col[MMC_TEXT]);
        a->rect(bx - 8 + ex, by - 8 + ey, 2, 2, c->col[MMC_BG]); a->rect(bx + 6 + ex, by - 8 + ey, 2, 2, c->col[MMC_BG]);
    }
    if (play && r->awake) {                      /* Rock under way, his colour behind him */
        for (k = 7; k >= 0; k--) { a->alpha(120 - k * 14); a->disc(s->trail[k][0], s->trail[k][1], 4 - k / 2, c->col[MMC_ZONE0 + (s->zone & 3)]); }
        a->alpha(256);
        a->rock(r->x >> 8, r->y >> 8, 230, s->ang, 256);
        if (s->onbeat) { a->alpha(100 + beat / 3); a->circ(r->x >> 8, r->y >> 8, SB_RR + 3, c->col[MMC_TEXT]); }
    } else if (c->state == MM_OVER) a->rock(r->x >> 8, r->y >> 8, 230, s->ang, 256);   /* (the card after the game: where he was) */
    else if (play && s->ph == SBP_BACK && s->pt < 250) {   /* where he lay: a bubble, gone */
        a->alpha(256 - s->pt); a->circ(s->bx, s->by, SB_RR + s->pt / 20, c->col[MMC_TEXT]);
    }
    for (k = 0; k < SB_NSP; k++)
        if (s->sp[k].t > 0) { a->alpha(s->sp[k].t * 256 / 600); a->rect(s->sp[k].x / 16, s->sp[k].y / 16, 2, 2, c->col[s->sp[k].col]); }
    if (play && s->pop_t > 0) {
        char bf[14];
        bf[0] = '+'; a->fw(MMW_NUM, (intptr_t)(bf + 1), s->pop_v);
        a->alpha(s->pop_t > 300 ? 256 : s->pop_t * 256 / 300);
        a->textc(sb_clamp(s->pop_x, 16, 224), s->pop_y - (900 - s->pop_t) / 40, bf, c->col[MMC_TEXT], 1);
    }
    a->alpha(256);
    if (play && s->miss_t > 0) a->veil(c->col[MMC_CAP0], (uint32_t)(s->miss_t * 10 / 260));
    if (!play) return;
    /* the reefs, a dot each; what is left for this sling; the words for a first time */
    for (k = 0; k < s->nreef; k++) {
        int32_t x = 120 - (s->nreef - 1) * 4 + k * 8;
        if (k < s->reef || s->ph == SBP_WIN) a->disc(x, 11, 2, c->col[MMC_TEXT]);
        else if (k == s->reef) { a->alpha(140 + beat * 116 / 256); a->disc(x, 11, 2, c->col[MMC_PAD]); a->alpha(256); }
        else a->rect(x, 11, 1, 1, c->col[MMC_MUTE]);
    }
    if (s->ph == SBP_FLY) {
        for (k = 0; k < s->hops; k++) a->text(8 + k * 8, 213, "\xE2\x86\x91", c->col[MMC_TEXT], 1);
        a->box(8, 226, 46, 5, c->col[MMC_MUTE]);
        a->rect(9, 227, 44 * s->roll / SB_ROLL[m], 3, c->col[MMC_ZONE0 + (s->zone & 3)]);
        if (!(c->keep[0] & 2u)) a->fit(148, 216, 170, sb_word(c, SBW_FLY), c->col[MMC_TEXT], a->ts(1, 2));
    } else if (s->ph == SBP_AIM && (!(c->keep[0] & 1u) || (m == MM_PEBBLE && s->reef == 0 && s->slings < 2)))
        a->fit(120, 216, 230, sb_word(c, s->px * s->px + s->py * s->py < 24 * 24 || (c->ms / 2400u & 1u) ? SBW_PULL : SBW_GO), c->col[MMC_TEXT], a->ts(1, 2));
    /* touch (the browser's): the picture dragged left and right is KNOB 1, its left edge dragged up and down SELECT, and
       the floor is a key of each colour */
    a->touch(28, SB_TOP, 212, SB_GY - SB_TOP, SB_TCH_ENC, (int32_t)SB_TCHE(MME_KNOB1, 5, 0));
    a->touch(0, SB_TOP, 28, SB_GY - SB_TOP, SB_TCH_ENC, (int32_t)SB_TCHE(MME_SELECT, 5, 1));
    a->touch(0, SB_GY, 240, 240 - SB_GY, SB_TCH_KEYS, (int32_t)SB_TCHKS(2, 0, 1));
}

/* what the firmware calls to draw: the game, its cards, or (MMF_CAB, c->state MM_CAB) its cabinet in the cave, where
   st is an mm_cab_t and not the machine's RAM */
static void sb_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    if (c->state == MM_CAB) { sb_cabinet((const mm_cab_t *)st, c, a); return; }
    sb_draw_game(st, c, a);
}

static const char *const SB_HELP[7] = {
    "A BIG JELLYFISH HOLDS ROCK IN ITS TENTACLES\nKNOB 1 TO 4: PULL HIM BACK AND FORTH\nSELECT OR PRESETS: UP AND DOWN\nANY KEY: LET GO. ON THE BEAT COUNTS DOUBLE\n"
    "WAKE THE SLEEPING JELLYFISH: TOUCH THEM OR KNOCK THE STONES FROM UNDER THEM\nBOUNCE OFF THE BIG BELLS\nA KEY OF A SLEEPER'S COLOUR COUNTS DOUBLE\n"
    "UNDER WAY, A KEY: HOP. KNOB 1 TO 4: ROLL ON\nA SLING THAT WAKES NOBODY COSTS A HEART\nALGO KNOB: ANOTHER SONG",
    "EINE GROSSE QUALLE H" U_AU "LT ROCK IN IHREN TENTAKELN\nKNOB 1 BIS 4: ZIEH IHN VOR UND ZUR" U_UU "CK\nSELECT ODER PRESETS: HOCH UND RUNTER\nIRGENDEINE TASTE: LOSLASSEN. IM TAKT Z" U_AU "HLT DOPPELT\n"
    "WECKE DIE SCHLAFENDEN QUALLEN: BER" U_UU "HRE SIE ODER STOSS DIE STEINE UNTER IHNEN WEG\nPRALLE VON DEN GROSSEN GLOCKEN AB\nEINE TASTE IN DER FARBE EINER SCHL" U_AU "FERIN Z" U_AU "HLT DOPPELT\n"
    "UNTERWEGS, EINE TASTE: H" U_UU "PFEN. KNOB 1 BIS 4: WEITERROLLEN\nEIN WURF, DER NIEMANDEN WECKT, KOSTET EIN HERZ\nALGO-KNOPF: EIN ANDERES LIED",
    "EN STOR GOPLE HOLDER ROCK I SINE TENTAKLER\nKNOB 1 TIL 4: TR" U_AE "K HAM FREM OG TILBAGE\nSELECT ELLER PRESETS: OP OG NED\nEN TANGENT: SLIP. I TAKT T" U_AE "LLER DOBBELT\n"
    "V" U_AE "K DE SOVENDE GOPLER: R" U_OS "R DEM ELLER SL" U_AR " STENENE V" U_AE "K UNDER DEM\nHOP AF P" U_AR " DE STORE KLOKKER\nEN TANGENT I EN SOVERS FARVE T" U_AE "LLER DOBBELT\n"
    "UNDERVEJS, EN TANGENT: HOP. KNOB 1 TIL 4: RUL VIDERE\nET KAST, DER IKKE V" U_AE "KKER NOGEN, KOSTER ET HJERTE\nALGO-KNAP: EN ANDEN SANG",
    "UNE GRANDE M" U_EA "DUSE TIENT ROCK DANS SES TENTACULES\nKNOB 1 " U_AG " 4 : TIRE-LE EN AVANT ET EN ARRI" U_EG "RE\nSELECT OU PRESETS : HAUT ET BAS\nUNE TOUCHE : L" U_AC "CHE. EN RYTHME, " U_CC "A COMPTE DOUBLE\n"
    "R" U_EA "VEILLE LES M" U_EA "DUSES ENDORMIES : TOUCHE-LES OU FAIS TOMBER LES PIERRES SOUS ELLES\nREBONDIS SUR LES GRANDES CLOCHES\nUNE TOUCHE DE LA COULEUR D'UNE DORMEUSE COMPTE DOUBLE\n"
    "EN ROUTE, UNE TOUCHE : SAUT. KNOB 1 " U_AG " 4 : ROULE ENCORE\nUN LANCER QUI NE R" U_EA "VEILLE PERSONNE CO" "\xC3\x9B" "TE UN C" "\xC5\x92" "UR\nBOUTON ALGO : UNE AUTRE CHANSON",
    "UNA GRAN MEDUSA SUJETA A ROCK CON SUS TENT" U_AA "CULOS\nKNOB 1 A 4: TIRA DE " "\xC3\x89" "L ADELANTE Y ATR" U_AA "S\nSELECT O PRESETS: ARRIBA Y ABAJO\nCUALQUIER TECLA: SUELTA. A COMP" U_AA "S CUENTA DOBLE\n"
    "DESPIERTA A LAS MEDUSAS DORMIDAS: T" U_OA "CALAS O TIRA LAS PIEDRAS DE DEBAJO\nREBOTA EN LAS GRANDES CAMPANAS\nUNA TECLA DEL COLOR DE UNA DORMILONA CUENTA DOBLE\n"
    "EN CAMINO, UNA TECLA: SALTO. KNOB 1 A 4: SIGUE RODANDO\nUN TIRO QUE NO DESPIERTA A NADIE CUESTA UN CORAZ" U_OA "N\nMANDO ALGO: OTRA CANCI" U_OA "N",
    "B" U_UU "Y" U_UU "K B" U_ID "R DEN" U_ID "ZANASI ROCK'I DOKUNA" U_CC "LARIYLA TUTAR\nKNOB 1-4: ONU " U_ID "LER" U_ID " GER" U_ID " " U_CC "EK\nSELECT YA DA PRESETS: YUKARI VE A" U_SC "A" U_GB "I\nHERHANG" U_ID " B" U_ID "R TU" U_SC ": BIRAK. R" U_ID "T" U_ID "MDE " U_ID "K" U_ID " KAT SAYILIR\n"
    "UYUYAN DEN" U_ID "ZANALARINI UYANDIR: ONLARA DOKUN YA DA ALTLARINDAK" U_ID " TA" U_SC "LARI DEV" U_ID "R\nB" U_UU "Y" U_UU "K " U_CC "ANLARDAN SEK\nUYUYANIN RENG" U_ID "NDEK" U_ID " TU" U_SC " " U_ID "K" U_ID " KAT SAYILIR\n"
    "YOLDAYKEN B" U_ID "R TU" U_SC ": ZIPLA. KNOB 1-4: YUVARLANMAYA DEVAM\nK" U_ID "MSEY" U_ID " UYANDIRMAYAN ATI" U_SC " B" U_ID "R KALP G" U_OU "T" U_UU "R" U_UU "R\nALGO D" U_UU U_GB "MES" U_ID ": BA" U_SC "KA " U_SC "ARKI",
    "EEN GROTE KWAL HOUDT ROCK IN ZIJN TENTAKELS\nKNOB 1 TOT 4: TREK HEM HEEN EN TERUG\nSELECT OF PRESETS: OMHOOG EN OMLAAG\nEEN TOETS: LAAT LOS. OP DE MAAT TELT DUBBEL\n"
    "MAAK DE SLAPENDE KWALLEN WAKKER: RAAK ZE AAN OF STOOT DE STENEN ONDER ZE WEG\nSTUITER OP DE GROTE KLOKKEN\nEEN TOETS IN DE KLEUR VAN EEN SLAPER TELT DUBBEL\n"
    "ONDERWEG, EEN TOETS: SPRING. KNOB 1 TOT 4: ROL DOOR\nEEN WORP DIE NIEMAND WEKT, KOST EEN HART\nALGO-KNOP: EEN ANDER LIEDJE",
};
static const uint8_t SB_SIGN[32] = {             /* a jellyfish */
    0x07, 0xE0, 0x1F, 0xF8, 0x3F, 0xFC, 0x7F, 0xFE, 0x73, 0xCE, 0xFF, 0xFF, 0xFF, 0xFF, 0x5B, 0xDA,
    0x49, 0x92, 0x49, 0x92, 0x25, 0xA4, 0x24, 0x24, 0x48, 0x12, 0x48, 0x12, 0x20, 0x04, 0x00, 0x00,
};
MM_MACHINE(slingbells) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(sb_t), 18, 101, 0, 0,   /* (101: the winter skin's file of version 1, docs/WINTER.md) */
#else
    MM_MAGIC, MM_API, sizeof(sb_t), 18, 1, 0, 0,   /* number 18; version 1 (2026-12-05): the first */
#endif
    3, 5, 80, MMF_SIDES | MMF_MODES | MMF_CAB,   /* the fourth of the five colours; five hearts (the game sets its mode's own);
                                                    a ticket for every 80 points; it draws its sides; three difficulties;
                                                    its own cabinet in the cave (MM_REV 4: a firmware from before, 0.31,
                                                    does not read the bit and stands it in the plain one) */
    "SLING BELLS", SB_HELP, SB_SIGN,
    sb_start, sb_tick, sb_draw,
};
