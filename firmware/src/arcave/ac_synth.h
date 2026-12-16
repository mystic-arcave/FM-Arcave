/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's sound: a small bank of voices (sine, triangle, square, saw, noise) with an echo, the cave's hum, the
 * rock's rumble, and the clock every tune runs on. It all runs in the audio interrupt; the game asks for sounds
 * through a queue (one writer: the main loop), so nothing is shared half-written.
 *
 * A note either rings out by itself (sfx, sfx_ex, sfx_fx: it rises, then dies away over its length) or is HELD
 * (sfx_hold): it rises, falls to its sustain level and stays there until sfx_release lets it go, then fades over its
 * release. A held voice is the last to be taken for a new note. Whoever holds a note must let it go:
 * sfx_release_all() lets every held note go at once (leaving a scene).
 *
 * The clock counts ticks, 96 to a quarter note, from power-on and never stops: bars are 384 ticks. Tunes read their
 * place from it, so two FM-1s whose clocks agree (ac_sync.h) play in step whatever tune or scene each is in. */

#define SY_NV 30                                 /* (2026-12-15, Ben: "Let's see if we can push the note count up") */
#define SY_NV_OLD 22u                            /* but the game's own sound, and the room on ARCAVE, use these many as ever: the
                                                    rest are only for the room on MUTABLE (sy_start) */
enum { W_SINE, W_TRI, W_SQUARE, W_SAW, W_NOISE, W_HAT,
       /* (2026-11-28) waves with a TONE (sfx_tone: 0..255, from where it starts to where it settles):
          W_FM    a sine whose phase a second sine sways: TONE how far (bright bells, keys), the ratio its pitch to the note's
          W_PD    phase distortion: a sine whose cycle is bent, 0 a sine, 255 nearly a saw (plucks, reeds)
          W_SYNC  a saw restarted each cycle of the note: TONE how much faster it runs (1 to 5 times), the sync's tearing edge
          W_RING  a sine times a second sine at the ratio: TONE how much of the product (clangs, bells out of tune)
          W_FOLD  a sine driven up to 9 times over and folded back at the top (rich, hollow, buzzy)
          W_SUB   a saw with a square an octave under it: TONE how loud the square
          W_NES   noise from a short loop of bits, clocked by the note (the old consoles' metallic noise)
          W_METAL six squares at clashing ratios (a cymbal's or a cowbell's ring; best through a band-pass)
          W_CRACK crackle: clicks at random, TONE how many
          (2026-11-29, step 5)
          W_STRING a plucked string (Karplus-Strong: a burst of noise round a delay as long as the note's cycle, a little
                  softer each time round): TONE how bright, the pluck and as it rings. One of SY_KS delays (six at once)
          W_PIPE  a reed pipe: breath (noise) into a delay fed back upside down, so only odd harmonics ring (a clarinet's
                  kind): TONE how much breath. One of the SY_KS delays too
          W_VOICE a buzz through two resonances where a voice's are: TONE the vowel, A E I O U (0, 64, 128, 192, 255)
          W_SWARM five saws a little apart: TONE how far (the stacked saws of a trance lead) */
       W_FM, W_PD, W_SYNC, W_RING, W_FOLD, W_SUB, W_NES, W_METAL, W_CRACK, W_STRING, W_PIPE, W_VOICE, W_SWARM };
#define SY_KS 6                                  /* the string's and the pipe's delays: six sound at once (a seventh: the
                                                    oldest of them stops) */
#define SY_KSN 512u                              /* each 512 samples: a cycle down to 86 Hz (lower: an octave up) */
static int16_t sy_ks[SY_KS][SY_KSN];
static uint8_t sy_ks_next;
static uint32_t sy_ks_seed = 0x2545F491u;        /* (the plucks' own noise) */
typedef struct {
    uint32_t ph, inc;
    int32_t amp, vol, att;                       /* Q23: the level now, its peak, the attack's step a block */
    uint32_t dec;                                /* the decay: amp * dec >> 16 a block */
    uint32_t sweep;                              /* pitch: inc * sweep >> 16 a block (65536 = steady) */
    int32_t gl, gr, send;                        /* Q8 */
    int32_t rs, dr;                              /* Q8: how much goes to the reverb; the drive into a clip (0: none) */
    /* the music room's (ac_room.h): a resonant filter whose cutoff starts fenv above fcut and falls to it, and a glide */
    int32_t fcut, fenv, fq, lp, bp;              /* Q8 semitones (a note number), Q8 semitones, the damping Q15, its state */
    uint32_t fdec, inc_to;                       /* the cutoff's fall a block (as dec); the pitch a glide ends on */
    uint16_t swn;                                /* blocks of sweep left before the pitch settles on inc_to (0: no end) */
    uint8_t on, wave, stage, fmode;              /* fmode 0: no filter; 1: low-pass; 2: band-pass. stage 0: rising; 1: dying
                                                    away; held notes: 3 held at sus, 4 let go (falling by rel) */
    uint16_t hid;                                /* a held note's handle (0: a note that rings out by itself) */
    int32_t sus;                                 /* Q23: the level a held note stays at */
    uint32_t rel;                                /* a held note's fall once let go: amp * rel >> 16 a block */
    /* movement (sfx_move): one slow wave of its own, once a block, that sways the pitch, the level, the filter's cutoff
       and a square's width. It waits mdel blocks, then comes in over about 0.3 s (mg 0 -> 65536) */
    uint32_t mph, minc;
    int32_t mg;
    uint16_t mdel;
    uint8_t vib, trem, filt, pwm;                /* (all 0: no movement, and nothing done) */
    /* the waves with a TONE (W_FM and on): it goes from where it starts to tmt, amp-like (tm = tmt + (tm - tmt) * tdec);
       a second phase (the FM's, the ring's, the sync's, the sub's; the crackle's smear), a count of samples (METAL), the
       bits of W_NES */
    int32_t tm, tmt;                             /* Q8 of 0..255 */
    uint32_t tdec, oph, ns;
    uint16_t nz;
    uint8_t ratio;                               /* the second sine's pitch to the note's, 16ths (16: the same) */
    uint8_t bus;                                 /* how much goes through the song's EFFECT (sy_efx), not straight to the mix: 0 none,
                                                    8 all (as sfx_bus always sent), 1-7 that many eighths (F8 stage 7: a track's send) */
    uint8_t ks;                                  /* W_STRING, W_PIPE: its delay, sy_ks[ks - 1] (0: none) */
    uint8_t who;                                 /* whose note (sy_who as it was asked for): the music room's instrument + 1, 0 anyone */
    uint8_t mvs;                                 /* (the MUTABLE engine, below) the slot making its wave, + 1 (0: its own wave) */
    uint8_t mvw;                                 /* (the MUTABLE engine) its slot's first block not made yet, it waits: 1 its
                                                    beginning on a list, 2 in the job handed over (sounding next block) */
    uint16_t kw;                                 /* where it writes in it */
    uint8_t nt;                                  /* the note asked for (sy_again) */
    int32_t kz;                                  /* the pipe's loop filter */
    int32_t fs[4];                               /* W_VOICE: its two resonances' state */
    uint32_t sph[4];                             /* W_SWARM: the four other saws' phases */
} sy_voice_t;
/* a TONE (sfx_tone): where it starts and settles, 0..255; the time it takes, ms; the ratio, 16ths (0: 16) */
typedef struct { uint8_t t0, t1, ratio; uint16_t tms; } sy_tm_t;
/* how a note moves (sfx_move): the wave's rate in 0.1 Hz; the wait before it starts, 10 ms units; vibrato, cents either
   way; tremolo 0..255 (255: down to nothing at its trough); the filter's cutoff, semitones either way; a square's width,
   0..255 (255: from about 5% to 95%); ph (MI_API 4, a loaded instrument's a->move with a wait below 0): 0, the wave
   starts where its voice's place has it, as ever; else 128 + where it starts, 128 a turn */
typedef struct __attribute__((aligned(4))) { uint8_t rate, del, vib, trem, filt, pwm, ph, rsv; } sy_mv_t;   /* (two words: copied and
                                                    cleared as such, 240 B less of the image than field by field) */
static void sy_mv_set(sy_mv_t *d, const sy_mv_t *s) { *d = *s; }
static void sy_mv_clear(sy_mv_t *d) { static const sy_mv_t z; *d = z; }
static sy_voice_t sy_v[SY_NV];

/* ---- the MUTABLE engine (2026-12-13, Ben: "implements the sound engine of mutable instruments ... next to it ... so I
   can hear them one after another"; docs/MUTABLE.md). firmware/mutable/: Mutable Instruments' Plaits, Rings and
   Elements, as Kid Bunka's Mutable Dreams runs them on the FM-1. The music room's SOUND ENGINE (its settings, ac_hall.h)
   sets sy_eng while the room is open: then a note one of the room's instruments asks for (who != 0) takes one of the
   engine's slots, and that slot's engine makes the voice's wave, block by block (mv_block). Everything after the wave
   stays FM-ARCAVE's: the envelope, held notes, the filter, pan, echo, reverb, the EFFECTs, movement. sy_eng 0: no note
   takes a slot, and those still sounding ring out (never taken, the engine is never called). The memory is POTION CHOIR's lesson's (pl_shot, ac_potlesson.h), never drawn while the room is
   open; the room takes it (sy_mv_on), and the lesson takes it back (sy_mv_off) before it draws there */
#include "../../mutable/mv.h"
_Static_assert(W_SWARM == 18 && W_FM == 6 && W_STRING == 15 && W_PIPE == 16, "mv.cpp keeps a copy of the waves' numbers");
#define SY_MV_BYTES 18804u                       /* (pl_shot's 119 x 79 colours, to a word) */
static uint32_t sy_mv_mem[SY_MV_BYTES / 4u] AC_POOL;
static volatile uint8_t sy_eng;                  /* 1: MUTABLE */
static volatile uint8_t sy_eng_voice;            /* (tests only, AC_TEST_MVWAVES) 0, else the MVM_ engine every pitched note takes */
static volatile uint8_t sy_mv_mine[4];           /* (2026-12-14, Ben: "selections available for each individual instrument")
                                                    the room's MUTABLE VOICE on CHOOSE: the engine each place's notes take
                                                    (0: the instrument's own, as AUTO) */
static volatile uint8_t sy_mv_n;                 /* slots laid out (0: none, the memory is POTION CHOIR's) */
static uint8_t sy_mv_own[MV_SLOTS_MAX];          /* (the interrupt's) the voice each slot is making, + 1 */
#ifndef SY_MV_HALF
#define SY_MV_HALF 1                             /* (2026-12-15, Ben heard no difference) the engines at half the rate (mv.h
                                                    mv_half); 0: at the whole (DINGHY_DEFS=-DSY_MV_HALF=0, tests MVHALF=0) */
#endif
#ifndef SY_MV_CAP
#if !FM1_CPU1
#define SY_MV_CAP 24u                            /* (the browser, the host: as an FM-1 with both its cores) */
#else
#define SY_MV_CAP 16u                            /* at most this many sound at once (8 until 2026-12-14: with RINGS and
                                                    ELEMENTS gone a slot is half the size, and the soft voices cost little;
                                                    on the FM-1 the time guard below is what limits them; 12 until
                                                    2026-12-15, the engines at half the rate since) */
#endif
#endif
#ifndef SY_MV_CAP2
#define SY_MV_CAP2 24u                           /* with the second core making them (MV_SLOTS_MAX) */
#endif
#ifndef SY_MV_BUSY
#define SY_MV_BUSY 850u                          /* (the FM-1) the sound's recent share past this (tenths of a percent): no
                                                    more slots sounding than now; a new note takes the quietest's */
#endif
#ifdef DINGHY_HOST
static uint32_t host_mv_notes[MVM_N], host_mv_steals, host_mv_stole[5][5], host_mv_who[5], host_mv_faded[5];
static uint8_t host_loadsim;                     /* (tests, LOADSIM=1) the time guards as on an FM-1: S taken as 25 % and 2.3 % a voice sounding (Ben's LOG: 26 to 30 notes, 90 to 93 %) */   /* (tests) notes each engine began; slots taken from a sounding one */
#endif
static uint32_t sy_load_recent(void);
/* ---- (2026-12-14) the MUTABLE notes on the FM-1's second core (docs/SECOND-CORE.md; Ben: "I've been testing all
   these builds on a real FM-1, and when everything is playing the S value can jump around a lot ... I'm expecting using
   the second core should help here"). Each block the interrupt writes down, for every slot sounding, what its next
   block needs (its pitch and TONE now; for a note beginning, all mv_begin takes) and at the block's end hands the list
   to the second core as one job (sy_c1_job), which makes the next block of each slot while the first core goes on: the
   rest of this block, then the next one's voices in their own waves. At the next block's MUTABLE voices the first core
   takes the job back (it is done long before, as a rule) and each slot's block from sy_c1->r. So the engine's notes
   follow their pitch and TONE one block (0.73 ms) late, and a note begins one block late, its voice waiting that block
   (mvw) so none of its start is lost. Where there is no second core (the host, the browser, an FM-1 whose second core
   is off), the first core does the job itself at the block's end: the same notes, the same sound. The memory: the end
   of the engine's (sy_mv_mem), so it is the room's only while the slots are */
typedef struct {
    uint32_t inc;                                /* the phase step now */
    uint16_t model, dur;                         /* (a note beginning) its engine with MVM_HELD, MVM_SWELL, its lane; its ms */
    uint8_t slot, tone, vel, wave, ratio, start; /* tone: its TONE now (beginning: its first); start: mv_begin first */
    uint8_t pad[2];
} sy_c1_e_t;
typedef struct { uintptr_t r; uint32_t blk, n, took, check; sy_c1_e_t e[MV_SLOTS_MAX]; } sy_c1_job_t;   /* (r: sy_c1->r) */
typedef struct { int32_t r[MV_SLOTS_MAX][32]; sy_c1_job_t job[2]; sy_c1_e_t dfr[MV_SLOTS_MAX]; } sy_c1_t;
#define SY_C1_AT ((SY_MV_BYTES - (uint32_t)sizeof(sy_c1_t)) & ~7u)   /* (in sy_mv_mem, after the slots) */
static sy_c1_t *volatile sy_c1;                  /* (0: no slots) */
static uint8_t sy_c1_fill, sy_c1_out = 255u;     /* (the interrupt's) the list being written; the one handed over, not taken back */
static uint32_t sy_c1_mask, sy_c1_ready, sy_c1_blk;   /* the slots the job handed over makes; those made for this block; blocks */
/* (2026-12-14, round 2: Ben's FM-1 read C 5/151%: a job now and then far longer than the rest, the first core waiting
   for it) at most SY_C1_STARTS notes begin in one job; the rest wait a block or two here, their voices with them (mvw) */
#ifndef SY_C1_STARTS
#define SY_C1_STARTS 2u
#endif
/* (they wait in sy_c1->dfr) */
static uint8_t sy_c1_ndfr;
/* (2026-12-14, round 2) the DEV page's measures (ac_menu.h): each a share of the time, tenths of a percent, now (smoothed)
   and the most since they were last set to 0 (sy_dev_reset). The parts of the sound's time on the first core:
   0 the clock and notes starting, 1 the voices it makes, 2 waiting for the second core, 3 EFFECT, hum, echo, reverb,
   4 the limiter and out. Counts: voices sounding (most), notes a job began late (SY_C1_STARTS), tails faded for time
   (sy_budget), the voices the second core made last block */
#define SY_PF_N 5u
static volatile uint16_t sy_pf[SY_PF_N], sy_pf_pk[SY_PF_N];
static volatile uint16_t sy_dv_on, sy_dv_on_pk, sy_dv_mv, sy_dv_c2v;
static volatile uint32_t sy_dv_late, sy_dv_fade;
static uint32_t sy_pf_wait;                      /* (the interrupt) ticks this callback spent waiting for the second core */
static volatile uint32_t sy_c1_bad;              /* (the second core) a list it could not read right */
static uint32_t sy_c1_blocktook;
static volatile uint32_t sy_c1_rc[2], sy_c1_rcms;   /* (the second core's most of the last moments, as sy_rc: the top bar) */                 /* (the interrupt) the second core's ticks for this block, both its jobs */
static volatile uint32_t sy_c1_load, sy_c1_pk, sy_c1_jobs;   /* the second core's share of a block, as sy_load (the ABOUT
                                                    page's C); jobs it made */
/* (2026-12-14, round 3, Ben: "a deeper dev measurement system ... takes a snapshot ... when the cores are pushed too
   far") the LOG's busiest moment (ac_menu.h dev_log_tick): the interrupt keeps the callback with the most S since the
   main loop last emptied it, and what was sounding then: S, C (its busiest block), the wait, notes sounding, MUTABLE, on
   CORE 2, the second core's share of the voices (sy_c2_q), each place's notes */
typedef struct { uint16_t s, c, w; uint8_t on, mv, c2, q, qm, nv[4]; } sy_lg_t;
static volatile sy_lg_t sy_lg;
static uint32_t sy_lg_c, sy_lg_w;                /* (the interrupt) this callback's busiest C block, its wait */
static volatile uint32_t sy_dv_cut;              /* THE DRUM MILL's notes faded for a newer one (sy_who_lim) */
static uint8_t sy_c2_q = 21u;                    /* (2026-12-14, round 3) of every 32 voices in their own waves, how many the
                                                    second core makes (21: two in three, as round 2); on the FM-1 it moves
                                                    a step a block toward whichever core finished first */
static uint8_t sy_c1_why = 255u;                 /* (the FM-1) 0: the second core on; else why not (fm_arcave.c app_cpu1_boot;
                                                    255: never started, the host and the browser) */
#if FM1_CPU1
#define SY_C1_TICKS() fm1_ticks()
#else
#define SY_C1_TICKS() 0u
#endif
static uint32_t sy_c1_sum(const sy_c1_job_t *j, uint32_t n)   /* the list's check word */
{
    const uint32_t *w = (const uint32_t *)(const void *)j->e;
    uint32_t h = 0x811C9DC5u ^ j->blk, i;
    h = (h ^ n) * 16777619u; h = (h ^ (uint32_t)j->r) * 16777619u;
    for (i = 0; i < n * (uint32_t)(sizeof(sy_c1_e_t) / 4u); i++) h = (h ^ w[i]) * 16777619u;
    return h;
}
/* the job: the second core's (or the first's, where there is none). It reads the list again if it read it wrong (some
   FM-1s' second core now and then misreads the RAM: hal/fm1_cpu1.h); twice more wrong, it makes nothing and says so */
typedef struct { int32_t mix[64], fxm[64], snd[32], rvb[32]; uint32_t mask, check, took, nz; int32_t hz;
                 uint32_t madd, minc[SY_NV]; uint8_t mte[SY_NV]; } sy_c2_t;   /* (round 5: madd, the MUTABLE voices it
                                                    made whose slot's next block goes on the list after, sy_c2_take) */
