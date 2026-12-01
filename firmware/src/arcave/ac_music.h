/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's tunes. Each is read off the one clock (ac_synth.h): the bar and the sixteenth come from tr_tick, so
 * every tune, on every FM-1 that shares the clock, turns its bars over at the same moment. Each jukebox tune has its
 * own key (SONG_KEY), and the keyboard plays in it (key_play). With LINK on, every tune goes back to the one shared
 * key, C major pentatonic (A minor pentatonic is the same five), so FM-1s on different tunes still agree. The little
 * sounds of the games stay in C major pentatonic, which sits inside every one of the keys. Runs in the audio interrupt. */

enum { MUS_OFF, MUS_INTRO, MUS_JUKE, MUS_LESSON, MUS_ROLL, MUS_SONG };   /* MUS_ROLL: the course's own piece (ac_rollmus.h); MUS_SONG: MY SONG 1 or 2 (ac_profrec.h) */
static void mus_song_tick(uint32_t tick);
static void av_halt(void);                       /* (ac_adv.h: the ADVANCED recording's song, its own player) */
static volatile uint8_t av_on, av_dead, av_prev;   /* (av_prev: a rhythm heard on its page, ac_adv.h) */
static volatile uint8_t mus_mode = MUS_OFF, mus_track;
#include "ac_mz.h"                              /* the tune watched (the tap) and touched (the nudges) by the machines */

static const uint8_t SC_PEN[5] = {0, 2, 4, 7, 9}, SC_MPEN[5] = {0, 3, 5, 7, 10};
typedef struct {
    const char *name;
    uint8_t bpm, root, minor, pad, lead, arp_wave, lead_wave;
    int8_t prog[4][3];
    const char *bass, *arp, *kick, *snare, *hat;
} song_t;
#define JUKE_N 6
static const song_t SONGS[JUKE_N] = {
    /* 0: the tune the player made at the dish; its tempo and its notes come from the save */
    {"", 90, 48, 0, 26, 0, W_TRI, W_SINE, {{0, 2, 4}, {0, 2, 4}, {-2, 0, 2}, {1, 3, 5}},
     "o..o..o.o..o..q.", "................", "x.......x.......", "................", "x.x.x.x.x.x.x.x."},
    {"SPORE DRIFT", 84, 48, 0, 34, 70, W_TRI, W_SINE, {{0, 2, 4}, {0, 2, 4}, {1, 3, 5}, {0, 2, 4}},
     "o.......o.....q.", "0.1.2.1.0.1.2.3.", "................", "................", "x...x...x...x..."},
    {"CRYSTAL STEPS", 108, 45, 1, 20, 90, W_SQUARE, W_TRI, {{0, 2, 4}, {-2, 0, 2}, {1, 3, 5}, {0, 2, 4}},
     "o..o..o.o..o..q.", "0.2.1.3.0.2.1.3.", "x...x...x...x...", "....x.......x...", "x.x.x.x.x.x.x.x."},
    {"MYCELIUM NIGHTS", 96, 45, 1, 30, 110, W_TRI, W_SAW, {{0, 2, 4}, {0, 2, 4}, {-1, 1, 3}, {-2, 0, 2}},
     "o.....o...o..q..", "0..1..2.0..1..3.", "x.....x...x.....", "....x.......x..x", "..x...x...x...xx"},
    {"OPAL TIDE", 72, 48, 0, 44, 60, W_SINE, W_TRI, {{0, 2, 4}, {2, 4, 6}, {1, 3, 5}, {-1, 1, 3}},
     "o...............", "0...2...1...3...", "x...............", "........x.......", "....x.......x..."},
    {"ROLL ON", 126, 48, 0, 16, 120, W_SQUARE, W_SQUARE, {{0, 2, 4}, {1, 3, 5}, {-2, 0, 2}, {-1, 1, 3}},
     "o.o.o.q.o.o.o.q.", "0123012301230123", "x...x...x...x.x.", "....x.......x...", "x.xxx.xxx.xxx.xx"},
};

/* each tune's own key (its root; SONGS[].root is its place in the shared key, used with LINK on): the player's own and
 * SPORE DRIFT in C major, CRYSTAL STEPS in A minor, MYCELIUM NIGHTS in D minor, OPAL TIDE in F major, ROLL ON in G major */
static const uint8_t SONG_KEY[JUKE_N] = {48, 48, 45, 50, 53, 55};
static volatile uint8_t mus_shared;              /* LINK is on: every tune in the shared key (arcave.c sets it) */
static int32_t song_root(const song_t *s) { int32_t t = (int32_t)(s - SONGS); return mus_shared ? s->root : SONG_KEY[t]; }

/* the player's own tune (kept in the save; ac_game.c copies it here) */
#define TAKE_MAX 48
static volatile uint8_t take_n, take_bpm = 90;
static uint8_t take_ev[TAKE_MAX][2];             /* [step of 32 | octave << 5, key | length << 5]: the octave (OCT- OCT+ at the
                                                    dish) in the first byte's top three bits, -2..+2 (0 in every song made
                                                    before it could be set); how long the key was held in the second's
                                                    (TK_LEN: 0, a note that rings out by itself, as every note made before) */
static uint32_t tk_step(const uint8_t *e) { return e[0] & 31u; }
static int32_t tk_oct(const uint8_t *e) { return (int32_t)(int8_t)(e[0] & 0xE0u) >> 5; }
static uint8_t tk_pack(uint32_t step, int32_t oct) { return (uint8_t)((step & 31u) | (((uint32_t)oct & 7u) << 5)); }
/* a note's length: the second byte's top three bits -> sixteenths (0: it rings out by itself, as a key tapped) */
static const uint8_t TK_LEN[8] = {0, 1, 2, 3, 4, 6, 8, 16};
static uint32_t tk_key(const uint8_t *e) { return (e[1] & 31u) % AC_NKEY; }
static uint32_t tk_len(const uint8_t *e) { return TK_LEN[e[1] >> 5]; }
static uint32_t tk_lcode(uint32_t steps)         /* sixteenths held (1 and up) -> the nearest length there is, 1..7 */
{
    uint32_t c, best = 1;
    for (c = 2; c < 8u; c++) if (iabs((int32_t)TK_LEN[c] - (int32_t)steps) < iabs((int32_t)TK_LEN[best] - (int32_t)steps)) best = c;
    return steps ? best : 0u;
}
static uint8_t tk_sane(uint32_t b)               /* a step byte from a save: an octave out of range is none */
{
    int32_t o = (int32_t)(int8_t)(b & 0xE0u) >> 5;
    return tk_pack(b & 31u, o >= -2 && o <= 2 ? o : 0);
}
/* the song's four knobs, 0..8 each (KNOB 1-4 at the dish): echo, reverb, distortion, and (F8 stage 0, 2026-11-30) the
   EFFECT's level (8: the EFFECT as it always was; it replaced a chorus of two more copies of every note) */
