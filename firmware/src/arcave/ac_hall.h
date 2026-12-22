/* SPDX-License-Identifier: GPL-3.0-only */
/* The music room itself: the inside of a great geode, down the tunnel from the cave's high right ledge. Rock rolls
 * about it; the four instruments stand along it and THE POOL, the mixer, lies in the middle. By one of them a box
 * says what PLAY and HOME do there. Each also has a button of its own, lit while Rock is loose in the room:
 *   FX ROOTS    SEL THE GEODE    ENV THE POOL    LFO MUSHROOM RACK    EDIT CRYSTAL SEAM
 * Once one is open those buttons are that instrument's own (ac_room.h). Everything keeps playing while Rock rolls.
 *
 * THE POOL: each instrument is a stone afloat in it. Near the front is loud, far is quiet; left and right are left
 * and right.
 *   KNOB 1-4    how near each stone is (its level)     SELECT   which stone is in hand    PRESETS   its place left to right
 *   ALGORITHM   the tempo                              PLAY     everything stops, or starts
 *   bottom row  four keys a stone: MUTE, SOLO, STOP IT, LIVE (its slab stops on the bar line: THE LAUNCHER, ac_launch.h)
 *   LFO         the current: the stones drift round, so the mix moves. Held: KNOB 1 how far, KNOB 2 how slowly
 *   ARP         dives: by turns a stone goes under for a while. Held: KNOB 1 how often, KNOB 2 how many at once
 *   SEQ         THE PATH: THE LAUNCHER's launches written down, bar by bar (docs/LAUNCHER.md); in there SEQ: it plays or rests
 *   FX          held: KNOB 1 the echo's time, KNOB 2 how long it goes on
 *   ENV         held: KNOB 1-4 the tone of each       REC   says recording is in ALL FOUR
 *   EDIT        its menu: every setting of the room in one list (SELECT a row, KNOB 1-4 set it)
 *   under the pool, a strip of the sixteen keys: which are MUTE, SOLO, STOP and LIVE, and which are on
 *
 * Anywhere in the room:
 *   GLO held    THE QUICK MIX, gone again when GLO is let go: the same sixteen keys (mute, solo, stop, live), KNOB 1-4
 *               the four levels, PLAY everything stops or starts; FX, SEL, ENV, LFO or EDIT goes straight to that
 *               one (room_jump; a friend's is watched: ac_roomnet.h). A tap on GLO is still the settings, whose first
 *               line in here is MUSIC ROOM: the room's own settings (rset, ac_room.h)
 *   HOME        ALL FOUR, the four-way view: an instrument a box, the pool's dish in the middle (fw_, 2026-11-30); in it
 *               HOME is the room again
 *   HOME held   the Hat, with his topics (ac_rhat.h; 2026-12-03, Ben: he replaced the room's lessons). He comes by
 *               himself the first time Rock is in the room, and asks
 *   with friends, up to four in one room, each on an instrument of their own: ac_roomnet.h */

#define RH_W 560
#define RH_FLOOR 186
#define RH_DOOR_X 34
static const int16_t RH_ST[5] = {112, 197, 280, 363, 448};   /* ROOTS, THE GEODE, THE POOL, MUSHROOM RACK, CRYSTAL SEAM */
static const uint8_t RH_WHO[5] = {RI_ROOTS, RI_GEODE, RI_MIX, RI_RACK, RI_SEAM};
static const uint8_t RH_BTN[5] = {BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT};
static const char *const RH_BTN_NAME[5] = {"FX", "SEL", "ENV", "LFO", "EDIT"};
static struct {
    int32_t x, y, vx, vy, th, camx, drag, acc, intro, zoom, leave;
    uint8_t g, near, inited, want, closing;      /* near: 0 nothing, 1..5 a station, 6 the door; want: the station being opened */
    int32_t sq[2], boost_t, chime_t[7], fete;    /* the caps' squash; the booster's flash; each chime ringing; all seven rung: a shower of notes */
    struct { int32_t x, y, t; uint8_t on; } bub[3];   /* bubbles off the pool */
    int8_t ride, coy;                            /* the bubble Rock is in (-1: none) */
    uint8_t chimes, tile[36], last_tile;         /* the floor lights where Rock rolls, and plays */
} rh;
/* Ways about the room. Two crystal slides high on the walls, sloping down toward the middle; a springy cap under the
 * foot of each, which throws Rock up through the slide onto it (and sings); the right end of the floor curves up to a
 * booster that throws him onto the right slide; bubbles rise off the pool on the beat and carry him up to the seven
 * chimes under the roof (a key pops the bubble). The floor is a marimba: it lights and sounds softly where he rolls. */
typedef struct { int16_t x0, x1, y0, y1; uint8_t kind; } rh_plat_t;   /* kind 0: a ledge (sloping: a slide); 1: a springy cap */
static const rh_plat_t RH_PLAT[4] = {{62, 172, 100, 126, 0}, {388, 498, 126, 100, 0}, {142, 168, 170, 170, 1}, {392, 418, 170, 170, 1}};
#define RH_CHIME_X(i) (190 + (i) * 30)
#define RH_CHIME_Y(i) (50 + ((i) - 3) * ((i) - 3) * 2)
#if AC_WINTER
#include "wn_hall.h"
#endif
static int32_t rh_floor_q8(int32_t x)            /* the floor under x (Q8): level, curving up at the right end */
{
    int32_t d = x > Q8(RH_W - 110) ? x - Q8(RH_W - 110) : 0;
    return Q8(RH_FLOOR) - ((d * d) >> 8) / 80;
}
static int32_t rh_top_q8(int k, int32_t x)
{
    const rh_plat_t *p = &RH_PLAT[k];
    return Q8(p->y0) + (iclamp(x, Q8(p->x0), Q8(p->x1)) - Q8(p->x0)) / (p->x1 - p->x0) * (p->y1 - p->y0);
}
static int32_t rh_scale_note(int32_t deg) { const uint8_t *sc = RSC[rm.scale % RSC_N]; return 60 + rm.root + 12 * (deg / sc[0]) + sc[1 + deg % sc[0]]; }
/* Rock in the room: a tile of the floor he rolls onto (a soft marimba), a chime under the roof he touches */
/* (O28) the tiles a soft marimba (PD, barely bent); the chimes FM bells */
static void rh_tile_snd(int t) { sfx_tone(70, 10, 120, 0); sfx(rh_scale_note(t % 10), 0, 220, W_PD, rkv(700), 2, 160); }
static void rh_chime_snd(int i) { sfx_tone(150, 20, 1200, 56); sfx(rh_scale_note(7 + i), 0, 1500, W_FM, rkv(3000), 2, 230); sfx(rh_scale_note(7 + i) + 12, 0, 600, W_SINE, rkv(1000), 2, 230); }
static struct {
    uint8_t sel, stir_on, stir, stir_rate, dive_on, dive_every, dive_max, dive_mask, rsv, menu, row, all_stop, arr;   /* arr: THE STEPPING STONES are up (O25) */
    int32_t ripple[RI_N];
} mx;
static uint8_t room_seen;                        /* bit 4 (RSEEN_HAT): the Hat has asked, the first time in the room (ac_rhat.h).
                                                    Bits 0-3 were each instrument's lesson seen (before 2026-12-03): kept
                                                    as the save has them, read by nothing; bit 5 (RSEEN_GOING, R2): the
                                                    player has started or stopped an instrument; 6-7 spare. Every save before
                                                    has bits 4 and 5 0 */
#define RSEEN_HAT 0x10u
/* (R2, Ben 2026-12-03) a quieter room: until the player has set the room going (started or stopped an instrument, at
   the pool or in one), it comes in with only the first instrument by the door, ROOTS, playing; the others stand
   ready, stopped. Once set going, each comes back as it was left (its run in the save, ignored before) */
#define RSEEN_GOING 0x20u
#define RI_DOOR RI_ROOTS
static int rn_guest(void);
static int rm_going(void)
{
#ifdef DINGHY_HOST
    if (!getenv("ROOMQUIET")) return 2;          /* (tests: the room as before R2, all four playing, unless ROOMQUIET: as
                                                    with the Hat's ROOMHAT, the other room tests meet the room they knew) */
#endif
    return (room_seen & RSEEN_GOING) != 0;
}
static void rm_set_going(void)                   /* the player started or stopped an instrument (never in a friend's room) */
{
    if (rn_guest() || (room_seen & RSEEN_GOING)) return;
    room_seen |= RSEEN_GOING;
#ifdef DINGHY_HOST
    printf("%6u ms  room set going: it comes back as left from now on\n", fm1_ms);
#endif
}
/* ALL FOUR, the four-way view (2026-11-30, Ben: HOME once anywhere in the room): the screen in four boxes, an instrument
   each, the pool's dish in the middle; sel: the place chosen, a station 0-4 (RH_ST's order: ROOTS, THE GEODE, THE POOL,
   MUSHROOM RACK, CRYSTAL SEAM); lv: each one's loudness as heard, smoothed (0..256); pn: where it is heard, left -256
   .. right 256; hint: ms the foot's hint still shows; pd, pt: PLAY down and held how long (a tap acts as it is let go,
   held RHOME_MS the chosen one opens full screen: Ben 2026-12-01) */
static struct { uint8_t on, sel, pd; int32_t lv[RI_N], pn[RI_N], raw[RI_N], hint, pt, sl; uint8_t sw, keys; } fw;   /* sl: the box of knobs, ms on its way in (FW_SLIDE_MS: in), sw: the place it is about */   /* keys: the keys play the chosen one, not the launcher's slots (EDIT) */

static int32_t rm_lvl_eff(int inst)
{
    static const uint16_t PER[4] = {384, 768, 1536, 3072};
    int32_t l = rmx[inst].lvl;
    if (mx.dive_on && (mx.dive_mask >> inst & 1u)) return 0;
    if (mx.stir_on && mx.stir) {
        uint32_t per = PER[mx.stir_rate & 3u];
        l += (isin((int32_t)(((rm.tq8 >> 4) % (per * 16u)) * 4096u / per) + inst * 16384) * mx.stir * l / 10) >> 14;
    }
    return iclamp(l, 0, 18);
}
static int32_t rm_pan_eff(int inst)
{
    static const uint16_t PER[4] = {384, 768, 1536, 3072};
    int32_t p = (rmx[inst].pan - 8) * 10;
    if (mx.stir_on && mx.stir) {
        uint32_t per = PER[mx.stir_rate & 3u];
        p += (icos((int32_t)(((rm.tq8 >> 4) % (per * 16u)) * 4096u / per) + inst * 16384) * mx.stir * 9) >> 14;
    }
    return iclamp(p, -80, 80);
}
/* (O28 stage 2) THE WATER's fourteen: the pool's name for each of the synth's EFFECTs, in their order (EF_...). Not
   translated, as the song's EFFECT names are not */
static const char *const WATER_NAME[EF_N] = {"STILL", "EDDY", "RIPPLES", "CURRENT", "DRIPS", "SILT", "GRAVEL", "TIDE", "SWELL",
                                             "DEEP", "GLASS", "MIST", "SPRAY", "WHIRLPOOL"};
static void room_echo_set(void)
{
    static const uint8_t ST[4] = {2, 3, 4, 6};   /* sixteenths */
    uint32_t n = 60000u / (uint32_t)imax(40, rm.bpm) * ST[rm.etime & 3u] / 4u * 2205u / 100u;
    sy_echo_len = n > SY_DLN ? SY_DLN : n < 400u ? 400u : n;
    sy_echo_fb = 40 + rm.efb * 24;
    {   /* (O28 stage 2) THE WATER: the pool's EFFECT, at its whole level, the second chamber never; DEEP and MIST ring the
           room's reverb long, as the song's do (take_bus) */
        uint32_t w = rm.water % EF_N;
        if (w == EF_REPEAT && sy_echo_len > SY_DLN / 2u) sy_echo_len = SY_DLN / 2u;   /* (WHIRLPOOL catches in the echo's second
                                                    half: the echo kept within the first, as take_bus keeps it) */
        sy_efx2 = EF_NONE; sy_efx_lvl = 8; sy_efx = (uint8_t)w;
        sy_rv_fb = w == EF_VAST ? 242 : w == EF_SHIMMER ? 236 : 214; sy_rv_hold = w == EF_VAST ? 20000 : w == EF_SHIMMER ? 16000 : 4200;
    }
}
/* what stands in the room's four places: the firmware's own instrument, or the one loaded into the place's slot
 * (ac_slots.h, ac_mirun.h). Its short names, for where there is little room */
static const rdesc_t *const RD_OWN[RI_N] = {&ROOTS_DESC, &GE_DESC, &RACK_DESC, &SEAM_DESC};
static void room_kit(void)
{
    int j;
    for (j = 0; j < RI_N; j++) { const rdesc_t *d = mi_set(j, place_loaded(j)); RD[j] = d ? d : RD_OWN[j]; }
}
static const char *ri_short(int i) { static const char *const NM[RI_N] = {"ROOTS", "GEODE", "RACK", "SEAM"}; return mi_on(i) ? mb.ih[i]->shortn : NM[i]; }
static const char *ri_tag(int i) { static const char *const NM[RI_N] = {"RT", "GE", "MR", "CS"}; return mi_on(i) ? mb.ih[i]->tag : NM[i]; }
static void room_defaults(void)
{
    int i;
    for (i = 0; i < (int)sizeof rm; i++) ((uint8_t *)&rm)[i] = 0;
    for (i = 0; i < (int)sizeof mx; i++) ((uint8_t *)&mx)[i] = 0;
    for (i = 0; i < RI_N; i++) rm.wlast[i] = 4;  /* (F1: the WET key's first level, the middle) */
    rm.focus = RI_WALK; rm.bars = 4; rm.bpm = 110; rm.etime = 1; rm.efb = 4; rm.scale = 1; rm.root = 9; rm.quant = 0;
    rm.scv[SCR_FILL] = 4; rm.scv[SCR_CLUMP] = 1; rm.scv[SCR_SIZES] = 2; rm.scv[SCR_NOTES] = 2; rm.scv[SCR_QUALS] = 1; rm.sc_mask = 0xFE;
    mx.stir = 4; mx.stir_rate = 2; mx.dive_every = 1; mx.dive_max = 0;
    for (i = 0; i < RI_N; i++) ri_defaults(i);
    rmx[RI_ROOTS].pan = 3; rmx[RI_SEAM].pan = 13; rmx[RI_GEODE].pan = 6; rmx[RI_RACK].pan = 9;
    rmx[RI_ROOTS].lvl = 11; rmx[RI_GEODE].lvl = 13; rmx[RI_RACK].lvl = 12; rmx[RI_SEAM].lvl = 9;
    ri[RI_RACK].oct = 0; ri[RI_ROOTS].oct = 0;
    rm.on = 1;
}

/* ---- the room in the save (arcave.c keeps it after the game's own) */
typedef struct {
    uint8_t ver, scale, root, bars, quant, etime, efb, bpm, seen, sc_mask, scv[SCR_N], mixer[12];
    uint8_t strip[RI_N][8];
    rinst_t inst[RI_N];
    uint16_t loop_n;
    rev_t loop[RL_N];
} room_save_t;
#define ROOM_R5 0x80u                            /* (in its scale: room_to_r5) */
#define ROOM_VER 4                               /* (2026-12-01, THE LAUNCHER: from loop_n on, the slots' bytes, ac_launch.h.
                                                    3 (O28, 2026-11-29): the old loop, cut into slabs as it loads. 1 and 2,
                                                    before the instruments' new voices: the room starts as new) */
static room_save_t *room_sv;                     /* (arcave.c points it at its place in the save) */
_Static_assert(__builtin_offsetof(room_save_t, loop) == __builtin_offsetof(room_save_t, loop_n) + 2u && sizeof(room_save_t) - __builtin_offsetof(room_save_t, loop_n) >= LCH_PX,
               "THE LAUNCHER's slots are kept where the loop was");
#include "ac_launch_save.h"
static int rn_guest(void);                       /* (ac_roomnet.h: the room on this FM-1 just now is a friend's) */
static int rn_follows(void);
/* the room's settings, in the four bytes of the mixer's that were never read back (its menu, row and stop) */
static void rset_pack(uint8_t *m)
{
    m[8] = (uint8_t)(rset.rock | rset.countin << 4 | rset.silent << 5 | rset.uioff << 7);   /* (bit 6 was LESSONS OFF, before 2026-12-03: 0, never read; bits 2-3 the METRONOME, before F1 2026-12-03: 0, never read) */
#ifdef DINGHY_HOST
    if (getenv("F1OLDMETRO")) m[8] |= 1u << 2;   /* (tests/fx_f1_test.sh: a save from before F1, its METRONOME ON) */
#endif
    m[9] = rset.vol; m[10] = (uint8_t)(rset.alone | rset.mine << 1 | rset.when << 2 | (rset.mvoice & 7u) << 4 | rset.engine << 7);   /* (when: THE LAUNCHER's WHEN TO SWITCH;
                                                    bits 4-7, 0 in every save before: the MUTABLE engine, docs/MUTABLE.md) */
    /* (m[11]: THE WATER, the room's own: room_pack. The MUTABLE VOICE had a fourth bit in m[3] for a day, 2026-12-14,
       while it had fifteen voices: three bits again since, with seven) */
}
static void rset_defaults(void) { int i; for (i = 0; i < (int)sizeof rset; i++) ((uint8_t *)&rset)[i] = 0; rset.vol = 8;
#ifndef AC_TEST_ARCAVE
    rset.engine = 1;                             /* (MUTABLE: Ben, 2026-12-15: "The default sound engine should be Mutable") */
#endif
}
static void rset_unpack(const uint8_t *m)
{
    rset.rock = 0; rset.countin = m[8] >> 4 & 1u;   /* (bits 2-3, an old save's METRONOME, are left: it is off, F1) */
    rset.silent = m[8] >> 5 & 1u; rset.uioff = 0;   /* (bit 6, LESSONS OFF before 2026-12-03: let be) */ rset.vol = (uint8_t)imin(m[9], 8); rset.alone = m[10] & 1u; rset.mine = m[10] >> 1 & 1u;
    rset.when = (uint8_t)((m[10] >> 2 & 3u) % 3u);
    rset.mvoice = (uint8_t)((m[10] >> 4 & 7u) != 0u); rset.engine = (uint8_t)(m[10] >> 7 & 1u);   /* (MUTABLE VOICE: 0 AUTO,
                                                    else CHOOSE; until 2026-12-14 an engine for every note, CHOOSE now) */
#ifdef DINGHY_HOST
    printf("%6u ms  room settings read, the old LESSONS OFF bit %u (ignored)\n", fm1_ms, (unsigned)(m[8] >> 6 & 1u));
#endif
}
static void room_pack(void)
{
    room_save_t *s = room_sv;
    int i, k;
    if (!s || !rm.on) return;
    if (rn_guest()) {                            /* in a friend's room: only this FM-1's own settings are kept, its own room stays as it was */
        if (s->ver == ROOM_VER) rset_pack(s->mixer);
        return;
    }
    s->ver = ROOM_VER; s->scale = (uint8_t)(rm.scale | ROOM_R5); s->root = rm.root; s->bars = rm.bars; s->quant = rm.quant; s->etime = rm.etime; s->efb = rm.efb; s->bpm = rm.bpm;
    s->seen = room_seen; s->sc_mask = rm.sc_mask;
    for (i = 0; i < SCR_N; i++) s->scv[i] = rm.scv[i];
    for (i = 0; i < 12; i++) s->mixer[i] = ((const uint8_t *)&mx)[i];
    rset_pack(s->mixer);
    s->mixer[11] = (uint8_t)(rm.water | rm.wet << 4);   /* (O28 stage 2: THE WATER and what is wet, in the byte its stop never used) */
    for (i = 0; i < RI_N; i++) {
        for (k = 0; k < 8; k++) s->strip[i][k] = ((const uint8_t *)&rmx[i])[k];
        /* (F1) THE WATER's send in the mute byte's spare bits: 1-4 the level + 1 (0: a save from before, its wet bit
           says), 5-7 the last level - 1. Firmware before reads bit 0 alone (mute &= 1) and the wet bits, which follow it */
        s->strip[i][6] = (uint8_t)((rmx[i].mute & 1u) | (rm.wl[i] + 1u) << 1 | ((rm.wlast[i] ? rm.wlast[i] : 4u) - 1u) << 5);
#ifdef DINGHY_HOST
        if (getenv("F1OLDSAVE")) s->strip[i][6] &= 1u;   /* (tests: the room kept as firmware before F1 kept it) */
#endif
        s->strip[i][7] = (uint8_t)((rmx[i].solo & 1u) | (rset.eng[i] & 7u) << 1);   /* (2026-12-14) the place's engine on
                                                    CHOOSE in the solo byte's spare bits: firmware before reads bit 0 alone */
        s->inst[i] = ri[i];
        if (rm.edit && rm.focus == i) s->inst[i].run = 1;   /* (R2: open in EDIT it holds still, but it was playing) */
    }
    lch_pack(s);                                 /* (THE LAUNCHER: the slots where the loop was) */
}
/* (R2) the room as it comes out of the save: a room not yet set going, only the one by the door plays (quietly put:
   no instrument's PLAY sound); one set going, as left. The pool's PLAY then starts all if none plays */
static void rm_quiet_in(int saved)
{
    int i, g = rm_going(), any = 0;
    if (!g) for (i = 0; i < RI_N; i++) ri[i].run = (uint8_t)(i == RI_DOOR);
    for (i = 0; i < RI_N; i++) any |= ri[i].run;
    mx.all_stop = (uint8_t)!any;
#ifdef DINGHY_HOST
    printf("%6u ms  room comes in %s: run %u %u %u %u\n", fm1_ms, g == 2 ? "as before R2" : g ? "as left" : saved ? "quiet (never set going)" : "quiet (new)",
           ri[0].run, ri[1].run, ri[2].run, ri[3].run);
#else
    (void)saved;
#endif
}
/* (2026-12-15) a room saved before ROOTS' WIND had its way in it and before MUTABLE was the room's engine, once: the
   bit ROOM_R5 in its scale says it is done (firmware before reads the scale % 8, so it never sees the bit; it would
   read the new WIND as a strong one). ROOTS' WIND and SELECT's LEAN into the one knob, HEIGHTS as they hung; WIND's
   swing half as wide (its knob goes twice as far now); SOUND ENGINE on MUTABLE */
