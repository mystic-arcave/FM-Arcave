/* SPDX-License-Identifier: GPL-3.0-only */
/* JUICE WORKS: four taps of mushroom juice over a counter with four bays. Machine number 1, one of the three the
 * firmware carried itself until 2026-12-03 (docs/MACHINES.md, "Machine numbers"): now a loaded machine (MM_API 3), the
 * same game, picture, sounds, lesson and opening as it was in ac_mach.h and ac_mtutor.h. The browser's game and the tests
 * compile this very file in (ac_slots.h, MM_TWINS); the FM-1 runs it from its ledge's slot.
 *
 * KNOB 1-4 open and close the taps (three clicks: a trickle, a pour, a gush). The keys under a tap put a glass in its
 * bay; pressed again (as they are let go) the glass is served; held while a key under another tap is pressed, the glass
 * moves there. Tickets hang between the taps: each shows the drink to make, layer by layer, in a glass the very size and
 * shape of the ones under the taps. The first two drinks of more than one juice wait twice as long. Juice on the floor, a
 * glass run over, a wrong drink or a ticket left too long costs a drop of the five.
 *
 *   PEBBLE   the game above.
 *   ROCK     four drops; drinks of two and three juices from the first order; less patience, orders sooner, a fill must
 *            be nearer its mark (JW_TOL); a ticket may ask for its drink twice, "x2" on it. A drink pays twice as much.
 *   CRYSTAL  three drops, all of that again; a ticket may ask three times, and for half parts, between two marks. A
 *            drink pays three times as much.
 *
 * The music (docs/MACHINE-MUSIC.md): each juice is a part of the jukebox's tune (JW_NUDGE: bass, arpeggio, drums, lead).
 * Its tank swells as its part sounds and each of its notes is a bubble rising under its tap, as high as the note is; an
 * open tap leans on its part (a trickle a little, a pour or a gush fully). A drink served sparkles, a PERFECT one opens
 * the tune; SELECT stirs (opens it too), ARP shakes the bar, SEQ held hushes the drums. With no jukebox tune to watch the
 * four tanks take the clock's beats in turn.
 *
 * Moved, not changed: every number, colour, sound and timing is the built-in one's (tests/ms_m3_test.sh compares it
 * with the build from before the move). Where it used the firmware's own state it now asks a->fw for it: the jukebox's
 * own clock (MMW_CLOCK), the frame's game clock (MMW_GAME_MS), the MISS flash (MMW_FLASH to set it, MMW_J_FLASH to draw
 * it), the firmware's words MISS!, PERFECT!, GOOD! and DELIVER THIS ORDER! (MMW_MSG, MMW_TEXT), the ARP, SEQ and PLAY
 * lights (MMW_LEDS), a panned note (MMW_SFX_EX), a wrapped text's height (MMW_BLOCK_H), the lesson page's clock
 * (MMW_PAGE_MS), the look's rock colours (MMW_THEME). Its texts are its own, in the seven languages the firmware had them
 * in. HOME is its lesson, after its opening: where the tickets come from. It keeps nothing of its own in c->keep (its
 * bests and modes are the frame's, by its number). */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#if defined DINGHY_HOST && !defined MM_MODULE
#define JW_LOG(...) printf(__VA_ARGS__)
#else
#define JW_LOG(...) ((void)0)
#endif

