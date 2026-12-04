/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: a loaded machine (mm.h) being played. ac_mach.h's frame for all machines (the cards, the score and the
 * hearts, the tickets, REC's question) calls these where it calls CRYSTAL ROAD's, JUICE WORKS' and NIGHT BLOOM's own;
 * here are the firmware's functions as the machine is handed them (MM_HOST), the frame's facts for it (mm_fill), and
 * HOME, which for a loaded machine is its own words on a page. The machine's RAM is mm_state, zero when its ledge is
 * walked up to and again when a game starts. */
_Static_assert(MS_TITLE == MM_TITLE && MS_PLAY == MM_PLAY && MS_OVER == MM_OVER, "mm.h: the states");
/* (the buttons and knobs in mm.h's order, whatever the board's own: platform.c) */
static const uint8_t MM_BTN[14] = {BTN_OCT_DOWN, BTN_OCT_UP, BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO, BTN_HOME, BTN_SAVE,
                                   BTN_ARP, BTN_SEQ, BTN_PLAY, BTN_REC};
static const uint8_t MM_ENC[7] = {ENC_SELECT, ENC_ALGORITHM, ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4, ENC_PRESETS};
_Static_assert(W_SINE == MM_SINE && W_TRI == MM_TRI && W_SQUARE == MM_SQUARE && W_SAW == MM_SAW, "mm.h: the waves");
_Static_assert(AC_NKEY == MM_NKEY && sizeof(col_t) == sizeof(mm_col_t), "mm.h: the keys, a colour");

static uint8_t mm_state[MM_STATE_MAX] AC_POOL;
static uint8_t mm_twin_keep[8];                  /* (a twin's c->keep: it keeps nothing in the save) */
static const mm_head_t *mm_h(void) { return mm_cur(); }   /* (the slot's, or the build's own twin: ac_slots.h mb_twin) */

static void mmh_sfx(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t send)
{
    sfx(note, delay_ms, dur_ms, wave & 3u, vol > 6000u ? 6000u : vol, att_ms, send);
}
static void mmh_key_voice(int32_t key, int32_t note) { if (key >= 0 && key < AC_NKEY) pf_key_voice((int)key, note); }
/* (F1) in the keys' octave, as the built-in machines' notes from a key always were, for a machine built for MM_API 1 or
   2 (GLOW CAPS): it has no MMW_KBSH to ask. One built for 3 or more adds MMW_KBSH itself where it wants it (CRYSTAL
   ROAD). kb_sh() is 0 where the machine claims OCT (MMF_OCT: kb_live, arcave.c) */
static int32_t mmh_key_note(int32_t key) { return key_play(iclamp(key, 0, AC_NKEY - 1)) + (mm_h() && mm_h()->api < 3u ? kb_sh() : 0); }
static void mmh_over(void) { mb.over = 1; }
static void mmh_say(const char *s) { mb.say = s; mc.msg = 0; mc.msg_t = 700; }
static void mmh_keep(void) { save_dirty = 1; }
/* ---- MM_API 2 (docs/MACHINE-MUSIC.md): held notes, the tune watched and touched */
_Static_assert(W_FM == MM_FM && W_SWARM == MM_SWARM, "mm.h: the waves of MM_API 2");
_Static_assert(MZ_N == MMT_N && MZ_PAD == MMT_PAD && MZN_N == MMN_N && MZN_SPARK == MMN_SPARK && GH_CRYSTAL == MM_CRYSTAL, "mm.h: the tune's parts, the nudges, the modes");
/* the notes a loaded machine holds: the synth's handle, and the handle the machine was given (a place of the twelve
 * and a count, so one that is dead never lets go a later note in its place). id 0 with sy set: let go by the firmware
 * while the synth's queue was full, still owed (mm_hold_poll) */