#define TAKE_FX_MAX 8
#define TAKE_EL 3                                /* take_fx[TAKE_EL]: the EFFECT's level */
static volatile uint8_t take_fx[4] = {4, 0, 0, 8};
/* one of the player's notes, with the effects on it. irq: from the tune (the interrupt), else from the main loop, after
 * delay ms. Each knob's eight steps rise on a curve: gentle at first, far stronger at the top (echo: more of it, and it
 * comes back longer, take_bus; reverb: wetter, the dry note stepping back, and a longer ring; distortion: driven up to
 * 32 times into the clip; the EFFECT's level: ac_synth.h sy_efx_lvl) */
static const uint8_t TV_SEND[9] = {0, 40, 70, 100, 130, 160, 195, 225, 255}, TV_RSND[9] = {0, 36, 64, 96, 128, 160, 196, 228, 255};
static const uint8_t TV_DRV[9] = {0, 2, 3, 5, 8, 12, 18, 27, 40};
static const uint16_t TV_DVOL[9] = {3000, 2600, 2300, 2050, 1850, 1700, 1580, 1480, 1400};   /* (a clipped note is louder) */
#define SEND TV_SEND
#define RSND TV_RSND
#define DRV TV_DRV
#define DVOL TV_DVOL
/* the song's SOUND (ALGORITHM at the dish; 2026-11-28): GLASS, the triangle every song had before, then the waves with a
   TONE: a bell and keys (FM), a pluck (phase distortion: bright for its first 75 ms, short, so it is no KEYS), a sync's tear, a hollow fold, a clang (ring), a buzz (a saw with
   its octave under it). Each: its wave, its TONE from and to and how long (ms), the FM's or the ring's ratio (16ths), its
   level against GLASS (%), how long a note rings (ms) */
#define TAKE_SND_N 12
static volatile uint8_t take_snd;                /* the SOUND now: the keys', and every note recorded from now on */
static uint8_t take_es[TAKE_MAX];
/* the song's EFFECT (SELECT at the dish; 2026-11-29): on all its notes, while it plays (take_bus), EF_* in ac_synth.h */
static volatile uint8_t take_efx;
static const char *const TK_EFX_NAME[EF_N] = {"NO EFFECT", "FLANGE", "CHORUS", "PHASER", "PING-PONG", "TAPE", "CRUSH", "SWEEP", "PUMP", "VAST",
                                                 "RESONATE", "SHIMMER", "GRAINS", "REPEAT"};                /* each note's own SOUND, as it was recorded (a part added in another SOUND
                                                    plays in that one; the notes there were keep theirs) */
static const char *const TK_SND_NAME[TAKE_SND_N] = {"GLASS", "BELL", "KEYS", "PLUCK", "TEAR", "HOLLOW", "CLANG", "BUZZ",
                                                     "STRING", "PIPE", "CHOIR", "SWARM"};
static const struct { uint8_t wave, t0, t1, ratio; uint16_t tms; uint8_t pct; uint16_t dur; } TK_SND[TAKE_SND_N] = {
    {W_TRI, 0, 0, 0, 0, 100, 700},     {W_FM, 170, 25, 56, 900, 59, 1400},  {W_FM, 140, 10, 16, 260, 85, 900},
    {W_PD, 255, 15, 0, 75, 115, 420},  {W_SYNC, 20, 150, 0, 600, 143, 700}, {W_FOLD, 210, 40, 0, 500, 105, 800},
    {W_RING, 255, 255, 37, 0, 100, 900}, {W_SUB, 200, 200, 0, 0, 115, 600},
    /* (step 5) a plucked string, bright then mellow; a reed pipe; a choir's "ah" closing to "oh"; five saws */
    {W_STRING, 230, 70, 0, 900, 117, 1500}, {W_PIPE, 60, 60, 0, 0, 255, 900}, {W_VOICE, 0, 190, 0, 800, 146, 1000},
    {W_SWARM, 180, 180, 0, 0, 230, 800},
};
static void take_tone(int irq, uint32_t s)       /* SOUND s's TONE, for the next note (sfx_tone / sy_tone) */
{
    s %= TAKE_SND_N;
    if (TK_SND[s].wave < W_FM) return;
    if (irq) sy_tone(TK_SND[s].t0, TK_SND[s].t1, TK_SND[s].tms, TK_SND[s].ratio);
    else sfx_tone(TK_SND[s].t0, TK_SND[s].t1, TK_SND[s].tms, TK_SND[s].ratio);
}
static void take_voice_s(int32_t note, int irq, uint32_t delay, uint32_t sn)   /* a note in SOUND sn */
{
    uint32_t e = take_fx[0] % 9u, r = take_fx[1] % 9u, d = take_fx[2] % 9u, vol = DVOL[d];
    sn %= TAKE_SND_N;
    vol = vol * TK_SND[sn].pct / 100u;
    if (r) vol = vol * (24u - r) / 24u;
    take_tone(irq, sn);                          /* (one voice a note: the chorus's two copies are gone, F8 stage 0) */
    if (irq) sy_bus(); else sfx_bus();           /* (through the song's EFFECT) */
    if (irq) sy_now_fx(note, TK_SND[sn].dur, TK_SND[sn].wave, vol, 5, SEND[e], 0, 0, 0, RSND[r], DRV[d]);
    else sfx_fx(note, delay, TK_SND[sn].dur, TK_SND[sn].wave, vol, 5, SEND[e], 0, 0, 0, RSND[r], DRV[d]);
}
/* the same note HELD (a key held down at the dish): it falls to a little over half and stays until take_let_go. Held past
   a third of a second it starts to sing: a vibrato of 14 cents at 5.2 Hz, coming in gently. h: its handles, three (only
   the first used since the chorus's copies went, F8 stage 0) */
