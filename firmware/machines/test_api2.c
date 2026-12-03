/* SPDX-License-Identifier: GPL-3.0-only */
/* HUM TEST: not a machine anyone loads (it is in no catalogue). It is the smallest machine that uses everything
 * MM_API 2 added (firmware/src/arcave/mm.h; docs/MACHINE-MUSIC.md), there for the tests (MM2=1, tests/mm2_test.sh)
 * and as a worked example:
 *   held notes   a key held is a note held (a->hold); let go, it is let go (a->let). OCT+ holds one more that the
 *                machine never lets go: the firmware must (game over, REC's question, leaving). The top key keeps its
 *                handle even when the firmware has let its note go, and lets it go again: nothing must happen
 *   the tap      the middle disc swells with the tune's kick, the bar rises with its lead; the keys' lights follow the hat
 *   the nudges   KNOB 1 leans on the bass, KNOB 2 opens the tune
 *   the modes    MMF_MODES: a key is worth 1 point in PEBBLE, 2 in ROCK, 3 in CRYSTAL (c->mode)
 * OCT- ends the game. */
#include "../src/arcave/mm.h"

typedef struct { uint32_t h[MM_NKEY], stuck, hat; } ht_t;

static void ht_start(void *st, mm_ctx_t *c, const mm_api_t *a) { (void)st; (void)c; (void)a; }
static void ht_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    ht_t *s = st;
    int32_t k;
    for (k = 0; k < MM_NKEY; k++) {
        if (c->kdown >> k & 1u) {                /* a key down: its note of the tune, held (a soft FM bell that sways) */
            a->tone(120, 30, 400, 32); a->move(50, 300, 12, 0, 0, 0);
            s->h[k] = a->hold(a->key_note(k) + 12, MM_FM, 2600, 8, 500, 150, 400, 90);
            c->score += 1 + c->mode;
        }
        if ((c->kup >> k & 1u) && s->h[k]) { a->let(s->h[k]); s->h[k] = 0; }
        /* the firmware let it go (REC's question came and went): forget the handle. (The top key does not, for the
           tests: letting a dead handle go must do nothing, even with a later note in its place) */
        if (k < MM_NKEY - 1 && s->h[k] && !a->holding(s->h[k])) s->h[k] = 0;
    }
    if (c->bdown >> MMB_OCT_UP & 1u) s->stuck = a->hold(48, MM_SINE, 2000, 20, 300, 200, 300, 0);   /* never let go here */
    if (c->enc[MME_KNOB1]) a->nudge(MMN_BASS, 128);
    if (c->enc[MME_KNOB2]) a->nudge(MMN_OPEN, 128);
    if (a->tune_env(MMT_HAT, 24) > 128) c->led_glow = 0x7FFFFFFu;
    if (c->bdown >> MMB_OCT_DN & 1u) a->over();
}
static void ht_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    ht_t *s = st;
    int32_t k, h = a->tune_height(MMT_LEAD) * 120 / 256;
    a->rect(0, 0, 240, 240, c->col[MMC_BG]);
    a->disc(120, 110, 16 + a->tune_env(MMT_KICK, 48) / 8 + a->beat(48) / 32, c->col[MMC_CAP0 + c->mode]);
    a->rect(20, 200 - h, 8, h, c->col[MMC_PAD]);
    for (k = 0; k < MM_NKEY; k++) if (s->h[k]) a->rect(40 + k * 6, 180, 4, 12, c->col[MMC_ZONE0 + c->zone[k]]);
    for (k = 0; k < MMN_N; k++) a->rect(60 + k * 12, 216, 8, 2 + a->nudge_level(k) / 16, c->col[MMC_TEXT]);
}

static const char *const HT_HELP[7] = {"HOLD A KEY: ITS NOTE IS HELD. KNOB 1 LEANS ON THE BASS, KNOB 2 OPENS THE TUNE. OCT- ENDS THE GAME.", 0, 0, 0, 0, 0, 0};
static const uint8_t HT_SIGN[32] = {0, 0, 0x3F, 0xFC, 0x20, 0x04, 0x2F, 0xF4, 0x28, 0x14, 0x2B, 0xD4, 0x2A, 0x54, 0x2A, 0x54,
                                    0x2B, 0xD4, 0x28, 0x14, 0x2F, 0xF4, 0x20, 0x04, 0x3F, 0xFC, 0, 0, 0, 0, 0, 0};
MM_MACHINE(test_api2) = {
    MM_MAGIC, 2, sizeof(ht_t), 32767, 1, 0, 0,   /* built for MM_API 2; its number is the tests' own */
    1, 3, 2, MMF_MODES | MMF_OCT,                /* three hearts; a ticket for every 2 points; three difficulties; OCT is its
                                                    own (F1: OCT+ holds a note, OCT- ends the game) */
    "HUM TEST", HT_HELP, HT_SIGN,
    ht_start, ht_tick, ht_draw,
};
