/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's three machines. All three run on the jukebox's clock, so what you do in them lands in the music.
 *   CRYSTAL ROAD      (since stage M4, 2026-12-03: a loaded machine, firmware/machines/road.c, its own cards and
 *                     lesson; the frame plays it through ac_mmrun.h) a song of the jukebox (or the player's own)
 *                     comes down a road as crystals; the keys play it. Three modes, a score and crystals for every song.
 *   JUICE WORKS       four taps of mushroom juice (KNOB 1-4), glasses put under them, moved and served with the
 *                     keys, tickets that say what to pour: many things to keep going at once.
 *   NIGHT BLOOM       (since stage M2, 2026-12-03: a loaded machine, firmware/machines/bloom.c; the frame here still
 *                     plays it, through ac_mmrun.h) four knobs turn four petals round a flower, one to a ring, a click a twenty-fourth
 *                     of a turn, as the knob itself. Spores drift in slowly from beyond the screen; catch each on the
 *                     petal of its own colour. An arrow points off the screen to each knob as it joins, and that
 *                     ring's first spore comes in alone, ringed. Its start card is the garden in full colour.
 * The first visit to any of them (no game started there, its HOME never opened): HOME in a box over the card.
 *
 * (2026-12-01, docs/MACHINE-MUSIC.md) JUICE WORKS, NIGHT BLOOM and a loaded machine that asks for them (MMF_MODES) have
 * CRYSTAL ROAD's three difficulties: "the modes" below is that frame (the card's line, the bests, what opens ROCK and
 * CRYSTAL); mc.mode is what a machine reads. The tune watched and touched is ac_mz.h. This file is laid out so that
 * three people can work in it at once: the frame for all machines at the top and at the bottom, and each machine in its
 * own section with its own start (juice_start) and its own card hook (juice_card). */

enum { MS_TITLE, MS_PLAY, MS_OVER };
static struct { uint8_t which, state; int32_t t, score, lives, combo, msg_t, flash, ask; uint8_t msg, hb, mode, unlocked; int32_t hb_t, hb_rest, hb_al; } mc;
/* ask: REC once in a game, the box up; hb: a machine new to the player (pf_home_new), its HOME shown in a box: hb_t how
 * long, hb_rest set aside for so long yet, hb_al how much of it shows; mode: the difficulty of the game (GH_PEBBLE,
 * GH_ROCK, GH_CRYSTAL; always GH_PEBBLE on a machine without modes; CRYSTAL ROAD keeps its own, gh_mode); unlocked: the
 * game just over opened ROCK and CRYSTAL */
static uint32_t best[4];                         /* the firmware's three; [MACH_MM]: the loaded machine's, while it is played */
/* the number the save keeps the machine on the screen's things by (docs/MACHINES.md, "Machine numbers"): CRYSTAL ROAD,
 * JUICE WORKS and NIGHT BLOOM are 0, 1 and 2 built in or loaded (their bests, modes, first-visit HOME, rounds done:
 * where they always were); any other loaded machine MACH_MM (what is kept with its slot: ms.rec, mo.mmode, mo.mhi) */
static int mach_no(void)                         /* (the file's number, as the bank read it; a twin's, its own) */
{
    uint32_t id = mb_twin ? mb_twin->id : mb.id[mb.cur];
    return mc.which != MACH_MM ? mc.which : id < MACH_MM ? (int)id : MACH_MM;
}
static uint8_t save_dirty;
/* (the wide picture, docs/WIDE.md "The machines") a machine's screen is fixed at 240: its sides continue its own
 * background, and play stays in the middle. SIDE_RECT(y, h, c) (ac_base.h since O19): rows y .. y + h - 1 across both
 * sides, not the stage; SIDE_AT(i, n): the i-th of n things placed over the widest side (AC_MX), the odd ones right:
 * where one stands does not hang on the margin, which only shows more or less of them (nothing on the FM-1) */
#if AC_MX
static int32_t side_at(uint32_t i, uint32_t salt) { int32_t d = (int32_t)(ihash(i * 13u + salt) * (uint32_t)AC_MX >> 16); return (i & 1u) ? AC_W + d : -1 - d; }
#endif

/* REC once in any game: a box over it, REC again to leave for the Arcave. stay: the game holds still under it, and
 * PLAY goes on (the machines); otherwise it runs on and the box goes by itself (UNDERSONG, on everyone's clock) */
static void rec_box_draw(int stay, uint32_t tm)
{
    int32_t a = ts(1, 2), h, h2, y, bh;
    while (a > 1 && gblock_h(184, TR(T_REC_AGAIN), a) > 120) a--;
    h = gblock_h(184, TR(T_REC_AGAIN), a); h2 = stay ? TLH(a) + 8 : 0; bh = h + h2 + 24; y = 120 - bh / 2;
    if (stay) { galpha(150); grect(0, 0, AC_W, AC_H, th->bg); SIDE_RECT(0, AC_H, th->bg); galpha(256); }
    TCH_COVER_IF(stay);                          /* (touch: the box, REC; its last line, PLAY) */
    TCH_AT(18, y, 204, bh, TCH_BTN, BTN_REC);
    TCH_AT(18, y + 6 + h, 204, bh - h - 6, TCH_IF(stay, TCH_BTN), BTN_PLAY);
    grect(18, y, 204, bh, th->panel);
    galpha(150 + ipulse(tm, 900) * 106 / 256); gbox(18, y, 204, bh, th->caps[0]); gbox(19, y + 1, 202, bh - 2, th->caps[0]); galpha(256);
    gblock(28, y + 12, 184, TR(T_REC_AGAIN), th->text, a, 1);
    if (stay) gfit(120, y + 12 + h + 8, 184, TR(T_REC_STAY), th->pad, a);
}
/* a speech bubble from someone off the screen on the left (JUICE WORKS: DELIVER THIS ORDER!, ORDER UP!), its middle at y */
static void say_box(const char *txt, int32_t ym, int32_t a, uint32_t tm)
{
    int32_t h, y, sc = ts(2, 3), xy[6];
    if (a <= 0) return;
    while (sc > 1 && gblock_h(208, txt, sc) > 2 * TLH(sc)) sc--;
    h = gblock_h(208, txt, sc) + 16; y = ym - h / 2;
    galpha(a);
    grect(10, y, 222, h, th->text); grect(12, y + 2, 218, h - 4, th->bg);
    xy[0] = 10; xy[1] = y + h - 14; xy[2] = 0; xy[3] = y + h + 12; xy[4] = 30; xy[5] = y + h - 2; gpoly(xy, 3, th->text);   /* from off the screen, on the left */
    xy[0] = 13; xy[1] = y + h - 12; xy[2] = 5; xy[3] = y + h + 5; xy[4] = 27; xy[5] = y + h - 4; gpoly(xy, 3, th->bg);
    galpha(a * (190 + ipulse(tm, 700) * 66 / 256) / 256);
    gblock(16, y + 8, 210, txt, th->pad, sc, 1);
    galpha(256);
}
static void mach_msg(int id) { mc.msg = (uint8_t)id; mc.msg_t = 700; }
static void num_str(char *b, int32_t v);

/* ---------------------------------------------------------------- the modes (every machine's three difficulties)
 * PEBBLE, ROCK and CRYSTAL, as CRYSTAL ROAD named them. One rule opens ROCK and CRYSTAL for the whole arcade (gh_flags
 * bit 0, kept in the save): a song played to its end on CRYSTAL ROAD, or a PEBBLE game on any other machine with modes
 * that pays five tickets or more (MODE_OPEN_TICKETS: four for its score and the one for playing: 100 points on JUICE
 * WORKS, 32 on NIGHT BLOOM, four times its per_ticket on a loaded machine). CRYSTAL ROAD keeps its own mode and scores
 * (gh_mode, gh_best: a best for each song); the others keep the mode last chosen and a best for each mode (mo, a part
 * of the save: ac_slots.h; PEBBLE's best is the one best a machine always had). What ROCK and CRYSTAL change in a game
 * is each machine's own business: it reads mc.mode (a loaded one: c->mode). */
enum { GH_PEBBLE, GH_ROCK, GH_CRYSTAL };
static const char *const GH_MODE[3] = {"PEBBLE", "ROCK", "CRYSTAL"};
static uint8_t gh_flags, gh_mode;                /* bit 0: ROCK and CRYSTAL are open; CRYSTAL ROAD's mode last chosen */
static int gh_open(void) { return gh_flags & 1u ? 3 : 1; }   /* how many modes can be chosen */
static void gh_lock(int32_t x, int32_t y, col_t c)   /* a padlock, 7 x 9, its top left at (x, y) */
{
    garc(x + 3, y + 3, 2, 3, 32768, 65536, c, 0);
    grect(x, y + 4, 7, 5, c);
}
#define MODE_OPEN_TICKETS 4                      /* a PEBBLE game whose score pays this many tickets opens ROCK and CRYSTAL */
#define MODE_ROW_H 40                            /* the start card's line of modes and "KNOB 1: DIFFICULTY" under it */
/* has the machine on the screen the three modes (CRYSTAL ROAD: its own, on its own card) */
static int mach_modes(void) { return mc.which == 1 || (mc.which == MACH_MM && mm_cur() && (mm_cur()->flags & MMF_MODES)); }
static uint8_t *mach_mode_kept(void) { int w = mach_no(); return w == MACH_MM ? &mo.mmode[mb.cur] : w ? &mo.mode[w - 1] : &gh_mode; }
/* a point score that pays one ticket on the machine on the screen (0: its score pays none) */
static int32_t mach_per_ticket(void) { return mc.which == MACH_MM ? mm_cur()->per_ticket : mc.which == 1 ? 25 : 8; }
/* the best score of the machine on the screen in mode m, and where it is kept */
static uint32_t *mach_best_kept(int m)
{
    int w = mach_no();
    if (m <= 0 || !mach_modes() || !w) return &best[w];
    return w == MACH_MM ? &mo.mhi[mb.cur][m - 1] : &mo.hi[w - 1][m - 1];
}
static uint32_t mach_best(int m) { return *mach_best_kept(m); }
/* the three modes in a row at y, as on CRYSTAL ROAD's cards: the chosen one boxed, a locked one with a padlock.
 * big: the start card's (under each open mode its best score, under the row "KNOB 1: DIFFICULTY"); else the card
 * after a game's (one line, only the open ones). Touch: a mode tapped is chosen (KNOB 1 turned to it) */
