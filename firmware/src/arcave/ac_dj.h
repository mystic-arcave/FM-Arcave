/* SPDX-License-Identifier: GPL-3.0-only */
/* ---------------------------------------------------------------- DOUBLE JUMP (docs/DOUBLE-JUMP.md)
 * Ben, 2026-12-03: once a player has played a third different machine, a cutscene of Rock powering up unlocks a second
 * jump in the air. The second jump has a short boost: while it lasts, the knob that rolls Rock bends his path.
 *
 * Where: everywhere Rock jumps with his own physics, the cave (ac_cave.h), the course (rock_phys, ac_intro.h; not in the
 * race back, not in the controls lesson) and the music room's floor (ac_hall.h). Not in the machines or UNDERSONG.
 * What counts as playing a machine: a game started past its title card (mach_start), by the machine's number, so one
 * machine on two ledges is one. The save keeps the first two numbers and two bits in spare bytes (arcave.c dj_pack): the
 * third different number is the unlock itself, kept as its bit. */
#define DJ_BOOST_MS 350                          /* the boost: how long the knob bends the path */
#define DJ_KEEP 7                                /* the second jump's speed: 7/8 of what the key's first jump gives */
#define DJ_STEER 480                             /* the knob's extra pull in the boost (the air's own is 160: 640 px/s^2 in all at full turn) */
#define DJ_LIFT 520                              /* gravity eased by half in the boost (Q8 px/s a step of 1/128 s; GR >> 7 is 1040) */
static struct {
    uint8_t have;                                /* unlocked and shown: the second jump is Rock's */
    uint8_t flags;                               /* (kept) bit 0 unlocked, bit 1 its cutscene seen */
    uint8_t used;                                /* the second jump of this time in the air is spent */
    uint16_t seen[2];                            /* (kept) the first two different machines started, number + 1 (0: none) */
    int32_t boost, spark;                        /* ms of boost left; ms to the next spark */
    int32_t t;                                   /* the cutscene: ms into it (0: not on) */
    int32_t q, pend, qf, qmax, idle, pt, ph;     /* its charge (0..DJQ_FULL), clicks not yet in it, the charge when the turning
                                                    stopped, the most it has had, ms since a knob turned, ms to the riser's next
                                                    note, how far the light streaming in has come (a phase, 0..999) */
    int32_t b, py, h2;                           /* the burst: ms into it (0: not yet); his height a frame ago; ms into it at the second hop */
    int8_t hop, dir;                             /* the burst's hops done (0..2); which way the second bends */
} dj;
static uint8_t dj_save_due;                      /* (arcave.c saves soon) the unlock or the cutscene seen */
#define DJF_UNLOCKED 1u
#define DJF_SHOWN 2u

/* a game started on machine `id` (mach_start): the third different one unlocks it */
static void dj_played(uint32_t id)
{
    uint16_t k = (uint16_t)(id + 1u);
    if (dj.flags & DJF_UNLOCKED) return;
    if (!k || dj.seen[0] == k || dj.seen[1] == k) return;
    if (!dj.seen[0]) dj.seen[0] = k; else if (!dj.seen[1]) dj.seen[1] = k; else { dj.flags |= DJF_UNLOCKED; dj_save_due = 1; }
#ifdef DINGHY_HOST
    printf("%6u ms  double jump: machine %u started (%s)\n", fm1_ms, (unsigned)id, dj.flags & DJF_UNLOCKED ? "the third: unlocked" : "counted");
#endif
}
/* the cutscene is due: unlocked, not yet seen */
static int dj_due(void) { return (dj.flags & (DJF_UNLOCKED | DJF_SHOWN)) == DJF_UNLOCKED; }

