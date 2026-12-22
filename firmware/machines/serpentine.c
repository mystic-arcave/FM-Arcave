/* SPDX-License-Identifier: GPL-3.0-only */
/* SERPENTINE: Rock gathers a song, note by note, and the notes follow him in a line that he must never roll into.
 *
 * The board is one bar of the song as a piano roll: sixteen columns, its sixteen steps, and sixteen rows, the
 * keyboard's ladder (low notes at the foot). The song is one of the jukebox's, or the player's own, chosen on the
 * card with the ALGORITHM knob as on CRYSTAL ROAD; its tempo is the game's speed, and each song has its own picture.
 * The tune plays under the game without the melody's notes (CRYSTAL ROAD's chart of it: MMW_CHART, MMW_SOLO). The next
 * note of the melody lies bright on the board where the piano roll has it, the two after it faintly. Rock rolls a
 * cell on every sixteenth of the song. Rolled into, the bright note sounds, joins the line behind him, and from then
 * on plays in the song at its own place every time the song comes round: the melody fills in as it is gathered, and
 * the beads of the line light up as their notes sound. A verse is the melody of the song's first four bars (a song of
 * eight bars plays its other four itself, as an answer). The second verse puts each note in again an octave up, the
 * third an octave down; three verses are the song, complete.
 *
 *   PEBBLE   a note a beat; the board's edges lead round to the other side; the song ends a third faster
 *   ROCK     a note a half beat; the edges are walls; it ends nearly half as fast again
 *   CRYSTAL  every note; walls; it ends more than half as fast again, and a miss does not slow it
 * Three hearts in each.
 *
 * The song speeds up (Ben, 2026-12-04: "the BPM slowly speeds up for each song to make it more interesting as it goes
 * along and possible to get to a win faster"): every note gathered pushes the tempo a little, from the song's own at
 * the start to the mode's top at the last note (never over SN_TOP); the whole song goes faster, and Rock with it. A
 * miss lets it fall back by half a verse's worth (not in CRYSTAL). The tempo is the firmware's (MMW_TEMPO): a firmware
 * from before MM_REV 4 answers nothing and the song keeps its tempo, as it does while another clock leads (LINK).
 * SN_SPEEDUP 0 builds the game without it.
 *
 * Rolling into the line (or a wall) takes a heart and breaks the line: its notes stay in the song, Rock starts again
 * from the middle on the next bar line. A verse gathered gives a heart back.
 *
 * The controls (Ben, 2026-12-04): the left three knobs (SELECT, PRESETS, ALGORITHM) turn Rock up and down, the right
 * four (KNOB 1-4) left and right, clockwise up and right. Or the keys, lit while a game is on: at the right end of the
 * keyboard the bottom row's last three are left, down, right and the top row's last is up; at the left end the bottom
 * row's first three and the top row's first, the same way. Every other key plays its note of the tune.
 *
 * Power-ups lie on the board now and then, one for each of the buttons FX, SEL, ENV and LFO. Rolled into, it waits in
 * that button: the button pulses on the beat (MMW_LEDS) and its box in the picture too; pressed, it is used.
 *   FX   ECHO       four bars as an echo: through the line and round the edges, nothing hurts
 *   SEL  HALF TIME  four bars at half the speed
 *   ENV  RELEASE    the far half of the line is let go (its notes stay in the song)
 *   LFO  SWEEP      four bars in which the bright note drifts toward Rock, a cell a beat
 *
 * What it keeps (c->keep, with its slot): how far each song has been gathered in each mode, three bits each (0 never
 * played; 1, 2 the first verse begun, half gathered; 3, 4 one verse and the second begun, half; 5, 6 two; 7 all three:
 * a crystal a verse, a half crystal for half a verse). ROCK and CRYSTAL open by the firmware's one rule
 * (MMW_MODES_OPEN): here, a verse gathered in PEBBLE.
 *
 * Machine number 17, MM_API 3 (it draws its own cards as CRYSTAL ROAD does, MMF_CARD, and reaches the songs through
 * a->fw). MM_REV 4: MMF_SONG has the firmware treat it as it treats CRYSTAL ROAD (the jukebox on at the slowest song,
 * the three left knobs turn the song on the cards, slowest first, and are the game's own while one is on). A firmware
 * from before that (0.31) turns the jukebox with ALGORITHM alone, with its banner, and during a game too: the game
 * puts its song back at once and takes the turn as its own all the same.
 *
 * Its cabinet in the cave is its own (MMF_CAB, sn_cabinet): a firmware from before MM_REV 4 stands it in the plain one
 * with its sign. */
#include "../src/arcave/mm.h"
#ifndef AC_WINTER
#define AC_WINTER 1                              /* the winter skin (docs/WINTER.md); 0: the machine as main has it */
#endif
#if AC_WINTER
#include "wn_mm.h"
#endif

#if defined DINGHY_HOST && !defined MM_MODULE
#define SN_LOG(...) printf(__VA_ARGS__)
#else
#define SN_LOG(...) ((void)0)
#endif

#define SN_N 16                                  /* cells each way */
#define SN_CELL 13
#define SN_BX 16                                 /* the board's corner */
#define SN_BY 30
#define SN_BW (SN_N * SN_CELL)
#define SN_RING 256u                             /* the line's cells, round and round */
#define SN_LEN_MAX 200
#define SN_SONGS 6                               /* (ac_music.h JUKE_N) */
#define SN_BAR 384                               /* ticks, 96 a beat */
#define SN_POWER 4                               /* bars a power lasts */
#define SN_NBIT 16
#define SN_NEVER (-1000000)                      /* a power's end when it is not at work */
#define SN_CAP 3                                 /* its colour of the five */
#define SN_IV 24                                 /* ticks a cell: a sixteenth (HALF TIME: an eighth) */
#define SN_CN 64                                 /* the steps of a song that are gathered: its first four bars */
#define SN_HEARTS 3
#ifndef SN_SPEEDUP
#define SN_SPEEDUP 1                             /* the song speeds up as it is gathered */
#endif
#define SN_PX(x) (SN_BX + (x) * SN_CELL + SN_CELL / 2)
#define SN_PY(y) (SN_BY + (y) * SN_CELL + SN_CELL / 2)
#define SN_TH(i) ((mm_col_t)a->fw(MMW_THEME, (i), 0))
#define SN_TR(i) ((const char *)a->fw(MMW_ROAD_TEXT, (i), 0))
/* the firmware's texts by MMW_ROAD_TEXT's number (machines/road.c RT_) */
enum { SNT_NEWMODES, SNT_NEWBEST, SNT_PLAY_AGAIN, SNT_SONG, SNT_BEST, SNT_MODE, SNT_RECFIRST, SNT_PLAY_START, SNT_GAMEOVER };
/* touch places (web/emu/touch_places.h; a button in an argument is mm.h's MMB_, a knob MME_) */
enum { SN_TCH_NONE, SN_TCH_BTN, SN_TCH_KEY, SN_TCH_ENC, SN_TCH_LINE };
#define SN_TCHE(enc, px, fl) ((uint32_t)(enc) | (uint32_t)(px) << 4 | (uint32_t)(fl) << 12)
#define SN_TCHE_NEG 2u
#define SN_TCHE_ONE 4u
#define SN_TCHE_TAP 8u
#define SN_TCHL(id, sel, menc, denc, ok, fl) ((uint32_t)(id) | (uint32_t)((sel) ? 1 : 0) << 8 | (uint32_t)(menc) << 9 | (uint32_t)(denc) << 12 | (uint32_t)(ok) << 15 | (uint32_t)(fl) << 19)
#define SN_NOENC 7
#define SN_NOBTN 15
#define SN_TCHK_ONLY 0x100u

enum { SN_R, SN_D, SN_L, SN_U };                 /* a direction; its opposite: ^ 2 */
static const int8_t SN_DX[4] = {1, 0, -1, 0}, SN_DY[4] = {0, 1, 0, -1};
/* the keys that steer: bottom row 0 2 4 and top row 1 at the left end, bottom row 23 24 26 and top row 25 at the right */
#define SN_KL (1u << 0 | 1u << 23)
#define SN_KD (1u << 2 | 1u << 24)
#define SN_KR (1u << 4 | 1u << 26)
#define SN_KU (1u << 1 | 1u << 25)
#define SN_KEYS (SN_KL | SN_KD | SN_KR | SN_KU)
static const uint8_t SN_TURNKEY[4] = {16, 9, 12, 19};   /* a turn's own small note: that key's, of the tune */
enum { SNP_FX, SNP_SEL, SNP_ENV, SNP_LFO, SNP_N };
static const uint8_t SN_PBTN[SNP_N] = {MMB_FX, MMB_SCL, MMB_ENV, MMB_LFO};
static const char *const SN_PLBL[SNP_N] = {"FX", "SEL", "ENV", "LFO"};
static const char *const SN_PNAME[SNP_N] = {"ECHO", "HALF TIME", "RELEASE", "SWEEP"};
static const char *const SN_MODE[3] = {"PEBBLE", "ROCK", "CRYSTAL"};
static const uint8_t SN_GROUP[3] = {4, 2, 1}, SN_PWEVERY[3] = {5, 6, 8};
/* the speed-up: the tempo at the last note, in hundredths of the song's own, and never over this many tenths of a BPM */
static const uint16_t SN_FAST[3] = {133, 145, 160}, SN_TOP[3] = {1500, 1600, 1700};
static const mm_col_t SN_ZONE[4] = {MM_RGB(255, 214, 40), MM_RGB(255, 255, 255), MM_RGB(40, 224, 96), MM_RGB(48, 112, 255)};
enum { SNM_NONE, SNM_MISS, SNM_VERSE, SNM_GOT, SNM_USE };