static void mach_modes_draw(int32_t y, int big, col_t nc)
{
    char b[12];
    int32_t k;
    for (k = 0; k < (big ? 3 : gh_open()); k++) {
        int32_t x = 44 + k * 76, on = k < gh_open();
        if (!big) {
            if (k == mc.mode) gbox(x - 32, y, 64, 13, nc);
            gfit(x, y + 4, 60, GH_MODE[k], k == mc.mode ? th->text : th->mute, 1);
            TCH_AT(x - 36, y - 2, 72, 17, TCH_LINE, TCHL(k, k == mc.mode, ENC_KNOB1, TCH_NOENC, TCH_NOBTN, 0));
            continue;
        }
        if (k == mc.mode) { grect(x - 35, y, 70, 27, th->panel); gbox(x - 35, y, 70, 27, nc); }
        TCH_AT(x - 35, y, 70, 27, TCH_IF(on, TCH_LINE), TCHL(k, k == mc.mode, ENC_KNOB1, TCH_NOENC, TCH_NOBTN, 0));
        gfit(x, y + 5, 64, GH_MODE[k], on ? (k == mc.mode ? th->text : th->pad) : th->mute, 1);
        if (!on) gh_lock(x - 3, y + 15, th->mute);
        else if (mach_best(k)) { num_str(b, (int32_t)mach_best(k)); gtextc(x, y + 16, b, k == mc.mode ? nc : th->mute, 1); }
        else gtextc(x, y + 16, "-", th->mute, 1);
    }
    if (big) gfit(120, y + 31, 232, TR(T_GH_MODE), th->mute, 1);
}
/* the card's own control: KNOB 1 (any of the four, as on CRYSTAL ROAD) the mode, kept for this machine */
static void mach_modes_tick(void)
{
    int32_t d = in.enc[ENC_KNOB1] + in.enc[ENC_KNOB2] + in.enc[ENC_KNOB3] + in.enc[ENC_KNOB4], m;
    if (!d || mc.hb || (mc.state == MS_OVER && mc.t < 900)) return;   /* (a first visit, HOME's box over the card: no modes' line
                                                    yet; a game just over: the knobs were the game's a moment ago) */
    if (mc.state == MS_OVER && mc.unlocked && mc.t < 3200) mc.t = 3200;   /* (what just opened shows at once) */
    m = iclamp(mc.mode + (d > 0 ? 1 : -1), 0, gh_open() - 1);
    if (m != mc.mode) { mc.mode = (uint8_t)m; *mach_mode_kept() = (uint8_t)m; snd_ui(76 + m * 3); save_dirty = 1; }
    else snd_ui(60);
#ifdef DINGHY_HOST
    printf("%6u ms  machine %u: mode %s (%s), its best %u\n", fm1_ms, (unsigned)(mb_twin ? mach_no() : mc.which), GH_MODE[mc.mode], gh_open() > 1 ? "open" : "ROCK and CRYSTAL locked", (unsigned)mach_best(mc.mode));
#endif
}
/* a game is over: its score against the best of its mode; a PEBBLE game good enough opens ROCK and CRYSTAL */
static void mach_modes_over(void)
{
    uint32_t *bp = mach_best_kept(mc.mode);
    int32_t per = mach_per_ticket();
    mc.unlocked = 0;
    if ((uint32_t)mc.score > *bp) { *bp = (uint32_t)mc.score; save_dirty = 1; }
    if (mach_modes() && mc.mode == GH_PEBBLE && !(gh_flags & 1u) && per > 0 && mc.score >= MODE_OPEN_TICKETS * per) {
        gh_flags |= 1u; mc.unlocked = 1; save_dirty = 1;
        snd_chime(1); snd_whoosh();               /* (as CRYSTAL ROAD's first song played to its end) */
    }
#ifdef DINGHY_HOST
    if (mach_modes()) printf("%6u ms  machine %u: game over in %s with %d, bests %u %u %u%s\n", fm1_ms, (unsigned)(mb_twin ? mach_no() : mc.which), GH_MODE[mc.mode], (int)mc.score,
                             (unsigned)mach_best(0), (unsigned)mach_best(1), (unsigned)mach_best(2), mc.unlocked ? ", ROCK and CRYSTAL open" : "");
#endif
}
static void num_str(char *b, int32_t v)
{
    char t[12]; int32_t n = 0, k = 0;
    if (v <= 0) t[n++] = '0';
    while (v > 0 && n < 10) { t[n++] = (char)('0' + v % 10); v /= 10; }
    while (n) b[k++] = t[--n];
    b[k] = 0;
}
static void mach_hud(void)
{
    char b[16]; int32_t i;
    num_str(b, mc.score);
    gtextr(234, 8, b, th->text, 2);
    for (i = 0; i < imin(mc.lives, 8); i++) gtext(8 + i * 9, 8, "\xE2\x99\xA5", th->caps[0], 1);
    if (mc.mode) gtext(mach_no() == 1 ? 50 : 8, mach_no() == 1 ? 8 : 18, GH_MODE[mc.mode], th->caps[0], 1);   /* (ROCK or CRYSTAL: said under the hearts, as on the Road; JUICE WORKS has a tank there: beside them) */
    if (mc.msg_t > 0) { galpha(imin(256, mc.msg_t * 256 / 300)); gfit(120, 40 - (700 - mc.msg_t) / 60, 232, mc.which == MACH_MM && mb.say ? mb.say : TR(mc.msg), mc.msg == T_MISS ? th->caps[0] : th->pad, ts(2, 4)); galpha(256); }
}
/* the start (and the end) of a machine: its name; PLAY starts; HOME shows how it is played; REC goes back */
static void mach_card(const char *name, col_t c)
{
    char b[40]; const char *p;
    /* (the modes' line: not on a first visit, while HOME's box waits over the card: PLAY's line stays clear of the box) */
    int32_t y, a = ts(1, 3), used, n = 0, modes = mach_modes() && !mc.hb, newm = modes && mc.state == MS_OVER && mc.unlocked && mc.t < 3200;
    uint32_t bst = mach_best(mc.mode);           /* (a machine with modes: the best of the mode chosen) */
    if (mach_no() == 2 && mc.state == MS_TITLE) {   /* (NIGHT BLOOM's start: its garden in colour, a shade behind the words only) */
        int32_t sh = 14 + 2 * ts(3, 4) + 5 * (tsz() ? 3 : 2) + 4 + 2 * TLH(ts(1, 3)) + (modes ? MODE_ROW_H : 0), yy;
        for (yy = 0; yy < sh + 24; yy++) { galpha(yy < sh ? 150 : 150 * (sh + 24 - yy) / 24); grect(0, yy, AC_W, 1, th->bg); SIDE_RECT(yy, 1, th->bg); }
        galpha(256);
    } else gveil(th->bg, 24);
    TCH_COVER();                                 /* (touch: the card's own lines: PLAY's, HOME's, REC's) */
    used = gfit(120, 14 + 2 * ts(3, 4), 232, name, c, tsz() ? 3 : 2);
    y = 14 + 2 * ts(3, 4) + 5 * used + 10;
    if (mc.which == MACH_MM && !mb_twin && mc.state == MS_TITLE) { gtextc(120, y - 7, mb_ver_str(mb.cur), th->mute, 1); y += 4; }   /* (a loaded one: its version; the build's own twin, none) */
    if (mc.state == MS_OVER) {                   /* how it went */
        y += gblock(4, y, 232, TR(T_GAMEOVER), th->caps[0], ts(2, 3), 1);
        num_str(b, mc.score); gtextc(120, y + 4, b, th->text, 4); y += 30;
    }
    if (modes) {                                 /* the modes: KNOB 1. After the game that opened them, for three seconds: what opened */
        if (newm) {
            galpha(iclamp((mc.t - 700) * 256 / 300, 0, 256));
            grect(18, y, 204, 38, th->panel); gbox(18, y, 204, 38, c);
            gfit(120, y + 5, 196, TR(T_GH_NEWMODES), th->pad, 2);
            gtextc(120, y + 22, "ROCK   CRYSTAL", th->text, 2);
            galpha(256); y += 42;
        } else if (mc.state == MS_TITLE) { mach_modes_draw(y, 1, c); y += MODE_ROW_H; }
        else if (gh_open() > 1) { mach_modes_draw(y, 0, c); y += 18; }
    }
    while (a > 1 && y + gblock_h(232, TR(mc.state == MS_OVER ? T_PLAY_AGAIN : T_PLAY_START), a) + gblock_h(232, TR(T_HOME_CONTROLS), a)
           + (bst ? TLH(a) : 0) + 12 > 238 - gblock_h(232, TR(T_REC_BACK), ts(1, 2))) a--;
    galpha(140 + ipulse((uint32_t)mc.t, 1600) * 116 / 256);
    TCH_AT(0, y - 2, AC_W, gblock_h(232, TR(mc.state == MS_OVER ? T_PLAY_AGAIN : T_PLAY_START), a) + 4, TCH_BTN, BTN_PLAY);
    y += gblock(4, y, 232, TR(mc.state == MS_OVER ? T_PLAY_AGAIN : T_PLAY_START), th->pad, a, 1) + 6;
    galpha(256);
    if (bst) {
        for (p = TR(T_BEST); *p && n < 24; ) b[n++] = *p++;
        b[n++] = ' '; num_str(b + n, (int32_t)bst);
        gfit(120, y + 2 * a, 232, b, th->mute, a);
    }
    y = gfoot(238, TR(T_REC_BACK), th->mute, th->bg, ts(1, 2));   /* at the foot: HOME, and under it REC */
    TCH_AT(0, y - 2, AC_W, 240 - y, TCH_BTN, BTN_REC);
    if (!mc.hb) gfoot(y - 2, TR(T_HOME_CONTROLS), th->text, th->bg, a);   /* (not while the HOME box is up) */
    TCH_AT(0, y - 4 - gblock_h(232, TR(T_HOME_CONTROLS), a), AC_W, gblock_h(232, TR(T_HOME_CONTROLS), a) + 2, TCH_IF(!mc.hb, TCH_BTN), BTN_HOME);
}
/* The first visit to a machine (no game started on it, its HOME never opened): HOME in the middle of the card, the
 * button as it is on the panel, pressing itself now and then, and what it is for under it; the HOME line at the foot is
 * not drawn while it is there. It stays until HOME is opened or a game is started (then the line is back for good);
 * touching a knob or a key sets it aside for three seconds, so the card can be used under it. */