static int32_t jw_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t jw_max(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t jw_abs(int32_t a) { return a < 0 ? -a : a; }
static int32_t jw_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t jw_cos(const mm_api_t *a, int32_t t) { return a->sin(t + 16384); }
/* sin(time * rate + phase): rate in tenths of a radian a second (ac_art.h tsin) */
static int32_t jw_tsin(const mm_api_t *a, uint32_t ms, uint32_t rate10, int32_t phase)
{
    return a->sin((int32_t)(((uint64_t)ms * (rate10 * 1068u)) >> 10) + phase);
}
static int32_t jw_pulse(const mm_api_t *a, uint32_t ms, uint32_t period)   /* 0..256, a slow sine (ac_base.h ipulse) */
{
    return 128 + (a->sin((int32_t)((ms % period) * 65536u / period)) >> 7);
}
static int32_t jw_ease(int32_t t)                /* 0..256 -> 0..256, slow at both ends (ac_base.h ease8) */
{
    t = jw_clamp(t, 0, 256);
    return t < 128 ? (2 * t * t) >> 8 : 256 - ((2 * (256 - t) * (256 - t)) >> 8);
}
#define JW_Q8(x) ((x) * 256)
#define JW_TH(c) (c)->col
#define JW_TLH(s) ((s) * 8)                      /* a line's height at scale s (ac_base.h TLH) */
#define JW_BEAT 96u                              /* ticks a beat, a sixteenth (ac_synth.h TICKS_BEAT, TICKS_STEP) */
#define JW_STEP 24u
#define JW_MORE 128                              /* a nudge that leans fully (ac_mz.h MZ_MORE) */
#define JW_TCH_KEY 2                             /* (touch, web/emu/touch_places.h: TCH_KEY, TCH_ENC, TCHE, TCHK_ONLY) */
#define JW_TCH_ENC 3
#define JW_TCHE(enc, px, fl) ((int32_t)((uint32_t)(enc) | (uint32_t)(px) << 4 | (uint32_t)(fl) << 12))
#define JW_TCHK_ONLY 0x100
static const uint8_t JW_PEN[5] = {0, 2, 4, 7, 9};   /* the pentatonic steps (ac_music.h SC_PEN) */
/* the jukebox's own clock, 96 ticks a beat << 8 (ac_mz.h's tr_now_q8()) */
static uint32_t jw_now_q8(const mm_api_t *a) { return (uint32_t)a->fw(MMW_CLOCK, 0, 0); }
static int jw_live(const mm_api_t *a) { return (int)MMT_LIVE(a->tune_pos()); }
static mm_col_t jw_thc(const mm_api_t *a, int which) { return (mm_col_t)a->fw(MMW_THEME, which, 0); }
/* a note with more to it (ac_synth.h sfx_ex) */
static void jw_sfx(const mm_api_t *a, int32_t note, int32_t dur, int32_t wave, int32_t vol, int32_t att, int32_t send, int32_t pan, int32_t sweep)
{
    int32_t v[10];
    v[0] = note; v[1] = 0; v[2] = dur; v[3] = wave; v[4] = vol; v[5] = att; v[6] = send; v[7] = 0; v[8] = pan; v[9] = sweep;
    a->fw(MMW_SFX_EX, (intptr_t)v, 0);
}
/* (the wide picture) rows y .. y + h - 1 across both sides (ac_base.h SIDE_RECT) */
static void jw_side_rect(const mm_ctx_t *c, const mm_api_t *a, int32_t y, int32_t h, mm_col_t col)
{
    if (!c->mx) return;
    a->rect(MM_VX0(c), y, c->mx, h, col); a->rect(240, y, c->mx, h, col);
}
/* the height of s wrapped to w at scale sc (ac_base.h gblock_h) */
static int32_t jw_block_h(const mm_api_t *a, int32_t w, const char *s, int32_t sc) { return (int32_t)a->fw(MMW_BLOCK_H, (intptr_t)s, w | sc << 16); }

/* ---------------------------------------------------------------- its words, a language each (0: the English one) */
static const char *const JW_ORDERUP[7] = {"ORDER UP!", "NEUE BESTELLUNG!", "NY BESTILLING!", "NOUVELLE COMMANDE !", "\xC2\xA1NUEVO PEDIDO!", "YEN\xC4\xB0 S\xC4\xB0PAR\xC4\xB0\xC5\x9E!", "NIEUWE BESTELLING!"};
static const char *const JW_H_KEY[7] = {"PRESS A KEY UNDER THIS TAP FOR A GLASS", "DR\xC3\x9C" "CK EINE TASTE UNTER DIESEM HAHN F\xC3\x9CR EIN GLAS", "TRYK P\xC3\x85 EN TANGENT UNDER DENNE HANE FOR ET GLAS", "APPUIE SUR UNE TOUCHE SOUS CE ROBINET POUR UN VERRE", "PULSA UNA TECLA BAJO ESTE GRIFO PARA UN VASO", "BARDAK \xC4\xB0\xC3\x87\xC4\xB0N BU MUSLU\xC4\x9EUN ALTINDAK\xC4\xB0 B\xC4\xB0R TU\xC5\x9E" "A BAS", "DRUK OP EEN TOETS ONDER DEZE KRAAN VOOR EEN GLAS"};
static const char *const JW_H_KNOB[7] = {"TURN KNOB # TO POUR", "DREH KNOB #, UM EINZUSCHENKEN", "DREJ KNOB # FOR AT H\xC3\x86LDE", "TOURNE KNOB # POUR VERSER", "GIRA KNOB # PARA VERTER", "D\xC3\x96KMEK \xC4\xB0\xC3\x87\xC4\xB0N \xC5\x9EU D\xC3\x9C\xC4\x9EMEY\xC4\xB0 \xC3\x87" "EV\xC4\xB0R: KNOB #", "DRAAI AAN KNOB # OM IN TE SCHENKEN"};
static const char *const JW_H_SERVE[7] = {"PRESS THE SAME KEY AGAIN TO DELIVER THE DRINK", "DR\xC3\x9C" "CK DIESELBE TASTE NOCH EINMAL, UM DAS GETR\xC3\x84NK ZU LIEFERN", "TRYK P\xC3\x85 DEN SAMME TANGENT IGEN FOR AT LEVERE DRIKKEN", "APPUIE ENCORE SUR LA M\xC3\x8AME TOUCHE POUR LIVRER LA BOISSON", "PULSA LA MISMA TECLA OTRA VEZ PARA ENTREGAR LA BEBIDA", "\xC4\xB0\xC3\x87" "ECE\xC4\x9E\xC4\xB0 TESL\xC4\xB0M ETMEK \xC4\xB0\xC3\x87\xC4\xB0N AYNI TU\xC5\x9E" "A TEKRAR BAS", "DRUK NOG EEN KEER OP DEZELFDE TOETS OM HET DRANKJE TE BEZORGEN"};
static const char *const JW_W1[7] = {"KEYS UNDER A TAP: A GLASS", "TASTEN UNTER EINEM HAHN: EIN GLAS", "TANGENTER UNDER EN HANE: ET GLAS", "TOUCHES SOUS UN ROBINET : UN VERRE", "TECLAS BAJO UN GRIFO: UN VASO", "MUSLU\xC4\x9EUN ALTINDAK\xC4\xB0 TU\xC5\x9ELAR: B\xC4\xB0R BARDAK", "TOETSEN ONDER EEN KRAAN: EEN GLAS"};
static const char *const JW_W2[7] = {"KNOB 1 2 3 4: OPEN AND CLOSE THE FOUR TAPS", "KNOB 1 2 3 4: DIE VIER H\xC3\x84HNE AUF UND ZU", "KNOB 1 2 3 4: \xC3\x85" "BN OG LUK DE FIRE HANER", "KNOB 1 2 3 4 : OUVRE ET FERME LES QUATRE ROBINETS", "KNOB 1 2 3 4: ABRE Y CIERRA LOS CUATRO GRIFOS", "KNOB 1 2 3 4: D\xC3\x96RT MUSLU\xC4\x9EU A\xC3\x87 VE KAPAT", "KNOB 1 2 3 4: DE VIER KRANEN OPEN EN DICHT"};
static const char *const JW_W2B[7] = {"MAKE WHAT THE TICKETS SHOW. A LITTLE OVER OR UNDER A LINE IS FINE", "MACH, WAS DIE ZETTEL ZEIGEN. ETWAS \xC3\x9C" "BER ODER UNTER DER LINIE IST GUT", "LAV DET, SEDLERNE VISER. LIDT OVER ELLER UNDER STREGEN ER FINT", "FAIS CE QUE MONTRENT LES TICKETS. UN PEU PLUS OU MOINS, \xC3\x87" "A VA", "HAZ LO QUE MUESTRAN LOS TIQUES. UN POCO M\xC3\x81S O MENOS VALE", "F\xC4\xB0\xC5\x9ELERDE G\xC3\x96STER\xC4\xB0LEN\xC4\xB0 HAZIRLA. \xC3\x87\xC4\xB0ZG\xC4\xB0N\xC4\xB0N B\xC4\xB0RAZ ALTI YA DA \xC3\x9CST\xC3\x9C OLUR", "MAAK WAT DE BONNETJES TONEN. IETS BOVEN OF ONDER DE LIJN IS PRIMA"};
static const char *const JW_W3[7] = {"THE SAME KEYS AGAIN: SERVE IT", "DIESELBEN NOCHMAL: SERVIEREN", "DE SAMME IGEN: SERVER", "LES M\xC3\x8AMES ENCORE : SERS-LE", "LAS MISMAS OTRA VEZ: S\xC3\x8DRVELO", "AYNI TU\xC5\x9ELAR Y\xC4\xB0NE: SERV\xC4\xB0S ET", "DEZELFDE TOETSEN NOG EENS: SERVEREN"};
static const char *const JW_W4[7] = {"HOLD, AND PRESS UNDER ANOTHER TAP: IT MOVES", "HALTEN UND UNTER EINEM ANDEREN DR\xC3\x9C" "CKEN: ES WANDERT", "HOLD, OG TRYK UNDER EN ANDEN HANE: DET FLYTTER", "TIENS, ET APPUIE SOUS UN AUTRE : IL SE D\xC3\x89PLACE", "MANT\xC3\x89N Y PULSA BAJO OTRO GRIFO: SE MUEVE", "BASILI TUT VE BA\xC5\x9EKA MUSLU\xC4\x9EUN ALTINA BAS: BARDAK TA\xC5\x9EINIR", "HOUD VAST EN DRUK ONDER EEN ANDERE KRAAN: HET SCHUIFT"};
static const char *const JW_HELP[7] = {
    "KNOB 1 2 3 4: OPEN AND CLOSE THE FOUR TAPS\nKEYS UNDER A TAP: A GLASS\nTHE SAME KEYS AGAIN: SERVE IT\nHOLD, AND PRESS UNDER ANOTHER TAP: IT MOVES\nMAKE WHAT THE TICKETS SHOW. A LITTLE OVER OR UNDER A LINE IS FINE\nDON'T SPILL",
    "KNOB 1 2 3 4: DIE VIER H\xC3\x84HNE AUF UND ZU\nTASTEN UNTER EINEM HAHN: EIN GLAS\nDIESELBEN NOCHMAL: SERVIEREN\nHALTEN UND UNTER EINEM ANDEREN DR\xC3\x9C" "CKEN: ES WANDERT\nMACH, WAS DIE ZETTEL ZEIGEN. ETWAS \xC3\x9C" "BER ODER UNTER DER LINIE IST GUT\nNICHTS VERSCH\xC3\x9CTTEN",
    "KNOB 1 2 3 4: \xC3\x85" "BN OG LUK DE FIRE HANER\nTANGENTER UNDER EN HANE: ET GLAS\nDE SAMME IGEN: SERVER\nHOLD, OG TRYK UNDER EN ANDEN HANE: DET FLYTTER\nLAV DET, SEDLERNE VISER. LIDT OVER ELLER UNDER STREGEN ER FINT\nSPILD IKKE",
    "KNOB 1 2 3 4 : OUVRE ET FERME LES QUATRE ROBINETS\nTOUCHES SOUS UN ROBINET : UN VERRE\nLES M\xC3\x8AMES ENCORE : SERS-LE\nTIENS, ET APPUIE SOUS UN AUTRE : IL SE D\xC3\x89PLACE\nFAIS CE QUE MONTRENT LES TICKETS. UN PEU PLUS OU MOINS, \xC3\x87" "A VA\nNE RENVERSE RIEN",
    "KNOB 1 2 3 4: ABRE Y CIERRA LOS CUATRO GRIFOS\nTECLAS BAJO UN GRIFO: UN VASO\nLAS MISMAS OTRA VEZ: S\xC3\x8DRVELO\nMANT\xC3\x89N Y PULSA BAJO OTRO GRIFO: SE MUEVE\nHAZ LO QUE MUESTRAN LOS TIQUES. UN POCO M\xC3\x81S O MENOS VALE\nNO DERRAMES",
    "KNOB 1 2 3 4: D\xC3\x96RT MUSLU\xC4\x9EU A\xC3\x87 VE KAPAT\nMUSLU\xC4\x9EUN ALTINDAK\xC4\xB0 TU\xC5\x9ELAR: B\xC4\xB0R BARDAK\nAYNI TU\xC5\x9ELAR Y\xC4\xB0NE: SERV\xC4\xB0S ET\nBASILI TUT VE BA\xC5\x9EKA MUSLU\xC4\x9EUN ALTINA BAS: BARDAK TA\xC5\x9EINIR\nF\xC4\xB0\xC5\x9ELERDE G\xC3\x96STER\xC4\xB0LEN\xC4\xB0 HAZIRLA. \xC3\x87\xC4\xB0ZG\xC4\xB0N\xC4\xB0N B\xC4\xB0RAZ ALTI YA DA \xC3\x9CST\xC3\x9C OLUR\nD\xC3\x96KME",
    "KNOB 1 2 3 4: DE VIER KRANEN OPEN EN DICHT\nTOETSEN ONDER EEN KRAAN: EEN GLAS\nDEZELFDE TOETSEN NOG EENS: SERVEREN\nHOUD VAST EN DRUK ONDER EEN ANDERE KRAAN: HET SCHUIFT\nMAAK WAT DE BONNETJES TONEN. IETS BOVEN OF ONDER DE LIJN IS PRIMA\nNIET MORSEN",
};
static const char *jw_word(const mm_ctx_t *c, const char *const *w) { return c->lang < 7u && w[c->lang] ? w[c->lang] : w[0]; }

/* ---------------------------------------------------------------- the game */
#define JW_NTK 3
#define JW_NB 12                                 /* bubbles of the tune on the wall at once */
#define JW_UPX 6                                 /* px to a part, on a glass and on a ticket alike */
#define JW_CAP 6                                 /* parts a glass holds */
#define JW_FLOOR 204
#define JW_X(k) (30 + (k) * 60)
static const mm_col_t JW_COL[4] = {MM_RGB(255, 60, 172),   /* the first juice a bright pink */
                                   MM_RGB(255, 255, 255), MM_RGB(40, 224, 96), MM_RGB(48, 112, 255)};
static const uint8_t JW_TOL[3] = {184, 136, 96};   /* how far off a mark still serves (Q8 parts): PEBBLE nearly three quarters of one, CRYSTAL three eighths */
static const uint8_t JW_NUDGE[4] = {MMN_BASS, MMN_ARP, MMN_DRUMS, MMN_LEAD};   /* the part each juice is */
static const uint8_t JW_LEAN[4] = {0, 96, 176, 255};   /* how far an open tap leans on its part: a trickle under JW_MORE */
static const uint16_t JW_RATE[4] = {0, 150, 330, 700};   /* parts (Q8) a second, by how far the tap is open */
typedef struct { uint8_t n, c[3]; int32_t v[3]; } jw_glass_t;   /* layers from the bottom: colour, parts (Q8) */
typedef struct {
    uint8_t valve[4], has[4], used[4];
    jw_glass_t g[4], out;
    int32_t puddle[4], splash[4], out_t, out_x, out_ok;
    struct { uint8_t on, n, c[3], u[3], x; int32_t t, life; } tk[JW_NTK];   /* u: half parts; x: glasses of it still wanted */
    int32_t spawn_t, served, multi;              /* multi: drinks of two juices or more asked for so far */
    int32_t hs, ht, knobbed;                     /* the first drink's hints: which is due (0 a key, 1 a knob, 2 serve, 3 none), ms waited; a knob turned yet */
    uint32_t prev_keys, seed, nseed;
    struct { uint32_t w; uint8_t col, h, r; } bub[JW_NB];   /* the tune's bubbles: the tick << 8 it began, whose juice, how high it goes, its size (0x80: a ring) */
    uint32_t seen[6], beat_seen, nb;             /* each part's last stamp; the last beat seen (no tune); bubbles made */
    int32_t shake;                               /* ARP: the bar shaken, ms left */
    int32_t combo, over;                         /* drinks served in a row (the frame's mc.combo when it was built in); lost */
} jw_t;
static int jw_zone(const mm_ctx_t *c, int key) { return c->zone[key]; }
/* a glass copied (a = b would want memcpy, which a loaded machine has not got) */
static void jw_copy(jw_glass_t *d, const jw_glass_t *g) { int k; d->n = g->n; for (k = 0; k < 3; k++) { d->c[k] = g->c[k]; d->v[k] = g->v[k]; } }
static int32_t jw_total(const jw_glass_t *g) { return (g->n > 0 ? g->v[0] : 0) + (g->n > 1 ? g->v[1] : 0) + (g->n > 2 ? g->v[2] : 0); }
static void jw_hurt(jw_t *jw, mm_ctx_t *c, const mm_api_t *a, int k)   /* a drop lost; k: the bay it happened in, or -1 */
{
    jw->combo = 0; c->lives--; a->fw(MMW_FLASH, 300, 0); a->fw(MMW_MSG, MMS_MISS, 0);
    if (k >= 0) jw->splash[k] = 500;
    jw_sfx(a, 43, 400, MM_SAW, 3400, 2, 120, 0, 65150);
    if (c->lives <= 0) { jw->over = 1; a->over(); }   /* (the game ends after this frame: the tick goes no further) */
}
static void jw_ticket(jw_t *jw, const mm_ctx_t *c, const mm_api_t *a)
{
    uint32_t i, r, k, m = c->mode, tot = 0;
    for (i = 0; i < JW_NTK; i++) if (!jw->tk[i].on) break;
    if (i == JW_NTK) return;
    r = a->hash(jw->seed + jw->nseed * 7u); jw->nseed++;
    jw->tk[i].n = (uint8_t)(jw->served >= 12 && (r & 7u) < 2u ? 3 : jw->served >= 3 && (r & 7u) < 5u ? 2 : 1);
    if (m) jw->tk[i].n = (uint8_t)((m == 2 || jw->served >= 4) && (r & 7u) < 3u ? 3 : (r & 7u) < 5u + m ? 2 : 1);   /* (mixed from the first) */
    for (k = 0; k < jw->tk[i].n; k++) {
        uint32_t cc = a->hash(r + k * 31u) % 4u, u;
        if (k && cc == jw->tk[i].c[k - 1]) cc = (cc + 1u + a->hash(r + k * 5u) % 3u) % 4u;   /* a layer is never its neighbour's colour */
        u = 1u + a->hash(r + k * 13u + 3u) % (jw->tk[i].n == 1 ? 4u : jw->tk[i].n == 2 ? 3u : 2u);
        jw->tk[i].c[k] = (uint8_t)cc; jw->tk[i].u[k] = (uint8_t)(u * 2u); tot += u * 2u;
    }
    jw->tk[i].life = jw_max(20000, 42000 - jw->served * 1100) + (jw->tk[i].n - 1) * 9000;
    jw->tk[i].x = 1;
    if (!m) { if (jw->tk[i].n > 1 && jw->multi++ < 2) jw->tk[i].life *= 2; }   /* the first two mixed drinks: twice the time */
    else {                                       /* ROCK three quarters of the patience, CRYSTAL five eighths */
        jw->tk[i].life = jw->tk[i].life * (m == 1 ? 6 : 5) / 8;
        if (jw->tk[i].n < 3 && (r >> 8 & 3u) < m) {   /* the same drink twice (ROCK one order in four, CRYSTAL one in two; a single juice there: maybe three times) */
            jw->tk[i].x = (uint8_t)(2u + (m == 2 && jw->tk[i].n == 1 && (r >> 10 & 1u)));
            jw->tk[i].life += (jw->tk[i].x - 1) * jw->tk[i].life / 2;
        }
        if (m == 2 && (r >> 11 & 1u) && tot < 2u * JW_CAP) jw->tk[i].u[(r >> 12) % jw->tk[i].n]++;   /* CRYSTAL: half a part more, between two marks */
    }
    jw->tk[i].t = jw->tk[i].life; jw->tk[i].on = 1;
    JW_LOG("%6u ms  juice: order %u: %u juices, %u.%u.%u of %u.%u.%u half parts, x%u, waits %d ms\n", c->ms, (unsigned)jw->nseed, jw->tk[i].n, jw->tk[i].c[0], jw->tk[i].n > 1 ? jw->tk[i].c[1] : 0, jw->tk[i].n > 2 ? jw->tk[i].c[2] : 0,
           jw->tk[i].u[0], jw->tk[i].n > 1 ? jw->tk[i].u[1] : 0, jw->tk[i].n > 2 ? jw->tk[i].u[2] : 0, jw->tk[i].x, (int)jw->tk[i].life);
    a->snd(79, 0, 120, MM_SQUARE, 1400, 2, 120); a->snd(86, 90, 200, MM_SQUARE, 1400, 2, 120);   /* a bell: an order */
}
static void jw_serve(jw_t *jw, mm_ctx_t *c, const mm_api_t *a, int z)
{
    jw_glass_t *g = &jw->g[z];
    int32_t i, k, best_i = -1, best_e = 0x7FFFFFFF;
    jw->has[z] = 0; jw_copy(&jw->out, g); jw->out_t = 500; jw->out_x = JW_X(z); jw->out_ok = 0;
    jw->hs = 3;                                  /* (served: the hints are done with) */
    if (!g->n) { a->ui(60); return; }            /* an empty glass back on the shelf: nothing lost */
    for (i = 0; i < JW_NTK; i++) {
        int32_t e = 0;
        if (!jw->tk[i].on || jw->tk[i].n != g->n) continue;
        for (k = 0; k < g->n; k++) {
            if (jw->tk[i].c[k] != g->c[k]) break;
            e = jw_max(e, jw_abs(g->v[k] - ((int32_t)jw->tk[i].u[k] << 7)));
        }
        if (k == g->n && e <= JW_TOL[c->mode] && e < best_e) { best_e = e; best_i = i; }
    }
    if (best_i < 0) JW_LOG("%6u ms  juice: a glass of %d half parts nobody asked for\n", c->ms, (int)(jw_total(g) >> 7));
    if (best_i < 0) { jw_hurt(jw, c, a, z); return; }   /* nobody asked for that */
    jw->combo++; jw->served++; jw->out_ok = 1;
    c->score += (10 * g->n + (best_e < 64 ? 10 : 0) + jw->tk[best_i].t * 10 / jw->tk[best_i].life + jw_min(jw->combo, 10)) * (1 + c->mode);
    a->fw(MMW_MSG, best_e < 64 ? MMS_PERFECT : MMS_GOOD, 0);
    JW_LOG("%6u ms  juice: served (off by %d), %d points\n", c->ms, (int)best_e, (int)c->score);
    if (--jw->tk[best_i].x) jw->tk[best_i].t = jw_min(jw->tk[best_i].life, jw->tk[best_i].t + jw->tk[best_i].life / 3);   /* (wanted again: a little more patience) */
    else jw->tk[best_i].on = 0;
    a->nudge(MMN_SPARK, 80 + 20 * jw_min(jw->combo, 5));   /* the tune: a sparkle; a PERFECT one opens it up */
    if (best_e < 64) a->nudge(MMN_OPEN, 160);
    for (k = 0; k < g->n; k++) a->snd(72 + JW_PEN[(g->c[k] + k) % 5], (uint32_t)k * 90u, 500, MM_SINE, 2600, 3, 170);
    a->chime(best_e < 64);
}
/* the hint due now (5 s with nothing done, each in turn), and the bay it is about; -1: none */
static int jw_hint_bay(const jw_t *jw, const mm_ctx_t *c)
{
    int k;
    if (jw->hs >= 3 || jw->ht < 5000 || c->state != MM_PLAY) return -1;
    if (jw->hs == 0) {                           /* the keys under the tap of the first order's bottom juice */
        for (k = 0; k < JW_NTK; k++) if (jw->tk[k].on) return jw->tk[k].c[0];
        return 0;
    }
    for (k = 0; k < 4; k++) if (jw->has[k]) return k;   /* the bay with the glass: its knob, its keys */
    return -1;
}
/* a game begins (the frame has set the score, the state and the mode; the RAM is zero) */
static void juice_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    jw_t *jw = st;
    uint32_t now = jw_now_q8(a) >> 8;
#ifdef AC_TEST_JMODE                             /* (tests, JMODE=1|2: the game in ROCK or CRYSTAL whatever is open) */
    c->mode = AC_TEST_JMODE;
#endif
    c->lives = 5 - c->mode; jw->seed = now * 31u + 7u; jw->spawn_t = 1800; jw->prev_keys = c->keys;   /* (the first order once ORDER UP! goes) */
#ifdef AC_TEST_CATCH
    jw->seed = 1;
#endif
}
static void juice_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    jw_t *jw = st;
    int32_t dt = c->dt, k, i;
    uint32_t down = c->kdown, up = jw->prev_keys & ~c->keys, zheld = 0;
    if (jw->over) return;
    jw->ht += dt;                                /* the first drink: a hint for each thing not done in 5 s */
    for (k = 0; k < 4; k++) if (c->enc[MME_KNOB1 + k]) jw->knobbed = 1;
    if (jw->hs == 0 && down) { jw->hs = 1; jw->ht = 0; }
    if (jw->hs == 1 && jw->knobbed) { jw->hs = 2; jw->ht = 0; }
    /* the hands on the tune besides the taps: SELECT stirs (the tune opens), ARP shakes the bar (the arpeggio answers,
       glints), SEQ held hushes the drums (and for half a bar after) */
    if (c->enc[MME_SELECT]) a->nudge(MMN_OPEN, 48 * jw_abs(c->enc[MME_SELECT]));
    if (c->bdown >> MMB_ARP & 1u) { jw->shake = 500; a->nudge(MMN_ARP, 150); a->nudge(MMN_SPARK, 70); a->snd(96, 0, 60, 4, 500, 1, 60); }   /* (4: noise) */
    if ((c->btn >> MMB_SEQ & 1u) && a->nudge_level(MMN_HUSH) < 48) a->nudge(MMN_HUSH, 24);
    if (jw->shake > 0) jw->shake -= dt;
    a->fw(MMW_LEDS, 0, (intptr_t)(1u << MMB_ARP | 1u << MMB_SEQ));
    for (k = 0; k < 4; k++) {                    /* the taps */
        int32_t d = c->enc[MME_KNOB1 + k];
        if (d) {
            int v = (int)jw_clamp(jw->valve[k] + d, 0, 3);
            if (v != jw->valve[k]) { jw->valve[k] = (uint8_t)v; a->snd(48 + v * 5 + k * 2, 0, 90, MM_SQUARE, 1300, 1, 60); }
        }
    }
    for (k = 0; k < MM_NKEY; k++) if (c->keys >> k & 1u) zheld |= 1u << jw_zone(c, k);
    for (k = 0; k < MM_NKEY; k++)                /* a key let go over a glass that was there when it went down: served */
        if (up >> k & 1u) {
            int z = jw_zone(c, k);
            if (jw->has[z] && !jw->used[z] && !(zheld >> z & 1u)) { jw_serve(jw, c, a, z); jw->used[z] = 1; if (jw->over) return; }
        }
    for (k = 0; k < 4; k++) if (!(zheld >> k & 1u)) jw->used[k] = 0;
    for (k = 0; k < MM_NKEY; k++)
        if (down >> k & 1u) {
            int z = jw_zone(c, k), m = -1;
            if (!jw->has[z]) {
                for (i = 0; i < 4; i++) if (i != z && jw->has[i] && (zheld >> i & 1u)) m = (int)i;
                if (m >= 0) {                    /* held there, pressed here: the glass moves */
                    jw_copy(&jw->g[z], &jw->g[m]); jw->has[z] = 1; jw->has[m] = 0; jw->used[m] = 1; jw->used[z] = 1;
                    a->snd(76, 0, 120, MM_TRI, 2200, 2, 120); a->snd(96, 0, 60, 4, 500, 1, 60);
                } else {                         /* a fresh glass */
                    jw->has[z] = 1; jw->g[z].n = 0; jw->used[z] = 1;
                    a->snd(88 + z * 2, 0, 160, MM_SINE, 1800, 1, 160);
                }
            }
        }
    jw->prev_keys = c->keys;
    for (k = 0; k < 4; k++) {                    /* what is open, flows */
        int32_t add = (int32_t)JW_RATE[jw->valve[k]] * dt / 1000;
        if (jw->splash[k] > 0) jw->splash[k] -= dt;
        if (!add) { jw->puddle[k] = jw_max(0, jw->puddle[k] - dt / 8); continue; }
        if (a->nudge_level(JW_NUDGE[k]) < JW_LEAN[jw->valve[k]]) a->nudge(JW_NUDGE[k], 16);   /* an open tap leans on its part of the tune */
        if (jw->has[k]) {
            jw_glass_t *g = &jw->g[k];
            int32_t was = jw_total(g), now;
            if (!g->n || (g->c[g->n - 1] != k && g->n < 3)) { g->c[g->n] = (uint8_t)k; g->v[g->n] = 0; g->n++; }
            g->v[g->n - 1] += add;
            now = was + add;
            if ((now >> 8) != (was >> 8) && (now >> 8) <= JW_CAP)   /* each part reached, a note higher: the ear can count */
                jw_sfx(a, 60 + JW_PEN[(now >> 8) % 5] + 12 * ((now >> 8) / 5), 220, MM_TRI, 2400, 2, 150, (k * 2 - 3) * 25, 0);
            if (now > JW_Q8(JW_CAP) + 80) { jw->has[k] = 0; jw_hurt(jw, c, a, (int)k); if (jw->over) return; }   /* over the brim: lost */
        } else {
            jw->puddle[k] += add;
            if (jw->puddle[k] > 384) { jw->puddle[k] = 0; jw_hurt(jw, c, a, (int)k); if (jw->over) return; }
        }
    }
    for (i = 0; i < JW_NTK; i++)                 /* the tickets: each waits only so long */
        if (jw->tk[i].on) {
            jw->tk[i].t -= dt;
#ifdef AC_TEST_CATCH
            if (jw->tk[i].t < 2000) jw->tk[i].t = 2000;
#endif
            if (jw->tk[i].t <= 0) { jw->tk[i].on = 0; jw_hurt(jw, c, a, -1); if (jw->over) return; }
        }
    jw->spawn_t -= dt;
    if (jw->spawn_t <= 0) { jw_ticket(jw, c, a); jw->spawn_t = jw_max(3800 - c->mode * 500, 8500 - c->mode * 1250 - jw->served * 260); }
    if (jw->out_t > 0) jw->out_t -= dt;
    for (k = 0; k < MM_NKEY; k++) {              /* the keys under a glass are lit, the rest glow */
        if (jw->has[jw_zone(c, k)]) c->led_keys |= 1u << k; else c->led_glow |= 1u << k;
    }
    k = jw_hint_bay(jw, c);
    if (k >= 0 && jw->hs != 1 && ((int32_t)a->fw(MMW_GAME_MS, 0, 0) / 300) & 1)
        for (i = 0; i < MM_NKEY; i++) if (jw_zone(c, (int)i) == k) c->led_keys |= 1u << i;   /* (the hint's keys blink) */
}
static void jw_glass_draw(const mm_api_t *a, int32_t x, int32_t y, int32_t hw, const jw_glass_t *g, mm_col_t rim)   /* y: its foot */
{
    int32_t k, yy = y - 1, h = JW_CAP * JW_UPX + 4;
    for (k = 0; k < g->n; k++) {
        int32_t lh = jw_min(g->v[k] * JW_UPX >> 8, yy - (y - h));
        if (lh > 0) { a->rect(x - hw + 1, yy - lh, hw * 2 - 1, lh, JW_COL[g->c[k]]); yy -= lh; }
    }
    a->line(x - hw, y - h, x - hw, y, rim); a->line(x + hw, y - h, x + hw, y, rim); a->hline(x - hw, x + hw + 1, y, rim);
    for (k = 1; k <= JW_CAP; k++) a->hline(x - hw + 1, x - hw + (k % 3 ? 3 : 5), y - 1 - k * JW_UPX, rim);   /* a mark to a part */
}
#if AC_WINTER
/* (the winter skin, docs/WINTER.md: drawn only when WN_ON(a), never where a glass, a mark, a ticket or a key is read)
 * a winter works of warm drinks: steam curling up from a glass with something in it, three wisps from (x, y) up */