static sy_c2_t sy_c2 AC_POOL;                   /* (the second core's voices, below: sy_c2_post; mix and fxm
                                                    are its scratch for the engines while it makes slots, before them) */
static void sy_c1_run(const sy_c1_job_t *j, uint32_t from, uint32_t to, uintptr_t r, uint32_t core)   /* entries from..to-1 */
{
    uint32_t i;
    mv_clock(j->blk);
    for (i = from; i < to; i++) {
        sy_c1_e_t e = j->e[i];
        if (e.slot >= MV_SLOTS_MAX) continue;
        if (e.start) mv_begin(e.slot, e.model, e.inc, e.vel, e.wave, e.ratio, e.dur, e.tone);
        mv_block_on(e.slot, e.inc, e.tone, ((int32_t (*)[32])(uintptr_t)r)[e.slot], core ? (float *)(void *)sy_c2.mix : 0);
    }
}
static void sy_c1_jobc(uintptr_t a, uint32_t core)
{
    sy_c1_job_t *j = (sy_c1_job_t *)(uintptr_t)a;
    uint32_t n = 0, t0 = SY_C1_TICKS(), tries;
    uintptr_t r = 0;
    for (tries = 0; tries < 3u; tries++) {
        n = j->n; r = j->r;
        if (n <= MV_SLOTS_MAX && sy_c1_sum(j, n) == j->check) break;
    }
    if (tries == 3u) { sy_c1_bad = 1; return; }
    sy_c1_run(j, 0, n, r, core);
    j->took = SY_C1_TICKS() - t0;
}
static void sy_c1_job(uintptr_t a) { sy_c1_jobc(a, 0); }   /* (the first core's: its scratch, mv_block_on) */
static void sy_c1_job2(uintptr_t a) { sy_c1_jobc(a, 1); }  /* (the second core's) */
/* (2026-12-14, round 3: Ben's LOG, the busiest moments THE DRUM MILL alone, 10 to 12 notes all MUTABLE, the first core
   WAITING 55-90% of its time for the second) the slots shared too: of every 32 entries on the list the first core
   makes sy_c1_q itself (the list's last ones), at the next block's start before it waits for the second core's, which
   it hands over as before. On the FM-1 it moves a step a block: the first waited, it makes one more; the second was
   done with time to spare for one more of the first's, one fewer. The host keeps 0 (C2=1: 11, so the tests share) */
#ifdef AC_TEST_C2
static uint8_t sy_c1_q = 11u;
#elif FM1_CPU1
static uint8_t sy_c1_q = 12u;
#else
static uint8_t sy_c1_q;
#endif
/* (2026-12-14, Ben's LOG: WAIT up to 30 % with THE GEODE at 15 notes) the share is of the work, not of the entries: a
   FORMANT note costs twice an ANALOG one (docs/SECOND-CORE.md, round 6, on this Mac: FORMANT 931 ns a block, SWARM 614,
   HARMONIC 574, ANALOG 439). Each slot's engine kept as its note begins (sy_mv_take); SY_MVW its weight, in 32nds of
   about a microsecond. At half the rate (SY_MV_HALF) the first four halved */
static uint8_t sy_mv_mod[MV_SLOTS_MAX];
static uint32_t sy_mvw(uint32_t slot)
{
    static const uint8_t W[16] = {16, 18, 14, 29, 19, 16, 16, 16, 10, 10, 12, 16, 16, 16, 16, 16};
    uint32_t m = sy_mv_mod[slot] & 15u, w = W[m];
    if (SY_MV_HALF && m >= 1u && m <= 4u) w = (w + 1u) / 2u;
    return w;
}
static uint8_t sy_c1_lo, sy_c1_hi, sy_c1_on2;    /* the first core's entries of the job handed over; the second has the rest */
static uint32_t sy_c1_tpost;                     /* (FM-1) when it was handed over */
/* (the interrupt) slot x->slot's next block onto the list (a note beginning there is never undone by its going on) */
static void sy_c1_add(const sy_c1_e_t *x)
{
    sy_c1_t *c = sy_c1;
    sy_c1_job_t *j;
    uint32_t i;
    if (!c || !sy_mv_n || x->slot >= MV_SLOTS_MAX) return;
    j = &c->job[sy_c1_fill];
    for (i = 0; i < j->n && j->e[i].slot != x->slot; i++) { }
    if (i < j->n && j->e[i].start && !x->start) return;
    if (x->start && i == j->n) {                 /* (a note beginning: no more than SY_C1_STARTS in one job) */
        uint32_t k, st = 0;
        for (k = 0; k < j->n; k++) st += j->e[k].start;
        if (st >= SY_C1_STARTS) {
            for (k = 0; k < sy_c1_ndfr && c->dfr[k].slot != x->slot; k++) { }
            if (k == sy_c1_ndfr) { if (k >= MV_SLOTS_MAX) return; sy_c1_ndfr = (uint8_t)(k + 1u); }
            c->dfr[k] = *x; sy_dv_late++;
            return;
        }
    }
    if (i == j->n) { if (i >= MV_SLOTS_MAX) return; j->n = i + 1u; }
    j->e[i] = *x;
}
/* (the interrupt, before its MUTABLE voices) the job handed over at the last block's end taken back: those slots' blocks
   are ready. A second core that failed is retired (one core from here; hal/fm1_cpu1.h) and the first does the job */
static void sy_c1_take(void)
{
    sy_c1_t *c = sy_c1;
    if (sy_c1_out != 255u) {
        sy_c1_job_t *j = c ? &c->job[sy_c1_out] : 0;   /* (no slots now: the second core still waited for) */
#if FM1_CPU1
        uint32_t h0 = SY_C1_TICKS(), t1p = 0, k1 = (uint32_t)(sy_c1_hi - sy_c1_lo);
        if (k1 && j) { sy_c1_run(j, sy_c1_lo, sy_c1_hi, (uintptr_t)c->r, 0); t1p = SY_C1_TICKS() - h0; }   /* (its own, the second's going on) */
        if (sy_c1_on2) {
            uint32_t w0 = SY_C1_TICKS(), w;
            int bad = fm1_cpu1_wait() < 0;
            w = SY_C1_TICKS() - w0;
            sy_pf_wait += w;
            if (!bad && sy_c1_bad) { bad = 1; fm1_cpu1_retire(FM1_CPU1_MISREAD); }
            if (bad) {
                sy_c1_bad = 0; sy_c1_why = fm1_cpu1_gave_up ? fm1_cpu1_gave_up : 1u;
                if (j) sy_c1_job((uintptr_t)j);
            } else if (j) {
                uint32_t h = h0 - sy_c1_tpost, cost = k1 ? t1p / k1 : 0u;
                sy_c1_blocktook += j->took; sy_c1_jobs++;
                if (w > 174u) {                  /* (waited over 1% of a block: the first makes more; 2026-12-14 a step more
                                                    for each 5 % it waited, not one a block whatever the wait) */
                    uint32_t st = 1u + w / 870u;
                    sy_c1_q = (uint8_t)(sy_c1_q + st > 32u ? 32u : sy_c1_q + st);
                }
                else if (k1 && sy_c1_q && j->took + cost < h + t1p - cost) sy_c1_q--;   /* (the second could have made one more) */
            }
        } else if (k1 && sy_c1_q && !sy_c1_why) sy_c1_q--;   /* (the second core had none) */
#else
        if (sy_c1_on2 && j) sy_c1_job((uintptr_t)j);  /* (AC_TEST_C1LATE: here, as late as it can be; the second's before the
                                                    first's, as they are made where the job is made at once) */
        if (j && sy_c1_hi > sy_c1_lo) sy_c1_run(j, sy_c1_lo, sy_c1_hi, (uintptr_t)c->r, 0);
#endif
        sy_c1_out = 255u;
    }
    sy_c1_ready = c ? sy_c1_mask : 0u;
}
/* (the interrupt, at a block's end) the list handed over: to the second core, or made now by the first */
static void sy_c1_post(void)
{
    sy_c1_t *c = sy_c1;
    sy_c1_job_t *j;
    uint32_t i, m = 0;
    sy_c1_mask = 0;
    if (!c || !sy_mv_n) { sy_c1_ndfr = 0; return; }
    j = &c->job[sy_c1_fill];
    if (j->n) {
        for (i = 0; i < j->n; i++) {
            uint32_t sl = j->e[i].slot, ow;
            m |= 1u << sl;
            if (!j->e[i].start) continue;
            ow = sy_mv_own[sl];  /* (its voice: sounding from the next block, when this job is taken back) */
            if (ow && sy_v[ow - 1u].mvs == sl + 1u && sy_v[ow - 1u].mvw) sy_v[ow - 1u].mvw = 2;
        }
        {
            uint32_t nt = j->n, k1 = 0;
            int two = 0;
#if FM1_CPU1
            two = fm1_cpu1_on && !sy_c1_why;
#endif
#ifdef AC_TEST_C2
            two = 1;
#endif
            if (two) {                           /* (the first core's: the list's last entries, as much of the work as
                                                    sy_c1_q in 32 of it, by each slot's engine, sy_mvw) */
                uint32_t tot = 0, acc = 0, want;
                for (i = 0; i < nt; i++) tot += sy_mvw(j->e[i].slot);
                want = tot * sy_c1_q;
                while (k1 < nt) {
                    uint32_t w = sy_mvw(j->e[nt - 1u - k1].slot) * 32u;
                    if (acc + w / 2u > want) break;
                    acc += w; k1++;
                }
            }
            j->n = nt - k1; sy_c1_lo = (uint8_t)j->n; sy_c1_hi = (uint8_t)nt; sy_c1_on2 = 0;
            j->blk = ++sy_c1_blk; j->r = (uintptr_t)c->r; j->check = sy_c1_sum(j, j->n);
            sy_c1_mask = m;
            if (j->n) {
#if FM1_CPU1
                if (two && fm1_cpu1_run((fm1_cpu1_fn)sy_c1_job2, (uint32_t)(uintptr_t)j)) sy_c1_on2 = 1;
                else sy_c1_job((uintptr_t)j);
#elif defined AC_TEST_C1LATE                     /* (tests: made only when taken back, as a second core's would be) */
                sy_c1_on2 = 1;
#else
                sy_c1_job((uintptr_t)j);
#endif
            }
            if (sy_c1_on2 || k1) { sy_c1_out = sy_c1_fill; sy_c1_tpost = SY_C1_TICKS(); }
        }
    }
    sy_c1_fill ^= 1u;
    c->job[sy_c1_fill].n = 0;
    if (sy_c1_ndfr) {                            /* (the notes that waited: first onto the next list, as many as may) */
        sy_c1_e_t d[MV_SLOTS_MAX];
        uint32_t k, nd = sy_c1_ndfr;
        for (k = 0; k < nd; k++) d[k] = c->dfr[k];
        sy_c1_ndfr = 0;
        for (k = 0; k < nd; k++) { sy_c1_add(&d[k]); }
        sy_dv_late -= sy_c1_ndfr;                /* (counted once each, not each block they wait) */
    }
}
#if FM1_CPU1
/* (the FM-1, at power-on, before the audio runs) the second core's check: the same notes made by each core must come out
   the same to the bit (Mutable Dreams' check, its CPU0 against CPU2: an FPU or a RAM that does not do the same on the
   second core shows here). Seven engines, five blocks each, the slots laid out afresh for each core. 1: the same */
static uint32_t sy_c1_hash(const sy_c1_t *c, uint32_t n, uint32_t h)
{
    uint32_t s, i;
    for (s = 0; s < n; s++) for (i = 0; i < 32u; i++) h = (h ^ (uint32_t)c->r[s][i]) * 16777619u;
    return h;
}
static int sy_c1_check(void)
{
    static const uint8_t M[7] = {MVM_HARMONIC, MVM_ANALOG, MVM_FORMANT, MVM_SILK, MVM_AERO, MVM_BREATH | 0x80u, MVM_KICK};
    uint32_t h[2] = {0x811C9DC5u, 0x811C9DC5u}, k, b, s;
    sy_c1_t *c = (sy_c1_t *)(void *)((uint8_t *)sy_mv_mem + SY_C1_AT);
    if (mv_attach(sy_mv_mem, SY_C1_AT) < 7u) return 0;
    for (k = 0; k < 2u; k++) {                   /* (k 0: the first core; 1: the second) */
        mv_attach(sy_mv_mem, SY_C1_AT);
        for (b = 0; b < 5u; b++) {
            sy_c1_job_t *j = &c->job[0];
            j->n = 7; j->blk = 1000u + b; j->r = (uintptr_t)c->r; j->took = 0;
            for (s = 0; s < 7u; s++) {
                sy_c1_e_t *e = &j->e[s];
                e->slot = (uint8_t)s; e->start = b == 0u; e->model = M[s]; e->inc = 21424u * 1024u + s * 977u * 1024u;
                e->vel = 200; e->wave = s == 3u ? 15u : 0u; e->ratio = 16; e->dur = 900; e->tone = (uint8_t)(40u + s * 30u);
                e->pad[0] = e->pad[1] = 0;
            }
            j->check = sy_c1_sum(j, 7u);
            sy_c1_bad = 0;
            if (k) { if (!fm1_cpu1_run((fm1_cpu1_fn)sy_c1_job2, (uint32_t)(uintptr_t)j) || fm1_cpu1_wait() < 0) { mv_attach(0, 0); return 0; } }
            else sy_c1_job((uintptr_t)j);
            if (sy_c1_bad) { mv_attach(0, 0); return 0; }
            h[k] = sy_c1_hash(c, 7u, h[k]);
        }
    }
    mv_attach(0, 0);
    return h[0] == h[1];
}
#endif
static uint32_t sy_mv_on(void)                   /* (the main loop) the engine's memory taken: how many slots */
{
    mv_half(SY_MV_HALF);
    if (!sy_mv_n) {
        sy_c1_t *c = (sy_c1_t *)(void *)((uint8_t *)sy_mv_mem + SY_C1_AT);
        uint32_t n = mv_attach(sy_mv_mem, SY_C1_AT);
        c->job[0].n = c->job[1].n = 0;
        sy_c1_ndfr = 0;
        sy_c1 = n ? c : 0;
        sy_mv_n = (uint8_t)n;
    }
    return sy_mv_n;
}
static void sy_mv_off(void)                      /* (the main loop) given back. The interrupt reads sy_mv_n each block, so
                                                    from here no slot is made again, and no job handed over; one the second
                                                    core may be making yet is waited for. A voice that had a slot goes on in
                                                    its own wave */
{
    if (sy_mv_n) {
        sy_mv_n = 0;
#if FM1_CPU1
        while (fm1_cpu1_busy()) { }
#endif
        sy_c1 = 0; mv_attach(0, 0);
    }
    sy_eng = 0;
}
/* (ac_fmv.h) what a page's game tells the FM-1 it is played with, for that FM-1's screen. An FM-1 never tells: none of
   it is in its image */
#ifndef FMV_RING                                 /* (Ben, 2026-12-11: THE WAVES is the look; -DFMV_RING=1 builds THE RING) */
#define FMV_WAVES 1
#endif
#if defined __EMSCRIPTEN__ || defined DINGHY_HOST
#define FMV_TELLS 1
static void fmv_note(int32_t note, uint32_t vol, uint32_t wave);
static void fmv_say(uint32_t kind, const char *a, const char *b);
#else
#define fmv_note(n, v, w) ((void)0)
#define fmv_say(k, a, b) ((void)0)
#endif
typedef struct {
    uint32_t at;                                 /* in samples of sy_t */
    uint16_t vol, att_ms, dur_ms, sweep;
    int8_t note, det, pan;
    uint8_t wave, send;
    uint8_t rsend, drv;                          /* the reverb's share 0..255; distortion 0..8 */
    uint8_t fmode, cut, res, fenv, fms8;         /* the filter: 0 none; its cutoff as a note; resonance 0..255; how many
                                                    semitones above the cutoff it opens to; that fall's time, 8 ms units */
    int8_t gl; uint8_t glms8;                    /* a glide: it starts gl semitones away and takes glms8 * 8 ms to arrive */
    uint8_t kind;                                /* 0: a note; 1: let held note hid go (hid 0: every held note) */
    uint8_t sus;                                 /* a held note: its sustain level, 0..255 of vol */
    uint16_t hid, rel_ms;                        /* a held note's handle (0: not held), its release time */
    sy_mv_t mv;                                  /* how it moves (all 0: it does not) */
    sy_tm_t tm;                                  /* its TONE (the waves from W_FM on) */
    uint8_t bus;                                 /* through the song's EFFECT */
    uint8_t who;                                 /* (sy_who) */
} sy_ev_t;
static uint8_t mi_up;                            /* (ac_mirun.h) bit j: place j holds a loaded instrument */
static uint8_t sy_mv_place[4];                   /* (ac_mirun.h, mi_set) AUTO: the engine of the instrument loaded into
                                                    each place (sy_mv_for), with MVM_SWELL; 0: each note by its wave */
/* AUTO: the engine Ben picked for each loaded instrument he has (2026-12-14: THE DRUM MILL SWARM, THE CASCADE AERO,
   THE SPRING SILK, MOTH LANTERN BREATH; the last two with a slow swell through every note, "otherwise can be too
   grating as a sound source"); 0: another's, each note by its wave */
static uint32_t sy_mv_for(uint32_t id)
{
    switch (id) {
    case 23: return MVM_SWARM;                   /* THE DRUM MILL (its drums still Plaits' drums: sy_mv_pick) */
    case 24: return MVM_AERO | MVM_SWELL;        /* THE CASCADE */
    case 16: return MVM_SILK;                    /* THE SPRING */
    case 25: return MVM_BREATH | MVM_SWELL;      /* MOTH LANTERN */
    default: return 0;
    }
}
/* the engine place j's instrument takes on AUTO, with MVM_SWELL: the room's own four Ben's (2026-12-13), a loaded one
   its own (sy_mv_for); 0: none, each note by its wave */
static uint32_t sy_mv_auto(uint32_t j)
{
    if (!(mi_up >> j & 1u)) return (uint32_t)(MVM_ANALOG | MVM_FORMANT << 4 | MVM_HARMONIC << 8 | MVM_ANALOG << 12) >> 4u * j & 15u;
    return sy_mv_place[j];
}
/* (the interrupt) the engine a note of the room's takes, with MVM_SWELL and its lane (mv.h): 0 none (it keeps its own
   wave). AUTO: the room's own four each take the engine Ben heard them best through (2026-12-13: ROOTS ANALOG, THE
   GEODE FORMANT, MUSHROOM RACK HARMONIC, CRYSTAL SEAM ANALOG); an instrument loaded into a place its own (sy_mv_for),
   or one with none each note by its wave */
