/* SPDX-License-Identifier: GPL-3.0-only */
/* The settings, on GLO: the game holds still under a sheet of dark glass. ALGORITHM (or SELECT, or KNOB 1) moves up and
 * down, PRESETS (or KNOB 2) changes the line's value (Ben's rule for menus, 2026-11-27: SELECT pages, ALGORITHM rows,
 * PRESETS the row's options; one page here, so SELECT moves too, and in ABOUT it turns the pages); PLAY or OCT+ confirms or steps on (OCT- steps back). LANGUAGE is where the language is chosen once
 * the title is past, so it is found without reading: a globe beside it, its name turning through the seven languages'
 * words for it while another line is selected, its value each language's own name;
 * GLO closes. ABOUT tells what the Mystic Arcave is. The first line is the player's profile (ac_shop.h); the last
 * wipes the whole save, and only here: PLAY held on it for three seconds; the line over it, not one to select, is the
 * firmware's version. START UNDERSONG OVER asks which, in a box over the list: OCT- its chapters back to none (the
 * story's first chapter is the one played again; with a friend, the lowest of the two is), OCT+ its best scores
 * cleared too; GLO, HOME or SELECT: neither. BLUETOOTH is shown where there is a radio. TELEPORT TO MUSIC ROOM, once the tunnel to it is
 * mended and Rock is not in it already: there at once, in a beam of light (arcave.c). In the music room the first line
 * is MUSIC ROOM: the room's own settings (ac_hall.h), and the list opens on it. */

enum { MI_DEV, MI_ROOM, MI_PROFILE, MI_TELE, MI_LANG, MI_TEXT, MI_MIX, MI_LOOK, MI_LINK, MI_BT, MI_ABOUT, MI_REPLAY, MI_SKIP, MI_DUORESET, MI_FXH, MI_VER, MI_WIPE, MI_N };
enum { MA_NONE, MA_REPLAY, MA_DUORESET, MA_DUOWIPE, MA_CHANGED, MA_SKIP, MA_PROFILE, MA_WIPE, MA_BT, MA_TELE, MA_ROOM };
static struct { uint8_t on, sel, about, sure, mix, dev; int32_t t, win, rest, hold; } mn;   /* (dev: the DEV page is up) */   /* (mix: the SOUND MIXER's page is up) */
/* the SOUND MIXER (2026-12-01, Ben: "a simple game sound mixer ... 4 sliders each controlled by knob 1-4 ... JUKEBOX,
 * UI SOUNDS, ROCK SOUNDS, MASTER LEVEL. This sub menu can also absorb the CHILD EAR PROTECTION"; in the line's place).
 * Levels 0..8, 3 dB a step, 8 as everything always was, 0 silent (ac_synth.h sy_mxg says which sounds are which).
 * REC held two seconds turns CHILD EAR PROTECTION on or off (mine: held, so a stray press never turns it off).
 * Everywhere, the music room too (its own ROCK'S SOUNDS and UI SOUNDS lines are gone); kept in the save */
enum { MXL_JUKE, MXL_UI, MXL_ROCK, MXL_MAIN };
static uint8_t mxl[4] = {8, 8, 8, 8};
static const uint16_t MXG[9] = {0, 23, 32, 45, 64, 90, 128, 181, 256};
#define MX_EAR_MS 2000
static void mx_apply(void)
{
    sy_mxg[MXC_JUKE] = MXG[mxl[MXL_JUKE] % 9u]; sy_mxg[MXC_UI] = MXG[mxl[MXL_UI] % 9u]; sy_mxg[MXC_ROCK] = MXG[mxl[MXL_ROCK] % 9u];
    sy_master = MXG[mxl[MXL_MAIN] % 9u];
}
static uint8_t mn_tele_ok;                        /* (arcave.c, each frame: the music room can be teleported to) */
static uint8_t mn_room_ok;                        /* (arcave.c: Rock is in the music room: its own settings are the first line) */
/* (2026-12-14, round 2, Ben: "an easier to access screen for reading the measurements ... a new settings menu item called
   DEV which could go at the very top so its the first thing selected") DEV: where the FM-1 measures (the host and the
   browser measure nothing: no line, the list as it was) */
static int32_t dev_lg_pages(void);              /* (the LOG's pages, below) */
static int dev_ok(void)
{
#ifdef DINGHY_HOST
    if (getenv("ABOUTLOAD")) return 1;           /* (tests/roomclock_test.sh: as an FM-1, which measures) */
#endif
    return sy_c1_why != 255u || sy_load_pk || sy_load;
}
static int mi_shown(int i) { return (i != MI_BT || bt_state() != BT_NONE) && (i != MI_TELE || mn_tele_ok) && (i != MI_ROOM || mn_room_ok) && (i != MI_DEV || dev_ok()); }
static int mi_pickable(int i) { return mi_shown(i) && i != MI_VER; }   /* (the version is only read) */
#ifndef APP_VER
#define APP_VER "dev"
#endif

static void menu_open(void) { mn.on = 1; mn.sel = dev_ok() ? MI_DEV : mn_room_ok ? MI_ROOM : MI_PROFILE; mn.about = 0; mn.sure = 0; mn.mix = 0; mn.dev = 0; mn.t = 0; mn.hold = 0; snd_ui(76); }
static void set_look(int l) { look_i = (uint8_t)(l & 1); th = &LOOKS[look_i]; }

