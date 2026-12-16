/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's music room: what its four instruments and its mixer share. The room is down a tunnel from the high
 * right ledge of the cave, behind a door that is only there once the jukebox is mended (ac_hall.h).
 *
 *   ROOTS          pods hanging on roots: a drum kit that rattles                  ac_roots.h
 *   THE GEODE      a shell that turns, stones loose inside it                      ac_geode.h
 *   MUSHROOM RACK  pods bouncing along a row of caps: an acid bass                 ac_rack.h
 *   CRYSTAL SEAM   crystals that grow, break and rain shards: lead and glitter     ac_seam.h
 *   THE POOL       the mixer, in the middle of the room                            ac_hall.h
 *
 * Every instrument is a small physical world of 16 parts, one to each key of the bottom row, stepped a hundred times
 * a second in whole numbers. A sound comes only when something in that world meets something else. They all keep
 * going while Rock rolls about the room. One set of controls serves all four:
 *
 *   KNOB 1-4     the world's four laws (each instrument names its own)
 *   SELECT       the next instrument (2026-12-15; not THE POOL)
 *   PRESETS, ALGORITHM   what is loose in the world; ready-made layouts (0: your own)
 *   bottom row   strike a part by hand          top row   the instrument's own
 *   PLAY         start and stop it              REC       record what sounds onto the loop (held: wipe this one's)
 *   SEQ          its steady device (the plectrum, the beetle, the reset, the drip); held, KNOB 1-4 set it
 *   ARP          the layout tends itself; held, KNOB 1-4: how, how often, how much, whether it comes home; SELECT: the
 *                instrument's fifth law (until 2026-12-15 SELECT alone)
 *   LFO          held, KNOB 1-4: that law swings by itself in time; SELECT: how slowly. A tap: all swings on or off
 *   ENV          held, KNOB 1-4: ATTACK, LENGTH, BEND, BRIGHT of every hit
 *   FX           held, KNOB 1-4: ECHO, REVERB, DRIVE, WATER (the send into THE WATER, 0-8; F1). A tap: mute
 *   SEL          the scale; held, KNOB 1: the root         OCT- OCT+   the octave
 *   EDIT         stops the world and opens it: hold bottom keys (they stay in hand), KNOB 1-4: WHAT, SIZE, NOTE,
 *                QUALITY; top row: a kind at one press, then turn, turn, mirror, clear, scatter;
 *                ARP: the scatter menu (random layouts under conditions); PLAY: hear it; EDIT: close
 *   SAVE         keeps the whole room             HOME   ALL FOUR, then THE POOL, then the room */

static const uint8_t R_LOW[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t R_TOP[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static int32_t key_row_i(int32_t key)            /* a key's place along its own row */
{
    int32_t i, n = 0;
    for (i = 0; i < key; i++) if (KEY_IS_SHARP[i] == KEY_IS_SHARP[key]) n++;
    return n;
}

enum { RI_ROOTS, RI_GEODE, RI_RACK, RI_SEAM, RI_N, RI_MIX = RI_N, RI_WALK = 255 };
#define RP_N 16
/* a part (what: 0 nothing; size, qual 0..7; note: a step of the scale, 0..20) and an instrument as the room keeps it
 * (the layout and the player's own, the four laws, their swings 0..8, the hit's shape, SEQ's and ARP's four, each
 * part's flash, the parts in hand, changes since the layout last came home) are mi.h's: a loaded instrument (the
 * site's MACHINES page; ac_slots.h, ac_mirun.h) is handed the same thing */
typedef mi_part_t rpart_t;
typedef mi_inst_t rinst_t;
_Static_assert(RP_N == MI_NPART && RI_N == MI_NSLOT, "mi.h: the parts, the places");
static rinst_t ri[RI_N];
static struct { uint8_t lvl, pan, echo, rev, drv, tone, mute, solo; } rmx[RI_N];
/* the room's own settings (the settings' MUSIC ROOM line: ac_hall.h), kept with the room.
 *   rock      the sounds Rock makes rolling about the room: 0 on, 1 soft, 2 off
 *   countin   REC waits for the next bar line, counted in by clicks
 *   silent    coming in, every instrument is stopped (the pool's PLAY starts them)
 *   uioff     UI SOUNDS off: no blip from a menu, a choice or a button in the room, none going to an instrument by its button
 *   vol       the room's own volume, 0..8
 *   alone     playing together is off: this FM-1 does not say it is here (ac_roomnet.h)
 *   mine      playing together, only the instrument this player is on is heard here (one FM-1, one instrument) */
static struct { uint8_t rock, countin, silent, vol, alone, mine, uioff, when, engine, mvoice, eng[RI_N]; } rset;   /* when: THE LAUNCHER's WHEN TO SWITCH (0 BAR LINE, 1 BEAT, 2 AT ONCE);
                                                    engine: the SOUND ENGINE (1 MUTABLE), mvoice its MUTABLE VOICE (0 AUTO,
                                                    1 CHOOSE), eng each place's engine on CHOOSE (0 its own, else an MVM_) */
static int32_t rkv(int32_t v) { return rset.rock == 1 ? v / 3 : v; }   /* one of Rock's sounds, as loud as the setting has it */
/* playing together (ac_roomnet.h) */
static int rn_auth(int inst);                    /* this FM-1 is the one that tends instrument inst, and records it (RI_MIX: the pool's dives) */
static int rn_deaf(int inst);
static void rm_set_going(void);
static const char *ri_short(int i);                  /* (R2, ac_hall.h: the player started or stopped an instrument) */

typedef struct {
    const char *name;
    const char *kn[4]; uint8_t kmax[4], kdef[4], kmid[4];   /* (kmid: its bar grows from the middle) */
    const char *seln; uint8_t selmax, seldef;
    const char *seqn, *sqn[4]; uint8_t sqmax[4], sqdef[4];
    const char *const *kinds; uint8_t nkind;     /* kinds[0]: nothing there */
    const uint8_t *ksnd;                         /* the sound of each kind (SK_...) */
    const char *const *presets; uint8_t npreset;
    const char *const *algos; uint8_t nalgo;     /* algos[0]: the player's own layout */
    void (*init)(void);                          /* the world set up from the layout */
    void (*step)(void);                          /* 10 ms of it */
    void (*draw)(int edit);
    void (*key)(int i, int vel);                 /* a bottom key (playing) */
    void (*top)(int i);                          /* a top key (playing) */
    void (*layout)(int n);                       /* a ready-made layout into p[], n >= 1 */
    void (*play)(int on);                        /* PLAY pressed */
    void (*up)(int i);                           /* a bottom key whose press went to key() let go (0: it does not care:
                                                    the firmware's own, a loaded one built for MI_API 2 or less) */
} rdesc_t;
static const rdesc_t *RD[RI_N];

#define RSC_N 8
static const char *const RSC_NAME[RSC_N] = {"MAJOR PENTA", "MINOR PENTA", "MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "HARMONIC", "WHOLE TONE"};
static const uint8_t RSC[RSC_N][8] = {{5, 0, 2, 4, 7, 9}, {5, 0, 3, 5, 7, 10}, {7, 0, 2, 4, 5, 7, 9, 11}, {7, 0, 2, 3, 5, 7, 8, 10},
                                      {7, 0, 2, 3, 5, 7, 9, 10}, {7, 0, 1, 3, 5, 7, 8, 10}, {7, 0, 2, 3, 5, 7, 8, 11}, {6, 0, 2, 4, 6, 8, 10}};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
#define RL_N 256
typedef struct { uint16_t t; uint8_t ik, deg, vel, sq; } rev_t;
/* a hit of the loop: its step, size and quality, and (2026-11-29) how long it is held, a TK_LEN code (0: it rings out by
   itself, as every hit before held notes) in three bits that were never used: sq's 3 and 7, deg's 6 (a step is 0..40) */
#define RV_DEG(e) ((e)->deg & 63u)
#define RV_SIZE(e) ((e)->sq >> 4 & 7u)
#define RV_QUAL(e) ((e)->sq & 7u)
#define RV_LEN(e) (((e)->sq >> 3 & 1u) | ((e)->sq >> 6 & 2u) | ((e)->deg >> 4 & 4u))
/* (O25) THE STEPPING STONES (docs/ARRANGE.md): the loop arranged. A stone is a section, one bar of one instrument's
   part of the loop: st[inst][slot] = 1 + that bar, or 0 (open water: a rest). on: the room plays the path (len bars)
   instead of going round the loop. len 0: never laid (it is laid as the loop repeated when first opened) */
#define AR_N 16
static struct { uint8_t on, len, cl, cs, lift, lift_from, page; uint8_t st[RI_N][AR_N]; } ar;
/* (O22) the room heard from outside it: how loud (256: as in the room), and whether it keeps its own clock (the tunnel's
   crossfade, while the jukebox's tune keeps the shared one) or the shared one (MUSIC ROOM LIVE, the room itself) */
static int32_t rm_gain = 256;
static uint8_t rm_own;
static uint32_t rm_own_q8;
#ifdef DINGHY_HOST
static uint32_t rm_heard;                        /* (tests) the room's sounds that went out */
#endif   /* a recorded hit: when in the loop; instrument << 4 | sound; ... */

/* the scatter menu's conditions */
enum { SCR_FILL, SCR_CLUMP, SCR_SIZES, SCR_NOTES, SCR_QUALS, SCR_REPEAT, SCR_WHERE, SCR_N };
static const char *const SCR_NAME[SCR_N] = {"FILL", "CLUMPS", "SIZES", "NOTES", "QUALITY", "REPEAT", "WHERE"};
static const uint8_t SCR_MAX[SCR_N] = {8, 4, 3, 4, 2, 3, 1};
static const char *const SCR_VAL[SCR_N][5] = {{0}, {0}, {"KEEP", "ALL ALIKE", "VARIED", "WILD"}, {"KEEP", "CLIMB", "ANY", "CHORD", "ONE"},
                                              {"KEEP", "VARIED", "WILD"}, {"NONE", "MIRROR", "HALVES", "QUARTERS"}, {"ALL PARTS", "IN HAND"}};

static struct {
    uint8_t on, focus, edit, menu, mrow, scale, root, bars, rec, quant, etime, efb, bpm, loop_off, dirty;
    uint8_t scv[SCR_N], sc_mask;                 /* the scatter's conditions; which kinds it may use (bit = kind) */
    uint8_t held_used;                           /* a knob was turned while a button was held: its tap does nothing */
    uint8_t water, wet;                          /* (O28 stage 2) THE WATER: the pool's EFFECT (EF_..., 0 STILL); the instruments
                                                    whose stones are under it, a bit each (F1: those whose wl is over 0) */
    uint8_t wl[RI_N], wlast[RI_N];               /* (F1, Ben 2026-12-03: FX held, KNOB 4) how much of each goes through THE
                                                    WATER, 0 (DRY) .. 8 (all), in eighths of each note (the synth's bus share,
                                                    sfx_bus_n); the last level over 0, which the pool's WET key gives back */
    int32_t acc, sub;                            /* ms not yet stepped; ms into this frame's stepping (a sound's delay) */
    uint32_t tq8, ptq8;                          /* the clock at this step and the one before (ticks Q8) */
    uint32_t t;                                  /* ms in the room */
    uint32_t arm;                                /* REC counted in: the tick at which it starts (0: not waiting) */
    int32_t note_t; const char *note_a; char note_b[28];   /* a line over the strip: what was just changed */
    uint8_t last_acid[RI_N];                     /* each instrument's last bass note (a slide starts from it) */
    int32_t pulse[RI_N];                         /* each one's level just now, for the lights and the pool */
} rm;

/* the sound kinds */
enum { SK_CLICK, SK_CRYSTAL, SK_CRACK, SK_ACID, SK_SLIDE, SK_MOSS, SK_OOZE, SK_POD, SK_NUT, SK_BELL, SK_GOURD, SK_HUSK, SK_SALT, SK_OPAL, SK_SHARD, SK_N };
#define SK_NONE 255                              /* a kind that makes no sound at all */
/* (2026-11-29, O28) a kind numbers a sound in the loop's 4 bits (rev_t ik): fifteen of sixteen are taken, too few
   for five new sounds. So the firmware's own instruments give the numbers that are not theirs new meanings, in their
   own place only (rm_std asks which instrument is playing; a loaded one calling a->std hears the kinds as mi.h names
   them). docs/PROFILE.md says the same for readers of the rock's MUSIC ROOM LOOP */
#define SK_RK_FLAT SK_POD                        /* MUSHROOM RACK: a FLAT cap (its ROUND is SK_ACID, its STICKY SK_SLIDE) */
#define SK_RK_SPRING SK_NUT                      /* ... a SPRING cap */
#define SK_RK_TWIN SK_GOURD                      /* ... a TWIN cap */
#define SK_GE_LAST SK_SALT                       /* THE GEODE: a crystal's last hit before it breaks */
#define SK_ROO_HUM SK_MOSS                       /* ROOTS (stage 3): a long root humming in a steady wind (held) */
#define SK_SEA_BRK SK_POD                        /* CRYSTAL SEAM: the breath under a break (a QUARTZ's is in its SK_CRACK) */
#define SK_SEA_SING SK_ACID                      /* ... (stage 3) a full-grown crystal under stress, singing until it breaks (held) */
#define SK_SEA_KIN SK_SLIDE                      /* ... (stage 3) a ringing crystal's kin answering, on a string */
/* a place whose instrument is a loaded one (ac_mirun.h): its sounds are its own, numbered by itself */
static int mi_on(int inst);
static void mi_voice(int inst, int voice, int32_t deg, int32_t vel, int32_t size, int32_t qual);
static int ri_nsnd(int inst) { return mi_on(inst) ? 16 : SK_N; }   /* how many sounds the instrument in a place has */

static int rm_silent(int i)                      /* place i is not heard: muted, or another has the solo (2026-12-15: it is black and white) */
{
    int k, any = 0;
    if (i < 0 || i >= RI_N) return 0;
    for (k = 0; k < RI_N; k++) any |= rmx[k].solo;
    return rmx[i].solo ? 0 : rmx[i].mute || any;
}
static col_t ri_col1(int i) { return i == RI_ROOTS ? th->caps[2] : i == RI_GEODE ? th->caps[3] : i == RI_RACK ? th->caps[0] : i == RI_SEAM ? th->caps[4] : th->pad; }
static col_t ri_col(int i) { col_t c = ri_col1(i); return rm_silent(i) ? grey565(c) : c; }
static int32_t rm_note(int inst, int32_t deg)    /* a step of the room's scale -> a note, in the instrument's octave */
{
    const uint8_t *s = RSC[rm.scale % RSC_N];
    int32_t n = s[0];
    deg = iclamp(deg, 0, 40);
    return 36 + rm.root + 12 * ri[inst].oct + 12 * (deg / n) + s[1 + deg % n];
}
static void rm_note_name(char *b, int32_t note)
{
    const char *s = NOTE_NAME[note % 12];
    int n = 0;
    while (*s) b[n++] = *s++;
    b[n++] = (char)('0' + iclamp(note / 12 - 1, 0, 9)); b[n] = 0;
}
static void rm_say(const char *a, const char *b)  /* what was just changed, over the strip for a moment */
{
    int n = 0;
    fmv_say(1, a, b);
    rm.note_a = a; rm.note_t = 2000;                 /* (1500 until 2026-12-16, Ben: "0.5 seconds longer") */
    while (b && b[n] && n < 26) { rm.note_b[n] = b[n]; n++; }
    rm.note_b[n] = 0;
}
static void rm_say_n(const char *a, int32_t v)
{
    char b[8]; int n = 0;
    if (v < 0) { b[n++] = '-'; v = -v; }
    if (v >= 100) b[n++] = (char)('0' + v / 100 % 10);
    if (v >= 10) b[n++] = (char)('0' + v / 10 % 10);
    b[n++] = (char)('0' + v % 10); b[n] = 0;
    rm_say(a, b);
}

/* ---------------------------------------------------------------- the sounds
 * One voice of the room's: the instrument's strip of the mixer and its ENV go onto every note of it. */
static struct { int32_t vol, pan, send, rs, drv, att, len, bend, bright, flt, sus, rel, wet; uint32_t delay; } rc;
/* held sounds (2026-11-29, MI_API 3): a loaded instrument's a->hold, and the loop's held hits. Each is up to RHO_HN notes
   of the synth's (its a->vo), let go together: by a->let (end 0: a key's), or at end (fm1_ms: the loop's) */
#define RHO_N 16
#define RHO_HN 4
typedef struct { uint16_t h[RHO_HN]; uint16_t t, lpt; uint8_t on, n, inst, kind, deg, vel, sq, rec; uint16_t lpi; uint32_t t0, end, since; } rhold_t;   /* (lpi, lpt: its place in the launcher's ring + 1, and the tick it began: ac_launch.h) */
/* THE LAUNCHER test (ac_launch.h): who sent the sound now going out (0 other, 1 an instrument live, 2 a slab, 3 the old loop) */
static uint8_t lch_src;
static int rn_act(void);
static int lch_on(void);
static int lch_stone(int inst);
static int lch_take(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, int held);
static void lch_let(int inst, int at, uint16_t t0);
static rhold_t rhold[RHO_N];
static rhold_t *rhold_cur;                       /* the held sound rvo is filling (0: a hit) */
static void rn_key_tx(int inst, int top, int i); /* (a key of an instrument, played by hand) */
static int32_t rm_lvl_eff(int inst);             /* (ac_hall.h: the pool moves the levels and the pans) */
static int32_t rm_pan_eff(int inst);
static void rflt(int mode, int32_t cut, int32_t res, int32_t fenv, int32_t ms) { sfx_filter(mode, cut + rc.bright, res, fenv, ms); rc.flt = 1; }
/* (2026-11-29, O28) the TONE of the next rvo (the waves from W_FM on): what happened, never a setting (a hit's velocity,
   how fast, how much stress). t0 where it starts, t1 where it settles over ms; ratio16 the second pitch, 16ths */
static void rtone(int32_t t0, int32_t t1, int32_t ms, int32_t ratio16) { sfx_tone(t0, t1, ms, ratio16); }
/* held oscillators in the room at once, all instruments together: a hold over RHO_OSC is played as a hit, so the
   synth's 22 voices always keep 14 for hits */
#define RHO_OSC 8
#ifdef DINGHY_HOST
static int rhold_mine(int inst) { int i, n = 0; for (i = 0; i < RHO_N; i++) n += rhold[i].on && !rhold[i].end && rhold[i].inst == inst; return n; }
#endif
static int rhold_osc(void)
{
    int i, n = rhold_cur && !rhold_cur->on ? rhold_cur->n : 0;
    for (i = 0; i < RHO_N; i++) if (rhold[i].on) n += rhold[i].n;
    return n;
}
/* the plucked and blown waves (W_STRING, W_PIPE) have six delay lines for the whole game (ac_synth.h SY_KS): the room's
   own instruments get shares, ROOTS 3 and CRYSTAL SEAM 2 (one line stays free). rks_take: may inst sound one, ms long
   from rc.delay? 0: it is over its share, and the note is played on the voice the kind had before */
#define RKS_N 5
static uint32_t rks_end[RKS_N];
static uint8_t rks_who[RKS_N];
static int rks_take(int inst, int32_t ms)
{
    int i, n = 0, share = inst == RI_ROOTS ? 3 : inst == RI_SEAM ? 2 : 0, fr = -1;
    for (i = 0; i < RKS_N; i++) {
        if ((int32_t)(rks_end[i] - fm1_ms) > 0) { if (rks_who[i] == inst) n++; }
        else if (fr < 0) fr = i;
    }
    if (n >= share || fr < 0) {
#ifdef DINGHY_HOST
        printf("%6u ms  strings: %d of %d sounding, its share: played on its old voice\n", fm1_ms, n, share);
#endif
        return 0;
    }
    rks_end[fr] = fm1_ms + rc.delay + (uint32_t)imax(ms, 1); rks_who[fr] = (uint8_t)inst;
    return 1;
}
static int rks_room(int inst)                    /* (O28 stage 3) lines inst may still take */
{
    int i, n = 0, f = 0, share = inst == RI_ROOTS ? 3 : inst == RI_SEAM ? 2 : 0;
    for (i = 0; i < RKS_N; i++) { if ((int32_t)(rks_end[i] - fm1_ms) > 0) n += rks_who[i] == inst; else f++; }
    return imin(share - n, f);
}
static void rks_give(int inst)                   /* (O28 stage 3) a held one let go: the line inst holds longest is free again */
{
    int i, b = -1;
    for (i = 0; i < RKS_N; i++) if (rks_who[i] == inst && (int32_t)(rks_end[i] - fm1_ms) > 0 && (b < 0 || (int32_t)(rks_end[i] - rks_end[b]) > 0)) b = i;
    if (b >= 0) rks_end[b] = fm1_ms;
}
static void rvo(int32_t note, uint32_t delay, int32_t dur, int wave, int32_t vol, int32_t att, int32_t det, int32_t pan)
{
    static const uint16_t BEND[9] = {64700, 65050, 65300, 65450, 0, 0, 0, 0, 0};   /* BEND under the middle: it falls; over: it rises into its note */
    if (rc.bend > 4 && !sy_x.gl) sfx_glide(-(rc.bend - 4) * 3, 50 + rc.bend * 10);
    if (!rc.flt && rc.bright < 0) sfx_filter(1, 112 + rc.bright * 2, 0, 0, 100);   /* darker than it is: a low-pass */
    rc.flt = 0;
    vol = (vol * rc.vol) >> 8;
    if (vol < 30) { sy_x.fmode = 0; sy_x.gl = 0; sy_mv_clear(&sy_x.mv); sy_tm_clear(&sy_x.tm); rc.sus = 160; rc.rel = 300; return; }
    if (rc.wet) sfx_bus_n((uint32_t)rc.wet);     /* (O28 stage 2) its stone under the water: through the pool's EFFECT (F1: rc.wet
                                                    eighths of it, the rest dry: the synth splits the voice, one add more) */
    if (rhold_cur && rc.sus > 0 && rhold_cur->n < RHO_HN && rhold_osc() < RHO_OSC) {   /* a held sound: it stays at its sustain until let go */
        sy_cls = MXC_OWN;                        /* (an instrument: its own VOLUME, not the SOUND MIXER's) */
        uint32_t h = sfx_hold_fx(note, rc.delay + delay, (uint32_t)wave, (uint32_t)imin(vol, 30000), (uint32_t)(att + rc.att), (uint32_t)imax(20, dur * rc.len >> 8),
                                 (uint32_t)rc.sus, (uint32_t)imax(20, rc.rel * rc.len >> 8), (uint32_t)rc.send, det, iclamp(pan + rc.pan, -84, 84), BEND[rc.bend], (uint32_t)rc.rs, (uint32_t)rc.drv);
        if (h) rhold_cur->h[rhold_cur->n++] = (uint16_t)h;
    } else {
        sy_cls = MXC_OWN;
        sfx_fx(note, rc.delay + delay, (uint32_t)imax(20, dur * rc.len >> 8), (uint32_t)wave, (uint32_t)imin(vol, 30000), (uint32_t)(att + rc.att),
               (uint32_t)rc.send, det, iclamp(pan + rc.pan, -84, 84), BEND[rc.bend], (uint32_t)rc.rs, (uint32_t)rc.drv);
    }
    rc.sus = 160; rc.rel = 300;
}
static void rm_std(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual);
static int32_t ri_k(int inst, int i);
/* (F1) an instrument's send into THE WATER: 0 dry .. 8; the wet bits follow it, and the last level over 0 is kept */
static void rm_wl_set(int i, int32_t v)
{
    rm.wl[i] = (uint8_t)iclamp(v, 0, 8);
    if (rm.wl[i]) { rm.wlast[i] = rm.wl[i]; rm.wet |= (uint8_t)(1u << i); } else rm.wet &= (uint8_t)~(1u << i);
#ifdef DINGHY_HOST
    printf("%6u ms  water send: %s %d (last %d)\n", fm1_ms, RD[i]->name, (int)rm.wl[i], (int)rm.wlast[i]);
#endif
}
static void rm_voice(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, uint32_t delay)
{
    static const uint16_t ATT[9] = {0, 3, 8, 16, 30, 60, 110, 190, 320}, LEN[13] = {70, 110, 160, 210, 256, 360, 512, 760, 1100,
                                                                                1500, 2000, 2700, 3600};   /* (9.. THE DRUM MILL's only) */
    const rinst_t *r = &ri[inst];
    int32_t k, any = 0;
    for (k = 0; k < RI_N; k++) any |= rmx[k].solo;
    if (rmx[inst].mute || (any && !rmx[inst].solo)) return;
    if (rn_deaf(inst)) return;
    vel = iclamp(vel, 1, 255); size = iclamp(size, 0, 7); qual = iclamp(qual, 0, 7);
    rc.vol = (96 + vel * 160 / 255) * rm_lvl_eff(inst) / 12 * rset.vol / 8 * rm_gain / 256;
    rc.pan = rm_pan_eff(inst); rc.send = imin(255, rmx[inst].echo * 30); rc.rs = imin(255, rmx[inst].rev * 30); rc.drv = rmx[inst].drv;
    rc.att = ATT[r->env[0]];
    if (sy_eng && (mi_up >> inst & 1u) && (sy_mv_place[inst] & 15u) == MVM_SWARM)
        rc.len = LEN[imin(r->env[1] + 4, 12)];   /* (MUTABLE: THE DRUM MILL's middle LENGTH is the longest ENV had, Ben
                                                    2026-12-14: "the default envelope length should be what is currently the
                                                    max length"; above it, longer still) */
    else rc.len = LEN[imin(r->env[1] + (inst == RI_ROOTS && sy_eng && !(mi_up & 1u)), 8)];   /* (MUTABLE: ROOTS one LENGTH
                                                    longer than its ENV says, Ben 2026-12-13) */
    rc.bend = r->env[2]; rc.bright = (r->env[3] - 4) * 6 + (rmx[inst].tone - 8) * 5;
    rc.delay = delay; rc.flt = 0; rc.sus = 160; rc.rel = 300; rc.wet = rm.water && !rm_own ? rm.wl[inst] : 0;   /* (not from the tunnel: the song has the EFFECT there) */
    if (rc.wet && rm.water == EF_PINGPONG) rc.send = imax(rc.send, 120);   /* (DRIPS is the echo side to side: a wet note always sends to it) */
    rm.pulse[inst] = imax(rm.pulse[inst], vel);
#ifdef DINGHY_HOST
    rm_heard++;
    if (getenv("HITLOG")) printf("%6u ms  room hit: %d kind %d deg %d vel %d +%u\n", fm1_ms, inst, kind, (int)deg, (int)vel, (unsigned)delay);   /* (tests/glomusic_test.sh) */
    if (inst == RI_SEAM && getenv("SEAMRUN")) printf("%6u ms  seam sound: kind %d, deg %d, vel %d, size %d, qual %d\n", fm1_ms, kind, (int)deg, (int)vel, (int)size, (int)qual);   /* (docs/seam-softer) */
#endif
#ifdef DINGHY_HOST
    {   /* (LPLOG=1: every sound of the room's that goes out, and who sent it: tests/launcher_test.sh) */
        static int8_t lg = -1;
        if (lg < 0) lg = getenv("LPLOG") ? 1 : 0;
        if (lg) printf("%6u ms  RV %s %d kind %d deg %d vel %d size %d qual %d tick %u%s\n", fm1_ms, lch_src == 1 ? "live" : lch_src == 2 ? "slab" : lch_src == 3 ? "loop" : "other",
                       inst, kind, (int)iclamp(deg, 0, 40), (int)vel, (int)size, (int)qual, (unsigned)(rm.tq8 >> 8), rhold_cur ? " held" : "");
    }
#endif
    sy_who = (uint8_t)(inst + 1);                /* (each of its notes knows whose it is: the four-way view's levels) */
    if (mi_on(inst)) mi_voice(inst, kind, deg, vel, size, qual); else rm_std(inst, kind, deg, vel, size, qual);
    sy_who = 0;
    sy_x.fmode = 0; sy_x.gl = 0; rc.wet = 0;
}
/* (2026-11-29, O28 stage 1) the firmware's own instruments' voices remade with the new waves, one instrument at a
   time: TONE is what happened (how hard the thing was met). 1: done; 0: the kind sounds as before (rm_std) */
static uint8_t rroo_tone;                        /* (O28 stage 3) the wind's strength as a root began to hum */
static int rm_roots(int kind, int32_t n, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    static const uint8_t PT[8] = {12, 14, 16, 17, 19, 21, 23, 26};
    if (sy_eng) switch (kind) {                  /* (2026-12-16, Ben: "Often times with the pods I feel like I'm hearing more of the noise than the
                                                    note") through MUTABLE: first the note, at every knock, and fewer notes of the
                                                    engine's 24 to one knock (a POD took three noises, and a string only when hit
                                                    hard and one of three was free; NUT, BELL, GOURD a click or a puff more) */
    case SK_POD:                                 /* its note, longer the harder and the LONGER; the seeds a breath over it */
        rtone(40 + vel / 3, 20, 160 + size * 20, 0); rvo(n + 12, 0, 180 + vel + size * 24 + ri_k(RI_ROOTS, 2), W_PD, 1900, 1, 0, 0);
        rflt(2, 98 + qual * 3, 90, 0, 40); rvo(60, 0, 24 + size * 8, W_HAT, 1300, 0, 0, 0);
        return 1;
    case SK_NUT:
        rtone(vel, vel / 4, 40 + size * 14, 0); rvo(n + 24, 0, 90 + size * 26, W_PD, 2900, 0, 0, 0);
        return 1;
    case SK_BELL:
        rtone(40 + vel * 3 / 4, 8, 480 + size * 120, 56); rvo(n + 24, 0, 480 + size * 120, W_FM, 1900, 0, 0, 0);   /* (shorter by nearly half, 2026-12-16,
                                                    Ben: CHIMES' bells cut one another off) */
        if (vel >= 150) rvo(n + 24 + PT[qual], 0, 260 + size * 70, W_SINE, 1000, 0, 9, 25);   /* (its second partial: struck hard) */
        return 1;
    case SK_GOURD:
        sfx_glide(7 + qual, 30 + size * 6);
        rtone(vel * 2 / 3, vel / 4, 170 + size * 60, 0); rvo(n, 0, 200 + size * 60, W_FOLD, 6400, 0, 0, 0);
        return 1;
    case SK_HUSK:                                /* a snare still, its drum over its noise */
        rflt(2, 84 + qual * 2, 30, 0, 60); rvo(n + 36, 0, 60 + size * 18, W_NES, 1700, 0, 0, 0);
        sfx_glide(5, 40); rvo(n + 12, 0, 130 + size * 14, W_TRI, 2200, 0, 0, 0);
        return 1;
    default: break;
    }
    switch (kind) {
    case SK_POD: {                               /* a seed rattle: today's hiss, crackle under it (as many as it was met hard) */
        int32_t stiff = ri_k(RI_ROOTS, 3), len = ri_k(RI_ROOTS, 2), ms;
        rflt(2, 98 + qual * 3, 90, 0, 40); rvo(60, 0, 30 + size * 14, W_HAT, 2000, 0, 0, 0);
        rflt(2, 101 + qual * 3, 90, 0, 40); rvo(60, 18, 24 + size * 10, W_HAT, 1100, 0, 0, 0);
        rtone(vel, vel / 3, 60 + size * 20, 0); rvo(n + 24, 0, 50 + size * 16, W_CRACK, 4000, 0, 0, 0);
        ms = 500 + len * 10;                     /* knocked hard: its root rings, as bright as it is STIFF, as long as it is LONG */
        if (vel >= 140 && rks_take(RI_ROOTS, ms)) { rtone(70 + stiff * 3 / 2, 30 + stiff, ms, 0); rvo(n, 0, ms, W_STRING, 5400, 0, 0, 0); }
        return 1; }
    case SK_ROO_HUM: {                           /* (stage 3) a long root humming: a reed, quiet, its breath the wind (a share of
                                                    ROOTS' three strings: none free, no hum) */
        int32_t ms = rhold_cur && rhold_cur->end ? (int32_t)(rhold_cur->end - fm1_ms) : 20000;
        if (!rks_take(RI_ROOTS, ms)) return 1;
        rtone(rroo_tone, rroo_tone, 0, 0); rvo(n + 12, 0, 600, W_PIPE, 1300, 160, 0, 0);
        return 1; }
    case SK_NUT:                                 /* a wooden knock: the cycle bent as far as it was met hard */
        rtone(vel, vel / 4, 40 + size * 14, 0); rvo(n + 24, 0, 60 + size * 22, W_PD, 3400, 0, 0, 0);
        rvo(n + 43, 0, 26, qual >= 3 ? W_SQUARE : W_TRI, 500 + qual * 120, 0, 0, 0);
        return 1;
    case SK_BELL:                                /* a real bell: FM at 3.5, bright as it was met, closing as it rings */
        rtone(40 + vel * 3 / 4, 8, 800 + size * 220, 56); rvo(n + 24, 0, 800 + size * 220, W_FM, 2200, 0, 0, 0);
        rvo(n + 24 + PT[qual], 0, 400 + size * 120, W_SINE, 1000, 0, 9, 25);
        rvo(n + 55, 0, 90, W_SINE, 600, 0, 0, -25);
        return 1;
    case SK_GOURD:                               /* a hollow note that bends: folded as far as it was met hard */
        sfx_glide(12 + qual * 2, 36 + size * 8);
        rtone(vel * 2 / 3, vel / 4, 170 + size * 60, 0); rvo(n - 12, 0, 170 + size * 60, W_FOLD, 11000, 0, 0, 0);
        rflt(1, 80, 0, 0, 30); rvo(60, 0, 16, W_HAT, 900, 0, 0, 0);
        return 1;
    case SK_HUSK:                                /* dry and thin: the old consoles' noise */
        rflt(2, 84 + qual * 2, 30, 0, 60); rvo(n + 36, 0, 80 + size * 26, W_NES, 3000, 0, 0, 0);
        sfx_glide(5, 40); rvo(n + 12, 0, 80, W_TRI, 1900, 0, 0, 0);
        return 1;
    }
    return 0;
}
/* ooze's chords, steps of the scale from the part's note, by its QUALITY (-1: none) */
static const int8_t RM_OZCH[8][4] = {{0, 4, -1, -1}, {0, 2, 4, -1}, {0, 3, 4, -1}, {0, 2, 4, 6}, {0, 2, 4, 8}, {0, 4, 9, -1}, {0, 1, 4, -1}, {0, 3, 6, 9}};
static uint8_t rge_tone;                         /* (O28 stage 3) where THE GEODE stood when a stone came to rest in its ooze: the choir's vowel */
static int rm_geode(int kind, int32_t n, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    int32_t d = n + 36 - 12 * (size / 3);
    switch (kind) {
    case SK_CRYSTAL:                             /* FM glass: as bright as it was met hard, closing as it rings */
        rtone(24 + vel * 2 / 3, 14, 260 + size * 70, 56); rvo(d, 0, 500 + size * 220, W_FM, 3000, 1, 0, 0);
        rvo(d + 12, 0, 260 + size * 90, W_SINE, 900, 1, 0, 20);
        if (qual >= 3) rvo(d + 19, 0, 200 + size * 60, qual >= 6 ? W_TRI : W_SINE, 300 + qual * 110, 1, 7, -20);
        return 1;
    case SK_GE_LAST:                             /* its last hit before it breaks: the ring, a sour clang, so a break is heard coming */
        rtone(60 + vel * 3 / 4, 40, 300 + size * 80, 23); rvo(d, 0, 500 + size * 220, W_RING, 4200, 1, 0, 0);
        rvo(d + 12, 0, 260 + size * 90, W_SINE, 900, 1, 0, 20);
        return 1;
    case SK_OOZE: {                              /* (stage 3) a stone at rest in the ooze: its chord sung, three voices held, the
                                                    vowel where the geode stood, moving on by 96 over a second (a hit: as before) */
        int k;
        if (!rhold_cur) return 0;
        for (k = 0; k < 3; k++) {
            if (RM_OZCH[qual][k] < 0) continue;
            rtone(rge_tone, rge_tone + 96, 1000, 0);
            rvo(rm_note(RI_GEODE, deg + RM_OZCH[qual][k]) + 12, (uint32_t)k * 9u, 900 + size * 250, W_VOICE, 7500, 24 + size * 10, k * 3 - 4, (k - 1) * 36);
        }
        return 1; }
    }
    return 0;
}
static int rm_rack(int kind, int32_t n, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    int32_t d = n - (size >= 5 ? 12 : 0);
    switch (kind) {
    case SK_RK_FLAT:                             /* a square an octave under its saw, through the acid's own filter */
        rflt(1, 46 + vel / 9, 110 + qual * 17, 12 + vel / 8 + qual * 3, 120 + size * 28);
        rtone(170, 170, 0, 0); rvo(d, 0, 200 + size * 55, W_SUB, 6100, 1, 0, 0);
        return 1;
    case SK_RK_SPRING:                           /* sync: as bright as it landed hard, closing as it flies */
        rtone(40 + vel * 3 / 4, 10, 200 + size * 30, 0); rvo(d, 0, 260 + size * 40, W_SYNC, 6600, 1, 0, 0);
        return 1;
    case SK_RK_TWIN:                             /* five saws a little apart: QUALITY how far */
        rflt(1, n + 26 + vel / 10, 40, 10, 200); rtone(60 + qual * 14, 60 + qual * 14, 0, 0);
        rvo(d, 0, 320 + size * 50, W_SWARM, 9400, 1, 0, 0);
        return 1;
    }
    return 0;
}
static int32_t rsea_ms = 2000;                   /* (O28 stage 3) how long a singing crystal has until it breaks, as far as is known */
/* (2026-11-30, made gentler: Ben found the seam "a bit too harsh", above all the noise as crystals break under stress)
   a crystal's ring never higher than G7 (3.1 kHz): a partial over it sounds an octave down */
static int32_t rsea_cap(int32_t x) { while (x > 103) x -= 12; return x; }
/* a crystal giving way: a soft, dark, brief breath of noise under it (low-passed near 1 kHz, 120 ms, some 19 dB under
   the break; until 2026-11-30 a bare crackle at 10000 for 420 ms, whose clicks were the loudest thing in the seam) */
static void rsea_breath(int32_t n, int32_t vol)
{
    rflt(1, 84, 20, 0, 60); rvo(n + 48, 0, 120, W_NOISE, vol, 4, 0, 0);
}
static int rm_seam(int kind, int32_t n, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    int32_t d = n + 36 - 12 * (size / 3);
    if (sy_eng) switch (kind) {                  /* (2026-12-16, Ben: "CRYSTAL SEAM then felt over powering") through MUTABLE: fewer of the engine's
                                                    notes to a crystal, a little shorter, and softer, as ROOTS' (docs/MUTABLE.md) */
    case SK_CRYSTAL:
        rtone(20 + vel / 2, 14, 260 + size * 70, 32); rvo(rsea_cap(d), 0, 420 + size * 170, W_FM, 2500, 1, 0, 0);
        if (qual >= 5) rvo(rsea_cap(d + 19), 0, 200 + size * 60, qual >= 6 ? W_TRI : W_SINE, 250 + qual * 90, 1, 7, -20);
        return 1;
    case SK_BELL: {
        static const uint8_t PT[8] = {12, 14, 16, 17, 19, 21, 23, 26};
        rtone(32 + vel / 2, 8, 900 + size * 220, 56); rvo(n + 24, 0, 900 + size * 220, W_FM, 1750, 0, 0, 0);
        if (vel >= 150) rvo(rsea_cap(n + 24 + PT[qual]), 0, 400 + size * 100, W_SINE, 800, 0, 9, 25);
        return 1; }
    case SK_SALT:
        rvo(n + 36, 0, 40 + size * 12, W_NES, 1400, 0, 0, 0);
        return 1;
    case SK_OPAL:
        rflt(1, n + 40, 30, 0, 100);
        sfx_move(45, 150, 12, 0, 0, 0); rtone(30 + qual * 20, 30 + qual * 20, 0, 0); rvo(n + 24, 0, 600 + size * 170, W_SWARM, 5900, 12, 0, 0);
        return 1;
    case SK_CRACK:                               /* (two steps up in place of three, the breath under them) */
        d -= d + 24 - rsea_cap(d + 24);
        rvo(d + 12, 0, 300, W_SINE, 1500, 0, 0, -30); rvo(d + 24, 50, 420, W_SINE, 1300, 0, 0, 30);
        rsea_breath(n, 400);
        return 1;
    default: break;
    }
    switch (kind) {
    case SK_CRYSTAL:                             /* QUARTZ: FM glass, as bright as it was met hard (gentler: less bright at the top) */
        rtone(20 + vel / 2, 14, 260 + size * 70, 32); rvo(rsea_cap(d), 0, 500 + size * 220, W_FM, 3000, 1, 0, 0);
        rvo(rsea_cap(d + 12), 0, 260 + size * 90, W_SINE, 900, 1, 0, 20);
        if (qual >= 3) rvo(rsea_cap(d + 19), 0, 200 + size * 60, qual >= 6 ? W_TRI : W_SINE, 300 + qual * 110, 1, 7, -20);
        return 1;
    case SK_BELL: {                              /* AMETHYST: a longer FM bell, at 3.5 (gentler: met hard, less bright) */
        static const uint8_t PT[8] = {12, 14, 16, 17, 19, 21, 23, 26};
        rtone(32 + vel / 2, 8, 1200 + size * 300, 56); rvo(n + 24, 0, 1200 + size * 300, W_FM, 2200, 0, 0, 0);
        rvo(rsea_cap(n + 24 + PT[qual]), 0, 400 + size * 120, W_SINE, 1000, 0, 9, 25);
        rvo(rsea_cap(n + 55), 0, 90, W_SINE, 600, 2, 0, -25);
        return 1; }
    case SK_SALT:                                /* the old consoles' noise, tuned by the note (its tick darker: was a band at 8 kHz) */
        rvo(n + 36, 0, 40 + size * 12, W_NES, 1300, 0, 0, 0);
        rflt(2, 98, 80, 0, 30); rvo(60, 0, 18, W_HAT, 1000, 0, 0, 0);
        return 1;
    case SK_OPAL:                                /* five saws with a slow sway: QUALITY how far apart */
        rflt(1, n + 40, 30, 0, 100);
        sfx_move(45, 150, 12, 0, 0, 0); rtone(30 + qual * 20, 30 + qual * 20, 0, 0); rvo(n + 24, 0, 700 + size * 200, W_SWARM, 7400, 12, 0, 0);
        if (qual >= 4) rvo(n + 31, 20, 500 + size * 150, W_SINE, 800, 12, 0, 0);
        return 1;
    case SK_CRACK:                               /* a QUARTZ breaks: a chime that climbs, a dark tick and a breath under it */
        rflt(2, 90, 40, 0, 40); rvo(60, 0, 45, W_HAT, 1100, 1, 0, 0);
        d -= d + 24 - rsea_cap(d + 24);          /* (the chime down an octave together while its top is over G7: it still climbs) */
        rvo(d + 12, 0, 300, W_SINE, 1800, 0, 0, -30); rvo(d + 19, 35, 300, W_SINE, 1600, 0, 0, 30); rvo(d + 24, 70, 420, W_SINE, 1500, 0, 0, 0);
        rsea_breath(n, 450);
        return 1;
    case SK_SEA_SING:                            /* (stage 3) a thin FM tone, quiet, climbing to the break (gentler: it climbs less far) */
        rtone(30, 150, rsea_ms, 32); rvo(n + 36, 0, 700, W_FM, 400, 240, 0, 0);
        return 1;
    case SK_SEA_KIN: {                           /* (stage 3) a kin answers out loud, quietly, on a string (over the seam's
                                                    share of two: on the shard's voice, as before) */
        int32_t ms = 700 + size * 120;
        if (!rks_take(RI_SEAM, ms)) { rm_std(RI_SEAM, SK_SHARD, deg, vel, size, qual); return 1; }
        rtone(90 + qual * 12, 0, 0, 0); rvo(n + 24, 0, ms, W_STRING, 2300 - vel * 6, 0, 0, 0);
        return 1; }
    case SK_SEA_BRK:                             /* another kind breaks: the breath under its own sound */
        rsea_breath(n, 750);
        return 1;
    }
    return 0;
}
/* one of the firmware's own sounds (SK_...), on the voice rm_voice has set up */
static void rm_std(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    const int8_t (*CH)[4] = RM_OZCH;
    int32_t n = rm_note(inst, deg), k, d;
    if (!mi_on(inst) && (inst == RI_ROOTS ? rm_roots(kind, n, deg, vel, size, qual) : inst == RI_GEODE ? rm_geode(kind, n, deg, vel, size, qual)
                      : inst == RI_RACK ? rm_rack(kind, n, deg, vel, size, qual) : rm_seam(kind, n, deg, vel, size, qual))) return;
    switch (kind) {
    case SK_CLICK:
        rflt(2, 96 + qual * 3, 110, 0, 40); rvo(60, 0, 22 + size * 6, W_HAT, 1500, 0, 0, 0);
        rvo(n + 48, 0, 14, W_SQUARE, 500, 0, 0, 0);
        break;
    case SK_CRYSTAL:
        d = n + 36 - 12 * (size / 3);
        rvo(d, 0, 500 + size * 220, W_SINE, 3000, 1, 0, 0);
        rvo(d + 12, 0, 260 + size * 90, W_SINE, 900, 1, 0, 20);
        if (qual >= 3) rvo(d + 19, 0, 200 + size * 60, qual >= 6 ? W_TRI : W_SINE, 300 + qual * 110, 1, 7, -20);
        break;
    case SK_CRACK:
        d = n + 36 - 12 * (size / 3);
        rflt(2, 104, 60, 0, 60); rvo(60, 0, 90, W_HAT, 2600, 0, 0, 0);
        rvo(d + 12, 0, 300, W_SINE, 1800, 0, 0, -30); rvo(d + 19, 35, 300, W_SINE, 1600, 0, 0, 30); rvo(d + 24, 70, 420, W_SINE, 1500, 0, 0, 0);
        break;
    case SK_ACID: case SK_SLIDE:
        d = n - (size >= 5 ? 12 : 0);
        rflt(1, 46 + vel / 9, 110 + qual * 17, 12 + vel / 8 + qual * 3, kind == SK_SLIDE ? 300 : 120 + size * 28);
        if (kind == SK_SLIDE && rm.last_acid[inst]) sfx_glide(rm.last_acid[inst] - d, 70);
        if (kind == SK_SLIDE && rhold_cur && inst == RI_RACK && !mi_on(inst)) { sfx_move(22, 0, 0, 0, 7, 0); rc.sus = 88; rc.vol = rc.vol * 3 / 4; }   /* (O28 stage 3: a STICKY cap held, its filter swaying, as loud as its hit) */
        rvo(d, 0, kind == SK_SLIDE ? 360 + size * 60 : 200 + size * 55, qual & 1 ? W_SQUARE : W_SAW, qual & 1 ? 5200 : 3800, 1, 0, 0);
        rm.last_acid[inst] = (uint8_t)d;
        break;
    case SK_MOSS:                                /* a noise engine: noise through a filter that the note tunes */
        rflt(qual < 3 ? 1 : 2, n + (qual < 3 ? 24 : 36), 30 + qual * 28, qual >= 5 ? 10 : 0, 80 + size * 30);
        rvo(60, 0, 40 + size * size * 14, W_HAT, qual < 3 ? 5200 : 3400 + qual * 500, size * 3, 0, 0);
        if (qual >= 6) { rflt(2, n + 48, 200, 0, 60); rvo(n + 60, 0, 30 + size * size * 8, W_NOISE, 1500, size * 2, 0, 30); }
        break;
    case SK_OOZE:                                /* a chord out of the scale, on the part's note */
        for (k = 0; k < 4; k++) {
            if (CH[qual][k] < 0) continue;
            d = rm_note(inst, deg + CH[qual][k]) + 12;
            rvo(d, (uint32_t)k * 9u, 900 + size * 250, qual & 1 ? W_TRI : W_SINE, 1700, 24 + size * 10, k * 3 - 4, (k - 1) * 36);
        }
        if (size >= 4) rvo(n, 0, 900 + size * 200, W_SINE, 1800, 30, 0, 0);
        break;
    case SK_POD:
        rflt(2, 98 + qual * 3, 90, 0, 40); rvo(60, 0, 30 + size * 14, W_HAT, 2000, 0, 0, 0);
        rflt(2, 101 + qual * 3, 90, 0, 40); rvo(60, 18, 24 + size * 10, W_HAT, 1100, 0, 0, 0);
        break;
    case SK_NUT:
        rvo(n + 24, 0, 60 + size * 22, qual >= 5 ? W_TRI : W_SINE, 3400, 0, 0, 0);
        rvo(n + 43, 0, 26, qual >= 3 ? W_SQUARE : W_TRI, 500 + qual * 120, 0, 0, 0);
        break;
    case SK_BELL: {
        static const uint8_t PT[8] = {12, 14, 16, 17, 19, 21, 23, 26};
        rvo(n + 24, 0, 800 + size * 220, W_SINE, 2200, 0, 0, 0);
        rvo(n + 24 + PT[qual], 0, 400 + size * 120, W_SINE, 1000, 0, 9, 25);
        rvo(n + 55, 0, 90, W_SINE, 600, 0, 0, -25);
        break; }
    case SK_GOURD:
        sfx_glide(12 + qual * 2, 36 + size * 8);
        rvo(n - 12, 0, 170 + size * 60, W_SINE, 6400, 0, 0, 0);
        rflt(1, 80, 0, 0, 30); rvo(60, 0, 16, W_HAT, 900, 0, 0, 0);
        break;
    case SK_HUSK:
        rflt(2, 84 + qual * 2, 30, 0, 60); rvo(60, 0, 80 + size * 26, W_HAT, 3000, 0, 0, 0);
        sfx_glide(5, 40); rvo(n + 12, 0, 80, W_TRI, 1900, 0, 0, 0);
        break;
    case SK_SALT:
        rvo(n + 36, 0, 40 + size * 12, W_SQUARE, 1300, 0, 0, 0);
        rflt(2, 108, 80, 0, 30); rvo(60, 0, 18, W_HAT, 1300, 0, 0, 0);
        break;
    case SK_OPAL:
        for (k = -1; k <= 1; k++) rvo(n + 24, 0, 700 + size * 200, W_SINE, 1500, 12, k * (6 + qual), k * 50);
        if (qual >= 4) rvo(n + 31, 20, 500 + size * 150, W_SINE, 800, 12, 0, 0);
        break;
    default:                                     /* SK_SHARD */
        rvo(n + 36 + (qual & 1 ? 12 : 0), 0, 150 + size * 30, W_SINE, 1100, 0, 0, (int32_t)(ihash((uint32_t)(deg * 7 + vel)) % 120u) - 60);
        break;
    }
}
/* a hit in an instrument's world: heard now (at this step of the frame), and recorded if REC is on */
static void rm_hit(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    if (lch_stone(inst)) return;                  /* (THE LAUNCHER: it plays a slab, its world is stone: nothing of it live) */
    lch_src = 1; rm_voice(inst, kind, deg, vel, size, qual, (uint32_t)rm.sub); lch_src = 0;
    lch_take(inst, kind, deg, vel, size, qual, 0);   /* (THE LAUNCHER: into the last bars) */
}
/* a held sound let go, delay_ms from now (one held by a key goes onto the loop now, if REC was on when it began) */
static void rhold_let(rhold_t *s, uint32_t delay)
{
    uint32_t k;
    if (!s->on) return;
    if (sy_qw - sy_qr + s->n > SY_QN) { s->end = fm1_ms | 1u; return; }   /* (2026-12-16: the synth's queue full, where a let-go was dropped and its
                                                    note went on: asked again every frame, rhold_service) */
    s->on = 0;
    if (s->inst == RI_ROOTS && s->kind == SK_ROO_HUM && !s->end && !mi_on(RI_ROOTS)) rks_give(RI_ROOTS);   /* (O28 stage 3: a hum's string free again) */
    if (s->lpi) { lch_let(s->inst, s->lpi, s->lpt); s->lpi = 0; }   /* (THE LAUNCHER: how long it was held) */
    for (k = 0; k < s->n; k++) sfx_release_in(s->h[k], delay);
}
/* a held sound: as rm_voice, its notes kept until let go (len_ms 0: by rm_let; else that long). Since O28 the
   firmware's own instruments hold too (ri_hold, ri_let), through the same table; past RHO_OSC held oscillators in the
   room a note of it is a hit */
static rhold_t *rm_hold(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, uint32_t delay, uint32_t len_ms)
{
    rhold_t *s = 0;
    int i;
    for (i = 0; i < RHO_N; i++) if (!rhold[i].on) { s = &rhold[i]; break; }
    if (!s) {                                    /* (all sixteen held: the one held longest is let go for it) */
        for (s = &rhold[0], i = 1; i < RHO_N; i++) if ((int32_t)(rhold[i].since - s->since) < 0) s = &rhold[i];
        rhold_let(s, 0);
    }
    s->n = 0; s->inst = (uint8_t)inst; s->kind = (uint8_t)kind; s->deg = (uint8_t)iclamp(deg, 0, 40); s->vel = (uint8_t)iclamp(vel, 1, 255);
    s->sq = (uint8_t)(iclamp(size, 0, 7) << 4 | iclamp(qual, 0, 7)); s->rec = 0; s->lpi = 0; s->since = fm1_ms;
    s->end = len_ms ? (fm1_ms + delay + len_ms) | 1u : 0u;
    rhold_cur = s; rm_voice(inst, kind, deg, vel, size, qual, delay); rhold_cur = 0;
    s->on = 1;
    return s;
}
/* by a key (a->hold, a->let): onto the loop when it is let go */
static void rm_hold_key(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual)
{
    rhold_t *s;
    if (lch_stone(inst)) return;                  /* (THE LAUNCHER: stone, nothing live) */
    lch_src = 1; s = rm_hold(inst, kind, deg, vel, size, qual, (uint32_t)rm.sub, 0); lch_src = 0;
    if (s) { s->lpi = (uint16_t)lch_take(inst, kind, deg, vel, size, qual, 1); s->lpt = (uint16_t)(rm.tq8 >> 8); }
    else lch_take(inst, kind, deg, vel, size, qual, 0);
}
static void rm_let(int inst, int kind, int32_t deg)
{
    int i;
    deg = iclamp(deg, 0, 40);
    for (i = 0; i < RHO_N; i++) { rhold_t *s = &rhold[i]; if (s->on && !s->end && s->inst == inst && s->kind == kind && s->deg == deg) rhold_let(s, (uint32_t)rm.sub); }
}
/* (O28) the firmware's own instruments: something rests (a pod on a sticky cap, a stone in the ooze), and lifts. As
   a loaded instrument's a->hold and a->let: onto the loop with its length, over the link, into the MUSIC ROOM LOOP */
static void ri_hold(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual) { rm_hold_key(inst, kind, deg, vel, size, qual); }
static void ri_let(int inst, int kind, int32_t deg) { rm_let(inst, kind, deg); }
static void rm_let_keys(void) { int i; for (i = 0; i < RHO_N; i++) if (rhold[i].on && !rhold[i].end) rhold_let(&rhold[i], 0); }   /* (out of the room) */
/* every frame (40-60 ms apart), wherever the player is: the loop's held sounds let go on time, and nothing held for ever */
static void rhold_service(void)
{
    int i;
    for (i = 0; i < RHO_N; i++) {
        rhold_t *s = &rhold[i];
        if (!s->on) continue;
        if (s->end) { int32_t d = (int32_t)(s->end - fm1_ms); if (d < 90) rhold_let(s, (uint32_t)imax(d, 0)); }
        else if (fm1_ms - s->since > 20000u) rhold_let(s, 0);
    }
}
/* a hit of the loop (or of a song of the loop) heard, delay ms on: one kept as held, held as long. step: ticks Q8 in 10 ms */
static void rm_play_ev(int inst, int kind, int32_t deg, int32_t vel, int32_t size, int32_t qual, uint32_t lticks, uint32_t delay, uint32_t step)
{
    if (lticks && step) {
#ifdef DINGHY_HOST
        printf("%6u ms  the loop holds a sound for %u ticks, %s\n", fm1_ms, (unsigned)lticks, RD[inst]->name);
#endif
        rm_hold(inst, kind, deg, vel, size, qual, delay, lticks * 2560u / step);
    } else rm_voice(inst, kind, deg, vel, size, qual, delay);
}
#include "ac_launch.h"                         /* THE LAUNCHER (docs/LAUNCHER.md) */
/* (2026-12-16, Ben: "a single note stayed held for a very long time even if stop") what one of the firmware's own
   instruments holds, let go: stopped, or its parts changed, when the part that held a note may no longer say which */
static void ri_let_all(int inst) { if (!mi_on(inst)) lch_let_all(inst, 0); }
/* HOME in the room: a tap acts as it is let go; held, the Hat comes with his topics (ac_rhat.h) */
#define RHOME_MS 600
static struct { int32_t t; uint8_t down; } rhome;
static int rm_home(int32_t dt)                   /* 0: nothing; 1: a tap, just let go; 2: held long enough */
{
    if (BDOWN(BTN_HOME)) { rhome.down = 1; rhome.t = 0; }
    if (!rhome.down) return 0;
    if (BHELD(BTN_HOME)) { rhome.t += dt; if (rhome.t >= RHOME_MS) { rhome.down = 0; return 2; } return 0; }
    rhome.down = 0;
    return 1;
}
static void rhat_call(int from);
/* a part of an instrument struck: its kind's sound, its flash */
static void ri_strike(int inst, int s, int32_t vel)
{
    const rpart_t *p = &ri[inst].p[s];
    ri[inst].fl[s] = 255;
    if (RD[inst]->ksnd[p->what] == SK_NONE) return;   /* (nothing there, and nothing to hear) */
    rm_hit(inst, RD[inst]->ksnd[p->what], p->note, vel, p->size, p->qual);
}
/* a law as the world feels it: the knob plus its swing, in sixteenths of a click */
static int32_t ri_k(int inst, int i)
{
    static const uint16_t PER[6] = {96, 192, 384, 768, 1536, 3072};
    const rinst_t *r = &ri[inst];
    int32_t v = r->k[i] * 16, mx = RD[inst]->kmax[i] * 16;
    if (r->lfo_on && r->lfo[i]) {
        uint32_t per = PER[r->lfo_rate % 6u];
        v += (isin((int32_t)(((rm.tq8 >> 4) % (per * 16u)) * 4096u / per)) * (int32_t)r->lfo[i] * mx / 8) >> 15;
    }
    return iclamp(v, 0, mx);
}
/* a boundary of the clock went by in this step: every `per` ticks, `off` ticks late. *idx gets which one */
static int rm_cross(uint32_t per, uint32_t off, uint32_t *idx)
{
    uint32_t a = ((rm.ptq8 >> 8) + per * 64u - off) / per, b = ((rm.tq8 >> 8) + per * 64u - off) / per;
    if (idx) *idx = b;
    return a != b;
}

/* ---------------------------------------------------------------- layouts: scatter, and the layout tending itself */
static void ri_touch(int inst)                   /* the layout was changed by hand: it is the player's own now */
{
    rinst_t *r = &ri[inst];
    int s;
    ri_let_all(inst);
    for (s = 0; s < RP_N; s++) r->mine[s] = r->p[s];
    r->algo = 0; rm.dirty = 1;
    RD[inst]->init();
}
static void ri_scatter(int inst)
{
    rinst_t *r = &ri[inst];
    const rdesc_t *d = RD[inst];
    int s, n = 0, kinds[8], rep = rm.scv[SCR_REPEAT], span = rep == 2 ? 8 : rep == 3 ? 4 : 16, run_kind = 0, run_left = 0;
    for (s = 1; s < d->nkind; s++) if (rm.sc_mask >> s & 1u) kinds[n++] = s;
    for (s = 0; s < RP_N; s++) {
        rpart_t q = r->p[s];
        int src = rep == 1 && s >= 8 ? 15 - s : s % span;
        if (rm.scv[SCR_WHERE] && !(r->hand >> s & 1u)) continue;
        if (src != s) { r->p[s] = r->p[src]; continue; }
        if (run_left > 0) { q.what = (uint8_t)run_kind; run_left--; }
        else {
            q.what = n && (int32_t)(ac_rnd() % 8u) < rm.scv[SCR_FILL] ? (uint8_t)kinds[ac_rnd() % (uint32_t)n] : 0u;
            run_kind = q.what; run_left = rm.scv[SCR_CLUMP] ? (int)(ac_rnd() % (uint32_t)(rm.scv[SCR_CLUMP] + 1)) : 0;
        }
        if (rm.scv[SCR_SIZES] == 1) q.size = r->p[0].size;
        else if (rm.scv[SCR_SIZES] == 2) q.size = (uint8_t)(2u + ac_rnd() % 3u);
        else if (rm.scv[SCR_SIZES] == 3) q.size = (uint8_t)(ac_rnd() % 8u);
        if (rm.scv[SCR_NOTES] == 1) q.note = (uint8_t)(s * 14 / 15);
        else if (rm.scv[SCR_NOTES] == 2) q.note = (uint8_t)(ac_rnd() % 12u);
        else if (rm.scv[SCR_NOTES] == 3) q.note = (uint8_t)((ac_rnd() % 5u) * 2u);
        else if (rm.scv[SCR_NOTES] == 4) q.note = r->p[0].note;
        if (rm.scv[SCR_QUALS] == 1) q.qual = (uint8_t)(2u + ac_rnd() % 3u);
        else if (rm.scv[SCR_QUALS] == 2) q.qual = (uint8_t)(ac_rnd() % 8u);
        r->p[s] = q;
    }
    ri_touch(inst);
    sfx(84, 0, 60, W_SQUARE, 900, 0, 60); sfx(91, 50, 60, W_SQUARE, 900, 0, 60); sfx(96, 100, 90, W_SQUARE, 900, 0, 60);
}
static const char *const ARP_NAME[4] = {"TURN", "CREEP", "SWAP", "BLOOM"};
static void ri_tend(int inst)                    /* ARP: once every so many bars the layout changes a little by itself */
{
    rinst_t *r = &ri[inst];
    int s, k, amt = 1 + r->ar[2];
    ri_let_all(inst);
    if (r->ar[3] && r->arp_n >= 8) {             /* home again */
        for (s = 0; s < RP_N; s++) r->p[s] = r->mine[s];
        r->arp_n = 0; RD[inst]->init(); return;
    }
    r->arp_n++;
    for (k = 0; k < (r->ar[0] == 0 ? 1 : amt); k++) {
        int a = (int)(ac_rnd() % RP_N), b = (a + 1 + (int)(ac_rnd() % 3u)) % RP_N;
        rpart_t t;
        switch (r->ar[0]) {
        case 0: t = r->p[RP_N - 1]; for (s = RP_N - 1; s > 0; s--) r->p[s] = r->p[s - 1]; r->p[0] = t; break;   /* the whole pattern one part round */
        case 1:                                  /* something creeps onto the bare part beside it */
            for (s = 0; s < RP_N && !(r->p[(a + s) % RP_N].what && !r->p[(a + s + 1) % RP_N].what); s++) ;
            if (s < RP_N) { r->p[(a + s + 1) % RP_N] = r->p[(a + s) % RP_N]; if (ac_rnd() & 1u) r->p[(a + s) % RP_N].what = 0; }
            break;
        case 2: t = r->p[a]; r->p[a] = r->p[b]; r->p[b] = t; break;
        default: {                               /* one part comes up new, of a kind already here */
            uint8_t w = r->p[b].what ? r->p[b].what : (uint8_t)(1u + ac_rnd() % (uint32_t)(RD[inst]->nkind - 1));
            r->p[a].what = r->p[a].what ? 0u : w; r->p[a].note = (uint8_t)(ac_rnd() % 10u); r->p[a].size = (uint8_t)(1u + ac_rnd() % 5u);
            break; }
        }
    }
    RD[inst]->init();
}
static void ri_load_algo(int inst, int n)
{
    rinst_t *r = &ri[inst];
    int s;
    ri_let_all(inst);
    if (n == 0) for (s = 0; s < RP_N; s++) r->p[s] = r->mine[s];
    else RD[inst]->layout(n);
    r->algo = (uint8_t)n; r->arp_n = 0;
    RD[inst]->init();
}
static void ri_defaults(int inst)
{
    rinst_t *r = &ri[inst];
    const rdesc_t *d = RD[inst];
    int i;
    for (i = 0; i < (int)sizeof *r; i++) ((uint8_t *)r)[i] = 0;
    for (i = 0; i < 4; i++) { r->k[i] = d->kdef[i]; r->sq[i] = d->sqdef[i]; r->env[i] = 4; }
    r->ar[0] = 0; r->ar[1] = 1; r->ar[2] = 0; r->ar[3] = 1;
    r->sel = d->seldef; r->lfo_rate = 2; r->lfo_on = 1; r->run = 1; r->hand = 1;
    d->layout(1);
    for (i = 0; i < RP_N; i++) r->mine[i] = r->p[i];
    r->algo = 0;
    rmx[inst].lvl = 12; rmx[inst].pan = 8; rmx[inst].echo = inst == RI_RACK ? 1 : 3; rmx[inst].rev = inst == RI_SEAM ? 4 : 2; rmx[inst].drv = inst == RI_RACK ? 2 : 0;
    rmx[inst].tone = 8; rmx[inst].mute = rmx[inst].solo = 0;
    d->init();
}

/* ---------------------------------------------------------------- the screen round an instrument */
#define RSTRIP_Y 200
static void rm_bar(int32_t x, int32_t y, int32_t w, int32_t v, int32_t mx, int mid, col_t c)
{
    gbox(x, y, w, 5, th->mute);
    if (mx <= 0) return;
    if (mid) { int32_t h = (w - 2) / 2, d = (v - mx / 2) * h / (mx / 2); if (d >= 0) grect(x + 1 + h, y + 1, imax(1, d), 3, c); else grect(x + 1 + h + d, y + 1, -d, 3, c); }
    else grect(x + 1, y + 1, (w - 2) * v / mx, 3, c);
}
/* the four knobs along the foot of the screen: their names, a bar each, and a word for what the bar says */
static void rm_knobs(const char *const n[4], const int32_t v[4], const int32_t mx[4], const uint8_t mid[4], const char *const word[4], col_t c, int turned)
{
    int i;
    grect(0, RSTRIP_Y + 10, AC_W, AC_H - RSTRIP_Y - 10, th->bg);
#if AC_MX
    grect(vx0(), RSTRIP_Y + 10, -vx0(), AC_H - RSTRIP_Y - 10, th->bg); grect(AC_W, RSTRIP_Y + 10, vx1() - AC_W, AC_H - RSTRIP_Y - 10, th->bg);   /* (the sides: the strip's ground too) */
#endif
    for (i = 0; i < 4; i++) {
        int32_t x = i * 60;
        if (!n[i]) continue;
        if (turned >> i & 1) grect(x + 1, RSTRIP_Y + 11, 58, 28, th->panel);
        gfit(x + 30, RSTRIP_Y + 14, 56, n[i], turned >> i & 1 ? th->text : c, 1);
        rm_bar(x + 6, RSTRIP_Y + 22, 48, v[i], mx[i], mid ? mid[i] : 0, turned >> i & 1 ? th->text : c);
        TCH_AT(x, RSTRIP_Y + 10, 60, 30, TCH_ENC, TCHE(ENC_KNOB1 + i, 5, 0));   /* (touch: its bar dragged left or right, the knob turned) */
        if (word && word[i]) gfit(x + 30, RSTRIP_Y + 31, 56, word[i], th->mute, 1);
    }
}
/* (R2, Ben 2026-12-03) the status strip, in the top bar of the room and of each instrument: one small disc a place, in
   its instrument's colour, left to right as they stand in the room (ROOTS, THE GEODE, MUSHROOM RACK, CRYSTAL SEAM or what
   is loaded there). Filled: playing, with a tick above it on each beat. An outline: stopped. Dim with a bar through:
   muted. A white ring round it: solo. Dim without the bar: not heard because another is solo. Inside one, its cell is
   lit behind it. No words: it is read at arm's length */
enum { RST_PLAY, RST_STOP, RST_MUTE, RST_SOLO, RST_SILENT };
static const char *const RST_NAME[5] = {"PLAYING", "STOPPED", "MUTED", "SOLO", "SILENT"};
static int rm_st_of(int i)                       /* what the strip shows for place i (solo before mute: a solo is heard) */
{
    int k, any = 0;
    for (k = 0; k < RI_N; k++) any |= rmx[k].solo;
    if (rmx[i].solo) return RST_SOLO;
    if (rmx[i].mute) return RST_MUTE;
    if (any) return RST_SILENT;
    return ri[i].run ? RST_PLAY : RST_STOP;
}
#define RST_X0 147                               /* the first disc's middle; 10 px apart, the last at 177 (the beat dots at 190) */
static void rm_status(int cur)                   /* cur: the instrument open (-1: none, the room or the pool) */
{
    uint32_t tick = rm.tq8 >> 8;
    int on_beat = tick % TICKS_BEAT < 20u, i;
    for (i = 0; i < RI_N; i++) {
        int32_t x = RST_X0 + i * 10, y = 6;
        int st = rm_st_of(i);
        col_t c = ri_col(i);
        if (i == cur) grect(x - 5, 0, 11, 12, th->panel);
        if (st == RST_MUTE || st == RST_SILENT) galpha(100);
        if (ri[i].run) gdisc(x, y, 3, c); else gcirc(x, y, 3, c);
        galpha(256);
        if (st == RST_MUTE) gline(x - 4, y + 4, x + 4, y - 4, th->text);
        if (st == RST_SOLO) gcirc(x, y, 5, th->text);
        if (ri[i].run && on_beat && st != RST_MUTE && st != RST_SILENT) grect(x - 1, 0, 3, 2, c);
    }
#ifdef DINGHY_HOST
    {
        static char last[96];
        char now[96];
        int n = snprintf(now, sizeof now, "%s%s:", cur < 0 ? (rm.focus == RI_MIX ? "the pool" : "the room") : "in ", cur < 0 ? "" : ri_short(cur));
        for (i = 0; i < RI_N; i++) n += snprintf(now + n, sizeof now - (size_t)n, " %s", RST_NAME[rm_st_of(i)]);
        if (strcmp(now, last)) { strcpy(last, now); printf("%6u ms  strip %s\n", fm1_ms, now); }
    }
#endif
}
/* (R2) the room's own top bar, over the roof: the strip alone, in the middle where the head's beat dots are elsewhere */
static void rm_room_bar(void)
{
    grect(RST_X0 - 8, 0, 4 * 10 + 6, 12, th->bg);
    rm_status(-1);
}
static void rm_head(const char *name, const char *tag, col_t c)
{
    uint32_t tick = rm.tq8 >> 8, beat = tick / TICKS_BEAT % 4u, k;
    grect(0, 0, AC_W, 12, th->bg);
#if AC_MX
    grect(vx0(), 0, -vx0(), 12, th->bg); grect(AC_W, 0, vx1() - AC_W, 12, th->bg); ghl(vx0(), 0, 12, th->mute); ghl(AC_W, vx1(), 12, th->mute);   /* (the sides: the head's line on to the edges) */
#endif
    TCH_AT(218, 0, 22, 13, TCH_BTN, BTN_REC);   /* (touch: the header's corner, where REC's dot is, is REC) */
    if (dev_bar && (sy_load || sy_load_pk)) {    /* (2026-12-14, round 2, the FM-1 only: the sound's share now / the most of
                                                    the last moments on each core, in the name's place: S 62/97 C 18/40;
                                                    the settings' DEV page turns it off) */
        static char db[40];
        uint32_t cr = sy_c1_rc[0] > sy_c1_rc[1] ? sy_c1_rc[0] : sy_c1_rc[1];
        char *p2 = dev_pair(db, "S ", DEV_PC(sy_load), DEV_PC(sy_load_recent()), 0);
        if (sy_c1_why == 0u) p2 = dev_pair(p2, "  C ", DEV_PC(sy_c1_load), DEV_PC(cr), 0);
        else if (sy_c1_why != 255u) p2 = dev_s(p2, "  C OFF");
        *p2 = 0;
        gtext(4, 3, db, sy_load_recent() > 1000u ? th->caps[0] : c, 1);
        tag = 0; name = db;
    } else
    gtext(4, 3, name, c, 1);
    if (tag && 8 + gtextw(name, 1) + gtextw(tag, 1) < RST_X0 - 7) gtext(8 + gtextw(name, 1), 3, tag, th->text, 1);   /* (a tag that
                                                    would run into the strip is left out: the strip says it) */
    rm_status(rm.focus < RI_N ? rm.focus : -1);
    for (k = 0; k < 4u; k++) { if (k == beat) grect(190 + (int32_t)k * 7, 3, 5, 5, k ? th->text : c); else gbox(190 + (int32_t)k * 7, 3, 5, 5, th->mute); }
    if (rm.arm) {                                /* counted in: the beats still to go */
        char nb[2] = {(char)('0' + iclamp((int32_t)((rm.arm - tick + TICKS_BEAT - 1u) / TICKS_BEAT), 1, 9)), 0};
        gcirc(228, 5, 4, AC_RGB(240, 60, 60)); gtextr(222, 3, nb, AC_RGB(240, 60, 60), 1);
    } else if (rm.rec) { if ((rm.t / 300u) & 1u) gdisc(228, 5, 3, AC_RGB(240, 60, 60)); gcirc(228, 5, 4, AC_RGB(240, 60, 60)); }
    ghl(0, AC_W, 12, th->mute);
}
static uint8_t rm_turned;                        /* which of KNOB 1-4 moved lately (bits), for the strip */
static uint8_t rm_in_fw;                         /* the strip is drawn in the four-way view (ac_hall.h): there HOME is the room */
static int32_t rm_turned_t;
#define RM_TURNED_MS 1000                        /* (500 until 2026-12-16, Ben: "0.5 seconds longer") */
/* ---- (2026-12-16, Ben) FX, SEL, ENV, LFO, ARP and SEQ held a second with no knob turned: the button latches, held for
   the player, whose hand is free for the knobs ("After holding ... for 2 seconds without turning a knob they latch").
   Tapped again, another button pressed, or another instrument come to: it is let go. So everything else in the room
   still asks only BHELD. A press longer than LTC_TAP_MS does nothing as it is let go ("only a short tap toggles").
   ltc_tick runs before the room's controls, on what they are about to read */
#define LTC_MS 1000                               /* (2000 at first; Ben 2026-12-16: "it can be half the time") */
#define LTC_TAP_MS 400
#define LTC_M (1u << BTN_FX | 1u << BTN_SEL | 1u << BTN_ENV | 1u << BTN_LFO | 1u << BTN_ARP | 1u << BTN_SEQ)
static struct { uint8_t b, on, eat, used, ctx; int32_t t; } ltc;   /* b: the button + 1 (0 none); on: latched; eat: the tap that let
                                                    it go, hidden until it is up (+ 1); ctx: where it was held */
static void ltc_off(void) { ltc.b = 0; ltc.on = 0; }
static void ltc_tick(int32_t dt, int ok, int ctx)
{
    static const char *const NM[6] = {"FX", "SEL", "ENV", "LFO", "ARP", "SEQ"};
    static const uint8_t BT[6] = {BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_ARP, BTN_SEQ};
    uint32_t m;
    int i;
    if (ltc.eat) {
        m = 1u << (ltc.eat - 1);
        if (!(in.btn & m)) ltc.eat = 0;
        in.btn &= ~m; in.bdown &= ~m; in.bup &= ~m;
    }
    if (ltc.b && (!ok || ltc.ctx != ctx)) ltc_off();
    if (ltc.on) {
        m = 1u << (ltc.b - 1);
        if (in.bdown & m) {                      /* tapped again */
            ltc.eat = (uint8_t)(in.btn & m ? ltc.b : 0); ltc_off(); in.btn &= ~m; in.bdown &= ~m; in.bup &= ~m; snd_ui(67);
#ifdef DINGHY_HOST
            printf("%6u ms  latch: let go, tapped\n", fm1_ms);
#endif
            return;
        }
        if (!(in.bdown & ~m)) { in.btn |= m; in.bup &= ~m; return; }
        ltc_off();                                /* another button: that one does what it does */
#ifdef DINGHY_HOST
        printf("%6u ms  latch: let go, another button\n", fm1_ms);
#endif
        in.btn &= ~m; in.bup &= ~m;
    }
    if (!ok) return;
    for (i = 0; i < 6; i++) if (BDOWN(BT[i])) { ltc.b = (uint8_t)(BT[i] + 1); ltc.t = 0; ltc.used = 0; ltc.ctx = (uint8_t)ctx; }
    if (!ltc.b) return;
    if (!BHELD(ltc.b - 1)) { if (ltc.t >= LTC_TAP_MS) rm.held_used = 1; ltc.b = 0; return; }
    ltc.t += dt;
    for (i = 0; i < 7; i++) if (in.enc[i]) ltc.used = 1;
    if (ltc.t >= LTC_TAP_MS && rm.held_used) ltc.used = 1;   /* (or a key with it, at the pool) */
    if (ltc.used || ltc.t < LTC_MS) return;
    ltc.on = 1; rm.held_used = 1; snd_ui(88);
    for (i = 0; i < 6; i++) if (BT[i] == ltc.b - 1) rm_say(NM[i], "STAYS ON. TAP TO LET GO");
#ifdef DINGHY_HOST
    printf("%6u ms  latch: button %d stays held\n", fm1_ms, ltc.b - 1);
#endif
}
static void ltc_leds(void) { if (ltc.on) { led_btn_want &= ~(1u << (ltc.b - 1)); led_breathe_want |= 1u << (ltc.b - 1); } }   /* (the one latched breathes) */
/* ---- SEL held, anywhere in the room: the scales come up (2026-12-16, Ben: "no matter where you are in the music room ...
   the scale menu used in FOUR-WAY"; a tap went to the next scale until then). SELECT (or ALGORITHM, up and down) picks one,
   KNOB 1 the root; the other knobs rest. rsel_t: ms held */
#define RSEL_SHOW_MS 120
static int32_t rsel_t;
static void rsel_tick(int32_t dt, int32_t *kn)
{
    int32_t mv, k0 = kn ? kn[0] : in.enc[ENC_KNOB1];
    if (!BHELD(BTN_SEL)) { rsel_t = 0; return; }
#ifdef DINGHY_HOST
    if (!rsel_t) printf("%6u ms  SEL held, the scales up\n", fm1_ms);
#endif
    rsel_t += dt;
    mv = in.enc[ENC_SELECT] + in.enc[ENC_ALGORITHM]; in.enc[ENC_SELECT] = 0; in.enc[ENC_ALGORITHM] = 0;
    if (mv) { rm.scale = (uint8_t)((rm.scale + RSC_N + (mv > 0 ? 1 : -1)) % RSC_N); rm.held_used = 1; rm.dirty = 1; rm_say("SCALE", RSC_NAME[rm.scale]); snd_ui(79); }
    if (k0) { rm.root = (uint8_t)((rm.root + 12 + (k0 > 0 ? 1 : 11)) % 12); rm.held_used = 1; rm.dirty = 1; rm_say("ROOT", NOTE_NAME[rm.root]); }
    if (kn) kn[0] = kn[1] = kn[2] = kn[3] = 0;
    rm_turned_t = 0;
}
static void rsel_draw(col_t c)
{
    int32_t k, x = 30, y = 46, w = 180, h = 112;
    if (rsel_t < RSEL_SHOW_MS || !BHELD(BTN_SEL)) return;
    grect(x, y, w, h, th->panel); gbox(x, y, w, h, c);
    gtext(x + 6, y + 5, "SCALE", th->text, 1); gtextr(x + w - 6, y + 5, NOTE_NAME[rm.root], th->pad, 1);
    for (k = 0; k < RSC_N; k++) {
        int32_t ry = y + 18 + k * 10, on = k == rm.scale;
        if (on) { grect(x + 3, ry - 2, w - 6, 9, th->bg); gtext(x + 6, ry, "\xE2\x86\x92", th->pad, 1); }
        gtext(x + 16, ry, RSC_NAME[k], on ? th->text : th->mute, 1);
    }
    gtextc(120, y + h - 11, "SELECT: SCALE  KNOB 1: ROOT", th->mute, 1);
}

/* an instrument's strip: what the knobs are just now depends on what is held */
static void ri_strip(int inst)
{
    static const char *const EN[4] = {"ATTACK", "LENGTH", "BEND", "BRIGHT"}, *const FN[4] = {"ECHO", "REVERB", "DRIVE", "WATER"},
                      *const AN[4] = {"HOW", "EVERY", "AMOUNT", "HOME"}, *const ED[4] = {"WHAT", "SIZE", "NOTE", "QUALITY"},
                      *const EV[4] = {"1 BAR", "2 BARS", "4 BARS", "8 BARS"}, *const LR[6] = {"1 BEAT", "2 BEATS", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
    static const uint8_t M8[4] = {8, 8, 8, 8};
    const rinst_t *r = &ri[inst];
    const rdesc_t *d = RD[inst];
    const char *n[4], *w[4] = {0, 0, 0, 0}, *hint = 0;
    int32_t v[4], mx[4], i;
    const uint8_t *mid = 0;
    static char nb[6];
    col_t c = ri_col(inst);
    if (rm.edit) {
        int s = 0;
        const mi_head_t *ih = mi_on(inst) && mb.ih[inst]->api >= 4u ? mb.ih[inst] : 0;   /* (MI_API 4: its own words) */
        while (s < RP_N - 1 && !(r->hand >> s & 1u)) s++;
        for (i = 0; i < 4; i++) n[i] = ih && ih->edn && ih->edn[i] ? ih->edn[i] : ED[i];
        v[0] = r->p[s].what; mx[0] = d->nkind - 1; w[0] = d->kinds[r->p[s].what];
        v[1] = r->p[s].size + 1; mx[1] = 8; v[2] = r->p[s].note; mx[2] = 20; v[3] = r->p[s].qual + 1; mx[3] = 8;
        if (ih && ih->sizen) w[1] = ih->sizen[r->p[s].size & 7u];
        if (ih && ih->qualn) w[3] = ih->qualn[r->p[s].qual & 7u];
        rm_note_name(nb, rm_note(inst, r->p[s].note)); w[2] = nb;
        hint = "HOLD KEYS  ARP: SCATTER  EDIT: CLOSE";
    } else if (BHELD(BTN_LFO)) {
        for (i = 0; i < 4; i++) { n[i] = d->kn[i]; v[i] = r->lfo[i]; mx[i] = 8; }
        hint = r->lfo_on ? "LFO: SWING   SELECT: HOW SLOW" : "LFO: SWING (OFF: TAP LFO)"; w[0] = LR[r->lfo_rate % 6u];
    } else if (BHELD(BTN_ENV)) { for (i = 0; i < 4; i++) { n[i] = EN[i]; v[i] = r->env[i]; mx[i] = 8; } mid = M8; hint = "ENV: THE SHAPE OF A HIT"; }
    else if (BHELD(BTN_FX)) {
        for (i = 0; i < 4; i++) n[i] = FN[i];
        v[0] = rmx[inst].echo; v[1] = rmx[inst].rev; v[2] = rmx[inst].drv; v[3] = rm.wl[inst]; mx[0] = mx[1] = mx[2] = mx[3] = 8;   /* (F1: KNOB 4 THE WATER) */
        if (!rm.wl[inst]) w[3] = "DRY";
        hint = rmx[inst].mute ? "FX: MUTED (TAP FX)" : "FX: ITS STRIP OF THE MIXER";
    } else if (BHELD(BTN_SEQ)) { for (i = 0; i < 4; i++) { n[i] = d->sqn[i]; v[i] = r->sq[i]; mx[i] = d->sqmax[i]; } hint = d->seqn; }
    else if (BHELD(BTN_ARP)) {
        for (i = 0; i < 4; i++) { n[i] = AN[i]; v[i] = r->ar[i]; }
        mx[0] = 3; mx[1] = 3; mx[2] = 3; mx[3] = 1; w[0] = ARP_NAME[r->ar[0] & 3u]; w[1] = EV[r->ar[1] & 3u]; w[3] = r->ar[3] ? "YES" : "NO";
        hint = "ARP: IT TENDS ITSELF   SELECT:";
    } else {
        for (i = 0; i < 4; i++) { n[i] = d->kn[i]; v[i] = ri_k(inst, i); mx[i] = d->kmax[i] * 16; }
        mid = d->kmid;
    }
    rm_knobs(n, v, mx, mid, w, c, rm_turned_t > 0 ? rm_turned : 0);
    grect(0, RSTRIP_Y, AC_W, 10, th->bg);
#if AC_MX
    grect(vx0(), RSTRIP_Y, -vx0(), 10, th->bg); grect(AC_W, RSTRIP_Y, vx1() - AC_W, 10, th->bg);
#endif
    /* (touch: in EDIT, the hint's ARP and EDIT are their buttons) */
    TCH_AT(4 + gtextw("HOLD KEYS  ", 1) - 2, RSTRIP_Y, gtextw("ARP: SCATTER", 1) + 4, 10, TCH_IF(rm.edit && rm.note_t <= 0, TCH_BTN), BTN_ARP);
    TCH_AT(4 + gtextw("HOLD KEYS  ARP: SCATTER  ", 1) - 2, RSTRIP_Y, gtextw("EDIT: CLOSE", 1) + 4, 10, TCH_IF(rm.edit && rm.note_t <= 0, TCH_BTN), BTN_EDIT);
    if (rm.note_t > 0) { int32_t x = gtext(4, RSTRIP_Y + 2, rm.note_a, th->mute, 1); gtext(x + 5, RSTRIP_Y + 2, rm.note_b, th->text, 1); }
    else if (hint) {
        int32_t x = gtext(4, RSTRIP_Y + 2, hint, th->mute, 1);
        if (BHELD(BTN_ARP) && !rm.edit) gtext(x + 5, RSTRIP_Y + 2, d->seln, th->text, 1);   /* (2026-12-15: its own law, SELECT with ARP held) */
    } else {                                       /* nothing held: what is switched on */
        int32_t x = 4;
        /* (touch: each word its button, held as long as the finger is; the preset's and the layout's names tapped
           on to the next, or dragged) */
        TCH_AT(x - 3, RSTRIP_Y, gtextw("SEQ", 1) + 6, 10, TCH_BTN, BTN_SEQ);
        x = gtext(x, RSTRIP_Y + 2, "SEQ", r->seq ? c : th->mute, 1) + 6;
        TCH_AT(x - 3, RSTRIP_Y, gtextw("ARP", 1) + 6, 10, TCH_BTN, BTN_ARP);
        x = gtext(x, RSTRIP_Y + 2, "ARP", r->arp ? c : th->mute, 1) + 6;
        TCH_AT(x - 3, RSTRIP_Y, gtextw("LFO", 1) + 6, 10, TCH_BTN, BTN_LFO);
        x = gtext(x, RSTRIP_Y + 2, "LFO", r->lfo_on && (r->lfo[0] | r->lfo[1] | r->lfo[2] | r->lfo[3]) ? c : th->mute, 1) + 10;
        TCH_AT(x - 4, RSTRIP_Y, gtextw(d->presets[r->preset], 1) + 8, 10, TCH_ENC, TCHE(ENC_PRESETS, 20, TCHE_TAP | TCHE_ONE));
        x = gtext(x, RSTRIP_Y + 2, d->presets[r->preset], th->text, 1) + 8;
        TCH_AT(x - 4, RSTRIP_Y, gtextw(d->algos[r->algo], 1) + 8, 10, TCH_ENC, TCHE(ENC_ALGORITHM, 20, TCHE_TAP | TCHE_ONE));
        x = gtext(x, RSTRIP_Y + 2, d->algos[r->algo], th->mute, 1);
        const char *hm = TR(rm_in_fw ? T_FW_POOL : T_FW_HOME);   /* (HOME: the four-way view; in it, the pool) */
        if (x + 8 <= 236 - gtextw(hm, 1)) gtextr(236, RSTRIP_Y + 2, hm, th->mute, 1);   /* (only where it fits: never over the layout's name) */
        TCH_AT(232 - gtextw(hm, 1), RSTRIP_Y, gtextw(hm, 1) + 8, 10, TCH_IF(x < 172, TCH_BTN), BTN_HOME);
    }
}
/* the scatter menu, over the stopped world */
static void ri_menu_draw(int inst)
{
    const rdesc_t *d = RD[inst];
    int32_t i, x = 26, y = 20, w = 188, h = 166;
    char nb[4];
    grect(x, y, w, h, th->panel); gbox(x, y, w, h, ri_col(inst));
    TCH_COVER();                                 /* (touch: the menu's own: a kind's box is its top key, a row, its value dragged, the foot PLAY) */
    gtext(x + 6, y + 6, "SCATTER", th->text, 1); gtextr(x + w - 6, y + 6, "TOP KEYS: KINDS", th->mute, 1);
    for (i = 1; i < d->nkind; i++) {             /* the kinds it may use, one to each top key, three to a row */
        int on = rm.sc_mask >> i & 1;
        int32_t cx = x + 6 + ((i - 1) % 3) * 59, cy = y + 17 + ((i - 1) / 3) * 13;
        if (on) grect(cx, cy, 57, 11, th->bg);
        gbox(cx, cy, 57, 11, on ? ri_col(inst) : th->mute);
        TCH_AT(cx, cy, 57, 11, TCH_KEY, (uint32_t)R_TOP[i - 1] | TCHK_ONLY);
        gfit(cx + 28, cy + 3, 54, d->kinds[i], on ? th->text : th->mute, 1);
    }
    for (i = 0; i < SCR_N; i++) {
        int32_t ry = y + 48 + i * 14;
        if (i == rm.mrow) { grect(x + 3, ry - 2, w - 6, 12, th->bg); gtext(x + 6, ry + 1, "\xE2\x86\x92", th->pad, 1); }
        TCH_AT(x + 3, ry - 2, w - 70, 12, TCH_LINE, TCHL(i, i == rm.mrow, ENC_SELECT, ENC_SELECT, TCH_NOBTN, 0));
        TCH_AT(x + w - 67, ry - 2, 64, 12, TCH_ENC, TCHE(ENC_KNOB1, 10, TCHE_ONE));
        gtext(x + 16, ry + 1, SCR_NAME[i], i == rm.mrow ? th->text : th->mute, 1);
        if (SCR_VAL[i][0]) gtextr(x + w - 8, ry + 1, SCR_VAL[i][rm.scv[i]], th->text, 1);
        else { rm_bar(x + w - 60, ry + 1, 40, rm.scv[i], SCR_MAX[i], 0, ri_col(inst)); nb[0] = (char)('0' + rm.scv[i]); nb[1] = 0; gtextr(x + w - 8, ry + 1, nb, th->text, 1); }
    }
    gtext(x + 6, y + h - 12, "ALGO: ROW  KNOB: SET  " PB ": ROLL", th->mute, 1);
    TCH_AT(x + 3, y + h - 15, w - 6, 13, TCH_BTN, BTN_PLAY);
}

/* (MI_API 3) the bottom keys whose press went to an instrument that hears them let go (its rdesc_t's up): let go
   whenever they are, wherever the room is (EDIT, the mixer, a menu); lowh the keys held now (0: all let go) */
static uint16_t rm_kto;
static uint8_t rm_kto_i;
static void rn_kup_tx(int inst, int i);          /* (ac_roomnet.h) */
static void rm_keys_up(uint32_t lowh)
{
    uint32_t up = rm_kto & ~lowh;
    int s;
    if (!up) return;
    rm_kto &= (uint16_t)~up;
    for (s = 0; s < 16; s++) if (up >> s & 1u) { if (RD[rm_kto_i]->up) RD[rm_kto_i]->up(s); rn_kup_tx(rm_kto_i, s); }
}
static uint32_t rm_keys_held(void) { uint32_t lowh = 0; int i; for (i = 0; i < 16; i++) if (in.keys >> R_LOW[i] & 1u) lowh |= 1u << i; return lowh; }

/* ---------------------------------------------------------------- the controls every instrument shares.
 * Returns 1 when HOME asks for the room again. */
static void room_save_now(void);
static void room_keep(void);                    /* (SAVE: ac_roomnet.h) */
static void mix_step(void);
/* an instrument being played (open, or chosen in the four-way view): KNOB 1-4, SELECT, PRESETS, ALGORITHM and what is
   held with them, the buttons' taps, PLAY, the keys */
static void ri_playing(int inst, const int32_t *kn, int32_t any, uint32_t low, uint32_t top)
{
    rinst_t *r = &ri[inst];
    const rdesc_t *d = RD[inst];
    int32_t i, s;
    if (BHELD(BTN_LFO)) {
        for (i = 0; i < 4; i++) if (kn[i]) { r->lfo[i] = (uint8_t)iclamp(r->lfo[i] + kn[i], 0, 8); r->lfo_on = 1; }
        if (in.enc[ENC_SELECT]) { r->lfo_rate = (uint8_t)iclamp(r->lfo_rate + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, 5); any = 1; }
        if (any) rm.held_used = 1;
    } else if (BHELD(BTN_ENV)) { for (i = 0; i < 4; i++) if (kn[i]) r->env[i] = (uint8_t)iclamp(r->env[i] + kn[i], 0, 8); if (any) { rm.held_used = 1; if (!r->run) ri_strike(inst, 0, 150); } }   /* (a note to hear the new shape;
                                                    none while it plays, Ben 2026-12-14: it is heard in what plays) */
    else if (BHELD(BTN_FX)) {
        if (kn[0]) rmx[inst].echo = (uint8_t)iclamp(rmx[inst].echo + kn[0], 0, 8);
        if (kn[1]) rmx[inst].rev = (uint8_t)iclamp(rmx[inst].rev + kn[1], 0, 8);
        if (kn[2]) rmx[inst].drv = (uint8_t)iclamp(rmx[inst].drv + kn[2], 0, 8);
        if (kn[3]) { rm_wl_set(inst, iclamp(rm.wl[inst] + kn[3], 0, 8)); rm_say_n("THE WATER", rm.wl[inst]); }   /* (F1, Ben 2026-12-03: was LEVEL, which stays at the pool) */
        if (any) rm.held_used = 1;
    } else if (BHELD(BTN_SEQ)) { for (i = 0; i < 4; i++) if (kn[i]) { r->sq[i] = (uint8_t)iclamp(r->sq[i] + kn[i], 0, d->sqmax[i]); r->seq = 1; } if (any) rm.held_used = 1; }
    else if (BHELD(BTN_ARP)) {
        static const uint8_t AM[4] = {3, 3, 3, 1};
        for (i = 0; i < 4; i++) if (kn[i]) { r->ar[i] = (uint8_t)iclamp(r->ar[i] + kn[i], 0, AM[i]); r->arp = 1; }
        if (in.enc[ENC_SELECT]) { r->sel = (uint8_t)iclamp(r->sel + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, d->selmax); rm_say_n(d->seln, r->sel); any = 1; }   /* (2026-12-15,
                                                    Ben: the instrument's own law, SELECT alone until then) */
        if (any) rm.held_used = 1;
    } else {
        for (i = 0; i < 4; i++) if (kn[i]) r->k[i] = (uint8_t)iclamp(r->k[i] + kn[i], 0, d->kmax[i]);
        if (in.enc[ENC_PRESETS]) { r->preset = (uint8_t)((r->preset + d->npreset + (in.enc[ENC_PRESETS] > 0 ? 1 : -1)) % d->npreset); rm_say("PRESET", d->presets[r->preset]); d->init(); }
        if (in.enc[ENC_ALGORITHM]) { ri_load_algo(inst, (r->algo + d->nalgo + (in.enc[ENC_ALGORITHM] > 0 ? 1 : -1)) % d->nalgo); rm_say("LAYOUT", d->algos[r->algo]); }
    }
    if ((in.bup >> BTN_LFO & 1u) && !rm.held_used) { r->lfo_on = !r->lfo_on; rm_say("SWINGS", r->lfo_on ? "ON" : "OFF"); }
    if ((in.bup >> BTN_FX & 1u) && !rm.held_used) { rmx[inst].mute = !rmx[inst].mute; rm_say("MUTE", rmx[inst].mute ? "ON" : "OFF"); }
    if ((in.bup >> BTN_SEQ & 1u) && !rm.held_used) { r->seq = !r->seq; rm_say(d->seqn, r->seq ? "ON" : "OFF"); snd_ui(r->seq ? 84 : 72); }
    if ((in.bup >> BTN_ARP & 1u) && !rm.held_used) { r->arp = !r->arp; r->arp_n = 0; rm_say("TENDS ITSELF", r->arp ? ARP_NAME[r->ar[0] & 3u] : "OFF"); snd_ui(r->arp ? 84 : 72); }
    if (BDOWN(BTN_PLAY)) { r->run = !r->run; d->play(r->run); rm_set_going(); }
    for (s = 0; s < 16; s++) if (low >> s & 1u) {
        d->key(s, 200); rn_key_tx(inst, 0, s);
        if (d->up) { if (rm_kto && rm_kto_i != inst) rm_keys_up(0); rm_kto |= (uint16_t)(1u << s); rm_kto_i = (uint8_t)inst; }   /* (it hears it let go) */
    }
    for (s = 0; s < 11; s++) if (top >> s & 1u) { d->top(s); rn_key_tx(inst, 1, s); }
}
static void ri_next(int d);                      /* (ac_hall.h) SELECT on an instrument's screen: the next one */
static uint8_t rm_recslots;                      /* REC held on an instrument's screen: its number + 1 (its keys 1-4 light as its slots) */
static int ri_tick(int inst, int32_t dt)
{
    rinst_t *r = &ri[inst];
    const rdesc_t *d = RD[inst];
    int32_t kn[4], i, s, any = 0;
    uint32_t low = 0, top = 0, lowh = 0;
    for (i = 0; i < 4; i++) { kn[i] = in.enc[ENC_KNOB1 + i]; if (kn[i]) { any = 1; rm_turned = (uint8_t)(1u << i); rm_turned_t = RM_TURNED_MS; } }
    for (i = 0; i < 16; i++) { if (in.kdown >> R_LOW[i] & 1u) low |= 1u << i; if (in.keys >> R_LOW[i] & 1u) lowh |= 1u << i; }
    for (i = 0; i < 11; i++) if (in.kdown >> R_TOP[i] & 1u) top |= 1u << i;
    if (rm_turned_t > 0) rm_turned_t -= dt;
    if (rm.note_t > 0) rm.note_t -= dt;
    if (BDOWN(BTN_LFO) || BDOWN(BTN_ENV) || BDOWN(BTN_FX) || BDOWN(BTN_SEQ) || BDOWN(BTN_ARP) || BDOWN(BTN_SEL)) rm.held_used = 0;
    i = rm_home(dt);
    if (i == 2) { rm.menu = 0; if (rm.edit) { rm.edit = 0; r->run = 1; } rhat_call(inst); return 0; }   /* held: the room, the Hat with his topics (EDIT is closed, its world goes on) */
    if (i == 1) { rm.menu = 0; if (rm.edit) { rm.edit = 0; r->run = 1; } return 2; }   /* a tap: ALL FOUR (the four-way view, ac_hall.h) */
    if (BDOWN(BTN_SAVE)) { room_keep(); rm_say("SAVED", "THE WHOLE ROOM"); snd_chime(0); }
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP)) { r->oct = (int8_t)iclamp(r->oct + (BDOWN(BTN_OCT_UP) ? 1 : -1), -2, 2); rm_say_n("OCTAVE", r->oct); ri_strike(inst, 0, 160); }
    rsel_tick(dt, kn);                           /* SEL held: the scales */
    /* REC: a slab of this one, into its first empty slot; held, keys 1-4 pick the slot (ac_launch.h lch_ri_rec) */
    rm_recslots = (uint8_t)(lch_ri_rec(inst, low) ? inst + 1 : 0);
    if (rm_recslots) { low = 0; lowh = 0; top = 0; }
    if (rm.menu) {                               /* the scatter menu */
        i = in.enc[ENC_SELECT] + in.enc[ENC_ALGORITHM];   /* (up and down: ALGORITHM, Ben's rule; SELECT as before) */
        if (i) rm.mrow = (uint8_t)iclamp(rm.mrow + (i > 0 ? 1 : -1), 0, SCR_N - 1);
        i = kn[0] + kn[1] + kn[2] + kn[3];
        if (i) rm.scv[rm.mrow] = (uint8_t)iclamp(rm.scv[rm.mrow] + (i > 0 ? 1 : -1), 0, SCR_MAX[rm.mrow]);
        for (i = 0; i + 1 < d->nkind && i < 11; i++) if (top >> i & 1u) { rm.sc_mask ^= (uint8_t)(1u << (i + 1)); snd_ui(76); }
        if (BDOWN(BTN_PLAY)) ri_scatter(inst);
        if (BDOWN(BTN_ARP) || BDOWN(BTN_EDIT)) { rm.menu = 0; snd_ui(67); in.bdown &= ~(1u << BTN_EDIT); }
        return 0;
    }
    if (BDOWN(BTN_EDIT)) { rm.edit = !rm.edit; rm.held_used = 1; r->run = !rm.edit; if (!r->hand) r->hand = 1; snd_ui(rm.edit ? 79 : 67); return 0; }
    if (rm.edit) {
        int ch = 0;
        if (BDOWN(BTN_ARP)) { rm.menu = 1; if (!rm.sc_mask) rm.sc_mask = 0xFE; snd_ui(79); return 0; }
        if (low) { r->hand = (uint16_t)lowh; for (s = 0; s < RP_N; s++) if (low >> s & 1u) { ri_strike(inst, s, 150); break; } }   /* keys held together: all in hand, and they stay */
        if (in.enc[ENC_SELECT]) {                /* one part in hand, walking round */
            for (s = 0; s < RP_N - 1 && !(r->hand >> s & 1u); s++) ;
            s = (s + RP_N + (in.enc[ENC_SELECT] > 0 ? 1 : -1)) % RP_N; r->hand = (uint16_t)(1u << s);
        }
        for (s = 0; s < RP_N; s++) {
            rpart_t *p = &r->p[s];
            if (!(r->hand >> s & 1u)) continue;
            if (kn[0]) { p->what = (uint8_t)iclamp(p->what + kn[0], 0, d->nkind - 1); ch = 1; }
            if (kn[1]) { p->size = (uint8_t)iclamp(p->size + kn[1], 0, 7); ch = 1; }
            if (kn[2]) { p->note = (uint8_t)iclamp(p->note + kn[2], 0, 20); ch = 1; }
            if (kn[3]) { p->qual = (uint8_t)iclamp(p->qual + kn[3], 0, 7); ch = 1; }
            for (i = 0; i < d->nkind && i < 6; i++) if (top >> i & 1u) { p->what = (uint8_t)i; ch = 1; }
        }
        if (top >> 6 & 1u) { rpart_t t = r->p[0]; for (s = 0; s < RP_N - 1; s++) r->p[s] = r->p[s + 1]; r->p[RP_N - 1] = t; ch = 1; }
        if (top >> 7 & 1u) { rpart_t t = r->p[RP_N - 1]; for (s = RP_N - 1; s > 0; s--) r->p[s] = r->p[s - 1]; r->p[0] = t; ch = 1; }
        if (top >> 8 & 1u) { for (s = 0; s < 8; s++) { rpart_t t = r->p[s]; r->p[s] = r->p[15 - s]; r->p[15 - s] = t; } ch = 1; }
        if (top >> 9 & 1u) { for (s = 0; s < RP_N; s++) r->p[s].what = 0; ch = 1; }
        if (top >> 10 & 1u) { if (!rm.sc_mask) rm.sc_mask = 0xFE; ri_scatter(inst); }
        if (ch) {
            ri_touch(inst);
            if (!r->run)                         /* (none while it plays: Ben 2026-12-14) */
                for (s = 0; s < RP_N; s++) if (r->hand >> s & 1u) { if (kn[0] || kn[1] || kn[2] || kn[3] || (top & 63u)) ri_strike(inst, s, 150); break; }
        }
        if (in.enc[ENC_ALGORITHM]) { ri_load_algo(inst, (r->algo + d->nalgo + (in.enc[ENC_ALGORITHM] > 0 ? 1 : -1)) % d->nalgo); rm_say("LAYOUT", d->algos[r->algo]); }
        if (BDOWN(BTN_PLAY)) { r->run = !r->run; d->play(r->run); rm_set_going(); }   /* hear it turn, still open */
        return 0;
    }
    if (in.enc[ENC_SELECT] && !rm_recslots && !(in.btn & (ltc.on ? 1u << BTN_LFO | 1u << BTN_ARP | 1u << BTN_SEL : LTC_M))) {   /* (ENV, FX or SEQ latched: on to
                                                    the next one, the latch let go; LFO, ARP and SEL have SELECT for themselves) */
        ri_next(in.enc[ENC_SELECT] > 0 ? 1 : -1);   /* (2026-12-15, Ben: SELECT goes round the instruments, not THE POOL) */
        return 0;
    }
    ri_playing(inst, kn, any, low, top);         /* playing */
    return 0;
}
static uint16_t mi_lit[4];                       /* (MI_API 5, ac_mirun.h) a loaded instrument's top-row lights, a->lights */
/* the lights while an instrument is open */
static void ri_leds(int inst)
{
    const rinst_t *r = &ri[inst];
    int s;
    for (s = 0; s < RP_N; s++) {
        if (rm.edit) { if (r->hand >> s & 1u) led_key_want |= 1u << R_LOW[s]; else if (r->p[s].what) led_key_dim_want |= 1u << R_LOW[s]; }
        else if (r->fl[s] > 120) led_key_want |= 1u << R_LOW[s];
        else if (r->p[s].what) led_key_dim_want |= 1u << R_LOW[s];
    }
    if (rm.menu) { for (s = 1; s < RD[inst]->nkind; s++) if (rm.sc_mask >> s & 1u) led_key_want |= 1u << R_TOP[s - 1]; }
    else if (rm.edit) for (s = 0; s < 11; s++) led_key_dim_want |= 1u << R_TOP[s];
    else for (s = 0; s < 11; s++) if (mi_lit[inst & 3] >> s & 1u) led_key_want |= 1u << R_TOP[s];   /* (a loaded one's own: MOTH LANTERN's moths) */
#ifdef DINGHY_HOST
    { static uint32_t was; uint32_t t = 0; for (s = 0; s < 11; s++) if (led_key_want >> R_TOP[s] & 1u) t |= 1u << s;
      if (t != was) { was = t; printf("%6u ms  room: top keys lit %03x (%s open)\n", fm1_ms, (unsigned)t, RD[inst]->name); } }
#endif
    if (rm.edit) led_btn_want |= 1u << BTN_EDIT;
    if (r->seq) led_btn_want |= 1u << BTN_SEQ;
    if (r->arp) led_btn_want |= 1u << BTN_ARP;
    if (r->lfo_on && (r->lfo[0] | r->lfo[1] | r->lfo[2] | r->lfo[3])) led_btn_want |= 1u << BTN_LFO;
    if (rm.rec || (rm.arm && (rm.t / 150u) & 1u)) led_btn_want |= 1u << BTN_REC;
    if (r->run && (rm.tq8 >> 8) % TICKS_BEAT < 20u) led_btn_want |= 1u << BTN_PLAY;
    if (rmx[inst].mute) led_breathe_want |= 1u << BTN_FX;
    if (rm_recslots == inst + 1) { led_key_want = 0x55u; led_key_dim_want = 0; }   /* REC held: keys 1-4 (R_LOW 0, 2, 4, 6) lit, its slots */
}

/* ---------------------------------------------------------------- the room's time: every instrument stepped, the loop played */
/* (2026-12-08, Ben: in ALL FOUR "it just begins playing back at a lower tempo") Every 10 ms of the room is a step of its
 * instruments, worked out a frame ahead and sounded on time (rm.sub). The steps were counted from the game's dt, which
 * stops at 60 ms: a picture that took the FM-1 longer (ALL FOUR: four instruments drawn) got 6 steps for its 70 or
 * 100 ms, so everything the instruments do by themselves ran at 60/70 or 60/100 of its speed, the clock (the sound's
 * own) running on. Now the steps are counted from the time that really went by (ac_real_dt, to 250 ms: 25 steps): as
 * many a second however long a picture takes. And a picture longer than the one before it left a gap the frame ahead
 * had not reckoned with, taken in one step: the steps of that gap are now made too (late, at once), so the
 * instruments' time never falls behind the clock's. With every picture 40 ms (the browser, the tests) nothing changes */
static void rm_frame(int32_t dt)
{
    static const uint16_t EVERY[4] = {384, 768, 1536, 3072};
    uint32_t t0, step = (rm_own ? (uint32_t)rm.bpm << 8 : tr_bpm_q8) * 96u / 6000u, n = 0, tk0 = AC_TK();
    dt = imax(dt, ac_real_dt);
    if (rm_own) { rm_own_q8 += step * (uint32_t)dt / 10u; t0 = rm_own_q8; } else t0 = tr_now_q8();   /* (heard from the tunnel: its own clock) */
    int i, s;
    int32_t late = 0;
    rm.t += (uint32_t)dt;
#ifdef DINGHY_HOST
    if (getenv("ROOTLAB") && rm.t > 1500u) {     /* (ROOTLAB="LAYOUT WIND GUST LENGTH STIFF MUTES STILL": ROOTS so from 1.5 s; MUTES a bit each place not heard; STILL 1: the beetle asleep) */
        static int done; int a[7] = {0}, j;
        if (!done) {
            done = 1; sscanf(getenv("ROOTLAB"), "%d %d %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6); ri[RI_ROOTS].seq = !(a[6] & 1);
            ri_load_algo(RI_ROOTS, a[0]); for (j = 0; j < 4; j++) { ri[RI_ROOTS].k[j] = (uint8_t)a[j + 1]; rmx[j].mute = a[5] >> j & 1; }
            host_loadsim = getenv("LOADSIM") != 0;
            if (getenv("SEAMLAB")) {             /* (SEAMLAB="LAYOUT GROW STRESS SHARDS RESONANCE SELECT": CRYSTAL SEAM so too) */
                sscanf(getenv("SEAMLAB"), "%d %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4, a + 5);
                ri_load_algo(RI_SEAM, a[0]); for (j = 0; j < 4; j++) ri[RI_SEAM].k[j] = (uint8_t)a[j + 1]; ri[RI_SEAM].sel = (uint8_t)a[5];
            }
        }
    }
    if (getenv("MVSTAT")) { static uint32_t nx; if (fm1_ms > nx) { int a, b; nx = fm1_ms + 5000; printf("%6u ms  MVSTAT notes R%u G%u K%u S%u; taken", fm1_ms, host_mv_who[1], host_mv_who[2], host_mv_who[3], host_mv_who[4]);
        for (a = 1; a < 5; a++) for (b = 1; b < 5; b++) if (host_mv_stole[a][b]) printf(" %c<%c %u", "?RGKS"[a], "?RGKS"[b], host_mv_stole[a][b]); printf("; again %u; faded R%u G%u K%u S%u; limiter down to %d%%\n", host_mv_again, host_mv_faded[1], host_mv_faded[2], host_mv_faded[3], host_mv_faded[4], (int)(sy_lim_min * 100 / 32768)); sy_lim_min = 32768; host_mv_again = 0; memset(host_mv_faded, 0, sizeof host_mv_faded); memset(host_mv_who, 0, sizeof host_mv_who); memset(host_mv_stole, 0, sizeof host_mv_stole); } }
#endif
    rm.acc += dt;
    for (i = 0; i < RI_N; i++) rm.pulse[i] = rm.pulse[i] * 3 / 4;
    for (i = 0; i < RI_N; i++) {                 /* (just stopped) */
        static uint8_t ran;
        if (ri[i].run) ran |= (uint8_t)(1u << i);
        else if (ran >> i & 1u) { ran &= (uint8_t)~(1u << i); ri_let_all(i); }
    }
    if (rm.ptq8 && step && !rm_own) {            /* this picture came later than the last one reckoned (a picture longer than the
                                                    one before): the steps between, late but none left out */
        int32_t gap = (int32_t)(t0 - rm.ptq8);
        if (gap > 0 && gap <= (int32_t)(TICKS_BAR << 8)) late = imin(gap / (int32_t)step - 1, 12);   /* (to 12: a long stall, a save to flash, is not made up in a burst of notes) */
    }
    while ((late > 0 || rm.acc >= 10) && n < 25u) {
        if (late > 0) { late--; rm.sub = 0; rm.tq8 = rm.ptq8 + step; }
        else { rm.acc -= 10; rm.sub = (int32_t)n * 10; rm.tq8 = t0 + n * step; n++; }
        if (rm.ptq8 == 0 || rm.tq8 - rm.ptq8 > (TICKS_BAR << 8)) rm.ptq8 = rm.tq8 - step;
        if ((int32_t)(rm.tq8 - rm.ptq8) > 0) {
            lch_step(rm.ptq8 >> 8, rm.tq8 >> 8, step);   /* THE LAUNCHER: the slabs, and what waits for a bar line */
            {   /* the click: REC's count-in (the METRONOME went in F1); at the bar line counted to, REC is on */
                uint32_t bi;
                if (rm_cross(TICKS_BEAT, 0, &bi)) {
                    if (rm.arm) {
                        sfx(bi % 4u ? 89 : 96, (uint32_t)rm.sub, 30, W_SQUARE, bi % 4u ? 1500 : 2600, 0, 0);
#ifdef DINGHY_HOST
                        printf("%6u ms  count-in click, beat %u\n", fm1_ms, (unsigned)(bi % 4u));
#endif
                    }
                }
            }
            for (i = 0; i < RI_N; i++) {
                rinst_t *r = &ri[i];
                if (lch_frozen(i)) goto fl;           /* (THE LAUNCHER: playing a slab, its world stands still) */
                if (r->arp && rn_auth(i) && !(rm.edit && rm.focus == i) && rm_cross(EVERY[r->ar[1] & 3u], 0, 0)) ri_tend(i);
                RD[i]->step();
#ifdef DINGHY_HOST
                lch.steps[i]++;
#endif
            fl:
                for (s = 0; s < RP_N; s++) if (r->fl[s]) r->fl[s] = (uint8_t)(r->fl[s] > 12 ? r->fl[s] - 12 : 0);
            }
            mix_step();
            rm.ptq8 = rm.tq8;
        }
    }
    if (rm.acc > 30) rm.acc = 0;
    rm.sub = 0;
    ac_acc_us[0] += AC_TK_US(AC_TK() - tk0);     /* (the steps' share of a picture's time: ABOUT's last page, M) */
}

#include "ac_mirun.h"                         /* (a loaded instrument in a place of the room) */
