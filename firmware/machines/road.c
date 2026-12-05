/* SPDX-License-Identifier: GPL-3.0-only */
/* CRYSTAL ROAD: MYSTIC RUN turned to face the player: the land of the run seen along a road, the song coming down it as
 * crystals, and Rock on a line of light, leaping to wherever on the keyboard a key is pressed. The keys play the song's
 * melody (one written for each tune, MELODY in ac_music.h; the player's own song: the notes kept at the dish): the
 * tune's lead rests, its arpeggio steps back, a note caught rings out in the melody's voice, a note missed is a sour
 * one. A mode cuts the 16 steps of the keyboard's ladder into lanes: PEBBLE 4 (JUICE WORKS' key groups and colours, one
 * note a beat, misses cost nothing), ROCK 8 (a half beat, five hearts), CRYSTAL 16 (every note). The first song played to
 * its end opens ROCK and CRYSTAL. Every song keeps a best score and one to three crystals in each mode.
 *
 * Machine number 0, the first of the three the firmware carried itself until 2026-12-03 (docs/MACHINES.md, "Machine
 * numbers"): now a loaded machine (MM_API 3), the same game, picture, sounds, cards and lesson as it was in ac_mach.h and
 * ac_mtutor.h. The browser's game and the tests compile this very file in (ac_slots.h, MM_TWINS); the FM-1 runs it from
 * its ledge's slot.
 *
 * Moved, not changed: every number, colour, sound and timing is the built-in one's. The songs are never in this file:
 * the jukebox's tunes, the player's own (YOUR SONG) and the lesson's FIRST LIGHT stay the firmware's, and the machine
 * reaches them through a->fw (MMW_CHART builds the chart of the song the firmware plays, MMW_NOTE_AT and the voices
 * sound its notes). What it keeps is the firmware's too, where the save always kept it: each song's best in each mode
 * and its crystals (MMW_ROAD_SAVE), the mode last chosen (MMW_MODE), ROCK and CRYSTAL opened (MMW_MODES_OPEN). It draws
 * its own cards before and after a song (MMF_CARD: the song, its tempo, the modes with their crystals, the best) and
 * its own score and hearts. HOME is its lesson (four steps, the words in the seven languages the firmware had them in). */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#if defined AC_TEST_SCENE && !defined MM_MODULE
#define RD_TEST 1                                /* (the host's tests: the lines they read, as the built-in one printed them) */
#endif