static void take_hold_s(int32_t note, uint16_t *h, int irq, uint32_t sn)
{
    uint32_t e = take_fx[0] % 9u, r = take_fx[1] % 9u, d = take_fx[2] % 9u, k, vol = DVOL[d], w;
    sn %= TAKE_SND_N; w = TK_SND[sn].wave;
    vol = vol * TK_SND[sn].pct / 100u;
    if (r) vol = vol * (24u - r) / 24u;
    for (k = 0; k < 3u; k++) h[k] = 0;
    if (irq) sy_move(52, 350, 14, 0, 0, 0); else sfx_move(52, 350, 14, 0, 0, 0);
    take_tone(irq, sn);
    if (irq) sy_bus(); else sfx_bus();
    h[0] = (uint16_t)(irq ? sy_now_hold(note, w, vol, 5, 700, 140, 300, SEND[e], 0, 0, RSND[r], DRV[d])
                          : sfx_hold(note, w, vol, 5, 700, 140, 300, SEND[e], 0, 0, RSND[r], DRV[d]));
}
/* a song or a save from before the EFFECT's level (F8 stage 0), whose fourth knob was the chorus (c, 0-8): none, the
   EFFECT at full; with no EFFECT, SELECT's CHORUS at that level (close, thinner at the top); with another EFFECT, the
   chorus dropped (Ben, 2026-11-29). take_efx first */
static void take_old_chorus(uint32_t c)
{
    if (c && !take_efx) { take_efx = EF_CHORUS; take_fx[TAKE_EL] = (uint8_t)imin((int32_t)c, TAKE_FX_MAX); }
    else take_fx[TAKE_EL] = TAKE_FX_MAX;
}
static void take_voice_at(int32_t note, int irq, uint32_t delay) { take_voice_s(note, irq, delay, take_snd); }   /* (in the SOUND now) */
static void take_hold(int32_t note, uint16_t *h, int irq) { take_hold_s(note, h, irq, take_snd); }
static void take_let_go(uint16_t *h) { uint32_t k; for (k = 0; k < 3u; k++) { sfx_release(h[k]); h[k] = 0; } }
static int32_t key_note(int32_t key);
static void take_voice(int32_t note, int irq);
/* the player's song playing (the interrupt): each held note's handles and the tick it is let go at */
static uint16_t take_ph[TAKE_MAX][3];
static uint32_t take_poff[TAKE_MAX];
static void take_play_note(uint32_t k, uint32_t tick)
{
    int32_t note = key_note((int32_t)tk_key(take_ev[k])) + 12 + 12 * tk_oct(take_ev[k]);
    uint32_t j, len = tk_len(take_ev[k]);
#ifdef DINGHY_HOST
    if (take_es[k]) printf("%6u ms  song: note %u in %s\n", fm1_ms, (unsigned)k, TK_SND_NAME[take_es[k] % TAKE_SND_N]);
#endif
    if (!len) { take_voice_s(note, 1, 0, take_es[k]); return; }   /* (each note in the SOUND it was recorded in) */
    for (j = 0; j < 3u; j++) if (take_ph[k][j]) sy_let_go(take_ph[k][j]);
    take_hold_s(note, take_ph[k], 1, take_es[k]);
    take_poff[k] = tick + len * TICKS_STEP;
#ifdef DINGHY_HOST
    printf("%6u ms  song: note %u held from tick %u\n", fm1_ms, (unsigned)k, (unsigned)tick);
#endif
}
static void take_play_off(uint32_t tick)         /* (every tick, whatever plays: a held note always ends) */
{
    uint32_t k, j;
    for (k = 0; k < TAKE_MAX; k++)
        if (take_ph[k][0] && (int32_t)(tick - take_poff[k]) >= 0) {
            for (j = 0; j < 3u; j++) { if (take_ph[k][j]) sy_let_go(take_ph[k][j]); take_ph[k][j] = 0; }
#ifdef DINGHY_HOST
            printf("%6u ms  song: note %u let go at tick %u\n", fm1_ms, (unsigned)k, (unsigned)tick);
#endif
        }
}
#undef SEND
#undef RSND
#undef DRV
#undef DVOL
/* the echo and reverb (shared by every sound) set for the player's song while it is what plays (the dish, or its tune
 * on the jukebox): the echo three sixteenths long at its tempo, coming back more often the higher KNOB 1; the reverb
 * ringing longer the higher KNOB 2. Off: as they were (the music room sets its own as it is entered) */
static uint8_t take_bus_on;
static void take_bus(int on)
{
    static const uint8_t FB[9] = {115, 120, 130, 145, 160, 175, 190, 205, 220};
    if (on) {
        uint32_t r = take_fx[1] % 9u, n = 22050u * 45u / (uint32_t)imax(take_bpm, 40), ef = take_fx[TAKE_EL] ? take_efx % EF_N : EF_NONE;   /* (level 0:
                                                    as with no EFFECT, its echo and reverb too) */
        if (n > SY_DLN) n = n * 2u / 3u;         /* (slow: two sixteenths) */
        if (ef == EF_PINGPONG && 2u * n <= SY_DLN) n *= 2u;   /* (PING-PONG: right at the echo's time, left at twice it) */
        if (ef == EF_REPEAT) {                   /* (REPEAT: its catch in the echo's second half; the echo three sixteenths,
                                                    two or one, whichever fits the first) */
            uint32_t s16 = 22050u * 15u / (uint32_t)imax(take_bpm, 40);
            n = 3u * s16 <= SY_DLN / 2u ? 3u * s16 : 2u * s16 <= SY_DLN / 2u ? 2u * s16 : s16;
        }
        sy_echo_len = n; sy_echo_fb = FB[take_fx[0] % 9u];
        sy_rv_fb = 214 + (int32_t)r * 4; sy_rv_hold = 4200 + (int32_t)r * 1200;
        if (ef == EF_VAST) { sy_rv_fb = 242; sy_rv_hold = 20000; }   /* (VAST: a reverb that barely dies, 14 s awake) */
        if (ef == EF_SHIMMER) { sy_rv_fb = 236; sy_rv_hold = 16000; }   /* (SHIMMER: long, a little less) */
        sy_efx_lvl = (uint8_t)imin(take_fx[TAKE_EL], 8);
        sy_efx = (uint8_t)ef;
        take_bus_on = 1;
    } else if (take_bus_on) {
        sy_echo_len = SY_DLN; sy_echo_fb = 115; sy_rv_fb = 214; sy_rv_hold = 4200;
        sy_efx = EF_NONE; sy_efx_lvl = 8;
        take_bus_on = 0;
    }
}
static void take_voice(int32_t note, int irq) { take_voice_at(note, irq, 0); }