static uint32_t sy_mv_pick(const sy_ev_t *e)
{
    uint32_t w = e->wave, perc = !e->hid && e->dur_ms <= 600u;   /* (a held note is never a drum) */
    if (w == W_NOISE || w == W_HAT || w == W_METAL || w == W_NES || w == W_CRACK) {
        if (!perc) return MVM_NONE;              /* (a long noise, wind or the sea: as it is) */
        return w == W_NOISE && !(e->fmode && e->cut >= 90u) ? MVM_SNARE : MVM_HAT;
    }
    if (w == W_SINE && e->sweep && e->sweep < 65000u && !e->gl && perc) return MVM_KICK;   /* (a sine falling fast: a drum) */
    if (sy_eng_voice) return sy_eng_voice;
    if (e->who - 1u < 4u) {                      /* (the places in ri's order; who 0 or past 4: none) */
        uint32_t j = e->who - 1u, m = sy_mv_auto(j), c = sy_mv_mine[j];
        if (c) return c | (m & MVM_SWELL) | j << 8;   /* (CHOOSE: the one picked; an instrument's swell stays its own) */
        if (m) return m | j << 8;                /* (each place in its own lane of the swell) */
    }
    switch (w) {                                 /* (since 2026-12-14 only the engines an instrument takes are here) */
    case W_SINE: case W_FM: case W_RING: return MVM_HARMONIC;   /* (FM's and the modal bar's until 2026-12-14) */
    case W_STRING: return MVM_SILK;              /* (a plucked string: RINGS, then FELT until 2026-12-14) */
    case W_PIPE: return MVM_AERO;                /* (a pipe: its blown tube; ELEMENTS' breath until 2026-12-14) */
    case W_VOICE: return MVM_FORMANT;
    case W_SWARM: return MVM_SWARM;
    default: return MVM_ANALOG;                  /* (triangle, square, saw, sync, phase distortion, fold, sub) */
    }
}
/* (2026-12-16, Ben: "when ROOTS would get busy you could hear how it's cutting off other instruments notes") everything
   taken: whose note gives way for one of who's? The place's that has the most sounding, the new note counted with its
   own; as many: its own. So a busy instrument takes from itself, never from one with fewer */
static uint32_t sy_most(uint8_t *by, uint32_t who)
{
    uint32_t k, m = who < 5u ? who : 0u;
    if (by[m]) by[m]++; else m = 0;              /* (it has none sounding: nothing of its own to give) */
    for (k = 0; k < 5u; k++) if (by[k] > by[m]) m = k;
    return m;
}
/* (the interrupt, sy_start) voice vi's note takes a slot: a free one, else the quietest's of the place with the most
   (sy_most), which fades out at once in its own wave */
static void sy_mv_take(const sy_ev_t *e, uint32_t vi)
{
    uint32_t m = sy_mv_pick(e), cap = SY_MV_CAP, n, s, got = 255u, low_s = 255u, used = 0, most;
    int32_t low = 0x7FFFFFFF;
    uint8_t by[5] = {0};
    sy_c1_e_t x;
#if FM1_CPU1
    if (fm1_cpu1_on) cap = SY_MV_CAP2;           /* (the second core makes them: more at once) */
#endif
    n = sy_mv_n < cap ? sy_mv_n : cap;
    if ((m & 15u) == MVM_NONE) return;
    for (s = 0; s < n; s++) {
        uint32_t o = sy_mv_own[s];
        sy_voice_t *q = o ? &sy_v[o - 1u] : 0;
        if (!q || !q->on || q->mvs != s + 1u) { if (got == 255u) got = s; continue; }
        used++; by[q->who < 5u ? q->who : 0u]++;
    }
    if (got != 255u && used && sy_load_recent() > SY_MV_BUSY) got = 255u;   /* (the FM-1 busy: no more at once) */
    if (got == 255u) {
        sy_voice_t *q;
        most = sy_most(by, e->who);
        for (s = 0; s < n; s++) {                /* (the quietest of the place with the most) */
            int32_t a;
            if (!sy_mv_own[s]) continue;
            q = &sy_v[sy_mv_own[s] - 1u];
            if (!q->on || q->mvs != s + 1u || (q->who < 5u ? q->who : 0u) != most) continue;
            a = q->stage == 0u ? q->vol : q->amp;
            if (q->hid && q->stage != 4u) a = (a >> 2) + 0x40000000;   /* (held: after every other) */
            if (a < low) { low = a; low_s = s; }
        }
        if (low_s == 255u) return;
        got = low_s; q = &sy_v[sy_mv_own[got] - 1u];
        q->mvs = 0; q->mvw = 0; q->stage = 4u; q->hid = 0; q->rel = 65536u - 328499u / 20u;   /* (given way: gone in a few ms) */
#ifdef DINGHY_HOST
        host_mv_steals++;
        host_mv_stole[e->who < 5u ? e->who : 0][q->who < 5u ? q->who : 0]++;
#endif
    }
    sy_mv_own[got] = (uint8_t)(vi + 1u); sy_v[vi].mvs = (uint8_t)(got + 1u); sy_v[vi].mvw = 1; sy_mv_mod[got] = (uint8_t)(m & 15u);
    x.slot = (uint8_t)got; x.start = 1; x.model = (uint16_t)(m | (e->hid ? MVM_HELD : 0u)); x.inc = sy_v[vi].inc;
    x.vel = (uint8_t)(e->vol >> 7); x.wave = e->wave; x.ratio = e->tm.ratio; x.tone = e->tm.t0;
    x.dur = (uint16_t)(e->hid ? 4000u : e->dur_ms);   /* (a held note: as long as one rings) */
    sy_c1_add(&x);                               /* (made at this block's end, sounding from the next: sy_c1_job) */
#ifdef DINGHY_HOST
    host_mv_notes[m & 15u]++; host_mv_who[e->who < 5u ? e->who : 0]++;
#endif
#ifdef AC_TEST_MUTABLE
    printf("%6u ms  mutable %s, slot %u, wave %u, note of %u ms, pitch %d%s\n", fm1_ms, mv_name(m & 15u), (unsigned)got, (unsigned)e->wave,
           (unsigned)e->dur_ms, (int)e->note, e->hid ? ", held" : "");
    printf("%6u ms  mutable note: vol %u, tone %u to %u in %u ms, ratio %u, filter %u cut %u res %u, attack %u ms, drive %u, sweep %u\n", fm1_ms, (unsigned)e->vol, (unsigned)e->tm.t0, (unsigned)e->tm.t1, (unsigned)e->tm.tms, (unsigned)e->tm.ratio, (unsigned)e->fmode, (unsigned)e->cut, (unsigned)e->res,
           (unsigned)e->att_ms, (unsigned)e->drv, (unsigned)e->sweep);
#endif
}
/* whose notes are being asked for just now (the music room's instrument + 1, set round its voice; 0: anyone's): each
   voice keeps it, so the four-way view can read what each instrument sounds like now (fw_meter, ac_hall.h) */
static uint8_t sy_who;
/* the filter and glide of the next note asked for with sfx_fx (the music room sets it, sfx_fx takes it and clears it);
   sfx_hold sets hid, sus, rel the same way */
static struct { uint8_t fmode, cut, res, fenv, fms8, glms8; int8_t gl; uint8_t sus; uint16_t hid, rel; sy_mv_t mv; sy_tm_t tm; uint8_t bus; } sy_x;
static uint8_t sy_bus_irq;                       /* the interrupt's next note through the EFFECT (a tune sets it) */
/* ---- the song's EFFECT (2026-11-29): one bus the notes asked for with sfx_bus / sy_bus go through, then on to the mix
   (the game's other sounds never do). sy_efx picks it; 0: nothing, the bus straight on (byte for byte as without it) */
enum { EF_NONE, EF_FLANGE, EF_CHORUS, EF_PHASER, EF_PINGPONG, EF_TAPE, EF_CRUSH, EF_SWEEP, EF_PUMP, EF_VAST,
       EF_RESON, EF_SHIMMER, EF_GRAINS, EF_REPEAT, EF_N };   /* (step 6: RESONATE, SHIMMER, GRAINS, REPEAT) */
static volatile uint8_t sy_efx;
/* the EFFECT's level, 0-8 (KNOB 4 at the dish; F8 stage 0, 2026-11-30): how much of what the EFFECT makes replaces the
   notes as they went in. 8: the EFFECT as it always was, by the very same code (byte for byte); 0: as with no EFFECT. In
   between, the two mixed on a curve gentle at first (SY_EL_W, of 256), each EFFECT's mix brought back to the loudness of
   the notes without it (SY_EL_MK, of 256: measured, tests/efx_level.py). The level adds no write into any memory the
   EFFECTs share (sy_ed, sy_dl, sy_rv): the EFFECT runs as at 8 into a block of its own, then the mix is made */
static volatile uint8_t sy_efx_lvl = 8;
/* (F8 stage 7) the song's second chamber, after the first: its EFFECT (EF_NONE: none, byte for byte as before) and level.
   Two EFFECTs that use the same memory (sy_ed, sy_dl, sy_rv: sy_efx_room) are never set together; their own small state
   (sy_est, the slow waves) each chamber keeps a copy of. The whole song's drive on the mix, 0-8 (0: none, as before) */
static volatile uint8_t sy_efx2 = EF_NONE, sy_efx2_lvl = 8, sy_mix_drive;
static uint32_t sy_efx_room(uint32_t k)          /* the memory an EFFECT needs: bit 0 the short delay, 1 the echo's, 2 the reverb's */
{
    return (k == EF_FLANGE || k == EF_CHORUS || k == EF_TAPE || k == EF_SHIMMER ? 1u : 0u) | (k == EF_PINGPONG || k == EF_GRAINS || k == EF_REPEAT ? 2u : 0u)
           | (k == EF_VAST || k == EF_SHIMMER ? 4u : 0u);
}
#define SY_EDN 1024u                             /* the EFFECT's delay, each side: 23 ms (FLANGE, CHORUS, TAPE) */
static int16_t sy_ed[2][SY_EDN] AC_POOL;
static uint32_t sy_edw, sy_eph, sy_eph2;         /* its write place; the EFFECT's slow wave and a second one (TAPE's flutter) */
static int32_t sy_est[2][10];                    /* each side's state: PHASER's stages, SWEEP's filter, CRUSH's held sample, TAPE's tone */
static uint8_t sy_efx_was;
static void sfx_bus(void) { sy_x.bus = 8; }      /* the next note asked for (sfx_fx, sfx_hold) through the EFFECT */
static void sy_bus(void) { sy_bus_irq = 8; }     /* the interrupt's next (sy_now_fx, sy_now_hold) */
static void sfx_bus_n(uint32_t n) { sy_x.bus = (uint8_t)(n > 8u ? 8u : n); }   /* (F8 stage 7) n eighths of it through the EFFECT */
static void sy_bus_n(uint32_t n) { sy_bus_irq = (uint8_t)(n > 8u ? 8u : n); }
static sy_tm_t sy_tm_irq;                        /* the interrupt's next note's TONE (a tune sets it with sy_tone) */
static void sy_tm_to(sy_tm_t *d, int32_t t0, int32_t t1, int32_t ms, int32_t ratio16)
{
    d->t0 = (uint8_t)iclamp(t0, 0, 255); d->t1 = (uint8_t)iclamp(t1, 0, 255); d->tms = (uint16_t)iclamp(ms, 0, 20000);
    d->ratio = (uint8_t)iclamp(ratio16, 0, 255);
}
static void sy_tm_set(sy_tm_t *d, const sy_tm_t *s) { d->t0 = s->t0; d->t1 = s->t1; d->ratio = s->ratio; d->tms = s->tms; }
static void sy_tm_clear(sy_tm_t *d) { d->t0 = d->t1 = d->ratio = 0; d->tms = 0; }
/* the TONE of the next note asked for with sfx_fx or sfx_hold (a wave from W_FM on): it starts at t0 and settles on t1
   over about ms (0: stays at t0); ratio16, the FM's or the ring's second pitch, 16ths of the note's (0: the same) */
static void sfx_tone(int32_t t0, int32_t t1, int32_t ms, int32_t ratio16) { sy_tm_to(&sy_x.tm, t0, t1, ms, ratio16); }
static void sy_tone(int32_t t0, int32_t t1, int32_t ms, int32_t ratio16) { sy_tm_to(&sy_tm_irq, t0, t1, ms, ratio16); }
static sy_mv_t sy_mv_irq;                        /* the same for the interrupt's next sy_now_fx or sy_now_hold (a tune sets it) */
/* how the next note asked for with sfx_fx or sfx_hold moves: rate in 0.1 Hz (55: 5.5 Hz), del_ms before it starts,
   vibrato in cents, tremolo 0..255, the filter's cutoff in semitones (a note with sfx_filter), a square's width 0..255 */
static void sy_move_to(sy_mv_t *m, int32_t rate, int32_t del_ms, int32_t vib, int32_t trem, int32_t filt, int32_t pwm)
{
    m->rate = (uint8_t)iclamp(rate, 1, 255); m->del = (uint8_t)iclamp(del_ms / 10, 0, 255);
    m->vib = (uint8_t)iclamp(vib, 0, 100); m->trem = (uint8_t)iclamp(trem, 0, 255);
    m->filt = (uint8_t)iclamp(filt, 0, 48); m->pwm = (uint8_t)iclamp(pwm, 0, 255);
    m->ph = 0;                                   /* (where it starts: only a loaded instrument asks, ac_mirun.h mih_move) */
}
static void sfx_move(int32_t rate, int32_t del_ms, int32_t vib, int32_t trem, int32_t filt, int32_t pwm) { sy_move_to(&sy_x.mv, rate, del_ms, vib, trem, filt, pwm); }
static void sy_move(int32_t rate, int32_t del_ms, int32_t vib, int32_t trem, int32_t filt, int32_t pwm) { sy_move_to(&sy_mv_irq, rate, del_ms, vib, trem, filt, pwm); }
static uint16_t sy_hid_next;                     /* the last handle given (main loop) */
static void sfx_filter(int mode, int32_t cut, int32_t res, int32_t fenv, int32_t ms)
{
    sy_x.fmode = (uint8_t)mode; sy_x.cut = (uint8_t)(cut < 1 ? 1 : cut > 127 ? 127 : cut); sy_x.res = (uint8_t)(res < 0 ? 0 : res > 255 ? 255 : res);
    sy_x.fenv = (uint8_t)(fenv < 0 ? 0 : fenv > 96 ? 96 : fenv); sy_x.fms8 = (uint8_t)(ms < 16 ? 2 : ms > 2000 ? 250 : ms / 8);
}
static void sfx_glide(int32_t semis, int32_t ms) { sy_x.gl = (int8_t)(semis < -36 ? -36 : semis > 36 ? 36 : semis); sy_x.glms8 = (uint8_t)(ms < 8 ? 1 : ms > 2000 ? 250 : ms / 8); }
#define SY_QN 64u
#ifdef DINGHY_HOST                               /* (2026-11-29, O28) the notes dropped because the queue was full: counted on the
                                                    computer only (tests/host.c says how many at the end of a run) */
#define SY_DROP() (host_sy_drops++)
static uint32_t host_sy_mute;                    /* (tests/seam-softer, docs/seam-softer) waves heard at no level: bit w silences wave w, the
                                                    note still taken (so voices are stolen as before) */
#else
#define SY_DROP() ((void)0)
#endif
static sy_ev_t sy_q[SY_QN];
static volatile uint32_t sy_qw;                  /* main loop writes */
static uint32_t sy_qr;                           /* the interrupt reads */
#define SY_PN 64u
static sy_ev_t sy_pend[SY_PN];
static uint32_t sy_npend;
static volatile uint32_t sy_t;                   /* samples since power-on */

#define SY_DLN 16384u                            /* the echo: 0.74 s at half the sample rate */
static int16_t sy_dl[SY_DLN] AC_POOL;
static uint32_t sy_dlw;
static int32_t sy_dllp, sy_dllp2;
static volatile int32_t sy_echo_fb = 115;        /* Q8 */
static volatile uint32_t sy_echo_len = SY_DLN;   /* the echo's time, in half-rate samples (the music room sets it to the tempo) */
/* the reverb (the player's song may ask for it): three damped combs and an allpass, at half the sample rate */
#define RV_L0 1117u
#define RV_L1 1277u
#define RV_L2 1423u
#define RV_LA 347u
static int16_t sy_rv[RV_L0 + RV_L1 + RV_L2 + RV_LA] AC_POOL;
static uint32_t sy_rvi[4];
static int32_t sy_rvlp[3], sy_rv_live;           /* (blocks it still has something to say: it costs nothing when silent) */
static volatile int32_t sy_rv_fb = 214, sy_rv_hold = 4200;   /* its combs' feedback (Q8: how long it rings) and blocks kept
                                                    awake after a note (the player's song turns both up with KNOB 2) */
static volatile uint8_t sy_ear;                  /* child ear protection: everything 12 dB down and capped well under full scale */

static volatile int32_t sy_drone_want, sy_rumble_want, sy_rumble_pitch = 256, sy_music_want = 256;   /* 0..256 */
/* (2026-12-01, Ben) the SOUND MIXER (the settings, ac_menu.h): each sound queued from the main loop is of a kind,
   sy_cls (set just before it is asked for; it goes back to ROCK SOUNDS after each): ROCK SOUNDS (all the game's own
   sounds that are none of the rest), UI SOUNDS (the menus' blips), JUKEBOX (the music: every note of a tune from the
   interrupt, and the player's song played at the dish), or an instrument's own (the music room's, its VOLUME its own).
   sy_mxg: each kind's level, 256 full; sy_master: everything, before CHILD EAR PROTECTION */
enum { MXC_ROCK, MXC_UI, MXC_JUKE, MXC_OWN };
static volatile uint8_t sy_cls;
static volatile uint16_t sy_mxg[4] = {256, 256, 256, 256}, sy_master = 256;
static int32_t sy_vscale = 100;                  /* % on every sound queued while it is set: the jump notes (JN_ON .. JN_OFF) */
#ifndef AC_JUMP_VOL
#define AC_JUMP_VOL 75                           /* the jump notes' level, % of 0.29's (Ben, 2026-11-29, by ear: 75 %) */
#endif
#define JN_ON() (sy_vscale = AC_JUMP_VOL)
#define JN_OFF() (sy_vscale = 100)
static int32_t sy_drone, sy_rumble, sy_music;

/* ---- the clock */
#define TICKS_BEAT 96u
#define TICKS_BAR 384u
#define TICKS_STEP 24u                           /* a sixteenth */
static volatile uint32_t tr_bpm_q8 = 120u << 8;  /* the tempo now (the sync nudges it) */
static volatile uint32_t tr_tick;                /* ticks since the clock's zero */
static volatile uint32_t tr_frac;                /* the part of a tick gone by, 2^32 a tick */
static volatile int32_t tr_slew;                 /* ticks (Q16) still to make up or lose, a little each block */
static volatile uint32_t tr_tick_at;             /* sy_t when tr_tick last changed (for a reading between ticks) */