static int32_t rd_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t rd_max(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t rd_abs(int32_t a) { return a < 0 ? -a : a; }
static int32_t rd_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t rd_cos(const mm_api_t *a, int32_t t) { return a->sin(t + 16384); }
static int32_t rd_ease(int32_t t)                /* 0..256 -> 0..256, slow at both ends (ac_base.h ease8) */
{
    t = rd_clamp(t, 0, 256);
    return t < 128 ? (2 * t * t) >> 8 : 256 - ((2 * (256 - t) * (256 - t)) >> 8);
}
static int32_t rd_pulse(const mm_api_t *a, uint32_t ms, uint32_t period)   /* 0..256, a slow sine (ac_base.h ipulse) */
{
    return 128 + (a->sin((int32_t)((ms % period) * 65536u / period)) >> 7);
}
static int32_t rd_fdiv(int32_t a, int32_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
#define RD_TH(i) ((mm_col_t)a->fw(MMW_THEME, (i), 0))   /* a colour of the player's look (ac_art.h look_t) */
#define RD_COL(i) (c->col[i])
#define RD_TLH(s) ((s) * 8)                      /* a line's height at scale s (ac_base.h TLH) */
#define RD_SONGS 6                               /* the jukebox's tunes, YOUR SONG first (ac_music.h JUKE_N) */
#define RD_CHART_MAX 512                         /* (ac_music.h MUS_CHART_MAX) */
static const uint8_t RD_PEN[5] = {0, 2, 4, 7, 9};   /* the pentatonic steps (ac_music.h SC_PEN) */
static const uint8_t RD_SHARP[MM_NKEY] = {0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0};   /* (KEY_IS_SHARP) */
static const char *const RD_MODE[3] = {"PEBBLE", "ROCK", "CRYSTAL"};
/* its words, a language each (0: the English one): the lesson's lines (ac_text.h T_ROAD_1..4, a line a step as
 * ac_mtutor.h split them) and, all together, how it is played */
static const char *const RD_W1[7] = {"WHEN A CRYSTAL REACHES THE LINE", "ERREICHT EIN KRISTALL DIE LINIE", "N\xC3\x85R EN KRYSTAL N\xC3\x85R LINJEN", "QUAND UN CRISTAL ATTEINT LA LIGNE", "CUANDO UN CRISTAL LLEGA A LA L\xC3\x8DNEA", "KR\xC4\xB0STAL \xC3\x87\xC4\xB0ZG\xC4\xB0YE GEL\xC4\xB0NCE", "ALS EEN KRISTAL DE LIJN BEREIKT"};
static const char *const RD_W1B[7] = {"PRESS A KEY THAT LIGHTS UP", "DR\xC3\x9C" "CKE EINE TASTE, DIE LEUCHTET", "TRYK P\xC3\x85 EN TANGENT, DER LYSER", "APPUIE SUR UNE TOUCHE ALLUM\xC3\x89" "E", "PULSA UNA TECLA ENCENDIDA", "YANAN B\xC4\xB0R TU\xC5\x9E" "A BAS", "DRUK OP EEN TOETS DIE OPLICHT"};
static const char *const RD_W2[7] = {"THE ROAD IS THE KEYBOARD", "DIE STRASSE IST DIE TASTATUR", "VEJEN ER KLAVIATUREN", "LA ROUTE EST LE CLAVIER", "EL CAMINO ES EL TECLADO", "YOL KLAVYED\xC4\xB0R", "DE WEG IS HET TOETSENBORD"};
static const char *const RD_W2B[7] = {"LOW NOTES LEFT, HIGH NOTES RIGHT", "TIEFE T\xC3\x96NE LINKS, HOHE RECHTS", "DYBE TONER TIL VENSTRE, H\xC3\x98JE TIL H\xC3\x98JRE", "GRAVES \xC3\x80 GAUCHE, AIGUS \xC3\x80 DROITE", "GRAVES A LA IZQUIERDA, AGUDOS A LA DERECHA", "PES NOTALAR SOLDA, T\xC4\xB0Z NOTALAR SA\xC4\x9E" "DA", "LAGE NOTEN LINKS, HOGE RECHTS"};
static const char *const RD_W3[7] = {"A CRYSTAL MISSED LEAVES A HOLE IN THE SONG", "EIN VERPASSTER KRISTALL L\xC3\x84SST EIN LOCH IM LIED", "EN MISTET KRYSTAL GIVER ET HUL I SANGEN", "UN CRISTAL MANQU\xC3\x89 LAISSE UN TROU DANS LA CHANSON", "UN CRISTAL PERDIDO DEJA UN HUECO EN LA CANCI\xC3\x93N", "KA\xC3\x87" "AN KR\xC4\xB0STAL \xC5\x9E" "ARKIDA B\xC4\xB0R BO\xC5\x9ELUK BIRAKIR", "EEN GEMIST KRISTAL LAAT EEN GAT IN HET LIEDJE"};
static const char *const RD_W4[7] = {"KNOB 1: DIFFICULTY\nALGO KNOB: CHOOSE SONG", "KNOB 1: SCHWIERIGKEIT\nALGO-KNOPF: LIED W\xC3\x84HLEN", "KNOB 1: SV\xC3\x86RHEDSGRAD\nALGO-KNAP: V\xC3\x86LG SANG", "KNOB 1 : DIFFICULT\xC3\x89\nBOUTON ALGO : CHOISIR LA CHANSON", "KNOB 1: DIFICULTAD\nMANDO ALGO: ELIGE CANCI\xC3\x93N", "KNOB 1: ZORLUK\nALGO D\xC3\x9C\xC4\x9EMES\xC4\xB0: \xC5\x9E" "ARKI SE\xC3\x87", "KNOB 1: MOEILIJKHEID\nALGO-KNOP: KIES EEN LIEDJE"};
static const char *const RD_HELP[7] = {"WHEN A CRYSTAL REACHES THE LINE\nPRESS A KEY THAT LIGHTS UP\nTHE ROAD IS THE KEYBOARD\nLOW NOTES LEFT, HIGH NOTES RIGHT\nA CRYSTAL MISSED LEAVES A HOLE IN THE SONG\nKNOB 1: DIFFICULTY\nALGO KNOB: CHOOSE SONG", "ERREICHT EIN KRISTALL DIE LINIE\nDR\xC3\x9C" "CKE EINE TASTE, DIE LEUCHTET\nDIE STRASSE IST DIE TASTATUR\nTIEFE T\xC3\x96NE LINKS, HOHE RECHTS\nEIN VERPASSTER KRISTALL L\xC3\x84SST EIN LOCH IM LIED\nKNOB 1: SCHWIERIGKEIT\nALGO-KNOPF: LIED W\xC3\x84HLEN", "N\xC3\x85R EN KRYSTAL N\xC3\x85R LINJEN\nTRYK P\xC3\x85 EN TANGENT, DER LYSER\nVEJEN ER KLAVIATUREN\nDYBE TONER TIL VENSTRE, H\xC3\x98JE TIL H\xC3\x98JRE\nEN MISTET KRYSTAL GIVER ET HUL I SANGEN\nKNOB 1: SV\xC3\x86RHEDSGRAD\nALGO-KNAP: V\xC3\x86LG SANG", "QUAND UN CRISTAL ATTEINT LA LIGNE\nAPPUIE SUR UNE TOUCHE ALLUM\xC3\x89" "E\nLA ROUTE EST LE CLAVIER\nGRAVES \xC3\x80 GAUCHE, AIGUS \xC3\x80 DROITE\nUN CRISTAL MANQU\xC3\x89 LAISSE UN TROU DANS LA CHANSON\nKNOB 1 : DIFFICULT\xC3\x89\nBOUTON ALGO : CHOISIR LA CHANSON", "CUANDO UN CRISTAL LLEGA A LA L\xC3\x8DNEA\nPULSA UNA TECLA ENCENDIDA\nEL CAMINO ES EL TECLADO\nGRAVES A LA IZQUIERDA, AGUDOS A LA DERECHA\nUN CRISTAL PERDIDO DEJA UN HUECO EN LA CANCI\xC3\x93N\nKNOB 1: DIFICULTAD\nMANDO ALGO: ELIGE CANCI\xC3\x93N", "KR\xC4\xB0STAL \xC3\x87\xC4\xB0ZG\xC4\xB0YE GEL\xC4\xB0NCE\nYANAN B\xC4\xB0R TU\xC5\x9E" "A BAS\nYOL KLAVYED\xC4\xB0R\nPES NOTALAR SOLDA, T\xC4\xB0Z NOTALAR SA\xC4\x9E" "DA\nKA\xC3\x87" "AN KR\xC4\xB0STAL \xC5\x9E" "ARKIDA B\xC4\xB0R BO\xC5\x9ELUK BIRAKIR\nKNOB 1: ZORLUK\nALGO D\xC3\x9C\xC4\x9EMES\xC4\xB0: \xC5\x9E" "ARKI SE\xC3\x87", "ALS EEN KRISTAL DE LIJN BEREIKT\nDRUK OP EEN TOETS DIE OPLICHT\nDE WEG IS HET TOETSENBORD\nLAGE NOTEN LINKS, HOGE RECHTS\nEEN GEMIST KRISTAL LAAT EEN GAT IN HET LIEDJE\nKNOB 1: MOEILIJKHEID\nALGO-KNOP: KIES EEN LIEDJE"};
/* the firmware's texts it shows, by MMW_ROAD_TEXT's number */
enum { RT_NEWMODES, RT_NEWBEST, RT_PLAY_AGAIN, RT_SONG, RT_BEST, RT_MODE, RT_RECFIRST, RT_PLAY_START, RT_GAMEOVER, RT_PERFECT, RT_GOOD };
#define RD_TR(i) ((const char *)a->fw(MMW_ROAD_TEXT, (i), 0))
/* touch places (web/emu/touch_places.h; a button in an argument is mm.h's MMB_, a knob MME_) */
enum { RD_TCH_NONE, RD_TCH_BTN, RD_TCH_KEY, RD_TCH_ENC, RD_TCH_LINE, RD_TCH_SWIPE, RD_TCH_ROLL, RD_TCH_ROAD };
#define RD_TCHE(enc, px, fl) ((uint32_t)(enc) | (uint32_t)(px) << 4 | (uint32_t)(fl) << 12)
#define RD_TCHE_NEG 2u
#define RD_TCHE_ONE 4u
#define RD_TCHE_TAP 8u
#define RD_TCHL(id, sel, menc, denc, ok, fl) ((uint32_t)(id) | (uint32_t)((sel) ? 1 : 0) << 8 | (uint32_t)(menc) << 9 | (uint32_t)(denc) << 12 | (uint32_t)(ok) << 15 | (uint32_t)(fl) << 19)
#define RD_NOENC 7
#define RD_NOBTN 15
#define RD_TCH_IF(cond, kind) ((cond) ? (kind) : RD_TCH_NONE)

#define RG_YH 84                                 /* the horizon */
#define RG_YS 190                                /* the line of light: where a crystal is played */
#define RG_LOOK 384                              /* a crystal is seen four beats ahead */
#define RG_HW 116                                /* half the road's width at the line */
#define RG_KB 208                                /* the top of the keyboard drawn at the foot */
#define RG_PERFECT 9                             /* ticks either side: PERFECT (MYSTIC RUN's own figure) */
/* how close a key must be to its note (ticks either side, 96 a beat): wide in PEBBLE, kind in ROCK. A note caught early
 * still sounds on its beat (the game waits for it); only PERFECT is celebrated */
static const uint8_t RG_LANES[3] = {4, 8, 16}, RG_GROUP[3] = {4, 2, 1}, RG_WIN[3] = {40, 30, 22}, RG_HEART[3] = {0, 8, 16};
static const mm_col_t RG_ZONE[4] = {MM_RGB(255, 214, 40), MM_RGB(255, 255, 255), MM_RGB(40, 224, 96), MM_RGB(48, 112, 255)};

typedef struct {
    uint8_t init;                                /* walked up to: the card's first frame has set it up */
    uint8_t mode;                                /* the mode chosen (the firmware keeps it: MMW_MODE) */
    uint8_t state;                               /* the frame's state as this machine last set it (MM_TITLE ..) */
    uint8_t st[RD_CHART_MAX];                    /* each note of the song: 0 to come, 1 PERFECT, 2 GOOD, 3 missed */
    uint32_t t0, track;                          /* the tick of the song's step 0; the tune */
    int32_t L, total, hits, done_s, pause_at, rock_x0, rock_x1, rock_t, judge_t, judge_x;
    uint8_t judge_perf, cleared, unlocked, newbest, gems, playing, played;   /* played: the mode of the song just over */
    int32_t perf_t, perf_x, pstreak;             /* the last PERFECT: when, where, how many in a row */
    uint8_t perf_lane, card_track;
    int32_t swap_t, swap_dir;                    /* the start card: when the song last changed, and which way */
    uint8_t demo_track, demo_mode;               /* what the start card's demo plays (255: nothing yet) */
    uint8_t practice;                            /* after a song: a key touched, the song plays again to practise with */
    int32_t combo;                               /* notes caught in a row (the frame's mc.combo, as the game counted it) */
    uint32_t held;                               /* the ticks the game was held, as last seen (MMW_HELD): more, it was held */
    struct { int32_t t, x; uint8_t lane; } bur[6];
    uint8_t nbur;
    int16_t lane_x[16];
    uint32_t lane_keys[16];
} rd_t;

/* ---------------------------------------------------------------- the firmware's, by number */
static uint32_t rd_clock(const mm_api_t *a) { return (uint32_t)a->fw(MMW_CLOCK, 0, 0); }   /* tr_now_q8() */
static int32_t rd_tm(const mm_api_t *a) { return (int32_t)a->fw(MMW_GAME_MS, 0, 0); }      /* mc.t */
static const uint8_t *rd_chart(const mm_api_t *a) { return (const uint8_t *)a->fw(MMW_CHART_PTR, 0, 0); }
static int32_t rd_chart_n(const mm_api_t *a) { return (int32_t)a->fw(MMW_CHART_N, 0, 0); }
static uint32_t rd_track_now(const mm_api_t *a) { return (uint32_t)a->fw(MMW_TUNE, 0, 0) & 255u; }   /* mus_track % JUKE_N */
static int rd_juke_on(const mm_api_t *a) { return (int)((uint32_t)a->fw(MMW_TUNE, 0, 0) >> 8 & 1u); }
static int32_t rd_open(const mm_api_t *a) { return (int32_t)a->fw(MMW_MODES_OPEN, 0, 0); }
static void rd_solo(const mm_api_t *a, int32_t n) { a->fw(MMW_SOLO, n, 0); }
static int32_t rd_demo(const mm_api_t *a) { return (int32_t)a->fw(MMW_DEMO, -1, 0); }
static void rd_set_demo(const mm_api_t *a, int32_t on) { a->fw(MMW_DEMO, on, 0); }
static void rd_set_step0(const mm_api_t *a, uint32_t s) { a->fw(MMW_STEP0, (intptr_t)s, 0); }
static uint32_t rd_step0(const mm_api_t *a) { return (uint32_t)a->fw(MMW_STEP0, -1, 0); }
static int rd_take_n(const mm_api_t *a) { return (int)a->fw(MMW_TAKE_N, 0, 0); }
static void rd_mel(const mm_api_t *a, int32_t note, int32_t vol, int32_t delay)   /* the melody's voice (mus_mel_voice) */
{
    int32_t v[3];
    v[0] = note; v[1] = vol; v[2] = delay;
    a->fw(MMW_MEL, (intptr_t)v, 0);
}
static void rd_sfx_ex(const mm_api_t *a, int32_t note, int32_t dur, int32_t wave, int32_t vol, int32_t att, int32_t send, int32_t sweep)
{
    int32_t v[10];
    v[0] = note; v[1] = 0; v[2] = dur; v[3] = wave; v[4] = vol; v[5] = att; v[6] = send; v[7] = 0; v[8] = 0; v[9] = sweep;
    a->fw(MMW_SFX_EX, (intptr_t)v, 0);
}
static void rd_num(const mm_api_t *a, char *b, int32_t v) { a->fw(MMW_NUM, (intptr_t)b, v); }
static void rd_side_rect(const mm_ctx_t *c, const mm_api_t *a, int32_t y, int32_t h, mm_col_t col)   /* (SIDE_RECT) */
{
    if (!c->mx) return;
    a->rect(MM_VX0(c), y, c->mx, h, col); a->rect(240, y, c->mx, h, col);
}
static const char *rd_song_name(const mm_api_t *a, uint32_t t) { return (const char *)a->fw(MMW_SONG_NAME, (intptr_t)(t % RD_SONGS), 0); }
static uint32_t rd_bpm(const mm_api_t *a, uint32_t t) { return (uint32_t)a->fw(MMW_SONG_BPM, (intptr_t)(t % RD_SONGS), 0); }
/* CRYSTAL ROAD's songs go slowest first: OPAL TIDE, SPORE DRIFT, ... ROLL ON (YOUR SONG where its tempo puts it) */
static int32_t rd_song_pos(const mm_api_t *a, uint32_t t)
{
    uint32_t k; int32_t n = 0;
    t %= RD_SONGS;
    for (k = 0; k < RD_SONGS; k++) if (rd_bpm(a, k) < rd_bpm(a, t) || (rd_bpm(a, k) == rd_bpm(a, t) && k < t)) n++;
    return n;
}
/* each song its own colour and its own road: so it is clear which tune is playing before a word is read */
static const uint8_t RG_SCOL[RD_SONGS] = {9, 3, 0, 4, 1, 2};   /* (9: the light of the dish, th->pad) */
static mm_col_t rd_song_col(const mm_ctx_t *c, uint32_t t) { t %= RD_SONGS; return RG_SCOL[t] > 4 ? c->col[MMC_PAD] : c->col[MMC_CAP0 + RG_SCOL[t]]; }

/* ---------------------------------------------------------------- the keyboard and its lanes */
static int rg_key_lane(const mm_ctx_t *c, int k, int L) { return L == 4 ? c->zone[k] : (k * 15 / 26) * L / 16; }   /* (four: the keyboard's colours) */
/* where key k sits on a strip 240 px wide: the 16 keys of the bottom row 15 px apart, the 11 of the top row between */
static int32_t rg_key_x(int k)
{
    int i, w = 0;
    for (i = 0; i < k; i++) if (!RD_SHARP[i]) w++;
    return RD_SHARP[k] ? w * 15 : w * 15 + 7;
}
static mm_col_t rg_col(int lane, int L) { return RG_ZONE[lane * 4 / L]; }
static void rg_lanes(rd_t *gh, const mm_ctx_t *c, int L)   /* each lane's keys and the middle of them */
{
    int i, k;
    gh->L = L;
    for (i = 0; i < L; i++) {
        int32_t lo = 999, hi = -1;
        gh->lane_keys[i] = 0;
        for (k = 0; k < MM_NKEY; k++)
            if (rg_key_lane(c, k, L) == i) { gh->lane_keys[i] |= 1u << k; lo = rd_min(lo, rg_key_x(k)); hi = rd_max(hi, rg_key_x(k)); }
        gh->lane_x[i] = (int16_t)((lo + hi) / 2);
    }
}
static int rg_lane_at(const rd_t *gh, const uint8_t *ch, int32_t s) { return (ch[s] - 1) * gh->L / 16; }
static int32_t rg_now(const rd_t *gh, const mm_api_t *a) { return (int32_t)((rd_clock(a) >> 8) - gh->t0); }
static int32_t rg_end_tick(const mm_api_t *a) { return rd_chart_n(a) * 24 + 32; }

/* the road's perspective. u: across it (-256..256 edge to edge); z: 0 at the horizon .. 256 at the line (more: past) */
static void rg_proj(int32_t u, int32_t z, int32_t *x, int32_t *y, int32_t *s)
{
    int32_t p;
    z = rd_clamp(z, 0, 330);
    p = (z * z / 256 * 3 + z) / 4;               /* far things crawl, near things rush */
    *y = RG_YH + (RG_YS - RG_YH) * p / 256;
    *x = 120 + u * (12 + (RG_HW - 12) * p / 256) / 256;
    *s = 44 + 212 * p / 256;
}
static int32_t rg_lane_u(const rd_t *gh, int lane) { return (gh->lane_x[lane] - 120) * 256 / RG_HW; }
#if AC_WINTER
/* ---------------------------------------------------------------- the winter skin (docs/WINTER.md): a winter night's
 * run. Only drawn, and only with a winter look on (WN_ON); nothing here is read by the game, the alpha is put back as it
 * was found, and every place on the stage is the same at any margin of the wide picture */
typedef void (*rd_wproj_t)(int32_t u, int32_t z, int32_t *x, int32_t *y, int32_t *s);
static int32_t rd_wa(const mm_api_t *a) { return (int32_t)a->fw(MMW_ALPHA, 0, 0); }
/* northern lights: a curtain swaying over the hills, green below, blue above, from x0 to x1 */
static void rd_w_aurora(const mm_api_t *a, int32_t x0, int32_t x1, int32_t y0, uint32_t tm)
{
    int32_t x, a0 = rd_wa(a), t = (int32_t)(tm & 0xFFFFFu);
    for (x = rd_fdiv(x0, 4) * 4; x < x1; x += 4) {
        int32_t yc = y0 + (a->sin(x * 260 + t * 9) >> 11) + (a->sin(x * 610 - t * 5) >> 12);
        int32_t h = 8 + ((a->sin(x * 410 + t * 7) + 16384) >> 12), br = 10 + ((a->sin(x * 150 - t * 4) + 16384) >> 10);
        a->alpha(br * a0 / 256); a->rect(x, yc, 4, h, WNC_GREEN);
        a->alpha(br * a0 / 512); a->rect(x, yc - 7, 4, 7, WNC_BLUE); a->rect(x, yc + h, 4, 3, WNC_GREEN);
    }
    a->alpha(a0);
}
/* small pines all along the horizon (none where the crystals come over it) */
static void rd_w_horizon(const mm_api_t *a, int32_t yh, int fill)
{
    int32_t i, xy[6], a0 = rd_wa(a);
    for (i = 0; i < 14; i++) {
        int32_t x = 4 + (int32_t)(a->hash((uint32_t)i * 5u + 400u) % 232u), h = 5 + (int32_t)(a->hash((uint32_t)i * 5u + 401u) % 7u);
        if (x > 100 && x < 140) continue;
        xy[0] = x - h * 2 / 5; xy[1] = yh; xy[2] = x + h * 2 / 5; xy[3] = yh; xy[4] = x; xy[5] = yh - h;
        a->alpha(a0 * 200 / 256);
        if (fill) a->poly(xy, 3, WNC_PINE); else a->polyline(xy, 3, 1, WNC_GREEN);
        a->px(x, yh - h, WNC_SNOW);
    }
    a->alpha(a0);
}
/* the road of packed snow and ice between its edges, and a bank of snow along each edge, its top lumpy; pr: the road's
 * projection (the game's, or the lesson's small one) */
static void rd_w_road(const mm_api_t *a, rd_wproj_t pr, int fill, int surface)
{
    int32_t xy[8], s, side, k, px = 0, py = 0, x, y, a0 = rd_wa(a);
    if (surface) {
        pr(-256, 0, &xy[0], &xy[1], &s); pr(256, 0, &xy[2], &xy[3], &s); pr(256, 330, &xy[4], &xy[5], &s); pr(-256, 330, &xy[6], &xy[7], &s);
        a->alpha(a0 * (fill ? 34 : 22) / 256); a->poly(xy, 4, WNC_ICE);
    }
    for (side = -1; side <= 1; side += 2) {
        pr(side * 256, 0, &xy[0], &xy[1], &s); pr(side * 256, 330, &xy[2], &xy[3], &s); pr(side * 340, 330, &xy[4], &xy[5], &s); pr(side * 300, 0, &xy[6], &xy[7], &s);
        a->alpha(a0 * (fill ? 170 : 40) / 256); a->poly(xy, 4, fill ? WNC_SNOW : WNC_SHADE);
        a->alpha(a0 * (fill ? 256 : 190) / 256);
        for (k = 0; k <= 12; k++) {              /* the bank's top, a few dots outside the edge, lumpy */
            pr(side * (264 + (int32_t)(a->hash((uint32_t)(k * 2 + side + 600)) % 20u)), k * 26, &x, &y, &s);
            if (k) a->line(px, py, x, y, fill ? WNC_SHADE : WNC_SNOW);
            px = x; py = y;
        }
    }
    a->alpha(a0);
}
/* by the road on the whole beats (the mushrooms keep the half beats): a Christmas tree with its lights, on alternate
 * sides; on each bar's line a candy-cane post either side, on the bank */
static void rd_w_trees(const mm_api_t *a, rd_wproj_t pr, int32_t now, int32_t b0, int32_t look, int32_t th, int32_t zmin, uint32_t tm, int fill)
{
    int32_t b, x, y, s, a0 = rd_wa(a);
    for (b = b0 + 4; b >= b0 - 1; b--) {
        int32_t z = 256 - (b * 96 - now) * 256 / look, side = (b & 1) ? -1 : 1, h;
        if (z < zmin || z > 330) continue;
        a->alpha(a0 * (70 + rd_min(z, 300) / 2) / 256);
        pr(side * 420, z, &x, &y, &s); h = th * s / 256;
        if (h >= 6) wm_tree(a, x, y, h, tm, (uint32_t)b * 7u, fill);
        if (!(b & 3)) {
            h = th * s / 512;
            if (h >= 7) { pr(-284, z, &x, &y, &s); wm_cane(a, x, y, h, -1); pr(284, z, &x, &y, &s); wm_cane(a, x - 1, y, h, 1); }
        }
    }
    a->alpha(a0);
}
/* a crystal coming down, frosted: snow at its foot, and on the beat a glint at its tallest point */
static void rd_w_gem(const mm_api_t *a, int32_t x, int32_t y, int32_t hh, int32_t hw, int wide, int32_t beat)
{
    int32_t r = wide ? hw * 7 / 6 : hw * 3 / 4;
    a->hline(x - r + 1, x + r, y, WNC_SNOW); a->hline(x - r / 2, x + r / 2 + 1, y - 1, WNC_SNOW);
    if (beat > 150) wm_star(a, wide ? x : x - hw * 5 / 12, y - hh, beat > 220 ? 2 : 1, WNC_SNOW);
}
#endif
/* a crystal standing at (x, y), s its size (Q8); wide: a cluster (a lane of many keys); dead: missed */
static void rg_crystal(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int32_t y, int32_t s, mm_col_t col, int32_t beat, int wide, int dead)
{
    int32_t hh = 30 * s / 256, hw = (wide ? 15 : 8) * s / 256, k, xy[6];
    if (hh < 2) { a->px(x, y - 1, col); return; }
    if (!dead) { int32_t a0 = (int32_t)a->fw(MMW_ALPHA, 0, 0); a->alpha(a0 * (50 + beat * 60 / 256) / 256); a->disc(x, y - hh / 2, hh / 2 + 3 + 4 * s / 256, col); a->alpha(a0); }
    for (k = 0; k < (wide ? 3 : 2); k++) {
        int32_t ox = wide ? (k - 1) * hw * 2 / 3 : k * hw / 2 - hw / 4, h2 = k == (wide ? 1 : 0) ? hh : hh * 6 / 10;
        xy[0] = x + ox - hw / 2; xy[1] = y; xy[2] = x + ox + (k - 1) * hw / 6; xy[3] = y - h2; xy[4] = x + ox + hw / 2; xy[5] = y;
        a->poly(xy, 3, dead ? c->col[MMC_PANEL] : col);
        a->polyline(xy, 3, 1, dead ? c->col[MMC_MUTE] : c->col[MMC_TEXT]);
    }
#if AC_WINTER
    if (!dead && hh >= 7 && WN_ON(a)) rd_w_gem(a, x, y, hh, hw, wide, beat);
#endif
}
/* the keyboard at the foot of the screen: the FM-1's two rows as they lie under the hands. A lit key is filled in its
 * lane's colour, a glowing one outlined in it, a held one white */
static void rg_kb(const mm_ctx_t *c, const mm_api_t *a, int32_t y0, uint32_t lit, uint32_t dim, uint32_t down, int L)
{
    int k;
    a->rect(0, y0 - 4, 240, 240 - y0 + 4, c->col[MMC_BG]);
    for (k = 0; k < MM_NKEY; k++) {
        int32_t x = rg_key_x(k), sh = RD_SHARP[k], bx = sh ? x - 4 : x - 6, by = sh ? y0 : y0 + 11, w = sh ? 9 : 13, h = sh ? 9 : 14;
        mm_col_t col = rg_col(rg_key_lane(c, k, L), L);
        a->touch(bx, by, w, h, RD_TCH_KEY, k);    /* (touch: a key, as on the FM-1; stroked along, they play in turn) */
        if (down >> k & 1u) { a->rect(bx, by + 1, w, h, c->col[MMC_TEXT]); continue; }
        if (lit >> k & 1u) { a->rect(bx, by, w, h, col); continue; }
        if (dim >> k & 1u) { a->alpha(70); a->rect(bx, by, w, h, col); a->alpha(256); a->box(bx, by, w, h, col); continue; }
        a->alpha(110); a->box(bx, by, w, h, c->col[MMC_MUTE]); a->alpha(256);
    }
}
/* a grade crystal (of three): earned, filled; not, an outline */
static void rg_gem_draw(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int32_t y, int32_t s, mm_col_t col, int on)
{
    int32_t xy[8];
    xy[0] = x; xy[1] = y - s; xy[2] = x + s * 2 / 3; xy[3] = y; xy[4] = x; xy[5] = y + s; xy[6] = x - s * 2 / 3; xy[7] = y;
    if (on) { a->alpha(70); a->disc(x, y, s + 3, col); a->alpha(256); a->poly(xy, 4, col); a->line(x, y - s, x, y + s, c->col[MMC_TEXT]); }
    else { a->alpha(120); a->polyline(xy, 4, 1, c->col[MMC_MUTE]); a->alpha(256); }
}
static void rg_gems(const mm_ctx_t *c, const mm_api_t *a, int32_t cx, int32_t y, int32_t s, int n, mm_col_t col)
{
    int k;
    for (k = 0; k < 3; k++) rg_gem_draw(c, a, cx + (k - 1) * (s * 2 + 4), y, s, col, k < n);
}
/* what the save keeps for it, the firmware's (each song's best in each mode, its crystals two bits a mode) */
static uint16_t *rd_best(const mm_api_t *a, uint32_t t) { return (uint16_t *)a->fw(MMW_ROAD_SAVE, 0, 0) + (t % RD_SONGS) * 3u; }
static uint8_t *rd_gem(const mm_api_t *a, uint32_t t) { return (uint8_t *)a->fw(MMW_ROAD_SAVE, 1, 0) + t % RD_SONGS; }
static int rg_gems_of(const mm_api_t *a, int t, int m) { return *rd_gem(a, (uint32_t)t) >> (m * 2) & 3; }

/* ---------------------------------------------------------------- playing */
static void rg_demo_stop(rd_t *gh, const mm_api_t *a) { rd_set_demo(a, 0); rd_solo(a, 0); gh->demo_track = 255; }
/* the card's own things when the ledge is walked up to (the frame did these in mach_enter) */
static void rd_init(rd_t *gh, const mm_ctx_t *c, const mm_api_t *a)
{
    if (gh->init) return;
    gh->init = 1; gh->state = c->state;
    gh->mode = (uint8_t)a->fw(MMW_MODE, -1, 0);
    gh->card_track = (uint8_t)rd_track_now(a); gh->swap_t = -10000; gh->demo_track = 255;
    gh->held = (uint32_t)a->fw(MMW_HELD, 0, 0);
#ifdef RD_TEST                                   /* (tests) every song's chart in every mode: how many notes, where */
    {
        uint32_t t, m, i;
        for (t = 0; t < RD_SONGS; t++)
            for (m = 0; m < 3u; m++) {
                int32_t h[16] = {0}, k, tot = (int32_t)a->fw(MMW_CHART, (intptr_t)t, RG_GROUP[m]), n = rd_chart_n(a);
                const uint8_t *ch = rd_chart(a);
                for (i = 0; i < (uint32_t)n; i++) if (ch[i]) h[ch[i] - 1]++;
                printf("chart tune %u %-7s %3d notes:", t, RD_MODE[m], tot);
                for (k = 0; k < 16; k++) printf(" %2d", h[k]);
                printf("\n");
            }
        a->fw(MMW_CHART_N, 0, 1);                /* (mus_chart_n = 0) */
    }
#endif
}
/* a caught note, in the melody's voice, `early` ticks before its beat (it waits for the beat); sour: missed, a note that
 * does not fit */
static void rg_note_sound(rd_t *gh, const mm_ctx_t *c, const mm_api_t *a, int32_t s, int sour, int32_t early)
{
    int32_t p, part, r;
    uint32_t delay = early > 0 ? (uint32_t)early * 60000u / ((c->bpm_q8 >> 8) * 96u) : 0u;
    r = (int32_t)a->fw(MMW_NOTE_AT, (intptr_t)gh->track, s);
    if (!r) return;
    p = r & 255; part = r >> 8 & 255;
    if (sour) { a->snd(p + 1, 0, 260, MM_SAW, 2400, 2, 20); a->snd(p - 6, 0, 260, MM_SQUARE, 1300, 2, 20); return; }
    if (part == 2) a->fw(MMW_TAKE_VOICE, p, (intptr_t)delay); else rd_mel(a, p, 256, (int32_t)delay);
}
static void rg_end(rd_t *gh, mm_ctx_t *c, const mm_api_t *a, int cleared)
{
    int32_t t = (int32_t)(gh->track % RD_SONGS), pct = gh->total ? gh->hits * 100 / gh->total : 0, g, m = gh->mode;
    uint16_t *bs = rd_best(a, (uint32_t)t);
    uint8_t *gm = rd_gem(a, (uint32_t)t);
    rd_solo(a, 0); gh->playing = 0;
    gh->state = MM_OVER; gh->cleared = (uint8_t)cleared; gh->played = gh->mode; gh->unlocked = 0; gh->newbest = 0;
    g = cleared ? (pct >= 95 ? 3 : pct >= 80 ? 2 : pct >= 60 ? 1 : 0) : 0;
    gh->gems = (uint8_t)g;
    if (c->score > bs[m]) { bs[m] = (uint16_t)rd_min(c->score, 65535); gh->newbest = 1; a->keep_changed(); }
    if (g > rg_gems_of(a, t, m)) { *gm = (uint8_t)((*gm & ~(3u << (m * 2))) | (uint32_t)g << (m * 2)); a->keep_changed(); }
    if (cleared && rd_open(a) < 3) { a->fw(MMW_MODES_OPEN, 1, 0); gh->unlocked = 1; a->keep_changed(); }
    if (cleared) { a->chime(1); if (gh->unlocked) a->fw(MMW_WHOOSH, 0, 0); }
    else { a->snd(60, 0, 500, MM_TRI, 3000, 5, 150); a->snd(55, 180, 500, MM_TRI, 3000, 5, 150); a->snd(48, 360, 1200, MM_TRI, 3000, 5, 150); }
    /* the tickets: one for having played, one for every six notes caught in PEBBLE (three in ROCK, two in CRYSTAL), four
     * a crystal, three for reaching the song's end. The card after it, the round done (the firmware's) */
    a->fw(MMW_OVER_OWN, 1 + gh->hits * (m + 1) / 6 + g * 4 + (cleared ? 3 : 0), 0);
}
static void rg_rock_to(rd_t *gh, int32_t x, int32_t now)   /* Rock leaps toward x from wherever he is */
{
    int32_t f = rd_ease(rd_clamp((now - gh->rock_t) * 256 / 16, 0, 256));
    gh->rock_x0 = gh->rock_x0 + (gh->rock_x1 - gh->rock_x0) * f / 256;
    gh->rock_x1 = x; gh->rock_t = now;
}
static void rg_catch(rd_t *gh, mm_ctx_t *c, const mm_api_t *a, const uint8_t *ch, int32_t s, int perfect, int32_t now)
{
    int lane = rg_lane_at(gh, ch, s);
    gh->st[s] = (uint8_t)(perfect ? 1 : 2);
    gh->combo++; gh->hits++;
    c->score += (perfect ? 20 : 10) + rd_min(gh->combo, 20);
    if (RG_HEART[gh->mode] && !(gh->combo % RG_HEART[gh->mode]) && c->lives < 5) c->lives++;   /* a run of hits: a heart back */
    rg_note_sound(gh, c, a, s, 0, s * 24 - now);
    if (perfect) {                               /* right on the beat: a star bursts over the line, a chime over the note */
        gh->pstreak++; gh->perf_t = now; gh->perf_x = gh->lane_x[lane]; gh->perf_lane = (uint8_t)lane;
        a->snd(84 + RD_PEN[rd_min(gh->pstreak, 4)], (uint32_t)rd_max(0, s * 24 - now) * 60000u / ((c->bpm_q8 >> 8) * 96u), 180, MM_SINE, 900, 1, 40);
    } else gh->pstreak = 0;
    gh->bur[gh->nbur % 6u].t = now; gh->bur[gh->nbur % 6u].x = gh->lane_x[lane]; gh->bur[gh->nbur % 6u].lane = (uint8_t)lane; gh->nbur++;
    gh->judge_t = now; gh->judge_x = gh->lane_x[lane]; gh->judge_perf = (uint8_t)perfect;
}
static void rg_miss(rd_t *gh, mm_ctx_t *c, const mm_api_t *a, int32_t s)
{
    gh->st[s] = 3; gh->combo = 0; gh->pstreak = 0;
    rg_note_sound(gh, c, a, s, 1, 0);            /* a sour note where the melody should have been */
    if (gh->mode == MM_PEBBLE) return;
    c->lives--; a->fw(MMW_FLASH, 300, 0);
    rd_sfx_ex(a, 45, 300, MM_SAW, 2600, 2, 100, 65100);
    if (c->lives <= 0) rg_end(gh, c, a, 0);
}
static void road_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    rd_t *gh = (rd_t *)st;
    uint32_t abs_ = rd_clock(a) >> 8, i;
    rd_init(gh, c, a);
    rg_demo_stop(gh, a); gh->practice = 0;
    gh->track = rd_track_now(a);
    a->fw(MMW_TUNE_SET, (intptr_t)gh->track, 0); /* (the song's own tempo: scores must compare) */
    gh->mode = (uint8_t)rd_min(gh->mode, rd_open(a) - 1);
    a->fw(MMW_MODE, gh->mode, 0);
    rg_lanes(gh, c, RG_LANES[gh->mode]);
    gh->total = (int32_t)a->fw(MMW_CHART, (intptr_t)gh->track, RG_GROUP[gh->mode]);
    for (i = 0; i < RD_CHART_MAX; i++) gh->st[i] = 0;
    gh->t0 = (abs_ / 384u + 2u) * 384u;          /* the rest of this bar and one more: the count-in */
    rd_set_step0(a, gh->t0 / 24u);
    gh->hits = 0; gh->done_s = 0; gh->nbur = 0; gh->judge_t = -100000; gh->playing = 1; gh->perf_t = -100000; gh->pstreak = 0;
    gh->rock_x0 = gh->rock_x1 = 120; gh->rock_t = -100000;
    gh->combo = 0; gh->state = MM_PLAY;
    c->lives = gh->mode == MM_PEBBLE ? 0 : 5;
    gh->held = (uint32_t)a->fw(MMW_HELD, 0, 0);   /* (the frame starts a game's count of it at 0) */
    rd_solo(a, RG_GROUP[gh->mode]);
#ifdef RD_TEST                                   /* (tests) the chart: how many notes, and on which of the 16 steps */
    {
        int32_t h[16] = {0}, k, n = rd_chart_n(a);
        const uint8_t *ch = rd_chart(a);
        for (i = 0; i < (uint32_t)n; i++) if (ch[i]) h[ch[i] - 1]++;
        printf("%6u ms  CRYSTAL ROAD tune %u mode %u: %d notes of %u steps:", c->ms, gh->track, (uint32_t)gh->mode, gh->total, (uint32_t)n);
        for (k = 0; k < 16; k++) printf(" %d", h[k]);
        printf("\n");
    }
#endif
}
/* back from a sheet or the settings (the firmware held the game: MMW_HELD grew): a fresh count-in, then the song again
 * from the start of the bar it stopped in (the notes already caught in that bar stay caught) */
static void rg_resume(rd_t *gh, const mm_api_t *a)
{
    uint32_t held = (uint32_t)a->fw(MMW_HELD, 0, 0), abs_, bar, d = held - gh->held;
    if (held == gh->held) return;
    gh->held = held;
    if (!gh->playing) return;
    abs_ = rd_clock(a) >> 8;
    gh->pause_at = (int32_t)(abs_ - d - gh->t0); /* (where the song stood when the firmware held it) */
    bar = gh->pause_at > 0 ? (uint32_t)gh->pause_at / 384u : 0u;
    gh->t0 = (abs_ / 384u + 2u) * 384u - bar * 384u;
    rd_set_step0(a, gh->t0 / 24u);
    gh->rock_t = -100000; gh->judge_t = -100000;
    rd_solo(a, RG_GROUP[gh->mode]);
}
static void road_tick(rd_t *gh, mm_ctx_t *c, const mm_api_t *a)
{
    const uint8_t *ch = rd_chart(a);
    int32_t now = rg_now(gh, a), n = rd_chart_n(a), win = RG_WIN[gh->mode], s, k;
    int32_t dtt = c->dt * (int32_t)(c->bpm_q8 >> 8) * 96 / 60000, nowj = now - dtt / 2;   /* (a key went down, on average, half a frame ago) */
    uint32_t lit = 0, dim = 0;
#ifdef AC_TEST_CATCH                             /* (tests) every note caught on its tick */
    for (s = rd_max(0, gh->done_s); s < n && s * 24 <= now; s++)
        if (ch[s] && !gh->st[s]) { rg_rock_to(gh, gh->lane_x[rg_lane_at(gh, ch, s)], now); rg_catch(gh, c, a, ch, s, 1, now); }
#endif
    for (k = 0; k < MM_NKEY; k++) {              /* each key pressed: the nearest note of its lane within reach */
        int32_t lane, best = -1, bd = win + 1;
        if (!(c->kdown >> k & 1u)) continue;
        lane = rg_key_lane(c, k, gh->L);
        rg_rock_to(gh, gh->lane_x[lane], now);
        for (s = rd_max(0, (nowj - win) / 24); s <= (nowj + win) / 24 + 1 && s < n; s++) {
            int32_t d = rd_abs(s * 24 - nowj);
            if (ch[s] && !gh->st[s] && rg_lane_at(gh, ch, s) == lane && d <= win && d < bd) { bd = d; best = s; }
        }
        if (best >= 0) rg_catch(gh, c, a, ch, best, bd <= RG_PERFECT, now);
        else {                                   /* nothing of its lane in reach: its own note, quietly */
            a->snd(a->key_note(k) + 12 + (int32_t)a->fw(MMW_KBSH, 0, 0), 0, 400, MM_TRI, 1500, 6, 120);
            if (gh->mode != MM_PEBBLE && now >= 0) { gh->combo = 0; gh->pstreak = 0; }
        }
    }
    while (gh->done_s < n && gh->done_s * 24 + win < nowj) {   /* gone past the line untouched: missed */
        s = gh->done_s++;
        if (ch[s] && !gh->st[s]) { rg_miss(gh, c, a, s); if (gh->state != MM_PLAY) return; }
    }
    if (now >= rg_end_tick(a)) { rg_end(gh, c, a, 1); return; }
    for (s = rd_max(0, now / 24); s <= (now + 96) / 24 && s < n; s++)   /* the next notes' keys: glowing a beat ahead, lit half a beat */
        if (ch[s] && !gh->st[s] && s * 24 >= now - 8) {
            if (s * 24 - now <= 48) lit |= gh->lane_keys[rg_lane_at(gh, ch, s)];
            else dim |= gh->lane_keys[rg_lane_at(gh, ch, s)];
        }
    c->led_keys |= lit; c->led_glow |= dim & ~lit;
    if (((now % 96) + 96) % 96 < 12) a->fw(MMW_LEDS, (intptr_t)(1u << MMB_PLAY), 0);   /* (PLAY's green light, on the beat) */
}

/* ---------------------------------------------------------------- the road */
/* (the wide picture) CRYSTAL ROAD's sides: the sky (MMW_SKY) and the far hills (MMW_FAR) go on by themselves; here the
 * rest of the land past the road's edges. Each is kept to its side: the stage is what margin 0 draws */
static void road_sides_sky(const mm_ctx_t *c, const mm_api_t *a, uint32_t t, uint32_t tm)   /* the JUKEBOX SONG's stars, in the sides too */
{
    uint32_t i;
    if (t) return;
    for (i = 0; i < 24u; i++) {
        int32_t sx = (int32_t)a->fw(MMW_SIDE, (intptr_t)i, 701), sy = 8 + (int32_t)(a->hash(i * 3u + 905u) % 60u), tw = rd_pulse(a, tm + i * 300u + 77u, 1400);
        a->fw(MMW_CLIPSIDE, sx, 0);
        a->alpha(60 + tw * 3 / 4); a->line(sx - 2, sy, sx + 2, sy, c->col[MMC_TEXT]); a->line(sx, sy - 2, sx, sy + 2, c->col[MMC_TEXT]);
    }
    a->fw(MMW_CLIPSIDE, 120, 0); a->alpha(256);
}
static void road_sides_ground(const mm_ctx_t *c, const mm_api_t *a, mm_col_t sc)   /* the ground on to the edges, the horizon's line in the song's colour */
{
    rd_side_rect(c, a, RG_YH, 240 - RG_YH, RD_TH(MMC_TH_GROUND));
    a->alpha(120); rd_side_rect(c, a, RG_YH, 1, sc); a->alpha(256);
}
/* a second row of the song's things by the road, farther out, on the whole beats (the stage's own row is on the half
 * beats): only ever in a side, coming in faintly at its edge so nothing is cut there */
static void road_sides_row(const mm_ctx_t *c, const mm_api_t *a, int32_t now, int32_t b0, int32_t beat, uint32_t t)
{
    int32_t b, x, y, s;
    for (b = b0 + 4; b >= b0 - 1; b--) {
        int32_t z = 256 - (b * 96 - now) * 256 / RG_LOOK, u = ((b & 1) ? -1 : 1) * (600 + (int32_t)(a->hash((uint32_t)b * 5u + 3u) % 90u)), d, al;
        if (z < 8) continue;
        rg_proj(u, z, &x, &y, &s);
        d = rd_abs(x - 120) - 120;               /* (how far into its side) */
        if (d <= 8) continue;
        al = rd_min(256, (d - 8) * 256 / 48);
        a->fw(MMW_CLIPSIDE, x, 0);
        a->alpha((70 + rd_min(z, 300) / 2) * al / 256);
        if (t == 2) rg_crystal(c, a, x, y, s * 7 / 8, c->col[MMC_CAP0 + (uint32_t)(b + 2) % 5u], beat, 0, 0);
        else if (t == 5 && !(b & 2)) a->rock(x, y - 6 * s / 256 - beat * s / 1600, s, now * 500 * (u > 0 ? -1 : 1), 256);
        else a->mush(x, y, s * 200 / 256 + beat * s / 1800, c->col[MMC_CAP0 + (uint32_t)(b + 2) % 5u], RD_TH(MMC_TH_STEM), beat);
    }
    a->fw(MMW_CLIPSIDE, 120, 0); a->alpha(256);
}
static void road_sides_air(const mm_ctx_t *c, const mm_api_t *a, int32_t now, uint32_t t, mm_col_t sc, uint32_t tm)   /* SPORE DRIFT's spores, MYCELIUM NIGHTS' fireflies */
{
    uint32_t i;
    if (t == 1)
        for (i = 0; i < 16u; i++) {
            int32_t x0 = (int32_t)a->fw(MMW_SIDE, (intptr_t)i, 1101), sy = 236 - (int32_t)(((uint32_t)now * 2u / 3u + i * 61u + 31u) % 236u), sx = x0 + (a->sin(sy * 300 + (int32_t)i * 4000) >> 11);
            a->fw(MMW_CLIPSIDE, x0, 0);
            a->alpha(60 + (int32_t)(i & 3u) * 30); a->disc(sx, sy, 3, sc); a->alpha(256); a->px(sx, sy, c->col[MMC_TEXT]);
        }
    if (t == 3)
        for (i = 0; i < 12u; i++) {
            int32_t x0 = (int32_t)a->fw(MMW_SIDE, (intptr_t)i, 1301), fx = x0 + (a->sin((int32_t)tm * 3 + (int32_t)i * 9000) >> 10), fy = 96 + (int32_t)(a->hash(i * 9u + 1300u) % 90u) + (rd_cos(a, (int32_t)tm * 2 + (int32_t)i * 5000) >> 11);
            a->fw(MMW_CLIPSIDE, x0, 0);
            a->alpha(rd_pulse(a, tm + i * 377u, 1700)); a->disc(fx, fy, 2, c->col[MMC_CAP2]); a->alpha(256);
        }
    a->fw(MMW_CLIPSIDE, 120, 0); a->alpha(256);
}
static void rd_far(const mm_api_t *a, int32_t tlx, int32_t base, int which, mm_col_t col, int fill)   /* (ac_intro.h far_layer) */
{
    int32_t v[7];
    v[0] = tlx; v[1] = 0; v[2] = 256; v[3] = base; v[4] = which; v[5] = col; v[6] = fill;
    a->fw(MMW_FAR, (intptr_t)v, 0);
}
/* the road and everything on it, for song t; play: 0 the road alone (behind a card) */
static void road_scene(const rd_t *gh, const mm_ctx_t *c, const mm_api_t *a, int32_t now, int play, uint32_t tm, uint32_t t)
{
    const uint8_t *ch = rd_chart(a);
    int32_t beat = 256 - rd_min(256, (((now % 96) + 96) % 96) * 256 / 40), i, x, y, s, x2, y2, s2, b, st, L = gh->L, n = rd_chart_n(a), b0 = rd_fdiv(now, 96);
    uint32_t lit = 0, dim = 0;
    mm_col_t sc = rd_song_col(c, t), text = c->col[MMC_TEXT], rim = c->col[MMC_RIM];
    mm_col_t band[4];
#if AC_WINTER
    int rw = WN_ON(a), rfill = WN_FILL(a);
#endif
    for (i = 0; i < 4; i++) band[i] = RD_TH(MMC_TH_BANDS + i);
    t %= RD_SONGS;
    a->fw(MMW_SKY, 0, 0);
#if AC_WINTER
    if (rw) rd_w_aurora(a, MM_VX0(c), MM_VX1(c), 30, tm);
#endif
    if (t == 0) {                                /* YOUR SONG: the dish it was recorded on, rising over the horizon, and its stars */
        for (i = 0; i < 3; i++) { a->alpha(40 + i * 20 + beat / 8); a->arc(120, RG_YH, 26 + i * 12, 26 + i * 12, 32768, 65536, sc, 0); }
        for (i = 0; i < 14; i++) {
            int32_t sx = (int32_t)(a->hash((uint32_t)i * 7u + 1u) % 236u) + 2, sy = 8 + (int32_t)(a->hash((uint32_t)i * 3u + 5u) % 60u), tw = rd_pulse(a, tm + (uint32_t)i * 300u, 1400);
            a->alpha(60 + tw * 3 / 4); a->line(sx - 2, sy, sx + 2, sy, text); a->line(sx, sy - 2, sx, sy + 2, text);
        }
        a->alpha(256);
    }
    if (c->mx) road_sides_sky(c, a, t, tm);
    {
        int fill = (int)(a->fw(MMW_THEME, 0, 1) & 1);
        rd_far(a, now / 8, RG_YH - 20, 0, RD_TH(MMC_TH_FAR1), fill);
        rd_far(a, now / 4, RG_YH - 6, 1, RD_TH(MMC_TH_FAR2), fill);
    }
    a->rect(0, RG_YH, 240, 240 - RG_YH, RD_TH(MMC_TH_GROUND));
    a->alpha(120); a->hline(0, 240, RG_YH, sc); a->alpha(256);
    if (c->mx) road_sides_ground(c, a, sc);
#if AC_WINTER
    if (rw) { rd_w_horizon(a, RG_YH, rfill); rd_w_road(a, rg_proj, rfill, 1); }
#endif
    if (t == 3)                                  /* MYCELIUM NIGHTS: glowing threads in the dark ground, either side of the road */
        for (i = 0; i < 6; i++) {
            int32_t side = (i & 1) ? 1 : -1, k, px = 0, py = 0;
            for (k = 0; k <= 12; k++) {
                int32_t z = k * 22, u = side * (300 + (int32_t)(a->hash((uint32_t)i) % 120u)) + (a->sin(k * 9000 + i * 7000 + now * 60) >> 9);
                rg_proj(u, z, &x, &y, &s);
                if (k) { a->alpha(110 + (rd_pulse(a, tm + (uint32_t)(i * 500 + k * 90), 2200) >> 1)); a->line(px, py, x, y, sc); a->line(px, py + 1, x, y + 1, sc); }
                px = x; py = y;
            }
        }
    a->alpha(256);
    for (b = b0 + 1; b * 96 < now + RG_LOOK; b++) {   /* the beats, coming down the road: a bar's brighter */
        int32_t z = 256 - (b * 96 - now) * 256 / RG_LOOK, bb = b & 3;
        rg_proj(-256, z, &x, &y, &s); rg_proj(256, z, &x2, &y2, &s2);
        a->alpha(bb ? 30 + z / 4 : 70 + z / 2);
        if (t == 4) {                            /* OPAL TIDE: the beats come in as waves */
            int32_t xx, amp = 2 + z / 40;
            for (xx = x; xx < x2; xx += 3) a->line(xx, y + ((amp * a->sin(xx * 700 + now * 180)) >> 14), xx + 3, y + ((amp * a->sin((xx + 3) * 700 + now * 180)) >> 14), bb ? band[bb] : sc);
        } else a->hline(x, x2 + 1, y, bb ? (t == 2 ? sc : band[bb]) : (t ? sc : rim));
    }
    for (i = 0; i <= L; i++) {                   /* the lanes: the four key groups' edges stand out; the road's edges in the song's colour */
        int32_t u = i == 0 ? -256 : i == L ? 256 : (rg_lane_u(gh, i - 1) + rg_lane_u(gh, i)) / 2, edge = i == 0 || i == L, grp = !(i % (L / 4));
        rg_proj(u, 0, &x, &y, &s); rg_proj(u, 256, &x2, &y2, &s2);
        a->alpha(edge ? 230 : grp ? 90 : 36);
        a->line(x, y, x2, y2, edge ? sc : band[1]);
    }
    a->alpha(256);
#if AC_WINTER
    if (rw) rd_w_trees(a, rg_proj, now, b0, RG_LOOK, 50, 8, tm, rfill);
#endif
    for (b = b0 + 4; b >= b0 - 1; b--) {         /* by the road, on the beat: mushrooms, or the song's own things */
        int32_t z = 256 - (b * 96 + 48 - now) * 256 / RG_LOOK, side = (b & 1) ? 330 : -330;
        if (z < 8) continue;
        rg_proj(side, z, &x, &y, &s);
        a->alpha(70 + rd_min(z, 300) / 2);
        if (t == 2) rg_crystal(c, a, x, y, s * 7 / 8, c->col[MMC_CAP0 + (uint32_t)b % 5u], beat, 0, 0);   /* CRYSTAL STEPS: crystals */
        else if (t == 5 && (b & 1)) {           /* ROLL ON: rock friends rolling along, a bounce on the beat */
            int32_t hop = beat * s / 1600;
            a->rock(x, y - 6 * s / 256 - hop, s, now * 500 * (side > 0 ? -1 : 1), 256);
        }
        else a->mush(x, y, s * 230 / 256 + beat * s / 1800, c->col[MMC_CAP0 + (uint32_t)b % 5u], RD_TH(MMC_TH_STEM), beat);
    }
    a->alpha(256);
    if (c->mx) { road_sides_row(c, a, now, b0, beat, t); road_sides_air(c, a, now, t, sc, tm); }
#if AC_WINTER
    if (rw) {                                    /* snow falling over the road (and, in the wide picture, over each side) */
        a->alpha(170); wm_snow(a, tm, 77u, 14, 0, 240, RG_YH - 30, RG_KB - 6, 20, 1, WNC_SNOW);
        if (c->mx) { wm_snow(a, tm, 501u, 10, MM_VX0(c), 0, 0, RG_KB - 6, 20, 1, WNC_SNOW); wm_snow(a, tm, 503u, 10, 240, MM_VX1(c), 0, RG_KB - 6, 20, 1, WNC_SNOW); }
        a->alpha(256);
    }
#endif
    if (t == 1)                                  /* SPORE DRIFT: spores drifting up through it all */
        for (i = 0; i < 16; i++) {
            int32_t sy = 236 - (int32_t)(((uint32_t)now * 2u / 3u + (uint32_t)i * 61u) % 236u), sx = (int32_t)(a->hash((uint32_t)i * 11u) % 240u) + (a->sin(sy * 300 + i * 4000) >> 11);
            a->alpha(60 + (i & 3) * 30); a->disc(sx, sy, 3, sc); a->alpha(256); a->px(sx, sy, text);
        }
    if (t == 3)                                  /* MYCELIUM NIGHTS: fireflies */
        for (i = 0; i < 9; i++) {
            int32_t fx = (int32_t)(a->hash((uint32_t)i * 5u + 2u) % 240u) + (a->sin((int32_t)tm * 3 + i * 9000) >> 10), fy = 96 + (int32_t)(a->hash((uint32_t)i * 9u) % 90u) + (rd_cos(a, (int32_t)tm * 2 + i * 5000) >> 11);
            a->alpha(rd_pulse(a, tm + (uint32_t)i * 377u, 1700)); a->disc(fx, fy, 2, c->col[MMC_CAP2]); a->alpha(256);
        }
    if (play) {
        for (st = rd_min(n - 1, (now + RG_LOOK) / 24); st >= 0 && st >= now / 24 - 4; st--) {   /* the crystals, far to near */
            int32_t lane, dt = st * 24 - now, z;
            mm_col_t col;
            if (!ch[st] || gh->st[st] == 1 || gh->st[st] == 2) continue;
            lane = rg_lane_at(gh, ch, st); col = rg_col(lane, L);
            z = 256 - dt * 256 / RG_LOOK;
            rg_proj(rg_lane_u(gh, lane), z, &x, &y, &s);
            if (gh->st[st] == 3) { if (-dt < 60) { a->alpha(rd_max(0, 256 + dt * 4)); rg_crystal(c, a, x, y, s, col, 0, L == 4, 1); a->alpha(256); } }
            else if (dt > -30) { a->alpha(rd_min(256, z * 3 + 40)); rg_crystal(c, a, x, y, s, col, beat, L == 4, 0); a->alpha(256); }
        }
        for (i = 0; i < 6 && i < gh->nbur; i++) { /* caught: a burst of shards and a ring of light */
            int32_t q = now - gh->bur[i].t, k;
            mm_col_t col;
            if (q < 0 || q >= 34) continue;
            col = rg_col(gh->bur[i].lane, L); x = gh->bur[i].x;
            a->alpha(256 - q * 7);
            a->circ(x, RG_YS - 8, 6 + q, col);
            for (k = 0; k < 7; k++) {
                int32_t an = -28000 + k * 9300 + gh->bur[i].t * 300, d0 = 4 + q, d1 = 9 + q * 2;
#if AC_WINTER
                if (rw) wm_flake(a, x + ((d1 * rd_cos(a, an)) >> 14), RG_YS - 10 + ((d1 * a->sin(an)) >> 14), 2 + (k & 1) + (q < 14), k & 1 ? text : col); else   /* (snowflakes for shards) */
#endif
                a->line2(x + ((d0 * rd_cos(a, an)) >> 14), RG_YS - 10 + ((d0 * a->sin(an)) >> 14), x + ((d1 * rd_cos(a, an)) >> 14), RG_YS - 10 + ((d1 * a->sin(an)) >> 14), k & 1 ? text : col);
            }
            a->alpha(256);
        }
        if (now - gh->perf_t >= 0 && now - gh->perf_t < 44) {   /* PERFECT: a pillar of light up the lane, a star, two rings */
            int32_t q = now - gh->perf_t, k, px = gh->perf_x, al = 256 - q * 256 / 44;
            mm_col_t col = rg_col(gh->perf_lane, L);
            a->alpha(al * 90 / 256); a->rect(px - 7 + q / 8, RG_YS - 110 + q, 14 - q / 4, 110 - q, col);
            a->alpha(al); a->rect(px - 1, RG_YS - 100 + q * 2, 3, 100 - q * 2, text);
            a->circ(px, RG_YS - 8, 10 + q * 2, text); a->circ(px, RG_YS - 8, 6 + q, col);
            for (k = 0; k < 8; k++) {
                int32_t ang = k * 8192 + q * 300, r0 = 6 + q / 2, r1 = 16 + q;
                a->line2(px + ((r0 * rd_cos(a, ang)) >> 14), RG_YS - 8 + ((r0 * a->sin(ang)) >> 14), px + ((r1 * rd_cos(a, ang)) >> 14), RG_YS - 8 + ((r1 * a->sin(ang)) >> 14), k & 1 ? col : text);
            }
#if AC_WINTER
            if (rw) {                            /* a gold star tops the pillar; a run of them, more stars glinting by it */
                wm_star(a, px, RG_YS - 104 + q * 2, q < 22 ? 4 : 3, WNC_GOLD);
                if (gh->pstreak >= 2) { wm_star(a, px - 15, RG_YS - 30 - q, 2, WNC_SNOW); wm_star(a, px + 15, RG_YS - 44 - q, 2, WNC_SNOW); }
                if (gh->pstreak >= 4) { wm_star(a, px - 11, RG_YS - 66 - q, 2, WNC_GOLD); wm_star(a, px + 12, RG_YS - 80 - q, 2, WNC_GOLD); }
            }
#endif
            a->alpha(256);
        }
    }
    a->alpha(150 + beat * 106 / 256); a->rect(4, RG_YS, 232, 2, now - gh->perf_t >= 0 && now - gh->perf_t < 20 ? text : rim); a->alpha(256);
    for (i = 0; i < L; i++) {                    /* each lane's keys, bracketed under the line */
        uint32_t m = gh->lane_keys[i]; int k; int32_t lo = 999, hi = -1;
        for (k = 0; k < MM_NKEY; k++) if (m >> k & 1u) { lo = rd_min(lo, rg_key_x(k)); hi = rd_max(hi, rg_key_x(k)); }
        a->alpha(L == 16 ? 110 : 200);
        a->rect(lo - 5, 201, hi - lo + 11, 2, rg_col(i, L));
    }
    a->alpha(256);
    {   /* Rock, on the line: he leaps to the lane of the key pressed */
        int32_t f = rd_ease(rd_clamp((now - gh->rock_t) * 256 / 16, 0, 256)), hop = (L == 4 ? 16 : 9) * f * (256 - f) / 16384;
        int32_t spin = play && now - gh->perf_t >= 0 && now - gh->perf_t < 30 ? (now - gh->perf_t) * 65536 / 30 : 0;   /* (a PERFECT: a spin) */
        if (!play) f = 256;
        a->rock(gh->rock_x0 + (gh->rock_x1 - gh->rock_x0) * f / 256, RG_YS - 8 - hop - (spin ? 6 : 0), 256, now * 300 + spin, (tm % 3100u) < 150u ? 40 : 256);
    }
    if (play) {
        for (st = rd_max(0, now / 24); st <= (now + 96) / 24 && st < n; st++)
            if (ch[st] && !gh->st[st] && st * 24 >= now - 8) {
                if (st * 24 - now <= 48) lit |= gh->lane_keys[rg_lane_at(gh, ch, st)]; else dim |= gh->lane_keys[rg_lane_at(gh, ch, st)];
            }
    }
    a->touch(0, RG_YH - 6, 240, RG_KB - RG_YH - 2, RD_TCH_IF(play, RD_TCH_ROAD), L);   /* (touch: the road itself, lane by lane) */
    rd_side_rect(c, a, RG_KB - 4, 240 - RG_KB + 4, c->col[MMC_BG]);   /* (the keyboard's band on to the edges) */
    rg_kb(c, a, RG_KB, lit, dim & ~lit, play ? c->keys : 0, L);
}
static void rg_hud(const rd_t *gh, const mm_ctx_t *c, const mm_api_t *a, int32_t now)
{
    char b[16]; int32_t i, n = rd_chart_n(a), beat = 256 - rd_min(256, (((now % 96) + 96) % 96) * 256 / 40);
    mm_col_t scol = rd_song_col(c, gh->track);
    a->rect(0, 0, 240, 2, c->col[MMC_PANEL]); a->rect(0, 0, 240 * rd_clamp(now, 0, n * 24) / rd_max(1, n * 24), 2, scol);
    a->alpha(150 + beat * 106 / 256); a->text(4, 7 - beat / 200, rd_song_name(a, gh->track), scol, 1); a->alpha(256);   /* (on the song's beat) */
    a->text(4, 16, RD_MODE[gh->mode], gh->mode ? c->col[MMC_CAP0] : RG_ZONE[0], 1);
    for (i = 0; i < rd_min(c->lives, 5); i++) a->text(4 + i * 9, 26, "\xE2\x99\xA5", c->col[MMC_CAP0], 1);
    rd_num(a, b, c->score); a->textr(236, 7, b, c->col[MMC_TEXT], 2);
    if (gh->combo >= 2) { b[0] = 'X'; rd_num(a, b + 1, gh->combo); a->textr(236, 21, b, c->col[MMC_PAD], 1); }
    if (now - gh->judge_t >= 0 && now - gh->judge_t < 70) {   /* PERFECT / GOOD rising from where the note was caught */
        int32_t age = now - gh->judge_t;
        a->alpha(256 - age * 256 / 70);
        if (gh->judge_perf) {                    /* PERFECT: large, and how many in a row */
            a->fit(rd_clamp(gh->judge_x, 60, 180), RG_YS - 46 - age / 5, 120, RD_TR(RT_PERFECT), c->col[MMC_TEXT], 2);
            if (gh->pstreak >= 2) { b[0] = 'X'; rd_num(a, b + 1, gh->pstreak); a->textc(rd_clamp(gh->judge_x, 60, 180), RG_YS - 30 - age / 5, b, rg_col(gh->perf_lane, gh->L), 1); }
        } else a->fit(rd_clamp(gh->judge_x, 40, 200), RG_YS - 34 - age / 6, 120, RD_TR(RT_GOOD), c->col[MMC_PAD], 1);
        a->alpha(256);
    }
    if (now < 0) {                               /* the count-in: the song's name, then its last bar's beats */
        int32_t left = (-now + 95) / 96;
        if (left <= 4) { char c2[2]; c2[0] = (char)('0' + left); c2[1] = 0; a->alpha(140 + ((-now) % 96) * 116 / 96); a->textc(120, 104, c2, c->col[MMC_TEXT], 5); a->alpha(256); }
        else a->fit(120, 108, 220, rd_song_name(a, gh->track), c->col[MMC_TEXT], 2);
    }
}

/* ---------------------------------------------------------------- the cards. Before a song: the machine's name, the song
 * (the ALGORITHM knob turns through the jukebox: the firmware's), the three modes (KNOB 1; two locked until a song is
 * finished), PLAY. After: how it went, and what it opened */
static void rg_card(const rd_t *gh, const mm_ctx_t *c, const mm_api_t *a)
{
    char b[40];
    int32_t sa = a->ts(1, 2), k, t = (int32_t)rd_track_now(a), y, yf, open = rd_open(a);
    mm_col_t nc = c->col[MMC_CAP0];
    uint32_t tm = (uint32_t)rd_tm(a);
#if AC_WINTER
    int rw = WN_ON(a);
#endif
    a->veil(c->col[MMC_BG], 25);
    a->fw(MMW_TCH_COVER, 0, 0);                  /* (touch: the card's own places, over the road) */
    yf = (int32_t)a->fw(MMW_CARD_FOOT, sa, 0);   /* at the foot: HOME, and under it REC; the rest above */
    yf -= 5 * sa + 6;                            /* (the PLAY line's top) */
    if (gh->state == MM_OVER) {
        int32_t n;
        t = (int32_t)gh->track;
#if AC_WINTER
        if (rw) {                                /* a string of lights over the card; presents by the score, or a snowman
                                                    keeping the GAME OVER company */
            wm_lights(a, -2, 0, 242, 0, 4, 13, tm, 2u);
            if (gh->cleared) { wm_gift(a, 30, 108, 16, 13, WNC_RED, WNC_GOLD); wm_gift(a, 210, 108, 14, 15, WNC_GREEN, WNC_RED); wm_gift(a, 222, 108, 9, 8, WNC_BLUE, WNC_SNOW); }
            else wm_snowman(a, 28, 110, 256, 1, WN_FILL(a));
        }
#endif
        a->fit(120, 12, 232, rd_song_name(a, (uint32_t)t), c->col[MMC_MUTE], 2);
        a->fit(120, 30, 232, RD_MODE[gh->played], nc, 1);
        if (gh->cleared) rg_gems(c, a, 120, 58, 11, tm > 300 ? (tm > 600 ? (tm > 900 ? gh->gems : rd_min(gh->gems, 2)) : rd_min(gh->gems, 1)) : 0, nc);
        else a->fit(120, 52, 232, RD_TR(RT_GAMEOVER), c->col[MMC_CAP0], 2);
        rd_num(a, b, c->score); a->textc(120, 80, b, c->col[MMC_TEXT], 4);
        rd_num(a, b, gh->hits); for (n = 0; b[n]; n++) ;
        b[n++] = ' '; b[n++] = '/'; b[n++] = ' '; rd_num(a, b + n, gh->total);
        a->textc(120, 110, b, c->col[MMC_MUTE], 1);
        if (gh->unlocked && tm < 3200) {         /* (for three seconds: what opened; then the modes to choose from) */
            int32_t al = rd_clamp(((int32_t)tm - 700) * 256 / 300, 0, 256);
            a->alpha(al);
            a->rect(18, 124, 204, rd_min(46, yf - 128), c->col[MMC_PANEL]); a->box(18, 124, 204, rd_min(46, yf - 128), nc);
            a->fit(120, 130, 196, RD_TR(RT_NEWMODES), c->col[MMC_PAD], 2);
            a->textc(120, 150, "ROCK   CRYSTAL", c->col[MMC_TEXT], 2);
            a->alpha(256);
        } else if (gh->newbest) a->fit(120, 136, 232, RD_TR(RT_NEWBEST), c->col[MMC_PAD], 2);
        for (k = 0; k < open && open > 1 && !(gh->unlocked && tm < 3200); k++) {   /* the mode for the next go: KNOB 1 */
            int32_t x = 44 + k * 76;
            if (k == gh->mode) a->box(x - 32, yf - 18, 64, 13, nc);
            a->fit(x, yf - 14, 60, RD_MODE[k], k == gh->mode ? c->col[MMC_TEXT] : c->col[MMC_MUTE], 1);
            a->touch(x - 36, yf - 20, 72, 17, RD_TCH_LINE, (int32_t)RD_TCHL(k, k == gh->mode, MME_KNOB1, RD_NOENC, RD_NOBTN, 0));
        }
        a->alpha(140 + rd_pulse(a, tm, 1600) * 116 / 256);
        a->fit(120, yf, 232, RD_TR(RT_PLAY_AGAIN), c->col[MMC_PAD], sa);
        a->touch(0, yf - 4, 240, 5 * sa + 8, RD_TCH_BTN, MMB_PLAY);
        a->alpha(256);
    } else {
        /* everything that names the song moves on its beat; the song's colour; a new song slides in from the side its knob
         * turned, and its best score with it */
        int32_t bt = 256 - rd_min(256, (int32_t)((rd_clock(a) >> 8) % 96u) * 256 / 40), bob = bt > 170 ? 2 : bt > 60 ? 1 : 0;
        int32_t sw = rd_clamp(((int32_t)tm - gh->swap_t) * 256 / 220, 0, 256), off = (256 - rd_ease(sw)) * 36 / 256 * gh->swap_dir, bs;
        mm_col_t scol = rd_song_col(c, (uint32_t)t);
        a->fit(120, 10 - bob, 232, "CRYSTAL ROAD", nc, 3);
        /* the song's box: its name between the arrows; under it its tempo, four lights going round its bar on its beat
         * and the BPM; under that every song's tempo on one line, slow to fast, this one lit */
        a->rect(14, 32, 212, 56, c->col[MMC_PANEL]); a->box(14, 32, 212, 56, scol);
        /* (touch: the song's box swiped as the songs go by, left for the next; its arrows tapped) */
        a->touch(14, 32, 212, 56, RD_TCH_ENC, (int32_t)RD_TCHE(MME_ALGORITHM, 80, RD_TCHE_NEG | RD_TCHE_ONE));
        a->touch(10, 38, 30, 26, RD_TCH_ENC, (int32_t)RD_TCHE(MME_ALGORITHM, 255, RD_TCHE_NEG | RD_TCHE_ONE | RD_TCHE_TAP));
        a->touch(200, 38, 30, 26, RD_TCH_ENC, (int32_t)RD_TCHE(MME_ALGORITHM, 255, RD_TCHE_ONE | RD_TCHE_TAP));
        if (bt > 128) a->box(13, 31, 214, 58, scol);
#if AC_WINTER
        if (rw) { wm_drift(a, 15, 226, 31, 2, 5u, WNC_SNOW); wm_icicles(a, 18, 222, 89, 9u, 3, WNC_ICE); wm_holly(a, 20, 33); wm_holly(a, 220, 33); }   /* snow on the song's box, icicles under it, holly at its corners */
#endif
        a->fit(120, 36, 200, RD_TR(RT_SONG), c->col[MMC_MUTE], 1);
        a->alpha(150 + bt * 106 / 256);
        a->text(20 - bt / 100, 48, "\xE2\x86\x90", scol, 2); a->textr(220 + bt / 100, 48, "\xE2\x86\x92", scol, 2);
        a->alpha(rd_min(256, 60 + sw));
        a->fit(120 + off, 48 - bob, 170, rd_song_name(a, (uint32_t)t), sw < 256 ? c->col[MMC_TEXT] : scol, 2);
        a->alpha(256);
        {
            uint32_t bi = (rd_clock(a) >> 8) / 96u % 4u, bpm = rd_bpm(a, (uint32_t)t), j;
            int32_t m, w = 0, x0;
            char bb[12];
            rd_num(a, bb, (int32_t)bpm); while (bb[w]) w++;
            bb[w++] = ' '; bb[w++] = 'B'; bb[w++] = 'P'; bb[w++] = 'M'; bb[w] = 0;
            w = a->textw(bb, 2);
            x0 = 120 - (46 + w) / 2;             /* (the lights and the number, centred together) */
            for (m = 0; m < 4; m++) {
                int on = (uint32_t)m == bi;
                a->alpha(on ? 110 + bt * 146 / 256 : 70);
                a->disc(x0 + 4 + m * 11, 68, on ? 4 : 3, m == 0 ? scol : on ? c->col[MMC_TEXT] : c->col[MMC_MUTE]);
            }
            a->alpha(256);
            a->text(x0 + 46, 64, bb, scol, 2);
            a->hline(30, 211, 81, c->col[MMC_MUTE]);   /* the tempo line: 60 BPM at its left end, 130 at its right */
            for (j = 0; j < RD_SONGS; j++) {
                int32_t tx = 30 + rd_clamp((int32_t)rd_bpm(a, j) - 60, 0, 70) * 180 / 70, me = j == (uint32_t)t;
                if (me) { a->alpha(120 + bt * 136 / 256); a->disc(tx, 81, 3, scol); a->alpha(256); }
                else a->rect(tx, 79, 1, 5, rd_song_col(c, j));
            }
        }
        for (k = 0; k < 3; k++) {                /* the difficulties: the chosen one boxed, its crystals; a locked one, a padlock */
            int32_t x = 44 + k * 76, on = k < open;
            mm_col_t col = on ? (k == gh->mode ? c->col[MMC_TEXT] : c->col[MMC_PAD]) : c->col[MMC_MUTE];
            if (k == gh->mode) { a->rect(x - 35, 93, 70, 36, c->col[MMC_PANEL]); a->box(x - 35, 93, 70, 36, nc); }
#if AC_WINTER
            if (rw && k == gh->mode) wm_drift(a, x - 35, x + 35, 92, 2, (uint32_t)k + 20u, WNC_SNOW);   /* (snow on the chosen one) */
#endif
            a->touch(x - 35, 93, 70, 36, RD_TCH_IF(on, RD_TCH_LINE), (int32_t)RD_TCHL(k, k == gh->mode, MME_KNOB1, RD_NOENC, RD_NOBTN, 0));   /* (touch: a difficulty chosen) */
            a->fit(x, 98, 64, RD_MODE[k], col, 1);
            if (on) rg_gems(c, a, x, 116, 5, rg_gems_of(a, t, k), nc);
            else a->fw(MMW_LOCK, x - 3, 110);
        }
        bs = rd_best(a, (uint32_t)t)[gh->mode];  /* the best of this song at this difficulty, large */
        { const char *p = RD_TR(RT_BEST); int32_t m = 0; while (*p && m < 24) b[m++] = *p++; b[m++] = ' ';
          if (bs) rd_num(a, b + m, bs); else { b[m++] = '-'; b[m] = 0; } }
        a->alpha(rd_min(256, 40 + sw));
        a->fit(120, 134 - (sw < 256 ? (256 - sw) / 40 : 0), 232, b, bs ? scol : c->col[MMC_MUTE], 2);
        a->alpha(256);
        a->fit(120, 150, 232, RD_TR(RT_MODE), c->col[MMC_MUTE], 1);
        a->alpha(140 + rd_pulse(a, tm, 1600) * 116 / 256);
        y = rd_min(164, yf);
        if (t == 0 && !rd_take_n(a)) a->fit(120, y, 232, RD_TR(RT_RECFIRST), c->col[MMC_CAP0], sa);
        else a->fit(120, y, 232, RD_TR(RT_PLAY_START), c->col[MMC_PAD], sa);
        a->touch(0, y - 4, 240, 5 * sa + 8, RD_TCH_IF(!(t == 0 && !rd_take_n(a)), RD_TCH_BTN), MMB_PLAY);
        a->alpha(256);
    }
}
/* the start card plays the song as a perfect player would at the chosen difficulty, round and round, from the next bar
 * line: the melody's notes in its own voice, the ones the difficulty leaves out softly, and the keys light as each is
 * played (glowing a beat before it) */
static void rg_demo_tick(rd_t *gh, mm_ctx_t *c, const mm_api_t *a)
{
    uint32_t t = rd_track_now(a), ab = rd_clock(a) >> 8, len, s0, want = 0, dim = 0;
    int32_t pos, s, n;
    const uint8_t *ch;
    if (!rd_juke_on(a) || (t == 0u && !rd_take_n(a))) { if (rd_demo(a)) rg_demo_stop(gh, a); return; }
    if (!rd_demo(a) || gh->demo_track != t || gh->demo_mode != gh->mode) {
        rd_set_demo(a, 0);
        rg_lanes(gh, c, RG_LANES[gh->mode]);
        a->fw(MMW_CHART, (intptr_t)t, RG_GROUP[gh->mode]);   /* (mus_solo is off while it is built) */
        rd_set_step0(a, (ab / 24u / 16u + 1u) * 16u);
        gh->demo_track = (uint8_t)t; gh->demo_mode = gh->mode;
        rd_set_demo(a, 1); rd_solo(a, RG_GROUP[gh->mode]);
    }
    ch = rd_chart(a);
    n = rd_chart_n(a); len = (uint32_t)(n + 16) * 24u;   /* (the song and the bar between) */
    if (!len) return;
    s0 = rd_step0(a);
    pos = (int32_t)(ab - s0 * 24u) % (int32_t)len;   /* where in the loop (before its first bar: its last) */
    if (pos < 0) pos += (int32_t)len;
    for (s = 0; s < n; s++) {
        int32_t d;
        if (!ch[s]) continue;
        d = s * 24 - pos;
        if (d < -(int32_t)len / 2) d += (int32_t)len; else if (d > (int32_t)len / 2) d -= (int32_t)len;
        if (d <= 0 && d > -(int32_t)RG_GROUP[gh->mode] * 16) want |= gh->lane_keys[rg_lane_at(gh, ch, s)];   /* being played (2/3 of its share of time) */
        else if (d > 0 && d <= 96) dim |= gh->lane_keys[rg_lane_at(gh, ch, s)];   /* next */
    }
    c->led_keys |= want; c->led_glow |= dim & ~want;
#ifdef RD_TEST                                   /* (tests) each change of the demo's lit keys */
    { static uint32_t was; if (want != was) { printf("%6u ms  demo: keys lit %07X (tune %u, %s)%s\n", c->ms, want, t, RD_MODE[gh->mode], gh->practice ? " practice" : ""); was = want; } }
#endif
}
/* the cards' own controls (SELECT, PRESETS and ALGORITHM turn the song: the firmware's): KNOB 1-4 the difficulty. Says
 * whether PLAY may start (MMW_CARD_OK) */
static void rg_card_tick(rd_t *gh, mm_ctx_t *c, const mm_api_t *a)
{
    int32_t d = c->enc[MME_KNOB1] + c->enc[MME_KNOB2] + c->enc[MME_KNOB3] + c->enc[MME_KNOB4], k;
    uint32_t t = rd_track_now(a);
    if (t != gh->card_track) {                   /* the song changed: it slides in from the way the knob turned */
        gh->swap_dir = (rd_song_pos(a, t) - rd_song_pos(a, gh->card_track) + RD_SONGS) % RD_SONGS <= RD_SONGS / 2 ? 1 : -1;
        gh->card_track = (uint8_t)t; gh->swap_t = rd_tm(a);
        if (gh->state == MM_OVER) { gh->state = MM_TITLE; a->fw(MMW_STATE_SET, MM_TITLE, 0); a->fw(MMW_GAME_MS_SET, 0, 0); gh->swap_t = 0; }   /* (after a song: the new song's card) */
    }
    if (gh->state != MM_OVER) gh->practice = 0;
    else if (c->kdown && !gh->practice) gh->practice = 1;   /* (after a song: a key touched, the song again, to practise) */
    for (k = 0; k < MM_NKEY; k++)                /* the keys play along, in the melody's voice */
        if (c->kdown >> k & 1u) rd_mel(a, a->key_note(k) + 12 + (int32_t)a->fw(MMW_KBSH, 0, 0), 200, 0);
    if (d && gh->state == MM_OVER && rd_tm(a) < 3200) a->fw(MMW_GAME_MS_SET, 3200, 0);   /* (the difficulties show at once) */
    if (d) {
        int m = rd_clamp(gh->mode + (d > 0 ? 1 : -1), 0, rd_open(a) - 1);
        if (m != gh->mode) { gh->mode = (uint8_t)m; a->fw(MMW_MODE, m, 0); rg_lanes(gh, c, RG_LANES[m]); a->ui(76 + m * 3); a->keep_changed(); gh->swap_t = rd_tm(a) - 120; }
        else a->ui(60);
    }
    if (gh->state == MM_TITLE || gh->practice) rg_demo_tick(gh, c, a); else if (rd_demo(a)) rg_demo_stop(gh, a);
    a->fw(MMW_CARD_OK, !(t == 0u && !rd_take_n(a)), 0);   /* (no song recorded yet: no start) */
}
static void road_tick_all(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    rd_t *gh = (rd_t *)st;
    rd_init(gh, c, a);
    gh->state = c->state;
    rg_resume(gh, a);
    if (c->state == MM_PLAY) road_tick(gh, c, a); else rg_card_tick(gh, c, a);
}
static void road_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    rd_t *gh = (rd_t *)st;
    int32_t now, fl;
    rd_init(gh, c, a);
    gh->state = c->state;
    now = gh->playing || c->state == MM_PLAY ? rg_now(gh, a) : (int32_t)(rd_clock(a) >> 8);
    if (!gh->L) rg_lanes(gh, c, RG_LANES[gh->mode]);
    road_scene(gh, c, a, now, c->state == MM_PLAY, (uint32_t)rd_tm(a), c->state == MM_PLAY || c->state == MM_OVER ? gh->track : rd_track_now(a));
    fl = (int32_t)a->fw(MMW_FLASH_LEFT, 0, 0);
    if (fl > 0) { a->alpha(fl * 110 / 300); a->rect(0, 0, 240, 240, c->col[MMC_CAP0]); rd_side_rect(c, a, 0, 240, c->col[MMC_CAP0]); a->alpha(256); }
    if (c->state == MM_PLAY) rg_hud(gh, c, a, now);
    else rg_card(gh, c, a);
}