static int32_t mus_deg(const song_t *s, int32_t d)
{
    const uint8_t *sc = s->minor ? SC_MPEN : SC_PEN;
    int32_t o = d >= 0 ? d / 5 : -((4 - d) / 5);
    return song_root(s) + sc[d - o * 5] + 12 * o;
}
static int32_t key_note(int32_t key)             /* a key of the 27 -> a note of C major pentatonic: the player's own
                                                    song, recorded and played back in it (saved songs keep their notes) */
{
    int32_t d = key * 15 / 26;
    return 48 + SC_PEN[d % 5] + 12 * (d / 5);
}
/* a key of the 27 -> a note of the tune that is playing, in its own key: the lowest key its home note (around C3), each
 * key to the right the same or the next note up, over three octaves; no key is wrong. No tune playing (the intro, the
 * dark cave): C major pentatonic */
static int32_t key_play(int32_t key)
{
    const song_t *s = &SONGS[mus_mode == MUS_JUKE ? mus_track % JUKE_N : 0];
    int32_t r = song_root(s), base = 48 + ((r - 48) % 12 + 12) % 12, d = key * 15 / 26;
    const uint8_t *sc = s->minor ? SC_MPEN : SC_PEN;
    if (base > 54) base -= 12;
    return base + sc[d % 5] + 12 * (d / 5);
}

static const uint8_t INTRO_CH[4][4] = {{48, 55, 64, 71}, {45, 52, 60, 67}, {41, 48, 57, 64}, {43, 50, 59, 64}};
static const uint8_t INTRO_PENT[9] = {60, 62, 64, 67, 69, 72, 74, 76, 79};

static void mus_intro(uint32_t step)
{
    uint32_t bar = step / 32u, s = step % 32u, k;
    const uint8_t *ch = INTRO_CH[bar % 4u];
    if (s == 0u) {
        for (k = 0; k < 4u; k++) {
            sy_now(ch[k], 5600, W_SINE, 1640, 1600, 0, -5, (int32_t)k * 20 - 30, 0);
            sy_now(ch[k], 5600, W_TRI, 720, 2000, 0, 6, 30 - (int32_t)k * 20, 0);
        }
        sy_now(ch[0] - 12, 1600, W_SINE, 5200, 20, 0, 0, 0, 0);
    }
    if (s == 20u) sy_now(ch[0] - 12, 900, W_SINE, 3200, 20, 0, 0, 0, 0);
    if (s == 24u) sy_now(ch[0], 700, W_SINE, 2300, 20, 0, 0, 0, 0);
    if (!(s & 3u)) {
        uint32_t seed = (bar / 16u) * 100u + (bar % 8u) * 8u + s / 4u;
        if (ihash(seed) < 30147u)                /* 0.46 */
            sy_now(INTRO_PENT[ihash(seed + 50u) * 9u >> 16], 1100, W_SINE, 2460, 8, 150, 0, 0, 0);
    }
}

/* The tune's two melodic parts, a step at a time: the arpeggio and the lead line. Each returns the note's scale step
 * (for mus_deg) or MUS_NONE. mus_juke plays them, and CRYSTAL ROAD (ac_mach.h) reads its chart from them, so the two
 * can never drift apart. */
#define MUS_NONE (-99)
static int32_t mus_arp_dd(const song_t *g, uint32_t step)
{
    uint32_t bar = step / 16u, s = step % 16u;
    const int8_t *ch = g->prog[bar % 4u];
    char c = g->arp[s];
    int32_t d;
    if (c < '0' || c > '3') return MUS_NONE;
    d = c == '3' ? ch[0] + 5 : ch[c - '0'];
    if (bar % 16u >= 8u && (s & 4u)) d += 5;     /* the second half of the phrase climbs */
    return d;
}
static int32_t mus_lead_dd(const song_t *g, uint32_t track, uint32_t step)
{
    uint32_t bar = step / 16u, s = step % 16u, seed;
    const int8_t *ch = g->prog[bar % 4u];
    if (!g->lead || (s & 1u)) return MUS_NONE;
    seed = track * 977u + (bar / 8u % 4u) * 131u + (bar % 4u) * 16u + s;
    if (ihash(seed) >= (uint32_t)g->lead * 200u) return MUS_NONE;
    return (int32_t)(ihash(seed + 7u) * 8u >> 16) + ch[0] % 5 + 5;
}

/* CRYSTAL ROAD plays a song from its own bar 0: mus_step0 is the step it starts on (a multiple of 16, so the bar lines
 * stay where LINK has them). While mus_solo is set (the notes caught at a time: 4 one a beat, 2 a half beat, 1 all),
 * the song's chart notes are left out of the tune for the player's keys to put back. mus_chart holds the chart: a
 * step's scale step on the keyboard + 1 (0: no note), for the song's mus_chart_n steps */
#define MUS_CHART_MAX 512
static volatile uint32_t mus_step0;
static volatile uint8_t mus_solo;
static volatile uint8_t mus_duo;                 /* UNDERSONG (ac_duo.h): the melody is the two players', the tune's lead rests */
static volatile uint8_t mus_demo;                /* the start card: the chart played by the tune itself, perfectly, round and round */
static uint8_t mus_chart[MUS_CHART_MAX];
static volatile uint16_t mus_chart_n;
/* the demo loops the whole song, the tune under it too, with a bar between (the drums rest, then a fill: a count-in):
 * step ss -> its step in the song (mus_chart_n and over: that bar between) */
static uint32_t mus_cs(uint32_t ss)
{
    uint32_t n = mus_chart_n;
    if (!mus_demo || !n) return ss;
    if ((int32_t)ss < 0) return (int32_t)ss >= -16 ? n + 16u - (uint32_t)(-(int32_t)ss) : n;   /* (before its first bar: the bar between) */
    return ss % (n + 16u);
}
static int mus_charted(uint32_t ss)              /* step ss of the song is the player's to play */
{
    ss = mus_cs(ss);
    return mus_solo && ss < mus_chart_n && mus_chart[ss];
}
static int mus_in_song(uint32_t ss) { return mus_solo && (mus_demo || mus_cs(ss) < mus_chart_n); }   /* a CRYSTAL ROAD song (or its demo) is under way */
static int32_t mus_take_first(uint32_t s32)      /* the player's own song: its first note at this step of 32, or -1 */
{
    uint32_t k;
    for (k = 0; k < take_n; k++) if (tk_step(take_ev[k]) == s32) return (int32_t)k;
    return -1;
}

