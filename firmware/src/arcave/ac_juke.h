/* SPDX-License-Identifier: GPL-3.0-only */
/* Mending the jukebox, in two parts, both after UMBRA OBSCURA:
 *   the lamp   four rings of glass, each with a crack. KNOB 1, 2, 3 and 4 turn a ring each, a notch a click, and each
 *              outer ring drags the one inside it the other way. Light gets out only where the cracks line up. Two
 *              neighbours in line straight up, down, left or right lock together, and so does each ring that joins
 *              them: a locked ring no longer turns, nor is it dragged (the numbers at the foot show which are locked).
 *   the dish   a flywheel. Slide a hand a long way along the keys (or turn a knob) to spin it: how fast the hand went
 *              is how fast it turns, and its speed is the tempo, four beats to the turn. Hold a speed for eight beats
 *              and it is yours. Then KNOB 1-4 are the song's effects (HOME tells what each does), OCT- OCT+ the keys'
 *              octave, and REC, and two bars of keys are your song (a strip at the foot shows the two bars filling).
 *              EDIT then plays the song round once more while you add a part over it. Once the power is back, PLAY at
 *              the jukebox does the dish again: a new song, or EDIT to add to the one there is.
 * Between them, the first time: the lamp's light swells until it fills the screen, and the dish comes out of it under
 * two large cards (the jukebox is mended; make a song to celebrate). While the dish stands still a hand on a drawing of
 * the keys brushes along them, back and forth, and the FM-1's own keys light under it. */

static const uint8_t TU_SHARP_AFTER_J[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};   /* (the white key each top key follows) */
/* ---------------------------------------------------------------- the lamp */
#define LP_RINGS 4                               /* one to a numbered knob */
static const uint8_t LP_N[LP_RINGS] = {8, 12, 16, 24}, LP_R[LP_RINGS] = {28, 46, 64, 82}, LP_MUL[LP_RINGS] = {6, 4, 3, 2};
static const int16_t LP_GW[LP_RINGS] = {3400, 2700, 2100, 1700};   /* a crack's half width, angle units */
/* help, for whoever is stuck: after a minute without the light (all visits counted), HOME breathes and a note says it
 * gives a hint (a page: how the rings drag each other, and the way through); after two, holding HOME three seconds
 * skips the rings: they turn into line by themselves, outside first */
#define LP_HINT_MS 60000
#define LP_SKIP_MS 120000
#define LP_SKIP_HOLD 3000
#define LP_GLIDE 900                             /* how long a ring takes to glide into line; the next starts after LP_STAGGER */
#define LP_STAGGER 260
#define LP_DONE_MS 3200                          /* the light back: this long, then the dish */
#define LP_KNOBS_MS 5000                         /* at the rings this long with no knob 1-4 turned: the little FM-1 shows them */
#define LP_ARROW_MS 6000                         /* the little FM-1 up this long, still none turned: an arrow to the right instead */
#define JK_BLOOM_IN 800                          /* its last moments: the light swells to fill the screen */
static struct {
    int32_t pos[LP_RINGS], hold, spin, flash[LP_RINGS], t, done_t, idle, home_t, skip_t, off[LP_RINGS];
    uint8_t done, hint, home_on, skip, lock;     /* lock: the rings locked in line (bit = ring), one run of neighbours */
    int32_t lock_t[LP_RINGS], nope[LP_RINGS];    /* since each locked (ms, for its flash); a locked knob turned (ms left) */
    int32_t kidle, kp_t;                         /* the little FM-1 with KNOB 1-4: ms at the rings with none of them turned; ms
                                                    since it came (kup 1) or began to go (kup 2) */
    uint8_t kup;                                 /* 0 not yet, 1 up, 2 going, 3 gone for this visit (a knob 1-4 has turned) */
    uint8_t karrow;                              /* the little FM-1 has made way for the arrow and TURN 4 KNOBS ON RIGHT */
} lp;
static int32_t lp_stuck;                         /* time spent at the rings without the light, every visit (not saved) */
static uint8_t lp_read;                          /* the hint page has been read: 1 before the skip was offered, 2 after (the
                                                    note over the rings then goes away: it has said what it had to) */

static void lamp_reset(void)
{
    uint32_t i;
    for (i = 0; i < sizeof lp; i++) ((uint8_t *)&lp)[i] = 0;
    lp.pos[0] = 3; lp.pos[1] = 7; lp.pos[2] = 5; lp.pos[3] = 9;
    sy_drone_want = 110;
}
/* how far ring i still has to glide while the rings are being skipped (angle units, 0 once there) */
static int32_t lamp_glide(int i)
{
    int32_t u;
    if (!lp.skip) return 0;
    u = iclamp((lp.skip_t - (LP_RINGS - 1 - i) * LP_STAGGER) * 256 / LP_GLIDE, 0, 256);
    return lp.off[i] * (256 - ease8(u)) / 256;
}
static int32_t lamp_ang(int i) { return lp.pos[i] * 65536 / LP_N[i] - 16384 + lp.spin + lamp_glide(i); }
static int lamp_eq(int i, int j) { return lp.pos[i] * LP_MUL[i] == lp.pos[j] * LP_MUL[j]; }
static void lamp_turn(int n, int32_t d)
{
    static const uint8_t DEG[LP_RINGS] = {0, 2, 4, 6};
    if (lp.done || lp.skip || lp.hint || !d) return;
    if (lp.lock >> n & 1u) {                     /* locked: it stays, and says so */
        if (lp.nope[n] < 200) sfx(43, 0, 120, W_SQUARE, 900, 1, 90);
        lp.nope[n] = 450; lp.idle = 0;
        return;
    }
    if (d > 1) { lamp_turn(n, d - 1); d = 1; }   /* a quick turn: every notch counts */
    if (d < -1) { lamp_turn(n, d + 1); d = -1; }
    lp.pos[n] = ((lp.pos[n] + d) % LP_N[n] + LP_N[n]) % LP_N[n];
    lp.flash[n] = 200;
    if (n > 0 && !(lp.lock >> (n - 1) & 1u)) { lp.pos[n - 1] = ((lp.pos[n - 1] - d) % LP_N[n - 1] + LP_N[n - 1]) % LP_N[n - 1]; lp.flash[n - 1] = 120; }
    sfx_ex(60 + SC_PEN[(DEG[n] + lp.pos[n] % 3) % 5] + 12 * ((DEG[n] + lp.pos[n] % 3) / 5), 0, 320, W_TRI, 3200, 3, 150, 0, (2 * n - 3) * 25, 0);
    lp.idle = 0;
}
/* rings in line lock: two neighbours whose cracks agree straight up, down, left or right (a quarter: every ring has a
 * notch there, so the rest can always follow), then each neighbour of the locked run that comes into line with it */
static void lamp_lock(void)
{
    int i, j;
    for (i = 0; i < LP_RINGS - 1; i++) {
        int in_ = lp.lock >> i & 1u, out = lp.lock >> (i + 1) & 1u;
        if ((in_ && out) || !lamp_eq(i, i + 1) || (lp.pos[i] * LP_MUL[i]) % 12) continue;
        if (!lp.lock || in_ || out) {
            uint8_t was = lp.lock;
            lp.lock |= (uint8_t)(3u << i);
            for (j = 0; j < LP_RINGS; j++)
                if ((lp.lock & ~was) >> j & 1u) { lp.lock_t[j] = 0; sfx(67 + SC_PEN[j % 5], (uint32_t)j * 40u, 600, W_TRI, 3000, 3, 170); }
            sfx(96, 0, 80, W_NOISE, 900, 1, 90);
        }
    }
}
static void lamp_skip(void)                      /* every crack to the top, from wherever it is: the shorter way round */
{
    int i;
    for (i = 0; i < LP_RINGS; i++) { lp.off[i] = (int32_t)(int16_t)(uint16_t)(lp.pos[i] * 65536 / LP_N[i]); lp.pos[i] = 0; }
    lp.skip = 1; lp.skip_t = 0; lp.hint = 0;
    sfx(55, 0, 900, W_TRI, 3000, 8, 160); sfx(62, 120, 900, W_TRI, 3000, 8, 160);
}
/* 0: still at it; 1: the light is back; -1: back to the cave (HOME before the hint is offered, REC from the hint) */
static int lamp_tick(int32_t dt)
{
    int i;
    lp.t += dt; lp.idle += dt;
    if (!lp.done) lp_stuck += dt;
    /* HOME: acted on when it is let go (a hold may be on its way to a skip) */
    if (BDOWN(BTN_HOME)) { lp.home_on = 1; lp.home_t = 0; }
    if (lp.home_on && BHELD(BTN_HOME)) {
        lp.home_t += dt;
        if (lp_stuck >= LP_SKIP_MS && lp.home_t >= LP_SKIP_HOLD && !lp.done && !lp.skip) { lp.home_on = 0; lamp_skip(); }
    } else if (lp.home_on) {
        lp.home_on = 0;
        if (lp.home_t < 700 && !lp.done && !lp.skip) {
            if (lp.hint) { lp.hint = 0; snd_ui(67); }
            else if (lp_stuck >= LP_HINT_MS) { lp.hint = 1; lp.t = 0; lp_read = (uint8_t)(lp_stuck >= LP_SKIP_MS ? 2 : imax(lp_read, 1)); snd_ui(76); }
            else return -1;
        }
    }
    if (lp.hint && BDOWN(BTN_REC)) return -1;
    /* the little FM-1 with KNOB 1-4 (Ben, 2026-11-27): only here, only when none of the four has turned for the first 5
     * seconds; it goes as soon as one turns, and does not come back this visit */
    lp.kp_t += dt;
    if (in.enc[ENC_KNOB1] || in.enc[ENC_KNOB2] || in.enc[ENC_KNOB3] || in.enc[ENC_KNOB4]) {
        if (lp.kup == 1) {
            lp.kup = 2; lp.kp_t = 0;
#ifdef DINGHY_HOST
            printf("%6u ms  rings: a knob 1-4 turned, the knobs' FM-1 goes\n", fm1_ms);
#endif
        } else if (lp.kup == 0) lp.kup = 3;
    } else if (lp.kup == 0 && !lp.hint && !lp.skip && !lp.done && (lp.kidle += dt) >= LP_KNOBS_MS) {
        lp.kup = 1; lp.kp_t = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  rings: no knob 1-4 turned, the knobs' FM-1 comes\n", fm1_ms);
#endif
    }
    /* (Ben, 2026-11-29) the little FM-1 up 6 s and still none of the four turned: it makes way for an arrow to the right
     * of the screen, where the knobs are, and TURN 4 KNOBS ON RIGHT in a box; it goes as the picture would */
    if (lp.kup == 1 && !lp.karrow && lp.kp_t >= LP_ARROW_MS) {
        lp.karrow = 1; lp.kp_t = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  rings: still no knob 1-4 turned, an arrow to the right and TURN 4 KNOBS ON RIGHT\n", fm1_ms);
#endif
    }
    if (lp.kup == 2 && lp.kp_t > 300) lp.kup = 3;
    lamp_turn(0, in.enc[ENC_KNOB1]); lamp_turn(1, in.enc[ENC_KNOB2]); lamp_turn(2, in.enc[ENC_KNOB3]); lamp_turn(3, in.enc[ENC_KNOB4]);
    if (!lp.skip && !lp.done) lamp_lock();
    for (i = 0; i < LP_RINGS; i++) { lp.flash[i] = imax(0, lp.flash[i] - dt); lp.nope[i] = imax(0, lp.nope[i] - dt); lp.lock_t[i] += dt; }
    lp.spin += (lp.done ? 9000 : 420) * dt / 1000;
    if (lp.skip && !lp.done) {
        int32_t was = lp.skip_t;
        lp.skip_t += dt;
        for (i = 0; i < LP_RINGS; i++) {         /* each ring clicks home as it arrives */
            int32_t at = (LP_RINGS - 1 - i) * LP_STAGGER + LP_GLIDE;
            if (was < at && lp.skip_t >= at) { lp.flash[i] = 200; sfx(72 + SC_PEN[(3 - i) % 5], 0, 500, W_TRI, 3000, 3, 180); }
        }
    }
    if (!lp.done) {
        int ready = !lp.skip || lp.skip_t >= (LP_RINGS - 1) * LP_STAGGER + LP_GLIDE;
        lp.hold = ready && (lamp_eq(0, 1) && lamp_eq(1, 2) && lamp_eq(2, 3)) ? lp.hold + dt : 0;
        if (lp.hold > 700) {
            static const uint8_t ARP[8] = {60, 64, 67, 72, 76, 79, 84, 88};
            lp.done = 1; lp.hint = 0;
            for (i = 0; i < 8; i++) sfx(ARP[i], (uint32_t)i * 90u, 2400, W_TRI, 3000, 5, 200);
            sfx(36, 0, 3000, W_SINE, 5000, 30, 0);
        }
        /* HOME breathes while it has something to give (the hint; on the hint page, the way back to the rings): lit
         * while it is held toward a skip */
        if (lp_stuck >= LP_HINT_MS && !lp.skip) {
            if (lp.home_on && lp_stuck >= LP_SKIP_MS) led_btn_want |= 1u << BTN_HOME;
            else led_breathe_want |= 1u << BTN_HOME;
        }
    } else {
        if (lp.done_t < LP_DONE_MS - JK_BLOOM_IN && lp.done_t + dt >= LP_DONE_MS - JK_BLOOM_IN) {   /* the swell */
            sfx(48, 0, 1400, W_SINE, 3600, 600, 120); sfx(55, 0, 1400, W_TRI, 2400, 600, 160);
        }
        lp.done_t += dt;
        led_key_want = ((1u << AC_NKEY) - 1u) & (0x1111111u << ((lp.done_t / 90) & 3));
        if (lp.done_t > LP_DONE_MS) return 1;
    }
    return 0;
}