static uint32_t sy_inc(int32_t note, int32_t det)
{
    uint32_t inc;
    note = iclamp(note, 0, 131);
    inc = AC_INC[note % 12] >> (10 - note / 12);
    if (det) inc = (uint32_t)((int32_t)inc + (int32_t)(((int64_t)inc * det * 38789) >> 26));
    return inc;
}

/* (the sound load, 2026-11-30) at most this many voices are taken for new notes (SY_NV: all, as always); a voice past it
   that still sounds rings out. Tests' LOADTEST weighs it for an ADVANCED song */
static volatile uint8_t sy_nv_lim = SY_NV;
/* (2026-12-14, round 3, Ben: "a lot of the struggles were caused by drum mill playing too much too quickly ... The
   instrument note limit may only need apply to Drum Mill") the most notes one place may have sounding (ac_mirun.h mi_set:
   THE DRUM MILL SY_MILL_LIM, the others 0, no limit), by who (the place + 1). One more: its quietest fades out over
   about 20 ms (SY_FAST_REL, as the note budget's) and the new one takes a voice as ever. (Round 3, Ben's LOG: the Mill
   at 10 to 12 notes, the fading ones not counted and each still a whole MUTABLE note to make.) Every one of the place's
   notes counts, ringing out or not, but for those the limit is fading already */
#ifndef SY_MILL_LIM
#define SY_MILL_LIM 6u
#endif
#define SY_FAST_REL (65536u - 328499u / 40u)
static uint8_t sy_who_lim[5];
static void sy_who_trim(uint32_t who)
{
    uint32_t i, n = 0, pick = SY_NV, lim = who < 5u ? sy_who_lim[who] : 0u;
    int32_t low = 0x7FFFFFFF;
    if (!lim) return;
    for (i = 0; i < SY_NV; i++) {
        const sy_voice_t *o = &sy_v[i];
        int32_t a;
        if (!o->on || o->who != who) continue;
        if (o->stage == 4u && o->rel <= SY_FAST_REL) continue;   /* (being faded by the limit already: neither counted nor
                                                    picked again. Round 5 skipped only the 4 ms cut; 2026-12-14: starts in
                                                    one block still picked the one the start before had faded, cutting it
                                                    faster in place of fading another) */
        n++;
        a = o->stage == 0u ? o->vol : o->amp;
        if (o->hid && o->stage != 4u) a = (a >> 2) + 0x40000000;   /* (held: after the others) */
        if (a < low) { low = a; pick = i; }
    }
    if (n < lim || pick == SY_NV) return;
    sy_v[pick].stage = 4u; sy_v[pick].hid = 0; sy_v[pick].rel = SY_FAST_REL;
    sy_dv_cut++;
}
/* (2026-12-17, Ben: "how many more simultaneous notes") the same thing struck again in the room through MUTABLE: the note
   it is still ringing from before fades out over 20 ms as the new one begins, as a bell struck twice is one bell. Not
   one a good deal louder than the new one, nor one still rising (a copy that began with it) */
#ifdef DINGHY_HOST
static uint32_t host_mv_again;                   /* (tests) how many */
#endif
static void sy_again(const sy_ev_t *e)
{
    uint32_t i;
    int32_t nv = (int32_t)e->vol << 8, gl = e->pan > 0 ? 256 - e->pan * 3 : 256, gr = e->pan < 0 ? 256 + e->pan * 3 : 256;
    for (i = 0; i < SY_NV; i++) {
        sy_voice_t *o = &sy_v[i];
        if (!o->on || o->who != e->who || o->wave != e->wave || o->nt != (uint8_t)e->note || o->hid || o->stage != 1u || o->mvw
            || o->gl != gl || o->gr != gr || o->amp > nv + nv / 4 || o->amp > o->vol - o->vol / 32) continue;
        o->stage = 4u; o->rel = SY_FAST_REL;
#ifdef DINGHY_HOST
        host_mv_again++;
#endif
    }
}
static void sy_start(const sy_ev_t *e)           /* in the interrupt */
{
    if (!e->kind) fmv_note(e->note, e->vol, e->wave);   /* (the page's game: for the screen of the FM-1 it is played with) */
    uint32_t i, pick = 0, top = sy_eng ? SY_NV : SY_NV_OLD, lim = sy_nv_lim && sy_nv_lim < top ? sy_nv_lim : top;
    int32_t low = 0x7FFFFFFF, blocks;
    sy_voice_t *v;
    sy_who_trim(e->who);
    if (sy_eng && e->who && !e->hid) sy_again(e);
    for (i = 0; i < lim; i++) {
        if (!sy_v[i].on) { pick = i; break; }
        {                                        /* (the quietest gives way; one still swelling counts as what it swells to,
                                                    or a slow chord would be the first to go) */
            int32_t a = sy_v[i].stage == 0u ? sy_v[i].vol : sy_v[i].amp;
            if (sy_v[i].hid && sy_v[i].stage != 4u) a = (a >> 2) + 0x40000000;   /* (held: after every other voice) */
            if (a < low) { low = a; pick = i; }
        }
    }
    if (i == lim && sy_eng && e->who) {          /* (MUTABLE, every voice sounding: as with the slots, from the place with the most) */
        uint8_t by[5] = {0};
        uint32_t most;
        for (i = 0; i < lim; i++) by[sy_v[i].who < 5u ? sy_v[i].who : 0u]++;
        most = sy_most(by, e->who); low = 0x7FFFFFFF;
        for (i = 0; i < lim; i++) {
            int32_t a = sy_v[i].stage == 0u ? sy_v[i].vol : sy_v[i].amp;
            if ((sy_v[i].who < 5u ? sy_v[i].who : 0u) != most) continue;
            if (sy_v[i].hid && sy_v[i].stage != 4u) a = (a >> 2) + 0x40000000;
            if (a < low) { low = a; pick = i; }
        }
    }
#ifdef DINGHY_HOST
    if (sy_v[pick].on && sy_eng) host_mv_stole[e->who < 5u ? e->who : 0][sy_v[pick].who < 5u ? sy_v[pick].who : 0]++;
    if (sy_v[pick].on) host_sy_steals++;         /* (tests: every voice busy, the quietest gave way) */
#endif
    v = &sy_v[pick];
    v->mvs = 0; v->mvw = 0;                      /* (its slot, if it had one, is free from here) */
    v->inc = sy_inc(e->note, e->det);
    v->ph = e->wave == W_SINE || (e->wave >= W_FM && e->wave <= W_FOLD) ? 0u : 0x40000000u;   /* (FM: both phases from 0, so
                                                    a ratio that puts a sideband at 0 Hz leaves nothing there) */
    v->vol = (int32_t)e->vol << 8;
    blocks = ((int32_t)e->att_ms * 441) / 320;   /* 32-sample blocks in the attack */
    v->att = blocks > 0 ? imax(v->vol / blocks, 1) : v->vol;
    v->amp = blocks > 0 ? 0 : v->vol;
    v->stage = blocks > 0 ? 0u : 1u;
    v->dec = 65536u - 328499u / (uint32_t)imax((int32_t)e->dur_ms - (int32_t)e->att_ms, 20);
    v->sweep = e->sweep ? e->sweep : 65536u;
    v->gl = e->pan > 0 ? 256 - e->pan * 3 : 256;
    v->gr = e->pan < 0 ? 256 + e->pan * 3 : 256;
    v->send = e->send;
    v->rs = e->rsend;
    v->dr = e->drv ? 256 + e->drv * 200 : 0;
    v->wave = e->wave; v->who = e->who; v->nt = (uint8_t)e->note;
    v->fmode = e->fmode; v->lp = v->bp = 0; v->swn = 0;
    if (e->fmode) {
        v->fcut = (int32_t)e->cut << 8; v->fenv = (int32_t)e->fenv << 8;
        v->fq = 46000 - (int32_t)e->res * 170;   /* damping: 1.4 (none) down to 0.08 (it rings) */
        v->fdec = 65536u - 328499u / (uint32_t)imax((int32_t)e->fms8 * 8, 20);
    }
    if (e->gl && e->glms8) {                     /* a glide: from gl semitones away, a block at a time, then exactly there */
        int32_t nb = imax(1, (int32_t)e->glms8 * 8 * 441 / 320);
        v->inc_to = v->inc; v->inc = sy_inc(e->note + e->gl, e->det);
        v->sweep = (uint32_t)(65536 - e->gl * 3785 / nb); v->swn = (uint16_t)nb;
    }
    v->vib = e->mv.vib; v->trem = e->mv.trem; v->filt = e->fmode ? e->mv.filt : 0; v->pwm = e->wave == W_SQUARE ? e->mv.pwm : 0;
    if (v->vib | v->trem | v->filt | v->pwm) {
        v->minc = (uint32_t)e->mv.rate * 311661u;   /* 0.1 Hz a step, a block at a time */
        v->mph = e->mv.ph ? (uint32_t)e->mv.ph << 25 : (uint32_t)pick * 0x2F000000u;   /* (voices side by side, a chorus's copies, sway
                                                    out of step; or where it was asked to start, ph's top bit shifted out) */
        v->mdel = (uint16_t)((uint32_t)e->mv.del * 441u / 32u);
        v->mg = v->mdel ? 0 : 65536;
    }
    if (e->wave >= W_FM) {
        v->tm = (int32_t)e->tm.t0 << 8; v->tmt = e->tm.tms ? (int32_t)e->tm.t1 << 8 : v->tm;
        v->tdec = 65536u - 328499u / (uint32_t)imax((int32_t)e->tm.tms, 20);
        v->ratio = e->tm.ratio ? e->tm.ratio : 16u; v->oph = 0; v->ns = 0; v->nz = 0x5A5Au;
    }
    v->ks = 0;
    if (e->wave == W_STRING || e->wave == W_PIPE) {   /* a delay of its own: a free one, else the next in turn */
        uint32_t s, k, got = SY_KS;
        for (s = 0; s < SY_KS && got == SY_KS; s++) {
            for (k = 0; k < SY_NV; k++) if (sy_v[k].on && sy_v[k].ks == s + 1u && &sy_v[k] != v) break;
            if (k == SY_NV) got = s;
        }
        if (got == SY_KS) {
            got = sy_ks_next; sy_ks_next = (uint8_t)((sy_ks_next + 1u) % SY_KS);
            for (k = 0; k < SY_NV; k++) if (sy_v[k].ks == got + 1u && &sy_v[k] != v) { sy_v[k].on = 0; sy_v[k].ks = 0; }   /* (the one there before stops) */
        }
        v->ks = (uint8_t)(got + 1u); v->kw = 0; v->kz = 0;
        {                                        /* the string's pluck: noise, as bright as its TONE begins (the pipe: still),
                                                    less its average (the loop would keep an offset ringing as long as it) */
            int32_t z = 0, k2 = 4096 + (int32_t)e->tm.t0 * 112, sum = 0, m;
            for (s = 0; s < SY_KSN; s++) {
                int32_t x = 0;
                if (e->wave == W_STRING) {
                    sy_ks_seed ^= sy_ks_seed << 13; sy_ks_seed ^= sy_ks_seed >> 17; sy_ks_seed ^= sy_ks_seed << 5;
                    x = (int32_t)(sy_ks_seed & 0xFFFFu) - 32768;
                    z += ((x - z) * k2) >> 15; x = iclamp(z * 3 / 2, -30000, 30000);
                }
                sy_ks[got][s] = (int16_t)x; sum += x;
            }
            {                                    /* (what goes round is the last cycle's worth, from SY_KSN - the cycle on) */
                uint32_t pq = 0xFFFFFFFFu / ((v->inc >> 8) | 1u), pn;   /* (2^40 / inc in 32 bits: the FM-1 has no 64-bit divide) */
                while (pq > ((SY_KSN - 4u) << 8)) pq >>= 1;
                pn = (pq >> 8) + 2u;
                for (sum = 0, s = SY_KSN - pn; s < SY_KSN; s++) sum += sy_ks[got][s];
                m = sum / (int32_t)pn;
            }
            for (s = 0; s < SY_KSN; s++) sy_ks[got][s] = (int16_t)iclamp(sy_ks[got][s] - m, -32000, 32000);
        }
    }
    if (e->wave == W_VOICE) v->fs[0] = v->fs[1] = v->fs[2] = v->fs[3] = 0;
    if (e->wave == W_SWARM) { v->sph[0] = 0x31000000u; v->sph[1] = 0x77000000u; v->sph[2] = 0xA3000000u; v->sph[3] = 0xD5000000u; }
    v->bus = e->bus;
    v->hid = e->hid;
    if (e->hid) {
        v->sus = (int32_t)(((int64_t)v->vol * e->sus) / 255);
        v->rel = 65536u - 328499u / (uint32_t)imax((int32_t)e->rel_ms, 20);
    }
    v->on = 1;
    if (sy_eng && e->who && sy_mv_n) sy_mv_take(e, pick);   /* (MUTABLE: the room's instruments' notes) */
}

/* in the interrupt: let held note h go (h 0: every held note). One still waiting to start becomes a note that rings
   out by itself, so a release that arrives first never leaves it held for ever */
static void sy_let_go(uint16_t h)
{
    uint32_t i;
    for (i = 0; i < SY_NV; i++) {
        sy_voice_t *o = &sy_v[i];
        if (o->on && o->hid && (!h || o->hid == h) && o->stage != 4u) o->stage = 4u;
    }
    for (i = 0; i < sy_npend; i++)
        if (!sy_pend[i].kind && sy_pend[i].hid && (!h || sy_pend[i].hid == h)) sy_pend[i].hid = 0;
}

/* from the main loop: a note, `delay_ms` from now. vol 0..32767; send 0..255 (how much goes to the echo) */
static void sfx_fx(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms,
                   uint32_t send, int32_t det, int32_t pan, uint32_t sweep, uint32_t rsend, uint32_t drv)
{
    uint32_t w = sy_qw;
    sy_ev_t *e;
    if (w - sy_qr >= SY_QN) { SY_DROP(); return; }   /* full: the sound is dropped, nothing breaks */
    e = &sy_q[w % SY_QN];
    e->at = sy_t + delay_ms * 441u / 10u;
    e->note = (int8_t)iclamp(note, 0, 127); e->det = (int8_t)det; e->pan = (int8_t)pan;
    if (sy_vscale != 100) vol = (uint32_t)imin((int32_t)(vol * (uint32_t)sy_vscale / 100u), 65535);   /* (the jump notes) */
    vol = vol * sy_mxg[sy_cls & 3u] >> 8; sy_cls = MXC_ROCK;   /* (the SOUND MIXER's level for its kind) */
    e->vol = (uint16_t)vol; e->att_ms = (uint16_t)att_ms; e->dur_ms = (uint16_t)imin((int32_t)dur_ms, 60000);
    e->wave = (uint8_t)wave; e->send = (uint8_t)send; e->sweep = (uint16_t)(sweep ? sweep : 0u);
    e->rsend = (uint8_t)rsend; e->drv = (uint8_t)drv;
    e->fmode = sy_x.fmode; e->cut = sy_x.cut; e->res = sy_x.res; e->fenv = sy_x.fenv; e->fms8 = sy_x.fms8; e->gl = sy_x.gl; e->glms8 = sy_x.glms8;
    e->kind = 0; e->hid = sy_x.hid; e->sus = sy_x.sus; e->rel_ms = sy_x.rel;
    sy_mv_set(&e->mv, &sy_x.mv); sy_tm_set(&e->tm, &sy_x.tm); e->bus = sy_x.bus; e->who = sy_who;
#ifdef DINGHY_HOST
    {   /* (tests: what the synth was asked for, as one number; ac_hall.h AC_TEST_RVOICE prints it a voice) */
        const int32_t f[] = {note, (int32_t)delay_ms, e->dur_ms, e->wave, e->vol, e->att_ms, e->send, e->det, e->pan, e->sweep, e->rsend, e->drv,
                             e->fmode, e->fmode ? e->cut : 0, e->fmode ? e->res : 0, e->fmode ? e->fenv : 0, e->fmode ? e->fms8 : 0,
                             e->gl, e->gl ? e->glms8 : 0, e->hid != 0,   /* (a filter's or a glide's numbers only when it is on) */ e->hid ? e->sus : 0, e->hid ? e->rel_ms : 0,
                             e->mv.rate, e->mv.del, e->mv.vib, e->mv.trem, e->mv.filt, e->mv.pwm, e->tm.t0, e->tm.t1, e->tm.ratio, e->tm.tms, e->bus};
        uint32_t i;
        for (i = 0; i < sizeof f / sizeof f[0]; i++) host_sy_dig = (host_sy_dig ^ (uint32_t)f[i]) * 16777619u;
    }
    if (host_sy_mute >> e->wave & 1u) e->vol = 0;
#endif
    sy_x.fmode = 0; sy_x.gl = 0; sy_x.hid = 0; sy_mv_clear(&sy_x.mv); sy_tm_clear(&sy_x.tm); sy_x.bus = 0;
    sy_qw = w + 1u;
}
/* a HELD note: it rises over att_ms, falls over dec_ms to sus (0..255 of vol) and stays there until sfx_release(the
   handle returned), then fades over rel_ms. The rest as sfx_fx (sfx_filter and sfx_glide before it apply to it too).
   0: the queue was full and nothing will sound (sfx_release(0) would let every held note go: do not pass it on) */
