/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: the game. One file after another, as Dinghy builds: the platform is already above this (fm_arcave.c on
 * the FM-1 and in tests, web/emu/web_host.c in a browser).
 *
 *   the intro    title, "press PLAY to wake up Rock", the roll to the cave          ac_intro.h
 *   the cave     a platforming hub: the Hat, the dark jukebox, three machines       ac_cave.h
 *   the mending  three rings of glass, then the dish and your first song            ac_juke.h
 *   the machines CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM                         ac_mach.h
 *   the well     UNDERSONG: a story for two FM-1s, linked; and a game against each other    ac_duo.h
 *   the room     four instruments and a mixer, down a tunnel from the high right ledge   ac_room.h, ac_hall.h
 *   everywhere   GLO: settings (the game pauses; the language is chosen in there); ALGORITHM: the jukebox;
 *   the title    OCT- OCT+: the language (and while its tip fades after PLAY); on the course, in the cave and the
 *                machines the keys' octave (kb_step), in UNDERSONG a sung "hey!" and "yay!" (ac_duo.h);
 *                LINK: several FM-1s on one clock, over USB or Bluetooth            ac_menu.h, ac_sync.h
 *                HOME: how to play; FX: an effect; the scores on the board in the cave     ac_sheet.h
 *                EDIT: the upgrades, bought with the tickets the machines pay out; the player's profile (the
 *                settings' first line): a name for Rock           ac_prof.h, ac_deco.h, ac_shop.h
 *   the remote   this FM-1 as the controller of the game in a browser, its save shared   ac_remote.h */
#include "ac_base.h"
#include "ac_synth.h"
#include "ac_prof.h"
#include "ac_music.h"
#include "ac_text.h"
#include "ac_art.h"
#include "ac_deco.h"
#include "ac_rollmus.h"
#include "ac_dj.h"                               /* DOUBLE JUMP (docs/DOUBLE-JUMP.md): before Rock's three places */
#include "ac_intro.h"
#include "ac_slots.h"                            /* (before the cave: what stands on its ledges) */
#include "ac_cave.h"
#include "ac_juke.h"
#include "ac_mach.h"
#include "ac_duo.h"
#include "ac_room.h"
#include "ac_geode.h"
#include "ac_roots.h"
#include "ac_rack.h"
#include "ac_seam.h"
#include "ac_hall.h"
#include "ac_shop.h"
#include "ac_sheet.h"
#include "ac_potlesson.h"                       /* (after ac_sheet.h: it uses the lessons' parts) */
#include "ac_fmv.h"                              /* THE RING: the FM-1's screen while a page plays with it */
#include "ac_remote.h"
#include "ac_sync.h"
#include "ac_menu.h"

enum { SC_INTRO, SC_CAVE, SC_LAMP, SC_DISH, SC_MACH, SC_DUO, SC_ROOM, SC_CARDS, SC_ADV };   /* (SC_CARDS: NORMAL or ADVANCED; SC_ADV:
                                                    the advanced dish, ac_adv.h) */
static uint8_t scene, replay, thanks_due;
static uint32_t race_best_cs;                    /* (the save's race_cs: the race back went 2026-12-14, its best time is
                                                    carried on as it was) */
static int dish_rec_screen(void) { return scene == SC_DISH && ds.stage != DS_STIR && !ds.intro; }   /* (OCT and EDIT are the dish's there) */
static uint32_t ac_last_ms, save_at;
static uint8_t ac_started, juke_track;
static int32_t thanks_t, algo_quiet, tip_t;
static uint8_t glo_used, was_paused, bt_seen, room_bg;
static uint32_t pause_tick, play_saved_s;

typedef struct {                                 /* the save of 0.1 and 0.2: still read, so an update keeps the story */
    uint32_t magic;
    uint8_t lang, look, story, link, track, take_n, take_bpm, tsize1;   /* tsize1: the text size + 1 (0: never set) */
    uint8_t take[TAKE_MAX][2];
    uint32_t best[3];
} save1_t;
typedef struct {                                 /* the save of 0.3 to 0.14: still read */
    save1_t v1;
    uint32_t play_s;
    uint8_t ear, secrets, rsv[2];
    uint32_t race_cs;
    uint8_t fx1[4];
} save2_t;
typedef struct {                                 /* the save of 0.15 to 0.18: still read */
    save2_t v2;
    uint16_t gh_best[JUKE_N][3];
    uint8_t gh_gem[JUKE_N];
    uint8_t gh_flags, gh_mode;
} save3_t;
typedef struct {                                 /* (the same as save3_t as far as it goes, then UNDERSONG's) */
    save1_t v1;
    uint32_t play_s;                             /* the time played, seconds */
    uint8_t ear, secrets, rsv[2];                /* rsv[0]: (0.30) the keys' octave, -1..2 (0 in every save before); rsv[1]:
                                                    (2026-11-28) the song's SOUND + 1 (0: GLASS, as every song before) */
    uint32_t race_cs;                            /* the best race back, hundredths of a second (0: never run); the race
                                                    went 2026-12-14: carried on as it was read, never shown */
    uint8_t fx1[4];                              /* the song's effects, each + 1 (0: a save from before them) */
    uint16_t gh_best[JUKE_N][3];                 /* CRYSTAL ROAD: the best of each song in each mode */
    uint8_t gh_gem[JUKE_N];                      /* its crystals, two bits a mode */
    uint8_t gh_flags, gh_mode;                   /* bit 0: ROCK and CRYSTAL open; the mode last chosen */
    uint16_t duo_best[DM_N];                     /* UNDERSONG: the best of each of its games */
    uint8_t duo_prog, duo_rsv;                   /* its chapters cleared, 0..4; (0.29) ONE VOICE's best / 20 (it was a spare 0) */
    uint16_t duo_road[4];                        /* (0.20) TWIN ROAD's best on its four other songs */
    uint16_t trio_best[DM_N], trio_road[4];      /* (0.20) the same, played by three */
} save_t;
#define SAVE4_SIZE 192                           /* (the save of 0.19: up to duo_road) */
#define SAVE5_SIZE 200                           /* (a save of an early 0.20: up to trio_best) */
#define SAVE_MAGIC 0x41434156u                   /* "ACAV" */
static struct { save_t g; room_save_t room; prof_save_t prof; mach_save_t mach; inst_save_t ins; fx_save_t fx; arr_save_t arr; jk_save_t jk; tq_save_t tq; mode_save_t mo; } svr;   /* the game's save, then the music room's, the profile's (0.21), the ledges' slots, the room's places', FX's (0.30), the take's SOUNDs, its SOUND QUALITIES (2026-12-01) */
_Static_assert(sizeof svr.jk.es == TAKE_MAX, "a SOUND for each of the take's notes");
#define sv svr.g
_Static_assert(sizeof svr <= FMR_BUF, "the save no longer fits the remote's buffer (ac_remote.h)");
#include "ac_profrec.h"                         /* the rock in a place of its own, and the two songs (after the save: it keeps the mirror there) */
#include "ac_adv.h"                             /* the ADVANCED recording at the jukebox (docs/ADVANCED.md) */
static int pr_said = -1;                         /* what the profile has to say at the start (a text), once */

/* DOUBLE JUMP (ac_dj.h) in spare bytes that every save before reads as 0: the first two machines' numbers + 1 in
 * is_.rsv[0..2] and mo.rsv[0] (the second's high byte), its bits in mo.rsv[1] (svr.ins and svr.mo are copied from them) */
#define CAS_STILL_BIT 0x80u                     /* (F1b) mo.rsv[1] bit 7: THE CASCADE's old stones were made STILL */
static uint8_t cas_still;
static void dj_pack(void)
{
    is_.rsv[0] = (uint8_t)dj.seen[0]; is_.rsv[1] = (uint8_t)(dj.seen[0] >> 8); is_.rsv[2] = (uint8_t)dj.seen[1];
    mo.rsv[0] = (uint8_t)(dj.seen[1] >> 8); mo.rsv[1] = (uint8_t)(dj.flags | (cas_still ? CAS_STILL_BIT : 0u));   /* (bit 7: F1b, below) */
}
static void dj_unpack(void)                      /* (after the save's bests, ledges and modes are read) */
{
    const uint8_t *a = svr.ins.ver == 1u ? svr.ins.rsv : (const uint8_t *)"\0\0\0", *b = svr.mo.ver == 1u ? svr.mo.rsv : (const uint8_t *)"\0\0";
    uint16_t had[3 + MM_NSLOT];
    uint32_t n = 0, i, k, w;
    dj.seen[0] = (uint16_t)(a[0] | a[1] << 8); dj.seen[1] = (uint16_t)(a[2] | b[0] << 8); dj.flags = b[1] & 3u;
    /* a player from before it (the lead's choice 2): the machines with a best or a mode kept count as played; three of
       them unlock it, and its cutscene comes on the next visit to the cave */
    for (w = 0; w < 3u; w++) {
        int any = best[w] != 0u || (w ? mo.mode[w - 1] || mo.hi[w - 1][0] || mo.hi[w - 1][1] : gh_mode != 0u);
        for (k = 0; !w && k < JUKE_N * 3u; k++) any |= gh_best[k / 3u][k % 3u] != 0u;
        if (any) had[n++] = (uint16_t)w;
    }
    for (i = 0; i < MM_NSLOT; i++) {             /* (another number: what is kept with its slot) */
        if (ms.rec[i].id < 3u || !(ms.rec[i].best || mo.mmode[i] || mo.mhi[i][0] || mo.mhi[i][1])) continue;
        for (k = 0; k < n && had[k] != ms.rec[i].id; k++) { }
        if (k == n) had[n++] = ms.rec[i].id;
    }
    for (k = 0; k < n; k++) dj_played(had[k]);
    dj.have = (uint8_t)((dj.flags & DJF_SHOWN) != 0u);
#ifdef DINGHY_HOST
    printf("%6u ms  double jump: from the save %u, %u, flags %u (%u machines with a best)\n", fm1_ms, (unsigned)dj.seen[0], (unsigned)dj.seen[1], (unsigned)dj.flags, (unsigned)n);
#endif
}
/* (F1b, Ben 2026-12-03: "old layouts start with their stones STILL") THE CASCADE version 1 kept RING (a part's quality)
 * at 3 on every stone, and its NOTE at 0, so a stone of it cannot be told from one a player set. Once, the first time a
 * firmware with version 2 reads the save, every CASCADE stone in it is made STILL: in the room's places (svr.room, read
 * later by room_unpack) and those put by (is_.other). A save bit then says it is done, and RING stays as the player
 * sets it. (The pool's slots keep notes only, no stones.) A save from before mo, or before D1: the bit reads 0 */