/* the hint's picture: four small rings, put into line one at a time from the outside in (each dragging the one inside
 * it the other way), then the light out through them; again and again. Returns which line goes with it: 0 while the
 * outer ring is put straight, 1 after */
#define LP_HINT_LOOP 11000
static int lamp_hint_rings(int32_t cx, int32_t cy, uint32_t tm)
{
    static const int8_t P0[LP_RINGS] = {3, 7, 5, 9}, MOVE[LP_RINGS] = {-3, -4, 4, 3};   /* MOVE[s]: ring 3 - s, notches */
    static const uint8_t R[LP_RINGS] = {9, 15, 21, 27};
    static const int16_t AT[LP_RINGS + 1] = {1800, 4400, 6000, 7600, 9200};  /* when each step turns (900 ms), the light */
    int32_t ph = (int32_t)(tm % LP_HINT_LOOP), posq[LP_RINGS], s, i, k, cur = -1;
    for (i = 0; i < LP_RINGS; i++) posq[i] = P0[i] * 256;
    for (s = 0; s < LP_RINGS; s++) {
        int32_t r = LP_RINGS - 1 - s, f = ease8(iclamp((ph - AT[s]) * 256 / 900, 0, 256));
        posq[r] += MOVE[s] * f;
        if (r > 0) posq[r - 1] -= MOVE[s] * f;
        if (ph >= (s ? AT[s] - 500 : 0) && ph < AT[s + 1] - 500) cur = r;
    }
    if (ph >= AT[LP_RINGS]) {                    /* lined up: the light gets out */
        int32_t a0 = posq[3] * 65536 / 256 / LP_N[3] - 16384;
        cur = -1;
        for (k = -3; k <= 3; k++) {
            int32_t a = a0 + k * 500;
            galpha(150 + (tsin(tm, 30, k * 9000) >> 8));
            gline(cx + ((4 * icos(a)) >> 14), cy + ((4 * isin(a)) >> 14), cx + ((44 * icos(a)) >> 14), cy + ((44 * isin(a)) >> 14), th->caps[(k + 3 + (int32_t)(tm / 150u)) % 5]);
        }
        galpha(256);
    }
    for (i = 0; i < LP_RINGS; i++) {
        int32_t a = posq[i] * 65536 / 256 / LP_N[i] - 16384, gw = LP_GW[i] * 3 / 2;
        garc(cx, cy, R[i], R[i], a + gw, a + 65536 - gw, i == cur ? th->pad : th->caps[i + 1], i == cur);
    }
    galpha(90 + (tsin(tm, 30, 0) >> 9)); gdisc(cx, cy, 4, th->pad); galpha(256); gdisc(cx, cy, 2, th->pad);
    if (cur >= 0) {                              /* which knob is turning */
        char b[10] = "KNOB 0";
        b[5] = (char)('1' + cur);
        gtext(cx + 39, cy + 2, b, th->caps[cur + 1], ts(1, 2));
    }
    return ph >= AT[1] - 500;
}
static void lamp_hint_draw(void)
{
    int32_t sh = ts(2, 4), sf = ts(1, 2), a = ts(1, 2), y, top, room, h1, h2, foot, line;
    uint32_t tm = (uint32_t)lp.t;
    gclear(th->bg);
    TCH_AT(0, 0, AC_W, AC_H, TCH_BTN, BTN_HOME); /* (touch: the page, back to the rings; its last line, REC) */
    /* the picture top left, the word and the knob turning beside it; under them how the rings drag, and the step the
     * picture is at */
    line = lamp_hint_rings(37, 37, tm);
    while (sh > 2 && gtextw(TR(T_HINT), sh) > 160) sh--;
    gtext(76, 10, TR(T_HINT), th->caps[0], sh);
    while (sf > 1 && (gtextw(TR(T_LAMP_TIP_BACK), sf) > 232 || gtextw(TR(T_REC_BACK), sf) > 232)) sf--;
    top = 72;
    foot = 238 - 2 * TLH(sf);
    room = foot - 2 - top;
    for (;;) {                                   /* the size asked for, smaller only if they would not fit */
        h1 = gblock_h(228, TR(T_LAMP_TIP1), a);
        h2 = imax(gblock_h(228, TR(T_LAMP_TIP2), a), gblock_h(228, TR(T_LAMP_TIP3), a));
        if (h1 + 6 + h2 <= room || a == 1) break;
        a--;
    }
    y = top + imax(0, (room - h1 - 6 - h2) / 2);
    y += gblock(6, y, 228, TR(T_LAMP_TIP1), th->text, a, 0) + 6;
    gblock(6, y, 228, TR(line ? T_LAMP_TIP3 : T_LAMP_TIP2), th->caps[line ? 2 : 4], a, 0);
    gfit(120, foot + 2 * sf, 232, TR(T_LAMP_TIP_BACK), th->pad, sf);
    gfit(120, foot + TLH(sf) + 2 * sf, 232, TR(T_REC_BACK), th->mute, sf);
    TCH_AT(0, foot + TLH(sf), AC_W, TLH(sf) + 2, TCH_BTN, BTN_REC);
}

/* the foot: "KNOB 1 2 3 4", each number in its ring's colour; a locked ring's number boxed, with a padlock over it.
 * y: the capitals' top (as gtext) */
static void lamp_knobs(int32_t y, int32_t a, uint32_t tm)
{
    static const char *const NUM[LP_RINGS] = {"1", "2", "3", "4"};
    int32_t gap = 9 * a, wk = gtextw("KNOB", a), wn = gtextw("4", a), w = wk + LP_RINGS * (gap + wn), x = 120 - w / 2, i;
    gtext(x, y, "KNOB", th->pad, a);
    x += wk;
    for (i = 0; i < LP_RINGS; i++) {
        int locked = lp.lock >> i & 1u;
        int32_t nx = x + gap + i * (gap + wn), bx = nx - a - 1, by = y - a - 1, bw = wn + 2 * a + 2, bh = 7 * a + 2;
        col_t c = th->caps[i + 1];
        if (locked) {
            int fl = lp.lock_t[i] < 600 && (lp.lock_t[i] / 100) & 1;
            grect(bx, by, bw, bh, fl ? th->pad : c);
            /* the padlock: a shackle over the box */
            garc(nx + wn / 2, by, 2 + a, 2 + a, 32768, 65536, fl ? th->pad : c, 1);
            gtext(nx, y, NUM[i], th->bg, a);
        } else {
            if (lp.nope[i] > 0 && (tm / 90u) & 1u) c = th->caps[0];
            gtext(nx, y, NUM[i], c, a);
        }
    }
}
/* the light filling the screen, f 0..256: rays and soft discs of it growing from (cx, cy), then everything gone to it.
 * The lamp ends in it and the dish begins in it, so the one becomes the other */
static void jk_bloom(int32_t cx, int32_t cy, int32_t f, uint32_t tm)
{
    int32_t e = ease8(f), r = 6 + 172 * e / 256, i;
    if (f <= 0) return;
    galpha(e);
    for (i = 0; i < 16; i++) {                   /* rays in the five colours, turning */
        int32_t a = i * 4096 + (int32_t)(tm * 24u), r0 = r / 3, r1 = r + 24 + (i & 1) * 18;
        gline2(cx + ((r0 * icos(a)) >> 14), cy + ((r0 * isin(a)) >> 14), cx + ((r1 * icos(a)) >> 14), cy + ((r1 * isin(a)) >> 14), th->caps[i % 5]);
    }
    galpha(e / 3); gdisc(cx, cy, r, th->text);
    galpha(e / 2); gdisc(cx, cy, r * 3 / 4, th->text);
    galpha(e); gdisc(cx, cy, r / 2, th->text);
    galpha(256);
    if (f > 150) gveil(th->text, (uint32_t)iclamp((f - 150) * 32 / 106, 0, 32));
}
/* At the four rings of glass, when none of KNOB 1-4 has turned for 5 s (Ben, 2026-11-27; at first it was the dish's):
 * a little FM-1 pops in over the rings with KNOB 1-4 lit and turning, numbered, so it is seen where they are; it shrinks
 * away as soon as one of the four turns. Drawn by the game, so it is on the FM-1's screen and in the browser alike.
 * a: how much of it there is (0..256) */
static void jk_knobs_draw(uint32_t tm, int32_t a)
{
    static const uint8_t KX[4] = {57, 68, 80, 91};   /* (KNOB 1-4 on a 106 x 64 FM-1: where they are on the real one) */
    int32_t s = 16 + 240 * ease8(a) / 256, x0, y0, w, h, k;
    if (a <= 0) return;
    w = 106 * s / 256; h = 64 * s / 256; x0 = 120 - w / 2; y0 = 104 - h / 2;
    galpha(a * 7 / 8); grect(x0 - 3, y0 - 11, w + 6, h + 24, th->bg); galpha(a);
    gbox(x0, y0, w, h, th->rim);
    if (s > 220) {
        gbox(x0 + 28, y0 + 5, 24, 24, th->rim);  /* its screen, the button rows, its keys */
        for (k = 0; k < 12; k++) gbox(x0 + 57 + (k % 6) * 7, y0 + 20 + (k / 6) * 7, 5, 5, th->mute);
        gbox(x0 + 4, y0 + 36, w - 8, 24, th->mute);
        for (k = 0; k < 16; k++) grect(x0 + 8 + k * 6, y0 + 49, 4, 9, th->rim);
        for (k = 0; k < 11; k++) grect(x0 + 11 + TU_SHARP_AFTER_J[k] * 6, y0 + 39, 4, 8, th->rim);
        for (k = 0; k < 4; k++) {                /* KNOB 1-4: lit, a ring going out, the pointer turning one way and back */
            int32_t kx = x0 + KX[k], ky = y0 + 10, r = (int32_t)((tm + (uint32_t)k * 250u) % 1000u), an = (tsin(tm, 40, k * 16000) * 12000 >> 14) - 16384;
            char num[2] = {(char)('1' + k), 0};
            col_t c = th->caps[k + 1];
            gdisc(kx, ky, 4, th->bg); gcirc(kx, ky, 4, c); gcirc(kx, ky, 3, c);
            gline(kx, ky, kx + ((4 * icos(an)) >> 14), ky + ((4 * isin(an)) >> 14), c);
            galpha(a * (256 - r * 256 / 1000) / 256); gcirc(kx, ky, 5 + r * 6 / 1000, c); galpha(a);
            gtextc(kx, y0 - 9, num, c, 1);
        }
        gtextc(120, y0 + h + 4, "KNOB 1-4", th->text, 1);
    }
    galpha(256);
}
/* in the little FM-1's place, after LP_ARROW_MS: TURN 4 KNOBS ON RIGHT in a box at the left, and a large arrow from it
 * to the screen's right edge, nudging that way. a: how much of it there is (0..256) */