/* ---------------------------------------------------------------- HOME: its lesson (as ac_mtutor.h ran and drew it).
 * Its first three steps run on the lesson's own song (FIRST LIGHT, the firmware's: MMW_LES_SONG): a bar of count-in,
 * then two bars round and round, the crystals coming down the road four beats ahead of their notes and judged as in the
 * game, PEBBLE's way (a key of the note's lane within RG_WIN of its beat; PERFECT within RG_PERFECT):
 *   A  one low note, on the second bar's one                       (the words: WHEN A CRYSTAL... / PRESS A KEY..., a bar each)
 *   B  a high note on the first bar's three, then the low one      (THE ROAD IS THE KEYBOARD / LOW NOTES LEFT...)
 *   C  only shown: the low note let go by, sour, a hole in the song
 * The demo plays its notes itself, on the beat, the thumbs pressing; at your turn a missed note is sour and the song
 * goes round again until the step's notes are caught in one pass (B: the high one, then the low one). Every step
 * starts the song from a fresh count-in. The last step (KNOB 1, ALGO) has the song going on under it. */
#define RD_SLIDE 80                              /* the hands come in from the sides, and go out (ac_tutor.h TU_SLIDE) */
#define RD_IDLE_MS 9000                          /* (ac_tutor.h TP_IDLE_MS) */
#define MT_RY0 6
#define MT_RY1 64
#define LES_LOOP 768                             /* two bars, in ticks (96 a beat) */
#define LES_WIN 40                               /* (RG_WIN[RG_PEBBLE]) */
typedef struct {
    int32_t n, nt[2], nd[2];                     /* the step's notes in a pass: their ticks in it, their ladder steps */
    int32_t next;                                /* the next note to judge, counted from the song's start (pass * n + j) */
    uint8_t st[8];                               /* each judged note, by its number & 7: 1 PERFECT, 2 GOOD, 3 missed */
    int32_t judge_k, judge_t;                    /* the last judged note, and when (ticks) */
    int32_t rx0, rx1, rt;                        /* Rock's leap: from, to, when (ticks) */
    int auto_, ph, step;                         /* the demo: 1 catches its notes, 2 lets them go; the phase and step it began for */
    int32_t rmt_rx;                               /* where Rock stands on the line, from step to step */
} rl_t;
_Static_assert(((sizeof(rd_t) + 3u) & ~3u) + sizeof(rl_t) <= MM_STATE_MAX, "CRYSTAL ROAD: its game and its lesson fit the RAM a machine has");
/* the last step's own state: KNOB 1's mode, the modes seen (a bit each), the song ALGO picks, ALGO turned */
#define MV_MODE l->v[4]
#define MV_SEEN l->v[5]
#define MV_SONG l->v[6]
#define MV_ALGO l->v[7]
static const rd_t *rl_game(void *ls) { return (const rd_t *)((uint8_t *)ls - ((sizeof(rd_t) + 3u) & ~3u)); }   /* (the game's RAM, just before) */
static int32_t rl_in(int32_t u) { return u < 300 ? RD_SLIDE * (300 - u) / 300 * (300 - u) / 300 : 0; }   /* a hand coming in */
static int32_t rl_out(int32_t u, int32_t ms) { return u > ms - 300 ? RD_SLIDE * (u - ms + 300) / 300 * (u - ms + 300) / 300 : 0; }
static int32_t rl_press(int32_t age)             /* a thumb going down on a key and up again (ac_tutor.h tu_press) */
{
    if (age < -220 || age >= 420) return 0;
    if (age < 0) { int32_t e = (age + 220) * 256 / 220; return e * e / 256; }
    if (age < 150) return 256;
    return 256 - (age - 150) * 256 / 270;
}
static void rmt_rproj(int32_t u, int32_t z, int32_t *x, int32_t *y, int32_t *s)   /* the road, small: a horizon at y 6, the line at 64 */
{
    int32_t p;
    z = rd_clamp(z, 0, 330);
    p = (z * z / 256 * 3 + z) / 4;
    *y = MT_RY0 + (MT_RY1 - MT_RY0) * p / 256;
    *x = 120 + u * (14 + 96 * p / 256) / 256;
    *s = 30 + 150 * p / 256;
}
static int rmt_bit(int k)                         /* a key of the 27 -> its bit as the drawn FM-1 has it */
{
    int i, n = 0;
    for (i = 0; i < k; i++) if (RD_SHARP[i] == RD_SHARP[k]) n++;
    return RD_SHARP[k] ? 16 + n : n;
}
static uint32_t rmt_lane_bits(const mm_ctx_t *c, int lane, int L)
{
    uint32_t m = 0; int k;
    for (k = 0; k < MM_NKEY; k++) if (rg_key_lane(c, k, L) == lane) m |= 1u << rmt_bit(k);
    return m;
}
static int32_t rmt_lane_x(int lane) { return 120 + ((2 * lane + 1) * 512 / 8 - 256) * 110 / 256; }
static int32_t rle_now(const mm_api_t *a) { return (int32_t)((rd_clock(a) >> 8) - (uint32_t)a->fw(MMW_LES_STEP0, -1, 0) * 24u); }
static int32_t rle_tick(const rl_t *les, int32_t k) { int32_t n = rd_max(1, les->n); return k / n * LES_LOOP + les->nt[k % n]; }
static int rle_lane(const rl_t *les, int32_t k) { return (int)(les->nd[k % rd_max(1, les->n)] * 4 / 16); }
static int32_t rle_ms(const mm_ctx_t *c, int32_t ticks) { return ticks * 60000 / ((int32_t)(c->bpm_q8 >> 8) * 96); }
static int32_t rle_pitch(const mm_api_t *a, int32_t d) { return (int32_t)a->fw(MMW_LES_PITCH, d, 0); }
/* the song again from a fresh count-in, for step sc: auto 1 the demo catching its notes, 2 missing them, 0 your turn */
static void rle_begin(rl_t *les, mm_ctx_t *c, const mm_api_t *a, int sc, int auto_)
{
    les->n = sc == 1 ? 2 : 1;
    if (sc == 1) { les->nt[0] = 192; les->nd[0] = 13; les->nt[1] = 384; les->nd[1] = 2; }
    else { les->nt[0] = 384; les->nd[0] = 2; }
    a->fw(MMW_LES_PLAY, sc == 1 ? (1 << 8 | 1 << 16) : 1 << 16, auto_ == 1);
    a->fw(MMW_LES_STEP0, (intptr_t)(((rd_clock(a) >> 8) / 96u + 1u) * 4u + 16u), 0);   /* (from the next beat: four beats of count-in) */
    les->auto_ = auto_; les->next = 0; les->judge_k = -1; les->judge_t = -100000; les->rx0 = les->rx1 = les->rmt_rx; les->rt = -100000;
    c->les->prog = 0;
#ifdef RD_TEST                                   /* (tests) when the song's notes land, to press keys by */
    {
        int32_t j, k;
        printf("%6u ms  lesson step %d (%s): notes at", c->ms, sc, auto_ == 1 ? "demo" : auto_ == 2 ? "demo, missed" : "your turn");
        for (k = 0; k < 2; k++) for (j = 0; j < les->n; j++) printf(" %d", (int32_t)c->ms + rle_ms(c, rle_tick(les, k * les->n + j) - rle_now(a)));
        printf(" ms\n");
    }
#endif
}
static void rle_rock(rl_t *les, int lane, int32_t now)   /* Rock leaps to a lane */
{
    int32_t f = rd_ease(rd_clamp((now - les->rt) * 256 / 16, 0, 256));
    les->rx0 = les->rx0 + (les->rx1 - les->rx0) * f / 256; les->rx1 = rmt_lane_x(lane); les->rt = now; les->rmt_rx = les->rx1;
}
static void rle_sour(const rl_t *les, const mm_api_t *a, int32_t k)
{
    int32_t p = rle_pitch(a, les->nd[k % rd_max(1, les->n)]);
    a->snd(p + 1, 0, 260, MM_SAW, 2400, 2, 20); a->snd(p - 6, 0, 260, MM_SQUARE, 1300, 2, 20);
}
/* a frame of the song's notes: the demo's own catches and misses, or (your turn) the player's keys */
static void rle_judge(rl_t *les, mm_ctx_t *c, const mm_api_t *a, int32_t dt, int yours)
{
    mm_lesson_t *tp = c->les;
    int32_t now = rle_now(a), nowj = now - (dt * (int32_t)(c->bpm_q8 >> 8) * 96 / 60000) / 2, k;
    if (les->auto_ == 1)
        for (; rle_tick(les, les->next) <= now; les->next++) {   /* (the tune itself plays the note, on its step) */
            les->st[les->next & 7] = 1; les->judge_k = les->next; les->judge_t = now; rle_rock(les, rle_lane(les, les->next), now);
            a->snd(84 + RD_PEN[les->next % 5], 0, 180, MM_SINE, 900, 1, 40);
        }
    else if (les->auto_ == 2)
        for (; rle_tick(les, les->next) + LES_WIN < now; les->next++) { les->st[les->next & 7] = 3; les->judge_k = les->next; les->judge_t = now; rle_sour(les, a, les->next); }
    if (les->auto_ || !yours) {                  /* (DONE: what comes down goes by) */
        if (!les->auto_) while (rle_tick(les, les->next) + LES_WIN < now) { les->st[les->next & 7] = 0; les->next++; }
        return;
    }
    for (k = 0; k < MM_NKEY; k++) {              /* a key: the note on its way, if it is of the key's lane and in reach */
        int lane;
        int32_t d;
        if (!(c->kdown >> k & 1u)) continue;
        lane = rg_key_lane(c, (int)k, 4);
        rle_rock(les, lane, now); tp->ev = 0; tp->evk = k;
        d = rle_tick(les, les->next) - nowj;
        if (rle_lane(les, les->next) == lane && rd_abs(d) <= LES_WIN) {
            int j = (int)(les->next % les->n), perf = rd_abs(d) <= RG_PERFECT;
            les->st[les->next & 7] = (uint8_t)(perf ? 1 : 2); les->judge_k = les->next; les->judge_t = now;
            rd_mel(a, rle_pitch(a, les->nd[j]), 256, rle_ms(c, rd_max(0, d)));   /* (early: it waits for the beat) */
            if (perf) a->snd(84 + RD_PEN[j + 2], (uint32_t)rle_ms(c, rd_max(0, d)), 180, MM_SINE, 900, 1, 40);
            if (j == 0) tp->prog = 1; else if (tp->prog == j) tp->prog = j + 1;   /* (in order, in one pass) */
#ifdef RD_TEST
            printf("%6u ms  lesson: caught note %d, %s (%d ticks off)\n", c->ms, les->next, perf ? "PERFECT" : "GOOD", d);
#endif
            les->next++;
        } else a->snd(a->key_note(k) + 12, 0, 400, MM_TRI, 1500, 6, 120);   /* nothing of its lane in reach: its own note, quietly */
    }
    for (; rle_tick(les, les->next) + LES_WIN < nowj; les->next++) {   /* gone by untouched: sour, and the pass starts over */
        les->st[les->next & 7] = 3; les->judge_k = les->next; les->judge_t = now; rle_sour(les, a, les->next); tp->prog = 0;
#ifdef RD_TEST
        printf("%6u ms  lesson: missed note %d, the song goes round again\n", c->ms, les->next);
#endif
    }
}
static void rl_open(void *ls, mm_ctx_t *c, const mm_api_t *a)   /* HOME in CRYSTAL ROAD: the lesson's song in place of the tune */
{
    rl_t *les = (rl_t *)ls;
    les->ph = -1; les->step = -1; les->rmt_rx = 120;
    c->bpm_q8 = (uint32_t)a->fw(MMW_LES_SONG, 1, 0);   /* (the lesson's song: its tempo from now) */
    rle_begin(les, c, a, 0, 1);                  /* (the first step's song at once: the page is drawn before its first tick) */
}
static int rl_opening(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    (void)ls; (void)a; (void)dt;
    c->les->idle_max = c->les->step < 2 ? 0x7FFFFFFF : RD_IDLE_MS;   /* (its song goes round until the notes are caught) */
    return 0;
}
static int32_t rl_watch(void *ls, mm_ctx_t *c, const mm_api_t *a)   /* the first three: through the count-in and the step's notes */
{
    const rl_t *les = (const rl_t *)ls;
    mm_lesson_t *tp = c->les;
    if (les->step != tp->step || les->ph != MML_WATCH) return tp->pt + 1000;   /* (the song starts this frame) */
    return tp->pt + rle_ms(c, rd_max(0, les->nt[les->n - 1] + 144 - rle_now(a)));   /* (a beat and a half after its last note) */
}
static void rl_start(void *ls, mm_ctx_t *c, const mm_api_t *a)
{
    mm_lesson_t *l = c->les;
    (void)a;
    MV_MODE = 0; MV_SEEN = 1; MV_SONG = (int32_t)rl_game(ls)->track; MV_ALGO = 0;
    l->goal = l->step == 3 ? 3 : l->step == 1 ? 2 : 1;
}
static void rl_live(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    mm_lesson_t *l = c->les;
    if (l->step < 3) { rle_judge((rl_t *)ls, c, a, dt, l->phase == MML_TRY); return; }
    if (l->phase != MML_TRY) return;
    if (c->enc[MME_KNOB1]) {                     /* KNOB 1 through the modes, ALGO to another song */
        int32_t m = rd_clamp(MV_MODE + c->enc[MME_KNOB1], 0, 2);
        l->kev = 0;
        if (m != MV_MODE) { MV_MODE = m; MV_SEEN |= 1 << m; a->ui(79); }
    }
    if (c->enc[MME_ALGORITHM]) { MV_SONG = (int32_t)a->fw(MMW_SONG_NEXT, MV_SONG, c->enc[MME_ALGORITHM]); MV_ALGO = 1; a->ui(84); }
    l->prog = ((MV_SEEN >> 1) & 1) + ((MV_SEEN >> 2) & 1) + MV_ALGO;
}
static void rl_tick(void *ls, mm_ctx_t *c, const mm_api_t *a, int32_t dt)
{
    rl_t *les = (rl_t *)ls;
    mm_lesson_t *tp = c->les;
    if (les->ph != tp->phase || les->step != tp->step) {   /* each demo and each turn, the song afresh */
        les->ph = tp->phase; les->step = tp->step;
        if (tp->step < 3 && tp->phase == MML_WATCH) rle_begin(les, c, a, tp->step, tp->step == 2 ? 2 : 1);
        else if (tp->step < 3 && tp->phase == MML_TRY) { rle_begin(les, c, a, tp->step, 0); tp->goal = les->n; }
        else { a->fw(MMW_LES_PLAY, 0, 0); les->auto_ = 0; }   /* (done, or the last step: the melody whole, softly) */
    }
    if (tp->step < 3 && tp->phase == MML_WATCH) rle_judge(les, c, a, dt, 0);   /* (the demo's own catches) */
    if (tp->phase != MML_WATCH) return;
    if (tp->step == 3 && (MM_AT(tp, 1100) || MM_AT(tp, 2200) || MM_AT(tp, 3000))) a->ui(79);   /* (KNOB 1's clicks, ALGO's) */
}
/* the road under every step: L lanes, the beats coming down it to land on the line on the song's beat, mushrooms by it */
static void rmt_road_bg(const mm_ctx_t *c, const mm_api_t *a, int32_t L, int32_t now, int32_t beat)
{
    int32_t i, x, y, s, x2, y2, s2, ph = ((now % 96) + 96) % 96;
#if AC_WINTER
    if (WN_ON(a)) {                              /* (winter: the small road as the game's, its snow, banks and trees) */
        uint32_t tm = (uint32_t)a->fw(MMW_PAGE_MS, 0, 0);
        int fill = WN_FILL(a);
        a->alpha(150); wm_snow(a, tm, 91u, 9, 0, 240, 0, MT_RY1, 14, 1, WNC_SNOW); a->alpha(256);
        rd_w_road(a, rmt_rproj, fill, 1);
        rd_w_trees(a, rmt_rproj, now, rd_fdiv(now, 96), 384, 40, 170, tm, fill);   /* (near ones only: the modes' words are at its top) */
    }
#endif
    for (i = 0; i < 5; i++) {                    /* the beats coming down */
        int32_t z = 256 - (i * 96 - ph) * 256 / 384;
        if (z < 0 || z > 256) continue;
        rmt_rproj(-256, z, &x, &y, &s); rmt_rproj(256, z, &x2, &y2, &s2);
        a->alpha(30 + z / 3); a->hline(x, x2 + 1, y, RD_TH(MMC_TH_BANDS + (i & 3)));
    }
    for (i = 0; i <= L; i++) {                   /* the lanes */
        int32_t u_ = (i * 512 / L) - 256;
        rmt_rproj(u_, 0, &x, &y, &s); rmt_rproj(u_, 256, &x2, &y2, &s2);
        a->alpha(i == 0 || i == L ? 230 : !(i % (L / 4)) ? 90 : 40);
        a->line(x, y, x2, y2, i == 0 || i == L ? c->col[MMC_RIM] : RD_TH(MMC_TH_BANDS + 1));
    }
    a->alpha(256);
    for (i = 0; i < 4; i++) {                    /* mushrooms by the road, a beat apart */
        int32_t z = 256 - (i * 96 + 48 - ph) * 256 / 384;
        if (z < 0 || z > 256) continue;
        rmt_rproj((i & 1) ? 330 : -330, z, &x, &y, &s);
        a->alpha(70 + z / 2); a->mush(x, y, s * 200 / 256, c->col[MMC_CAP0 + i % 5], RD_TH(MMC_TH_STEM), beat);
    }
    a->alpha(256);
}
static void rmt_road_rock(const mm_api_t *a, int32_t x0, int32_t x1, int32_t f, uint32_t tm)
{
    int32_t hop = 12 * f * (256 - f) / 16384;
    a->rock(x0 + (x1 - x0) * f / 256, MT_RY1 - 6 - hop, 180, (int32_t)tm * 40, (tm % 3100u) < 150u ? 40 : 256);
}
/* steps A, B, C: the lesson's song on the road */
static int rmt_road_song(rl_t *les, mm_ctx_t *c, const mm_api_t *a, uint32_t tm, mm_scene_t *sc)
{
    static const int8_t KEY[4] = {4, 9, 16, 23}, SIDE[4] = {-1, -1, 1, 1};   /* (the key the thumb presses: a white one of the lane) */
    mm_lesson_t *tp = c->les;
    int32_t now = rle_now(a), ph = ((now % 96) + 96) % 96, beat = 256 - rd_min(256, ph * 256 / 40), k, x, y, s, n = 0, j;
    mm_hand_t *act = sc->hand;
    rmt_road_bg(c, a, 4, now, now < -384 ? 0 : beat);
    for (k = rd_max(0, les->next - 2); tp->phase != MML_DONE && rle_tick(les, k) - now <= 384; k++) {   /* the notes coming down */
        int32_t dz = rle_tick(les, k) - now, st = k < les->next ? les->st[k & 7] : 0, lane = rle_lane(les, k), lu = ((2 * lane + 1) * 512 / 8) - 256;
        mm_col_t col = RG_ZONE[lane];
        if (st == 0 && dz >= -LES_WIN) {         /* on its way (or waiting for its key, just past the line) */
            rmt_rproj(lu, 256 - dz * 256 / 384, &x, &y, &s);
            rg_crystal(c, a, x, y, s, col, beat, 1, 0);
            if (dz <= 96) sc->lit |= rmt_lane_bits(c, lane, 4);   /* its keys light a beat ahead */
        } else if (st == 3 && now - les->judge_t < 120 && k == les->judge_k) {   /* missed: gone dark */
            rmt_rproj(lu, 256 + (now - les->judge_t) * 64 / 120, &x, &y, &s);
            a->alpha(256 - (now - les->judge_t) * 256 / 120); rg_crystal(c, a, x, y, s, col, 0, 1, 1); a->alpha(256);
        }
    }
    if (les->judge_k >= 0 && now - les->judge_t < 60 && les->st[les->judge_k & 7] != 3) {   /* caught: shards, a ring, PERFECT */
        int32_t q = (now - les->judge_t) * 34 / 60, lane = rle_lane(les, les->judge_k);
        mm_col_t col = RG_ZONE[lane];
        x = rmt_lane_x(lane);
        a->alpha(256 - q * 7); a->circ(x, MT_RY1 - 6, 5 + q, col);
        for (j = 0; j < 7; j++) {
            int32_t an = -28000 + j * 9300, d0 = 3 + q, d1 = 7 + q * 2;
#if AC_WINTER
            if (WN_ON(a)) wm_flake(a, x + ((d1 * rd_cos(a, an)) >> 14), MT_RY1 - 8 + ((d1 * a->sin(an)) >> 14), 2 + (j & 1), j & 1 ? c->col[MMC_TEXT] : col); else   /* (snowflakes for shards) */
#endif
            a->line2(x + ((d0 * rd_cos(a, an)) >> 14), MT_RY1 - 8 + ((d0 * a->sin(an)) >> 14), x + ((d1 * rd_cos(a, an)) >> 14), MT_RY1 - 8 + ((d1 * a->sin(an)) >> 14), j & 1 ? c->col[MMC_TEXT] : col);
        }
        a->alpha(256 - (now - les->judge_t) * 256 / 60);
        a->fit(x, MT_RY1 - 30 - (now - les->judge_t) / 4, 100, RD_TR(les->st[les->judge_k & 7] == 1 ? RT_PERFECT : RT_GOOD), les->st[les->judge_k & 7] == 1 ? c->col[MMC_TEXT] : c->col[MMC_PAD], 1);
        a->alpha(256);
    }
    if (les->judge_k >= 0 && les->st[les->judge_k & 7] == 3 && now - les->judge_t < 150) {   /* a hole where the note was */
        a->alpha(200 - (now - les->judge_t) * 200 / 150); a->fit(120, 30, 200, "\xE2\x99\xAA ?", c->col[MMC_MUTE], 2); a->alpha(256);
    }
    if (now < 0 && now >= -384) {                /* the count-in: 1 2 3 4, large, on its beats */
        char cnt[2];
        cnt[0] = (char)('1' + (now + 384) / 96); cnt[1] = 0;
        a->alpha(beat); a->fit(120, 22, 60, cnt, c->col[MMC_TEXT], 3); a->alpha(256);
    }
    a->alpha(150 + beat * 106 / 256); a->rect(4, MT_RY1, 232, 2, c->col[MMC_RIM]); a->alpha(256);
    rmt_road_rock(a, les->rx0, les->rx1, rd_ease(rd_clamp((now - les->rt) * 256 / 16, 0, 256)), tm);
    if (les->auto_ && tp->phase == MML_WATCH)    /* the demo: a thumb on each note's key, pressing it on the beat (or not) */
        for (j = 0; j < les->n; j++) {
            int lane = (int)(les->nd[j] * 4 / 16);
            int32_t p = (now - les->nt[j] + LES_LOOP / 2) / LES_LOOP, age = rle_ms(c, now - (p * LES_LOOP + les->nt[j]));
            if (now - les->nt[j] + LES_LOOP / 2 < 0) age = -1000;
            act[n].kind = MMH_THUMB; act[n].a = (uint8_t)rmt_bit(KEY[lane]); act[n].side = SIDE[lane];
            act[n].f = les->auto_ == 1 ? rl_press(age) : 0; act[n].sl = 0; n++;
            if (les->auto_ == 1) a->press(rmt_bit(KEY[lane]), age, 0);   /* (age 0 .. 419: the drawn key goes down) */
        }
    return (int)n;
}
/* the scene: the road small, at the top. The last step: KNOB 1 turns from PEBBLE to ROCK to CRYSTAL, ALGO to another
 * song (the demo, or the player's) */