/* ---- the jump itself */
static int dj_can(int g, int32_t coy) { return dj.have && !g && coy <= 0 && !dj.used; }
static void dj_note(int32_t key)                 /* its note: a step of the scale above the first jump's, at the jump notes' level */
{
    int32_t k2 = imax(key, 0), d = k2 * 15 / 26;
    while (k2 * 15 / 26 == d) k2++;
    JN_ON();
    sfx_fx(key_play(k2) + kb_sh() + 12, 0, 420, W_SINE, 2700, 2, 160, 0, 0, 0, 90, 0);
    sfx_fx(key_play(k2) + kb_sh() + 24, 40, 260, W_TRI, 1300, 2, 160, 0, 0, 0, 60, 0);
    sfx(96, 0, 140, W_NOISE, 700, 30, 60);       /* (the puff of air under him) */
    JN_OFF();
}
/* the second jump: v1 is the speed (Q8 px/s, up) the key gives a first jump here; (x, y) Q8 where he is */
static void dj_go(int32_t *vy, int32_t v1, int32_t x, int32_t y, int sound)
{
    int32_t i;
    *vy = -(v1 * DJ_KEEP / 8);
    dj.used = 1; dj.boost = DJ_BOOST_MS; dj.spark = 0;
    pfx_add(PX_RING, x, y + Q8(9), 0, 0, 360, th->text);   /* a ring of air under him, and a puff blown down */
    for (i = 0; i < 4; i++) pfx_add(PX_DUST, x + Q8(i * 6 - 9), y + Q8(10), (i * 2 - 3) * 18, 70, 380, th->caps[i]);
    if (sound) dj_note(in.hikey);
#ifdef DINGHY_HOST
    printf("%6u ms  double jump at x %d y %d (vy %d)\n", fm1_ms, (int)(x >> 8), (int)(y >> 8), (int)(*vy >> 8));
#endif
}
/* in each step of 1/128 s while in the air: the boost's bend and lift */
static void dj_step(int32_t *vx, int32_t *vy, int32_t knob)
{
    if (dj.boost <= 0) return;
    *vx += (knob * DJ_STEER) >> 7;
    *vy -= DJ_LIFT;
}
/* each frame: the boost's time and its sparks; landing gives the second jump back */
static void dj_tick(int32_t dt, int g, int32_t x, int32_t y)
{
    if (g) {
#ifdef DINGHY_HOST
        if (dj.used) printf("%6u ms  double jump: landed at x %d\n", fm1_ms, (int)(x >> 8));
#endif
        dj.used = 0; dj.boost = 0; return;
    }
    if (dj.boost <= 0) return;
    dj.boost -= dt; dj.spark -= dt;
    if (dj.spark <= 0) {
        dj.spark = 40;
        pfx_add(PX_STAR, x + Q8((int32_t)(ac_rnd() % 11u) - 5), y + Q8(6), 0, 30, 360, th->caps[(fm1_ms / 60u) % 5u]);
    }
}


/* ---- the cutscene (docs/DOUBLE-JUMP.md "The cutscene"): in the cave, once; ac_cave.h runs it. Ben (2026-12-03, after
 * playing the first one): a cue to turn a knob, as at the well; the turning slowly brings the camera in on Rock while
 * power gathers in him, the cave goes dark and a sound rises; close in, it bursts into the double jump, and then he is
 * the player's again. Three parts:
 *   the cue: he stands held, shimmering a little, TURN A KNOB / TO POWER UP by him; nothing more until a knob turns.
 *   the charge: every knob but ALGORITHM (the jukebox's, as at the well) charges him, a click at a time. Stopped, it holds
 *     DJQ_HOLD ms, then eases back toward 2/3 of what it had (never to nothing).
 *   the burst, at full charge: a flash, his two hops by himself (the second with its boost, bending), the camera opening
 *     back out, the banner and the jingle. From the flash on it counts as seen and the second jump is his. */
#define DJQ_FULL 1024                            /* the charge, full */
#define DJQ_CLICK 44                             /* a knob's click (24 clicks, a whole turn of a knob, fill it) */
#define DJQ_RATE 2800                            /* however fast the knobs spin, from nothing to full takes this long at least (ms) */
#define DJQ_HOLD 600                             /* stopped: held this long (ms), */
#define DJQ_EASE 900                             /* then eased back toward 2/3 of it (ms: most of the way in about twice this) */
#define DJC_SKIP 1000                            /* PLAY or a key skips it from this far in (ms) */
#define DJB_HOP1 330                             /* the burst, ms into it: his first hop, a big one (the second near its top) */
#define DJB_OPEN 2100                            /* the camera all the way back out */
#define DJB_BANNER 2100                          /* DOUBLE JUMP! and the jingle */
#define DJB_END 5500                             /* his again */
#define DJZ_MAX 640                              /* the camera at full charge: 2.5 times as close (Q8) */
#define DJZ_PUNCH 768                            /* and at the flash: 3 times */