#define MM_NHOLD 12u
static struct { uint16_t sy, id; } mm_holds[MM_NHOLD];
static uint16_t mm_hold_n;
static uint8_t mm_hold_owed;
static int mm_hold_room(void) { return sy_qw - sy_qr < SY_QN; }
static uint32_t mmh_hold(int32_t note, uint32_t wave, uint32_t vol, uint32_t att_ms, uint32_t dec_ms, uint32_t sus, uint32_t rel_ms, uint32_t send)
{
    uint32_t k, h;
    for (k = 0; k < MM_NHOLD && mm_holds[k].sy; k++) { }
    if (wave > MM_SAW && (wave < MM_FM || wave > MM_SWARM)) wave = MM_SINE;
    if (k == MM_NHOLD) { sy_tm_clear(&sy_x.tm); sy_mv_clear(&sy_x.mv); return 0; }   /* (twelve held already: nothing sounds) */
    h = sfx_hold(iclamp(note, 0, 127), wave, vol > 6000u ? 6000u : vol, att_ms, dec_ms, sus, rel_ms, send > 255u ? 255u : send, 0, 0, 0, 0);
    if (!h) return 0;
    if (++mm_hold_n >= 0x1000u) mm_hold_n = 1;
    mm_holds[k].sy = (uint16_t)h; mm_holds[k].id = (uint16_t)(mm_hold_n << 4 | k);
#ifdef DINGHY_HOST
    printf("%6u ms  machine: note %d held (handle %u, wave %u)\n", fm1_ms, (int)note, (unsigned)mm_holds[k].id, (unsigned)wave);
#endif
    return mm_holds[k].id;
}
static int32_t mmh_holding(uint32_t id) { uint32_t k = id & 15u; return id && k < MM_NHOLD && mm_holds[k].id == id && mm_holds[k].sy; }
static void mmh_let_in(uint32_t id, uint32_t delay_ms)
{
    uint32_t k = id & 15u;
    if (!mmh_holding(id)) return;
    mm_holds[k].id = 0;
    if (!mm_hold_room()) { mm_hold_owed = 1; return; }   /* (the synth's queue full: owed, let go as soon as there is room) */
    sfx_release_in(mm_holds[k].sy, delay_ms); mm_holds[k].sy = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  machine: handle %u let go\n", fm1_ms, (unsigned)id);
#endif
}
static void mmh_let(uint32_t id) { mmh_let_in(id, 0); }
/* everything a loaded machine still holds, let go: its game is over, it is held (REC's question, HOME's words, the
 * settings), it is left, a new game starts. Its handles are dead from here */
