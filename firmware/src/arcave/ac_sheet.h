/* SPDX-License-Identifier: GPL-3.0-only */
/* Sheets laid over a paused game, and the FX button's effects.
 *   controls   HOME on the course: a lesson in the controls, each step shown and then waiting for the player to do it
 *              (ac_tutor.h). HOME in a machine: how that machine is played, the same way (ac_mtutor.h; REC from there goes
 *              back to the Arcave).
 *              HOME at the dish, once it has a tempo: what the song's four effects do. HOME again returns.
 *   scores     EDIT anywhere, or the board in the Arcave: the best score of each machine, the time played, the
 *              secrets found; any knob turns to CRYSTAL ROAD's page, every song's crystals and best (EDIT in that
 *              machine opens there). EDIT, PLAY or HOME closes.
 *   FX         one of a dozen pairs of picture and sound, a second long, over whatever is on the screen. */

enum { SH_NONE, SH_INTRO, SH_MACH, SH_SCORES, SH_FX };
enum { SA_NONE, SA_CLOSED, SA_LEAVE };
static struct { uint8_t on; int32_t t, scroll, max; } sh;   /* scroll: how far down a long page is; max: how far it goes */
static uint32_t play_s, play_ms;                 /* the time played: whole seconds (kept in the save) and the rest */

#include "ac_tutor.h"
#include "ac_mtutor.h"
static void sheet_open(int kind) { tp_begin(); if (kind == SH_MACH) mtutor_open(); if (kind == SH_INTRO) tu_open(); sh.on = (uint8_t)kind; sh.t = 0; sh.scroll = 0; sh.max = 0; snd_ui(74); sy_rumble_want = 0; }
static int sheet_tick(int32_t dt)
{
    sh.t += dt;
    if (sh.on == SH_SCORES) {
        if (BDOWN(BTN_EDIT) || BDOWN(BTN_PLAY) || BDOWN(BTN_HOME)) { sh.on = SH_NONE; snd_ui(67); return SA_CLOSED; }
        if (in.any_knob) {                       /* any knob: CRYSTAL ROAD's page, every song (and back) */
            int32_t p = iclamp(sh.scroll + (in.any_knob > 0 ? 1 : -1), 0, 1);
            if (p != sh.scroll) { sh.scroll = p; sh.t = 0; snd_ui(p ? 79 : 72); }
        }
        led_btn_want |= 1u << BTN_EDIT;
        return SA_NONE;
    }
    if (BDOWN(BTN_HOME)) { if (sh.on == SH_MACH) mtutor_close(); if (sh.on == SH_INTRO) G.tutored = 1; sh.on = SH_NONE; snd_ui(67); return SA_CLOSED; }
    if (sh.on == SH_MACH || sh.on == SH_FX) {    /* REC goes back to the Arcave; the effects' page may be longer than the
                                                    screen: any knob moves it, a line a click */
        if (BDOWN(BTN_REC)) { if (sh.on == SH_MACH) mtutor_close(); sh.on = SH_NONE; return SA_LEAVE; }
        if (sh.on == SH_FX && in.any_knob) sh.scroll = iclamp(sh.scroll + in.any_knob * TLH(ts(1, 3)), 0, sh.max);
        led_breathe_want |= 1u << BTN_REC;
    }
    if (sh.on == SH_MACH) mtutor_tick(dt);
    if (sh.on == SH_INTRO) tutor_tick(dt);
    led_breathe_want |= 1u << BTN_HOME;
    return SA_NONE;
}
/* lines one under another, centred, as large as the sheet has room for. ids: a text, -1 half a line of air,
 * -2 - k the k-th extra string; the colours go with them */
static void sheet_lines(const int *ids, const col_t *cols, int32_t n, const char *const *extra, int32_t y0, int32_t y1)
{
    int32_t a = ts(1, 3), k, h, y;
    for (;; a--) {
        h = 0;
        for (k = 0; k < n; k++) h += ids[k] == -1 ? TLH(a) / 2 : gblock_h(228, ids[k] <= -2 ? extra[-2 - ids[k]] : TR(ids[k]), a) + 2;
        if (h <= y1 - y0 || a == 1) break;
    }
    y = y0 + imax(0, (y1 - y0 - h) / 2);
    for (k = 0; k < n; k++) {
        if (ids[k] == -1) { y += TLH(a) / 2; continue; }
        y += gblock(6, y, 228, ids[k] <= -2 ? extra[-2 - ids[k]] : TR(ids[k]), cols[k], a, 1) + 2;
    }
}
/* a page's paragraphs from y down (a text's '\n' starts a new one), drawn or only measured; heads: each text's first
 * paragraph is a heading, in colour, with what follows close under it. Returns the height */
static int32_t sheet_pars(const int *ids, int32_t n, int32_t y, int draw, int heads)
{
    int32_t a = ts(1, 3), k, y0 = y;
    for (k = 0; k < n; k++) {
        const char *s = TR(ids[k]);
        int first = 1;
        while (*s) {
            char buf[160]; int32_t m = 0, hd = heads && first;
            while (*s && *s != '\n' && m < 158) buf[m++] = *s++;
            buf[m] = 0;
            if (*s == '\n') s++;
            y += (draw ? gblock(6, y, 222, buf, hd ? th->caps[(k + 1) % 5] : th->text, a, 1) : gblock_h(222, buf, a)) + (hd ? 2 : TLH(a) * 5 / 8);
            first = 0;
        }
    }
    return y - y0 - TLH(a) * 5 / 8;
}
/* a page of instructions over black: a name at the top, HOME and REC at the foot, and between them the paragraphs at the
 * size the settings ask for (never shrunk: what does not fit is reached with any knob, and a bar at the side says so) */