static void dj_cut_reset(void)
{
    dj.t = dj.q = dj.pend = dj.qf = dj.qmax = dj.idle = dj.pt = dj.ph = dj.b = dj.py = dj.h2 = 0; dj.hop = dj.dir = 0;
}
static int dj_cut_end(int skipped)               /* over (or skipped): seen, and the second jump is his */
{
    dj.flags |= DJF_SHOWN; dj.have = 1; sy_music_want = 256; sy_rumble_want = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  double jump: the cutscene %s\n", fm1_ms, skipped ? "skipped" : "over");
#else
    (void)skipped;
#endif
    dj_cut_reset();
    return 1;
}
/* the sound of the charge: the jukebox's tune ducks, a wind rises and brightens, and a note climbs a scale with the charge,
   its notes closer together and louder as it fills (they come down again as it eases back); at the cue, a faint twinkle.
   Returns 1 when a note sounded (a sparkle goes with it) */
static int dj_riser(int32_t dt)
{
    static const uint8_t UP[16] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28, 31, 33, 36};
    int32_t q = dj.q, k;
    sy_music_want = 192 - q * 144 / DJQ_FULL;
    sy_rumble_want = q ? 6 + q * 50 / DJQ_FULL : 0;
    sy_rumble_pitch = 50 + q * 330 / DJQ_FULL;
    if ((dj.pt -= dt) > 0) return 0;
    if (!q) { dj.pt = 900; sfx(dj.t / 900 & 1 ? 91 : 88, 0, 600, W_SINE, 700, 4, 220); return 1; }
    k = imin(15, q * 16 / DJQ_FULL);
    dj.pt = 230 - q * 160 / DJQ_FULL;
    sfx(55 + UP[k], 0, 200, W_TRI, 900 + (uint32_t)q * 2200u / DJQ_FULL, 6, 150);
    sfx(67 + UP[k], 0, 140, W_SINE, 500 + (uint32_t)q * 1400u / DJQ_FULL, 4, 200);   /* (an octave up, softer: a shimmer) */
    return 1;
}
/* each frame: turn, the knobs' clicks (all but ALGORITHM); what Rock is given in place of the player's knob and keys;
   dir, which way the second hop bends (toward the cave's middle). Returns 1 when it is over */