#define HB_IN 400
#define HB_REST 3000
static void home_big_draw(uint32_t tm)
{
    const char *s = TR(T_HOME_CONTROLS), *r = s;
    int32_t al = mc.hb_al, a = ts(1, 2), u = 3, bw, bh, w = 154, tw = 138, h, th_, x, y, kx, ky, rise, down;
    if (!mc.hb || al <= 0 || mc.state != MS_TITLE || tix.on) return;
    rise = (256 - al) * 18 / 256;
    while (*r && *r != ':') r++;                 /* the words after "HOME:" (every language writes it so) */
    if (*r) r++; else r = s;
    while (*r == ' ') r++;
    while (a > 1 && gblock_h(tw, r, a) > 2 * TLH(a)) a--;
    bw = gtextw("HOME", u) + 6 * u; bh = 9 * u; th_ = gblock_h(tw, r, a);
    h = 12 + bh + 8 + th_ + 8;
    x = 120 - w / 2; y = 120 - h / 2 + rise;
    galpha(al * 110 / 256); grect(0, 0, AC_W, AC_H, th->bg); SIDE_RECT(0, AC_H, th->bg);   /* the card stays, dimmed under it */
    galpha(al);
    grect(x, y, w, h, th->panel);
    TCH_AT(x, y, w, h, TCH_BTN, BTN_HOME);         /* (touch: the box is HOME) */
    galpha(al * (150 + ipulse(tm, 900) * 106 / 256) / 256);
    { col_t mcol = th->caps[mach_no() * 2 % 5]; gbox(x, y, w, h, mcol); gbox(x + 1, y + 1, w - 2, h - 2, mcol); }
    galpha(al);
    down = (tm % 1400u) < 200u;                  /* the key pressing itself: down, lit */
    kx = 120 - bw / 2; ky = y + 12 + (down ? 2 : 0) + (tsin(tm, 70, 0) + 16384) * 2 / 32768;
    if (!down) grect(kx + 2, ky + 2, bw, bh, th->bg);   /* (its shadow, gone as it goes down) */
    grect(kx, ky, bw, bh, down ? th->pad : th->bg);
    gbox(kx, ky, bw, bh, th->pad); gbox(kx + 1, ky + 1, bw - 2, bh - 2, th->pad);
    gtext(kx + 3 * u, ky + 2 * u, "HOME", down ? th->bg : th->pad, u);
    gblock(x + (w - tw) / 2, y + 12 + bh + 8, tw, r, th->text, a, 1);
    galpha(256);
}
static void mach_over(void)
{
    mc.state = MS_OVER; mc.t = 0;
    mz_nudge_clear();                            /* (the game's last touches on the tune go with it) */
    mach_modes_over();                           /* (its score against the best of its mode; what a good PEBBLE game opens) */
    if (!mc.unlocked) { sfx(60, 0, 500, W_TRI, 3000, 5, 150); sfx(55, 180, 500, W_TRI, 3000, 5, 150); sfx(48, 360, 1200, W_TRI, 3000, 5, 150); }   /* (the game that opened ROCK and CRYSTAL ends on their chime instead) */
    /* the tickets: JUICE WORKS one for every 25 points, NIGHT BLOOM one for every 8, and one for having played */
    /* a machine loaded that is not one of the firmware's three: its best is kept with its slot; the three (built in or
       loaded) a round done; the tickets as its header says (the three: 25, 8) */
    if (mach_no() == MACH_MM) { if (ms.rec[mb.cur].best != best[MACH_MM]) { ms.rec[mb.cur].best = best[MACH_MM]; save_dirty = 1; } }
    else pf_round_done(mach_no());
    tix_pay(1 + (mach_per_ticket() ? mc.score / mach_per_ticket() : 0), th->caps[mc.which == MACH_MM ? mm_cur()->cap % 5u : mc.which * 2u % 5u]);
}

/* ---------------------------------------------------------------- CRYSTAL ROAD: a loaded machine since stage M4
 * (2026-12-03), firmware/machines/road.c, its lesson with it; the browser's game and the tests carry it as a twin
 * (ac_slots.h MM_TWINS). What stays here is what the rest of the firmware shows of it or shares with it: the bests and
 * crystals in the save (the machine reaches them through a->fw, MMW_ROAD_SAVE), the scores page (EDIT), the keyboard
 * drawn at the foot (UNDERSONG's places, the shop) and the songs in CRYSTAL ROAD's order (the jukebox's knob). */
static const col_t GH_ZONE[4] = {AC_RGB(255, 214, 40), AC_RGB(255, 255, 255), AC_RGB(40, 224, 96), AC_RGB(48, 112, 255)};
static uint16_t gh_best[JUKE_N][3];              /* (kept in the save) the best of each song in each mode */
static uint8_t gh_gem[JUKE_N];                   /* its crystals, two bits a mode */
static int gh_gems_of(int t, int m) { return gh_gem[t % JUKE_N] >> (m * 2) & 3; }
static int32_t gh_crystals(void)                 /* crystals earned over every song and mode (of 54) */
{
    int32_t t, m, n = 0;
    for (t = 0; t < JUKE_N; t++) for (m = 0; m < 3; m++) n += gh_gems_of(t, m);
    return n;
}
static int gh_key_lane(int k, int L) { return L == 4 ? KEY_ZONE[k] : (k * 15 / 26) * L / 16; }   /* (four: the keyboard's colours) */
/* where key k sits on a strip 240 px wide: the 16 keys of the bottom row 15 px apart, the 11 of the top row between */
static int32_t gh_key_x(int k)
{
    int i, w = 0;
    for (i = 0; i < k; i++) if (!KEY_IS_SHARP[i]) w++;
    return KEY_IS_SHARP[k] ? w * 15 : w * 15 + 7;
}
static col_t gh_col(int lane, int L) { return GH_ZONE[lane * 4 / L]; }
/* the keyboard at the foot of the screen: the FM-1's two rows as they lie under the hands. A lit key is filled in its
 * lane's colour, a glowing one outlined in it, a held one white */
