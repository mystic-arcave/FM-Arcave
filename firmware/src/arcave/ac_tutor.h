/* SPDX-License-Identifier: GPL-3.0-only */
/* HOME on the course: the controls, shown and then done. A lesson of five steps, each a little scene with Rock above a
 * line drawing of the FM-1 and the two hands that hold it; each is shown once (WATCH), then waits for the player to do
 * it on the real FM-1 (YOUR TURN: the scene answers the real knobs and keys) and is ticked off:
 *   roll        the left hand turns PRESETS: Rock rolls                         yours: any knob but ALGORITHM, 12 clicks
 *   hop         the right thumb, holding the bottom right corner, on a bottom key: a hop     yours: a bottom key
 *   big hop     the same thumb on a top key: a big hop                                       yours: a top key
 *   the jump    rolling over the white keys in a hill, a top key: Rock is thrown from the crest, lands on a glowing
 *               bounce mushroom and is thrown again: BONUS        yours: roll up onto the white keys, then any key
 *   or          the other grip, last: the right hand on KNOB 4, the left thumb on the keys   (only shown: on at its end,
 *               or at a key, knob or button)
 * The device and the hands are lit lines on the dark, as the Hat and Rock are. The knob hand pinches its knob and
 * twists it, lets go and twists again; the thumb waits just off its key, comes down on it (a ring goes out from under
 * it, three small strokes stand over the key) and lifts. At your turn the hands go out to the sides: the knob to use
 * glows, the keys to use are lit (on the drawing and on the FM-1), and the key pressed goes down on the drawing.
 * The words are the controls sheet's own ("BIG HOP = TOP KEYS": the word large over the scene, the rest
 * under the scene, over the device), so every language has them. The first step has a line of its own under its word:
 * TURN KNOB TO ROLL. The lesson's own engine (WATCH, YOUR TURN, DONE, the marks, ALL DONE) is below, shared with the
 * machines' (ac_mtutor.h). */

typedef struct { uint8_t grip, act; uint16_t ms; uint16_t tap[2]; uint8_t row[2]; } tu_step_t;
enum { TA_ROLL, TA_HOP, TA_JUMP, TA_SWAP };      /* tap: when the thumb presses (0: it does not); row: 1 bottom, 2 top */
#define TU_T_KEY 1500                            /* the jump: (its demo presses when Rock is up on the white keys) */
static const tu_step_t TU_STEP[5] = {
    {0, TA_ROLL, 2400, {0, 0}, {0, 0}},
    {0, TA_HOP, 1800, {550, 1300}, {1, 1}},   /* (later: the hand at the keys comes in first) */
    {0, TA_HOP, 1800, {300, 1050}, {2, 2}},
    {0, TA_JUMP, 4600, {TU_T_KEY, 0}, {2, 0}},
    {1, TA_SWAP, 3800, {1000, 2300}, {1, 2}},
};
#define TU_N 5
#define TU_LOOP 14400
#define TU_REACH 550                             /* how long before a press on the other row the thumb moves over */
#define TU_SLIDE 80                              /* the hands come in from the sides, and go out, when the grip changes */
#define TU_GY 68                                 /* the scene: its ground, and where it ends */
#define TU_SCENE_H 79
/* the jump's ground (scene px): flat, a hill with the white keys on its way up, its crest, a long slope down with the
 * bounce mushroom on it, flat again */
#define TU_KEY0 150
#define TU_KEY1 185
#define TU_CREST 190
#define TU_JEND 400
#define TU_MX 246                                /* the bounce mushroom (measured: where the course's physics lands a
                                                    throw from the keys at a lively roll) */
#define TU_CLOSE 104                             /* nearer the keys than this, a top key hops Rock over (the rescue hop) */
#define TU_MISS 24                               /* this far past the crest, not thrown: the jump missed, back to the start */
/* the FM-1, 150 x 90 at (45, 134), under the words, from a photograph of one */
#define TU_DX 45
#define TU_DY 134
static const uint8_t TU_SHARP_AFTER[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};   /* the white key each top key follows */
/* Every tutorial (this one and each machine's, ac_mtutor.h) is a lesson of steps, and each step comes in three parts:
 *   WATCH      the step's scene plays once, the hands on the drawn FM-1 doing what it asks
 *   YOUR TURN  the hands go; the knob or the keys to use glow, on the drawing and on the FM-1 itself, and the scene
 *              answers the real knobs and keys. It waits as long as it takes; left alone a while, it shows the step again
 *   DONE       a tick over the scene and on the step's mark, a chime; then the next step
 * A step that only tells (info) is its WATCH alone: it ticks itself off as its demo ends, and a key, a knob or a button
 * goes on at once. After the last, a card: all done. PLAY skips a step, HOME returns. A step's mark fills as its demo plays, then as it
 * is done (some ask for a few turns or presses). Once a demo has played out, pressing or turning cuts its replays short.
 * A lesson may also let the player take over during WATCH (tp_take, set around its tp_run): the first press or turn
 * that does what the step asks ends the demo there, counts, and the step is the player's, no YOUR TURN shown. */
enum { TP_WATCH, TP_TRY, TP_DONE, TP_END };
#define TP_DONE_MS 1200
#define TP_IDLE_MS 9000                          /* left alone this long at your turn: the step is shown again */
#define TP_SWAP_MS 800                           /* "YOUR TURN" over the scene as the hands go */
#define TP_LONG 100000
/* tp: the lesson's state, mm.h's mm_lesson_t (a loaded machine's lesson reads it as c->les), defined in ac_mmrun.h */
_Static_assert(TP_WATCH == MML_WATCH && TP_END == MML_END && TU_SCENE_H == MM_LES_H, "mm.h: a lesson's phases, its scene");
static void tp_go(int32_t step)
{
    tp.step = step; tp.phase = TP_WATCH; tp.pt = 0; tp.prev = -1; tp.idle = 0; tp.idle_max = TP_IDLE_MS; tp.seen = 0; tp.started = 0;
    tp.prog = 0; tp.goal = 1; tp.meter = 0; tp.ev = tp.kev = TP_LONG; tp.evk = -1;
}
static void tp_begin(void) { int k; tp.done = 0; for (k = 0; k < 8; k++) tp.v[k] = 0; tp_go(0); }
static int32_t tp_late;                          /* (set round a lesson's own tp_run and tp_overlay) ms a step that was done shows
                                                    what was done before its tick and its chime (Ben, 2026-12-15: "immediately
                                                    show you doing it followed by the check box") */
static int (*tp_take)(void);                     /* during WATCH: does this frame's input do what the step asks (0: no take-over) */
static void tp_after(int32_t n) { if (tp.step + 1 >= n) { tp.phase = TP_END; tp.pt = 0; } else tp_go(tp.step + 1); }
/* a frame of a lesson of n steps, whose step's demo lasts watch_ms: start() sets a step's own state the first time its
 * turn comes, live() answers the knobs and keys (in.* only at YOUR TURN; it goes on animating while DONE shows) */