/* ---- CRYSTAL ROAD's melodies: one written for each jukebox tune, to be played on the keys. A bar is 16 steps; each
 * note is a step of the keyboard's ladder (key_play: 0..f, '.' a rest), so the key pressed is the note heard. A hook,
 * the hook again with a turn, (eight bars) something new, the hook to close. Over the tune's own chords */
static const char *const MELODY[JUKE_N][8] = {
    {0},
    {"a.a.9.7.8...5...", "a.a.9.7.c...a...", "b.b.a.8.6...8...", "a.9.7.8.a......."},                          /* SPORE DRIFT */
    {"a.a.c.a.9.8.a...", "8.9.a.9.8.6.5...", "a.a.c.a.d.c.a...", "b.a.9.8.9...a...",                              /* CRYSTAL STEPS */
     "c.cd.c.a.c.d.e..", "d.c.a.9.a.8.9...", "a.a.c.a.9.8.a...", "8.9ab.a.9.8.a..."},
    {"8..8..9.a...8.6.", "5..6..8.7.......", "9..9..b.a...9.6.", "8..7..5.3.......",                              /* MYCELIUM NIGHTS */
     "8..8..9.a...d.c.", "a..b..a.8.......", "9..9..b.c.b.9.6.", "8.7.5.6.5......."},
    {"7...8.9.a...8...", "9...a.b.c...9...", "8...7.6.5...6...", "7...6...5......."},                          /* OPAL TIDE */
    {"5.7.8.7.a...8...", "6.8.9.8.b...9...", "3.5.7.5.8...7...", "4.6.8.6.9.8.6.4.",                              /* ROLL ON */
     "5.78.7.a.a.8.7..", "6.89.8.b.b.9.8..", "3.57.5.8.8.7.5..", "4.6.8.9.a...a..."},
};
static uint32_t mus_song_bars(uint32_t track)    /* 4 bars if slower than 90 BPM, 8 if not */
{
    uint32_t bpm = track % JUKE_N == 0u ? take_bpm : SONGS[track % JUKE_N].bpm;
    return bpm >= 90u ? 8u : 4u;
}
static uint32_t mus_song_steps(uint32_t track) { return mus_song_bars(track) * 16u; }
static int32_t mus_ladder(const song_t *g, int32_t d)   /* a step of the ladder -> its note, in the tune's own key */
{
    int32_t r = song_root(g), base = 48 + ((r - 48) % 12 + 12) % 12;
    const uint8_t *sc = g->minor ? SC_MPEN : SC_PEN;
    if (base > 54) base -= 12;
    return base + sc[d % 5] + 12 * (d / 5);
}
/* a song's note at step ss: its step on the ladder (0..15), or MUS_NONE. pitch: the note as it sounds (an octave over
 * the key); part: 1 a melody, 2 the player's own song */
static int32_t mus_note_k;                       /* (the take's: which note mus_note_at found, for its SOUND) */
static int32_t mus_note_at(uint32_t track, uint32_t ss, int32_t *pitch, int *part)
{
    const song_t *g = &SONGS[track % JUKE_N];
    const char *bar;
    char c;
    int32_t d;
    if (track % JUKE_N == 0u) {
        int32_t k = mus_take_first(ss % 32u), key;
        if (k < 0) return MUS_NONE;
        mus_note_k = k;
        key = (int32_t)tk_key(take_ev[k]);
        *pitch = key_note(key) + 12 + 12 * tk_oct(take_ev[k]); *part = 2;
        return key * 15 / 26;
    }
    bar = MELODY[track % JUKE_N][(ss / 16u) % mus_song_bars(track)];
    c = bar ? bar[ss % 16u] : '.';
    d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : MUS_NONE;
    if (d == MUS_NONE) return MUS_NONE;
    *pitch = mus_ladder(g, d) + 12; *part = 1;
    return d;
}
/* the melody's own voice: a bright square with a bell an octave over it, nearly dry (a little echo blurs the beat),
 * so it stands out of the mix. irq: from the tune (the interrupt); vol: 256 a note the player caught, less one the tune
 * plays for them; delay: ms to wait (a key pressed a little early sounds on the beat) */
static void mus_mel_voice(int32_t p, int irq, uint32_t vol, uint32_t delay)
{
    if (irq) { sy_now(p, 340, W_SQUARE, 2800u * vol / 256u, 2, 24, 0, 0, 0); sy_now(p + 12, 260, W_SINE, 1500u * vol / 256u, 2, 30, 0, 0, 0); }
    else { sfx(p, delay, 340, W_SQUARE, 2800u * vol / 256u, 2, 24); sfx(p + 12, delay, 260, W_SINE, 1500u * vol / 256u, 2, 30); }
}