static void mm_let_all(const char *why)
{
    uint32_t k, n = 0;
    for (k = 0; k < MM_NHOLD; k++) {
        if (!mm_holds[k].sy) continue;
        n += mm_holds[k].id != 0; mm_holds[k].id = 0;
        if (!mm_hold_room()) { mm_hold_owed = 1; continue; }
        sfx_release(mm_holds[k].sy); mm_holds[k].sy = 0;
    }
#ifdef DINGHY_HOST
    if (n) printf("%6u ms  machine: %u held note%s let go by the firmware (%s)\n", fm1_ms, (unsigned)n, n == 1u ? "" : "s", why);
#endif
    (void)why; (void)n;
}
static void mm_hold_poll(void)                   /* (every frame: a release that found the synth's queue full) */
{
    uint32_t k;
    if (!mm_hold_owed) return;
    mm_hold_owed = 0;
    for (k = 0; k < MM_NHOLD; k++)
        if (mm_holds[k].sy && !mm_holds[k].id) { if (!mm_hold_room()) { mm_hold_owed = 1; return; } sfx_release(mm_holds[k].sy); mm_holds[k].sy = 0; }
}
static void mmh_move(int32_t rate, int32_t del_ms, int32_t vib, int32_t trem, int32_t filt, int32_t pwm) { (void)filt; sfx_move(rate, del_ms, vib, trem, 0, pwm); }
static int32_t mmh_env(int32_t part, int32_t ticks) { return mz_env((int)part, ticks); }
static int32_t mmh_note(int32_t part) { return mz_note((int)part); }
static int32_t mmh_height(int32_t part) { return mz_height((int)part); }
static uint32_t mmh_stamp(int32_t part) { return mz_stamp((int)part); }
static void mmh_nudge(int32_t which, int32_t amount) { mz_nudge((int)which, amount); }
static int32_t mmh_level(int32_t which) { return mz_level((int)which); }
/* ---- MM_API 3 (mm.h): the firmware's own drawing and sounds, the lesson, the rest by number */
static mm_lesson_t tp;                           /* every lesson's state (ac_tutor.h's tp; a loaded machine's lesson: c->les) */
static void mt_press(int a, int32_t u, int32_t at);   /* (ac_mtutor.h) */
static uint32_t mt_page_ms(void);                /* (ac_mtutor.h: the lesson page's clock) */
static void mmh_clip(int32_t x0, int32_t y0, int32_t x1, int32_t y1) { gclip_x(x0, x1); gclip_y0 = imax(y0, 0); gclip_y1 = imin(y1, AC_H); }
static void mmh_touch(int32_t x, int32_t y, int32_t w, int32_t h, int32_t kind, int32_t arg)
{
#ifdef TCHR                                      /* (a knob in a place's argument is mm.h's MME_: the board's own here) */
    if (kind == TCH_RING) arg = (int32_t)(((uint32_t)arg & ~(7u << 24)) | (uint32_t)MM_ENC[((uint32_t)arg >> 24 & 7u) % 7u] << 24);
    else if (kind == TCH_ENC) arg = (int32_t)(((uint32_t)arg & ~15u) | MM_ENC[((uint32_t)arg & 15u) % 7u]);
#endif
    TCH_AT(x, y, w, h, kind, arg); (void)x; (void)y; (void)w; (void)h; (void)kind; (void)arg;
}
/* (NIGHT BLOOM's block, MMW_LEDS ..) the ticks the game was held, tick for tick (mm_held) */
static uint32_t mm_held_t;
_Static_assert(MMC_TH_PANEL * 2 == __builtin_offsetof(look_t, panel) && MMC_TH_CAPS * 2 == __builtin_offsetof(look_t, caps), "mm.h: the look's colours (MMC_TH_)");
/* the firmware's texts a machine may show, by mm.h's MMS_ (a text's own number moves when texts are added) */
static const uint16_t MMS_T[MMS_N] = {T_MISS, T_GAMEOVER, T_JT_DELIVER, T_PERFECT, T_GOOD};
/* (CRYSTAL ROAD's block, MMW_CARD_OK ..: stage M4) PLAY may start a game from the machine's own card (MMF_CARD) */
static uint8_t mm_card_ok;
/* the lesson's own song (FIRST LIGHT) in place of the tune while a lesson wants it, and the tune given back after */
static uint8_t les_prev_mode, les_prev_track, les_on;
static void les_song_on(void) { if (les_on) return; les_prev_mode = (uint8_t)mus_mode; les_prev_track = (uint8_t)mus_track; les_on = 1; mus_set(MUS_LESSON, 0); }
static void les_song_off(void)
{
    if (!les_on) return;
    les_on = 0; les_mask = 0; les_auto = 0;
    mus_set(les_prev_mode, les_prev_track);
}
_Static_assert(MUS_CHART_MAX == 512 && JUKE_N == 6, "mm.h: CRYSTAL ROAD's chart and songs (machines/road.c)");
static const uint16_t MMW_ROAD_T[] = {T_GH_NEWMODES, T_NEWBEST, T_PLAY_AGAIN, T_GH_SONG, T_BEST, T_GH_MODE, T_GH_RECFIRST, T_PLAY_START, T_GAMEOVER, T_PERFECT, T_GOOD};
static void mach_over(void);
static uint8_t mm_tempo;                         /* (MMW_TEMPO) the machine that is up set the tempo */
static intptr_t mmh_fw(int32_t what, intptr_t x, intptr_t y)
{
    switch (what) {
#if AC_WINTER
    case MMW_THEME: return y ? th->fill | th->dark << 1 | (WN ? 4 : 0) : (uint32_t)x < MMC_TH_N ? ((const col_t *)th)[x] : 0;   /* (bit 2: the winter look,
                                                    docs/WINTER.md; main's firmware never sets it) */
#else
    case MMW_THEME: return y ? th->fill | th->dark << 1 : (uint32_t)x < MMC_TH_N ? ((const col_t *)th)[x] : 0;
#endif
    case MMW_CLOCK: return (intptr_t)tr_now_q8();
    case MMW_NUM: num_str((char *)x, (int32_t)y); return 1;
    case MMW_MSG: if ((uint32_t)x < MMS_N) mach_msg(MMS_T[x]); return 1;
    case MMW_TEXT: return (uint32_t)x < MMS_N ? (intptr_t)TR(MMS_T[x]) : 0;
#if AC_MX
    case MMW_SIDE: return side_at((uint32_t)x, (uint32_t)y);
#endif
    case MMW_CLIPSIDE: gclip_side((int32_t)x); return 1;
    case MMW_KEYSOUND: snd_keys((uint32_t)x, (int32_t)y); return 1;
    case MMW_WHOOSH: snd_whoosh(); return 1;
    case MMW_LEDS: {                             /* (the buttons a machine may light: not HOME, REC, GLO) */
        uint32_t i, lit = (uint32_t)x, br = (uint32_t)y, free_ = ~(1u << MMB_HOME | 1u << MMB_REC | 1u << MMB_GLO);
        for (i = 0; i < 14u; i++) {
            if ((lit & free_) >> i & 1u) led_btn_want |= 1u << MM_BTN[i];
            if ((br & free_) >> i & 1u) led_breathe_want |= 1u << MM_BTN[i];
        }
        if (br >> MMB_PLAY & 1u) led_play_breathe = 1;   /* (PLAY breathes by its own light: ac_leds_end) */
        return 1;
    }
    case MMW_SKY: sky_draw(); return 1;
    case MMW_TUNE_AGE: return mz_age((int)((uint32_t)x % MZ_N));
    case MMW_SFX_EX: { const int32_t *v = (const int32_t *)x;
        sfx_ex(v[0], (uint32_t)v[1], (uint32_t)v[2], (uint32_t)v[3], (uint32_t)v[4] > 6000u ? 6000u : (uint32_t)v[4], (uint32_t)v[5], (uint32_t)v[6], v[7], v[8], (uint32_t)v[9]);
        return 1; }
    case MMW_FLASH: if (x >= 0) mc.flash = (int32_t)x; return mc.flash > 0 && mc.msg == T_MISS && mc.msg_t > 0 ? mc.flash : 0;
    case MMW_GAME_MS: return mc.t;
    case MMW_HELD: return (intptr_t)mm_held_t;
    case MMW_PAGE_MS: return (intptr_t)mt_page_ms();
    /* (JUICE WORKS' block, MMW_J_FLASH ..) */
    case MMW_J_FLASH: return mc.flash > 0 ? mc.flash : 0;
    case MMW_BLOCK_H: return gblock_h((int32_t)(y & 0xFFFF), (const char *)x, (int32_t)(y >> 16));
    /* CRYSTAL ROAD's (stage M4) */
    case MMW_CARD_OK: mm_card_ok = (uint8_t)(x != 0); return 1;
    case MMW_OVER_OWN:                           /* (its own card after the game: the frame's own end, but its score and
                                                    tickets as the machine says; its bests are the machine's to keep) */
        mm_let_all("the game is over");
        mc.state = MS_OVER; mc.t = 0;
        if (mach_no() < MACH_MM) pf_round_done(mach_no());
        tix_pay((int32_t)x, th->caps[mm_h()->cap % 5u]);
        return 1;
    case MMW_GAME_MS_SET: mc.t = (int32_t)x; return 1;
    case MMW_STATE_SET: if ((uint32_t)x <= MS_OVER) mc.state = (uint8_t)x; return 1;
    case MMW_FLASH_LEFT: return mc.flash > 0 ? mc.flash : 0;
    case MMW_MODE: if (x >= 0 && x < 3) *mach_mode_kept() = (uint8_t)x; return *mach_mode_kept();
    case MMW_MODES_OPEN: if (x == 1 && !(gh_flags & 1u)) { gh_flags |= 1u; save_dirty = 1; } return gh_open();
    case MMW_ROAD_SAVE: return x ? (intptr_t)gh_gem : (intptr_t)&gh_best[0][0];
    case MMW_SONG_NAME: return (intptr_t)gh_song_name((uint32_t)x);
    case MMW_SONG_BPM: return (intptr_t)gh_bpm((uint32_t)x);
    case MMW_SONG_NEXT: return (intptr_t)gh_song_step((uint32_t)x, (int32_t)y);
    case MMW_TUNE: return (intptr_t)((mus_track % JUKE_N) | (uint32_t)(mus_mode == MUS_JUKE) << 8);
    case MMW_TUNE_SET: mus_set(MUS_JUKE, (uint32_t)x % JUKE_N); return 1;
    case MMW_TAKE_N: return (intptr_t)take_n;
    case MMW_CHART: return mus_chart_build((uint32_t)x % JUKE_N, (uint32_t)y);
    case MMW_CHART_PTR: return (intptr_t)mus_chart;
    case MMW_CHART_N: if (y == 1 && (uint32_t)x <= MUS_CHART_MAX) mus_chart_n = (uint16_t)x; return mus_chart_n;
    case MMW_SOLO: mus_solo = (uint8_t)x; return 1;
    case MMW_DEMO: if (x >= 0) mus_demo = (uint8_t)x; return mus_demo;
    case MMW_STEP0: if (x >= 0) mus_step0 = (uint32_t)x; return (intptr_t)mus_step0;
    case MMW_NOTE_AT: { int32_t p, part;
        if (mus_note_at((uint32_t)x % JUKE_N, (uint32_t)y, &p, &part) == MUS_NONE) return 0;
        return (intptr_t)(((uint32_t)p & 255u) | ((uint32_t)part & 255u) << 8 | 1u << 16); }
    case MMW_MEL: { const int32_t *v = (const int32_t *)x; mus_mel_voice(v[0], 0, v[1], (uint32_t)imax(0, v[2])); return 1; }
    case MMW_TAKE_VOICE: take_voice_s((int32_t)x, 0, (uint32_t)y, take_es[mus_note_k % TAKE_MAX]); return 1;
    case MMW_KBSH: return kb_sh();
    case MMW_FAR: { const int32_t *v = (const int32_t *)x; far_layer(v[0], v[1], v[2], v[3], (int)v[4], (col_t)v[5], (int)v[6]); return 1; }
    case MMW_CARD_FOOT: {                        /* (as every card's foot: REC under HOME; HOME not while its box is up) */
        int32_t a = (int32_t)x, yf = gfoot(238, TR(T_REC_BACK), th->mute, th->bg, ts(1, 2));
        TCH_AT(0, yf - 2, AC_W, 240 - yf, TCH_BTN, BTN_REC);
        if (!mc.hb) yf = gfoot(yf - 2, TR(T_HOME_CONTROLS), th->text, th->bg, a);
        TCH_AT(0, yf - 2, AC_W, gblock_h(232, TR(T_HOME_CONTROLS), a) + 2, TCH_IF(!mc.hb, TCH_BTN), BTN_HOME);
        (void)a; return yf; }
    case MMW_TCH_COVER: TCH_COVER(); return 1;
    case MMW_LOCK: gh_lock((int32_t)x, (int32_t)y, th->mute); return 1;
    case MMW_ROAD_TEXT: return (uint32_t)x < sizeof MMW_ROAD_T / sizeof MMW_ROAD_T[0] ? (intptr_t)TR(MMW_ROAD_T[x]) : 0;
    case MMW_ALPHA: return (intptr_t)ga * 8;
    case MMW_LES_SONG: if (x) les_song_on(); else les_song_off(); return (intptr_t)tr_bpm_q8;
    case MMW_LES_PLAY: les_mask = (uint32_t)x; les_auto = (uint8_t)(y != 0); return 1;
    case MMW_LES_STEP0: if (x >= 0) les_step0 = (uint32_t)x; return (intptr_t)les_step0;
    case MMW_LES_PITCH: return les_pitch((int32_t)x);
    case MMW_TEMPO:                              /* (MM_REV 4) the machine's own tempo, until it leaves or the song changes */
#ifdef AC_TEST_NOSONG                            /* (tests, NOSONG=1: a number 0.31 does not know) */
        return 0;
#else
        if (x >= 400 && x <= 2400 && !tr_follow) {
#ifdef DINGHY_HOST                               /* (tests: said at each whole beat a minute) */
            if ((uint32_t)x / 10u != (tr_bpm_q8 * 10u >> 8) / 10u) printf("%6u ms  tempo: %u BPM (the machine's)\n", fm1_ms, (unsigned)x / 10u);
#endif
            tr_bpm_q8 = ((uint32_t)x * 256u + 5u) / 10u; mm_tempo = 1;
        }
        return (intptr_t)((tr_bpm_q8 * 10u + 128u) >> 8);
#endif
    }
    return 0;
}
static const mm_api_t MM_HOST = {
    MM_API,
    galpha, grect, gbox, gline, gdisc, garc, gpoly, gveil, gtext, gtextw, gfit, gblock, ts, prock_draw,
    mmh_sfx, mmh_key_note, mmh_key_voice, snd_ui,
    isin, ac_rnd, ihash,
    mmh_over, mmh_say, mmh_keep,
    mmh_hold, mmh_let, mmh_let_in, mmh_holding, sfx_tone, mmh_move,
    mmh_env, mmh_note, mmh_height, mmh_stamp, mz_pos, mz_beat,
    mmh_nudge, mmh_level,
    gp, ghl, gcirc, gline2, gellf, gpolyline, gtextc, gtextr, mmh_clip, rock_draw, mush_draw, say_box,
    sfx, snd_chime, mmh_touch, mt_press, mmh_fw,
};
/* (MM_API 3) the lesson of the machine being played, when HOME is its own (MMF_TUTOR); its RAM, after the game's */
static const mm_tutor_t *mm_tut(void) { const mm_head_t *h = mm_h(); return h->api >= 3u && (h->flags & MMF_TUTOR) ? h->tutor : 0; }
static void *mm_ls(void) { return mm_state + ((mm_h()->state + 3u) & ~3u); }

