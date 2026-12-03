/* SPDX-License-Identifier: GPL-3.0-only */
/* LESSON TEST: not a machine anyone loads (it is in no catalogue). It is the smallest machine that uses what MM_API 3
 * added (firmware/src/arcave/mm.h; docs/MACHINES.md "MM_API 3"), there for the tests (MM3=1, tests/mm3_test.sh) and as
 * a worked example of a machine whose HOME is a lesson of its own, as CRYSTAL ROAD's, JUICE WORKS' and NIGHT BLOOM's are:
 *   the game     a disc in the middle; a key of the bottom row is a point, its note sounds (a->snd, a noise under
 *                it: a wave only MM_API 3 lets through); OCT- ends the game
 *   the lesson   two steps. 1: a thumb presses the first white key (a->press), the disc flashes; YOUR TURN: press
 *                any white key, twice. 2 (only shown): a pinch turns KNOB 1, the drawn knob glowing
 *   the rest     a->circ, a->hline, a->textc, a->clip, a->fw(MMW_THEME), a->chime as the step's own sound */
#include "../src/arcave/mm.h"

typedef struct { int32_t flash; } lt_t;          /* the game's RAM */
typedef struct { int32_t flash, turns; } ll_t;   /* the lesson's own RAM (after the game's) */

static void lt_start(void *st, mm_ctx_t *c, const mm_api_t *a) { (void)st; (void)c; (void)a; }
static void lt_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    lt_t *s = st;
    int32_t k;
    for (k = 0; k < MM_NKEY; k++)
        if (c->kdown >> k & 1u) {
            a->snd(a->key_note(k) + 12, 0, 300, MM_TRI, 2600, 4, 60);
            a->snd(96, 0, 80, 4, 400, 1, 0);     /* (4: the firmware's noise) */
            c->score++; s->flash = 300;
        }
    if (s->flash > 0) s->flash -= c->dt;
    if (c->bdown >> MMB_OCT_DN & 1u) a->over();
}
static void lt_disc(int32_t cx, int32_t cy, int32_t r, int32_t flash, mm_ctx_t *c, const mm_api_t *a)
{
    a->disc(cx, cy, r, flash > 0 ? c->col[MMC_PAD] : c->col[MMC_CAP3]);
    a->circ(cx, cy, r + 3, (mm_col_t)a->fw(MMW_THEME, MMC_TH_RIM, 0));
}
static void lt_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    lt_t *s = st;
    a->rect(0, 0, 240, 240, c->col[MMC_BG]);
    lt_disc(120, 120, 30, s->flash, c, a);
    a->hline(60, 180, 170, c->col[MMC_RIM]);
}

/* ---- its lesson */
static void ll_open(void *ls, mm_ctx_t *c, const mm_api_t *a) { (void)ls; (void)c; (void)a; }
static void ll_start(void *ls, mm_ctx_t *c, const mm_api_t *a) { (void)ls; (void)a; c->les->goal = 2; }
static void ll_live(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    ll_t *l = ls;
    mm_lesson_t *t = c->les;
    int32_t k;
    if (l->flash > 0) l->flash -= dt;
    if (t->phase != MML_TRY) return;
    for (k = 0; k < MM_NKEY; k++)
        if (c->kdown >> k & 1u) {                /* (a white key: the step's; the drawn key goes down) */
            t->prog++; t->ev = 0; t->evk = k; l->flash = 300;
            a->snd(a->key_note(k) + 12, 0, 300, MM_TRI, 2600, 4, 60);
        }
    if (c->enc[MME_KNOB1]) l->turns++;
}
static void ll_tick(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    ll_t *l = ls;
    mm_lesson_t *t = c->les;
    (void)dt;
    if (t->phase == MML_WATCH && t->step == 0 && MM_AT(t, 600)) { a->snd(a->key_note(0) + 12, 0, 300, MM_TRI, 2600, 4, 60); l->flash = 300; }
    if (t->phase == MML_WATCH && t->step == 1 && MM_AT(t, 900)) a->ui(79);
}
static int ll_scene(void *ls, mm_ctx_t *c, const mm_api_t *a, mm_scene_t *s)
{
    ll_t *l = ls;
    mm_lesson_t *t = c->les;
    int live = t->phase == MML_TRY || t->phase == MML_DONE;
    a->clip(MM_VX0(c), 0, MM_VX1(c), MM_LES_H);
    a->rect(0, 0, 240, MM_LES_H, c->col[MMC_BG]);
    lt_disc(120, 40, 22, l->flash, c, a);
    a->textc(120, 4, t->step ? "KNOB 1" : "A KEY", c->col[MMC_TEXT], 1);
    if (t->step == 0) {                          /* a thumb on the first white key, down at 600 ms */
        s->lit = 1u << 0;
        if (!live) {
            a->press(0, s->u, 600);
            s->n = 1; s->hand[0].kind = MMH_THUMB; s->hand[0].a = 0; s->hand[0].side = 1;
            s->hand[0].f = s->u >= 400 && s->u < 900 ? 256 : 0; s->hand[0].sl = s->u < 300 ? (300 - s->u) / 4 : 0;
        }
    } else {                                     /* a pinch turning KNOB 1, the knob glowing */
        s->glow = 1u << MMK_K1;
        s->n = 1; s->hand[0].kind = MMH_PINCH; s->hand[0].a = MMK_K1; s->hand[0].side = 1; s->hand[0].f = 1; s->hand[0].sl = 0;
    }
    return 0;
}

static const char *const LT_HELP[7] = {"A KEY OF THE BOTTOM ROW IS A POINT. OCT- ENDS THE GAME.", 0, 0, 0, 0, 0, 0};
static const char *const LL_W1[7] = {"PRESS A WHITE KEY. THE DISC FLASHES.", "DRUECKE EINE WEISSE TASTE.", 0, 0, 0, 0, 0};
static const char *const LL_W1B[7] = {"TWICE, AND THE STEP IS DONE.", 0, 0, 0, 0, 0, 0};
static const char *const LL_W2[7] = {"KNOB 1 TURNS IT. ONLY SHOWN.", 0, 0, 0, 0, 0, 0};
static const mm_tutor_t LT_LESSON = {
    2, 1u << 1, {0, 0}, sizeof(ll_t), 0,         /* two steps, the second only shown */
    {1800, 2400},
    {LL_W1, LL_W1B, LL_W2, 0},
    ll_open, 0, ll_tick, 0, ll_start, ll_live, ll_scene, 0,
};
static const uint8_t LT_SIGN[32] = {0, 0, 0x07, 0xE0, 0x18, 0x18, 0x20, 0x04, 0x20, 0x04, 0x47, 0xE2, 0x48, 0x12, 0x48, 0x12,
                                    0x48, 0x12, 0x48, 0x12, 0x47, 0xE2, 0x20, 0x04, 0x20, 0x04, 0x18, 0x18, 0x07, 0xE0, 0, 0};
MM_MACHINE(test_api3) = {
    MM_MAGIC, 3, sizeof(lt_t), 32766, 1, 0, 0,   /* built for MM_API 3; its number is the tests' own */
    3, 3, 4, MMF_TUTOR | MMF_MODES | MMF_OCT,    /* three hearts; a ticket for every 4 points; HOME is its lesson; the three modes; OCT its own (F1) */
    "LESSON TEST", LT_HELP, LT_SIGN,
    lt_start, lt_tick, lt_draw,
    &LT_LESSON,
};