static const char *const SN_HELP[7] = {
    "ROLL INTO THE BRIGHT NOTE\nIT JOINS YOUR LINE AND PLAYS IN THE SONG\nNEVER ROLL INTO YOUR OWN LINE\nLEFT 3 KNOBS: UP AND DOWN\nRIGHT 4 KNOBS: LEFT AND RIGHT\nOR THE 4 LIT KEYS AT EITHER END\nA BUTTON PULSES, FX TO LFO: PRESS IT\nKNOB 1: DIFFICULTY\nALGO KNOB: CHOOSE SONG",
    "ROLLE IN DIE HELLE NOTE\nSIE REIHT SICH EIN UND SPIELT IM LIED MIT\nROLLE NIE IN DEINE EIGENE REIHE\nLINKE 3 KN\xC3\x96PFE: HOCH UND RUNTER\nRECHTE 4 KN\xC3\x96PFE: LINKS UND RECHTS\nODER DIE 4 LEUCHTENDEN TASTEN AN JEDEM ENDE\nEINE TASTE PULSIERT, FX BIS LFO: DR\xC3\x9C" "CKE SIE\nKNOB 1: SCHWIERIGKEIT\nALGO-KNOPF: LIED W\xC3\x84HLEN",
    "RUL IND I DEN LYSE TONE\nDEN SLUTTER SIG TIL DIN R\xC3\x86KKE OG SPILLER MED I SANGEN\nRUL ALDRIG IND I DIN EGEN R\xC3\x86KKE\nDE 3 VENSTRE KNAPPER: OP OG NED\nDE 4 H\xC3\x98JRE KNAPPER: VENSTRE OG H\xC3\x98JRE\nELLER DE 4 LYSENDE TANGENTER I HVER ENDE\nEN KNAP PULSERER, FX TIL LFO: TRYK P\xC3\x85 DEN\nKNOB 1: SV\xC3\x86RHEDSGRAD\nALGO-KNAP: V\xC3\x86LG SANG",
    "ROULE SUR LA NOTE QUI BRILLE\nELLE REJOINT TA FILE ET JOUE DANS LA CHANSON\nNE ROULE JAMAIS SUR TA PROPRE FILE\nLES 3 BOUTONS DE GAUCHE : HAUT ET BAS\nLES 4 BOUTONS DE DROITE : GAUCHE ET DROITE\nOU LES 4 TOUCHES ALLUM\xC3\x89" "ES \xC3\x80 CHAQUE BOUT\nUN BOUTON CLIGNOTE, DE FX \xC3\x80 LFO : APPUIE DESSUS\nKNOB 1 : DIFFICULT\xC3\x89\nBOUTON ALGO : CHOISIR LA CHANSON",
    "RUEDA HASTA LA NOTA BRILLANTE\nSE UNE A TU FILA Y SUENA EN LA CANCI\xC3\x93N\nNUNCA RUEDES CONTRA TU PROPIA FILA\nLOS 3 MANDOS IZQUIERDOS: ARRIBA Y ABAJO\nLOS 4 MANDOS DERECHOS: IZQUIERDA Y DERECHA\nO LAS 4 TECLAS ENCENDIDAS DE CADA EXTREMO\nUN BOT\xC3\x93N PARPADEA, DE FX A LFO: P\xC3\x9ALSALO\nKNOB 1: DIFICULTAD\nMANDO ALGO: ELIGE CANCI\xC3\x93N",
    "PARLAK NOTAYA YUVARLAN\nSIRANA KATILIR VE \xC5\x9E" "ARKIDA \xC3\x87" "ALAR\nKEND\xC4\xB0 SIRANA ASLA \xC3\x87" "ARPMA\nSOLDAK\xC4\xB0 3 D\xC3\x9C\xC4\x9EME: YUKARI VE A\xC5\x9E" "A\xC4\x9EI\nSA\xC4\x9E" "DAK\xC4\xB0 4 D\xC3\x9C\xC4\x9EME: SOL VE SA\xC4\x9E\nYA DA \xC4\xB0K\xC4\xB0 U\xC3\x87TAK\xC4\xB0 YANAN 4 TU\xC5\x9E\nFX \xC4\xB0LE LFO ARASI B\xC4\xB0R TU\xC5\x9E YANIP S\xC3\x96NER: ONA BAS\nKNOB 1: ZORLUK\nALGO D\xC3\x9C\xC4\x9EMES\xC4\xB0: \xC5\x9E" "ARKI SE\xC3\x87",
    "ROL DE HELDERE NOOT IN\nHIJ SLUIT AAN IN JE RIJ EN SPEELT MEE IN HET LIEDJE\nROL NOOIT TEGEN JE EIGEN RIJ\nDE 3 LINKER KNOPPEN: OMHOOG EN OMLAAG\nDE 4 RECHTER KNOPPEN: LINKS EN RECHTS\nOF DE 4 VERLICHTE TOETSEN AAN ELK UITEINDE\nEEN KNOP KNIPPERT, FX TOT LFO: DRUK EROP\nKNOB 1: MOEILIJKHEID\nALGO-KNOP: KIES EEN LIEDJE"
};
static const char *const SN_VERSE[7] = {
    "VERSE",
    "STROPHE",
    "VERS",
    "COUPLET",
    "ESTROFA",
    "KITA",
    "COUPLET"
};
static const char *const SN_KNOBS[7] = {
    "LEFT KNOBS \xE2\x86\x91\xE2\x86\x93  RIGHT KNOBS \xE2\x86\x90\xE2\x86\x92",
    "LINKE KN\xC3\x96PFE \xE2\x86\x91\xE2\x86\x93  RECHTE \xE2\x86\x90\xE2\x86\x92",
    "VENSTRE KNAPPER \xE2\x86\x91\xE2\x86\x93  H\xC3\x98JRE \xE2\x86\x90\xE2\x86\x92",
    "BOUTONS GAUCHE \xE2\x86\x91\xE2\x86\x93  DROITE \xE2\x86\x90\xE2\x86\x92",
    "MANDOS IZQ. \xE2\x86\x91\xE2\x86\x93  DER. \xE2\x86\x90\xE2\x86\x92",
    "SOL D\xC3\x9C\xC4\x9EMELER \xE2\x86\x91\xE2\x86\x93  SA\xC4\x9E \xE2\x86\x90\xE2\x86\x92",
    "LINKER KNOPPEN \xE2\x86\x91\xE2\x86\x93  RECHTER \xE2\x86\x90\xE2\x86\x92"
};
static const char *const SN_KEYS4[7] = {
    "OR THE LIT KEYS",
    "ODER DIE LEUCHTENDEN TASTEN",
    "ELLER DE LYSENDE TANGENTER",
    "OU LES TOUCHES ALLUM\xC3\x89" "ES",
    "O LAS TECLAS ENCENDIDAS",
    "YA DA YANAN TU\xC5\x9ELAR",
    "OF DE VERLICHTE TOETSEN"
};
static const char *const SN_PRESS[7] = {
    "PRESS",
    "DR\xC3\x9C" "CKE",
    "TRYK",
    "APPUIE SUR",
    "PULSA",
    "BAS:",
    "DRUK OP"
};


