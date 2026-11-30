/* SPDX-License-Identifier: GPL-3.0-only */
/* Rock rolls in (THE GROUNDS, stage 4: docs/music-room-proposals/sound/BUILD.md). In an instrument of the music room,
 * PLAY held half a second swaps the hand for Rock: he rolls into the picture and onto the instrument's own ground
 * (its rdesc_t's ground), moved by the course's own rock_phys (ac_intro.h). SELECT, PRESETS and ALGORITHM roll him
 * (drag_turn), the bottom row hops him, the top row hops him high; KNOB 1-4 and every held button stay the
 * instrument's. What he does there, the instrument hears (its rdesc_t's rock: RIN_STEP before each step of his,
 * RIN_MOVED after it, RIN_IN, RIN_OUT) and it plays.
 *
 * Up to four Rocks in an instrument (rin[]): rin[0] is one's own; the others are kept for friends in the room
 * (whose: who, a seat), drawn with their seat's colour. (Stage 4 moves only one's own: a friend's Rock over the link
 * is a later stage's.) */
#define RIN_N 4
enum { RIN_IN, RIN_OUT, RIN_STEP, RIN_MOVED };
typedef struct {
    rock_t r;
    int32_t drag, acc, hop, jump, push, dir;      /* the knob drag; 1/128 s steps owed; a hop asked for (-1: none); this step's; the
                                                    instrument's own push (TILT); the way he was last going (1, -1) */
    uint8_t on, who, at;                          /* rolling in an instrument; whose (0: one's own, else a seat + 1); which (RI_...) */
} rin_t;
static rin_t rin[RIN_N];

#ifdef DINGHY_HOST
/* (tests: rockwx) a ground at RI_WX, a screen wide, must stand clear of what rock_phys clamps to on either course: the
   left end, the wall by the start, each course's end */
