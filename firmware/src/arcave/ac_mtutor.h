/* SPDX-License-Identifier: GPL-3.0-only */
/* HOME in a machine: how it is played, shown the way the course's controls are (ac_tutor.h). A loop of short steps,
 * each a little scene of the machine over a line drawing of the FM-1, the hands doing what the step says, and on the
 * FM-1's own screen the same scene, very small. The words are the machine's own help lines, one to a step, so every
 * language has them.
 *   CRYSTAL ROAD  (since stage M4, its own lesson in its slot: firmware/machines/road.c, MM_API 3)
 *   JUICE WORKS   (since stage M3, its own lesson and opening in its slot: firmware/machines/juice.c, MM_API 3)
 *   NIGHT BLOOM   (since stage M2, its own lesson in its slot: firmware/machines/bloom.c, MM_API 3)
 * The page is this file's: a loaded machine's lesson (mm.h mm_tutor_t). Each step is shown, then waits for the
 * player to do it (ac_tutor.h: WATCH, YOUR TURN, DONE), or is only shown (info).
 * HOME again returns; REC goes back to the Arcave. */

static const uint8_t TU_KN[8][2] = {{12, 13}, {27, 13}, {12, 29}, {27, 29}, {85, 14}, {102, 14}, {120, 14}, {137, 14}};
enum { MK_MASTER, MK_SELECT, MK_PRESETS, MK_ALGO, MK_K1, MK_K2, MK_K3, MK_K4 };   /* the knobs as drawn */
static int mt_lv;                                /* the scene being drawn is the player's turn (the scenes read tp.v) */
static uint32_t mt_hl;                           /* at your turn: the knobs to use glow, a bit each (MK_...) */
static int32_t mt_in(int32_t u) { return u < 300 ? TU_SLIDE * (300 - u) / 300 * (300 - u) / 300 : 0; }   /* a hand coming in */
static int32_t mt_out(int32_t u, int32_t ms) { return u > ms - 300 ? TU_SLIDE * (u - ms + 300) / 300 * (u - ms + 300) / 300 : 0; }
static int32_t mt_ramp(int32_t u, int32_t a, int32_t b) { return ease8(iclamp((u - a) * 256 / imax(1, b - a), 0, 256)); }
/* a key's chromatic number (as the game counts them) from the row and its place in it */
static int mt_chrom(int top, int idx)
{
    int k, n = 0;
    for (k = 0; k < AC_NKEY; k++) if (KEY_IS_SHARP[k] == top) { if (n == idx) return k; n++; }
    return 0;
}

/* ---------------------------------------------------------------- the FM-1 and the hands */
enum { MTA_PINCH, MTA_THUMB, MTA_FINGER };
/* a hand: a pinch on knob a (f: turning), a thumb on key a (0..15 the bottom row, 16.. the top row's sharps; f: how far
 * down, 0..256), a finger on button a (the grid's 0..11; f as the thumb's). side: 1 the hand comes from the right, -1
 * the left (a pinch's side follows its knob). sl: how far out to the side it still is */
typedef mm_hand_t mt_act_t;                      /* (mm.h's: a loaded machine's lesson names its hands so) */
_Static_assert(MTA_FINGER == MMH_FINGER && MK_K4 == MMK_K4, "mm.h: the hands, the knobs");
static void mt_keyxy(int a, int32_t *x, int32_t *y)
{
    if (a < 16) { *x = TU_DX + 14 + a * 8; *y = TU_DY + 75; }
    else { *x = TU_DX + 18 + TU_SHARP_AFTER[a - 16] * 8; *y = TU_DY + 60; }
}
static void mt_btnxy(int a, int32_t *x, int32_t *y) { *x = TU_DX + 85 + (a % 6) * 10; *y = TU_DY + 32 + (a / 6) * 10; }
/* lit: keys lit (bit a as in mt_act_t); age[a]-style: down keys (ms since they went down, -1 none) are asked of keyage();
 * blit, bdown: a button lit, a button down (-1 none) */