static int32_t sn_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t sn_max(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t sn_abs(int32_t a) { return a < 0 ? -a : a; }
static int32_t sn_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t sn_ease(int32_t t)
{
    t = sn_clamp(t, 0, 256);
    return t < 128 ? (2 * t * t) >> 8 : 256 - ((2 * (256 - t) * (256 - t)) >> 8);
}
static int32_t sn_pulse(const mm_api_t *a, uint32_t ms, uint32_t period) { return 128 + (a->sin((int32_t)((ms % period) * 65536u / period)) >> 7); }
/* colour d a32 of 32 of the way to s: what a->alpha would blend, worked out once, so a large area is filled solid (the
 * FM-1 fills a solid pixel several times faster than it blends one) */
static mm_col_t sn_mix(mm_col_t d, mm_col_t s, uint32_t a32)
{
    uint32_t dd = (d | (uint32_t)d << 16) & 0x07E0F81Fu, ss = (s | (uint32_t)s << 16) & 0x07E0F81Fu;
    dd = (dd + (((ss - dd) * a32) >> 5)) & 0x07E0F81Fu;
    return (mm_col_t)(dd | dd >> 16);
}
static int32_t sn_mod(int32_t v, int32_t m) { return ((v % m) + m) % m; }
static const char *sn_word(const mm_ctx_t *c, const char *const *w) { const char *t = w[c->lang < 7 ? c->lang : 0]; return t ? t : w[0]; }

typedef struct { uint16_t step; uint8_t x, y, on, rsv; } sn_vis_t;   /* a note lying on the board */
typedef struct { int16_t x, y, vx, vy, t; uint8_t col, rsv; } sn_bit_t;   /* a bead flying off (sixteenths of a dot) */
typedef struct {
    uint8_t init, mode, state, track;            /* state: the frame's, as last seen */
    uint8_t card_track, played, cleared, unlocked, newbest, gems, playing, demo_track, demo_mode;
    uint8_t dir, nq, q[2], verse, grew, half, still;   /* still: waiting where he is (the picture does not slide) */
    uint8_t stock[SNP_N], pw_on, pw_kind, pw_x, pw_y, pw_next, msg, msg_arg;
    int32_t swap_t, swap_dir;
    uint32_t t0, held;                           /* the tick of the song's step 0; the ticks the game was held, as last seen */
    int32_t n, total, got, got_all;              /* the song's steps, a verse's notes; gathered in this verse, in the game */
    int32_t cn, pace;                            /* the steps gathered from (SN_CN at most); how far the tempo has been pushed, in notes */
    int32_t next_move, last_move, moves, sched, last_eat, last_beat;
    int32_t act[SNP_N];                          /* each power: the tick it lasts to */
    int32_t pw_until, pw_count;
    int32_t got_t[SNP_N];                        /* each power: the tick it was gathered */
    int32_t eat_t, eat_x, eat_y, eat_pts, crash_t, sing_t, sing_step, msg_t;
    uint16_t h, len;                             /* the ring's head; Rock and his beads */
    uint8_t bx[SN_RING], by[SN_RING];
    uint16_t nl[SN_LEN_MAX];                     /* bead i (1 ..): the step of its note, nl[i - 1] */
    uint8_t eat[3][64];                          /* each verse: the notes gathered, a bit a step */
    sn_vis_t vis[3];                             /* the bright note and the two after it */
    sn_bit_t bit[SN_NBIT];
} sn_t;

/* ---------------------------------------------------------------- the firmware's, by number */
static uint32_t sn_clock(const mm_api_t *a) { return (uint32_t)a->fw(MMW_CLOCK, 0, 0); }
static int32_t sn_tm(const mm_api_t *a) { return (int32_t)a->fw(MMW_GAME_MS, 0, 0); }
static const uint8_t *sn_chart(const mm_api_t *a) { return (const uint8_t *)a->fw(MMW_CHART_PTR, 0, 0); }
static int32_t sn_chart_n(const mm_api_t *a) { return (int32_t)a->fw(MMW_CHART_N, 0, 0); }
static uint32_t sn_track_now(const mm_api_t *a) { return (uint32_t)a->fw(MMW_TUNE, 0, 0) & 255u; }
static int sn_juke_on(const mm_api_t *a) { return (int)((uint32_t)a->fw(MMW_TUNE, 0, 0) >> 8 & 1u); }
static int32_t sn_open(const mm_api_t *a) { return (int32_t)a->fw(MMW_MODES_OPEN, 0, 0); }
static void sn_solo(const mm_api_t *a, int32_t n) { a->fw(MMW_SOLO, n, 0); }
static int32_t sn_demo(const mm_api_t *a) { return (int32_t)a->fw(MMW_DEMO, -1, 0); }
static int sn_take_n(const mm_api_t *a) { return (int)a->fw(MMW_TAKE_N, 0, 0); }
static void sn_num(const mm_api_t *a, char *b, int32_t v) { a->fw(MMW_NUM, (intptr_t)b, v); }
static const char *sn_song_name(const mm_api_t *a, uint32_t t) { return (const char *)a->fw(MMW_SONG_NAME, (intptr_t)(t % SN_SONGS), 0); }
static uint32_t sn_bpm(const mm_api_t *a, uint32_t t) { return (uint32_t)a->fw(MMW_SONG_BPM, (intptr_t)(t % SN_SONGS), 0); }
static void sn_sfx_ex(const mm_api_t *a, int32_t note, int32_t dur, int32_t wave, int32_t vol, int32_t att, int32_t send, int32_t sweep)
{
    int32_t v[10];
    v[0] = note; v[1] = 0; v[2] = dur; v[3] = wave; v[4] = vol; v[5] = att; v[6] = send; v[7] = 0; v[8] = 0; v[9] = sweep;
    a->fw(MMW_SFX_EX, (intptr_t)v, 0);
}
/* each song its colour, as on CRYSTAL ROAD (9: the light of the dish) */
static const uint8_t SN_SCOL[SN_SONGS] = {9, 3, 0, 4, 1, 2};
static mm_col_t sn_song_col(const mm_ctx_t *c, uint32_t t) { t %= SN_SONGS; return SN_SCOL[t] > 4 ? c->col[MMC_PAD] : c->col[MMC_CAP0 + SN_SCOL[t]]; }
static int32_t sn_gt(const sn_t *s, const mm_api_t *a) { return (int32_t)((sn_clock(a) >> 8) - s->t0); }   /* the game's tick */
static uint32_t sn_ms(const mm_ctx_t *c, int32_t ticks) { return ticks > 0 ? (uint32_t)ticks * 60000u / (sn_max(40, (int32_t)(c->bpm_q8 >> 8)) * 96u) : 0u; }
static mm_col_t sn_zone(const uint8_t *ch, int32_t st) { return SN_ZONE[sn_clamp(ch[st] - 1, 0, 15) / 4]; }
/* the tempo the game wants now, in tenths of a BPM: the song's own, pushed toward the mode's top by the notes gathered */
static int32_t sn_tempo10(const sn_t *s, const mm_api_t *a)
{
    int32_t base = (int32_t)sn_bpm(a, s->track) * 10, top = sn_min(base * SN_FAST[s->mode] / 100, SN_TOP[s->mode]);
    if (!SN_SPEEDUP || top < base) top = base;
    return base + (top - base) * sn_clamp(s->pace, 0, 3 * s->total) / sn_max(1, 3 * s->total);
}

/* ---------------------------------------------------------------- what is kept: three bits a song and mode */
static int32_t sn_lvl(const mm_ctx_t *c, int32_t t, int32_t m)
{
    uint32_t b = (uint32_t)(t % SN_SONGS * 3 + m) * 3u;
    return (int32_t)((c->keep[b >> 3] | (uint32_t)c->keep[(b >> 3) + 1u] << 8) >> (b & 7u) & 7u);
}
static void sn_lvl_set(mm_ctx_t *c, int32_t t, int32_t m, int32_t v)
{
    uint32_t b = (uint32_t)(t % SN_SONGS * 3 + m) * 3u, w = c->keep[b >> 3] | (uint32_t)c->keep[(b >> 3) + 1u] << 8;
    w = (w & ~(7u << (b & 7u))) | ((uint32_t)v & 7u) << (b & 7u);
    c->keep[b >> 3] = (uint8_t)w; c->keep[(b >> 3) + 1u] = (uint8_t)(w >> 8);
}
static int32_t sn_lvl_gems(int32_t v) { return v >= 7 ? 3 : v >= 5 ? 2 : v >= 3 ? 1 : 0; }

/* ---------------------------------------------------------------- the board's cells */
static int sn_bitat(const uint8_t *e, int32_t st) { return e[st >> 3] >> (st & 7) & 1; }
static int sn_taken(const sn_t *s, int32_t x, int32_t y, int body, int skip)
{
    int32_t i;
    for (i = 0; i < 3; i++) if (i != skip && s->vis[i].on && s->vis[i].x == x && s->vis[i].y == y) return 1;
    if (s->pw_on && s->pw_x == x && s->pw_y == y) return 1;
    if (body) for (i = 0; i < s->len; i++) if (s->bx[(s->h + (uint32_t)i) & 255u] == x && s->by[(s->h + (uint32_t)i) & 255u] == y) return 1;
    return 0;
}
/* the free cell nearest (*px, *py), itself first, then ring by ring, always in the same order */
static void sn_near(const sn_t *s, int32_t *px, int32_t *py, int body, int skip)
{
    int32_t d, dy, k, x, y;
    for (d = 0; d < 2 * SN_N; d++)
        for (dy = -d; dy <= d; dy++)
            for (k = 0; k < 2; k++) {
                int32_t dx = d - sn_abs(dy);
                if (k && !dx) continue;
                x = *px + (k ? -dx : dx); y = *py + dy;
                if (x < 0 || x >= SN_N || y < 0 || y >= SN_N) continue;
                if (!sn_taken(s, x, y, body, skip)) { *px = x; *py = y; return; }
            }
}
/* the notes on the board: the first three of the verse not gathered yet, each where the piano roll has it (its step of
 * the bar across, its height up); the bright one never under the line */
static void sn_vis_fill(sn_t *s, const uint8_t *ch)
{
    int32_t j, st = -1, x, y;
    for (j = 0; j < 3; j++) {
        if (s->vis[j].on) { st = s->vis[j].step; continue; }
        for (st = st + 1; st < s->cn; st++) if (ch[st] && !sn_bitat(s->eat[s->verse], st)) break;
        if (st >= s->cn) break;
        x = st % SN_N; y = SN_N - 1 - sn_clamp(ch[st] - 1, 0, SN_N - 1);
        sn_near(s, &x, &y, j == 0, j);
        s->vis[j].step = (uint16_t)st; s->vis[j].x = (uint8_t)x; s->vis[j].y = (uint8_t)y; s->vis[j].on = 1;
    }
    if (s->vis[0].on && sn_taken(s, s->vis[0].x, s->vis[0].y, 1, 0)) {
        x = s->vis[0].x; y = s->vis[0].y;
        sn_near(s, &x, &y, 1, 0);
        s->vis[0].x = (uint8_t)x; s->vis[0].y = (uint8_t)y;
    }
}
static void sn_bit_add(sn_t *s, const mm_api_t *a, int32_t x, int32_t y, uint32_t col, uint32_t salt)
{
    int32_t k;
    for (k = 0; k < SN_NBIT; k++)
        if (s->bit[k].t <= 0) {
            uint32_t h = a->hash(salt * 13u + (uint32_t)k);
            s->bit[k].x = (int16_t)(x * 16); s->bit[k].y = (int16_t)(y * 16);
            s->bit[k].vx = (int16_t)((int32_t)(h % 49u) - 24); s->bit[k].vy = (int16_t)(-30 - (int32_t)(h >> 8) % 30);
            s->bit[k].t = 700; s->bit[k].col = (uint8_t)col;
            return;
        }
}
static void sn_say(sn_t *s, const mm_api_t *a, int32_t what, int32_t arg) { s->msg = (uint8_t)what; s->msg_arg = (uint8_t)arg; s->msg_t = sn_tm(a); }

/* ---------------------------------------------------------------- the song */
static void sn_demo_stop(sn_t *s, const mm_api_t *a) { a->fw(MMW_DEMO, 0, 0); sn_solo(a, 0); s->demo_track = 255; }
static void sn_init(sn_t *s, const mm_ctx_t *c, const mm_api_t *a)
{
    if (s->init) return;
    s->init = 1; s->state = c->state;
    s->mode = (uint8_t)a->fw(MMW_MODE, -1, 0);
    s->card_track = (uint8_t)sn_track_now(a); s->swap_t = -10000; s->demo_track = 255;
    s->held = (uint32_t)a->fw(MMW_HELD, 0, 0);
    s->bx[0] = s->bx[1] = 7; s->by[0] = s->by[1] = 8; s->len = 1;
    SN_LOG("%6u ms  serpentine: kept for tune %u: PEBBLE %d, ROCK %d, CRYSTAL %d; %d modes open\n", c->ms, (unsigned)s->card_track, (int)sn_lvl(c, s->card_track, 0),
           (int)sn_lvl(c, s->card_track, 1), (int)sn_lvl(c, s->card_track, 2), (int)sn_open(a));
}
/* step st of the song in verse v's voice: the melody's own (the player's recorded voice for the player's song), its
 * octave over it for the second verse, its octave under it for the third */
static void sn_voice(const sn_t *s, const mm_api_t *a, int32_t st, int32_t v, uint32_t delay)
{
    int32_t r = (int32_t)a->fw(MMW_NOTE_AT, (intptr_t)s->track, st), p, part, m[3];
    if (!r) return;
    p = r & 255; part = r >> 8 & 255;
    if (v == 1) { a->snd(p + 12, delay, 300, MM_SINE, 1300, 3, 90); return; }
    if (v == 2) { a->snd(p - 12, delay, 380, MM_TRI, 1700, 4, 30); return; }
    if (part == 2) { a->fw(MMW_TAKE_VOICE, p, (intptr_t)delay); return; }
    m[0] = p; m[1] = 256; m[2] = (int32_t)delay;
    a->fw(MMW_MEL, (intptr_t)m, 0);
}
/* every frame of a game: the steps of the song about to begin get the notes gathered so far, each on its step, and the
 * song goes round (its first step moved on a pass at a time, in the last sixteenth before it) */
static void sn_song(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t gt)
{
    const uint8_t *ch = sn_chart(a);
    int32_t lim, k, v;
    sn_solo(a, SN_GROUP[s->mode]);
    if (gt + 24 < 0 || s->n <= 0) return;
    lim = (gt + 24) / 24;
    for (k = sn_max(s->sched + 1, lim - 1); k <= lim; k++) {
        int32_t st = k % s->n;
        uint32_t delay = sn_ms(c, k * 24 - gt);
        if (!st) a->fw(MMW_STEP0, (intptr_t)(s->t0 / 24u + (uint32_t)k), 0);
        if (!ch[st]) continue;
        for (v = 0; v < 3; v++)
            if (sn_bitat(s->eat[v], st)) { sn_voice(s, a, st, v, delay); s->sing_step = st; s->sing_t = k * 24; }
    }
    s->sched = lim;
}
static void sn_end(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int cleared)
{
    int32_t t = (int32_t)(s->track % SN_SONGS), m = s->mode, lvl;
    sn_solo(a, 0); s->playing = 0;
    a->fw(MMW_TEMPO, (intptr_t)sn_bpm(a, s->track) * 10, 0);   /* (the card: the song as it is) */
    s->state = MM_OVER; s->cleared = (uint8_t)cleared; s->played = s->mode; s->unlocked = 0; s->newbest = 0;
    s->gems = (uint8_t)(cleared ? 3 : s->verse);
    s->half = (uint8_t)(!cleared && s->total && s->got * 2 >= s->total);
    lvl = cleared ? 7 : s->verse * 2 + 1 + s->half;
    if (lvl > sn_lvl(c, t, m)) { sn_lvl_set(c, t, m, lvl); s->newbest = s->got_all > 0; a->keep_changed(); }
    if (m == MM_PEBBLE && s->gems >= 1 && sn_open(a) < 3) { a->fw(MMW_MODES_OPEN, 1, 0); s->unlocked = 1; a->keep_changed(); }
    if (cleared) { a->chime(1); if (s->unlocked) a->fw(MMW_WHOOSH, 0, 0); }
    else { a->snd(60, 0, 500, MM_TRI, 3000, 5, 150); a->snd(55, 180, 500, MM_TRI, 3000, 5, 150); a->snd(48, 360, 1200, MM_TRI, 3000, 5, 150); }
    SN_LOG("%6u ms  serpentine: over, %s, %d verses, %d notes, %d points, level %d%s\n", c->ms, cleared ? "the song complete" : "no hearts left",
           (int)s->gems, (int)s->got_all, (int)c->score, (int)lvl, s->newbest ? ", a new best" : "");
    /* the tickets: one for having played, one for every six notes in PEBBLE (three in ROCK, two in CRYSTAL), four a
     * verse, three for the whole song */
    a->fw(MMW_OVER_OWN, 1 + s->got_all * (m + 1) / 6 + s->gems * 4 + (cleared ? 3 : 0), 0);
}

/* ---------------------------------------------------------------- the powers */
static void sn_power_spawn(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t mt)
{
    int32_t k, kind = 0, x, y, hx = s->bx[s->h], hy = s->by[s->h];
    uint32_t h;
    for (k = 0; k < SNP_N; k++) { kind = (s->pw_next + k) % SNP_N; if (!s->stock[kind]) break; }
    if (k == SNP_N) return;                      /* (all four waiting in their buttons) */
    h = a->hash((uint32_t)s->got_all * 31u + s->track * 7u + s->mode * 3u + 1u);
    x = (int32_t)(h & 15u); y = (int32_t)(h >> 4 & 15u);
    if (sn_abs(x - hx) + sn_abs(y - hy) < 4) { x = (x + 8) & 15; y = (y + 8) & 15; }
    sn_near(s, &x, &y, 1, -1);
    s->pw_next = (uint8_t)((kind + 1) % SNP_N);
    s->pw_on = 1; s->pw_kind = (uint8_t)kind; s->pw_x = (uint8_t)x; s->pw_y = (uint8_t)y; s->pw_until = mt + 8 * SN_BAR; s->pw_count = 0;
    a->snd(a->key_note(21) + 12, 0, 160, MM_SINE, 900, 2, 160);
    SN_LOG("%6u ms  serpentine: a power-up for %s at %d,%d\n", c->ms, SN_PLBL[kind], (int)x, (int)y);
    (void)c;
}
static void sn_power_get(sn_t *s, mm_ctx_t *c, const mm_api_t *a)
{
    int32_t k = s->pw_kind, i;
    s->stock[k] = 1; s->pw_on = 0; s->got_t[k] = sn_gt(s, a);
    for (i = 0; i < 3; i++) a->snd(a->key_note(12 + i * 4) + 12, (uint32_t)i * 70u, 220, MM_SINE, 1500, 2, 120);
    sn_say(s, a, SNM_GOT, k);
    c->score += 5;
    SN_LOG("%6u ms  serpentine: %s gathered, the %s button pulses\n", c->ms, SN_PNAME[k], SN_PLBL[k]);
}
static void sn_power_use(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t k, int32_t gt)
{
    const uint8_t *ch = sn_chart(a);
    int32_t i, n = 0, beat = (int32_t)sn_ms(c, 96);
    if (!s->stock[k]) return;
    if (k == SNP_ENV) {
        int32_t keep = 1 + (s->len - 1) / 2;
        if (s->len < 3) { a->ui(55); SN_LOG("%6u ms  serpentine: RELEASE waits (ENV): the line is too short to halve\n", c->ms); return; }   /* (nothing to let go) */
        for (i = s->len - 1; i >= keep; i--) {
            uint32_t at = (s->h + (uint32_t)i) & 255u;
            int32_t st = s->nl[i - 1], r = (int32_t)a->fw(MMW_NOTE_AT, (intptr_t)s->track, st);
            sn_bit_add(s, a, SN_PX(s->bx[at]), SN_PY(s->by[at]), (uint32_t)sn_clamp(ch[st] - 1, 0, 15) / 4u, (uint32_t)i);
            if (r && n < 8) { a->snd(r & 255, (uint32_t)n * 45u, 200, MM_TRI, 1300, 2, 140); n++; }
        }
        s->len = (uint16_t)keep; s->grew = 1;
    } else {
        s->act[k] = gt + SN_POWER * SN_BAR;
        if (k == SNP_FX) for (i = 0; i < 4; i++) a->snd(a->key_note(16) + 12, (uint32_t)(i * beat / 2), 150, MM_SQUARE, (uint32_t)(1500 >> i), 1, 255);
        else if (k == SNP_SEL) { a->snd(a->key_note(9), 0, 420, MM_TRI, 2200, 4, 60); a->snd(a->key_note(7), (uint32_t)beat, 600, MM_TRI, 2200, 4, 60); }
        else for (i = 0; i < 6; i++) a->snd(a->key_note(14 + (i & 1) * 2) + 12, (uint32_t)(i * beat / 4), 140, MM_SINE, 1300, 2, 110);
        if (k == SNP_SEL) s->next_move = (s->next_move + 2 * SN_IV - 1) / (2 * SN_IV) * (2 * SN_IV);   /* (on the slower grid) */
    }
    s->stock[k] = 0;
    sn_say(s, a, SNM_USE, k);
    SN_LOG("%6u ms  serpentine: %s used (%s)%s\n", c->ms, SN_PNAME[k], SN_PLBL[k], k == SNP_ENV ? ", the line halved" : "");
}

/* ---------------------------------------------------------------- playing */
static void sn_place_rock(sn_t *s)               /* Rock alone, in the middle, facing right */
{
    s->h = 0; s->len = 1; s->bx[0] = s->bx[1] = 7; s->by[0] = s->by[1] = 8;
    s->dir = SN_R; s->nq = 0; s->grew = 0; s->still = 0;
    if (s->pw_on && s->pw_x == 7 && s->pw_y == 8) s->pw_on = 0;
}
static void sn_verse_done(sn_t *s, mm_ctx_t *c, const mm_api_t *a)
{
    s->verse++; c->score += 100;
    SN_LOG("%6u ms  serpentine: verse %d gathered\n", c->ms, (int)s->verse);
    if (s->verse >= 3) { c->score += 50 * c->lives; sn_end(s, c, a, 1); return; }
    if (c->lives < 5) c->lives++;
    s->got = 0; s->vis[0].on = s->vis[1].on = s->vis[2].on = 0;
    a->chime(0);
    sn_say(s, a, SNM_VERSE, s->verse + 1);
    sn_vis_fill(s, sn_chart(a));
}
static void sn_eat(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t mt)
{
    const uint8_t *ch = sn_chart(a);
    int32_t st = s->vis[0].step, quick = sn_clamp(8 - (mt - s->last_eat) / 96, 0, 8), v;
    s->eat[s->verse][st >> 3] |= (uint8_t)(1u << (st & 7));
    s->got++; s->got_all++; s->pace++;
    if (s->len < SN_LEN_MAX) { s->nl[s->len - 1] = (uint16_t)st; s->len++; s->grew = 1; }   /* (its bead: where the line's end just was) */
    for (v = 0; v <= s->verse; v += s->verse ? s->verse : 1) sn_voice(s, a, st, v, 0);   /* (now; and from here on in the song) */
    s->sing_step = st; s->sing_t = mt;
    c->score += 10 + quick;
    s->eat_t = mt; s->eat_x = SN_PX(s->vis[0].x); s->eat_y = SN_PY(s->vis[0].y); s->eat_pts = 10 + quick;
    s->last_eat = mt;
    SN_LOG("%6u ms  serpentine: note %d of %d (step %d at %d,%d), the line %d long, %d points, tempo %d.%d\n", c->ms, (int)s->got, (int)s->total, (int)st,
           (int)s->vis[0].x, (int)s->vis[0].y, (int)s->len, (int)c->score, (int)(sn_tempo10(s, a) / 10), (int)(sn_tempo10(s, a) % 10));
    for (v = 0; v < 2; v++) {                    /* (field by field: a machine has no memcpy) */
        s->vis[v].step = s->vis[v + 1].step; s->vis[v].x = s->vis[v + 1].x; s->vis[v].y = s->vis[v + 1].y; s->vis[v].on = s->vis[v + 1].on;
    }
    s->vis[2].on = 0;
    if (s->got >= s->total) { sn_verse_done(s, c, a); return; }
    sn_vis_fill(s, ch);
    if (++s->pw_count >= SN_PWEVERY[s->mode] && !s->pw_on) sn_power_spawn(s, c, a, mt);
}
static void sn_crash(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t mt, int line)
{
    const uint8_t *ch = sn_chart(a);
    int32_t i;
    c->lives--; s->crash_t = mt;
    if (s->mode != MM_CRYSTAL) s->pace = sn_max(0, s->pace - s->total / 2);   /* (the song eases off: half a verse's worth) */
    a->fw(MMW_FLASH, 300, 0);
    sn_sfx_ex(a, 45, 300, MM_SAW, 2600, 2, 100, 65100);
    sn_say(s, a, SNM_MISS, 0);
    SN_LOG("%6u ms  serpentine: %s, %d hearts left, tempo %d.%d\n", c->ms, line ? "rolled into the line" : "rolled into the wall", (int)c->lives,
           (int)(sn_tempo10(s, a) / 10), (int)(sn_tempo10(s, a) % 10));
    (void)line;
    if (c->lives <= 0) { sn_end(s, c, a, 0); return; }
    for (i = 1; i < s->len; i++) {               /* the line breaks: its beads fly (their notes stay in the song) */
        uint32_t at = (s->h + (uint32_t)i) & 255u;
        sn_bit_add(s, a, SN_PX(s->bx[at]), SN_PY(s->by[at]), (uint32_t)sn_clamp(ch[s->nl[i - 1]] - 1, 0, 15) / 4u, (uint32_t)i);
    }
    sn_place_rock(s);
    s->act[SNP_FX] = s->act[SNP_SEL] = s->act[SNP_LFO] = SN_NEVER;
    s->next_move = ((mt + 96) / SN_BAR + 1) * SN_BAR;   /* on again at the next bar line that is a beat away or more */
    s->last_move = s->next_move - SN_IV;
    sn_vis_fill(s, ch);
}
#ifdef AC_TEST_SNPLAY                            /* (tests, SNPLAY=n: the game steers itself, straight at the bright note by
                                                    the shortest way that is free now; 2: at a power-up first; 3: and it
                                                    presses a pulsing button two beats on) */
