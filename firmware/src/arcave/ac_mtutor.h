/* SPDX-License-Identifier: GPL-3.0-only */
/* HOME in a machine: how it is played, shown the way the course's controls are (ac_tutor.h). A loop of short steps,
 * each a little scene of the machine over a line drawing of the FM-1, the hands doing what the step says, and on the
 * FM-1's own screen the same scene, very small. The words are the machine's own help lines, one to a step, so every
 * language has them.
 *   CRYSTAL ROAD  (since stage M4, its own lesson in its slot: firmware/machines/road.c, MM_API 3, the same steps
 *                 as they were here; the page is this file's, below: a loaded machine's lesson)
 *   JUICE WORKS   keys under a tap: a glass; KNOB 1: pour; to the ticket's line; the same keys: serve; hold and press
 *                 under another tap: the glass moves
 *   NIGHT BLOOM   (since stage M2, its own lesson in its slot: firmware/machines/bloom.c, MM_API 3; the page is this
 *                 file's still, below: a loaded machine's lesson)
 * Each step is shown, then waits for the player to do it (ac_tutor.h: WATCH, YOUR TURN, DONE), or is only shown (info):
 *   JUICE WORKS   a key under tap 1: a glass; KNOB 1 pours it to the ticket's line, then closes; the same keys serve;
 *                 hold one and press under tap 2: it moves
 * HOME again returns; REC goes back to the Arcave. */

#define MT_MAXS 4
/* each machine's steps: how long each demo lasts, its words (a text and its line; line 9: all its lines) and, taking
 * turns with them, a second (text2, 0: none; it changes every few seconds); info: the steps only shown, a bit each.
 * By mc.which: 0 was CRYSTAL ROAD's, its own since stage M4 (firmware/machines/road.c) */
typedef struct { uint8_t n, info; uint16_t ms[MT_MAXS]; int16_t text[MT_MAXS]; uint8_t line[MT_MAXS]; int16_t text2[MT_MAXS]; uint8_t line2[MT_MAXS]; } mt_def_t;
static const mt_def_t MT_DEF[2] = {
    {0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},   /* (CRYSTAL ROAD: a loaded machine's lesson now) */
    {4, 0, {4800, 7200, 4800, 7600}, {T_TABLE_2, T_TABLE_1, T_TABLE_2, T_TABLE_2}, {0, 0, 1, 2}, {0, T_TABLE_3, 0, 0}, {0, 0, 0, 0}},
};
static int32_t mj_tkdx;                          /* JUICE WORKS: the ticket, still sliding in from the front (px to the right) */
static const uint8_t MJ_OLD[4] = {0, 1, 3, 4};   /* JUICE WORKS: each step's scene (the second pours to the ticket's line) */
/* each step's demo lasts ms; how many times slower than its scene's own timings it plays (JUICE WORKS has the most to read) */
static const uint8_t MT_SLOW[2] = {1, 2};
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