static void jk_arrow_draw(uint32_t tm, int32_t a)
{
    int32_t cy = 108, bx = 8, bw = 148, sc = ts(1, 2), bh, by, x0, x1, nudge;
    col_t c = th->caps[0];
    if (a <= 0) return;
    while (sc > 1 && gblock_h(bw - 16, TR(T_LAMP_ARROW), sc) > 3 * TLH(sc)) sc--;
    bh = gblock_h(bw - 16, TR(T_LAMP_ARROW), sc) + 14;
    by = cy - bh / 2 + (256 - ease8(a)) * 16 / 256;
    galpha(a * 7 / 8); grect(bx, by, bw, bh, th->panel); galpha(a);
    gbox(bx, by, bw, bh, ipulse(tm, 1200) > 128 ? c : th->pad);
    gblock(bx + 8, by + 7, bw - 16, TR(T_LAMP_ARROW), th->text, sc, 1);
    nudge = ipulse(tm, 900) * 8 / 256;           /* the arrow: a thick shaft and a wide head, nudging to the right */
    x0 = bx + bw + 6 + nudge / 2; x1 = 214 + nudge;
    {
        int32_t pt[14] = {x0, cy - 5, x1, cy - 5, x1, cy - 16, x1 + 20, cy, x1, cy + 16, x1, cy + 5, x0, cy + 5};
        galpha(a * 3 / 4); grect(x0 - 2, cy - 18, x1 + 24 - x0, 37, th->bg); galpha(a);
        gpoly(pt, 7, c);
        gpolyline(pt, 7, 1, th->text);
    }
    galpha(256);
}
static void lamp_draw(void)
{
    int32_t cx = 120, cy = 116, i, k, agree = (lamp_eq(0, 1) ? 1 : 0) + (lamp_eq(1, 2) ? 1 : 0) + (lamp_eq(2, 3) ? 1 : 0);
    uint32_t tm = (uint32_t)lp.t;
    AC_SIDES();                                  /* (the wide picture: the lamp's room, cleared to the edges; its light and
                                                    the bloom into the dish run on into the sides) */
    if (lp.hint) { lamp_hint_draw(); return; }
    if (lp.skip && lp.skip_t < (LP_RINGS - 1) * LP_STAGGER + LP_GLIDE) agree = 0;
    gclear(th->bg);
    for (k = 0; k < 72; k++) {                   /* the light: each ray goes as far as the first glass that stops it */
        int32_t a = k * 65536 / 72, len = 120, out = 1;
        for (i = 0; i < LP_RINGS; i++) {
            int32_t d = (int32_t)(int16_t)(uint16_t)(a - lamp_ang(i));
            if (iabs(d) > LP_GW[i]) { len = LP_R[i] - 1; out = 0; break; }
        }
        galpha(out ? 230 : 46 + (i * 20));
        gline(cx + ((7 * icos(a)) >> 14), cy + ((7 * isin(a)) >> 14), cx + ((len * icos(a)) >> 14), cy + ((len * isin(a)) >> 14),
              out ? th->caps[(k + (int32_t)(tm / 120u)) % 5] : th->pad);
    }
    galpha(256);
    for (i = 0; i < LP_RINGS; i++) {
        int32_t a = lamp_ang(i);
        int locked = lp.lock >> i & 1u;
        col_t c = lp.flash[i] > 0 || (locked && lp.lock_t[i] < 600 && (lp.lock_t[i] / 100) & 1) || lp.nope[i] > 0 ? th->pad : th->caps[i + 1];
        garc(cx, cy, LP_R[i], LP_R[i], a + LP_GW[i], a + 65536 - LP_GW[i], c, lp.flash[i] > 0 || lp.done || locked);
        TCH_AT(cx - LP_R[i] - 8, cy - LP_R[i] - 8, 2 * LP_R[i] + 16, 2 * LP_R[i] + 16, TCH_RING, TCHR(cx, cy, LP_R[i], ENC_KNOB1 + i, LP_N[i]));   /* (touch: the ring dragged round, a notch a click) */
        if (locked && !lp.done) garc(cx, cy, LP_R[i] - 2, LP_R[i] - 2, a + LP_GW[i], a + 65536 - LP_GW[i], c, 0);
        for (k = 0; k < LP_N[i]; k++) {          /* the notches */
            int32_t t = lp.spin - 16384 + k * 65536 / LP_N[i];
            gline(cx + (((LP_R[i] + 2) * icos(t)) >> 14), cy + (((LP_R[i] + 2) * isin(t)) >> 14), cx + (((LP_R[i] + 5) * icos(t)) >> 14), cy + (((LP_R[i] + 5) * isin(t)) >> 14), th->mute);
        }
        for (k = -1; k <= 1; k += 2)             /* the crack's two edges */
            gdisc(cx + ((LP_R[i] * icos(a + k * LP_GW[i])) >> 14), cy + ((LP_R[i] * isin(a + k * LP_GW[i])) >> 14), 1, th->pad);
    }
    galpha(90 + (tsin(tm, 30, 0) >> 9)); gdisc(cx, cy, 10, th->pad); galpha(256); gdisc(cx, cy, 5, th->pad);
    if (lp.done) {
        grect(0, 0, 240, 8 + TLH(ts(2, 4)), th->bg);
        gfit(120, 6 + 2 * ts(2, 4), 232, TR(T_LAMP_DONE), th->text, ts(2, 4));
        jk_bloom(cx, cy, (lp.done_t - (LP_DONE_MS - JK_BLOOM_IN)) * 256 / JK_BLOOM_IN, tm);   /* and on into the dish */
        return;
    }
    {   /* the words on cleared strips, top and foot: the rings run under them */
        int32_t a = ts(1, 2), at = ts(1, 3), h = gblock_h(232, TR(T_LAMP1), at), fy;
        int skip = lp_stuck >= LP_SKIP_MS, holding = skip && lp.home_on && lp.home_t > 250;
        if (lp.t < 9000 || a == 1) { grect(0, 0, 240, h + 4, th->bg); gblock(4, 2, 232, TR(T_LAMP1), th->text, at, 1); }
        else h = 0;                              /* (larger text: it steps aside once read, the rings need the room) */
        if (agree >= 1 && agree < 3 && !lp.lock) gfit(120, h + 4 + 2 * a, 232, TR(T_LAMP_TWO), th->caps[3], a);
        fy = gfoot(238 - TLH(a), TR(lp.idle > 20000 ? T_LAMP_HINT : T_LAMP2), lp.idle > 20000 ? th->caps[0] : th->mute, th->bg, a);
        grect(0, 238 - TLH(a), 240, TLH(a) + 2, th->bg);
        lamp_knobs(238 - TLH(a) + 2 * a, a, tm);
        /* the note: a panel over the foot of the rings, popping up when it first comes; gone once the hint page has been
         * read (HOME still breathes), back only while HOME is held toward the skip, for its bar */
        if (lp_stuck >= LP_HINT_MS && !lp.skip && (lp_read < (skip ? 2 : 1) || holding)) {
            int id = skip ? T_LAMP_SKIP_POP : T_LAMP_HINT_POP;
            int32_t since = holding && lp_read >= 2 ? lp.home_t - 250 : lp_stuck - (skip ? LP_SKIP_MS : LP_HINT_MS), pop = imin(256, since * 256 / 220);
            int32_t sc = ts(1, 3), w = 216, bh, bar = holding ? 12 : 0, y;
            while (sc > 1 && gblock_h(w - 16, TR(id), sc) > 3 * TLH(sc)) sc--;
            bh = gblock_h(w - 16, TR(id), sc) + 12 + bar;
            y = fy - 6 - bh + (256 - ease8(pop)) * 20 / 256;
            galpha(pop);
            grect(120 - w / 2, y, w, bh, th->panel);
            TCH_AT(120 - w / 2, y, w, bh, TCH_BTN, BTN_HOME);   /* (touch: the note is HOME; held, the skip) */
            gbox(120 - w / 2, y, w, bh, (ipulse(tm, 1200) > 128 || bar) ? th->caps[0] : th->pad);
            gblock(120 - w / 2 + 8, y + 6, w - 16, TR(id), th->text, sc, 1);
            if (bar) {                           /* holding: a bar fills toward the skip */
                gbox(120 - w / 2 + 12, y + bh - 12, w - 24, 7, th->mute);
                grect(120 - w / 2 + 14, y + bh - 10, (w - 28) * imin(lp.home_t, LP_SKIP_HOLD) / LP_SKIP_HOLD, 3, th->caps[0]);
            }
            galpha(256);
        }
    }
    if (lp.kup == 1 || lp.kup == 2) {            /* KNOB 1-4 shown, over it all; it pops in, and shrinks away at a turn (after
                                                    6 s, the arrow and its words in its place) */
        int32_t a = lp.kup == 1 ? imin(256, lp.kp_t * 256 / 250) : imax(0, 256 - lp.kp_t * 256 / 300);
        if (lp.karrow) jk_arrow_draw(tm, a); else jk_knobs_draw(tm, a);
    }
}

/* ---------------------------------------------------------------- the dish */
enum { DS_STIR, DS_LOCKED, DS_WAIT, DS_COUNT, DS_REC, DS_REVIEW };
static struct {
    int32_t w, a, still, off, ema, bpm, t, msg_t, stage_t, flung, lastk, last16, last4, steady;
    uint32_t start_step;
    int32_t sdir, slen, sms, gap;                /* a slide along the keys: which way, how many keys, how long; since the last key */
    int32_t fx_t;                                /* an effect's knob was just turned: its name shows */
    int32_t intro_t, demo_t, stir_t;             /* the welcome's time; the brushing hand's; since the stirring began */
    int32_t tip_a;                               /* the words under the heading: how much they show (0..256) */
    int16_t kage[AC_NKEY];                       /* ms since the drawn hand last went over each key */
    uint8_t stage, msg, n, few, fx_k, intro;     /* intro: the welcome is on (the first time, after the lamp); fx_k, what was
                                                    just turned: 0-3 FX LEVELS' knobs, 4 the SOUND, 6 the VOLUME, 7 SELECT's
                                                    page, 8-11 SOUND QUALITIES' knobs */
    uint8_t ev[TAKE_MAX][2], es[TAKE_MAX];       /* (es: each note's SOUND) */
    int32_t oct, oct_t;                          /* the keys' octave (OCT- OCT+), -2..+2; it was just changed: it shows */
    int32_t pop_t;                               /* the words that pop up as a take ends ("RECORDED!") */
    uint8_t dub, base, pop, full;                /* adding a part (EDIT): the song plays on, the notes it had are ev[0..base) */
    uint8_t oh; int32_t oht;                     /* OCT- (1) or OCT+ (2) down while a take waits or is heard, and how long */
} ds;
static int32_t jk_shimmer(void) { return take_efx == EF_SHIMMER ? take_fx[TAKE_EL] : 0; }   /* KNOB 4 on FX LEVELS: SHIMMER's level
                                                    (a song with another EFFECT, from before 2026-12-01: 0 until KNOB 4 turns it) */
static uint8_t jk_page = 1;                      /* KNOB 1-4 at the dish (2026-12-01): 1 FX LEVELS, as they always were; 0 SOUND
                                                    QUALITIES. SELECT turns it; it stays while the game is on (mine) */
#define JK_HOLD_MS 600                           /* OCT- or OCT+ held this long: UNDO or REDO (HOME's hold in the room) */
#define JU_PARTS 8                               /* (UNDO and REDO, below) */
typedef struct { uint8_t li, nl, lay[JU_PARTS + 1]; } ju_t;
static ju_t ju;
static struct { ju_t j; uint8_t ok, ahead, ev[TAKE_MAX][2], es[TAKE_MAX]; } ju_alt;
static struct { uint8_t again, n, bpm, fx[4], snd, efx, ev[TAKE_MAX][2], es[TAKE_MAX], q[TAKE_SND_N][4]; } ds_old;   /* the song there was, should this one not be kept */
#define DS_SLIDE 8                               /* keys a hand must cross before its speed is believed */

static void dish_reset(int again)
{
    uint32_t i;
#ifdef DINGHY_HOST
    if (getenv("TAKEEFX")) { take_efx = (uint8_t)(atoi(getenv("TAKEEFX")) % EF_N); printf("%6u ms  dish: the song's effect is %s (TAKEEFX)\n", fm1_ms, TK_EFX_NAME[take_efx]); }
#endif
    ds_old.again = (uint8_t)again; ds_old.n = take_n; ds_old.bpm = take_bpm;
    for (i = 0; i < 4u; i++) ds_old.fx[i] = take_fx[i];
    ds_old.snd = take_snd; ds_old.efx = take_efx;
    for (i = 0; i < TAKE_SND_N * 4u; i++) ds_old.q[i / 4u][i % 4u] = take_q[i / 4u][i % 4u];   /* (its SOUND QUALITIES too) */
    for (i = 0; i < TAKE_MAX; i++) { ds_old.ev[i][0] = take_ev[i][0]; ds_old.ev[i][1] = take_ev[i][1]; ds_old.es[i] = take_es[i]; }
    for (i = 0; i < sizeof ds; i++) ((uint8_t *)&ds)[i] = 0;
    for (i = 0; i < sizeof ju; i++) ((uint8_t *)&ju)[i] = 0;
    ju_alt.ok = 0;
    ds.lastk = -1; ds.last16 = 0; ds.last4 = 0;  /* (at rest on its first beat: no "faster" before a hand has touched it) */
    ds.intro = (uint8_t)!again; ds.off = 5000;   /* (no hand on the keys yet: the drawn one shows at once) */
    ds.tip_a = 256;
    take_n = 0;
    mus_set(MUS_OFF, 0);
    sy_drone_want = 60;
}
static void dish_abort(void)                     /* left without keeping a song: the one before, if there was one, stays */
{
    uint32_t i;
    mus_set(MUS_OFF, 0);
    take_n = 0;
    if (!ds_old.again) return;
    take_bpm = ds_old.bpm;
    for (i = 0; i < 4u; i++) take_fx[i] = ds_old.fx[i];
    take_snd = ds_old.snd; take_efx = ds_old.efx;
    for (i = 0; i < TAKE_SND_N * 4u; i++) take_q[i / 4u][i % 4u] = ds_old.q[i / 4u][i % 4u];
    for (i = 0; i < TAKE_MAX; i++) { take_ev[i][0] = ds_old.ev[i][0]; take_ev[i][1] = ds_old.ev[i][1]; take_es[i] = ds_old.es[i]; }
    take_n = ds_old.n;
}
static void dish_msg(int id) { ds.msg = (uint8_t)id; ds.msg_t = 1800; }
static int dish_can_dub(void) { return ds_old.again && ds_old.n >= 3u && !take_n; }   /* the dish again, a song there already */

/* ---- UNDO and REDO (2026-12-01, Ben: "LONGPRESS OCT - / OCT +: UNDO / REDO"), on the dish while a take waits or is
 * heard: what they step through is what was recorded here this visit. The song now is a pile of parts, ju.lay[1..nl]
 * the notes it has with each (a take, then each part added with EDIT), li of them heard; OCT- held takes the top part
 * off, OCT+ held puts it back. Past the first part, the song there was before REC was pressed, kept whole in ju_alt
 * (one song back, and once gone back to it, one forward); with none, the dish as it was before the take. A new take or
 * part forgets what was undone. Knobs, the SOUND and the VOLUME are not undone (mine) */