static void sn_auto(sn_t *s, int ghost, int wrap)
{
    int32_t hx = s->bx[s->h], hy = s->by[s->h], best = -1, bd = 9999, d, i, tx = s->vis[0].x, ty = s->vis[0].y;
    if (!s->vis[0].on) return;
#if AC_TEST_SNPLAY >= 2
    if (s->pw_on) { tx = s->pw_x; ty = s->pw_y; }
#endif
    for (d = 0; d < 4; d++) {
        int32_t nx = hx + SN_DX[d], ny = hy + SN_DY[d], dx, dy, hit = 0;
        if (s->len > 1 && d == (s->dir ^ 2)) continue;
        if (nx < 0 || nx >= SN_N || ny < 0 || ny >= SN_N) { if (!wrap) continue; nx = (nx + SN_N) % SN_N; ny = (ny + SN_N) % SN_N; }
        if (!ghost) for (i = 1; i + 1 < s->len; i++) if (s->bx[(s->h + (uint32_t)i) & 255u] == nx && s->by[(s->h + (uint32_t)i) & 255u] == ny) hit = 1;
        if (hit) continue;
        dx = sn_abs(tx - nx); dy = sn_abs(ty - ny);
        if (wrap) { dx = sn_min(dx, SN_N - dx); dy = sn_min(dy, SN_N - dy); }
        if (dx + dy < bd || (dx + dy == bd && d == s->dir)) { bd = dx + dy; best = d; }
    }
    s->nq = 0;
    if (best >= 0 && best != s->dir) { s->q[0] = (uint8_t)best; s->nq = 1; }
}
#endif
/* a cell on: the turn asked for, the edge, the line, the note, a power-up */
static void sn_move(sn_t *s, mm_ctx_t *c, const mm_api_t *a, int32_t mt)
{
    int32_t hx = s->bx[s->h], hy = s->by[s->h], nx, ny, i, ghost = mt < s->act[SNP_FX], wrap = s->mode == MM_PEBBLE || ghost;
#ifdef AC_TEST_SNPLAY
    sn_auto(s, ghost, wrap);
#endif
    if (s->nq) {
        int32_t d = s->q[0];
        s->q[0] = s->q[1]; s->nq--;
        if (d != s->dir) {
            s->dir = (uint8_t)d; a->snd(a->key_note(SN_TURNKEY[d]), 0, 90, MM_TRI, 800, 1, 30);
            SN_LOG("%6u ms  serpentine: turns %s at %d,%d\n", c->ms, d == SN_R ? "right" : d == SN_D ? "down" : d == SN_L ? "left" : "up", (int)hx, (int)hy);
        }
    }
    nx = hx + SN_DX[s->dir]; ny = hy + SN_DY[s->dir];
    if (nx < 0 || nx >= SN_N || ny < 0 || ny >= SN_N) {
        if (!wrap) { sn_crash(s, c, a, mt, 0); return; }
        nx = (nx + SN_N) % SN_N; ny = (ny + SN_N) % SN_N;
    }
    if (!ghost)                                  /* (the line's last bead moves on as Rock does: its cell is free) */
        for (i = 1; i + 1 < s->len; i++)
            if (s->bx[(s->h + (uint32_t)i) & 255u] == nx && s->by[(s->h + (uint32_t)i) & 255u] == ny) { sn_crash(s, c, a, mt, 1); return; }
    s->h = (uint16_t)((s->h + SN_RING - 1u) & 255u);
    s->bx[s->h] = (uint8_t)nx; s->by[s->h] = (uint8_t)ny; s->grew = 0; s->still = 0; s->moves++;
    if (s->pw_on && s->pw_x == nx && s->pw_y == ny) sn_power_get(s, c, a);
    if (s->vis[0].on && s->vis[0].x == nx && s->vis[0].y == ny) sn_eat(s, c, a, mt);
}
static void sn_push(sn_t *s, int32_t d)          /* a turn asked for: two wait at most; never straight back into the line */
{
    int32_t last = s->nq ? s->q[s->nq - 1] : s->dir;
    if (d == last || (d == (last ^ 2) && s->len > 1) || s->nq >= 2) return;
    s->q[s->nq++] = (uint8_t)d;
}
static void sn_start(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sn_t *s = (sn_t *)st;
    uint32_t ab = sn_clock(a) >> 8, i;
    sn_init(s, c, a);
    sn_demo_stop(s, a);
    s->track = (uint8_t)sn_track_now(a);
    a->fw(MMW_TUNE_SET, (intptr_t)s->track, 0);  /* (the song's own tempo) */
    s->mode = (uint8_t)sn_min(s->mode, sn_open(a) - 1);
#ifdef AC_TEST_SNMODE                            /* (tests, SNMODE=n: played in mode n whatever is open) */
    s->mode = AC_TEST_SNMODE;
#endif
    a->fw(MMW_MODE, s->mode, 0);
    a->fw(MMW_CHART, (intptr_t)s->track, SN_GROUP[s->mode]);
    s->n = sn_chart_n(a); s->cn = sn_min(s->n, SN_CN);
    a->fw(MMW_CHART_N, s->cn, 1);                /* (past its first four bars the song plays its melody itself) */
    for (s->total = 0, i = 0; i < (uint32_t)s->cn; i++) if (sn_chart(a)[i]) s->total++;
    for (i = 0; i < sizeof s->eat; i++) ((uint8_t *)s->eat)[i] = 0;
    for (i = 0; i < 3u; i++) s->vis[i].on = 0;
    for (i = 0; i < SN_NBIT; i++) s->bit[i].t = 0;
    for (i = 0; i < SNP_N; i++) { s->stock[i] = 0; s->act[i] = SN_NEVER; }
    s->pw_on = 0; s->pw_count = 0; s->pw_next = 0; s->msg = SNM_NONE;
    s->t0 = ((ab + 96u) / SN_BAR + 1u) * SN_BAR;   /* the next bar line that is a beat away or more: the count-in */
    a->fw(MMW_STEP0, (intptr_t)(s->t0 / 24u), 0);
    sn_place_rock(s);
    s->next_move = 0; s->last_move = -SN_IV; s->moves = 0; s->sched = -1; s->last_eat = 0; s->last_beat = 0;
    s->verse = 0; s->got = 0; s->got_all = 0; s->pace = 0; s->eat_t = s->crash_t = s->sing_t = -100000; s->sing_step = -1;
    s->playing = 1; s->state = MM_PLAY;
    c->lives = SN_HEARTS; c->score = 0;
    s->held = (uint32_t)a->fw(MMW_HELD, 0, 0);
    sn_solo(a, SN_GROUP[s->mode]);
    sn_vis_fill(s, sn_chart(a));
    SN_LOG("%6u ms  serpentine: tune %u, %s, %d notes a verse from %d of its %d steps, a cell every %d ticks, tempo %d to %d\n", c->ms, (unsigned)s->track,
           SN_MODE[s->mode], (int)s->total, (int)s->cn, (int)s->n, (int)SN_IV, (int)sn_bpm(a, s->track),
           (int)(SN_SPEEDUP ? sn_max((int32_t)sn_bpm(a, s->track) * 10, sn_min((int32_t)sn_bpm(a, s->track) * SN_FAST[s->mode] / 10, SN_TOP[s->mode])) / 10 : (int32_t)sn_bpm(a, s->track)));
}
/* back from HOME's words, REC's question or the settings (the firmware held the game: MMW_HELD grew): the game's clock
 * goes back by what was held, made up to whole bars, and a bar more, so Rock rolls on from where he was on a bar line
 * after a count-in, and the song is where it was then */