static void sheet_page(const char *name, col_t nc, const int *ids, int32_t n, int heads)
{
    int32_t fa = ts(1, 2), st = ts(2, 3), used, top, bot, h;
    AC_SIDES_BG(0);                              /* (the wide picture: black to the edges, its two rules on across) */
    grect(0, 0, AC_W, AC_H, 0);
    used = gfit(120, 4 + 2 * st, 232, name, nc, st);
    top = 4 + 2 * st + 5 * used + 7;
    bot = gfoot(238, TR(T_REC_BACK), th->mute, 0, fa);
    bot = gfoot(bot - 1, TR(T_HELP_RETURN), th->pad, 0, fa);
    if (sh.max > 0) {
        galpha(150 + ipulse((uint32_t)sh.t, 1400) * 106 / 256);
        bot = gfoot(bot - 1, TR(T_SCROLL), th->caps[3], 0, fa);
        galpha(256);
    }
    bot -= 5;
    grect(0, top - 4, AC_W, 1, th->mute); grect(0, bot + 2, AC_W, 1, th->mute);
    SIDE_RECT(top - 4, 1, th->mute); SIDE_RECT(bot + 2, 1, th->mute);
    h = sheet_pars(ids, n, 0, 0, heads);
    sh.max = imax(sh.max > 0 ? 1 : 0, h - (bot - top));   /* (once it scrolls it goes on scrolling: the hint's own line took room) */
    sh.scroll = iclamp(sh.scroll, 0, sh.max);
    gclip_y0 = top; gclip_y1 = bot;
    sheet_pars(ids, n, h <= bot - top ? top + (bot - top - h) / 2 : top - sh.scroll, 1, heads);
    gclip_y0 = 0; gclip_y1 = AC_H;
    if (sh.max > 0) {                            /* where the page is */
        int32_t th_ = imax(12, (bot - top) * (bot - top) / h), ty = top + (bot - top - th_) * sh.scroll / sh.max;
        grect(236, top, 2, bot - top, th->mute); grect(235, ty, 4, th_, th->pad);
    }
}
static void sheet_row(int32_t y, const char *lab, const char *val, col_t c)
{
    int32_t sc = ts(1, 3);
    while (sc > 1 && gtextw(lab, sc) + gtextw(val, sc) + 12 > 220) sc--;
    gtext(10, y + (TLH(ts(1, 3)) - 5 * sc) / 2, lab, th->text, sc);
    gtextr(230, y + (TLH(ts(1, 3)) - 5 * sc) / 2, val, c, sc);
}
static void sheet_draw(void)
{
    TCH_COVER();                                 /* (touch: over the game, only the sheet; the wide picture: each page fills its
                                                    sides itself, the scores veil the scene's with the stage) */
    /* (touch: the effects' page, a tap returns (HOME) and a drag up or down moves it; the scores, a tap closes (PLAY)
       and a swipe turns to CRYSTAL ROAD's page and back) */
    TCH_AT(0, 0, AC_W, AC_H, TCH_IF(sh.on == SH_FX, TCH_ENC), TCHEB(ENC_KNOB1, 4, TCHE_V, BTN_HOME));
    TCH_AT(0, 0, AC_W, AC_H, TCH_IF(sh.on == SH_SCORES, TCH_ENC), TCHEB(ENC_KNOB1, 40, TCHE_NEG | TCHE_ONE, BTN_PLAY));
    if (sh.on == SH_MACH) { mtutor_draw(); return; }
    if (sh.on == SH_FX) {
        static const int IDS[6] = {T_FX_1, T_FX_2, T_FX_3, T_FX_4, T_FX_5, T_FX_6};
        sheet_page(TR(T_FX_TITLE), th->pad, IDS, 6, 1);
        return;
    }
    if (sh.on == SH_INTRO) { tutor_draw(); return; }
    gveil(0, 30);                                /* nearly black: the words are all there is to read */
    if (sh.scroll == 1) {
        gh_scores_draw(10);
        gfit(120, 238 - TLH(ts(1, 2)) + 2 * ts(1, 2), 232, TR((sh.t / 3000) & 1 ? T_SCROLL : T_SCORES_CLOSE), (sh.t / 3000) & 1 ? th->caps[3] : th->mute, ts(1, 2));
        return;
    }
    {
        char b[5][16];
        int32_t st = ts(2, 4), rh = TLH(ts(1, 3)) + 4, y, used, t = (int32_t)play_s, n;
        used = gfit(120, 6 + 2 * st, 232, TR(T_SCORES), th->caps[3], st);
        y = 6 + 2 * st + 5 * used + 10;
        rh = imin(rh, (238 - TLH(ts(1, 2)) - 6 - y) / 6);   /* six rows above the foot */
        num_str(b[0], gh_crystals()); for (n = 0; b[0][n]; n++) ;
        b[0][n++] = '/'; b[0][n++] = '5'; b[0][n++] = '4'; b[0][n] = 0;
        num_str(b[1], (int32_t)best[2]);
        sheet_row(y, MACH_NAME[0], b[0], th->caps[0]); y += rh;
        sheet_row(y, MACH_NAME[2], b[1], th->caps[4]); y += rh;
        num_str(b[3], (int32_t)best[1]);
        sheet_row(y, MACH_NAME[1], b[3], th->caps[2]); y += rh;
        if (race_best_cs) race_str(b[4], race_best_cs); else { b[4][0] = '-'; b[4][1] = 0; }
        sheet_row(y, TR(T_RACE), b[4], th->caps[3]); y += rh + 2;
        num_str(b[2], t / 3600); for (n = 0; b[2][n]; n++) ;
        b[2][n++] = ':'; b[2][n++] = (char)('0' + t / 600 % 6); b[2][n++] = (char)('0' + t / 60 % 10);
        b[2][n++] = ':'; b[2][n++] = (char)('0' + t / 10 % 6); b[2][n++] = (char)('0' + t % 10); b[2][n] = 0;
        sheet_row(y, TR(T_PLAYTIME), b[2], th->pad); y += rh;
        b[3][0] = (char)('0' + (cv.secrets >> 1 & 1u) + (cv.secrets >> 2 & 1u) + (cv.secrets >> 3 & 1u)); b[3][1] = '/'; b[3][2] = '3'; b[3][3] = 0;
        sheet_row(y, TR(T_SECRETS), b[3], th->pad);
        gfit(120, 238 - TLH(ts(1, 2)) + 2 * ts(1, 2), 232, TR((sh.t / 3000) & 1 ? T_SCROLL : T_SCORES_CLOSE), (sh.t / 3000) & 1 ? th->caps[3] : th->mute, ts(1, 2));
    }
}

