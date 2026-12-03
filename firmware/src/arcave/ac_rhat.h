/* SPDX-License-Identifier: GPL-3.0-only */
/* The Hat in the music room (Ben, 2026-12-03: he replaced all of the room's lessons). The cave's Hat and his speech box
 * (hat_draw in ac_art.h, dlg_layout and dlg_draw in ac_cave.h: the same box, the same look), over the room.
 *
 * The first time Rock is in the room (RSEEN_HAT not yet in room_seen: a new save, or any save from before) he drifts in
 * and asks. PLAY breathes (yes), REC is lit (no); nothing else acts. No: he says where he is and floats off. Yes: two
 * pages, then the list of topics. HOME held anywhere in the room brings him back, straight to the list (from an
 * instrument, THE POOL or ALL FOUR: back in the room first, that topic chosen).
 *
 * The list: SELECT or any knob moves, PLAY picks, REC is THAT'S ALL. A topic heard is ticked (until the FM-1 is
 * switched off). After a topic he is back in the room with the list, the next one chosen.
 *   THE INSTRUMENTS    the room pans along the four; on PLAY after "ROLL UP" he takes Rock to the first instrument
 *                      (ROOTS' place, whatever stands there; the next free one if a friend plays it) and the picture goes
 *                      in on it. FX blinks, then LFO, ENV and ARP. After the last page: back out, the list
 *   THE POOL           the picture goes in on the pool. On the last page LFO blinks and the current turns (the stones
 *                      swirl; put back as it was after, and only when no friend shares the room)
 *   ALL FOUR AT ONCE   the four-way view, as HOME shows it
 *   MORE QUESTIONS?    the second page shows a QR code of the manual online (RH_QR, made by tools/gen_lang.py --qr-manual)
 *   THAT'S ALL         his goodbye; he floats off
 * While he talks the room plays on (its clock, its hits, the loop, friends) and only PLAY and REC (and in the list
 * SELECT and the knobs) act: the instrument, the pool or ALL FOUR he shows is opened for real, but its keys and knobs
 * are his. REC in a topic: the list again; in the opening pages: the list. Only on this FM-1's screen: a friend sees
 * nothing of him, and a tour never sits on a place a friend plays. */
enum { RHT_INST, RHT_POOL, RHT_FOUR, RHT_MORE, RHT_ALL, RHT_N };
enum { RHS_IN, RHS_ASK, RHS_NO, RHS_OPEN, RHS_LIST, RHS_TOPIC, RHS_BYE, RHS_OUT };
#define RH_DRIFT 700                             /* ms he takes to drift in or out */
static const uint16_t RHT_NAME[RHT_N] = {T_RH_TINST, T_RH_TPOOL, T_RH_TFOUR, T_RH_TMORE, T_RH_TALL};
static const uint16_t RHT_TEXT[RHT_N] = {T_RH_INST, T_RH_POOL, T_RH_FOUR, T_RH_MORE, T_RH_BYE};
#define RH_QR_N 33
static const uint8_t RH_QR[RH_QR_N][5] = {   /* https://mystic-arcave.github.io/FM-Arcave/machines/#manual: a row 5 bytes, bit x the module x (tools/gen_lang.py --qr-manual) */
    {0x7F, 0x82, 0xBD, 0xFC, 0x01}, {0x41, 0x1B, 0x14, 0x04, 0x01}, {0x5D, 0x4E, 0x31, 0x74, 0x01}, {0x5D, 0x0B, 0x0A, 0x74, 0x01},
    {0x5D, 0xF4, 0x9C, 0x74, 0x01}, {0x41, 0xE5, 0x56, 0x05, 0x01}, {0x7F, 0x55, 0x55, 0xFD, 0x01}, {0x00, 0xB0, 0x39, 0x01, 0x00},
    {0xDF, 0x57, 0xCA, 0xAB, 0x00}, {0xA2, 0x02, 0x8F, 0xC4, 0x01}, {0x48, 0x9B, 0x35, 0xA1, 0x00}, {0x3A, 0xCE, 0x74, 0x52, 0x00},
    {0x72, 0x8A, 0x42, 0x3A, 0x00}, {0xA5, 0x76, 0x9F, 0x8E, 0x01}, {0x56, 0xE6, 0x45, 0x90, 0x00}, {0x85, 0xB6, 0x79, 0x4D, 0x00},
    {0x52, 0xD4, 0x93, 0x9B, 0x00}, {0xB6, 0x04, 0x9F, 0xA4, 0x01}, {0x65, 0x98, 0x52, 0xA0, 0x00}, {0xAF, 0x4B, 0xE5, 0x5E, 0x00},
    {0xFC, 0x0E, 0x62, 0x9B, 0x00}, {0x27, 0x74, 0xBD, 0xA4, 0x01}, {0xF1, 0xE5, 0x51, 0xA9, 0x00}, {0x0D, 0xB5, 0xA8, 0x62, 0x00},
    {0x55, 0xD1, 0xE2, 0x1F, 0x01}, {0x00, 0x01, 0x19, 0x31, 0x01}, {0x7F, 0x9F, 0xE7, 0xF5, 0x00}, {0x41, 0xCE, 0x69, 0x71, 0x01},
    {0x5D, 0x0B, 0x16, 0x3F, 0x01}, {0x5D, 0x73, 0x9F, 0x93, 0x01}, {0x5D, 0xE3, 0xF3, 0x67, 0x00}, {0x41, 0x33, 0x60, 0x72, 0x00},
    {0x7F, 0xD5, 0xE6, 0xAD, 0x00}};