static void gh_kb(int32_t y0, uint32_t lit, uint32_t dim, uint32_t down, int L)
{
    int k;
    grect(0, y0 - 4, 240, 240 - y0 + 4, th->bg);
    for (k = 0; k < AC_NKEY; k++) {
        int32_t x = gh_key_x(k), sh = KEY_IS_SHARP[k], bx = sh ? x - 4 : x - 6, by = sh ? y0 : y0 + 11, w = sh ? 9 : 13, h = sh ? 9 : 14;
        col_t c = gh_col(gh_key_lane(k, L), L);
        TCH_AT(bx, by, w, h, TCH_KEY, k);          /* (touch: a key, as on the FM-1; stroked along, they play in turn) */
        if (down >> k & 1u) { grect(bx, by + 1, w, h, th->text); continue; }
        if (lit >> k & 1u) { grect(bx, by, w, h, c); continue; }
        if (dim >> k & 1u) { galpha(70); grect(bx, by, w, h, c); galpha(256); gbox(bx, by, w, h, c); continue; }
        galpha(110); gbox(bx, by, w, h, th->mute); galpha(256);
    }
}
/* a grade crystal (of three): earned, filled; not, an outline */
static void gh_gem_draw(int32_t x, int32_t y, int32_t s, col_t c, int on)
{
    int32_t xy[8];
    xy[0] = x; xy[1] = y - s; xy[2] = x + s * 2 / 3; xy[3] = y; xy[4] = x; xy[5] = y + s; xy[6] = x - s * 2 / 3; xy[7] = y;
    if (on) { galpha(70); gdisc(x, y, s + 3, c); galpha(256); gpoly(xy, 4, c); gline(x, y - s, x, y + s, th->text); }
    else { galpha(120); gpolyline(xy, 4, 1, th->mute); galpha(256); }
}
/* CRYSTAL ROAD's songs go slowest first: OPAL TIDE, SPORE DRIFT, ... ROLL ON (YOUR SONG where its tempo puts it) */
static uint32_t gh_bpm(uint32_t t) { t %= JUKE_N; return t ? SONGS[t].bpm : take_bpm; }
static int32_t gh_song_pos(uint32_t t)           /* its place in that order */
{
    uint32_t k; int32_t n = 0;
    t %= JUKE_N;
    for (k = 0; k < JUKE_N; k++) if (gh_bpm(k) < gh_bpm(t) || (gh_bpm(k) == gh_bpm(t) && k < t)) n++;
    return n;
}
static uint32_t gh_song_step(uint32_t t, int32_t d)   /* the next song that way (d > 0 faster), round */
{
    int32_t want = (gh_song_pos(t) + (d > 0 ? 1 : JUKE_N - 1)) % JUKE_N;
    uint32_t k;
    for (k = 0; k < JUKE_N; k++) if (gh_song_pos(k) == want) return k;
    return t;
}
static const char *gh_song_name(uint32_t t) { return t % JUKE_N ? SONGS[t % JUKE_N].name : TR(T_SONG_JUKE); }   /* (the take: YOUR SONG) */
/* EDIT: CRYSTAL ROAD's page of the scores: every song, its crystals in each mode and its best (of any mode) */
static void gh_scores_draw(int32_t y0)
{
    int k, m;
    col_t nc = th->caps[0];
    gfit(120, y0, 232, MACH_NAME[0], nc, 2);
    for (m = 0; m < 3; m++) gfit(132 + m * 28, y0 + 18, 26, m == 0 ? "PEB" : m == 1 ? "ROCK" : "CRY", th->mute, 1);
    for (k = 0; k < JUKE_N; k++) {
        int32_t y = y0 + 32 + k * 25, bs = 0;
        char b[8];
        gfit(64, y + 2, 116, gh_song_name((uint32_t)k), k == 0 ? th->pad : th->text, 1);
        for (m = 0; m < 3; m++) {
            int g;
            for (g = 0; g < 3; g++) gh_gem_draw(124 + m * 28 + g * 8, y + 5, 4, nc, g < gh_gems_of(k, m));
            bs = imax(bs, gh_best[k][m]);
        }
        if (bs) { num_str(b, bs); gtextr(236, y + 2, b, th->pad, 1); } else gtextr(236, y + 2, "-", th->mute, 1);
        galpha(100); ghl(6, 234, y + 16, th->mute); galpha(256);
    }
}

/* ---------------------------------------------------------------- JUICE WORKS */
/* Four taps of mushroom juice over a counter with four bays. KNOB 1-4 open and close the taps (three clicks:
 * a trickle, a pour, a gush). The keys under a tap put a glass in its bay; pressed again (as they are let go) the
 * glass is served; held while a key under another tap is pressed, the glass moves there. Tickets hang between the
 * taps: each shows the drink to make, layer by layer, in a glass the very size and shape of the ones under the taps.
 * The first two drinks of more than one juice wait twice as long. Juice on the floor, a glass run over, a wrong drink
 * or a ticket left too long costs a drop of the five.
 *
 * The modes (mc.mode; PEBBLE is the game above, untouched): ROCK four drops, CRYSTAL three; drinks of two and three
 * juices from the first order; less patience, orders sooner, a fill must be nearer its mark (JW_TOL); a ticket may
 * ask for its drink twice (CRYSTAL: three times), "x2" on it; CRYSTAL also asks for half parts, between two marks.
 * A drink pays twice as much in ROCK, three times in CRYSTAL.
 *
 * The music (docs/MACHINE-MUSIC.md): each juice is a part of the jukebox's tune (JW_NUDGE: bass, arpeggio, drums,
 * lead). Its tank swells as its part sounds and each of its notes is a bubble rising under its tap, as high as the
 * note is; an open tap leans on its part (a trickle a little, a pour or a gush fully). A drink served sparkles, a
 * PERFECT one opens the tune; SELECT stirs (opens it too), ARP shakes the bar, SEQ held hushes the drums. With no
 * jukebox tune to watch the four tanks take the clock's beats in turn. */
#define JW_NTK 3
#define JW_NB 12                                 /* bubbles of the tune on the wall at once */
#define JW_UPX 6                                 /* px to a part, on a glass and on a ticket alike */
#define JW_CAP 6                                 /* parts a glass holds */
#define JW_FLOOR 204
#define JW_X(k) (30 + (k) * 60)
static const col_t JW_COL[4] = {AC_RGB(255, 60, 172),   /* the first juice a bright pink */
                                 AC_RGB(255, 255, 255), AC_RGB(40, 224, 96), AC_RGB(48, 112, 255)};