static int menu_tick(int32_t dt)
{
    int32_t mv = in.enc[ENC_ALGORITHM] + in.enc[ENC_SELECT] + in.enc[ENC_KNOB1], ch = in.enc[ENC_PRESETS] + in.enc[ENC_KNOB2];
    int act = MA_NONE, ok = BDOWN(BTN_PLAY) || BDOWN(BTN_OCT_UP);
    mn.t += dt;
    if (BDOWN(BTN_OCT_DOWN)) ch -= 1;
    if (mn.about) {                              /* PLAY: on, a screenful at a time, then the next part; GLO: back */
        ch += in.enc[ENC_SELECT];                /* (SELECT turns the pages too) */
        if (ok || ch > 0) {
            snd_ui(72);
            if (mn.rest) mn.win += mn.rest;
            else { mn.about++; mn.win = 0; if (mn.about > 4) mn.about = 0; }
        }
        if (ch < 0) { if (mn.win) mn.win = 0; else if (mn.about > 1) mn.about--; }
        if (BDOWN(BTN_GLO)) { mn.about = 0; snd_ui(67); }
        led_play_breathe = 1;
        return MA_NONE;
    }
    if (mn.dev > 1u) {                           /* the LOG (round 3): SELECT (KNOB 1, ALGORITHM) a page on or back; GLO or OCT-
                                                    back to DEV */
        int32_t np = dev_lg_pages(), pg = (int32_t)mn.dev - 2 + (mv > 0) - (mv < 0);
        if (mv) { mn.dev = (uint8_t)(2 + iclamp(pg, 0, np - 1)); snd_ui(72); }
        if (BDOWN(BTN_GLO) || BDOWN(BTN_OCT_DOWN)) { mn.dev = 1; snd_ui(67); }
        led_btn_want |= 1u << BTN_GLO;
        return MA_NONE;
    }
    if (mn.dev) {                                /* DEV: PLAY the most of each back to 0; PRESETS (or OCT+) the top bar's
                                                    numbers on or off; SELECT (KNOB 1, ALGORITHM) the LOG; GLO or OCT- back
                                                    to the list */
        if (BDOWN(BTN_PLAY)) { sy_dev_reset(); snd_ui(79); }
        if (in.enc[ENC_PRESETS] + in.enc[ENC_KNOB2] || BDOWN(BTN_OCT_UP)) { dev_bar = !dev_bar; snd_ui(dev_bar ? 76 : 67); }
        if (mv > 0) { mn.dev = 2; snd_ui(72); }
        if (BDOWN(BTN_GLO) || BDOWN(BTN_OCT_DOWN)) { mn.dev = 0; snd_ui(67); }
        led_play_breathe = 1; led_btn_want |= 1u << BTN_GLO;
        return MA_NONE;
    }
    if (mn.sure) {                               /* START UNDERSONG OVER's question: OCT- the story, OCT+ its scores too */
        led_breathe_want |= 1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP;
        if (BDOWN(BTN_OCT_DOWN)) { mn.sure = 0; mn.on = 0; snd_ui(79); return MA_DUORESET; }
        if (BDOWN(BTN_OCT_UP)) { mn.sure = 0; mn.on = 0; snd_ui(79); return MA_DUOWIPE; }
        if (BDOWN(BTN_GLO) || BDOWN(BTN_HOME) || mv) { mn.sure = 0; snd_ui(67); }   /* (neither: back to the list) */
        return MA_NONE;
    }
    if (BDOWN(BTN_GLO) || BDOWN(BTN_HOME)) { mn.on = 0; mn.mix = 0; snd_ui(67); return MA_NONE; }   /* (arcave.c: this press does not reopen it) */
    if (mn.mix) {                                /* the SOUND MIXER: KNOB 1-4 its levels; REC held, CHILD EAR PROTECTION; PLAY or
                                                    OCT- back to the list */
        int32_t k;
        for (k = 0; k < 4; k++) {
            int32_t d = in.enc[ENC_KNOB1 + k], v = iclamp(mxl[k] + d, 0, 8);
            if (!d) continue;
            if (v != mxl[k]) { mxl[k] = (uint8_t)v; mx_apply(); act = MA_CHANGED; }
            if (k == MXL_UI) { ui_quiet = !mxl[MXL_UI]; snd_ui(72 + v); }   /* (each: a sound of its kind, at its new level) */
            else { sy_cls = (uint8_t)(k == MXL_JUKE ? MXC_JUKE : k == MXL_ROCK ? MXC_ROCK : MXC_OWN); sfx(60 + 2 * v, 0, 260, k == MXL_ROCK ? W_SINE : W_TRI, 2600, 3, 60); }
#ifdef DINGHY_HOST
            printf("%6u ms  sound mixer: KNOB %d, level %d\n", fm1_ms, (int)k + 1, (int)v);
#endif
        }
        if (BHELD(BTN_REC)) {
            if (!mn.hold) snd_ui(60);
            if ((mn.hold += dt) >= MX_EAR_MS && mn.hold - dt < MX_EAR_MS) {
                sy_ear = !sy_ear; act = MA_CHANGED; snd_ui(sy_ear ? 84 : 67);
#ifdef DINGHY_HOST
                printf("%6u ms  sound mixer: CHILD EAR PROTECTION %s\n", fm1_ms, sy_ear ? "ON" : "OFF");
#endif
            }
        } else mn.hold = 0;
        if (ok || BDOWN(BTN_OCT_DOWN)) { mn.mix = 0; mn.hold = 0; snd_ui(67); }
        led_btn_want |= 1u << BTN_GLO; led_breathe_want |= 1u << BTN_REC;
        return act;
    }
    if (mv) {                                    /* (past a line that is not shown) */
        int32_t k = mn.sel, d = mv > 0 ? 1 : -1;
        do k += d; while (k >= 0 && k < MI_N && !mi_pickable(k));
        if (k >= 0 && k < MI_N) mn.sel = (uint8_t)k;
        mn.sure = 0; mn.hold = 0; snd_ui(64 + mn.sel);
#ifdef DINGHY_HOST
        printf("%6u ms  settings: line %d\n", fm1_ms, (int)mn.sel);
#endif
    }
    if (mn.sel == MI_WIPE) {                     /* the whole save: PLAY held three seconds, a bar filling */
        led_play_breathe = 1; led_btn_want |= 1u << BTN_GLO;
        if (BHELD(BTN_PLAY)) {
            if (!mn.hold) snd_ui(60);
            mn.hold += dt;
            if (mn.hold >= 3000) { mn.hold = 0; mn.on = 0; return MA_WIPE; }
        } else mn.hold = 0;
        return MA_NONE;
    }
    if (ok && !ch) ch = 1;
    if (ch) {
        int d = ch > 0 ? 1 : -1;
        switch (mn.sel) {
        case MI_DEV: if (ok) mn.dev = 1; break;
        case MI_ROOM: if (ok) { mn.on = 0; act = MA_ROOM; } break;
        case MI_PROFILE: if (ok) { mn.on = 0; act = MA_PROFILE; } break;
        case MI_TELE: if (ok) { mn.on = 0; act = MA_TELE; } break;
        case MI_BT: act = MA_BT; break;          /* (arcave.c turns the radio and keeps the setting) */
        case MI_LANG: if (lang_step(d) >= 0) act = MA_CHANGED; else snd_ui(76); break;   /* (English all there is here: the languages card) */
        case MI_TEXT: tsize = (uint8_t)((tsize + 3 + d) % 3); act = MA_CHANGED; break;
        case MI_MIX: if (ok) { mn.mix = 1; mn.hold = 0; } break;
        case MI_FXH: fx_init(); FXK_FLAGS ^= 1u; pf_dirty = 1; break;   /* FX HELPERS (ac_sheet.h) */
        case MI_LOOK: set_look(look_i + 1); act = MA_CHANGED; break;
        case MI_LINK: link_id = (uint8_t)((link_id + 5 + d) % 5); act = MA_CHANGED; break;
        case MI_ABOUT: mn.about = 1; mn.win = 0; break;
        case MI_REPLAY: if (ok) { mn.on = 0; act = MA_REPLAY; } break;
        case MI_SKIP: if (ok) { mn.on = 0; act = MA_SKIP; } break;
        case MI_DUORESET: if (ok) mn.sure = 1; break;   /* (the question, over the list) */
        }
        snd_ui(79);
    }
    led_btn_want |= 1u << BTN_GLO;
    return act;
}
/* LANGUAGE's name on its line: in this language while the line is selected; otherwise each language's word for it in
   turn (a second and a half each), so someone who cannot read this one sees their own come round */