static void jw_wn_steam(const mm_api_t *a, int32_t x, int32_t y, uint32_t tm, uint32_t seed, int32_t al)
{
    int32_t i, k;
    for (i = 0; i < 3; i++) {
        uint32_t per = 1500u + (uint32_t)i * 270u, t = (tm + a->hash(seed + (uint32_t)i) * 7u) % per;
        int32_t q = (int32_t)(t * 256u / per), wx = x - 5 + i * 5, wy = y - 2 - q * 14 / 256;
        a->alpha(al * (256 - q) / 256 * jw_min(256, q * 6) / 256);
        for (k = 0; k < 8; k++) a->px(wx + ((jw_tsin(a, tm, 30, (wy - k) * 4200 + i * 21000) * 2 + 8192) >> 14), wy - k, WNC_SNOW);
    }
    a->alpha(256);
}
/* the main pipe at row y under snow, icicles under it between the tanks (centres x0, x0 + dx, ... n of them, hw their
 * half width); in the wide picture on along the sides, each side drawn on its own (the middle 240 the same at any margin) */
static void jw_wn_pipe(const mm_ctx_t *c, const mm_api_t *a, int32_t y, int32_t x0, int32_t dx, int n, int32_t hw, int32_t ice)
{
    int32_t k, from = 0;
    wm_drift(a, 0, 240, y - 1, 2, 5u, WNC_SNOW);
    for (k = 0; k <= n; k++) {
        int32_t to = k < n ? x0 + k * dx - hw : 240;
        if (to - from > 4) wm_icicles(a, from, to, y + 1, 31u + (uint32_t)k * 7u, ice, WNC_ICE);
        from = x0 + k * dx + hw;
    }
    if (!c->mx) return;
    wm_drift(a, MM_VX0(c), 0, y - 1, 2, 6u, WNC_SNOW); wm_drift(a, 240, MM_VX1(c), y - 1, 2, 7u, WNC_SNOW);
    wm_icicles(a, MM_VX0(c), 0, y + 1, 61u, ice, WNC_ICE); wm_icicles(a, 240, MM_VX1(c), y + 1, 67u, ice, WNC_ICE);
}
/* a string of fairy lights along row y, the middle's and each side's their own */
static void jw_wn_lights(const mm_ctx_t *c, const mm_api_t *a, int32_t y, int32_t sag, uint32_t tm, uint32_t seed)
{
    wm_lights(a, 0, y, 240, y, sag, 16, tm, seed);
    if (c->mx < 16) return;
    wm_lights(a, MM_VX0(c), y, -1, y, sag, c->mx / 15, tm, seed + 1u); wm_lights(a, 241, y, MM_VX1(c), y, sag, c->mx / 15, tm, seed + 2u);
}
/* the floor's own winter in the wide picture's sides: falling snow, a tree on the left, a snowman on the right */
static void jw_wn_sides(const mm_ctx_t *c, const mm_api_t *a, uint32_t tm, int32_t floor)
{
    int fill = WN_FILL(a);
    if (!c->mx) return;
    a->alpha(110);
    wm_snow(a, tm, 501u, c->mx / 6 + 2, MM_VX0(c), -1, 0, floor, 10, 1, WNC_ICE);
    wm_snow(a, tm, 777u, c->mx / 6 + 2, 241, MM_VX1(c), 0, floor, 10, 1, WNC_ICE);
    a->alpha(256);
    if (c->mx < 34) return;
    wm_tree(a, MM_VX0(c) / 2, floor, jw_min(70, c->mx * 3 / 4), tm, 41u, fill);
    wm_snowman(a, 240 + c->mx / 2, floor, jw_min(300, c->mx * 4), -1, fill);
}
#endif
/* (the wide picture) its sides: more of the cellar wall and its slow bubbles, the main pipe on to the edges with a
 * joint and a bracket every 48 px (the floor's lines: juice_draw). The taps, glasses and keys stay in the middle */
