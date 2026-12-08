/* SPDX-License-Identifier: GPL-3.0-only */
/* HATS ON, the Arcave's idle (pitched 2026-12-03 on branch idle-pitch, docs/idle-proposals there; Ben 2026-12-04: in,
 * "only after 20 seconds of no input, and only in the Arcave"). In the cave, once no key, button, knob or touch has
 * come for IDL_WAIT and Rock stands still on a floor: the Hat notices (a double blink, "hm?"), floats over to wherever
 * Rock is, shrinking as he comes, and sits on his head as his hat (on top of whatever hat he wears). Rock is drawn upright
 * for him (only drawn: his own turn is kept). Then the two keep time with the song's own clock (tr_now_q8), one of three
 * ways, the next each visit: SWAY (lean together, a side a beat), HOP (the Hat hops on every beat, Rock squints as he
 * lands), TIP (the Hat tips himself on each bar's first beat, a note off his curl). No song: a slow sway, his eye half
 * shut. Anything pressed, turned or touched: the Hat springs up ("!", a boing) and floats home; the press does what it
 * always does (nothing here takes it).
 * Only the cave runs it (cave_tick calls idle_tick): never the roll, the music room, a machine, a menu or sheet (the
 * cave does not tick under them), UNDERSONG. Not while a box is up, the well, the door, DOUBLE JUMP's scene, the power
 * coming back, before the Hat has met Rock or while he has something to tell him (he calls from his post), and not
 * while idle_hold() is called (THE ATTIC: Rock in a lift basket or up there). It takes nothing from what else waits on
 * a quiet panel: its own clock, read from the input, never written to it.
 * Included from ac_cave.h (it uses cv, dlg, dj). */
#define IDL_WAIT 20000                           /* ms of no key, button, knob or touch before the Hat comes */
#ifndef IDL_TOUCH
#define IDL_TOUCH 0                              /* (a finger on the drawn screen: the browser build says, web/emu/web_host.c) */
#endif
enum { IDL_NONE, IDL_LOOK, IDL_FLY, IDL_SIT, IDL_UP, IDL_HOME };
#define IDL_LOOK_MS 900
#define IDL_UP_MS 260
#define IDL_SIT_S 62                             /* his size on Rock's head (Q8; 120 at home) */
#define IDL_EDGE 28                              /* off the screen by more than this, his flight starts (or ends) at its edge */
#define IDL_MUSIC (mus_mode != MUS_OFF)          /* a song on (the jukebox's, YOUR SONG, LIVE): its clock */
#define IDL_BEAT_Q8 (TICKS_STEP * 4u << 8)       /* a beat of the clock, ticks Q8 */
static struct {
    int32_t rot;                                 /* Rock's turn to upright (drawn only) */
    int16_t quiet, t, dur, x, y, s, x0, y0, s0, lean, squint;   /* world px; quiet: ms of nothing (held at IDL_WAIT) */
    uint8_t ph, n, move, beat, hold, tk;         /* n: visits (the next way of keeping time); beat: the last one heard;
                                                    hold: idle_hold() was called since the last tick; tk: ticked this frame */
} idl;
/* how high over Rock's middle the Hat's anchor sits, by the hat he wears (pf.eq[1]: none, SPROUT .. CROWN), measured
 * with every hat and face the shop sells (tests/idle_test.sh, IDLE_SEATS): bare-headed his brim comes 7 px down over
 * Rock's dome, as a hat is worn; on a hat (or the halo, or the headphones' band) it rests 2 px into its top */