static __attribute__((noinline)) const char *mi_lang_lab(void) { return mn.sel == MI_LANG ? TR(T_LANGUAGE) : LG_WORD[(fm1_ms / 1500u + lang) % LG_KNOWN]; }
/* its globe, 11 x 11 with (x, y) its middle: a ring, the middle meridian as an ellipse, the equator */
static __attribute__((noinline)) void mi_globe(int32_t x, int32_t y, col_t c)
{
    static const uint16_t G[11] = {0x0F8, 0x326, 0x451, 0x489, 0x489, 0x7FF, 0x489, 0x489, 0x451, 0x326, 0x0F8};
    int32_t i, j;
    for (i = 0; i < 11; i++) for (j = 0; j < 11; j++) if (G[i] >> j & 1u) grect(x - 5 + j, y - 5 + i, 1, 1, c);
}
/* ---- the languages card (docs/LANGUAGES.md §4): on an FM-1 with English and no pack, when OCT on the title or PRESETS
 * on the LANGUAGE line asks for another language; and once at power-on when the save's language has no pack here. No
 * sentence on it: the globe, every language that has a pack by its own name (each reader's own word), the one the save
 * wants lit, and a QR code of the site's LANGUAGES page, where a pack is sent from. Any button, key or knob closes it */
static void lang_card_input(int32_t dt)
{
    uint32_t e;
    if (!lp_card_on) return;
    lp_card_t += (uint32_t)dt;
    if (lp_card_t > 400u && (in.bdown || in.kdown || in.any_knob)) { lp_card_on = 0; snd_ui(67); }
    else if (lp_card_t > 60000u) lp_card_on = 0;
    in.bdown = in.bup = in.kdown = 0; in.any_knob = 0; in.hikey = -1; in.hop = -1;   /* (nothing under it hears them) */
    for (e = 0; e < 7u; e++) in.enc[e] = 0;
}
static __attribute__((noinline)) void lang_card_draw(void)
{
    int32_t i, j, a = imin(256, (int32_t)lp_card_t * 256 / 250), x0 = 135, y0 = 72, m = 3;
    TCH_COVER(); TCH_AT(0, 0, AC_W, AC_H, TCH_BTN, BTN_PLAY);   /* (touch: anywhere closes it, as any button does) */
    galpha(a);
    grect(0, 0, AC_W, AC_H, th->bg);
    SIDE_RECT(0, AC_H, th->bg);                  /* (the wide picture: the card's ground to the edges, coming in with it) */
    for (i = 0; i < 11; i++) for (j = 0; j < 11; j++)   /* the globe, twice its size on the LANGUAGE line */
        if (((i == 0 || i == 10) ? 0x0F8u : (i == 1 || i == 9) ? 0x326u : (i == 2 || i == 8) ? 0x451u : i == 5 ? 0x7FFu : 0x489u) >> j & 1u)
            grect(109 + 2 * j, 8 + 2 * i, 2, 2, th->text);
    for (i = 1; i < (int32_t)LG_KNOWN; i++) {     /* the names, the one wanted lit */
        int lit = lp_card_want == (uint8_t)i;
        if (lit && (fm1_ms / 400u) & 1u) gtext(2, 46 + 26 * (i - 1), "\xE2\x86\x92", th->text, 2);
        gtext(lit ? 16 : 8, 46 + 26 * (i - 1), LG_NAME[i], lit ? th->text : th->mute, 2);
    }
    grect(x0 - 2 * m, y0 - 2 * m, (LG_QR_N + 4) * m, (LG_QR_N + 4) * m, HEXC(0xffffff));   /* the QR code, its quiet edge */
    for (i = 0; i < LG_QR_N; i++)
        for (j = 0; j < LG_QR_N; j++)
            if (LG_QR[i] >> j & 1u) grect(x0 + m * j, y0 + m * i, m, m, HEXC(0x000000));
    galpha(256);
}
/* the SOUND MIXER's page: four sliders side by side, each its name, its KNOB and its level; under them CHILD EAR
   PROTECTION, ON or OFF, and how it is set, a bar filling while REC is held. Each text at the size set, a size smaller
   where it does not fit (a slider's name: its longest word in its column) */