static int dj_cut_tick(int32_t dt, int32_t x, int32_t y, int32_t turn, int dir, int32_t *knob, int32_t *jump)   /* (x, y: where he is, Q8) */
{
    int32_t b0 = dj.b, b;
    *knob = 0; *jump = -1;
    if (dj.t > DJC_SKIP && (in.kdown || BDOWN(BTN_PLAY))) return dj_cut_end(1);   /* PLAY or a key: skipped (after the first second) */
    dj.t += dt;
    if (!b0) {                                   /* the cue, the charge */
        if (turn) { dj.pend = imin(dj.pend + iabs(turn) * DJQ_CLICK, DJQ_FULL / 8); dj.idle = 0; }
        else dj.idle += dt;
        if (dj.pend > 0) {
            int32_t g = imin(dj.pend, imax(1, dt * DJQ_FULL / DJQ_RATE));
            dj.pend -= g; dj.q = imin(DJQ_FULL, dj.q + g); dj.qf = dj.q;
        } else if (dj.idle > DJQ_HOLD && dj.q > dj.qf * 2 / 3)   /* stopped a while: it eases back a little */
            dj.q -= imax(1, (dj.q - dj.qf * 2 / 3) * imin(dt, 200) / DJQ_EASE);
        dj.qmax = imax(dj.qmax, dj.q);
#ifdef DINGHY_HOST
        if (dj.t / 250 != (dj.t - dt) / 250) printf("%6u ms  double jump: charge %d\n", fm1_ms, (int)dj.q);   /* (tests/dj_test.sh) */
#endif
        dj.ph = (dj.ph + dt * (500 + dj.q * 1100 / DJQ_FULL) / 1000) % 1000;
        if (dj_riser(dt)) {                      /* a sparkle drawn in to him with each note */
            int32_t a = (int32_t)(fm1_ms * 2654435761u >> 16), r = 16 + (dj.q >> 6);
            pfx_add(dj.q ? PX_DUST : PX_STAR, x + ((icos(a) * r) >> 6), y + ((isin(a) * r) >> 6), -((icos(a) * 3) >> 8), -((isin(a) * 3) >> 8), 420, th->caps[(fm1_ms / 70u) % 5u]);
        }
        if (dj.q >= DJQ_FULL) {                  /* full: the burst */
            int32_t i;
            dj.b = 1; dj.hop = 0; dj.py = y;
            dj.flags |= DJF_SHOWN; dj.have = 1; dj_save_due = 1;   /* (seen from here: leaving now does not bring it back) */
            sy_rumble_want = 0; sy_music_want = 40;
            snd_chime(1); snd_whoosh();
            sfx(36, 0, 2200, W_SINE, 5600, 4, 120); sfx(43, 0, 1600, W_TRI, 2600, 4, 120);   /* a low boom, */
            sfx(96, 0, 700, W_NOISE, 2600, 2, 200);   /* a crash of air */
            for (i = 0; i < 16; i++) {           /* a spray of stars and light */
                int32_t a = i * 4096, v = i & 1 ? 170 : 110;
                pfx_add(i & 1 ? PX_STAR : PX_DUST, x, y, (icos(a) * v) >> 14, ((isin(a) * v) >> 14) - 70, 800, th->caps[i % 5]);
            }
#ifdef DINGHY_HOST
            printf("%6u ms  double jump: full, the burst (%d ms into the cutscene)\n", fm1_ms, (int)dj.t);
#endif
        }
        return 0;
    }
    dj.b += dt; b = dj.b;                        /* the burst */
    sy_music_want = b < DJB_END - 600 ? 40 : 256;
    if (b >= DJB_HOP1 && b0 < DJB_HOP1) {        /* he shows it: a big hop, */
        *jump = HOP_BIG; dj.hop = 1; dj.py = y;
        sfx(67, 0, 300, W_TRI, 2600, 4, 150); sfx(96, 0, 120, W_NOISE, 900, 20, 60);
    } else if (dj.hop == 1 && b > DJB_HOP1 + 150 && (y >= dj.py || b >= DJB_HOP1 + 400)) {   /* and near its top the second, bending */
        static const uint8_t SPARK[5] = {79, 84, 88, 91, 96};
        int32_t i;
        *jump = HOP_BIG; dj.hop = 2; dj.h2 = b; dj.dir = (int8_t)dir;
        snd_whoosh();
        for (i = 0; i < 5; i++) sfx(SPARK[i], 60u + (uint32_t)i * 55u, 500, W_SINE, 1800, 4, 200);   /* (a run of sparkles up) */
    }
    if (dj.hop == 1) dj.py = y;
    if (dj.hop >= 1 && dj.hop <= 2 && b / 25 != b0 / 25)   /* a trail of light behind him, stars in the second */
        pfx_add(dj.hop == 2 ? PX_STAR : PX_DUST, x + Q8((b / 25 % 5) * 2 - 4), y + Q8(6), -dj.dir * 40, 30, dj.hop == 2 ? 520 : 300, th->caps[(b / 25) % 5]);
    if (dj.hop == 2 && dj.boost > 0) *knob = dj.dir * 150;
    if (dj.hop == 2 && b > dj.h2 + 100 && !dj.used) {               /* down again: a spray of stars where he lands */
        int32_t i;
        dj.hop = 3;
        for (i = 0; i < 8; i++) pfx_add(PX_STAR, x, y + Q8(8), (i - 4) * 30 + 15, -150 - (i & 3) * 30, 600, th->caps[i % 5]);
        sfx_ex(38, 0, 260, W_SINE, 3600, 2, 200, 0, 0, 64600); sfx(96, 0, 80, W_NOISE, 700, 1, 160);
    }
    if (b >= DJB_BANNER && b0 < DJB_BANNER) snd_jingle();
    if (b >= DJB_END) return dj_cut_end(0);
    return 0;
}
/* the cue's alpha (0..256): in over its first 400 ms, out as the charge gets under way (and the HUD's tip, web_host.c) */
static int32_t dj_cue_a(void)
{
    if (!dj.t || dj.b) return 0;
    return imin(256, dj.t * 256 / 400) * (256 - iclamp((dj.qmax - 80) * 256 / 220, 0, 256)) / 256;
}
/* the camera: how close (Q8, 256 as ever) */
static int32_t dj_zoom(void)
{
    int32_t b = dj.b, u = dj.q / 4;
    if (!dj.t) return 256;
    if (!b) return 256 + (u * (512 - u) >> 8) * (DJZ_MAX - 256) / 256;   /* (quick at first, easing in) */
    if (b < 140) return DJZ_MAX + (DJZ_PUNCH - DJZ_MAX) * b / 140;
    return 256 + (DJZ_PUNCH - 256) * (256 - ease8((b - 140) * 256 / (DJB_OPEN - 140))) / 256;
}
static int32_t dj_cut_dx(uint32_t tm)            /* his shiver (px), with the charge */
{
    int32_t a = dj.b ? 0 : dj.q * 400 / DJQ_FULL;
    return (tsin(tm, 900, 0) * a) >> 21;
}
/* a knob turning, an arrow round it: the well's (ac_cave.h cave_well_help) and the cue's */
static void knob_cue(int32_t cx, int32_t cy, int32_t ang, int32_t a)
{
    int32_t k;
    galpha(a * 220 / 256); gdisc(cx, cy, 30, th->bg); galpha(a);
    gcirc(cx, cy, 16, th->text); gcirc(cx, cy, 15, th->text);
    for (k = 0; k < 12; k++) { int32_t q = k * 5461 + ang; gp(cx + ((18 * icos(q)) >> 14), cy + ((18 * isin(q)) >> 14), th->mute); }
    gline2(cx, cy, cx + ((12 * icos(ang - 16384)) >> 14), cy + ((12 * isin(ang - 16384)) >> 14), th->pad);
    garc(cx, cy, 25, 25, 40000, 62000, th->pad, 1);
    {   int32_t ex = cx + ((25 * icos(62000)) >> 14), ey = cy + ((25 * isin(62000)) >> 14);
        gline2(ex, ey, ex - 6, ey - 1, th->pad); gline2(ex, ey, ex - 1, ey + 6, th->pad); }
    galpha(256);
}
/* under him (before he is drawn): the cave going dark, and a glow round him that grows with the charge */
static void dj_cut_under(int32_t rx, int32_t ry, uint32_t tm)
{
    int32_t t = dj.t, b = dj.b, q = dj.q, d, k;
    if (!b) d = imin(t * 70 / 400, 70) + q * 150 / DJQ_FULL;
    else d = imin(220 - imin(b, 600) * 160 / 600, (DJB_END - b) * 60 / 400);   /* (the burst: the cave back, a little dim) */
    galpha(imax(0, d)); grect(vx0(), 0, vx1() - vx0(), AC_H, th->bg);
    if (b < 300)
        for (k = 0; k < 3; k++) {
            int32_t r = 11 + q * 12 / DJQ_FULL + k * (3 + q * 4 / DJQ_FULL) + (ipulse(tm + (uint32_t)k * 130u, 500) >> 6);
            int32_t a = 24 + q * 44 / DJQ_FULL - k * (6 + q * 10 / DJQ_FULL);
            galpha(imax(0, b ? a * (300 - b) / 300 : a)); gdisc(rx, ry, r, th->caps[(tm / 150u + (uint32_t)k) % 5u]);
        }
    galpha(256);
}
/* the narrowest width (to 220) at which s wraps into as few lines as at 220: its lines even (JUMP AGAIN / IN THE AIR, not
   JUMP AGAIN IN THE / AIR) */