static void mt_device(uint32_t lit, int32_t (*keyage)(int), int blit, int bdown, const mt_act_t *act, int n, col_t c, uint32_t tm)
{
    int32_t x0 = TU_DX, y0 = TU_DY, k, kturn = -1;
    for (k = 0; k < n; k++) if (act[k].kind == MTA_PINCH) kturn = act[k].a;
    tu_rbox(x0, y0, 150, 90, 4, th->rim);
    tu_rbox(x0 + 39, y0 + 7, 35, 35, 2, th->rim);
    galpha(120);
    gbox(x0 + 12, y0 + 41, 9, 5, th->rim); gbox(x0 + 22, y0 + 41, 9, 5, th->rim);
    tu_rbox(x0 + 6, y0 + 51, 138, 35, 3, th->rim);
    galpha(256);
    for (k = 0; k < 12; k++) {                   /* the buttons: one lit, one going down */
        int32_t bx = x0 + 81 + (k % 6) * 10, by = y0 + 28 + (k / 6) * 10;
        galpha(k == blit || k == bdown ? 256 : 120);
        gbox(bx, by, 8, 8, k == blit ? c : th->rim);
        if (k == bdown) grect(bx + 1, by + 1, 6, 6, th->pad);
        else if (k == blit && ipulse(tm, 600) > 128) grect(bx + 2, by + 2, 4, 4, c);
        TCH_AT(bx - 1, by - 1, 10, 10, TCH_BTN, k + BTN_FX);   /* (touch: a drawn button is that button: FX .. GLO, HOME .. REC) */
    }
    /* (touch: the drawn knobs, all but MASTER, each a ring dragged round as its knob) */
    TCH_AT(x0 + TU_KN[1][0] - 12, y0 + TU_KN[1][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[1][0], y0 + TU_KN[1][1], 4, ENC_SELECT, 24));
    TCH_AT(x0 + TU_KN[2][0] - 12, y0 + TU_KN[2][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[2][0], y0 + TU_KN[2][1], 4, ENC_PRESETS, 24));
    TCH_AT(x0 + TU_KN[3][0] - 12, y0 + TU_KN[3][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[3][0], y0 + TU_KN[3][1], 4, ENC_ALGORITHM, 24));
    TCH_AT(x0 + TU_KN[4][0] - 12, y0 + TU_KN[4][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[4][0], y0 + TU_KN[4][1], 4, ENC_KNOB1, 24));
    TCH_AT(x0 + TU_KN[5][0] - 12, y0 + TU_KN[5][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[5][0], y0 + TU_KN[5][1], 4, ENC_KNOB2, 24));
    TCH_AT(x0 + TU_KN[6][0] - 12, y0 + TU_KN[6][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[6][0], y0 + TU_KN[6][1], 4, ENC_KNOB3, 24));
    TCH_AT(x0 + TU_KN[7][0] - 12, y0 + TU_KN[7][1] - 12, 24, 24, TCH_RING, TCHR(x0 + TU_KN[7][0], y0 + TU_KN[7][1], 4, ENC_KNOB4, 24));
    for (k = 0; k < 8; k++) {                    /* the knobs: the one in the fingers is drawn after the hand */
        int32_t a = -9000 + k * 5000;
        if (k == kturn) continue;
        galpha(120);
        gcirc(x0 + TU_KN[k][0], y0 + TU_KN[k][1], 4, th->rim);
        gline(x0 + TU_KN[k][0], y0 + TU_KN[k][1], x0 + TU_KN[k][0] + ((3 * icos(a)) >> 14), y0 + TU_KN[k][1] + ((3 * isin(a)) >> 14), th->rim);
        if (mt_hl >> k & 1u) {                   /* your turn: a knob to use, glowing */
            galpha(110 + ipulse(tm, 900) * 146 / 256); gcirc(x0 + TU_KN[k][0], y0 + TU_KN[k][1], 7, c); gcirc(x0 + TU_KN[k][0], y0 + TU_KN[k][1], 8, c);
        }
    }
    galpha(256);
    for (k = 0; k < 16; k++) { tu_key(x0 + 11 + k * 8, y0 + 69, (int)(lit >> k & 1u), keyage(k), c); TCH_AT(x0 + 10 + k * 8, y0 + 68, 8, 15, TCH_KEY, mt_chrom(0, k)); }
    for (k = 0; k < 11; k++) { tu_key(x0 + 15 + TU_SHARP_AFTER[k] * 8, y0 + 54, (int)(lit >> (16 + k) & 1u), keyage(16 + k), c); TCH_AT(x0 + 14 + TU_SHARP_AFTER[k] * 8, y0 + 53, 8, 15, TCH_KEY, mt_chrom(1, k)); }
    for (k = 0; k < n; k++) {
        const mt_act_t *h = &act[k];
        if (h->kind == MTA_PINCH) {              /* the OK-sign pinch, twisting while it turns, its knob in its fingers */
            int32_t kx = x0 + TU_KN[h->a][0], ky = y0 + TU_KN[h->a][1], s = h->a >= MK_K1 ? -1 : 1, da = 0, ka = -9000, j;
            if (h->f) {
                int32_t ph = (int32_t)(tm % 700u), nn = (int32_t)(tm / 700u), e;
                if (ph < 480) { e = ph * 256 / 480; e = e * (512 - e) / 256; da = 5000 * e / 256; ka += nn * 5000 + da; }
                else { da = 5000 * (700 - ph) / 220; ka += nn * 5000 + 5000; }
            }
            for (j = 0; j < 3; j++) tu_icon(&TU_PINCH_B[j], 1, 0, 0, kx - s * h->sl, ky, s, da - s * TU_TILT, 130);
            tu_icon(&TU_PINCH[0], 1, 0, 0, kx - s * h->sl, ky, s, da - s * TU_TILT, 256);
            tu_icon(&TU_PINCH[3], 2, 0, 0, kx - s * h->sl, ky, s, da - s * TU_TILT, 256);
            tu_icon(&TU_PINCH[1], 2, 0, 0, kx - s * h->sl, ky, s, da - s * TU_TILT, 256);
            gdisc(kx, ky, 4, th->bg); gcirc(kx, ky, 4, h->f ? c : th->rim);
            gline(kx, ky, kx + ((3 * icos(ka)) >> 14), ky + ((3 * isin(ka)) >> 14), h->f ? c : th->rim);
        } else if (h->kind == MTA_THUMB) {       /* the thumbs-up hand, its thumb coming down on a key */
            int32_t px, py, s = h->side;
            mt_keyxy(h->a, &px, &py);
            tu_icon(TU_TAP, 2, TU_TAP_L, 3, px + s * (1 + 7 * (256 - h->f) / 256) + s * h->sl, py + 4 * (256 - h->f) / 256, s, 0, 256);
            if (h->f > 200) { galpha((h->f - 200) * 4); gcirc(px, py, 10, c); galpha(256); }
        } else {                                 /* the same hand on a button: the thumb comes in along the row and down on it */
            int32_t px, py, s = h->side;
            mt_btnxy(h->a, &px, &py);
            tu_icon(TU_TAP, 2, TU_TAP_L, 3, px + s * (1 + 7 * (256 - h->f) / 256) + s * h->sl, py + 3 * (256 - h->f) / 256, s, 0, 256);
            if (h->f > 200) { galpha((h->f - 200) * 4); gcirc(px, py, 9, c); galpha(256); }
        }
    }
}
/* the FM-1's own screen: the scene above, a third of its size (the brightest of each three by three, so thin lines
 * stay), the middle 99 columns of it from cx */