static const uint8_t JW_TOL[3] = {184, 136, 96};   /* how far off a mark still serves (Q8 parts): PEBBLE nearly three quarters of one, CRYSTAL three eighths */
static const uint8_t JW_NUDGE[4] = {MZN_BASS, MZN_ARP, MZN_DRUMS, MZN_LEAD};   /* the part each juice is */
static const uint8_t JW_LEAN[4] = {0, 96, 176, 255};   /* how far an open tap leans on its part: a trickle under MZ_MORE */
static const uint16_t JW_RATE[4] = {0, 150, 330, 700};   /* parts (Q8) a second, by how far the tap is open */
typedef struct { uint8_t n, c[3]; int32_t v[3]; } jw_glass_t;   /* layers from the bottom: colour, parts (Q8) */
static struct {
    uint8_t valve[4], has[4], used[4];
    jw_glass_t g[4], out;
    int32_t puddle[4], splash[4], out_t, out_x, out_ok;
    struct { uint8_t on, n, c[3], u[3], x; int32_t t, life; } tk[JW_NTK];   /* u: half parts; x: glasses of it still wanted */
    int32_t spawn_t, served, multi;              /* multi: drinks of two juices or more asked for so far */
    int32_t hs, ht, knobbed;                     /* the first drink's hints: which is due (0 a key, 1 a knob, 2 serve, 3 none), ms waited; a knob turned yet */
    uint32_t prev_keys, seed, nseed;
    struct { uint32_t w; uint8_t col, h, r; } bub[JW_NB];   /* the tune's bubbles: the tick << 8 it began, whose juice, how high it goes, its size (0x80: a ring) */
    uint32_t seen[6], beat_seen, nb;             /* each part's last stamp; the last beat seen (no tune); bubbles made */
    int32_t shake;                               /* ARP: the bar shaken, ms left */
} jw;
static int jw_zone(int key) { return KEY_ZONE[key]; }
static int32_t jw_total(const jw_glass_t *g) { return (g->n > 0 ? g->v[0] : 0) + (g->n > 1 ? g->v[1] : 0) + (g->n > 2 ? g->v[2] : 0); }
static void jw_hurt(int k)                       /* a drop lost; k: the bay it happened in, or -1 */
{
    mc.combo = 0; mc.lives--; mc.flash = 300; mach_msg(T_MISS);
    if (k >= 0) jw.splash[k] = 500;
    sfx_ex(43, 0, 400, W_SAW, 3400, 2, 120, 0, 0, 65150);
    if (mc.lives <= 0) mach_over();
}
static void jw_ticket(void)
{
    uint32_t i, r, k, m = mc.mode, tot = 0;
    for (i = 0; i < JW_NTK; i++) if (!jw.tk[i].on) break;
    if (i == JW_NTK) return;
    r = ihash(jw.seed + jw.nseed * 7u); jw.nseed++;
    jw.tk[i].n = (uint8_t)(jw.served >= 12 && (r & 7u) < 2u ? 3 : jw.served >= 3 && (r & 7u) < 5u ? 2 : 1);
    if (m) jw.tk[i].n = (uint8_t)((m == 2 || jw.served >= 4) && (r & 7u) < 3u ? 3 : (r & 7u) < 5u + m ? 2 : 1);   /* (mixed from the first) */
    for (k = 0; k < jw.tk[i].n; k++) {
        uint32_t c = ihash(r + k * 31u) % 4u, u;
        if (k && c == jw.tk[i].c[k - 1]) c = (c + 1u + ihash(r + k * 5u) % 3u) % 4u;   /* a layer is never its neighbour's colour */
        u = 1u + ihash(r + k * 13u + 3u) % (jw.tk[i].n == 1 ? 4u : jw.tk[i].n == 2 ? 3u : 2u);
        jw.tk[i].c[k] = (uint8_t)c; jw.tk[i].u[k] = (uint8_t)(u * 2u); tot += u * 2u;
    }
    jw.tk[i].life = imax(20000, 42000 - jw.served * 1100) + (jw.tk[i].n - 1) * 9000;
    jw.tk[i].x = 1;
    if (!m) { if (jw.tk[i].n > 1 && jw.multi++ < 2) jw.tk[i].life *= 2; }   /* the first two mixed drinks: twice the time */
    else {                                       /* ROCK three quarters of the patience, CRYSTAL five eighths */
        jw.tk[i].life = jw.tk[i].life * (m == 1 ? 6 : 5) / 8;
        if (jw.tk[i].n < 3 && (r >> 8 & 3u) < m) {   /* the same drink twice (ROCK one order in four, CRYSTAL one in two; a single juice there: maybe three times) */
            jw.tk[i].x = (uint8_t)(2u + (m == 2 && jw.tk[i].n == 1 && (r >> 10 & 1u)));
            jw.tk[i].life += (jw.tk[i].x - 1) * jw.tk[i].life / 2;
        }
        if (m == 2 && (r >> 11 & 1u) && tot < 2u * JW_CAP) jw.tk[i].u[(r >> 12) % jw.tk[i].n]++;   /* CRYSTAL: half a part more, between two marks */
    }
    jw.tk[i].t = jw.tk[i].life; jw.tk[i].on = 1;
#ifdef DINGHY_HOST
    printf("%6u ms  juice: order %u: %u juices, %u.%u.%u of %u.%u.%u half parts, x%u, waits %d ms\n", fm1_ms, (unsigned)jw.nseed, jw.tk[i].n, jw.tk[i].c[0], jw.tk[i].n > 1 ? jw.tk[i].c[1] : 0, jw.tk[i].n > 2 ? jw.tk[i].c[2] : 0,
           jw.tk[i].u[0], jw.tk[i].n > 1 ? jw.tk[i].u[1] : 0, jw.tk[i].n > 2 ? jw.tk[i].u[2] : 0, jw.tk[i].x, (int)jw.tk[i].life);
#endif
    sfx(79, 0, 120, W_SQUARE, 1400, 2, 120); sfx(86, 90, 200, W_SQUARE, 1400, 2, 120);   /* a bell: an order */
}
static void jw_serve(int z)
{
    jw_glass_t *g = &jw.g[z];
    int32_t i, k, best_i = -1, best_e = 0x7FFFFFFF;
    jw.has[z] = 0; jw.out = *g; jw.out_t = 500; jw.out_x = JW_X(z); jw.out_ok = 0;
    jw.hs = 3;                                   /* (served: the hints are done with) */
    if (!g->n) { snd_ui(60); return; }           /* an empty glass back on the shelf: nothing lost */
    for (i = 0; i < JW_NTK; i++) {
        int32_t e = 0;
        if (!jw.tk[i].on || jw.tk[i].n != g->n) continue;
        for (k = 0; k < g->n; k++) {
            if (jw.tk[i].c[k] != g->c[k]) break;
            e = imax(e, iabs(g->v[k] - ((int32_t)jw.tk[i].u[k] << 7)));
        }
        if (k == g->n && e <= JW_TOL[mc.mode] && e < best_e) { best_e = e; best_i = i; }
    }
#ifdef DINGHY_HOST
    if (best_i < 0) printf("%6u ms  juice: a glass of %d half parts nobody asked for\n", fm1_ms, (int)(jw_total(g) >> 7));
#endif
    if (best_i < 0) { jw_hurt(z); return; }      /* nobody asked for that */
    mc.combo++; jw.served++; jw.out_ok = 1;
    mc.score += (10 * g->n + (best_e < 64 ? 10 : 0) + jw.tk[best_i].t * 10 / jw.tk[best_i].life + imin(mc.combo, 10)) * (1 + mc.mode);
    mach_msg(best_e < 64 ? T_PERFECT : T_GOOD);
#ifdef DINGHY_HOST
    printf("%6u ms  juice: served (off by %d), %d points\n", fm1_ms, (int)best_e, (int)mc.score);
#endif
    if (--jw.tk[best_i].x) jw.tk[best_i].t = imin(jw.tk[best_i].life, jw.tk[best_i].t + jw.tk[best_i].life / 3);   /* (wanted again: a little more patience) */
    else jw.tk[best_i].on = 0;
    mz_nudge(MZN_SPARK, 80 + 20 * imin(mc.combo, 5));   /* the tune: a sparkle; a PERFECT one opens it up */
    if (best_e < 64) mz_nudge(MZN_OPEN, 160);
    for (k = 0; k < g->n; k++) sfx(72 + SC_PEN[(g->c[k] + k) % 5], (uint32_t)k * 90u, 500, W_SINE, 2600, 3, 170);
    snd_chime(best_e < 64);
}
/* the hint due now (5 s with nothing done, each in turn), and the bay it is about; -1: none */
static int jw_hint_bay(void)
{
    int k;
    if (jw.hs >= 3 || jw.ht < 5000 || mc.state != MS_PLAY) return -1;
    if (jw.hs == 0) {                            /* the keys under the tap of the first order's bottom juice */
        for (k = 0; k < JW_NTK; k++) if (jw.tk[k].on) return jw.tk[k].c[0];
        return 0;
    }
    for (k = 0; k < 4; k++) if (jw.has[k]) return k;   /* the bay with the glass: its knob, its keys */
    return -1;
}
/* a game of JUICE WORKS begins (mach_start, which has set the score, the state and mc.mode; mc.lives is set here) */
static void juice_start(void)
{
    uint32_t i, now = tr_now_q8() >> 8;
    for (i = 0; i < sizeof jw; i++) ((uint8_t *)&jw)[i] = 0;
#ifdef AC_TEST_JMODE                             /* (tests, JMODE=1|2: the game in ROCK or CRYSTAL whatever is open) */
    mc.mode = AC_TEST_JMODE;
#endif
    mc.lives = 5 - mc.mode; jw.seed = now * 31u + 7u; jw.spawn_t = 1800; jw.prev_keys = in.keys;   /* (the first order once ORDER UP! goes) */
#ifdef AC_TEST_CATCH
    jw.seed = 1;
#endif
}
/* every frame its start card or the card after a game is up (not while the tickets come out): nothing yet */
static void juice_card(int32_t dt) { (void)dt; }
static void juice_tick(int32_t dt)
{
    uint32_t down = in.kdown, up = jw.prev_keys & ~in.keys, zheld = 0;
    int32_t k, i;
    jw.ht += dt;                                 /* the first drink: a hint for each thing not done in 5 s */
    for (k = 0; k < 4; k++) if (in.enc[ENC_KNOB1 + k]) jw.knobbed = 1;
    if (jw.hs == 0 && down) { jw.hs = 1; jw.ht = 0; }
    if (jw.hs == 1 && jw.knobbed) { jw.hs = 2; jw.ht = 0; }
    /* the hands on the tune besides the taps: SELECT stirs (the tune opens), ARP shakes the bar (the arpeggio answers,
       glints), SEQ held hushes the drums (and for half a bar after) */
    if (in.enc[ENC_SELECT]) mz_nudge(MZN_OPEN, 48 * iabs(in.enc[ENC_SELECT]));
    if (BDOWN(BTN_ARP)) { jw.shake = 500; mz_nudge(MZN_ARP, 150); mz_nudge(MZN_SPARK, 70); sfx(96, 0, 60, W_NOISE, 500, 1, 60); }
    if (BHELD(BTN_SEQ) && mz_level(MZN_HUSH) < 48) mz_nudge(MZN_HUSH, 24);
    if (jw.shake > 0) jw.shake -= dt;
    led_breathe_want |= 1u << BTN_ARP | 1u << BTN_SEQ;
    for (k = 0; k < 4; k++) {                    /* the taps */
        int32_t d = in.enc[ENC_KNOB1 + k];
        if (d) {
            int v = iclamp(jw.valve[k] + d, 0, 3);
            if (v != jw.valve[k]) { jw.valve[k] = (uint8_t)v; sfx(48 + v * 5 + k * 2, 0, 90, W_SQUARE, 1300, 1, 60); }
        }
    }
    for (k = 0; k < AC_NKEY; k++) if (in.keys >> k & 1u) zheld |= 1u << jw_zone(k);
    for (k = 0; k < AC_NKEY; k++)                /* a key let go over a glass that was there when it went down: served */
        if (up >> k & 1u) {
            int z = jw_zone(k);
            if (jw.has[z] && !jw.used[z] && !(zheld >> z & 1u)) { jw_serve(z); jw.used[z] = 1; if (mc.state != MS_PLAY) return; }
        }
    for (k = 0; k < 4; k++) if (!(zheld >> k & 1u)) jw.used[k] = 0;
    for (k = 0; k < AC_NKEY; k++)
        if (down >> k & 1u) {
            int z = jw_zone(k), a = -1;
            if (!jw.has[z]) {
                for (i = 0; i < 4; i++) if (i != z && jw.has[i] && (zheld >> i & 1u)) a = i;
                if (a >= 0) {                    /* held there, pressed here: the glass moves */
                    jw.g[z] = jw.g[a]; jw.has[z] = 1; jw.has[a] = 0; jw.used[a] = 1; jw.used[z] = 1;
                    sfx(76, 0, 120, W_TRI, 2200, 2, 120); sfx(96, 0, 60, W_NOISE, 500, 1, 60);
                } else {                         /* a fresh glass */
                    jw.has[z] = 1; jw.g[z].n = 0; jw.used[z] = 1;
                    sfx(88 + z * 2, 0, 160, W_SINE, 1800, 1, 160);
                }
            }
        }
    jw.prev_keys = in.keys;
    for (k = 0; k < 4; k++) {                    /* what is open, flows */
        int32_t add = (int32_t)JW_RATE[jw.valve[k]] * dt / 1000;
        if (jw.splash[k] > 0) jw.splash[k] -= dt;
        if (!add) { jw.puddle[k] = imax(0, jw.puddle[k] - dt / 8); continue; }
        if (mz_level(JW_NUDGE[k]) < JW_LEAN[jw.valve[k]]) mz_nudge(JW_NUDGE[k], 16);   /* an open tap leans on its part of the tune */
        if (jw.has[k]) {
            jw_glass_t *g = &jw.g[k];
            int32_t was = jw_total(g), now;
            if (!g->n || (g->c[g->n - 1] != k && g->n < 3)) { g->c[g->n] = (uint8_t)k; g->v[g->n] = 0; g->n++; }
            g->v[g->n - 1] += add;
            now = was + add;
            if ((now >> 8) != (was >> 8) && (now >> 8) <= JW_CAP)   /* each part reached, a note higher: the ear can count */
                sfx_ex(60 + SC_PEN[(now >> 8) % 5] + 12 * ((now >> 8) / 5), 0, 220, W_TRI, 2400, 2, 150, 0, (k * 2 - 3) * 25, 0);
            if (now > Q8(JW_CAP) + 80) { jw.has[k] = 0; jw_hurt(k); if (mc.state != MS_PLAY) return; }   /* over the brim: lost */
        } else {
            jw.puddle[k] += add;
            if (jw.puddle[k] > 384) { jw.puddle[k] = 0; jw_hurt(k); if (mc.state != MS_PLAY) return; }
        }
    }
    for (i = 0; i < JW_NTK; i++)                 /* the tickets: each waits only so long */
        if (jw.tk[i].on) {
            jw.tk[i].t -= dt;
#ifdef AC_TEST_CATCH
            if (jw.tk[i].t < 2000) jw.tk[i].t = 2000;
#endif
            if (jw.tk[i].t <= 0) { jw.tk[i].on = 0; jw_hurt(-1); if (mc.state != MS_PLAY) return; }
        }
    jw.spawn_t -= dt;
    if (jw.spawn_t <= 0) { jw_ticket(); jw.spawn_t = imax(3800 - mc.mode * 500, 8500 - mc.mode * 1250 - jw.served * 260); }
    if (jw.out_t > 0) jw.out_t -= dt;
    for (k = 0; k < AC_NKEY; k++) {              /* the keys under a glass are lit, the rest glow */
        if (jw.has[jw_zone(k)]) led_key_want |= 1u << k; else led_key_dim_want |= 1u << k;
    }
    k = jw_hint_bay();
    if (k >= 0 && jw.hs != 1 && (mc.t / 300) & 1) for (i = 0; i < AC_NKEY; i++) if (jw_zone((int)i) == k) led_key_want |= 1u << i;   /* (the hint's keys blink) */
}
static void jw_glass_draw(int32_t x, int32_t y, int32_t hw, const jw_glass_t *g, col_t rim)   /* y: its foot */
{
    int32_t k, yy = y - 1, h = JW_CAP * JW_UPX + 4;
    for (k = 0; k < g->n; k++) {
        int32_t lh = imin(g->v[k] * JW_UPX >> 8, yy - (y - h));
        if (lh > 0) { grect(x - hw + 1, yy - lh, hw * 2 - 1, lh, JW_COL[g->c[k]]); yy -= lh; }
    }
    gline(x - hw, y - h, x - hw, y, rim); gline(x + hw, y - h, x + hw, y, rim); ghl(x - hw, x + hw + 1, y, rim);
    for (k = 1; k <= JW_CAP; k++) ghl(x - hw + 1, x - hw + (k % 3 ? 3 : 5), y - 1 - k * JW_UPX, rim);   /* a mark to a part */
}
#if AC_MX
/* (the wide picture) JUICE WORKS' sides: more of the cellar wall and its slow bubbles, the main pipe on to the edges
 * with a joint and a bracket every 48 px (the floor's lines: juice_draw). The taps, glasses and keys stay in the middle */