/* ---------------------------------------------------------------- FX: twelve of them
 * A tap: one, a beat long at the effects' own length (a second), never the same twice running. Held half a second with
 * no knob turned: latched, the one chosen plays on every beat of the game's clock until FX is tapped again. Held, the
 * knobs set them (and do nothing else): PRESETS which one, SELECT how often it fires when latched (O26), ALGORITHM a glitch, KNOB 4 the sound's volume,
 * KNOB 3 and KNOB 2 two qualities of sound and picture, KNOB 1 strength and blend; kept in the save (its last part).
 * Helpers at the frame's edges show what a knob sets while it turns (off: FX HELPERS in the settings). docs/FX.md */
#define FX_N 12
#define FX_MS 1000
#define FX_HOLD 500                              /* held this long with no knob turned: latched */
#define FX_TAB_H 31
#define FX_TAB_IN 150
#define FX_TAB_STAY 500
#define FX_TAB_OUT 250
static struct { int32_t t, dur; uint8_t kind, on, last; uint32_t seed; } fxs;
static struct { uint8_t latch, down, turned; int32_t held, tab[7]; uint32_t beat; } fxh = {0, 0, 0, 0, {100000, 100000, 100000, 100000, 100000, 100000, 100000}, 0};
static col_t fx_row[AC_W];
#define FXK_KIND fxk.b[0]                         /* (the save's last part, svr.fx in arcave.c; kept through fxk_p) */
#define FXK_GLITCH fxk.b[1]
#define FXK_VOL fxk.b[2]
#define FXK_Q3 fxk.b[3]
#define FXK_Q2 fxk.b[4]
#define FXK_STR fxk.b[5]
#define FXK_FLAGS fxk.b[6]                       /* 1: helpers off; 0x80: set (a save from before has 0: the defaults); 0x40: BANDS first */
#define FXK_DIV fxk.b[7]                         /* (O26) SELECT: how often the latched effect fires; 0 every beat (so a save from before is that) */
/* SELECT's steps, slowest first (Ben, O26: "the frequency the effect triggers on the beat"); in ticks of the clock */
#define FX_NDIV 6
static const uint16_t FX_DIV_T[FX_NDIV] = {8u * TICKS_BEAT, 4u * TICKS_BEAT, 2u * TICKS_BEAT, TICKS_BEAT, TICKS_BEAT / 2u, TICKS_BEAT / 4u};
static const char *const FX_DIV_NAME[FX_NDIV] = {"EVERY 2 BARS", "EVERY BAR", "EVERY HALF", "EVERY BEAT", "EVERY 8TH", "EVERY 16TH"};
static int fx_div(void) { return (FXK_DIV + 3) % FX_NDIV; }   /* (kept as steps from EVERY BEAT, so 0 is the default) */
static const char *const FX_NAME[FX_N] = {"INVERTED", "WAVE", "MOSAIC", "BANDS", "SHAKE", "MIRROR", "TINT", "BURST", "GLOW", "SLIDE", "RINGS", "CONFETTI"};
#define FX_KIND0 3                               /* the latched effect at first: BANDS, the stripes (Ben, 2026-11-28; was INVERTED) */
static void fx_init(void)
{
    if (!(FXK_FLAGS & 0x80)) { FXK_KIND = FX_KIND0; FXK_GLITCH = 0; FXK_VOL = 100; FXK_Q3 = 50; FXK_Q2 = 50; FXK_STR = 100; FXK_FLAGS = 0xC0; }
    else if (!(FXK_FLAGS & 0x40)) { if (FXK_KIND == 0) FXK_KIND = FX_KIND0; FXK_FLAGS |= 0x40; }   /* (a preview save on the old first one moves once) */
}
static int32_t fx_qm(int32_t q) { return q < 50 ? 25 + q * 3 / 2 : 100 + (q - 50) * 2; }   /* 0..100 -> 25..200 %, 50 as it was */
static int32_t fx_beat_ms(void) { return (int32_t)rm_step_ms() * 4 * (int32_t)FX_DIV_T[fx_div()] / (int32_t)TICKS_BEAT; }   /* (one firing: as long as SELECT's step) */
static uint32_t fx_beat_no(void) { return tr_now_q8() / ((uint32_t)FX_DIV_T[fx_div()] * 256u); }
/* an effect's note: its pitch moved by KNOB 2 (whole tones, an octave either way), its length by KNOB 3, its loudness
 * by KNOB 4; the times in it fitted to how long the effect lasts this time */