static void mt_mini(int32_t cx)
{
    int32_t x, y, i, j, sx0 = cx - 49, dx = TU_DX + 40, dy = TU_DY + 11;
    for (y = 0; y < TU_SCENE_H / 3; y++)
        for (x = 0; x < 33; x++) {
            col_t best = 0; int32_t bl = -1;
            for (j = 0; j < 3; j++)
                for (i = 0; i < 3; i++) {
                    int32_t sx = sx0 + x * 3 + i, sy = y * 3 + j, l;
                    col_t v;
                    if (sx < 0 || sx >= AC_W) continue;
                    v = *FBP(sx, sy);
                    l = ((v >> 11) & 31) * 2 + ((v >> 5) & 63) + (v & 31) * 2;
                    if (l > bl) { bl = l; best = v; }
                }
            *FBP(dx + x, dy + y) = best;
        }
}

/* ---------------------------------------------------------------- the three scenes. Each draws its step at u and says
 * which hands are where (act, returns how many), which keys are lit, which button */
static int32_t mt_age[27];                       /* how long ago each key went down in this frame's step (-1: not) */
static int32_t mt_keyage(int a) { return mt_age[a]; }
static void mt_press(int a, int32_t u, int32_t at) { if (u >= at && u - at < 420) mt_age[a] = u - at; }

static int mt_bit(int k)                         /* a key of the 27 -> its bit as mt_device draws it */
{
    int i, n = 0;
    for (i = 0; i < k; i++) if (KEY_IS_SHARP[i] == KEY_IS_SHARP[k]) n++;
    return KEY_IS_SHARP[k] ? 16 + n : n;
}
static int32_t mt_step_ms;                       /* how long the step being drawn lasts */

