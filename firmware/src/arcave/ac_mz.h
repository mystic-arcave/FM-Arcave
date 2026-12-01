/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: the tune and the machines (docs/MACHINE-MUSIC.md). Two small things between the jukebox's tune (mus_juke,
 * ac_music.h, in the audio interrupt) and whatever is on the screen (the main loop):
 *
 *   the tap      what the tune is audibly doing, to be watched: for each of its parts the clock's tick when it last
 *                sounded and, for a part with a pitch, its note; where the tune is in its bar, its phrase and its chords;
 *                whether its drums are resting. The tune writes it, a machine's draw code reads it:
 *                    pulse = mz_env(MZ_KICK, 48);      256 as the kick hits, 0 half a beat later
 *   the nudges   what a player may do to the tune, gently: each a level a machine raises (mz_nudge) and the tune reads
 *                at its next sixteenth. A level falls back to nothing by itself (MZ_FALL a sixteenth: from full in two
 *                bars), so nothing can stay stuck; all of them are cleared when a machine is left, when its game is held
 *                (REC's question, HOME, the settings) and whenever the music changes (mus_set).
 *
 * Every field is one word, written whole: nothing is ever read half-written. With every nudge at nothing the tune is,
 * byte for byte, what it was before there were any (tests: the whole suite's sounds; tests/mz_test.sh).
 * Only the jukebox's tune (MUS_JUKE) feeds the tap and hears the nudges: with another player on (an ADVANCED YOUR SONG,
 * MY SONG 1 or 2, MUSIC ROOM LIVE) mz_live() is 0, every envelope is 0 and a nudge does nothing; mz_beat() still follows
 * the clock. CRYSTAL ROAD and UNDERSONG play the same tune but never nudge it, and a song being played on the Road
 * (the melody is the player's) hears none. */

/* ---------------------------------------------------------------- the tap */
enum { MZ_KICK, MZ_SNARE, MZ_HAT, MZ_BASS, MZ_ARP, MZ_LEAD, MZ_PAD, MZ_N };   /* MZ_LEAD: the tune's lead line, and the notes
                                                    of the player's own song (YOUR SONG); MZ_PAD: the chord, as it changes */
#define MZ_OLD 0x400000                          /* mz_age() of a part not heard for so long, or never: ticks */
static volatile uint32_t mz_w[MZ_N];             /* each part: the tick it last sounded << 8 | its note (the drums: 0) */
static volatile uint32_t mz_posw;                /* where the tune is: MZ_STEP .. MZ_ROOT below */
static volatile uint32_t mz_stept;               /* the tick of the tune's last sixteenth (its pulse: mz_live) */
/* mz_pos()'s word */
#define MZ_STEP(p) ((p) & 15u)                   /* the sixteenth of the bar, 0..15 */
#define MZ_BAR(p) ((p) >> 4 & 15u)               /* the bar of the tune's phrase of sixteen, 0..15 */
#define MZ_CHORD(p) ((p) >> 4 & 3u)              /* which of the tune's four chords, a bar each */
#define MZ_REST(p) ((p) >> 8 & 1u)               /* the drums are resting (the tune's own rest, or MZN_HUSH) */
#define MZ_TRACK(p) ((p) >> 9 & 7u)              /* the jukebox's tune, 0 YOUR SONG .. 5 */
#define MZ_LIVE(p) ((p) >> 15 & 1u)              /* the tune is playing (0: the whole word is 0) */
#define MZ_ROOT(p) ((p) >> 16 & 127u)            /* the chord's root, a MIDI note around C3 (the bass plays it an octave lower) */

#ifdef AC_TEST_MZ                                /* (tests/mz_test.sh, MZ=1 TAP=1: each hit said as it is stamped) */
static const char *const MZ_NAME[MZ_N] = {"kick", "snare", "hat", "bass", "arp", "lead", "pad"};
static uint8_t mz_test_tap;
#endif
/* (the interrupt) part p sounds now, at note (the drums: 0). Only what is heard: not with the music turned right down */
__attribute__((noinline)) static void mz_hit(uint32_t p, int32_t note)
{
    if (!sy_music) return;
    mz_w[p] = tr_tick << 8 | ((uint32_t)note & 127u);
#ifdef AC_TEST_MZ
    if (mz_test_tap) printf("%6u ms  tap %s tick %u note %d\n", fm1_ms, MZ_NAME[p], (unsigned)tr_tick, (int)(note & 127));
#endif
}
/* (the main loop, and the tune's start) nothing has been heard yet: every part long ago */
static void mz_tap_clear(void)
{
    uint32_t k, old = (tr_tick - (uint32_t)MZ_OLD) << 8;
    for (k = 0; k < MZ_N; k++) mz_w[k] = old;
    mz_posw = 0; mz_stept = tr_tick - (uint32_t)MZ_OLD;
}
/* (the interrupt, each sixteenth of the jukebox's tune) where the tune is; a stamp grown very old is kept old (its
 * tick is 24 bits: left alone it would look new again half a day on) */
static void mz_at(uint32_t posw)
{
    uint32_t k;
    mz_posw = posw; mz_stept = tr_tick;
    for (k = 0; k < MZ_N; k++)
        if (((tr_tick - (mz_w[k] >> 8)) & 0xFFFFFFu) > 2u * (uint32_t)MZ_OLD) mz_w[k] = (tr_tick - (uint32_t)MZ_OLD) << 8 | (mz_w[k] & 127u);
}
/* is the jukebox's tune playing (a sixteenth of it in the last two)? */
static int mz_live(void) { return mus_mode == MUS_JUKE && (uint32_t)(tr_tick - mz_stept) <= 2u * TICKS_STEP; }
/* where the tune is (MZ_STEP(p) ...); 0 while it is not playing */
static uint32_t mz_pos(void) { return mz_live() ? mz_posw | 0x8000u : 0u; }
/* a part's stamp: another number each time the part sounds (keep the last one seen to tell a new hit: mz_new) */
static uint32_t mz_stamp(int p) { return mz_w[(uint32_t)p % MZ_N]; }
static int mz_new(int p, uint32_t *seen) { uint32_t w = mz_stamp(p); if (w == *seen) return 0; *seen = w; return mz_live(); }
/* ticks (96 a beat) since the part last sounded; MZ_OLD: long ago, never, or no tune */
static int32_t mz_age(int p)
{
    uint32_t a = (tr_tick - (mz_w[(uint32_t)p % MZ_N] >> 8)) & 0xFFFFFFu;
    return !mz_live() || a > (uint32_t)MZ_OLD ? MZ_OLD : (int32_t)a;
}
/* the part as an envelope: 256 the moment it sounds, falling in a straight line to 0 over `ticks` (48: half a beat).
 * Read from the clock itself, between ticks too: it goes on falling while a machine's own clock is held */
static int32_t mz_env(int p, int32_t ticks)
{
    uint32_t w = mz_w[(uint32_t)p % MZ_N], a;    /* (the stamp first: a hit between the two reads is then only a little late) */
    a = tr_now_q8() - (w & 0xFFFFFF00u);
    if (ticks <= 0 || !mz_live() || a >= (uint32_t)ticks << 8) return 0;
    return 256 - (int32_t)(a / (uint32_t)ticks);
}
/* the part's note as it last sounded (a MIDI note; the drums: 0), and how high that is in the part's own range,
 * 0 (its lowest) .. 256 (its highest): the bass over two octaves from A1, the others over three from A3 */
static int32_t mz_note(int p) { return (int32_t)(mz_w[(uint32_t)p % MZ_N] & 127u); }
static int32_t mz_height(int p)
{
    static const uint8_t LO[MZ_N] = {0, 0, 0, 33, 57, 57, 45}, SPAN[MZ_N] = {1, 1, 1, 24, 36, 36, 24};
    uint32_t q = (uint32_t)p % MZ_N;
    return q < MZ_BASS ? 0 : iclamp((mz_note((int)q) - LO[q]) * 256 / SPAN[q], 0, 256);
}
/* the clock's own beat as an envelope (256 on each beat, 0 `ticks` later): there whatever plays, and for the tunes
 * that have no kick (SPORE DRIFT) */
static int32_t mz_beat(int32_t ticks)
{
    uint32_t a = tr_now_q8() % (TICKS_BEAT << 8);
    return ticks <= 0 || a >= (uint32_t)ticks << 8 ? 0 : 256 - (int32_t)(a / (uint32_t)ticks);
}

/* ---------------------------------------------------------------- the nudges */
/* four lean on a part, three colour the whole tune (ac_music.h mus_juke has what each plays; docs/MACHINE-MUSIC.md
 * what each sounds like). All of it in the tune's own key and on its own sixteenths */
enum { MZN_BASS, MZN_ARP, MZN_DRUMS, MZN_LEAD, MZN_OPEN, MZN_HUSH, MZN_SPARK, MZN_N };
#define MZ_FALL 8u                               /* a level falls so much each sixteenth: 255 is gone in two bars, 128 in one */
#define MZ_MORE 128u                             /* from this level up a nudge adds its second thing */
static volatile uint8_t mz_ask[MZN_N];           /* (the main loop writes) asked for since the tune's last sixteenth */
static volatile uint8_t mz_lv[MZN_N];            /* (the interrupt writes) each level now, 0..255 */
#ifdef DINGHY_HOST
static uint32_t mz_added;                        /* (tests) notes the nudges have added to the tune */
#define MZ_NOTE(...) (mz_added++, sy_now(__VA_ARGS__))
#else
#define MZ_NOTE(...) sy_now(__VA_ARGS__)
#endif
/* lean on nudge k by amount (1..255; 64 lasts half a bar, 128 a bar, 255 two): it adds to what is there, up to 255.
 * Nothing unless the jukebox's tune is what plays */
static void mz_nudge(int k, int32_t amount)
{
    uint32_t a;
    if (k < 0 || k >= MZN_N || amount <= 0 || mus_mode != MUS_JUKE) return;
    a = (uint32_t)mz_ask[k] + (uint32_t)amount;
    mz_ask[k] = (uint8_t)(a > 255u ? 255u : a);
}
/* a nudge's level now, 0..255 (what was just asked for counts at once: for the picture) */
static int32_t mz_level(int k)
{
    uint32_t a;
    if (k < 0 || k >= MZN_N) return 0;
    a = (uint32_t)mz_lv[k] + (uint32_t)mz_ask[k];
    return (int32_t)(a > 255u ? 255u : a);
}
static void mz_nudge_clear(void) { uint32_t k; for (k = 0; k < MZN_N; k++) { mz_ask[k] = 0; mz_lv[k] = 0; } }
/* (the interrupt, each sixteenth of the jukebox's tune) what was asked for comes in; what was not, falls */
static void mz_levels(void)
{
    uint32_t k;
    for (k = 0; k < MZN_N; k++) {
        uint32_t a = mz_ask[k], l = mz_lv[k];
        if (a) { mz_ask[k] = 0; l = l + a > 255u ? 255u : l + a; }
        else if (l) l = l > MZ_FALL ? l - MZ_FALL : 0u;
        else continue;
        mz_lv[k] = (uint8_t)l;
    }
}
/* the music changes, or stops (mus_set): the tap empty, the nudges gone */
static void mz_clear(void) { mz_nudge_clear(); mz_tap_clear(); }