static int32_t mx_wordw(const char *s, int32_t sc)   /* the widest word of s */
{
    char b[24]; int32_t w = 0, n = 0;
    for (;; s++) {
        if (*s && *s != ' ' && n < 23) { b[n++] = *s; continue; }
        b[n] = 0; w = imax(w, gtextw(b, sc)); n = 0;
        if (!*s) return w;
    }
}
static __attribute__((noinline)) void mx_draw(void)
{
    static const uint16_t NM[4] = {T_MIX_JUKE, T_MIX_UI, T_MIX_ROCK, T_MIX_MAIN};
    int32_t sh = ts(2, 4), sf = ts(1, 2), k, y0 = 6 + TLH(sh) + 4, lsc = sf, lh = 0, by, seg, ea = sf, hs = sf, ey, foot = 238 - TLH(sf);
    const char *on = TR(sy_ear ? T_ON : T_OFF);
    for (k = 0; k < 4; k++) while (lsc > 1 && mx_wordw(TR(NM[k]), lsc) > 56) lsc--;
    for (k = 0; k < 4; k++) lh = imax(lh, gblock_h(56, TR(NM[k]), lsc));
    while (ea > 1 && gtextw(TR(T_EAR), ea) + gtextw(" ", ea) + gtextw(on, ea) > 232) ea--;
    while (hs > 1 && gblock_h(224, TR(T_MIX_EAR), hs) > 2 * TLH(hs)) hs--;
    by = y0 + lh + 12;
    seg = iclamp((foot - 4 - 9 - gblock_h(224, TR(T_MIX_EAR), hs) - TLH(ea) - 6 - 14 - by) / 8, 4, 9);   /* (the sliders as tall as there is room) */
    grect(4, y0 - 2, 232, foot - y0, th->panel);
    gfit(120, 6 + 2 * sh, 232, TR(T_MIX), th->text, sh);
    for (k = 0; k < 4; k++) {
        int32_t cx = 31 + k * 59, j, v = mxl[k];
        col_t c = th->caps[(k + 1) % 5];
        char nb[8] = "KNOB 1"; nb[5] = (char)('1' + k);
        gblock(cx - 28, y0 + 2, 56, TR(NM[k]), th->text, lsc, 1);
        gtextc(cx, by - 9, nb, th->mute, 1);
        TCH_AT(cx - 29, by - 2, 58, 8 * seg + 14, TCH_ENC, TCHE(ENC_KNOB1 + k, 6, TCHE_V));   /* (touch: a slider dragged up or down) */
        for (j = 0; j < 8; j++) {
            galpha(j < v ? 256 : 70);
            grect(cx - 12, by + (7 - j) * seg, 24, seg - 2, j < v ? c : th->mute);
        }
        galpha(256);
        { char b[2] = {(char)('0' + v), 0}; gtextc(cx, by + 8 * seg + 2, b, v ? c : th->mute, 1); }
    }
    ey = by + 8 * seg + 14;
    {
        int32_t w = gtextw(TR(T_EAR), ea) + gtextw(" ", ea) + gtextw(on, ea), x = 120 - w / 2;
        x = gtext(x, ey, TR(T_EAR), th->text, ea) + gtextw(" ", ea);
        gtext(x, ey, on, sy_ear ? th->caps[0] : th->mute, ea);
    }
    ey += TLH(ea) + 2;
    TCH_AT(4, ey - 2, 232, gblock_h(224, TR(T_MIX_EAR), hs) + 12, TCH_BTN, BTN_REC);   /* (touch: held, as REC is) */
    gblock(8, ey, 224, TR(T_MIX_EAR), th->mute, hs, 1);
    ey += gblock_h(224, TR(T_MIX_EAR), hs) + 2;
    gbox(40, ey, 160, 7, th->mute);
    grect(42, ey + 2, 156 * imin(mn.hold, MX_EAR_MS) / MX_EAR_MS, 3, th->caps[0]);
    gfit(120, foot + 2 * sf, 232, TR(T_CLOSE), th->pad, sf);
    TCH_AT(16, foot, 208, TLH(sf) + 2, TCH_BTN, BTN_GLO);
}
/* (2026-12-14, round 3, Ben: "a deeper dev measurement system ... takes a snapshot or logs of the instrument settings
   when the cores are pushed too far ... a longer session of testing and then forward the results") the LOG: a busy
   moment begins when a callback takes more than DEV_LG_AT of its time (S over 90%) and lasts DEV_LG_MS; its busiest
   callback (ac_synth.h sy_lg) and, from its first frame, each place's instrument and settings. The DEV_LG_N busiest kept,
   the busiest first (until the FM-1 is turned off); all of them counted. The records in the pool (not cleared at start:
   only the first dev_lg_n are read) */
#define DEV_LG_N 12
#define DEV_LG_AT 900u
#define DEV_LG_MS 3000u
typedef struct { uint8_t id, algo, preset, sel, fl, k[4]; } dev_lp_t;   /* id: 0 the firmware's own, else the loaded one's + 1;
                                                    fl: 1 playing, 2 SEQ, 4 ARP, 8 LFO */