static int32_t dj_even(const char *s, int32_t sc)
{
    int32_t w = 220, h = gblock_h(220, s, sc);
    while (w > 100 && gblock_h(w - 8, s, sc) == h) w -= 8;
    return w;
}
/* the banner, u ms after it starts: DOUBLE JUMP! dropping in with a bounce, the two lines under it a size larger than the
   game's prompts (all of it a size down, the title first, while it would be taller than DJ_BANNER_H: so Rock stays in
   sight under it) */
#define DJ_BANNER_H 192
static void dj_banner(int32_t u, uint32_t tm)
{
    int32_t a = ts(1, 3), big = imin(a + 2, 5), s = a + 1, h1, h2, w1, w2, h, top, f, k, y;
    col_t cc = th->caps[(tm / 150u) % 5u];
    for (;;) {
        while (big > 1 && gtextw(TR(T_DJ_TITLE), big) > 220) big--;
        h1 = gblock_h(220, TR(T_DJ_HOW1), s); h2 = gblock_h(220, TR(T_DJ_HOW2), s);
        h = 8 + 5 * big + 6 + h1 + 4 + h2 + 4;
        if (h <= DJ_BANNER_H) break;
        if (big > s) big--; else if (s > 1) s--; else break;
    }
    w1 = dj_even(TR(T_DJ_HOW1), s); w2 = dj_even(TR(T_DJ_HOW2), s);
    top = u < 300 ? -h + (18 + h) * u / 300 : 18 + ((isin(imin(u - 300, 400) * 82) * 6) >> 14) * (400 - imin(u - 300, 400)) / 400;
    f = imin(256, imin(u * 256 / 200, (DJB_END - DJB_BANNER - u) * 256 / 300));
    if (f <= 0) return;
    galpha(f * 220 / 256); grect(6, top, 228, h, th->panel);
    galpha(f); gbox(6, top, 228, h, cc); gbox(7, top + 1, 226, h - 2, cc);
    gfit(121, top + 9, 220, TR(T_DJ_TITLE), th->bg, big);   /* (its shadow) */
    gfit(120, top + 8, 220, TR(T_DJ_TITLE), cc, big);
    y = top + 8 + 5 * big + 6;
    gblock(120 - w1 / 2, y, w1, TR(T_DJ_HOW1), th->text, s, 1);
    gblock(120 - w2 / 2, y + h1 + 4, w2, TR(T_DJ_HOW2), th->pad, s, 1);
    for (k = 0; k < 8; k++) {                    /* twinkles round its frame */
        int32_t p = (int32_t)((tm + (uint32_t)k * 173u) % 900u), x = k & 1 ? 6 + (k * 61) % 228 : (k & 2 ? 234 : 6), ty = k & 1 ? (k & 2 ? top + h : top) : top + (k * 37) % h;
        int32_t r = p < 450 ? p * 4 / 450 : (900 - p) * 4 / 450;
        galpha(f * (p < 450 ? p : 900 - p) / 450); ghl(x - r, x + r + 1, ty, th->text); grect(x, ty - r, 1, 2 * r + 1, th->text);
    }
    galpha(256);
}
/* over everything (after the Hat's words and the prompts are drawn): the camera in on him, then, on the picture as it now
   is, the light streaming in, the cue, the burst's flash, rings and rays, and the banner. (rx, ry): where he is drawn.
   The camera: gzoom, the whole picture enlarged in place about a point (the well's way: one pass over the picture, a read
   and a write a pixel). The point is under him, so as it closes in he rises toward the middle */