/* the room's camera back on Rock (after the pan) */
static void rh_cam(int32_t dt)
{
    int32_t tx = iclamp(rh.x - Q8(120), 0, Q8(RH_W - 240));
    rh.camx += (tx - rh.camx) * imin(160, dt) / 160;
}
/* Rock set down still on the floor where he is (the Hat has the room: Rock does not roll while he talks) */
static void rh_settle(void)
{
    rh.ride = -1; rh.vx = 0; rh.vy = 0; rh.g = 1; rh.drag = 0; rh.y = Q8(RH_FLOOR) - rock_rad(0);
    rh.x = iclamp(rh.x, Q8(RH_DOOR_X + 20), Q8(RH_W - 110));
}
/* his words' size (R4, Ben: halfway between the cave's box, ts(2, 4), and R1's small one, ts(1, 2)): in half steps,
   5 (2 and a half) at the medium text size, 3 at small and on BIG SCREEN, 6 (3) at large */
static int32_t rhat_sc2(void) { return ts(1, 2) + ts(2, 4); }
static void rhat_say(int text_id)
{
    dlg_ins = 0; dlg_sc2 = rhat_sc2(); dlg_open(T_HAT, text_id); dlg.top = 0;
    rhat.page = 0; rhat.pt = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: %s\n", fm1_ms, TX_EN[text_id]);
#endif
}
/* his box on page pg, its words coming in afresh (whole: at once, as OCT- shows the page before) */
static void rhat_goto(int32_t pg, int whole)
{
    dlg.page = (uint8_t)pg; dlg.win = 0; dlg.t = whole ? 100000 : 0; dlg.shown = 0; rhat.page = (uint8_t)pg; rhat.pt = 0; snd_ui(whole ? 67 : 72);
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: page %d\n", fm1_ms, (int)pg + 1);
#endif
}
/* the box's words come in as the cave's do; PLAY: all of the page, else the next boxful, else the next page. Returns 1
   when PLAY is pressed on the last page, all of it shown */