/* (2026-11-29) the same, delay_ms from now and with a sweep, as sfx_fx has them (the music room's held notes) */
static uint32_t sfx_hold_fx(int32_t note, uint32_t delay_ms, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t dec_ms,
                            uint32_t sus, uint32_t rel_ms, uint32_t send, int32_t det, int32_t pan, uint32_t sweep, uint32_t rsend, uint32_t drv)
{
    uint32_t w = sy_qw;
    if (w - sy_qr >= SY_QN) { SY_DROP(); sy_x.fmode = 0; sy_x.gl = 0; sy_mv_clear(&sy_x.mv); sy_tm_clear(&sy_x.tm); sy_x.bus = 0; return 0; }
    if (++sy_hid_next >= 0x8000u) sy_hid_next = 1;   /* (0x8000 and up: the interrupt's own, sy_now_hold) */
    sy_x.hid = sy_hid_next; sy_x.sus = (uint8_t)(sus > 255u ? 255u : sus); sy_x.rel = (uint16_t)(rel_ms > 60000u ? 60000u : rel_ms);
    sfx_fx(note, delay_ms, att_ms + dec_ms, wave, vol, att_ms, send, det, pan, sweep, rsend, drv);
    return sy_hid_next;
}
static uint32_t sfx_hold(int32_t note, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t dec_ms, uint32_t sus,
                         uint32_t rel_ms, uint32_t send, int32_t det, int32_t pan, uint32_t rsend, uint32_t drv)
{
    return sfx_hold_fx(note, 0, wave, vol, att_ms, dec_ms, sus, rel_ms, send, det, pan, 0, rsend, drv);
}
static void sy_q_let_go(uint32_t h, uint32_t delay_ms)
{
    uint32_t w = sy_qw;
    sy_ev_t *e;
    if (w - sy_qr >= SY_QN) { SY_DROP(); return; }   /* (full: the held notes' own end, sfx_release_all at a scene's change) */
    e = &sy_q[w % SY_QN];
    e->at = sy_t + delay_ms * 441u / 10u; e->kind = 1; e->hid = (uint16_t)h;
    sy_qw = w + 1u;
}
static void sfx_release(uint32_t h) { if (h) sy_q_let_go(h, 0); }   /* let held note h go */
static void sfx_release_in(uint32_t h, uint32_t delay_ms) { if (h) sy_q_let_go(h, delay_ms); }   /* ... delay_ms from now */
static void sfx_release_all(void) { sy_q_let_go(0, 0); }            /* let every held note go */
static void sfx_ex(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms,
                   uint32_t send, int32_t det, int32_t pan, uint32_t sweep)
{
    sfx_fx(note, delay_ms, dur_ms, wave, vol, att_ms, send, det, pan, sweep, 0, 0);
}
static void sfx(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t send)
{
    sfx_ex(note, delay_ms, dur_ms, wave, vol, att_ms, send, 0, 0, 0);
}
/* in the interrupt: a note now */
static void sy_now_fx(int32_t note, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t send, int32_t det, int32_t pan,
                      uint32_t sweep, uint32_t rsend, uint32_t drv)
{
    sy_ev_t e;
    e.at = 0; e.note = (int8_t)iclamp(note, 0, 127); e.det = (int8_t)det; e.pan = (int8_t)pan;
    e.vol = (uint16_t)((((vol * (uint32_t)sy_music) >> 8) * sy_mxg[MXC_JUKE]) >> 8);   /* (the SOUND MIXER's JUKEBOX) */ e.att_ms = (uint16_t)att_ms; e.dur_ms = (uint16_t)dur_ms;
    e.wave = (uint8_t)wave; e.send = (uint8_t)send; e.sweep = (uint16_t)sweep; e.rsend = (uint8_t)rsend; e.drv = (uint8_t)drv;
    e.fmode = 0; e.gl = 0; e.glms8 = 0; e.kind = 0; e.hid = 0;
    sy_mv_set(&e.mv, &sy_mv_irq); sy_mv_clear(&sy_mv_irq); sy_tm_set(&e.tm, &sy_tm_irq); sy_tm_clear(&sy_tm_irq);
    e.bus = sy_bus_irq; sy_bus_irq = 0; e.who = 0;
    if (e.vol) sy_start(&e);
}
static void sy_now(int32_t note, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t send, int32_t det, int32_t pan, uint32_t sweep)
{
    sy_now_fx(note, dur_ms, wave, vol, att_ms, send, det, pan, sweep, 0, 0);
}
/* in the interrupt (a tune): a held note now, as sfx_hold; sy_let_go(the handle) lets it go. 0: nothing sounds.
   sy_sweep_irq: the next one's sweep, as sfx_hold_fx has it (the ADVANCED recording's KIT; then 0 again) */
static uint16_t sy_irq_hid = 0x7FFFu, sy_sweep_irq;
static uint32_t sy_now_hold(int32_t note, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t dec_ms, uint32_t sus, uint32_t rel_ms,
                            uint32_t send, int32_t det, int32_t pan, uint32_t rsend, uint32_t drv)
{
    sy_ev_t e;
    e.at = 0; e.note = (int8_t)iclamp(note, 0, 127); e.det = (int8_t)det; e.pan = (int8_t)pan;
    e.vol = (uint16_t)((((vol * (uint32_t)sy_music) >> 8) * sy_mxg[MXC_JUKE]) >> 8);   /* (the SOUND MIXER's JUKEBOX) */ e.att_ms = (uint16_t)att_ms; e.dur_ms = (uint16_t)(att_ms + dec_ms);
    e.wave = (uint8_t)wave; e.send = (uint8_t)send; e.sweep = sy_sweep_irq; sy_sweep_irq = 0; e.rsend = (uint8_t)rsend; e.drv = (uint8_t)drv;
    e.fmode = 0; e.gl = 0; e.glms8 = 0; e.kind = 0;
    sy_mv_set(&e.mv, &sy_mv_irq); sy_mv_clear(&sy_mv_irq); sy_tm_set(&e.tm, &sy_tm_irq); sy_tm_clear(&sy_tm_irq);
    e.bus = sy_bus_irq; sy_bus_irq = 0; e.who = 0;
    if (!e.vol) return 0;
    if (++sy_irq_hid < 0x8000u) sy_irq_hid = 0x8000u;
    e.hid = sy_irq_hid; e.sus = (uint8_t)(sus > 255u ? 255u : sus); e.rel_ms = (uint16_t)(rel_ms > 60000u ? 60000u : rel_ms);
    sy_start(&e);
    return e.hid;
}

/* the sine of a phase (the whole of uint32 is one cycle), about 32767 sin, never past +-32767: a fifth-order
   polynomial on the quarter wave, sin(pi/2 x) ~= x (a - x^2 (b - x^2 c)) for x = t / 32768 (15 bits of phase inside
   the quarter; the second and fourth quarters run it backwards, the second half is the first negated). The three
   constants, Q16: a 102909, b 42083, c 4714. Exactly pi/2, pi - 5/2 and pi/2 - 3/2 (a 102944, b 42047, c 4640) make
   the top exactly 1 with no slope, but the curve is then out by up to 13 in 32767; these, each moved a little and
   found by trying every one of the quarter's 32769 values (docs/reports/own-sine), are out by at most 3 (1.5 RMS),
   and the top, a hair over 32767, is held there. Four multiplies, unsigned (t * v, the largest, is under 2^32) */
static inline int32_t sy_sine(uint32_t ph)
{
    uint32_t q = ph >> 30, t = (ph >> 15) & 0x7FFFu, x2, u, v, y;
    if (q & 1u) t = 32768u - t;
    x2 = (t * t + 8192u) >> 14;                  /* x^2, Q16 */
    u = 42083u - ((x2 * 4714u) >> 16);           /* b - x^2 c */
    v = 102909u - ((x2 * u) >> 16);              /* a - x^2 (b - x^2 c) */
    y = (t * v + 32768u) >> 16;
    if (y > 32767u) y = 32767u;
    return q & 2u ? -(int32_t)y : (int32_t)y;
}

/* the song's EFFECT on its bus, a block (32 frames, left and right): its notes as the EFFECT has them, into the mix;
   VAST sends them on into the reverb too (rvb, mono) */
static int32_t sy_ed_read(const int16_t *d, int32_t back_q8)   /* the delay, back_q8 / 256 samples ago, between two */
{
    int32_t bi = back_q8 >> 8, fr = back_q8 & 255;
    int32_t a = d[(sy_edw - (uint32_t)bi) & (SY_EDN - 1u)], b = d[(sy_edw - (uint32_t)bi - 1u) & (SY_EDN - 1u)];
    return a + (((b - a) * fr) >> 8);
}
static void sy_efx_kind(uint32_t kind, int32_t *fxm, int32_t *mix, int32_t *rvb, int32_t *snd);
static const uint16_t SY_EL_W[9] = {0, 10, 24, 42, 64, 92, 128, 180, 256};
static const uint16_t SY_EL_MK[EF_N][9] = {   /* (measured with tests/efx_level.py, F8 stage 0: levels 1-7 within 1 dB of the
                                                    notes without the EFFECT, leaning the way 8 does; 8 itself never scaled.
                                                    NONE and PING-PONG never mix here) */
    {256, 256, 256, 256, 256, 256, 256, 256, 256}, {256, 260, 264, 270, 275, 280, 284, 270, 256},   /* NONE, FLANGE */
    {256, 259, 263, 267, 273, 277, 280, 272, 256}, {256, 259, 262, 267, 272, 275, 275, 269, 256},   /* CHORUS, PHASER */
    {256, 256, 256, 256, 256, 256, 256, 256, 256}, {256, 264, 274, 289, 302, 316, 325, 316, 256},   /* PING-PONG, TAPE */
    {256, 256, 257, 257, 257, 258, 258, 257, 256}, {256, 259, 263, 268, 270, 274, 276, 270, 256},   /* CRUSH, SWEEP */
    {256, 256, 257, 257, 257, 257, 258, 257, 256}, {256, 256, 257, 257, 257, 258, 258, 258, 256},   /* PUMP, VAST */
    {256, 256, 255, 255, 255, 266, 283, 310, 256}, {256, 264, 264, 265, 265, 265, 264, 262, 256},   /* RESONATE, SHIMMER */
    {256, 257, 260, 262, 264, 262, 252, 235, 256}, {256, 259, 253, 262, 261, 260, 259, 267, 256},   /* GRAINS, REPEAT */
};
static void sy_cham(uint32_t kind, uint32_t lv, int32_t *fxm, int32_t *mix, int32_t *rvb, int32_t *snd);
static int32_t sy_est2[2][10];                   /* (stage 7) the second chamber's own small state, swapped in while it runs */
static uint32_t sy_eph_2, sy_eph2_2;
static uint8_t sy_efx2_was = EF_NONE;
static void sy_cham_swap(void)
{
    uint32_t i, t;
    for (i = 0; i < 20u; i++) { int32_t x = (&sy_est[0][0])[i]; (&sy_est[0][0])[i] = (&sy_est2[0][0])[i]; (&sy_est2[0][0])[i] = x; }
    t = sy_eph; sy_eph = sy_eph_2; sy_eph_2 = t; t = sy_eph2; sy_eph2 = sy_eph2_2; sy_eph2_2 = t;
}
static void sy_efx_block(int32_t *fxm, int32_t *mix, int32_t *rvb, int32_t *snd)
{
    uint32_t kind = sy_efx, k2 = sy_efx2, i, c;
    if (sy_efx_room(kind) & sy_efx_room(k2)) k2 = EF_NONE;   /* (never two on one memory: the second waits) */
    if (kind != sy_efx_was || k2 != sy_efx2_was) {   /* (another EFFECT in either chamber: what they held let go of, every place reset) */
        for (c = 0; c < 2u; c++) { for (i = 0; i < SY_EDN; i++) sy_ed[c][i] = 0; for (i = 0; i < 10u; i++) sy_est[c][i] = sy_est2[c][i] = 0; }
        sy_edw = 0;                              /* (SHIMMER counts it on unmasked; FLANGE CHORUS TAPE write at it first) */
        if (kind == EF_REPEAT || sy_efx_was == EF_REPEAT || k2 == EF_REPEAT || sy_efx2_was == EF_REPEAT)   /* (REPEAT's catch, past the echo's half: gone) */
            for (i = SY_DLN / 2u; i < SY_DLN; i++) sy_dl[i] = 0;
#ifdef DINGHY_HOST
        if (k2 != sy_efx2_was) printf("%6u ms  sound: the song's second chamber now %u\n", fm1_ms, (unsigned)k2);
        if (kind != sy_efx_was) printf("%6u ms  sound: the song's effect now %u\n", fm1_ms, (unsigned)kind);
#endif
        sy_efx_was = (uint8_t)kind; sy_efx2_was = (uint8_t)k2;
    }
    if (k2 == EF_NONE) { sy_cham(kind, sy_efx_lvl, fxm, mix, rvb, snd); return; }   /* (one chamber: as it always was) */
    {
        int32_t mid[64];
        for (i = 0; i < 64u; i++) mid[i] = 0;
        sy_cham(kind, sy_efx_lvl, fxm, mid, rvb, snd);   /* chamber 1 into chamber 2 */
        sy_cham_swap(); sy_cham(k2, sy_efx2_lvl, mid, mix, rvb, snd); sy_cham_swap();
    }
}
static void sy_cham(uint32_t kind, uint32_t lv, int32_t *fxm, int32_t *mix, int32_t *rvb, int32_t *snd)
{
    uint32_t i, c;
    if (lv >= 8u || kind == EF_NONE || kind == EF_PINGPONG) { sy_efx_kind(kind, fxm, mix, rvb, snd); return; }   /* (as it was;
                                                    PING-PONG's level is the echo's, below) */
    if (!lv) { for (i = 0; i < 64u; i++) mix[i] += fxm[i]; return; }   /* (0: the notes straight on) */
    {
        int32_t wm[64], wr[32], ws[32], w = SY_EL_W[lv], dr = 256 - w, mk = SY_EL_MK[kind][lv];
        for (i = 0; i < 64u; i++) wm[i] = 0;
        for (i = 0; i < 32u; i++) wr[i] = ws[i] = 0;
        sy_efx_kind(kind, fxm, wm, wr, ws);
        w = w * mk >> 8; dr = dr * mk >> 8;
        for (i = 0; i < 64u; i++) mix[i] += (fxm[i] * dr + wm[i] * w) >> 8;
        for (c = 0; c < 32u; c++) { rvb[c] += (wr[c] * w) >> 8; snd[c] += (ws[c] * w) >> 8; }
    }
}
static void sy_efx_kind(uint32_t kind, int32_t *fxm, int32_t *mix, int32_t *rvb, int32_t *snd)
{
    uint32_t i, c;
    switch (kind) {
    case EF_FLANGE: case EF_CHORUS: case EF_TAPE: {
        int32_t dq[2], fb = kind == EF_FLANGE ? 140 : 0;
        if (kind == EF_FLANGE) {                 /* 0.2 Hz, 0.5 to 4.7 ms, the two sides opposite */
            sy_eph += 623322u;
            dq[0] = (115 << 8) + sy_sine(sy_eph) * 92 / 128; dq[1] = (115 << 8) + sy_sine(sy_eph + 0x80000000u) * 92 / 128;
        } else if (kind == EF_CHORUS) {          /* 0.9 Hz, 9 to 17 ms, a quarter turn apart */
            sy_eph += 2804949u;
            dq[0] = (573 << 8) + sy_sine(sy_eph) * 176 / 128; dq[1] = (573 << 8) + sy_sine(sy_eph + 0x40000000u) * 176 / 128;
        } else {                                 /* TAPE: wow 0.6 Hz and flutter 7 Hz round 6 ms, the same both sides */
            sy_eph += 1869966u; sy_eph2 += 21816270u;
            dq[0] = dq[1] = (265 << 8) + sy_sine(sy_eph) * 55 / 128 + sy_sine(sy_eph2) * 6 / 128;
        }
        for (i = 0; i < 32u; i++) {
            for (c = 0; c < 2u; c++) {
                int32_t x = fxm[2u * i + c], wet = sy_ed_read(sy_ed[c], dq[c]), y;
                sy_ed[c][sy_edw] = (int16_t)iclamp(x + ((wet * fb) >> 8), -32000, 32000);
                if (kind == EF_TAPE) {           /* all wet, the highs a little worn */
                    sy_est[c][0] += ((wet - sy_est[c][0]) * 22000) >> 15;
                    y = sy_est[c][0];
                } else y = ((x + wet) * 3) >> 2;
                mix[2u * i + c] += y;
            }
            sy_edw = (sy_edw + 1u) & (SY_EDN - 1u);
        }
        return;
    }
    case EF_PHASER: {                            /* four all-pass stages each side, swept 0.35 Hz, fed back a little */
        int32_t am[2];
        sy_eph += 1090813u;
        /* (each stage y = a (x - y') + x', a = -c: its turn of phase at about 300 Hz for c 0.96, 3 kHz for c 0.64) */
        am[0] = -(21000 + (((sy_sine(sy_eph) + 32768) * 10400) >> 16));
        am[1] = -(21000 + (((sy_sine(sy_eph + 0x40000000u) + 32768) * 10400) >> 16));
        for (i = 0; i < 32u; i++)
            for (c = 0; c < 2u; c++) {
                int32_t *s_ = sy_est[c], x = fxm[2u * i + c], y = x + ((s_[8] * 115) >> 8), j;
                for (j = 0; j < 4; j++) {        /* y = a (x - y') + x' */
                    int32_t o = ((am[c] * (y - s_[2 * j + 1])) >> 15) + s_[2 * j];
                    s_[2 * j] = y; s_[2 * j + 1] = o = iclamp(o, -60000, 60000); y = o;
                }
                s_[8] = y;
                mix[2u * i + c] += ((x + y) * 5) >> 3;   /* (back to about the note's own level) */
            }
        return;
    }
    case EF_CRUSH:                               /* every fourth sample held, in steps of 256 (a song's notes are a few
                                                    thousand: a handful of steps each, rough but there) */
        for (i = 0; i < 32u; i++)
            for (c = 0; c < 2u; c++) {
                if (!(i & 3u)) sy_est[c][0] = (fxm[2u * i + c] + 128) & ~0xFF;
                mix[2u * i + c] += sy_est[c][0];
            }
        return;
    case EF_SWEEP: {                             /* a resonant low-pass opening and closing once a bar, with the clock */
        uint32_t bp = ((tr_tick % TICKS_BAR) << 24) / TICKS_BAR << 8;
        int32_t cn = (50 << 8) + ((32768 - sy_sine(bp + 0x40000000u)) * 54 >> 8), ff;
        ff = (int32_t)(((uint64_t)sy_inc(cn >> 8, ((cn & 255) * 100) >> 8) * 205887u) >> 32);
        if (ff > 24000) ff = 24000;
        for (i = 0; i < 32u; i++)
            for (c = 0; c < 2u; c++) {
                int32_t *s_ = sy_est[c], x = fxm[2u * i + c];
                s_[0] += (ff * s_[1]) >> 15; s_[0] = iclamp(s_[0], -60000, 60000);
                s_[1] += (int32_t)(((int64_t)ff * (x - s_[0] - ((20500 * s_[1]) >> 15))) >> 15); s_[1] = iclamp(s_[1], -60000, 60000);
                mix[2u * i + c] += s_[0];
            }
        return;
    }
    case EF_PUMP: {                              /* down to a quarter on each beat, back up over its first 40 ticks */
        uint32_t bt = tr_tick % TICKS_BEAT;
        int32_t want = 8192 + 24576 * (int32_t)imin((int32_t)bt, 40) / 40, g;
        if (bt < 2u) sy_est[0][0] = want;        /* (the beat: down at once) */
        sy_est[0][0] += (want - sy_est[0][0]) >> 2;
        g = sy_est[0][0];
        for (i = 0; i < 64u; i++) mix[i] += (int32_t)(((int64_t)fxm[i] * g) >> 15);
        return;
    }
    case EF_VAST: {                              /* the notes as they are, and into a reverb that barely dies (take_bus) */
        int32_t any = 0;
        for (i = 0; i < 32u; i++) {
            int32_t m = (fxm[2u * i] + fxm[2u * i + 1u]) >> 3;
            rvb[i] += m; any |= m;
            mix[2u * i] += fxm[2u * i]; mix[2u * i + 1u] += fxm[2u * i + 1u];
        }
        if (any) sy_rv_live = sy_rv_hold;
        return;
    }
    case EF_RESON: {                             /* RESONATE: four tuned strings each side ringing with the song's notes, in its
                                                    key (C major pentatonic): left C4 G4 D5 A5, right E4 C5 G5 E6; Q 160 */
        /* (each a state-variable band-pass, f = 2 sin(pi fc / 44100) in Q15; its state 16 times over, for the low ones'
           sake; its input scaled by 1/Q so it rings back at about the note's own level) */
        static const int32_t F[2][4] = {{1221, 1830, 2741, 4106}, {1539, 2442, 3658, 6147}};
        for (i = 0; i < 32u; i++)
            for (c = 0; c < 2u; c++) {
                int32_t *s_ = sy_est[c], x = fxm[2u * i + c], xi = (x * 205) >> 11, sum = 0, j;
                for (j = 0; j < 4; j++) {
                    int32_t lp = s_[2 * j], bp = s_[2 * j + 1];
                    lp += (int32_t)(((int64_t)F[c][j] * bp) >> 15); lp = iclamp(lp, -2000000, 2000000);
                    bp += (int32_t)(((int64_t)F[c][j] * (xi - lp - ((205 * bp) >> 15))) >> 15); bp = iclamp(bp, -2000000, 2000000);
                    s_[2 * j] = lp; s_[2 * j + 1] = bp; sum += bp;
                }
                mix[2u * i + c] += (x >> 1) + ((sum * 3) >> 6);
            }
        return;
    }
    case EF_SHIMMER: {                           /* SHIMMER: the notes, and an octave up of them (and of that, fed back: two,
                                                    three octaves) into the reverb, which rings long (take_bus) */
        /* (one delay of 2048 for both sides, read twice as fast as written by two heads half of it apart, each faded out
           where it jumps) */
        int16_t *d = &sy_ed[0][0];
        int32_t any = 0;
        for (i = 0; i < 32u; i++) {
            uint32_t w = sy_edw & 2047u, o1 = 2047u - (sy_eph & 2047u), o2 = (o1 + 1024u) & 2047u;
            int32_t x = (fxm[2u * i] + fxm[2u * i + 1u]) >> 1, w1 = o1 < 1024u ? (int32_t)o1 : (int32_t)(2047u - o1), y;
            y = (d[(w - o1) & 2047u] * w1 + d[(w - o2) & 2047u] * (1023 - w1)) >> 10;
            d[w] = (int16_t)iclamp(x + ((y * 115) >> 8), -32000, 32000);
            sy_edw++; sy_eph++;
            rvb[i] += y >> 2; any |= y;
            mix[2u * i] += fxm[2u * i] + (y >> 3); mix[2u * i + 1u] += fxm[2u * i + 1u] + (y >> 3);
        }
        if (any) sy_rv_live = sy_rv_hold;
        return;
    }
    case EF_GRAINS: {                            /* GRAINS: the notes, and into the echo; and three grains at a time out of the
                                                    echo's memory, 93 ms each from somewhere a tenth of a second to its whole
                                                    length back, at the note's pitch, an octave up or an octave down, each
                                                    to its own side */
        int32_t *g = &sy_est[0][0];              /* (each grain: [0] where it reads, sy_dl Q8; [1] how fast, Q8 of a half-rate
                                                    sample a frame; [2] its age in frames; [3] its side, 0 left..256 right;
                                                    [4] on. [15]: started) */
        uint32_t len = sy_echo_len, k;
        if (!g[15]) { for (k = 0; k < 3u; k++) g[5u * k + 2u] = 4096 - (int32_t)k * 1365; g[15] = 1; }
        for (i = 0; i < 32u; i++) {
            int32_t l = 0, r = 0;
            snd[i] += (fxm[2u * i] + fxm[2u * i + 1u]) >> 2;
            mix[2u * i] += (fxm[2u * i] * 3) >> 2; mix[2u * i + 1u] += (fxm[2u * i + 1u] * 3) >> 2;
            for (k = 0; k < 3u; k++) {
                int32_t *q = g + 5u * k, a, b, v, wn;
                uint32_t at;
                if (q[2] >= 4096) {              /* (a new grain) */
                    static const uint8_t RATE[4] = {128, 255, 255, 64};
                    uint32_t back;
                    sy_eph2 ^= sy_eph2 << 13; sy_eph2 ^= sy_eph2 >> 17; sy_eph2 ^= sy_eph2 << 5;
                    if (!sy_eph2) sy_eph2 = 0x9E3779B9u;
                    back = len > 4400u ? 2600u + (sy_eph2 >> 8) % (len - 3800u) : len / 2u;
                    q[0] = (int32_t)(((sy_dlw + len - back) % len) << 8);
                    q[1] = RATE[sy_eph2 & 3u]; q[3] = (int32_t)((sy_eph2 >> 2) & 255u); q[2] = 0; q[4] = 1;
                }
                at = (uint32_t)q[0] >> 8;
                if (at >= len) at %= len;        /* (the echo made shorter meanwhile) */
                a = sy_dl[at]; b = sy_dl[at + 1u < len ? at + 1u : 0u];
                v = a + (((b - a) * (q[0] & 255)) >> 8);
                wn = q[2] < 2048 ? q[2] : 4096 - q[2];
                v = q[4] ? (v * wn) >> 11 : 0;
                l += (v * (256 - q[3])) >> 8; r += (v * q[3]) >> 8;
                at = (((uint32_t)q[0] & 255u) + (at << 8) + (uint32_t)q[1]);
                if ((at >> 8) >= len) at -= len << 8;
                q[0] = (int32_t)at;
                q[2]++;
            }
            mix[2u * i] += (l * 3) >> 1; mix[2u * i + 1u] += (r * 3) >> 1;
        }
        return;
    }
    case EF_REPEAT: {                            /* REPEAT: the first sixteenth of every second bar's last beat caught, and
                                                    played three more times over the rest of that beat, each softer, the
                                                    notes themselves silent meanwhile. The catch kept at half rate in the
                                                    echo's second half (take_bus keeps the echo within the first) */
        int16_t *buf = sy_dl + SY_DLN / 2u;
        int32_t *s_ = sy_est[0];                 /* ([0] 0 through, 1 catching, 2 repeating; [1] caught; [2] its length,
                                                    half-rate; [3] where it plays, frames; [4] which time; [5] the odd
                                                    frame's sample) */
        uint32_t pos = tr_tick % (2u * TICKS_BAR), last = 2u * TICKS_BAR - TICKS_BEAT;
        static const int32_t G[4] = {256, 200, 156, 120};
        if (sy_echo_len > SY_DLN / 2u) { for (i = 0; i < 64u; i++) mix[i] += fxm[i]; return; }   /* (no room) */
        if (s_[0] == 0 && pos >= last && pos < last + TICKS_STEP) {
            s_[0] = 1; s_[1] = 0;
            s_[2] = (int32_t)imin((int32_t)((330750u << 8) / imax((int32_t)tr_bpm_q8, 40 << 8)), (int32_t)(SY_DLN / 2u));
        }
        if (s_[0] == 2 && pos < last) {          /* (the beat over) */
            s_[0] = 0;
#ifdef DINGHY_HOST
            printf("%6u ms  sound: REPEAT done, %d times and %d frames\n", fm1_ms, (int)s_[4], (int)s_[3]);
#endif
        }
        for (i = 0; i < 32u; i++) {
            int32_t x = (fxm[2u * i] + fxm[2u * i + 1u]) >> 1;
            if (s_[0] != 2) {
                mix[2u * i] += fxm[2u * i]; mix[2u * i + 1u] += fxm[2u * i + 1u];
                if (s_[0] == 1) {
                    if (!(i & 1u)) s_[5] = x;
                    else {
                        buf[s_[1]++] = (int16_t)iclamp((s_[5] + x) >> 1, -32000, 32000);
                        if (s_[1] >= s_[2]) {
                            s_[0] = 2; s_[3] = 0; s_[4] = 0;
#ifdef DINGHY_HOST
                            printf("%6u ms  sound: REPEAT from here, %d samples\n", fm1_ms, (int)(2 * s_[2]));
#endif
                        }
                    }
                }
            } else {
                int32_t n2 = 2 * s_[2], at = s_[3] >> 1, v, e;
                v = buf[at];
                if (s_[3] & 1) v = (v + buf[at + 1 < s_[2] ? at + 1 : at]) >> 1;
                e = imin(imin(s_[3], n2 - s_[3]), 64);
                v = (v * G[imin(s_[4], 3)] >> 8) * e >> 6;
                mix[2u * i] += v; mix[2u * i + 1u] += v;
                if (++s_[3] >= n2) { s_[3] = 0; s_[4]++; }
            }
        }
        return;
    }
    default:                                     /* none (and PING-PONG, the echo's own): straight on */
        for (i = 0; i < 64u; i++) mix[i] += fxm[i];
        return;
    }
}