static void fx_note(int32_t note, uint32_t delay, uint32_t dur, uint32_t wave, uint32_t vol, uint32_t att, uint32_t send, int32_t det, int32_t pan, uint32_t sweep)
{
    int32_t sh = ((FXK_Q2 - 50) * 12 / 50) & ~1;
    if (!FXK_VOL) return;
    sfx_ex(note ? note + sh : 0, delay * (uint32_t)fxs.dur / FX_MS, dur * (uint32_t)fx_qm(FXK_Q3) / 100u, wave, vol * FXK_VOL / 100u, att, send, det, pan, sweep);
}
static void fx_play(int k, int32_t dur)
{
    static const uint8_t UP[6] = {60, 64, 67, 72, 76, 79};
    uint32_t i;
    fxs.kind = (uint8_t)k; fxs.t = 0; fxs.on = 1; fxs.seed = ac_rnd(); fxs.dur = imax(120, dur);
    switch (k) {
    case 0: for (i = 0; i < 6u; i++) fx_note(UP[i] + 12, i * 60u, 220, W_SQUARE, 1500, 2, 120, 0, 0, 0); break;                      /* inverted: a square run up */
    case 1: fx_note(69, 0, 900, W_TRI, 3400, 20, 160, 0, -40, 65480); fx_note(64, 0, 900, W_TRI, 2600, 20, 160, 0, 40, 65250); break;   /* a wave: two tones sliding apart */
    case 2: for (i = 0; i < 5u; i++) fx_note(90 - (int32_t)i * 9, i * 150u, 120, W_NOISE, 2200, 1, 60, 0, 0, 0); break;               /* mosaic: steps of noise */
    case 3: for (i = 0; i < 8u; i++) fx_note(60 + SC_PEN[i % 5u] + 12 * (int32_t)(i / 5u), i * 70u, 500, W_SINE, 2400, 4, 200, 0, 0, 0); break;   /* rainbow: the scale */
    case 4: fx_note(36, 0, 500, W_SINE, 7000, 2, 0, 0, 0, 65300); fx_note(84, 0, 400, W_NOISE, 1800, 2, 80, 0, 0, 0); break;           /* shake: a thump */
    case 5: fx_note(60, 0, 1200, W_SINE, 2600, 30, 200, 0, 0, 0); fx_note(67, 0, 1200, W_SINE, 2600, 30, 200, 0, 0, 0); fx_note(76, 0, 1200, W_SINE, 2600, 30, 200, 0, 0, 0); break;   /* mirror: a chord */
    case 6: fx_note(84, 0, 1600, W_SINE, 3400, 2, 230, 0, 0, 0); fx_note(91, 0, 900, W_SINE, 1400, 2, 230, 0, 0, 0); fx_note(96, 30, 500, W_SINE, 900, 2, 230, 0, 0, 0); break;      /* tint: a bell */
    case 7: { static const uint8_t N[9] = {60, 64, 67, 72, 76, 79, 84, 88, 91}; for (i = 0; i < 9u; i++) fx_note(N[i], i * 45u, 500, W_TRI, 2620, 5, 130, 0, 0, 0); break; }   /* burst: the whoosh */
    case 8: fx_note(48, 0, 700, W_SINE, 4200, 120, 100, 0, 0, 0); fx_note(48, 480, 700, W_SINE, 4200, 120, 100, 0, 0, 0); break;     /* a slow glow: two swells */
    case 9: fx_note(79, 0, 900, W_SAW, 2200, 4, 150, 0, 0, 65250); break;                                                             /* slide: a falling tone */
    case 10: for (i = 0; i < 4u; i++) fx_note(88, i * 220u, 500, W_SINE, 2600 - i * 500u, 2, 240, 0, 0, 0); break;                      /* rings: pings dying away */
    default: for (i = 0; i < 10u; i++) fx_note(84 + SC_PEN[ihash(fxs.seed + i) % 5u] + 12 * (int32_t)(i & 1u), i * 80u, 300, W_TRI, 1600, 2, 180, 0, 0, 0); break;   /* confetti: a sprinkle */
    }
}
static void fx_trigger(void)                     /* a tap: one, never the same one twice running */
{
    uint32_t k = ac_rnd() % FX_N;
    if (k == fxs.last) k = (k + 1u + ac_rnd() % (FX_N - 1u)) % FX_N;
    fxs.last = (uint8_t)k; fx_play((int)k, FX_MS);
}
static void fx_unlatch(void) { if (fxh.latch) { fxh.latch = 0; fxs.on = 0; } }
/* every frame outside the menus and the music room (arcave.c, before anything else reads the knobs): FX's press, hold
 * and tap; while it is held the knobs are the effects' and nobody else's; latched, a beat of the clock plays one */