typedef struct { uint32_t ms; uint16_t s, c, w; uint8_t on, mv, c2, q, qm, f, cut, nv[4]; dev_lp_t pl[4]; } dev_lg_rec_t;
static dev_lg_rec_t dev_lg[DEV_LG_N + 1] AC_POOL;   /* ([DEV_LG_N]: the moment going on) */
static uint8_t dev_lg_n;
static uint32_t dev_lg_all, dev_lg_t0, dev_lg_cut0;   /* busy moments since power-on; when this one began (0: none going) */
static int32_t dev_lg_pages(void) { return imax(1, (dev_lg_n + 1) / 2); }
static void dev_log_tick(void)
{
    dev_lg_rec_t *r = &dev_lg[DEV_LG_N];
    uint32_t now = fm1_ms, j, k;
#ifdef DINGHY_HOST
    if (getenv("DEVLOG") && now > 2500u && !dev_lg_t0 && (now / 1000u) % 4u == 0u) {   /* (tests/scripts/devlog.txt: a busy moment every 4 s) */
        sy_lg.s = (uint16_t)(905u + now / 1000u * 37u % 500u); sy_lg.c = (uint16_t)(sy_lg.s - 60u); sy_lg.w = 230; sy_lg.on = 22; sy_lg.mv = 6; sy_lg.c2 = 4; sy_lg.q = 9;
        for (k = 0; k < 4u; k++) sy_lg.nv[k] = (uint8_t)(3u + k);
    }
#endif
    if (!dev_lg_t0) {
        if (sy_lg.s <= DEV_LG_AT) { sy_lg.s = 0; return; }
        dev_lg_t0 = now ? now : 1u; dev_lg_cut0 = sy_dv_cut;   /* a busy moment begins: what each place is doing */
        r->ms = now; r->f = (uint8_t)imin((ac_ft[0] + 4u) / 8u, 255);
        for (j = 0; j < 4u; j++) {
            const rinst_t *ri_ = &ri[j];
            dev_lp_t *p = &r->pl[j];
            p->id = (uint8_t)(mi_on((int)j) ? mi_was[j] : 0u);
            p->algo = ri_->algo; p->preset = ri_->preset; p->sel = ri_->sel;
            p->fl = (uint8_t)((ri_->run ? 1u : 0u) | (ri_->seq ? 2u : 0u) | (ri_->arp ? 4u : 0u) | (ri_->lfo_on ? 8u : 0u));
            for (k = 0; k < 4u; k++) p->k[k] = ri_->k[k];
        }
        return;
    }
    if (now - dev_lg_t0 < DEV_LG_MS) return;
    dev_lg_t0 = 0; dev_lg_all++;                 /* it is over: its busiest callback */
    r->s = sy_lg.s; r->c = sy_lg.c; r->w = sy_lg.w; r->on = sy_lg.on; r->mv = sy_lg.mv; r->c2 = sy_lg.c2; r->q = sy_lg.q; r->qm = sy_lg.qm;
    for (k = 0; k < 4u; k++) r->nv[k] = sy_lg.nv[k];
    r->cut = (uint8_t)imin((int32_t)(sy_dv_cut - dev_lg_cut0), 255);
    sy_lg.s = 0;
    for (k = dev_lg_n; k > 0u && dev_lg[k - 1u].s < r->s; k--) if (k < DEV_LG_N) dev_lg[k] = dev_lg[k - 1u];   /* (the busiest first) */
    if (k < DEV_LG_N) { dev_lg[k] = *r; if (dev_lg_n < DEV_LG_N) dev_lg_n++; }
}
static const char *dev_lg_name(const dev_lp_t *p, int j)   /* the instrument's short name, if it is still there; else its number */
{
    static const char *const NM[4] = {"ROOTS", "GEODE", "RACK", "SEAM"};
    static char b[6];
    char *e;
    if (!p->id) return NM[j & 3];
    if (mi_on(j) && mi_was[j] == p->id) return ri_short(j);
    e = dev_s(b, "#"); e = dev_n(e, p->id - 1u); *e = 0;
    return b;
}
static __attribute__((noinline)) void dev_log_draw(void)   /* two moments a page: the time since power-on, S C WAIT; the
                                                    notes; then each place: name, its notes, the four knobs, SELECT, the
                                                    devices on (S SEQ, A ARP, L LFO; - none, OFF stopped), its layout; SH the second core's share
                                                    of 32, the voices in their own waves / the MUTABLE notes, CUT THE DRUM MILL's notes faded (the picture's ms is
                                                    kept, not shown: 41 in every one of Ben's first LOG) */
{
    char t[48], *b;
    int32_t sh = ts(2, 4), sf = ts(1, 2), y, pg = (int32_t)mn.dev - 2, i, j, k, lh = TLH(1) + 2;
    TCH_AT(0, 0, AC_W, AC_H, TCH_SWIPE, TCHS(TCHB1(BTN_GLO), TCHB1(BTN_GLO), TCHB1(BTN_GLO)));
    gveil(th->bg, 25); gveil(th->bg, 25);        /* (darker: read in a photo) */
    b = dev_s(t, "LOG "); b = dev_n(b, (uint32_t)pg + 1u); *b++ = '/'; b = dev_n(b, (uint32_t)dev_lg_pages()); *b = 0;
    gfit(120, 6 + 2 * sh, 232, t, th->caps[3], sh);
    y = 6 + TLH(sh) + 6;
    b = dev_s(t, "BUSY MOMENTS (S OVER 90%): "); b = dev_n(b, dev_lg_all); *b = 0;
    gtext(12, y, t, th->mute, 1);
    y += lh + 4;
    if (!dev_lg_n) gtext(12, y, "NONE YET", th->text, 1);
    for (i = pg * 2; i < pg * 2 + 2 && i < dev_lg_n; i++) {
        const dev_lg_rec_t *r = &dev_lg[i];
        uint32_t sec = r->ms / 1000u;
        b = dev_s(t, "#"); b = dev_n(b, (uint32_t)i + 1u); *b++ = ' '; b = dev_n(b, sec / 60u); *b++ = ':';
        *b++ = (char)('0' + sec % 60u / 10u); *b++ = (char)('0' + sec % 10u);
        b = dev_s(b, "  S "); b = dev_n(b, DEV_PC(r->s)); b = dev_s(b, "% C "); b = dev_n(b, DEV_PC(r->c));
        b = dev_s(b, "% WAIT "); b = dev_n(b, DEV_PC(r->w)); *b++ = '%'; *b = 0;
        gtext(12, y, t, th->pad, 1); y += lh;
        b = dev_s(t, "NOTES "); b = dev_n(b, r->on); b = dev_s(b, " MUT "); b = dev_n(b, r->mv); b = dev_s(b, " CORE2 "); b = dev_n(b, r->c2);
        b = dev_s(b, " SH"); b = dev_n(b, r->q); *b++ = '/'; b = dev_n(b, r->qm); b = dev_s(b, " CUT "); b = dev_n(b, r->cut); *b = 0;
        gtext(12, y, t, th->text, 1); y += lh;
        for (j = 0; j < 4; j++) {
            const dev_lp_t *p = &r->pl[j];
            const char *al = 0;
            if (p->id == (uint8_t)(mi_on(j) ? mi_was[j] : 0u) && RD[j] && RD[j]->algos && p->algo < RD[j]->nalgo) al = RD[j]->algos[p->algo];
            b = dev_s(t, dev_lg_name(p, j)); *b++ = ' '; b = dev_n(b, r->nv[j]); b = dev_s(b, "N K");
            for (k = 0; k < 4; k++) { *b++ = ' '; b = dev_n(b, p->k[k]); }
            b = dev_s(b, " SEL"); b = dev_n(b, p->sel); *b++ = ' ';
            if (!(p->fl & 1u)) b = dev_s(b, "OFF");
            else { *b++ = p->fl & 2u ? 'S' : '-'; *b++ = p->fl & 4u ? 'A' : '-'; *b++ = p->fl & 8u ? 'L' : '-'; }
            *b++ = ' ';
            if (al) { for (k = 0; k < 9 && al[k]; k++) *b++ = al[k]; } else { *b++ = 'P'; b = dev_n(b, p->algo); }
            *b = 0;
            gtext(18, y, t, th->mute, 1); y += lh;
        }
        y += 6;
    }
    gfit(120, 238 - TLH(sf) + 2 * sf, 232, "SELECT PAGE   GLO BACK", th->pad, sf);
#ifdef DINGHY_HOST
    { static uint8_t said; if (!said && getenv("DEVLOG")) { said = 1; printf("%6u ms  LOG page: %u kept, %u busy\n", fm1_ms, (unsigned)dev_lg_n, (unsigned)dev_lg_all); } }
#endif
}
/* the DEV page (2026-12-14, round 2): the FM-1's measures, live, the room playing on under it. Each share of the time in
   percent, now / the most since PLAY last set it to 0. S the sound on the first core, its parts under it (STEP the clock and
   notes starting, VOICES those it makes, WAIT for the second core, FX EFFECT, hum, echo and reverb, OUT the limiter); C
   the second core (or OFF and why: docs/SECOND-CORE.md); NOTES sounding now / the most, of them MUTABLE and on CORE 2;
   LATE the MUTABLE notes begun a block or two late (no more than two begin in one), FADED the tails faded for time; F how
   long a picture takes in ms, M and D of it the instruments' steps and the drawing (ALL FOUR after the /) */