static void roo_old_k(uint8_t *k, uint8_t *lfo, int left)   /* WIND and its swing (an instrument's, an amber's) */
{
    int32_t w = imin(*k, 8);
    *k = (uint8_t)(left ? 8 - w : 8 + w); *lfo = (uint8_t)((imin(*lfo, 8) + 1) / 2);
}
static void roo_old(rinst_t *r) { roo_old_k(&r->k[0], &r->lfo[0], r->sel < 4); r->sel = 1; }
static int room_to_r5(room_save_t *s)            /* 0: nothing to do; else done, and ROOTS' ambers are still to do (roo_old_ambers): 1 the
                                                    wind blew right, 2 left */
{
    int left = s->inst[RI_ROOTS].sel < 4;
    if (s->scale & ROOM_R5) return 0;
    s->scale |= ROOM_R5;
    if (is_.act[RI_ROOTS] == RI_ROOTS) roo_old(&s->inst[RI_ROOTS]);
    if (is_.oid[RI_ROOTS] == RI_ROOTS) roo_old(&is_.other[RI_ROOTS]);
#ifndef AC_TEST_ARCAVE
    s->mixer[10] |= 128u;
#endif
#ifdef DINGHY_HOST
    printf("%6u ms  an older room: WIND %d, HEIGHTS %d, the sound engine %s\n", fm1_ms, s->inst[RI_ROOTS].k[0], s->inst[RI_ROOTS].sel, s->mixer[10] & 128u ? "MUTABLE" : "ARCAVE");
#endif
    return 1 + left;
}
static void roo_old_ambers(room_save_t *s, int left)   /* (the slots out of the save: its ROOTS' ambers too, and back into the save) */
{
    int j;
    if (is_.act[RI_ROOTS] != RI_ROOTS || s->ver != ROOM_VER) return;
    for (j = 0; j < 4; j++) if (lx_type(RI_ROOTS * 4 + j) == LT_AMBER) { uint8_t *a = &lch_px[lx_at(RI_ROOTS * 4 + j)]; roo_old_k(&a[0], &a[4], left); }
    lch_pack(s);
}
static void room_unpack(void)                    /* a saved room back into the room (anything out of range: its default) */
{
    room_save_t *s = room_sv;
    int i, k, wipe = 0, r5;
    room_kit();
    room_defaults(); rset_defaults();
    if (!s || (s->ver != ROOM_VER && s->ver != 3u)) {   /* no room in the save (or one from before O28): what stands there now, as new */
        for (i = 0; i < RI_N; i++) is_.act[i] = (uint16_t)place_kind(i);
        lch_unpack(0);
        rm_quiet_in(0);
        return;
    }
    r5 = room_to_r5(s);
    rset_unpack(s->mixer);
    room_seen = s->seen;
    rm.scale = s->scale % RSC_N; rm.root = s->root % 12u; rm.bars = s->bars == 1 || s->bars == 2 || s->bars == 8 ? s->bars : 4; rm.quant = s->quant % 3u;
    rm.etime = s->etime & 3u; rm.efb = (uint8_t)imin(s->efb, 8); rm.bpm = (uint8_t)iclamp(s->bpm, 50, 200); rm.sc_mask = s->sc_mask;
    for (i = 0; i < SCR_N; i++) rm.scv[i] = (uint8_t)imin(s->scv[i], SCR_MAX[i]);
    for (i = 0; i < 12; i++) ((uint8_t *)&mx)[i] = s->mixer[i];
    rm.water = (uint8_t)((s->mixer[11] & 15u) % EF_N); rm.wet = s->mixer[11] >> 4;
    mx.rsv = 0; mx.stir = (uint8_t)imin(mx.stir, 8); mx.stir_rate &= 3u; mx.dive_every &= 3u; mx.dive_max = (uint8_t)imin(mx.dive_max, 2); mx.sel &= 3u; mx.menu = 0; mx.row = 0; mx.dive_mask = 0; mx.all_stop = 0;
    for (i = 0; i < RI_N; i++) {
        const rdesc_t *d = RD[i];
        rinst_t *r = &ri[i];
        for (k = 0; k < 8; k++) ((uint8_t *)&rmx[i])[k] = s->strip[i][k];
        rset.eng[i] = (uint8_t)(s->strip[i][7] >> 1 & 7u);   /* (0 in every save before: the instrument's own) */
        {   /* (F1) the send into THE WATER; a save from before: a wet stone the middle (4), a dry one 0 (Ben) */
            uint32_t b = s->strip[i][6], e = b >> 1 & 15u;
            rm.wlast[i] = (uint8_t)((b >> 5) + 1u);
            if (e) rm.wl[i] = (uint8_t)imin((int32_t)e - 1, 8);
            else { rm.wl[i] = (uint8_t)((rm.wet >> i & 1u) ? 4 : 0); rm.wlast[i] = 4; }
            if (rm.wl[i]) rm.wet |= (uint8_t)(1u << i); else rm.wet &= (uint8_t)~(1u << i);
        }
        rmx[i].lvl = (uint8_t)imin(rmx[i].lvl, 16); rmx[i].pan = (uint8_t)imin(rmx[i].pan, 16); rmx[i].echo = (uint8_t)imin(rmx[i].echo, 8); rmx[i].rev = (uint8_t)imin(rmx[i].rev, 8);
        rmx[i].drv = (uint8_t)imin(rmx[i].drv, 8); rmx[i].tone = (uint8_t)imin(rmx[i].tone, 8); rmx[i].mute &= 1u; rmx[i].solo &= 1u;
        /* whose layout and laws the save holds for this place (is_.act), and who stands there now. Another: the one put
           by, if it is theirs (the two change places); else what the save holds is put by (a loaded instrument's never
           in place of the firmware's own) and whoever stands there starts as new. Its part of the loop is another's
           sounds: wiped */
        if (is_.act[i] != place_kind(i)) {
            uint16_t want = (uint16_t)place_kind(i);
            wipe |= 1 << i; rset.eng[i] = 0;     /* (another instrument there: its own engine) */
            if (is_.oid[i] == want) {
                rinst_t t = s->inst[i];
                s->inst[i] = is_.other[i]; is_.other[i] = t; is_.oid[i] = is_.act[i]; is_.act[i] = want;
            } else {
                if (!(is_.act[i] & IK_LOADED) || is_.oid[i] == IK_NONE || (is_.oid[i] & IK_LOADED)) {
                    is_.other[i] = s->inst[i]; is_.oid[i] = is_.act[i];
                }
                is_.act[i] = want;
                s->inst[i] = *r;                 /* (as new: room_defaults has it so) */
                continue;
            }
        }
        *r = s->inst[i];
        for (k = 0; k < RP_N; k++) {
            r->p[k].what %= d->nkind; r->p[k].size &= 7u; r->p[k].qual &= 7u; r->p[k].note = (uint8_t)imin(r->p[k].note, 20);
            r->mine[k].what %= d->nkind; r->mine[k].size &= 7u; r->mine[k].qual &= 7u; r->mine[k].note = (uint8_t)imin(r->mine[k].note, 20);
            r->fl[k] = 0;
        }
        for (k = 0; k < 4; k++) {
            static const uint8_t AM[4] = {3, 3, 3, 1};
            r->k[k] = (uint8_t)imin(r->k[k], d->kmax[k]); r->sq[k] = (uint8_t)imin(r->sq[k], d->sqmax[k]); r->lfo[k] = (uint8_t)imin(r->lfo[k], 8);
            r->env[k] = (uint8_t)imin(r->env[k], 8); r->ar[k] = (uint8_t)imin(r->ar[k], AM[k]);
        }
        r->lfo_rate %= 6u; r->lfo_on &= 1u; r->run = rm_going() == 1 ? r->run & 1u : 1; r->arp &= 1u; r->seq &= 1u; r->algo %= d->nalgo; r->preset %= d->npreset; r->sel = (uint8_t)imin(r->sel, d->selmax);
        r->oct = (int8_t)iclamp(r->oct, -2, 2); if (!r->hand) r->hand = 1; r->arp_n = 0;
        if (i == RI_ROOTS && r->algo && !mi_on(i)) roo_pod_notes();
        d->init();
    }
    lch_unpack(s);                               /* (THE LAUNCHER: the slots; a room of ver 3: its loop cut into slabs) */
    if (r5) roo_old_ambers(s, r5 == 2);
    rm_quiet_in(1);
    if (wipe) {                                  /* (a place that has another instrument now: its slots were another's sounds) */
        for (i = 0; i < RI_N; i++) if (wipe >> i & 1) for (k = 0; k < 4; k++) lx_clear(i * 4 + k);
        lch_pack(s);
    }
}
static void room_save_now(void) { room_pack(); save_dirty = 1; }

/* ---------------------------------------------------------------- THE POOL */
enum { MR_TEMPO, MR_SCALE, MR_ROOT, MR_ETIME, MR_EFB, MR_STIR, MR_STIRRATE, MR_DIVE, MR_DIVEMAX,
       MR_LEVEL, MR_PAN, MR_ECHO, MR_REVERB, MR_DRIVE, MR_TONE, MR_OCT, MR_SONG, MR_WIPE, MR_RESET, MR_N };
static const char *const MR_NAME[MR_N] = {"TEMPO", "SCALE", "ROOT", "ECHO TIME", "ECHO LASTS", "CURRENT", "CURRENT TURNS IN", "DIVES EVERY", "DIVES AT ONCE",
                                          "LEVEL", "LEFT - RIGHT", "ECHO", "REVERB", "DRIVE", "TONE", "OCTAVE", "KEEP AS A SONG", "CLEAR ALL SLOTS", "ROOM AS NEW"};
static const char *const MX_BARS[4] = {"1 BAR", "2 BARS", "4 BARS", "8 BARS"}, *const MX_ET[4] = {"AN EIGHTH", "3 SIXTEENTHS", "A QUARTER", "3 EIGHTHS"};
static uint8_t *mx_chan(int row, int i) { return row == MR_LEVEL ? &rmx[i].lvl : row == MR_PAN ? &rmx[i].pan : row == MR_ECHO ? &rmx[i].echo : row == MR_REVERB ? &rmx[i].rev : row == MR_DRIVE ? &rmx[i].drv : &rmx[i].tone; }
/* a key of the bottom row, at the pool and in the quick mix: four to a stone */
static void mix_key(int i)
{
    int who = i / 4;
    mx.sel = (uint8_t)who;
    switch (i % 4) {
    case 0: rmx[who].mute = !rmx[who].mute; rm_say(RD[who]->name, rmx[who].mute ? "MUTED" : "HEARD"); break;
    case 1: rmx[who].solo = !rmx[who].solo; rm_say(RD[who]->name, rmx[who].solo ? "ALONE" : "WITH THE REST"); break;
    case 2: ri[who].run = !ri[who].run; RD[who]->play(ri[who].run); rm_set_going(); rm_say(RD[who]->name, ri[who].run ? "PLAYS" : "STOPS"); break;
    default: lch_live(who); break;            /* (THE LAUNCHER: its slab stops on the bar line) */
    }
    snd_ui(72 + who * 3);
#ifdef DINGHY_HOST
    printf("%6u ms  mix key %d: %s mute %d solo %d run %d\n", fm1_ms, i, RD[who]->name, rmx[who].mute, rmx[who].solo, ri[who].run);
#endif
}
static void mix_all(void)                        /* PLAY: everything stops, or starts */
{
    int i;
    mx.all_stop = !mx.all_stop;
    for (i = 0; i < RI_N; i++) { ri[i].run = !mx.all_stop; RD[i]->play(ri[i].run); }
    rm_set_going();
    rm_say("EVERYTHING", mx.all_stop ? "STOPS" : "PLAYS");
}
/* the sixteen keys of the bottom row as the pool has them, drawn: for each instrument MUTE, SOLO, STOP, LIVE, in its
   colour; the ones that are on are filled. cw, ch: a key's size */
static void mix_keymap(int32_t x0, int32_t y, int32_t cw, int32_t ch, int32_t gap)
{
    int g, k;
    if (BHELD(BTN_FX)) {                         /* (O28 stage 2) FX held: each stone WET or DRY, its first key turns it */
        for (g = 0; g < RI_N; g++) {
            int32_t x = x0 + g * (4 * cw + gap), wet = rm.wet >> g & 1u;
            col_t c = ri_col(g);
            if (wet) grect(x, y, 4 * cw - 1, ch, c); else gbox(x, y, 4 * cw - 1, ch, c);
            { char wb[6] = {'W', 'E', 'T', ' ', (char)('0' + rm.wl[g] % 10u), 0}; gtextc(x + 2 * cw, y + ch / 2 - 2, wet ? wb : "DRY", wet ? th->bg : c, 1); }   /* (F1: and how much) */
            TCH_AT(x, y, 4 * cw - 1, ch, TCH_KEY, (uint32_t)R_LOW[g * 4] | TCHK_ONLY);
        }
        return;
    }
    for (g = 0; g < RI_N; g++) for (k = 0; k < 4; k++) {
        int32_t x = x0 + g * (4 * cw + gap) + k * cw, cx = x + (cw - 1) / 2, cy = y + ch / 2;
        int on = k == 0 ? rmx[g].mute : k == 1 ? rmx[g].solo : k == 2 ? !ri[g].run : 0;
        col_t c = ri_col(g), ink = on ? th->bg : c;
        if (on) grect(x, y, cw - 1, ch, c); else { galpha(k == 3 ? 90 : 150); gbox(x, y, cw - 1, ch, c); galpha(256); }
        TCH_AT(x, y, cw - 1, ch, TCH_KEY, (uint32_t)R_LOW[g * 4 + k] | TCHK_ONLY);   /* (touch: its key, a tap each) */
        if (k == 2) grect(cx - 2, cy - 2, 4, 4, ink);   /* (stop: a square) */
        else gtextc(cx + 1, cy - 2, k == 0 ? "M" : k == 1 ? "S" : "L", ink, 1);
    }
}
/* ---------------------------------------------------------------- THE PATH (docs/LAUNCHER.md; it replaced THE STEPPING
 * STONES of O25, whose screen and controls it keeps). SEQ tapped at the pool: per bar and instrument what it does,
 * over four channels of water, one an instrument: a STONE (slot n holds a slab: it plays), a DROP (slot n holds an
 * amber: the knobs go there) or WATER (live). The knob rule (docs/KNOBS.md): SELECT along the path, ALGORITHM the
 * channels, PRESETS the slot (or water). PLAY lifts a stone and sets it down (a swap), EDIT copies it onto the next,
 * ARP a drop's JUMP or GLIDE, OCT- OCT+ the path's length, SEQ: THE PATH plays or rests, REC held clears it, a bottom
 * key goes to that bar, HOME the pool. REC held in ALL FOUR writes it as it is played (ac_launch.h) */