#define CAS_KIND (IK_LOADED | 24u)               /* (24: THE CASCADE's number, firmware/instruments/cascade.c) */
static void cas_still_part(mi_inst_t *r) { uint32_t k; for (k = 0; k < MI_NPART; k++) { r->p[k].qual = 0; r->mine[k].qual = 0; } }
static void cas_still_once(void)                 /* (after dj_unpack: is_ and svr.room as the save has them) */
{
    uint32_t i, np = 0, no = 0, room = svr.room.ver == ROOM_VER || svr.room.ver == 3u, was;
    was = cas_still = (uint8_t)(svr.mo.ver == 1u && (svr.mo.rsv[1] & CAS_STILL_BIT));
#ifdef DINGHY_HOST
    if (getenv("F1BSKIP")) cas_still = 1;        /* (tests/fx_f1b_test.sh: the firmware before F1b, to show the test can fail) */
#endif
    if (!cas_still) {
        for (i = 0; i < MI_NSLOT; i++) {
            if (room && is_.act[i] == CAS_KIND) { cas_still_part(&svr.room.inst[i]); np++; }
            if (is_.oid[i] == CAS_KIND) { cas_still_part(&is_.other[i]); no++; }
        }
        cas_still = 1;
    }
#ifdef DINGHY_HOST
    printf("%6u ms  cascade: %s (places %u, put by %u)\n", fm1_ms, was ? "STILL done before (the save's bit)" : "old stones made STILL, the bit set", (unsigned)np, (unsigned)no);
#endif
    (void)np; (void)no; (void)was;
}
static void save_fill(void)                      /* the save made in svr from the game as it is now; nothing written */
{
    uint32_t i;
    save1_t *v = &sv.v1;
    room_pack();
    dj_pack();
    v->magic = SAVE_MAGIC; v->lang = lang_want; v->look = look_i; v->story = story; v->link = link_id; v->track = juke_track;
    v->take_n = take_n; v->take_bpm = take_bpm; v->tsize1 = (uint8_t)(tsize + 1u);
    for (i = 0; i < TAKE_MAX; i++) { v->take[i][0] = take_ev[i][0]; v->take[i][1] = take_ev[i][1]; }
    for (i = 0; i < 3u; i++) v->best[i] = best[i];
    sv.rsv[0] = (uint8_t)kb_oct; sv.rsv[1] = (uint8_t)(take_snd + 1u);
    svr.jk.ver = 2; svr.jk.rsv[0] = (uint8_t)(take_efx + 1u); svr.jk.rsv[1] = av_help_seen; svr.jk.rsv[2] = 0;   /* (ver 2: sv.fx1[3] is the
                                                    EFFECT's level, F8 stage 0; before, the chorus) */
    svr.tq.ver = 1;                              /* (2026-12-01) the SOUND MIXER's levels in its spare bytes: rsv[0] bit 7 says
                                                    they are there (0 in every save before: the levels from the music room's own
                                                    settings, below), JUKEBOX in its low half; rsv[1] UI SOUNDS and ROCK SOUNDS;
                                                    rsv[2]'s low half MASTER LEVEL */
    svr.tq.rsv[0] = (uint8_t)(0x80u | mxl[MXL_JUKE]); svr.tq.rsv[1] = (uint8_t)(mxl[MXL_UI] | mxl[MXL_ROCK] << 4);
    svr.tq.rsv[2] = (uint8_t)(mxl[MXL_MAIN] | (scene == SC_ROOM ? 0x10u : 0u));   /* (bit 4: Rock is in the music room) */
    for (i = 0; i < TAKE_SND_N * 4u; i++) { if (!(i & 1u)) svr.tq.q[i / 2u] = 0; svr.tq.q[i / 2u] |= (uint8_t)((take_q[i / 4u][i % 4u] & 15u) << (i & 1u ? 4 : 0)); }
    for (i = 0; i < TAKE_MAX; i++) svr.jk.es[i] = take_es[i];
    svr.fx = fxk;                                /* FX's settings (ac_sheet.h) */
    {   /* THE STEPPING STONES (ac_room.h): the path, its length, whether it is what plays */
        uint32_t l, s;
        svr.arr.ver = 2; svr.arr.on = ar.on;   /* (ver 2: THE PATH, a cell a slot | AR_JUMP; 1 was THE STEPPING STONES) */ svr.arr.len = ar.len; svr.arr.rsv = 0;
        for (l = 0; l < 4u; l++) for (s = 0; s < AR_N; s++) svr.arr.st[l][s] = ar.st[l][s];
    }
    sv.play_s = play_s; sv.ear = sy_ear; sv.secrets = cv.secrets; sv.race_cs = race_best_cs;
    for (i = 0; i < 4u; i++) sv.fx1[i] = (uint8_t)(take_fx[i] + 1u);
    for (i = 0; i < JUKE_N * 3u; i++) sv.gh_best[i / 3u][i % 3u] = gh_best[i / 3u][i % 3u];
    for (i = 0; i < JUKE_N; i++) sv.gh_gem[i] = gh_gem[i];
    sv.gh_flags = gh_flags; sv.gh_mode = gh_mode;
    for (i = 0; i < DM_N; i++) sv.duo_best[i] = duo_best[i];
    sv.duo_prog = duo_prog; sv.duo_rsv = (uint8_t)imin(duo_hum / 20, 255);
    for (i = 0; i < 4u; i++) sv.duo_road[i] = duo_road[i];
    for (i = 0; i < DM_N; i++) sv.trio_best[i] = trio_best[i];
    for (i = 0; i < 4u; i++) sv.trio_road[i] = trio_road[i];
    svr.mach = ms; svr.ins = is_;
    mo.ver = 1; svr.mo = mo;                     /* the machines' modes and their bests in ROCK and CRYSTAL (ac_slots.h) */
}
static void save_now(void)
{
    save_fill();
    play_saved_s = play_s;
    pr_save();                                   /* (the profile first, then the mirror and its stamp: svr.prof) */
    svr.mach = ms; svr.ins = is_;
#ifdef DINGHY_HOST
    if (getenv("F1BOLD")) {                      /* (tests/fx_f1b_test.sh: the save as THE CASCADE version 1 and a firmware
                                                    before F1b left it: every stone NOTE 0, RING 3, no bit; 2: put by, its
                                                    place's own instrument standing there. Here, after svr.ins is copied) */
        uint32_t i, k;
        svr.mo.rsv[1] &= (uint8_t)~CAS_STILL_BIT;
        for (i = 0; i < MI_NSLOT; i++) if (svr.ins.act[i] == CAS_KIND) {
            for (k = 0; k < MI_NPART; k++) { svr.room.inst[i].p[k].note = 0; svr.room.inst[i].p[k].qual = 3; svr.room.inst[i].mine[k].qual = 3; }
            if (getenv("F1BOLD")[0] == '2') { svr.ins.other[i] = svr.room.inst[i]; svr.ins.oid[i] = CAS_KIND; svr.ins.act[i] = (uint16_t)i; }
        }
    }
#endif
    settings_save(&svr, sizeof svr);
}
static void save_soon(void) { save_dirty = 1; save_at = fm1_ms + 1500u; }
/* the spare: the save as it was read whole at the start, in a sector of its own (the last blob that is the app's: the
 * least likely to hold another firmware's things). A save erases its sector before it writes (platform.c), so the
 * power going just then leaves no save at all: the next start is from the spare, as the game stood when the FM-1 was
 * last switched on. Written only when it differs, so once a start at most (~50 ms without sound, and there is none
 * yet); compared in the remote's buffer, which nothing uses at a start */
#define SV_SPARE 6u
static uint8_t save_spared;                      /* this start was from the spare */
static void spare_keep(void)
{
    uint32_t i;
    if (blob_load(SV_SPARE, fmr_rxb, sizeof svr) == 0) {
        for (i = 0; i < sizeof svr && fmr_rxb[i] == ((const uint8_t *)&svr)[i]; i++) { }
        if (i == sizeof svr) return;
    }
    blob_save(SV_SPARE, &svr, sizeof svr);
}
/* TELEPORT TO MUSIC ROOM (the settings): Rock drawn up into a beam of light out of wherever he is, a flash, and he comes
   down in one in the middle of the music room. tele_t: ms since it began (0: none); the scene holds still under it */
#define TELE_OUT 900
#define TELE_IN 1100
static int32_t tele_t;
static void tele_start(void)                     /* the beam: from the settings' TELEPORT TO MUSIC ROOM, or GLO held (below) */
{
    tele_t = 1; sy_rumble_want = 0;
    sfx_ex(48, 0, 900, W_SAW, 1800, 300, 200, 0, 0, 66500); sfx(84, 200, 700, W_SINE, 1600, 200, 220); sfx(91, 450, 500, W_SINE, 1400, 100, 220);
}
/* GLO held outside the music room (O23, Ben): after GT_WAIT a popup in the ERASE EVERYTHING box's look counts 3, 2, 1
 * with a bar filling; held through it, the beam to the music room. Let go before GT_WAIT: the settings, as a tap; let
 * go during the count: nothing (it is called off). Not in the music room (GLO held is its quick mix), nor in a loaded
 * machine (its buttons are its own), nor over the settings, a sheet or the profile's pages */
#define GT_WAIT 1000                             /* (Ben, 2026-11-29: half a second less than 1500) */
#define GT_COUNT 2400
static int32_t gt_t;                             /* ms GLO has been held toward it (0: not) */
static uint8_t gt_armed;                         /* GLO went down free (nothing open that it closes) */
static void gt_draw(void)
{
    int32_t a = ts(1, 3), big = ts(4, 5), w = 200, h = gblock_h(w - 20, TR(T_GLO_TELE), a), u = gt_t - GT_WAIT, n = 3 - u * 3 / GT_COUNT, yb, tot;
    char num[2] = {(char)('0' + iclamp(n, 1, 3)), 0};
    tot = 8 + h + 6 + 7 * big + 8 + 9 + 8;
    yb = 120 - tot / 2;
    grect(120 - w / 2, yb, w, tot, th->panel); gbox(120 - w / 2, yb, w, tot, th->caps[0]);
    TCH_AT(120 - w / 2, yb, w, tot, TCH_BTN, BTN_GLO);   /* (touch: the box is GLO, held as it is) */
    gblock(120 - w / 2 + 10, yb + 8, w - 20, TR(T_GLO_TELE), th->text, a, 1);
    gtextc(120, yb + 8 + h + 6, num, (u / 100) & 1 ? th->pad : th->caps[0], big);
    gbox(120 - w / 2 + 16, yb + tot - 17, w - 32, 9, th->mute);
    grect(120 - w / 2 + 18, yb + tot - 15, (w - 36) * imin(u, GT_COUNT) / GT_COUNT, 5, th->caps[0]);
}
static void tele_draw(void)
{
    uint32_t tm = fm1_ms;
    int32_t k, bx = 120, by = 140, f, g;
    if (tele_t < TELE_OUT) {                     /* out: the beam comes down on him, he rises and thins into sparks */
        f = tele_t * 256 / TELE_OUT;
        galpha(f * 170 / 256); grect(vx0(), 0, vx1() - vx0(), AC_H, th->bg);   /* (the whole picture, sides and all) */
        for (k = 0; k < 3; k++) { galpha((60 + k * 50) * imin(256, f * 3) / 256); grect(bx - 26 + k * 9, 0, 52 - k * 18, AC_H, k == 2 ? th->text : th->caps[(tm / 120u + (uint32_t)k) % 5u]); }
        galpha(f < 170 ? 256 : (256 - f) * 3); prock_draw(bx, by - f * f / 700, 600 - f, (int32_t)(tm * 40u), 256);
        for (k = 0; k < 18; k++) {
            int32_t z = (int32_t)((tm / 2u + (uint32_t)k * 97u) % 240u);
            galpha(f * (240 - z) / 240); gdisc(bx - 22 + (int32_t)(ihash((uint32_t)k * 7u) % 44u), by + 30 - z, 1 + k % 2, th->caps[k % 5]);
        }
        if (f > 190) { galpha((f - 190) * 256 / 66); grect(vx0(), 0, vx1() - vx0(), AC_H, AC_RGB(255, 255, 255)); }
        galpha(256);
        return;
    }
    g = (tele_t - TELE_OUT) * 256 / TELE_IN;     /* in: the flash fades, a beam down onto where he is, the sparks gather */
    room_rock_xy(&bx, &by);
    for (k = 0; k < 3; k++) { galpha((60 + k * 50) * (256 - g) / 256); grect(bx - 22 + k * 8, 0, 44 - k * 16, by + 14, k == 2 ? th->text : th->caps[(tm / 120u + (uint32_t)k) % 5u]); }
    for (k = 0; k < 18; k++) {
        int32_t a = k * 3641 + (int32_t)tm * 30, r = 60 * (256 - g) / 256 + 4;
        galpha(imin(256, (256 - g) * 2)); gdisc(bx + (icos(a) * r >> 14), by + (isin(a) * r >> 14), 1 + k % 2, th->caps[k % 5]);
    }
    if (g < 90) { galpha((90 - g) * 256 / 90); grect(vx0(), 0, vx1() - vx0(), AC_H, AC_RGB(255, 255, 255)); }
    galpha(256);
}

static uint8_t live_on;                          /* (O22) MUSIC ROOM LIVE is what plays (below, by juke_change) */
static void live_start(void);
static void to_cave(int fresh)
{
    if (scene == SC_MACH && mc.which == MACH_MM) mm_leave();
    if (scene == SC_ROOM) { room_leave(); save_soon(); }   /* (out of the music room: it is kept as it was left) */
    scene = SC_CAVE;
    rollmus_leave();
    pfx_clear();
    duo_leave();                                 /* (out of the well, if that is where Rock was: the friend is told) */
    cave_enter(fresh);
    mus_solo = 0; mus_demo = 0;                  /* (CRYSTAL ROAD's song or its demo, if one was under way, is over) */
    mz_nudge_clear();                            /* (a machine's touches on the tune stay in the machine) */
    if (live_on) live_start();                   /* (MUSIC ROOM LIVE on: out of the room it goes on being heard) */
    else if (story >= 4) {
        if (juke_track == 0u && av_your_song()) { if (!(ps_adv && av_on)) { ps_stop(); if (ps_start(0)) mus_set(MUS_SONG, 0); } }   /* (YOUR SONG an
                                                    ADVANCED one: it, not the take; already playing: on) */
        else mus_set(MUS_JUKE, juke_track);
    } else mus_set(MUS_OFF, 0);
}
/* into the music room from wherever Rock is: the beam (GLO held, or TELEPORT TO MUSIC ROOM), or waking where he was when
 * the FM-1 went off (below). Behind the room's door the cave is as the story has it: the jukebox mended, the tunnel's
 * end; not yet (2026-12-01, Ben: a new game, GLO held), the Arcave's entrance as after the opening roll, the tunnel
 * still to be mended before the room can be walked to. Kept in the save at once (wake_room) */
static uint8_t wake_room;                        /* the save says Rock was in the music room (its spare byte, tq.rsv[2] bit 4) */
static void room_arrive(void)
{
    if (scene == SC_DISH) { dish_abort(); if (story < 4u) story = 2; }   /* (from the dish mending the jukebox: no song kept, as SA_LEAVE) */
    if (story < 4u) {
        if (story < 1u) story = 1;
        if (story == 3u) story = 2;
        replay = 0; to_cave(1);
    } else {
        to_cave(0);
        cv.x = Q8(CV_TDOOR_X - 34); cv.y = cave_tun_q8(cv.x) - rock_rad(cv.th); cv.vx = cv.vy = 0; cv.drag = 0; cv.g = 1;   /* (out of
                                                    the room again: at its door in the tunnel) */
    }
    dlg.on = 0; sy_rumble_want = 0; wake_room = 0;
    scene = SC_ROOM; room_enter(); save_soon();
#ifdef DINGHY_HOST
    printf("%6u ms  into the music room, the story at %u\n", fm1_ms, (unsigned)story);
#endif
}
static void story_reset(void)
{
    uint32_t i;
    uint8_t keep = cv.secrets;                   /* (starting the story over keeps what was found; wiping the save does not) */
    for (i = 0; i < sizeof cv; i++) ((uint8_t *)&cv)[i] = 0;
    cv.secrets = keep;
    take_fx[0] = 4; take_fx[1] = take_fx[2] = 0; take_fx[TAKE_EL] = 8; take_snd = 0; take_efx = 0; take_vol = TK_VOL_MAX; tk_q_reset();
    for (i = 0; i < TAKE_MAX; i++) take_es[i] = 0;
    story = 0; take_n = 0; juke_track = 0; replay = 0; thanks_due = 0; dlg.on = 0;
    scene = SC_INTRO; intro_reset(); mus_set(MUS_INTRO, 0);
    sy_drone_want = 0; sy_music_want = 256;
    save_soon();
}