static int rhat_box(int32_t dt, int play)
{
    int32_t was;
    if (dlg.lang_seen != lang) { dlg.lang_seen = lang; dlg.win = 0; dlg.t = 100000; }
    dlg_layout(0, 0);
    dlg.t += dt; rhat.pt += dt;
    was = dlg.shown;
    dlg.shown = imin(dlg.total, dlg.t * 34 / 1000);
    if (dlg.shown > was && !(dlg.shown & 1) && dlg.t < 90000) sfx(57 + (int32_t)(ihash((uint32_t)(dlg.shown + dlg.total * 31)) * 5u >> 16) * 2, 0, 70, W_SQUARE, 1300, 2, 30);
    if (!play) return 0;
    if (dlg.shown < dlg.total) { dlg.t = 100000; return 0; }
    if (dlg.rest) { dlg.win = (uint16_t)(dlg.win + dlg.rest); dlg.t = 0; dlg.shown = 0; snd_ui(72); return 0; }
    {
        const char *p = TR(dlg.text_id);
        int32_t k = dlg.page + 1;
        while (k > 0 && *p) { if (*p == '|') k--; p++; }
        if (k == 0) { rhat_goto(dlg.page + 1, 0); return 0; }
    }
    return 1;
}
/* the picture goes in on station st (1..5), Rock set down by it; 0 if a friend plays it (the tour stays in the room) */
static int rhat_zoom(int st)
{
    if (!rn_free(st)) return 0;
    rh.x = Q8(RH_ST[st - 1]); rh_settle(); rh.camx = iclamp(rh.x - Q8(120), 0, Q8(RH_W - 240)); rh.near = (uint8_t)st;
    rh.want = (uint8_t)st; rh.zoom = 1; rh.closing = 0; rhat.zoomed = (uint8_t)st;
    if (!ui_quiet) { sfx(72, 0, 200, W_TRI, 2000, 4, 120); sfx(79, 70, 300, W_TRI, 2000, 4, 160); }
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: in on %s\n", fm1_ms, RH_WHO[st - 1] == RI_MIX ? "THE POOL" : RD[RH_WHO[st - 1]]->name);
#endif
    return 1;
}
/* the current turning, for the pool's last page (put back after) */
static void rhat_stir(int on)
{
    if (on && !rhat.stirred && !rn_act()) {
        rhat.stirred = 1; rhat.keep_stir = mx.stir; rhat.keep_stir_on = mx.stir_on;
        mx.stir_on = 1; if (mx.stir < 5) mx.stir = 5;
    } else if (!on && rhat.stirred) { rhat.stirred = 0; mx.stir = rhat.keep_stir; mx.stir_on = rhat.keep_stir_on; }
}
/* back in the room from what he showed: out of the instrument or the pool, ALL FOUR closed */
static void rhat_out_of(void)
{
#ifdef DINGHY_HOST
    if (rhat.zoomed) printf("%6u ms  the Hat: back out of what he showed\n", fm1_ms);
#endif
    rhat_stir(0);
    if (fw.on) fw.on = 0;
    if (rm.focus != RI_WALK) room_back();
    else if (rh.zoom && !rh.closing) { rh.zoom = 0; rh.want = 0; }
    rhat.zoomed = 0;
}
static void rhat_list(int row)
{
    rhat_out_of();
    rhat.st = RHS_LIST; rhat.row = (uint8_t)row; rhat.t = 0; rhat.wait = 0;
    dlg_ins = 0; dlg_sc2 = rhat_sc2(); dlg_open(T_HAT, T_RH_OPEN); dlg.top = 0; dlg.page = 1; dlg.t = 100000;   /* (the list's own words, whole) */
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: the list, %s chosen\n", fm1_ms, TX_EN[RHT_NAME[row]]);
#endif
}
static void rhat_close(void)
{
    if (!rhat.on) return;
    rhat_out_of();
    rhat.on = 0; dlg.on = 0; dlg_sc2 = 0; rhome.down = 0;
}
#ifdef DINGHY_HOST
/* (tests, RHFIT=1: every page he says, in every language, at every text size and on BIG SCREEN: its lines at his size,
   in how many boxfuls, each box's height and where it ends; "TOO LONG" when a box ends below y 120 at the top (THE
   INSTRUMENTS) or is taller than 130 at the bottom, or a word is wider than the box's line) */