static void ju_show(void)                        /* the dish as the song now is (REVIEW, or ready to record when empty) */
{
    uint32_t k, st = ju.li ? DS_REVIEW : DS_WAIT;
    take_n = ju.lay[ju.li];
    for (k = 0; k < take_n; k++) { ds.ev[k][0] = take_ev[k][0]; ds.ev[k][1] = take_ev[k][1]; ds.es[k] = take_es[k]; }
    ds.n = take_n; ds.base = 0; ds.few = 0; ds.pop = 0; ds.full = 0;
    if (ds.stage != st) { ds.stage = (uint8_t)st; ds.stage_t = 0; }
}
static void ju_swap(void)                        /* the song now and the other one change places */
{
    uint32_t k;
    ju_t j = ju; ju = ju_alt.j; ju_alt.j = j;
    for (k = 0; k < TAKE_MAX; k++) {
        uint8_t a = take_ev[k][0], b = take_ev[k][1], c = take_es[k];
        take_ev[k][0] = ju_alt.ev[k][0]; take_ev[k][1] = ju_alt.ev[k][1]; take_es[k] = ju_alt.es[k];
        ju_alt.ev[k][0] = a; ju_alt.ev[k][1] = b; ju_alt.es[k] = c;
    }
    ju_alt.ahead ^= 1u;
}
static void ju_keep_old(void)                    /* REC: the song there is, kept to go back to */
{
    uint32_t k;
    if (!ju.li) return;
    ju_alt.j = ju; ju_alt.j.nl = ju.li; ju_alt.ok = 1; ju_alt.ahead = 0;
    for (k = 0; k < TAKE_MAX; k++) { ju_alt.ev[k][0] = take_ev[k][0]; ju_alt.ev[k][1] = take_ev[k][1]; ju_alt.es[k] = take_es[k]; }
    ju.li = ju.nl = 0;
}
static void ju_part(uint32_t base, uint32_t n)   /* a take (base 0) or a part kept: n notes now */
{
    if (ju_alt.ahead) ju_alt.ok = 0;             /* (what was undone is forgotten) */
    if (!ju.li && base) { ju.lay[1] = (uint8_t)base; ju.li = 1; }   /* (a part over the song there was before this visit) */
    if (ju.li >= JU_PARTS) {                     /* (the oldest two parts become one) */
        uint32_t k;
        for (k = 1; k < JU_PARTS; k++) ju.lay[k] = ju.lay[k + 1];
        ju.li--;
    }
    ju.lay[++ju.li] = (uint8_t)n; ju.nl = ju.li;
}
static int ju_step(int redo)                     /* OCT- or OCT+ held: 1 done, 0 nothing to do */
{
    if (!redo) {
        if (ju.li > 1u) ju.li--;
        else if (ju_alt.ok && !ju_alt.ahead) ju_swap();
        else if (ju.li == 1u) ju.li = 0;
        else return 0;
    } else {
        if (ju.li < ju.nl) ju.li++;
        else if (ju_alt.ok && ju_alt.ahead) ju_swap();
        else return 0;
    }
    ju_show();
    return 1;
}

/* ---- the welcome: out of the lamp's light, two large cards over the dish, then the dish is yours. PLAY or a key skips */
#define JI_BLOOM 700                             /* the light draining away into the dish */
#define JI_C1 250                                /* "the jukebox is repaired" comes in ... */
#define JI_C1_OUT 2900                           /* ... and goes up and away */
#define JI_C2 3150                               /* "make a song to celebrate" */
#define JI_C2_OUT 5900
#define JI_END 6300
/* ---- the brushing hand: while the dish stands still and no hand is on the keys, a drawn hand brushes along a drawing
 * of the keys, left to right only: it comes up onto the keys at the left, brushes across, lifts away off the right
 * end, and comes again from the left. The keys it passes light (here and on the FM-1) */
#define JD_WAIT 900                              /* the keys left alone this long: the hand comes */
#define JD_IN 300                                /* one stroke: up onto the keys at the left ... */
#define JD_SWEEP 1500                            /* ... across them to the right (ends at this ms) ... */
#define JD_OUT 1850                              /* ... lifted away off the keys ... */
#define JD_PERIOD 2400                           /* ... and gone a moment, then the next */
#define JD_Y 206                                 /* the drawn keys: the top row's top */
static int32_t jk_demo_top(void) { return JD_Y - 4 - gblock_h(232, TR(T_JK_BRUSH), ts(2, 2)); }   /* the words over them */
static const col_t JK_ZONE[4] = {AC_RGB(255, 214, 40), AC_RGB(255, 255, 255), AC_RGB(40, 224, 96), AC_RGB(48, 112, 255)};   /* (as CRYSTAL ROAD's keys) */
static void tu_icon(const int8_t (*pc)[6], int32_t n, const int8_t (*ln)[4], int32_t m, int32_t ox, int32_t oy, int32_t s, int32_t a, int32_t al);   /* (ac_tutor.h) */
/* an open hand flat on the keys, the fingers up, round the middle fingertip: palm, four fingers, thumb; the lines part
 * the fingers */
static const int8_t JK_HAND[6][6] = {{0, 33, 12, 0, 46, 14}, {-9, 21, 4, -10, 4, 4}, {-2, 21, 4, -2, 0, 4}, {5, 21, 4, 6, 3, 4},
                                     {12, 24, 3, 13, 10, 3}, {-13, 36, 4, -22, 22, 4}};
static const int8_t JK_HAND_L[3][4] = {{-6, 4, -6, 19}, {2, 3, 2, 19}, {9, 8, 9, 21}};
static int32_t jk_key_x(int k)                   /* as CRYSTAL ROAD lays the keys out: the bottom row 15 px apart, the top between */
{
    int i, w = 0;
    for (i = 0; i < k; i++) if (!KEY_IS_SHARP[i]) w++;
    return KEY_IS_SHARP[k] ? w * 15 : w * 15 + 7;
}
/* where the hand is in its stroke at t: x (the middle fingertip), off (0 on the keys .. 256 gone below the screen) and
 * v, how fast it goes (Q14 of its fastest; always rightward) */
static void jk_demo_pose(int32_t t, int32_t *x, int32_t *off, int32_t *v)
{
    int32_t u;
    t %= JD_PERIOD;
    *v = 0;
    if (t < JD_IN) { *x = 4; *off = 256 - ease8(t * 256 / JD_IN); return; }
    if (t < JD_SWEEP) {
        u = (t - JD_IN) * 256 / (JD_SWEEP - JD_IN);
        *x = 4 + 232 * ease8(u) / 256; *off = 0; *v = isin(u * 128);   /* (slow at both ends, fastest in the middle) */
        return;
    }
    *x = 236;
    *off = t < JD_OUT ? ease8((t - JD_SWEEP) * 256 / (JD_OUT - JD_SWEEP)) : 256;
}
static void jk_demo_tick(int32_t dt)
{
    int k;
    int32_t hx, off, v;
    if (!ds.demo_t) for (k = 0; k < AC_NKEY; k++) ds.kage[k] = 2000;
    ds.demo_t += dt;
    jk_demo_pose(ds.demo_t, &hx, &off, &v);
    for (k = 0; k < AC_NKEY; k++) {
        if (off < 40 && iabs(jk_key_x(k) - hx) <= 12) ds.kage[k] = 0;   /* (under the fingers, while they touch) */
        else ds.kage[k] = (int16_t)imin(ds.kage[k] + dt, 2000);
        if (ds.kage[k] < 260) led_key_dim_want |= 1u << k;
    }
}
static void jk_demo_draw(uint32_t tm)
{
    int32_t hx, off, v, k, y0 = JD_Y, top = jk_demo_top();
    jk_demo_pose(ds.demo_t, &hx, &off, &v);
    grect(0, top - 2, 240, 240 - top + 2, th->bg);
    gblock(4, top, 232, TR(T_JK_BRUSH), ipulse(tm, 1600) > 128 ? th->pad : th->text, ts(2, 2), 1);
    for (k = 0; k < AC_NKEY; k++) {              /* the keys: lit as the hand goes over them, fading after */
        int32_t x = jk_key_x(k), sh = KEY_IS_SHARP[k], bx = sh ? x - 4 : x - 6, by = sh ? y0 : y0 + 11, w = sh ? 9 : 13, h = sh ? 9 : 14;
        int32_t age = ds.kage[k];
        TCH_AT(bx, by, w, h, TCH_KEY, k);        /* (touch: the drawn keys, brushed as the hand brushes them) */
        col_t c = JK_ZONE[KEY_ZONE[k]];
        if (age < 120) grect(bx, by + 1, w, h, th->text);
        else if (age < 900) { galpha(256 - (age - 120) * 200 / 780); grect(bx, by, w, h, c); galpha(256); }
        else { galpha(110); gbox(bx, by, w, h, th->mute); galpha(256); }
    }
    for (k = 0; k < 3; k++) {                    /* the hand's wake */
        int32_t len = v * (16 + 6 * k) >> 14, x0 = hx - (15 + 2 * k), y = y0 + 2 + 9 * k;
        if (len < 3) continue;
        galpha(150 - 30 * k); gline(x0, y, x0 - len, y, th->text); galpha(256);
    }
    /* the hand: up from under the screen at the left, leaning back as it goes (the fingers trailing), down and away at
     * the right */
    if (off < 256) tu_icon(JK_HAND, 6, JK_HAND_L, 3, hx, y0 + 6 + off * 60 / 256, 1, -(v * 2800 >> 14), 256);
}

/* one line of the large words, centred on 120, its shadow under it. The word with JUKE in it (JUKEBOX, JUKEBOXEN,
 * JUKE-BOX: every language has one) in the five colours turning through it, its letters hopping one after another */
static void jk_line(const char *s, int32_t y, col_t c, int32_t a, uint32_t tm)
{
    char part[80];
    int32_t n = 0, ws = -1, we, i, pass, sh = imax(1, a / 2), x;
    while (s[n] && n < 79) n++;
    for (i = 0; i + 3 < n && ws < 0; i++) if (s[i] == 'J' && s[i + 1] == 'U' && s[i + 2] == 'K' && s[i + 3] == 'E') ws = i;
    if (ws < 0) { gtextc(120 + sh, y + sh, s, th->bg, a); gtextc(120, y, s, c, a); return; }
    for (we = ws; we < n && s[we] != ' '; we++) ;
    for (pass = 0; pass < 2; pass++) {           /* the shadow, then the words */
        int32_t o = pass ? 0 : sh;
        x = 120 - gtextw(s, a) / 2 + o;
        for (i = 0; i < ws; i++) part[i] = s[i];
        part[ws] = 0;
        x = gtext(x, y + o, part, pass ? c : th->bg, a);
        for (i = ws; i < we; i++) {              /* the word, a letter at a time */
            int32_t hop = isin((int32_t)((tm % 1100u) * 65536u / 1100u) - (i - ws) * 6500), k = (i - ws + (int32_t)(tm / 140u)) % 5;
            hop = hop > 0 ? (hop * (a + 2)) >> 14 : 0;
            part[0] = s[i]; part[1] = 0;
            x = gtext(x, y + o - hop, part, pass ? th->caps[k] : th->bg, a);
        }
        for (i = we; i < n; i++) part[i - we] = s[i];
        part[n - we] = 0;
        gtext(x, y + o, part, pass ? c : th->bg, a);
    }
}
/* a sentence large, in lines, centred on y: each line drops in (a little past, then back) from t_in, one after the
 * other, and goes up and away from t_out. col: -1 all th->text, else each line its own colour from th->caps */
static void jk_big(const char *s, int32_t y, int32_t t, int32_t t_in, int32_t t_out, int col, uint32_t tm)
{
    const char *ls[4]; int32_t ln[4], n = 0, a, i, w = 226, h;
    char buf[80];
    for (a = 6; a >= 2; a--) {                   /* the largest that fits in three lines, no word broken */
        const char *p = s;
        n = 0;
        while (*p && n <= 3) {
            const char *st, *q, *end = 0;
            while (*p == ' ') p++;
            st = q = p;
            for (;;) {
                const char *e = q;
                int32_t m;
                while (*e && *e != ' ') e++;
                m = imin((int32_t)(e - st), 79);
                for (i = 0; i < m; i++) buf[i] = st[i];
                buf[m] = 0;
                if (gtextw(buf, a) > w) break;
                end = e;
                if (!*e) break;
                q = e + 1;
            }
            if (!end) { n = 9; break; }          /* a word alone is too wide at a */
            if (n < 4) { ls[n] = st; ln[n] = (int32_t)(end - st); }
            n++;
            p = end;
        }
        if (n <= 3 && n * TLH(a) <= 132) break;
    }
    if (a < 2) a = 2;
    h = n * TLH(a);
    for (i = 0; i < n && i < 4; i++) {
        int32_t u = iclamp((t - t_in - i * 110) * 256 / 420, 0, 256), vv = u - 256, pos, o, yy, al;
        int32_t m = imin(ln[i], 79), j;
        col_t c = col < 0 ? th->text : th->caps[(col + i) % 5];
        if (!u) continue;
        pos = 256 + ((691 * vv / 256) * vv / 256) * vv / 256 + 435 * vv / 256 * vv / 256;   /* past, then back */
        o = ease8((t - t_out - i * 70) * 256 / 360);
        al = imin(256, u * 2) * (256 - o) / 256;
        if (al <= 0) continue;
        for (j = 0; j < m; j++) buf[j] = ls[i][j];
        buf[m] = 0;
        yy = y - h / 2 + i * TLH(a) + a - (256 - pos) * 30 / 256 - o * 44 / 256;
        if (col >= 0) yy += tsin(tm, 12, i * 20000) >> 13;   /* (the party's lines bob) */
        galpha(al);
        jk_line(buf, yy, c, a, tm);              /* (with a shadow: the dish is under the words) */
        galpha(256);
    }
}
static void jk_star(int32_t x, int32_t y, int32_t r, col_t c)   /* a four-pointed twinkle */
{
    gline(x - r, y, x + r, y, c); gline(x, y - r, x, y + r, c);
    if (r > 2) { gline(x - r / 2, y - r / 2, x + r / 2, y + r / 2, c); gline(x - r / 2, y + r / 2, x + r / 2, y - r / 2, c); }
}
static void jk_note(int32_t x, int32_t y, col_t c)   /* a quaver */
{
    gellf(x, y, 3, 2, c, 0); grect(x + 2, y - 9, 1, 9, c); gline(x + 3, y - 9, x + 6, y - 5, c);
}
/* Rock pops up from under the bottom right corner while the first card stands, grins (with his eyes: he has no mouth),
 * and drops away again */