static const int8_t IDL_TOP[11] = {9, 17, 24, 20, 17, 13, 19, 18, 17, 22, 16};
static int32_t idl_home_y(uint32_t tm) { return CV_GROUND - 22 + (tsin(tm, 16, 0) >> 12); }
static int32_t idl_tx(void) { return cv.x >> 8; }
static int32_t idl_ty(void) { return (cv.y >> 8) - IDL_TOP[pf.eq[1] < 11u ? pf.eq[1] : 0]; }
static int32_t idl_upright(void) { int32_t r = cv.th & 0xFFFF; return r > 32768 ? 65536 - r : -r; }
/* (THE ATTIC, ac_attic.h: call it every frame Rock is in a lift basket or up there) no Hat: he goes home, the wait starts again */
static void idle_hold(void) { idl.hold = 1; }
/* where the Hat's flight starts or ends when his post is far off the screen: at the screen's edge, so it reads */
static int32_t idl_cx(int32_t x) { int32_t c = cv.camx >> 8; return iclamp(x, c + vx0() - IDL_EDGE, c + vx1() + IDL_EDGE); }
static int32_t idl_cy(int32_t y) { int32_t c = cv.camy >> 8; return iclamp(y, c - IDL_EDGE, c + AC_H + IDL_EDGE); }
static void idl_go(int ph, int32_t dur)
{
    idl.ph = (uint8_t)ph; idl.t = 0; idl.dur = (int16_t)dur; idl.x0 = idl.x; idl.y0 = idl.y; idl.s0 = idl.s;
#ifdef DINGHY_HOST
    printf("%6u ms  idle: %s\n", fm1_ms, ph == IDL_LOOK ? "the Hat looks" : ph == IDL_FLY ? "the Hat sets off" : ph == IDL_SIT ? "hats on" :
           ph == IDL_UP ? "woken: the Hat springs up" : ph == IDL_HOME ? "the Hat goes home" : "the Hat is home");
#endif
}
#ifdef DINGHY_HOST
static void idle_seats(void);
#endif
/* every frame of the cave: the wait, the wake-up, the Hat's way there and back */
static void idle_tick(int32_t dt)
{
    int touched = in.keys || in.kdown || in.btn || in.bdown || IDL_TOUCH, e;
    int busy = idl.hold || dlg.on || cv.wl || cv.dive || cv.enter || dj.t || cv.power_t || !cv.met || (story >= 4 && pf_hat_due());
    uint32_t tm = (uint32_t)cv.t;
    for (e = 0; e < 7; e++) touched |= in.enc[e] != 0;   /* (each knob: two turned opposite ways are still turned) */
#ifdef DINGHY_HOST
    {   static int8_t off = -1;
        if (off < 0) { off = getenv("IDLE") && !strcmp(getenv("IDLE"), "0"); if (getenv("IDLE_SEATS")) idle_seats(); }
        if (off) return;                          /* (tests about something else: IDLE=0, no Hat comes) */
    }
#endif
    if (cv.t <= dt) {                            /* (into the cave: he is at his post, the wait from nothing; the whole struct
                                                    cleared through its address, which keeps it one 32-byte block in RAM) */
        uint8_t *p = (uint8_t *)&idl, n = idl.n;
        uint32_t i;
        for (i = 0; i < sizeof idl; i++) p[i] = 0;
        idl.n = n;
    }
    idl.hold = 0; idl.tk = 1;
    idl.t = (int16_t)imin(idl.t + dt, 30000);
    if (idl.squint > 0) idl.squint = (int16_t)(idl.squint - dt);
    if (touched || busy) {
        idl.quiet = 0;
        if (idl.ph == IDL_LOOK) idl_go(IDL_NONE, 0);
        else if (idl.ph == IDL_FLY || idl.ph == IDL_SIT) {   /* woken: up off his head with a boing, then home */
            sfx_ex(67, 0, 200, W_SQUARE, 1100, 2, 120, 0, 0, 65900); sfx(79, 150, 120, W_SINE, 1300, 2, 160);
            cv.th += idl.rot; idl.rot = 0;       /* (upright is his smallest reach: he can only settle onto the floor) */
            idl.squint = 0; idl.lean = 0;
            idl_go(IDL_UP, IDL_UP_MS);
        }
    } else idl.quiet = (int16_t)imin(idl.quiet + dt, IDL_WAIT);
    switch (idl.ph) {
    case IDL_NONE:
        idl.x = CV_HAT_X; idl.y = (int16_t)idl_home_y(tm); idl.s = 120;
        if (idl.quiet >= IDL_WAIT && cv.g && iabs(cv.vx) < Q8(30)) {
            idl_go(IDL_LOOK, IDL_LOOK_MS);
            sfx(74, 0, 110, W_SINE, 1300, 6, 160); sfx(79, 160, 200, W_SINE, 1300, 6, 160);   /* hm? */
        }
        break;
    case IDL_LOOK:
        idl.y = (int16_t)idl_home_y(tm);
        if (idl.t >= idl.dur) {                  /* over to him: from the screen's edge if his post is far off it; longer the further, an arc */
            int32_t d;
            idl.x = (int16_t)idl_cx(idl.x); idl.y = (int16_t)idl_cy(idl.y);
            d = iabs(idl_tx() - idl.x) + iabs(idl_ty() - idl.y);
            idl_go(IDL_FLY, iclamp(d * 1000 / 150, 900, 2600));
            idl.move = (uint8_t)(idl.n++ % 3u);
            sfx_ex(72, 0, (uint32_t)idl.dur, W_SINE, 700, (uint32_t)idl.dur / 2u, 220, 0, 0, 65560);
#ifdef DINGHY_HOST
            printf("%6u ms  idle: the Hat flies to Rock from x %d y %d, the screen x %d to %d y %d to %d, %d ms\n", fm1_ms, (int)idl.x, (int)idl.y,
                   (int)(cv.camx >> 8) + (int)vx0(), (int)(cv.camx >> 8) + (int)vx1(), (int)(cv.camy >> 8), (int)(cv.camy >> 8) + AC_H, (int)idl.dur);
#endif
        }
        break;
    case IDL_FLY: case IDL_HOME: {
        int32_t q = imin(256, idl.t * 256 / idl.dur), ez = ease8(q), tx, ty, ts_, d;
        if (idl.ph == IDL_FLY) { tx = idl_tx(); ty = idl_ty(); ts_ = IDL_SIT_S; }
        else { tx = idl_cx(CV_HAT_X); ty = idl_cy(idl_home_y(tm)); ts_ = 120; }   /* (home: to the screen's edge, if it is far off it) */
        d = iabs(tx - idl.x0) + iabs(ty - idl.y0);
        idl.x = (int16_t)(idl.x0 + (tx - idl.x0) * ez / 256);
        idl.y = (int16_t)(idl.y0 + (ty - idl.y0) * ez / 256 - ((isin(q * 128) * imin(70, 18 + d / 4)) >> 14));
        idl.s = (int16_t)(idl.s0 + (ts_ - idl.s0) * ez / 256);
        idl.lean = (int16_t)((tx > idl.x0 ? 1 : -1) * (isin(q * 128) * 60 >> 14));   /* (leaning into the way he goes) */
        if (idl.ph == IDL_FLY) idl.rot = idl_upright() * ez / 256;
        if (q >= 256) {
            idl.lean = 0;
            if (idl.ph == IDL_HOME) idl_go(IDL_NONE, 0);
            else {                               /* on: a plip, and Rock squints */
                idl_go(IDL_SIT, 0); idl.squint = 260;
                sfx(84, 0, 120, W_SINE, 1700, 2, 200); sfx(91, 70, 160, W_SINE, 1100, 2, 220);
                idl.beat = (uint8_t)(tr_now_q8() / IDL_BEAT_Q8);
            }
        }
        break;
    }
    case IDL_SIT: {
        uint32_t now = tr_now_q8(), beat = now / IDL_BEAT_Q8;
        int32_t ph = (int32_t)((now % IDL_BEAT_Q8) * 256u / IDL_BEAT_Q8), hop = 0;
        idl.x = (int16_t)idl_tx(); idl.y = (int16_t)idl_ty(); idl.s = IDL_SIT_S; idl.rot = idl_upright();
        if (!IDL_MUSIC) {                        /* no song: a slow sway, a breath every 4 s */
            idl.lean = (int16_t)(tsin(tm, 16, 0) * 28 >> 14);
            break;
        }
        if (idl.move == 0) idl.lean = (int16_t)(icos((int32_t)(beat * 32768u) + ph * 128) * 52 >> 14);   /* SWAY: a side a beat */
        else if (idl.move == 1) { hop = isin(ph * 128) * 6 >> 14; idl.lean = 0; }          /* HOP: up and down each beat */
        else if ((beat & 3u) == 0u) { hop = isin(ph * 128) * 7 >> 14; idl.lean = (int16_t)(isin(ph * 128) * 70 >> 14); }   /* TIP: on the bar */
        else idl.lean = 0;
        idl.y = (int16_t)(idl.y - hop);
        if ((uint8_t)beat != idl.beat) {         /* a new beat */
            idl.beat = (uint8_t)beat;
            if (idl.move == 1) idl.squint = 140;
            if ((beat & 3u) == 0u && idl.move != 1) {   /* the bar: a note off his curl, in the song's colours */
                pfx_add(PX_NOTE, Q8(idl.x + 6), Q8(idl.y - 18), 14 + (int32_t)(beat & 4u) * 3, -40, 1100, th->caps[(beat >> 2) % 5u]);
#ifdef DINGHY_HOST
                printf("%6u ms  idle: %s, a note off his curl\n", fm1_ms, idl.move ? "TIP" : "SWAY");
#endif
            }
#ifdef DINGHY_HOST
            if (idl.move == 1) printf("%6u ms  idle: HOP, he lands\n", fm1_ms);
#endif
        }
        break;
    }
    case IDL_UP:                                 /* straight up off his head */
        idl.x = idl.x0; idl.y = (int16_t)(idl.y0 - (ease8(imin(256, idl.t * 256 / IDL_UP_MS)) * 22 >> 8));
        if (idl.t >= IDL_UP_MS) {
            int32_t d = iabs(idl_cx(CV_HAT_X) - idl.x) + iabs(idl_cy(CV_GROUND - 22) - idl.y);
            idl_go(IDL_HOME, iclamp(d * 1000 / 220, 500, 1800));
        }
        break;
    }
#ifdef DINGHY_HOST
    {   static uint8_t was = 255, wm = 255;
        if (idl.ph == IDL_SIT && (wm != idl.move || was != IDL_MUSIC)) { wm = idl.move; was = (uint8_t)IDL_MUSIC; printf("%6u ms  idle: keeping time: %s\n", fm1_ms, !IDL_MUSIC ? "the slow sway (no song)" : idl.move == 0 ? "SWAY" : idl.move == 1 ? "HOP" : "TIP"); }
        if (idl.ph != IDL_SIT) wm = 255;
    }
#endif
}
/* how Rock is drawn while it goes on: turned upright (drawn only; his own turn is kept), his eyes, a nod on the beat */
static int32_t idl_rock_a(void) { return cv.th + idl.rot + (idl.ph == IDL_SIT ? idl.lean * 10 : 0); }
static int32_t idl_rock_dy(void)
{
    int32_t d = idl.rot ? (rock_rad(cv.th) - rock_rad(cv.th + idl.rot)) >> 8 : 0;
    if (idl.ph == IDL_SIT && IDL_MUSIC && (tr_now_q8() % IDL_BEAT_Q8) < IDL_BEAT_Q8 / 5u) d += 1;   /* a nod on each beat */
    return d;
}
static int32_t idl_rock_eyes(int32_t e) { return idl.squint > 0 ? 70 : idl.ph == IDL_UP ? 256 : e; }
/* the Hat away from his post (cx, cy: the camera); returns 0 when he is at his post and drawn there as ever. Away, he
 * has a dark plate under him and an outline, so he reads in front of the jukebox or a machine */