static void fx_input(int32_t dt)
{
    static const uint8_t E[7] = {ENC_SELECT, ENC_PRESETS, ENC_ALGORITHM, ENC_KNOB4, ENC_KNOB3, ENC_KNOB2, ENC_KNOB1};
    int32_t i, d;
    uint32_t b;
    fx_init();
    for (i = 0; i < 7; i++) fxh.tab[i] = imin(100000, fxh.tab[i] + dt);
    if (BDOWN(BTN_FX)) { fxh.down = 1; fxh.held = 0; fxh.turned = 0; if (!fxh.latch) fx_trigger(); }
    if (fxh.down) {
        fxh.held += dt;
        for (i = 0; i < 7; i++) if ((d = in.enc[E[i]]) != 0) {
            fxh.turned = 1; fxh.tab[i] = fxh.tab[i] < FX_TAB_STAY + FX_TAB_OUT ? imin(fxh.tab[i], FX_TAB_IN) : 0; pf_dirty = 1;   /* (already up: it stays, its half second from now) */
            switch (i) {
            case 0: FXK_DIV = (uint8_t)((iclamp(fx_div() + (d > 0 ? 1 : -1), 0, FX_NDIV - 1) + FX_NDIV - 3) % FX_NDIV); fxh.beat = fx_beat_no(); break;   /* (SELECT, O26) */
            case 1: FXK_KIND = (uint8_t)((FXK_KIND + FX_N + (d > 0 ? 1 : -1)) % FX_N); break;
            case 2: FXK_GLITCH = (uint8_t)iclamp(FXK_GLITCH + d * 5, 0, 100); break;
            case 3: FXK_VOL = (uint8_t)iclamp(FXK_VOL + d * 5, 0, 100); break;
            case 4: FXK_Q3 = (uint8_t)iclamp(FXK_Q3 + d * 5, 0, 100); break;
            case 5: FXK_Q2 = (uint8_t)iclamp(FXK_Q2 + d * 5, 0, 100); break;
            default: FXK_STR = (uint8_t)iclamp(FXK_STR + d * 5, 0, 100); break;
            }
#ifdef DINGHY_HOST
            printf("%6u ms  FX: %s %d, %s, glitch %d, volume %d, KNOB 3 %d, KNOB 2 %d, strength %d\n", fm1_ms, FX_NAME[FXK_KIND], i, FX_DIV_NAME[fx_div()], FXK_GLITCH, FXK_VOL, FXK_Q3, FXK_Q2, FXK_STR);
#endif
        }
        for (i = 0; i < 7; i++) in.enc[i] = 0;   /* (held: the knobs are the effects' only) */
        in.any_knob = 0;
        if (!fxh.turned && !fxh.latch && fxh.held >= FX_HOLD && fxh.held - dt < FX_HOLD) {   /* latched */
            fxh.latch = 1; fxh.beat = fx_beat_no();
            sfx(84, 0, 60, W_SQUARE, 1400, 1, 0); sfx(96, 60, 80, W_SQUARE, 1000, 1, 0);
#ifdef DINGHY_HOST
            printf("%6u ms  FX latched: %s on the beat, %s\n", fm1_ms, FX_NAME[FXK_KIND], FX_DIV_NAME[fx_div()]);
#endif
        }
        if ((in.bup >> BTN_FX & 1u) || !BHELD(BTN_FX)) {   /* let go: a short tap with no knob unlatches */
            if (fxh.latch && !fxh.turned && fxh.held < FX_HOLD) {
                fx_unlatch(); sfx(96, 0, 60, W_SQUARE, 1000, 1, 0); sfx(84, 60, 80, W_SQUARE, 1400, 1, 0);
#ifdef DINGHY_HOST
                printf("%6u ms  FX unlatched\n", fm1_ms);
#endif
            }
            fxh.down = 0;
        }
    }
    if (fxh.latch) {                             /* the beat: the one chosen, a beat long */
        b = fx_beat_no();                        /* (SELECT's step: every two bars to every sixteenth) */
        if (b != fxh.beat) {
            fxh.beat = b; fx_play(FXK_KIND, fx_beat_ms());
#ifdef DINGHY_HOST
            printf("%6u ms  FX fires: %s\n", fm1_ms, FX_NAME[FXK_KIND]);
#endif
        }
        led_btn_want |= 1u << BTN_FX;
    }
}
#if AC_MX
/* (the wide picture) FX over the whole picture: the stage's own code stays as it was (rule 1), and each side gets the same
 * effect after it, on the same grid; a row moved goes round within its own side, as the stage's goes round within the
 * stage */