/* the settings' last line, PLAY held: the whole save goes, scores, settings and the profile too (the language stays:
 * you are reading it) */
static void save_wipe(void)
{
    uint32_t i;
    pf_reset(); pr_wipe(); bt_set(1); pu.on = PU_OFF; pfx_clear(); tix.on = 0;   /* (as new: Bluetooth on; a new rock, its songs gone) */
    for (i = 0; i < sizeof fxk; i++) fxk.b[i] = 0;   /* (FX as new: fx_init's defaults; unlatched) */
    for (i = 0; i < sizeof ar; i++) ((uint8_t *)&ar)[i] = 0;   /* (no path: the loop plays) */
    fx_unlatch();
#ifdef DINGHY_HOST
    printf("%6u ms  the whole save wiped\n", fm1_ms);
#endif
    best[0] = best[1] = best[2] = 0; cv.secrets = 0; race_best_cs = 0;
    for (i = 0; i < JUKE_N * 3u; i++) gh_best[i / 3u][i % 3u] = 0;
    for (i = 0; i < JUKE_N; i++) gh_gem[i] = 0;
    gh_flags = 0; gh_mode = 0;
    for (i = 0; i < DM_N; i++) duo_best[i] = 0; duo_hum = 0;
    for (i = 0; i < 4u; i++) duo_road[i] = trio_road[i] = 0;
    for (i = 0; i < DM_N; i++) trio_best[i] = 0;
    for (i = 0; i < sizeof ms.rec; i++) ((uint8_t *)ms.rec)[i] = 0;   /* (the loaded machines stay on their ledges; what was kept for them goes) */
    for (i = 0; i < sizeof mo; i++) ((uint8_t *)&mo)[i] = 0;   /* (every machine's mode and its bests in ROCK and CRYSTAL) */
    duo_prog = 0; kb_oct = 0;
    link_id = 0; set_look(0); mn.on = 0; tsize = 1; sy_ear = 0; mxl[0] = mxl[1] = mxl[2] = mxl[3] = 8; mx_apply(); wake_room = 0; play_s = 0; play_ms = 0; sh.on = SH_NONE;
    story_reset();
    banner_show("", TR(T_WIPED), 0);
    sfx(60, 0, 400, W_TRI, 3000, 4, 150); sfx(48, 200, 900, W_TRI, 3000, 4, 150);
}

/* up to a ledge's machine: the one loaded into its slot, or the firmware's own that stands there. CRYSTAL ROAD (loaded
 * or the build's own) always starts on its slowest song, OPAL TIDE */
static void ledge_go(int i)
{
    if (ledge_loaded(i)) { mm_enter(i); mach_enter(MACH_MM); }
#ifndef MM_XIP                                   /* (CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM: the build's own copy, where it
                                                    carries one; on an FM-1 those ledges are empty unless the slot holds them) */
    else if ((MACH_BUILTIN & 1u) != 0u && ledge_which(i) == 0) { mm_enter_twin(i, &mm_machine_road); mach_enter(MACH_MM); }
    else if ((MACH_BUILTIN & 4u) != 0u && ledge_which(i) == 2) { mm_enter_twin(i, &mm_machine_bloom); mach_enter(MACH_MM); }
    else if ((MACH_BUILTIN & 2u) != 0u && ledge_which(i) == 1) { mm_enter_twin(i, &mm_machine_juice); mach_enter(MACH_MM); }   /* (JUICE WORKS too, since M3) */
#endif
    else mach_enter(ledge_which(i));
    if (mach_no() == 0 || mach_claims(MMF_SONG)) { juke_track = 4; mus_set(MUS_JUKE, juke_track); }
}
/* the install lock (docs/MACHINES.md): no ledge holds a working machine and this firmware carries none of its own, so
 * the install page has more to send. No title: FINISHING THE INSTALL, KEEP THE CABLE IN and a slow bar, the link answered
 * as ever (arcave_poll); a machine in, the title by itself. HOME and REC held 5 s: PLAY WITHOUT MACHINES, the title with
 * empty cabinets, so a broken page never leaves an FM-1 unusable (until the next start, while the ledges are empty) */
#define IL_ESC_MS 5000
static int32_t il_held;
static void il_frame(int32_t dt)
{
    uint32_t tm = fm1_ms;
    int32_t a = ts(2, 3);
    ac_leds_begin();
    il_held = BHELD(BTN_HOME) && BHELD(BTN_REC) ? il_held + dt : 0;
    if (!mach_none() || il_held >= IL_ESC_MS) {
        il_on = 0; mus_set(MUS_INTRO, 0);
#ifdef DINGHY_HOST
        printf("%6u ms  install lock: %s\n", fm1_ms, il_held >= IL_ESC_MS ? "PLAY WITHOUT MACHINES" : "a machine is in, the title");
#endif
    }
    grect(0, 0, AC_W, AC_H, th->bg); SIDE_RECT(0, AC_H, th->bg);
    gblock(4, 44, 232, TR(T_IL_WAIT), th->text, a, 1);
    gbox(40, 168, 160, 7, th->rim); grect(41, 169, (int32_t)(tm / 40u % 159u), 5, th->pad);   /* (a slow bar, round and round) */
    if (il_held) { gfit(120, 196, 232, TR(T_IL_ESCAPE), th->caps[0], ts(1, 2)); grect(40, 212, il_held * 160 / IL_ESC_MS, 3, th->caps[0]); }
    ac_present();
    ac_leds_end();
}
static void arcave_init(void)
{
    uint32_t i;
    hat_init();
    tk_q_reset();                                /* (the take's SOUND QUALITIES as each SOUND always was, until a save says) */
    lang_boot();                                 /* (the language place: its pack, before the save asks for a language) */
    room_sv = &svr.room;
    int have = settings_load(&svr, sizeof svr) == 0;
    save_spared = 0;
    if (have) spare_keep();
    if (!have) {                                 /* a save from before the machines had modes (shorter): all of it, PEBBLE everywhere */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), mo)) == 0;
    }
    if (!have) {                                 /* a save from before the SOUND QUALITIES (shorter still): all of it, each SOUND as it was */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), tq)) == 0;
    }
    if (!have) {                                 /* a save from before the take's notes had SOUNDs (shorter): each in the SOUND kept */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), jk)) == 0;
    }
    if (!have) {                                 /* a save from before THE STEPPING STONES (shorter): all of it, no path */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), arr)) == 0;
    }
    if (!have) {                                 /* a save from before FX latched (shorter): all of it, FX as it was (fx_init) */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), fx)) == 0;
    }
    if (!have) {                                 /* a save from before the room's places had slots (shorter): all of it, the four instruments as ever */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), ins)) == 0;
    }
    if (!have) {                                 /* a save from before the ledges' slots (shorter): all of it, the three machines as ever */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), mach)) == 0;
    }
    if (!have) {                                 /* a save from before the profile (shorter): all of it, no name, no tickets */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&svr, __builtin_offsetof(__typeof__(svr), prof)) == 0;
    }
    if (!have) {                                 /* a save from before the music room (shorter): all of it, the room as new */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = settings_load(&sv, sizeof sv) == 0;
    }
    if (!have) {                                 /* a save of an early 0.20 (shorter): all of it, nothing played by three */
        for (i = 0; i < sizeof sv; i++) ((uint8_t *)&sv)[i] = 0;
        have = settings_load(&sv, SAVE5_SIZE) == 0;
    }
    if (!have) {                                 /* a save of 0.19 (shorter): all of it, TWIN ROAD's other songs unplayed */
        for (i = 0; i < sizeof sv; i++) ((uint8_t *)&sv)[i] = 0;
        have = settings_load(&sv, SAVE4_SIZE) == 0;
    }
    if (!have) {                                 /* a save from before UNDERSONG (shorter): all of it, the well untouched */
        for (i = 0; i < sizeof sv; i++) ((uint8_t *)&sv)[i] = 0;
        have = settings_load(&sv, sizeof(save3_t)) == 0;
    }
    if (!have) {                                 /* a save from before CRYSTAL ROAD (shorter): all of it, its scores at nothing */
        for (i = 0; i < sizeof sv; i++) ((uint8_t *)&sv)[i] = 0;
        have = settings_load(&sv, sizeof(save2_t)) == 0;
    }
    if (!have) {                                 /* a save from 0.1 or 0.2 (shorter still): its story, with the new things at their start */
        for (i = 0; i < sizeof sv; i++) ((uint8_t *)&sv)[i] = 0;
        have = settings_load(&sv.v1, sizeof sv.v1) == 0;
    }
    if (!have) {                                 /* no save of any version that reads: the spare, if there is one */
        for (i = 0; i < sizeof svr; i++) ((uint8_t *)&svr)[i] = 0;
        have = blob_load(SV_SPARE, &svr, sizeof svr) == 0;
        save_spared = (uint8_t)(have && sv.v1.magic == SAVE_MAGIC);
    }
    if (have && sv.v1.magic == SAVE_MAGIC) {
        const save1_t *v = &sv.v1;
        set_lang(v->lang); set_look(v->look); story = v->story > 4u ? 0u : v->story; link_id = v->link % 5u; juke_track = v->track % JUKE_N;
        take_bpm = v->take_bpm ? v->take_bpm : 90u;
        tsize = v->tsize1 >= 1u && v->tsize1 <= 3u ? (uint8_t)(v->tsize1 - 1u) : 1u;
        for (i = 0; i < TAKE_MAX; i++) { take_ev[i][0] = tk_sane(v->take[i][0]); take_ev[i][1] = (uint8_t)((v->take[i][1] & 0xE0u) | (v->take[i][1] & 31u) % AC_NKEY); }   /* (the key, and how long it was held) */
        take_n = v->take_n > TAKE_MAX ? 0u : v->take_n;
        for (i = 0; i < 3u; i++) best[i] = v->best[i];
        kb_oct = (int8_t)iclamp((int8_t)sv.rsv[0], KB_LO, KB_HI);
        fxk = svr.fx;                            /* (all 0 from a save before it: fx_init sets the defaults) */
        if (svr.arr.ver == 2u && svr.arr.len <= AR_N) {   /* THE PATH (ver 1, THE STEPPING STONES of the old loop's bars, or none: no path) */
            uint32_t l, s;
            ar.on = (uint8_t)(svr.arr.on ? 1u : 0u); ar.len = svr.arr.len;
            for (l = 0; l < 4u; l++) for (s = 0; s < AR_N; s++) ar.st[l][s] = (uint8_t)((svr.arr.st[l][s] & 7u) <= 4u ? svr.arr.st[l][s] & (7u | AR_JUMP) : 0u);
            if (!ar.len) ar.on = 0;
            if (ar.on) lch_path_start();
        } else { ar.on = 0; ar.len = 0; }
        play_s = play_saved_s = sv.play_s; sy_ear = sv.ear ? 1u : 0u; cv.secrets = sv.secrets & 14u; race_best_cs = sv.race_cs;
        for (i = 0; i < 4u; i++) if (sv.fx1[i]) take_fx[i] = (uint8_t)imin(sv.fx1[i] - 1, TAKE_FX_MAX);
        take_snd = (uint8_t)(sv.rsv[1] && sv.rsv[1] <= TAKE_SND_N ? sv.rsv[1] - 1u : 0u);
        for (i = 0; i < TAKE_MAX; i++) take_es[i] = svr.jk.ver ? tk_es(tk_es_snd(svr.jk.es[i]), tk_es_vol(svr.jk.es[i])) : take_snd;   /* (a VOLUME
                                                    from 2026-12-01; before, every note full) */
        tk_q_reset();
        if (svr.tq.rsv[0] & 0x80u) {             /* the SOUND MIXER's levels (2026-12-01) */
            mxl[MXL_JUKE] = (uint8_t)imin(svr.tq.rsv[0] & 15u, 8); mxl[MXL_UI] = (uint8_t)imin(svr.tq.rsv[1] & 15u, 8);
            mxl[MXL_ROCK] = (uint8_t)imin(svr.tq.rsv[1] >> 4, 8); mxl[MXL_MAIN] = (uint8_t)imin(svr.tq.rsv[2] & 15u, 8);
        } else {                                 /* (a save from before it: everything full, but what the music room's own
                                                    settings had turned down, ROCK'S SOUNDS SOFT or OFF, UI SOUNDS OFF, as they
                                                    were, now everywhere) */
            uint32_t m8 = svr.room.ver == ROOM_VER ? svr.room.mixer[8] : 0u, rk = imin(m8 & 3u, 2);
            mxl[MXL_JUKE] = mxl[MXL_MAIN] = 8; mxl[MXL_UI] = (uint8_t)(m8 >> 7 ? 0 : 8); mxl[MXL_ROCK] = (uint8_t)(rk == 2u ? 0 : rk == 1u ? 5 : 8);
        }
        mx_apply();
        wake_room = (uint8_t)((svr.tq.rsv[0] & 0x80u) && (svr.tq.rsv[2] & 0x10u));   /* (2026-12-01, Ben: off in the music room, on in it) */
        if (svr.tq.ver == 1u) for (i = 0; i < TAKE_SND_N * 4u; i++) take_q[i / 4u][i % 4u] = (uint8_t)imin(svr.tq.q[i / 2u] >> (i & 1u ? 4 : 0) & 15u, 8);
        take_efx = (uint8_t)(svr.jk.rsv[0] && svr.jk.rsv[0] <= EF_N ? svr.jk.rsv[0] - 1u : 0u);
        av_help_seen = (uint8_t)(svr.jk.rsv[1] & 1u);   /* (F8 stage 8: the advanced dish's cards seen; 0 in older saves) */
        if (svr.jk.ver < 2u) take_old_chorus(sv.fx1[3] ? (uint32_t)imin(sv.fx1[3] - 1, TAKE_FX_MAX) : 0u);   /* (a save from
                                                    before the EFFECT's level: its fourth knob was the chorus) */
        for (i = 0; i < JUKE_N * 3u; i++) gh_best[i / 3u][i % 3u] = sv.gh_best[i / 3u][i % 3u];
        for (i = 0; i < JUKE_N; i++) gh_gem[i] = sv.gh_gem[i] & 63u;
        gh_flags = sv.gh_flags & 1u; gh_mode = (uint8_t)(sv.gh_mode % 3u);
        if (!(gh_flags & 1u)) gh_mode = 0;
        for (i = 0; i < DM_N; i++) duo_best[i] = sv.duo_best[i];
        for (i = 0; i < 4u; i++) duo_road[i] = sv.duo_road[i];
        for (i = 0; i < DM_N; i++) trio_best[i] = sv.trio_best[i];
        for (i = 0; i < 4u; i++) trio_road[i] = sv.trio_road[i];
        duo_prog = sv.duo_prog > 4u ? 0u : sv.duo_prog; duo_hum = (uint16_t)(sv.duo_rsv * 20u);
        if (story == 3u) story = 2u;             /* the light was back but no song yet: the rings again (they are quick) */
    }
    pf = svr.prof; pf_check();                   /* (no profile in the save: a new one) */
    pr_said = pr_boot();                         /* the rock from its own place (the first time: moved there from the save) */
    ms = svr.mach;                               /* the ledges' slots (none in the save: the three machines, as ever) */
    mo = svr.mo; mo_sane(gh_flags & 1u);         /* the machines' modes (none in the save, or ROCK and CRYSTAL not open: PEBBLE) */
    is_ = svr.ins;                               /* the room's places' (none: the four instruments, as ever) */
    dj_unpack();                                 /* DOUBLE JUMP: unlocked, seen, the machines played toward it */
    cas_still_once();                            /* (F1b) THE CASCADE's version-1 stones STILL, once */