static void juice_sides(const mm_ctx_t *c, const mm_api_t *a, uint32_t tm)
{
    uint32_t k;
    int32_t x;
    const mm_col_t *th = JW_TH(c);
    if (!c->mx) return;
    for (k = 0; k < 14u; k++) {
        int32_t q = (int32_t)((tm / 14u + k * 97u + 41u) % 260u), x0 = (int32_t)a->fw(MMW_SIDE, (intptr_t)k, 1501);
        a->fw(MMW_CLIPSIDE, x0, 0);
        a->alpha(26); a->disc(x0 + (jw_tsin(a, tm, 9, (int32_t)k * 7000 + 3000) >> 12), 250 - q, 3 + (int32_t)(k % 4u), JW_COL[(k + 1u) % 4u]);
    }
    a->fw(MMW_CLIPSIDE, 120, 0); a->alpha(256);
    jw_side_rect(c, a, 16, 1, th[MMC_RIM]);
    for (x = -24; x > MM_VX0(c) - 4; x -= 48) { a->rect(x - 1, 13, 3, 7, th[MMC_RIM]); a->rect(x, 0, 1, 13, th[MMC_MUTE]); }
    for (x = 240 + 23; x < MM_VX1(c) + 4; x += 48) { a->rect(x - 1, 13, 3, 7, th[MMC_RIM]); a->rect(x, 0, 1, 13, th[MMC_MUTE]); }
}
/* a tank's part of the tune as it sounds, 0..256 (the drums: kick, snare and a little of the hat); with no jukebox
 * tune to watch, the four tanks take the clock's beats in turn */
static int32_t jw_env(const mm_api_t *a, int k)
{
    if (!jw_live(a)) return ((jw_now_q8(a) / (JW_BEAT << 8)) & 3u) == (uint32_t)k ? a->beat(64) : 0;
    if (k == 2) return jw_max(a->tune_env(MMT_KICK, 48), jw_max(a->tune_env(MMT_SNARE, 48), a->tune_env(MMT_HAT, 24) / 3));
    return a->tune_env(k == 0 ? MMT_BASS : k == 1 ? MMT_ARP : MMT_LEAD, 48);
}
static void jw_bub(jw_t *jw, uint32_t w, int col, int32_t h, int r)
{
    jw->bub[jw->nb % JW_NB].w = w & ~255u; jw->bub[jw->nb % JW_NB].col = (uint8_t)col; jw->bub[jw->nb % JW_NB].h = (uint8_t)jw_min(h, 255); jw->bub[jw->nb % JW_NB].r = (uint8_t)r;
    jw->nb++;
}
/* a part of the tune just sounded (ac_mz.h mz_new): its stamp is new, and a tune is playing */
static int jw_new(const mm_api_t *a, int p, uint32_t *seen) { uint32_t w = a->tune_stamp(p); if (w == *seen) return 0; *seen = w; return jw_live(a); }
/* the tune on the wall: each note a bubble under its juice's tap, rising as high as the note is (the lead's: a ring
 * that widens); the wall's own slow bubbles and the floor take the chord's colour and breathe on the beat */
static void jw_tune_draw(jw_t *jw, const mm_ctx_t *c, const mm_api_t *a, uint32_t tm)
{
    static const uint8_t COL[6] = {2, 2, 2, 0, 1, 3}, DRUM[3][2] = {{40, 5}, {120, 4}, {230, 2}};   /* kick low and big, snare, hat high and tiny */
    uint32_t now = jw_now_q8(a), p = a->tune_pos(), ch = MMT_CHORD(p), bt = now / (JW_BEAT << 8);
    int32_t k, beat = a->beat(48), sp = a->nudge_level(MMN_SPARK), op = a->nudge_level(MMN_OPEN);
    const mm_col_t *th = JW_TH(c);
    if (p) {
        for (k = 0; k < 6; k++)
            if (jw_new(a, (int)k, &jw->seen[k])) jw_bub(jw, jw->seen[k], COL[k], k < 3 ? DRUM[k][0] : a->tune_height(k), k < 3 ? DRUM[k][1] : k == MMT_LEAD ? 0x80 : k == MMT_BASS ? 6 : 3);
    } else if (bt != jw->beat_seen) jw_bub(jw, bt * (JW_BEAT << 8), (int)(bt & 3u), 60 + (int32_t)(a->hash(bt) & 127u), 4);
    jw->beat_seen = bt;
    a->alpha(36 + op / 6 + beat / 16); a->rect(0, JW_FLOOR + 5, 240, 240 - JW_FLOOR - 5, JW_COL[ch]); jw_side_rect(c, a, JW_FLOOR + 5, 240 - JW_FLOOR - 5, JW_COL[ch]);
    for (k = 0; k < 10; k++) {                   /* the cellar wall: slow bubbles of the four juices */
        int32_t q = (int32_t)((tm / 14u + (uint32_t)k * 97u) % 260u);
        a->alpha(26 + beat / 16); a->disc(12 + (k * 53) % 220 + (jw_tsin(a, tm, 9, k * 7000) >> 12), 250 - q, 3 + k % 4 + beat / 100, JW_COL[(k + ch) % 4]);
    }
    for (k = 0; k < JW_NB; k++) {
        uint32_t ag = now - jw->bub[k].w;
        int32_t q, x, y, r = jw->bub[k].r;
        if (!r || ag >= 144u << 8) continue;     /* (a beat and a half each) */
        q = (int32_t)(ag / 144u);
        x = JW_X(jw->bub[k].col) + (int32_t)(((jw->bub[k].w >> 8) * 5u + (uint32_t)r * 3u) % 15u) - 7;
        y = JW_FLOOR - 6 - (30 + jw->bub[k].h * 100 / 256) * (65536 - (256 - q) * (256 - q)) / 65536;
        a->alpha((256 - q) * 170 / 256);
        if (r & 0x80) { a->circ(x, y, 2 + q * 7 / 256, JW_COL[3]); a->circ(x, y, 1 + q * 7 / 256, JW_COL[3]); }
        else a->disc(x, y, r, JW_COL[jw->bub[k].col]);
    }
    for (k = 0; k < sp / 36; k++) {              /* MMN_SPARK: glints on the wall, others each sixteenth */
        uint32_t h = a->hash((uint32_t)k * 77u + now / (JW_STEP << 8));
        int32_t x = 8 + (int32_t)(h % 224u), y = 66 + (int32_t)((h >> 8) % 130u);
        a->alpha(90 + sp / 2); a->rect(x - 2, y, 5, 1, th[MMC_TEXT]); a->rect(x, y - 2, 1, 5, th[MMC_TEXT]);
    }
    a->alpha(256);
}
static void juice_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    jw_t *jw = st;
    uint32_t tm = (uint32_t)a->fw(MMW_GAME_MS, 0, 0);
    int32_t k, i, slosh = jw_max(jw_max(a->tune_env(MMT_KICK, 48), a->beat(48) / 2), jw->shake > 0 ? 256 : 0), hush = a->nudge_level(MMN_HUSH);
    int32_t e = jw_live(a) ? a->tune_env(MMT_BASS, 96) : a->beat(96), hikey = -1;
    const mm_col_t *th = JW_TH(c);