static void sn_resume(sn_t *s, const mm_ctx_t *c, const mm_api_t *a)
{
    uint32_t held = (uint32_t)a->fw(MMW_HELD, 0, 0), d = held - s->held;
    int32_t gt;
    if (held == s->held) return;
    s->held = held;
    if (!s->playing) return;
    s->t0 += ((d + SN_BAR - 1u) / SN_BAR + 1u) * SN_BAR;
    s->still = 1;
    SN_LOG("%6u ms  serpentine: held for %u ticks, on again in %d\n", c->ms, (unsigned)d, (int)(s->next_move - sn_gt(s, a)));
    (void)c;
    gt = sn_gt(s, a);
    s->sched = gt >= 0 ? gt / 24 : -1;
    if (s->n > 0) a->fw(MMW_STEP0, (intptr_t)(s->t0 / 24u + (uint32_t)(gt > 0 ? gt / 24 / s->n * s->n : 0)), 0);
}
static void sn_play_tick(sn_t *s, mm_ctx_t *c, const mm_api_t *a)
{
    int32_t gt = sn_gt(s, a), k, v, h, iv, guard, beat;
    uint32_t lit = 0;
    /* (a firmware from before MMF_SONG turned the jukebox with ALGORITHM: the game's own song again) */
    if (sn_track_now(a) != s->track || !sn_juke_on(a)) { a->fw(MMW_TUNE_SET, (intptr_t)s->track, 0); SN_LOG("%6u ms  serpentine: its song put back\n", c->ms); }
    if (SN_SPEEDUP) a->fw(MMW_TEMPO, sn_tempo10(s, a), 0);   /* (every frame: another song's tempo, set by anything, does not stay) */
    v = c->enc[MME_SELECT] + c->enc[MME_PRESETS] + c->enc[MME_ALGORITHM];
    h = c->enc[MME_KNOB1] + c->enc[MME_KNOB2] + c->enc[MME_KNOB3] + c->enc[MME_KNOB4];
    if (v) sn_push(s, v > 0 ? SN_U : SN_D);
    if (h) sn_push(s, h > 0 ? SN_R : SN_L);
    if (c->kdown & SN_KU) sn_push(s, SN_U);
    if (c->kdown & SN_KD) sn_push(s, SN_D);
    if (c->kdown & SN_KL) sn_push(s, SN_L);
    if (c->kdown & SN_KR) sn_push(s, SN_R);
    for (k = 0; k < MM_NKEY; k++)                /* every other key: its own note of the tune, quietly */
        if ((c->kdown & ~SN_KEYS) >> k & 1u) a->snd(a->key_note(k) + 12 + (int32_t)a->fw(MMW_KBSH, 0, 0), 0, 400, MM_TRI, 1500, 6, 120);
    c->led_keys |= SN_KEYS;
    for (k = 0; k < SNP_N; k++) {
        if (c->bdown >> SN_PBTN[k] & 1u) sn_power_use(s, c, a, k, gt);
#if defined AC_TEST_SNPLAY && AC_TEST_SNPLAY >= 3
        if (s->stock[k] && gt - s->got_t[k] >= 192) sn_power_use(s, c, a, k, gt);   /* (two beats on) */
#endif
    }
    iv = SN_IV * (gt < s->act[SNP_SEL] ? 2 : 1);
    for (guard = 0; guard < 4 && gt >= s->next_move && s->state == MM_PLAY; guard++) {
        int32_t mt = s->next_move;
        s->last_move = mt; s->next_move = (mt / iv + 1) * iv;
        sn_move(s, c, a, mt);
    }
    if (s->state != MM_PLAY) return;
    beat = gt >= 0 ? gt / 96 : -1;
    if (beat != s->last_beat) {                  /* on the beat: SWEEP draws the bright note a cell toward Rock */
        s->last_beat = beat;
        if (gt < s->act[SNP_LFO] && s->vis[0].on) {
            int32_t dx = s->bx[s->h] - s->vis[0].x, dy = s->by[s->h] - s->vis[0].y, x = s->vis[0].x, y = s->vis[0].y;
            if (sn_abs(dx) + sn_abs(dy) > 1) {
                if (sn_abs(dx) >= sn_abs(dy)) x += dx > 0 ? 1 : -1; else y += dy > 0 ? 1 : -1;
                if (!sn_taken(s, x, y, 1, 0)) { s->vis[0].x = (uint8_t)x; s->vis[0].y = (uint8_t)y; }
            }
        }
    }
    if (s->pw_on && gt > s->pw_until) s->pw_on = 0;
    for (k = 0; k < SN_NBIT; k++)
        if (s->bit[k].t > 0) {
            s->bit[k].t = (int16_t)(s->bit[k].t - c->dt);
            s->bit[k].x = (int16_t)(s->bit[k].x + s->bit[k].vx * c->dt / 16); s->bit[k].y = (int16_t)(s->bit[k].y + s->bit[k].vy * c->dt / 16);
            s->bit[k].vy = (int16_t)(s->bit[k].vy + c->dt / 6);
        }
    sn_song(s, c, a, gt);
    /* the lights: a power waiting pulses its button on the beat, one at work keeps it lit; PLAY's on the beat */
    for (k = 0; k < SNP_N; k++)
        if ((s->stock[k] && sn_mod(gt, 96) < 48) || gt < s->act[k]) lit |= 1u << SN_PBTN[k];
    if (sn_mod(gt, 96) < 12) lit |= 1u << MMB_PLAY;
    a->fw(MMW_LEDS, (intptr_t)lit, 0);
#if defined DINGHY_HOST && !defined MM_MODULE
    { static uint32_t was; if ((lit ^ was) & ~(1u << MMB_PLAY)) SN_LOG("%6u ms  serpentine: lights FX %u SEL %u ENV %u LFO %u\n", c->ms, lit >> MMB_FX & 1u, lit >> MMB_SCL & 1u, lit >> MMB_ENV & 1u, lit >> MMB_LFO & 1u); was = lit; }
#endif
}

/* ---------------------------------------------------------------- the picture */
/* a bead or a note in song t's own shape, r its size */
static void sn_shape(const mm_ctx_t *c, const mm_api_t *a, int32_t t, int32_t x, int32_t y, int32_t r, mm_col_t col)
{
    mm_col_t text = c->col[MMC_TEXT];
    int32_t xy[8];
    switch (t) {
    case 0:                                      /* YOUR SONG: a star */
        a->line(x - r, y, x + r, y, col); a->line(x, y - r, x, y + r, col);
        a->disc(x, y, r / 2, col); a->px(x, y, text);
        break;
    case 2:                                      /* CRYSTAL STEPS: a crystal */
        xy[0] = x; xy[1] = y - r - 1; xy[2] = x + r * 2 / 3 + 1; xy[3] = y; xy[4] = x; xy[5] = y + r + 1; xy[6] = x - r * 2 / 3 - 1; xy[7] = y;
        a->poly(xy, 4, col); a->line(x, y - r, x, y + r, text);
        break;
    case 3:                                      /* MYCELIUM NIGHTS: a knot of the thread */
        a->disc(x, y, r / 2 + 1, col); a->px(x, y, text);
        break;
    case 4:                                      /* OPAL TIDE: a pearl */
        a->disc(x, y, r, col); a->px(x - r / 2, y - r / 2, text); a->px(x - r / 2 + 1, y - r / 2, text);
        break;
    case 5:                                      /* ROLL ON: a small rock */
        a->disc(x, y, r, SN_TH(MMC_TH_ROCK)); a->circ(x, y, r, col); a->px(x - 2, y - 1, text); a->px(x + 2, y - 1, text);
        break;
    default:                                     /* SPORE DRIFT: a spore */
        a->disc(x, y, r, col); a->disc(x, y, r / 3, text);
        break;
    }
}
/* the board in song t's picture: the ground, what drifts over it, the bar's playhead, the edge (walls, or dots where it
 * leads round) */