static void tp_run(int32_t dt, int32_t n, int32_t watch_ms, int info, void (*start)(void), void (*live)(int32_t))
{
    int act = in.kdown || in.any_knob;
    tp.prev = tp.pt; tp.pt += dt;
    tp.ev = imin(TP_LONG, tp.ev + dt); tp.kev = imin(TP_LONG, tp.kev + dt);
    if (tp.phase == TP_END) return;
    if (BDOWN(BTN_PLAY)) { if (info) tp.done |= 1u << tp.step; snd_ui(79); tp_after(n); return; }   /* (OCT- and OCT+ are left alone: outside the title the keys' octave, or in UNDERSONG an emote) */
    if (tp.phase == TP_WATCH && info) {          /* only to watch: on at its end, or at once on a key, knob or button */
        uint32_t b = in.bdown & ~(1u << BTN_HOME | 1u << BTN_REC | 1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        if (tp.pt >= watch_ms || act || b) { tp.done |= 1u << tp.step; snd_ui(79); tp_after(n); }
        return;
    }
    if (tp.phase == TP_WATCH) {
        int take = act && tp_take && tp_take();  /* the player takes over: this press or turn counts (below), no banner */
        if (tp.pt < watch_ms && !(act && tp.seen) && !take) return;
        tp.seen = take ? 2 : 1; tp.phase = TP_TRY; tp.pt = 0; tp.prev = -1; tp.idle = 0;
        if (!tp.started) { tp.started = 1; tp.prog = 0; tp.meter = 0; tp.ev = tp.kev = TP_LONG; tp.evk = -1; start(); }
        if (!take) snd_ui(84);
    }
    if (tp.phase == TP_TRY) {
        tp.idle = act ? 0 : tp.idle + dt;
        live(dt);
        tp.meter = iclamp(tp.prog * 256 / imax(1, tp.goal), 0, 256);
        if (tp.prog >= tp.goal) { tp.phase = TP_DONE; tp.pt = 0; tp.done |= 1u << tp.step; if (!tp_late) snd_chime(1); }
        else if (tp.idle >= tp.idle_max) { tp.phase = TP_WATCH; tp.pt = 0; tp.prev = -1; }
        return;
    }
    live(dt);
    if (tp_late && tp.prev < tp_late && tp.pt >= tp_late) snd_chime(1);
    if (tp.pt >= TP_DONE_MS + tp_late) { tp_after(n); if (tp.phase == TP_END) snd_chime(1); }
}
#define TP_AT(ms) (tp.prev < (ms) && tp.pt >= (ms))   /* the demo has just passed ms */
static int tp_live(void) { return tp.phase == TP_TRY || tp.phase == TP_DONE; }
/* a tick, s across, a little bold */
static void tp_check(int32_t cx, int32_t cy, int32_t s, col_t c)
{
    gline2(cx - s / 2, cy, cx - s / 6, cy + s / 3, c); gline2(cx - s / 6, cy + s / 3, cx + s / 2, cy - s / 3, c);
    gline(cx - s / 2, cy + 1, cx - s / 6, cy + s / 3 + 1, c); gline(cx - s / 6, cy + s / 3 + 1, cx + s / 2, cy - s / 3 + 1, c);
}
/* the marks under a lesson's scene, one a step: ticked when done; the step on fills (white as its demo plays, in the
 * step's colour as it is done); to their left what the step is at: WATCH, or YOUR TURN, breathing */
static void tp_pips(int32_t n, int32_t y, int32_t watch_ms, col_t c, uint32_t tm)
{
    int32_t k, x0 = 120 - n * 8;
    for (k = 0; k < n; k++) {
        int32_t x = x0 + k * 16;
        if (tp.done >> k & 1u) { tp_check(x + 7, y, 9, th->pad); continue; }
        grect(x, y - 1, 14, 3, th->mute);
        if (k == tp.step && tp.phase != TP_END) {
            int32_t f = tp.phase == TP_WATCH ? tp.pt * 256 / imax(1, watch_ms) : tp.meter;
            grect(x, y - 1, 14 * iclamp(f, 0, 256) / 256, 3, tp.phase == TP_WATCH ? th->text : c);
        }
    }
    if (tp.phase == TP_WATCH || tp.phase == TP_TRY) {
        galpha(tp.phase == TP_TRY ? 150 + ipulse(tm, 1000) * 106 / 256 : 190);
        gtextr(x0 - 6, y - 2, TR(tp.phase == TP_WATCH ? T_TU_WATCH : T_TU_TURN), tp.phase == TP_WATCH ? th->text : c, 1);
        galpha(256);
    }
}
/* over the scene (its middle at cy): YOUR TURN as the hands go; the tick when a step is done */
static void tp_overlay(int32_t cy, col_t c)
{
    if (tp.phase == TP_TRY && tp.pt < TP_SWAP_MS && tp.seen == 1) {
        int32_t a = tp.pt < TP_SWAP_MS - 250 ? imin(256, tp.pt * 256 / 120) : (TP_SWAP_MS - tp.pt) * 256 / 250, sc = ts(2, 3);
        galpha(a * 3 / 4); grect(0, cy - 3 * sc - 3, AC_W, 5 * sc + 6, th->bg); SIDE_RECT(cy - 3 * sc - 3, 5 * sc + 6, th->bg);   /* (the band on to the edges: O17) */
        galpha(a); gfit(120, cy - 3 * sc + 1, 228, TR(T_TU_TURN), c, sc); galpha(256);
    }
    if (tp.phase == TP_DONE && tp.pt >= tp_late) {
        int32_t t = tp.pt - tp_late, a = imin(256, t * 256 / 150), r = 8 + 6 * ease8(imin(256, t * 256 / 260)) / 256;
        if (t > TP_DONE_MS - 250) a = imax(0, (TP_DONE_MS - t) * 256 / 250);
        galpha(a * 3 / 4); gdisc(120, cy, r + 5, th->bg);
        galpha(a); gcirc(120, cy, r + 5, th->pad); gcirc(120, cy, r + 4, th->pad);
        tp_check(120, cy, r * 3 / 2, th->pad);
        galpha(256);
    }
}
#if AC_MX
/* (the wide picture) a lesson's page on into the sides: its background, and stars as thick as the stage's (22 over its
 * 240 columns), placed over the widest side so a narrower margin only shows fewer of them; y in 0 .. h - 1 */
static void tu_side_stars(int32_t h)
{
    uint32_t k;
    AC_SIDES_BG(th->bg);
    for (k = 0; k < 30u; k++) gp(side_at(k, 913u), (int32_t)(ihash(k * 13u + 917u) % (uint32_t)h), th->mute);
}
#endif
/* the end of a lesson: every step ticked, Rock bouncing for joy, ALL DONE */
static void tp_end_card(int32_t n, col_t c, uint32_t tm)
{
    int32_t k, sc = ts(2, 4), b = (int32_t)(tm % 700u), hop = 4 * 18 * b / 700 * (700 - b) / 700;
    grect(0, 0, AC_W, AC_H, th->bg);
    for (k = 0; k < 22; k++) gp((int32_t)(ihash((uint32_t)k * 7u + 3u) % 240u), (int32_t)(ihash((uint32_t)k * 13u + 5u) % 200u), th->mute);
#if AC_MX
    tu_side_stars(200);                          /* (the wide picture: the page and its stars on to the edges) */
#endif
    for (k = 0; k < 6; k++) {                    /* rings going out, in the caps' colours */
        int32_t q = (int32_t)((tm + (uint32_t)k * 400u) % 2400u) * 256 / 2400;
        galpha(256 - q); gcirc(120, 70, 20 + q * 80 / 256, th->caps[k % 5]);
    }
    galpha(256);
    ghl(70, 170, 92, th->rim);
    prock_draw(120, 80 - hop, 300, (int32_t)tm * 30, (tm % 3100u) < 150u ? 30 : 256);
    gfit(120, 112, 228, TR(T_TU_ALL), c, sc);
    for (k = 0; k < n; k++) tp_check(120 - n * 8 + k * 16 + 7, 120 + 5 * sc + 10, 9, th->pad);
}
#define TU_WX 2000
static struct {
    rock_t r;
    int32_t drag, acc, camx, camy;               /* camx, camy: the scene's corner (Q8 scene px) */
    int32_t jkey, land_t;                        /* the jump: the demo's ms its key went down; ms since Rock came down (-1) */
    uint8_t ground, step, phase, thrown, exact, near, done, tapped;   /* thrown: off the keys (or hopped over); near: down on the
                                                    mushroom; tapped: a key of the row to use, this step */
} tus;
static int32_t tu_tap(int32_t step, int32_t u, int32_t *row)
{
    const tu_step_t *s = &TU_STEP[step];
    int k = s->tap[1] && u >= (int32_t)s->tap[1] - TU_REACH ? 1 : 0;
    if (s->act == TA_JUMP) { *row = 2; return tus.jkey >= 0 ? u - tus.jkey : -1000; }   /* (the demo's key: when Rock was on the keys) */
    *row = s->row[k];
    return s->tap[k] ? u - (int32_t)s->tap[k] : -1000;
}
/* The lesson's Rock is the course's own: rock_phys with the course's knob drag, a key's hop, a pad's throw and its
 * landing boost, and the rescue hop (ac_intro.h), on a ground of the lesson's own that land_y reads while a step runs or
 * is drawn (land_alt). The demo is that Rock too, its knob and keys worked by the lesson. Scene px x is world TU_WX + x:
 * clear of the course's walls and ends. The roll's ground goes round every 960 px (its bumps, its mushrooms). */
static int32_t tu_h16(int32_t i)                 /* the lesson's ground at scene px i, in 1/16 px */
{
    if (tus.ground && i < 0) return 16 * TU_GY - imin(i * i, 3600) * 16 / 20;   /* (behind the start a bank: he rolls back) */
    if (tus.ground) return 16 * TU_GY - 22 * 16 * smooth8(60, TU_CREST, i) / 256 + 70 * 16 * smooth8(TU_CREST, TU_JEND, i) / 256;
    return 16 * TU_GY + ((48 * isin(i * 2048 / 3)) >> 14);
}
static int32_t tu_land(int32_t x) { int32_t i = (x >> 8) - TU_WX, f = x & 255; return (tu_h16(i) * (256 - f) + tu_h16(i + 1) * f) >> 4; }
static int32_t tu_gy(int32_t i) { return tu_h16(i) >> 4; }
static int32_t tu_rx(void) { return (tus.r.x >> 8) - TU_WX; }   /* Rock along the scene, px */
static void tu_sim_reset(int ground)
{
    rock_t *r = &tus.r;
    int32_t k;
    for (k = 0; k < (int32_t)sizeof *r; k++) ((uint8_t *)r)[k] = 0;
    tus.ground = (uint8_t)ground; tus.drag = tus.acc = 0; tus.jkey = -1; tus.land_t = -1; tus.thrown = tus.exact = tus.near = tus.done = 0;
    land_alt = tu_land;
    r->x = Q8(TU_WX + (ground ? 10 : 1080)); r->y = land_y(r->x) - rock_rad(0); r->g = 1; r->coy = 13;
    land_alt = 0;
    tus.camx = ground ? 0 : r->x - Q8(TU_WX + 120); tus.camy = 0;
}
/* a frame of the lesson's Rock: turn, knob detents; hop, a key's hop (-1: none) */
static void tu_sim(int32_t dt, int32_t turn, int32_t hop)
{
    rock_t *r = &tus.r;
    int32_t knob, first = 1, t, air;
    land_alt = tu_land;
    drag_turn(&tus.drag, turn); knob = drag_push(tus.drag); drag_ease(&tus.drag, dt);
    r->jumped = r->touch = r->thud = 0;
    tus.acc += dt * 128;
    while (tus.acc >= 1000) {                    /* (down again: by a touch, or by coming within reach of the ground) */
        air = !r->g; tus.acc -= 1000; rock_phys(r, knob, first ? hop : -1); first = 0;
        if (tus.thrown && tus.land_t < 0 && (r->touch || (air && r->g && !r->jumped))) break;
    }
    if (tus.thrown && tus.land_t < 0 && r->g && !r->jumped) {   /* down from the throw: the course's landing boost, on the mushroom a big one */
        tus.near = tus.exact && iabs(tu_rx() - TU_MX) < 28;
        if (!r->touch) r->t_sl = land_sl(r->x);
        if (r->vx > 0) pad_boost(r, 1, tus.exact);
        tus.land_t = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  lesson: down at x %d, %s\n", fm1_ms, (int)tu_rx(), tus.near ? "on the bounce mushroom" : "beside the mushroom");
#endif
        if (tus.near) { sfx(67, 0, 800, W_SINE, 3400, 4, 220); sfx(79, 60, 600, W_SINE, 1800, 4, 220); snd_chime(1); }
    }
    while (tus.acc >= 1000) { tus.acc -= 1000; rock_phys(r, knob, -1); }
    if (tus.land_t >= 0) tus.land_t = imin(TP_LONG, tus.land_t + dt);
    if (!tus.ground && tu_rx() > 1500) { r->x -= Q8(960); tus.camx -= Q8(960); }   /* (the roll's ground: round again) */
    if (!tus.ground && tu_rx() < 500) { r->x += Q8(960); tus.camx += Q8(960); }
    land_alt = 0;
    t = r->x - Q8(TU_WX);
    tus.camx = tus.ground ? iclamp(t - Q8(100), 0, Q8(200)) : t - Q8(120);
    t = Q8(tu_gy(tu_rx()) - TU_GY);              /* the view keeps the ground under Rock where it was */
    tus.camy += (t - tus.camy) * imin(dt, 300) / 300;
    tus.camy = imin(tus.camy, r->y - Q8(12));    /* (a big hop: it goes up with him only near the top) */
}
/* the throw off the white keys that lands Rock on the bounce mushroom: of the course's 19 pad strengths, the one whose
 * flight, by the course's own physics, comes down nearest it */
static int32_t tu_aim(void)
{
    int32_t k, t, d, best = 0, bd = 0x7FFFFFFF;
    land_alt = tu_land;
    for (k = 0; k < 19; k++) {
        rock_t c = tus.r;
        rock_phys(&c, 0, k * 256 / 18); c.touch = 0;
        for (t = 0; t < 600 && !c.touch && !(t > 2 && c.g); t++) rock_phys(&c, 0, -1);
        d = iabs((c.x >> 8) - TU_WX - TU_MX);
        if (t < 600 && d < bd) { bd = d; best = k; }
    }
    land_alt = 0;
    return best * 256 / 18;
}
static int tu_on_keys(void) { int32_t x = tu_rx(); return tus.ground && x >= TU_KEY0 - 4 && x <= TU_KEY1 + 4; }
static int tu_can_throw(void) { int32_t x = tu_rx(); return tus.ground && !tus.thrown && tus.r.coy > 0 && x >= TU_CLOSE && x <= TU_KEY1 + 4; }
/* a top key in the jump: off the keys, aimed at the mushroom (the row that suits it: the course's bonus); short of
 * them but close, the course's rescue hop over the crest (no bonus) */
static void tu_throw(void)
{
    int32_t hop;
    if (tu_on_keys()) { tus.exact = 1; hop = tu_aim(); tus.acc = 1000; tu_sim(0, 0, hop); }   /* (the jump itself, at once) */
    else { land_alt = tu_land; climb_hop(&tus.r, Q8(TU_WX + TU_CREST), 1); land_alt = 0; tus.exact = 0; }
    tus.thrown = 1;
    snd_whoosh();
#ifdef DINGHY_HOST
    printf("%6u ms  lesson: thrown from x %d (%s)\n", fm1_ms, (int)tu_rx(), tus.exact ? "the keys" : "the rescue hop");
#endif
}
/* the demo's hands at work: the knob turned, and the keys pressed when the step says (the jump: when Rock is up on
 * the white keys) */
static void tu_demo(int32_t dt)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    int32_t u = tp.pt % s->ms, pu = tp.prev < 0 ? -1 : tp.prev % s->ms, every = s->act == TA_ROLL ? 70 : s->act == TA_JUMP ? 45 : 150, turn = 0, hop = -1, j;
    if (pu > u && s->act == TA_JUMP) { tu_sim_reset(1); pu = -1; }   /* (the demo again from its start) */
    if (u > 200 && u < (int32_t)s->ms - 300 && u / every != pu / every && !(s->act == TA_JUMP && (tus.thrown || tu_rx() >= TU_KEY0 + 16))) turn = 1;
    for (j = 0; j < 2; j++) if (s->act != TA_JUMP && s->tap[j] && pu < (int32_t)s->tap[j] && u >= (int32_t)s->tap[j]) hop = s->row[j] == 2 ? HOP_BIG : HOP_MID;
    if (s->act == TA_JUMP && !tus.thrown && tu_rx() >= TU_KEY0 + 16 && tus.r.coy > 0) {
        tus.jkey = u; JN_ON(); sfx(key_note(22), 0, 600, W_TRI, 2800, 6, 200); JN_OFF(); tu_throw();   /* (at the jump notes' level) */
    }
    tu_sim(dt, turn, hop);
}
static int tu_live;                              /* the scene being drawn is the player's: the knob and keys as they are */
static int32_t tu_want_knob, tu_pulse, tu_both;  /* tu_pulse: the row (1 bottom, 2 top, 3 both) breathing until it is tapped;
                                                    tu_both: 3 in the jump, where both rows light and either throws (Ben, 2026-12-15) */