#define JR_IN (JI_C1 + 900)                      /* (after the card's lines have landed) */
#define JR_GRIN (JR_IN + 380)
#define JR_OUT (JI_C1_OUT - 420)
#define JR_Z 1100                                /* his size, Q8: about four times the cave's Rock */
static void jk_rock_pt(int32_t x, int32_t y, int32_t c, int32_t sn, int32_t ux, int32_t uy, int32_t *px, int32_t *py)
{   /* a point on Rock (tenths of his units, as rock_draw counts them) turned by the angle whose cos and sin are c, sn */
    *px = x + ((((ux * c - uy * sn) / 10) >> 6) * JR_Z >> 16);
    *py = y + ((((ux * sn + uy * c) / 10) >> 6) * JR_Z >> 16);
}
static void jk_rock(int32_t t, uint32_t tm)
{
    int32_t u, pos, x, y, ang, c, sn, g, e, ex, ey;
    if (t < JR_IN || t >= JR_OUT + 300) return;
    if (t < JR_GRIN) {                           /* up, a little past, back */
        int32_t vv;
        u = iclamp((t - JR_IN) * 256 / (JR_GRIN - JR_IN), 0, 256); vv = u - 256;
        pos = 256 + ((691 * vv / 256) * vv / 256) * vv / 256 + 435 * vv / 256 * vv / 256;
    } else if (t < JR_OUT) pos = 256;
    else pos = 256 - ease8((t - JR_OUT) * 256 / 300);
    x = 194 + (256 - pos) * 60 / 256; y = 204 + (256 - pos) * 90 / 256;
    ang = -5200 + (tsin(tm, 18, 0) >> 6);         /* leaning in from the corner, rocking a little */
    if (t >= JR_GRIN && t < JR_OUT) y += (isin((int32_t)((tm % 520u) * 65536u / 520u)) * 2) >> 14;   /* (chuckling) */
    g = t < JR_GRIN ? 0 : ease8((t - JR_GRIN) * 256 / 220);   /* the grin, coming */
    prock_draw(x, y, JR_Z, ang, g > 128 ? 0 : 256);
    c = icos(ang); sn = isin(ang);
    if (g > 128)                                 /* eyes shut happy: two arches */
        for (e = -1; e <= 1; e += 2) {
            jk_rock_pt(x, y, c, sn, e * 34, -8, &ex, &ey);
            garc(ex, ey, 9, 7, 32768 + 2500, 65536 - 2500, th->eye, 1);   /* (in the eyes' own colour: the body is dark) */
            garc(ex, ey + 1, 9, 7, 32768 + 2500, 65536 - 2500, th->eye, 1);
            garc(ex, ey + 2, 9, 7, 32768 + 4000, 65536 - 4000, th->eye, 1);
        }
    /* no mouth (Rock has none): the grin is in the eyes, shut happy, and a blush on each cheek */
    if (g > 128)
        for (e = -1; e <= 1; e += 2) {
            int32_t j;
            jk_rock_pt(x, y, c, sn, e * 44, 22, &ex, &ey);
            galpha((g - 128) * 2);
            for (j = -1; j <= 1; j++) gline(ex + 3 * j - 1, ey + 2, ex + 3 * j + 1, ey - 2, th->caps[0]);   /* a blush: three little strokes */
            galpha(256);
        }
    if (g > 200 && t - JR_GRIN < 900) {          /* a twinkle beside him as the grin comes */
        int32_t gl = t - JR_GRIN - 180, r;
        jk_rock_pt(x, y, c, sn, -96, -70, &ex, &ey);
        r = gl < 0 ? 0 : 6 - iabs(gl - 300) / 50;
        if (r > 0) { jk_star(ex, ey, r, th->text); gdisc(ex, ey, 1, th->text); }
    }
}
static void jk_intro_tick(int32_t dt)
{
    int32_t was = ds.intro_t, t, k;
    ds.intro_t += dt;
    t = ds.intro_t;
    if (was < JI_C1 && t >= JI_C1) {             /* mended: a chord, strummed */
        static const uint8_t CH[5] = {48, 60, 64, 67, 72};
        for (k = 0; k < 5; k++) sfx(CH[k], (uint32_t)k * 45u, 2200, W_TRI, 3000, 6, 200);
    }
    if (was < JI_C2 && t >= JI_C2) {             /* the party: a run up, and a bright one on top */
        static const uint8_t RUN[7] = {67, 69, 72, 74, 76, 79, 84};
        for (k = 0; k < 7; k++) sfx(RUN[k], (uint32_t)k * 65u, 700, W_TRI, 2600, 4, 180);
        sfx(88, 7u * 65u, 1600, W_SINE, 2000, 8, 220);
    }
    if (was < JR_IN && t >= JR_IN) { sfx(55, 0, 90, W_SINE, 4200, 1, 0); sfx(67, 70, 140, W_TRI, 3000, 2, 60); }   /* Rock: pop! */
    if (was < JR_GRIN && t >= JR_GRIN) { sfx(79, 0, 160, W_TRI, 2200, 2, 120); sfx(84, 110, 160, W_TRI, 2200, 2, 120); sfx(103, 300, 700, W_SINE, 1500, 2, 220); }   /* a chuckle, the twinkle */
    if (was < JR_OUT && t >= JR_OUT) sfx(60, 0, 120, W_SINE, 3200, 2, 0);   /* and away */
    led_play_breathe = 1;                        /* (PLAY skips) */
    if (t < JI_C2) led_key_want = ((1u << AC_NKEY) - 1u) & (0x1111111u << ((t / 90) & 3));   /* the lamp's chase, carried on */
    else for (k = 0; k < AC_NKEY; k++) if (ihash((uint32_t)k * 31u + (uint32_t)t / 110u) < 9000u) led_key_want |= 1u << k;   /* twinkling */
}
static void jk_intro_draw(uint32_t tm)
{
    int32_t t = ds.intro_t, cx = 120, cy = 122, k, dim = iclamp(t * 256 / JI_BLOOM, 0, 256) * iclamp((JI_END - t) * 256 / 400, 0, 256) / 256;
    gveil(th->bg, (uint32_t)(dim * 18 / 256));   /* the dish, quieter under the words */
    TCH_AT(0, 0, AC_W, AC_H, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), 0));   /* (touch: a tap goes on, as PLAY) */
    if (t >= JI_C1 && t < JI_C2) for (k = 0; k < 14; k++) {   /* twinkles round the first card */
        int32_t x = 12 + (int32_t)(ihash((uint32_t)k + 70u) * 216u >> 16), y = 30 + (int32_t)(ihash((uint32_t)k + 170u) * 170u >> 16);
        int32_t p = ipulse(tm + ihash((uint32_t)k) , 900 + (uint32_t)k * 37u);
        if (p < 120) continue;
        galpha(p); jk_star(x, y, 1 + p / 80, th->caps[k % 5]); galpha(256);
    }
    if (t >= JI_C2 - 200) for (k = 0; k < 10; k++) {   /* notes rising off the dish for the second */
        int32_t life = 1700, u = (t - JI_C2 + 200 + k * 230) % life, x = 26 + (int32_t)(ihash((uint32_t)k + 300u) * 188u >> 16);
        x += tsin(tm, 8, k * 7000) >> 12;
        galpha(imin(256, (life - u) * 256 / 500)); jk_note(x, cy + 40 - u * 140 / life, th->caps[k % 5]); galpha(256);
    }
    jk_big(TR(T_JK_FIXED), cy - 22, t, JI_C1, JI_C1_OUT, -1, tm);
    jk_rock(t, tm);
    jk_big(TR(T_JK_PARTY), cy - 22, t, JI_C2, JI_C2_OUT, 1, tm);
    jk_bloom(cx, cy, 256 - t * 256 / JI_BLOOM, tm);   /* the lamp's light, going back into the dish */
}

/* 0: still at it; 1: the song is kept (the power comes back); -1: HOME while stirring: away; 2: HOME after that: the
 * effects' page (arcave.c opens it; REC from there leaves) */
/* the keys at the dish's record screen: a key held down holds its note (take_hold), let go it fades. A key pressed
   and let go between two frames plays the ringing note as before. live 0 (arcave_frame, any frame the record screen
   did not run: another scene, the settings over it): every held note let go */
static uint16_t jk_hk[AC_NKEY][3];
static uint8_t jk_hk_live;
/* recording: the note each key held down is making (its index + 1; 0 none) and when it was pressed (tr_now_q8). Let
   go (or the two bars over), its length is how long it was held, to the nearest TK_LEN; a key tapped between two
   frames makes a note that rings out by itself, as it sounded */
static uint8_t ds_hk_ev[AC_NKEY];
static uint32_t ds_hk_t[AC_NKEY];
static uint32_t ds_hk_steps(uint32_t k, uint32_t now)   /* sixteenths held so far (at least 1) */
{
    return (uint32_t)imax(1, (int32_t)(((now - ds_hk_t[k]) >> 8) + TICKS_STEP / 2u) / (int32_t)TICKS_STEP);
}
static void ds_hk_close(uint32_t k, uint32_t now)
{
    uint8_t *e;
    if (!ds_hk_ev[k]) return;
    e = ds.ev[ds_hk_ev[k] - 1u];
    e[1] = (uint8_t)((e[1] & 31u) | tk_lcode(ds_hk_steps(k, now)) << 5);
#ifdef DINGHY_HOST
    printf("%6u ms  take: note %u (key %u) held %u sixteenths, kept as %u\n", fm1_ms, (unsigned)(ds_hk_ev[k] - 1u), (unsigned)k,
           (unsigned)ds_hk_steps(k, now), (unsigned)tk_len(e));
#endif
    ds_hk_ev[k] = 0;
}
static void ds_hk_reset(void) { uint32_t k; for (k = 0; k < AC_NKEY; k++) ds_hk_ev[k] = 0; }
static void ds_hk_close_all(uint32_t now) { uint32_t k; for (k = 0; k < AC_NKEY; k++) ds_hk_close(k, now); }
static void jk_keys_held(int live)
{
    uint32_t k;
    jk_hk_live = (uint8_t)live;
    for (k = 0; k < AC_NKEY; k++) {
        if (jk_hk[k][0] && (!live || !(in.keys >> k & 1u) || (in.kdown >> k & 1u))) take_let_go(jk_hk[k]);
        if (live && (in.kdown >> k & 1u)) {
            if (in.keys >> k & 1u) take_hold(key_note((int32_t)k) + 12 + 12 * ds.oct, jk_hk[k], 0);
            else take_voice(key_note((int32_t)k) + 12 + 12 * ds.oct, 0);
        }
    }
}