static void mus_juke(uint32_t step)
{
    const song_t *g = &SONGS[mus_track % JUKE_N];
    uint32_t bar, s, phrase, k, ss = step - mus_step0;
    const int8_t *ch;
    int quiet, solo, insong;
    int32_t d;
    char c;
    uint32_t nB = 0, nA = 0, nD = 0, nL = 0, nO = 0, nH = 0, nS = 0;   /* the nudges' levels (ac_mz.h); all 0: the tune as ever */
    step = ss;                                   /* (the tune counts its bars from mus_step0: wrapping keeps them whole) */
    if (mus_demo && mus_chart_n) {               /* the demo: the tune goes round with the song, the bar between it the tune's last */
        uint32_t c = mus_cs(ss);
        step = c < mus_chart_n ? c : 15u * 16u + (c - mus_chart_n);
    }
    bar = step / 16u; s = step % 16u; phrase = bar % 16u; ch = g->prog[bar % 4u];
    quiet = phrase >= 12u && mus_track != 0u;    /* every fourth four bars: the drums rest */
    solo = mus_charted(ss);
    insong = mus_in_song(ss) || mus_duo;                    /* (the melody is the player's: the tune's own lead rests, the arpeggio steps back) */
    /* the nudges (ac_mz.h, docs/MACHINE-MUSIC.md): what a machine's player leans on, read here once a sixteenth. Each
       only ever ADDS notes of the tune's own scale on the tune's own sixteenths, quieter than the part it leans on (or,
       MZN_HUSH, rests the drums; MZN_OPEN also sends more of the arpeggio and the lead to the echo). Not while a song is
       being played on CRYSTAL ROAD or in UNDERSONG */
    mz_levels();
    if (!insong && !mus_demo) { nB = mz_lv[MZN_BASS]; nA = mz_lv[MZN_ARP]; nD = mz_lv[MZN_DRUMS]; nL = mz_lv[MZN_LEAD]; nO = mz_lv[MZN_OPEN]; nH = mz_lv[MZN_HUSH]; nS = mz_lv[MZN_SPARK]; }
    if (nH) quiet = 1;                           /* MZN_HUSH: the drums rest for as long as it lasts */
    mz_at((step & 255u) | (uint32_t)quiet << 8 | (uint32_t)(mus_track % JUKE_N) << 9 | ((uint32_t)mus_deg(g, ch[0]) & 127u) << 16);
    if (s == 0u && g->pad) {
        for (k = 0; k < 3u; k++) {
            uint32_t beat_ms = 60000u / (tr_bpm_q8 >> 8);
            sy_now(mus_deg(g, ch[k] + 5), beat_ms * 4u + 600u, W_SINE, g->pad * 40u, beat_ms, 40, -4, (int32_t)k * 30 - 30, 0);
            sy_now(mus_deg(g, ch[k] + 5), beat_ms * 4u + 600u, W_TRI, g->pad * 16u, beat_ms, 0, 5, 30 - (int32_t)k * 30, 0);
        }
        mz_hit(MZ_PAD, mus_deg(g, ch[0] + 5));
    }
    /* MZN_OPEN: on each beat a soft high note of the chord, swelling in, nearly all of it into the echo */
    if (nO && !(s & 3u)) MZ_NOTE(mus_deg(g, ch[(s >> 2) % 3u] + 10), 800, W_SINE, 400u + 800u * nO / 255u, 120, 200, 0, (s & 4u) ? 30 : -30, 0);
    c = g->bass[s];
    if (c == 'o') { sy_now(mus_deg(g, ch[0]) - 12, 420, W_SINE, 5200, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, mus_deg(g, ch[0]) - 12); }
    else if (c == 'q') { sy_now(mus_deg(g, ch[2]) - 12, 300, W_SINE, 4200, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, mus_deg(g, ch[2]) - 12); }
    /* MZN_BASS: each bass note gets its octave over it, softly (brighter); where the bass rests on the last "and" of a
       half bar it walks to the chord's middle note and, from MZ_MORE up, on the first "and" to its top one */
    if (nB) {
        if (c == 'o' || c == 'q') MZ_NOTE(mus_deg(g, ch[c == 'o' ? 0 : 2]), 300, W_TRI, 600u + 1200u * nB / 255u, 4, 60, 0, 0, 0);
        else if ((s & 7u) == 6u || (nB >= MZ_MORE && (s & 7u) == 2u)) {
            int32_t n = mus_deg(g, ch[(s & 7u) == 6u ? 1 : 2]) - 12;
            MZ_NOTE(n, 280, W_SINE, 2000u + 2200u * nB / 255u, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, n);
        }
    }
    d = mus_arp_dd(g, step);
    if (d != MUS_NONE) {
        sy_now(mus_deg(g, d) + 12, 260, g->arp_wave, (g->arp_wave == W_SQUARE ? 900u : 1700u) * (insong ? 5u : 10u) / 10u, 4, 90u + nO * 100u / 255u, 0, (s & 2u) ? 28 : -28, 0);
        mz_hit(MZ_ARP, mus_deg(g, d) + 12);
    }
    /* MZN_ARP: each note of the arpeggio doubled an octave up, softly, on the other side; from MZ_MORE up a note
       answers itself a sixteenth later where the arpeggio rests. YOUR SONG has no arpeggio: the nudge plays it one,
       the chord's notes up and down in eighths */
    if (nA) {
        if (d != MUS_NONE) MZ_NOTE(mus_deg(g, d) + 24, 200, W_SINE, 500u + 900u * nA / 255u, 3, 130, 0, (s & 2u) ? -34 : 34, 0);
        else if (mus_track == 0u && !(s & 1u)) {
            int32_t n = mus_deg(g, ch[(s >> 1 & 3u) == 3u ? 1 : s >> 1 & 3u] + 5) + 12;
            MZ_NOTE(n, 240, W_TRI, 700u + 1000u * nA / 255u, 4, 110, 0, (s & 2u) ? 28 : -28, 0); mz_hit(MZ_ARP, n);
        }
        else if (nA >= MZ_MORE && (s & 1u) && (d = mus_arp_dd(g, step - 1u)) != MUS_NONE)
            MZ_NOTE(mus_deg(g, d) + 12, 160, g->arp_wave, (g->arp_wave == W_SQUARE ? 400u : 750u), 4, 120, 0, (s & 2u) ? 28 : -28, 0);
    }
    if (!quiet) {
        if (g->kick[s] == 'x') { sy_now(47, 230, W_SINE, 9000, 1, 0, 0, 0, 65010); mz_hit(MZ_KICK, 0); }
        if (g->snare[s] == 'x') { sy_now(100, 150, W_NOISE, 2300, 1, 40, 0, 0, 0); sy_now(57, 90, W_TRI, 2000, 1, 0, 0, 0, 65200); mz_hit(MZ_SNARE, 0); }
        if (g->hat[s] == 'x') { sy_now(0, 45, W_HAT, (s & 3u) ? 700 : 1100, 1, 0, 0, 20, 0); mz_hit(MZ_HAT, 0); }
        if (phrase == 15u && s >= 12u && mus_track != 0u) { sy_now(100, 90, W_NOISE, 1500 + (s - 12u) * 400u, 1, 30, 0, 0, 0); mz_hit(MZ_SNARE, 0); }   /* a fill */
    }
    /* MZN_DRUMS: the hat on every sixteenth it does not already play, softly (also while the tune's own drums rest);
       from MZ_MORE up two quiet strokes close each bar. MZN_HUSH silences it too */
    if (nD && !nH) {
        if (quiet || g->hat[s] != 'x') { MZ_NOTE(0, 35, W_HAT, 400u + 450u * nD / 255u, 1, 0, 0, -20, 0); mz_hit(MZ_HAT, 0); }
        if (nD >= MZ_MORE && s >= 14u) { MZ_NOTE(100, 70, W_NOISE, 700u + (s - 14u) * 400u, 1, 30, 0, 0, 0); mz_hit(MZ_SNARE, 0); }
    }
    d = mus_lead_dd(g, mus_track, step);
    if (d != MUS_NONE && !insong) {
        sy_now(mus_deg(g, d) + 12, 520, g->lead_wave, g->lead_wave == W_SINE ? 2300 : 1000, 6, 140u + nO * 90u / 255u, 0, 0, 0);
        mz_hit(MZ_LEAD, mus_deg(g, d) + 12);
        /* MZN_LEAD: a second voice two steps of the scale over the lead (a third or a fourth); from MZ_MORE up its octave too */
        if (nL) {
            MZ_NOTE(mus_deg(g, d + 2) + 12, 480, g->lead_wave, (g->lead_wave == W_SINE ? 2300u : 1000u) * (160u + nL) / 510u, 10, 150, 0, 36, 0);
            if (nL >= MZ_MORE) MZ_NOTE(mus_deg(g, d + 5) + 12, 400, W_SINE, 400u + 600u * nL / 255u, 10, 170, 0, -36, 0);
        }
    }
    /* MZN_SPARK: glints high in the tune's scale on the sixteenths between its eighths, more of them the higher the level */
    if (nS && (s & 1u)) {
        uint32_t h = ihash(step * 37u + 11u);
        if ((h & 255u) < 70u + nS * 3u / 4u) MZ_NOTE(mus_deg(g, 10 + (int32_t)(h >> 8) % 5) + 12, 170, W_SINE, 700u + 900u * nS / 255u, 2, 180, 0, (h & 0x4000u) ? 44 : -44, 0);
    }
    if (solo && mus_demo && mus_track != 0u) {   /* the demo: the player's note, played as a perfect player would */
        int32_t p, part;
        if (mus_note_at(mus_track, mus_cs(ss), &p, &part) != MUS_NONE) mus_mel_voice(p, 1, 256, 0);   /* (solo: inside the song) */
    }
    if (insong && !solo && !mus_duo && mus_track != 0u && mus_cs(ss) < mus_chart_n) {   /* a note of the melody this mode leaves out: the tune plays it, softly */
        int32_t p, part;
        if (mus_note_at(mus_track, mus_cs(ss), &p, &part) != MUS_NONE) mus_mel_voice(p, 1, 80, 0);
    }
    if (mus_track == 0u && !mus_duo && !(mus_demo && mus_cs(ss) >= mus_chart_n)) {   /* the player's own notes: two bars, round and round (not in the demo's bar between) */
        uint32_t s32 = step % 32u;
        int32_t first = solo && !mus_demo ? mus_take_first(s32) : -1;   /* (the one the player plays is left out) */
        for (k = 0; k < take_n; k++)
            if (tk_step(take_ev[k]) == s32 && (int32_t)k != first) {
                int32_t kd = (int32_t)tk_key(take_ev[k]) * 15 / 26 + 2, o12 = 12 + 12 * tk_oct(take_ev[k]);
                take_play_note(k, step * TICKS_STEP);
                mz_hit(MZ_LEAD, key_note((int32_t)tk_key(take_ev[k])) + o12);
                /* MZN_LEAD on the player's own song: the same second voice, two steps of its scale over each note */
                if (nL) MZ_NOTE(48 + SC_PEN[kd % 5] + 12 * (kd / 5) + o12, 420, W_SINE, 800u + 1400u * nL / 255u, 8, 150, 0, 36, 0);
            }
    }
}