#define TU_LATE 450                              /* the hop's tick waits until Rock is seen hopping */
#define TU_PULSE_MS 1600
static void tu_open(void) { tu_sim_reset(0); tus.step = 0; tus.phase = TP_WATCH; tus.tapped = 0; tu_pulse = 0; }
static void tu_start(void)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    if (s->act == TA_JUMP && (tp.seen != 2 || tus.thrown)) tu_sim_reset(1);   /* (your turn at the jump: from the foot of the
                                                    hill; taken over mid-demo, from where Rock is) */
    tp.goal = s->act == TA_ROLL ? 12 : 1;   /* (one right press is enough: Ben, 2026-12-15; it asked for two) */
}
static void tu_live_tick(int32_t dt)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    int32_t d = 0, k, hop = -1;
    if (tp.phase == TP_TRY) {
        d = in.any_knob - in.enc[ENC_ALGORITHM];   /* every knob but ALGORITHM rolls, as on the course */
        if (d) tp.kev = 0;
        if (in.kdown) {
            for (k = AC_NKEY - 1; k > 0 && !(in.kdown >> k & 1u); k--) ;
            tp.ev = 0; tp.evk = k; hop = in.hop;
            JN_ON(); sfx(key_note(k), 0, 600, W_TRI, 2800, 6, 200); JN_OFF();   /* (at the jump notes' level) */
        }
        switch (s->act) {
        case TA_ROLL: tp.prog = imin(tp.goal, tp.prog + iabs(d)); break;
        case TA_HOP: if (in.kdown && KEY_IS_SHARP[tp.evk] == (s->row[0] == 2)) tp.prog++; break;   /* the row it teaches */
        default:                                 /* the jump: roll up the hill; a key of either row on the white keys throws */
            if (in.kdown && tu_can_throw()) { tu_throw(); hop = -1; }
        }
    }
    tu_sim(dt, d, hop);
    if (s->act == TA_JUMP && tus.land_t >= (tus.near ? 900 : 400)) tp.prog = 1;   /* (down, and BONUS up a while) */
}
/* the row a step asks for: 1 the bottom keys, 2 the top, 3 both, 0 none */
static int32_t tu_want_row(const tu_step_t *s) { return s->act == TA_HOP ? s->row[0] : s->act == TA_JUMP || s->act == TA_SWAP ? 3 : 0; }
/* Help along the way. The wrong control (a key in the roll, the other row in a hop, a bottom key in the jump, or a top
 * key before Rock is on the white keys) puts a tip under the scene, in place of the step's line, and the control to
 * use flashes: three blinks of its row on the drawing and on the FM-1, arrows either side of the row (or a ring round
 * the knob). Left alone at YOUR TURN, it flashes again every few seconds, before the demo comes back. */