static int rl_scene(void *ls, mm_ctx_t *c, const mm_api_t *a, mm_scene_t *sc)
{
    rl_t *les = (rl_t *)ls;
    mm_lesson_t *l = c->les;
    int lv = l->phase == MML_TRY || l->phase == MML_DONE;
    int32_t step = l->step, u = sc->u, now = rle_now(a), beat = 256 - rd_min(256, (((now % 96) + 96) % 96) * 256 / 40), n = 0, k, L;
    uint32_t tm = (uint32_t)a->fw(MMW_PAGE_MS, 0, 0);
    const rd_t *gh = rl_game(ls);
    int sel;
    mm_hand_t *act = sc->hand;
    if (lv && step == 3) { u = 1000; sc->u = 1000; sc->glow = 1u << MMK_K1 | 1u << MMK_ALGO; }
    if (step < 3) {
        /* (the words: each step's two lines a bar each, on the song's bars) */
        sc->alt = rle_now(a) >= 0 && (rle_now(a) / 384) & 1;
        sc->n = rmt_road_song(les, c, a, tm, sc);
        if (!lv) sc->u = 1000;                   /* (the song's own count-in: no fade) */
        if (lv) sc->n = 0;
        return 0;
    }
    sc->alt = 0;
    L = lv ? 4 << MV_MODE : u < 1100 ? 4 : u < 2200 ? 8 : 16;
    sel = L == 4 ? 0 : L == 8 ? 1 : 2;
    rmt_road_bg(c, a, L, now, beat);
    a->alpha(150 + beat * 106 / 256); a->rect(4, MT_RY1, 232, 2, c->col[MMC_RIM]); a->alpha(256);
    rmt_road_rock(a, 120, 120, 256, tm);
    for (k = 0; k < 3; k++) {
        int32_t mx = 44 + k * 76;
        if (k == sel) { a->alpha(220); a->rect(mx - 32, 4, 64, 15, c->col[MMC_PANEL]); a->alpha(256); a->box(mx - 32, 4, 64, 15, c->col[MMC_CAP0]); }
        a->fit(mx, 8, 60, RD_MODE[k], k == sel ? c->col[MMC_TEXT] : c->col[MMC_MUTE], 1);
    }
    {   /* and ALGO, to another song: its name under the modes */
        uint32_t song = lv ? (uint32_t)MV_SONG : u < 3000 ? gh->track : (uint32_t)a->fw(MMW_SONG_NEXT, (intptr_t)gh->track, 1);
        a->alpha(lv || u >= 2300 ? 256 : 110); a->fit(120, 24, 220, rd_song_name(a, song), rd_song_col(c, song), 1); a->alpha(256);
    }
    if (!lv) {
        act[n].kind = MMH_PINCH; act[n].a = MMK_K1; act[n].side = 1; act[n].f = (u > 700 && u < 1150) || (u > 1800 && u < 2250);
        act[n].sl = rd_max(rl_in(u), rl_out(u, 4200)); n++;
        act[n].kind = MMH_PINCH; act[n].a = MMK_ALGO; act[n].side = -1; act[n].f = u > 2700 && u < 3150;
        act[n].sl = rd_max(rl_in(u - 2300), rl_out(u, 4200)); n++;
    }
    sc->lit = 0; sc->n = n;
    return 0;
}
static const mm_tutor_t RD_LESSON = {
    4, 1u << 2, {0, 0}, sizeof(rl_t), 0,         /* four steps; the third only shown (a crystal missed) */
    {0, 0, 0, 4200},                             /* (the first three: as long as the song takes, rl_watch) */
    {RD_W1, RD_W1B, RD_W2, RD_W2B, RD_W3, 0, RD_W4, 0},
    rl_open, rl_opening, rl_tick, rl_watch, rl_start, rl_live, rl_scene, 0,
};

/* its sign on the cabinet (the firmware draws the three's own cabinets; this is for a page that shows the sign): a
 * crystal over a road */
static const uint8_t RD_SIGN[32] = {
    0x01, 0x80, 0x03, 0xC0, 0x07, 0xE0, 0x0F, 0xF0, 0x07, 0xE0, 0x03, 0xC0, 0x01, 0x80, 0x00, 0x00,
    0x03, 0xC0, 0x04, 0x20, 0x08, 0x10, 0x10, 0x08, 0x22, 0x44, 0x40, 0x02, 0x80, 0x01, 0xFF, 0xFF,
};

MM_MACHINE(road) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(rd_t), 0, 101, 0, 0,   /* (101: the winter skin's file of version 1, docs/WINTER.md: an FM-1 that
                                                    holds main's takes this one as newer, and says so on its card) */
#else
    MM_MAGIC, MM_API, sizeof(rd_t), 0, 1, 0, 0,
#endif
    0, 0, 0, MMF_SIDES | MMF_TUTOR | MMF_CARD,   /* its colour (the first); its own hearts, tickets and cards */
    "CRYSTAL ROAD", RD_HELP, RD_SIGN,
    road_start, road_tick_all, road_draw,
    &RD_LESSON,
};