/* the chart of a song for one mode: the first note in each `group` steps (4: one a beat, 2: a half beat, 1: all).
 * Returns how many notes */
static int32_t mus_chart_build(uint32_t track, uint32_t group)
{
    uint32_t n = mus_song_steps(track), ss, j;
    int32_t cnt = 0, p, part, d;
    mus_solo = 0;
    for (ss = 0; ss < n; ss++) {
        d = mus_note_at(track, ss, &p, &part);
        for (j = ss - ss % group; d != MUS_NONE && j < ss; j++) if (mus_note_at(track, j, &p, &part) != MUS_NONE) d = MUS_NONE;
        mus_chart[ss] = (uint8_t)(d == MUS_NONE ? 0 : d + 1);
        if (d != MUS_NONE) cnt++;
    }
    mus_chart_n = (uint16_t)n;
    return cnt;
}

/* ---- CRYSTAL ROAD's lesson (ac_mtutor.h): a little song of its own, FIRST LIGHT, two bars round and round at 92 BPM
 * in C major, the beat as plain as can be: a kick on every beat, a tick between, the bass on one and three. Before its
 * bar 0 (les_step0) a bar of count-in: the kick and a click on each beat. Its melody rises to a high note on the third
 * beat and lands low on the next bar's one: the notes in les_mask (steps of the 32) are the player's, left out of the
 * tune; les_auto: the demo plays them itself, on the beat. Ladder steps as in MELODY, in C (SONGS[0]'s key). */
#define LES_BPM 92
static const char *const LES_MEL[2] = {"5.7.9.a.d...a.9.", "2...5.7.9.....7."};
static const int8_t LES_CH[2][3] = {{0, 2, 4}, {-2, 0, 2}};
static volatile uint32_t les_step0, les_mask;
static volatile uint8_t les_auto;
static int32_t les_deg(uint32_t s)               /* the melody's ladder step at step s of the 32, or MUS_NONE */
{
    char c = LES_MEL[(s / 16u) & 1u][s % 16u];
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : MUS_NONE;
}
static int32_t les_pitch(int32_t d) { return mus_ladder(&SONGS[0], d) + 12; }
static void mus_lesson(uint32_t step)
{
    const song_t *g = &SONGS[0];
    int32_t ss = (int32_t)(step - les_step0), d, k;
    uint32_t s, b;
    if (ss < 0) {                                /* the count-in: one, two, three, four */
        if (ss >= -16 && !((ss + 16) & 3)) {
            sy_now(47, 230, W_SINE, 9000, 1, 0, 0, 0, 65010);
            sy_now(ss == -16 ? 84 : 79, 60, W_SQUARE, 1300, 1, 0, 0, 0, 0);
        }
        return;
    }
    s = (uint32_t)ss % 32u; b = s % 16u;
    if (b == 0u)
        for (k = 0; k < 3; k++) sy_now(mus_deg(g, LES_CH[s / 16u][k] + 5), 3200, W_SINE, 1200, 600, 40, -4, k * 30 - 30, 0);
    if (!(b & 3u)) sy_now(47, 230, W_SINE, 9000, 1, 0, 0, 0, 65010);   /* every beat */
    if ((b & 3u) == 2u) sy_now(0, 45, W_HAT, 800, 1, 0, 0, 20, 0);
    if (b == 0u || b == 8u) sy_now(mus_deg(g, LES_CH[s / 16u][0]) - 12, 420, W_SINE, 5200, 6, 0, 0, 0, 0);
    d = les_deg(s);
    if (d != MUS_NONE) {
        if (!(les_mask >> s & 1u)) mus_mel_voice(les_pitch(d), 1, les_mask ? 90u : 170u, 0);
        else if (les_auto) mus_mel_voice(les_pitch(d), 1, 256, 0);   /* (the demo: played for the player, perfectly) */
    }
}