#define AR_VIS 8                                 /* bars in view at once (a page) */
static void ar_log(const char *what)
{
#ifdef DINGHY_HOST
    printf("%6u ms  path: %s; channel %d, bar %d; path", fm1_ms, what, (int)ar.cl, (int)ar.cs + 1);
    { int s; for (s = 0; s < ar.len; s++) printf(" %d%s", (int)AR_SLOT(ar.st[ar.cl][s]), ar.st[ar.cl][s] & AR_JUMP ? "j" : ""); }
    printf(" (%s)\n", ar.on ? "it plays" : "it rests");
#else
    (void)what;
#endif
}
static void ar_touched(void)                     /* a cell changed: the path is what plays */
{
    if (!ar.on) { ar.on = 1; lch_path_start(); rm_say("THE PATH", "PLAYS"); }
}
static void ar_clear(void) { int l, s; for (l = 0; l < RI_N; l++) for (s = 0; s < AR_N; s++) ar.st[l][s] = 0; }
static void arr_open(void)
{
    if (!ar.len) { ar.len = 8; ar_clear(); }
    ar.cs = (uint8_t)imin(ar.cs, ar.len - 1); ar.lift = 0;
    mx.arr = 1; snd_ui(79);
    ar_log("opened");
}
static void arr_tick(int32_t dt, const int32_t *kn)
{
    static int32_t rec_t;
    int32_t d, k;
    (void)kn;
    if (BDOWN(BTN_REC)) rec_t = 0;
    if (BHELD(BTN_REC)) { rec_t += dt; if (rec_t >= 900 && rec_t - dt < 900) { ar_clear(); ar.lift = 0; rm_say("THE PATH", "CLEARED: ALL WATER"); snd_ui(55); ar_log("cleared"); } }
    if ((d = in.enc[ENC_SELECT]) != 0) {
        ar.cs = (uint8_t)iclamp(ar.cs + (d > 0 ? 1 : -1), 0, ar.len - 1); snd_ui(ar.lift ? 74 : 72);
    }
    if ((d = in.enc[ENC_ALGORITHM]) != 0) {
        if (ar.lift) snd_ui(55);                 /* (a stone stays in its own channel) */
        else { ar.cl = (uint8_t)iclamp(ar.cl + (d > 0 ? 1 : -1), 0, RI_N - 1); snd_ui(72); }
    }
    if ((d = in.enc[ENC_PRESETS]) != 0 && !ar.lift) {
        uint8_t *p = &ar.st[ar.cl][ar.cs];
        *p = (uint8_t)((AR_SLOT(*p) + 5 + (d > 0 ? 1 : -1)) % 5);
        ar_touched(); snd_ui(*p ? 76 : 60); ar_log("slot");
    }
    if (BDOWN(BTN_ARP) && !ar.lift) {            /* a drop: JUMP or GLIDE */
        uint8_t *p = &ar.st[ar.cl][ar.cs];
        if (AR_SLOT(*p) && lx_type(ar.cl * 4 + AR_SLOT(*p) - 1) == LT_AMBER) { *p ^= AR_JUMP; rm_say("THIS DROP", *p & AR_JUMP ? "JUMPS" : "GLIDES"); snd_ui(*p & AR_JUMP ? 84 : 72); ar_log("jump or glide"); }
        else { rm_say("ARP: JUMP OR GLIDE", "ONLY FOR A DROP (AN AMBER)"); snd_ui(55); }
    }
    if (BDOWN(BTN_PLAY)) {
        if (!ar.lift) { ar.lift = 1; ar.lift_from = ar.cs; snd_ui(84); ar_log("lifted"); }
        else {
            uint8_t *row = ar.st[ar.cl], x = row[ar.lift_from];
            row[ar.lift_from] = row[ar.cs]; row[ar.cs] = x; ar.lift = 0;
            ar_touched(); snd_ui(67); ar_log("set down");
        }
    }
    if (BDOWN(BTN_EDIT) && !ar.lift && ar.cs + 1 < ar.len) {
        ar.st[ar.cl][ar.cs + 1] = ar.st[ar.cl][ar.cs]; ar.cs++;
        ar_touched(); snd_ui(79); ar_log("copied on");
    }
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP) && !ar.lift) {
        ar.len = (uint8_t)iclamp(ar.len + (BDOWN(BTN_OCT_UP) ? 1 : -1), 1, AR_N);
        ar.cs = (uint8_t)imin(ar.cs, ar.len - 1);
        rm_say_n("THE PATH, BARS", ar.len); ar_log("length");
    }
    if (BDOWN(BTN_SEQ)) {                        /* THE PATH plays or rests */
        ar.on = !ar.on;
        if (ar.on) lch_path_start(); else lch_path_rest();
        rm_say("THE PATH", ar.on ? "PLAYS FROM THE BAR LINE" : "RESTS"); snd_ui(ar.on ? 84 : 72);
        ar_log("SEQ");
    }
    for (k = 0; k < 16; k++) if ((in.kdown >> R_LOW[k] & 1u) && k < ar.len) { ar.cs = (uint8_t)k; snd_ui(72); ar_log("key"); }
    ar.page = (uint8_t)(ar.cs / AR_VIS);
    if (ar.on) led_btn_want |= 1u << BTN_SEQ;
    led_play_breathe = 1;
}
static void arr_draw(void)
{
    static const char *const NM[RI_N] = {"ROOT", "GEOD", "RACK", "SEAM"};
    int32_t pb = lch_path_bar(), l, s, s0 = ar.page * AR_VIS, sw = 25, x0 = 36, y0 = 54, lh = 34, i;
    uint32_t pos = (rm.tq8 >> 8) % TICKS_BAR;
    char b[24];
    gclear(th->bg);
    gtextc(120, 3, "THE PATH", th->text, 1);
    gtextc(120, 13, lch_path_says(), ar.on ? th->pad : th->mute, 1);
    { char r[16]; int32_t q = 0, a = s0 + 1, z = imin(s0 + AR_VIS, ar.len);
      if (a >= 10) r[q++] = (char)('0' + a / 10); r[q++] = (char)('0' + a % 10); r[q++] = '-';
      if (z >= 10) r[q++] = (char)('0' + z / 10); r[q++] = (char)('0' + z % 10); r[q++] = '/';
      if (ar.len >= 10) r[q++] = (char)('0' + ar.len / 10); r[q++] = (char)('0' + ar.len % 10); r[q] = 0;
      gtextr(236, 3, r, th->mute, 1); }
#if AC_WINTER
    if (WN) { wnr_lights(24, 3, 14, 2u); for (l = 0; l < RI_N; l++) wn_icicles(x0 - 4, 236, y0 + l * lh + 28, (uint32_t)l + 7u, 6, WNC_FROST); }
#endif
    for (l = 0; l < RI_N; l++) {                 /* the channels: water in the instrument's colour, ripples drifting */
        int32_t y = y0 + l * lh;
        col_t c = ri_col(l);
        galpha(l == ar.cl ? 60 : 30); grect(x0 - 4, y + 6, 236 - x0 + 4, 22, c); galpha(256);
        for (i = 0; i < 12; i++) {
            int32_t x = x0 - 4 + (int32_t)(((uint32_t)i * 37u + rm.t / 60u + (uint32_t)l * 13u) % (uint32_t)(236 - x0));
            galpha(70); ghl(x, x + 3, y + 9 + (i % 3) * 7, c); galpha(256);
        }
        {   /* (2026-12-08: a loaded instrument's row by its own name, its first four letters) */
            char nm4[5];
            const char *q = mi_on(l) ? ri_short(l) : NM[l];
            int k;
            for (k = 0; k < 4 && q[k]; k++) nm4[k] = q[k];
            nm4[k] = 0;
            gtext(3, y + 14, nm4, l == ar.cl ? th->text : c, 1);
        }
        TCH_AT(0, y + 4, x0 - 4, 26, TCH_LINE, TCHL(l, l == ar.cl, ENC_ALGORITHM, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: the channel's name goes to it) */
        for (s = s0; s < s0 + AR_VIS && s < ar.len; s++) {
            int32_t cx = x0 + (s - s0) * sw + sw / 2, cy = y + 17, v = AR_SLOT(ar.st[l][s]);
            int lifted = ar.lift && l == ar.cl && s == ar.lift_from, here = l == ar.cl && s == ar.cs, on = s == pb && ar.on;
            TCH_AT(cx - 12, cy - 12, 24, 24, TCH_LINE, l == ar.cl ? TCHL(s, s == ar.cs, ENC_SELECT, ENC_PRESETS, TCH_NOBTN, 0) : TCHL(l, 0, ENC_ALGORITHM, TCH_NOENC, TCH_NOBTN, 0));
            if (lifted) continue;
            lch_path_cell(l, v, ar.st[l][s] & AR_JUMP, cx, cy, on, c);
            if (here && !ar.lift) garc(cx, cy, 13, 11, 0, 65536, th->text, 0);
        }
    }
    if (ar.lift) {                               /* the stone in hand: up off the water over where it would go, its shadow */
        int32_t y = y0 + ar.cl * lh, cx = x0 + (ar.cs - s0) * sw + sw / 2, cy = y + 17, v = AR_SLOT(ar.st[ar.cl][ar.lift_from]);
        galpha(140); gellf(cx, cy + 3, 9, 4, th->bg, 0); galpha(256);
        lch_path_cell(ar.cl, v, ar.st[ar.cl][ar.lift_from] & AR_JUMP, cx, cy - 8, 0, ri_col(ar.cl));
        if (!v) { b[0] = '~'; b[1] = 0; gtextc(cx, cy - 11, b, ri_col(ar.cl), 1); }
    }
    if (pb >= s0 && pb < s0 + AR_VIS && ar.on) {   /* Rock hops along the top, over the bar that plays */
        int32_t f = (int32_t)pos * 256 / (int32_t)TICKS_BAR, hx = x0 + (pb - s0) * sw + sw / 2, hop = isin(f * 128) * 10 >> 14;
        deco_rock(hx, y0 - 8 - hop, 200, 0, 256, pf.eq, rm.t);
    }
    grect(0, 192, AC_W, AC_H - 192, th->bg);
    gtextc(120, 196, "SELECT \xE2\x86\x90\xE2\x86\x92  ALGORITHM \xE2\x86\x91\xE2\x86\x93  PRESETS: SLOT", th->mute, 1);
    gtextc(120, 207, ar.lift ? "PLAY: SET IT DOWN" : "PLAY: LIFT  EDIT: COPY ON  OCT: LENGTH  ARP: JUMP", th->mute, 1);
    {
        int32_t hw = gtextw(TR(T_FW_ROOM), 1), w = gtextw("SEQ: PLAYS OR RESTS  ", 1) + hw, x = 120 - w / 2;   /* (HOME: the room) */
        gtext(gtext(x, 218, "SEQ: PLAYS OR RESTS  ", th->mute, 1), 218, TR(T_FW_ROOM), th->mute, 1);
        TCH_AT(x - 3, 216, gtextw("SEQ: PLAYS OR RESTS", 1) + 6, 10, TCH_BTN, BTN_SEQ);
        TCH_AT(x + w - hw - 3, 216, hw + 6, 10, TCH_BTN, BTN_HOME);
    }
    TCH_AT(0, 205, AC_W, 10, TCH_BTN, BTN_PLAY);
}
/* ALGORITHM at the pool: the tempo (together: the tempo is the room's, anyone at the pool sets it) */
static void mix_tempo(void)
{
    if (in.enc[ENC_ALGORITHM] && (!tr_follow || rn_follows())) { rm.bpm = (uint8_t)iclamp(rm.bpm + in.enc[ENC_ALGORITHM] * 2, 50, 200); rm_say_n("TEMPO", rm.bpm); room_echo_set(); }
}
/* the pool being played (open, or the dish chosen in the four-way view): KNOB 1-4 and what is held with them, SELECT,
   PRESETS, the buttons' taps, OCT, PLAY, the keys */
static void mix_playing(const int32_t *kn, int32_t any)
{
    int32_t i;
    if (BHELD(BTN_LFO)) { if (kn[0]) { mx.stir = (uint8_t)iclamp(mx.stir + kn[0], 0, 8); mx.stir_on = 1; } if (kn[1]) mx.stir_rate = (uint8_t)iclamp(mx.stir_rate + kn[1], 0, 3); if (any) rm.held_used = 1; }
    else if (BHELD(BTN_ARP)) { if (kn[0]) { mx.dive_every = (uint8_t)iclamp(mx.dive_every + kn[0], 0, 3); mx.dive_on = 1; } if (kn[1]) mx.dive_max = (uint8_t)iclamp(mx.dive_max + kn[1], 0, 2); if (any) rm.held_used = 1; }
    else if (BHELD(BTN_FX)) {
        if (kn[0]) rm.etime = (uint8_t)iclamp(rm.etime + kn[0], 0, 3); if (kn[1]) rm.efb = (uint8_t)iclamp(rm.efb + kn[1], 0, 8);
        if (kn[2]) { rm.water = (uint8_t)iclamp(rm.water + kn[2], 0, EF_N - 1); rm_say("THE WATER", WATER_NAME[rm.water]); }   /* (O28 stage 2) */
        for (i = 0; i < RI_N; i++) if (in.kdown >> R_LOW[i * 4] & 1u) {   /* the first key of a stone's four: under, or up */
            rm_wl_set(i, rm.wl[i] ? 0 : rm.wlast[i] ? rm.wlast[i] : 4); rm.held_used = 1; mx.sel = (uint8_t)i; rm_say(RD[i]->name, rm.wet >> i & 1u ? "UNDER THE WATER" : "OUT OF THE WATER");   /* (F1: DRY, or back to its last level) */
            snd_ui(rm.wet >> i & 1u ? 72 : 84); in.kdown &= ~(1u << R_LOW[i * 4]);
#ifdef DINGHY_HOST
            printf("%6u ms  water: %s %s, the water %s\n", fm1_ms, RD[i]->name, rm.wet >> i & 1u ? "wet" : "dry", WATER_NAME[rm.water]);
#endif
        }
        if (any) { rm.held_used = 1; room_echo_set(); }
    }
    else if (BHELD(BTN_ENV)) { for (i = 0; i < 4; i++) if (kn[i]) rmx[i].tone = (uint8_t)iclamp(rmx[i].tone + kn[i], 0, 8); if (any) rm.held_used = 1; }
    else if (!BHELD(BTN_SEL)) {                  /* (SEL held: the scales, rsel_tick) */
        for (i = 0; i < 4; i++) if (kn[i]) { rmx[i].lvl = (uint8_t)iclamp(rmx[i].lvl + kn[i], 0, 16); mx.sel = (uint8_t)i; }
        if (in.enc[ENC_SELECT]) mx.sel = (uint8_t)((mx.sel + 4 + (in.enc[ENC_SELECT] > 0 ? 1 : -1)) % 4);
        if (in.enc[ENC_PRESETS]) rmx[mx.sel].pan = (uint8_t)iclamp(rmx[mx.sel].pan + (in.enc[ENC_PRESETS] > 0 ? 1 : -1), 0, 16);
    }
    if ((in.bup >> BTN_LFO & 1u) && !rm.held_used) { mx.stir_on = !mx.stir_on; rm_say("THE CURRENT", mx.stir_on ? "ON" : "OFF"); snd_ui(mx.stir_on ? 84 : 72); }
    if ((in.bup >> BTN_ARP & 1u) && !rm.held_used) { mx.dive_on = !mx.dive_on; mx.dive_mask = 0; rm_say("DIVES", mx.dive_on ? "ON" : "OFF"); snd_ui(mx.dive_on ? 84 : 72); }
    if ((in.bup >> BTN_SEQ & 1u) && !rm.held_used && !mx.menu) arr_open();   /* (O25: the loop arranged; what plays is chosen in there) */
    if (BDOWN(BTN_OCT_DOWN) || BDOWN(BTN_OCT_UP)) { for (i = 0; i < RI_N; i++) ri[i].oct = (int8_t)iclamp(ri[i].oct + (BDOWN(BTN_OCT_UP) ? 1 : -1), -2, 2); rm_say("OCTAVE", BDOWN(BTN_OCT_UP) ? "ALL UP" : "ALL DOWN"); }
    if (BDOWN(BTN_PLAY)) mix_all();
    for (i = 0; i < 16; i++) if (in.kdown >> R_LOW[i] & 1u) mix_key(i);
}
/* CLEAR ALL SLOTS and ROOM AS NEW (F1, Ben 2026-12-03): as ERASE EVERYTHING in the settings, PLAY held three seconds
   while a bar fills under the warning; a tap only says HOLD PLAY, and let go early nothing happens. mx_hold: ms held
   (-1: done, until PLAY is let go). RAM only (mx's first bytes are the save's) */
static int32_t mx_hold;
#define MX_HOLD_MS 3000
static void mix_hold(int row, int32_t dt)
{
    if (BHELD(BTN_PLAY)) {
        if (mx_hold < 0) return;
        if (!mx_hold) snd_ui(60);
        mx_hold += dt; led_btn_want |= 1u << BTN_PLAY;
        if (mx_hold < MX_HOLD_MS) return;
        mx_hold = -1;
#ifdef DINGHY_HOST
        printf("%6u ms  pool: %s, PLAY held 3 s: done\n", fm1_ms, MR_NAME[row]);
#endif
        if (row == MR_WIPE) { lch_clear_all(); rm_say("THE SLOTS", "ALL CLEARED"); snd_ui(55); }
        else { uint8_t seen = room_seen; room_defaults(); lch_clear_all(); ar.len = 0; ar.on = 0; room_seen = seen; rm.focus = RI_MIX; mx.menu = 1; mx.row = MR_RESET; room_echo_set(); rm_say("THE ROOM", "AS NEW"); snd_chime(0); }
        return;
    }
    if (BDOWN(BTN_PLAY) && !mx_hold) mx_hold = 1;   /* (a tap shorter than a frame: down and up at once) */
    if (mx_hold > 0) {                           /* let go too soon: nothing done */
#ifdef DINGHY_HOST
        printf("%6u ms  pool: %s, PLAY let go after %d ms: nothing done\n", fm1_ms, MR_NAME[row], (int)mx_hold);
#endif
        rm_say("HOLD PLAY", "3 SECONDS"); snd_ui(55);
    }
    mx_hold = 0;
}
static int mix_tick(int32_t dt)
{
    int32_t kn[4], i, any = 0, d;
    for (i = 0; i < 4; i++) { kn[i] = in.enc[ENC_KNOB1 + i]; if (kn[i]) { any = 1; rm_turned = (uint8_t)(1u << i); rm_turned_t = RM_TURNED_MS; } }
    if (rm_turned_t > 0) rm_turned_t -= dt;
    if (rm.note_t > 0) rm.note_t -= dt;
    if (ks_tick()) return 0;                     /* KEEP AS A SONG is up over the pool (ac_profrec.h): its buttons */
    for (i = 0; i < RI_N; i++) { mx.ripple[i] += dt; if (rm.pulse[i] > 120 && mx.ripple[i] > 220) mx.ripple[i] = 0; }
    if (BDOWN(BTN_LFO) || BDOWN(BTN_ENV) || BDOWN(BTN_FX) || BDOWN(BTN_SEQ) || BDOWN(BTN_ARP) || BDOWN(BTN_SEL)) rm.held_used = 0;
    i = rm_home(dt);
    if (i == 2) { if (mx.arr) { mx.arr = 0; ar.lift = 0; } mx.menu = 0; rhat_call(RI_MIX); return 0; }   /* held: the room, the Hat with THE POOL chosen */
    if (i == 1) { if (mx.arr) { mx.arr = 0; ar.lift = 0; ar_log("closed"); } mx.menu = 0; return 1; }   /* a tap: the room (2026-12-15, Ben: ALL FOUR, THE POOL, the room) */
    if (BDOWN(BTN_SAVE)) { room_keep(); rm_say("SAVED", "THE WHOLE ROOM"); snd_chime(0); }
    rsel_tick(dt, kn);                           /* SEL held: the scales */
    if (mx.arr) { arr_tick(dt, kn); return 0; }   /* THE STEPPING STONES have the buttons and knobs (O25) */
    if (BDOWN(BTN_EDIT)) { mx.menu = !mx.menu; snd_ui(mx.menu ? 79 : 67); }
    if (BDOWN(BTN_REC)) { if (lch_on()) rm_say("RECORDING IS IN", "ALL FOUR"); else rm_say("PLAYING TOGETHER:", "THE LAUNCHER RESTS"); snd_ui(64); }
    mix_tempo();
    if (mx.menu) {                               /* the menu: every setting, a row each */
        if (in.enc[ENC_SELECT]) mx.row = (uint8_t)iclamp(mx.row + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, MR_N - 1);
        d = kn[0] + kn[1] + kn[2] + kn[3]; d = d > 0 ? 1 : d < 0 ? -1 : 0;
        if (mx.row >= MR_LEVEL && mx.row <= MR_TONE) { for (i = 0; i < 4; i++) if (kn[i]) { uint8_t *p = mx_chan(mx.row, i); *p = (uint8_t)iclamp(*p + kn[i], 0, mx.row <= MR_PAN ? 16 : 8); } }
        else if (mx.row == MR_OCT) { for (i = 0; i < 4; i++) if (kn[i]) ri[i].oct = (int8_t)iclamp(ri[i].oct + kn[i], -2, 2); }
        else if (d) switch (mx.row) {
        case MR_TEMPO: if (!tr_follow || rn_follows()) rm.bpm = (uint8_t)iclamp(rm.bpm + d, 50, 200); break;
        case MR_SCALE: rm.scale = (uint8_t)((rm.scale + RSC_N + d) % RSC_N); break;
        case MR_ROOT: rm.root = (uint8_t)((rm.root + 12 + d) % 12); break;
        case MR_ETIME: rm.etime = (uint8_t)iclamp(rm.etime + d, 0, 3); break;
        case MR_EFB: rm.efb = (uint8_t)iclamp(rm.efb + d, 0, 8); break;
        case MR_STIR: mx.stir = (uint8_t)iclamp(mx.stir + d, 0, 8); mx.stir_on = mx.stir > 0; break;
        case MR_STIRRATE: mx.stir_rate = (uint8_t)iclamp(mx.stir_rate + d, 0, 3); break;
        case MR_DIVE: mx.dive_every = (uint8_t)iclamp(mx.dive_every + d, 0, 3); break;
        case MR_DIVEMAX: mx.dive_max = (uint8_t)iclamp(mx.dive_max + d, 0, 2); break;
        default: break;
        }
        if (any) room_echo_set();
        if (BDOWN(BTN_PLAY) && mx.row == MR_SONG) { if (lch_path_any()) ks_open(KS_LOOP); else { rm_say("THE PATH", "IS EMPTY"); snd_ui(55); } }   /* (one of the two songs kept with the rock) */
        if (mx.row == MR_WIPE || mx.row == MR_RESET) mix_hold(mx.row, dt);   /* (F1, Ben 2026-12-03: PLAY held three seconds) */
        else mx_hold = 0;
        return 0;
    }
    mix_playing(kn, any);
    return 0;
}
/* dives: once every so many bars one stone goes under, or one comes back up */
static void mix_step(void)
{
    static const uint16_t EV[4] = {384, 768, 1536, 3072};
    int i, n = 0;
    if (!mx.dive_on || !rn_auth(RI_MIX) || !rm_cross(EV[mx.dive_every & 3u], 0, 0)) return;   /* (together: one FM-1 draws the dives, the rest are told) */
    for (i = 0; i < RI_N; i++) n += mx.dive_mask >> i & 1;
    i = (int)(ac_rnd() % RI_N);
    if (n > mx.dive_max || ((mx.dive_mask >> i & 1u) && n)) { for (i = 0; i < RI_N; i++) if (mx.dive_mask >> i & 1u) { mx.dive_mask &= (uint8_t)~(1u << i); break; } }
    else mx.dive_mask |= (uint8_t)(1u << i);
}
static void mix_stone_xy(int i, int32_t *x, int32_t *y)
{
    *x = 120 + rm_pan_eff(i) * 68 / 80;
    *y = 44 + rm_lvl_eff(i) * 112 / 16;
}
/* the pool's four knobs along the foot, as what is held makes them (the pool, and the dish in the four-way view);
   answers the strip's hint for what is held (0: none) */
static const char *mix_knobs_draw(void)
{
    static const char *const FXN[4] = {"ECHO TIME", "ECHO LASTS", "THE WATER", 0}, *const LFN[4] = {"HOW FAR", "HOW SLOW", 0, 0}, *const ARN[4] = {"HOW OFTEN", "AT ONCE", 0, 0};
    const char *n[4], *w[4] = {0, 0, 0, 0}, *hint = 0;
    int32_t v[4], m[4], i;
    for (i = 0; i < 4; i++) { n[i] = RD[i]->name; v[i] = rmx[i].lvl; m[i] = 16; }
    if (!mx.menu) {
        if (BHELD(BTN_LFO)) { for (i = 0; i < 4; i++) n[i] = LFN[i]; v[0] = mx.stir; m[0] = 8; v[1] = mx.stir_rate; m[1] = 3; w[1] = MX_BARS[mx.stir_rate & 3u]; hint = "LFO: THE CURRENT"; }
        else if (BHELD(BTN_ARP)) { for (i = 0; i < 4; i++) n[i] = ARN[i]; v[0] = mx.dive_every; m[0] = 3; w[0] = MX_BARS[mx.dive_every & 3u]; v[1] = mx.dive_max + 1; m[1] = 3; hint = "ARP: DIVES"; }
        else if (BHELD(BTN_FX)) { for (i = 0; i < 4; i++) n[i] = FXN[i]; v[0] = rm.etime; m[0] = 3; w[0] = MX_ET[rm.etime & 3u]; v[1] = rm.efb; m[1] = 8; v[2] = rm.water; m[2] = EF_N - 1; w[2] = WATER_NAME[rm.water]; hint = "FX: ECHO, WATER  KEY: WET OR DRY"; }
        else if (BHELD(BTN_ENV)) { for (i = 0; i < 4; i++) { v[i] = rmx[i].tone; m[i] = 8; } hint = "ENV: THE TONE OF EACH"; }
    }
    /* (2026-12-08, Ben, THE CASCADE loaded in the first place: "in the mixer it does say ROOTS") each knob by the short
       name of what is in its place: a loaded instrument's own */
    if (!hint || BHELD(BTN_ENV)) for (i = 0; i < 4; i++) n[i] = ri_short(i);
#ifdef DINGHY_HOST
    {   /* (tests/poolnames_test.sh) the names on the pool's knobs, whenever they change */
        static const char *was[4];
        if (n[0] != was[0] || n[1] != was[1] || n[2] != was[2] || n[3] != was[3]) {
            for (i = 0; i < 4; i++) was[i] = n[i];
            printf("%6u ms  the pool's knobs: %s, %s, %s, %s\n", fm1_ms, n[0], n[1], n[2], n[3]);
        }
    }
#endif
    rm_knobs(n, v, m, 0, w, th->pad, rm_turned_t > 0 ? rm_turned : 0);
    return hint;
}
static void mix_draw(void)
{
    if (mx.arr) { arr_draw(); return; }
    const char *hint;
    int32_t i, k;
    gclear(th->bg);
    /* the pool: seen from above its near edge, far at the top */
#if AC_WINTER
    galpha(30); gellf(120, 104, 112, 84, WN_WATER(th->caps[4]), 0); galpha(256);
#else
    galpha(30); gellf(120, 104, 112, 84, th->caps[4], 0); galpha(256);
#endif
    garc(120, 104, 112, 84, 0, 65536, th->rim, 1);
    for (k = 1; k < 4; k++) { galpha(40); garc(120, 104, 112 - k * 26, 84 - k * 20, 0, 65536, th->mute, 0); }
    galpha(256);
#if AC_WINTER
    if (WN) wnr_pool();
#endif
    gtextc(120, 22, "QUIET", th->mute, 1); gtextc(120, 178, "LOUD", th->mute, 1);
    if (rm.water) { gtext(6, 178, WATER_NAME[rm.water], rm.wet ? th->caps[4] : th->mute, 1); TCH_AT(3, 175, gtextw(WATER_NAME[rm.water], 1) + 6, 10, TCH_BTN, BTN_FX); }   /* (O28 stage 2: THE WATER, FX) */ gtext(12, 101, "L", th->mute, 1); gtextr(228, 101, "R", th->mute, 1);
    if (mx.stir_on && mx.stir) for (k = 0; k < 6; k++) {   /* the current: marks going round */
        static const uint16_t PER[4] = {384, 768, 1536, 3072};
        uint32_t per = PER[mx.stir_rate & 3u];
        int32_t a = (int32_t)(((rm.tq8 >> 4) % (per * 16u)) * 4096u / per) + k * 10923;
        galpha(120); gline(120 + ((96 * icos(a)) >> 14), 104 + ((72 * isin(a)) >> 14), 120 + ((96 * icos(a + 1500)) >> 14), 104 + ((72 * isin(a + 1500)) >> 14), th->pad); galpha(256);
    }
    if (rm.water) for (k = 0; k < 3 + rm.water % 4; k++) {   /* (O28 stage 2) THE WATER: its surface moving as its state says */
        int32_t a = (int32_t)(rm.t * (4u + rm.water * 2u)) + k * 14000, rx = 30 + k * 13 + rm.water * 2, ry = 22 + k * 10;
        galpha(50 + rm.water * 4); garc(120 + ((rx / 4 * icos(a)) >> 14), 104 + ((ry / 4 * isin(a * (1 + rm.water % 3))) >> 14), rx, ry, a & 65535, (a & 65535) + 9000 + rm.water * 900, th->caps[4], 0); galpha(256);
    }
    for (i = 0; i < RI_N; i++) {
        int32_t x, y, r = 9, under = (mx.dive_on && (mx.dive_mask >> i & 1u)) || rmx[i].mute;
        col_t c = ri_col(i);
        mix_stone_xy(i, &x, &y);
        if (rm.wet >> i & 1u) {                  /* (O28 stage 2) under the water: a ring of it round the stone, moving as the water does */
            int32_t a = (int32_t)(rm.t * (6u + rm.water * 3u)) + i * 9000;
            galpha(rm.water ? 150 : 70); garc(x, y + 2, 13 + ((2 * isin(a)) >> 14), 5, 0, 65536, th->caps[4], 1); galpha(256);
        }
        if (mx.ripple[i] < 900 && !under) { galpha(256 - mx.ripple[i] * 256 / 900); garc(x, y, 10 + mx.ripple[i] / 30, 7 + mx.ripple[i] / 44, 0, 65536, c, 0); galpha(256); }
        galpha(under ? 70 : 256);
        gellf(x, y + 3, r + 2, 4, th->bg, 0);
        gdisc(x, y, r, under ? th->bg : c); gcirc(x, y, r, c);
#if AC_WINTER
        if (WN && !under && !rmx[i].solo && ri[i].run) wnr_stone(x, y);
#endif
        if (i == mx.sel) gcirc(x, y, r + 3, th->text);
        if (rmx[i].solo) gtextc(x, y - 2, "S", th->bg, 1);
        else if (!ri[i].run) grect(x - 2, y - 2, 5, 5, th->bg);
        galpha(256);
        if (i == mx.sel) gfit(x, y + r + 6, 90, RD[i]->name, th->text, 1);
        TCH_AT(x - 13, y - 13, 26, 26, TCH_STONE, (uint32_t)i);   /* (touch: the stone taken in hand, moved near or far, left or right) */
    }
    mix_keymap(2, 189, 14, 10, 4);               /* what the bottom row does, and what is on */
    if (mx.menu) {
        int32_t top = iclamp(mx.row - 5, 0, MR_N - 11), x = 14, y = 18, wd = 212, h = 172;
        TCH_COVER();                              /* (touch: the menu's own places are O3's, docs/TOUCH.md) */
        char nb[8];
        grect(x, y, wd, h, th->panel); gbox(x, y, wd, h, th->pad);
        gtext(x + 6, y + 5, "THE POOL", th->text, 1);
        for (i = 0; i < RI_N; i++) gfit(x + 104 + i * 27, y + 5, 26, ri_tag(i), ri_col(i), 1);
        for (k = 0; k < 11; k++) {
            int row = top + k;
            int32_t ry = y + 18 + k * 13;
            const char *val = 0;
            if (row == mx.row) { grect(x + 3, ry - 2, wd - 6, 12, th->bg); gtext(x + 5, ry + 1, "\xE2\x86\x92", th->pad, 1); }
            /* (touch: a row gone to (and PLAY, which only the last two use); its value dragged, KNOB 1; on the four
               bars' rows each bar its own KNOB) */
            TCH_AT(x + 3, ry - 2, 98, 12, TCH_LINE, TCHL(row, row == mx.row, ENC_SELECT, ENC_SELECT, row >= MR_SONG ? BTN_PLAY : TCH_NOBTN, row >= MR_WIPE ? TCHL_HOLD : 0));
            TCH_AT(x + 101, ry - 2, wd - 104, 12, TCH_IF(!(row >= MR_LEVEL && row <= MR_OCT), TCH_ENC), TCHE(ENC_KNOB1, 10, TCHE_ONE));
            TCH_AT(x + 102, ry - 2, 27, 12, TCH_IF(row >= MR_LEVEL && row <= MR_OCT, TCH_ENC), TCHE(ENC_KNOB1, 6, 0));
            TCH_AT(x + 129, ry - 2, 27, 12, TCH_IF(row >= MR_LEVEL && row <= MR_OCT, TCH_ENC), TCHE(ENC_KNOB2, 6, 0));
            TCH_AT(x + 156, ry - 2, 27, 12, TCH_IF(row >= MR_LEVEL && row <= MR_OCT, TCH_ENC), TCHE(ENC_KNOB3, 6, 0));
            TCH_AT(x + 183, ry - 2, 27, 12, TCH_IF(row >= MR_LEVEL && row <= MR_OCT, TCH_ENC), TCHE(ENC_KNOB4, 6, 0));
            gtext(x + 14, ry + 1, MR_NAME[row], row == mx.row ? th->text : th->mute, 1);
            nb[0] = 0;
            if (row >= MR_LEVEL && row <= MR_TONE) { for (i = 0; i < 4; i++) rm_bar(x + 104 + i * 27, ry + 1, 24, *mx_chan(row, i), row <= MR_PAN ? 16 : 8, row == MR_PAN, ri_col(i)); continue; }
            if (row == MR_OCT) { for (i = 0; i < 4; i++) rm_bar(x + 104 + i * 27, ry + 1, 24, ri[i].oct + 2, 4, 1, ri_col(i)); continue; }
            switch (row) {
            case MR_TEMPO: nb[0] = (char)(rm.bpm >= 100 ? '0' + rm.bpm / 100 : ' '); nb[1] = (char)('0' + rm.bpm / 10 % 10); nb[2] = (char)('0' + rm.bpm % 10); nb[3] = 0; val = nb; break;
            case MR_SCALE: val = RSC_NAME[rm.scale]; break;
            case MR_ROOT: val = NOTE_NAME[rm.root]; break;
            case MR_ETIME: val = MX_ET[rm.etime & 3u]; break;
            case MR_STIRRATE: val = MX_BARS[mx.stir_rate & 3u]; break;
            case MR_DIVE: val = MX_BARS[mx.dive_every & 3u]; break;
            case MR_SONG: case MR_WIPE: case MR_RESET: val = PB; break;
            default: break;
            }
            if (val) gtextr(x + wd - 8, ry + 1, val, th->text, 1);
            else rm_bar(x + wd - 60, ry + 1, 52, row == MR_EFB ? rm.efb : row == MR_STIR ? mx.stir : mx.dive_max + 1, row == MR_DIVEMAX ? 3 : 8, 0, th->pad);
        }
        gtext(x + 6, y + h - 10, "SELECT: ROW   KNOBS: SET   EDIT: CLOSE", th->mute, 1);
        TCH_AT(x + 3, y + h - 13, wd - 6, 12, TCH_BTN, BTN_EDIT);
        if (mx.row == MR_WIPE || mx.row == MR_RESET) {   /* (F1) what holding PLAY here does, and the bar filling while it is held */
            const char *wn = mx.row == MR_WIPE ? "THIS CLEARS EVERY SLOT" : "THE WHOLE ROOM GOES BACK TO NEW";
            int32_t by = y + 15;                 /* (over the top rows: the chosen one is near the foot) */
            grect(x + 3, by, wd - 6, 42, th->panel); gbox(x + 8, by + 2, wd - 16, 36, th->caps[0]);
            gtextc(120, by + 8, wn, th->text, 1);
            gtextc(120, by + 17, "HOLD " PB " FOR 3 SECONDS", th->mute, 1);
            gbox(x + 20, by + 27, wd - 40, 6, th->mute);
            grect(x + 22, by + 29, (wd - 44) * imin(imax(mx_hold, 0), MX_HOLD_MS) / MX_HOLD_MS, 2, th->caps[0]);
        }
    }
    hint = mix_knobs_draw();
    grect(0, RSTRIP_Y, AC_W, 10, th->bg);
#if AC_MX
    grect(vx0(), RSTRIP_Y, -vx0(), 10, th->bg); grect(AC_W, RSTRIP_Y, vx1() - AC_W, 10, th->bg);
#endif
    if (rm.note_t > 0) { int32_t x = gtext(4, RSTRIP_Y + 2, rm.note_a, th->mute, 1); gtext(x + 5, RSTRIP_Y + 2, rm.note_b, th->text, 1); }
    else if (hint) gtext(4, RSTRIP_Y + 2, hint, th->mute, 1);
    else {
        int32_t x = 4;
        /* (touch: each word its button: CURRENT is LFO, DIVES ARP, PATH SEQ) */
        TCH_AT(x - 3, RSTRIP_Y, gtextw("CURRENT", 1) + 6, 10, TCH_BTN, BTN_LFO);
        x = gtext(x, RSTRIP_Y + 2, "CURRENT", mx.stir_on ? th->pad : th->mute, 1) + 6;
        TCH_AT(x - 3, RSTRIP_Y, gtextw("DIVES", 1) + 6, 10, TCH_BTN, BTN_ARP);
        x = gtext(x, RSTRIP_Y + 2, "DIVES", mx.dive_on ? th->pad : th->mute, 1) + 6;
        TCH_AT(x - 3, RSTRIP_Y, gtextw("PATH", 1) + 6, 10, TCH_BTN, BTN_SEQ);
        x = gtext(x, RSTRIP_Y + 2, "PATH", ar.on && ar.len ? th->pad : th->mute, 1) + 6;
        int32_t hw = gtextw(TR(T_FW_ROOM), 1), ew = gtextw("EDIT: MENU  ", 1);   /* (HOME: the room) */
        gtextr(236, RSTRIP_Y + 2, TR(T_FW_ROOM), th->mute, 1); gtextr(236 - hw, RSTRIP_Y + 2, "EDIT: MENU  ", th->mute, 1);
        TCH_AT(232 - hw - ew, RSTRIP_Y, ew, 10, TCH_BTN, BTN_EDIT);
        TCH_AT(236 - hw - 3, RSTRIP_Y, hw + 7, 10, TCH_BTN, BTN_HOME);
    }
    {
        char tb[12]; int k2 = 0;
        if (rm.bpm >= 100) tb[k2++] = (char)('0' + rm.bpm / 100);
        tb[k2++] = (char)('0' + rm.bpm / 10 % 10); tb[k2++] = (char)('0' + rm.bpm % 10); tb[k2++] = ' '; tb[k2++] = 'B'; tb[k2++] = 'P'; tb[k2++] = 'M'; tb[k2] = 0;
        rm_head("THE POOL", tb, th->pad);
        TCH_AT(4 + gtextw("THE POOL", 1), 0, gtextw(tb, 1) + 24, 13, TCH_ENC, TCHE(ENC_ALGORITHM, 6, 0));   /* (touch: the tempo dragged) */
    }
    if (ks_up()) ks_draw();                      /* KEEP AS A SONG, over the pool */
}
static void mix_key_leds(void)
{
    int i;
    for (i = 0; i < RI_N; i++) {
        if (rmx[i].mute) led_key_dim_want |= 1u << R_LOW[i * 4]; else led_key_want |= 1u << R_LOW[i * 4];
        if (rmx[i].solo) led_key_want |= 1u << R_LOW[i * 4 + 1];
        if (ri[i].run) led_key_want |= 1u << R_LOW[i * 4 + 2];
        if (lch.cur[i]) led_key_dim_want |= 1u << R_LOW[i * 4 + 3];   /* (LIVE: lit while it plays a slab) */
    }
}
static void mix_leds(void)
{
    mix_key_leds();
    if (mx.stir_on) led_btn_want |= 1u << BTN_LFO;
    if (mx.dive_on) led_btn_want |= 1u << BTN_ARP;
    if (ar.on && ar.len) led_btn_want |= 1u << BTN_SEQ;
    if (mx.menu) led_btn_want |= 1u << BTN_EDIT;
    if (mx.menu && (mx.row == MR_WIPE || mx.row == MR_RESET)) led_play_breathe = 1;   /* (F1: PLAY held does it) */
    if (rm.rec) led_btn_want |= 1u << BTN_REC;
    if (!mx.all_stop && (rm.tq8 >> 8) % TICKS_BEAT < 20u) led_btn_want |= 1u << BTN_PLAY;
}


/* ---------------------------------------------------------------- THE QUICK MIX: GLO held, anywhere in the room.
 * rq_tick is called by arcave.c every frame in the room, before it reads GLO's tap: it answers 1 on the frame GLO is
 * let go if this press was a hold (so the settings do not open). Up after 140 ms, or at once with the first key. */
/* the Hat in the room: on, what he is doing (RHS_...), the topic he tells, the list's row, the topics heard (bit a topic:
   this time the FM-1 is on, not saved), how far his page has got for its stage directions; t: ms in what he does */
static struct { uint8_t on, st, topic, row, heard, page, zoomed, stirred, keep_stir, keep_stir_on, wait; int32_t t, pt; } rhat;   /* (wait, R3: THE INSTRUMENTS' last page waits for the picture to come back out) */
static void rhat_close(void);
static void rhat_call(int from);
#define RH_FOUR 254                              /* (rhat_call: from ALL FOUR) */
#define RQ_UP 140
#define RQ_TAP 300
static struct { uint8_t on, used, held; int32_t t; } rq;
static struct { uint8_t on, row; } rsm;          /* the room's settings are up */
static void room_jump(int st);
static int rq_tick(int32_t dt)
{
    int32_t i, kn;
    if (rhat.on || rsm.on || rh.leave) { rq.on = 0; rq.held = 0; return 0; }
    if (BDOWN(BTN_GLO)) { rq.held = 1; rq.t = 0; rq.used = 0; rq.on = 0; }
    if (!rq.held) return 0;
    if (!BHELD(BTN_GLO)) {                       /* let go: gone */
        int was = rq.used || rq.t >= RQ_TAP;
        rq.on = 0; rq.held = 0;
        if (was) snd_ui(67);
        return was;
    }
    rq.t += dt;
    for (i = 0; i < 16; i++) if (in.kdown >> R_LOW[i] & 1u) { mix_key(i); rq.used = 1; }
    for (i = 0; i < 4; i++) if ((kn = in.enc[ENC_KNOB1 + i]) != 0) { rmx[i].lvl = (uint8_t)iclamp(rmx[i].lvl + kn, 0, 16); mx.sel = (uint8_t)i; rq.used = 1; }
    if (BDOWN(BTN_PLAY)) { mix_all(); rq.used = 1; }
    for (i = 0; i < 5; i++) if (BDOWN(RH_BTN[i])) room_jump(i + 1);   /* (used 2: gone off the screen while GLO is still held) */
    if (!rq.on && (rq.used || rq.t >= RQ_UP)) { rq.on = 1; snd_ui(79); }
    if (rq.on) { mix_key_leds(); led_btn_want |= 1u << BTN_GLO; if (!mx.all_stop && (rm.tq8 >> 8) % TICKS_BEAT < 20u) led_btn_want |= 1u << BTN_PLAY; }
    return 0;
}
static void rq_draw(int32_t y)
{
    int32_t x = 4, w = 232, h = 175, g, any = 0;
    for (g = 0; g < RI_N; g++) any |= rmx[g].solo;
    gveil(th->bg, 20);
    TCH_COVER();                                 /* (touch: over the room, only the quick mix) */
    grect(x, y, w, h, th->panel); gbox(x, y, w, h, th->pad);
    gtext(x + 7, y + 7, "QUICK MIX", th->text, 2);
    gtextr(x + w - 7, y + 10, "LET GO OF GLO: BACK", th->mute, 1);
    for (g = 0; g < RI_N; g++) {                 /* a row each: its name, its level, what it is doing */
        int32_t ry = y + 24 + g * 25, heard = !(rmx[g].mute || (any && !rmx[g].solo)), fill = rm_lvl_eff(g) * 46 / 18;
        col_t c = ri_col(g), cc = heard ? c : th->mute;
        const char *st = rmx[g].mute ? "MUTED" : rmx[g].solo ? "SOLO" : any ? "SILENT" : !ri[g].run ? "STOPPED" : "PLAYING";
        if (heard) { galpha(26 + rm.pulse[g] * 70 / 256); grect(x + 4, ry, w - 8, 23, c); galpha(256); }
        gbox(x + 4, ry, w - 8, 23, g == mx.sel ? th->text : cc);
        gtext(x + 10, ry + 7, ri_short(g), cc, 2);
        gbox(x + 76, ry + 7, 50, 9, th->mute); grect(x + 78, ry + 9, fill, 5, cc);
        /* (touch: its name, its button: straight there; its level's bar dragged, its KNOB) */
        TCH_AT(x + 4, ry, 68, 23, TCH_BTN, g == 0 ? BTN_FX : g == 1 ? BTN_SEL : g == 2 ? BTN_LFO : BTN_EDIT);
        TCH_AT(x + 72, ry, 90, 23, TCH_ENC, TCHE(ENC_KNOB1 + g, 5, 0));
        gtextr(x + w - 10, ry + 7, st, heard ? th->text : th->mute, 2);
        if (rm.water && (rm.wet >> g & 1u)) gtext(x + 130, ry + 9, "WET", cc, 1);   /* (O28 stage 2) under THE WATER */
    }
    mix_keymap(x + 5, y + 128, 13, 12, 4);
    gtext(x + 7, y + 146, "FOUR KEYS EACH: MUTE  SOLO  STOP  LIVE", th->text, 1);
    gtext(x + 7, y + 155, "KNOB 1-4: LEVELS    " PB ": ALL STOP, OR START", th->mute, 1);
    TCH_AT(x + 4, y + 153, w - 8, 9, TCH_BTN, BTN_PLAY);
    gtext(x + 7, y + 164, "FX SEL ENV LFO EDIT: GO STRAIGHT THERE", th->mute, 1);
}

/* ---------------------------------------------------------------- the room's own settings (GLO: the settings; MUSIC
 * ROOM is their first line in here). The room plays on under them, so the click can be heard being set. SELECT or
 * KNOB 1: the line; PRESETS, KNOB 2, PLAY or OCT+: change it; GLO or HOME: close. Kept with the room. */
/* (2026-12-01, Ben) ROCK'S SOUNDS and UI SOUNDS were its first two lines: they are the settings' SOUND MIXER now, for the
   whole game (ac_menu.h). rset.rock and rset.uioff are no longer read from the save (a save's are carried into the
   SOUND MIXER once, arcave.c); rset.rock is only the room's own lessons and tests keeping Rock quiet */
enum { RS_COUNT, RS_WHEN, RS_VOL, RS_ENTER, RS_TOGETHER, RS_HEAR, RS_ENGINE, RS_MVOICE, RS_V0, RS_N = RS_V0 + RI_N };   /* (RS_V0..: each
                                                    place's engine, shown on CHOOSE, 2026-12-14) */
#define RS_VIS RS_V0                             /* (the lines seen at once: more scroll) */   /* (the last two: the MUTABLE engine, 2026-12-13, at
                                                    the end so that every line before keeps its place) */   /* (LESSONS, between COMING IN and TOGETHER, went with the lessons, 2026-12-03;
                                                    METRONOME, the first line, went on Ben's word, F1 2026-12-03: COUNT-IN still clicks) */
static const char *const RS_NAME[RS_V0] = {"COUNT-IN", "WHEN TO SWITCH", "VOLUME", "COMING IN", "TOGETHER", "I HEAR", "SOUND ENGINE",
                                           "MUTABLE VOICE"};
static int rs_n(void) { return rset.mvoice ? RS_N : RS_V0; }   /* (the lines there are: the four places' on CHOOSE) */
static const char *rs_name(int row) { return row < RS_V0 ? RS_NAME[row] : ri_short(row - RS_V0); }
static uint32_t rs_eng(int j) { return rset.eng[j] ? rset.eng[j] : sy_mv_auto((uint32_t)j) & 15u; }   /* (0: by its waves) */
static const char *const RS_HELP[RS_V0 + 1] = {
    "REC HELD IN ALL FOUR WAITS FOR THE NEXT BAR LINE AND CLICKS YOU IN, SO THE PATH IS WRITTEN FROM THE ONE.",
    "A SLAB OR AN AMBER LAUNCHED BY HAND STARTS ON THE NEXT BAR LINE, THE NEXT BEAT, OR AT ONCE. BACK TO LIVE IS ALWAYS ON THE BAR LINE.",
    "HOW LOUD THE ROOM'S INSTRUMENTS ARE, ALL TOGETHER.",
    "WHETHER THE INSTRUMENTS ARE PLAYING WHEN ROCK COMES IN, OR WAIT FOR " PB " AT THE POOL.",
    "WITH A LINK PAGE OPEN, FRIENDS IN THEIR MUSIC ROOMS SHARE ONE ROOM: UP TO FOUR, AN INSTRUMENT EACH.",
    "PLAYING TOGETHER: THE WHOLE ROOM ON EVERY FM-1, OR ON EACH ONLY THE INSTRUMENT ITS PLAYER IS ON.",
    "ARCAVE: THE GAME'S OWN SOUND. MUTABLE: THE INSTRUMENTS THROUGH MUTABLE INSTRUMENTS' PLAITS AND MUTABLE DREAMS' "
    "SOFT VOICES. SWITCH AS THEY PLAY TO COMPARE.",
    "AUTO: EACH INSTRUMENT ITS OWN: ROOTS AND SEAM ANALOG, GEODE FORMANT, RACK HARMONIC, MILL SWARM, CASCADE AERO, "
    "SPRING SILK, MOTHS BREATH. CHOOSE: PICK EACH ONE'S BELOW.",
    "THE ENGINE THIS INSTRUMENT'S NOTES TAKE, ITS DRUMS APART. SILK, AERO AND BREATH ARE MUTABLE DREAMS' SOFT ONES.",
};
__attribute__((noinline)) static const char *rs_val(int row)
{
    switch (row) {
    case RS_COUNT: return rset.countin ? "ON" : "OFF";
    case RS_WHEN: return rset.when == 1 ? "BEAT" : rset.when == 2 ? "AT ONCE" : "BAR LINE";
    case RS_ENTER: return rset.silent ? "STOPPED" : "PLAYING";
    case RS_TOGETHER: return rset.alone ? "OFF" : "ON";
    case RS_HEAR: return rset.mine ? "MY OWN" : "ALL";
    case RS_ENGINE: return rset.engine ? "MUTABLE" : "ARCAVE";
    case RS_MVOICE: return rset.mvoice ? "CHOOSE" : "AUTO";
    case RS_VOL: return 0;
    default: return rs_eng(row - RS_V0) ? mv_name(rs_eng(row - RS_V0)) : "BY WAVE";
    }
}
/* the room's SOUND ENGINE as its settings have it, into the synth (and the engine's memory taken or given back) */
static void room_engine_set(void)
{
    int j;
    for (j = 0; j < RI_N; j++) sy_mv_mine[j] = (uint8_t)(rset.mvoice ? rset.eng[j] : 0u);
    if (rset.engine && sy_mv_on()) sy_eng = 1;
    else sy_eng = 0;                             /* (ARCAVE: no note takes a slot from here, and the notes sounding through
                                                    MUTABLE ring out as they began: handed to their own wave they would click) */
#ifdef DINGHY_HOST
    {
        char v[48] = "AUTO";
        if (rset.mvoice) { snprintf(v, sizeof v, "CHOOSE %s %s %s %s", rs_val(RS_V0), rs_val(RS_V0 + 1), rs_val(RS_V0 + 2), rs_val(RS_V0 + 3)); }
        printf("%6u ms  sound engine %s, voice %s, %u slots of %u B\n", fm1_ms, sy_eng ? "MUTABLE" : "ARCAVE", v, (unsigned)sy_mv_n, (unsigned)mv_slot_bytes());
    }
#endif
}
static void rsm_open(void) { rsm.on = 1; rsm.row = 0; rq.on = 0; rq.held = 0; snd_ui(76); }
static void rsm_tick(void)
{
    int32_t mv = in.enc[ENC_ALGORITHM] + in.enc[ENC_SELECT] + in.enc[ENC_KNOB1], ch = in.enc[ENC_PRESETS] + in.enc[ENC_KNOB2], d;   /* (ALGORITHM up and down: Ben's rule) */
    if (BDOWN(BTN_GLO) || BDOWN(BTN_HOME)) { rsm.on = 0; rhome.down = 0; room_save_now(); snd_ui(67); return; }
    if (mv) { rsm.row = (uint8_t)iclamp(rsm.row + (mv > 0 ? 1 : -1), 0, rs_n() - 1); snd_ui(64 + imin(rsm.row, 9)); }
    if (BDOWN(BTN_PLAY) || BDOWN(BTN_OCT_UP)) ch = 1;
    if (BDOWN(BTN_OCT_DOWN)) ch = -1;
    led_btn_want |= 1u << BTN_GLO; led_play_breathe = 1;
    if (!ch) return;
    d = ch > 0 ? 1 : -1;
    switch (rsm.row) {
    case RS_COUNT: rset.countin = !rset.countin; if (!rset.countin) rm.arm = 0; break;
    case RS_WHEN: rset.when = (uint8_t)((rset.when + 3 + d) % 3); break;
    case RS_VOL: rset.vol = (uint8_t)iclamp(rset.vol + d, 0, 8); break;
    case RS_ENTER: rset.silent = !rset.silent; break;
    case RS_TOGETHER: rset.alone = !rset.alone; break;
    case RS_ENGINE: rset.engine = !rset.engine; room_engine_set(); break;
    case RS_MVOICE: rset.mvoice = !rset.mvoice; room_engine_set(); break;   /* (AUTO, or CHOOSE: each place's line below) */
    case RS_HEAR: rset.mine = !rset.mine; break;
    default: {                                   /* a place's engine: the seven that sound a note, from the one it has */
        int j = rsm.row - RS_V0;
        uint32_t c = rs_eng(j);
        rset.eng[j] = (uint8_t)(c ? (c - 1u + (uint32_t)(MVM_KICK - 1 + d)) % (MVM_KICK - 1) + 1u : d > 0 ? 1u : MVM_KICK - 1u);
        room_engine_set();
        break;
    }
    }
    snd_ui(79);
#ifdef DINGHY_HOST
    printf("%6u ms  room setting %s -> %s\n", fm1_ms, rs_name(rsm.row), rs_val(rsm.row) ? rs_val(rsm.row) : "(volume)");
#endif
}
static void rsm_draw(void)
{
    int32_t x = 6, y = 8, w = 228, h = 224, i, hh, n = rs_n(), first = imax(0, rsm.row - (RS_VIS - 1));
    gveil(th->bg, 22);
    TCH_COVER();                                 /* (touch: as the settings: a line, a drag, a swipe back; GLO: CLOSE) */
    grect(x, y, w, h, th->panel); gbox(x, y, w, h, th->pad);
    gfit(120, y + 8, w - 12, "MUSIC ROOM SETTINGS", th->text, 2);
    if (rsm.row >= n) rsm.row = (uint8_t)(n - 1);
    for (i = first; i < n && i < first + RS_VIS; i++) {
        int32_t ry = y + 25 + (i - first) * 17, sel = i == rsm.row, sc = 2, ix = i >= RS_V0 ? 12 : 0;   /* (a place's line set in) */
        const char *v = rs_val(i), *nm = rs_name(i);
        while (sc > 1 && gtextw(nm, sc) + (v ? gtextw(v, sc) : 60) + 18 + ix > w - 12) sc--;
        if (sel) { grect(x + 3, ry, w - 6, 16, th->bg); gbox(x + 3, ry, w - 6, 16, th->pad); }
        TCH_AT(x + 3, ry, w - 6, 16, TCH_LINE, TCHL(i, sel, ENC_SELECT, ENC_SELECT, BTN_PLAY, TCHL_BACK));
        gtext(x + 9 + ix, ry + (sc == 2 ? 4 : 6), nm, sel ? th->text : th->mute, sc);
        if (v) gtextr(x + w - 9, ry + (sc == 2 ? 4 : 6), v, sel ? th->pad : th->mute, sc);
        else rm_bar(x + w - 70, ry + 6, 60, rset.vol, 8, 0, sel ? th->pad : th->mute);
    }
    {   /* (more lines above or below: a small mark at the list's right end, pointing to them) */
        int32_t k, ax = x + w - 8;
        for (k = 0; k < 3; k++) {
            if (first > 0) ghl(ax - k, ax + k + 1, y + 22 + k, th->pad);
            if (first + RS_VIS < n) ghl(ax - (2 - k), ax + (2 - k) + 1, y + 25 + RS_VIS * 17 + k, th->pad);
        }
    }
    hh = gblock_h(w - 16, RS_HELP[imin(rsm.row, RS_V0)], 1);
    gblock(x + 8, y + h - 16 - hh, w - 16, RS_HELP[imin(rsm.row, RS_V0)], th->text, 1, 0);
    gfit(120, y + h - 11, w - 10, "ALGORITHM: LINE   PRESETS: SET   GLO: CLOSE", th->mute, 1);
    TCH_AT(x + 3, y + h - 14, w - 6, 12, TCH_BTN, BTN_GLO);
}

/* ---------------------------------------------------------------- the Hat (ac_rhat.h, below); playing together */
static void room_back(void);
#include "ac_roomnet.h"

/* ---------------------------------------------------------------- the room, Rock loose in it */
static void room_enter(void)
{
    if (!rm.on) room_unpack();
    rm_gain = 256; rm_own = 0;                   /* (heard from the tunnel or as MUSIC ROOM LIVE before: now as it is) */
    rm.focus = RI_WALK; rm.edit = 0; rm.menu = 0; rm.ptq8 = 0; rm.acc = 0;
    rh.x = Q8(RH_DOOR_X + 26); rh.y = Q8(RH_FLOOR) - rock_rad(0); rh.vx = Q8(60); rh.vy = 0; rh.th = 0; rh.g = 1; rh.camx = 0; rh.drag = 160;
    rh.ride = -1; rh.intro = 1; rh.zoom = 0; rh.leave = 0; rh.want = 0; rh.closing = 0; rh.inited = 1;
    mus_set(MUS_OFF, 0); sy_drone_want = 0; sy_rumble_want = 0; sy_music_want = 256;
    if (!tr_follow) tr_bpm_q8 = (uint32_t)rm.bpm << 8;
    take_bus(0);                                 /* (the player's song's echo and reverb off: the room's own) */
    room_echo_set();
    rq.on = 0; rq.held = 0; rsm.on = 0; rhat_close(); rhome.down = 0; rm.arm = 0; fw.on = 0;
#ifdef DINGHY_HOST
    if (!getenv("ROOMHAT")) room_seen |= RSEEN_HAT;   /* (tests: the Hat only comes by himself with ROOMHAT, as the lessons
                                                    played only with ROOMLESSON: the other room tests meet a room as before) */
#endif
    if (rset.silent) { int i; mx.all_stop = 1; for (i = 0; i < RI_N; i++) { ri[i].run = 0; RD[i]->play(0); } }   /* (COMING IN: STOPPED) */
    rn_enter();
#ifdef AC_TEST_MUTABLE
    rset.engine = 1; rset.mvoice = AC_TEST_MUTABLE > 1;   /* (tests: MUT=n, tests/run_arcave.sh: 1 AUTO, else CHOOSE with
                                                    every place on engine n - 1) */
    { int j_; for (j_ = 0; j_ < RI_N; j_++) rset.eng[j_] = (uint8_t)((AC_TEST_MUTABLE - 1) & 7); }
#endif
    room_engine_set();                           /* (the MUTABLE engine, if the room's SOUND ENGINE says so) */
    sfx(57, 0, 900, W_SINE, 2400, 60, 200); sfx(64, 120, 900, W_SINE, 2000, 60, 200); sfx(72, 260, 1400, W_SINE, 2000, 60, 220);
}
static int fw_st_of(int who) { int k; for (k = 0; k < 5; k++) if (RH_WHO[k] == who) return k; return 2; }
static void room_leave(void)                    /* (the MUTABLE engine's notes ring out; its memory stays taken until
                                                    POTION CHOIR asks for it back, pl_two) */
{
    ltc_off(); rsel_t = 0;
    rhat_close(); rm_keys_up(0); rm_let_keys(); rn_leave(); sy_eng = 0; sy_echo_len = SY_DLN; sy_echo_fb = 115; sy_x.fmode = 0; sy_x.gl = 0;
    sy_efx = EF_NONE; sy_efx_lvl = 8; sy_rv_fb = 214; sy_rv_hold = 4200;   /* (O28 stage 2: the water stays in the room) */
}
static void room_back(void) { rh.want = (uint8_t)(fw_st_of(rm.focus) + 1); rm.focus = RI_WALK; rm.edit = 0; rm.menu = 0; mx.menu = 0; rh.zoom = 260; rh.closing = 1; }   /* out of an instrument, to the room */
/* what stands in a place of the room was changed (the site's MACHINES page: ac_slots.h mb_cmd). The room as it is
   goes into the save under the names of what stood there, and comes out again for what stands there now */
static void room_rekit(void)
{
    if (!rm.on) { room_kit(); return; }
    rhat_close();
    if (!rn_guest()) room_pack();
    room_unpack(); room_echo_set();
    rh.zoom = 0; rh.closing = 0; rh.want = 0; rq.on = 0; rq.held = 0; rsm.on = 0;
}
/* teleported in (the settings, arcave.c): Rock still in the middle of the floor, not rolling in at the door; how much
   of him there is yet (256: all), and where he is on the screen */
static int32_t room_rock_a = 256;
static void room_tele_in(void) { rh.x = Q8(RH_DOOR_X + 96); rh.vx = 0; rh.intro = 0; rh.drag = 0; room_rock_a = 0; }
static void room_rock_xy(int32_t *x, int32_t *y) { *x = (rh.x >> 8) - (rh.camx >> 8); *y = rh.y >> 8; }
/* GLO held and a station's button (rq_tick): straight onto it, from anywhere in the room, Rock set down by it. No
   lesson on the way (it waits for the station's first ordinary opening); a friend's is watched (rn_jumped) */
static void room_set(int st)                    /* station st open at once, Rock by it (GLO, SELECT, HOME in ALL FOUR) */
{
    fw.on = 0;
    if (rm.edit && rm.focus < RI_N) ri[rm.focus].run = 1;
    rm.edit = 0; rm.menu = 0; mx.menu = 0; rhome.down = 0; rm_turned_t = 0; rm.note_t = 0;
    rh.zoom = 0; rh.closing = 0; rh.want = 0; rh.intro = 0; rh.ride = -1;
    rh.x = Q8(RH_ST[st - 1]); rh.y = Q8(RH_FLOOR) - rock_rad(0); rh.vx = 0; rh.vy = 0; rh.g = 1;
    rh.camx = iclamp(rh.x - Q8(120), 0, Q8(RH_W - 240));
    rm.focus = (uint8_t)RH_WHO[st - 1];
    rn_jumped(st);
}
static void ri_next(int d)                       /* SELECT on an instrument's screen: the next of the four round, d 1 or -1 (THE
                                                    POOL left out, and one a friend plays) */
{
    int st = fw_st_of(rm.focus), k;
    for (k = 0; k < 4; k++) {
        st = (st + 5 + d) % 5;
        if (RH_WHO[st] != RI_MIX && rn_free(st + 1)) break;
    }
    if (k == 4 || RH_WHO[st] == rm.focus) return;
    rm_keys_up(0);
    room_set(st + 1);
    if (!ui_quiet) snd_ui(64 + st * 3);
#ifdef DINGHY_HOST
    printf("%6u ms  SELECT: %s\n", fm1_ms, RD[rm.focus]->name);
#endif
}
static void room_jump(int st)
{
    rq.used = 2; fw.on = 0;
    if (rm.focus == RH_WHO[st - 1]) return;
    room_set(st);
    if (!ui_quiet) { sy_cls = MXC_UI; sfx(79, 0, 200, W_TRI, 2000, 4, 120); sy_cls = MXC_UI; sfx(84, 60, 300, W_TRI, 2000, 4, 160); }
#ifdef DINGHY_HOST
    printf("%6u ms  GLO + %s: station %d%s\n", fm1_ms, RH_BTN_NAME[st - 1], st, rn.vw ? ", watching" : "");
#endif
}
static void room_open(int st)                    /* a station opens (1..5): the picture goes in on it first */
{
    rh.want = (uint8_t)st; rh.zoom = 1; rh.closing = 0;
    rm.held_used = 1;                            /* (the button that opened it, still down: no tap of it in there) */
    if (!ui_quiet) { sy_cls = MXC_UI; sfx(72, 0, 200, W_TRI, 2000, 4, 120); sy_cls = MXC_UI; sfx(79, 70, 300, W_TRI, 2000, 4, 160); }
#ifdef DINGHY_HOST
    printf("%6u ms  station %d opens%s\n", fm1_ms, st, ui_quiet ? ", quietly" : "");
#endif
}
#ifdef AC_TEST_RVOICE
/* (tests/rvoice_test.sh, O28) every voice of the room's own instruments, one at a time: each (place, kind, velocity)
   through rm_voice as a hit of that instrument's, from 10 s (the room's welcome gone), RVT_MS apart, the room otherwise silent (stopped, no loop,
   no echo or reverb, the pool still); then a chime and a tile of the floor; then the held-oscillator cap (three oozes
   held at once) and the strings' share (four roots rung at once). Each line says what the synth was asked, as one
   number (host_sy_dig): a voice that did not change asks the same */
#define RVT_MS 2500u
static const struct { uint8_t inst, kind, vel; const char *name; } RVT[] = {
    {RI_ROOTS, SK_POD, 90, "ROOTS POD"}, {RI_ROOTS, SK_POD, 200, "ROOTS POD"}, {RI_ROOTS, SK_NUT, 90, "ROOTS NUT"}, {RI_ROOTS, SK_NUT, 200, "ROOTS NUT"},
    {RI_ROOTS, SK_BELL, 90, "ROOTS BELL"}, {RI_ROOTS, SK_BELL, 200, "ROOTS BELL"}, {RI_ROOTS, SK_GOURD, 90, "ROOTS GOURD"}, {RI_ROOTS, SK_GOURD, 200, "ROOTS GOURD"},
    {RI_ROOTS, SK_HUSK, 90, "ROOTS HUSK"}, {RI_ROOTS, SK_HUSK, 200, "ROOTS HUSK"},
    {RI_GEODE, SK_CLICK, 90, "GEODE BARE"}, {RI_GEODE, SK_CLICK, 200, "GEODE BARE"}, {RI_GEODE, SK_CRYSTAL, 90, "GEODE CRYSTAL"}, {RI_GEODE, SK_CRYSTAL, 200, "GEODE CRYSTAL"},
    {RI_GEODE, SK_GE_LAST, 90, "GEODE LAST"}, {RI_GEODE, SK_GE_LAST, 200, "GEODE LAST"},
    {RI_GEODE, SK_ACID, 90, "GEODE MUSHROOM"}, {RI_GEODE, SK_ACID, 200, "GEODE MUSHROOM"}, {RI_GEODE, SK_MOSS, 90, "GEODE MOSS"}, {RI_GEODE, SK_MOSS, 200, "GEODE MOSS"},
    {RI_GEODE, SK_OOZE, 90, "GEODE OOZE"}, {RI_GEODE, SK_OOZE, 200, "GEODE OOZE"}, {RI_GEODE, SK_CRACK, 90, "GEODE BREAK"}, {RI_GEODE, SK_CRACK, 200, "GEODE BREAK"},
    {RI_RACK, SK_ACID, 90, "RACK ROUND"}, {RI_RACK, SK_ACID, 200, "RACK ROUND"}, {RI_RACK, SK_RK_FLAT, 90, "RACK FLAT"}, {RI_RACK, SK_RK_FLAT, 200, "RACK FLAT"},
    {RI_RACK, SK_RK_SPRING, 90, "RACK SPRING"}, {RI_RACK, SK_RK_SPRING, 200, "RACK SPRING"}, {RI_RACK, SK_RK_TWIN, 90, "RACK TWIN"}, {RI_RACK, SK_RK_TWIN, 200, "RACK TWIN"},
    {RI_RACK, SK_SLIDE, 90, "RACK STICKY"}, {RI_RACK, SK_SLIDE, 200, "RACK STICKY"}, {RI_RACK, SK_CLICK, 90, "RACK GAP"}, {RI_RACK, SK_CLICK, 200, "RACK GAP"},
    {RI_SEAM, SK_CRYSTAL, 90, "SEAM QUARTZ"}, {RI_SEAM, SK_CRYSTAL, 200, "SEAM QUARTZ"}, {RI_SEAM, SK_BELL, 90, "SEAM AMETHYST"}, {RI_SEAM, SK_BELL, 200, "SEAM AMETHYST"},
    {RI_SEAM, SK_SALT, 90, "SEAM SALT"}, {RI_SEAM, SK_SALT, 200, "SEAM SALT"}, {RI_SEAM, SK_OPAL, 90, "SEAM OPAL"}, {RI_SEAM, SK_OPAL, 200, "SEAM OPAL"},
    {RI_SEAM, SK_NUT, 90, "SEAM STONE"}, {RI_SEAM, SK_NUT, 200, "SEAM STONE"}, {RI_SEAM, SK_CRACK, 90, "SEAM BREAK"}, {RI_SEAM, SK_CRACK, 200, "SEAM BREAK"},
    {RI_SEAM, SK_SEA_BRK, 90, "SEAM CRACKLE"}, {RI_SEAM, SK_SEA_BRK, 200, "SEAM CRACKLE"}, {RI_SEAM, SK_SHARD, 90, "SEAM SHARD"}, {RI_SEAM, SK_SHARD, 200, "SEAM SHARD"},
    {RI_N, 0, 0, "ROOM CHIME"}, {RI_N, 1, 0, "ROOM TILE"},
};
#define RVT_N ((int)(sizeof RVT / sizeof RVT[0]))
/* (O28 stage 3) the held sounds, after them: each held 1.2 s (ri_hold, ri_let), as the instrument holds it */
static const struct { uint8_t inst, kind, vel; const char *name; } RVH[] = {
    {RI_RACK, SK_SLIDE, 90, "RACK STICKY HELD"}, {RI_RACK, SK_SLIDE, 200, "RACK STICKY HELD"}, {RI_GEODE, SK_OOZE, 90, "GEODE OOZE HELD"}, {RI_GEODE, SK_OOZE, 200, "GEODE OOZE HELD"},
    {RI_SEAM, SK_SEA_SING, 90, "SEAM SING"}, {RI_SEAM, SK_SEA_SING, 200, "SEAM SING"}, {RI_ROOTS, SK_ROO_HUM, 90, "ROOTS HUM"}, {RI_ROOTS, SK_ROO_HUM, 200, "ROOTS HUM"},
    {RI_SEAM, SK_SEA_KIN, 90, "SEAM KIN"}, {RI_SEAM, SK_SEA_KIN, 200, "SEAM KIN"},   /* (a hit: the kin's string) */
};
#define RVA_N (RVT_N + (int)(sizeof RVH / sizeof RVH[0]))
static void rv_test(void)
{
    static int k = -1;
    static uint32_t t0, let_at;
    static int let_k;
    int i;
    if (let_at && fm1_ms >= let_at) { ri_let(RVH[let_k].inst, RVH[let_k].kind, 7); let_at = 0; }
    if (k < 0) {                                 /* the room silent: nothing runs, nothing loops, no echo, no reverb, the pool still */
        k = 0; t0 = fm1_ms;
        mx.all_stop = 1; mx.stir_on = 0; mx.dive_on = 0; rset.rock = 2;
        for (i = 0; i < RI_N; i++) { ri[i].run = 0; RD[i]->play(0); rmx[i].echo = 0; rmx[i].rev = 0; rmx[i].mute = 0; rmx[i].solo = 0; }
        printf("%6u ms  rvoice: the room silent, %d voices %u ms apart from 10 s\n", fm1_ms, RVA_N, RVT_MS);
    }
    if (k < RVT_N && fm1_ms >= t0 + 10000u + (uint32_t)k * RVT_MS) {
        host_sy_dig = 2166136261u;
        if (RVT[k].inst < RI_N) rm_voice(RVT[k].inst, RVT[k].kind, 7, RVT[k].vel, 3, 3, 0);
        else { rset.rock = 0; if (RVT[k].kind) rh_tile_snd(3); else rh_chime_snd(3); rset.rock = 2; }
        printf("%6u ms  rvoice %d: %s, vel %d: asked %08x\n", fm1_ms, k, RVT[k].name, RVT[k].vel, host_sy_dig);
        k++;
    } else if (k >= RVT_N && k < RVA_N && fm1_ms >= t0 + 10000u + (uint32_t)k * RVT_MS) {
        int h = k - RVT_N;
        host_sy_dig = 2166136261u; rroo_tone = 60; rsea_ms = 1200; rge_tone = 40;
        if (RVH[h].kind == SK_SEA_KIN && RVH[h].inst == RI_SEAM) rm_voice(RI_SEAM, SK_SEA_KIN, 7, RVH[h].vel, 3, 3, 0);
        else { ri_hold(RVH[h].inst, RVH[h].kind, 7, RVH[h].vel, 3, 3); let_at = fm1_ms + 1200u; let_k = h; }
        printf("%6u ms  rvoice %d: %s, vel %d: asked %08x\n", fm1_ms, k, RVH[h].name, RVH[h].vel, host_sy_dig);
        k++;
    } else if (k == RVA_N && fm1_ms >= t0 + 10000u + (uint32_t)k * RVT_MS) {
        for (i = 0; i < 3; i++) ri_hold(RI_GEODE, SK_OOZE, 2 * i, 160, 3, 3);
        printf("%6u ms  rvoice: three oozes held, %d oscillators held (the room's most: %d)\n", fm1_ms, rhold_osc(), RHO_OSC);
        for (i = 0; i < 3; i++) ri_let(RI_GEODE, SK_OOZE, 2 * i);
        printf("%6u ms  rvoice: let go, %d held\n", fm1_ms, rhold_osc());
        for (i = 0; i < 4; i++) rm_voice(RI_ROOTS, SK_POD, 2 * i, 200, 3, 3, 0);   /* four pods knocked hard at once: three roots ring */
        printf("%6u ms  rvoice: four pods knocked hard at once\n", fm1_ms);
        k++;
    }
}
#endif
#ifdef DINGHY_HOST
static void rm_load_test(void);                  /* (ac_adv.h, ROOMLOAD: the room's sound load under each water) */
#endif
/* returns -1 when Rock goes back out of the door */
/* ---------------------------------------------------------------- ALL FOUR: the four-way view (2026-11-30)
 * Ben: "a split screen view with screen divided into mini views each of one of the instruments and in the center is
 * the spinning dish. Their vividness and brightness is tied to how loud they are. A thin bar above each of the two top
 * boxes and a thin bar below each of the bottom two boxes represents their L and R panning." HOME once anywhere in the
 * room opens it; "the SELECT knob moves an indicator around to each box and which ever box or the dish is selected
 * then the knob 1-4 do what is normally done for that selected instrument or the dish."
 * The boxes: ROOTS top left, THE GEODE top right, MUSHROOM RACK bottom left, CRYSTAL SEAM bottom right (the room's
 * order); the dish is THE POOL seen from above (the room's middle), its stones where the mix puts them, its water
 * turning a turn a bar while the room plays. SELECT goes ROOTS, GEODE, POOL, RACK, SEAM, round again. HOME: the room,
 * Rock loose; HOME held: the room and the Hat (ac_rhat.h). Local only: nothing of it goes over the link.
 * 2026-12-08, Ben, of the view slowing the FM-1 down: "I was wondering if it would be visually easier and more
 * efficient if in four-way that each box had on their left or right perimeter edge an output volume bar." So: each
 * box keeps its own colours however loud it is, and a bar up its outer edge (left boxes the left, right boxes the
 * right) says how loud. Before, every pixel of a box changed whenever its loudness moved, and all of them went to the
 * screen again: about 33,000 pixels a picture, 24,000 with the bar; and the colouring was a third of the drawing. */
#define FW_TOP 5
#define FW_BH 112
#define FW_SX 2                                  /* a box shows the stage from (FW_SX, FW_SY), at half size: x 2..237, y -6..217 */
#define FW_SY -6
#define FW_VW 8                                  /* the loudness bar at a box's outer edge: this much of the box's width (the bar itself 4) */
#define FW_VH (FW_BH - 6)                        /* and this tall when as loud as it gets */
#define FW_GROUND 40                             /* a box's ground: this much of its colour (of 256) */
static const int16_t FW_BOX[5] = {0, 1, -1, 2, 3};   /* a station's box: 0 top left, 1 top right, 2 bottom left, 3 bottom right (-1: the dish) */
static void room_station(int st, int32_t x, int32_t fy);
#define FW_SLIDE_MS 170                          /* the box of knobs, in or out */
#define FW_BOXH (AC_H - RSTRIP_Y + 1)            /* its height, with the line over it */
static int fw_strip(void)                        /* is it wanted: a knob turns, something is held, a change is said */
{
    return rm_turned_t > 0 || rm.note_t > 0 || BHELD(BTN_LFO) || BHELD(BTN_ENV) || BHELD(BTN_FX) || BHELD(BTN_SEQ) || BHELD(BTN_ARP) || BHELD(BTN_SEL);
}
static void fw_box_xy(int b, int32_t *x, int32_t *y) { *x = (b & 1) ? 121 : 1; *y = (b & 2) ? FW_TOP + FW_BH + 6 : FW_TOP; }
/* where its volume is set, in rows up its loudness bar (0..FW_VH). 2026-12-08, Ben: "a small simple marker which shows
   on the sound meter of instrument what the maximum volume is set to. That way even if no sounds are playing I can see
   the volume the instruments have each been set to." The pool's level for it as it is now (so with the current on it
   drifts as its stone does, and dived under it is at the foot), 16 of 16 at the top; by the bar's own law, the square
   root, so the bar and the mark keep their proportion as the volume is turned */
static int32_t fw_mark(int who) { return (int32_t)isqrt((uint32_t)imin(rm_lvl_eff(who), 16) * (uint32_t)(FW_VH * FW_VH) >> 4); }
/* what each instrument sounds like now: the synth's voices that are its notes, their levels as heard, left and right */
static void fw_meter(int32_t dt)
{
    int32_t l[RI_N] = {0}, r[RI_N] = {0}, i;
    for (i = 0; i < SY_NV; i++) {
        const sy_voice_t *v = &sy_v[i];
        int w = v->who;
        if (!v->on || !w || w > RI_N) continue;
        l[w - 1] += (v->amp >> 8) * v->gl >> 8; r[w - 1] += (v->amp >> 8) * v->gr >> 8;
    }
    for (i = 0; i < RI_N; i++) {
        int32_t raw = l[i] + r[i], t = imin(256, (int32_t)isqrt((uint32_t)raw * 3u)), k = t > fw.lv[i] ? 50 : 450, pt;
        fw.raw[i] = raw;
        fw.lv[i] += (t - fw.lv[i]) * imin(dt, k) / k;   /* (up in about 50 ms, down in about half a second: no flicker) */
        pt = raw > 40 ? (r[i] - l[i]) * 256 / raw : (fw.lv[i] < 8 ? rm_pan_eff(i) * 256 / 80 * 3 / 4 : fw.pn[i]);   /* (silent: where it is set) */
        fw.pn[i] += (pt - fw.pn[i]) * imin(dt, 120) / 120;
    }
}
static void fw_open(int from)
{
    int k, best = 0;
    for (k = 1; k < 5; k++) if (iabs((rh.x >> 8) - RH_ST[k]) < iabs((rh.x >> 8) - RH_ST[best])) best = k;
    if (from < RI_N || from == RI_MIX) { if (rm.edit && from < RI_N) ri[from].run = 1; best = fw_st_of(from); }
    fw.on = 1; fw.sel = (uint8_t)best; fw.hint = 4000; fw.pd = 0; fw.sl = 0;
    rm.focus = RI_WALK; rm.edit = 0; rm.menu = 0; mx.menu = 0; mx.arr = 0; rhome.down = 0; rm_turned_t = 0; rm.note_t = 0;
    rh.zoom = 0; rh.closing = 0; rh.want = 0;
    snd_ui(79);
#ifdef DINGHY_HOST
    printf("%6u ms  ALL FOUR: open from %s, %s chosen\n", fm1_ms, from < RI_N ? RD[from]->name : from == RI_MIX ? "THE POOL" : "the room",
           RH_WHO[best] == RI_MIX ? "THE POOL" : RD[RH_WHO[best]]->name);
#endif
}
static void fw_tick(int32_t dt)
{
    int32_t kn[4], i, any = 0;
    uint32_t low = 0, top = 0;
    int st = fw.sel, who = RH_WHO[st];
    for (i = 0; i < 4; i++) { kn[i] = in.enc[ENC_KNOB1 + i]; if (kn[i]) { any = 1; rm_turned = (uint8_t)(1u << i); rm_turned_t = RM_TURNED_MS; } }
    for (i = 0; i < 16; i++) if (in.kdown >> R_LOW[i] & 1u) low |= 1u << i;
    for (i = 0; i < 11; i++) if (in.kdown >> R_TOP[i] & 1u) top |= 1u << i;
    if (rm_turned_t > 0) rm_turned_t -= dt;
    if (rm.note_t > 0) rm.note_t -= dt;
    if (fw.hint > 0) fw.hint -= dt;
    if (fw_strip() && (!fw.sl || fw.sw == fw.sel)) { fw.sw = fw.sel; fw.sl = imin(FW_SLIDE_MS, fw.sl + dt); }   /* (2026-12-15: the box of knobs
                                                    slides in; another chosen: the last one's out first) */
    else if (fw.sl > 0) fw.sl = imax(0, fw.sl - dt);
    fw_meter(dt);
    if (BDOWN(BTN_LFO) || BDOWN(BTN_ENV) || BDOWN(BTN_FX) || BDOWN(BTN_SEQ) || BDOWN(BTN_ARP) || BDOWN(BTN_SEL)) rm.held_used = 0;
    i = rm_home(dt);
    if (i == 2) { fw.on = 0; rhat_call(RH_FOUR); return; }   /* held: the room, the Hat with ALL FOUR AT ONCE chosen */
    if (lch_on()) {                                /* THE LAUNCHER test: the bottom row is the sixteen slots, REC keeps */
        uint32_t m = 0;
        int k, mine;
        if (BDOWN(BTN_EDIT) && !lch.kd && !lch.ed.on && !lch.keep) {   /* (2026-12-16, Ben: "Sometimes I want to play the instruments with
                                                    their keys from FOUR-WAY instead of having access to the LAUNCHER") EDIT alone: the
                                                    keys are the chosen one's, or the slots' again */
            fw.keys = !fw.keys; rm_say("THE KEYS:", fw.keys ? "PLAY THE CHOSEN ONE" : "THE SLOTS"); snd_ui(fw.keys ? 79 : 67); in.bdown &= ~(1u << BTN_EDIT);
#ifdef DINGHY_HOST
            printf("%6u ms  ALL FOUR: the keys are %s\n", fm1_ms, fw.keys ? "the chosen one's" : "the slots");
#endif
        }
        mine = fw.keys && !BHELD(BTN_REC) && !lch.keep && !lch.ed.on && !lch.kd && !lch.sd;   /* (REC held, keeping: the slots still) */
        if (lch_fw(mine ? 0 : low, mine ? 0 : top, i == 1, dt)) i = 0;
        if (!mine) {
            for (k = 0; k < 16; k++) m |= 1u << R_LOW[k];
            for (k = 0; k < 11; k++) m |= 1u << R_TOP[k];   /* (the top row: the scenes) */
            in.kdown &= ~m; low = 0; top = 0;
        }
        if (lch.ed.on) { led_breathe_want |= 1u << BTN_HOME; return; }   /* (a slab opened has every control) */
    }
    if (i == 1) {                                 /* a tap: THE POOL (2026-12-15, Ben), and from there the room; a friend on it: the room */
        fw.on = 0; snd_ui(67);
        if (rn_free(3)) room_set(3);
#ifdef DINGHY_HOST
        printf("%6u ms  ALL FOUR: closed, %s\n", fm1_ms, rm.focus == RI_MIX ? "THE POOL" : "the room");
#endif
        return;
    }
    if (BDOWN(BTN_SAVE)) { room_keep(); rm_say("SAVED", "THE WHOLE ROOM"); snd_chime(0); }
    if (who != RI_MIX && rn_free(st + 1)) {      /* (F1, Ben 2026-12-03) a box chosen: OCT and SEL as inside it */
        if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP)) {   /* its octave: the same limits, the same saved value */
            ri[who].oct = (int8_t)iclamp(ri[who].oct + (BDOWN(BTN_OCT_UP) ? 1 : -1), -2, 2); rm_say_n("OCTAVE", ri[who].oct); ri_strike(who, 0, 160);
#ifdef DINGHY_HOST
            printf("%6u ms  ALL FOUR: OCT, %s octave %d\n", fm1_ms, RD[who]->name, (int)ri[who].oct);
#endif
        }
    }
    rsel_tick(dt, kn);                           /* SEL held: the scales */
    if (in.enc[ENC_SELECT] && !(who != RI_MIX && rn_free(st + 1) && (BHELD(BTN_ARP) || BHELD(BTN_LFO)))) {   /* SELECT: the next place, round (with ARP
                                                    or LFO held on a box: as inside it, ri_playing) */
        fw.sel = (uint8_t)((fw.sel + 5 + (in.enc[ENC_SELECT] > 0 ? 1 : -1)) % 5); in.enc[ENC_SELECT] = 0; snd_ui(64 + fw.sel * 3);
        st = fw.sel; who = RH_WHO[st]; rm_turned_t = 0; rm.note_t = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  ALL FOUR: SELECT, %s\n", fm1_ms, who == RI_MIX ? "THE POOL" : RD[who]->name);
#endif
    }
    {   /* PLAY (Ben 2026-12-01): "long pressing play zooms into the full screen view of what ever instrument is selected"
           (THE POOL too); so a tap starts or stops the chosen one as PLAY is let go, never as it goes down, and a hold
           never also starts or stops it */
        int tap = 0;
        if (BDOWN(BTN_PLAY)) { fw.pd = 1; fw.pt = 0; }
        in.bdown &= ~(1u << BTN_PLAY);
        if (fw.pd) {
            if (!BHELD(BTN_PLAY)) { fw.pd = 0; tap = 1; }
            else if ((fw.pt += dt) >= RHOME_MS) {
                fw.pd = 0;
                if (!rn_free(st + 1)) { banner_show(rn_who(st + 1), "IS PLAYING IT", 0); snd_ui(55); }   /* (as in the room) */
                else {                            /* as its button from the room: Rock by it, the picture goes in on it */
                    fw.on = 0; rh.x = Q8(RH_ST[st]); rh.vx = 0; rh.camx = iclamp(rh.x - Q8(120), 0, Q8(RH_W - 240)); rh.near = (uint8_t)(st + 1);
#ifdef DINGHY_HOST
                    printf("%6u ms  ALL FOUR: PLAY held, %s full screen\n", fm1_ms, who == RI_MIX ? "THE POOL" : RD[who]->name);
#endif
                    room_open(st + 1);
                    return;
                }
            }
        }
        if (tap) in.bdown |= 1u << BTN_PLAY;
    }