static int idle_draw_hat(int32_t cx, int32_t cy)
{
    int32_t x, y, open = 256, glance, s = idl.s;
    if (!idl.tk && idl.ph != IDL_NONE) {         /* the cave not ticked under its picture (the settings, the upgrades, a sheet,
                                                    the teleport: a press opened them): he is home at once, Rock as he was */
        if (idl.ph == IDL_FLY || idl.ph == IDL_SIT) { sfx_ex(67, 0, 200, W_SQUARE, 1100, 2, 120, 0, 0, 65900); cv.th += idl.rot; }
        idl.rot = 0; idl.lean = 0; idl.squint = 0; idl.quiet = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  idle: the Hat is home at once (the cave held under another screen)\n", fm1_ms);
#endif
        idl.ph = IDL_NONE;
    }
    idl.tk = 0;
    if (idl.ph == IDL_NONE) return 0;
    x = idl.x - cx; y = idl.y - cy;
    if (idl.ph == IDL_SIT) y += idl_rock_dy();
    glance = idl.ph == IDL_SIT ? (CV_JUKE_X > idl.x ? 170 : -170) : idl.ph == IDL_LOOK ? iclamp(((cv.x >> 8) - CV_HAT_X) * 256 / 70, -256, 256)
           : (idl.ph == IDL_HOME ? CV_HAT_X : idl_tx()) > idl.x ? 200 : -200;
    if (idl.ph == IDL_LOOK && (idl.t < 120 || (idl.t > 240 && idl.t < 360))) open = 40;   /* a double blink: oh? */
    if (idl.ph == IDL_SIT && !IDL_MUSIC) open = 150;
    if (idl.ph == IDL_LOOK) { galpha(34); gdisc(x, y - 6, 30, th->pad); galpha(256); }
    else { galpha(150); gellf(x, y - 12 * s / 120, 34 * s / 120 + 3, 22 * s / 120 + 3, th->bg, 0); galpha(256); }
    hat_lean = (int16_t)idl.lean;
    hat_draw(x, y, s, th->dark ? HEXC(0x0c1216) : th->hat, th->hat_eye, th->hat_pupil, open, glance, idl.ph == IDL_LOOK ? th->dark : 1,
             th->dark ? th->hat_rim : th->text, 256);
    hat_lean = 0;
    if (idl.ph == IDL_LOOK && idl.t > 380) gtext(x + 20, y - 46 - (imin(idl.t - 380, 200) >> 5), "?", th->pad, 2);
    if (idl.ph == IDL_UP || (idl.ph == IDL_HOME && idl.t < 300)) gtext(x - 3, y - 30 * s / 120 - 18, "!", th->pad, 2);
    return 1;
}
#ifdef DINGHY_HOST
/* (tests, IDLE_SEATS=FILE.ppm) every hat and face the shop sells: where the top of what Rock wears is (upright, at the
 * cave's size), and where the brim of the Hat sat by IDL_TOP ends ("idle seat" lines, tests/idle_test.sh checks them);
 * and a picture of the eleven hats with him on each, with the tallest face (FILE, twice the size) */