static void sn_board(const mm_ctx_t *c, const mm_api_t *a, uint32_t t, int32_t now, uint32_t tm, int wrap)
{
    mm_col_t sc = sn_song_col(c, t), text = c->col[MMC_TEXT];
    int32_t i, k, beat = 256 - sn_min(256, sn_mod(now, 96) * 256 / 40), x0 = SN_BX, y0 = SN_BY, x1 = SN_BX + SN_BW, y1 = SN_BY + SN_BW;
    mm_col_t floor_ = sn_mix(c->col[MMC_BG], c->col[MMC_PANEL], 8);
    a->alpha(256);
    a->rect(0, 0, 240, SN_BY, c->col[MMC_BG]); a->rect(0, SN_BY, SN_BX, 240 - SN_BY, c->col[MMC_BG]);   /* (round the board; the board itself once) */
    a->rect(x1, SN_BY, 240 - x1, 240 - SN_BY, c->col[MMC_BG]); a->rect(x0, y1, SN_BW, 240 - y1, c->col[MMC_BG]);
    a->rect(x0, y0, SN_BW, SN_BW, floor_);
    a->clip(x0, y0, x1, y1);
    switch (t % SN_SONGS) {
    case 0:                                      /* YOUR SONG: the dish's rings from the foot, and its stars */
        for (i = 0; i < 3; i++) { a->alpha(30 + i * 14 + beat / 10); a->arc(120, y1, 40 + i * 22, 40 + i * 22, 32768, 65536, sc, 0); }
        for (i = 0; i < 16; i++) {
            int32_t sx = x0 + 4 + (int32_t)(a->hash((uint32_t)i * 7u + 1u) % (uint32_t)(SN_BW - 8)), sy = y0 + 4 + (int32_t)(a->hash((uint32_t)i * 3u + 5u) % (uint32_t)(SN_BW - 8));
            a->alpha(30 + sn_pulse(a, tm + (uint32_t)i * 300u, 1400) / 3); a->line(sx - 2, sy, sx + 2, sy, text); a->line(sx, sy - 2, sx, sy + 2, text);
        }
        break;
    case 1:                                      /* SPORE DRIFT: spores rising through it */
        for (i = 0; i < 14; i++) {
            int32_t sy = y1 - (int32_t)(((uint32_t)sn_mod(now, 1 << 20) * 2u / 3u + (uint32_t)i * 61u) % (uint32_t)SN_BW);
            int32_t sx = x0 + (int32_t)(a->hash((uint32_t)i * 11u) % (uint32_t)SN_BW) + (a->sin(sy * 300 + i * 4000) >> 11);
            a->alpha(40 + (i & 3) * 16); a->disc(sx, sy, 3, sc);
        }
        break;
    case 2:                                      /* CRYSTAL STEPS: tiles, every other one lit */
        {
            mm_col_t tile = sn_mix(floor_, sc, (uint32_t)(20 + beat / 16) >> 3);   /* (solid, in the colour a blend would give) */
            for (i = 0; i < SN_N * SN_N; i++) if (((i % SN_N) + (i / SN_N)) & 1) a->rect(x0 + (i % SN_N) * SN_CELL, y0 + (i / SN_N) * SN_CELL, SN_CELL, SN_CELL, tile);
        }
        break;
    case 3:                                      /* MYCELIUM NIGHTS: threads in the dark ground, fireflies */
        for (i = 0; i < 5; i++) {
            int32_t px = 0, py = 0;
            for (k = 0; k <= 8; k++) {
                int32_t x = x0 + k * SN_BW / 8, y = y0 + 20 + i * 42 + (a->sin(k * 9000 + i * 7000 + now * 40) >> 10);
                if (k) { a->alpha(50 + sn_pulse(a, tm + (uint32_t)(i * 500 + k * 90), 2200) / 4); a->line(px, py, x, y, sc); }
                px = x; py = y;
            }
        }
        for (i = 0; i < 8; i++) {
            int32_t fx = x0 + (int32_t)(a->hash((uint32_t)i * 5u + 2u) % (uint32_t)SN_BW) + (a->sin((int32_t)tm * 3 + i * 9000) >> 10);
            int32_t fy = y0 + (int32_t)(a->hash((uint32_t)i * 9u) % (uint32_t)SN_BW) + (a->sin((int32_t)tm * 2 + i * 5000 + 16384) >> 11);
            a->alpha(sn_pulse(a, tm + (uint32_t)i * 377u, 1700) / 2); a->disc(fx, fy, 2, c->col[MMC_CAP2]);
        }
        break;
    case 4:                                      /* OPAL TIDE: the tide, wave after wave */
        for (i = 0; i < 8; i++) {
            int32_t py = 0;
            a->alpha(34 + (i & 1) * 20);
            for (k = 0; k <= SN_N; k++) {
                int32_t x = x0 + k * SN_CELL, y = y0 + 13 + i * 26 + ((4 * a->sin(x * 700 + now * 120 + i * 9000)) >> 14);
                if (k) a->line(x - SN_CELL, py, x, y, sc);
                py = y;
            }
        }
        break;
    default:                                     /* ROLL ON: the road's marks rushing by */
        a->alpha(46);
        for (i = 0; i < SN_N; i += 2)
            for (k = 0; k < 4; k++) a->rect(x0 + sn_mod(k * 52 + i * 17 - now / 2, SN_BW), y0 + i * SN_CELL + SN_CELL - 1, 14, 2, sc);
        break;
    }
#if AC_WINTER
    if (WN_ON(a)) { a->alpha(105); wm_snow(a, tm, 101u, 24, x0, x1, y0, y1, 12, 1, WNC_FROST); }   /* (the winter skin, docs/WINTER.md: snow, faint and small: nothing on the board can be taken for a note) */
#endif
    if (t % SN_SONGS != 2) {                     /* the cells: a dot at each corner */
        a->alpha(70);
        for (i = 1; i < SN_N; i++) for (k = 1; k < SN_N; k++) a->px(x0 + i * SN_CELL, y0 + k * SN_CELL, c->col[MMC_MUTE]);
    }
    a->alpha(14 + beat / 14);                    /* the playhead: the bar's sixteen steps, left to right */
    a->rect(x0 + sn_mod(now / 24, SN_N) * SN_CELL, y0, SN_CELL, SN_BW, text);
    a->alpha(256);
    a->clip(0, 0, 240, 240);
    a->alpha(150 + beat * 106 / 256);
#if AC_WINTER
    if (WN_ON(a) && !wrap) {                     /* (walls: a candy cane in the song's colour) */
        for (i = -2; i < SN_BW + 2; i++) {
            mm_col_t cc = (i + 2) % 12 < 6 ? sc : WNC_SNOW;
            if ((i + 2) % 6) continue;
            k = sn_min(6, SN_BW + 2 - i);
            a->rect(x0 + i, y0 - 2, k, 2, cc); a->rect(x0 + i, y1, k, 2, cc); a->rect(x0 - 2, y0 + i, 2, k, cc); a->rect(x1, y0 + i, 2, k, cc);
        }
    } else
#endif
    if (wrap) {                                  /* an edge that leads round: dots */
        for (i = 0; i < SN_BW; i += 6) {
            a->rect(x0 + i, y0 - 2, 3, 1, sc); a->rect(x0 + i, y1 + 1, 3, 1, sc);
            a->rect(x0 - 2, y0 + i, 1, 3, sc); a->rect(x1 + 1, y0 + i, 1, 3, sc);
        }
    } else { a->box(x0 - 2, y0 - 2, SN_BW + 4, SN_BW + 4, sc); a->box(x0 - 1, y0 - 1, SN_BW + 2, SN_BW + 2, sc); }
    a->alpha(256);
}
/* where bead i is now, f of 256 through the cell it is rolling into */
static void sn_bead_xy(const sn_t *s, int32_t i, int32_t f, int32_t *x, int32_t *y)
{
    uint32_t k = (s->h + (uint32_t)i) & 255u, kp = (k + 1u) & 255u;
    int32_t x1 = SN_PX(s->bx[k]), y1 = SN_PY(s->by[k]), x0 = x1, y0 = y1;
    if (!(i == s->len - 1 && s->grew)) { x0 = SN_PX(s->bx[kp]); y0 = SN_PY(s->by[kp]); }
    if (sn_abs(x1 - x0) > SN_CELL || sn_abs(y1 - y0) > SN_CELL) { x0 = x1; y0 = y1; }   /* (round the edge: it is there at once) */
    *x = x0 + (x1 - x0) * f / 256; *y = y0 + (y1 - y0) * f / 256;
}
static void sn_gem(const mm_ctx_t *c, const mm_api_t *a, int32_t x, int32_t y, int32_t s, mm_col_t col, int on)   /* on: 0 not yet, 1 half, 2 whole */
{
    int32_t xy[8];
    xy[0] = x; xy[1] = y - s; xy[2] = x + s * 2 / 3; xy[3] = y; xy[4] = x; xy[5] = y + s; xy[6] = x - s * 2 / 3; xy[7] = y;
    if (on == 2) { a->alpha(70); a->disc(x, y, s + 3, col); a->alpha(256); a->poly(xy, 4, col); a->line(x, y - s, x, y + s, c->col[MMC_TEXT]); return; }
    if (on == 1) { int32_t hf[6]; hf[0] = x + s * 2 / 3; hf[1] = y; hf[2] = x; hf[3] = y + s; hf[4] = x - s * 2 / 3; hf[5] = y; a->poly(hf, 3, col); }
    a->alpha(on ? 220 : 120); a->polyline(xy, 4, 1, on ? col : c->col[MMC_MUTE]); a->alpha(256);
}
static void sn_gems(const mm_ctx_t *c, const mm_api_t *a, int32_t cx, int32_t y, int32_t s, int32_t n, int half, mm_col_t col)
{
    int32_t k;
    for (k = 0; k < 3; k++) sn_gem(c, a, cx + (k - 1) * (s * 2 + 4), y, s, col, k < n ? 2 : k == n && half ? 1 : 0);
}
#if AC_WINTER
/* (the winter skin) Santa's hat on Rock, its brim's middle at (x, y) */
static void sn_wn_hat(const mm_api_t *a, int32_t x, int32_t y)
{
    int32_t xy[6];
    xy[0] = x - 3; xy[1] = y; xy[2] = x + 3; xy[3] = y; xy[4] = x + 4; xy[5] = y - 6;
    a->poly(xy, 3, WNC_RED); a->rect(x - 4, y - 1, 9, 2, WNC_SNOW); a->rect(x + 3, y - 7, 2, 2, WNC_SNOW);
}
#endif
/* the notes, the power-up, the line and Rock */
static void sn_line(const sn_t *s, const mm_ctx_t *c, const mm_api_t *a, uint32_t t, int32_t gt, uint32_t tm)
{
    const uint8_t *ch = sn_chart(a);
    mm_col_t text = c->col[MMC_TEXT];
    int32_t i, x, y, px = 0, py = 0, f, beat = 256 - sn_min(256, sn_mod(gt, 96) * 256 / 40), ghost = gt < s->act[SNP_FX];
    int32_t span = sn_max(1, s->next_move - s->last_move), base = ghost ? ((s->act[SNP_FX] - gt < SN_BAR && sn_mod(gt, 48) < 24) ? 200 : 110) : 256;
    f = s->playing && !s->still && gt >= s->last_move ? sn_clamp((gt - s->last_move) * 256 / span, 0, 256) : 256;
    a->clip(SN_BX, SN_BY, SN_BX + SN_BW, SN_BY + SN_BW);
    for (i = 2; i >= 0; i--) {                   /* the notes: the two to come faint, the next one bright, a ring closing on the beat */
        mm_col_t col;
        if (!s->vis[i].on || s->vis[i].step >= s->n) continue;
        col = sn_zone(ch, s->vis[i].step); x = SN_PX(s->vis[i].x); y = SN_PY(s->vis[i].y);
        if (i) { a->alpha(i == 1 ? 100 : 56); a->circ(x, y, 3, col); a->px(x, y, col); continue; }
        a->alpha(50 + beat * 70 / 256); a->disc(x, y, 8, col);
        a->alpha(256); sn_shape(c, a, (int32_t)t, x, y, 5, col);
        a->alpha(200 - beat / 2); a->circ(x, y, 7 + (256 - beat) / 64, text);
    }
    if (s->pw_on) {                              /* a power-up: a diamond with its button's first letter, blinking near its end */
        char l[2];
        int32_t xy[8];
        x = SN_PX(s->pw_x); y = SN_PY(s->pw_y);
        l[0] = SN_PLBL[s->pw_kind][0]; l[1] = 0;
        xy[0] = x; xy[1] = y - 7; xy[2] = x + 7; xy[3] = y; xy[4] = x; xy[5] = y + 7; xy[6] = x - 7; xy[7] = y;
        a->alpha(s->pw_until - gt < 2 * SN_BAR && sn_mod(gt, 48) < 24 ? 90 : 256);
        a->poly(xy, 4, c->col[MMC_PAD]); a->polyline(xy, 4, 1, text);
        a->textc(x + 1, y - 3, l, c->col[MMC_BG], 1);
    }
    if (t == 0 || t == 3)                        /* a constellation, a thread: the beads joined */
        for (i = 0; i < s->len; i++) {
            sn_bead_xy(s, i, f, &x, &y);
            if (i && sn_abs(x - px) <= SN_CELL + 1 && sn_abs(y - py) <= SN_CELL + 1) { a->alpha(base * (t == 3 ? 200 : 110) / 256); a->line(px, py, x, y, t == 3 ? sn_song_col(c, t) : text); }
            px = x; py = y;
        }
    for (i = s->len - 1; i >= 1; i--) {          /* the beads, the far end first: each lights as its note sounds in the song */
        int32_t st = s->nl[i - 1], sing = st == s->sing_step && gt - s->sing_t >= 0 && gt - s->sing_t < 20;
        mm_col_t col = sn_zone(ch, st);
        sn_bead_xy(s, i, f, &x, &y);
        if (t == 4) { x += SN_DY[s->dir] ? (a->sin(i * 9000 + gt * 300) >> 13) : 0; y += SN_DX[s->dir] ? (a->sin(i * 9000 + gt * 300) >> 13) : 0; }   /* (pearls sway) */
        a->alpha(base); sn_shape(c, a, (int32_t)t, x, y, sing ? 6 : 5, col);
        if (sing) { a->alpha(base * (256 - (gt - s->sing_t) * 12) / 256); a->circ(x, y, 7 + (gt - s->sing_t) / 4, text); }
    }
    sn_bead_xy(s, 0, f, &x, &y);                 /* Rock: he rolls as he goes; after a miss he sits a moment, eyes shut */
    a->alpha(base);
    a->rock(x, y, 240, (s->moves * 256 + f) * 60 * (s->dir == SN_L || s->dir == SN_U ? -1 : 1), gt - s->crash_t < 96 || (tm % 3100u) < 150u ? 40 : 256);
#if AC_WINTER
    if (WN_ON(a)) sn_wn_hat(a, x, y - 6);
#endif
    if (ghost) { a->alpha(120); a->circ(x, y, 8 + beat / 64, sn_song_col(c, t)); }
    a->alpha(256);
    for (i = 0; i < SN_NBIT; i++)
        if (s->bit[i].t > 0) { a->alpha(sn_min(256, s->bit[i].t)); a->disc(s->bit[i].x / 16, s->bit[i].y / 16, 3, SN_ZONE[s->bit[i].col & 3u]); }
    if (gt - s->eat_t >= 0 && gt - s->eat_t < 40) {   /* a note gathered: a ring, and what it was worth */
        char b[14];
        int32_t q = gt - s->eat_t;
        a->alpha(256 - q * 6); a->circ(s->eat_x, s->eat_y, 6 + q / 2, text);
        b[0] = '+'; sn_num(a, b + 1, s->eat_pts);
        a->textc(sn_clamp(s->eat_x, SN_BX + 10, SN_BX + SN_BW - 10), sn_max(SN_BY + 2, s->eat_y - 14 - q / 4), b, c->col[MMC_PAD], 1);
    }
    a->alpha(256);
    a->clip(0, 0, 240, 240);
}
static void sn_hud(const sn_t *s, const mm_ctx_t *c, const mm_api_t *a, int32_t gt, uint32_t tm)
{
    char b[32];
    int32_t i, beat = 256 - sn_min(256, sn_mod(gt, 96) * 256 / 40), wait = s->next_move - gt;
    mm_col_t sc = sn_song_col(c, s->track), pad = c->col[MMC_PAD], text = c->col[MMC_TEXT];
    a->rect(0, 0, 240, 2, c->col[MMC_PANEL]); a->rect(0, 0, 240 * sn_clamp(s->got, 0, sn_max(1, s->total)) / sn_max(1, s->total), 2, sc);
    for (i = 0; i < sn_min(c->lives, 5); i++) a->text(4 + i * 9, 5, "\xE2\x99\xA5", c->col[MMC_CAP0], 1);
    i = a->text(4, 16, SN_MODE[s->mode], s->mode ? c->col[MMC_CAP0] : SN_ZONE[0], 1);
    sn_num(a, b, (int32_t)((c->bpm_q8 + 128u) >> 8));   /* the tempo now: it climbs with the song */
    a->alpha(170 + beat * 86 / 256); a->text(i + 5, 16, b, pad, 1); a->alpha(256);
    for (i = 0; i < SNP_N; i++) {                /* the four buttons' boxes: empty, waiting (pulsing as the button does), at work */
        int32_t x = 76 + i * 25, on = gt < s->act[i];
        a->touch(x, 3, 24, 22, SN_TCH_BTN, SN_PBTN[i]);
        if (s->stock[i]) { a->alpha(120 + beat * 136 / 256); a->rect(x, 5, 24, 18, pad); a->alpha(256); a->box(x, 5, 24, 18, text); a->textc(x + 12, 10, SN_PLBL[i], c->col[MMC_BG], 1); }
        else if (on) {
            a->box(x, 5, 24, 18, pad); a->textc(x + 12, 8, SN_PLBL[i], text, 1);
            a->rect(x + 2, 18, 20 * sn_clamp(s->act[i] - gt, 0, SN_POWER * SN_BAR) / (SN_POWER * SN_BAR), 3, pad);
        } else { a->alpha(110); a->box(x, 5, 24, 18, c->col[MMC_MUTE]); a->textc(x + 12, 10, SN_PLBL[i], c->col[MMC_MUTE], 1); a->alpha(256); }
    }
    sn_num(a, b, c->score); a->textr(236, 4, b, text, 2);
    sn_gems(c, a, 222, 23, 4, s->verse, 0, sc);
    if (wait > 4 * SN_IV) {             /* the count-in (the start, after a miss, back from a held game) */
        int32_t left = (wait + 95) / 96;
        if (left <= 4) { b[0] = (char)('0' + left); b[1] = 0; a->alpha(140 + sn_mod(wait, 96) * 116 / 96); a->textc(120, SN_BY + 60, b, text, 5); a->alpha(256); }
        else if (gt < 0) a->fit(120, SN_BY + 64, 200, sn_song_name(a, s->track), text, 2);
    }
    if (s->msg && (int32_t)tm - s->msg_t < 1200) {   /* a word over the board */
        int32_t age = (int32_t)tm - s->msg_t, y = SN_BY + 24 - age / 60;
        a->alpha(age < 800 ? 256 : 256 - (age - 800) * 256 / 400);
        if (s->msg == SNM_MISS) a->fit(120, y, 200, (const char *)a->fw(MMW_TEXT, MMS_MISS, 0), c->col[MMC_CAP0], a->ts(2, 3));
        else if (s->msg == SNM_VERSE) {
            const char *w = sn_word(c, SN_VERSE);
            for (i = 0; w[i] && i < 20; i++) b[i] = w[i];
            b[i++] = ' '; b[i++] = (char)('0' + s->msg_arg); b[i] = 0;
            a->fit(120, y, 200, b, pad, a->ts(2, 3));
        } else {
            const char *w;
            a->fit(120, y, 200, SN_PNAME[s->msg_arg % SNP_N], pad, 2);
            if (s->msg == SNM_GOT) {
                w = sn_word(c, SN_PRESS);
                for (i = 0; w[i] && i < 20; i++) b[i] = w[i];
                b[i++] = ' ';
                for (w = SN_PLBL[s->msg_arg % SNP_N]; *w; w++) b[i++] = *w;
                b[i] = 0;
                a->fit(120, y + 14, 200, b, text, 1);
            }
        }
        a->alpha(256);
    }
}