static void fx_rotate_sides(int32_t y, int32_t d, uint32_t s)
{
    static col_t row[AC_MX];
    int32_t k, x, w = ac_mx, dd;
    if (!w) return;
    for (k = 0; k < 2; k++) {
        col_t *p = k ? FBP(AC_W, y) : FBP(-w, y);
        dd = ((d % w) + w) % w;
        if (!dd) continue;
        for (x = 0; x < w; x++) row[(x + dd) % w] = p[x];
        for (x = 0; x < w; x++) p[x] = s >= 32u ? row[x] : mix565(p[x], row[x], s);
    }
}
static int32_t fx_fl(int32_t x, int32_t b) { return x - (((x % b) + b) % b); }   /* x down to a multiple of b (below 0 too) */
static void fx_sides(int32_t u, int32_t p, int32_t q, int32_t m2, int32_t m3, uint32_t s32, uint32_t sa)
{
    int32_t x, y, k, x0 = vx0(), x1 = vx1();
    if (!ac_mx) return;
    switch (fxs.kind) {
    case 2: {                                    /* mosaic: the same blocks, on the stage's grid */
        int32_t pp = (p * m2 / 100) % 256, b = 2 + (pp < 128 ? pp : 256 - pp) * m3 / 1000;
        for (y = 0; y < AC_H; y++)
            for (x = x0; x < x1; x++) {
                col_t c;
                if (x == 0) x = AC_W;
                if (x >= x1) break;
                c = *FBP(fx_fl(x, b), y - y % b);
                *FBP(x, y) = s32 >= 32u ? c : mix565(*FBP(x, y), c, s32);
            }
        break;
    }
    case 3: {                                    /* the bands: on across, the same stripes */
        int32_t bw = imax(4, 28 * m3 / 100);
        for (y = 0; y < AC_H; y++)
            for (x = x0; x < x1; x++) {
                col_t *px;
                if (x == 0) x = AC_W;
                if (x >= x1) break;
                px = FBP(x, y);
                *px = mix565(*px, th->caps[((x + y + u / 3 * m2 / 100 + 5 * bw * 64) / bw) % 5], (uint32_t)(14 * q / 256) * FXK_STR / 100u);
            }
        break;
    }
    case 5:                                      /* the mirror: the left side onto the right once the whole frame is mirrored;
                                                    the top on the bottom across the sides too */
        if (FXK_Q2 <= 50) {
            if ((AC_W / 2) * imin(100, FXK_Q3 * 2) / 100 >= AC_W / 2)
                for (y = 0; y < AC_H; y++)
                    for (x = x0; x < 0; x++) { col_t *d = FBP(AC_W - 1 - x, y); *d = s32 >= 32u ? *FBP(x, y) : mix565(*d, *FBP(x, y), s32); }
        } else {
            int32_t wm = imax(1, (AC_W / 2) * imin(100, FXK_Q3 * 2) / 100);
            for (y = AC_H / 2 - wm; y < AC_H / 2; y++)
                for (x = x0; x < x1; x++) {
                    col_t *d;
                    if (x == 0) x = AC_W;
                    if (x >= x1) break;
                    d = FBP(x, AC_H - 1 - y); *d = s32 >= 32u ? *FBP(x, y) : mix565(*d, *FBP(x, y), s32);
                }
        }
        break;
    case 11: {                                   /* the confetti: as thick again over each side, kept to it */
        int32_t n = iclamp(44 * m2 / 100, 8, 88) * AC_MX / 240, sz = imax(1, 3 * m3 / 100);
        for (k = 0; k < n; k++) {
            int32_t cx = side_at((uint32_t)k, fxs.seed + 777u), sp = 180 + (int32_t)(ihash(fxs.seed + 350u + (uint32_t)k) % 200u);
            int32_t cy = -10 + sp * u / FX_MS + (isin(u * 200 + k * 9000) >> 12);
            gclip_side(cx);
            galpha(imin(256, q * 2) * (int32_t)sa / 256); grect(cx + (isin(u * 120 + k * 5000) >> 11), cy, sz + (k & 1), sz + (k & 1), th->caps[k % 5]);
        }
        galpha(256); gclip_xall();
        break;
    }
    }
}
#endif
/* a row moved d to the right (what leaves comes back in), mixed over the row as it was by the strength (0..32) */
static void fx_rotate_row(int32_t y, int32_t d, uint32_t s)
{
    col_t *p = FBP(0, y);                        /* (the stage's row: the sides, if drawn, stay as they are) */
    int32_t x;
    d = ((d % AC_W) + AC_W) % AC_W;
    if (!d) return;
    for (x = 0; x < AC_W; x++) fx_row[(x + d) % AC_W] = p[x];
    if (s >= 32u) for (x = 0; x < AC_W; x++) p[x] = fx_row[x];
    else for (x = 0; x < AC_W; x++) p[x] = mix565(p[x], fx_row[x], s);
#if AC_MX
    fx_rotate_sides(y, d, s);
#endif
}
/* a helper at an edge (O26, Ben): three lines in one box, the knob's name, what it does, its meter; in over 150 ms, on
 * screen until half a second after the knob last turned, then out over 250 ms. t: ms since it last turned */
