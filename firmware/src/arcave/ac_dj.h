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

/* ---- the cutscene: in the cave, about 7 s, once (ac_cave.h runs it; its steps are below) */
#define DJC_SHIVER 500
#define DJC_GATHER 1000
#define DJC_WHOOSH 2800
#define DJC_FLASH 3000
#define DJC_HOP1 3400
#define DJC_HOP2 3790
#define DJC_BANNER 4200
#define DJC_END 7400
/* each frame: what Rock is given in place of the player's knob and keys; returns 1 when it is over */
static int dj_cut_tick(int32_t dt, int32_t x, int32_t y, int32_t *knob, int32_t *jump)   /* (x, y: where he is, Q8) */
{
    static const uint8_t RISE[12] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26};
    int32_t t0 = dj.t, t;
    if (t0 > DJC_SHIVER * 2 && (in.kdown || BDOWN(BTN_PLAY))) dj.t = DJC_END;   /* PLAY or a key: skipped (after the first second) */
    else dj.t += dt;
    t = dj.t;
    *knob = 0; *jump = -1;
    dj.have = 1;
    sy_music_want = t < DJC_END - 500 ? 64 : 256;   /* the music ducks under it */
    sy_rumble_want = t > DJC_SHIVER && t < DJC_FLASH ? (t - DJC_SHIVER) * 40 / (DJC_FLASH - DJC_SHIVER) : 0;
    sy_rumble_pitch = 60 + (t >> 6);
    if (t >= DJC_GATHER && t < DJC_WHOOSH && t / 150 != t0 / 150) {   /* the light gathering: a rising chime */
        int32_t k = imin((t - DJC_GATHER) / 150, 11);
        sfx(60 + RISE[k], 0, 380, W_SINE, 1800 + k * 80, 4, 150);
    }
    if (t >= DJC_WHOOSH && t0 < DJC_WHOOSH) snd_whoosh();
    if (t >= DJC_FLASH && t0 < DJC_FLASH) {     /* the flash: a bright chord and a spray of stars */
        int32_t i;
        snd_chime(1); sfx(48, 0, 1400, W_SINE, 3600, 4, 120);
        for (i = 0; i < 10; i++) pfx_add(PX_STAR, x, y, (icos(i * 6553) * 120) >> 14, ((isin(i * 6553) * 120) >> 14) - 60, 700, th->caps[i % 5]);
        pfx_add(PX_RING, x, y, 0, 0, 500, th->text);
    }
    if (t >= DJC_HOP1 && t0 < DJC_HOP1) *jump = HOP_MID;   /* he shows it: a hop, and at its top the second, curving */
    if (t >= DJC_HOP2 && t0 < DJC_HOP2) *jump = HOP_MID;
    if (t >= DJC_HOP2 && t < DJC_HOP2 + DJ_BOOST_MS) *knob = 60;
    if (t >= DJC_BANNER && t0 < DJC_BANNER) snd_jingle();
    if (t >= DJC_END) {
        dj.t = 0; dj.flags |= DJF_SHOWN; sy_music_want = 256; sy_rumble_want = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  double jump: the cutscene %s\n", fm1_ms, t0 + dt < DJC_END ? "skipped" : "over");
#endif
        return 1;
    }
    return 0;
}
static int32_t dj_cut_dx(uint32_t tm)            /* his shiver (px) */
{
    int32_t t = dj.t, a = t > DJC_SHIVER && t < DJC_FLASH ? imin(256, (t - DJC_SHIVER) * 256 / 1500) : 0;
    return (tsin(tm, 900, 0) * a) >> 21;
}
/* under him: the cave dims, a glow grows round him */
static void dj_cut_under(int32_t rx, int32_t ry, uint32_t tm)
{
    int32_t t = dj.t, d = imin(imin(t, 500), DJC_END - t) * 130 / 500, k;
    galpha(imax(0, d)); grect(vx0(), 0, vx1() - vx0(), AC_H, th->bg);
    if (t > DJC_GATHER && t < DJC_HOP1)
        for (k = 0; k < 3; k++) {
            int32_t r = 10 + (t - DJC_GATHER) * 10 / 2000 + k * 5 + (ipulse(tm + (uint32_t)k * 120u, 500) >> 6);
            galpha(imax(0, 70 - k * 20) * imin(256, DJC_HOP1 - t) / 256);
            gdisc(rx, ry, r, th->caps[(tm / 150u + (uint32_t)k) % 5u]);
        }
    galpha(256);
}
/* over everything: the light spiralling in, the flash, the banner */
static void dj_cut_over(int32_t rx, int32_t ry, uint32_t tm)
{
    int32_t t = dj.t, k;
    if (t > DJC_GATHER && t < DJC_FLASH)
        for (k = 0; k < 12; k++) {               /* twelve motes, each later than the last, in a spiral onto him */
            int32_t p = iclamp((t - DJC_GATHER - k * 70) * 256 / 1200, 0, 256), r = 76 * (256 - p) / 256, a = k * 33066 + p * 384;   /* (each 150 degrees on from the last as they arrive: a pinwheel, not a line) */
            if (p <= 0 || p >= 256) continue;
            galpha(imin(256, p * 3)); gdisc(rx + ((icos(a) * r) >> 14), ry + ((isin(a) * r) >> 14), 2, th->caps[k % 5]);
        }
    if (t >= DJC_FLASH && t < DJC_FLASH + 320) { galpha((DJC_FLASH + 320 - t) * 256 / 320); grect(vx0(), 0, vx1() - vx0(), AC_H, AC_RGB(255, 255, 255)); }
    if (t >= DJC_BANNER) {                       /* DOUBLE JUMP! drops in with a bounce; how, under it */
        int32_t u = t - DJC_BANNER, a = ts(1, 3), big = imin(a + 2, 5), y, h, f = imin(256, imin(u * 256 / 200, (DJC_END - t) * 256 / 300));
        y = u < 300 ? -40 + u * 76 / 300 : 36 + ((isin(imin(u - 300, 400) * 82) * 6) >> 14) * (400 - imin(u - 300, 400)) / 400;
        h = 5 * big + 2 * TLH(a) + 20;
        galpha(f * 220 / 256); grect(14, y - 8, 212, h, th->panel);
        galpha(f); gbox(14, y - 8, 212, h, th->caps[(tm / 150u) % 5u]);
        gfit(121, y + 1, 200, TR(T_DJ_TITLE), th->bg, big);   /* (its shadow) */
        gfit(120, y, 200, TR(T_DJ_TITLE), th->caps[(tm / 150u) % 5u], big);
        gfit(120, y + 5 * big + 6, 200, TR(T_DJ_HOW1), th->text, a);
        gfit(120, y + 5 * big + 6 + TLH(a), 200, TR(T_DJ_HOW2), th->pad, a);
        galpha(256);
    }
    (void)k;
}