#define TU_TIP_MS 3200
#define TU_BLINK_MS 900
#define TU_NUDGE_MS 3500                         /* left alone this long at your turn: the control flashes again */
static int32_t tu_tip_t = TP_LONG, tu_tip_id, tu_blink_t = TP_LONG, tu_blink_what, tu_help_step = -1;   /* what: 1 bottom row, 2 top, 4 the knob */
static int32_t tu_hikey(void) { int32_t k; for (k = AC_NKEY - 1; k >= 0 && !(in.kdown >> k & 1u); k--) ; return k; }
static int32_t tu_knob(void) { return in.any_knob - in.enc[ENC_ALGORITHM]; }   /* every knob but ALGORITHM rolls */
static int tu_blinking(void) { return tu_blink_t < TU_BLINK_MS && (tu_blink_t / (TU_BLINK_MS / 6)) % 2 == 0; }
/* during the demo: the player's own press or turn that does what the step asks takes it over */
static int tu_take(void)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    int32_t k = tu_hikey();
    if (s->act == TA_ROLL || s->act == TA_JUMP) return tu_knob() != 0;
    return s->act == TA_HOP && k >= 0 && KEY_IS_SHARP[k] == (s->row[0] == 2);
}
/* this frame's wrong control: the tip to show (0: none), and what to flash */
static int tu_wrong(int32_t *what)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    int32_t k = tu_hikey();
    if (k < 0) return 0;
    switch (s->act) {
    case TA_ROLL: *what = 4; return T_TU_TIP_KNOB;
    case TA_HOP:
        if (KEY_IS_SHARP[k] == (s->row[0] == 2)) return 0;
        *what = s->row[0]; return s->row[0] == 2 ? T_TU_TIP_TOP : T_TU_TIP_LOW;
    case TA_JUMP:
        if (tp.phase == TP_TRY && tus.thrown) return 0;   /* (thrown: the rest is Rock's) */
        if (tp.phase == TP_TRY && !tu_can_throw()) { *what = 4; return T_TU_TIP_HILL; }
        return 0;
    default: return 0;
    }
}
static void tu_help_tick(int32_t dt)
{
    const tu_step_t *s = &TU_STEP[tp.step];
    int32_t id, what = 0, k;
    uint32_t m = 0;
    if (tu_help_step != tp.step || tp.phase == TP_END) { tu_help_step = tp.step; tu_tip_t = tu_blink_t = TP_LONG; }
    tu_tip_t = imin(TP_LONG, tu_tip_t + dt); tu_blink_t = imin(TP_LONG, tu_blink_t + dt);
    if (tp.phase == TP_DONE || tp.phase == TP_END) { tu_tip_t = TP_LONG; return; }
    if (in.kdown && (id = tu_wrong(&what)) != 0) { tu_tip_id = id; tu_tip_t = 0; tu_blink_t = 0; tu_blink_what = what; }
    /* done right: the tip fades and the flash stops (a right key; the knob, for the roll's tip; Rock on the white keys,
     * for the jump's) */
    else if ((in.kdown && s->act != TA_ROLL) || (tu_knob() && tu_tip_id == T_TU_TIP_KNOB) ||
             (tp.phase == TP_TRY && s->act == TA_JUMP && tu_on_keys() && tu_tip_id == T_TU_TIP_HILL)) {
        if (tu_tip_t < TU_TIP_MS - 300) tu_tip_t = TU_TIP_MS - 300;
        tu_blink_t = TP_LONG;
    }
    else if (tp.phase == TP_TRY && s->act != TA_SWAP && tp.idle >= TU_NUDGE_MS && (tp.idle - dt) / TU_NUDGE_MS != tp.idle / TU_NUDGE_MS) {
        tu_blink_t = 0;                          /* left alone: the control to use flashes again */
        tu_blink_what = s->act == TA_HOP ? s->row[0] : s->act == TA_JUMP && (tus.thrown || tu_on_keys()) ? 3 : 4;
    }
    if (tu_blinking() && (tu_blink_what & 3)) {   /* on the FM-1 itself: the row to use, bright */
        for (k = 0; k < AC_NKEY; k++) if (tu_blink_what >> KEY_IS_SHARP[k] & 1) m |= 1u << k;
        led_key_want |= m;
    }
}
static void tutor_tick(int32_t dt)
{
    const tu_step_t *s;
    int32_t j, row, age, k;
    uint32_t rowmask = 0;
    tp_take = tu_take; tp_late = TU_STEP[tp.step].act == TA_HOP ? TU_LATE : 0;
    tp_run(dt, TU_N, TU_STEP[tp.step].ms, TU_STEP[tp.step].act == TA_SWAP, tu_start, tu_live_tick);   /* (the other grip: only shown) */
    tp_take = 0; tp_late = 0;
    tu_help_tick(dt);
    if (tp.phase == TP_END) return;
    s = &TU_STEP[tp.step];
    if (tus.step != tp.step || tus.phase != tp.phase) {   /* a new step, or its demo again: the jump from the foot of its hill */
        int jump = s->act == TA_JUMP;
        if (jump && (tus.step != tp.step || tp.phase == TP_WATCH)) tu_sim_reset(1);
        else if (!jump && tus.ground) tu_sim_reset(0);
        if (tus.step != tp.step) tus.tapped = 0;
        tus.step = (uint8_t)tp.step; tus.phase = (uint8_t)tp.phase;
    }
    /* the jump missed (Ben, 2026-11-29): at YOUR TURN, Rock over the crest and on his way down without the throw (rolled
     * past the white keys): back to the foot of the hill to try again, both rows flashing */
    if (tp.phase == TP_TRY && s->act == TA_JUMP && !tus.thrown && tu_rx() > TU_CREST + TU_MISS) {
#ifdef DINGHY_HOST
        printf("%6u ms  lesson: the jump missed at x %d, back to the foot of the hill\n", fm1_ms, (int)tu_rx());
#endif
        tu_sim_reset(1); tus.tapped = 0; tp.idle = 0;
        tu_blink_t = 0; tu_blink_what = 3;
        sfx(55, 0, 260, W_TRI, 2400, 4, 140); sfx(48, 120, 420, W_TRI, 2400, 6, 140);
    }
    if (tp.phase == TP_WATCH) {                  /* the demo's sounds: a press is the key's own note, as on the course */
        for (j = 0; j < 2; j++)
            if (s->act != TA_JUMP && s->tap[j] && TP_AT((int32_t)s->tap[j])) { JN_ON(); sfx(key_note(s->row[j] == 2 ? 22 : 23), 0, 600, W_TRI, 2800, 6, 200); JN_OFF(); }   /* (the demo's, at the jump notes' level) */
        tu_demo(dt);
        /* on the FM-1 itself: the row being shown glows, and lights as the key goes down */
        age = tu_tap(tp.step, tp.pt % s->ms, &row);
        if (row) for (k = 0; k < AC_NKEY; k++) if (s->act == TA_JUMP || KEY_IS_SHARP[k] == (row == 2)) rowmask |= 1u << k;
        led_key_dim_want |= rowmask;
        if (age >= 0 && age < 220) led_key_want |= rowmask;
        return;
    }
    /* your turn: the keys to use glow on the FM-1, and light as they are pressed; the row to tap breathes, slowly, until
     * a key of it has been tapped (Ben, 2026-11-27) */
    row = tu_want_row(s);
    for (k = 0; k < AC_NKEY; k++) if (row >> KEY_IS_SHARP[k] & 1) rowmask |= 1u << k;
    if (tp.phase == TP_TRY && in.kdown && (row >> KEY_IS_SHARP[tu_hikey()] & 1)) tus.tapped = 1;
    tu_pulse = tp.phase == TP_TRY && !tus.tapped && (s->act == TA_HOP || s->act == TA_JUMP) ? row : 0;
    if (tu_pulse && ipulse((uint32_t)tp.pt, TU_PULSE_MS) > 150) led_key_want |= rowmask;
    led_key_dim_want |= rowmask;
    led_key_want |= in.keys;
}

/* the hands, as icons: a closed hand and the one or two digits doing the work, each a few round-ended pieces drawn as
 * one shape (one pixel larger in the line's colour, then in the dark: one outline round all of it, hiding what the
 * hand is over), and the knuckles of the closed fingers as short lines. One hand pinches the knob it turns; the other,
 * at the side of the keys, is a thumb pointing in from a closed hand. */
typedef struct { int32_t x0, y0, r0, x1, y1, r1; } tu_seg_t;
static void tu_seg(const tu_seg_t *q, int32_t g, col_t c)   /* a tapering bar, round at both ends, g larger */
{
    int32_t dx = q->x1 - q->x0, dy = q->y1 - q->y0, L = imax(1, (int32_t)isqrt((uint32_t)(dx * dx + dy * dy)));
    int32_t r0 = q->r0 + g, r1 = q->r1 + g, p[8];
    int32_t nx0 = (-dy * r0 * 256 / L + 128) >> 8, ny0 = (dx * r0 * 256 / L + 128) >> 8;
    int32_t nx1 = (-dy * r1 * 256 / L + 128) >> 8, ny1 = (dx * r1 * 256 / L + 128) >> 8;
    gdisc(q->x0, q->y0, r0, c); gdisc(q->x1, q->y1, r1, c);
    p[0] = q->x0 + nx0; p[1] = q->y0 + ny0; p[2] = q->x1 + nx1; p[3] = q->y1 + ny1;
    p[4] = q->x1 - nx1; p[5] = q->y1 - ny1; p[6] = q->x0 - nx0; p[7] = q->y0 - ny0;
    gpoly(p, 4, c);
}
/* an icon: pieces {x0, y0, r0, x1, y1, r1} and lines {x0, y0, x1, y1} around (0, 0), mirrored when s is -1, turned by
 * a (65536 a turn), drawn at (ox, oy), its outline al bright (256: fully) */