#ifdef DINGHY_HOST
    {   /* (tests: each one's loudness, as the boxes show it, twice a second) */
        static int32_t lt;
        if ((lt += dt) >= 500) { lt = 0; printf("%6u ms  ALL FOUR: levels %d %d %d %d, raw %d %d %d %d, pans %d %d %d %d, marks %d %d %d %d\n", fm1_ms, (int)fw.lv[0], (int)fw.lv[1], (int)fw.lv[2], (int)fw.lv[3],
                                                (int)fw.raw[0], (int)fw.raw[1], (int)fw.raw[2], (int)fw.raw[3], (int)fw.pn[0], (int)fw.pn[1], (int)fw.pn[2], (int)fw.pn[3],
                                                (int)fw_mark(0), (int)fw_mark(1), (int)fw_mark(2), (int)fw_mark(3)); }
    }
#endif
    if (who == RI_MIX) { mix_tempo(); mix_playing(kn, any); mix_leds(); }   /* the dish: as at the pool */
    else if (rn_free(st + 1)) { ri_playing(who, kn, any, low, top); ri_leds(who); }   /* a box: as with it open */
    if (!fw.keys || BHELD(BTN_REC) || lch.keep) lch_leds(who);
    if (fw.keys && lch_on()) led_btn_want |= 1u << BTN_EDIT;
    /* (a friend plays it: as when watching, its knobs do nothing here) */
    led_breathe_want |= 1u << BTN_HOME;
}
/* a box's colours greyed and dimmed (never black): lv 0 all the way, 256 not at all. Until 2026-12-08 every box went
   by its loudness; now only a box a slab plays is stone (lv 0), and the bar at its edge says how loud it is */