static int32_t idl_scan(int top)                 /* the first (top) or last row with anything drawn on it, x 80..160 */
{
    int32_t y, x;
    for (y = top ? 0 : AC_H - 1; top ? y < AC_H : y >= 0; y += top ? 1 : -1)
        for (x = 80; x < 160; x++) if (fb_px[y * AC_FBW + AC_MX + x] != th->bg) return y;
    return -1;
}
static void idle_seats(void)
{
    uint8_t keep[4], h, f;
    memcpy(keep, pf.eq, 4);
    for (h = 0; h < 11u; h++) {
        int32_t top = AC_H, hb;
        for (f = 0; f < 9u; f++) {
            pf.eq[0] = 0; pf.eq[1] = h; pf.eq[2] = f; pf.eq[3] = 0;
            gclear(th->bg); prock_live(120, 160, 256, 0, 256);
            top = imin(top, idl_scan(1));
        }
        gclear(th->bg);
        hat_draw(120, 160 - IDL_TOP[h], IDL_SIT_S, th->dark ? HEXC(0x0c1216) : th->hat, th->hat_eye, th->hat_pupil, 256, 0, 1, th->dark ? th->hat_rim : th->text, 256);
        hb = idl_scan(0);
        printf("idle seat: hat %u: the top of what Rock wears at %d over his middle, the brim's lowest at %d: %d px into it\n",
               (unsigned)h, (int)(160 - top), (int)(160 - hb), (int)(hb - top + 1));
    }
    {
        FILE *fp = fopen(getenv("IDLE_SEATS"), "wb");
        int32_t i, j;
        gclear(th->bg);
        for (h = 0; h < 11u; h++) {
            int32_t x = 12 + (int32_t)(h % 6u) * 40, y = 70 + (int32_t)(h / 6u) * 90;
            pf.eq[0] = 0; pf.eq[1] = h; pf.eq[2] = (uint8_t)(h % 9u); pf.eq[3] = 0;
            prock_live(x + 8, y, 256, 0, 256);
            hat_draw(x + 8, y - IDL_TOP[h], IDL_SIT_S, th->dark ? HEXC(0x0c1216) : th->hat, th->hat_eye, th->hat_pupil, 256, 170, 1, th->dark ? th->hat_rim : th->text, 256);
        }
        if (fp) {
            fprintf(fp, "P6\n%d %d\n255\n", AC_W * 2, AC_H * 2);
            for (j = 0; j < AC_H * 2; j++) for (i = 0; i < AC_W * 2; i++) {
                col_t c = fb_px[(j / 2) * AC_FBW + AC_MX + i / 2];
                fputc((c >> 11 & 31) * 255 / 31, fp); fputc((c >> 5 & 63) * 255 / 63, fp); fputc((c & 31) * 255 / 31, fp);
            }
            fclose(fp);
        }
    }
    memcpy(pf.eq, keep, 4);
}
#endif