/* ---------------------------------------------------------------- the cards */
static void sn_card(const sn_t *s, const mm_ctx_t *c, const mm_api_t *a)
{
    char b[40];
    int32_t sa = a->ts(1, 2), k, t = (int32_t)sn_track_now(a), y, yf, open = sn_open(a);
    mm_col_t nc = c->col[MMC_CAP0 + SN_CAP];
    uint32_t tm = (uint32_t)sn_tm(a);
    a->veil(c->col[MMC_BG], 25);
    a->fw(MMW_TCH_COVER, 0, 0);
    yf = (int32_t)a->fw(MMW_CARD_FOOT, sa, 0);
    yf -= 5 * sa + 6;
    if (s->state == MM_OVER) {
        int32_t n;
        t = (int32_t)s->track;
        a->fit(120, 12, 232, sn_song_name(a, (uint32_t)t), c->col[MMC_MUTE], 2);
        a->fit(120, 30, 232, SN_MODE[s->played], nc, 1);
        if (s->gems || s->half) sn_gems(c, a, 120, 58, 11, tm > 300 ? (tm > 600 ? (tm > 900 ? s->gems : sn_min(s->gems, 2)) : sn_min(s->gems, 1)) : 0, s->half && tm > 300 + 300u * s->gems, nc);
        else a->fit(120, 52, 232, SN_TR(SNT_GAMEOVER), c->col[MMC_CAP0], 2);
        sn_num(a, b, c->score); a->textc(120, 80, b, c->col[MMC_TEXT], 4);
        sn_num(a, b, s->got_all); for (n = 0; b[n]; n++) ;
        b[n++] = ' '; b[n++] = '/'; b[n++] = ' '; sn_num(a, b + n, s->total * 3);
        a->textc(120, 110, b, c->col[MMC_MUTE], 1);
        if (s->unlocked && tm < 3200) {          /* (for three seconds: what opened; then the modes to choose from) */
            a->alpha(sn_clamp(((int32_t)tm - 700) * 256 / 300, 0, 256));
            a->rect(18, 124, 204, sn_min(46, yf - 128), c->col[MMC_PANEL]); a->box(18, 124, 204, sn_min(46, yf - 128), nc);
            a->fit(120, 130, 196, SN_TR(SNT_NEWMODES), c->col[MMC_PAD], 2);
            a->textc(120, 150, "ROCK   CRYSTAL", c->col[MMC_TEXT], 2);
            a->alpha(256);
        } else if (s->newbest) a->fit(120, 136, 232, SN_TR(SNT_NEWBEST), c->col[MMC_PAD], 2);
        for (k = 0; k < open && open > 1 && !(s->unlocked && tm < 3200); k++) {   /* the mode for the next go: KNOB 1 */
            int32_t x = 44 + k * 76;
            if (k == s->mode) a->box(x - 32, yf - 18, 64, 13, nc);
            a->fit(x, yf - 14, 60, SN_MODE[k], k == s->mode ? c->col[MMC_TEXT] : c->col[MMC_MUTE], 1);
            a->touch(x - 36, yf - 20, 72, 17, SN_TCH_LINE, (int32_t)SN_TCHL(k, k == s->mode, MME_KNOB1, SN_NOENC, SN_NOBTN, 0));
        }
        a->alpha(140 + sn_pulse(a, tm, 1600) * 116 / 256);
        a->fit(120, yf, 232, SN_TR(SNT_PLAY_AGAIN), c->col[MMC_PAD], sa);
        a->touch(0, yf - 4, 240, 5 * sa + 8, SN_TCH_BTN, MMB_PLAY);
        a->alpha(256);
    } else {
        /* as CRYSTAL ROAD's: all that names the song moves on its beat, in its colour; a new song slides in from the
         * side its knob turned */
        int32_t bt = 256 - sn_min(256, (int32_t)((sn_clock(a) >> 8) % 96u) * 256 / 40), bob = bt > 170 ? 2 : bt > 60 ? 1 : 0;
        int32_t sw = sn_clamp(((int32_t)tm - s->swap_t) * 256 / 220, 0, 256), off = (256 - sn_ease(sw)) * 36 / 256 * s->swap_dir, ok = sn_juke_on(a) && !(t == 0 && !sn_take_n(a));
        mm_col_t scol = sn_song_col(c, (uint32_t)t);
        a->fit(120, 10 - bob, 232, "SERPENTINE", nc, 3);
        a->rect(14, 32, 212, 56, c->col[MMC_PANEL]); a->box(14, 32, 212, 56, scol);
        a->touch(14, 32, 212, 56, SN_TCH_ENC, (int32_t)SN_TCHE(MME_ALGORITHM, 80, SN_TCHE_NEG | SN_TCHE_ONE));
        a->touch(10, 38, 30, 26, SN_TCH_ENC, (int32_t)SN_TCHE(MME_ALGORITHM, 255, SN_TCHE_NEG | SN_TCHE_ONE | SN_TCHE_TAP));
        a->touch(200, 38, 30, 26, SN_TCH_ENC, (int32_t)SN_TCHE(MME_ALGORITHM, 255, SN_TCHE_ONE | SN_TCHE_TAP));
        if (bt > 128) a->box(13, 31, 214, 58, scol);
        a->fit(120, 36, 200, SN_TR(SNT_SONG), c->col[MMC_MUTE], 1);
        a->alpha(150 + bt * 106 / 256);
        a->text(20 - bt / 100, 48, "\xE2\x86\x90", scol, 2); a->textr(220 + bt / 100, 48, "\xE2\x86\x92", scol, 2);
        a->alpha(sn_min(256, 60 + sw));
        a->fit(120 + off, 48 - bob, 170, sn_song_name(a, (uint32_t)t), sw < 256 ? c->col[MMC_TEXT] : scol, 2);
        a->alpha(256);
        {
            uint32_t bi = (sn_clock(a) >> 8) / 96u % 4u, bpm = sn_bpm(a, (uint32_t)t), j;
            int32_t m, w = 0, x0;
            char bb[12];
            sn_num(a, bb, (int32_t)bpm); while (bb[w]) w++;
            bb[w++] = ' '; bb[w++] = 'B'; bb[w++] = 'P'; bb[w++] = 'M'; bb[w] = 0;
            w = a->textw(bb, 2);
            x0 = 120 - (46 + w) / 2;
            for (m = 0; m < 4; m++) {
                int on = (uint32_t)m == bi;
                a->alpha(on ? 110 + bt * 146 / 256 : 70);
                a->disc(x0 + 4 + m * 11, 68, on ? 4 : 3, m == 0 ? scol : on ? c->col[MMC_TEXT] : c->col[MMC_MUTE]);
            }
            a->alpha(256);
            a->text(x0 + 46, 64, bb, scol, 2);
            a->hline(30, 211, 81, c->col[MMC_MUTE]);   /* the tempo line: 60 BPM at its left end, 130 at its right */
            for (j = 0; j < SN_SONGS; j++) {
                int32_t tx = 30 + sn_clamp((int32_t)sn_bpm(a, j) - 60, 0, 70) * 180 / 70;
                if (j == (uint32_t)t) { a->alpha(120 + bt * 136 / 256); a->disc(tx, 81, 3, scol); a->alpha(256); }
                else a->rect(tx, 79, 1, 5, sn_song_col(c, j));
            }
        }
        for (k = 0; k < 3; k++) {                /* the difficulties: the chosen one boxed, this song's crystals in it; a locked one, a padlock */
            int32_t x = 44 + k * 76, on = k < open, lv = sn_lvl(c, t, k);
            mm_col_t col = on ? (k == s->mode ? c->col[MMC_TEXT] : c->col[MMC_PAD]) : c->col[MMC_MUTE];
            if (k == s->mode) { a->rect(x - 35, 93, 70, 36, c->col[MMC_PANEL]); a->box(x - 35, 93, 70, 36, nc); }
            a->touch(x - 35, 93, 70, 36, on ? SN_TCH_LINE : SN_TCH_NONE, (int32_t)SN_TCHL(k, k == s->mode, MME_KNOB1, SN_NOENC, SN_NOBTN, 0));
            a->fit(x, 98, 64, SN_MODE[k], col, 1);
            if (on) sn_gems(c, a, x, 116, 5, sn_lvl_gems(lv), lv == 2 || lv == 4 || lv == 6, nc);
            else a->fw(MMW_LOCK, x - 3, 110);
        }
        a->alpha(sn_min(256, 40 + sw));
        a->fit(120, 134, 232, sn_word(c, SN_KNOBS), scol, 1);
        a->fit(120, 144, 232, sn_word(c, SN_KEYS4), c->col[MMC_MUTE], 1);
        a->alpha(256);
        a->fit(120, 154, 232, SN_TR(SNT_MODE), c->col[MMC_MUTE], 1);
        a->alpha(140 + sn_pulse(a, tm, 1600) * 116 / 256);
        y = sn_min(166, yf);
        a->fit(120, y, 232, SN_TR(ok ? SNT_PLAY_START : SNT_RECFIRST), ok ? c->col[MMC_PAD] : c->col[MMC_CAP0], sa);
        a->touch(0, y - 4, 240, 5 * sa + 8, ok ? SN_TCH_BTN : SN_TCH_NONE, MMB_PLAY);
        a->alpha(256);
    }
}
/* the start card plays the song with its melody, round and round from the next bar line, and the board behind the card
 * shows each bar of it as the game will lay it out */