static void mm_cols(void)                        /* c->col: the look's colours as they are now */
{
    uint32_t i;
    mb.col[MMC_BG] = th->bg; mb.col[MMC_TEXT] = th->text; mb.col[MMC_MUTE] = th->mute; mb.col[MMC_PAD] = th->pad;
    mb.col[MMC_PANEL] = th->panel; mb.col[MMC_RIM] = th->rim;
    for (i = 0; i < 5u; i++) mb.col[MMC_CAP0 + i] = th->caps[i];
    for (i = 0; i < 4u; i++) mb.col[MMC_ZONE0 + i] = PF_KEYCOL[i];
}
/* (MM_REV 4, MMF_CAB) a loaded machine's own cabinet in the cave (ac_slots.h mm_cabinet): its draw, told MM_CAB, with
 * where it stands in place of its RAM. Marked as every call into the bank is */
static void mm_cab_own(const mm_head_t *h, int32_t x, int32_t y, int on, int32_t lit, uint32_t tm)
{
    mm_ctx_t c = {0};
    mm_cab_t cab;
    cab.x = x; cab.y = y; cab.lit = lit; cab.on = on;
#ifdef DINGHY_HOST                               /* (tests: said once) */
    { static const mm_head_t *said; if (said != h) { said = h; printf("%6u ms  cave: %s draws its own cabinet (%s)\n", fm1_ms, h->name, on ? "lit" : "dark"); } }
#endif
    mm_cols();
    c.ms = tm; c.bpm_q8 = tr_bpm_q8; c.state = MM_CAB; c.lang = lang < LG_KNOWN ? lang : 0u; c.tsize = (uint8_t)tsz();
    c.col = mb.col; c.zone = KEY_ZONE;
    bank_mark(1);
    h->draw(&cab, &c, &MM_HOST);
    bank_mark(0);
#if AC_MX
    gclip_xall();
#else
    gclip_x(0, AC_W);
#endif
    gclip_y0 = 0; gclip_y1 = AC_H; galpha(256);
}
static void mm_fill(int32_t dt)
{
    mm_ctx_t *c = &mb.c;
    uint32_t i;
    c->ms = fm1_ms; c->dt = dt; c->beat_q8 = tr_now_q8() / 96u - mb.off; c->bpm_q8 = tr_bpm_q8;
    c->keys = in.keys; c->kdown = in.kdown; c->kup = in.kup; c->btn = c->bdown = 0;
    for (i = 0; i < 14u; i++) { c->btn |= (in.btn >> MM_BTN[i] & 1u) << i; c->bdown |= (in.bdown >> MM_BTN[i] & 1u) << i; }
    for (i = 0; i < 7u; i++) c->enc[i] = in.enc[MM_ENC[i]];
    c->enc[7] = 0;
    c->lang = lang < LG_KNOWN ? lang : 0u; c->state = mc.state;   /* (API 1 has texts for 0-6: a later language is told as English) */ c->tsize = (uint8_t)tsz(); c->score = mc.score; c->lives = mc.lives;
    c->led_keys = c->led_glow = 0;
    mm_cols();
    c->col = mb.col; c->zone = KEY_ZONE; c->keep = mb_twin ? mm_twin_keep : ms.rec[mb.cur].keep;   /* (a twin keeps nothing) */
    c->mode = mc.mode;                           /* (MM_API 2: 0 for a machine without MMF_MODES) */
    c->les = &tp;                                /* (MM_API 3) */
#if AC_MX
    c->mx = (uint8_t)(mm_h()->flags & MMF_SIDES ? ac_mx : 0);   /* (MM_REV 2: the sides, to a machine that draws them) */
#endif
}
static void mm_wipe(void) { uint32_t i, n = mm_h()->state; for (i = 0; i < n && i < MM_STATE_MAX; i++) mm_state[i] = 0; }
/* walked up to: its RAM zero (its picture is drawn under the start card), its best score from what is kept for it */
static void mm_enter(int slot)
{
    mb.cur = (uint8_t)slot; mb.help = 0; mb.over = 0; mb.say = 0; mb.off = 0;
    mm_wipe();
    ms_rec_for((uint32_t)slot);
    best[MACH_MM] = ms.rec[slot].best;
    bank_mark(1);
}
/* (stage M2) one of the firmware's three, from the build's own copy (MM_TWINS), at ledge slot: as a loaded machine,
 * but nothing of the slot's is touched (its record in the save, the bank's mark) */