static void dj_cut_over(int32_t rx, int32_t ry, uint32_t tm)
{
    int32_t z = dj_zoom(), b = dj.b, q = dj.q, cx = rx, cy = imin(AC_H - 1, ry + 34 * (600 - iclamp(b, 0, 600)) / 600), sx, sy, rr, k;   /* (in the burst, onto him) */
    if (b && b < 450) { int32_t s = (450 - b) * 5 / 450; cx += (tsin(tm, 330, 0) * s) >> 14; cy += (tsin(tm, 270, 9000) * s) >> 14; }   /* (a shake) */
    if (dj.h2 && b - dj.h2 < 250) cy += (tsin(tm, 400, 0) * 2) >> 14;
    gzoom(cx, cy, z);
    sx = cx + (((rx - cx) * z) >> 8); sy = cy + (((ry - cy) * z) >> 8); rr = (9 * z) >> 8;   /* where he is now, how big */
    if (!b && q > 0) {
        int32_t n = 8 + q * 22 / DJQ_FULL, len = 8 + q * 22 / DJQ_FULL;
        for (k = 0; k < n; k++) {                /* the light streaming in to him from all round, more of it, faster, longer */
            int32_t p = (dj.ph + k * 397) % 1000, r = rr + 4 + (1000 - p) * 150 / 1000, a = k * 40503 + p * 9, c = icos(a), s = isin(a);
            galpha(imin(256, p * 256 / 200) * (150 + q * 106 / DJQ_FULL) / 256);
            gline2(sx + ((c * r) >> 14), sy + ((s * r) >> 14), sx + ((c * (r + len)) >> 14), sy + ((s * (r + len)) >> 14), th->caps[k % 5]);
            gdisc(sx + ((c * r) >> 14), sy + ((s * r) >> 14), 1, th->text);   /* (its bright head) */
        }
        galpha(q * 200 / DJQ_FULL); gcirc(sx, sy, rr + 3 + (ipulse(tm, 300) >> 6), th->text);
        if (q > 560)
            for (k = 0; k < 3; k++) {            /* nearly full: sparks crackling off him */
                uint32_t hsh = (tm / 70u + (uint32_t)k * 7u) * 2654435761u;
                int32_t a = (int32_t)(hsh >> 16), l = rr + 8 + (int32_t)(hsh >> 8 & 15u) + (q - 560) * 16 / 464, c = icos(a), s = isin(a);
                int32_t m = rr + (l - rr) / 2, w = (int32_t)(hsh >> 4 & 7u) - 3;
                int32_t x0 = sx + ((c * rr) >> 14), y0 = sy + ((s * rr) >> 14), x1 = sx + ((c * m - s * w) >> 14), y1 = sy + ((s * m + c * w) >> 14);
                galpha((q - 560) * 256 / 464);
#if AC_WINTER
                if (WN) { wn_flake(sx + ((c * l) >> 14), sy + ((s * l) >> 14), 2, WNC_SNOW); continue; }   /* (winter: the sparks are snowflakes) */
#endif
                gline(x0, y0, x1, y1, th->text); gline(x1, y1, sx + ((c * l) >> 14), sy + ((s * l) >> 14), th->caps[k % 5]);
            }
    }
    if (!b) {                                    /* the cue: TURN A KNOB / TO POWER UP, a knob turning over him (faint once
                                                    the words have gone, and quicker as he fills) */
        int32_t ca = dj_cue_a(), ka = imax(ca, q ? 80 : 0), sc = ts(1, 3), h, y0, kx = iclamp(sx, 40, 200), ky = imax(34, sy - rr - 46);
        uint32_t per = 1400u - (uint32_t)q * 900u / DJQ_FULL;
        int32_t ang = (int32_t)((tm % per) * 65536u / per);
        if (ca > 0) {
            while (sc > 1 && gblock_h(212, TR(T_DJ_CUE), sc) > 3 * TLH(sc)) sc--;
            h = gblock_h(212, TR(T_DJ_CUE), sc);
            y0 = imax(4, ky - 36 - (h + 14));
            galpha(ca); grect(8, y0, 224, h + 14, th->panel); gbox(8, y0, 224, h + 14, th->pad);
            gblock(14, y0 + 7, 212, TR(T_DJ_CUE), th->text, sc, 1);
        }
        if (ka > 0) knob_cue(kx, ky, ang, ka);
        TCH_AT(kx - 24, ky - 24, 48, 48, TCH_IF(ka > 0, TCH_RING), TCHR(kx, ky, 18, ENC_KNOB1, 24));   /* (touch: the knob drawn, dragged round) */
        return;
    }
    if (b < 380) { galpha((380 - b) * 256 / 380); grect(vx0(), 0, vx1() - vx0(), AC_H, AC_RGB(255, 255, 255)); }   /* the flash */
    if (b < 1000)
        for (k = 0; k < 3; k++) {                /* rings of light going out */
            int32_t u = b - k * 110, r = rr + u * 260 / 1000;
            if (u <= 0) continue;
            galpha(imax(0, 256 - u * 256 / 900)); gcirc(sx, sy, r, th->caps[(k * 2) % 5]); gcirc(sx, sy, r + 1, th->caps[(k * 2) % 5]);
        }
    if (b < 800)
        for (k = 0; k < 16; k++) {               /* rays, turning */
            int32_t a = k * 4096 + b * 20, r0 = rr + 4 + b * 60 / 800, r1 = r0 + 16 + b * 120 / 800, c = icos(a), s = isin(a);
            galpha((800 - b) * (k & 1 ? 160 : 230) / 800);
            gline(sx + ((c * r0) >> 14), sy + ((s * r0) >> 14), sx + ((c * r1) >> 14), sy + ((s * r1) >> 14), k & 1 ? th->text : th->caps[(k / 2) % 5]);
#if AC_WINTER
            if (WN && (k & 1)) wn_flake(sx + ((c * r1) >> 14), sy + ((s * r1) >> 14), 3, WNC_SNOW);   /* (winter: snow flung out on the white rays) */
#endif
        }
    if (dj.h2 && b - dj.h2 < 400) { int32_t u = b - dj.h2; galpha(256 - u * 256 / 400); gcirc(sx, sy + rr, rr + u * 40 / 400, th->text); gcirc(sx, sy + rr, rr + 1 + u * 40 / 400, th->text); }
    if (b >= DJB_BANNER) dj_banner(b - DJB_BANNER, tm);
    galpha(256);
}