static void mus_tick(uint32_t tick);             /* ac_music.h: the tunes */

#define SY_LIM_AT 30000                         /* the limiter's ceiling, after the knee (the platform clips at 32767) */
static int32_t sy_lim = 32768;                   /* its gain now, Q15 (32768: nothing done) */
static volatile int32_t sy_lim_min = 32768;      /* the lowest it has been (the FM-1's ABOUT page; tests) */
/* the sound's share of the FM-1's time, in tenths of a percent of the time a block has (fm_arcave.c measures it on
   the FM-1; 0 where nothing measures it: the host, the browser) */
static volatile uint32_t sy_load, sy_load_pk;
/* (2026-11-30, Ben: "Yes, reset it") the crystal's colour follows the most of the last moments, not of all time since
   power-on: two windows of SY_RC_MS (this one and the one before), so a spike is gone 1.5 to 3 s after it; both emptied
   as a song starts (sy_load_reset). sy_load_pk stays the most since power-on (the ABOUT page) */
#define SY_RC_MS 1500u
static volatile uint32_t sy_rc[2], sy_rc_ms;
static volatile uint32_t sy_load_last;           /* (the interrupt) the last block's share (the MUTABLE engine's guard) */
static void sy_load_note(uint32_t pm, uint32_t ms)    /* (the interrupt: one block's share, at fm1_ms) */
{
    sy_load_last = pm;
    sy_load = sy_load ? (sy_load * 7u + pm) / 8u : pm;
    if (ms <= 2000u) return;                     /* (not the start-up's first blocks) */
    if (pm > sy_load_pk) sy_load_pk = pm;
    if (pm > sy_lg.s) {                          /* (the LOG: the busiest callback since the main loop last looked) */
        uint32_t v, k;
        uint8_t nv[4] = {0, 0, 0, 0};
        for (v = 0; v < SY_NV; v++) { k = sy_v[v].who; if (sy_v[v].on && k >= 1u && k <= 4u) nv[k - 1u]++; }
        sy_lg.s = (uint16_t)pm; sy_lg.c = (uint16_t)sy_lg_c; sy_lg.w = (uint16_t)sy_lg_w;
        sy_lg.on = (uint8_t)sy_dv_on; sy_lg.mv = (uint8_t)sy_dv_mv; sy_lg.c2 = (uint8_t)sy_dv_c2v; sy_lg.q = sy_c2_q; sy_lg.qm = (uint8_t)(32u - sy_c1_q);
        for (k = 0; k < 4u; k++) sy_lg.nv[k] = nv[k];
    }
    if (ms - sy_rc_ms >= SY_RC_MS) {
        sy_rc[1] = ms - sy_rc_ms >= 2u * SY_RC_MS ? 0u : sy_rc[0];
        sy_rc[0] = 0; sy_rc_ms = ms;
    }
    if (pm > sy_rc[0]) sy_rc[0] = pm;
}
static uint32_t sy_load_recent(void) { uint32_t a = sy_rc[0], b = sy_rc[1]; return a > b ? a : b; }
static void sy_load_reset(void) { sy_rc[0] = 0; sy_rc[1] = 0; }   /* (the main loop: a song starts) */
static uint8_t dev_bar = 0;                      /* (the DEV page, ac_menu.h; off at start since 2026-12-14: Ben wants the names) S and C in the top bar in place of
                                                    their names (ac_room.h rm_head) */
/* (the DEV page and the top bar) numbers into text */
static char *dev_n(char *b, uint32_t v)          /* a number, to 999 */
{
    if (v > 999u) v = 999u;
    if (v >= 100u) *b++ = (char)('0' + v / 100u);
    if (v >= 10u) *b++ = (char)('0' + v / 10u % 10u);
    *b++ = (char)('0' + v % 10u);
    return b;
}
static char *dev_s(char *b, const char *s) { while (*s) *b++ = *s++; return b; }
static char *dev_pair(char *b, const char *lab, uint32_t now, uint32_t most, int pc)   /* LAB n/m(%) */
{
    b = dev_s(b, lab); b = dev_n(b, now); *b++ = '/'; b = dev_n(b, most);
    if (pc) *b++ = '%';
    return b;
}
#define DEV_PC(x) (((uint32_t)(x) + 5u) / 10u)
static void sy_dev_reset(void)                   /* (the DEV page: the most of each measure back to 0) */
{
    uint32_t k;
    sy_load_pk = 0; sy_c1_pk = 0; sy_dv_on_pk = 0; sy_dv_late = 0; sy_dv_fade = 0;
    for (k = 0; k < SY_PF_N; k++) sy_pf_pk[k] = 0;
}

static uint32_t sy_noise = 0xACE1ACE1u;
static uint32_t sy_dph[3], sy_lfo;
static int32_t sy_rlp, sy_rlp2, sy_hat_z;

/* (the interrupt, MUTABLE) the FM-1 nearly out of time: the last block took more than SY_MV_SHED of the time a block has.
   The quietest note an engine slot is making goes on in its own FM-ARCAVE wave from this block (its sound changes, the
   sound never stops), one note a block until there is time again. The constant sound first (Ben, 2026-12-08) */
#ifndef SY_MV_SHED
#define SY_MV_SHED 900u
#endif
#ifdef DINGHY_HOST
static uint32_t host_mv_shed;                    /* (tests) notes given back to their own wave */
#endif
static void sy_mv_guard(void)
{
    uint32_t s, low_s = 255u, n = sy_mv_n;
    int32_t low = 0x7FFFFFFF;
#ifdef AC_TEST_MVSHED
    sy_load_last = (fm1_ms / 1000u) % 4u == 3u ? 1000u : 0u;   /* (tests: MVSHED=1, every fourth second the FM-1 out of time) */
#endif
    if (!n || sy_load_last <= SY_MV_SHED) return;
    for (s = 0; s < n; s++) {
        uint32_t o = sy_mv_own[s];
        sy_voice_t *q = o ? &sy_v[o - 1u] : 0;
        int32_t a;
        if (!q || !q->on || q->mvs != s + 1u) continue;
        a = q->stage == 0u ? q->vol : q->amp;
        if (a < low) { low = a; low_s = s; }
    }
    if (low_s == 255u) return;
    sy_v[sy_mv_own[low_s] - 1u].mvs = 0; sy_v[sy_mv_own[low_s] - 1u].mvw = 0; sy_mv_own[low_s] = 0;
    sy_load_last = 0;                            /* (one a block: the next block's share decides again) */
#ifdef DINGHY_HOST
    host_mv_shed++;
#endif
#ifdef AC_TEST_MUTABLE
    printf("%6u ms  mutable: out of time, slot %u back to its own wave\n", fm1_ms, (unsigned)low_s);
#endif
}
/* (2026-12-14, Ben: "more optimization should be done in order to have more notes playing together") a voice ends
   when its envelope falls under SY_END: an own-wave note at -72 dB of full as ever, a MUTABLE note at -54 dB. Under the
   others nothing that quiet is heard, and each MUTABLE tail costs a whole engine note to make: a long release frees
   its slot about a quarter sooner */
#ifndef SY_MV_END
#define SY_MV_END 16384
#endif
#define SY_END(o) ((o)->mvs ? SY_MV_END : 2048)
/* one voice's block (its envelope, its movement, its wave or its engine slot's, its filter, into the busses): the first
   core's, or (2026-12-14, round 2) the second core's for the voices it is given (sy_c2_job). Each core its own noise */