static int dish_tick(int32_t dt)
{
    int32_t k;
    ds.t += dt; ds.stage_t += dt;
    if (ds.msg_t > 0) ds.msg_t -= dt;
    if (ds.fx_t > 0) ds.fx_t -= dt;
    if (ds.oct_t > 0) ds.oct_t -= dt;
    if (ds.pop) { ds.pop_t += dt; if (ds.pop_t > 2000) ds.pop = 0; }
    {   /* replacing YOUR SONG: asked first, over the dish (ac_profrec.h); yes: kept, and the dish is left */
        int k = ks_tick();
        if (k == 2) return 1;
        if (k) return 0;
    }
    if (BDOWN(BTN_HOME)) {
        if (ds.stage != DS_STIR) return 2;
        dish_abort(); return -1;
    }
    if (ds.intro) {                              /* the welcome: PLAY, or a key (which then counts), and the dish is yours */
        jk_intro_tick(dt);
        if (ds.intro_t < JI_END && !BDOWN(BTN_PLAY) && !(in.kdown && ds.intro_t > 400)) return 0;
        ds.intro = 0;
    }
    if (ds.stage == DS_STIR) {
        int32_t s16, s4, hand = -1;
        for (k = AC_NKEY - 1; k >= 0; k--) if (in.keys >> k & 1u) { hand = k; break; }
        if (in.hikey >= 0) hand = in.hikey;
        ds.gap += dt;
        if (hand >= 0) {
            if (ds.lastk >= 0 && hand != ds.lastk) {
                int32_t dk = hand - ds.lastk, dir = dk > 0 ? 1 : -1;
                if (dir != ds.sdir || ds.gap > 260) { ds.sdir = dir; ds.slen = 0; ds.sms = 0; }   /* a new slide starts here */
                else { ds.slen += iabs(dk); ds.sms += ds.gap; }
                ds.gap = 0; ds.still = 0;
                if (ds.slen >= DS_SLIDE && ds.sms > 0)   /* far enough to tell how fast the hand goes: the dish takes that speed */
                    ds.w += (dir * imin(1331, ds.slen * 20000 / ds.sms) - ds.w) / 2;
            } else ds.still += dt;
            ds.lastk = hand; ds.off = 0;
        } else { ds.off += dt; if (ds.off > 400) { ds.lastk = -1; ds.sdir = 0; } ds.still = 0; }
        if (in.any_knob) ds.w = iclamp(ds.w + in.any_knob * 60, -1331, 1331);
        ds.w -= ds.w * dt * (ds.still > 300 ? 11 : 1) / (ds.still > 300 ? 10000 : 50000);   /* a resting finger brakes it */
        ds.a += ds.w * dt / 1000;                /* rad Q8 */
        ds.bpm = iabs(ds.w) * 382 / 2560;        /* |w| / tau * 4 * 60 */
        s16 = iabs(ds.a) * 16 / 1608; s4 = iabs(ds.a) * 4 / 1608;
        if (s16 != ds.last16) {                  /* the dish is the clock: every sixteenth it passes sounds */
            static const char BASS[] = "o..o..o.o..o..q.";
            ds.last16 = s16;
            if (!(s16 & 1)) sfx(0, 0, 40, W_HAT, 900, 1, 0);
            if (BASS[s16 & 15] == 'o') sfx(36, 0, 380, W_SINE, 5000, 5, 0);
            else if (BASS[s16 & 15] == 'q') sfx(43, 0, 280, W_SINE, 4000, 5, 0);
        }
        if (s4 != ds.last4) {
            ds.last4 = s4;
            if (ds.bpm > 55 && ds.bpm < 165 && iabs(ds.bpm - ds.ema) < 7) {
                ds.steady++;
                sfx(72 + SC_PEN[ds.steady % 5], 0, 400, W_TRI, 2600, 4, 150);
            } else {
                if ((ds.steady > 1 || ds.msg_t <= 0) && (ds.bpm >= 165 || ds.bpm <= 55)) dish_msg(ds.bpm >= 165 ? T_DISH_FAST : T_DISH_SLOW);   /* (at a
                                                    good pace but uneven: nothing said; HOLD IT STEADY went, Ben 2026-12-15) */
                ds.steady = 0;
            }
            ds.ema = (ds.ema + ds.bpm) / 2;
            if (ds.steady >= 8) {
                ds.stage = DS_LOCKED; ds.stage_t = 0;
                take_bpm = (uint8_t)iclamp(ds.ema, 56, 164);
                sfx(48, 0, 2600, W_TRI, 3000, 10, 160); sfx(55, 60, 2600, W_TRI, 3000, 10, 160); sfx(64, 120, 2600, W_TRI, 3000, 10, 160); sfx(72, 180, 2600, W_TRI, 3000, 10, 160);
                mus_set(MUS_JUKE, 0);
                sy_drone_want = 0;
            }
        }
        if (ds.bpm > 172 && ds.t - ds.flung > 3000) { ds.flung = ds.t; ds.w = ds.w * 55 / 100; ds.steady = 0; snd_whoosh(); dish_msg(T_DISH_FAST); }
        if (hand >= 0) led_key_want |= 1u << hand;
        led_key_dim_want |= 1u << ((iabs(ds.a) * AC_NKEY / 1608) % AC_NKEY);
        ds.stir_t += dt;
        if (ds.bpm <= 20 && ds.off > JD_WAIT) jk_demo_tick(dt); else ds.demo_t = 0;
        {   /* the words under the heading: there while nothing moves; a hand on the keys fades them (and back once it lets
             * the dish stand again) */
            int32_t want = ds.bpm <= 20 && ds.off > 250 && ds.msg_t <= 0 ? 256 : 0;
            ds.tip_a = want > ds.tip_a ? imin(want, ds.tip_a + dt * 256 / 300) : imax(want, ds.tip_a - dt * 256 / 220);
        }
    } else {
        uint32_t now = tr_now_q8(), step = (now >> 8) / TICKS_STEP;
        ds.a = (int32_t)(((now >> 4) % (TICKS_BAR * 16u)) * 1608u / (TICKS_BAR * 16u));   /* the dish turns with the clock now: a bar a turn */
        if (ds.stage == DS_LOCKED && ds.stage_t > 2200) {
            ds.stage = DS_WAIT; ds.stage_t = 0;
#ifdef DINGHY_HOST
            printf("%6u ms  dish: ready to record\n", fm1_ms);
#endif
        }
        {   /* OCT- and OCT+: the keys' octave (here, not the language). While a take waits or is heard (2026-12-01, Ben):
             * tapped, the octave as they are let go; held JK_HOLD_MS, UNDO (OCT-) or REDO (OCT+), once a hold. Counting
             * in and recording: the octave at once, as always (nothing to undo there yet) */
            int idle = ds.stage == DS_WAIT || ds.stage == DS_REVIEW, d = 0;
            if (!idle) { if (BDOWN(BTN_OCT_DOWN) || BDOWN(BTN_OCT_UP)) d = BDOWN(BTN_OCT_UP) ? 1 : -1; ds.oh = 0; }
            else {
                if (BDOWN(BTN_OCT_DOWN) || BDOWN(BTN_OCT_UP)) { ds.oh = (uint8_t)(BDOWN(BTN_OCT_UP) ? 2 : 1); ds.oht = 0; }
                else if (ds.oh && BHELD(ds.oh == 2 ? BTN_OCT_UP : BTN_OCT_DOWN)) {
                    if (ds.oht < JK_HOLD_MS && (ds.oht += dt) >= JK_HOLD_MS) {   /* held: UNDO or REDO */
                        int redo = ds.oh == 2, did = ju_step(redo);
                        if (did) { snd_ui(redo ? 79 : 67); ds.fx_k = (uint8_t)(redo ? 13 : 12); ds.fx_t = 1200; ds.oct_t = 0; }
                        else sfx(43, 0, 120, W_SQUARE, 900, 1, 90);   /* (nothing to undo, or to redo) */
#ifdef DINGHY_HOST
                        printf("%6u ms  dish: %s%s, the song %u notes in %u parts of %u\n", fm1_ms, did ? "" : "nothing to ", redo ? "REDO" : "UNDO", (unsigned)take_n, (unsigned)ju.li, (unsigned)ju.nl);
#endif
                    }
                } else {
                    if (ds.oh && ds.oht < JK_HOLD_MS) d = ds.oh == 2 ? 1 : -1;   /* (let go soon: a tap) */
                    ds.oh = 0;
                }
            }
            if (d) {
                int32_t o = iclamp(ds.oct + d, -2, 2);
                if (o != ds.oct) { ds.oct = o; take_voice(key_note(13) + 12 + 12 * o, 0); }
                else sfx(43, 0, 120, W_SQUARE, 900, 1, 90);   /* (as far as it goes) */
                ds.oct_t = 1400; ds.fx_t = 0;
#ifdef DINGHY_HOST
                printf("%6u ms  dish: OCT, the octave %d\n", fm1_ms, (int)ds.oct);
#endif
            }
        }
        if (BDOWN(BTN_EDIT) && (ds.stage == DS_REVIEW || (ds.stage == DS_WAIT && dish_can_dub()))) {   /* add a part */
            if (ds.stage == DS_WAIT) {           /* (the dish again: the song there was, at the new tempo) */
                for (k = 0; k < TAKE_MAX; k++) { take_ev[k][0] = ds_old.ev[k][0]; take_ev[k][1] = ds_old.ev[k][1]; take_es[k] = ds_old.es[k]; }
                take_n = ds_old.n;
            }
            if (take_n >= TAKE_MAX) { dish_msg(T_TAKE_FULL); sfx(43, 0, 160, W_SQUARE, 900, 1, 90); }
            else {
                for (k = 0; k < take_n; k++) { ds.ev[k][0] = take_ev[k][0]; ds.ev[k][1] = take_ev[k][1]; ds.es[k] = take_es[k]; }
                ds.n = take_n; ds.base = take_n; ds.dub = 1; ds.few = 0; ds.full = 0; ds.pop = 0;
                ds.start_step = ((step + 16u + 31u) / 32u) * 32u;
                ds.stage = DS_COUNT; ds.stage_t = 0; ds_hk_reset();
                snd_ui(88);
            }
        } else if ((ds.stage == DS_WAIT || ds.stage == DS_REVIEW) && BDOWN(BTN_REC)) {
            ju_keep_old();                       /* (the song there is: OCT- held brings it back) */
            take_n = 0; ds.n = 0; ds.few = 0; ds.dub = 0; ds.base = 0; ds.full = 0; ds.pop = 0;
            ds.start_step = ((step + 16u + 31u) / 32u) * 32u;
            ds.stage = DS_COUNT; ds.stage_t = 0; ds_hk_reset();
            snd_ui(84);
        } else if (ds.stage == DS_COUNT) {
            if (step >= ds.start_step) {
                ds.stage = DS_REC; ds.stage_t = 0;
#ifdef DINGHY_HOST
                printf("%6u ms  dish: recording%s in %s\n", fm1_ms, ds.dub ? " a part" : "", TK_SND_NAME[take_snd % TAKE_SND_N]);
#endif
            }
            else {
                static uint32_t last_beat;
                uint32_t beat = (now >> 8) / TICKS_BEAT;
                if (beat != last_beat && ds.start_step - step <= 16u) sfx(84, 0, 80, W_SQUARE, 1800, 1, 0);
                last_beat = beat;
            }
        }
        if (ds.stage == DS_REC) {
            if (step >= ds.start_step + 32u) {
                ds_hk_close_all((ds.start_step + 32u) * TICKS_STEP << 8);   /* (still held at the end: held to the end) */
                if (!ds.dub && ds.n < 3u) { ds.stage = DS_WAIT; ds.few = 1; }
                else {
                    for (k = 0; k < ds.n; k++) { take_ev[k][0] = ds.ev[k][0]; take_ev[k][1] = ds.ev[k][1]; take_es[k] = ds.es[k]; }
                    take_n = ds.n; ds.stage = DS_REVIEW;
                    if (!ds.dub || ds.n > ds.base) ju_part(ds.dub ? ds.base : 0, ds.n);   /* (a part on the pile: UNDO) */
#ifdef DINGHY_HOST
                    printf("%6u ms  dish: the take is %u notes:", fm1_ms, (unsigned)take_n);
                    for (k = 0; k < take_n; k++) printf(" %s", TK_SND_NAME[tk_es_snd(take_es[k])]);
                    printf("\n%6u ms  dish: the take's volumes:", fm1_ms);
                    for (k = 0; k < take_n; k++) printf(" %u", (unsigned)tk_es_vol(take_es[k]));
                    printf("\n");
#endif
                    if (!ds.dub || ds.n > ds.base) { /* the words pop up, and a little run up */
                        static const uint8_t RUN[5] = {72, 76, 79, 84, 88};
                        ds.pop = (uint8_t)(ds.dub ? T_TAKE_ADDED : T_TAKE_DONE); ds.pop_t = 0;
                        for (k = 0; k < 5; k++) sfx(RUN[k], (uint32_t)k * 60u, 600, W_TRI, 2400, 3, 160);
                    }
                }
                ds.dub = 0; ds.stage_t = 0;
            } else
                for (k = 0; k < AC_NKEY; k++) {
                    if (ds_hk_ev[k] && (!(in.keys >> k & 1u) || (in.kdown >> k & 1u))) ds_hk_close(k, now);   /* let go (or pressed again) */
                    if (in.kdown >> k & 1u) {
                        if (ds.n < TAKE_MAX) {
                            uint32_t s = (((now >> 8) + TICKS_STEP / 2u) / TICKS_STEP - ds.start_step) % 32u;
                            ds.ev[ds.n][0] = tk_pack(s, ds.oct); ds.ev[ds.n][1] = (uint8_t)k; ds.es[ds.n] = tk_es(take_snd, take_vol); ds.n++;   /* (in the
                                                    SOUND and at the VOLUME now: PRESETS turned while recording is kept note by note) */
                            if (in.keys >> k & 1u) { ds_hk_ev[k] = (uint8_t)ds.n; ds_hk_t[k] = now; }
                        } else if (!ds.full) { ds.full = 1; dish_msg(T_TAKE_FULL); }
                    }
                }
            led_btn_want |= 1u << (ds.dub ? BTN_EDIT : BTN_REC);
        }
        for (k = 0; k < 4; k++) {                /* the four knobs: the page SELECT is on (2026-12-01, Ben): FX LEVELS, the song's
                                                    echo, reverb, distortion and SHIMMER's level; SOUND QUALITIES, the four of the
                                                    SOUND now */
            int32_t d = in.enc[ENC_KNOB1 + k], v, was;
            volatile uint8_t *q = jk_page ? &take_fx[k] : &take_q[take_snd % TAKE_SND_N][k];
            if (!d) continue;
            was = jk_page && k == TAKE_EL ? jk_shimmer() : (int32_t)*q;
            v = iclamp(was + d, 0, TAKE_FX_MAX);
            ds.fx_k = (uint8_t)(jk_page ? k : 8 + k); ds.fx_t = 1600; ds.oct_t = 0;
            if (jk_page && k == TAKE_EL && take_efx != EF_SHIMMER) { take_efx = EF_SHIMMER; was = -1; }   /* (KNOB 4: the song's
                                                    EFFECT is SHIMMER from now on; another it had, kept until now, goes) */
            if (v != was) {
                *q = (uint8_t)v;
                if (jk_page && k == TAKE_EL) take_bus(1);   /* (at once) */
                take_voice(72 + SC_PEN[v % 5] + 12 * (v / 5), 0);   /* and how it sounds now */
#ifdef DINGHY_HOST
                if (jk_page) printf("%6u ms  dish: FX LEVELS KNOB %d is %d\n", fm1_ms, (int)k + 1, (int)v);
                else printf("%6u ms  dish: %s's %s is %d\n", fm1_ms, TK_SND_NAME[take_snd % TAKE_SND_N], TK_Q[take_snd % TAKE_SND_N].n[k], (int)v);
#endif
            }
        }
        if (in.enc[ENC_ALGORITHM]) {             /* ALGORITHM: the song's SOUND, round the twelve (and how it sounds) */
            take_snd = (uint8_t)(((int32_t)take_snd + in.enc[ENC_ALGORITHM] % TAKE_SND_N + TAKE_SND_N) % TAKE_SND_N);
            ds.fx_k = 4; ds.fx_t = 1600; ds.oct_t = 0;
            take_voice(72, 0);
#ifdef DINGHY_HOST
            printf("%6u ms  dish: the song's sound is %s\n", fm1_ms, TK_SND_NAME[take_snd]);
#endif
        }
        if (in.enc[ENC_PRESETS]) {               /* PRESETS (2026-12-01, Ben): the VOLUME of what is played now, and recorded so */
            int32_t v = iclamp((int32_t)take_vol + in.enc[ENC_PRESETS], 0, TK_VOL_MAX);
            ds.fx_k = 6; ds.fx_t = 1600; ds.oct_t = 0;
            if (v != take_vol) {
                take_vol = (uint8_t)v;
                take_voice(72, 0);
#ifdef DINGHY_HOST
                printf("%6u ms  dish: the volume is %d\n", fm1_ms, v);
#endif
            }
        }
        if (in.enc[ENC_SELECT]) {                /* SELECT (2026-12-01, Ben): KNOB 1-4's page, SOUND QUALITIES (left) or FX LEVELS */
            jk_page = (uint8_t)(in.enc[ENC_SELECT] > 0);
            ds.fx_k = 7; ds.fx_t = 1600; ds.oct_t = 0; snd_ui(jk_page ? 79 : 72);
#ifdef DINGHY_HOST
            printf("%6u ms  dish: SELECT, %s\n", fm1_ms, jk_page ? "FX LEVELS" : "SOUND QUALITIES");
#endif
        }
        jk_keys_held(1);                         /* the keys: each note held while its key is */
        if (ds.stage == DS_WAIT && ipulse((uint32_t)ds.t, 900) > 128) led_btn_want |= 1u << BTN_REC;
        if (ds.oct > 0) led_btn_want |= 1u << BTN_OCT_UP;   /* OCT+ or OCT- lit while the keys are moved that way */
        else if (ds.oct < 0) led_btn_want |= 1u << BTN_OCT_DOWN;
        if (ds.stage == DS_REVIEW || (ds.stage == DS_WAIT && dish_can_dub())) led_breathe_want |= 1u << BTN_EDIT;
        if (ds.stage == DS_REVIEW) {
            led_play_breathe = 1;
            if (BDOWN(BTN_PLAY) && !pr_keep_asks()) return 1;   /* (kept: YOUR SONG; one there already: asked first) */
        }
        led_btn_want |= (1u << BTN_FX) << ((step / 4u) % 4u);   /* four buttons count the bar */
        led_key_want |= in.keys;
    }
    return 0;
}
/* the two bars being recorded (or kept), as a strip from (x0, y0), h high: 32 steps left to right, a line every beat,
 * the two bars numbered and the octave the keys are in; each note a dash in its key's colour, as high as it sounds;
 * the playhead going over them. While recording, the part it has passed is tinted red (how much of the two bars is
 * gone) and the bar it is in glows; while adding a part, the notes there were stay dim under the new ones */