/* (JUICE WORKS' and NIGHT BLOOM's scenes are their own since stages M3 and M2: firmware/machines/juice.c, bloom.c) */

/* ---------------------------------------------------------------- the lesson: sounds, lights, the page */
/* (MM_API 3) a loaded machine's own lesson, when HOME is it: the same page, its scene, words and doings its own */
static const mm_tutor_t *mt_lt(void) { return mc.which == MACH_MM ? mm_tut() : 0; }
static uint32_t mt_page_ms(void) { return (uint32_t)sh.t; }
static void mtl_start(void) { const mm_tutor_t *T = mt_lt(); if (T->start) T->start(mm_ls(), &mb.c, &MM_HOST); }
static void mtl_live(int32_t dt) { const mm_tutor_t *T = mt_lt(); if (T->live) T->live(mm_ls(), &mb.c, &MM_HOST, dt); }
static const char *mt_word(const char *const *w)   /* a step's words in the player's language (none: the English, or the pack's) */
{
    const char *s;
    if (!w) return 0;
    s = lang < LG_KNOWN ? w[lang] : 0;
    return s ? s : TRE(w[0]);
}
/* how long a step's demo lasts (a loaded machine's may ask its own watch) */
static int32_t mt_watch_ms(void)
{
    const mm_tutor_t *T = mt_lt();
    if (!T) return 0;
    return T->ms[tp.step] ? T->ms[tp.step] : T->watch ? T->watch(mm_ls(), &mb.c, &MM_HOST) : 0;
}
static void mtutor_open(void)
{
    const mm_tutor_t *T = mt_lt();
    if (!T) return;
    { uint8_t *p = mm_ls(); uint32_t k; for (k = 0; k < T->state; k++) p[k] = 0; }   /* (a loaded machine's: its RAM zero, then its open) */
    mm_fill(0);
    if (T->open) T->open(mm_ls(), &mb.c, &MM_HOST);
}
static void mtutor_close(void) { les_song_off(); }   /* (CRYSTAL ROAD's lesson song, if it was on: the tune back) */
static void mtutor_tick(int32_t dt)              /* (a loaded machine's own, MM_API 3: its opening, the steps, its sounds) */
{
    const mm_tutor_t *T = mt_lt();
    if (!T) return;
    mm_fill(dt);
    led_breathe_want |= 1u << BTN_REC;
    if (T->opening && T->opening(mm_ls(), &mb.c, &MM_HOST, dt)) return;
    tp_run(dt, T->n, mt_watch_ms(), (int)(T->info >> tp.step & 1u), mtl_start, mtl_live);
    if (T->tick) T->tick(mm_ls(), &mb.c, &MM_HOST, dt);
#ifdef DINGHY_HOST
    { static int16_t was = -1; int16_t now = (int16_t)(tp.step << 4 | tp.phase);
      if (now != was) { static const char *const PH[4] = {"WATCH", "YOUR TURN", "DONE", "END"};
          printf("%6u ms  machine lesson: step %d %s, %d of %d, done %x\n", fm1_ms, tp.step + 1, PH[tp.phase & 3], (int)tp.prog, (int)tp.goal, (unsigned)tp.done); was = now; } }
#endif
}
static void mtutor_draw(void)
{
    int live = tp_live();
    int32_t step = tp.step, u, k, n = 0, a;
    uint32_t tm = (uint32_t)sh.t, lit = 0, rowmask = 0;
    int blit = -1, bdown = -1, nst;
    mt_act_t *act;
    mm_scene_t sc;
    const mm_tutor_t *T = mt_lt();
    col_t c;
    const char *t1, *t2;
    if (!T) return;
    c = th->caps[mm_h()->cap % 5u];
    act = sc.hand; nst = T->n;
    AC_SIDES(); SIDE_RECT(0, AC_H, th->bg);      /* (the wide picture: a page, plain to the edges; what the scene draws past
                                                    its edges shows there, as the road's mushrooms; the device stays in the middle) */
    if (tp.phase == TP_END) { tp_end_card(nst, c, tm); tp_foot(3, tm); return; }
    TCH_AT(0, 0, AC_W, AC_H, TCH_IF(!live, TCH_SWIPE), TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), 0));   /* (touch: while it is shown, a tap skips it, as PLAY) */
    mt_step_ms = T->ms[step];
    u = mt_step_ms ? tp.pt % mt_step_ms : tp.pt;
    for (k = 0; k < 27; k++) mt_age[k] = -1;
    mt_lv = live; mt_hl = 0;
    grect(0, 0, AC_W, AC_H, th->bg);
    gclip_y1 = TU_SCENE_H;
    {                                            /* the machine's scene (MM_API 3): what it says, besides its picture */
        mm_fill(0);
        sc.u = u; sc.alt = (tp.pt / 3500) & 1; sc.lit = 0; sc.blit = sc.bdown = -1; sc.glow = 0; sc.n = 0;
        if (T->scene(mm_ls(), &mb.c, &MM_HOST, &sc)) { gclip_xall(); gclip_y0 = 0; gclip_y1 = AC_H; tp_foot(3, tm); return; }   /* (an opening, the whole page) */
        u = sc.u; lit = sc.lit; blit = sc.blit; bdown = sc.bdown; mt_hl = sc.glow; n = iclamp(sc.n, 0, 4);
        gclip_xall(); gclip_y0 = 0;
    }
    if (live) {                                  /* your turn: no hands; the key the player pressed goes down */
        n = 0;
        if (tp.evk >= 0 && tp.ev < 420) mt_age[mt_bit((int)tp.evk)] = tp.ev;
    }
    gclip_y1 = AC_H;
    mt_mini(120);                                /* (before the overlay: the FM-1's own screen shows the game alone) */
    gclip_y1 = TU_SCENE_H; tp_overlay(40, c); gclip_y1 = AC_H;
    if (!live && u < 250) { galpha(256 - u * 256 / 250); grect(0, 0, AC_W, TU_SCENE_H, th->bg); SIDE_RECT(0, TU_SCENE_H, th->bg); galpha(256); }   /* each demo fades in */
    /* under the scene, a mark for each step (the machine is the one just left: the scene is all its own) */
    tp_pips(nst, TU_SCENE_H + 1, mt_watch_ms(), c, tm);
    {   /* the step's line, under the scene, over the device; a second taking turns with it (a loaded machine says when: sc.alt) */
        char buf[120];
        int alt;
        const char *s;
        int32_t m = 0, ln, h;
        t1 = mt_word(T->words[2 * step]); t2 = mt_word(T->words[2 * step + 1]); alt = t2 && sc.alt;   /* (its own words) */
        s = alt ? t2 : t1; ln = 9;
        if (!s) s = "";
        while (ln > 0 && ln != 9 && *s) { if (*s == '\n') ln--; s++; }
        while (*s && (*s != '\n' || ln == 9) && m < 118) buf[m++] = *s++;
        buf[m] = 0;
        a = ts(1, 2);
        if (gblock_h(232, buf, a) > 3 * TLH(a)) {   /* too long for three lines: its two sentences, one after the other */
            int32_t j;
            for (j = 0; buf[j] && !(buf[j] == '.' && buf[j + 1] == ' '); j++) ;
            if (buf[j]) {
                if (live ? !((tp.pt / 3500) & 1) : u < mt_step_ms / 2) buf[j + 1] = 0;   /* (mt_step_ms: a loaded machine's too) */
                else { int32_t q = 0; j += 2; while (buf[j]) buf[q++] = buf[j++]; buf[q] = 0; }
            }
        }
        while (a > 1 && gblock_h(232, buf, a) > 3 * TLH(a)) a--;
        h = gblock_h(232, buf, a);
        galpha(live || t2 ? 256 : imin(256, u * 256 / 250));
        gblock(4, TU_SCENE_H + 5 + imax(0, (3 * TLH(ts(1, 2)) - h) / 2), 232, buf, th->text, a, 1);
        galpha(256);
    }
    mt_device(lit, mt_keyage, blit, bdown, act, (int)n, c, tm);
    if (T->over) T->over(mm_ls(), &mb.c, &MM_HOST);
    /* the lights on the FM-1 itself: the keys the step is about, and any going down */
    for (k = 0; k < 27; k++) {
        int top = k >= 16, idx = top ? k - 16 : k;
        if (top && idx > 10) continue;
        if (lit >> k & 1u) rowmask |= 1u << mt_chrom(top, idx);
        if (!live && mt_age[k] >= 0 && mt_age[k] < 220) led_key_want |= 1u << mt_chrom(top, idx);
    }
    led_key_dim_want |= rowmask;
    if (live) led_key_want |= in.keys;
    if (bdown >= 0) led_btn_want |= 1u << (bdown + 2); else if (blit >= 0) led_btn_want |= 1u << (blit + 2);
    tp_foot(3, tm);
    mt_lv = 0; mt_hl = 0;
}