static void rhat_fit(void)
{
    static const uint16_t T[] = {T_RH_ASK, T_RH_NO, T_RH_OPEN, T_RH_INST, T_RH_POOL, T_RH_FOUR, T_RH_MORE, T_RH_BYE};
    uint8_t keep_lw = lang_want, keep_ts = tsize, keep_dn = tsize_down, keep_top = dlg.top, keep_pg = dlg.page;
    uint16_t keep_id = dlg.text_id, keep_win = dlg.win;
    int32_t keep_sc2 = dlg_sc2, l, z, t, pg;
    for (z = 0; z < 4; z++)
        for (l = 0; l < 7; l++) {
            int32_t worst = 0, wt = 0, wp = 0, bad = 0;
            tsize = (uint8_t)(z < 3 ? z : 1); tsize_down = (uint8_t)(z == 3); lang_want = (uint8_t)l; lp_show();
            dlg_sc2 = rhat_sc2();
            for (t = 0; t < (int32_t)(sizeof T / sizeof T[0]); t++) {
                const char *q = TR(T[t]);
                int32_t np = 1;
                for (; *q; q++) np += *q == '|';
                for (pg = 0; pg < np; pg++) {
                    int32_t lines, h, bot, nb = 0, wide = 0;
                    const char *w;
                    dlg.text_id = T[t]; dlg.page = (uint8_t)pg; dlg.win = 0; dlg.top = T[t] == T_RH_INST;
                    dlg_layout(0, 0);
                    lines = dlg_wrap(0, 0, -1, 0, 0, 0, 0);
                    gt_half = (uint8_t)(dlg_sc2 & 1);    /* (a word wider than the line would be cut) */
                    for (w = dlg_buf; *w; ) {
                        char word[64]; int32_t n = 0;
                        while (*w == ' ' || *w == '\n') w++;
                        while (*w && *w != ' ' && *w != '\n' && n < 63) word[n++] = *w++;
                        word[n] = 0;
                        if (n && gtextw(word, dlg_scale()) > 216) wide = 1;
                    }
                    gt_half = 0;
                    do {                                 /* boxful by boxful, as PLAY shows them */
                        h = dlg_h(); bot = dlg.top ? 2 + h : 236; nb++;
                        if ((dlg.top && bot > 120) || h > 130 || wide) {
                            bad = 1;
                            printf("the Hat fit: TOO LONG size %d lang %d text %d page %d box %d: %d lines, box %d tall, to y %d%s\n", (int)z, (int)l, (int)t, (int)pg + 1, (int)nb,
                                   (int)lines, (int)h, (int)bot, wide ? ", a word too wide" : "");
                        }
                        if (dlg.rest) dlg.win = (uint16_t)(dlg.win + dlg.rest);
                    } while (dlg.rest && nb < 9);
                    if (nb > 1) printf("the Hat fit: size %d lang %d text %d page %d: %d lines in %d boxfuls\n", (int)z, (int)l, (int)t, (int)pg + 1, (int)lines, (int)nb);
                    if (lines > worst) { worst = lines; wt = t; wp = pg; }
                }
            }
            printf("the Hat fit: size %d lang %d scale %d.%d: at most %d lines (text %d page %d)%s\n", (int)z, (int)l, (int)(dlg_sc2 >> 1), (int)(dlg_sc2 & 1) * 5,
                   (int)worst, (int)wt, (int)wp + 1, bad ? "" : ", all fit");
        }
    lang_want = keep_lw; lp_show(); tsize = keep_ts; tsize_down = keep_dn; dlg.top = keep_top; dlg.page = keep_pg; dlg.text_id = keep_id; dlg.win = keep_win; dlg_sc2 = keep_sc2;
}
#endif
/* the first time in the room: he drifts in, then asks */
static void rhat_ask(void)
{
    rh_settle();
    rhat.on = 1; rhat.st = RHS_IN; rhat.t = 0; rhat.zoomed = 0; rhat.stirred = 0; dlg.on = 0;
#ifdef DINGHY_HOST
    if (getenv("RHFIT")) rhat_fit();
    printf("%6u ms  the Hat drifts in\n", fm1_ms);
#endif
}
/* HOME held in the room (from: where it was held, RI_WALK, an instrument, RI_MIX or RH_FOUR): he comes, straight to the
   list, the topic of that place chosen */