#if AC_WINTER
    int wn = WN_ON(a);
#endif
    for (k = 0; k < MM_NKEY; k++) if (c->kdown >> k & 1u) hikey = k;   /* (the highest key pressed this frame: ac_base.h in.hikey) */
    a->rect(MM_VX0(c), 0, MM_VX1(c) - MM_VX0(c), 240, th[MMC_BG]);
    jw_tune_draw(jw, c, a, tm);
#if AC_WINTER
    if (wn) { a->alpha(70); wm_snow(a, tm, 77u, 16, 0, 240, 24, JW_FLOOR - 2, 9, 1, WNC_ICE); a->alpha(256); }   /* (snow, slow and faint, behind it all) */
#endif
    a->hline(0, 240, 16, th[MMC_RIM]);           /* the main pipe the four tanks hang from; each bass note a gulp along it */
    if (e) { a->alpha(e); a->rect((256 - e) * 236 / 256, 14, 9, 5, JW_COL[0]); a->alpha(256); }
    /* what the hands are doing to the tune, between the drops and the score: open (a ring), a hush (a rest), a sparkle */
    if ((i = a->nudge_level(MMN_OPEN)) > 0) { a->alpha(i); a->circ(112, 8, 4, th[MMC_TEXT]); a->circ(112, 8, 2, th[MMC_TEXT]); }
    if (hush) { a->alpha(jw_min(256, hush * 5)); a->rect(123, 6, 11, 4, th[MMC_TEXT]); a->hline(121, 136, 12, th[MMC_TEXT]); }
    if ((i = a->nudge_level(MMN_SPARK)) > 0) { a->alpha(i); a->rect(142, 8, 9, 1, th[MMC_TEXT]); a->rect(146, 4, 1, 9, th[MMC_TEXT]); a->rect(144, 6, 5, 5, th[MMC_PAD]); }
    a->alpha(256);
    juice_sides(c, a, tm);
#if AC_WINTER
    if (wn) { jw_wn_sides(c, a, tm, JW_FLOOR); jw_wn_pipe(c, a, 16, JW_X(0), 60, 4, 24, 5); }   /* (snow on the main pipe, icicles under it) */
#endif
    for (k = 0; k < 4; k++) {
        int32_t x = JW_X(k), v = jw->valve[k], top = JW_FLOOR, pe = jw_env(a, (int)k), lv = a->nudge_level(JW_NUDGE[k]), tz = 0;
        mm_col_t col = JW_COL[k];
        char nm[2];
        nm[0] = (char)('1' + k); nm[1] = 0;
        a->rect(x - 1, 16, 3, 6, th[MMC_RIM]);
        a->alpha((70 + (jw_tsin(a, tm, 18, k * 15000) >> 9)) * (256 - hush / 2) / 256 + pe / 4); a->disc(x, 36, 24 + pe / 64, col);   /* its glow, with its part of the tune */
        if (lv) { a->alpha(lv); a->arc(x, 39, 26, 23, 32768, 65536, col, lv >= JW_MORE); }   /* leaned on: a halo over it, thick from JW_MORE */
        a->alpha(256);
        a->ell(x, 40, 21, 18, th[MMC_BG], 1); a->rect(x - 21, 40, 43, 9, th[MMC_BG]);   /* the tank: a cap of glass, juice in it, lifted as its part sounds */
        a->alpha(190); a->ell(x, 40, 19, 12 + pe * 3 / 256, col, 1); a->rect(x - 19, 40, 39, 7, col); a->alpha(256);
        a->arc(x, 40, 21, 18, 32768, 65536, th[MMC_TEXT], 0); a->line(x - 21, 40, x - 21, 48, th[MMC_TEXT]); a->line(x + 21, 40, x + 21, 48, th[MMC_TEXT]); a->hline(x - 21, x + 22, 48, th[MMC_TEXT]);
        a->textc(x + 1, 33, nm, th[MMC_BG], 2);
        a->rect(x - 3, 49, 7, 11, th[MMC_PANEL]); a->box(x - 3, 49, 7, 11, th[MMC_TEXT]);   /* the tap, and how far it is open */
#if AC_WINTER
        if (wn) {                                /* snow on the tank's lid; the tap a candy cane's red and white */
            wm_drift(a, x - 10, x + 11, 23, 2, (uint32_t)k, WNC_SNOW);
            for (i = 0; i < 3; i++) a->hline(x - 2, x + 3, 51 + i * 3, WNC_RED);
        }
#endif
        /* (touch: the tank and its tap pulled down to open it, a click every 10 px, pushed up to close; under it, its bay
           and the keys drawn there are its colour's key: a glass put down, served as it is let go, held while another
           bay is tapped to move it) */
        a->touch(x - 24, 18, 48, 44, JW_TCH_ENC, JW_TCHE(MME_KNOB1 + k, 10, 7));
        while (tz < MM_NKEY - 1 && c->zone[tz] != k) tz++;   /* (its colour's first key: touch.h tch_zone_key) */
        a->touch(x - 27, 62, 54, JW_FLOOR + 26 - 62, JW_TCH_KEY, (c->zone[tz] == k ? tz : 0) | JW_TCHK_ONLY);
        for (i = 0; i < 3; i++) a->rect(x + 8 + i * 5, 52, 3, 6, i < v ? col : th[MMC_MUTE]);
        if (jw->has[k]) top = JW_FLOOR - 1 - jw_min(JW_CAP * JW_UPX + 3, jw_total(&jw->g[k]) * JW_UPX >> 8);
        if (v) {                                 /* the stream */
            int32_t w = v + 1, y;
            for (y = 60; y < top; y += 4) a->rect(x - w / 2 + ((jw_tsin(a, tm, 90, y * 900) > 9000) ? 1 : 0), y, w, jw_min(4, top - y), col);
            a->alpha(150); a->disc(x, top, 3 + v + (int32_t)((tm / 60u) & 1u), col); a->alpha(256);
        }
        if (jw->puddle[k] > 0) { a->alpha(200); a->ell(x, JW_FLOOR, 4 + jw->puddle[k] / 22, 2, col, 1); a->alpha(256); }
        if (jw->has[k]) {
            jw_glass_draw(a, x, JW_FLOOR, 13, &jw->g[k], th[MMC_TEXT]);
#if AC_WINTER
            if (wn && jw->g[k].n) jw_wn_steam(a, x, JW_FLOOR - JW_CAP * JW_UPX - 6, tm, (uint32_t)k * 5u, 170);   /* (a warm drink in a cold room) */
#endif
            if (jw->g[k].n && top < JW_FLOOR - 3 && slosh > 60) {   /* the kick (or a shake): the juice slops to one side, the other each beat */
                i = (int32_t)((jw_now_q8(a) / (JW_BEAT << 8) + (uint32_t)k) & 1u);
                a->rect(x - 12 + i * 13, top - 1 - slosh / 128, 12, 1 + slosh / 128, JW_COL[jw->g[k].c[jw->g[k].n - 1]]);
                a->rect(x + 1 - i * 13, top, 12, 1 + slosh / 128, th[MMC_BG]);
            }
        } else { a->alpha(70); a->box(x - 13, JW_FLOOR - 4, 27, 4, th[MMC_MUTE]); a->alpha(256); }   /* where a glass goes */
        if (jw->splash[k] > 0)
            for (i = 0; i < 7; i++) {
                int32_t an = 34000 + i * 4700, r = (500 - jw->splash[k]) * 30 / 500 + 4;
                a->alpha(jw->splash[k] * 256 / 500); a->rect(x + ((r * jw_cos(a, an)) >> 14), JW_FLOOR - 6 + ((r * a->sin(an)) >> 14), 3, 3, col);
            }
        a->alpha(256);
        a->rect(x - 24, JW_FLOOR + 10, 49, 3, jw->has[k] ? col : th[MMC_MUTE]);   /* the keys under this tap */
        for (i = 0; i < 7; i++) a->rect(x - 24 + i * 7, JW_FLOOR + 15, 6, 9, (c->keys && jw_zone(c, hikey < 0 ? 0 : (int)hikey) == k) ? col : th[MMC_PANEL]);
        for (i = 0; i < 7; i++) a->box(x - 24 + i * 7, JW_FLOOR + 15, 6, 9, jw->has[k] ? col : th[MMC_MUTE]);
    }
    a->hline(0, 240, JW_FLOOR + 1, th[MMC_RIM]); a->hline(0, 240, JW_FLOOR + 4, th[MMC_MUTE]);
    jw_side_rect(c, a, JW_FLOOR + 1, 1, th[MMC_RIM]); jw_side_rect(c, a, JW_FLOOR + 4, 1, th[MMC_MUTE]);   /* (the floor on to the edges) */
#if AC_WINTER
    if (wn) jw_wn_lights(c, a, JW_FLOOR + 6, 1, tm, 3u);   /* (fairy lights along the counter's edge) */