static void juice_sides(uint32_t tm)
{
    uint32_t k;
    int32_t x;
    for (k = 0; k < 14u; k++) {
        int32_t q = (int32_t)((tm / 14u + k * 97u + 41u) % 260u), x0 = side_at(k, 1501u);
        gclip_side(x0);
        galpha(26); gdisc(x0 + (tsin(tm, 9, (int32_t)k * 7000 + 3000) >> 12), 250 - q, 3 + (int32_t)(k % 4u), JW_COL[(k + 1u) % 4u]);
    }
    gclip_xall(); galpha(256);
    SIDE_RECT(16, 1, th->rim);
    for (x = -24; x > vx0() - 4; x -= 48) { grect(x - 1, 13, 3, 7, th->rim); grect(x, 0, 1, 13, th->mute); }
    for (x = AC_W + 23; x < vx1() + 4; x += 48) { grect(x - 1, 13, 3, 7, th->rim); grect(x, 0, 1, 13, th->mute); }
}
#endif
/* a tank's part of the tune as it sounds, 0..256 (the drums: kick, snare and a little of the hat); with no jukebox
 * tune to watch, the four tanks take the clock's beats in turn */
static int32_t jw_env(int k)
{
    if (!mz_live()) return ((tr_now_q8() / (TICKS_BEAT << 8)) & 3u) == (uint32_t)k ? mz_beat(64) : 0;
    if (k == 2) return imax(mz_env(MZ_KICK, 48), imax(mz_env(MZ_SNARE, 48), mz_env(MZ_HAT, 24) / 3));
    return mz_env(k == 0 ? MZ_BASS : k == 1 ? MZ_ARP : MZ_LEAD, 48);
}
static void jw_bub(uint32_t w, int col, int32_t h, int r)
{
    jw.bub[jw.nb % JW_NB].w = w & ~255u; jw.bub[jw.nb % JW_NB].col = (uint8_t)col; jw.bub[jw.nb % JW_NB].h = (uint8_t)imin(h, 255); jw.bub[jw.nb % JW_NB].r = (uint8_t)r;
    jw.nb++;
}
/* the tune on the wall: each note a bubble under its juice's tap, rising as high as the note is (the lead's: a ring
 * that widens); the wall's own slow bubbles and the floor take the chord's colour and breathe on the beat */