static void mt_tank(int32_t x, int k, int valve)
{
    col_t c = JW_COL[k];
    char nm[2] = {(char)('1' + k), 0};
    int32_t i;
    galpha(60); gdisc(x, 12, 16, c); galpha(256);
    gellf(x, 14, 13, 10, th->bg, 1); grect(x - 13, 14, 27, 6, th->bg);
    galpha(190); gellf(x, 14, 11, 8, c, 1); grect(x - 11, 14, 23, 4, c); galpha(256);
    garc(x, 14, 13, 10, 32768, 65536, th->text, 0); gline(x - 13, 14, x - 13, 20, th->text); gline(x + 13, 14, x + 13, 20, th->text); ghl(x - 13, x + 14, 20, th->text);
    gtextc(x + 1, 9, nm, th->bg, 1);
    grect(x - 2, 21, 5, 5, th->panel); gbox(x - 2, 21, 5, 5, th->text);
    for (i = 0; i < 3; i++) grect(x + 6 + i * 4, 22, 2, 4, i < valve ? c : th->mute);
}
/* JUICE WORKS at your turn */
#define MJ_HAS tp.v[0]                           /* a glass under tap 1, and ms since it came */
#define MJ_POP tp.v[1]
#define MJ_FILL tp.v[2]                          /* what is in it (Q8 parts), tap 1's valve (0..3) */
#define MJ_VALVE tp.v[3]
#define MJ_SERVE tp.v[4]                         /* ms since it was served, or moved (-1: not yet) */
#define MJ_MOVE tp.v[5]
#define MJ_TOL (Q8(1) / 3)                       /* the ticket's line: a little over or under is fine */
static uint32_t mt_zone_keys(int z) { uint32_t m = 0; int k; for (k = 0; k < AC_NKEY; k++) if (jw_zone(k) == z) m |= 1u << k; return m; }
static uint32_t mt_zone_bits(int z) { uint32_t m = 0; int k; for (k = 0; k < AC_NKEY; k++) if (jw_zone(k) == z) m |= 1u << mt_bit(k); return m; }
static void mt_juice_start(void)
{
    int32_t s = MJ_OLD[tp.step];                 /* (the steps by their scenes: 0 glass, 1 pour, 3 serve, 4 move) */
    MJ_HAS = s > 0; MJ_POP = 1000; MJ_FILL = s == 3 ? Q8(3) : 0; MJ_VALVE = 0; MJ_SERVE = MJ_MOVE = -1;
    tp.goal = s == 1 ? 256 : 1;                  /* (pouring: the mark fills with the glass) */
}
static void mt_juice_live(int32_t dt)
{
    int32_t s = MJ_OLD[tp.step], k;
    uint32_t z0 = mt_zone_keys(0), z1 = mt_zone_keys(1);
    MJ_POP += dt;
    if (MJ_SERVE >= 0) MJ_SERVE += dt;
    if (MJ_MOVE >= 0) MJ_MOVE += dt;
    MJ_FILL = imin(Q8(JW_CAP), MJ_FILL + MJ_VALVE * dt * 256 / 2100);   /* the tap pours (a part in 0.7 s, wide open) */
    if (tp.phase != TP_TRY) return;
    if (in.kdown) {
        for (k = AC_NKEY - 1; k > 0 && !(in.kdown >> k & 1u); k--) ;
        tp.ev = 0; tp.evk = k;
        sfx(key_play(k) + 12, 0, 300, W_TRI, 2200, 4, 120);
    }
    if (in.enc[ENC_KNOB1] && s == 1) {   /* KNOB 1: tap 1 opens and closes */
        int32_t v = iclamp(MJ_VALVE + in.enc[ENC_KNOB1], 0, 3);
        tp.kev = 0;
        if (v != MJ_VALVE) { MJ_VALVE = v; sfx(48 + v * 5, 0, 90, W_SQUARE, 1300, 1, 60); }
    }
    switch (s) {
    case 0:                                      /* a key under tap 1: a glass */
        if (in.kdown & z0) { MJ_HAS = 1; MJ_POP = 0; tp.prog = 1; sfx(90, 0, 160, W_SINE, 1800, 1, 160); }
        break;
    case 1:                                      /* KNOB 1 pours, to the ticket's line, and closes the tap */
        if (MJ_VALVE == 0 && MJ_FILL > Q8(3) + MJ_TOL) {   /* too much: a new glass (sour) */
            sfx(41, 0, 260, W_SAW, 2400, 2, 20); MJ_FILL = 0; MJ_POP = 0;
        }
        tp.prog = MJ_VALVE == 0 && iabs(MJ_FILL - Q8(3)) <= MJ_TOL ? 256 : imin(255, MJ_FILL * 255 / Q8(3));
        break;
    case 3:                                      /* the same keys again: served */
        if ((in.kdown & z0) && MJ_SERVE < 0) { MJ_SERVE = 0; tp.prog = 1; snd_chime(1); }
        break;
    default:                                     /* hold a key under tap 1 and press under tap 2: it moves */
        if ((in.kdown & z1) && (in.keys & z0) && MJ_MOVE < 0) { MJ_MOVE = 0; tp.prog = 1; sfx(90, 0, 160, W_SINE, 1800, 1, 160); }
    }
}
static int mt_juice(int32_t step, int32_t u, uint32_t tm, mt_act_t *act, uint32_t *lit, int *blit, int *bdown)
{
    static const int32_t BX[2] = {84, 156};
    int32_t floor = 76, n = 0, k, valve = 0, gx = BX[0], has = 1, gy = floor, galp = 256;
    jw_glass_t g, tk;
    (void)blit; (void)bdown;
    g.n = 0; tk.n = 1; tk.c[0] = 0; tk.v[0] = Q8(3);
    /* the glass: none, then one; filling; full to the ticket's line; served; a new one moved over */
    if (step == 0) has = u >= 700;
    else if (step == 1) {
        valve = u < 300 ? 0 : u < 450 ? 1 : u < 600 ? 2 : u < 2700 ? 3 : u < 2850 ? 2 : u < 3000 ? 1 : 0;
        if (u > 700) { g.n = 1; g.c[0] = 0; g.v[0] = Q8(3) * imin(2000, u - 700) / 2000; }
    } else if (step == 2) { g.n = 1; g.c[0] = 0; g.v[0] = Q8(3); }
    else if (step == 3) {
        g.n = 1; g.c[0] = 0; g.v[0] = Q8(3);
        if (u >= 700) { int32_t q = imin(500, u - 700); gy = floor - q * 40 / 500; galp = 256 - q * 256 / 500; }
    } else {
        has = u >= 200;
        if (u >= 1500) gx = BX[0] + (BX[1] - BX[0]) * mt_ramp(u, 1500, 1900) / 256;
    }
    if (mt_lv) {                                 /* your turn: the player's glass */
        int32_t q;
        has = MJ_HAS; valve = MJ_VALVE; g.n = MJ_FILL > 0; g.c[0] = 0; g.v[0] = MJ_FILL; gy = floor; galp = 256; gx = BX[0];
        if (step == 3 && MJ_SERVE >= 0) { q = imin(500, MJ_SERVE); gy = floor - q * 40 / 500; galp = 256 - q * 256 / 500; }
        if (step == 4 && MJ_MOVE >= 0) gx = BX[0] + (BX[1] - BX[0]) * mt_ramp(MJ_MOVE, 0, 400) / 256;
        u = step == 3 ? (MJ_SERVE >= 0 ? 700 + MJ_SERVE : 0) : 1000;   /* (the ticket, GOOD: as the demo's, from the serve) */
    }
    ghl(0, 240, 3, th->rim); SIDE_RECT(3, 1, th->rim);
    for (k = 0; k < 2; k++) { grect(BX[k] - 1, 3, 3, 3, th->rim); mt_tank(BX[k], k, k == 0 ? valve : 0); }
    if (valve) {                                 /* the stream, down to the glass */
        int32_t top = floor - 1 - (has ? jw_total(&g) * JW_UPX / 256 : 0), y;
        for (y = 26; y < top; y += 4) grect(BX[0] - (valve + 1) / 2 + ((tsin(tm, 90, y * 900) > 9000) ? 1 : 0), y, valve + 1, imin(4, top - y), JW_COL[0]);
    }
    ghl(0, 240, floor + 1, th->rim); SIDE_RECT(floor + 1, 1, th->rim);
    for (k = 0; k < 2; k++) if (!(has && iabs(gx - BX[k]) < 4)) { galpha(70); gbox(BX[k] - 9, floor - 3, 19, 3, th->mute); galpha(256); }
    if (has) {
        int32_t pop = mt_lv ? mt_ramp(MJ_POP, 0, 200) : step == 0 ? mt_ramp(u, 700, 900) : step == 4 ? mt_ramp(u, 200, 400) : 256;
        galpha(galp * pop / 256); jw_glass_draw(gx, gy, 8, &g, step == 2 ? th->pad : th->text); galpha(256);
    }
    if (step < 3 || (step == 3 && u < 1200)) {   /* the ticket: three parts of the pink */
        int32_t tx = 214 + mj_tkdx, hl = (step == 1 || step == 2) && ipulse(tm, 700) > 128;
        galpha(step == 3 ? 256 - imin(256, imax(0, u - 700) * 256 / 500) : 256);
        gline(tx, 3, tx, 10, th->mute);
        grect(tx - 11, 10, 23, 58, th->panel); gbox(tx - 11, 10, 23, 58, hl ? th->pad : th->text);
        jw_glass_draw(tx, 62, 8, &tk, th->text);   /* (the same glass as the one being filled) */
        galpha(256);
        if (step == 1 || step == 2) {            /* the glass and the ticket: the same line */
            int32_t ly = floor - 1 - 3 * JW_UPX, ty = 61 - 3 * JW_UPX, x;
            for (x = gx + 11; x < tx - 13; x += 4) gp(x, ly + (ty - ly) * (x - gx - 11) / (tx - 24 - gx), th->pad);
        }
    }
    if (step == 3 && u >= 700 && u < 1700) { galpha(256 - imax(0, u - 1300) * 256 / 400); gfit(120, 44 - (u - 700) / 60, 120, TR(T_GOOD), th->pad, 2); galpha(256); }
    if (mt_lv) {                                 /* your turn: no hands; the keys under tap 1 lit (and tap 2's while one is held) */
        *lit = mt_zone_bits(0) | (step == 4 && (in.keys & mt_zone_keys(0)) ? mt_zone_bits(1) : 0u);
        mt_hl = step == 1 ? 1u << MK_K1 : 0u;
        return 0;
    }
    /* the hands: the left thumb under tap 1 (keys 0-3); the right hand on KNOB 1; at the end the right thumb under tap 2 */
    act[n].kind = MTA_THUMB; act[n].a = 2; act[n].side = -1;
    act[n].f = step == 0 ? tu_press(u - 700) : step == 3 ? tu_press(u - 700) : step == 4 ? (u < 600 ? tu_press(u - 600) : u < 2600 ? 256 : tu_press(u - 2600 + 150)) : 0;
    act[n].sl = step == 0 ? mt_in(u) : step == 4 ? mt_out(u, MT_DEF[1].ms[3] / MT_SLOW[1]) : 0; n++;
    if (step == 0) mt_press(2, u, 700);
    if (step == 3) mt_press(2, u, 700);
    if (step == 4 && u >= 600 && u < 2600) mt_age[2] = 100;
    if (step >= 1 && step <= 3) {
        act[n].kind = MTA_PINCH; act[n].a = MK_K1; act[n].side = 1; act[n].f = step == 1 && ((u > 300 && u < 650) || (u > 2700 && u < 3050));
        act[n].sl = step == 1 ? mt_in(u) : step == 3 ? mt_out(u, MT_DEF[1].ms[2] / MT_SLOW[1]) : 0; n++;
    }
    if (step == 4) {
        act[n].kind = MTA_THUMB; act[n].a = 5; act[n].side = 1; act[n].f = tu_press(u - 1500); act[n].sl = imax(mt_in(u - 700), mt_out(u, MT_DEF[1].ms[3] / MT_SLOW[1])); n++;
        mt_press(5, u, 1500);
    }
    *lit = step == 4 && u >= 600 ? 0xFFu : 0x0Fu;
    return (int)n;
}