static void fx_tab(int32_t side, int32_t y, const char *name, const char *what, int32_t v, int32_t t)
{
    int32_t a = t < FX_TAB_IN ? t * 256 / FX_TAB_IN : t < FX_TAB_STAY ? 256 : imax(0, 256 - (t - FX_TAB_STAY) * 256 / FX_TAB_OUT), w, x;
    if (a <= 0) return;
    w = imax(72, imax(gtextw(name, 1), gtextw(what, 1)) + 12);
    x = side ? AC_W - w * ease8(a) / 256 : -w + w * ease8(a) / 256;
    grect(x, y, w, FX_TAB_H, th->panel); gbox(x, y, w, FX_TAB_H, th->pad);
    gtext(x + 6, y + 4, name, th->mute, 1);      /* the knob */
    gtext(x + 6, y + 14, what, th->text, 1);     /* what it does */
    grect(x + 6, y + 25, w - 12, 2, th->mute);   /* its meter */
    if (v >= 0) grect(x + 6, y + 25, (w - 12) * v / 100, 2, th->pad);
}
static void fx_apply(int32_t dt)                 /* after the scene is drawn, before the banner */
{
    int32_t t, p, q, x, y, k, u, m3 = fx_qm(FXK_Q3), m2 = fx_qm(FXK_Q2);
    uint32_t s32 = (uint32_t)FXK_STR * 32u / 100u, sa = (uint32_t)FXK_STR * 256u / 100u;
    if (fxs.on) {
        fxs.t += dt; t = fxs.t;
        if (t >= fxs.dur) fxs.on = 0;
    }
    if (fxs.on) {
    u = t * FX_MS / fxs.dur;                     /* (the effect's own time, as if a second long) */
    p = u * 256 / FX_MS; q = 256 - p;            /* how far through, and how much is left */
    switch (fxs.kind) {
    case 0: {                                    /* inverted, KNOB 3 times (twice at the middle), slowly (never a strobe); KNOB 2: how much of the frame */
        int32_t n = 1 + FXK_Q3 * 3 / 100, h = AC_H * imin(100, FXK_Q2 * 2) / 100, y0 = (AC_H - h) / 2;
        if ((u * 2 * n / FX_MS) % 2 == 0) for (k = y0 * AC_FBW; k < (y0 + h) * AC_FBW; k++) fb_px[k] = s32 >= 32u ? (col_t)~fb_px[k] : mix565(fb_px[k], (col_t)~fb_px[k], s32);
        break;
    }
    case 1:                                      /* a wave through the rows */
        for (y = 0; y < AC_H; y++) fx_rotate_row(y, (isin(y * 900 * m2 / 100 + u * 90) * 14 * m3 / 100 >> 14) * q / 256, s32);
        break;
    case 2: {                                    /* mosaic: coarse, then fine again */
        int32_t pp = (p * m2 / 100) % 256, b = 2 + (pp < 128 ? pp : 256 - pp) * m3 / 1000;
        for (y = 0; y < AC_H; y++)
            for (x = 0; x < AC_W; x++) { col_t c = *FBP(x - x % b, y - y % b); *FBP(x, y) = s32 >= 32u ? c : mix565(*FBP(x, y), c, s32); }
        break;
    }
    case 3: {                                    /* bands of the five colours crossing */
        int32_t bw = imax(4, 28 * m3 / 100);
        for (y = 0; y < AC_H; y++)
            for (x = 0; x < AC_W; x++) {
                col_t *px = FBP(x, y);
                *px = mix565(*px, th->caps[((x + y + u / 3 * m2 / 100) / bw) % 5], (uint32_t)(14 * q / 256) * FXK_STR / 100u);
            }
        break;
    }
    case 4:                                      /* a shake that settles */
        k = (int32_t)(ihash(fxs.seed + (uint32_t)(u * m2 / 100 / 40)) % 21u) - 10;
        for (y = 0; y < AC_H; y++) fx_rotate_row(y, k * q / 256 * m3 / 100, s32);
        break;
    case 5: {                                    /* a mirror down the middle (KNOB 2 past half: the top on the bottom) */
        int32_t wm = imax(1, (AC_W / 2) * imin(100, FXK_Q3 * 2) / 100);
        if (FXK_Q2 <= 50) {
            for (y = 0; y < AC_H; y++)
                for (x = AC_W / 2 - wm; x < AC_W / 2; x++) { col_t *d = FBP(AC_W - 1 - x, y); *d = s32 >= 32u ? *FBP(x, y) : mix565(*d, *FBP(x, y), s32); }
        } else {
            for (y = AC_H / 2 - wm; y < AC_H / 2; y++)
                for (x = 0; x < AC_W; x++) { col_t *d = FBP(x, AC_H - 1 - y); *d = s32 >= 32u ? *FBP(x, y) : mix565(*d, *FBP(x, y), s32); }
        }
        break;
    }
    case 6:                                      /* the colours, one after another, as a wash */
        gveil(th->caps[(u / 180 + FXK_Q2 / 20) % 5], (uint32_t)imin(31, 15 * q / 256 * m3 / 100) * FXK_STR / 100u);
        break;
    case 7: {                                    /* a burst from the middle */
        int32_t n = iclamp(28 * m2 / 100, 4, 56);
        for (k = 0; k < n; k++) {
            int32_t a = (int32_t)ihash(fxs.seed + (uint32_t)k), r = 8 + (int32_t)(40 + ihash(fxs.seed + 99u + (uint32_t)k) % 120u) * p / 256 * m3 / 100;
            galpha(q * (int32_t)sa / 256); gdisc(120 + ((r * icos(a)) >> 14), 120 + ((r * isin(a)) >> 14), 2 + (k & 1), th->caps[k % 5]);
        }
        galpha(256);
        break;
    }
    case 8:                                      /* slow swells of light */
        gveil(th->pad, (uint32_t)imin(31, (iabs(isin(u * 65536 / FX_MS * m2 / 100)) * 14 >> 14) * m3 / 100) * FXK_STR / 100u);
        break;
    case 9:                                      /* the picture slides round (KNOB 3: how far, KNOB 2: how fast) */
        k = AC_W * ease8(imin(256, p * m2 / 100)) / 256 * m3 / 100;
        for (y = 0; y < AC_H; y++) fx_rotate_row(y, k, s32);
        break;
    case 10: {                                   /* rings going out */
        int32_t n = iclamp(4 * m2 / 100, 1, 8);
        for (k = 0; k < n; k++) {
            int32_t r = (p - k * 40) * 170 / 256 * m3 / 100;
            if (r > 2) { galpha(imax(0, q - k * 20) * (int32_t)sa / 256); garc(120, 120, r, r, 0, 65536, th->caps[k % 5], 1); }
        }
        galpha(256);
        break;
    }
    default: {                                   /* confetti falling (11) */
        int32_t n = iclamp(44 * m2 / 100, 8, 88), sz = imax(1, 3 * m3 / 100);
        for (k = 0; k < n; k++) {
            int32_t cx = (int32_t)(ihash(fxs.seed + (uint32_t)k) % 240u), sp = 180 + (int32_t)(ihash(fxs.seed + 50u + (uint32_t)k) % 200u);
            int32_t cy = -10 + sp * u / FX_MS + (isin(u * 200 + k * 9000) >> 12);
            galpha(imin(256, q * 2) * (int32_t)sa / 256); grect(cx + (isin(u * 120 + k * 5000) >> 11), cy, sz + (k & 1), sz + (k & 1), th->caps[k % 5]);
        }
        galpha(256);
        break;
    }
    }
#if AC_MX
    fx_sides(u, p, q, m2, m3, s32, sa);
#endif
    if (FXK_GLITCH) {                            /* ALGORITHM: torn rows, and a colour gone from a band, more as it goes up */
        uint32_t g = fxs.seed ^ (uint32_t)(u / 60), n = (uint32_t)FXK_GLITCH / 8u + 1u, i;
        for (i = 0; i < n; i++) {
            int32_t y0 = (int32_t)(ihash(g + i * 3u) % (uint32_t)AC_H), h = 2 + (int32_t)(ihash(g + i * 3u + 1u) % 9u), dx = (int32_t)(ihash(g + i * 3u + 2u) % 61u) - 30;
            if (ihash(g + i * 7u) % 100u >= (uint32_t)FXK_GLITCH) continue;
            for (y = y0; y < y0 + h && y < AC_H; y++) {
                fx_rotate_row(y, dx * FXK_GLITCH / 100, 32);
                if (FXK_GLITCH > 40 && (i & 1u)) for (x = 0; x < AC_W; x++) *FBP(x, y) &= (col_t)((i & 2u) ? 0x07FFu : 0xF81Fu);
#if AC_MX
                if (FXK_GLITCH > 40 && (i & 1u)) for (x = vx0(); x < vx1(); x++) if (x < 0 || x >= AC_W) *FBP(x, y) &= (col_t)((i & 2u) ? 0x07FFu : 0xF81Fu);
#endif
            }
        }
    }
    }
    if (!(FXK_FLAGS & 1u) && (FXK_FLAGS & 0x80u)) {   /* the helpers: at the edge nearest the knob; LATCHED at the foot */
        static const char *const NM[7] = {"SELECT", "PRESETS", "ALGO", "KNOB 4", "KNOB 3", "KNOB 2", "KNOB 1"};
        static const char *const WH[7] = {"", "", "GLITCH", "VOLUME", "SIZE", "MOTION", "STRENGTH"};
        const int32_t v[7] = {fx_div() * 100 / (FX_NDIV - 1), FXK_KIND * 100 / (FX_N - 1), FXK_GLITCH, FXK_VOL, FXK_Q3, FXK_Q2, FXK_STR};
        for (k = 0; k < 7; k++) if (fxh.tab[k] < FX_TAB_STAY + FX_TAB_OUT)
            fx_tab(k >= 3, k >= 3 ? 4 + (6 - k) * (FX_TAB_H + 3) : 40 + k * (FX_TAB_H + 3), NM[k], k == 0 ? FX_DIV_NAME[fx_div()] : k == 1 ? FX_NAME[FXK_KIND] : WH[k], v[k], fxh.tab[k]);
        if (fxh.latch) {
            int32_t w = gtextw("FX LATCHED", 1) + 10;
            grect(120 - w / 2, 226, w, 12, th->panel); gbox(120 - w / 2, 226, w, 12, fxh.down ? th->caps[3] : th->pad);
            gtext(120 - w / 2 + 5, 229, "FX LATCHED", th->text, 1);
        }
    }
}