static void jw_tune_draw(uint32_t tm)
{
    static const uint8_t COL[6] = {2, 2, 2, 0, 1, 3}, DRUM[3][2] = {{40, 5}, {120, 4}, {230, 2}};   /* kick low and big, snare, hat high and tiny */
    uint32_t now = tr_now_q8(), p = mz_pos(), ch = MZ_CHORD(p), bt = now / (TICKS_BEAT << 8);
    int32_t k, beat = mz_beat(48), sp = mz_level(MZN_SPARK), op = mz_level(MZN_OPEN);
    if (p) {
        for (k = 0; k < 6; k++)
            if (mz_new(k, &jw.seen[k])) jw_bub(jw.seen[k], COL[k], k < 3 ? DRUM[k][0] : mz_height(k), k < 3 ? DRUM[k][1] : k == MZ_LEAD ? 0x80 : k == MZ_BASS ? 6 : 3);
    } else if (bt != jw.beat_seen) jw_bub(bt * (TICKS_BEAT << 8), (int)(bt & 3u), 60 + (int32_t)(ihash(bt) & 127u), 4);
    jw.beat_seen = bt;
    galpha(36 + op / 6 + beat / 16); grect(0, JW_FLOOR + 5, AC_W, AC_H - JW_FLOOR - 5, JW_COL[ch]); SIDE_RECT(JW_FLOOR + 5, AC_H - JW_FLOOR - 5, JW_COL[ch]);
    for (k = 0; k < 10; k++) {                   /* the cellar wall: slow bubbles of the four juices */
        int32_t q = (int32_t)((tm / 14u + (uint32_t)k * 97u) % 260u);
        galpha(26 + beat / 16); gdisc(12 + (k * 53) % 220 + (tsin(tm, 9, k * 7000) >> 12), 250 - q, 3 + k % 4 + beat / 100, JW_COL[(k + ch) % 4]);
    }
    for (k = 0; k < JW_NB; k++) {
        uint32_t a = now - jw.bub[k].w;
        int32_t q, x, y, r = jw.bub[k].r;
        if (!r || a >= 144u << 8) continue;      /* (a beat and a half each) */
        q = (int32_t)(a / 144u);
        x = JW_X(jw.bub[k].col) + (int32_t)(((jw.bub[k].w >> 8) * 5u + (uint32_t)r * 3u) % 15u) - 7;
        y = JW_FLOOR - 6 - (30 + jw.bub[k].h * 100 / 256) * (65536 - (256 - q) * (256 - q)) / 65536;
        galpha((256 - q) * 170 / 256);
        if (r & 0x80) { gcirc(x, y, 2 + q * 7 / 256, JW_COL[3]); gcirc(x, y, 1 + q * 7 / 256, JW_COL[3]); }
        else gdisc(x, y, r, JW_COL[jw.bub[k].col]);
    }
    for (k = 0; k < sp / 36; k++) {              /* MZN_SPARK: glints on the wall, others each sixteenth */
        uint32_t h = ihash((uint32_t)k * 77u + now / (TICKS_STEP << 8));
        int32_t x = 8 + (int32_t)(h % 224u), y = 66 + (int32_t)((h >> 8) % 130u);
        galpha(90 + sp / 2); grect(x - 2, y, 5, 1, th->text); grect(x, y - 2, 1, 5, th->text);
    }
    galpha(256);
}
static void juice_draw(void)
{
    uint32_t tm = (uint32_t)mc.t;
    int32_t k, i, slosh = imax(imax(mz_env(MZ_KICK, 48), mz_beat(48) / 2), jw.shake > 0 ? 256 : 0), hush = mz_level(MZN_HUSH), e = mz_live() ? mz_env(MZ_BASS, 96) : mz_beat(96);
    gclear(th->bg);
    jw_tune_draw(tm);
    ghl(0, 240, 16, th->rim);                    /* the main pipe the four tanks hang from; each bass note a gulp along it */
    if (e) { galpha(e); grect((256 - e) * 236 / 256, 14, 9, 5, JW_COL[0]); galpha(256); }
    /* what the hands are doing to the tune, between the drops and the score: open (a ring), a hush (a rest), a sparkle */
    if ((i = mz_level(MZN_OPEN)) > 0) { galpha(i); gcirc(112, 8, 4, th->text); gcirc(112, 8, 2, th->text); }
    if (hush) { galpha(imin(256, hush * 5)); grect(123, 6, 11, 4, th->text); ghl(121, 136, 12, th->text); }
    if ((i = mz_level(MZN_SPARK)) > 0) { galpha(i); grect(142, 8, 9, 1, th->text); grect(146, 4, 1, 9, th->text); grect(144, 6, 5, 5, th->pad); }
    galpha(256);
#if AC_MX
    juice_sides(tm);
#endif
    for (k = 0; k < 4; k++) {
        int32_t x = JW_X(k), v = jw.valve[k], top = JW_FLOOR, pe = jw_env(k), lv = mz_level(JW_NUDGE[k]);
        col_t c = JW_COL[k];
        char nm[2] = {(char)('1' + k), 0};
        grect(x - 1, 16, 3, 6, th->rim);
        galpha((70 + (tsin(tm, 18, k * 15000) >> 9)) * (256 - hush / 2) / 256 + pe / 4); gdisc(x, 36, 24 + pe / 64, c);   /* its glow, with its part of the tune */
        if (lv) { galpha(lv); garc(x, 39, 26, 23, 32768, 65536, c, lv >= (int32_t)MZ_MORE); }   /* leaned on: a halo over it, thick from MZ_MORE */
        galpha(256);
        gellf(x, 40, 21, 18, th->bg, 1); grect(x - 21, 40, 43, 9, th->bg);         /* the tank: a cap of glass, juice in it, lifted as its part sounds */
        galpha(190); gellf(x, 40, 19, 12 + pe * 3 / 256, c, 1); grect(x - 19, 40, 39, 7, c); galpha(256);
        garc(x, 40, 21, 18, 32768, 65536, th->text, 0); gline(x - 21, 40, x - 21, 48, th->text); gline(x + 21, 40, x + 21, 48, th->text); ghl(x - 21, x + 22, 48, th->text);
        gtextc(x + 1, 33, nm, th->bg, 2);
        grect(x - 3, 49, 7, 11, th->panel); gbox(x - 3, 49, 7, 11, th->text);      /* the tap, and how far it is open */
        /* (touch: the tank and its tap pulled down to open it, a click every 10 px, pushed up to close; under it, its bay
           and the keys drawn there are its colour's key: a glass put down, served as it is let go, held while another
           bay is tapped to move it) */
        TCH_AT(x - 24, 18, 48, 44, TCH_ENC, TCHE(ENC_KNOB1 + k, 10, TCHE_V | TCHE_NEG | TCHE_ONE));
        TCH_AT(x - 27, 62, 54, JW_FLOOR + 26 - 62, TCH_KEY, (uint32_t)tch_zone_key(k) | TCHK_ONLY);
        for (i = 0; i < 3; i++) grect(x + 8 + i * 5, 52, 3, 6, i < v ? c : th->mute);
        if (jw.has[k]) top = JW_FLOOR - 1 - imin(JW_CAP * JW_UPX + 3, jw_total(&jw.g[k]) * JW_UPX >> 8);
        if (v) {                                 /* the stream */
            int32_t w = v + 1, y;
            for (y = 60; y < top; y += 4) grect(x - w / 2 + ((tsin(tm, 90, y * 900) > 9000) ? 1 : 0), y, w, imin(4, top - y), c);
            galpha(150); gdisc(x, top, 3 + v + (int32_t)((tm / 60u) & 1u), c); galpha(256);
        }
        if (jw.puddle[k] > 0) { galpha(200); gellf(x, JW_FLOOR, 4 + jw.puddle[k] / 22, 2, c, 1); galpha(256); }
        if (jw.has[k]) {
            jw_glass_draw(x, JW_FLOOR, 13, &jw.g[k], th->text);
            if (jw.g[k].n && top < JW_FLOOR - 3 && slosh > 60) {   /* the kick (or a shake): the juice slops to one side, the other each beat */
                i = (int32_t)((tr_now_q8() / (TICKS_BEAT << 8) + (uint32_t)k) & 1u);
                grect(x - 12 + i * 13, top - 1 - slosh / 128, 12, 1 + slosh / 128, JW_COL[jw.g[k].c[jw.g[k].n - 1]]);
                grect(x + 1 - i * 13, top, 12, 1 + slosh / 128, th->bg);
            }
        } else { galpha(70); gbox(x - 13, JW_FLOOR - 4, 27, 4, th->mute); galpha(256); }   /* where a glass goes */
        if (jw.splash[k] > 0)
            for (i = 0; i < 7; i++) {
                int32_t a = 34000 + i * 4700, r = (500 - jw.splash[k]) * 30 / 500 + 4;
                galpha(jw.splash[k] * 256 / 500); grect(x + ((r * icos(a)) >> 14), JW_FLOOR - 6 + ((r * isin(a)) >> 14), 3, 3, c);
            }
        galpha(256);
        grect(x - 24, JW_FLOOR + 10, 49, 3, jw.has[k] ? c : th->mute);             /* the keys under this tap */
        for (i = 0; i < 7; i++) grect(x - 24 + i * 7, JW_FLOOR + 15, 6, 9, (in.keys && jw_zone(in.hikey < 0 ? 0 : in.hikey) == k) ? c : th->panel);
        for (i = 0; i < 7; i++) gbox(x - 24 + i * 7, JW_FLOOR + 15, 6, 9, jw.has[k] ? c : th->mute);
    }
    ghl(0, 240, JW_FLOOR + 1, th->rim); ghl(0, 240, JW_FLOOR + 4, th->mute);
    SIDE_RECT(JW_FLOOR + 1, 1, th->rim); SIDE_RECT(JW_FLOOR + 4, 1, th->mute);   /* (the floor on to the edges) */
    for (i = 0; i < JW_NTK; i++)                 /* the tickets: the drink as it should stand in the glass */
        if (jw.tk[i].on) {
            int32_t x = 60 + i * 60, left = jw.tk[i].t * 256 / jw.tk[i].life, sway = tsin(tm, 14, i * 20000) >> 13;
            int32_t f = iclamp((jw.tk[i].life - jw.tk[i].t) * 256 / 700, 0, 256);
            x -= (x + 20) * (256 - f) / 256 * (256 - f) / 256;   /* (a new order comes along the pipe from the left) */
            jw_glass_t g;
            g.n = jw.tk[i].n;
            for (k = 0; k < g.n; k++) { g.c[k] = jw.tk[i].c[k]; g.v[k] = (int32_t)jw.tk[i].u[k] << 7; }
            if (left < 64 && (tm / 160u) & 1u) galpha(120);
            gline(x, 16, x + sway, 74, th->mute);   /* (the glass on it is the one under the taps: same width, same marks) */
            grect(x - 17 + sway, 74, 35, 66, th->panel); gbox(x - 17 + sway, 74, 35, 66, left < 64 ? th->caps[0] : th->text);
            grect(x - 15 + sway, 77, 31 * left / 256, 3, left < 64 ? th->caps[0] : left < 128 ? GH_ZONE[0] : JW_COL[2]);
            jw_glass_draw(x + sway, 135, 13, &g, th->text);
            if (jw.tk[i].x > 1) { char xs[3] = {'x', (char)('0' + jw.tk[i].x), 0}; gtextc(x + sway + 1, 84, xs, th->pad, 1); }   /* (wanted more than once) */
            galpha(256);
        }
    if (jw.out_t > 0) {                          /* a glass on its way out: up and off if it was right, dropped if not */
        int32_t q = 500 - jw.out_t;
        galpha(jw.out_t * 256 / 500);
        jw_glass_draw(jw.out_x, JW_FLOOR + (jw.out_ok ? -q * 40 / 500 : q * 30 / 500), 13, &jw.out, jw.out_ok ? th->pad : th->caps[0]);
        galpha(256);
    }
    if (mc.flash > 0) { galpha(mc.flash * 110 / 300); grect(0, 0, 240, 240, th->caps[0]); SIDE_RECT(0, AC_H, th->caps[0]); galpha(256); }
    if (mc.state == MS_PLAY && mc.t < 1900)      /* the start: ORDER UP!, from off the screen */
        say_box(TR(T_JW_ORDERUP), 112, imin(imin(256, mc.t * 256 / 200), (1900 - mc.t) * 256 / 300), tm);
    k = jw_hint_bay();
    if (k >= 0) {                                /* a hint: what to do, and where */
        char b[120];
        const char *src = TR(jw.hs == 0 ? T_JW_H_KEY : jw.hs == 1 ? T_JW_H_KNOB : T_JW_H_SERVE);
        int32_t n = 0, sc = ts(1, 2), h, y = 146, a = imin(256, (jw.ht - 5000) * 256 / 250), x = JW_X(k), bob = iabs(tsin(tm, 50, 0)) * 4 >> 14;
        for (; *src && n < 118; src++) b[n++] = *src == '#' ? (char)('1' + k) : *src;   /* (#: the knob's number) */
        b[n] = 0;
        while (sc > 1 && gblock_h(216, b, sc) > 2 * TLH(sc)) sc--;
        h = gblock_h(216, b, sc) + 10;
        galpha(a);
        grect(8, y, 224, h, th->panel); gbox(8, y, 224, h, th->pad);
        gblock(12, y + 5, 216, b, th->text, sc, 1);
        galpha(a * (140 + ipulse(tm, 700) * 116 / 256) / 256);
        if (jw.hs == 1) {                        /* the tap to open: a ring round it, an arrow up to it */
            gcirc(x, 40, 27, th->pad); gcirc(x, 40, 28, th->pad);
            gline2(x, y - 4 - bob, x, 74 - bob, th->pad); gline2(x, 70 - bob, x - 4, 76 - bob, th->pad); gline2(x, 70 - bob, x + 4, 76 - bob, th->pad);
        } else {                                 /* the keys under it: a box round them, an arrow down to them */
            gbox(x - 27, JW_FLOOR + 8, 55, 28, th->pad); gbox(x - 26, JW_FLOOR + 9, 53, 26, th->pad);
            gline2(x, y + h + 2 + bob, x, JW_FLOOR - 2 + bob, th->pad); gline2(x, JW_FLOOR + 2 + bob, x - 4, JW_FLOOR - 4 + bob, th->pad); gline2(x, JW_FLOOR + 2 + bob, x + 4, JW_FLOOR - 4 + bob, th->pad);
        }
        galpha(256);
    }
}