static void sy_vrun(sy_voice_t *o, uint32_t v, int32_t *mix, int32_t *fxm, int32_t *snd, int32_t *rvb, uint32_t *nzp, int32_t *hzp, uint32_t c2)
{
    uint32_t i;
        uint32_t ph, inc, pw = 0x80000000u, tk0 = 0, tk1 = 0, tk2 = 0, mi[6];
        int32_t *mx = o->bus ? fxm : mix;
        int32_t a, gl, gr, sd, rs, dr, ff = 0, fq = 0, flp = 0, fbp = 0, mvl = 0, sqdc = 0, mv = 0, fgl = 0, fgr = 0, te = 0;
        int32_t mvb[32], *mvp = 0;           /* (MUTABLE) the slot's block of the wave, or 0: the voice's own */
            if (!o->on) return;
        if (o->mvs && o->mvw) {              /* (its slot's first block not made yet: it waits) */
            if (!sy_c1 || o->mvw == 2u) o->mvw = 0; else return;   /* (2: its note's beginning went in the job taken
                                                back; no slots: on in its own wave, below) */
        }
        if (o->stage == 0u) { o->amp += o->att; if (o->amp >= o->vol) { o->amp = o->vol; o->stage = o->hid ? 3u : 1u; } }
        else if (o->stage == 1u) { o->amp = (int32_t)(((int64_t)o->amp * o->dec) >> 16); if (o->amp < SY_END(o)) { o->on = 0; return; } }
        else if (o->stage == 3u) {           /* held: falling to sus, then staying */
            o->amp = o->sus + (int32_t)(((int64_t)(o->amp - o->sus) * o->dec) >> 16);
            if (o->amp < SY_END(o)) { o->on = 0; return; }
        } else { o->amp = (int32_t)(((int64_t)o->amp * o->rel) >> 16); if (o->amp < SY_END(o)) { o->on = 0; return; } }
        if (o->sweep != 65536u) {
            o->inc = (uint32_t)(((uint64_t)o->inc * o->sweep) >> 16);
            if (o->swn && --o->swn == 0u) { o->inc = o->inc_to; o->sweep = 65536u; }
        }
        if (o->vib | o->trem | o->filt | o->pwm) {   /* movement: its wave, once a block, faded in after its wait */
            if (o->mdel) o->mdel--;
            else if (o->mg < 65536) o->mg = imin(o->mg + 160, 65536);
            o->mph += o->minc;
            mvl = (int32_t)(((int64_t)sy_sine(o->mph) * o->mg) >> 16);   /* about +-32767 at full */
            mv = !o->mdel;
        }
        if (o->fmode) {                      /* the filter's cutoff, once a block */
            int32_t c = o->fcut + o->fenv + ((o->filt * mvl) >> 7);
            o->fenv = (int32_t)(((int64_t)o->fenv * o->fdec) >> 16);
            ff = (int32_t)(((uint64_t)sy_inc(c >> 8, ((c & 255) * 100) >> 8) * 205887u) >> 32);
            if (ff > 24000) ff = 24000;
            fq = o->fq; flp = o->lp; fbp = o->bp;
        }
        ph = o->ph; inc = o->inc; a = o->amp >> 8; gl = o->gl; gr = o->gr; sd = o->send; rs = o->rs; dr = o->dr;
        if (o->bus && o->bus < 8u) {         /* (stage 7) a send of some eighths: that much to the chambers, the rest straight on */
            fgl = (gl * o->bus) >> 3; fgr = (gr * o->bus) >> 3; gl -= fgl; gr -= fgr; mx = mix;
        }
        if (mv) {
            if (o->vib) inc = (uint32_t)((int64_t)inc + (((int64_t)inc * (((int64_t)o->vib * mvl * 38789) >> 15)) >> 26));
            if (o->trem) a -= (int32_t)(((int64_t)a * o->trem * (mvl + (o->mg >> 1))) >> 24);   /* (down by trem at the wave's crest) */
            if (o->pwm) {                    /* the width swayed; what that moves off zero taken back out */
                int32_t off = o->pwm * mvl * 230;
                pw = 0x80000000u + (uint32_t)off;
                sqdc = (int32_t)(((int64_t)off * 14000) >> 31);
            }
        }
        if (rs) sy_rv_live = sy_rv_hold;     /* (three seconds after its last note, longer for a long reverb) */
        if (o->wave >= W_FM) {               /* the TONE now (movement's filter depth sways it, with no filter on) */
            o->tm = o->tmt + (int32_t)(((int64_t)(o->tm - o->tmt) * o->tdec) >> 16);
            te = (o->tm >> 8) + (o->fmode ? 0 : ((o->filt * mvl) >> 13));
            te = iclamp(te, 0, 255);
            switch (o->wave) {
            case W_FM: case W_RING: tk1 = (uint32_t)(((uint64_t)inc * o->ratio) >> 4); tk2 = (uint32_t)te * 654u; break;
            case W_PD:
                tk0 = (uint32_t)(32768 - te * 126);
                tk1 = 0x80000000u / tk0; tk2 = 0x80000000u / (65536u - tk0); break;   /* (32-bit: no 64-bit divide on the FM-1) */
            case W_SYNC: tk1 = (uint32_t)(((uint64_t)inc * (uint32_t)(256 + te * 4)) >> 8); break;
            case W_METAL: {                  /* (the classic drum machine's six ratios, a block at a time) */
                static const uint16_t MR[6] = {256, 370, 414, 493, 641, 682};
                uint32_t j;
                for (j = 0; j < 6u; j++) mi[j] = (uint32_t)(((uint64_t)inc * MR[j]) >> 8);
                break;
            }
            case W_STRING: case W_PIPE: {    /* tk1 the cycle in samples, Q8 (the pipe's loop is half of it: upside down,
                                                it goes round twice a cycle); tk2 how much each time round is smoothed */
                uint32_t pq = (o->wave == W_STRING ? 0xFFFFFFFFu : 0x7FFFFFFFu) / ((inc >> 8) | 1u);   /* (2^40 / inc, 2^39 /
                                                inc, in 32 bits: the FM-1 has no 64-bit divide) */
                while (pq > ((SY_KSN - 4u) << 8)) pq >>= 1;
                tk1 = pq - 128u;             /* (less half a sample: the smoothing's own delay) */
                tk2 = (uint32_t)(140 - te * 100 / 255);
                break;
            }
            case W_VOICE: {                  /* the two resonances, a block at a time, between the five vowels */
                static const uint16_t F1[5] = {730, 530, 270, 570, 300}, F2[5] = {1090, 1840, 2290, 840, 870};
                int32_t at = te * 4, vi = at >> 8, fr = at & 255, f1, f2;
                if (vi >= 4) { vi = 3; fr = 256; }
                f1 = F1[vi] + (((int32_t)F1[vi + 1] - F1[vi]) * fr >> 8); f2 = F2[vi] + (((int32_t)F2[vi + 1] - F2[vi]) * fr >> 8);
                tk1 = (uint32_t)(f1 * 4668 >> 10); tk2 = (uint32_t)(f2 * 4668 >> 10);   /* 2 pi f / fs, Q15 */
                break;
            }
            case W_SWARM: {                  /* the four others, +-0.3% and +-0.65% at TONE 255 */
                static const int16_t SO[4] = {197, -197, 426, -426};
                uint32_t j;
                for (j = 0; j < 4u; j++) mi[j] = (uint32_t)((int64_t)inc + (((int64_t)inc * SO[j] * te) >> 24));
                break;
            }
            default: break;
            }
            tk0 = o->wave == W_PD ? tk0 : (uint32_t)te;
        }
        if (o->mvs) {                        /* (MUTABLE) the wave from the slot's engine, made by the job of the last
                                                block's end (sy_c1_job); its next block onto this block's list, at the
                                                pitch and TONE now */
            uint32_t sl = o->mvs - 1u;
            if (sl < sy_mv_n && sy_mv_own[sl] == v + 1u && sy_c1) {
                sy_c1_e_t x;
                if (sy_c1_ready >> sl & 1u) mvp = sy_c1->r[sl];
                else { mv_clock(sy_c1_blk); mv_block(sl, inc, (uint32_t)te, mvb); mvp = mvb; }   /* (none made: now; never
                                                    on the second core, sy_c2_post) */
                if (c2) { sy_c2.minc[v] = inc; sy_c2.mte[v] = (uint8_t)te; sy_c2.madd |= 1u << v; }   /* (the list is the
                                                    first core's: it adds this one after, sy_c2_take) */
                else { x.slot = (uint8_t)sl; x.start = 0; x.inc = inc; x.tone = (uint8_t)te; sy_c1_add(&x); }
            }
            else o->mvs = 0;                 /* (the engine's memory given back: on in its own wave) */
        }
        for (i = 0; i < 32u; i++) {
            int32_t s;
            ph += inc;
            if (mvp) s = mvp[i];
            else switch (o->wave) {
            case W_SINE: s = sy_sine(ph); break;
            case W_TRI:                      /* (its shape as it always was, flat top and all, less its average:
                                                14336 off zero, which held notes piled up into the clip) */
                s = (int32_t)(ph >> 15) & 0xFFFF; s = (ph & 0x80000000u) ? 49151 - s : s - 16384; if (s > 32767) s = 32767;
                s -= 14336; break;
            case W_SQUARE: s = (ph < pw ? 14000 : -14000) - sqdc; break;
            case W_FM:                       /* tk1 the second sine's step, tk2 how far it sways the phase */
                o->oph += tk1;
                s = sy_sine(ph + (uint32_t)((int64_t)sy_sine(o->oph) * tk2)); break;
            case W_PD: {                     /* the cycle bent at tk0 (of 65536): the first half squeezed, the rest stretched */
                uint32_t q = ph >> 16;
                q = q < tk0 ? (uint32_t)(((uint64_t)q * tk1) >> 16) : 32768u + (uint32_t)(((uint64_t)(q - tk0) * tk2) >> 16);
                s = sy_sine((q << 16) + 0x40000000u); break;   /* (a cosine: each half sums to nothing, so no offset) */
            }
            case W_SYNC: {                   /* (ph just wrapped: the faster saw starts over. Cut short, its last cycle
                                                leaves an offset that moves with the TONE: ns follows it, Q8, and it is
                                                taken out, about 7 Hz and under) */
                int32_t dc = (int32_t)o->ns;
                o->oph = ph < inc ? 0u : o->oph + tk1;
                s = (int32_t)o->oph >> 17;
                dc += ((s << 8) - dc) >> 10; o->ns = (uint32_t)dc;
                s -= dc >> 8; break;
            }
            case W_RING: {
                int32_t c = sy_sine(ph);
                o->oph += tk1;
                s = c + (((((c * sy_sine(o->oph)) >> 15) - c) * (int32_t)tk0) >> 8); break;
            }
            case W_FOLD: {                   /* driven, then folded: a triangle of the drive, 131072 round */
                int32_t x = (sy_sine(ph) * (256 + (int32_t)tk0 * 8)) >> 8;
                uint32_t u = (uint32_t)(x + 32768) & 0x1FFFFu;
                s = (u < 65536u ? (int32_t)u - 32768 : 98303 - (int32_t)u) * 3 / 4; break;
            }
            case W_SUB:
                o->oph += inc >> 1;
                s = ((int32_t)ph >> 17) + (((o->oph & 0x80000000u) ? -12000 : 12000) * (int32_t)tk0 >> 8); break;
            case W_NES:                      /* a 15-bit shift register, bit 6 fed back: 93 steps round, clocked 8 to a cycle */
                o->oph += inc << 3;
                if (o->oph < (inc << 3)) { uint32_t fb = (o->nz ^ (o->nz >> 6)) & 1u; o->nz = (uint16_t)((o->nz >> 1) | (fb << 14)); if (!o->nz) o->nz = 1; }
                s = (o->nz & 1u) ? 14000 : -14000; break;
            case W_METAL: {                  /* six squares from one count of samples (so each is exact, whatever its ratio) */
                uint32_t n = ++o->ns, j;
                s = 0;
                for (j = 0; j < 6u; j++) s += ((n * mi[j]) & 0x80000000u) ? -4600 : 4600;
                break;
            }
            case W_STRING: case W_PIPE: {
                int16_t *d = sy_ks[(o->ks ? o->ks : 1u) - 1u];
                uint32_t bi = tk1 >> 8, fr = tk1 & 255u, w = o->kw;
                int32_t a0 = d[(w - bi) & (SY_KSN - 1u)], a1 = d[(w - bi - 1u) & (SY_KSN - 1u)], a2 = d[(w - bi - 2u) & (SY_KSN - 1u)];
                int32_t y0 = a0 + (((a1 - a0) * (int32_t)fr) >> 8), y1 = a1 + (((a2 - a1) * (int32_t)fr) >> 8), nw;
                if (!o->ks) { s = 0; break; }
                if (o->wave == W_STRING)     /* each time round: smoothed (darker with less TONE), a hair softer */
                    nw = ((y0 + (((y1 - y0) * (int32_t)tk2) >> 8)) * 32720) >> 15;
                else {                       /* the pipe: upside down through its own low-pass, breath added */
                    o->kz += ((y0 - o->kz) * 18000) >> 15;
                    (*nzp) ^= (*nzp) << 13; (*nzp) ^= (*nzp) >> 17; (*nzp) ^= (*nzp) << 5;
                    nw = -((o->kz * 31900) >> 15) + ((((int32_t)((*nzp) & 0xFFFFu) - 32768) * (int32_t)(16 + (tk0 >> 2))) >> 9);
                }
                nw = iclamp(nw, -32000, 32000);
                d[w & (SY_KSN - 1u)] = (int16_t)nw; o->kw = (uint16_t)((w + 1u) & (SY_KSN - 1u));
                s = o->wave == W_STRING ? nw * 2 : nw * 3;   /* (as loud as a saw, about) */
                s = iclamp(s, -60000, 60000); break;
            }
            case W_VOICE: {                  /* a saw through the two resonances (band-pass), the second a little less */
                int32_t x = (int32_t)ph >> 17, *f = o->fs;
                f[0] += (int32_t)(((int64_t)tk1 * f[1]) >> 15); f[1] += (int32_t)(((int64_t)tk1 * (x - f[0] - ((5000 * f[1]) >> 15))) >> 15);
                f[2] += (int32_t)(((int64_t)tk2 * f[3]) >> 15); f[3] += (int32_t)(((int64_t)tk2 * (x - f[2] - ((6500 * f[3]) >> 15))) >> 15);
                f[1] = iclamp(f[1], -200000, 200000); f[3] = iclamp(f[3], -200000, 200000);
                s = ((f[1] + (f[3] >> 1)) * 3) >> 3; break;
            }
            case W_SWARM: {
                uint32_t j;
                s = (int32_t)ph >> 17;
                for (j = 0; j < 4u; j++) { o->sph[j] += mi[j]; s += (int32_t)o->sph[j] >> 17; }
                s = s * 3 / 8; break;
            }
            case W_CRACK: {                  /* a click now and then, smeared a little (oph: what is left of the last) */
                int32_t z = (int32_t)o->oph;
                (*nzp) ^= (*nzp) << 13; (*nzp) ^= (*nzp) >> 17; (*nzp) ^= (*nzp) << 5;
                if (((*nzp) & 0xFFFFu) < (tk0 * tk0) >> 6) z = (int32_t)(((*nzp) >> 16) & 0xFFFFu) - 32768;   /* (255: 1.5%) */
                else z -= z >> 3;
                o->oph = (uint32_t)z; s = z; break;
            }
            case W_SAW: s = ((int32_t)ph >> 17); break;
            case W_NOISE:
                if (ph < inc) { (*nzp) ^= (*nzp) << 13; (*nzp) ^= (*nzp) >> 17; (*nzp) ^= (*nzp) << 5; }
                s = (int32_t)((*nzp) & 0xFFFFu) - 32768; break;
            default:
                (*nzp) ^= (*nzp) << 13; (*nzp) ^= (*nzp) >> 17; (*nzp) ^= (*nzp) << 5;
                s = (int32_t)((*nzp) & 0xFFFFu) - 32768; { int32_t z = s; s = (s - (*hzp)) >> 1; (*hzp) = z; } break;
            }
            if (o->fmode) {                  /* a state-variable filter: low-pass or band-pass */
                flp += (ff * fbp) >> 15;
                if (flp > 60000) flp = 60000; else if (flp < -60000) flp = -60000;
                fbp += (int32_t)(((int64_t)ff * (s - flp - (int32_t)(((int64_t)fq * fbp) >> 15))) >> 15);
                if (fbp > 60000) fbp = 60000; else if (fbp < -60000) fbp = -60000;
                s = o->fmode == 1u ? flp : fbp;
                if (s > 60000) s = 60000; else if (s < -60000) s = -60000;
            }
            if (dr) { s = (s * dr) >> 8; if (s > 30000) s = 30000; else if (s < -30000) s = -30000; }   /* driven into a clip */
            s = (s * a) >> 15;
            mx[2u * i] += (s * gl) >> 8;
            mx[2u * i + 1u] += (s * gr) >> 8;
            if (fgl | fgr) { fxm[2u * i] += (s * fgl) >> 8; fxm[2u * i + 1u] += (s * fgr) >> 8; }
            snd[i] += (s * sd) >> 8;
            rvb[i] += (s * rs) >> 8;
        }
        o->ph = ph;
        if (o->fmode) { o->lp = flp; o->bp = fbp; }
}
/* (2026-12-14, round 2: Ben's FM-1 read S 89/144%, C 5/151% "with a very busy drum mill and the spring going": the
   second core had time to spare) the voices in their own waves shared: the second core makes these into its own busses
   while the first makes the others, then the first adds them in. Its memory in the pool; a check word on the list of
   voices as on the engine's (sy_c1_job) */
static uint8_t sy_c2_out;                        /* 1: a job handed to the second core, not taken back */
static volatile uint32_t sy_c2_bad;
#define SY_C2_CHK(m) ((m) * 2654435761u ^ 0x5EC0DC0Du)
static void sy_c2_job(uintptr_t a)
{
    sy_c2_t *w = (sy_c2_t *)a;
    uint32_t m = 0, v, i, tries, t0 = SY_C1_TICKS();
    for (tries = 0; tries < 3u; tries++) { m = w->mask; if (SY_C2_CHK(m) == w->check) break; }
    if (tries == 3u) { sy_c2_bad = 1; return; }
    for (i = 0; i < 64u; i++) w->mix[i] = w->fxm[i] = 0;
    for (i = 0; i < 32u; i++) w->snd[i] = w->rvb[i] = 0;
    if (!w->nz) w->nz = 0x2468ACE1u;
    for (v = 0; v < SY_NV; v++) if (m >> v & 1u) sy_vrun(&sy_v[v], v, w->mix, w->fxm, w->snd, w->rvb, &w->nz, &w->hz, 1u);
    w->took = SY_C1_TICKS() - t0;
}
static uint32_t sy_c2_post(void)                 /* (the interrupt) the second core's voices this block, handed over: which */
{
    uint32_t v, m = 0, acc = 16u, on = 0, mv = 0;
    int split = 0;
#if FM1_CPU1
    split = fm1_cpu1_on;
#endif
#ifdef AC_TEST_C2
    split = 1;                                   /* (tests: C2=1, as with a second core) */
#endif
    for (v = 0; v < SY_NV; v++) {
        if (!sy_v[v].on) continue;
        on++;
        if (sy_v[v].mvs) {                       /* (round 5, Ben's LOG: S near 100% and C near 70% with every note
                                                    MUTABLE, CORE2 0) a MUTABLE voice shared too, once its slot's block
                                                    is made: the envelope, filter and mix of it, not the engine */
            mv++;
            if (!sy_c1 || !(sy_c1_ready >> (sy_v[v].mvs - 1u) & 1u)) continue;
        }
        if (split && (acc += sy_c2_q) >= 32u) { acc -= 32u; m |= 1u << v; }   /* (sy_c2_q in 32, spread evenly) */
    }
    sy_dv_on = (uint16_t)on; sy_dv_mv = (uint16_t)mv; sy_dv_c2v = (uint16_t)__builtin_popcount(m);
    if (on > sy_dv_on_pk) sy_dv_on_pk = (uint16_t)on;
    if (!m) return 0;
    sy_c2.mask = m; sy_c2.check = SY_C2_CHK(m); sy_c2.madd = 0;
#if FM1_CPU1
    if (fm1_cpu1_on && fm1_cpu1_run((fm1_cpu1_fn)sy_c2_job, (uint32_t)(uintptr_t)&sy_c2)) sy_c2_out = 1;
    else sy_c2_job((uintptr_t)&sy_c2);
#elif defined AC_TEST_C1LATE
    sy_c2_out = 1;
#else
    sy_c2_job((uintptr_t)&sy_c2);
#endif
    return m;
}
static void sy_c2_take(int32_t *mix, int32_t *fxm, int32_t *snd, int32_t *rvb)
{
    uint32_t i;
    if (sy_c2_out) {
#if FM1_CPU1
        uint32_t w0 = SY_C1_TICKS();
        int bad = fm1_cpu1_wait() < 0;
        sy_pf_wait += SY_C1_TICKS() - w0;
        if (!bad && sy_c2_bad) { bad = 1; fm1_cpu1_retire(FM1_CPU1_MISREAD); }
        if (bad) {
            sy_c2_bad = 0; sy_c1_why = fm1_cpu1_gave_up ? fm1_cpu1_gave_up : 1u;
            sy_c2_job((uintptr_t)&sy_c2);        /* (the first core makes them: a voice the second had begun may click once) */
        } else sy_c1_blocktook += sy_c2.took;
#else
        sy_c2_job((uintptr_t)&sy_c2);            /* (AC_TEST_C1LATE: here, as late as it can be) */
#endif
        sy_c2_out = 0;
    }
    if (sy_c2.madd) {                            /* (its MUTABLE voices' slots: their next blocks onto the list) */
        uint32_t v, ma = sy_c2.madd;
        sy_c2.madd = 0;
        for (v = 0; v < SY_NV; v++) if (ma >> v & 1u && sy_v[v].mvs) {
            sy_c1_e_t x;
            x.slot = (uint8_t)(sy_v[v].mvs - 1u); x.start = 0; x.inc = sy_c2.minc[v]; x.tone = sy_c2.mte[v]; sy_c1_add(&x);
        }
    }
    for (i = 0; i < 64u; i++) { mix[i] += sy_c2.mix[i]; fxm[i] += sy_c2.fxm[i]; }
    for (i = 0; i < 32u; i++) { snd[i] += sy_c2.snd[i]; rvb[i] += sy_c2.rvb[i]; }
}
/* (2026-12-14, round 2, Ben: "as soon as they're all playing at the same time it falls apart") the note budget: when the
   last block took more than SY_BUD_AT of its time, the quietest tail (a note dying away or let go, never a held one or
   one still rising) fades out over about 20 ms; past SY_BUD_AT2, two. A few each callback (5.8 ms) until there is time
   again: the busiest moments thinner, the sound never broken */