static void tu_icon(const int8_t (*pc)[6], int32_t n, const int8_t (*ln)[4], int32_t m, int32_t ox, int32_t oy, int32_t s, int32_t a, int32_t al)
{
    int32_t co = icos(a), si = isin(a), g, k, j;
    tu_seg_t q[6];
#define TU_TX(x, y) (ox + ((s * (x) * co - (y) * si + 8192) >> 14))
#define TU_TY(x, y) (oy + ((s * (x) * si + (y) * co + 8192) >> 14))
    for (k = 0; k < n; k++) {
        q[k].x0 = TU_TX(pc[k][0], pc[k][1]); q[k].y0 = TU_TY(pc[k][0], pc[k][1]); q[k].r0 = pc[k][2];
        q[k].x1 = TU_TX(pc[k][3], pc[k][4]); q[k].y1 = TU_TY(pc[k][3], pc[k][4]); q[k].r1 = pc[k][5];
    }
    for (g = 1; g >= 0; g--) { galpha(g ? al : 256); for (k = 0; k < n; k++) tu_seg(&q[k], g, g ? th->text : th->bg); }
    galpha(150);
    for (j = 0; j < m; j++) gline(TU_TX(ln[j][0], ln[j][1]), TU_TY(ln[j][0], ln[j][1]), TU_TX(ln[j][2], ln[j][3]), TU_TY(ln[j][2], ln[j][3]), th->text);
    galpha(256);
#undef TU_TX
#undef TU_TY
}
/* the pinch, round the knob's middle, as an OK sign tilted a little: the hand to the left of the knob (s = 1), the
 * first finger curling over the top of it and the thumb round under it, their tips meeting on its far side; the other
 * three fingers stand up behind the first, dimmer */
static const int8_t TU_PINCH[5][6] = {{-20, 1, 6, -19, 5, 6}, {-15, -4, 3, -8, -9, 3}, {-8, -9, 3, 0, -7, 3},
                                     {-15, 8, 3, -8, 10, 3}, {-8, 10, 3, 1, 6, 3}};   /* palm; finger; thumb */
static const int8_t TU_PINCH_B[3][6] = {{-22, -3, 2, -23, -10, 2}, {-18, -4, 2, -17, -13, 2}, {-14, -5, 2, -11, -13, 2}};
#define TU_TILT 2500
/* the thumb, round its tip, the hand to the right of it (s = 1): pointing left from a closed hand */
static const int8_t TU_TAP[2][6] = {{0, 0, 3, 13, -1, 4}, {19, 4, 7, 21, 7, 7}};
static const int8_t TU_TAP_L[3][4] = {{13, 5, 17, 5}, {13, 8, 17, 8}, {14, 11, 17, 11}};
static void tu_rbox(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, col_t c)   /* an outline, its corners cut */
{
    ghl(x + r, x + w - r, y, c); ghl(x + r, x + w - r, y + h - 1, c);
    grect(x, y + r, 1, h - 2 * r, c); grect(x + w - 1, y + r, 1, h - 2 * r, c);
    gline(x, y + r, x + r, y, c); gline(x + w - 1 - r, y, x + w - 1, y + r, c);
    gline(x, y + h - 1 - r, x + r, y + h - 1, c); gline(x + w - 1 - r, y + h - 1, x + w - 1, y + h - 1 - r, c);
}
/* a key: an outline with its slit; lit when its row is the one being shown, filled with the step's colour while it
 * is down (age: ms since it went down) */
static void tu_key(int32_t x, int32_t y, int32_t lit, int32_t age, col_t c)
{
    galpha(lit ? 256 : 120);
    tu_rbox(x, y, 6, 13, 1, lit ? th->pad : th->rim);
    grect(x + 2, y + 3, 1, 6, lit ? th->pad : th->rim);
    if (age >= 0 && age < 420) { galpha(imax(0, 256 - imax(0, age - 180) * 256 / 240)); grect(x + 1, y + 1, 4, 11, c); }
    galpha(256);
}
/* how far the thumb is down on its key, 0..256, from how long ago the key went down: it comes in, holds, lifts */
static int32_t tu_press(int32_t age)
{
    if (age < -220 || age >= 420) return 0;
    if (age < 0) { int32_t e = (age + 220) * 256 / 220; return e * e / 256; }
    if (age < 150) return 256;
    return 256 - (age - 150) * 256 / 270;
}
/* the device and the hands. grip 0: the left hand on PRESETS, the right thumb on the keys; 1: the right hand on KNOB 4,
 * the left thumb. turn: the knob is being turned; row: the row the thumb is over (rf: how far it has come there from
 * the other, 0..256); age: how long ago it pressed; slide, tslide: how far the knob hand and the key hand are out to the sides; c: the step's colour */
