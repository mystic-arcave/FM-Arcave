/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's three machines. All three run on the jukebox's clock, so what you do in them lands in the music.
 *   CRYSTAL ROAD      (since stage M4, 2026-12-03: a loaded machine, firmware/machines/road.c, its own cards and
 *                     lesson; the frame plays it through ac_mmrun.h) a song of the jukebox (or the player's own)
 *                     comes down a road as crystals; the keys play it. Three modes, a score and crystals for every song.
 *   JUICE WORKS       (since stage M3, 2026-12-03: a loaded machine, firmware/machines/juice.c) four taps of
 *                     mushroom juice (KNOB 1-4), glasses put under them, moved and served with the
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
 * three people could work in it at once. Since stages M2-M4 every machine is a loaded one (ac_mmrun.h); what is left
 * here is the frame. */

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
#ifdef AC_TEST_NOSONG                            /* (tests, NOSONG=1: MMF_SONG not read, as FM-ARCAVE 0.31 and before; nor
                                                    MMF_CAB (ac_slots.h), and MMW_TEMPO is not known (ac_mmrun.h)) */
#define MACH_FLAGS_READ (~MMF_SONG)
#else
#define MACH_FLAGS_READ (~0u)
#endif
static int mach_claims(uint32_t f) { return mc.which == MACH_MM && mm_cur() && (mm_cur()->flags & f & MACH_FLAGS_READ) != 0u; }   /* (F1: MMF_EDIT, MMF_OCT) */
static int mach_modes(void) { return (mc.which == MACH_MM && mm_cur() && (mm_cur()->flags & MMF_MODES)); }
static uint8_t *mach_mode_kept(void) { int w = mach_no(); return w == MACH_MM ? &mo.mmode[mb.cur] : w ? &mo.mode[w - 1] : &gh_mode; }
/* a point score that pays one ticket on the machine on the screen (0: its score pays none) */
static int32_t mach_per_ticket(void) { return mc.which == MACH_MM ? mm_cur()->per_ticket : 8; }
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

/* ---------------------------------------------------------------- JUICE WORKS: a loaded machine since stage M3
 * (2026-12-03), firmware/machines/juice.c, its lesson and opening with it. The browser's game and the tests carry it as
 * a twin (ac_slots.h MM_TWINS, mb_twin): every JUICE WORKS is played as a loaded machine is, through ac_mmrun.h. */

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
    dj_played(mc.which != MACH_MM ? mc.which : mb_twin ? mb_twin->id : mb.id[mb.cur]);   /* (DOUBLE JUMP: a third different one unlocks it) */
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
    mm_tick(dt);
    return 0;
}
static void mach_draw(void)
{
    AC_SIDES();                                  /* (the wide picture: every machine fills its sides, a loaded one too: ac_mmrun.h) */
    if (mm_own_card()) mm_draw();   /* (its own cards and HUD) */
    else {
        mm_draw();
        if (mc.state == MS_PLAY) mach_hud();
        else if (mc.which == MACH_MM) mach_card(mm_h()->name, th->caps[mm_h()->cap % 5u]);
        else mach_card(MACH_NAME[mc.which], th->caps[mc.which * 2 % 5]);
    }
    if (mc.state != MS_PLAY) { home_big_draw((uint32_t)fm1_ms); tix_draw(); }
    if (mc.state == MS_PLAY && mc.ask) rec_box_draw(1, (uint32_t)fm1_ms);
    if (mc.which == MACH_MM && mb.help) mm_help_draw();
}