#ifndef SY_BUD_AT
#define SY_BUD_AT 880u                           /* (800 until 2026-12-16: 24 notes sit there, and it faded ten and more a second) */
#endif
#ifndef SY_BUD_AT2
#define SY_BUD_AT2 965u
#endif
#define SY_BUD_REL SY_FAST_REL
static void sy_budget(uint32_t last)
{
    uint32_t k, v, n;
#ifdef AC_TEST_BUDGET
    last = (fm1_ms / 1000u) % 4u == 3u ? 1000u : 0u;   /* (tests: BUDGET=1, every fourth second as if out of time) */
#endif
#ifdef DINGHY_HOST
    if (host_loadsim) { for (last = 250u, v = 0; v < SY_NV; v++) last += sy_v[v].on ? 23u : 0u; }
#endif
    n = last > SY_BUD_AT2 ? 2u : last > SY_BUD_AT ? 1u : 0u;
    for (k = 0; k < n; k++) {
        uint32_t pick = SY_NV, most = 0;
        int32_t low = 0x7FFFFFFF;
        uint8_t by[5] = {0};
        /* (2026-12-16, Ben: "still sounds to my ears like the other instruments are being cut out") in the room through
           MUTABLE: a tail of the place with the most, not the quietest of all, which was mostly another's */
        for (v = 0; v < SY_NV; v++) if (sy_v[v].on && !(sy_v[v].stage == 4u && sy_v[v].rel <= SY_BUD_REL)) by[sy_v[v].who < 5u ? sy_v[v].who : 0u]++;
        for (v = 1; v < 5u; v++) if (by[v] > by[most]) most = v;
        for (v = 0; v < SY_NV; v++) {
            sy_voice_t *o = &sy_v[v];
            if (sy_eng && (o->who < 5u ? o->who : 0u) != most) continue;
            if (!o->on || (o->stage != 1u && o->stage != 4u) || (o->stage == 4u && o->rel <= SY_BUD_REL)) continue;
            if (o->amp < low) { low = o->amp; pick = v; }
        }
        if (pick == SY_NV) return;
        sy_v[pick].stage = 4u; sy_v[pick].hid = 0; sy_v[pick].rel = SY_BUD_REL;
        sy_dv_fade++;
#ifdef DINGHY_HOST
        host_mv_faded[sy_v[pick].who < 5u ? sy_v[pick].who : 0]++;
#endif
#ifdef AC_TEST_BUDGET
        printf("%6u ms  budget: voice %u faded (amp %d)\n", fm1_ms, (unsigned)pick, (int)low);
#endif
    }
}
static void arcave_audio(int32_t *out, uint32_t n)
{
    uint32_t b, i, v, c2m;
    while (sy_qr != sy_qw && sy_npend < SY_PN) sy_pend[sy_npend++] = sy_q[sy_qr++ % SY_QN];
    {
        uint32_t last = sy_load_last;            /* (sy_mv_guard may set it to 0) */
        sy_mv_guard();
        sy_budget(last);
    }
    uint32_t pf[SY_PF_N] = {0}, tp = SY_C1_TICKS(), tq;   /* (the DEV page: each part's ticks in this callback) */
    sy_pf_wait = 0; sy_lg_c = 0;
    for (b = 0; b < n; b += 32u) {
        int32_t mix[64], snd[32], rvb[32], fxm[64];
        uint32_t t = sy_t, k, f0, f1;
        for (i = 0; i < 64u; i++) mix[i] = fxm[i] = 0;
        for (i = 0; i < 32u; i++) snd[i] = rvb[i] = 0;
        /* the clock: at most one tick a block (tempos to 300) */
        {
            int32_t sl = tr_slew, step = 0;
            int64_t inc = (int64_t)tr_bpm_q8 * 19479;
            if (sl) {                            /* a twenty-fourth of what is owed each block, half a tick at most */
                step = sl / 24;
                if (!step) step = sl;
                step = iclamp(step, -32768, 32768);
                tr_slew = sl - step;
                inc += (int64_t)step << 16;
            }
            if (inc < 0) inc = 0;
            if (inc > 0xF0000000ll) inc = 0xF0000000ll;
            f0 = tr_frac;
            f1 = f0 + (uint32_t)inc;
            tr_frac = f1;
            if (f1 < f0) { tr_tick++; tr_tick_at = t; mus_tick(tr_tick); }
        }
        /* notes that are due */
#define SY_PF_MARK(k) (tq = SY_C1_TICKS(), pf[k] += tq - tp, tp = tq)
        for (k = 0; k < sy_npend; ) {
            if ((int32_t)(sy_pend[k].at - t) <= 0) {
                if (sy_pend[k].kind) sy_let_go(sy_pend[k].hid); else sy_start(&sy_pend[k]);
                sy_pend[k] = sy_pend[--sy_npend];
            }
            else k++;
        }
        sy_music += (sy_music_want - sy_music) > 0 ? imin(4, sy_music_want - sy_music) : imax(-4, sy_music_want - sy_music);
        SY_PF_MARK(0);
        /* the voices (2026-12-14, round 2): the engine slots' blocks taken back from the second core (sy_c1_take); then
           with the second core on, two in three of the voices in their own waves made by it (sy_c2_post) while the first
           makes the rest and those an engine slot makes (MUTABLE); its busses added in after (sy_c2_take) */
        {
            uint32_t w0 = sy_pf_wait, w1, n1 = 0, t1 = SY_C1_TICKS();   /* (t1: the first core's own time for the voices) */
            sy_c1_take();
            w1 = sy_pf_wait;
            c2m = sy_c2_post();
            for (v = 0; v < SY_NV; v++)
                if (!(c2m >> v & 1u) && sy_v[v].on) { sy_vrun(&sy_v[v], v, mix, fxm, snd, rvb, &sy_noise, &sy_hat_z, 0u); n1++; }
            t1 = SY_C1_TICKS() - t1 - (w1 - w0);
            if (c2m) sy_c2_take(mix, fxm, snd, rvb);
#if FM1_CPU1
            /* (2026-12-14, round 3: Ben's DEV page read WAIT 23% with 11 notes sounding) the share moves a step toward the
               core that finished first: the first waited for those voices (more than 1% of a block), the second makes
               less; the second was done with time for another of the first's voices to spare, it makes more */
            if (fm1_cpu1_on && !sy_c1_why) {
                uint32_t w = sy_pf_wait - w1, c1 = t1;   /* (the wait for its voices; the MUTABLE job's at the block's
                                                    start is not the share's to mend) */
                if (w > 174u) { if (sy_c2_q) sy_c2_q--; }
                else if (c2m && n1 && sy_c2.took + c1 / n1 < c1) { if (sy_c2_q < 32u) sy_c2_q++; }
                else if (!c2m && n1 > 1u && sy_c2_q < 32u) sy_c2_q++;
            }
#endif
            (void)n1; (void)t1;
        }
#if FM1_CPU1
        if (fm1_cpu1_on) {                       /* (the second core's share of this block: 17414 ticks a block at 24 MHz) */
            uint32_t pm = sy_c1_blocktook * 1000u / 17414u;
            if (pm > sy_lg_c) sy_lg_c = pm;
            sy_c1_load = sy_c1_load ? (sy_c1_load * 7u + pm) / 8u : pm;
            if (pm > sy_c1_pk && fm1_ms > 2000u) sy_c1_pk = pm;
            if (sy_c1_rcms != sy_rc_ms) { sy_c1_rc[1] = sy_c1_rc[0]; sy_c1_rc[0] = 0; sy_c1_rcms = sy_rc_ms; }   /* (with S's windows) */
            if (pm > sy_c1_rc[0] && fm1_ms > 2000u) sy_c1_rc[0] = pm;
        }
#endif
        sy_c1_blocktook = 0;
        sy_c1_post();                            /* (MUTABLE: the slots' next blocks, made from here) */
        SY_PF_MARK(1);
        sy_efx_block(fxm, mix, rvb, snd);             /* the song's EFFECT on its notes */
        /* the cave's hum: two low sines a hair apart and a fifth that comes and goes */
        sy_drone += iclamp(sy_drone_want - sy_drone, -1, 1);
        sy_lfo += 2600u * 32u;                   /* about 0.06 Hz */
        if (sy_drone > 0) {
            int32_t l1 = 128 + (sy_sine(sy_lfo) >> 8), l2 = 128 + (sy_sine(sy_lfo * 3u + 0x30000000u) >> 8);
            int32_t wob = sy_sine(sy_lfo * 5u) >> 5;   /* the pitch wavers a little */
            for (i = 0; i < 32u; i++) {
                int32_t s;
                sy_dph[0] += 5356000u + (uint32_t)(wob * 40);   /* 55 Hz */
                sy_dph[1] += 5395000u - (uint32_t)(wob * 30);   /* 55.4 Hz */
                sy_dph[2] += 8040000u + (uint32_t)(wob * 90);   /* a fifth above, flat of true */
                s = (sy_sine(sy_dph[0]) * 9 + sy_sine(sy_dph[1]) * 9 * l1 / 256 + sy_sine(sy_dph[2]) * 5 * l2 / 256) >> 7;
                s = (s * sy_drone) >> 8;
                mix[2u * i] += s + ((s * l1) >> 10);
                mix[2u * i + 1u] += s + ((s * l2) >> 10);
                snd[i] += s >> 5;                /* into the echo on every sample: once in 8 (at 4x the level, the
                                                    same low end) made a pulse train, a buzz at 5.5, 11 and 16.5 kHz
                                                    under the hum until the jukebox was mended (O30) */
            }
        }
        /* the rock rolling: low noise, through two low-pass stages so no hiss is left on top (one stage sounded
           like static), and softer than it was */
        sy_rumble += iclamp(sy_rumble_want - sy_rumble, -6, 6);
        if (sy_rumble > 0) {
            int32_t kq = iclamp(sy_rumble_pitch, 40, 420);
            for (i = 0; i < 32u; i++) {
                int32_t s;
                sy_noise ^= sy_noise << 13; sy_noise ^= sy_noise >> 17; sy_noise ^= sy_noise << 5;
                s = (int32_t)(sy_noise & 0xFFFFu) - 32768;
                sy_rlp += ((s - sy_rlp) * kq) >> 14;
                sy_rlp2 += ((sy_rlp - sy_rlp2) * kq) >> 14;
                s = (sy_rlp2 * sy_rumble * 3) >> 8;
                mix[2u * i] += s; mix[2u * i + 1u] += s;
            }
        }
        /* the echo, at half rate, and out */
        for (i = 0; i < 32u; i += 2u) {
            int32_t in_ = (snd[i] + snd[i + 1u]) >> 1, o = sy_dl[sy_dlw];
            sy_dllp += ((o - sy_dllp) * 13000) >> 15;
            sy_dl[sy_dlw] = (int16_t)iclamp(in_ + ((sy_dllp * sy_echo_fb) >> 8), -32000, 32000);
            if (++sy_dlw >= sy_echo_len) sy_dlw = 0;
            if (sy_efx == EF_PINGPONG || (sy_efx2 == EF_PINGPONG && !(sy_efx_room(sy_efx) & 2u))) {         /* PING-PONG: the echo left, and at half its time right: side to side */
                int32_t h = sy_dl[(sy_dlw + sy_echo_len - sy_echo_len / 2u) % sy_echo_len], r;
                sy_dllp2 += ((h - sy_dllp2) * 13000) >> 15;
                uint32_t pl = sy_efx == EF_PINGPONG ? sy_efx_lvl : sy_efx2_lvl;
                r = pl >= 8u ? sy_dllp2 : sy_dllp + (((sy_dllp2 - sy_dllp) * (int32_t)SY_EL_W[pl]) >> 8);   /* (its
                                                    level: the right side from the echo itself over to its half) */
                mix[2u * i] += sy_dllp; mix[2u * i + 1u] += r;
                mix[2u * i + 2u] += sy_dllp; mix[2u * i + 3u] += r;
            } else {
                mix[2u * i] += sy_dllp; mix[2u * i + 1u] += sy_dllp;
                mix[2u * i + 2u] += sy_dllp; mix[2u * i + 3u] += sy_dllp;
            }
        }
        if (sy_rv_live > 0) {                    /* the reverb */
            static const uint16_t LEN[4] = {RV_L0, RV_L1, RV_L2, RV_LA}, OFF[4] = {0, RV_L0, RV_L0 + RV_L1, RV_L0 + RV_L1 + RV_L2};
            sy_rv_live--;
            for (i = 0; i < 32u; i += 2u) {
                int32_t x = (rvb[i] + rvb[i + 1u]) >> 1, c[3], s, o, w, wl, wr;
                for (k = 0; k < 3u; k++) {
                    int16_t *p = &sy_rv[OFF[k] + sy_rvi[k]];
                    c[k] = *p;
                    sy_rvlp[k] += ((c[k] - sy_rvlp[k]) * 17000) >> 15;   /* the highs die first */
                    *p = (int16_t)iclamp(x + ((sy_rvlp[k] * sy_rv_fb) >> 8), -32000, 32000);
                    if (++sy_rvi[k] >= LEN[k]) sy_rvi[k] = 0;
                }
                s = (c[0] + c[1] + c[2]) >> 1;
                o = sy_rv[OFF[3] + sy_rvi[3]];
                w = iclamp(s + (o >> 1), -32000, 32000);
                sy_rv[OFF[3] + sy_rvi[3]] = (int16_t)w;
                if (++sy_rvi[3] >= LEN[3]) sy_rvi[3] = 0;
                o -= w >> 1;
                wl = o + ((c[0] - c[1]) >> 2); wr = o + ((c[1] - c[2]) >> 2);   /* a little apart, left and right */
                mix[2u * i] += wl; mix[2u * i + 1u] += wr;
                mix[2u * i + 2u] += wl; mix[2u * i + 3u] += wr;
            }
        }
        SY_PF_MARK(3);
        {   /* a soft knee before the platform's clip, then the limiter: when a block would still go past SY_LIM_AT (many
               notes held at once), the whole block is turned down to fit, and the level comes back slowly after (about
               a second from half). Below it nothing is touched, so what never reached it sounds exactly as before */
            int32_t pk = 0, g, dg = 256 + (int32_t)sy_mix_drive * 64;
            for (i = 0; i < 64u; i++) {
                int32_t s = mix[i];
                if (sy_mix_drive) {              /* (stage 7) the whole song's drive: louder into a soft round clip, then on as before */
                    int32_t as;
                    s = iclamp((s * dg) >> 8, -65000, 65000); as = s < 0 ? -s : s;
                    s -= (int32_t)(((int64_t)s * as) >> 18);   /* (a quarter off at the top: rounder, never folding back) */
                }
                if (s > 20000) s = 20000 + ((s - 20000) >> 2);
                else if (s < -20000) s = -20000 + ((s + 20000) >> 2);
                mix[i] = s;
                if (s < 0) s = -s;
                if (s > pk) pk = s;
            }
            g = imin(sy_lim + 16, 32768);
            if (pk > SY_LIM_AT) g = imin(g, (int32_t)(((int64_t)SY_LIM_AT << 15) / pk));
            sy_lim = g;
            if (sy_lim_min > g) sy_lim_min = g;
            for (i = 0; i < 64u; i++) {
                int32_t s = mix[i];
                if (g < 32768) s = (int32_t)(((int64_t)s * g) >> 15);
                if (sy_master != 256u) s = s * (int32_t)sy_master >> 8;   /* (the SOUND MIXER's MASTER LEVEL) */
                if (sy_ear) { s >>= 2; s = s > 5000 ? 5000 : s < -5000 ? -5000 : s; }
                out[2u * b + i] += s;
            }
        }
        sy_t = t + 32u;
        SY_PF_MARK(4);
    }
#if FM1_CPU1
    pf[1] -= sy_pf_wait; pf[2] = sy_pf_wait;     /* (the voices' part less its waits for the second core) */
    sy_lg_w = sy_pf_wait * 1000u / (n * 544u);
    {
        uint32_t k, cb = n * 544u;               /* (the callback's ticks: n samples at 44.1 kHz, 24 MHz) */
        for (k = 0; k < SY_PF_N; k++) {
            uint32_t pm = pf[k] * 1000u / cb;
            sy_pf[k] = (uint16_t)(sy_pf[k] ? (sy_pf[k] * 7u + pm) / 8u : pm);
            if (pm > sy_pf_pk[k] && fm1_ms > 2000u) sy_pf_pk[k] = (uint16_t)pm;
        }
    }
#else
    (void)pf; (void)tq;
#endif
}

/* where the clock is, in ticks Q8, read from the main loop */
static uint32_t tr_now_q8(void)
{
    uint32_t t = tr_tick, f = tr_frac;
    if (t != tr_tick) { t = tr_tick; f = tr_frac; }
    return (t << 8) | (f >> 24);
}
/* the clock moved by d ticks (Q8), smoothly: the sync's phase correction. A big jump is made at once. */
static void tr_nudge_q8(int32_t d)
{
    if (d > (int32_t)(TICKS_STEP << 8) * 2 || d < -(int32_t)(TICKS_STEP << 8) * 2) {
        uint32_t now = tr_now_q8() + (uint32_t)d;
        tr_tick = now >> 8; tr_frac = now << 24; tr_slew = 0;
    } else tr_slew = d * 256;
}