static void tu_device(int grip, int turn, int32_t row, int32_t rf, int32_t age, int32_t slide, int32_t tslide, col_t c, uint32_t tm)
{
    static const uint8_t KN[8][2] = {{12, 13}, {27, 13}, {12, 29}, {27, 29}, {85, 14}, {102, 14}, {120, 14}, {137, 14}};
    int32_t x0 = TU_DX, y0 = TU_DY, k, kn = grip ? 7 : 2, kx, ky, hw = grip ? 1 : 13, hs = grip ? 1 : 12, s = grip ? -1 : 1;
    int32_t da = 0, ka = -9000, kp[2][2], r, px, py, f, tx, ty;
    tu_rbox(x0, y0, 150, 90, 4, th->rim);
    /* the screen (the game on it is drawn by tu_mini) */
    tu_rbox(x0 + 39, y0 + 7, 35, 35, 2, th->rim);
    galpha(120);
    /* OCT- and OCT+, the two rows of buttons, the keys' bed */
    gbox(x0 + 12, y0 + 41, 9, 5, th->rim); gbox(x0 + 22, y0 + 41, 9, 5, th->rim);
    for (k = 0; k < 12; k++) gbox(x0 + 81 + (k % 6) * 10, y0 + 28 + (k / 6) * 10, 8, 8, th->rim);
    tu_rbox(x0 + 6, y0 + 51, 138, 35, 3, th->rim);
    for (k = 0; k < 8; k++) {                    /* the knobs: the one in the fingers is drawn after the hand */
        int32_t a = -9000 + k * 5000;
        if (k == kn) continue;
        gcirc(x0 + KN[k][0], y0 + KN[k][1], 4, th->rim);
        gline(x0 + KN[k][0], y0 + KN[k][1], x0 + KN[k][0] + ((3 * icos(a)) >> 14), y0 + KN[k][1] + ((3 * isin(a)) >> 14), th->rim);
    }
    galpha(256);
    /* the keys: sixteen below, eleven above in threes and twos; the row the thumb is over is lit (at your turn: the row
     * or rows to use, and the key the player pressed goes down, whichever it is) */
    {
        int32_t pw = hw, ps = hs, aw = row == 1 ? age : -1, as = row == 2 ? age : -1;
        if (tu_live && tp.evk >= 0) {
            int32_t j, nw = 0, ns = 0;
            for (j = 0; j < tp.evk; j++) { if (KEY_IS_SHARP[j]) ns++; else nw++; }
            if (KEY_IS_SHARP[tp.evk]) { ps = TU_SHARP_AFTER[imin(ns, 10)]; as = tp.ev; aw = -1; } else { pw = nw; aw = tp.ev; as = -1; }
        }
        /* (touch: the drawn keys are the keys, at your turn and in the demo alike) */
        for (k = 0; k < 16; k++) { tu_key(x0 + 11 + k * 8, y0 + 69, (row | tu_both) & 1, k == pw ? aw : -1, c); TCH_AT(x0 + 11 + k * 8 - 1, y0 + 68, 8, 15, TCH_KEY, R_LOW[k]); }
        for (k = 0; k < 11; k++) { tu_key(x0 + 15 + TU_SHARP_AFTER[k] * 8, y0 + 54, ((row | tu_both) & 2) != 0, TU_SHARP_AFTER[k] == ps ? as : -1, c); TCH_AT(x0 + 15 + TU_SHARP_AFTER[k] * 8 - 1, y0 + 53, 8, 15, TCH_KEY, R_TOP[k]); }
    }
    if (tu_live && tu_pulse) {                   /* the row to tap, breathing slowly until a key of it is tapped */
        galpha(ipulse((uint32_t)tp.pt, TU_PULSE_MS) * 200 / 256);
        if (tu_pulse & 2) for (k = 0; k < 11; k++) grect(x0 + 16 + TU_SHARP_AFTER[k] * 8, y0 + 55, 4, 11, c);
        if (tu_pulse & 1) for (k = 0; k < 16; k++) grect(x0 + 12 + k * 8, y0 + 70, 4, 11, c);
        galpha(256);
    }
    if (tu_blinking() && (tu_blink_what & 3)) {   /* the row to use, flashing, an arrow either side of it pointing in */
        int32_t ry = (tu_blink_what & 3) == 3 ? y0 + 61 : tu_blink_what & 2 ? y0 + 54 : y0 + 69, xy[6];
        if (tu_blink_what & 2) for (k = 0; k < 11; k++) grect(x0 + 16 + TU_SHARP_AFTER[k] * 8, y0 + 55, 4, 11, c);
        if (tu_blink_what & 1) for (k = 0; k < 16; k++) grect(x0 + 12 + k * 8, y0 + 70, 4, 11, c);
        xy[0] = x0 - 12; xy[1] = ry + 1; xy[2] = x0 - 3; xy[3] = ry + 6; xy[4] = x0 - 12; xy[5] = ry + 11; gpoly(xy, 3, c);
        xy[0] = x0 + 162; xy[2] = x0 + 153; xy[4] = x0 + 162; gpoly(xy, 3, c);
    }
    /* (touch: the drawn knobs, all but MASTER and ALGORITHM, each a ring dragged round as its knob) */
    TCH_AT(x0 + KN[1][0] - 12, y0 + KN[1][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[1][0], y0 + KN[1][1], 4, ENC_SELECT, 24));
    TCH_AT(x0 + KN[2][0] - 12, y0 + KN[2][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[2][0], y0 + KN[2][1], 4, ENC_PRESETS, 24));
    TCH_AT(x0 + KN[4][0] - 12, y0 + KN[4][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[4][0], y0 + KN[4][1], 4, ENC_KNOB1, 24));
    TCH_AT(x0 + KN[5][0] - 12, y0 + KN[5][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[5][0], y0 + KN[5][1], 4, ENC_KNOB2, 24));
    TCH_AT(x0 + KN[6][0] - 12, y0 + KN[6][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[6][0], y0 + KN[6][1], 4, ENC_KNOB3, 24));
    TCH_AT(x0 + KN[7][0] - 12, y0 + KN[7][1] - 12, 24, 24, TCH_RING, TCHR(x0 + KN[7][0], y0 + KN[7][1], 4, ENC_KNOB4, 24));
    /* the hand on the knob: it twists the knob a little way, lets go and takes a new hold, again and again */
    kx = x0 + KN[kn][0]; ky = y0 + KN[kn][1];
    if (turn) {
        int32_t ph = (int32_t)(tm % 700u), n = (int32_t)(tm / 700u), e;
        if (ph < 480) { e = ph * 256 / 480; e = e * (512 - e) / 256; da = 5000 * e / 256; ka += n * 5000 + da; }
        else { da = 5000 * (700 - ph) / 220; ka += n * 5000 + 5000; }   /* let go, turn back, take hold again */
    }
    {   /* each part with its own outline, back to front: the three fingers behind, the palm, the thumb, the finger */
        int32_t a = da - s * TU_TILT, hx = kx - s * slide;
        for (k = 0; k < 3; k++) tu_icon(&TU_PINCH_B[k], 1, 0, 0, hx, ky, s, a, 130);
        tu_icon(&TU_PINCH[0], 1, 0, 0, hx, ky, s, a, 256);
        tu_icon(&TU_PINCH[3], 2, 0, 0, hx, ky, s, a, 256);
        tu_icon(&TU_PINCH[1], 2, 0, 0, hx, ky, s, a, 256);
    }
    gdisc(kx, ky, 4, th->bg); gcirc(kx, ky, 4, turn ? c : th->rim);
    gline(kx, ky, kx + ((3 * icos(ka)) >> 14), ky + ((3 * isin(ka)) >> 14), turn ? c : th->rim);
    if (tu_live && tu_want_knob) {               /* your turn: the knob to use, glowing */
        galpha(110 + ipulse(tm, 900) * 146 / 256); gcirc(kx, ky, 7, c); gcirc(kx, ky, 8, c); galpha(256);
    }
    if (tu_blinking() && (tu_blink_what & 4)) {   /* the knob to use, flashing: rings going out from it */
        int32_t q = tu_blink_t % (TU_BLINK_MS / 3);
        gcirc(kx, ky, 7, c); gcirc(kx, ky, 8, c);
        galpha(256 - q * 256 / (TU_BLINK_MS / 3)); gcirc(kx, ky, 10 + q * 10 / (TU_BLINK_MS / 3), c); galpha(256);
    }
    /* the hand at the corner: its thumb waits just off the key, comes down on it and lifts */
    kp[0][0] = x0 + 11 + hw * 8 + 3; kp[0][1] = y0 + 69 + 6;
    kp[1][0] = x0 + 15 + hs * 8 + 3; kp[1][1] = y0 + 54 + 6;
    r = row == 2 ? 1 : 0;
    px = kp[1 - r][0] + (kp[r][0] - kp[1 - r][0]) * rf / 256; py = kp[1 - r][1] + (kp[r][1] - kp[1 - r][1]) * rf / 256;
    f = tu_press(age);
    tx = px + s * (1 + 7 * (256 - f) / 256); ty = py + 4 * (256 - f) / 256;
    tu_icon(TU_TAP, 2, TU_TAP_L, 3, tx + s * tslide, ty, s, 0, 256);
    if (!tu_live && age >= 0 && age < 420) {     /* the press: a ring out from under the thumb, three strokes over the key */
        int32_t fa = imax(0, 256 - imax(0, age - 180) * 256 / 240), rr = 8 + age * 12 / 420;
        galpha(imax(0, 256 - age * 256 / 420)); gcirc(px, py, rr, c);
        galpha(fa);
        for (k = -1; k <= 1; k++) gline(px + k * 4, py - 9 - age / 60, px + k * 6, py - 12 - age / 60, th->pad);
        galpha(256);
    }
}

static void tu_ground(int32_t x, int32_t y0, int32_t y1)
{
    int32_t k;
    gline(x, y0, x + 4, y1, th->rim);
#if AC_WINTER
    if (WN) wnc_tu_ground(x, y0, y1, x + (tus.camx >> 8), (uint32_t)sh.t);   /* (snow under the line) */
#endif
    for (k = 0; k < 2; k++)
        if (((x / 4 + k * 3) % (5 + k * 2)) < 3 + k) { galpha(150 - k * 50); gline(x, y0 + 3 + k * 4, x + 4, y1 + 3 + k * 4, th->bands[k]); galpha(256); }
}
#if AC_MX
/* (the wide picture) the lesson's ground on into the sides, a piece of 4 px at a time as the stage's, each kept to its side */
static void tu_ground_sides(int32_t cx)
{
    int32_t x;
    gclip_x(vx0(), 0);
    for (x = -4; x >= vx0() - 4; x -= 4) tu_ground(x, tu_gy(cx + x) - (tus.camy >> 8), tu_gy(cx + x + 4) - (tus.camy >> 8));
    gclip_x(AC_W, vx1());
    for (x = AC_W; x < vx1(); x += 4) tu_ground(x, tu_gy(cx + x) - (tus.camy >> 8), tu_gy(cx + x + 4) - (tus.camy >> 8));
    gclip_xall();
}
#endif
static void tu_rock(int32_t x, int32_t y, int32_t ang, uint32_t tm)
{
    prock_draw(x, y, 256, ang, (tm % 3100u) < 150u ? 30 : 256);
}
/* the scene: the lesson's Rock on its ground, the view following him (ground x and the view in scene px) */
#define TU_SX(x) ((x) - (tus.camx >> 8))
#define TU_SY(y) ((y) - (tus.camy >> 8))
static void tu_scene_roll(uint32_t tm)
{
    int32_t k, x, n0, cx = tus.camx >> 8;
    n0 = (cx - 40) / 96;
    for (k = n0; k < n0 + 5; k++) {              /* mushrooms along the way, glowing */
        int32_t wx = k * 96 + 30, sx = TU_SX(wx);
        if (sx < -30 || sx > 270) continue;
        mush_draw(sx, TU_SY(tu_gy(wx)) + 1, 100 + (int32_t)(ihash((uint32_t)(k % 10) + 40u) % 70u), th->caps[k % 5], th->stem, 128 + (tsin(tm, 20, k * 9000) >> 7));
    }
#if AC_MX
    for (k = (cx + vx0() - 40) / 96 - 1; k <= (cx + vx1() + 40) / 96; k++) {   /* (the wide picture: the ones past the stage's
                                                    reach, each kept to its side) */
        int32_t wx = k * 96 + 30, sx = TU_SX(wx);
        if (k < 0 || (k >= n0 && k < n0 + 5 && sx >= -30 && sx <= 270) || sx < vx0() - 30 || sx > vx1() + 30) continue;
        gclip_side(sx);
        mush_draw(sx, TU_SY(tu_gy(wx)) + 1, 100 + (int32_t)(ihash((uint32_t)(k % 10) + 40u) % 70u), th->caps[k % 5], th->stem, 128 + (tsin(tm, 20, k * 9000) >> 7));
    }
    gclip_xall();
#endif
    for (x = 0; x < 240; x += 4) tu_ground(x, TU_SY(tu_gy(cx + x)), TU_SY(tu_gy(cx + x + 4)));
#if AC_MX
    tu_ground_sides(cx);
#endif
    tu_rock(TU_SX(tu_rx()), TU_SY(tus.r.y >> 8), tus.r.th, tm);
}
static void tu_scene_jump(uint32_t tm)
{
    int32_t x, k, rx = tu_rx(), cx = tus.camx >> 8, sq = tus.near && tus.land_t >= 0 && tus.land_t < 250 ? 256 - tus.land_t * 256 / 250 : 0;
    int32_t jx = TU_SX(TU_MX), jy = TU_SY(tu_gy(TU_MX)) - 8;
    col_t jc = th->caps[0];
    for (x = 0; x < 240; x += 4) tu_ground(x, TU_SY(tu_gy(cx + x)), TU_SY(tu_gy(cx + x + 4)));
#if AC_MX
    tu_ground_sides(cx);
#endif
    mush_draw(TU_SX(22), TU_SY(TU_GY) + 1, 120, th->caps[2], th->stem, 128 + (tsin(tm, 20, 0) >> 7));
    mush_draw(TU_SX(TU_JEND + 30), TU_SY(tu_gy(TU_JEND + 30)) + 1, 90, th->caps[4], th->stem, 128 + (tsin(tm, 20, 20000) >> 7));
    for (x = TU_KEY0; x < TU_KEY1; x++) {        /* the white keys in the hill; the one under Rock goes down */
        int32_t key = (x - TU_KEY0) / 5, sink = 0;
        if ((x - TU_KEY0) % 5 == 4) continue;
        if (tus.r.g && iabs(rx - (TU_KEY0 + 2 + key * 5)) < 4) sink = 2;
        grect(TU_SX(x), TU_SY(tu_gy(x)) - 2 + sink, 1, 7, th->pad);
    }
    {   /* the bounce mushroom on the slope: a jelly cap, glowing, squashed as it throws */
        int32_t jrx = 15 * (256 + sq * 3 / 10) / 256, jry = 10 * (256 - sq * 4 / 10) / 256, y = jy + 3 * sq / 256;
        galpha(51 + sq / 3); gdisc(jx, y, 22, jc); galpha(256);
        gellf(jx, y, jrx, jry, jc, 1);
        for (k = -2; k <= 2; k++) {
            int32_t tx = jx + jrx * k / 3, sw = tsin(tm, 30, k * 10430) * 3 >> 14;
            gline(tx, y, tx + sw, y + 7 * jry / 10, jc); gline(tx + sw, y + 7 * jry / 10, tx, y + (12 + (tsin(tm, 20, k * 10430) >> 13)) * jry / 10, jc);
        }
        grect(jx - 7, y - 6, 2, 2, th->stem); grect(jx + 3, y - 8, 2, 2, th->stem);
    }
    tu_rock(TU_SX(rx), TU_SY(tus.r.y >> 8), tus.r.th, tm);
    if (tus.land_t >= 0 && tus.exact) {          /* rings from the mushroom, and the word the course gives for it */
        int32_t a = imin(256, tus.land_t * 256 / 700), sc = ts(2, 3);
        if (tus.near) for (k = 0; k < 3; k++) { galpha(imax(0, 256 - a) * (256 - k * 64) / 256); gcirc(jx, jy - 8, 8 + k * 7 + a * 40 / 256, th->caps[(k + 1) % 5]); }
        galpha(tus.land_t > 1400 ? imax(0, (1700 - tus.land_t) * 256 / 300) : imin(256, tus.land_t * 256 / 150));
        gfit(70, 6 + 2 * sc, 130, TR(T_BONUS), th->pad, sc);
        galpha(256);
    }
}
#undef TU_SX
#undef TU_SY