/* (NIGHT BLOOM's scene is its own since stage M2: firmware/machines/bloom.c, les_scene) */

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
static int32_t mt_watch_ms(int w)
{
    const mm_tutor_t *T = mt_lt();
    if (T) return T->ms[tp.step] ? T->ms[tp.step] : T->watch ? T->watch(mm_ls(), &mb.c, &MM_HOST) : 0;
    return MT_DEF[w].ms[tp.step];
}
/* ---------------------------------------------------------------- JUICE WORKS' opening: where the tickets come from.
 * Before its lesson, the front of the shop, the whole screen: a rock comes to the counter, a drink in a speech bubble
 * (the very drink of the lesson's ticket). Rock, the barista in a paper hat, presses the button on the till; the order
 * comes out of it as a ticket, onto the line, and the ticket slides along it through the hatch to the back room. The
 * front slides away: the back room is the lesson's scene, the ticket coming on along its line from the left (the way
 * it went out) to hang where the game hangs them, and a voice from off the screen says DELIVER THIS ORDER!. Then the lesson, as ever. PLAY skips it. */
#define MJO_B 5500                               /* the back room */
#define MJO_END 8800
static int32_t mj_op = MJO_END;                  /* how far into the opening (MJO_END: done, or not JUICE WORKS) */
static void mjo_tick(int32_t dt)
{
    int32_t p = mj_op;
    if (BDOWN(BTN_PLAY)) { mj_op = MJO_END; snd_ui(79); }
    else mj_op += dt;
#define MJO_AT(ms) (p < (ms) && mj_op >= (ms))
    if (MJO_AT(2900)) { sfx(84, 0, 60, W_SQUARE, 1300, 1, 0); sfx(91, 60, 90, W_SQUARE, 1300, 1, 0); }   /* the till's button */
    if (MJO_AT(3700)) { sfx(79, 0, 120, W_SQUARE, 1400, 2, 120); sfx(86, 90, 200, W_SQUARE, 1400, 2, 120); }   /* a bell: an order */
    if (MJO_AT(4200)) sfx(96, 0, 500, W_NOISE, 300, 40, 60);   /* along the line */
    if (MJO_AT(6100)) { sfx(67, 0, 90, W_TRI, 2000, 2, 80); sfx(72, 100, 90, W_TRI, 2000, 2, 80); sfx(76, 200, 160, W_TRI, 2000, 2, 80); }   /* the voice */
#undef MJO_AT
    if (mj_op >= MJO_END) { tp_go(0); tp.pt = 300; tp.prev = 299; return; }   /* (the lesson's first demo, from where the back room left it) */
    tp.pt = 300; tp.prev = 299;                  /* (the back room holds the first step's start) */
    led_breathe_want |= 1u << BTN_REC; led_play_breathe = 1;
}
/* the front of the shop at mj_op, moved ox to the side */
static void mjo_front(int32_t ox, uint32_t tm)
{
    int32_t t = mj_op, k, cx, bx = 60 + ox, by = 120, hop = 0, rail = 22, tkx, tky, ba;
    jw_glass_t g;
    g.n = 1; g.c[0] = 0; g.v[0] = Q8(3);
    grect(0, 0, AC_W, AC_H, th->bg);
    for (k = 0; k < 8; k++) { galpha(24); gdisc(ox + 15 + k * 31, 40 + (k * 37) % 70, 3 + k % 3, JW_COL[k % 4]); }   /* the wall */
    galpha(256);
    gtext(ox + 6, 6, "JUICE WORKS", th->caps[2], 1);
    ghl(ox + 96, ox + 240, rail, th->rim); ghl(ox + 96, ox + 240, rail + 1, th->mute);   /* the line, to the hatch */
    grect(ox + 222, rail - 8, 18, 92, th->panel); gbox(ox + 222, rail - 8, 19, 92, th->rim);   /* the hatch to the back room */
    galpha(90); gtext(ox + 226, rail + 30, "\xE2\x99\xAA", th->mute, 1); galpha(256);
    /* Rock, the barista, behind the counter: a paper hat; a hop onto the till's button */
    if (t >= 2500 && t < 3000) hop = isin(iclamp((t - 2500) * 256 / 500, 0, 256) * 128) * 12 >> 14;
    prock_draw(bx, by - hop, 860, 0, (tm % 3100u) < 150u ? 30 : 256);
    {
        int32_t hy = by - hop - 36, xy[8];      /* (the brim down in the moss, the hat on the hair) */
        xy[0] = bx - 20; xy[1] = hy + 3; xy[2] = bx + 20; xy[3] = hy + 3; xy[4] = bx + 13; xy[5] = hy - 12; xy[6] = bx - 13; xy[7] = hy - 12;
        gpoly(xy, 4, th->text); ghl(bx - 20, bx + 21, hy + 2, th->caps[2]); ghl(bx - 20, bx + 21, hy + 1, th->caps[2]); ghl(bx - 20, bx + 21, hy, th->caps[2]);
    }
    /* the counter, the till on it: its screen lights as the button goes down, with the drink on it */
    grect(0, 150, AC_W, 90, th->panel); ghl(0, 240, 150, th->rim); ghl(0, 240, 152, th->mute);
    SIDE_RECT(150, 90, th->panel); SIDE_RECT(150, 1, th->rim); SIDE_RECT(152, 1, th->mute);   /* (the counter on to the edges) */
    cx = 124 + ox;
    grect(cx - 18, 116, 37, 26, th->bg); gbox(cx - 18, 116, 37, 26, th->text); grect(cx - 3, 142, 7, 8, th->rim);
    ba = t >= 2900 && t < 4200 ? 256 : 0;
    if (ba) { galpha(120); grect(cx - 16, 118, 33, 22, th->caps[2]); galpha(256); grect(cx - 5, 122, 11, 3, JW_COL[0]); grect(cx - 5, 127, 11, 3, JW_COL[0]); grect(cx - 5, 132, 11, 3, JW_COL[0]); }
    gdisc(cx - 34, 146, 4, t >= 2900 && t < 3200 ? th->pad : th->caps[0]); gcirc(cx - 34, 146, 4, th->text);   /* the button */
    if (t >= 2900 && t < 3200) { galpha(256 - (t - 2900) * 256 / 300); gcirc(cx - 34, 146, 7 + (t - 2900) / 40, th->pad); galpha(256); }
    /* the ticket: up out of the till, onto the line, along it and through the hatch */
    if (t >= 3200 && t < 5000) {                 /* (through the hatch by 5000: gone) */
        int32_t f = iclamp((t - 3200) * 256 / 500, 0, 256), s = iclamp((t - 4200) * 256 / 800, 0, 256);
        tkx = cx + (262 - 124) * ease8(s) / 256; tky = 112 - (112 - 80) * ease8(f) / 256;
        galpha(imin(256, f * 2));
        gline(tkx, rail, tkx, tky - 58, th->mute);
        grect(tkx - 11, tky - 58, 23, 58, th->panel); gbox(tkx - 11, tky - 58, 23, 58, th->text);
        jw_glass_draw(tkx, tky - 6, 8, &g, th->text);
        galpha(256);
        grect(ox + 222, rail - 8, 18, 92, th->panel); gbox(ox + 222, rail - 8, 19, 92, th->rim);   /* (it goes in behind the hatch's frame) */
        if (tkx > ox + 222) { galpha(90); grect(ox + 223, rail - 7, 17, 90, th->bg); galpha(256); }
    }
    /* the one who orders, in front of the counter, and the drink wanted, in a bubble (it goes once the till has it) */
    {
        int32_t in = iclamp(t * 256 / 900, 0, 256), x = ox + 184 + (110 * (256 - ease8(in)) >> 8), y = 204, hp = 0;
        if (t >= 3700 && t < 4100) hp = isin((t - 3700) * 256 / 400 * 128) * 8 >> 14;   /* pleased */
        rock_draw(x, y - hp, 1000, (256 - in) * 90, (tm % 2700u) < 150u ? 30 : 256, th->caps[4], th->text, 1, th->moss, th->eye, th->pupil);
        if (t >= 900 && t < 3600) {
            int32_t a = imin(256, (t - 900) * 256 / 250), bx0 = x - 26, by0 = 58, xy[6];
            if (t > 3200) a = (3600 - t) * 256 / 400;
            galpha(a);
            (void)bx0;
            xy[0] = x - 12; xy[1] = by0 + 50; xy[2] = x + 4; xy[3] = by0 + 56; xy[4] = x - 4; xy[5] = y - 48; gpoly(xy, 3, th->text);   /* a speech bubble */
            gellf(x, by0 + 30, 36, 34, th->text, 0); gellf(x, by0 + 30, 34, 32, th->bg, 0);
            xy[0] = x - 9; xy[1] = by0 + 52; xy[2] = x + 2; xy[3] = by0 + 56; xy[4] = x - 4; xy[5] = y - 52; gpoly(xy, 3, th->bg);
            jw_glass_draw(x, by0 + 50, 8, &g, th->text);
            galpha(256);
        }
    }
}
/* the back room (the lesson's scene, held at its start): the ticket in on its line, and the voice */
static void mjo_back(uint32_t tm)
{
    int32_t t = mj_op - MJO_B - 600;
    if (t > 0) say_box(TR(T_JT_DELIVER), 108, imin(256, t * 256 / 200), tm);
}
static void mtutor_open(void)
{
    const mm_tutor_t *T = mt_lt();
    mj_op = mc.which == 1 ? 0 : MJO_END;
    if (!T) return;
    { uint8_t *p = mm_ls(); uint32_t k; for (k = 0; k < T->state; k++) p[k] = 0; }   /* (a loaded machine's: its RAM zero, then its open) */
    mm_fill(0);
    if (T->open) T->open(mm_ls(), &mb.c, &MM_HOST);
}
static void mtutor_close(void) { les_song_off(); }   /* (CRYSTAL ROAD's lesson song, if it was on: the tune back) */
static void mtutor_tick(int32_t dt)
{
    static void (*const START[2])(void) = {0, mt_juice_start};   /* (0: CRYSTAL ROAD's own since stage M4) */
    static void (*const LIVE[2])(int32_t) = {0, mt_juice_live};
    /* the demos' moments that sound: {step, ms, what} - 0 a low key, 1 a high key, 6 a knob's click, 3 a catch, 4 a
     * glass, 5 served */
    static const int16_t EV[2][8][3] = {
        {{-1, 0, 0}},
        {{0, 700, 4}, {2, 700, 5}, {3, 200, 4}, {3, 1500, 0}, {-1, 0, 0}},
    };
    int w = mc.which, k;
    const mm_tutor_t *T = mt_lt();
    if (T) {                                     /* a loaded machine's own (MM_API 3): its opening, the steps, its sounds */
        mm_fill(dt);
        led_breathe_want |= 1u << BTN_REC;
        if (T->opening && T->opening(mm_ls(), &mb.c, &MM_HOST, dt)) return;
        tp_run(dt, T->n, mt_watch_ms(w), (int)(T->info >> tp.step & 1u), mtl_start, mtl_live);
        if (T->tick) T->tick(mm_ls(), &mb.c, &MM_HOST, dt);
#ifdef DINGHY_HOST
        { static int16_t was = -1; int16_t now = (int16_t)(tp.step << 4 | tp.phase);
          if (now != was) { static const char *const PH[4] = {"WATCH", "YOUR TURN", "DONE", "END"};
              printf("%6u ms  machine lesson: step %d %s, %d of %d, done %x\n", fm1_ms, tp.step + 1, PH[tp.phase & 3], (int)tp.prog, (int)tp.goal, (unsigned)tp.done); was = now; } }
#endif
        return;
    }
    if (w == 1 && mj_op < MJO_END) { mjo_tick(dt); return; }   /* (JUICE WORKS: its opening first) */
    tp.idle_max = TP_IDLE_MS;
    tp_run(dt, MT_DEF[w].n, mt_watch_ms(w), (int)(MT_DEF[w].info >> tp.step & 1u), START[w], LIVE[w]);
    led_breathe_want |= 1u << BTN_REC;
    if (tp.phase != TP_WATCH) return;
    for (k = 0; k < 8 && EV[w][k][0] >= 0; k++) {
        if (EV[w][k][0] != tp.step || !TP_AT(EV[w][k][1] * MT_SLOW[w])) continue;
        switch (EV[w][k][2]) {
            case 0: sfx(key_play(4) + 12, 0, 500, W_TRI, 2800, 5, 180); break;
            case 1: sfx(key_play(23) + 12, 0, 500, W_TRI, 2800, 5, 180); break;
            case 6: snd_ui(79); break;
            case 4: sfx(90, 0, 160, W_SINE, 1800, 1, 160); break;
            default: snd_chime(1); break;
        }
    }
}
static void mtutor_draw(void)
{
    int w = mc.which, live = tp_live();
    int32_t step = tp.step, u, k, n = 0, a;
    uint32_t tm = (uint32_t)sh.t, lit = 0, rowmask = 0;
    int blit = -1, bdown = -1, nst;
    mt_act_t *act;
    mm_scene_t sc;
    const mm_tutor_t *T = mt_lt();
    col_t c = th->caps[(T ? mm_h()->cap : w * 2) % 5];
    const char *t1, *t2;
    act = sc.hand; nst = T ? T->n : MT_DEF[w].n;
    AC_SIDES(); SIDE_RECT(0, AC_H, th->bg);      /* (the wide picture: a page, plain to the edges; what the scene draws past
                                                    its edges shows there, as the road's mushrooms; the device stays in the middle) */
    if (tp.phase == TP_END) { tp_end_card(nst, c, tm); tp_foot(3, tm); return; }
    TCH_AT(0, 0, AC_W, AC_H, TCH_IF(!live, TCH_SWIPE), TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), 0));   /* (touch: while it is shown, a tap skips it, as PLAY) */
    mj_tkdx = 0;
    if (!T && w == 1 && mj_op < MJO_END) {       /* JUICE WORKS' opening: the front, sliding away to the back room */
        if (mj_op < MJO_B) {
            mjo_front(-240 * ease8(iclamp((mj_op - 5000) * 256 / 500, 0, 256)) / 256, tm);
            tp_foot(3, tm);
            return;
        }
        {   /* the ticket comes on through the hatch: in from the left, the way it went out of the front, along to its place */
            int32_t f = iclamp((mj_op - MJO_B) * 256 / 900, 0, 256);
            mj_tkdx = -250 * (256 - f) / 256 * (256 - f) / 256;
        }
    }
    mt_step_ms = T ? T->ms[step] : MT_DEF[w].ms[step];
    u = mt_step_ms ? tp.pt % mt_step_ms : tp.pt;
    for (k = 0; k < 27; k++) mt_age[k] = -1;
    mt_lv = live; mt_hl = 0;
    grect(0, 0, AC_W, AC_H, th->bg);
    gclip_y1 = TU_SCENE_H;
    if (T) {                                     /* a loaded machine's scene (MM_API 3): what it says, besides its picture */
        mm_fill(0);
        sc.u = u; sc.alt = (tp.pt / 3500) & 1; sc.lit = 0; sc.blit = sc.bdown = -1; sc.glow = 0; sc.n = 0;
        if (T->scene(mm_ls(), &mb.c, &MM_HOST, &sc)) { gclip_xall(); gclip_y0 = 0; gclip_y1 = AC_H; tp_foot(3, tm); return; }   /* (an opening, the whole page) */
        u = sc.u; lit = sc.lit; blit = sc.blit; bdown = sc.bdown; mt_hl = sc.glow; n = iclamp(sc.n, 0, 4);
        gclip_xall(); gclip_y0 = 0;
    } else n = mt_juice(MJ_OLD[step], u / MT_SLOW[1], tm, act, &lit, &blit, &bdown);
    if (live) {                                  /* your turn: no hands; the key the player pressed goes down */
        n = 0;
        if (tp.evk >= 0 && tp.ev < 420) mt_age[mt_bit((int)tp.evk)] = tp.ev;
    }
    gclip_y1 = AC_H;
    mt_mini(120);                                /* (before the overlay: the FM-1's own screen shows the game alone) */
    gclip_y1 = TU_SCENE_H; tp_overlay(40, c); gclip_y1 = AC_H;
    if (!live && u < 250) { galpha(256 - u * 256 / 250); grect(0, 0, AC_W, TU_SCENE_H, th->bg); SIDE_RECT(0, TU_SCENE_H, th->bg); galpha(256); }   /* each demo fades in */
    /* under the scene, a mark for each step (the machine is the one just left: the scene is all its own) */
    tp_pips(nst, TU_SCENE_H + 1, mt_watch_ms(w), c, tm);
    {   /* the step's line, under the scene, over the device; a second taking turns with it (a loaded machine says when: sc.alt) */
        char buf[120];
        int alt;
        const char *s;
        int32_t m = 0, ln, h;
        if (T) { t1 = mt_word(T->words[2 * step]); t2 = mt_word(T->words[2 * step + 1]); alt = t2 && sc.alt; }   /* (a loaded machine's: its own words) */
        else {
            t1 = TR(MT_DEF[w].text[step]); t2 = MT_DEF[w].text2[step] ? TR(MT_DEF[w].text2[step]) : 0;
            alt = t2 && (tp.pt / 3500) & 1;
        }
        s = alt ? t2 : t1; ln = T ? 9 : alt ? MT_DEF[w].line2[step] : MT_DEF[w].line[step];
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
    if (T) { if (T->over) T->over(mm_ls(), &mb.c, &MM_HOST); }
    else if (w == 1 && mj_op < MJO_END) mjo_back(tm);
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