#endif
    for (i = 0; i < JW_NTK; i++)                 /* the tickets: the drink as it should stand in the glass */
        if (jw->tk[i].on) {
            int32_t x = 60 + i * 60, left = jw->tk[i].t * 256 / jw->tk[i].life, sway = jw_tsin(a, tm, 14, i * 20000) >> 13;
            int32_t f = jw_clamp((jw->tk[i].life - jw->tk[i].t) * 256 / 700, 0, 256);
            jw_glass_t g;
            x -= (x + 20) * (256 - f) / 256 * (256 - f) / 256;   /* (a new order comes along the pipe from the left) */
            g.n = jw->tk[i].n;
            for (k = 0; k < g.n; k++) { g.c[k] = jw->tk[i].c[k]; g.v[k] = (int32_t)jw->tk[i].u[k] << 7; }
            if (left < 64 && (tm / 160u) & 1u) a->alpha(120);
            a->line(x, 16, x + sway, 74, th[MMC_MUTE]);   /* (the glass on it is the one under the taps: same width, same marks) */
            a->rect(x - 17 + sway, 74, 35, 66, th[MMC_PANEL]); a->box(x - 17 + sway, 74, 35, 66, left < 64 ? th[MMC_CAP0] : th[MMC_TEXT]);
#if AC_WINTER
            if (wn) { wm_drift(a, x - 17 + sway, x + 18 + sway, 73, 2, (uint32_t)i, WNC_SNOW); wm_holly(a, x + sway, 71); }   /* (snow on the ticket's top edge, holly where it hangs) */
#endif
            a->rect(x - 15 + sway, 77, 31 * left / 256, 3, left < 64 ? th[MMC_CAP0] : left < 128 ? th[MMC_ZONE0] : JW_COL[2]);
            jw_glass_draw(a, x + sway, 135, 13, &g, th[MMC_TEXT]);
            if (jw->tk[i].x > 1) { char xs[3]; xs[0] = 'x'; xs[1] = (char)('0' + jw->tk[i].x); xs[2] = 0; a->textc(x + sway + 1, 84, xs, th[MMC_PAD], 1); }   /* (wanted more than once) */
            a->alpha(256);
        }
    if (jw->out_t > 0) {                         /* a glass on its way out: up and off if it was right, dropped if not */
        int32_t q = 500 - jw->out_t;
        a->alpha(jw->out_t * 256 / 500);
        jw_glass_draw(a, jw->out_x, JW_FLOOR + (jw->out_ok ? -q * 40 / 500 : q * 30 / 500), 13, &jw->out, jw->out_ok ? th[MMC_PAD] : th[MMC_CAP0]);
        a->alpha(256);
    }
    i = (int32_t)a->fw(MMW_J_FLASH, 0, 0);       /* (a drop lost: the screen flashes, whatever word is up since) */
    if (i > 0) { a->alpha(i * 110 / 300); a->rect(0, 0, 240, 240, th[MMC_CAP0]); jw_side_rect(c, a, 0, 240, th[MMC_CAP0]); a->alpha(256); }
    if (c->state == MM_PLAY && (int32_t)tm < 1900)   /* the start: ORDER UP!, from off the screen */
        a->say_box(jw_word(c, JW_ORDERUP), 112, jw_min(jw_min(256, (int32_t)tm * 256 / 200), (1900 - (int32_t)tm) * 256 / 300), tm);
    k = jw_hint_bay(jw, c);
    if (k >= 0) {                                /* a hint: what to do, and where */
        char b[120];
        const char *src = jw_word(c, jw->hs == 0 ? JW_H_KEY : jw->hs == 1 ? JW_H_KNOB : JW_H_SERVE);
        int32_t n = 0, sc = a->ts(1, 2), h, y = 146, al = jw_min(256, (jw->ht - 5000) * 256 / 250), x = JW_X(k), bob = jw_abs(jw_tsin(a, tm, 50, 0)) * 4 >> 14;
        for (; *src && n < 118; src++) b[n++] = *src == '#' ? (char)('1' + k) : *src;   /* (#: the knob's number) */
        b[n] = 0;
        while (sc > 1 && jw_block_h(a, 216, b, sc) > 2 * JW_TLH(sc)) sc--;
        h = jw_block_h(a, 216, b, sc) + 10;
        a->alpha(al);
        a->rect(8, y, 224, h, th[MMC_PANEL]); a->box(8, y, 224, h, th[MMC_PAD]);
        a->block(12, y + 5, 216, b, th[MMC_TEXT], sc, 1);
        a->alpha(al * (140 + jw_pulse(a, tm, 700) * 116 / 256) / 256);
        if (jw->hs == 1) {                       /* the tap to open: a ring round it, an arrow up to it */
            a->circ(x, 40, 27, th[MMC_PAD]); a->circ(x, 40, 28, th[MMC_PAD]);
            a->line2(x, y - 4 - bob, x, 74 - bob, th[MMC_PAD]); a->line2(x, 70 - bob, x - 4, 76 - bob, th[MMC_PAD]); a->line2(x, 70 - bob, x + 4, 76 - bob, th[MMC_PAD]);
        } else {                                 /* the keys under it: a box round them, an arrow down to them */
            a->box(x - 27, JW_FLOOR + 8, 55, 28, th[MMC_PAD]); a->box(x - 26, JW_FLOOR + 9, 53, 26, th[MMC_PAD]);
            a->line2(x, y + h + 2 + bob, x, JW_FLOOR - 2 + bob, th[MMC_PAD]); a->line2(x, JW_FLOOR + 2 + bob, x - 4, JW_FLOOR - 4 + bob, th[MMC_PAD]); a->line2(x, JW_FLOOR + 2 + bob, x + 4, JW_FLOOR - 4 + bob, th[MMC_PAD]);
        }
        a->alpha(256);
    }
}

/* ---------------------------------------------------------------- HOME: its lesson (as ac_mtutor.h drew it), after its
 * opening. Each step is shown, then waits for the player to do it: a key under tap 1, a glass; KNOB 1 pours it to the
 * ticket's line, then closes; the same keys serve; hold one and press under tap 2: it moves. Its scenes play at half
 * their own timings (the most to read of the three) */
#define JW_SLIDE 80                              /* the hands come in from the sides, and go out (ac_tutor.h TU_SLIDE) */
static int32_t jl_in(int32_t u) { return u < 300 ? JW_SLIDE * (300 - u) / 300 * (300 - u) / 300 : 0; }   /* a hand coming in */
static int32_t jl_out(int32_t u, int32_t ms) { return u > ms - 300 ? JW_SLIDE * (u - ms + 300) / 300 * (u - ms + 300) / 300 : 0; }
static int32_t jl_ramp(int32_t u, int32_t lo, int32_t hi) { return jw_ease(jw_clamp((u - lo) * 256 / jw_max(1, hi - lo), 0, 256)); }
static int32_t jl_press(int32_t age)             /* a thumb on a key, how far down 0..256 at age ms (ac_tutor.h tu_press) */
{
    if (age < -220 || age >= 420) return 0;
    if (age < 0) { int32_t e = (age + 220) * 256 / 220; return e * e / 256; }
    if (age < 150) return 256;
    return 256 - (age - 150) * 256 / 270;
}
static const uint8_t JL_SHARP[MM_NKEY] = {0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0};   /* (ac_base.h KEY_IS_SHARP) */
static int jl_bit(int k)                         /* a key of the 27 -> its bit as the drawn FM-1 counts them (mm_hand_t's a) */
{
    int i, n = 0;
    for (i = 0; i < k; i++) if (JL_SHARP[i] == JL_SHARP[k]) n++;
    return JL_SHARP[k] ? 16 + n : n;
}
static uint32_t jl_zone_keys(const mm_ctx_t *c, int z) { uint32_t m = 0; int k; for (k = 0; k < MM_NKEY; k++) if (jw_zone(c, k) == z) m |= 1u << k; return m; }
static uint32_t jl_zone_bits(const mm_ctx_t *c, int z) { uint32_t m = 0; int k; for (k = 0; k < MM_NKEY; k++) if (jw_zone(c, k) == z) m |= 1u << jl_bit(k); return m; }
static const uint8_t JL_OLD[4] = {0, 1, 3, 4};   /* each step's scene (the second pours to the ticket's line) */
static const uint16_t JL_MS[4] = {4800, 7200, 4800, 7600};   /* each step's demo, ms (its scene's own timings, twice as long) */
#define MJ_HAS l->v[0]                           /* a glass under tap 1, and ms since it came */
#define MJ_POP l->v[1]
#define MJ_FILL l->v[2]                          /* what is in it (Q8 parts), tap 1's valve (0..3) */
#define MJ_VALVE l->v[3]
#define MJ_SERVE l->v[4]                         /* ms since it was served, or moved (-1: not yet) */
#define MJ_MOVE l->v[5]
#define MJ_TOL (JW_Q8(1) / 3)                    /* the ticket's line: a little over or under is fine */
/* the lesson's own RAM: how far into the opening (JO_END: done) */
typedef struct { int32_t op; } jl_t;
#define JO_B 5500                                /* the back room */
#define JO_END 8800
static void jl_start(void *ls, mm_ctx_t *c, const mm_api_t *a)
{
    mm_lesson_t *l = c->les;
    int32_t s = JL_OLD[l->step];                 /* (the steps by their scenes: 0 glass, 1 pour, 3 serve, 4 move) */
    (void)ls; (void)a;
    MJ_HAS = s > 0; MJ_POP = 1000; MJ_FILL = s == 3 ? JW_Q8(3) : 0; MJ_VALVE = 0; MJ_SERVE = MJ_MOVE = -1;
    l->goal = s == 1 ? 256 : 1;                  /* (pouring: the mark fills with the glass) */
}
static void jl_live(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    mm_lesson_t *l = c->les;
    int32_t s = JL_OLD[l->step], k;
    uint32_t z0 = jl_zone_keys(c, 0), z1 = jl_zone_keys(c, 1);
    (void)ls;
    MJ_POP += dt;
    if (MJ_SERVE >= 0) MJ_SERVE += dt;
    if (MJ_MOVE >= 0) MJ_MOVE += dt;
    MJ_FILL = jw_min(JW_Q8(JW_CAP), MJ_FILL + MJ_VALVE * dt * 256 / 2100);   /* the tap pours (a part in 0.7 s, wide open) */
    if (l->phase != MML_TRY) return;
    if (c->kdown) {
        for (k = MM_NKEY - 1; k > 0 && !(c->kdown >> k & 1u); k--) ;
        l->ev = 0; l->evk = k;
        a->snd(a->key_note(k) + 12, 0, 300, MM_TRI, 2200, 4, 120);
    }
    if (c->enc[MME_KNOB1] && s == 1) {           /* KNOB 1: tap 1 opens and closes */
        int32_t v = jw_clamp(MJ_VALVE + c->enc[MME_KNOB1], 0, 3);
        l->kev = 0;
        if (v != MJ_VALVE) { MJ_VALVE = v; a->snd(48 + v * 5, 0, 90, MM_SQUARE, 1300, 1, 60); }
    }
    switch (s) {
    case 0:                                      /* a key under tap 1: a glass */
        if (c->kdown & z0) { MJ_HAS = 1; MJ_POP = 0; l->prog = 1; a->snd(90, 0, 160, MM_SINE, 1800, 1, 160); }
        break;
    case 1:                                      /* KNOB 1 pours, to the ticket's line, and closes the tap */
        if (MJ_VALVE == 0 && MJ_FILL > JW_Q8(3) + MJ_TOL) {   /* too much: a new glass (sour) */
            a->snd(41, 0, 260, MM_SAW, 2400, 2, 20); MJ_FILL = 0; MJ_POP = 0;
        }
        l->prog = MJ_VALVE == 0 && jw_abs(MJ_FILL - JW_Q8(3)) <= MJ_TOL ? 256 : jw_min(255, MJ_FILL * 255 / JW_Q8(3));
        break;
    case 3:                                      /* the same keys again: served */
        if ((c->kdown & z0) && MJ_SERVE < 0) { MJ_SERVE = 0; l->prog = 1; a->chime(1); }
        break;
    default:                                     /* hold a key under tap 1 and press under tap 2: it moves */
        if ((c->kdown & z1) && (c->keys & z0) && MJ_MOVE < 0) { MJ_MOVE = 0; l->prog = 1; a->snd(90, 0, 160, MM_SINE, 1800, 1, 160); }
    }
}
/* the demos' moments that sound (WATCH only): {step, ms at the scene's pace, what: 4 a glass, 5 served, 0 a low key} */
static void jl_tick(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    static const int16_t EV[4][3] = {{0, 700, 4}, {2, 700, 5}, {3, 200, 4}, {3, 1500, 0}};
    const mm_lesson_t *l = c->les;
    int k;
    (void)ls; (void)dt;
    if (l->phase != MML_WATCH) return;
    for (k = 0; k < 4; k++) {
        if (EV[k][0] != l->step || !MM_AT(l, EV[k][1] * 2)) continue;
        if (EV[k][2] == 0) a->snd(a->key_note(4) + 12, 0, 500, MM_TRI, 2800, 5, 180);
        else if (EV[k][2] == 4) a->snd(90, 0, 160, MM_SINE, 1800, 1, 160);
        else a->chime(1);
    }
}
/* the opening: where the tickets come from. Before its lesson, the front of the shop, the whole screen: a rock comes to
 * the counter, a drink in a speech bubble (the very drink of the lesson's ticket). Rock, the barista in a paper hat,
 * presses the button on the till; the order comes out of it as a ticket, onto the line, and the ticket slides along it
 * through the hatch to the back room. The front slides away: the back room is the lesson's scene, the ticket coming on
 * along its line from the left (the way it went out) to hang where the game hangs them, and a voice from off the screen
 * says DELIVER THIS ORDER!. Then the lesson, as ever. PLAY skips it */