static void sn_demo_tick(sn_t *s, const mm_api_t *a)
{
    uint32_t t = sn_track_now(a), ab = sn_clock(a) >> 8;
    if (!sn_juke_on(a) || (t == 0u && !sn_take_n(a))) { if (sn_demo(a)) sn_demo_stop(s, a); return; }
    if (!sn_demo(a) || s->demo_track != t || s->demo_mode != s->mode) {
        a->fw(MMW_DEMO, 0, 0);
        a->fw(MMW_CHART, (intptr_t)t, SN_GROUP[s->mode]);
        a->fw(MMW_STEP0, (intptr_t)((ab / 24u / 16u + 1u) * 16u), 0);
        s->demo_track = (uint8_t)t; s->demo_mode = s->mode;
        a->fw(MMW_DEMO, 1, 0); sn_solo(a, SN_GROUP[s->mode]);
    }
}
static void sn_demo_draw(const mm_ctx_t *c, const mm_api_t *a, uint32_t t)
{
    const uint8_t *ch = sn_chart(a);
    int32_t n = sn_chart_n(a), len = (n + 16) * 24, pos, st, bar;
    if (!sn_demo(a) || n <= 0) return;
    pos = sn_mod((int32_t)((sn_clock(a) >> 8) - (uint32_t)a->fw(MMW_STEP0, -1, 0) * 24u), len);
    bar = pos / SN_BAR;
    for (st = bar * 16; st < bar * 16 + 16 && st < n && st < SN_CN; st++) {
        int32_t d = pos - st * 24, x = SN_PX(st % SN_N), y;
        if (!ch[st]) continue;
        y = SN_PY(SN_N - 1 - sn_clamp(ch[st] - 1, 0, SN_N - 1));
        if (d >= 0 && d < 48) { a->alpha(256); sn_shape(c, a, (int32_t)t, x, y, 6, sn_zone(ch, st)); a->circ(x, y, 7 + d / 6, c->col[MMC_TEXT]); }
        else { a->alpha(d < 0 ? 150 : 70); sn_shape(c, a, (int32_t)t, x, y, 4, sn_zone(ch, st)); }
    }
    a->alpha(256);
}
/* the cards' own controls: KNOB 1-4 the difficulty (the song knobs turn the jukebox: the firmware's). Says
 * whether PLAY may start (MMW_CARD_OK) */
static void sn_card_tick(sn_t *s, mm_ctx_t *c, const mm_api_t *a)
{
    int32_t d = c->enc[MME_KNOB1] + c->enc[MME_KNOB2] + c->enc[MME_KNOB3] + c->enc[MME_KNOB4], k;
    uint32_t t = sn_track_now(a);
    if (!sn_juke_on(a)) a->fw(MMW_TUNE_SET, (intptr_t)t, 0);   /* (a firmware from before MMF_SONG: the jukebox's own song on) */
    if (t != s->card_track) {                    /* the song changed: it slides in */
        s->swap_dir = (int32_t)((t + SN_SONGS - s->card_track) % SN_SONGS) <= SN_SONGS / 2 ? 1 : -1;
        s->card_track = (uint8_t)t; s->swap_t = sn_tm(a);
        if (s->state == MM_OVER) { s->state = MM_TITLE; a->fw(MMW_STATE_SET, MM_TITLE, 0); a->fw(MMW_GAME_MS_SET, 0, 0); s->swap_t = 0; }   /* (after a game: the new song's card) */
    }
    for (k = 0; k < MM_NKEY; k++)                /* the keys play along, in the melody's voice */
        if (c->kdown >> k & 1u) { int32_t m[3]; m[0] = a->key_note(k) + 12 + (int32_t)a->fw(MMW_KBSH, 0, 0); m[1] = 200; m[2] = 0; a->fw(MMW_MEL, (intptr_t)m, 0); }
    if (d && s->state == MM_OVER && sn_tm(a) < 3200) a->fw(MMW_GAME_MS_SET, 3200, 0);
    if (d) {
        int m = sn_clamp(s->mode + (d > 0 ? 1 : -1), 0, sn_open(a) - 1);
        if (m != s->mode) { s->mode = (uint8_t)m; a->fw(MMW_MODE, m, 0); a->ui(76 + m * 3); a->keep_changed(); s->swap_t = sn_tm(a) - 120; }
        else a->ui(60);
    }
    if (s->state == MM_TITLE) sn_demo_tick(s, a); else if (sn_demo(a)) sn_demo_stop(s, a);
    c->led_glow |= SN_KEYS;                      /* (the keys that will steer) */
    a->fw(MMW_CARD_OK, sn_juke_on(a) && !(t == 0u && !sn_take_n(a)), 0);
}
static void sn_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sn_t *s = (sn_t *)st;
    sn_init(s, c, a);
    s->state = c->state;
    sn_resume(s, c, a);
    if (c->state == MM_PLAY) sn_play_tick(s, c, a); else sn_card_tick(s, c, a);
}
/* its cabinet in the cave (MMF_CAB), built like its game: a low stone case with a wide screen, and on it the line itself,
 * a string of beads lying in a coil and rearing up out of it in an S, with Rock for its head. Lit, the neck sways, a
 * light runs up the line bead by bead (Rock nods as it reaches him), the notes in the beads show, and on the screen a
 * small line wriggles across after a note. Dark (before the power): only its outlines, still */
static void sn_cab_bead(const mm_ctx_t *c, const mm_api_t *a, int32_t bx, int32_t by, int32_t i, int32_t run, int on, mm_col_t cap)
{
    a->disc(bx, by, 3, c->col[MMC_PANEL]);
    if (on && i == run) { a->disc(bx, by, 3, cap); a->circ(bx, by, 4, c->col[MMC_TEXT]); return; }
    a->circ(bx, by, 3, cap);
    if (on && i % 3 == 1) a->rect(bx - 1, by - 1, 2, 2, SN_ZONE[i / 3 % 4]);   /* (a note in it) */
}
static void sn_cabinet(const mm_cab_t *k, const mm_ctx_t *c, const mm_api_t *a)
{
    enum { NC = 12, NK = 8, NB = NC + NK };      /* beads: twelve in the coil, eight up the neck */
    int32_t x = k->x, y = k->y, lit = k->lit, on = k->on, i, pass, hx;
    uint32_t tm = c->ms;
    mm_col_t cap = on ? c->col[MMC_CAP0 + SN_CAP] : c->col[MMC_RIM], rim = c->col[MMC_RIM], panel = c->col[MMC_PANEL], text = c->col[MMC_TEXT];
    int32_t run = on ? (int32_t)(tm / 90u % (NB + 18u)) : -1;   /* the light: the bead it is in (past the head: a rest) */
    if (on) { a->alpha(lit * (36 + sn_pulse(a, tm, 2600) / 8) / 256); a->disc(x, y - 40, 20, cap); }   /* its glow */
    a->alpha(lit);
    for (pass = 0; pass < 2; pass++) {           /* the coil: its far half, the case, its near half */
        for (i = 0; i < NC; i++) {
            int32_t th = i * (65536 / NC) + 2700, z = a->sin(th);
            if ((z >= 0) != pass) continue;
            sn_cab_bead(c, a, x + ((13 * a->sin(th + 16384)) >> 14), y - 23 + ((3 * z) >> 14), i, run, on, cap);
        }
        if (pass) break;
        a->rect(x - 15, y - 19, 31, 14, panel); a->box(x - 15, y - 19, 31, 14, cap);
        a->rect(x - 18, y - 5, 37, 5, panel); a->box(x - 18, y - 5, 37, 5, cap);
        a->box(x - 12, y - 17, 25, 10, on ? text : rim);
#if AC_WINTER
        if (WN_ON(a)) {                          /* (snow on the case and its foot, lights along it) */
            wm_drift(a, x - 15, x + 16, y - 20, 1, 3u, on ? WNC_SNOW : rim); wm_drift(a, x - 24, x + 25, y - 1, 2, 8u, on ? WNC_SNOW : rim);
            if (on) wm_lights(a, x - 17, y - 6, x + 18, y - 6, 2, 5, tm, 4u);
        }
#endif
        if (on) {                                /* the game on it: a line wriggling across after a note */
            int32_t t = (int32_t)(tm / 110u % 30u), q;
            a->alpha(256);
            for (q = 0; q < 5; q++) {
                int32_t px = x - 14 + t - q * 2;
                if (px > x - 11 && px < x + 11) a->rect(px, y - 13 + ((2 * a->sin(px * 5000 + (int32_t)tm * 20)) >> 14), 2, 2, q ? cap : text);
            }
            if (t < 22 && ((tm / 200u) & 1u)) a->rect(x + 8, y - 13, 2, 2, SN_ZONE[tm / 3300u % 4u]);
            a->alpha(lit);
        }
    }
    for (i = 0; i <= NK; i++) {                  /* the neck: an S from the coil's middle up to the head, swaying more the higher */
        int32_t bx = x + ((8 * a->sin((i + 1) * (65536 / (NK + 1)))) >> 14) + (on ? (i * a->sin((int32_t)tm * 22 - i * 5000)) >> 16 : 0);
        if (i < NK) sn_cab_bead(c, a, bx, y - 28 - i * 3, NC + i, run, on, cap);
        else {
            hx = bx;
            if (on) a->rock(hx, y - 55 + (run >= NB && run < NB + 4 ? 1 : 0), 220, 0, (tm % 3700u) < 160u ? 40 : 256);
            else { a->disc(hx, y - 55, 6, panel); a->circ(hx, y - 55, 6, rim); a->px(hx - 2, y - 56, rim); a->px(hx + 2, y - 56, rim); }
#if AC_WINTER
            if (WN_ON(a) && on) sn_wn_hat(a, hx, y - 61 + (run >= NB && run < NB + 4 ? 1 : 0));
#endif
        }
    }
    a->alpha(256);
}
static void sn_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    sn_t *s = (sn_t *)st;
    uint32_t t, tm;
    int32_t gt, fl, play = c->state == MM_PLAY;
    if (c->state == MM_CAB) { sn_cabinet((const mm_cab_t *)st, c, a); return; }
    tm = (uint32_t)sn_tm(a);
    sn_init(s, c, a);
    s->state = c->state;
    t = (c->state == MM_TITLE ? sn_track_now(a) : s->track) % SN_SONGS;
    gt = s->playing || play ? sn_gt(s, a) : (int32_t)(sn_clock(a) >> 8);
    sn_board(c, a, t, gt, tm, s->mode == MM_PEBBLE || (play && gt < s->act[SNP_FX]));
    if (c->state == MM_TITLE) sn_demo_draw(c, a, t);
    else sn_line(s, c, a, t, gt, tm);
    if (play) {                                  /* (touch: the board's own four sides are the four ways) */
        a->touch(SN_BX, SN_BY, SN_BW, SN_BW / 4, SN_TCH_KEY, (int32_t)(25u | SN_TCHK_ONLY));
        a->touch(SN_BX, SN_BY + SN_BW * 3 / 4, SN_BW, SN_BW / 4, SN_TCH_KEY, (int32_t)(24u | SN_TCHK_ONLY));
        a->touch(SN_BX, SN_BY + SN_BW / 4, SN_BW / 2, SN_BW / 2, SN_TCH_KEY, (int32_t)(23u | SN_TCHK_ONLY));
        a->touch(SN_BX + SN_BW / 2, SN_BY + SN_BW / 4, SN_BW / 2, SN_BW / 2, SN_TCH_KEY, (int32_t)(26u | SN_TCHK_ONLY));
    }
    fl = (int32_t)a->fw(MMW_FLASH_LEFT, 0, 0);
    if (fl > 0) { a->alpha(fl * 110 / 300); a->rect(0, 0, 240, 240, c->col[MMC_CAP0]); a->alpha(256); }
    if (play) sn_hud(s, c, a, gt, tm);
    else sn_card(s, c, a);
}

/* its sign on the cabinet: a line winding, two notes under it */
static const uint8_t SN_SIGN[32] = {
    0x00, 0x00, 0x1F, 0xF0, 0x3F, 0xF8, 0x30, 0x38, 0x30, 0x00, 0x3F, 0xE0, 0x1F, 0xF8, 0x00, 0x38,
    0x00, 0x18, 0x38, 0x18, 0x3F, 0xF8, 0x1F, 0xF0, 0x00, 0x00, 0x60, 0x06, 0x60, 0x06, 0x00, 0x00,
};

MM_MACHINE(serpentine) = {
#if AC_WINTER
    MM_MAGIC, MM_API, sizeof(sn_t), 17, 101, 0, 0,   /* (the winter skin's file: main's version and 100, docs/WINTER.md) */
#else
    MM_MAGIC, MM_API, sizeof(sn_t), 17, 1, 0, 0,
#endif
    SN_CAP, 0, 0, MMF_CARD | MMF_SONG | MMF_CAB, /* its own hearts, tickets and cards; a song machine; its own cabinet */
    "SERPENTINE", SN_HELP, SN_SIGN,
    sn_start, sn_tick, sn_draw,
    0,
};