#ifdef AC_TEST_DJ                                /* (tests, DJ=1: DOUBLE JUMP unlocked and seen; 2: unlocked, its cutscene due) */
    dj.flags = AC_TEST_DJ == 1 ? 3u : 1u; dj.have = AC_TEST_DJ == 1;
#endif
#ifdef AC_TEST_LANG
    set_lang(AC_TEST_LANG);                      /* (tests: start in that language, TLANG=n tests/run_arcave.sh) */
#endif
    lang_boot_card();                            /* (the save's language not here: the languages card on the title) */
    (void)bank_runs(); bank_mark(0);             /* (was the FM-1 inside something loaded when it last restarted? Not in it now) */
#if defined AC_TEST_MOD && !defined AC_TEST_MODAT
    mb_test_load();
#endif
#ifdef AC_TEST_INS
    ib_test_load();
#endif
    mb_check_all();
#if defined AC_TEST_MOD && !defined AC_TEST_MODAT
    ms.slot[AC_TEST_MOD - 1] |= MS_LOADED;
#endif
#ifdef AC_TEST_INS
    is_.slot[AC_TEST_INS - 1] = MS_LOADED;
#endif
    rm.on = 0;                                   /* (the room is read out of this save when it is next walked into) */
    room_kit();                                  /* what stands in its four places */
#ifdef AC_TEST_TICKETS                           /* (tests) tickets in the pocket */
    pf.tickets = AC_TEST_TICKETS;
#endif
#ifdef AC_TEST_DONE                              /* (tests) rounds already finished: a bit a machine */
    pf.mach_done = AC_TEST_DONE;
#endif
#ifdef AC_TEST_WEAR                              /* (tests) everything owned; a stone, a hat, a face and a trail on; each key colour in its own things */
    {
        static const uint8_t Z[4][4] = {{1, 1, 1, 1}, {7, 4, 2, 3}, {3, 5, 5, 5}, {6, 7, 6, 6}};
        for (i = 0; i < sizeof pf.own; i++) pf.own[i] = 255;
        pf.eq[0] = 2; pf.eq[1] = 10; pf.eq[2] = 7; pf.eq[3] = AC_TEST_WEAR;
        for (i = 0; i < 16u; i++) pf.zone[i / 4u][i % 4u] = Z[i / 4u][i % 4u];
    }
#endif
    bt_set((pf.flags & PF_BT) != 0);
#ifdef AC_TEST_TSIZE                             /* (tests) the text size: 0 small, 1 medium, 2 large */
    tsize = AC_TEST_TSIZE;
#endif
#ifdef AC_TEST_BIG                               /* (tests) as on the browser emulator's BIG SCREEN: the text a size smaller */
    tsize_down = 1;
#endif
#ifdef AC_TEST_STORY                             /* (tests) start further on in the story */
    story = AC_TEST_STORY;
    if (story >= 4u) { take_n = 3; take_ev[0][0] = 0; take_ev[0][1] = 5; take_ev[1][0] = 8; take_ev[1][1] = 12; take_ev[2][0] = 20; take_ev[2][1] = 9; take_es[0] = take_es[1] = take_es[2] = take_snd; }
#endif
#ifdef AC_TEST_JUKESONG                          /* (tests) that song kept as YOUR SONG already, as after an earlier keep */
    pr_juke_keep();
#endif
    scene = SC_INTRO;
    intro_reset();
    il_on = (uint8_t)mach_none();                /* (no machine anywhere: the install lock, above, before the title) */
    mus_set(il_on ? MUS_OFF : MUS_INTRO, 0);
#ifdef DINGHY_HOST
    if (il_on) printf("%6u ms  install lock: no ledge has a machine, FINISHING THE INSTALL\n", fm1_ms);
#endif
    fb_all = 1;
    if (save_spared) { banner_show("", TR(T_SPARE), 0); save_soon(); }   /* (said, and written where the save belongs) */
    else if (pr_said >= 0) banner_show("", TR(pr_said), 0);
#if defined AC_TEST_SCENE && !defined AC_TEST_X  /* (tests) where scene 9 puts Rock, unless AT=X,Y says */
#define AC_TEST_X CV_MACH[1][0]                 /* (on ledge 2, by its machine) */
#define AC_TEST_Y (CV_L2_Y - 14)
#endif
#ifdef AC_TEST_SCENE                             /* (tests) straight to a scene: 1 the rings, 2 the dish, 3-5 a machine */
    if (AC_TEST_SCENE == 1) { scene = SC_LAMP; lamp_reset(); }
    else if (AC_TEST_SCENE == 2) { scene = SC_DISH; dish_reset(story >= 4u); }
    else if (AC_TEST_SCENE == 12) { scene = SC_CARDS; cards_open(); }   /* (12: NORMAL or ADVANCED; 13: the advanced dish, empty;
                                                    14: the advanced dish from YOUR SONG) */
    else if (AC_TEST_SCENE == 13 || AC_TEST_SCENE == 14) { scene = SC_ADV; adv_open(AC_TEST_SCENE == 14); }
    else if (AC_TEST_SCENE == 6) intro_outside();                    /* (6: out of the upper door: the opening course) */
    else if (AC_TEST_SCENE == 8) {               /* (8: on the course, up on the ledge behind the start) */
        G.phase = IP_PLAY; G.t = 0; G.eyes = 256; G.turned = 1;
        G.r.x = Q8(CO_WALLX - 4); G.r.y = Q8(CO_LEDGE) - rock_rad(0); G.cam_y = G.r.y - Q8(130);
    }
    else if (AC_TEST_SCENE == 9) {               /* (9: in the cave at AC_TEST_X, AC_TEST_Y: run_arcave.sh AT=x,y) */
        scene = SC_CAVE; cave_enter(1); cv.met = 1; cv.x = Q8(AC_TEST_X); cv.y = Q8(AC_TEST_Y);
        cv.camx = cv.x - Q8(120); cv.camy = cv.y - Q8(176);
#ifdef AC_TEST_NOSONG                            /* (NOSONG=1: no song, as the cave before the jukebox is mended) */
        mus_set(MUS_OFF, 0);
#endif
    }
    else if (AC_TEST_SCENE == 7) { scene = SC_CAVE; cave_enter(1); cv.x = Q8(CV_DOOR_X + 62); cv.y = Q8(181); }   /* (7: in the room by the door) */
    else if (AC_TEST_SCENE == 10) { scene = SC_DUO; mus_set(MUS_JUKE, 1); duo_enter(); }
    else if (AC_TEST_SCENE == 11) { scene = SC_ROOM; cave_enter(1); room_enter(); }   /* (11: in the music room) */   /* (10: down the well, UNDERSONG) */
    else { scene = SC_MACH; mus_set(MUS_JUKE, 2); ledge_go(AC_TEST_SCENE - 3); }
#ifdef DINGHY_HOST
    if (getenv("ADVROUND")) av_round_test();     /* (tests: YOUR SONG, an ADVANCED one, read and written again) */
#endif
#endif
}

/* the remote (ac_remote.h): a page in a browser plays the game with this FM-1 as its controller. Its own game is set
 * aside; afterwards it starts again as after a power-on, from the save in its flash: the one the page sent back, or the
 * one it had. Ben, 2026-11-30: "It's ok if some seconds are lost. I'd rather everything is left as it is when a Bluetooth
 * link starts specifically for using it as a controller." So the save goes to the page made in RAM, and nothing (the save,
 * the rock's place) is written as the link starts: a page using this FM-1 only as its controller leaves its flash as it
 * was; a page playing its save writes it back as it always did. What had not been saved yet (a few seconds' time played,
 * a change made in the last second and a half) is lost if the page never sends a save back */