/* ---------------------------------------------------------------- NIGHT BLOOM: a loaded machine since stage M2
 * (2026-12-03), firmware/machines/bloom.c, its lesson with it. The browser's game and the tests carry it as a twin
 * (ac_slots.h MM_TWINS, mb_twin): every NIGHT BLOOM is played as a loaded machine is, through ac_mmrun.h. */

#include "ac_mmrun.h"

/* ---------------------------------------------------------------- all three, and a loaded one (mc.which == MACH_MM) */
static void mach_start(void)
{
    mc.state = MS_PLAY; mc.score = 0; mc.combo = 0; mc.t = 0; mc.msg_t = 0; mc.flash = 0; mc.ask = 0; tix.on = 0;
    if (mach_no() < MACH_MM) pf_home_read(mach_no());
    mc.hb = 0;                                   /* (played once: the HOME box is done with, its line back) */
    mc.unlocked = 0; mc.mode = (uint8_t)(mach_modes() ? imin(mc.mode, gh_open() - 1) : 0);   /* (the mode the game is played in) */
    mz_nudge_clear();
    if (mc.which == MACH_MM) mm_start();
    else if (mc.which == 1) juice_start();
#ifdef AC_TEST_CATCH                             /* (tests) lives enough to see a long way in (CRYSTAL ROAD catches every note) */
    if (mach_no() != 0) mc.lives = 99;
#endif
#ifdef AC_TEST_SCORE                             /* (tests, TSCORE=n: a game starts with n points) */
    if (mach_no() != 0) mc.score = AC_TEST_SCORE;
#endif
    snd_chime(0);
}
static void mach_enter(int which)
{
    mc.which = (uint8_t)which; mc.state = MS_TITLE; mc.t = 0; mc.msg_t = 0; mc.flash = 0; mc.score = 0; mc.lives = 0; mc.ask = 0; tix.on = 0;
    mc.hb = (uint8_t)(mach_no() < MACH_MM && pf_home_new(mach_no())); mc.hb_t = 0; mc.hb_rest = 0; mc.hb_al = 0;
    mc.unlocked = 0; mc.mode = (uint8_t)(mach_modes() ? imin(*mach_mode_kept(), gh_open() - 1) : 0);   /* (the mode last chosen here) */
    mz_nudge_clear();
}
/* -1: REC at its start or end (or twice in a game), back to the Arcave; 1: HOME, how it is played (arcave.c opens the
 * sheet) */
static int mach_tick(int32_t dt)
{
    mc.t += dt;
    if (mc.msg_t > 0) mc.msg_t -= dt;
    if (mc.flash > 0) mc.flash -= dt;
    if (mc.which == MACH_MM && !mm_tut()) {      /* a loaded machine: HOME is its own words, over it (or its own lesson, MM_API 3: below) */
        if (BDOWN(BTN_HOME)) { mb.help ^= 1u; snd_ui(mb.help ? 74 : 67); return 0; }
        if (mb.help) {
            if (BDOWN(BTN_REC)) { mb.help = 0; return -1; }
            if (BDOWN(BTN_PLAY)) { mb.help = 0; snd_ui(67); }
            led_btn_want |= 1u << BTN_HOME; led_breathe_want |= 1u << BTN_REC;
            return 0;
        }
    } else if (BDOWN(BTN_HOME)) { if (mach_no() < MACH_MM) pf_home_read(mach_no()); mc.hb = 0; return 1; }
    if (mc.hb && !pf_home_new(mach_no())) mc.hb = 0;   /* (a round finished: not new any more) */
    if (mc.state != MS_PLAY) {
        if (mc.hb && !tix.on && mc.state == MS_TITLE) {   /* the HOME box: in after a moment; a touch sets it aside */
            int k, touched = in.kdown != 0, want;
            for (k = 0; k < 8; k++) if (in.enc[k]) touched = 1;
            if (mc.hb_t < HB_IN && mc.hb_t + dt >= HB_IN) snd_ui(79);
            mc.hb_t += dt;
            if (touched && mc.hb_t >= HB_IN) mc.hb_rest = HB_REST;
            else if (mc.hb_rest > 0) mc.hb_rest -= dt;
            want = mc.hb_t >= HB_IN && mc.hb_rest <= 0 ? 256 : 0;
            mc.hb_al = want > mc.hb_al ? imin(want, mc.hb_al + dt * 256 / 260) : imax(want, mc.hb_al - dt * 256 / 160);
            if (mc.hb_al > 0 && (mc.hb_t / 250) % 2) led_btn_want |= 1u << BTN_HOME;
        }
        if (tix.on) {                            /* the tickets coming out: the card waits under them; PLAY goes to the sum */
            tix_tick(dt); mc.t = 0;
            if (BDOWN(BTN_PLAY) || BDOWN(BTN_REC)) tix_skip();
            led_play_breathe = 1;
            return 0;
        }
        if (BDOWN(BTN_REC)) return -1;
        if (mm_own_card()) {   /* (its own cards, CRYSTAL ROAD's: PLAY when it says) */
            int ok = mm_card_tick(dt);
            if (BDOWN(BTN_PLAY)) { if (ok) mach_start(); else snd_ui(55); }
            else { led_play_breathe = (uint8_t)ok; led_breathe_want |= 1u << BTN_HOME | 1u << BTN_REC; }
            return 0;
        }
        if (mach_modes()) mach_modes_tick();     /* (KNOB 1: the difficulty, as on CRYSTAL ROAD) */
        if (mc.which == 1) juice_card(dt);       /* (each machine's own doings while its card is up) */
        if (BDOWN(BTN_PLAY)) mach_start();
        else { led_play_breathe = 1; led_breathe_want |= 1u << BTN_HOME | 1u << BTN_REC; }
        return 0;
    }
    if (mc.ask) {                                /* REC once: the box, the game held (arcave.c pauses its clock) */
        led_breathe_want |= 1u << BTN_REC; led_play_breathe = 1;
        if (BDOWN(BTN_REC)) { mc.ask = 0; snd_ui(67); return -1; }
        if (BDOWN(BTN_PLAY)) { mc.ask = 0; snd_ui(79); }
        return 0;
    }
    if (BDOWN(BTN_REC)) { mc.ask = 1; snd_ui(74); return 0; }
    if (mc.which == 1) juice_tick(dt); else mm_tick(dt);
    return 0;
}
static void mach_draw(void)
{
    AC_SIDES();                                  /* (the wide picture: every machine fills its sides, a loaded one too: ac_mmrun.h) */
    if (mm_own_card()) mm_draw();   /* (its own cards and HUD) */
    else {
        if (mc.which == 1) juice_draw(); else mm_draw();
        if (mc.state == MS_PLAY) mach_hud();
        else if (mc.which == MACH_MM) mach_card(mm_h()->name, th->caps[mm_h()->cap % 5u]);
        else mach_card(MACH_NAME[mc.which], th->caps[mc.which * 2 % 5]);
    }
    if (mc.state != MS_PLAY) { home_big_draw((uint32_t)fm1_ms); tix_draw(); }
    if (mc.state == MS_PLAY && mc.ask) rec_box_draw(1, (uint32_t)fm1_ms);
    if (mc.which == MACH_MM && mb.help) mm_help_draw();
}