static __attribute__((noinline)) void dev_draw(void)
{
    static const char *const PN[SY_PF_N] = {"STEP", "VOICES", "WAIT", "FX", "OUT"};
    static const char *const RN[5] = {"SOUNDING", "MUTABLE", "ON CORE 2", "LATE", "FADED"};
    char t[2][24], v[16], *b;
    int32_t sh = ts(2, 4), sf = ts(1, 2), sb = 2, y, i, lh = TLH(1) + 5;
    uint32_t rv[5][2];
#ifdef DINGHY_HOST
    if (getenv("ABOUTLOAD")) { sy_load = 120; sy_load_pk = 311; ac_fs[0][0] = 52 * 80; ac_fs[1][0] = 53 * 80; ac_fs[0][1] = 30 * 80; ac_fs[1][1] = 38 * 80; }   /* (tests/roomclock_test.sh: as an FM-1, which measures) */
#endif
    TCH_AT(0, 0, AC_W, AC_H, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), TCHB1(BTN_OCT_DOWN)));
    gveil(th->bg, 25); gveil(th->bg, 25);        /* (darker: read in a photo) */
    gfit(120, 6 + 2 * sh, 232, "DEV", th->caps[3], sh);
    y = 6 + TLH(sh) + 8;
    /* the two that matter most, large: S and C, now / the most */
    b = dev_pair(t[0], "S ", DEV_PC(sy_load), DEV_PC(sy_load_pk), 1); *b = 0;
    b = t[1];
    if (sy_c1_why == 255u) b = dev_s(b, "C NONE");
    else if (sy_c1_why) { b = dev_s(b, "C OFF "); b = dev_n(b, sy_c1_why); }
    else b = dev_pair(b, "C ", DEV_PC(sy_c1_load), DEV_PC(sy_c1_pk), 1);
    *b = 0;
    gtext(12, y, t[0], sy_load > 1000u ? th->caps[0] : th->text, sb);
    gtextr(228, y, t[1], sy_c1_why && sy_c1_why != 255u ? th->caps[0] : th->text, sb);
    y += TLH(sb) + 4;
    b = dev_s(t[0], "LAST 3 SECONDS: S "); b = dev_n(b, DEV_PC(sy_load_recent())); *b++ = '%';
    if (!sy_c1_why) { b = dev_s(b, "  SHARE "); b = dev_n(b, sy_c2_q); *b++ = '/'; b = dev_n(b, 32u - sy_c1_q); }   /* (round 3: the second core's) */
    *b = 0;
    gtext(12, y, t[0], th->mute, 1);
    y += lh + 4;
    /* then small, two columns: the first core's parts (now / most); the notes */
    gtext(12, y, "CORE 1", th->pad, 1); gtext(130, y, "NOTES", th->pad, 1);
    y += lh;
    rv[0][0] = sy_dv_on; rv[0][1] = sy_dv_on_pk; rv[1][0] = sy_dv_mv; rv[2][0] = sy_dv_c2v; rv[3][0] = sy_dv_late; rv[4][0] = sy_dv_fade;
    for (i = 0; i < 5; i++) {
        b = dev_pair(v, "", DEV_PC(sy_pf[i]), DEV_PC(sy_pf_pk[i]), 1); *b = 0;
        gtext(12, y, PN[i], th->mute, 1); gtextr(112, y, v, th->text, 1);
        b = i ? dev_n(v, rv[i][0]) : dev_pair(v, "", rv[0][0], rv[0][1], 0); *b = 0;
        gtext(130, y, RN[i], th->mute, 1); gtextr(228, y, v, th->text, 1);
        y += lh;
    }
    y += 4;
    b = dev_pair(t[0], "PICTURE MS  F ", (ac_ft[0] + 4u) / 8u, (ac_ft[1] + 4u) / 8u, 0);
    b = dev_pair(b, "  M ", (ac_fs[0][0] + 40u) / 80u, (ac_fs[1][0] + 40u) / 80u, 0);
    *b = 0; gtext(12, y, t[0], th->mute, 1);
    b = dev_pair(t[1], "D ", (ac_fs[0][1] + 40u) / 80u, (ac_fs[1][1] + 40u) / 80u, 0); *b = 0;
    gtextr(228, y, t[1], th->mute, 1);
    y += lh + 6;
    gtext(12, y, dev_bar ? "TOP BAR NUMBERS: ON" : "TOP BAR NUMBERS: OFF", th->pad, sf);
    gfit(120, 238 - 2 * TLH(sf) + 2 * sf, 232, PB " ZERO THE MOST   PRESETS TOP BAR", th->mute, sf);
    gfit(120, 238 - TLH(sf) + 2 * sf, 232, "SELECT LOG   GLO BACK", th->pad, sf);
#ifdef DINGHY_HOST
    { static uint8_t said; if (!said && getenv("ABOUTLOAD")) {
        char f[48];
        b = dev_pair(f, "F ", (ac_ft[0] + 4u) / 8u, (ac_ft[1] + 4u) / 8u, 0);
        b = dev_pair(b, " M ", (ac_fs[0][0] + 40u) / 80u, (ac_fs[1][0] + 40u) / 80u, 0);
        b = dev_pair(b, " D ", (ac_fs[0][1] + 40u) / 80u, (ac_fs[1][1] + 40u) / 80u, 0); *b = 0;
        b = dev_pair(t[0], "S ", DEV_PC(sy_load), DEV_PC(sy_load_pk), 1); *b = 0;
        b = t[1];
        if (sy_c1_why == 255u) b = dev_s(b, "C NONE"); else if (sy_c1_why) b = dev_s(b, "C OFF"); else b = dev_pair(b, "C ", DEV_PC(sy_c1_load), DEV_PC(sy_c1_pk), 1);
        *b = 0;
        said = 1; printf("%6u ms  DEV page: %s | %s | %s\n", fm1_ms, t[0], t[1], f); } }