static void rin_wx_check(void)
{
    int ok = CO_XMIN + 64 < RI_WX && CO_WALLX + 64 < RI_WX && RI_WX + AC_W + 64 < (int)CO_SHORT.xstop && RI_WX + AC_W + 64 < (int)CO_RACE.xstop;
    printf("rockwx: the room's ground at %d..%d; the left end %d, the wall %d, the short course's end %d, the race's %d: %s\n",
           RI_WX, RI_WX + AC_W, CO_XMIN, CO_WALLX, (int)CO_SHORT.xstop, (int)CO_RACE.xstop, ok ? "clear of them all" : "NOT CLEAR");
}
#endif
static int rin_in(int inst) { return rin[0].on && rin[0].at == inst; }
static void rin_reset(rin_t *w, int inst)
{
    uint32_t k;
    for (k = 0; k < sizeof w->r; k++) ((uint8_t *)&w->r)[k] = 0;
    w->r.x = Q8(RI_WX - 10); w->r.y = Q8(40); w->r.vx = Q8(110);   /* (in from the left of the picture, rolling) */
    w->drag = 0; w->acc = 0; w->hop = -1; w->jump = -1; w->push = 0; w->dir = 1; w->at = (uint8_t)inst;
}
static void rin_enter(int inst)
{
    rin_reset(&rin[0], inst); rin[0].on = 1; rin[0].who = 0;
    if (RD[inst]->rock) RD[inst]->rock(0, RIN_IN);
    snd_ui(79);
#ifdef DINGHY_HOST
    printf("%6u ms  rock: rolls into %s, run %d\n", fm1_ms, RD[inst]->name, ri[inst].run);
#endif
}
static void rin_leave(void)
{
    int inst = rin[0].at;
    if (!rin[0].on) return;
    if (RD[inst]->rock) RD[inst]->rock(0, RIN_OUT);
    rin[0].on = 0;
    snd_ui(67);
#ifdef DINGHY_HOST
    printf("%6u ms  rock: rolls out of %s, run %d\n", fm1_ms, RD[inst]->name, ri[inst].run);
#endif
}
/* PLAY held half a second in an instrument: the hand and Rock swap (an instrument without a ground says so) */
static void rin_swap(int inst)
{
    if (rin_in(inst)) { rin_leave(); rm_say("ROCK", "ROLLS OUT"); }
    else if (!RD[inst]->rock_ok || !RD[inst]->ground || mi_on(inst)) {
        rm_say("ROCK", "CANNOT ROLL IN HERE YET"); snd_ui(55);
#ifdef DINGHY_HOST
        printf("%6u ms  rock: cannot roll into %s yet\n", fm1_ms, RD[inst]->name);
#endif
    } else { rin_leave(); rin_enter(inst); rm_say("ROCK", "IS IN"); }
}
/* 10 ms of his, in the instrument's world: rock_phys 128 times a second (the accumulator), the instrument told */
static void rin_step(int inst)
{
    const rdesc_t *d = RD[inst];
    rin_t *w = &rin[0];
    rock_t *r = &w->r;
    int32_t knob, sx;
    if (!rin_in(inst) || (rm.edit && rm.focus == inst)) return;   /* (EDIT: he waits where he is) */
    land_alt = d->ground;
    if (w->drag > 60) w->dir = 1;
    if (w->drag < -60) w->dir = -1;
    w->acc += 1280;
    while (w->acc >= 1000) {
        w->acc -= 1000; w->jump = w->hop; w->hop = -1;
        if (d->rock(0, RIN_STEP)) continue;      /* (the instrument has him: a sticky cap, the sieve) */
        knob = iclamp(drag_push(w->drag) + w->push, -256, 256);
        r->touch = 0;
        rock_phys(r, knob, w->jump);
        sx = (r->x >> 8) - RI_WX;
        if ((sx < 10 && r->vx < 0) || sx > AC_W - 10) {   /* the picture's ends: back he comes, and a push turns round */
            r->x = Q8(RI_WX + (sx < 10 ? 10 : AC_W - 10)); r->vx = sx < 10 ? iabs(r->vx) : -iabs(r->vx); w->dir = sx < 10 ? 1 : -1;
#ifdef DINGHY_HOST
            printf("%6u ms  rock: at the %s end, back he comes\n", fm1_ms, sx < 10 ? "left" : "right");
#endif
        }
        d->rock(0, RIN_MOVED);
    }
    land_alt = 0;
}
/* the controls while he is in (ri_tick): SELECT, PRESETS, ALGORITHM roll him (encs: nothing held, else they stay the
   instrument's); keys hop him. Takes them from in and the key bits */
static void rin_controls(int inst, uint32_t *low, uint32_t *top, int32_t dt, int encs)
{
    rin_t *w = &rin[0];
    if (!rin_in(inst)) return;
    if (encs) {
        drag_turn(&w->drag, in.enc[ENC_SELECT] + in.enc[ENC_PRESETS] + in.enc[ENC_ALGORITHM]);
        in.enc[ENC_SELECT] = in.enc[ENC_PRESETS] = in.enc[ENC_ALGORITHM] = 0;
    }
    drag_ease(&w->drag, dt);
    if (*low) w->hop = HOP_MID;
    if (*top) w->hop = HOP_BIG;
#ifdef DINGHY_HOST
    if (*low || *top) printf("%6u ms  rock: a hop (%s)\n", fm1_ms, *top ? "big" : "mid");
#endif
    *low = 0; *top = 0;
}
static void rin_draw(int inst)
{
    int i;
    for (i = 0; i < RIN_N; i++) {
        const rin_t *w = &rin[i];
        int32_t sx = (w->r.x >> 8) - RI_WX, sy = w->r.y >> 8;
        if (!w->on || w->at != inst) continue;
        if (!w->who) deco_rock_live(sx, sy, 256, w->r.th, (rm.t % 3100u) < 150u ? 30 : 256, pf.eq);
        else deco_rock_ex(sx, sy, 256, w->r.th, 256, pf.eq, rm.t, DU_COL[(w->who - 1) % 4u]);
    }
}