/* the FM-1's own screen: the game as it plays on it, very small. A third of the scene's size, following Rock: the
 * ground in hills, the glowing mushrooms, Rock rolling as the knob turns and hopping as the thumb presses; in the jump,
 * the hill with its white keys, the throw from the crest and the bounce mushroom */
#define TU_MW 33
static int32_t tu_mwx, tu_mwy;
static void tu_mp(int32_t x, int32_t y, col_t c)
{
    if (x >= 0 && x < TU_MW && y >= 1 && y < TU_MW) gp(tu_mwx + x, tu_mwy + y, c);
}
static void tu_mrock(int32_t x, int32_t y, int32_t ang)   /* Rock, five pixels across, a fleck of moss going round */
{
    int32_t i, j;
    for (j = -2; j <= 2; j++) for (i = -2; i <= 2; i++) if (i * i + j * j <= 5) tu_mp(x + i, y + j, th->rock_rim);
    tu_mp(x + ((icos(ang) + 8192) >> 14), y + ((isin(ang) + 8192) >> 14), th->moss);
}
static void tu_mmush(int32_t x, int32_t gy, col_t cap, int32_t glow)   /* a mushroom: a cap of three over a stem */
{
    galpha(glow / 3); tu_mp(x - 1, gy - 4, cap); tu_mp(x + 1, gy - 4, cap); tu_mp(x, gy - 5, cap); galpha(256);
    tu_mp(x, gy - 1, th->stem); tu_mp(x - 1, gy - 2, cap); tu_mp(x, gy - 2, cap); tu_mp(x + 1, gy - 2, cap); tu_mp(x, gy - 3, cap);
}
static int32_t tu_mground(int32_t wx)            /* the hills of the little screen, in its pixels from its ground line */
{
    return (isin(wx * 160) * 3 >> 14) + (isin(wx * 67 + 9000) * 2 >> 14);
}
static void tu_mini(uint32_t tm)
{
    int32_t c, k, wx, gy, cx, rx = tu_rx(), ry = tus.r.y >> 8, h;
    tu_mwx = TU_DX + 40; tu_mwy = TU_DY + 8;
    for (k = 0; k < 4; k++) tu_mp((int32_t)(ihash((uint32_t)k * 5u + 1u) % 33u), 2 + (int32_t)(ihash((uint32_t)k * 11u + 2u) % 9u), th->mute);
    if (!tus.ground) {
        int32_t hop = imax(0, tu_gy(rx) - 9 - ry);
        cx = rx;                                 /* Rock stays in the middle; the world goes by */
        for (c = 0; c < TU_MW; c++) {
            wx = cx + (c - 16) * 3; gy = 22 - tu_mground(wx);
            tu_mp(c, gy, th->rim);
            galpha(90); if ((wx / 3 + c) % 3) tu_mp(c, gy + 2, th->bands[0]);
            galpha(50); if ((wx / 3 + c) % 4 < 2) tu_mp(c, gy + 4, th->bands[1]);
            galpha(256);
        }
        for (k = (cx - 60) / 96 - 1; k <= (cx + 60) / 96 + 1; k++) {
            int32_t mx = 16 + (k * 96 + 30 - cx) / 3;
            if (k < 0) continue;
            tu_mmush(mx, 22 - tu_mground(k * 96 + 30), th->caps[k % 5], 128 + (tsin(tm, 20, k * 9000) >> 7));
        }
        tu_mrock(16, 22 - tu_mground(cx) - 3 - imin(hop, 60) / 3, tus.r.th);
        return;
    }
    cx = iclamp(rx, 60, TU_JEND);                /* the jump: the view follows Rock up the hill and over */
    for (c = 0; c < TU_MW; c++) {
        wx = cx + (c - 16) * 3; gy = 22 + (tu_gy(wx) - TU_GY) / 3;
        tu_mp(c, gy, th->rim);
        galpha(90); if ((wx / 3 + c) % 3) tu_mp(c, gy + 2, th->bands[0]);
        galpha(256);
        if (wx >= TU_KEY0 && wx < TU_KEY1) tu_mp(c, gy - 1, th->pad);   /* the white keys in the hill */
    }
    {   /* the bounce mushroom: a jelly cap of five, glowing, with its strands */
        int32_t mx = 16 + (TU_MX - cx) / 3, my = 22 + (tu_gy(TU_MX) - 8 - TU_GY) / 3, sq = tus.near && tus.land_t >= 0 && tus.land_t < 250;
        galpha(70); for (k = -3; k <= 3; k++) tu_mp(mx + k, my - 2, th->caps[0]); galpha(256);
        for (k = -2; k <= 2; k++) tu_mp(mx + k, my - 1 + sq, th->caps[0]);
        for (k = -1; k <= 1; k++) tu_mp(mx + k, my - 2 + sq, th->caps[0]);
        for (k = -2; k <= 2; k += 2) { tu_mp(mx + k, my + sq, th->caps[0]); tu_mp(mx + k + ((tm / 200u) & 1u), my + 1 + sq, th->caps[0]); }
        if (tus.near && tus.land_t >= 0) {       /* a ring going out from it */
            int32_t a = imin(256, tus.land_t * 256 / 600);
            h = 3 + a * 7 / 256;
            galpha(256 - a);
            for (k = 0; k < 24; k++) tu_mp(mx + ((h * icos(k * 2731) + 8192) >> 14), my - 2 + ((h * isin(k * 2731) + 8192) >> 14), th->caps[1]);
            galpha(256);
        }
    }
    tu_mrock(16 + (rx - cx) / 3, 22 + (ry - TU_GY) / 3, tus.r.th);
}