#endif
}
static __attribute__((noinline)) void menu_draw(void)   /* (its own function: inside arcave_frame it cost twice its size) */
{
    static const int LAB[MI_N] = {T_MR_NAME, T_MR_NAME, T_PROFILE, T_TELE, T_LANGUAGE, T_TEXTSIZE, T_MIX, T_LOOK, T_LINK, T_BT, T_ABOUT, T_REPLAY, T_SKIP, T_DUO_RESET, T_FXH, T_VERSION, T_WIPE_ALL};
    static const int BTS[5] = {T_OFF, T_BT_START, T_BT_ADV, T_BT_CONN, T_BT_FAIL};
    int bt_up = mn.sel == MI_BT && bt_state() != BT_OFF && bt_state() != BT_NONE;   /* the radio's line, and it is doing something */
    static const int LKS[4] = {T_LINK_ALONE, T_LINK_FOLLOW, T_LINK_LEAD, T_LINK_CLOCK};
    int32_t i, y, sh = ts(2, 4), sf = ts(1, 2), rh, vis, first, y0, foot;
    gveil(th->bg, 25);
    TCH_COVER();                                  /* (touch: over the game, only the settings) */
    if (mn.about) {
        TCH_AT(0, 0, AC_W, AC_H, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), TCHB1(BTN_OCT_DOWN)));   /* (touch: a page on, or back) */
        static char buf[320];
        const char *s = TR(T_ABOUT_1 + mn.about - 1), *rest = 0;
        int32_t n = 0, sc = ts(2, 4), top, room;
        while (*s && n < 240) buf[n++] = *s++;
        if (mn.about == 4) {                     /* the version; and the battery's raw reading (to set its scale by) */
            s = APP_VER; while (*s && n < 260) buf[n++] = *s++;
            if (batt_raw >= 0) { int32_t v = batt_raw; buf[n++] = ' '; buf[n++] = 'B'; buf[n++] = (char)('0' + v / 1000 % 10); buf[n++] = (char)('0' + v / 100 % 10); buf[n++] = (char)('0' + v / 10 % 10); buf[n++] = (char)('0' + v % 10); }
            /* (the sound's and the pictures' measures: the DEV page since 2026-12-14, dev_draw) */
        }
        buf[n] = 0;