static int jl_opening(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    jl_t *j = ls;
    mm_lesson_t *l = c->les;
    int32_t p = j->op;
    if (p >= JO_END) return 0;
    if (c->bdown >> MMB_PLAY & 1u) { j->op = JO_END; a->ui(79); }
    else j->op += dt;
#define JO_AT(ms) (p < (ms) && j->op >= (ms))
    if (JO_AT(2900)) { a->snd(84, 0, 60, MM_SQUARE, 1300, 1, 0); a->snd(91, 60, 90, MM_SQUARE, 1300, 1, 0); }   /* the till's button */
    if (JO_AT(3700)) { a->snd(79, 0, 120, MM_SQUARE, 1400, 2, 120); a->snd(86, 90, 200, MM_SQUARE, 1400, 2, 120); }   /* a bell: an order */
    if (JO_AT(4200)) a->snd(96, 0, 500, 4, 300, 40, 60);   /* along the line (4: noise) */
    if (JO_AT(6100)) { a->snd(67, 0, 90, MM_TRI, 2000, 2, 80); a->snd(72, 100, 90, MM_TRI, 2000, 2, 80); a->snd(76, 200, 160, MM_TRI, 2000, 2, 80); }   /* the voice */
#undef JO_AT
    l->pt = 300; l->prev = 299;                  /* (the back room holds the first step's start; done, the first demo goes on from there) */
    if (j->op < JO_END) a->fw(MMW_LEDS, 0, (intptr_t)(1u << MMB_PLAY));
    return 1;
}
/* the front of the shop at op, moved ox to the side */
static void jo_front(const mm_ctx_t *c, const mm_api_t *a, int32_t t, int32_t ox, uint32_t tm)
{
    const mm_col_t *th = JW_TH(c);
    int32_t k, cx, bx = 60 + ox, by = 120, hop = 0, rail = 22, tkx, tky, ba;
    jw_glass_t g;
#if AC_WINTER
    int wn = WN_ON(a);
#endif
    g.n = 1; g.c[0] = 0; g.v[0] = JW_Q8(3);
    a->rect(0, 0, 240, 240, th[MMC_BG]);
    for (k = 0; k < 8; k++) { a->alpha(24); a->disc(ox + 15 + k * 31, 40 + (k * 37) % 70, 3 + k % 3, JW_COL[k % 4]); }   /* the wall */
    a->alpha(256);
#if AC_WINTER
    if (wn) {                                    /* a window on the winter night: snow falling, snow on its sill */
        int32_t wx = ox + 142, wy = 34, ww = 56, wh = 46;
        a->rect(wx, wy, ww, wh, MM_RGB(14, 28, 64));
        wm_snow(a, tm, 91u, 16, wx + 1, wx + ww - 1, wy + 1, wy + wh - 1, 14, 0, WNC_SNOW);
        wm_drift(a, wx + 1, wx + ww - 1, wy + wh - 2, 3, 4u, WNC_SNOW);
        a->box(wx, wy, ww, wh, th[MMC_RIM]); a->rect(wx + ww / 2, wy, 1, wh, th[MMC_RIM]); a->hline(wx, wx + ww, wy + wh / 2, th[MMC_RIM]);
        wm_drift(a, wx - 2, wx + ww + 2, wy - 1, 2, 9u, WNC_SNOW);
        wm_holly(a, ox + 16 + a->textw("JUICE WORKS", 1), 9);
    }
#endif
    a->text(ox + 6, 6, "JUICE WORKS", th[MMC_CAP2], 1);
    a->hline(ox + 96, ox + 240, rail, th[MMC_RIM]); a->hline(ox + 96, ox + 240, rail + 1, th[MMC_MUTE]);   /* the line, to the hatch */
    a->rect(ox + 222, rail - 8, 18, 92, th[MMC_PANEL]); a->box(ox + 222, rail - 8, 19, 92, th[MMC_RIM]);   /* the hatch to the back room */
    a->alpha(90); a->text(ox + 226, rail + 30, "\xE2\x99\xAA", th[MMC_MUTE], 1); a->alpha(256);
#if AC_WINTER
    if (wn) { wm_lights(a, ox + 96, rail + 2, ox + 221, rail + 2, 5, 9, tm, 1u); wm_wreath(a, ox + 231, rail + 60, 6, tm); }   /* (lights under the line, a wreath on the hatch) */
#endif
    /* Rock, the barista, behind the counter: a paper hat; a hop onto the till's button */
    if (t >= 2500 && t < 3000) hop = a->sin(jw_clamp((t - 2500) * 256 / 500, 0, 256) * 128) * 12 >> 14;
    a->rock(bx, by - hop, 860, 0, (tm % 3100u) < 150u ? 30 : 256);
    {
        int32_t hy = by - hop - 36, xy[8];       /* (the brim down in the moss, the hat on the hair) */
        xy[0] = bx - 20; xy[1] = hy + 3; xy[2] = bx + 20; xy[3] = hy + 3; xy[4] = bx + 13; xy[5] = hy - 12; xy[6] = bx - 13; xy[7] = hy - 12;
        a->poly(xy, 4, th[MMC_TEXT]); a->hline(bx - 20, bx + 21, hy + 2, th[MMC_CAP2]); a->hline(bx - 20, bx + 21, hy + 1, th[MMC_CAP2]); a->hline(bx - 20, bx + 21, hy, th[MMC_CAP2]);
    }
    /* the counter, the till on it: its screen lights as the button goes down, with the drink on it */
    a->rect(0, 150, 240, 90, th[MMC_PANEL]); a->hline(0, 240, 150, th[MMC_RIM]); a->hline(0, 240, 152, th[MMC_MUTE]);
    jw_side_rect(c, a, 150, 90, th[MMC_PANEL]); jw_side_rect(c, a, 150, 1, th[MMC_RIM]); jw_side_rect(c, a, 152, 1, th[MMC_MUTE]);   /* (the counter on to the edges) */
#if AC_WINTER
    if (wn) jw_wn_lights(c, a, 154, 3, tm, 2u);   /* (fairy lights along the counter) */
#endif
    cx = 124 + ox;
    a->rect(cx - 18, 116, 37, 26, th[MMC_BG]); a->box(cx - 18, 116, 37, 26, th[MMC_TEXT]); a->rect(cx - 3, 142, 7, 8, th[MMC_RIM]);
    ba = t >= 2900 && t < 4200 ? 256 : 0;
    if (ba) { a->alpha(120); a->rect(cx - 16, 118, 33, 22, th[MMC_CAP2]); a->alpha(256); a->rect(cx - 5, 122, 11, 3, JW_COL[0]); a->rect(cx - 5, 127, 11, 3, JW_COL[0]); a->rect(cx - 5, 132, 11, 3, JW_COL[0]); }
    a->disc(cx - 34, 146, 4, t >= 2900 && t < 3200 ? th[MMC_PAD] : th[MMC_CAP0]); a->circ(cx - 34, 146, 4, th[MMC_TEXT]);   /* the button */
    if (t >= 2900 && t < 3200) { a->alpha(256 - (t - 2900) * 256 / 300); a->circ(cx - 34, 146, 7 + (t - 2900) / 40, th[MMC_PAD]); a->alpha(256); }
    /* the ticket: up out of the till, onto the line, along it and through the hatch */
    if (t >= 3200 && t < 5000) {                 /* (through the hatch by 5000: gone) */
        int32_t f = jw_clamp((t - 3200) * 256 / 500, 0, 256), s = jw_clamp((t - 4200) * 256 / 800, 0, 256);
        tkx = cx + (262 - 124) * jw_ease(s) / 256; tky = 112 - (112 - 80) * jw_ease(f) / 256;
        a->alpha(jw_min(256, f * 2));
        a->line(tkx, rail, tkx, tky - 58, th[MMC_MUTE]);
        a->rect(tkx - 11, tky - 58, 23, 58, th[MMC_PANEL]); a->box(tkx - 11, tky - 58, 23, 58, th[MMC_TEXT]);
        jw_glass_draw(a, tkx, tky - 6, 8, &g, th[MMC_TEXT]);
        a->alpha(256);
        a->rect(ox + 222, rail - 8, 18, 92, th[MMC_PANEL]); a->box(ox + 222, rail - 8, 19, 92, th[MMC_RIM]);   /* (it goes in behind the hatch's frame) */
        if (tkx > ox + 222) { a->alpha(90); a->rect(ox + 223, rail - 7, 17, 90, th[MMC_BG]); a->alpha(256); }
    }
    /* the one who orders, in front of the counter, and the drink wanted, in a bubble (it goes once the till has it) */
    {
        int32_t in = jw_clamp(t * 256 / 900, 0, 256), x = ox + 184 + (110 * (256 - jw_ease(in)) >> 8), y = 204, hp = 0;
        if (t >= 3700 && t < 4100) hp = a->sin((t - 3700) * 256 / 400 * 128) * 8 >> 14;   /* pleased */
        a->rock_as(x, y - hp, 1000, (256 - in) * 90, (tm % 2700u) < 150u ? 30 : 256, th[MMC_CAP4], th[MMC_TEXT], 1,
                   jw_thc(a, MMC_TH_MOSS), jw_thc(a, MMC_TH_EYE), jw_thc(a, MMC_TH_PUPIL));
        if (t >= 900 && t < 3600) {
            int32_t al = jw_min(256, (t - 900) * 256 / 250), by0 = 58, xy[6];
            if (t > 3200) al = (3600 - t) * 256 / 400;
            a->alpha(al);
            xy[0] = x - 12; xy[1] = by0 + 50; xy[2] = x + 4; xy[3] = by0 + 56; xy[4] = x - 4; xy[5] = y - 48; a->poly(xy, 3, th[MMC_TEXT]);   /* a speech bubble */
            a->ell(x, by0 + 30, 36, 34, th[MMC_TEXT], 0); a->ell(x, by0 + 30, 34, 32, th[MMC_BG], 0);
            xy[0] = x - 9; xy[1] = by0 + 52; xy[2] = x + 2; xy[3] = by0 + 56; xy[4] = x - 4; xy[5] = y - 52; a->poly(xy, 3, th[MMC_BG]);
            jw_glass_draw(a, x, by0 + 50, 8, &g, th[MMC_TEXT]);
            a->alpha(256);
        }
    }
}
static void jl_tank(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int k, int valve)
{
    const mm_col_t *th = JW_TH(c);
    mm_col_t col = JW_COL[k];
    char nm[2];
    int32_t i;
    nm[0] = (char)('1' + k); nm[1] = 0;
    a->alpha(60); a->disc(x, 12, 16, col); a->alpha(256);
    a->ell(x, 14, 13, 10, th[MMC_BG], 1); a->rect(x - 13, 14, 27, 6, th[MMC_BG]);
    a->alpha(190); a->ell(x, 14, 11, 8, col, 1); a->rect(x - 11, 14, 23, 4, col); a->alpha(256);
    a->arc(x, 14, 13, 10, 32768, 65536, th[MMC_TEXT], 0); a->line(x - 13, 14, x - 13, 20, th[MMC_TEXT]); a->line(x + 13, 14, x + 13, 20, th[MMC_TEXT]); a->hline(x - 13, x + 14, 20, th[MMC_TEXT]);
    a->textc(x + 1, 9, nm, th[MMC_BG], 1);
    a->rect(x - 2, 21, 5, 5, th[MMC_PANEL]); a->box(x - 2, 21, 5, 5, th[MMC_TEXT]);
#if AC_WINTER
    if (WN_ON(a)) a->hline(x - 1, x + 2, 23, WNC_RED);   /* (the tap a candy cane's red and white) */
#endif
    for (i = 0; i < 3; i++) a->rect(x + 6 + i * 4, 22, 2, 4, i < valve ? col : th[MMC_MUTE]);
}
/* its picture now: the opening's front (the whole page), or the step's scene at the scene's own pace (u / 2) */
static int jl_scene(void *ls, mm_ctx_t *c, const mm_api_t *a, mm_scene_t *sc)
{
    static const int32_t BX[2] = {84, 156};
    const jl_t *j = ls;
    mm_lesson_t *l = c->les;
    const mm_col_t *th = JW_TH(c);
    int lv = l->phase == MML_TRY || l->phase == MML_DONE;
    int32_t step = JL_OLD[l->step], u = sc->u / 2, floor = 76, n = 0, k, valve = 0, gx = BX[0], has = 1, gy = floor, galp = 256, tkdx = 0;
    uint32_t tm = (uint32_t)a->fw(MMW_PAGE_MS, 0, 0);
    jw_glass_t g, tk;
    if (j->op < JO_B) {                          /* the opening's front, sliding away to the back room: the whole page */
        a->clip(MM_VX0(c), 0, MM_VX1(c), 240);
        jo_front(c, a, j->op, -240 * jw_ease(jw_clamp((j->op - 5000) * 256 / 500, 0, 256)) / 256, tm);
        return 1;
    }
    if (j->op < JO_END) {                        /* the ticket comes on through the hatch: in from the left, the way it went
                                                    out of the front, along to its place */
        int32_t f = jw_clamp((j->op - JO_B) * 256 / 900, 0, 256);
        tkdx = -250 * (256 - f) / 256 * (256 - f) / 256;
    }
    g.n = 0; tk.n = 1; tk.c[0] = 0; tk.v[0] = JW_Q8(3);
    /* the glass: none, then one; filling; full to the ticket's line; served; a new one moved over */
    if (step == 0) has = u >= 700;
    else if (step == 1) {
        valve = u < 300 ? 0 : u < 450 ? 1 : u < 600 ? 2 : u < 2700 ? 3 : u < 2850 ? 2 : u < 3000 ? 1 : 0;
        if (u > 700) { g.n = 1; g.c[0] = 0; g.v[0] = JW_Q8(3) * jw_min(2000, u - 700) / 2000; }
    } else if (step == 2) { g.n = 1; g.c[0] = 0; g.v[0] = JW_Q8(3); }
    else if (step == 3) {
        g.n = 1; g.c[0] = 0; g.v[0] = JW_Q8(3);
        if (u >= 700) { int32_t q = jw_min(500, u - 700); gy = floor - q * 40 / 500; galp = 256 - q * 256 / 500; }
    } else {
        has = u >= 200;
        if (u >= 1500) gx = BX[0] + (BX[1] - BX[0]) * jl_ramp(u, 1500, 1900) / 256;
    }
    if (lv) {                                    /* your turn: the player's glass */
        int32_t q;
        has = MJ_HAS; valve = MJ_VALVE; g.n = MJ_FILL > 0; g.c[0] = 0; g.v[0] = MJ_FILL; gy = floor; galp = 256; gx = BX[0];
        if (step == 3 && MJ_SERVE >= 0) { q = jw_min(500, MJ_SERVE); gy = floor - q * 40 / 500; galp = 256 - q * 256 / 500; }
        if (step == 4 && MJ_MOVE >= 0) gx = BX[0] + (BX[1] - BX[0]) * jl_ramp(MJ_MOVE, 0, 400) / 256;
        u = step == 3 ? (MJ_SERVE >= 0 ? 700 + MJ_SERVE : 0) : 1000;   /* (the ticket, GOOD: as the demo's, from the serve) */
    }
#if AC_WINTER
    if (WN_ON(a)) { a->alpha(70); wm_snow(a, tm, 9u, 12, 0, 240, 6, floor, 8, 1, WNC_ICE); a->alpha(256); }   /* (snow, slow and faint, behind it all) */
#endif
    a->hline(0, 240, 3, th[MMC_RIM]); jw_side_rect(c, a, 3, 1, th[MMC_RIM]);
    for (k = 0; k < 2; k++) { a->rect(BX[k] - 1, 3, 3, 3, th[MMC_RIM]); jl_tank(c, a, BX[k], (int)k, k == 0 ? (int)valve : 0); }
#if AC_WINTER
    if (WN_ON(a)) { jw_wn_pipe(c, a, 3, BX[0], BX[1] - BX[0], 2, 14, 3); wm_holly(a, 14, 70); }   /* (snow on the pipe, icicles, holly in a corner) */
#endif
    if (valve) {                                 /* the stream, down to the glass */
        int32_t top = floor - 1 - (has ? jw_total(&g) * JW_UPX / 256 : 0), y;
        for (y = 26; y < top; y += 4) a->rect(BX[0] - (valve + 1) / 2 + ((jw_tsin(a, tm, 90, y * 900) > 9000) ? 1 : 0), y, valve + 1, jw_min(4, top - y), JW_COL[0]);
    }
    a->hline(0, 240, floor + 1, th[MMC_RIM]); jw_side_rect(c, a, floor + 1, 1, th[MMC_RIM]);
    for (k = 0; k < 2; k++) if (!(has && jw_abs(gx - BX[k]) < 4)) { a->alpha(70); a->box(BX[k] - 9, floor - 3, 19, 3, th[MMC_MUTE]); a->alpha(256); }
    if (has) {
        int32_t pop = lv ? jl_ramp(MJ_POP, 0, 200) : step == 0 ? jl_ramp(u, 700, 900) : step == 4 ? jl_ramp(u, 200, 400) : 256;
        a->alpha(galp * pop / 256); jw_glass_draw(a, gx, gy, 8, &g, step == 2 ? th[MMC_PAD] : th[MMC_TEXT]); a->alpha(256);
    }
    if (step < 3 || (step == 3 && u < 1200)) {   /* the ticket: three parts of the pink */
        int32_t tx = 214 + tkdx, hl = (step == 1 || step == 2) && jw_pulse(a, tm, 700) > 128;
        a->alpha(step == 3 ? 256 - jw_min(256, jw_max(0, u - 700) * 256 / 500) : 256);
        a->line(tx, 3, tx, 10, th[MMC_MUTE]);
        a->rect(tx - 11, 10, 23, 58, th[MMC_PANEL]); a->box(tx - 11, 10, 23, 58, hl ? th[MMC_PAD] : th[MMC_TEXT]);
#if AC_WINTER
        if (WN_ON(a)) wm_drift(a, tx - 11, tx + 12, 9, 2, 2u, WNC_SNOW);   /* (snow on the ticket's top edge) */
#endif
        jw_glass_draw(a, tx, 62, 8, &tk, th[MMC_TEXT]);   /* (the same glass as the one being filled) */
        a->alpha(256);
        if (step == 1 || step == 2) {            /* the glass and the ticket: the same line */
            int32_t ly = floor - 1 - 3 * JW_UPX, ty = 61 - 3 * JW_UPX, x;
            for (x = gx + 11; x < tx - 13; x += 4) a->px(x, ly + (ty - ly) * (x - gx - 11) / (tx - 24 - gx), th[MMC_PAD]);
        }
    }
    if (step == 3 && u >= 700 && u < 1700) { a->alpha(256 - jw_max(0, u - 1300) * 256 / 400); a->fit(120, 44 - (u - 700) / 60, 120, (const char *)a->fw(MMW_TEXT, MMS_GOOD, 0), th[MMC_PAD], 2); a->alpha(256); }
    if (lv) {                                    /* your turn: no hands; the keys under tap 1 lit (and tap 2's while one is held) */
        sc->lit = jl_zone_bits(c, 0) | (step == 4 && (c->keys & jl_zone_keys(c, 0)) ? jl_zone_bits(c, 1) : 0u);
        sc->glow = step == 1 ? 1u << MMK_K1 : 0u;
        sc->n = 0;
        return 0;
    }
    /* the hands: the left thumb under tap 1 (keys 0-3); the right hand on KNOB 1; at the end the right thumb under tap 2 */
    sc->hand[n].kind = MMH_THUMB; sc->hand[n].a = 2; sc->hand[n].side = -1;
    sc->hand[n].f = step == 0 ? jl_press(u - 700) : step == 3 ? jl_press(u - 700) : step == 4 ? (u < 600 ? jl_press(u - 600) : u < 2600 ? 256 : jl_press(u - 2600 + 150)) : 0;
    sc->hand[n].sl = step == 0 ? jl_in(u) : step == 4 ? jl_out(u, JL_MS[3] / 2) : 0; n++;
    if (step == 0) a->press(2, u, 700);
    if (step == 3) a->press(2, u, 700);
    if (step == 4 && u >= 600 && u < 2600) a->press(2, u, u - 100);   /* (held: down 100 ms all the while) */
    if (step >= 1 && step <= 3) {
        sc->hand[n].kind = MMH_PINCH; sc->hand[n].a = MMK_K1; sc->hand[n].side = 1; sc->hand[n].f = step == 1 && ((u > 300 && u < 650) || (u > 2700 && u < 3050));
        sc->hand[n].sl = step == 1 ? jl_in(u) : step == 3 ? jl_out(u, JL_MS[2] / 2) : 0; n++;
    }
    if (step == 4) {
        sc->hand[n].kind = MMH_THUMB; sc->hand[n].a = 5; sc->hand[n].side = 1; sc->hand[n].f = jl_press(u - 1500); sc->hand[n].sl = jw_max(jl_in(u - 700), jl_out(u, JL_MS[3] / 2)); n++;
        a->press(5, u, 1500);
    }
    sc->lit = step == 4 && u >= 600 ? 0xFFu : 0x0Fu;
    sc->n = n;
    return 0;
}
/* drawn over the page: in the opening's back room, the voice from off the screen */
static void jl_over(void *ls, mm_ctx_t *c, const mm_api_t *a)
{
    const jl_t *j = ls;
    int32_t t = j->op - JO_B - 600;
    (void)c;
    if (j->op < JO_END && t > 0) a->say_box((const char *)a->fw(MMW_TEXT, MMS_DELIVER, 0), 108, jw_min(256, t * 256 / 200), (uint32_t)a->fw(MMW_PAGE_MS, 0, 0));
}
static const mm_tutor_t JW_LESSON = {
    4, 0, {0, 0}, sizeof(jl_t), 0,               /* four steps, each for the player to do */
    {4800, 7200, 4800, 7600},
    {JW_W1, 0, JW_W2, JW_W2B, JW_W3, 0, JW_W4, 0},
    0, jl_opening, jl_tick, 0, jl_start, jl_live, jl_scene, jl_over,
};

/* its sign on the cabinet (the firmware draws the three's own cabinets; this is for a page that shows the sign): a tank,
 * its tap dripping into a glass half full */
static const uint8_t JW_SIGN[32] = {
    0x07, 0xE0, 0x08, 0x10, 0x08, 0x10, 0x07, 0xE0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x80, 0x00, 0x00,
    0x00, 0x80, 0x20, 0x04, 0x20, 0x04, 0x2F, 0xF4, 0x2F, 0xF4, 0x2F, 0xF4, 0x1F, 0xF8, 0x00, 0x00,
};

MM_MACHINE(juice) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(jw_t), 1, 101, 0, 0,   /* (101: the winter skin's file of version 1, docs/WINTER.md: an FM-1 that
                                                    holds main's takes this one as newer, and says so on its card) */
#else
    MM_MAGIC, MM_API, sizeof(jw_t), 1, 1, 0, 0,
#endif
    2, 5, 25, MMF_SIDES | MMF_MODES | MMF_TUTOR, /* its colour (the third), five drops, a ticket every 25 points */
    "JUICE WORKS", JW_HELP, JW_SIGN,
    juice_start, juice_tick, juice_draw,
    &JW_LESSON,
};