static void fw_tone(int32_t x0, int32_t y0, int32_t w, int32_t h, int32_t lv)
{
    int32_t x, y, sat = lv, br = 130 + lv * 126 / 256;
    uint32_t was = 0x10000u;                     /* (2026-12-08, the picture's cost: a run of one colour is worked out once; no colour yet) */
    col_t made = 0;
    if (lv >= 256) return;                       /* (as loud as it gets: its own colours, nothing to do) */
    for (y = y0; y < y0 + h; y++) {
        col_t *p = FBP(x0, y);
        for (x = 0; x < w; x++) {
            uint32_t c = p[x], r, g, b, l;
            if (c == was) { p[x] = made; continue; }
            r = c >> 11 & 31u; g = c >> 5 & 63u; b = c & 31u; l = (r * 2u + g + b * 2u) / 3u;   /* (l: as 6 bits) */
            r = ((uint32_t)((int32_t)(l >> 1) * (256 - sat) + (int32_t)r * sat) >> 8) * (uint32_t)br >> 8;
            g = ((uint32_t)((int32_t)l * (256 - sat) + (int32_t)g * sat) >> 8) * (uint32_t)br >> 8;
            b = ((uint32_t)((int32_t)(l >> 1) * (256 - sat) + (int32_t)b * sat) >> 8) * (uint32_t)br >> 8;
            was = c; made = (col_t)(imin((int32_t)r, 31) << 11 | imin((int32_t)g, 63) << 5 | imin((int32_t)b, 31));
            p[x] = made;
        }
    }
}
static void fw_draw(void)
{
    int32_t b, i, k, solo = 0;
    uint32_t tm = rm.t;
    gclear(th->bg);
    for (i = 0; i < RI_N; i++) solo |= rmx[i].solo;
    for (b = 0; b < 5; b++) {
        look_t bw;
        int bx = FW_BOX[b], who = RH_WHO[b], sel = fw.sel == b;
        int32_t x, y, lv, cx, bar, mk;
        col_t c;
        if (bx < 0) continue;
        fw_box_xy(bx, &x, &y);
        if (rm_silent(who)) bw_on(&bw);           /* (not heard: black and white) */
        lv = fw.lv[who]; c = ri_col(who); cx = x + 59;
        galpha(FW_GROUND); { col_t gc = mix565(th->bg, c, ga); galpha(256); grect(x, y, 118, FW_BH, gc); }   /* (its ground: steady) */
        gh_on = 1; gh_x0 = x; gh_y0 = y; gh_x1 = x + 118; gh_y1 = y + FW_BH; gh_sx = FW_SX; gh_sy = FW_SY;
        RD[who]->draw(0);                         /* (more detailed, Ben 2026-11-30: its own picture as with it open, at half size) */
        gh_on = 0; galpha(256); gclip_y0 = 0; gclip_y1 = AC_H; gclip_xall();
        if (lch_stone(who)) {                      /* (THE LAUNCHER: playing a slab, it is stone: grey and dim) */
#ifdef DINGHY_HOST
            uint64_t t0 = room_cost_ns(); fw_tone(x, y, 118, FW_BH, 0); room_cost_tone += room_cost_ns() - t0;
#else
            fw_tone(x, y, 118, FW_BH, 0);
#endif
        }
        lch_box_stone(who, x, y, FW_BH);
        gbox(x, y, 118, FW_BH, sel ? th->text : c);
        if (sel) { gbox(x + 1, y + 1, 116, FW_BH - 2, th->text); gbox(x - 1 + (x == 1), y - 1, 120 - (x == 1), FW_BH + 2, c); }
        {   /* how loud it is: a bar up its outer edge, in its colour (grey with a slab playing it) */
            int32_t vx = (bx & 1) ? x + 118 - FW_VW + 2 : x + 2, vh = lv * FW_VH / 256;
            grect(vx, y + 2, FW_VW - 2, FW_BH - 4, th->bg);
            grect(vx + 1, y + 3, FW_VW - 4, FW_VH, th->panel);
            grect(vx + 1, y + 3 + FW_VH - vh, FW_VW - 4, vh, lch_stone(who) ? th->mute : c);
            grect(vx, y + 2 + FW_VH - fw_mark(who), FW_VW - 2, 2, rmx[who].mute || (solo && !rmx[who].solo) ? th->mute : th->text);   /* (and where its volume is set: a mark across it, grey while it is not heard) */
        }
        {   /* its name in its outer corner (the one chosen: lit; a friend's: whose), stopped: a small square beside it */
            const char *nm = rn_free(b + 1) ? RD[who]->name : rn_who(b + 1);
            int32_t w = imin(gtextw(nm, 1) + 8, 100), lx = (bx & 1) ? x + 115 - FW_VW - w : x + 3 + FW_VW, ly = (bx & 2) ? y + FW_BH - 14 : y + 3;
            grect(lx, ly, w, 11, th->panel); gbox(lx, ly, w, 11, sel ? th->text : c);
            gfit(lx + w / 2, ly + 2, w - 4, nm, sel ? th->text : th->mute, 1);
            if (sel && fw.keys && lch_on()) gtext((bx & 1) ? lx - 20 : lx + w + 13, ly + 2, "\xE2\x99\xAA", th->text, 1);   /* (the keys play it) */
            if (!ri[who].run) { galpha(160); grect((bx & 1) ? lx - 10 : lx + w + 3, ly + 2, 7, 7, th->text); galpha(256); }   /* (as the pool shows) */
        }
        /* its pan: a thin bar over a top box, under a bottom one; the mark where it is heard */
        bar = (bx & 2) ? y + FW_BH + 1 : y - 4;
        galpha(110); ghl(x + 4, x + 114, bar + 1, th->mute); grect(cx, bar, 1, 3, th->mute); galpha(256);
        mk = cx + fw.pn[who] * 50 / 256;
        galpha(90 + lv * 166 / 256); grect(mk - 5, bar, 11, 3, lv > 24 ? c : th->mute); galpha(256);
        lch_box_slots(who, (bx & 1) ? x - FW_VW : x + FW_VW, y, FW_BH, bx & 1, bx & 2, RH_WHO[fw.sel]);   /* (THE LAUNCHER: its four slots, clear of the bar) */
        bw_off();
        TCH_AT(x, y, 118, FW_BH, TCH_LINE, TCHL(b, sel, ENC_SELECT, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: a box chosen) */
    }
    {   /* the dish: THE POOL from above, in the middle over the four corners */
        int32_t dx = 120, dy = FW_TOP + FW_BH + 3, r = 27, a0 = mx.all_stop ? 0 : (int32_t)(((rm.tq8 >> 8) % TICKS_BAR) * 65536u / TICKS_BAR);
        int sel = fw.sel == 2;
        gdisc(dx, dy, r + 3, th->bg);
#if AC_WINTER
        galpha(60); gdisc(dx, dy, r, WN_WATER(th->caps[4])); galpha(256);
#else
        galpha(60); gdisc(dx, dy, r, th->caps[4]); galpha(256);
#endif
        gcirc(dx, dy, r, sel ? th->text : th->rim); gcirc(dx, dy, r + 2, sel ? th->text : th->bg);
#if AC_WINTER
        if (WN && !sel) wn_wreath(dx, dy, r + 1, tm);
        if (WN) { galpha(110); wn_flake(dx, dy, 12, WNC_ICE); galpha(256); }
#endif
        if (sel) gcirc(dx, dy, r + 3, th->pad);
        for (k = 0; k < 3; k++) {                 /* its water turning, a turn a bar while the room plays */
            int32_t a = a0 + k * 21845, rr = r - 5;
            galpha(140); garc(dx, dy, rr - k * 6, rr - k * 6, a, a + 12000, th->pad, 0); galpha(256);
        }
        if (mx.stir_on && mx.stir) for (k = 0; k < 4; k++) {   /* the current's marks */
            static const uint16_t PER[4] = {384, 768, 1536, 3072};
            uint32_t per = PER[mx.stir_rate & 3u];
            int32_t a = (int32_t)(((rm.tq8 >> 4) % (per * 16u)) * 4096u / per) + k * 16384;
            galpha(150); gline(dx + ((18 * icos(a)) >> 14), dy + ((18 * isin(a)) >> 14), dx + ((18 * icos(a + 2500)) >> 14), dy + ((18 * isin(a + 2500)) >> 14), th->text); galpha(256);
        }
        for (i = 0; i < RI_N; i++) {              /* the stones: left and right as set, near (down) as loud */
            int32_t sx = dx + rm_pan_eff(i) * 18 / 80, sy = dy - 14 + rm_lvl_eff(i) * 26 / 18, under = (mx.dive_on && (mx.dive_mask >> i & 1u)) || rmx[i].mute;
            galpha(under ? 90 : 120 + fw.lv[i] * 136 / 256); gdisc(sx, sy, 3 + fw.lv[i] / 110, under ? th->mute : ri_col(i)); galpha(256);
        }
        if (sel) {
            int32_t w = gtextw("THE POOL", 1) + 8;
            grect(dx - w / 2, dy + r + 5, w, 11, th->panel); gbox(dx - w / 2, dy + r + 5, w, 11, th->pad);
            gtextc(dx, dy + r + 7, "THE POOL", th->text, 1);
        }
        TCH_AT(dx - r, dy - r, 2 * r, 2 * r, TCH_LINE, TCHL(2, sel, ENC_SELECT, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: the dish chosen; on top of the boxes) */
    }
    /* the knobs' strip, as with the chosen one open, while a knob turns, something is held or a change is said */
    if (fw.sl > 0) {                              /* (2026-12-15, Ben: it slides in and out; 2026-12-16: for one of the bottom two from the
                                                    top of the screen, so it never covers the instrument it is about) */
        int who = RH_WHO[fw.sw];
        int32_t up = ease8(fw.sl * 256 / FW_SLIDE_MS) * FW_BOXH / 256, roof = who == RI_RACK || who == RI_SEAM;
        look_t bw;
        if (roof || up < FW_BOXH) { gh_on = 2; gh_sy = roof ? up - 1 - AC_H : FW_BOXH - up; }   /* (the last row, then the line) */
        if (rm_silent(who)) bw_on(&bw);
        if (who == RI_MIX) {
            const char *hint = mix_knobs_draw();
            grect(0, RSTRIP_Y, AC_W, 10, th->bg);
            if (rm.note_t > 0) { int32_t x = gtext(4, RSTRIP_Y + 2, rm.note_a, th->mute, 1); gtext(x + 5, RSTRIP_Y + 2, rm.note_b, th->text, 1); }
            else gtext(4, RSTRIP_Y + 2, hint ? hint : TR(T_FW_POOL), th->mute, 1);
        } else if (rn_free(fw.sw + 1)) { rm_in_fw = 1; ri_strip(who); rm_in_fw = 0; }
        if (roof) { gh_on = 0; if (up) ghl(0, AC_W, up - 1, th->mute); } else ghl(0, AC_W, RSTRIP_Y - 1, th->mute);
        bw_off(); gh_on = 0;
    } else if (fw.hint > 0 && !lch.keep) {                   /* opened: what SELECT, PLAY held and HOME do, for a few seconds */
        int32_t w = imax(gtextw(TR(T_FW_FOOT), 1), gtextw(TR(T_FW_PLAY), 1)) + 12;
        galpha(imin(256, fw.hint / 2)); grect(120 - w / 2, 205, w, 23, th->panel); gbox(120 - w / 2, 205, w, 23, th->pad);
        gtextc(120, 208, TR(T_FW_PLAY), th->text, 1); gtextc(120, 217, TR(T_FW_FOOT), th->text, 1); galpha(256);
    }
    if (fw.pd && fw.pt > 150) {                   /* PLAY held: how long still, and what for (as HOME held shows it) */
        int32_t w = gtextw(TR(T_FW_PLAY), 1) + 12, x = 120 - w / 2;
        grect(x, 14, w, 16, th->panel); gbox(x, 14, w, 16, th->pad);
        gtextc(120, 17, TR(T_FW_PLAY), th->text, 1);
        grect(x + 3, 25, (w - 6) * imin(fw.pt, RHOME_MS) / RHOME_MS, 2, th->pad);
    }
    lch_keep_draw();                               /* (THE LAUNCHER: keeping) */
    lch_ed_draw();                                 /* (THE LAUNCHER: a slab opened, over it all) */
    (void)tm;
}
/* under the settings (GLO), the profile or a sheet the room is not ticked (arcave.c), but it plays on (Ben 2026-12-01:
   "Hitting GLO to go to setting while in the music room shouldn't stop the music from playing"): its clock and its hits,
   the loop, the pool, and the link to friends, as in room_tick, without the keys and the knobs (they are the menu's) */
static void room_under(int32_t dt)
{
    if (!tr_follow) tr_bpm_q8 = (uint32_t)rm.bpm << 8;
    rn_frame(dt);
    rm_keys_up(0);                               /* (a key held into the menu: let go, as the instrument hears it) */
    rm_frame(dt);
}
#include "ac_rhat.h"                             /* the Hat in the room */
static int room_tick(int32_t dt)
{
    int32_t i, knob, hx, seltap;
    if (!tr_follow) tr_bpm_q8 = (uint32_t)rm.bpm << 8;
    rn_frame(dt);
    rm_keys_up(rm_keys_held());                  /* (MI_API 3: keys let go, told to the instrument that had them) */
    if (rhat.on) { ltc_off(); rsel_t = 0; rhat_tick(dt); rm_frame(dt); return 0; }
    rm_frame(dt);
#ifdef AC_TEST_RVOICE
    rv_test();
#endif
#ifdef DINGHY_HOST
    { static uint8_t lt; if (!lt && rm.t > 3000u && getenv("ROOMLOAD")) { lt = 1; rm_load_test(); } }
    if (getenv("LCHWHEN")) rset.when = (uint8_t)(atoi(getenv("LCHWHEN")) % 3);   /* (tests/launcher3: WHEN TO SWITCH) */
    if (getenv("ROOMR4")) {                      /* (tests/views15_test.sh: a room of 2026-12-14, its ROOTS blowing left at 5 and an amber of
                                                    them at 7, loaded; then saved and loaded again: turned once, not twice) */
        static uint8_t ot;
        if (!ot && rm.t > 500u) {
            int n;
            ot = 1;
            ri[RI_ROOTS].k[0] = 7; ri[RI_ROOTS].lfo[0] = 6; lch_keep_amber(RI_ROOTS, 2);
            ri[RI_ROOTS].k[0] = 5; ri[RI_ROOTS].lfo[0] = 3; ri[RI_ROOTS].sel = 1; rset.engine = 0;
            room_pack(); room_sv->scale &= 0x7Fu;
            for (n = 0; n < 3; n++) {
                const uint8_t *a = &lch_px[lx_at(RI_ROOTS * 4 + 2)];
                if (n == 2) room_pack();
                room_unpack(); room_echo_set();
                a = &lch_px[lx_at(RI_ROOTS * 4 + 2)];
                printf("%6u ms  R4 room %d: WIND %d swing %d HEIGHTS %d, the amber %d swing %d, %s\n", fm1_ms, n, ri[RI_ROOTS].k[0], ri[RI_ROOTS].lfo[0], ri[RI_ROOTS].sel, a[0], a[4], rset.engine ? "MUTABLE" : "ARCAVE");
            }
        }
    }
    if (getenv("LCHOLD")) {                      /* (tests/launcher3: a room saved before THE LAUNCHER, ver 3 with a loop, loaded; then
                                                    saved and loaded again as ver 4) */
        static uint8_t ot;
        if (!ot && rm.t > 2000u) {
            int k, n = 0;
            ot = 1; room_pack();
            room_sv->ver = 3; room_sv->bars = 2;
            for (k = 0; k < 48; k++) {            /* twelve hits an instrument in its two bars, and one past them (bar 3: left out) */
                rev_t *e = &room_sv->loop[n++];
                int in = k % RI_N, j = k / RI_N;
                e->t = (uint16_t)(j == 11 ? 2u * TICKS_BAR + 48u : (uint32_t)j * 64u + (uint32_t)in * 5u); e->ik = (uint8_t)(in << 4 | (j % 3));
                e->deg = (uint8_t)((j * 3 + in) % 14 | (j == 4 ? 4u << 4 : 0u)); e->vel = (uint8_t)(100 + j * 9); e->sq = (uint8_t)(3u << 4 | 2u | (j == 4 ? 1u << 3 : 0u));
            }
            room_sv->loop_n = (uint16_t)n;
            printf("%6u ms  LP old room: ver 3, %d hits on its 2-bar loop\n", fm1_ms, n);
            room_unpack(); room_echo_set(); lch_log_slots("loaded");
            room_pack(); printf("%6u ms  LP old room: saved again as ver %u\n", fm1_ms, (unsigned)room_sv->ver);
            room_unpack(); room_echo_set(); lch_log_slots("loaded again");
        }
    }
    if (getenv("WATERSAVE")) {                   /* (tests: watersave.txt) the room into the save and out again; then as it is */
        static uint8_t ws;
        if (ws < 2 && fm1_ms > (ws ? 11000u : 5000u)) {   /* (11 s: ROOM AS NEW is PLAY held 3 s since F1) */   /* (fm1_ms: room_unpack starts rm.t again) */
            if (!ws) { room_pack(); room_unpack(); room_echo_set(); }
            printf("%6u ms  water save: %s: %s, wet %u, the synth's EFFECT %u\n", fm1_ms, ws ? "now" : "out of the save again", WATER_NAME[rm.water], (unsigned)rm.wet, (unsigned)sy_efx);
            printf("%6u ms  water sends: %d %d %d %d (last %d %d %d %d)\n", fm1_ms, rm.wl[0], rm.wl[1], rm.wl[2], rm.wl[3], rm.wlast[0], rm.wlast[1], rm.wlast[2], rm.wlast[3]);   /* (F1) */
            ws++;
        }
    }
    if (getenv("HOLDTEST")) {                    /* (tests/holdtest.sh, O28 stage 3) the room still; from 4 s one instrument set up to hold,
                                                    running, REC on; at 12 s REC off; at 16 s it stops and the loop plays on */
        static int hs;
        const char *w = getenv("HOLDTEST");
        int in = w[0] == 'r' && w[1] == 'a' ? RI_RACK : w[0] == 'g' ? RI_GEODE : w[0] == 's' ? RI_SEAM : RI_ROOTS, kin = w[0] == 's' && w[4] == 'k';
        if (!hs) {
            hs = 1; mx.all_stop = 1; mx.stir_on = 0; mx.dive_on = 0; rset.rock = 2;
            for (i = 0; i < RI_N; i++) { ri[i].run = 0; RD[i]->play(0); }
        } else if (hs == 1 && rm.t > 4000u) {
            hs = 2; mx.all_stop = 0;
            if (in == RI_RACK) for (i = 0; i < RP_N; i++) if (ri[in].p[i].what) { ri[in].p[i].what = RAK_STICKY; ri[in].p[i].size = 2; }
            if (in == RI_GEODE) RD[in]->layout(5);   /* (four oozes, moss beside them) */
            if (in == RI_ROOTS) { ri[in].k[0] = RD[in]->kmax[0]; ri[in].k[1] = 0; ri[in].k[0] = 0; ri[in].k[2] = RD[in]->kmax[2]; ri[in].preset = 0; for (i = 0; i < RP_N; i++) ri[in].p[i].what = 0; }   /* (a strong
                                                    steady wind, hard left, long roots; at 10 s a gust every bar) */
            if (in == RI_SEAM) { RD[in]->layout(2); ri[in].k[1] = 1; ri[in].k[3] = RD[in]->kmax[3]; for (i = 0; i < RP_N; i++) ri[in].p[i].note = (uint8_t)(i % 4 * 2); if (kin) ri[in].k[1] = 0; }   /* (four notes: kin all along it;
                                                    seamkin: no stress, its keys strike it) */   /* (quartz, some stress, rings far) */
            RD[in]->init(); ri[in].run = 1; RD[in]->play(1);
            printf("%6u ms  hold test: %s running, REC on\n", fm1_ms, RD[in]->name);
        } else if (hs == 2 && kin && rm.t % 400u < (uint32_t)dt && rm.t > 5000u && rm.t < 12000u) {
            RD[in]->key((int)(rm.t / 400u) % 8, 110);
        } else if (hs == 2 && in == RI_ROOTS && rm.t > 10000u && !ri[in].k[1]) {
            ri[in].k[1] = 3; printf("%6u ms  hold test: GUST every bar\n", fm1_ms);
        } else if (hs == 2 && rm.t > 12000u) {
            hs = 3; printf("%6u ms  hold test: REC off\n", fm1_ms);
        } else if (hs == 3 && rm.t > 16000u && (rhold_mine(in) || rm.t > 19000u)) {   /* (stopped while it holds) */
            hs = 4; printf("%6u ms  hold test: %s stopped with %d held, the loop plays on\n", fm1_ms, RD[in]->name, rhold_mine(in)); ri[in].run = 0; RD[in]->play(0);
        } else if (hs == 4 && rm.t > 20000u) {
            hs = 5; printf("%6u ms  hold test: %d of the instrument's own still held\n", fm1_ms, rhold_mine(in));
        }
    }
    if (getenv("SEAMRUN")) {                     /* (docs/seam-softer/make.sh) CRYSTAL SEAM alone: the room still; from 4 s the seam's FIRST
                                                    (every kind) at its default knobs but STRESS = SEAMRUN, running; a shake of the rock
                                                    every 10 s from 9 s, along it; SEAMMUTE=noise|tone silences those waves */
        static int ss;
        if (!ss) {
            const char *m = getenv("SEAMMUTE");
            ss = 1; mx.all_stop = 1; mx.stir_on = 0; mx.dive_on = 0; rset.rock = 2;
            for (i = 0; i < RI_N; i++) { ri[i].run = 0; RD[i]->play(0); }
            if (m && m[0] >= '0' && m[0] <= '9') host_sy_mute = (uint32_t)strtoul(m, 0, 0);   /* (or a mask of waves to silence) */
            else if (m) host_sy_mute = m[0] == 'n' ? 1u << W_NOISE | 1u << W_HAT | 1u << W_NES | 1u << W_CRACK : ~(1u << W_NOISE | 1u << W_HAT | 1u << W_NES | 1u << W_CRACK);
        } else if (ss == 1 && rm.t > 4000u) {
            ss = 2; mx.all_stop = 0;
            RD[RI_SEAM]->layout(1); for (i = 0; i < 4; i++) ri[RI_SEAM].k[i] = RD[RI_SEAM]->kdef[i];
            ri[RI_SEAM].k[1] = (uint8_t)iclamp(atoi(getenv("SEAMRUN")), 0, RD[RI_SEAM]->kmax[1]); ri[RI_SEAM].sel = 9; ri[RI_SEAM].preset = 0;
            RD[RI_SEAM]->init(); ri[RI_SEAM].run = 1; RD[RI_SEAM]->play(1);
            printf("%6u ms  seam run: STRESS %d, running\n", fm1_ms, ri[RI_SEAM].k[1]);
        } else if (ss == 2 && rm.t > 9000u && (rm.t - 9000u) % 10000u < (uint32_t)dt) {
            printf("%6u ms  seam run: a shake at %d\n", fm1_ms, (int)((rm.t - 9000u) / 10000u * 2u % 11u));
            RD[RI_SEAM]->top((int)((rm.t - 9000u) / 10000u * 2u % 11u));
        }
    }
    if (getenv("WATER")) {                       /* (tests/water_test.sh, O28 stage 2) the room still, and from 8 s MUSHROOM RACK's stone under
                                                    THE WATER (WATER=n), THE GEODE's dry; WATERPASS=wet: only the rack plays, a
                                                    note every 250 ms for 6 s; =dry: only the geode */
        static int32_t wt = -1;
        int wetp = getenv("WATERPASS") && getenv("WATERPASS")[0] == 'w';
        if (wt == -1) {                          /* (at once: the room still, so its echo and reverb are empty by 8 s) */
            wt = -2; mx.all_stop = 1; mx.stir_on = 0; mx.dive_on = 0; rset.rock = 2;
            for (i = 0; i < RI_N; i++) { ri[i].run = 0; RD[i]->play(0); }
        }
        if (wt == -2 && rm.t > 8000u) {
            wt = 0;
            if (getenv("WATERPASS")[0] == '0') { rmx[RI_GEODE].echo = 0; rmx[RI_GEODE].rev = 0; }   /* (=0: the dry one without echo or reverb) */
            rm.water = (uint8_t)(atoi(getenv("WATER")) % EF_N); rm.wet = 0; for (i = 0; i < RI_N; i++) rm.wl[i] = 0; rm_wl_set(RI_RACK, getenv("WATERSEND") ? atoi(getenv("WATERSEND")) : 8); room_echo_set();   /* (all of it, as before F1; WATERSEND=n: n eighths) */
            printf("%6u ms  water test: %s, the rack wet, the geode dry; playing: the %s one\n", fm1_ms, WATER_NAME[rm.water], wetp ? "wet" : "dry");
        } else if (wt >= 0 && wt < 6000) {
            if (wt % 250 == 0) {
                if (wetp) rm_voice(RI_RACK, SK_ACID, (wt / 250) % 7, 180, 3, 3, 0); else rm_voice(RI_GEODE, SK_CRYSTAL, (wt / 250) % 7, 180, 3, 3, 0);
            }
            wt += dt;
        }
    }
#endif
#ifdef DINGHY_HOST
    if (getenv("FWSTATE")) {                     /* (tests/fourway_test.sh) what KNOB 1-4 can change, a line whenever it changes */
        static char last[400];
        char b[400]; int n = 0, k;
        for (k = 0; k < RI_N; k++) {
            const rinst_t *r = &ri[k];
            n += snprintf(b + n, sizeof b - (size_t)n, "%s k%d,%d,%d,%d l%d,%d,%d,%d e%d,%d,%d,%d s%d,%d,%d,%d a%d,%d,%d,%d m%d,%d,%d,%d,%d run%d | ", RD[k]->name,
                          r->k[0], r->k[1], r->k[2], r->k[3], r->lfo[0], r->lfo[1], r->lfo[2], r->lfo[3], r->env[0], r->env[1], r->env[2], r->env[3],
                          r->sq[0], r->sq[1], r->sq[2], r->sq[3], r->ar[0], r->ar[1], r->ar[2], r->ar[3], rmx[k].lvl, rmx[k].pan, rmx[k].echo, rmx[k].rev, rmx[k].tone, r->run);
        }
        snprintf(b + n, sizeof b - (size_t)n, "POOL stir%d,%d dive%d,%d bars%d sieve%d etime%d efb%d water%d", mx.stir, mx.stir_rate, mx.dive_every, mx.dive_max, rm.bars, rm.quant, rm.etime, rm.efb, rm.water);
        if (strcmp(b, last)) { strcpy(last, b); printf("%6u ms  room state: %s\n", fm1_ms, b); }
    }
#endif
    if (rsm.on || rq.on) ltc_off();
    if (rsel_t && !BHELD(BTN_SEL) && !(ltc.on && ltc.b == BTN_SEL + 1)) {
#ifdef DINGHY_HOST
        printf("%6u ms  SEL let go, the scales gone (%s %s)\n", fm1_ms, NOTE_NAME[rm.root], RSC_NAME[rm.scale]);
#endif
        rsel_t = 0;
    }
    if (rsm.on) { rsm_tick(); return 0; }        /* its settings: the room plays on under them */
    if (rq.on) return 0;                         /* the quick mix has the keys and the knobs (rq_tick) */
    if (rn_tuning()) return 0;                   /* (a friend's room is on its way here) */
    ltc_tick(dt, fw.on ? !lch.ed.on && !lch.keep : rm.focus == RI_MIX ? !mx.menu && !mx.arr : rm.focus < RI_N ? !rm.edit && !rm.menu && !rn.vw : 1,
            fw.on ? 16 + fw.sel : rm.focus);     /* (FX, SEL, ENV, LFO, ARP, SEQ held a second: they latch) */
    if (fw.on) { fw_tick(dt); return 0; }        /* ALL FOUR, the four-way view */
    if (rm.focus != RI_WALK) {
        int back;
        rn_chord();                              /* (OCT- and OCT+ together: a swap with whoever watches, or plays) */
        if (rn.vw) { back = rm_home(dt) ? (rm.focus == RI_MIX ? 1 : 2) : 0; led_breathe_want |= 1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP; }   /* watching: only HOME */
        else {
            back = rm.focus == RI_MIX ? mix_tick(dt) : ri_tick(rm.focus, dt);
            if (!rhat.on) { if (rm.focus == RI_MIX) mix_leds(); else if (rm.focus < RI_N) ri_leds(rm.focus); }
        }
        if (back == 2) fw_open(rm.focus);        /* HOME: ALL FOUR */
        else if (back) room_back();
        return 0;
    }
    if (rh.intro) { rh.intro += dt; if (rh.intro > 1100) rh.intro = 0; }
    else if (!(room_seen & RSEEN_HAT) && !rh.zoom && !rh.leave) { rhat_ask(); return 0; }   /* the first time in the room: the Hat drifts in and asks */
    if (rh.closing) { rh.zoom -= dt; if (rh.zoom <= 0) { rh.zoom = 0; rh.closing = 0; rh.want = 0; } }
    else if (rh.zoom) {
        rh.zoom += dt;
        if (rh.zoom >= 260) {
            int who = RH_WHO[rh.want - 1];
            if (!rn_sit(rh.want)) { rh.closing = 1; rh.zoom = 259; return 0; }   /* (a friend got there first) */
            rm.focus = (uint8_t)who; rm_turned_t = 0; rm.note_t = 0; rhome.down = 0;
        }
        return 0;
    }
    {                                            /* SEL here: a tap, THE GEODE's button; held, the scales, and the knobs theirs */
        seltap = (in.bup >> BTN_SEL & 1u) && !rm.held_used;
        if (BDOWN(BTN_SEL)) { rm.held_used = 0; if (!BHELD(BTN_SEL)) seltap = 1; }
        rsel_tick(dt, 0);
        if (rsel_t) { in.any_knob = 0; for (i = 0; i < 7; i++) in.enc[i] = 0; }
    }
    if (rh.leave) { rh.leave += dt; rh.x -= Q8(1) * dt / 12; rh.th -= dt * 60; if (rh.leave > 700) { rh.leave = 0; return -1; } return 0; }
    /* rolling and hopping, as in the cave */
    i = in.any_knob;
    if (i) rh.drag = iclamp(rh.drag + i * 115, -384, 384);
    knob = iclamp(rh.drag, -256, 256);
    rh.drag -= rh.drag * imin(dt, 100) / 250;
    if (in.kdown && rset.rock < 2) snd_keys(in.kdown, 0);
    if (in.hikey >= 0) deco_key_fx(KEY_ZONE[in.hikey], rh.x, rh.y);
    pfx_tick(dt); deco_jump_tick(dt, rh.g, rh.x, rh.y); dj_tick(dt, rh.g, rh.x, rh.y);
    if (rh.g) deco_trail(rh.x, rh.y + rock_rad(rh.th), rh.vx, dt);
    for (i = 0; i < 2; i++) if (rh.sq[i] > 0) rh.sq[i] = imax(0, rh.sq[i] - dt);
    for (i = 0; i < 7; i++) if (rh.chime_t[i] > 0) rh.chime_t[i] -= dt;
    for (i = 0; i < 36; i++) rh.tile[i] = (uint8_t)(rh.tile[i] > 10 ? rh.tile[i] - 10 : 0);
    if (rh.boost_t > 0) rh.boost_t -= dt;
    if (rh.fete > 0) rh.fete -= dt;
    {   /* bubbles: one off the pool every two beats; they rise, wobbling, and pop under the roof */
        static uint32_t last;
        uint32_t beat = (rm.tq8 >> 8) / (TICKS_BEAT * 2u);
        if (beat != last) {
            last = beat;
            for (i = 0; i < 3; i++) if (!rh.bub[i].on) { rh.bub[i].on = 1; rh.bub[i].t = 0; rh.bub[i].x = Q8(RH_ST[2] - 20 + (int32_t)(ac_rnd() % 40u)); rh.bub[i].y = Q8(RH_FLOOR - 6); break; }
        }
        for (i = 0; i < 3; i++) {
            if (!rh.bub[i].on) continue;
            rh.bub[i].t += dt; rh.bub[i].y -= dt * 256 * 36 / 1000;
            rh.bub[i].x += (tsin(rm.t, 20, i * 20000) * dt) >> 14;
            if (rh.ride == i) {
                rh.bub[i].x = iclamp(rh.bub[i].x + knob * dt * 60 / 1000, Q8(40), Q8(RH_W - 40));
                rh.x = rh.bub[i].x; rh.y = rh.bub[i].y; rh.vx = knob * 60; rh.vy = 0; rh.g = 0; rh.th += knob * dt / 30;
                if (in.hop >= 0) { rh.bub[i].y = 0; rh.vy = -Q8(170); in.hop = -1; }
            } else if (rh.ride < 0 && rh.bub[i].t > 250 && iabs(rh.x - rh.bub[i].x) < Q8(13) && iabs(rh.y - rh.bub[i].y) < Q8(14)) {
                rh.ride = (int8_t)i; if (rset.rock < 2) sfx(72, 0, 200, W_SINE, rkv(1800), 20, 200);
            }
            if (rh.bub[i].y < Q8(64)) {          /* pop */
                rh.bub[i].on = 0;
                if (rh.ride == i) { rh.ride = -1; rh.vy = imin(rh.vy, -Q8(60)); }
                if (rset.rock < 2 && iabs((rh.bub[i].x >> 8) - (rh.camx >> 8) - 120) < 140) { sfx(rh_scale_note(10 + i * 2), 0, 260, W_SINE, rkv(1400), 0, 220); sfx(100, 0, 30, W_HAT, rkv(500), 0, 100); }
            }
        }
    }
    rh.acc += dt * 128;
    while (rh.acc >= 1000) {
        int32_t rad = rock_rad(rh.th), a, py = rh.y, bot, k, px;
        rh.acc -= 1000;
        if (rh.ride >= 0) continue;
        px = rh.x >> 8;
        if (rh.g) {
            a = knob * TQ;
            if ((knob > 0 && rh.vx > 0) || (knob < 0 && rh.vx < 0)) a = (a * imax(0, 256 - iabs(rh.vx) * 256 / Q8(170))) >> 8;
            a += -rh.vx * 2 / 5 - (iabs(rh.vx) > 512 ? (rh.vx > 0 ? Q8(8) : -Q8(8)) : 0);
            if (rh.y > Q8(RH_FLOOR - 30)) {
                if (px > RH_W - 110) a -= GR * (px - (RH_W - 110)) / 56;   /* the ramp pulls back in */
                if (px > RH_W - 84 && px < RH_W - 58 && rh.vx > Q8(50)) {   /* the booster: up and back, onto the right slide */
                    rh.vy = -Q8(372); rh.vx = -Q8(84); rh.g = 0; rh.boost_t = 500; rh.drag = 0; knob = 0; a = 0;
                    if (rset.rock < 2) { if (!rset.rock) snd_whoosh(); sfx_ex(50, 0, 500, W_SAW, rkv(2400), 3, 200, 0, 0, 65530); }
                }
                for (i = 0; i < 5; i++) {        /* a slight dip in front of each station: Rock settles there */
                    int32_t dx = px - RH_ST[i];
                    if (iabs(dx) < 22) rh.vx -= ((GR * dx / 34 * (22 - iabs(dx)) / 22) >> 7) + rh.vx / 70;
                }
            } else for (k = 0; k < 2; k++) if (px >= RH_PLAT[k].x0 && px <= RH_PLAT[k].x1) a += GR * (RH_PLAT[k].y1 - RH_PLAT[k].y0) * 3 / (RH_PLAT[k].x1 - RH_PLAT[k].x0);   /* a slide */
            rh.vx += a >> 7;
        } else { rh.vx += (knob * 160) >> 7; dj_step(&rh.vx, &rh.vy, knob); }   /* (more in a second jump's boost: DOUBLE JUMP) */
        rh.vx = iclamp(rh.vx, -Q8(210), Q8(210));
        rh.vy += GR >> 7;
        if (rh.g) rh.coy = 13; else if (rh.coy > 0) rh.coy--;
        if (in.hop >= 0 && rh.coy > 0) { rh.vy = -Q8(JMIN) - (345 - JMIN) * in.hop; rh.g = 0; rh.coy = 0; in.hop = -1; deco_jump(KEY_ZONE[imax(in.hikey, 0)], rh.x, rh.y); }
        else if (in.hop >= 0 && dj_can(rh.g, rh.coy)) { dj_go(&rh.vy, Q8(JMIN) + (345 - JMIN) * in.hop, rh.x, rh.y, rset.rock < 2); in.hop = -1; }   /* DOUBLE JUMP (ac_dj.h) */
        rh.x += rh.vx >> 7; rh.y += rh.vy >> 7;
        if (rh.x < Q8(RH_DOOR_X - 6)) { rh.x = Q8(RH_DOOR_X - 6); rh.vx = imax(0, rh.vx); }
        if (rh.x > Q8(RH_W - 22)) { rh.x = Q8(RH_W - 22); rh.vx = imin(0, rh.vx); }
        if (rh.y - rad < Q8(34)) { rh.y = Q8(34) + rad; rh.vy = imax(0, rh.vy); }
        bot = rh.y + rad; rh.g = 0;
        for (k = -1; k < 4 && rh.vy >= 0; k++) {
            int32_t top = k < 0 ? rh_floor_q8(rh.x) : rh_top_q8(k, rh.x);
            if (k >= 0 && (rh.x < Q8(RH_PLAT[k].x0 - 5) || rh.x > Q8(RH_PLAT[k].x1 + 5))) continue;
            if (k < 0 ? bot >= top : (py + rad <= top + 256 && bot >= top - Q8(2))) {
                rh.y = top - rad;
                if (k >= 2) {                    /* a cap throws you up, and sings a chord of the room's scale */
                    rh.vy = -Q8(372); rh.sq[k - 2] = 250;
                    if (rset.rock < 2) { sfx(rh_scale_note(k == 2 ? 0 : 2), 0, 800, W_SINE, rkv(3000), 4, 220); sfx(rh_scale_note(k == 2 ? 4 : 6), 60, 600, W_SINE, rkv(1800), 4, 220); }
                } else {
                    if (rh.vy > Q8(150) && rset.rock < 2) { sfx_ex(38, 0, 200, W_SINE, rkv(3000), 2, 200, 0, 0, 64600); sfx(96, 0, 60, W_NOISE, rkv(400), 1, 160); }
                    rh.vy = 0; rh.g = 1;
                }
                break;
            }
        }
        rh.th += ((rh.vx * 1372) >> 8) >> 7;
    }
    hx = rh.x >> 8;
    if (rh.g && rh.y > Q8(RH_FLOOR - 30) && hx / 16 != rh.last_tile && hx / 16 < 36) {   /* the floor: a soft note where he rolls onto it */
        rh.last_tile = (uint8_t)(hx / 16); rh.tile[rh.last_tile] = 255;
        if (rset.rock < 2) rh_tile_snd(rh.last_tile);
    }
    for (i = 0; i < 7; i++)                      /* the chimes under the roof */
        if (rh.chime_t[i] <= 0 && iabs(hx - RH_CHIME_X(i)) < 12 && iabs((rh.y >> 8) - RH_CHIME_Y(i) - 6) < 16) {
            rh.chime_t[i] = 500; rh.chimes |= (uint8_t)(1u << i);
            if (rset.rock < 2) rh_chime_snd(i);
            if (rh.chimes == 127u) { rh.chimes = 0; rh.fete = 2600; if (rset.rock < 2) for (knob = 0; knob < 12; knob++) sfx(rh_scale_note(5 + knob), (uint32_t)knob * 90u, 500, W_TRI, rkv(1500), 2, 220); }
        }
    {
        int32_t tx = iclamp(rh.x - Q8(120) + rh.vx / 3, 0, Q8(RH_W - 240));
        rh.camx += (tx - rh.camx) * imin(160, dt) / 160;
    }
    rh.near = 0;
    if (rh.y > Q8(RH_FLOOR - 34)) {              /* (down on the floor) */
        for (i = 0; i < 5; i++) if (iabs(hx - RH_ST[i]) < 24) rh.near = (uint8_t)(i + 1);
        if (hx < RH_DOOR_X + 22) rh.near = 6;
    }
    for (i = 0; i < 5; i++) {                    /* each has its button, wherever Rock is: he is taken there */
        led_btn_want |= 1u << RH_BTN[i];
        if ((RH_BTN[i] == BTN_SEL ? seltap : (int)(BDOWN(RH_BTN[i]) != 0)) && rn_free(i + 1)) {   /* (SEL: a tap, as it is let go; held, the scales) */ rh.x = Q8(RH_ST[i]); rh.vx = 0; rh.camx = iclamp(rh.x - Q8(120), 0, Q8(RH_W - 240)); rh.near = (uint8_t)(i + 1); room_open(i + 1); return 0; }
    }
    if (rh.near) led_play_breathe = 1;
    led_breathe_want |= 1u << BTN_HOME;          /* (HOME anywhere: ALL FOUR; held, the Hat) */
    if (BDOWN(BTN_PLAY) && rh.near) {
        if (rh.near == 6) { rh.leave = 1; snd_ui(67); }
        else if (rn_free(rh.near)) room_open(rh.near);
        else { banner_show(rn_who(rh.near), "IS PLAYING IT", 0); snd_ui(55); }
    }
    i = rm_home(dt);                             /* HOME: a tap, ALL FOUR (2026-11-30, Ben); held, the Hat (2026-12-03) */
    if (i == 1) fw_open(RI_WALK);
    else if (i == 2) rhat_call(RI_WALK);
    if (BDOWN(BTN_SAVE)) { room_keep(); banner_show("", "SAVED", 0); snd_chime(0); }
    led_key_want |= in.keys;
    return 0;
}

/* a station as it stands in the room, small, moving with what its instrument is doing */
static void room_station(int st, int32_t x, int32_t fy)
{
    look_t bw;
    int who = RH_WHO[st], s;
    if (rm_silent(who)) bw_on(&bw);              /* (not heard: black and white; off again in its caller) */
    col_t c = ri_col(who);
    int32_t pu = who < RI_N ? rm.pulse[who] : 0;
    if (pu > 20) { galpha(pu / 5); gdisc(x, fy - 40, 34, c); galpha(256); }
    if (who < RI_N && mi_on(who)) mi_small(who, x, fy);   /* (a loaded instrument draws itself) */
    else if (who == RI_GEODE) {
        gline(x - 12, fy, x - 6, fy - 12, th->rim); gline(x + 12, fy, x + 6, fy - 12, th->rim);   /* its cradle */
        ge_draw_at(x, fy - 36, 26, 0);
    } else if (who == RI_ROOTS) {                /* roots down from the roof, a pod on each */
        for (s = 0; s < 8; s++) {
            const rinst_t *r = &ri[RI_ROOTS];
            int32_t hot = imax(r->fl[s * 2], r->fl[s * 2 + 1]), rx = x - 28 + s * 8, len = 70 + ((s * 37) % 40), sw = (tsin(rm.t, 14 + s, s * 9000) >> 12) + (hot ? (tsin(rm.t, 200, 0) * hot >> 20) : 0);
            gline(rx, fy - 170, rx + sw / 2, fy - 170 + len / 2, th->stem); gline(rx + sw / 2, fy - 170 + len / 2, rx + sw, fy - 170 + len, th->stem);
            if (r->p[s * 2].what || r->p[s * 2 + 1].what) gdisc(rx + sw, fy - 168 + len, 2 + (hot > 100), hot > 100 ? th->text : c);
#if AC_WINTER
            if (WN) grect(rx + sw - 1, fy - 171 + len, 3, 1, WR(WNC_GOLD));   /* (a small bauble) */
#endif
        }
    } else if (who == RI_RACK) {                 /* a shelf of caps, a pod hopping along it */
        const rinst_t *r = &ri[RI_RACK];
        int32_t hop = (int32_t)((rm.tq8 >> 8) % 384u), hs = hop / 48, ph = hop % 48;
        grect(x - 30, fy - 16, 60, 2, th->stem); gline(x - 26, fy - 14, x - 26, fy, th->stem); gline(x + 26, fy - 14, x + 26, fy, th->stem);
        for (s = 0; s < 8; s++) {
            int32_t hot = imax(r->fl[s * 2], r->fl[s * 2 + 1]), cx = x - 25 + s * 7;
            if (!(r->p[s * 2].what | r->p[s * 2 + 1].what)) continue;
            grect(cx, fy - 22, 1, 6, th->stem); gellf(cx, fy - 22 + hot / 90, 4, 4 - hot / 100, hot > 100 ? th->text : c, 1);
        }
        if (r->run) gdisc(x - 25 + hs * 7 + ph * 7 / 48, fy - 27 - ((ph * (48 - ph)) >> 5), 2, th->text);
    } else if (who == RI_SEAM) {                 /* crystals up out of the floor */
        const rinst_t *r = &ri[RI_SEAM];
        for (s = 0; s < 8; s++) {
            int32_t hot = imax(r->fl[s * 2], r->fl[s * 2 + 1]), cx = x - 26 + s * 7 + (s & 1), h = 10 + r->p[s * 2].size * 4 + ((s * 11) % 9), xy[6];
            if (!(r->p[s * 2].what | r->p[s * 2 + 1].what)) continue;
            xy[0] = cx - 3; xy[1] = fy; xy[2] = cx + (s % 3) - 1; xy[3] = fy - h; xy[4] = cx + 3; xy[5] = fy;
            galpha(70 + hot * 180 / 256); gpoly(xy, 3, c); galpha(256); gpolyline(xy, 3, 0, hot > 100 ? th->text : c);
        }
#if AC_WINTER
        if (WN) wn_drift(x - 31, x + 31, fy, 3, 12u, WR(WNC_SNOW));
#endif
    } else {                                     /* the pool, in the floor, the four stones afloat in it */
        gellf(x, fy + 1, 34, 7, th->bg, 0); garc(x, fy + 1, 34, 7, 0, 65536, th->pad, 0);
#if AC_WINTER
        galpha(50); gellf(x, fy + 1, 32, 6, WN_WATER(th->caps[4]), 0); galpha(256);
#else
        galpha(50); gellf(x, fy + 1, 32, 6, th->caps[4], 0); galpha(256);
#endif
#if AC_WINTER
        if (WN) garc(x, fy + 1, 35, 8, 0, 65536, WNC_SNOW, 1);
#endif
        for (s = 0; s < RI_N; s++) {
            int32_t sx = x + rm_pan_eff(s) * 26 / 80, sy = fy - 3 + rm_lvl_eff(s) * 7 / 16;
            if (rm.pulse[s] > 60) { galpha(rm.pulse[s]); garc(sx, sy, 5, 2, 0, 65536, ri_col(s), 0); galpha(256); }
            gdisc(sx, sy, 2, ri_col(s));
        }
    }
}
static void room_draw_in(void)
{
#if AC_WINTER
    const int wn = WN;
#endif
    int32_t cx = rh.camx >> 8, i, k, fy = RH_FLOOR;
    uint32_t tm = rm.t;
    if (fw.on) { AC_SIDES(); fw_draw(); return; }   /* ALL FOUR */
    AC_SIDES();                                  /* (the wide picture: the hall's sides, an instrument's background continued) */
    if (rm.focus == RI_MIX) { mix_draw(); return; }
    if (rm.focus != RI_WALK) {
        const rinst_t *r = &ri[rm.focus];
        look_t bw;
        if (rm_silent(rm.focus)) bw_on(&bw);      /* (not heard: black and white; the bar at the top keeps the others' colours) */
        gclear(th->bg);
        RD[rm.focus]->draw(rm.edit);
        if (rm.menu) ri_menu_draw(rm.focus);
        bw_off();
        rm_head(RD[rm.focus]->name, rm.edit ? "EDIT" : !r->run ? "STOPPED" : 0, ri_col(rm.focus));
        if (rm_silent(rm.focus)) bw_on(&bw);
        ri_strip(rm.focus);
        bw_off();
        return;
    }
#define SX(x) ((x) - cx)
    gclear(th->bg);
    /* the roof: the inside of a geode, crystal teeth all along it that light with the music */
    for (i = -1; i < 14; i++) {
        int32_t wx = ((cx / 20) + i) * 20, n = wx / 20, d = wx - RH_W / 2, ry = 14 + d * d / 3400, h = 10 + (int32_t)(ihash((uint32_t)(n + 700)) * 26u >> 16), xy[6];
        int who = (int)(ihash((uint32_t)(n + 31)) % RI_N);
        xy[0] = SX(wx); xy[1] = ry; xy[2] = SX(wx + 9 + (n % 5)); xy[3] = ry + h; xy[4] = SX(wx + 20); xy[5] = 14 + (d + 20) * (d + 20) / 3400;
        galpha(26 + rm.pulse[who] * 150 / 256); gpoly(xy, 3, ri_col(who));
        galpha(150); gpolyline(xy, 3, 0, th->rim);
    }
#if AC_MX
    for (i = -2 - (ac_mx + 19) / 20; i < 15 + (ac_mx + 19) / 20; i = i == -2 ? 14 : i + 1) {   /* (the sides: the same roof on outward) */
        int32_t wx = ((cx / 20) + i) * 20, n = wx / 20, d = wx - RH_W / 2, ry = 14 + d * d / 3400, h = 10 + (int32_t)(ihash((uint32_t)(n + 700)) * 26u >> 16), xy[6];
        int who = (int)(ihash((uint32_t)(n + 31)) % RI_N);
        if (wx + 20 < 6 || wx > RH_W - 12) continue;   /* (past the walls: rock, no roof) */
        gclip_side(i < 0 ? -1 : AC_W);
        xy[0] = SX(wx); xy[1] = ry; xy[2] = SX(wx + 9 + (n % 5)); xy[3] = ry + h; xy[4] = SX(wx + 20); xy[5] = 14 + (d + 20) * (d + 20) / 3400;
        galpha(26 + rm.pulse[who] * 150 / 256); gpoly(xy, 3, ri_col(who));
        galpha(150); gpolyline(xy, 3, 0, th->rim);
    }
    gclip_xall();                                /* (past the hall's walls: empty dark, Ben 2026-11-29) */
#endif
    galpha(256);
#if AC_WINTER
    if (wn) wnr_hall_back(cx);
    else
#endif
    for (k = 0; k < 14; k++) {                   /* motes adrift */
        int32_t q = (int32_t)((tm / 16u + (uint32_t)k * 173u) % 1000u), mxp = (int32_t)(ihash((uint32_t)k + 9u) % RH_W);
        galpha(40 + (1000 - q) * 120 / 1000);
        gp(SX(mxp + (tsin(tm, 9, k * 7000) >> 10)), fy - 20 - q * 140 / 1000, th->caps[k % 5]);
    }
    galpha(256);
    /* the floor: it curves up at the right end; its tiles light where Rock has rolled */
#if AC_MX
    for (i = (cx + vx0() - 4) & ~3; i < cx + vx1() + 4; i += 4) {   /* (world columns of 4: the sides add whole ones) */
#else
    for (i = (cx - 4) & ~3; i < cx + 244; i += 4) {
#endif
        int32_t y0, y1, t;
        if (i < 6 || i > RH_W - 12) continue;
        y0 = rh_floor_q8(i << 8) >> 8; y1 = rh_floor_q8((i + 4) << 8) >> 8; t = i / 16 < 36 ? rh.tile[i / 16] : 0;
        gline(SX(i), y0, SX(i + 4), y1, th->rim);
#if AC_WINTER
        if (wn) grect(SX(i), y0, 4, 2 + (int32_t)(ihash((uint32_t)i + 3u) & 1u), WNC_SNOW);   /* (snow on it; it lights as ever where he rolled) */
#endif
        if (t) { galpha(t); grect(SX(i), y0 + 1, 4, 3, th->caps[(i / 16) % 5]); }
        for (k = 0; k < 3; k++) if (((i / 4 + k * 3) % (5 + k * 2)) < 3 + k) { galpha(150 - k * 40); gline(SX(i), y0 + 4 + k * 4, SX(i + 4), y1 + 4 + k * 4, th->bands[k % 5]); }
        galpha(256);
    }
    for (k = 0; k < 3; k++) {                    /* the booster's chevrons, running up the ramp */
        int32_t bx = RH_W - 82 + k * 9, by = (rh_floor_q8(bx << 8) >> 8) - 4;
        galpha(rh.boost_t > 0 ? 256 : 90 + ((((int32_t)(tm / 120u) + 3 - k) % 3) == 0 ? 166 : 0));
        gline2(SX(bx - 3), by - 4, SX(bx), by, th->pad); gline2(SX(bx), by, SX(bx - 3), by + 3, th->pad);
    }
    galpha(256);
    for (k = 0; k < 2; k++) {                    /* the two slides: long crystals laid against the walls, a little rock sat at the head of each, nodding in time */
        const rh_plat_t *p = &RH_PLAT[k];
        int32_t xy[8], hx0 = k ? p->x1 : p->x0, hy0 = k ? p->y1 : p->y0, beat = (int32_t)((rm.tq8 >> 8) % TICKS_BEAT);
        xy[0] = SX(p->x0); xy[1] = p->y0; xy[2] = SX(p->x1); xy[3] = p->y1; xy[4] = SX(p->x1 + (k ? 6 : -10)); xy[5] = p->y1 + 9; xy[6] = SX(p->x0 + (k ? 10 : -6)); xy[7] = p->y0 + 9;
        galpha(60); gpoly(xy, 4, th->caps[k ? 4 : 3]); galpha(256); gpolyline(xy, 4, 1, th->caps[k ? 4 : 3]);
        gline(SX(p->x0 + 20), p->y0 + 2 + (p->y1 - p->y0) * 20 / 110, SX(p->x1 - 20), p->y1 + 2 - (p->y1 - p->y0) * 20 / 110, th->text);
#if AC_WINTER
        if (wn) gline2(SX(p->x0), p->y0, SX(p->x1), p->y1, WNC_SNOW);
#endif
        rock_draw(SX(hx0 + (k ? -9 : 9)), hy0 - 7 - (beat < 14 ? 2 : 0), 170, 0, (tm % (2700u + (uint32_t)k * 900u)) < 150u ? 30 : 256, th->rock, th->rock_rim, th->dark, th->caps[2], th->eye, th->pupil);
    }
    for (k = 2; k < 4; k++) {                    /* the caps */
        const rh_plat_t *p = &RH_PLAT[k];
        int32_t q = rh.sq[k - 2] * 256 / 250, mxp = (p->x0 + p->x1) / 2, ry = 9 * (256 - q * 4 / 10) / 256;
        col_t c = th->caps[k == 2 ? 0 : 1];
        grect(SX(mxp - 1), p->y0, 3, RH_FLOOR - p->y0, th->stem);
        galpha(50 + q / 3); gdisc(SX(mxp), p->y0, 18, c); galpha(256);
        gellf(SX(mxp), p->y0 + 9 - ry + q * 3 / 256, 13 * (256 + q * 3 / 10) / 256, ry, c, 1);
#if AC_WINTER
        if (wn) gellf(SX(mxp), p->y0 + 11 - ry + q * 3 / 256 - ry / 3, 8, 3, WNC_SNOW, 1);
#endif
    }
    for (k = 0; k < 7; k++) {                    /* the chimes under the roof */
        int32_t x = SX(RH_CHIME_X(k)), y = RH_CHIME_Y(k), on_ = rh.chime_t[k] > 0, xy[8];
        col_t c = th->caps[k % 5];
        gline(x, 16, x + (on_ ? (tsin(tm, 300, 0) >> 13) : 0), y - 8, th->stem);
        xy[0] = x; xy[1] = y - 8; xy[2] = x + 5; xy[3] = y; xy[4] = x; xy[5] = y + 9; xy[6] = x - 5; xy[7] = y;
#if AC_WINTER
        if (wn) wnr_chime(x, y, c, rh.chimes >> k & 1u);
        else
#endif
        if (rh.chimes >> k & 1u) { galpha(70); gdisc(x, y, 12, c); galpha(256); gpoly(xy, 4, c); gpolyline(xy, 4, 1, th->text); }
        else { gpoly(xy, 4, th->bg); galpha(140); gpolyline(xy, 4, 1, c); galpha(256); }
        if (on_) { galpha(rh.chime_t[k] * 200 / 500); gdisc(x, y, 15, c); galpha(256); }
    }
    for (k = 0; k < 8; k++) {                    /* glow-worms: adrift, flashing on the beat, each a hair after the last */
        int32_t wx = (int32_t)(ihash((uint32_t)k + 40u) % (RH_W - 80)) + 40 + (tsin(tm, 5 + k, k * 9000) >> 9), wy = 70 + (int32_t)(ihash((uint32_t)k + 60u) % 80u) + (tsin(tm, 7, k * 5000) >> 10);
        int32_t ph = (int32_t)(((rm.tq8 >> 8) + (uint32_t)k * 12u) % TICKS_BEAT), b = ph < 30 ? 256 - ph * 8 : 16;
        galpha(b / 3); gdisc(SX(wx), wy, 5, th->pad); galpha(imax(60, b)); gdisc(SX(wx), wy, 1, th->pad);
    }
    galpha(256);
    for (k = 0; k < 3; k++) if (rh.bub[k].on) {  /* bubbles */
        int32_t x = SX(rh.bub[k].x >> 8), y = rh.bub[k].y >> 8, r = rh.ride == k ? 13 : imin(10, 3 + rh.bub[k].t / 60);
        galpha(40); gdisc(x, y, r, th->caps[4]); galpha(220); gcirc(x, y, r, th->caps[(k * 2 + 4) % 5]); galpha(256);
        garc(x, y, r - 3, r - 3, 36000, 44000, th->text, 0);
#if AC_WINTER
        if (wn && r > 6) { ghl(x - r / 2, x + r / 2 + 1, y + r - 3, WNC_SNOW); wn_snow(tm, (uint32_t)k + 5u, 5, x - r / 2, x + r / 2, y - r / 2, y + r - 3, 14, 0, WNC_SNOW); }   /* (a snow globe) */
#endif
    }
    if (rh.fete > 0) for (k = 0; k < 16; k++) {  /* all seven chimes: notes come down like confetti */
        int32_t q = 2600 - rh.fete, y = 30 + (q + k * 37) % 400 * 150 / 400;
        galpha(imin(256, rh.fete / 4)); gtext((int32_t)(ihash((uint32_t)k + 5u) % 230u) + (tsin(tm, 30, k * 8000) >> 12), y, "\xE2\x99\xAA", th->caps[k % 5], 1 + (k & 1));
    }
#if AC_MX
    if (rh.fete > 0) for (k = 0; k < 24; k++) {  /* (the sides: more of them, placed over the widest side, kept to their own) */
        int32_t q = 2600 - rh.fete, y = 30 + (q + k * 37) % 400 * 150 / 400, x = (int32_t)(ihash((uint32_t)k + 905u) % (uint32_t)(AC_MX - 8)) + 4;
        x = (k & 1) ? AC_W + x - 6 : -x - 6;
        gclip_side(x + 3);
        galpha(imin(256, rh.fete / 4)); gtext(x + (tsin(tm, 30, k * 8000) >> 12), y, "\xE2\x99\xAA", th->caps[k % 5], 1 + ((k >> 1) & 1));
    }
    gclip_xall();
#endif
    galpha(256);
    for (k = 0; k < 2; k++) {                    /* the walls */
        int32_t wx = k ? RH_W - 8 : 6, y, px = wx;
        for (y = 30; y < fy; y += 8) { int32_t nx = wx + (int32_t)(ihash((uint32_t)(y / 8 + k * 77)) * 5u >> 16) - 2; gline(SX(px), y, SX(nx), imin(fy, y + 8), th->rim); px = nx; }
    }
    {   /* the door back to the tunnel: an arch of the five colours */
        int32_t x = SX(RH_DOOR_X - 14), y = fy;
        gellf(x, y, 13, 30, th->far1, 1);
        for (k = 0; k < 3; k++) { galpha(220 - k * 60); garc(x, y, 15 + k * 4, 32 + k * 5, 32768, 65536, th->caps[(k + (int32_t)(tm / 700u)) % 5], 1); }
#if AC_WINTER
        if (wn) { galpha(256); wn_wreath(x, y - 47, 6, tm); }
#endif
        galpha(256);
    }
    for (i = 0; i < 5; i++) {
        int32_t x = SX(RH_ST[i]);
#if AC_MX
        if (x < vx0() - 60 || x > vx1() + 60) continue;
        gclip_side(x < -60 || x > 300 ? x : 120);   /* (one the stage leaves out: in its side only) */
#else
        if (x < -60 || x > 300) continue;
#endif
        room_station(i, x, fy); bw_off();
        rn_station_draw(i, x, fy);               /* (a friend is on it) */
        if (rh.near != i + 1) {                  /* its button, on a little plate over it */
            int32_t w = gtextw(RH_BTN_NAME[i], 1) + 8;
            grect(x - w / 2, fy + 18, w, 11, th->panel); gbox(x - w / 2, fy + 18, w, 11, ri_col(RH_WHO[i]));
            gtextc(x, fy + 21, RH_BTN_NAME[i], th->text, 1);
            TCH_AT(x - w / 2 - 3, fy + 16, w + 6, 15, TCH_BTN, RH_BTN[i]);   /* (touch: its plate, its button: straight there) */
        }
    }
    gclip_xall();
    rn_rocks_draw(cx);                           /* (friends, loose in the room) */
    pfx_draw(cx * 256, 0, 256);
    { uint32_t a0 = ga; ga = a0 * (uint32_t)room_rock_a >> 8;
      prock_live(SX(rh.x >> 8), rh.y >> 8, 256, rh.th, (tm % 3700u) < 160u ? iabs((int32_t)(tm % 3700u) - 80) * 256 / 80 : 256); ga = a0; }
    TCH_AT(vx0(), 0, vx1() - vx0(), AC_H, TCH_ROLL, TCHXY(SX(rh.x >> 8), rh.y >> 8));   /* (touch: the floor pushed, the air tapped, as in the cave; the whole picture) */
    if (rh.near && !rh.zoom && !rhat.on) {       /* the box: what is here, and what PLAY and HOME do (not while the Hat talks) */
        int st = rh.near - 1;
        int32_t sc = ts(1, 3), s1 = ts(1, 2), x, y = 28;
        TCH_AT(iclamp(SX(RH_DOOR_X), 60, 180) - 70, 86, 140, 6 * s1 + 30, TCH_IF(rh.near == 6, TCH_BTN), BTN_PLAY);   /* (touch: the way out, PLAY) */
        if (rh.near == 6) { galpha(160 + ipulse(tm, 1400) * 96 / 256); gfit(iclamp(SX(RH_DOOR_X), 60, 180), 92, 232, TR(T_MR_OUT), th->text, s1); galpha(256); }
        else {
            const char *nm = RH_WHO[st] == RI_MIX ? "THE POOL" : RD[RH_WHO[st]]->name;
            int32_t w = imax(gtextw(nm, sc), gtextw(TR(T_MR_OPEN), s1)) + 16, h = TLH(sc) + TLH(s1) + 8;   /* (R3, Ben: the box as wide
                                                    as its words, no HOLD HOME line, a little see-through) */
            w = imin(w, 236); x = iclamp(SX(RH_ST[st]) - w / 2, 2, 238 - w);
#ifdef DINGHY_HOST
            { static int was = -1; if (was != st) { was = st; printf("%6u ms  room: the box over %s, %d x %d (with HOLD HOME: HOW TO PLAY it was %d wide)\n", fm1_ms, nm, (int)w,
                                                                    (int)h, (int)imin(imax(w, gtextw(TR(T_MR_HOW), s1) + 16), 236)); } }
#endif
            galpha(216); grect(x, y, w, h, th->panel); galpha(256); gbox(x, y, w, h, ri_col(RH_WHO[st]));
            TCH_AT(x, y, w, h, TCH_BTN, BTN_PLAY);    /* (touch: the box is PLAY) */
            gfit(x + w / 2, y + 4 + 2 * sc, w - 8, nm, ri_col(RH_WHO[st]), sc);
            galpha(160 + ipulse(tm, 1400) * 96 / 256);
            gfit(x + w / 2, y + 4 + TLH(sc) + 2 * s1, w - 8, TR(T_MR_OPEN), th->text, s1);
            galpha(256);
            if (RH_WHO[st] != RI_MIX && mi_on(RH_WHO[st])) {   /* (a loaded one: its version, under the box) */
                const char *vs = mb_ver_str(MM_NSLOT + (uint32_t)RH_WHO[st]);
                int32_t vw = gtextw(vs, 1) + 8;
                grect(x + w / 2 - vw / 2, y + h, vw, 10, th->panel); gtextc(x + w / 2, y + h + 2, vs, th->mute, 1);
            }
        }
    }
    if (rh.zoom) gzoom(SX(RH_ST[rh.want - 1]), fy - 40, 256 + ease8(imin(256, rh.zoom)) * 900 / 256);
    if (rh.zoom > 130) gveil(th->bg, (uint32_t)imin(32, (rh.zoom - 130) * 32 / 120));
    if (rh.intro) {                              /* coming in: the room opens from the middle, ring after ring of the five colours */
        int32_t q = rh.intro, r0 = q * 190 / 900;
        for (k = 0; k < AC_H; k++) {
            int32_t dy = iabs(k - 120), w = r0 > dy ? (int32_t)isqrt((uint32_t)(r0 * r0 - dy * dy)) : 0;
            if (w < 120) { ghl(0, 120 - w, k, 0); ghl(120 + w, AC_W, k, 0); }
#if AC_MX
            ghl(vx0(), imin(0, 120 - w), k, 0); ghl(imax(AC_W, 120 + w), vx1(), k, 0);   /* (the sides: dark outside the ring too) */
#endif
        }
        for (k = 0; k < 5; k++) { int32_t rr = r0 + 3 + k * 5; if (rr < 190) { galpha(256 - k * 44); garc(120, 120, rr, rr, 0, 65536, th->caps[k], 1); } }
        galpha(256);
        if (q < 1100) { galpha(q < 800 ? 256 : (1100 - q) * 256 / 300); gfit(120, 104, 232, TR(T_MR_NAME), th->text, ts(3, 4)); galpha(256); }
    }
    if (!rh.zoom) rm_room_bar();                 /* (R2: the status strip, top right; not while zooming into a station) */
    if (rh.leave) gfade(rh.leave * 256 / 700);
#undef SX
}
static void room_draw(void)
{
    int who = fw.on ? RH_WHO[fw.sel] : rm.focus;
    room_draw_in();
    if (rsel_t && !rhat.on) rsel_draw(who < RI_N ? ri_col(who) : th->pad);
    if (rhat.on) { rn_draw(); rhat_draw(); return; }
    if (rhome.down && rhome.t > 150) {           /* HOME held: how long still, and what for (anywhere in the room) */
        int32_t w = gtextw(TR(T_MR_HOW), 1) + 12, x = 120 - w / 2;
        grect(x, 14, w, 16, th->panel); gbox(x, 14, w, 16, th->pad);
        gtextc(120, 17, TR(T_MR_HOW), th->text, 1);
        grect(x + 3, 25, (w - 6) * imin(rhome.t, RHOME_MS) / RHOME_MS, 2, th->pad);
    }
    rn_draw();
    if (rq.on && rq.used < 2) rq_draw(30);
    if (rsm.on) rsm_draw();
}