#ifdef DINGHY_HOST
#endif
        gfit(120, 6 + 2 * sh, 232, "FM-ARCAVE", th->caps[3], sh);
        top = 6 + TLH(sh) + 4; room = 238 - TLH(sf) - 4 - top;
        gtext_wrap(12, top + 2 * sc, 216, buf + imin(mn.win, n), th->text, sc, TLH(sc), -1, 0, 0, 1, imax(1, room / TLH(sc)), &rest);
        mn.rest = *rest ? (int32_t)(rest - (buf + imin(mn.win, n))) : 0;
        for (i = 0; i < 4; i++) grect(10 + i * 10, 232 - 2 * sf, 6, 2 * sf, i == mn.about - 1 ? th->pad : th->mute);
        gtextr(230, 238 - TLH(sf) + 2 * sf, mn.rest ? PB " \xE2\x86\x93" : PB " \xE2\x86\x92", th->pad, sf);
        return;
    }
    if (mn.mix) { mx_draw(); return; }
    if (mn.dev > 1u) { dev_log_draw(); return; }
    if (mn.dev) { dev_draw(); return; }
    {   /* the title, and the FM-1's battery in the top right corner (when there is one to read) */
        int32_t bp = batt_pct();
        gfit(120, 6 + 2 * sh, bp >= 0 ? 160 : 232, TR(T_SETTINGS), th->text, sh);
        if (bp >= 0 && !(batt_low && (fm1_ms / 500u) & 1u)) batt_draw(237, 3, bp, 1, th->mute, th->caps[0]);
    }
    y0 = 6 + TLH(sh) + 6;
    /* the foot: what the selected line has to say (or which knob does what), and how to close */
    foot = 238 - TLH(sf);
    /* (the radio: the name a computer lists it under, in the place of how to close) */
    gfit(120, foot + 2 * sf, 232, bt_up && bt_name()[0] ? bt_name() : TR(T_CLOSE), th->pad, sf);
    TCH_AT(16, foot, 208, TLH(sf) + 2, TCH_BTN, BTN_GLO);   /* (touch: "GLO: close" closes) */
    foot -= TLH(sf);
    if (bt_up) gfit(120, foot + 2 * sf, 232, TR(BTS[imin(bt_state(), 4)]), bt_state() == BT_FAILED ? th->caps[0] : th->caps[3], sf);   /* what it is doing */
    else
    gfit(120, foot + 2 * sf, 232, mn.sel == MI_LINK && link_id ? TR(LKS[lk.state]) : 
         "ALGORITHM \xE2\x86\x91\xE2\x86\x93   OCT+ OK", mn.sel == MI_LINK && link_id ? th->caps[3] : th->mute, sf);
    /* the lines: as many as fit, the list moving under the selected one. A line too long for the size wraps its
     * name onto a second row rather than shrink (small print is what the size setting is there to avoid) */
    {
        int32_t hs[MI_N], scs[MI_N], lw[MI_N], smin = imin(sh, ts(1, 2)), room = foot - 4 - y0, tot;
        const char *vals[MI_N];
        static char idb[2];
        rh = TLH(sh) + 6;
        for (i = 0; i < MI_N; i++) {
            const char *lab = i == MI_DEV ? "DEV" : i == MI_LANG ? mi_lang_lab() : TR(LAB[i]), *val = "";
            int32_t sc = sh;
            if (!mi_shown(i)) { vals[i] = val; scs[i] = sc; lw[i] = 216; hs[i] = 0; continue; }
            if (i == MI_PROFILE) val = pf_named() ? pf.name : "\xE2\x86\x92";
            else if (i == MI_TELE || i == MI_ROOM || i == MI_MIX || i == MI_DEV) val = "\xE2\x86\x92";
            else if (i == MI_BT) val = TR(pf.flags & PF_BT ? T_ON : T_OFF);
            else if (i == MI_VER) val = APP_VER;
            else if (i == MI_LANG) val = TR(T_LANG);
            else if (i == MI_TEXT) val = TR(T_SMALL + tsize);
            else if (i == MI_FXH) val = TR((FXK_FLAGS & 0x81u) == 0x81u ? T_OFF : T_ON);
            else if (i == MI_LOOK) val = look_i ? "SLOW GLASS" : "BLACK OPAL";
            else if (i == MI_LINK) { if (link_id) { idb[0] = (char)('0' + link_id); idb[1] = 0; val = idb; } else val = TR(T_OFF); }
            if (i == MI_VER) sc = smin;          /* (small: something to read, not to set) */
            vals[i] = val;
            if (i == MI_PROFILE && pf_named() && gtextw(lab, sc) + gtextw(val, sc) + 14 > 216) {
                /* a long name: PLAYER PROFILE whole on its line, the name on a row under it at the right (Ben, 2026-11-29) */
                while (sc > smin && (gtextw(lab, sc) > 216 || gtextw(val, sc) > 216)) sc--;
                scs[i] = sc; lw[i] = -216;       /* (negative: the two-row kind) */
                hs[i] = imax(rh, gblock_h(216, lab, sc) + TLH(sc) + 8);
                continue;
            }
            while (sc > smin && gtextw(lab, sc) + gtextw(val, sc) + 14 > 216) sc--;
            scs[i] = sc; lw[i] = 216 - (val[0] ? gtextw(val, sc) + 10 : 0) - (i == MI_LANG ? 16 : 0);
            hs[i] = imax(rh, gblock_h(lw[i], lab, sc) + 8);
        }
        first = mn.sel;                          /* the selected line, then lines after it, then before it, while there is room */
        tot = hs[mn.sel]; vis = 1;
        while (first + vis < MI_N && tot + hs[first + vis] <= room && first + vis <= mn.sel + 1) { tot += hs[first + vis]; vis++; }
        while (first > 0 && tot + hs[first - 1] <= room) { first--; tot += hs[first]; vis++; }
        while (first + vis < MI_N && tot + hs[first + vis] <= room) { tot += hs[first + vis]; vis++; }
        for (i = first, y = y0; i < first + vis; y += hs[i], i++) {
            const char *lab = i == MI_DEV ? "DEV" : i == MI_LANG ? mi_lang_lab() : TR(LAB[i]);
            int32_t sel = i == mn.sel, two = lw[i] < 0, bh = gblock_h(two ? 216 : lw[i], lab, scs[i]), gx = i == MI_LANG ? 16 : 0;
            if (!hs[i]) continue;
            if (sel) { grect(6, y, 228, hs[i] - 2, th->panel); gbox(6, y, 228, hs[i] - 2, i == MI_WIPE ? th->caps[0] : th->pad); }
            if (gx) mi_globe(17, y + (hs[i] - 2) / 2, sel ? th->pad : th->mute);   /* LANGUAGE's globe */
            /* (touch: a line is gone to and OK pressed; a swipe right, a value back) */
            TCH_AT(6, y, 228, hs[i] - 2, TCH_IF(i != MI_VER, TCH_LINE), TCHL(i, sel, ENC_SELECT, ENC_SELECT, BTN_PLAY, TCHL_BACK | (i == MI_WIPE ? TCHL_HOLD : 0)));
            if (two) {                           /* the label, then the name under it at the right */
                int32_t yt = y + (hs[i] - 2 - bh - TLH(scs[i])) / 2;
                gblock(12, yt, 216, lab, sel ? th->text : th->mute, scs[i], 0);
                gtextr(228, yt + bh + (TLH(scs[i]) - 5 * scs[i]) / 2 + 1, vals[i], sel ? th->pad : th->mute, scs[i]);
                continue;
            }
            gblock(12 + gx, y + (hs[i] - 2 - bh) / 2, lw[i] - gx, lab, sel ? th->text : th->mute, scs[i], 0);
            gtextr(228, y + (hs[i] - 2 - 5 * scs[i]) / 2 + 1, vals[i], sel ? th->pad : th->mute, scs[i]);
        }
    }
    if (first > 0) gtextc(120, y0 - 6, "\xE2\x86\x91", th->mute, 1);
    if (first + vis < MI_N) gtextc(120, foot - 5, "\xE2\x86\x93", th->mute, 1);
    if (mn.sel == MI_WIPE) {                     /* what holding PLAY here does, and a bar that fills while it is held */
        int32_t a = ts(1, 3), h = gblock_h(204, TR(T_WIPE), a), yb = y0 + 2;
        grect(8, yb, 224, h + 30, th->panel); gbox(8, yb, 224, h + 30, th->caps[0]);
        TCH_AT(8, yb, 224, h + 30, TCH_LINE, TCHL(MI_WIPE, 1, ENC_SELECT, ENC_SELECT, BTN_PLAY, TCHL_HOLD));   /* (touch: held, as PLAY is) */
        gblock(18, yb + 6, 204, TR(T_WIPE), th->text, a, 1);
        gbox(30, yb + h + 14, 180, 9, th->mute);
        grect(32, yb + h + 16, 176 * imin(mn.hold, 3000) / 3000, 5, th->caps[0]);
    }
    if (mn.sure) {                               /* START UNDERSONG OVER: which. OCT- and OCT+ as keys, each with its answer */
        static const int ANS[2] = {T_DUO_R_STORY, T_DUO_R_ALL};
        static const char *const KEY[2] = {"OCT-", "OCT+"};
        int32_t a = ts(1, 2), st = ts(2, 3), hh[2], tot, yb, k, ht = gblock_h(208, TR(T_DUO_RESET), st);
        while (st > a && ht > 2 * TLH(st)) { st--; ht = gblock_h(208, TR(T_DUO_RESET), st); }   /* (two lines at most) */
        for (k = 0; k < 2; k++) hh[k] = imax(24, gblock_h(150, TR(ANS[k]), a) + 8);
        tot = 8 + ht + 8 + hh[0] + 6 + hh[1] + 8 + TLH(a) + 6;
        yb = imax(4, 120 - tot / 2);
        galpha(200); grect(0, 0, AC_W, AC_H, th->bg); galpha(256);
        grect(8, yb, 224, tot, th->panel); gbox(8, yb, 224, tot, th->caps[0]); gbox(9, yb + 1, 222, tot - 2, th->caps[0]);
        gblock(16, yb + 8, 208, TR(T_DUO_RESET), th->text, st, 1);
        y = yb + 8 + ht + 8;
        for (k = 0; k < 2; k++) {
            int32_t bh = gblock_h(150, TR(ANS[k]), a), on = ipulse(fm1_ms + (uint32_t)k * 400u, 1200);
            galpha(170 + on * 86 / 256); gbox(16, y + (hh[k] - 20) / 2, 50, 20, k ? th->caps[0] : th->pad); galpha(256);
            gtextc(41, y + (hh[k] - 20) / 2 + 7, KEY[k], k ? th->caps[0] : th->pad, 1);
            gblock(74, y + (hh[k] - bh) / 2, 150, TR(ANS[k]), th->text, a, 0);
            TCH_AT(12, y, 216, hh[k], TCH_BTN, k ? BTN_OCT_UP : BTN_OCT_DOWN);   /* (touch: the answer, its button) */
            y += hh[k] + 6;
        }
        gfit(120, y + 2 + 2 * a, 210, TR(T_CLOSE), th->mute, a);
        TCH_AT(16, y, 208, TLH(a) + 4, TCH_BTN, BTN_GLO);
    }
}