static void fmr_game_enter(void)
{
    if (scene == SC_ROOM) room_leave();
    if (du.on) duo_leave();
    save_dirty = 0; save_fill();
    mm_let_all("a page plays with this FM-1");
    mus_set(MUS_OFF, 0); mus_solo = 0; mus_demo = 0;
    sy_drone_want = 0; sy_rumble_want = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  remote: a page plays with this FM-1 (%u bytes of save sent)\n", fm1_ms, (unsigned)sizeof svr);
#endif
    fmr_start(&svr, sizeof svr);
}
static void fmr_game_leave(void)
{
    uint32_t i;
    fmr.on = 0;
    for (i = 0; i < sizeof cv; i++) ((uint8_t *)&cv)[i] = 0;
    dlg.on = 0; mn.on = 0; sh.on = SH_NONE; pu.on = PU_OFF; tix.on = 0; banner.on = 0; pfx_clear();
    replay = 0; thanks_due = 0; glo_used = 0; was_paused = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  remote: the page is gone; the game again, from the save\n", fm1_ms);
#endif
    arcave_init();
}
static int fmr_game_keep(const uint8_t *p, uint32_t n)
{
    if (n != sizeof svr) return 2;               /* (another version's save: this FM-1 needs the page's version) */
    if (((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24) != SAVE_MAGIC) return 3;
    pr_keep((prof_save_t *)(uintptr_t)(p + __builtin_offsetof(__typeof__(svr), prof)), p[4], p[11],
            (uint32_t)p[__builtin_offsetof(save_t, play_s)] | (uint32_t)p[__builtin_offsetof(save_t, play_s) + 1] << 8 |
            (uint32_t)p[__builtin_offsetof(save_t, play_s) + 2] << 16 | (uint32_t)p[__builtin_offsetof(save_t, play_s) + 3] << 24);   /* (the rock as played there, into
                                                    the profile; its mirror's stamp made the profile's: p is the remote's buffer) */
    return settings_save(p, n) == 0 ? 1 : 3;
}

#ifdef FMV_TELLS
/* (a page's game) for the screen of the FM-1 it is played with (ac_fmv.h): the name of the place come to, where it has
 * one; tickets paid out; and once a frame the clock and what waits to be said */
static void fmv_tell_place(void)
{
    if (scene == SC_ROOM) fmv_say(FMW_PLACE, "", TR(T_MR_NAME));
    else if (scene == SC_DISH) fmv_say(FMW_PLACE, "", TR(T_MIX_JUKE));
    else if (scene == SC_DUO) fmv_say(FMW_PLACE, "", "UNDERSONG");
    else if (scene == SC_MACH && mc.which == MACH_MM && mm_cur()) fmv_say(FMW_PLACE, "", mm_cur()->name);
}
static void fmv_frame(void)
{
    static uint8_t tix_was;
    if (tix.on && !tix_was) {
        char b[6]; int n = 0, v = tix.n;
        b[n++] = '+';
        if (v >= 10) b[n++] = (char)('0' + v / 10 % 10);
        b[n++] = (char)('0' + v % 10); b[n] = 0;
        fmv_say(FMW_GOOD, TR(T_TICKETS), b);
    }
    tix_was = tix.on;
    fmv_tick(scene);
}
#endif
static int lang_tip_up(void) { return scene == SC_INTRO && G.phase == IP_WIDE && G.t < 1800; }
/* ---- MUSIC ROOM LIVE (O22, Ben: "the live audio as it's being played in the music room"): the last of the jukebox's
 * list, in the cave only. The room plays on out here as it does in there: its loop, its instruments tending
 * themselves, and the friends linked to it (it joins them as it does on coming in); the jukebox's tune is off. It ends
 * on leaving the cave for anywhere but the room (whose door it simply goes on through), or at ALGORITHM */
static void live_start(void)
{
    if (!rm.on) room_unpack();
    rm.ptq8 = 0; rm.acc = 0; rm_gain = 256; rm_own = 0;
    if (!tr_follow) tr_bpm_q8 = (uint32_t)rm.bpm << 8;
    room_echo_set();
    if (!rn.on) rn_enter();
    live_on = 1;
#ifdef DINGHY_HOST
    rm_heard = 0;
#endif
}
static void live_stop(void)
{
    if (!live_on) return;
    live_on = 0;
    if (scene != SC_ROOM) room_leave();
#ifdef DINGHY_HOST
    printf("%6u ms  MUSIC ROOM LIVE over: %u of the room's sounds heard out here\n", fm1_ms, (unsigned)rm_heard);
#endif
}
static void live_frame(int32_t dt)
{
    if (!live_on || scene == SC_ROOM) return;
    if (scene != SC_CAVE) {                      /* (out of the cave: the place's own music; a machine: the jukebox's tune again) */
        live_stop();
        if (scene == SC_MACH) mus_set(MUS_JUKE, juke_track);
        return;
    }
    if (!tr_follow) tr_bpm_q8 = (uint32_t)rm.bpm << 8;
    rn_frame(dt);
    rm_frame(dt);
}
/* ---- the tunnel (O22, Ben: "As you move close to the music room door in the tunnel the audio from the jukebox starts
 * to transition to the music room's audio"): over the last TUN_FADE px before the door the jukebox's tune goes down
 * and the room comes up, the room on its own clock (the tune keeps the shared one), until at the door it is the room */
#define TUN_FADE 240                             /* (from the tunnel's mouth, the cave's right edge, to the door) */
static int32_t tun_f;                            /* 0: the jukebox alone .. 256: the room alone */
static void tunnel_frame(int32_t dt)
{
    int32_t f = 0, was = tun_f;
    if (scene == SC_CAVE && story >= 4 && !live_on && !tele_t) {
        int32_t d = CV_TDOOR_X - (cv.x >> 8);
        f = iclamp((TUN_FADE - d) * 256 / (TUN_FADE - 40), 0, 256);
    }
    tun_f = f;
    if (f > 0) {
        if (!was) {                              /* (coming into it: the room from where its own clock starts) */
            if (!rm.on) room_unpack();
            rm.ptq8 = 0; rm.acc = 0; rm_own = 1; rm_own_q8 = tr_now_q8();
        }
        rm_gain = f; rm_own = 1;
        sy_music_want = 256 - f;
        rm_frame(dt);
    } else if (was) { sy_music_want = 256; rm_gain = 256; rm_own = 0; }
#ifdef DINGHY_HOST
    if (f / 64 != was / 64) printf("%6u ms  tunnel: the room %d/256, the jukebox %d/256\n", fm1_ms, (int)f, (int)(256 - f));
#endif
}
static void juke_change(int32_t d)
{
    if (story < 4) {
        if (algo_quiet <= 0) { banner_show("", TR(T_JUKE_BROKEN), 0); sfx_ex(41, 0, 240, W_SAW, 2200, 2, 160, 0, 0, 65250); algo_quiet = 900; }
        return;
    }
    {   /* the list (F3c, Ben: "Drop YOUR SONG from the jukebox list"): YOUR SONG (the take: track 0, played over the
         * jukebox's own tune; there once a song is kept, which the mending's first song is), the five tunes, then out of
         * the machines the MUSIC ROOM LOOP once one is kept (ac_profrec.h). A YOUR SONG another firmware made, which the
         * take cannot be, plays as it is in the take's place */
        int32_t n = JUKE_N + (scene == SC_MACH ? 0 : scene == SC_CAVE ? 2 : 1), k;   /* (+ the MUSIC ROOM LOOP; in the cave + LIVE) */
        int32_t v = live_on ? JUKE_N + 1 : mus_mode == MUS_SONG && ps_which ? (ps_which == 1u ? 0 : JUKE_N) : juke_track;
        for (k = 0; k < n; k++) {
            v = (v + n + (d > 0 ? 1 : -1)) % n;
            if (v == 0 && !pr_juke_there()) continue;
            if (v == JUKE_N && !pr_song_get(1u, 0)) continue;
            break;
        }
        if (v == JUKE_N + 1) {                   /* MUSIC ROOM LIVE */
            ps_stop(); mus_set(MUS_OFF, 0); sy_music_want = 256;
            live_start();
            banner_show(TR(T_NOWPLAYING), TR(T_SONG_LIVE), 1);
#ifdef DINGHY_HOST
            printf("%6u ms  jukebox: MUSIC ROOM LIVE\n", fm1_ms);
#endif
            snd_ui(84);
            return;
        }
        live_stop();
        if ((v >= JUKE_N || (v == 0 && pr_juke_alien())) && ps_start(v >= JUKE_N ? 1u : 0u)) {
            uint32_t s_ = v >= JUKE_N ? 1u : 0u;
            mus_set(MUS_SONG, s_);
            banner_show(TR(T_NOWPLAYING), ps_name(s_), 1);
            if (ps_newer(s_)) banner.c = TR(T_JK_NEWER);   /* (F8 stage 0: a song it keeps but cannot play says so) */
#ifdef DINGHY_HOST
            printf("%6u ms  jukebox: %s (as it is)%s\n", fm1_ms, s_ ? "MUSIC ROOM LOOP" : "YOUR SONG", banner.c[0] ? ": MADE WITH A NEWER FM-ARCAVE" : "");
#endif
            snd_ui(84);
            return;
        }
        if (v >= JUKE_N) v = 0;
        juke_track = (uint8_t)v;
    }
    ps_stop();
    mus_set(MUS_JUKE, juke_track);
    if (!(scene == SC_MACH && (mach_no() == 0 || mach_claims(MMF_SONG))))   /* (CRYSTAL ROAD's card shows the song itself) */
        banner_show(TR(T_NOWPLAYING), juke_track ? SONGS[juke_track].name : TR(T_SONG_JUKE), 1);
#ifdef DINGHY_HOST
    printf("%6u ms  jukebox: track %u (%s)\n", fm1_ms, (unsigned)juke_track, juke_track ? SONGS[juke_track].name : "YOUR SONG");
#endif
    snd_ui(84);
    save_soon();
}

/* OCT- or OCT+ where they are the keys' octave: a step, the middle key sung there in its voice; at either end a dull
   blip. Either way the quarter of the keys for the octave glows a moment (arcave_frame) */
#define KB_GLOW 700u
static uint32_t kb_until;
static void kb_step(int d)
{
    int o = iclamp(kb_oct + d, KB_LO, KB_HI);
    kb_until = fm1_ms + KB_GLOW;
    if (o == kb_oct) { snd_ui(60); return; }
    kb_oct = (int8_t)o; save_soon();
    pf_key_voice(13, key_play(13) + kb_sh());
#ifdef DINGHY_HOST
    printf("%6u ms  the keys' octave %d\n", fm1_ms, o);
#endif
}

/* every pass of the main loop (and while the screen is being sent): the link wants its messages read promptly */
static void arcave_poll(void) { if (ac_started) { link_poll(); duo_poll(); rn_poll(); fmr_poll(); } }

#ifdef AC_TEST_MZ
/* tests/mz_test.sh (ac_mz.h; MZ=1, the host only): the tune touched and watched. What is done is read from the
   environment, so one build serves every run.
   NUDGE=1..7: that nudge (MZN_BASS + n - 1) leaned on once, fully, at 3 s; 8: all seven at once; 9: all seven leaned on
   again every frame from 3 s to 9 s (a player mashing everything); 10: the same without MZN_HUSH (the loudest the
   nudges can make the tune). Each level's rise and its fall back to nothing are said, with how many notes the nudges
   have added; a note added while nothing is leaned on is said too (never).
   TAP=1: the tap's hits are said where they are stamped (mz_hit); here the tune's place at each new bar, and what a
   reader sees of the kick in the first seconds */
static void ac_test_mz(uint32_t now)
{
    static uint8_t did, was[MZN_N], any, up;
    static uint32_t base, bar = 99;
    static int nudge;
    uint32_t k, on = 0, p = mz_pos();
    if (!up) { up = 1; nudge = getenv("NUDGE") ? atoi(getenv("NUDGE")) : 0; mz_test_tap = getenv("TAP") != 0; }
    if (nudge && now >= 3000u && (!did || (nudge >= 9 && now < 9000u))) {
        for (k = 0; k < MZN_N; k++)
            if ((nudge >= 8 && !(nudge == 10 && k == MZN_HUSH)) || k + 1u == (uint32_t)nudge) mz_nudge((int)k, nudge >= 9 ? 60 : 255);
        if (!did) printf("%6u ms  nudge test %d: leaned on (tune %u)\n", now, nudge, (unsigned)mus_track);
        did = 1;
    }
    for (k = 0; k < MZN_N; k++) {
        uint32_t l = mz_lv[k];
        if (l && !was[k]) printf("%6u ms  nudge %u up (level %u)\n", now, (unsigned)k + 1u, (unsigned)l);
        if (!l && was[k]) printf("%6u ms  nudge %u back to nothing\n", now, (unsigned)k + 1u);
        was[k] = (uint8_t)l; on |= l | mz_ask[k];
    }
    if (on) any = 1;
    else if (any) { any = 0; base = mz_added; printf("%6u ms  nudges: all back to nothing, %u notes added\n", now, (unsigned)mz_added); }
    else if (mz_added != base) { base = mz_added; printf("%6u ms  nudges: a note added with nothing leaned on\n", now); }
    if (!mz_test_tap) return;
    if (MZ_LIVE(p) && MZ_BAR(p) != bar) {
        bar = MZ_BAR(p);
        printf("%6u ms  tap place: bar %u chord %u rest %u tune %u root %u\n", now, (unsigned)bar, (unsigned)MZ_CHORD(p), (unsigned)MZ_REST(p), (unsigned)MZ_TRACK(p), (unsigned)MZ_ROOT(p));
    }
    if (!MZ_LIVE(p) && bar != 99u) { bar = 99; printf("%6u ms  tap: no tune (kick env %d, age %d)\n", now, (int)mz_env(MZ_KICK, 48), (int)mz_age(MZ_KICK)); }
    if (now < 6000u) printf("%6u ms  tap read: kick env %d age %d, beat %d, lead height %d\n", now, (int)mz_env(MZ_KICK, 48), (int)mz_age(MZ_KICK), (int)mz_beat(48), (int)mz_height(MZ_LEAD));
}
#endif

#ifdef AC_TEST_MVWAVES
/* (tests/mutable_waves.py, docs/MUTABLE.md) each pitched wave held 1 s, A3, 1.5 s apart from 1 s, as a note of the
   music room's (sy_who), over the title left alone: AC_TEST_MVWAVES 0 through FM-ARCAVE's own sound, 1 through MUTABLE
   (AUTO), m + 1 through MUTABLE VOICE m. Then the same at A5 and at A1. The same run with no notes (MVWAVES unset) is
   the difference */
static void ac_test_mvwaves(uint32_t now)
{
    static const uint8_t W[] = {W_SINE, W_TRI, W_SQUARE, W_SAW, W_FM, W_PD, W_SYNC, W_RING, W_FOLD, W_SUB, W_STRING, W_PIPE,
                                W_VOICE, W_SWARM};
    static const int8_t NOTE[3] = {57, 81, 33};
    static uint32_t step, h;
    const uint32_t nw = sizeof W, n = (now - 1000u) / 750u;
    if (now < 1000u || step >= 2u * nw * 3u || n < step) return;
    if (!step) {
        if (AC_TEST_MVWAVES && sy_mv_on()) { sy_eng = 1; sy_eng_voice = (uint8_t)(AC_TEST_MVWAVES - 1); }
        printf("%6u ms  mvwaves: engine %s, voice %s\n", fm1_ms, sy_eng ? "MUTABLE" : "ARCAVE", sy_eng_voice ? mv_name(sy_eng_voice) : "AUTO");
    }
    if (step & 1u) { sfx_release(h); h = 0; }
    else {
        uint32_t k = step / 2u % nw, oc = step / 2u / nw;
        sfx_tone(110, 110, 0, 0);
        sy_who = 5;                              /* (a note of the room's, but none of its own four's: AUTO by its wave) */
#ifdef AC_TEST_MVTIMED
        sfx_fx(NOTE[oc], 0, 1000, W[k], 9000, 3, 0, 0, 0, 0, 0, 0); h = 0;   /* (a note of 1 s, not held) */
#else
        h = sfx_hold(NOTE[oc], W[k], 9000, 3, 50, 255, 60, 0, 0, 0, 0, 0);
#endif
        sy_who = 0;
        printf("%6u ms  mvwaves: wave %u note %d\n", fm1_ms, (unsigned)W[k], NOTE[oc]);
    }
    step++;
}
#endif

#ifdef AC_TEST_HOLD
/* tests/hold_test.sh: held notes, played over whatever the game sounds (the test takes the difference with a run
   without them). 1: a chord held 1-4 s through a burst of 30 notes at 2 s (more than there are voices: the chord must
   stay), and a note let go before it could start (it rings out as an ordinary note). 2: 22 loud saws held 1-3 s (the
   limiter must keep them under the clip). 3: movement (sfx_move), one held note at a time, each 1.5 s from 1, 3, 5, 7
   and 9 s: vibrato, tremolo, a square's width, a filter's cutoff, and a vibrato that waits 0.6 s. 4: the waves with a
   TONE (tests/wave_test.sh). 5: the song's eight SOUNDs, a note each (the same). 6: the song's EFFECTs (tests/efx_test.sh; step 6's four too). 7: step 5's waves (tests/wave_test.sh). 8: the EFFECT's
   level (tests/efx_test.sh) */
static void ac_test_hold(uint32_t now)
{
    static uint32_t step, h[SY_NV];
    uint32_t i;
    if (AC_TEST_HOLD == 12) {                    /* (2026-12-01, tests/dishq_level.py) the dish's VOLUME and SOUND QUALITIES: from
                                                    1 s, 1.5 s apart, a note (A3, as the dish plays it, take_voice_s, the song's
                                                    effects at nothing) in each SOUND at full and at VOLUME 0; then for each SOUND
                                                    each of its four qualities at 0, at its default and at 8, the others at theirs */
        uint32_t n = (now - 1000u) / 1500u, s, q, v, es;
        if (now < 1000u || n < step) return;
        take_fx[0] = take_fx[1] = take_fx[2] = take_fx[3] = 0;
        tk_q_reset();
        if (n < TAKE_SND_N * 2u) {
            s = n / 2u; v = n & 1u ? 0u : TK_VOL_MAX;
            printf("%6u ms  test: sound %s volume %u\n", fm1_ms, TK_SND_NAME[s], (unsigned)v);
            take_voice_s(57, 0, 0, tk_es(s, v));
        } else if (n < TAKE_SND_N * 2u + TAKE_SND_N * 12u) {
            n -= TAKE_SND_N * 2u; s = n / 12u; q = n % 12u / 3u; v = n % 3u == 0u ? 0u : n % 3u == 1u ? tk_qdef(s, q) : 8u;
            take_q[s][q] = (uint8_t)v; es = tk_es(s, TK_VOL_MAX);
            printf("%6u ms  test: sound %s quality %s at %u\n", fm1_ms, TK_SND_NAME[s], TK_Q[s].n[q], (unsigned)v);
            take_voice_s(57, 0, 0, es);
            tk_q_reset();
        }
        step = (now - 1000u) / 1500u + 1u;
        return;
    }
    if (AC_TEST_HOLD == 7) {                     /* step 5's waves: STRING, PIPE, VOICE (A to U), SWARM, A3 held 1.2 s each, 2 s
                                                    apart from 1 s; then five strings at once at 9 s (one more than the delays) */
        static const uint8_t W[4] = {W_STRING, W_PIPE, W_VOICE, W_SWARM}, T0[4] = {230, 70, 0, 200}, T1[4] = {50, 70, 255, 200};
        static const uint16_t TMS[4] = {900, 0, 900, 0};
        static uint32_t hw, h5[5];
        if (step < 8u && now >= 1000u + step / 2u * 2000u + (step & 1u) * 1200u) {
            if (step & 1u) { sfx_release(hw); hw = 0; }
            else { uint32_t k = step / 2u; sfx_tone(T0[k], T1[k], TMS[k], 0); hw = sfx_hold(57, W[k], 9000, 3, 50, 255, 60, 0, 0, 0, 0, 0); }
            step++;
        }
        if (step == 8u && now >= 9000u) {
            uint32_t i;
            for (i = 0; i < 5u; i++) { sfx_tone(200, 60, 900, 0); h5[i] = sfx_hold(57 + (int32_t)i * 4, W_STRING, 6000, 3, 50, 255, 60, 0, 0, 0, 0, 0); }
            step = 9;
        }
        if (step == 9u && now >= 10500u) { uint32_t i; for (i = 0; i < 5u; i++) sfx_release(h5[i]); step = 10; }
        return;
    }
    if (AC_TEST_HOLD >= 8 && AC_TEST_HOLD <= 11) {   /* (F8 stage 0) the EFFECT's level: each EFFECT at levels 0 to 8 in turn, the
                                                    note as HOLD 6 plays it; 3.5 s apart, held 3 s (REPEAT 5 s apart, held
                                                    4.5 s; PING-PONG 2.5 s apart, a short note). Level 0 is the note without
                                                    it, in the same place. From 1 s: the eleven, 31.5 s each; REPEAT from
                                                    348.5 s; PING-PONG from 397.5 s (tests/efx_level.py). 9: the same, the
                                                    EFFECTs and echo set the same, no notes (what the difference is taken
                                                    with: the title's own echo the same in both). (F8 stage 7) 10 and 11:
                                                    the same with each EFFECT in the second chamber, the first empty */
        static const uint8_t ORD[13] = {EF_FLANGE, EF_CHORUS, EF_PHASER, EF_TAPE, EF_CRUSH, EF_SWEEP, EF_PUMP, EF_VAST,
                                        EF_RESON, EF_GRAINS, EF_SHIMMER, EF_REPEAT, EF_PINGPONG};
        static uint32_t he;
        volatile uint8_t *ek = AC_TEST_HOLD >= 10 ? &sy_efx2 : &sy_efx, *el = AC_TEST_HOLD >= 10 ? &sy_efx2_lvl : &sy_efx_lvl;
        uint32_t e = step / 18u, l = step / 2u % 9u, k, sp, at;
        if (e >= 13u) return;
        k = ORD[e];
        sp = k == EF_REPEAT ? 5000u : k == EF_PINGPONG ? 2500u : 3500u;
        at = (e < 11u ? 1000u + e * 31500u : e == 11u ? 348500u : 397500u) + l * sp;
        if (step & 1u) at += k == EF_REPEAT ? 4500u : k == EF_PINGPONG ? 1000u : 3000u;
        if (e == 12u && step == 216u && now >= 395000u && *ek != EF_PINGPONG) {   /* (PING-PONG's echo settled first) */
            *ek = EF_PINGPONG; *el = 0; sy_echo_len = SY_DLN;
        }
        if (now >= at) {
            if (step & 1u) { if (he) sfx_release(he); he = 0; }
            else {
                *ek = (uint8_t)k; *el = (uint8_t)l;
                if (k == EF_REPEAT) sy_echo_len = SY_DLN / 2u;
                if (k == EF_PINGPONG) { sy_echo_len = SY_DLN; if (AC_TEST_HOLD == 8 || AC_TEST_HOLD == 10) { sfx_bus(); sfx(60, 0, 120, W_SINE, 9000, 2, 255); } }
                else if (AC_TEST_HOLD == 8 || AC_TEST_HOLD == 10) {
                    int32_t nt = k == EF_TAPE || k == EF_SHIMMER ? 69 : k == EF_GRAINS ? 64 : k == EF_RESON ? 55 : 48;
                    uint32_t wv = k == EF_TAPE || k == EF_SHIMMER || k == EF_GRAINS ? W_SINE : k == EF_REPEAT ? W_NOISE : W_SAW;
                    sfx_bus(); he = sfx_hold(nt, wv, 9000, 5, 50, 255, 60, 0, 0, 0, 0, 0);
                }
#ifdef DINGHY_HOST
                printf("%6u ms  test: effect %u at level %u\n", fm1_ms, (unsigned)k, (unsigned)l);
#endif
            }
            step++;
        }
        return;
    }
    if (AC_TEST_HOLD == 6) {                     /* the song's EFFECTs: each from 1 s, 2 s apart, a held note through it 1.2 s
                                                    (a saw at C3; TAPE and SHIMMER a sine at A4, GRAINS one at E4; RESONATE a
                                                    saw at G3; REPEAT noise, held 4.5 s for a whole two bars at 120, from
                                                    23 s; PING-PONG, from 29 s, a short note into the echo) */
        static const uint8_t ORD[13] = {EF_FLANGE, EF_CHORUS, EF_PHASER, EF_TAPE, EF_CRUSH, EF_SWEEP, EF_PUMP, EF_VAST,
                                        EF_RESON, EF_GRAINS, EF_SHIMMER, EF_REPEAT, EF_PINGPONG};
        static uint32_t he;                      /* (REPEAT and PING-PONG last: they move the title's own echo too, so after
                                                    them the difference is not the note alone) */
        uint32_t k = ORD[step / 2u % 13u], at = 1000u + step / 2u * 2000u + (step / 2u >= 12u ? 4000u : 0u);
        if (step & 1u) at += k == EF_REPEAT ? 4500u : 1200u;
        if (step < 26u && now >= at) {
            if (step & 1u) { sfx_release(he); he = 0; }
            else {
                sy_efx = (uint8_t)k;
                if (k == EF_REPEAT) sy_echo_len = SY_DLN / 2u;   /* (as take_bus has it) */
                if (k == EF_PINGPONG) { sy_echo_len = SY_DLN; sfx_bus(); sfx(60, 0, 120, W_SINE, 9000, 2, 255); }
                else {
                    int32_t nt = k == EF_TAPE || k == EF_SHIMMER ? 69 : k == EF_GRAINS ? 64 : k == EF_RESON ? 55 : 48;
                    uint32_t wv = k == EF_TAPE || k == EF_SHIMMER || k == EF_GRAINS ? W_SINE : k == EF_REPEAT ? W_NOISE : W_SAW;
                    sfx_bus(); he = sfx_hold(nt, wv, 9000, 5, 50, 255, 60, 0, 0, 0, 0, 0);
                }
            }
            step++;
        }
        return;
    }
    if (AC_TEST_HOLD == 5) {                     /* the song's SOUNDs, a note each (ringing, the default effects), one a second */
        if (step < TAKE_SND_N && now >= 1000u + step * 1000u) { take_snd = (uint8_t)step; take_voice(72, 0); step++; }
        return;
    }
    if (AC_TEST_HOLD == 4) {                     /* the waves with a TONE: each A3 held 0.8 s, one a second from 1 s */
        static const uint8_t W[11] = {W_FM, W_FM, W_PD, W_PD, W_SYNC, W_RING, W_FOLD, W_SUB, W_NES, W_METAL, W_CRACK};
        static const uint8_t T0[11] = {200, 255, 255, 0, 100, 255, 255, 255, 0, 0, 200}, T1[11] = {200, 0, 255, 0, 100, 255, 255, 255, 0, 0, 200};
        static const uint16_t TMS[11] = {0, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        static const uint8_t RT[11] = {16, 16, 0, 0, 0, 32, 0, 0, 0, 0, 0};
        static uint32_t hw;
        if (step < 22u && now >= 1000u + step / 2u * 1000u + (step & 1u) * 800u) {
            if (step & 1u) { sfx_release(hw); hw = 0; }
            else { uint32_t k = step / 2u; sfx_tone(T0[k], T1[k], TMS[k], RT[k]); hw = sfx_hold(57, W[k], 9000, 5, 50, 255, 60, 0, 0, 0, 0, 0); }
            step++;
        }
        return;
    }
    if (AC_TEST_HOLD == 3) {
        static uint32_t hm;
        if (step < 10u && now >= 1000u + step / 2u * 2000u + (step & 1u) * 1500u) {
            if (step & 1u) { sfx_release(hm); hm = 0; }
            else {
                switch (step / 2u) {
                case 0: sfx_move(60, 0, 30, 0, 0, 0); hm = sfx_hold(69, W_SINE, 9000, 5, 50, 255, 100, 0, 0, 0, 0, 0); break;
                case 1: sfx_move(40, 0, 0, 200, 0, 0); hm = sfx_hold(69, W_SINE, 9000, 5, 50, 255, 100, 0, 0, 0, 0, 0); break;
                case 2: sfx_move(10, 0, 0, 0, 0, 220); hm = sfx_hold(57, W_SQUARE, 9000, 5, 50, 255, 100, 0, 0, 0, 0, 0); break;
                case 3: sfx_filter(1, 60, 100, 0, 100); sfx_move(10, 0, 0, 0, 24, 0);
                        hm = sfx_hold(45, W_SAW, 9000, 5, 50, 255, 100, 0, 0, 0, 0, 0); break;
                default: sfx_move(60, 600, 30, 0, 0, 0); hm = sfx_hold(69, W_SINE, 9000, 5, 50, 255, 100, 0, 0, 0, 0, 0); break;
                }
            }
            step++;
        }
        return;
    }
    if (step == 0u && now >= 1000u) {
        step = 1;
        if (AC_TEST_HOLD == 1) {
            static const int8_t CH[3] = {60, 64, 67};
            for (i = 0; i < 3u; i++) h[i] = sfx_hold(CH[i], W_SINE, 9000, 20, 200, 180, 300, 0, 0, 0, 0, 0);
            sfx_release(sfx_hold(84, W_SINE, 9000, 20, 200, 180, 300, 0, 0, 0, 0, 0));
        } else
            for (i = 0; i < SY_NV; i++) h[i] = sfx_hold(36 + (int32_t)i * 2, W_SAW, 32767, 5, 50, 255, 200, 0, 0, 0, 0, 0);
    }
    if (AC_TEST_HOLD == 1 && step == 1u && now >= 2000u) { step = 2; for (i = 0; i < 30u; i++) sfx(72 + (int32_t)(i % 12u), 0, 1500, W_TRI, 3000, 2, 0); }
    if (step < 3u && now >= (AC_TEST_HOLD == 1 ? 4000u : 3000u)) { step = 3; for (i = 0; i < SY_NV; i++) sfx_release(h[i]); }
}
#endif
#ifdef DINGHY_HOST
/* (ROOMCOST=1, host only: what the music room's picture costs) every 2 s of one view of the room: how long this
   computer took to draw a picture of it (and ALL FOUR's colouring by loudness alone), and the pixels it sent to the
   screen: on the FM-1 a pixel sent takes 0.8 us (16 bits at 20 MHz), so all 57,600 are 46 ms */
static void room_cost_frame(void)
{
    static int8_t on = -1;
    static uint32_t n, sent0, view = 99;
    uint32_t v = scene != SC_ROOM ? 98u : fw.on ? 97u : (uint32_t)rm.focus;
    if (on < 0) on = getenv("ROOMCOST") ? 1 : 0;
    if (!on) return;
    if (v != view || n >= 50u) {
        if (n >= 10u && view != 98u)
            printf("%6u ms  room cost: %s: %u pictures, its steps %u us each, drawn in %u us each (the colouring %u us), sent in %u us, %u pixels sent each\n", fm1_ms,
                   view == 97u ? "ALL FOUR" : view == (uint32_t)RI_WALK ? "the room" : view == (uint32_t)RI_MIX ? "THE POOL" : RD[view % RI_N]->name,
                   (unsigned)n, (unsigned)(room_cost_tick / n / 1000u), (unsigned)(room_cost_draw / n / 1000u), (unsigned)(room_cost_tone / n / 1000u), (unsigned)(room_cost_send / n / 1000u), (unsigned)((ac_sent - sent0) / n));
        view = v; n = 0; sent0 = ac_sent; room_cost_draw = room_cost_tone = room_cost_tick = room_cost_send = 0;
    }
    n++;
}
#endif
static void arcave_frame(void)
{
    uint32_t now = fm1_ms, tkd;
    int32_t dt, r;
    if (!ac_started) { ac_started = 1; ac_last_ms = now; arcave_init(); }
    if (now - ac_last_ms < 40u) return;
    ac_real_dt = imin((int32_t)(now - ac_last_ms), 250);   /* (what really went by: the music room's clock, ac_base.h) */
    dt = imin(ac_real_dt, 60);
    if (!mn.on && !pu.on && !sh.on) {            /* (how long a picture takes: ABOUT's last page) */
        int w = scene == SC_ROOM && fw.on, k;
        uint16_t *f = &ac_ft[w];
        *f = (uint16_t)(*f ? (*f * 7u + (uint32_t)ac_real_dt * 8u + 4u) / 8u : (uint32_t)ac_real_dt * 8u);
        for (k = 0; k < 2; k++) {                /* (and its parts: microseconds of it / its ms = thousandths) */
            uint32_t pm = ac_real_dt > 0 ? ac_acc_us[k] / (uint32_t)ac_real_dt : 0u;
            if (pm > 999u) pm = 999u;
            f = &ac_fs[w][k];
            *f = (uint16_t)(*f ? (*f * 7u + pm * 8u + 4u) / 8u : pm * 8u);
        }
    }
    ac_acc_us[0] = ac_acc_us[1] = 0;
    ac_last_ms = now;
    if (!jk_hk_live) jk_keys_held(0);            /* (the dish's held keys let go when its record screen did not run) */
    jk_hk_live = 0;
    rhold_service();                             /* (the music room's held sounds: the loop's let go on time) */
    dev_log_tick();                              /* (the DEV page's LOG: busy moments, ac_menu.h) */
#ifdef AC_TEST_HOLD
    ac_test_hold(now);
#endif
#ifdef AC_TEST_MVWAVES
    ac_test_mvwaves(now);
#endif
#ifdef AC_TEST_MZ
    ac_test_mz(now);
#endif
#if defined AC_TEST_MM2 && defined DINGHY_HOST    /* (tests/mm2_test.sh) how many voices of the synth are held, whenever that changes */
    {
        static uint32_t held_was;
        uint32_t i, n = 0;
        for (i = 0; i < SY_NV; i++) n += sy_v[i].on && sy_v[i].hid && sy_v[i].stage != 4u;
        if (n != held_was) { held_was = n; printf("%6u ms  synth: %u voices held\n", now, (unsigned)n); }
    }
#endif
    if (fmr.on) { fmr_frame(); return; }           /* a page plays with this FM-1: its own screen, the page's lights */
#ifdef FMV_TELLS
    fmv_frame();                                 /* (a page's game: what the FM-1 it is played with shows) */
#endif
    ac_input();
#ifdef AC_TEST_MODAT                             /* (tests, MODAT=ms: the machine comes in then, as the install page sends it) */
    if (now >= AC_TEST_MODAT && !(ms.slot[AC_TEST_MOD - 1] & MS_LOADED)) { mb_test_load(); mb_check_all(); ms.slot[AC_TEST_MOD - 1] |= MS_LOADED; }
#endif
    if (il_on) { il_frame(dt); return; }
    lang_card_input(dt);                         /* (the languages card up: it takes every press, ac_menu.h) */
    ac_leds_begin();
    mus_shared = link_id != 0;                   /* LINK on: every tune in the one shared key (ac_music.h) */
    ui_quiet = !mxl[MXL_UI];                     /* (the SOUND MIXER's UI SOUNDS all the way down: the menus' blips quiet) */
    if (algo_quiet > 0) algo_quiet -= dt;
    {   /* YOUR SONG remixed as it goes round (ac_music.h), but at the dish, where it is heard as recorded; leaving the
           dish, the remix from its start */
        uint8_t on = scene != SC_DISH;
        if (on && !rmx_on) rmx_restart();
        rmx_on = on;
    }

    rollmus_frame(dt, scene == SC_INTRO && (G.phase == IP_PLAY || G.phase == IP_OUT));   /* the roll's own piece, its echo (ac_rollmus.h) */
    if (scene != SC_ROOM) {                      /* the player's song's echo and reverb, while it is what plays (ac_music.h) */
        if (scene == SC_ADV || (ps_adv && av_on && mus_mode == MUS_SONG)) { take_bus(0); av_bus(1); }   /* (an ADVANCED song's own, ac_adv.h) */
        else { av_bus(0); take_bus((scene == SC_DISH && ds.stage != DS_STIR) || (mus_mode == MUS_JUKE && mus_track % JUKE_N == 0u)); }
    }
    /* OCT- and OCT+ step through the languages on the title, where its tip shows them (and while the tip fades out past
       it); everywhere else the language is the settings' LANGUAGE line, and the two buttons are the keys' octave (below) */
    if ((BDOWN(BTN_OCT_DOWN) || BDOWN(BTN_OCT_UP)) && !mn.on && !lp_card_on && ((scene == SC_INTRO && G.phase == IP_TITLE) || lang_tip_up())) {
        int k = lang_step(BDOWN(BTN_OCT_UP) ? 1 : -1);   /* (English all there is here: the languages card instead, ac_menu.h) */
        if (k >= 0) { lang_touched = 1; snd_ui(72 + k * 2); save_soon(); }
        else snd_ui(76);
    }
    /* elsewhere they are the keys' octave, where they are free: the course past its title, the cave, the machines (not a
       loaded one: its buttons are its own). Not over the settings, a sheet, the profile's pages or the languages card */
    kb_live = (scene == SC_INTRO && G.phase != IP_TITLE) || scene == SC_CAVE || (scene == SC_MACH && !mach_claims(MMF_OCT));   /* (F1: every machine, loaded or
                                                    not, unless it claims OCT for itself) */
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP) && kb_live && !mn.on && !lp_card_on && !pu.on && !sh.on && !tele_t && !lang_tip_up())
        kb_step(BDOWN(BTN_OCT_UP) ? 1 : -1);
    /* GLO: a tap opens the settings (as it is let go). Wiping the save is in there, on its last line, and nowhere else */
    mn_room_ok = scene == SC_ROOM;
    if (BDOWN(BTN_GLO)) glo_used = mn.on || pu.on || (scene == SC_ROOM && (rsm.on || rhat.on));   /* (the Hat talking: only PLAY and REC act) */
    /* in the music room GLO held is the quick mix (ac_hall.h): only a tap opens the settings */
    if (scene == SC_ROOM && !mn.on && !pu.on && !sh.on && !tele_t && rq_tick(dt)) glo_used = 1;
    if (BDOWN(BTN_GLO)) { gt_armed = (uint8_t)!glo_used; gt_t = 0; }
    if (gt_armed && BHELD(BTN_GLO) && !(scene == SC_INTRO && G.phase == IP_TITLE) && scene != SC_ROOM && scene != SC_ADV && scene != SC_CARDS && !tele_t && !mn.on && !pu.on && !sh.on && !lp_card_on
        && !(scene == SC_MACH && mach_no() == MACH_MM)) {
        int32_t was = gt_t;
        gt_t += dt;
        if (gt_t >= GT_WAIT) {
            glo_used = 1; led_btn_want |= 1u << BTN_GLO;
            if (was < GT_WAIT) {
                snd_ui(79);
#ifdef DINGHY_HOST
                printf("%6u ms  GLO held: to the music room in 3\n", fm1_ms);
#endif
            } else if ((was - GT_WAIT) * 3 / GT_COUNT != (gt_t - GT_WAIT) * 3 / GT_COUNT && gt_t < GT_WAIT + GT_COUNT) snd_ui(84);
        }
        if (gt_t >= GT_WAIT + GT_COUNT) {
            gt_t = 0; gt_armed = 0; tele_start();
#ifdef DINGHY_HOST
            printf("%6u ms  GLO held through the count: the beam\n", fm1_ms);
#endif
        }
    } else {
        if (gt_t >= GT_WAIT) {
            snd_ui(55);
#ifdef DINGHY_HOST
            printf("%6u ms  GLO let go: the teleport called off\n", fm1_ms);
#endif
        }
        gt_t = 0;
    }
    if ((in.bup >> BTN_GLO & 1u) && !glo_used && !pu.on) {
        menu_open();
#ifdef DINGHY_HOST
        printf("%6u ms  GLO let go: the settings\n", fm1_ms);
#endif
    }
    /* the radio, if it was on and did not start: off, and said so (the next power-on does not try again) */
    if ((pf.flags & PF_BT) && bt_state() == BT_FAILED) { pf.flags &= (uint8_t)~PF_BT; bt_set(0); banner_show("", TR(T_BT_FAIL), 0); save_soon(); }
    if (bt_state() == BT_CONN && !bt_seen) { bt_seen = 1; banner_show("BLUETOOTH", TR(T_BT_CONN), 0); snd_chime(0); }
    else if (bt_state() != BT_CONN) bt_seen = 0;
    /* the time played; kept with every save, and by itself when a quarter of an hour has gone by in the Arcave */
    play_ms += (uint32_t)dt;
    if (play_ms >= 1000u) { play_ms -= 1000u; play_s++; }
    if (scene == SC_CAVE && play_s - play_saved_s >= 900u && !save_dirty) save_soon();
    if (dj_save_due) { dj_save_due = 0; save_soon(); }   /* (DOUBLE JUMP unlocked, or its cutscene seen) */
    /* a machine on the clock (the run, the bloom) holds still while a sheet or the settings are up: its start moves on */
    {
    int held = mn.on || sh.on || pu.on || (scene == SC_MACH && mc.state == MS_PLAY && (mc.ask || (mc.which == MACH_MM && mb.help)));   /* (and REC's box over a game, a loaded machine's HOME) */
    if (held && !was_paused) {
        was_paused = 1; pause_tick = tr_now_q8() >> 8;
        if (scene == SC_MACH) { mus_solo = 0; mus_demo = 0; }   /* (CRYSTAL ROAD's song and its demo stop: it starts them again, MMW_HELD) */
        mz_nudge_clear();                        /* (the tune as it is while the game is held) */
        if (scene == SC_MACH && mc.which == MACH_MM) mm_let_all("the game is held");   /* (a loaded machine never leaves a note hanging) */
    }
    mm_hold_poll();
    if (!held && was_paused) { uint32_t d = (tr_now_q8() >> 8) - pause_tick; was_paused = 0; if (scene == SC_MACH && mc.which == MACH_MM) mm_held(d); }
    }
    mn_tele_ok = story >= 4u && scene != SC_ROOM && !tele_t;   /* (the settings offer the teleport once the tunnel is mended) */
    room_bg = scene == SC_ROOM && (mn.on || pu.on || sh.on);   /* (the room plays on under them: room_under, below) */
    if (mn.on) {
        r = menu_tick(dt);
        if (r == MA_REPLAY) { replay = 1; scene = SC_INTRO; intro_reset(); mus_set(MUS_INTRO, 0); sy_drone_want = 0; sy_music_want = 256; }
        else if (r == MA_DUORESET || r == MA_DUOWIPE) {   /* UNDERSONG from its first chapter again; OCT+: its best scores
                                                    cleared too (for two and for three, TWIN ROAD's other songs' too) */
            uint32_t i;
            duo_prog = 0;
            if (r == MA_DUOWIPE) {
                for (i = 0; i < DM_N; i++) duo_best[i] = trio_best[i] = 0; duo_hum = 0;
                for (i = 0; i < 4u; i++) duo_road[i] = trio_road[i] = 0;
            }
            save_soon();
            banner_show(r == MA_DUOWIPE ? TR(T_DUO_SC0) : "UNDERSONG", TR(T_DUO_OVER), 0);
            sfx(72, 0, 200, W_TRI, 2600, 4, 120); sfx(60, 160, 500, W_TRI, 2600, 4, 120);
#ifdef DINGHY_HOST
            printf("%6u ms  UNDERSONG started over: chapters 0%s\n", fm1_ms, r == MA_DUOWIPE ? ", scores cleared" : ", scores kept");
#endif
        }
        else if (r == MA_SKIP) {                 /* into the cave as if PLAY had just been pressed at its mouth: Rock at the
                                                    entrance, the fade in; the story stays where it stands */
            if (story < 1u) story = 1;
            replay = 0; sy_rumble_want = 0; dlg.on = 0; to_cave(1); save_soon();
        }
        else if (r == MA_CHANGED) save_soon();
        else if (r == MA_WIPE) save_wipe();
        else if (r == MA_PROFILE) pu_open(pf_named() ? PU_CARD : PU_NAME, 1);   /* (the first time: NAME YOUR ROCK) */
        else if (r == MA_ROOM) rsm_open();       /* the music room's own settings (ac_hall.h) */
        else if (r == MA_TELE) tele_start();     /* TELEPORT TO MUSIC ROOM: the beam (tele_draw), the room at its flash */
        else if (r == MA_BT) {                   /* kept at once: the first time it is turned on the FM-1 restarts by itself */
            pf.flags ^= PF_BT; save_dirty = 0; save_now();
            bt_set((pf.flags & PF_BT) != 0);
        }
        sy_rumble_want = 0;
    } else if (pu.on) {                          /* the profile's screens and the upgrades: the game holds still under them */
        r = pu_tick(dt);
        if (r == PA_MENU) menu_open();
        else if (r == PA_SCORES) sheet_open(SH_SCORES);
        sy_rumble_want = 0;
    } else if (sh.on) {
        r = sheet_tick(dt);
        if (r == SA_LEAVE) {
            if (scene == SC_DISH) { dish_abort(); if (story < 4u) story = 2; }   /* (from the effects' page: no song kept) */
            to_cave(0);
        }
    } else if (tele_t) {                         /* teleporting: the scene holds still; at the flash, the music room */
        tele_t += dt;
        if (tele_t >= TELE_OUT && scene != SC_ROOM) {
            room_arrive(); room_tele_in();
#ifdef DINGHY_HOST
            printf("%6u ms  teleported to the music room\n", fm1_ms);
#endif
            sfx(72, 0, 1200, W_SINE, 2600, 10, 230); sfx(79, 90, 1100, W_SINE, 2200, 10, 230); sfx(88, 180, 1000, W_SINE, 1800, 10, 230);
        }
        if (scene == SC_ROOM) room_rock_a = tele_t < TELE_OUT + TELE_IN / 3 ? 0 : imin(256, (tele_t - TELE_OUT - TELE_IN / 3) * 384 / TELE_IN);
        if (tele_t >= TELE_OUT + TELE_IN) { tele_t = 0; room_rock_a = 256; }
    } else {
        if (scene != SC_ROOM && scene != SC_ADV && scene != SC_CARDS) fx_input(dt);   /* FX: a tap, the latch, the knobs while it is held (first: held, the knobs are its) */
        else fx_unlatch();                       /* (the music room's buttons are its own) */
        /* (in NIGHT BLOOM the ALGORITHM knob turns a ring, and CRYSTAL ROAD's song plays on: the jukebox waits) */
        if (scene == SC_MACH && (mach_no() == 0 || mach_claims(MMF_SONG))) {   /* CRYSTAL ROAD's cards (and any song machine's, MM_REV 4): SELECT, PRESETS and ALGORITHM all turn the song */
            int32_t d = in.enc[ENC_ALGORITHM] + in.enc[ENC_SELECT] + in.enc[ENC_PRESETS];
            if (d && mc.state != MS_PLAY) {      /* (in their own order: slowest first) */
                juke_track = (uint8_t)gh_song_step(juke_track, d);
                mus_set(MUS_JUKE, juke_track); snd_ui(84); save_soon();
            }
        } else if (in.enc[ENC_ALGORITHM] && scene != SC_INTRO && scene != SC_LAMP && scene != SC_DISH && scene != SC_DUO && scene != SC_ROOM && scene < SC_CARDS
            && !(scene == SC_MACH && mach_no() == 2 && mc.state == MS_PLAY)) juke_change(in.enc[ENC_ALGORITHM]);
        if (BDOWN(BTN_EDIT) && !(scene == SC_INTRO && G.phase == IP_TITLE) && scene != SC_DUO && scene != SC_ROOM && scene < SC_CARDS && !dish_rec_screen()
            && !(scene == SC_MACH && mach_claims(MMF_EDIT))) {   /* (F1: a machine that claims EDIT has it; GLOW CAPS' bass nudge) */
            pu_open(PU_SHOP, 0); in.bdown &= ~(1u << BTN_EDIT);   /* (the scores: the board in the cave, or the profile) */
#ifdef DINGHY_HOST
            printf("%6u ms  EDIT: UPGRADES open\n", fm1_ms);
#endif
        }
        else if (scene == SC_INTRO && G.phase == IP_PLAY && BDOWN(BTN_HOME)) sheet_open(SH_INTRO);
        if (!sh.on && !pu.on) switch (scene) {
        case SC_INTRO:
            if (G.phase == IP_WIDE && story >= 1u && !replay) {   /* the story is further on: straight in (a named Rock is greeted);
                                                    the FM-1 went off in the music room: in there */
                if (wake_room) room_arrive(); else
                to_cave(0);
                if (pf_named()) banner_show(TR(T_NAME_HELLO), pf.name, 0);
                break;
            }
            if (intro_tick(dt)) { if (story < 1u) story = 1; replay = 0; to_cave(1); save_soon(); }
            if (G.hollow) { G.hollow = 0; if (!(cv.secrets & 8u)) { cave_secret(3); save_soon(); } }   /* the third secret: the hollow behind the start */
            break;
        case SC_CAVE:
            r = cave_tick(dt);
            if (thanks_due && !dlg.on) { thanks_t -= dt; if (thanks_t <= 0) { thanks_due = 0; dlg_open(T_HAT, T_HAT_THANKS); } }
            if (r == CVA_LAMP) { scene = SC_LAMP; lamp_reset(); sy_rumble_want = 0; }
            else if (r == CVA_SCORES) sheet_open(SH_SCORES);
            else if (r == CVA_DISH) { scene = SC_CARDS; cards_open(); sy_rumble_want = 0; snd_ui(79); }   /* (NORMAL or ADVANCED first) */
            else if (r == CVA_EXIT) {            /* out of the upper door: the opening course again, from its start (the
                                                    race back it was went 2026-12-14) */
                scene = SC_INTRO; replay = 1; intro_outside(); mus_set(MUS_INTRO, 0); sy_drone_want = 0; sy_music_want = 256; sy_rumble_want = 0;
                snd_ui(79);
            }
            else if (r == CVA_DUO) { scene = SC_DUO; duo_enter(); sy_rumble_want = 0; }
            else if (r == CVA_ROOM) { scene = SC_ROOM; room_enter(); save_soon(); }   /* (kept: a power-off in here wakes in here) */
            else if (r == CVA_SHOP) pu_open(PU_SHOP, 0);   /* the gift shop's counter: the upgrades (as EDIT, anywhere) */
            else if (r >= CVA_M1) { scene = SC_MACH; ledge_go(r - CVA_M1); sy_rumble_want = 0; }
            break;
        case SC_LAMP:
            r = lamp_tick(dt);
            if (r < 0) to_cave(0);
            else if (r > 0) { story = 3; scene = SC_DISH; dish_reset(0); }
            break;
        case SC_DISH:
            r = dish_tick(dt);
            if (r < 0) { if (story < 4u) story = 2; to_cave(0); }
            else if (r == 2) sheet_open(SH_FX);
            else if (r > 0) {                    /* the song is kept: the first time, the power comes back */
                int first = story < 4u;
                pr_juke_keep();                  /* (the song kept: YOUR SONG, the rock's to take along) */
                story = 4; juke_track = 0;
                gh_best[0][0] = gh_best[0][1] = gh_best[0][2] = 0; gh_gem[0] = 0;   /* (a new song: YOUR SONG's scores on CRYSTAL ROAD start again) */
                to_cave(0);
                cv.juke_ready = 0;               /* (the offer of another song waits until Rock comes back to it) */
                if (first) { cv.power_t = 1600; cv.fade = 0; thanks_due = 1; thanks_t = 2600; sfx(36, 0, 2400, W_SINE, 5200, 20, 0); }
                banner_show(TR(T_NOWPLAYING), TR(T_SONG_JUKE), 1);
                snd_chime(1);
                save_soon();
            }
            break;
        case SC_CARDS:                           /* NORMAL or ADVANCED (ac_adv.h) */
            r = cards_tick(dt);
            if (r < 0) to_cave(0);
            else if (r == 1) { scene = SC_DISH; dish_reset(1); }
            else if (r == 2) { scene = SC_ADV; adv_open(ac.from); }
            break;
        case SC_ADV:                             /* the advanced dish: kept, YOUR SONG is it and the jukebox plays it */
            r = adv_tick(dt);
            if (r < 0) to_cave(0);
            else if (r > 0) {
                juke_track = 0; to_cave(0);
                banner_show(TR(T_NOWPLAYING), TR(T_SONG_JUKE), 1);
                save_soon();
            }
            break;
        case SC_MACH:
            r = mach_tick(dt);
            if (r < 0) to_cave(0); else if (r > 0) sheet_open(SH_MACH);
            break;
        case SC_DUO:
            if (duo_tick(dt) < 0) to_cave(0);
            break;
        case SC_ROOM:
#ifdef DINGHY_HOST
            r = (int)(room_cost_ns() / 1000u);   /* (ROOMCOST: this computer's time in the room's steps, to the us) */
            { int q = room_tick(dt); room_cost_tick += ((uint64_t)(uint32_t)((int)(room_cost_ns() / 1000u) - r)) * 1000u; r = q; }
            if (r < 0) {
#else
            if (room_tick(dt) < 0) {             /* back out of the door, into the tunnel's end */
#endif
#ifdef DINGHY_HOST
                printf("%6u ms  out of the music room's door: %s\n", fm1_ms, story < 4u ? "the Arcave's entrance" : "the tunnel's end");
#endif
                if (story < 4u) { to_cave(1); break; }   /* (the jukebox not mended: the Arcave's entrance, as after the roll) */
                to_cave(0);
                cv.camx = Q8(CV_TUN_X1 + 30 - 240); cv.camy = iclamp(cv.y - Q8(176), Q8(CV_CAM_Y0), Q8(CV_CAM_Y1)); cv.door = 256;
            }
            break;
        }
    }
    if (room_bg && scene == SC_ROOM) room_under(dt);   /* (the settings, the profile or a sheet over the music room: it plays on) */
    if (scene != SC_DUO && du.on) duo_leave();   /* (out of the well some other way: the settings, a wipe) */
    tkd = AC_TK();                               /* (the picture drawn and sent: its time, for ABOUT's last page) */
    switch (scene) {
    case SC_INTRO: intro_draw(); break;
    case SC_CAVE: cave_draw(); break;
    case SC_LAMP: lamp_draw(); break;
    case SC_DISH: dish_draw(); break;
    case SC_CARDS: cards_draw(); break;
    case SC_ADV: adv_draw(); break;
    case SC_MACH: mach_draw(); break;
    case SC_DUO: duo_draw(); break;
    case SC_ROOM:
#ifdef DINGHY_HOST
        { uint64_t t0 = room_cost_ns(); room_draw(); room_cost_draw += room_cost_ns() - t0; }
#else
        room_draw();
#endif
        break;
    }
    /* the language tip: in with the title's last second, and out exactly as "press PLAY to wake up Rock" comes in */
    if (scene == SC_INTRO && G.phase == IP_TITLE) lang_tip_draw(smooth8(LANG_TIP_AT, LANG_TIP_AT + 700, G.t));
    else if (lang_tip_up() && !mn.on) lang_tip_draw(256 - iclamp((G.t - 1000) * 256 / 800, 0, 256));
    fx_apply(dt);
    if (sh.on && !mn.on) sheet_draw();
    if (pu.on && !mn.on) pu_draw();
    if (mn.on) menu_draw();
    if (tele_t) tele_draw();
    if (gt_t >= GT_WAIT) gt_draw();
    if (lp_card_on) lang_card_draw();
    banner_draw(dt);
    if (!mn.on && batt_pct() >= 0 && batt_low && (now / 500u) & 1u) {   /* the battery running low: it flashes in the corner, on any screen */
        grect(216, 1, 23, 11, th->bg);
        batt_draw(237, 2, batt_pct(), 0, th->caps[0], th->caps[0]);
    }
#ifdef DINGHY_HOST
    { uint64_t t0 = room_cost_ns(); ac_present(); room_cost_send += room_cost_ns() - t0; }
    room_cost_frame();
#else
    ac_present();
#endif
    ac_acc_us[1] += AC_TK_US(AC_TK() - tkd);
    if (kb_live && !mn.on && !pu.on && !sh.on) {   /* the keys' octave: OCT+ or OCT- lit while the keys are moved that way;
                                                    just stepped, the keys' quarter for it lit alone */
        if (kb_oct) led_btn_want |= 1u << (kb_oct > 0 ? BTN_OCT_UP : BTN_OCT_DOWN);
        if ((int32_t)(kb_until - fm1_ms) > 0) {
            uint32_t q = (uint32_t)(kb_oct - KB_LO), lo = q * AC_NKEY / 4u, hi = (q + 1u) * AC_NKEY / 4u;
            led_key_want = ((1u << hi) - 1u) & ~((1u << lo) - 1u); led_key_dim_want = 0;
        }
    }
    ac_leds_end();
    pr_stir(in.kdown ^ (uint32_t)in.any_knob << 9 ^ now);   /* (the moments of the player's hands: a new rock's id) */
    live_frame(dt); tunnel_frame(dt);            /* (O22: MUSIC ROOM LIVE out of the room; the tunnel's crossfade) */
    if (mus_mode == MUS_SONG && scene != SC_ROOM) pz_frame();   /* (the MUSIC ROOM LOOP: its hits through the room's instruments) */
    if (pf_dirty) { pf_dirty = 0; if (!save_dirty) save_soon(); }   /* (tickets, a name, something bought or put on) */
    if (save_dirty && (int32_t)(fm1_ms - save_at) >= 0) { save_dirty = 0; save_now(); }
}