static void mm_enter_twin(int slot, const mm_head_t *h)
{
    mb_twin = h; mb.cur = (uint8_t)slot; mb.help = 0; mb.over = 0; mb.say = 0; mb.off = 0; mm_held_t = 0;
    mm_wipe();
}
static void mm_leave(void)
{
    if (!mb_twin) bank_mark(0);
    mb.help = 0; mm_let_all("left"); mb_twin = 0;
    if (mm_tempo) {                              /* (MMW_TEMPO: the song's own again) */
        mm_tempo = 0;
        if (!tr_follow && mus_mode == MUS_JUKE) tr_bpm_q8 = gh_bpm(mus_track) << 8;
#ifdef DINGHY_HOST
        printf("%6u ms  tempo: the machine is left, %u BPM\n", fm1_ms, (unsigned)(tr_bpm_q8 >> 8));
#endif
    }
}
/* (MM_API 3) the machine draws and ticks its own cards and HUD, and keeps its RAM between games (CRYSTAL ROAD) */
static int mm_own_card(void) { return mc.which == MACH_MM && mm_h()->api >= 3u && (mm_h()->flags & MMF_CARD); }
static void mm_start(void)
{
    mm_let_all("a new game");
    if (!mm_own_card()) mm_wipe();
    mc.lives = mm_h()->lives; mb.over = 0; mb.say = 0; mb.off = 0; mm_held_t = 0;
    mm_fill(0); mb.c.state = MM_PLAY;
    mm_h()->start(mm_state, &mb.c, &MM_HOST);
    mc.score = mb.c.score; mc.lives = mb.c.lives;
#ifdef AC_TEST_BMODE                             /* (tests, BMODE=n: NIGHT BLOOM plays every game in mode n, and the frame says so) */
    if (mm_h()->id == 2u) mc.mode = mb.c.mode;
#endif
#ifdef AC_TEST_JMODE                             /* (tests, JMODE=n: JUICE WORKS plays every game in mode n, and the frame says so) */
    if (mm_h()->id == 1u) mc.mode = mb.c.mode;
#endif
}
static void mm_tick(int32_t dt)
{
    mm_fill(dt);
    mm_h()->tick(mm_state, &mb.c, &MM_HOST);
    mc.score = mb.c.score; mc.lives = mb.c.lives;
    led_key_want |= mb.c.led_keys & ((1u << AC_NKEY) - 1u); led_key_dim_want |= mb.c.led_glow & ((1u << AC_NKEY) - 1u);
    if (mb.over) { mb.over = 0; mm_let_all("the game is over"); mach_over(); }
}
/* (MMF_CARD) a frame of its card: what it does there, and whether PLAY may start a game (MMW_CARD_OK) */
static int mm_card_tick(int32_t dt)
{
    mm_fill(dt);
    mm_card_ok = 0;
    mm_h()->tick(mm_state, &mb.c, &MM_HOST);
    mc.score = mb.c.score; mc.lives = mb.c.lives;
    led_key_want |= mb.c.led_keys & ((1u << AC_NKEY) - 1u); led_key_dim_want |= mb.c.led_glow & ((1u << AC_NKEY) - 1u);
    return mm_card_ok;
}
static void mm_draw(void)
{
    mm_fill(0);
#if AC_MX
    /* (the wide picture) the sides plain in the machine's background first; a machine that does not say MMF_SIDES (every
       one built before MM_REV 2) is kept to the 240 columns, so they stay so whatever it draws */
    galpha(256); SIDE_RECT(0, AC_H, th->bg);
    if (!(mm_h()->flags & MMF_SIDES)) gclip_x(0, AC_W);
#endif
    mm_h()->draw(mm_state, &mb.c, &MM_HOST);
#if AC_MX
    gclip_xall();
#endif
    galpha(256);
    /* (touch: a machine built for MM_API 2 or less cannot name its places, so its picture is the keys, plainly: the top row along its
       top, the bottom row below it, left to right) */
    if (mm_h()->api < 3u) {                      /* (MM_API 3: it names its own, a->touch) */
        TCH_AT(0, 0, AC_W, 40, TCH_KEYS, TCHKS(1, 0, 0));
        TCH_AT(0, 40, AC_W, AC_H - 40, TCH_KEYS, TCHKS(0, 0, 0));
    }
}
/* the game was held for d ticks of the jukebox's clock (HOME's words, REC's question): the machine's clock stays
 * that far behind, made up to whole beats, so what it does still lands on the beat */