static void rhat_call(int from)
{
    int row = from < RI_N ? RHT_INST : from == RI_MIX ? RHT_POOL : from == RH_FOUR ? RHT_FOUR : RHT_INST;
    if (rm.focus != RI_WALK) room_back();
    fw.on = 0; rm.edit = 0; rm.menu = 0; mx.menu = 0;
    rh_settle();
    rhat.on = 1; rhat.zoomed = 0; rhat.stirred = 0;
    snd_ui(79); sfx(84, 60, 160, W_TRI, 1800, 3, 60);
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: called (HOME held)\n", fm1_ms);
#endif
    rhat_list(row);
}
static void rhat_topic(int k)
{
    rhat.topic = (uint8_t)k; rhat.st = RHS_TOPIC; rhat.t = 0;
    if (k == RHT_ALL) { rhat.st = RHS_BYE; rhat_say(T_RH_BYE); return; }
#ifdef DINGHY_HOST
    printf("%6u ms  the Hat: topic %s\n", fm1_ms, TX_EN[RHT_NAME[k]]);
#endif
    rhat_say(RHT_TEXT[k]);
    if (k == RHT_INST) dlg.top = 1;              /* (R3, Ben: the box in the top half, the instrument he goes in on under it) */
    if (k == RHT_POOL) rhat_zoom(3);
    if (k == RHT_FOUR) fw_open(RI_WALK);
}
/* the first free instrument along the room, from the door: its station (1..5), or 0 */
static int rhat_first(void)
{
    static const uint8_t ST[4] = {1, 2, 4, 5};
    int k;
    for (k = 0; k < 4; k++) if (rn_free(ST[k])) return ST[k];
    return 0;
}
static void rhat_tick(int32_t dt)
{
    int play = BDOWN(BTN_PLAY), rec = BDOWN(BTN_REC), back = BDOWN(BTN_OCT_DOWN);
    if (rhat.st != RHS_LIST) play |= BDOWN(BTN_OCT_UP);   /* (R3, Ben: OCT+ on as PLAY is, OCT- a page back, while he talks) */
    rhat.t += dt;
    if (rm_turned_t > 0) rm_turned_t -= dt;
    if (rm.note_t > 0) rm.note_t -= dt;
    /* the picture going in on what he shows, or back out of it */
    if (rh.closing) { rh.zoom -= dt; if (rh.zoom <= 0) { rh.zoom = 0; rh.closing = 0; rh.want = 0; } }
    else if (rh.zoom && rm.focus == RI_WALK) {
        rh.zoom += dt;
        if (rh.zoom >= 260) {
            if (!rn_sit(rh.want)) { rh.closing = 1; rh.zoom = 259; rhat.zoomed = 0; }   /* (a friend got there first) */
            else {
                rm.focus = (uint8_t)RH_WHO[rh.want - 1]; rm_turned_t = 0; rm.note_t = 0;
#ifdef DINGHY_HOST
                printf("%6u ms  the Hat: landed in %s\n", fm1_ms, rm.focus == RI_MIX ? "THE POOL" : RD[rm.focus]->name);
#endif
            }
        }
    }
    if (fw.on) fw_meter(dt);
    /* the lights: PLAY breathes (go on, yes), REC lit (enough, no); the buttons he names blink */
    {
        uint32_t bl = 0;
        if (rhat.st == RHS_TOPIC && rhat.topic == RHT_INST && rhat.page == 4) bl = 1u << BTN_FX;
        if (rhat.st == RHS_TOPIC && rhat.topic == RHT_INST && rhat.page == 5) bl = 1u << BTN_LFO | 1u << BTN_ENV | 1u << BTN_ARP;
        if (rhat.st == RHS_TOPIC && rhat.topic == RHT_POOL && rhat.page >= 4) bl = 1u << BTN_LFO;
        led_play_breathe = 1; led_btn_want |= 1u << BTN_REC;
        if ((rhat.pt / 300) % 2 == 0) led_btn_want |= bl;
#ifdef DINGHY_HOST
        { static uint32_t lb; if (bl != lb) { lb = bl; printf("%6u ms  the Hat: blinking%s%s%s%s\n", fm1_ms, bl >> BTN_FX & 1u ? " FX" : "", bl >> BTN_LFO & 1u ? " LFO" : "",
                                                     bl >> BTN_ENV & 1u ? " ENV" : "", bl >> BTN_ARP & 1u ? " ARP" : bl ? "" : " nothing"); } }
#endif
    }
    if (rm.focus == RI_WALK && !rh.zoom && !(rhat.st == RHS_TOPIC && rhat.topic == RHT_INST && rhat.page == 0)) rh_cam(dt);   /* (but for the pan, below) */
    switch (rhat.st) {
    case RHS_IN:
        if (rhat.t >= RH_DRIFT) { rhat.st = RHS_ASK; rhat.t = 0; rhat_say(T_RH_ASK); }
        break;
    case RHS_ASK:
        if (rec) {                               /* no: maybe later */
            room_seen |= RSEEN_HAT; room_save_now(); rhat.st = RHS_NO; rhat.t = 0; rhat_say(T_RH_NO); snd_ui(67);
        } else if (rhat_box(dt, play)) {         /* yes */
            room_seen |= RSEEN_HAT; room_save_now(); rhat.st = RHS_OPEN; rhat.t = 0; rhat_say(T_RH_OPEN); snd_chime(0);
        }
        break;
    case RHS_NO:
    case RHS_BYE:
        if (rhat_box(dt, play || rec) || (dlg.shown >= dlg.total && rhat.pt > 6000)) {
            rhat.st = RHS_OUT; rhat.t = 0; dlg.on = 0; snd_ui(67);
#ifdef DINGHY_HOST
            printf("%6u ms  the Hat floats off; instruments running %d%d%d%d\n", fm1_ms, ri[0].run, ri[1].run, ri[2].run, ri[3].run);
#endif
        }
        break;
    case RHS_OPEN:
        if (rec) rhat_list(RHT_INST);
        else { rhat_box(dt, play); if (rhat.page >= 1) rhat_list(RHT_INST); }   /* (its second page is the list's own words) */
        break;
    case RHS_LIST: {
        int32_t mv = in.any_knob;                /* (all seven: SELECT and the knobs) */
        if (mv) { rhat.row = (uint8_t)((rhat.row + RHT_N + (mv > 0 ? 1 : -1)) % RHT_N); snd_ui(64 + rhat.row * 2); }
        if (rec) rhat_topic(RHT_ALL);
        else if (play) rhat_topic(rhat.row);
        break;
    }
    case RHS_TOPIC: {
        int was = rhat.page, over;
        if (rhat.topic == RHT_INST && rhat.page == 0 && rm.focus == RI_WALK && !rh.zoom) {   /* the room pans along the four */
            int32_t span = Q8(RH_W - 240), q = imin(rhat.pt, 6000), a = icos(q * 65536 / 6000 / 2);
            rh.camx += ((span / 2 - ((span / 2) * a >> 14)) - rh.camx) * imin(160, dt) / 160;
        }
        if (rec) { snd_ui(67); rhat_list(rhat.topic); break; }
        if (rhat.wait) {                         /* THE INSTRUMENTS: back out in the room, and only then its last page */
            rhat_box(dt, 0);
            if (rm.focus == RI_WALK && !rh.zoom) { rhat.wait = 0; rhat_goto(6, 0); }
            break;
        }
        if (back) { if (dlg.win) rhat_goto(rhat.page, 1); else if (rhat.page) rhat_goto(rhat.page - 1, 1); }
        else if (rhat.topic == RHT_INST && rhat.page == 5 && play && rhat.zoomed && dlg.shown >= dlg.total && !dlg.rest) {
            rhat_out_of(); rhat.wait = 1; snd_ui(72);   /* (the picture comes back out first: R3, Ben) */
#ifdef DINGHY_HOST
            printf("%6u ms  the Hat: back out in the room before the last page\n", fm1_ms);
#endif
            break;
        }
        over = rhat_box(dt, play);
        if (rhat.topic == RHT_INST && was != rhat.page) {   /* in on an instrument for pages 3-6 (its buttons), out for the rest */
            int in_ = rhat.page >= 2 && rhat.page <= 5;
            if (in_ && !rhat.zoomed) { int st = rhat_first(); if (st) rhat_zoom(st); }
            else if (!in_ && rhat.zoomed) rhat_out_of();
        }
        if (rhat.topic == RHT_POOL) rhat_stir(rhat.page >= 4);
        if (over) {                              /* the topic heard: the room, the list, the next one chosen */
            rhat.heard |= (uint8_t)(1u << rhat.topic);
#ifdef DINGHY_HOST
            printf("%6u ms  the Hat: %s ticked\n", fm1_ms, TX_EN[RHT_NAME[rhat.topic]]);
#endif
            snd_chime(0);
            rhat_list((rhat.topic + 1) % RHT_N);
        }
        break;
    }
    default:                                     /* RHS_OUT: he floats off */
        if (rhat.t >= RH_DRIFT) { rhat.on = 0; dlg.on = 0; dlg_sc2 = 0; }
        break;
    }
}