#define DB_X 22
#define DB_W 196
#define DB_Y 190                                 /* recording: the strip at the foot, big */
#define DB_H 40
static void dish_bars(int32_t y0, int32_t h, uint32_t tm)
{
    int32_t k, rec = ds.stage == DS_REC, cnt = ds.stage == DS_COUNT, px, bar, sw = DB_W / 32;
    uint32_t now = tr_now_q8(), loop = TICKS_STEP * 32u << 8, s32 = ((now >> 8) / TICKS_STEP) % 32u;
    col_t red = HEXC(0xff453a);
    char ob[8] = "OCT 0";
    px = DB_X + (int32_t)((now % loop) * (uint32_t)DB_W / loop);
    bar = px >= DB_X + DB_W / 2;
    galpha(215); grect(DB_X - 8, y0 - 12, DB_W + 16, h + 16, th->bg); galpha(256);
    if (rec) {                                   /* gone by: tinted; the bar it is in, lit */
        galpha(40); grect(DB_X + bar * DB_W / 2, y0, DB_W / 2, h, red);
        galpha(90); grect(DB_X, y0, px - DB_X, h, red); galpha(256);
    }
    for (k = 0; k <= 32; k += 4) {               /* a line every beat, the bars' brighter */
        int32_t x = DB_X + k * DB_W / 32;
        if (k % 16) { galpha(110); gline(x, y0 + 1, x, y0 + h - 2, th->mute); galpha(256); }
        else grect(x - (k == 16), y0 - 2, 1 + (k == 16), h + 4, th->pad);
    }
    gline(DB_X, y0 + h, DB_X + DB_W, y0 + h, th->rim);
    for (k = 0; k < 2; k++) {                    /* the bars' numbers */
        char nb[2] = {(char)('1' + k), 0};
        int on = (rec || cnt) && (cnt ? k == 0 && ipulse(tm, 500) > 128 : k == bar);
        gtext(DB_X + k * DB_W / 2 + 3, y0 - 9, nb, on ? (rec ? red : th->text) : th->mute, 1);
    }
    if (ds.oct) { ob[4] = ds.oct > 0 ? '+' : '-'; ob[5] = (char)('0' + iabs(ds.oct)); ob[6] = 0; }
    gtextr(DB_X + DB_W, y0 - 9, ob, ds.oct ? th->caps[0] : th->mute, 1);
    for (k = 0; k < (ds.stage == DS_WAIT && !ds.few ? 0 : ds.n); k++) {   /* the notes */
        int32_t st = (int32_t)tk_step(ds.ev[k]), key = (int32_t)tk_key(ds.ev[k]), p = key_note(key) + 12 * tk_oct(ds.ev[k]);
        int32_t x = DB_X + st * DB_W / 32 + 1, y = y0 + h - 3 - (p - 24) * (h - 6) / 72, ln = (int32_t)tk_len(ds.ev[k]), w, w2;
        int old = k < ds.base && (rec || cnt || (ds.pop && ds.pop_t < 2000)), hit;
        col_t c = JK_ZONE[KEY_ZONE[key]];
        if (rec && ds_hk_ev[key] == (uint8_t)(k + 1)) ln = (int32_t)ds_hk_steps((uint32_t)key, now);   /* (still held: growing) */
        hit = !rec && !cnt && (ln ? ((int32_t)s32 - st + 32) % 32 < ln : (uint32_t)st == s32);
        y = iclamp(y, y0 + 1, y0 + h - 3);
        w = imax(1, ln) * sw - 1; w2 = 0;        /* a held note as long as it was held; past the second bar's end it goes on at the first's start */
        if (st + imax(1, ln) > 32) { w2 = (st + ln - 32) * sw - 1; w = (32 - st) * sw - 1; }
        if (old) { galpha(110); grect(x, y, w, 2, c); if (w2 > 0) grect(DB_X + 1, y, w2, 2, c); galpha(256); continue; }
        if (hit) { galpha(120); gdisc(x + sw / 2, y + 1, 4, c); galpha(256); }
        grect(x, y - (hit ? 1 : 0), w, hit ? 4 : 3, c);
        if (w2 > 0) { galpha(170); grect(DB_X + 1, y - (hit ? 1 : 0), w2, hit ? 4 : 3, c); galpha(256); }
        if (ln) { galpha(hit ? 256 : 150); grect(x, y - 2, 2, 7, c); galpha(256); }   /* (a held note: a tick where it starts) */
    }
    if (!cnt) {                                  /* the playhead */
        col_t c = rec ? red : th->text;
        galpha(rec ? 256 : 150);
        gline(px, y0 - 1, px, y0 + h + 1, c);
        gline(px - 2, y0 - 3, px + 2, y0 - 3, c); gline(px - 1, y0 - 2, px + 1, y0 - 2, c);
        galpha(256);
    }
}
static void dish_bars_at(int32_t fy, uint32_t tm)   /* over the words at the foot: as much room as is left (none: not drawn) */
{
    int32_t h = imin(DB_H, fy - 6 - 172);   /* (2026-12-01: from 172, room for the knobs' two lines under it) */
    if (h >= 12) dish_bars(fy - 6 - h, h, tm);
}
/* the helpers under the bars (2026-12-01, Ben: "three pairs of helps that change every 7 seconds with dip to black as a
 * transition"): PRESETS KNOB / ALGORITHM KNOB; SELECT KNOB: SOUND QUALITIES / SONG FX (the page KNOB 1-4 are on in a
 * filled box) and KNOBS 1-4; OCT- and OCT+ tapped and held. Two lines, centred, each a size smaller where it is wider
 * than the screen; the pair from the moment the words came up, the first first. Returns their top. Touch: the first
 * pair's lines are PRESETS and ALGORITHM, dragged; SOUND QUALITIES and SONG FX, tapped, turn SELECT that way; the third
 * pair's halves are OCT- and OCT+ */