static void mm_held(uint32_t d) { mb.off += (d * 256u / 96u + 255u) & ~255u; mm_held_t += d; }
/* HOME: the machine's own words on how it is played, over its picture; HOME again (or PLAY) puts them away, REC
 * leaves for the Arcave, as from the other machines' pages */
static void mm_help_draw(void)
{
    const mm_head_t *h = mm_h();
    const char *s = lang < LG_KNOWN ? h->help[lang] : 0;
    int32_t a = ts(2, 3), y;
    if (!s) s = TRE(h->help[0]);                 /* (a language it has no text for: the pack's, for its English) */
    galpha(256); grect(0, 0, AC_W, AC_H, th->bg); SIDE_RECT(0, AC_H, th->bg);   /* (a page: plain to the edges) */
    TCH_COVER(); TCH_AT(0, 0, AC_W, AC_H, TCH_BTN, BTN_HOME);   /* (touch: a tap puts the words away, as HOME; the foot, REC) */
    TCH_AT(0, 236 - TLH(ts(1, 2)), AC_W, TLH(ts(1, 2)) + 4, TCH_BTN, BTN_REC);
    y = 12 + 2 * ts(2, 3);
    y += 5 * gfit(120, y, 228, h->name, th->caps[h->cap % 5u], ts(2, 3)) + 10;
    while (a > 1 && gblock_h(216, s, a) > 226 - y - 2 * TLH(ts(1, 2))) a--;
    gblock(12, y, 216, s, th->text, a, 0);
    gfoot(238, TR(T_REC_BACK), th->mute, th->bg, ts(1, 2));
}