/* ---------------------------------------------------------------- drawing him */
static int32_t rhat_box_h(void) { return dlg_h(); }   /* how tall dlg_draw makes the box */
static void rhat_qr(int32_t top)                 /* the manual's QR code, as big as fits over the box: from the screen's top
                                                    down to the box's top line, which may cover the white's last row (in
                                                    English 3 px modules, 99 px, with a quiet zone of two modules round it).
                                                    3 px at most: any bigger and the Hat, at its right, would cover it */
{
    int32_t m = iclamp((top + 1) / (RH_QR_N + 4), 2, 3), w = (RH_QR_N + 4) * m, x0 = 120 - w / 2, y0 = imax(0, (top + 1 - w) / 2), x, y;
    grect(x0, y0, w, w, HEXC(0xffffff));
    for (y = 0; y < RH_QR_N; y++)
        for (x = 0; x < RH_QR_N; x++)
            if (RH_QR[y][x >> 3] >> (x & 7) & 1u) grect(x0 + (x + 2) * m, y0 + (y + 2) * m, m, m, HEXC(0x000000));
    TCH_AT(x0, y0, w, w, TCH_LINK, 1);           /* (touch, the browser only: the page opens the manual in a new tab) */
}
/* the list (R4, Ben: a little see-through, PICK A TOPIC over it, the Hat right by it): the whole width, its bottom just
   over the key line; RH_LIST_A its blend, more solid than his box's 176 */