static void mus_roll(uint32_t step);             /* ac_rollmus.h: the roll's piece */
static void mus_tick(uint32_t tick)
{
    take_play_off(tick);
    if (mus_mode == MUS_SONG) { mus_song_tick(tick); return; }   /* (a song's notes fall on any tick) */
    if (tick % TICKS_STEP) return;
    if (mus_mode == MUS_INTRO) mus_intro(tick / TICKS_STEP);
    else if (mus_mode == MUS_ROLL) mus_roll(tick / TICKS_STEP);
    else if (mus_mode == MUS_JUKE) mus_juke(tick / TICKS_STEP);
    else if (mus_mode == MUS_LESSON) mus_lesson(tick / TICKS_STEP);
}

static uint8_t tr_follow;                        /* another FM-1 (or the Link page) leads the tempo: leave it alone */
static void mus_set(uint32_t mode, uint32_t track)
{
    if (mode != MUS_SONG && av_on) av_halt();     /* (another tune: the ADVANCED song's held voices let go) */
    if (mode == MUS_JUKE || mode == MUS_SONG) sy_load_reset();   /* (a song starts: the crystal's recent most emptied) */
    mus_track = (uint8_t)track;
    mus_mode = (uint8_t)mode;
    mz_clear();                                  /* (the tap starts empty; no nudge outlives its tune) */
    if (!tr_follow) {
        if (mode == MUS_INTRO || mode == MUS_ROLL) tr_bpm_q8 = 120u << 8;
        else if (mode == MUS_JUKE) tr_bpm_q8 = (uint32_t)(track == 0u ? take_bpm : SONGS[track % JUKE_N].bpm) << 8;
        else if (mode == MUS_LESSON) tr_bpm_q8 = (uint32_t)LES_BPM << 8;
    }
}

/* ---- little sounds, from the main loop */
static void snd_jingle(void)
{
    static const uint8_t RUN[7] = {60, 64, 67, 71, 74, 79, 83}, END[4] = {72, 76, 79, 84};
    uint32_t i;
    for (i = 0; i < 7u; i++) sfx(RUN[i], 250u + i * 170u, 1400, W_TRI, 2950, 10, 130);
    sfx(48, 200, 4200, W_SINE, 1960, 1200, 0); sfx(55, 200, 4200, W_SINE, 1960, 1200, 0); sfx(64, 200, 4200, W_SINE, 1960, 1200, 0);
    sfx(36, 200, 2500, W_SINE, 4590, 50, 0);
    sfx(91, 2760, 300, W_SINE, 2290, 5, 130); sfx(96, 2880, 500, W_SINE, 2290, 5, 130);
    for (i = 0; i < 4u; i++) sfx(END[i], 3400u + i * 30u, 2000, W_SINE, 1960, 10, 130);
}
static void snd_chime(int big)
{
    static const uint8_t B[5] = {72, 76, 79, 84, 88};
    uint32_t i;
    if (big) for (i = 0; i < 5u; i++) sfx(B[i], i * 70u, 900, W_SINE, 3270, 8, 130);
    else { sfx(76, 0, 500, W_SINE, 2950, 8, 130); sfx(79, 90, 600, W_SINE, 2950, 8, 130); }
}
static void snd_whoosh(void)
{
    static const uint8_t N[9] = {60, 64, 67, 72, 76, 79, 84, 88, 91};
    uint32_t i;
    for (i = 0; i < 9u; i++) sfx(N[i], i * 45u, 500, W_TRI, 2620, 5, 130);
}
static void snd_key(int32_t key) { sfx(key_play(key), 0, 500, W_TRI, 4900, 12, 130); }
/* the keys' octave: OCT- and OCT+ where they are free (the course, the cave, the machines; arcave.c), from one down to
   two up (the keys start low, near C3, and a small speaker loses what is lower). It moves what a key plays there:
   Rock's key voice and a machine's note sounded from a key, not the machine's own sounds. kb_live: the scene is one of
   those (arcave.c, every frame); elsewhere (the music room, UNDERSONG, the jukebox) the keys play as ever */
#define KB_LO (-1)
#define KB_HI 2
static int8_t kb_oct;
static uint8_t kb_live;
static int32_t kb_sh(void) { return kb_live ? kb_oct * 12 : 0; }
static void snd_keys(uint32_t down, int32_t up12)   /* every key just pressed, its note (up12: an octave up) */
{
    int32_t k;
    for (k = 0; k < AC_NKEY; k++)
        if (down >> k & 1u) {
            pf_key_voice(k, key_play(k) + (up12 ? 12 : 0) + kb_sh());   /* (in the voice its colour wears: ac_prof.h) */
#ifdef AC_TEST_SCENE
            printf("%6u ms  key %d plays %d (tune %u)\n", fm1_ms, k, key_play(k) + (up12 ? 12 : 0) + kb_sh(), (uint32_t)mus_track);   /* (tests) */
#endif
        }
}
/* the blip of a menu or a button. ui_quiet: the music room with its UI SOUNDS off (arcave.c sets it every frame) */
static uint8_t ui_quiet;
static void snd_ui(int32_t n)
{
#ifdef DINGHY_HOST
    if (ui_quiet) printf("%6u ms  ui sound %d kept quiet\n", fm1_ms, (int)n);
#endif
    if (!ui_quiet) sfx(n, 0, 120, W_TRI, 2600, 3, 40);
}