/* the foot, taking turns: HOME back, PLAY skips a step (and in a machine, REC back to the Arcave) */
static void tp_foot(int n, uint32_t tm)
{
    static const int ID[3] = {T_HELP_RETURN, T_TU_SKIP, T_REC_BACK};
    uint32_t f = (tm / 3000u) % (uint32_t)n;
    /* (touch: the foot is the button it names just now; at the end, HOME) */
    TCH_AT(0, tp.phase == TP_END ? 160 : 222, AC_W, tp.phase == TP_END ? 80 : 18, TCH_BTN, tp.phase == TP_END || f == 0u ? BTN_HOME : f == 1u ? BTN_PLAY : BTN_REC);   /* (at the end: the stacked way back) */
    if (tp.phase == TP_END) {                    /* all done: only the way back, large and stacked under the ticks, HOME in a box
                                                    as the button is (Ben, 2026-11-27) */
        const char *t = TR(T_TU_BACK);
        int32_t a, k, n, y, bw, lh, top = 120 + 5 * ts(2, 4) + 18;
        char ln[4][24];
        for (n = 0, k = 0; n < 4; t++) {         /* its lines: '|' between them */
            if (*t == '|' || !*t) { ln[n++][k] = 0; k = 0; if (!*t) break; }
            else if (k < 23) ln[n][k++] = *t;
        }
        for (a = ts(2, 3); a > 1; a--) {         /* as large as fits under the ticks and across */
            for (k = 0, y = 0; k < n; k++) { y += ln[k][0] == '@' && !ln[k][1] ? 9 * a + 2 * a : 5 * a + 2 * a; if (gtextw(ln[k], a) > 228) break; }
            if (k == n && y <= 238 - top) break;
        }
        bw = gtextw("HOME", a) + 6 * a;
        for (k = 0, y = 0; k < n; k++) y += ln[k][0] == '@' && !ln[k][1] ? 11 * a : 7 * a;
        y = top + (238 - top - y) / 2;
        galpha(170 + ipulse(tm, 1400) * 86 / 256);
        for (k = 0; k < n; k++) {
            if (ln[k][0] == '@' && !ln[k][1]) {  /* HOME, drawn as the button is */
                lh = 11 * a;
                grect(120 - bw / 2, y, bw, 9 * a, th->bg); gbox(120 - bw / 2, y, bw, 9 * a, th->pad); gbox(120 - bw / 2 + 1, y + 1, bw - 2, 9 * a - 2, th->pad);
                gtext(120 - bw / 2 + 3 * a, y + 2 * a, "HOME", th->pad, a);
            } else { lh = 7 * a; gtextc(120, y, ln[k], th->pad, a); }
            y += lh;
        }
        galpha(256);
        return;
    }
    galpha(150 + ipulse(tm, 1400) * 106 / 256);
    gfit(120, 231, 232, TR(ID[f]), f == 0u ? th->pad : f == 1u ? th->caps[3] : th->mute, 1);
    galpha(256);
}
static void tutor_draw(void)
{
    static const int IDS[3] = {T_HELP_ROLL, T_HELP_LOW, T_HELP_HIGH};
    int32_t step, u, k, n, sc, a, fade = 0, id, row, age, live = tp_live();
    uint32_t tm = (uint32_t)sh.t;
    const tu_step_t *st;
    const char *s, *rest;
    char word[40];
    col_t c;
    if (tp.phase == TP_END) { tp_end_card(TU_N, th->caps[0], tm); tp_foot(2, tm); return; }
    step = tp.step; st = &TU_STEP[step];
    u = tp.pt % st->ms;
    tu_live = live; tu_want_knob = st->act != TA_HOP; tu_both = st->act == TA_JUMP ? 3 : 0;
    if (live) { age = tp.ev; row = tu_want_row(st); }   /* your turn: Rock where the player has put him */
    else age = tu_tap(step, u, &row);
    c = st->act == TA_ROLL ? th->caps[0] : st->act == TA_JUMP ? th->pad : st->act == TA_SWAP ? th->caps[3] : th->caps[row == 2 ? 4 : 2];
    grect(0, 0, AC_W, AC_H, th->bg);
    TCH_AT(0, 0, AC_W, AC_H, TCH_IF(!live, TCH_SWIPE), TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), 0));   /* (touch: while it is shown, a tap skips it, as PLAY) */
    for (k = 0; k < 22; k++) gp((int32_t)(ihash((uint32_t)k * 7u + 3u) % 240u), (int32_t)(ihash((uint32_t)k * 13u + 5u) % 60u), th->mute);
#if AC_MX
    tu_side_stars(60);                           /* (the wide picture: the page to the edges; the scene's sky, ground and
                                                    mushrooms on into the sides; the hands, going out, are seen there) */
#endif
    gclip_y1 = TU_SCENE_H;
    if (tus.ground) tu_scene_jump(tm); else tu_scene_roll(tm);
#if AC_WINTER
    if (WN) wnc_snow_band(7100u, 10, 0, TU_SCENE_H, 22, 2);   /* (snow falling in the scene) */
#endif
    /* the demo's jump is another place: it fades in, and out again before your turn; so does the other grip's start */
    if (!live) {
        if (st->act == TA_JUMP) fade = u < 250 ? 256 - u * 256 / 250 : u > st->ms - 300 ? 256 - (st->ms - u) * 256 / 300 : 0;
        else if (st->act == TA_SWAP && u < 250) fade = 256 - u * 256 / 250;
    }
    if (fade > 0) { galpha(fade); grect(0, 0, AC_W, TU_SCENE_H, th->bg); SIDE_RECT(0, TU_SCENE_H, th->bg); galpha(256); }
    gclip_y1 = AC_H;
    /* the word, large: what this step's control does. One size for the three of them, in every language */
    sc = ts(2, 3);
    for (id = 0; id < 3; id++) {
        s = TR(IDS[id]);
        for (n = 0; s[n] && !(s[n] == ' ' && s[n + 1] == '=') && n < 38; n++) word[n] = s[n];
        word[n] = 0;
        while (sc > 1 && gtextw(word, sc) > 228) sc--;
    }
    rest = TR(st->act == TA_JUMP ? T_HELP_PADS : T_HELP_SWAP);
    if (st->act == TA_ROLL || st->act == TA_HOP) {
        s = TR(IDS[st->act == TA_ROLL ? 0 : st->row[0]]);
        for (n = 0; s[n] && !(s[n] == ' ' && s[n + 1] == '=') && n < 38; n++) word[n] = s[n];
        word[n] = 0;
        rest = s[n] ? s + n + 3 : s + n;
        if (st->act == TA_ROLL) rest = TR(T_HELP_TURN);   /* the first step says what to do, not which knobs */
        galpha(live ? 256 : imin(256, u * 256 / 200));
        gtextc(120, 4 + 2 * sc, word, c, sc);
        galpha(256);
    }
    tp_late = st->act == TA_HOP ? TU_LATE : 0; tp_overlay(42, c); tp_late = 0;
    /* where in the lesson it is: a mark for each step under the scene */
    tp_pips(TU_N, TU_SCENE_H + 1, st->ms, c, tm);
    {   /* the demo: the thumb moves to the top row as a step changes to it, and in the last step before its second press;
         * the hands go out to the sides and come back as the grip changes; the knob hand comes in first, alone.
         * Your turn: both hands go out to the sides (they are the player's now) */
        int32_t rf = 256, sl = 0, st_ = 0, e;
        if (live) {
            e = tp.phase == TP_TRY ? imin(300, tp.pt) : 300;
            sl = st_ = 2 * TU_SLIDE * e / 300 * e / 300;
            row = tu_want_row(st);
            if (st->act == TA_ROLL) st_ = 2 * TU_SLIDE;
        } else {
            if (step == 2) rf = imin(256, u * 256 / 300);
            if (st->tap[1] && st->row[1] != st->row[0] && u >= (int32_t)st->tap[1] - TU_REACH) rf = imin(256, (u - (int32_t)st->tap[1] + TU_REACH) * 256 / 300);
            if ((step == 0 || step == 4) && u < 350) { e = 350 - u; sl = TU_SLIDE * e / 350 * e / 350; }
            if ((step == 3 || step == 4) && u > st->ms - 300) { e = u - (st->ms - 300); sl = TU_SLIDE * e / 300 * e / 300; }
            /* the hand at the keys: away while the first step only turns the knob, in as the second begins */
            st_ = step == 0 ? 3 * TU_SLIDE / 2 : step == 1 && u < 300 ? TU_SLIDE * (300 - u) / 300 * (300 - u) / 300 : sl;
        }
        tu_device(st->grip, live ? tp.kev < 250 : st->act == TA_ROLL || st->act == TA_SWAP || (st->act == TA_JUMP && !tus.thrown),
                  row, rf, age, sl, st_, c, tm);
        tu_mini(tm);
    }
    /* under the scene, over the device: the rest of the line, in the size the settings ask for, on as many lines as it needs */
    {   /* (the wrong control: a tip in its place for a while, in the step's colour, with a little shake as it comes) */
        char buf[72];
        int tip = tu_tip_t < TU_TIP_MS;
        int32_t al = !tip ? 256 : tu_tip_t > TU_TIP_MS - 300 ? (TU_TIP_MS - tu_tip_t) * 256 / 300 : 256;
        int32_t dx = tip && tu_tip_t < 300 ? (tu_tip_t / 50 % 2 ? 3 : -3) * (300 - tu_tip_t) / 300 : 0;
        if (tip) rest = TR(tu_tip_id);
        for (n = 0; rest[n] && n < 70; n++) buf[n] = rest[n] == '\n' ? ' ' : rest[n];
        buf[n] = 0;
        a = ts(1, 2);
        while (a > 1 && gblock_h(232, buf, a) > 3 * TLH(a)) a--;
        k = gblock_h(232, buf, a);
        galpha(al);
        gblock(4 + dx, TU_SCENE_H + 5 + imax(0, (3 * TLH(ts(1, 2)) - k) / 2), 232, buf, tip ? c : th->text, a, 1);
        galpha(256);
    }
    tp_foot(2, tm);
    tu_live = 0;
}