#define RH_LIST_A 208
#define RH_LIST_X 6
#define RH_LIST_W 228
#define RH_LIST_BOT 212
static int32_t rhat_list_sc(void)                /* one size for all the topics' names */
{
    int32_t sc = ts(1, 2), k;
    for (k = 0; k < RHT_N; k++) while (sc > 1 && gtextw(TR(RHT_NAME[k]), sc) > RH_LIST_W - 44) sc--;
    return sc;
}
static int32_t rhat_list_y(void) { return RH_LIST_BOT - (RHT_N * (TLH(rhat_list_sc()) + 6) + 8); }   /* its top */
static void rhat_list_draw(int32_t hx)           /* hx: the Hat's middle (the heading stays clear of him) */
{
    int32_t sc = rhat_list_sc(), w = RH_LIST_W, x = RH_LIST_X, rh_ = TLH(sc) + 6, h = RHT_N * rh_ + 8, y = RH_LIST_BOT - h, k;
    {   /* PICK A TOPIC: a tab on the list's top left, as the speech box's name is, shrunk to stay clear of the Hat */
        int32_t sn = ts(1, 2), tw, th_;
        const char *s = TR(T_RH_PICK);
        while (sn > 1 && gtextw(s, sn) > hx - 34 - x - 12) sn--;
        tw = gtextw(s, sn) + 12; th_ = 5 * sn + 8;
        galpha(RH_LIST_A); grect(x, y - th_ + 1, tw, th_, th->panel); galpha(256);
        gbox(x, y - th_ + 1, tw, th_, th->rim);
        gtext(x + 6, y - th_ + 5, s, th->caps[3], sn);
#ifdef DINGHY_HOST
        { static int32_t was; if (was != sn * 1000 + y) { was = sn * 1000 + y; printf("%6u ms  the Hat: heading %s at x %d y %d w %d h %d scale %d\n", fm1_ms, s, (int)x, (int)(y - th_ + 1), (int)tw, (int)th_, (int)sn); } }
#endif
    }
    galpha(RH_LIST_A); grect(x, y, w, h, th->panel); galpha(256);
    gbox(x, y, w, h, th->rim);
    TCH_COVER();
    for (k = 0; k < RHT_N; k++) {
        int32_t ry = y + 4 + k * rh_, sel = k == rhat.row;
        if (sel) { grect(x + 3, ry, w - 6, rh_ - 1, th->bg); gbox(x + 3, ry, w - 6, rh_ - 1, th->pad); }
        TCH_AT(x + 3, ry, w - 6, rh_ - 1, TCH_LINE, TCHL(k, sel, ENC_SELECT, ENC_SELECT, BTN_PLAY, 0));   /* (touch: a row chosen, again: picked) */
        if (rhat.heard >> k & 1u) {              /* heard: ticked */
            int32_t tx = x + 9, ty = ry + rh_ / 2;
            gline2(tx, ty, tx + 3, ty + 3, th->caps[2]); gline2(tx + 3, ty + 3, tx + 9, ty - 4, th->caps[2]);
        }
        gfit(120, ry + 3 + sc / 2, w - 44, TR(RHT_NAME[k]), sel ? th->text : th->mute, sc);
        if (k == RHT_ALL) { galpha(180); gtextr(x + w - 6, ry + rh_ / 2 - 4, "REC", th->mute, 1); galpha(256); }
    }
}
static void rhat_draw(void)
{
    int32_t top, hx, hy, k, bl;
    uint32_t tm = fm1_ms;
    if (rhat.st == RHS_IN || rhat.st == RHS_OUT) top = 180;
    else if (rhat.st == RHS_LIST) top = rhat_list_y();   /* (R3, Ben: with the list there, no box: only the list; R4: he sits on its top right) */
    else if (dlg.top) top = 2 + rhat_box_h() + 50;   /* (the box at the top: he floats under it, at its right) */
    else top = 236 - rhat_box_h();
    TCH_COVER();                                 /* (touch: the room under him is not touched while he talks; a tap is PLAY,
                                                    the YES/NO tag REC, the list's rows its rows) */
    TCH_AT(0, 0, 240, 240, TCH_IF(rhat.st != RHS_LIST && rhat.st != RHS_IN && rhat.st != RHS_OUT, TCH_BTN), BTN_PLAY);
    if (rhat.st == RHS_LIST) {
        int32_t w = gtextw(TR(T_RH_KEYS), 1) + 10;
        gveil(th->bg, 14); rhat_list_draw(206);
        grect(10, 218, w, 11, th->panel); gtext(15, 220, TR(T_RH_KEYS), th->mute, 1);
    }
    if (rhat.st == RHS_TOPIC && rhat.topic == RHT_MORE && rhat.page == 1) { gveil(th->bg, 20); rhat_qr(top); }
    /* the Hat: above the box at the right, bobbing; drifting in from the right, or off again */
    k = rhat.st == RHS_IN ? 256 - imin(256, rhat.t * 256 / RH_DRIFT) : rhat.st == RHS_OUT ? imin(256, rhat.t * 256 / RH_DRIFT) : 0;
    hx = 206 + ease8(k) * 70 / 256; hy = top - (rhat.st == RHS_LIST ? 6 : 12) + (tsin(tm, 16, 0) >> 12) - ease8(k) * 20 / 256;
#ifdef DINGHY_HOST
    if (rhat.st == RHS_LIST) {   /* (tests: where he sits by the list, without his bob) */
        static int32_t was = -1; int32_t y0 = hy - (tsin(tm, 16, 0) >> 12);
        if (was != y0 * 256 + hx) { was = y0 * 256 + hx; printf("%6u ms  the Hat: by the list at x %d y %d (bob 4), the list x %d to %d from y %d, blend %d\n",
                                                       fm1_ms, (int)hx, (int)y0, RH_LIST_X, RH_LIST_X + RH_LIST_W, (int)top, RH_LIST_A); }
    }
#endif
    bl = (tm % 4300u) < 180u ? iabs((int32_t)(tm % 4300u) - 90) * 256 / 90 : 256;
    galpha(34); gdisc(hx, hy - 6, 30, th->pad); galpha(256);
    hat_draw(hx, hy, 120, th->dark ? HEXC(0x0c1216) : th->hat, th->hat_eye, th->hat_pupil, bl, rhat.st == RHS_LIST ? -200 : -90, th->dark, th->hat_rim, 256);
#ifdef DINGHY_HOST
    {   /* (tests: where his box is, told when it changes) */
        static int32_t was = -2; int32_t now = rhat.st == RHS_IN || rhat.st == RHS_OUT || rhat.st == RHS_LIST || rhat.wait ? -1 : dlg.top ? 2 : 236 - rhat_box_h();
        if (now >= 0) now = now * 1000 + rhat_box_h();   /* (R4: told when its height changes too) */
        if (now != was) { was = now; if (now < 0) printf("%6u ms  the Hat: box hidden%s\n", fm1_ms, rhat.st == RHS_LIST ? " (the list alone)" : "");
                          else printf("%6u ms  the Hat: box at y %d to %d\n", fm1_ms, (int)(now / 1000), (int)(now / 1000 + now % 1000)); }
    }
#endif
    if (rhat.st == RHS_IN || rhat.st == RHS_OUT || rhat.st == RHS_LIST || rhat.wait) return;
    dlg_draw();
    if (rhat.st == RHS_ASK && dlg.shown >= dlg.total) {   /* PLAY: yes, REC: no */
        int32_t w = gtextw(TR(T_RH_YESNO), 1) + 10;
        grect(10, top - 12, w, 11, th->panel); gbox(10, top - 12, w, 11, th->pad);
        gtext(15, top - 10, TR(T_RH_YESNO), th->text, 1);
        TCH_AT(10, top - 12, w, 11, TCH_BTN, BTN_REC);
    }
}