#define JK_FADE_MS 600                           /* the words under the dish fade in this long as they first appear (2026-12-01) */
static int32_t jk_fade_in(void) { return imin(256, ds.stage_t * 256 / JK_FADE_MS); }
#define JK_PAIR_MS 7000
#define JK_DIP_MS 250                            /* (out to black this long, and in again as long) */
static int32_t jk_lsc(const char *s, int32_t a) { while (a > 1 && gtextw(s, a) > 236) a--; return a; }
static int32_t jk_help(int32_t bottom, int32_t a)
{
    int32_t lh = TLH(a), y = bottom - 2 * lh, k, ph = ds.stage_t % JK_PAIR_MS, pair = ds.stage_t / JK_PAIR_MS % 3;
    int32_t dip = ph < JK_DIP_MS && ds.stage_t >= JK_PAIR_MS ? ph * 256 / JK_DIP_MS : ph > JK_PAIR_MS - JK_DIP_MS ? (JK_PAIR_MS - ph) * 256 / JK_DIP_MS : 256;
    static const uint16_t L1[3] = {T_JK_HELP1, 0, T_JK_OCT1}, L2[3] = {T_JK_QUAL, T_JK_FXW, T_JK_OCT2};
    const char *sl = TR(T_JK_SELW), *q = TR(T_JK_PGQ), *f = TR(T_JK_PGF);
    int32_t b = a, w, xq, xf, qw, fw_;
    for (;;) {                                   /* (the second pair's first line: SELECT KNOB: SOUND QUALITIES / SONG FX) */
        qw = gtextw(q, b); fw_ = gtextw(f, b);
        w = gtextw(sl, b) + gtextw(" ", b) + qw + gtextw(" / ", b) + fw_;
        if (w <= 232 || b == 1) break;
        b--;
    }
    xq = 120 - w / 2 + gtextw(sl, b) + gtextw(" ", b); xf = xq + qw + gtextw(" / ", b);
    grect(0, y - 3, AC_W, 2 * lh + 4, th->bg);
#if AC_MX
    if (!gfoot_framed) side_rect(y - 3, 2 * lh + 4, th->bg);
#endif
    galpha(dip);
    for (k = 0; k < 2; k++) {
        int32_t yy = y + k * lh + 1;
        if (k == 0 && pair == 1) {               /* the page KNOB 1-4 are on, in its box */
            gtext(120 - w / 2, yy, sl, th->mute, b);
            grect((jk_page ? xf : xq) - 2, yy - 2, (jk_page ? fw_ : qw) + 4, TLH(b) - 1, th->pad);
            gtext(xq, yy, q, jk_page ? th->mute : th->bg, b);
            gtext(xq + qw, yy, " / ", th->mute, b);
            gtext(xf, yy, f, jk_page ? th->bg : th->mute, b);
        } else {
            const char *s = TR(k ? L2[pair] : L1[pair]);
            gtextc(120, yy, s, th->mute, jk_lsc(s, a));
        }
    }
    galpha(256);
    TCH_AT(xq - 4, y - 2, qw + 8, lh + 2, TCH_IF(pair == 1, TCH_ENC), TCHE(ENC_SELECT, 255, TCHE_NEG | TCHE_ONE | TCHE_TAP));
    TCH_AT(xf - 4, y - 2, fw_ + 8, lh + 2, TCH_IF(pair == 1, TCH_ENC), TCHE(ENC_SELECT, 255, TCHE_ONE | TCHE_TAP));
    TCH_AT(0, y - 1, AC_W, lh, TCH_IF(pair == 0, TCH_ENC), TCHE(ENC_PRESETS, 12, 0));
    TCH_AT(0, y + lh - 1, AC_W, lh, TCH_IF(pair == 0, TCH_ENC), TCHE(ENC_ALGORITHM, 12, 0));
    TCH_AT(0, y - 1, AC_W / 2, 2 * lh, TCH_IF(pair == 2, TCH_BTN), BTN_OCT_DOWN);
    TCH_AT(AC_W / 2, y - 1, AC_W / 2, 2 * lh, TCH_IF(pair == 2, TCH_BTN), BTN_OCT_UP);
    return y - 3;
}
static void dish_draw(void)
{
    int32_t cx = 120, cy = 122, i, a16 = (ds.a * 10430) >> 8, k;
    uint32_t tm = (uint32_t)ds.t;
    AC_SIDES();                                  /* (the wide picture: the dish's room, cleared to the edges) */
    gclear(th->bg);
    /* the dish: light on a tilted plate, dust riding it */
    for (i = 4; i >= 0; i--) {
        galpha(40 + i * 14);
        gellf(cx, cy, 30 + i * 13, (30 + i * 13) * 55 / 100, th->bands[(i + (int32_t)(tm / 700u)) % 5], 0);
    }
    galpha(256);
    garc(cx, cy, 84, 46, 0, 65536, th->rim, 0);
    for (i = 0; i < 70; i++) {
        int32_t rr = 20 + (int32_t)(ihash((uint32_t)i + 40u) * 62u >> 16), a = a16 * (90 - rr / 2) / 60 + (int32_t)ihash((uint32_t)i);
        galpha(120 + (int32_t)(ihash((uint32_t)i + 9u) >> 9));
        gp(cx + ((rr * icos(a)) >> 14), cy + ((rr * 55 / 100 * isin(a)) >> 14), th->caps[i % 5]);
    }
    galpha(256);
    gellf(cx, cy, 13, 8, th->bg, 0); garc(cx, cy, 13, 8, 0, 65536, th->pad, 0);
    for (i = 0; i < 16; i++) {                   /* sixteen marks round it, a bright one every beat */
        int32_t a = i * 4096 - 16384, x = cx + ((98 * icos(a)) >> 14), y = cy + ((54 * isin(a)) >> 14);
        if (i & 3) gp(x, y, th->mute); else grect(x - 1, y - 1, 3, 3, th->text);
    }
    {   /* where the dish is in its turn */
        int32_t a = a16 - 16384, x = cx + ((98 * icos(a)) >> 14), y = cy + ((54 * isin(a)) >> 14);
        galpha(90); gdisc(x, y, 7, th->pad); galpha(256); gdisc(x, y, 3, th->pad);
    }
    if (ds.stage >= DS_WAIT) {                   /* the notes played, as stars: when by the angle, how high by the distance */
        int32_t n = ds.n;
        uint32_t s32 = ((tr_now_q8() >> 8) / TICKS_STEP) % 32u;
        for (k = 0; k < n; k++) {
            int32_t key = (int32_t)tk_key(ds.ev[k]), st = (int32_t)tk_step(ds.ev[k]), a = st * 2048 * 2 - 16384, rr = 24 + key * 2;
            int32_t x = cx + ((rr * icos(a)) >> 14), y = cy + ((rr * 55 / 100 * isin(a)) >> 14), ln = (int32_t)tk_len(ds.ev[k]), j;
            int hit;
            if (ds.stage == DS_REC && ds_hk_ev[key] == (uint8_t)(k + 1)) ln = (int32_t)ds_hk_steps((uint32_t)key, tr_now_q8());
            hit = ds.stage == DS_REVIEW && (ln ? ((int32_t)s32 - st + 32) % 32 < ln : (uint32_t)st == s32);
            for (j = 1; j <= 2 * ln; j++) {      /* a held note: a trail round the dish, as far as it was held */
                int32_t b = a + j * 2048, tx = cx + ((rr * icos(b)) >> 14), ty = cy + ((rr * 55 / 100 * isin(b)) >> 14);
                galpha(hit ? 150 : 70); grect(tx - 1, ty - 1, 3, 3, th->caps[key % 5]);
                galpha(hit ? 240 : 150); gp(tx, ty, th->text);
            }
            galpha(80); gdisc(x, y, hit ? 6 : 3, th->caps[key % 5]); galpha(256);
            grect(x - 1, y - 1, hit ? 3 : 2, hit ? 3 : 2, th->text);
        }
    }
    if (ds.intro) { jk_intro_draw(tm); return; }
    /* (touch: stirring, the dish is the bottom row laid across it: a finger slid along it at the hand's speed; then the
       dish is the keys to play the song on, the top row over its middle, the bottom row under it) */
    TCH_AT(0, cy - 72, AC_W, 144, TCH_IF(ds.stage == DS_STIR, TCH_KEYS), TCHKS(0, 0, 0));
    TCH_AT(18, cy - 50, 204, 50, TCH_IF(ds.stage != DS_STIR && ds.stage != DS_LOCKED, TCH_KEYS), TCHKS(1, 0, 0));
    TCH_AT(18, cy, 204, 54, TCH_IF(ds.stage != DS_STIR && ds.stage != DS_LOCKED, TCH_KEYS), TCHKS(0, 0, 0));
    if (ds.stage != DS_STIR) {                   /* the four effects: a column of pips each, beside the dish */
        for (k = 0; k < 4; k++) {
            int32_t x = k < 2 ? 3 : 227, y0 = (k & 1) ? 128 : 76, j;
            char nb[2] = {(char)('1' + k), 0};
            col_t c = th->caps[(k + 1) % 5];
            uint32_t val = jk_page ? (k == TAKE_EL ? (uint32_t)jk_shimmer() : take_fx[k]) : take_q[take_snd % TAKE_SND_N][k];   /* (the page SELECT is on) */
            if (!jk_page) c = th->caps[(k + 3) % 5];
            gtext(x + 2, y0, nb, ds.fx_t > 0 && ds.fx_k == (jk_page ? k : 8 + k) ? th->text : c, 1);
            TCH_AT(x - 3, y0 - 3, 16, 14 + TAKE_FX_MAX * 5, TCH_ENC, TCHE(ENC_KNOB1 + k, 6, TCHE_V));   /* (touch: its column dragged up or down) */
            for (j = 0; j < TAKE_FX_MAX; j++) {
                galpha(j < (int32_t)val ? 256 : 70);
                grect(x, y0 + 9 + (TAKE_FX_MAX - 1 - j) * 5, 10, 4, j < (int32_t)val ? c : th->mute);
            }
            galpha(256);
        }
        uint32_t stp = (tr_now_q8() >> 8) / TICKS_STEP;
        int counting = ds.stage == DS_COUNT && ds.start_step > stp && ds.start_step - stp <= 16u;   /* (the count's number is there) */
        if (ds.oct_t > 0 && !ds.pop && !counting) {   /* the keys' octave, just changed */
            char b[8] = "OCT 0";
            if (ds.oct) { b[4] = ds.oct > 0 ? '+' : '-'; b[5] = (char)('0' + iabs(ds.oct)); b[6] = 0; }
            galpha(imin(256, ds.oct_t));
            grect(60, cy - 6 - 3 * ts(2, 3), 120, 5 * ts(2, 3) + 12, th->bg);
            gfit(120, cy - 3 * ts(2, 3), 116, b, ds.oct ? th->caps[0] : th->text, ts(2, 3));
            galpha(256);
        }
        if (ds.fx_t > 0 && !ds.pop) {            /* the one just turned: its name, and how much */
            uint32_t fk = ds.fx_k, sn = take_snd % TAKE_SND_N;   /* (the SOUND, ALGORITHM's, and SELECT's page: a name alone) */
            char b[40]; const char *p = fk < 4u ? TR(T_FX_NAME1 + fk) : fk == 4u ? TK_SND_NAME[sn] : fk == 6u ? TR(T_JK_VOL)
                                         : fk == 7u ? TR(jk_page ? T_JK_PGF : T_JK_PGQ) : fk >= 12u ? TR(fk == 12u ? T_JK_UNDO : T_JK_REDO) : TK_Q[sn].n[(fk - 8u) & 3u];
            int32_t n = 0, val = fk == TAKE_EL ? jk_shimmer() : fk < 4u ? take_fx[fk] : fk == 6u ? take_vol : fk >= 8u && fk < 12u ? take_q[sn][(fk - 8u) & 3u] : -1;
            while (*p && n < 34) b[n++] = *p++;
            if (val >= 0) { b[n++] = ' '; b[n++] = (char)('0' + val); }
            b[n] = 0;
            galpha(imin(256, ds.fx_t));
            grect(30, cy - 6 - 3 * ts(2, 3), 180, 5 * ts(2, 3) + 12, th->bg);
            gfit(120, cy - 3 * ts(2, 3), 176, b, th->caps[(ds.fx_k + 1) % 5], ts(2, 3));
            galpha(256);
        }
    }
    {   /* the words: a heading at the top, what to do at the foot */
        int32_t st = ts(2, 4), a = ts(1, 3), top = 6 + 2 * st, used, hint = imax(1, ts(1, 2) - 1), fy;
        if (ds.stage == DS_STIR) {
            int32_t in_ = imin(256, ds.stir_t * 256 / 400);   /* (out of the welcome: the words come up) */
            galpha(in_);
            used = gfit(120, top, 232, TR(T_DISH1), th->text, st);
            galpha(256);
            if (ds.tip_a > 0) {                  /* on a dark glass, so the dish's turning dot never runs through a letter */
                int32_t ty = top + 5 * used + 4, th_ = gblock_h(232, TR(T_DISH2), a), bw = th_ > TLH(a) ? 236 : gtextw(TR(T_DISH2), a) + 14;
                int32_t al = in_ * ds.tip_a / 256;
                galpha(al * 228 / 256);                 /* (dark, the dish just showing through) */
                grect(120 - bw / 2 + 1, ty - 2, bw - 2, th_ + 3, th->bg); grect(120 - bw / 2, ty - 1, bw, th_ + 1, th->bg);
                galpha(al);
                gblock(4, ty, 232, TR(T_DISH2), th->mute, a, 1);
                galpha(256);
            }
            if (ds.bpm <= 20) {
                fy = 238;
                if (ds.demo_t > 0) { jk_demo_draw(tm); fy = jk_demo_top() - 2; }
            } else {                             /* spinning: its BPM large on the dish, eight pips for the steady beats, and
                                                    at the foot: let go and it keeps that speed */
                char b[4]; int32_t v = imin(ds.bpm, 999), n = 0, ok = ds.bpm > 55 && ds.bpm < 165;
                if (v >= 100) b[n++] = (char)('0' + v / 100);
                b[n++] = (char)('0' + v / 10 % 10); b[n++] = (char)('0' + v % 10); b[n] = 0;
                galpha(200); gellf(cx, cy + 4, 64, 40, th->bg, 0); galpha(256);
                gtextc(120, cy - 22, b, ok ? th->text : th->mute, 6);
                gtextc(120, cy + 13, "BPM", ok ? th->pad : th->mute, 2);
                for (k = 0; k < 8; k++) {
                    int32_t x = 120 - 49 + k * 14, on = k < ds.steady;
                    if (on) gdisc(x, cy + 32, 4, th->pad); else gcirc(x, cy + 32, 4, th->mute);
                }
                fy = gfoot(238, TR(T_DISH_LET), th->pad, th->bg, a);
            }
            if (ds.msg_t > 0) gfoot(fy - 2, TR(ds.msg), th->caps[0], th->bg, ts(2, 4));
        } else if (ds.stage == DS_LOCKED) {
            gblock(4, 6, 232, TR(T_DISH_LOCK), th->text, st, 1);
        } else if (ds.stage == DS_WAIT) {
            gamul(jk_fade_in());                 /* (2026-12-01, Ben: the words fade in as they first appear) */
            gfit(120, top, 232, TR(T_TAKE1), th->text, st);
            fy = gfoot(238, TR(ds.few ? T_TAKE_FEW : T_TAKE_REC), ds.few ? th->caps[0] : th->pad, th->bg, a);
            TCH_AT(0, fy - 2, AC_W, 240 - fy, TCH_BTN, BTN_REC);   /* (touch: each line at the foot, its button) */
            if (dish_can_dub()) fy = gfoot(fy - 2, TR(T_TAKE_DUB), th->caps[2], th->bg, hint);
            TCH_AT(0, fy - 2, AC_W, gblock_h(232, TR(T_TAKE_DUB), hint) + 2, TCH_IF(dish_can_dub(), TCH_BTN), BTN_EDIT);
            fy = jk_help(fy - 2, hint);          /* (ALGORITHM, PRESETS and SELECT: two lines, 2026-12-01) */
            gamul(256);
            dish_bars_at(fy, tm);
        } else if (ds.stage == DS_COUNT) {
            uint32_t step = (tr_now_q8() >> 8) / TICKS_STEP;
            gfit(120, top, 232, TR(ds.dub ? T_TAKE_DUBBING : T_TAKE_READY), th->text, st);
            if (ds.start_step > step && ds.start_step - step <= 16u) {
                char num[2] = {(char)('0' + (ds.start_step - step + 3u) / 4u), 0};
                gtextc(120, cy - 12, num, th->pad, 5);
            }
            dish_bars(DB_Y, DB_H, tm);
        } else if (ds.stage == DS_REC) {
            int id = ds.dub ? T_TAKE_DUBBING : T_TAKE_RECING;
            used = gfit(128, top, 208, TR(id), HEXC(0xff453a), st);
            if ((tm / 400u) & 1u || ds.dub) gdisc(128 - gtextw(TR(id), used) / 2 - 4 - 3 * used, top + 5 * used / 2, 2 * used, HEXC(0xff453a));
            dish_bars(DB_Y, DB_H, tm);
        } else {
            gamul(jk_fade_in());
            gfit(120, top, 232, TR(T_SONG_JUKE), th->text, st);   /* (the song just recorded: kept, it is YOUR SONG) */
            fy = gfoot(238, TR(T_TAKE_KEEP), th->pad, th->bg, a);
            TCH_AT(0, fy - 2, AC_W / 2, 240 - fy, TCH_BTN, BTN_PLAY);   /* (touch: "PLAY: KEEP" at the left, "REC: AGAIN" at the right) */
            TCH_AT(AC_W / 2, fy - 2, AC_W / 2, 240 - fy, TCH_BTN, BTN_REC);
            fy = jk_help(fy - 2, hint);          /* (EDIT: ADD A PART took turns here with the knobs' lines: now EDIT's light says it) */
            gamul(256);
            dish_bars_at(fy, tm);
        }
        if (ds.stage != DS_STIR && ds.msg_t > 0) gfoot(DB_Y - 14, TR(ds.msg), th->caps[0], th->bg, hint);
        if (ds.pop) {                            /* "RECORDED!": large, dropping in, bobbing, then up and away; twinkles */
            for (k = 0; k < 10; k++) {
                int32_t x = 20 + (int32_t)(ihash((uint32_t)k + 400u) * 200u >> 16), y = 50 + (int32_t)(ihash((uint32_t)k + 500u) * 120u >> 16);
                int32_t p = 256 - iabs(ds.pop_t - 200 - k * 90) * 256 / 500;
                if (p <= 0) continue;
                galpha(p); jk_star(x, y, 1 + p / 70, th->caps[k % 5]); galpha(256);
            }
            jk_big(TR(ds.pop), cy - 4, ds.pop_t, 0, 1500, 0, tm);
        }
    }
    if (ks_up()) ks_draw();                      /* KEEP AS A SONG, over it all */
}
