/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: this FM-1 as the controller of the game in a browser (the PLAY page's PLAY WITH MY FM-1: web/emu/remote.js).
 * The browser runs the game and shows it. This FM-1 sends it the save it holds, then every button, key and knob, and
 * lights its keys and buttons as the browser's game lights them; whatever the browser saves comes back here and is
 * kept in this FM-1's flash. While it lasts the FM-1 shows a screen of its own and makes no sound.
 *
 * Like ARCAVE LINK (ac_sync.h), nothing but control changes on MIDI channel 16: no SysEx, so the browser build itself
 * can stand in for an FM-1 in the tests (tests/remote_test.mjs).
 *   to the FM-1   CC 78 n     hello, every half second (n 1-127: the page's own number); CC 78 0: goodbye
 *                 CC 80..92   the lights, 7 bits each: lit buttons (bit 14 of them PLAY lit, 15 PLAY breathing: 3),
 *                             lit keys (4), glowing keys (4), breathing buttons (2)
 *   from it       CC 70 2     here: the answer to every hello (this protocol's version: 2 sends CC 69)
 *                 CC 69 n     a save coming in, read so far: 0 when its length is read, then after every 16th CC 76
 *                             read, n = how many sixteens (mod 128). The page keeps no more than 40 CC 76 beyond it
 *                 CC 71 v     a button: its number (BTN_...), + 64 pressed
 *                 CC 72 v     a key (0 the lowest), + 64 pressed
 *                 CC 73 v     a knob: its number (ENC_...) * 16 + 8 + the detents turned (-8..7, never 0)
 *                 CC 79 r     what became of a save from the page: 1 kept, 2 not this FM-1's size (it needs the
 *                             page's version), 3 damaged on the way
 *   both ways     CC 74, 75   a save follows: its length in bytes, high 7 bits, then low
 *                 CC 76 v     its bytes, seven at a time: first their top bits (bit i: the group's byte i), then each
 *                             byte's low seven
 *                 CC 77 h, l  its end: the sum of its bytes (14 bits), high, then low
 * A hello with a new number (another page, or the page reloaded) has the save sent again. No hello for 3 s, or a
 * goodbye: the FM-1 is itself again, as after a power-on, with the save it now holds.
 * Its screen meanwhile is THE RING (ac_fmv.h): the game's music and the hands on this FM-1, and the game's news as words.
 * The save goes out four messages a millisecond at most: the USB ring holds 64 and is emptied at 2 kHz. Over
 * Bluetooth (bt_tx_room) it goes no faster than the radio empties its queue of 64, which a connection event takes a
 * dozen or so of. The page sends its own at two a millisecond by USB; by Bluetooth no faster than CC 69 says this
 * FM-1 has read it (remote.js): a computer can hand the radio six packets an event or more, and a full ring of 64
 * coming in drops. While one comes in this FM-1 draws nothing but the waves (ac_fmv.h), and those read the ring on
 * between their pieces and between the parts that go to the screen (fmr_mid), so it never waits a picture long. */

/* (protocol 3) The machine bank (ac_slots.h), for the site's MYSTIC MACHINES page, while the FM-1 is the page's:
 *   to the FM-1   CC 60 k     what the next save-shaped thing sent (CC 74..77) is: 0 a save; 1 + slot a piece of the
 *                             machine being loaded into that slot (answered with CC 79 like a save: 1 kept, 3 not)
 *                 CC 61 v     a command for the bank: 0 tell its state; else ac_slots.h's mb_cmd
 *   from it       CC 62 r     the command's answer (mb_cmd), once it is done (emptying a slot takes half a second)
 *                 CC 63 k     what the next save-shaped thing from the FM-1 is: 1 the bank's state (mb_info)
 *   (MM_API 3) mb_info's byte 10, 0 from older firmware: 8 + the three machines it carries itself (bits 0-2), + 16 no
 *   ledge holds a working machine, + 32 FINISHING THE INSTALL is showing (the install lock: the page goes on sending)
 * (protocol 4) The language place (ac_lang.h, docs/LANGUAGES.md), for the install page and the LANGUAGES page:
 *   to the FM-1   CC 61 112   empty the place for a pack to come (a sector a pass; CC 62 0 when it is empty)
 *                 CC 60 64    the next save-shaped thing is a piece of that pack, in order (CC 79: 1 kept, 3 not)
 *                 CC 61 113   that was all: CC 62 0 kept (and the game is in its language from now), 2 damaged or cut
 *                             short, 4 a format this firmware does not read, 5 longer than the place
 *                 CC 61 114   tell what the place holds: CC 63 2 and a save-shaped answer (lp_info)
 *                 CC 61 115   empty the place: English, until a pack comes */
/* (protocol 5) The Mystic Arcave profile (ac_profrec.h, docs/PROFILE.md), for the SAVES page and PLAY WITH MY FM-1:
 *   to the FM-1   CC 61 116   tell the profile's record as the place has it: CC 63 3 and a save-shaped answer (its head
 *                             and body, as written; none: length 0)
 *                 CC 61 117   the songs' record, the same way
 *                 CC 61 118-120   a sector of the place as it is (its first 3,840 bytes: a damaged place, for a backup)
 *                 CC 60 65    the next save-shaped thing is a profile's body: the rock put back (CC 79: 1 kept, 2 too long,
 *                             3 damaged, 4 not this firmware's to write: a newer format in the place, or a section it
 *                             must understand)
 *                 CC 60 66, 67   the next is song 1, song 2 (empty: the song emptied), the other kept as it is */
/* (protocol 6) A page that loads things and has no game (the install page, LANGUAGES, MYSTIC MACHINES, SAVES) says so:
 *   to the FM-1   CC 61 121   with every hello: this page has no game. The FM-1 shows CONNECTED, and LOADING with what
 *                             comes (a language, a save, a machine, an instrument), in place of ON THE COMPUTER. Not
 *                             answered. A page sends it only to an FM-1 that says 6 or more (an older one would answer
 *                             CC 62 1). A language coming shows LOADING whichever page sends it. */
/* (protocol 7) The game's music and news, for the FM-1's own screen meanwhile (THE RING, ac_fmv.h):
 *   to the FM-1   CC 40..51   notes, drums, the clock, the tempo, the place, words (ac_fmv.h has the table). Not
 *                             answered; a page sends them only to an FM-1 that says 7 or more */
#define FMR_PROTO 7u
#define FMR_ACT_MS 2500u                          /* LOADING stays this long after the last of it (the page's pauses between pieces) */
#define FMR_DONE_MS 2500u                         /* ... and LOADED this long after it is all in */
#define FMR_BUF 4096u                             /* the largest save taken (the game's is 3608 bytes: the room's places' slots, FX's settings, THE STEPPING STONES, the take's SOUNDs and QUALITIES, the machines' modes) */
#define FMR_LOST_MS 3000u

static void fmr_game_enter(void);                 /* arcave.c: the game set aside, its save written */
static void fmr_game_leave(void);                 /* arcave.c: the game as after a power-on */
static int fmr_game_keep(const uint8_t *p, uint32_t n);   /* arcave.c: a save from the page: 1 kept, 2 size, 3 damaged */
static uint32_t pr_rec(uint32_t what, const uint8_t **p);  /* ac_profrec.h: the profile's records, for the page */
static int pr_piece(uint32_t kind, const uint8_t *p, uint32_t n);   /* ac_profrec.h: a profile or a song from the page */

static struct {
    uint8_t on, nonce, msg;                      /* msg: 0 none, 1 saved (for a while), 2 this FM-1 needs an update */
    uint32_t t0, last_hello, msg_ms;
    uint32_t prev_btn, prev_keys;
    uint8_t lg[13];                              /* the lights as the page sent them, 7 bits a group */
    const uint8_t *tx;                           /* the save going out: tx_st 1 its length, 2 its bytes, 0 done */
    uint16_t tx_len, tx_n, tx_sum;
    uint8_t tx_st, tx_k;
    uint32_t tx_ms;
    uint16_t rx_len, rx_n, rx_sum, rx_ck, rx_m;  /* a save coming in (rx_m: its CC 76 read, for CC 69) */
    uint8_t rx_on, rx_k, rx_hdr, rx_hi, rx_ckn;
    uint8_t kind, tx_kind;                       /* what comes in (CC 60), what goes out (CC 63) */
    const uint8_t *sv; uint16_t sv_len;          /* the save, to send again to a new page */
    uint8_t page, act, done;                     /* (protocol 6) a page with no game; what is loading (FMS_LANG..), what
                                                    has just loaded (FMS_LANG, FMS_SAVE) */
    uint32_t act_ms, done_ms;
} fmr;
enum { FMS_GAME, FMS_PAGE, FMS_LANG, FMS_SAVE, FMS_MACH, FMS_INST };   /* the FM-1's screen meanwhile (fmr_shows) */
static uint8_t fmr_rxb[FMR_BUF];
/* (2026-12-11) while a save comes in, between pieces of the waves' picture (ac_mid): its bytes read on, so the ring of
 * 64 never fills while the picture is drawn and sent. The first message that is not the save's or the screen's is held
 * where it is (fmr_hold), and all after it wait in the ring: link_poll takes them in order after the picture */
static uint8_t fmr_hold[4];
static int fmr_rx(uint32_t d1, uint32_t d2);
static void fmr_mid(void)
{
    uint8_t st, d1, d2;
    while (!fmr_hold[0] && fmr.rx_on && midi_get(&st, &d1, &d2)) {
        if (st == 0xBFu && (d1 == 76u || (d1 >= 40u && d1 <= 51u))) (void)fmr_rx(d1, d2);
        else { fmr_hold[0] = 1; fmr_hold[1] = st; fmr_hold[2] = d1; fmr_hold[3] = d2; }
    }
}
/* (link_poll) the next message: one held by fmr_mid first */
static int link_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (fmr_hold[0]) { fmr_hold[0] = 0; *st = fmr_hold[1]; *d1 = fmr_hold[2]; *d2 = fmr_hold[3]; return 1; }
    return midi_get(st, d1, d2);
}
static void fmr_doing(uint32_t what) { fmr.act = (uint8_t)what; fmr.act_ms = fm1_ms; fmr.done = 0; }
static void fmr_did(uint32_t what) { fmr.act = 0; fmr.done = (uint8_t)what; fmr.done_ms = fm1_ms; }

/* (arcave.c, from fmr_game_enter) the controller from now on; the save at p goes out at once */
static void fmr_start(const void *p, uint32_t n)
{
    uint32_t i;
    fmr.on = 1; fmr.msg = 0; fmr.t0 = fm1_ms; fmr.rx_on = 0; fmr.page = 0; fmr.act = 0; fmr.done = 0;
    fmr.prev_btn = fm1_in.buttons & 0x3FFFu; fmr.prev_keys = fm1_in.notes & ((1u << AC_NKEY) - 1u);
    for (i = 0; i < 13u; i++) fmr.lg[i] = 0;
    for (i = 0; i < 7u; i++) (void)fm1_enc_take(i);   /* (a turn from before is not sent) */
    fmr.tx = fmr.sv = (const uint8_t *)p; fmr.tx_len = fmr.sv_len = (uint16_t)n; fmr.tx_st = 1; fmr.kind = 0; fmr.tx_kind = 0;
    fmv_reset(); fmv_words(FMW_PLACE, TR(T_RM_TITLE));   /* (THE RING, opening with where the game is: ON THE COMPUTER) */
    fb_all = 1;
}

/* a control change on channel 16 that is the remote's (from link_poll): CC 74..92 */
static int fmr_rx(uint32_t d1, uint32_t d2)
{
    if (d1 == 78u) {
        if (!d2) { if (fmr.on) fmr_game_leave(); return 1; }
        midi_send(0xBFu, 70u, FMR_PROTO);
        fmr.last_hello = fm1_ms;
        if (!fmr.on) { fmr.nonce = (uint8_t)d2; fmr_game_enter(); }
        else if (d2 != fmr.nonce) { fmr.nonce = (uint8_t)d2; fmr.tx = fmr.sv; fmr.tx_len = fmr.sv_len; fmr.tx_kind = 0; fmr.kind = 0; fmr.tx_st = 1; }   /* (a new page: the save again) */
        return 1;
    }
    if (d1 >= 40u && d1 <= 51u) { if (fmr.on) fmv_rx(d1, d2); return 1; }   /* (protocol 7: for the screen) */
    if (d1 == 60u || d1 == 61u) {                /* the machine bank */
        if (!fmr.on) return 1;
        if (d1 == 60u) fmr.kind = (uint8_t)d2;
        else if (!d2) { if (!fmr.tx_st) { fmr.tx_len = (uint16_t)mb_info(); fmr.tx = mb_infob; fmr.tx_kind = 1; fmr.tx_st = 1; } }
        else if (d2 == 114u) { if (!fmr.tx_st) { fmr.tx_len = (uint16_t)lp_info(); fmr.tx = lp_infob; fmr.tx_kind = 2; fmr.tx_st = 1; } }
        else if (d2 >= 116u && d2 <= 120u) { if (!fmr.tx_st) { fmr.tx_len = (uint16_t)pr_rec(d2 - 116u, &fmr.tx); fmr.tx_kind = 3; fmr.tx_st = 1; } }
        else if (d2 == 121u) fmr.page = 1;      /* (protocol 6: a page with no game; not answered) */
        else {
            int r = d2 >= 112u ? lp_cmd(d2) : mb_cmd(d2);
            if (r >= 0) midi_send(0xBFu, 62u, (uint32_t)r);
            if (d2 == 112u) fmr_doing(FMS_LANG);   /* (the place emptied for a pack to come) */
            else if (d2 == 113u) { if (r == 0) fmr_did(FMS_LANG); else fmr.act = 0; }
        }
        return 1;
    }
    if (d1 < 74u || d1 > 92u || d1 == 78u || d1 == 79u) return 0;
    if (!fmr.on) return 1;                        /* (not asked for: the page's messages to an FM-1 are only heard by one) */
    if (d1 >= 80u) { fmr.lg[d1 - 80u] = (uint8_t)d2; return 1; }
    if (d1 == 74u) { fmr.rx_hi = (uint8_t)d2; fmr.rx_on = 0; }
    else if (d1 == 75u) {
        fmr.rx_len = (uint16_t)((uint32_t)fmr.rx_hi << 7 | d2);
        fmr.rx_n = 0; fmr.rx_k = 0; fmr.rx_sum = 0; fmr.rx_ckn = 0; fmr.rx_on = 1; fmr.rx_m = 0;
        midi_send(0xBFu, 69u, 0u);
        if (fmr.kind == 64u) fmr_doing(FMS_LANG);   /* what this is, on the screen (a game's own saves: none) */
        else if (fmr.page && fmr.kind >= 1u && fmr.kind <= MM_NSLOT + MI_NSLOT) fmr_doing(fmr.kind - 1u < MM_NSLOT ? FMS_MACH : FMS_INST);
        else if (fmr.page && (!fmr.kind || (fmr.kind >= 65u && fmr.kind <= 67u))) fmr_doing(FMS_SAVE);
    } else if (d1 == 76u && fmr.rx_on) {
        if (!(++fmr.rx_m & 15u)) midi_send(0xBFu, 69u, (uint32_t)(fmr.rx_m >> 4) & 127u);
        if (fmr.rx_k == 0u) fmr.rx_hdr = (uint8_t)d2;
        else {
            uint8_t b = (uint8_t)(d2 | (uint32_t)((fmr.rx_hdr >> (fmr.rx_k - 1u)) & 1u) << 7);
            if (fmr.rx_n < FMR_BUF) fmr_rxb[fmr.rx_n] = b;
            fmr.rx_n++; fmr.rx_sum = (uint16_t)(fmr.rx_sum + b);
        }
        if (++fmr.rx_k == 8u || (fmr.rx_k > 1u && fmr.rx_n >= fmr.rx_len)) fmr.rx_k = 0;
    } else if (d1 == 77u && fmr.rx_on) {
        if (!fmr.rx_ckn) { fmr.rx_ck = (uint16_t)(d2 << 7); fmr.rx_ckn = 1; }
        else {
            int r;
            fmr.rx_ck |= (uint16_t)d2; fmr.rx_on = 0;
            if (fmr.rx_n != fmr.rx_len || (fmr.rx_sum & 0x3FFFu) != fmr.rx_ck) r = 3;
            else if (fmr.rx_len > FMR_BUF) r = 2;
            else if (fmr.kind == 64u) r = lp_chunk(fmr_rxb, fmr.rx_len);   /* (a piece of a language pack) */
            else if (fmr.kind >= 65u && fmr.kind <= 67u) r = pr_piece(fmr.kind, fmr_rxb, fmr.rx_len);   /* (the profile, a song) */
            else if (fmr.kind) r = mb_chunk(fmr.kind - 1u, fmr_rxb, fmr.rx_len);
            else r = fmr_game_keep(fmr_rxb, fmr.rx_len);
            midi_send(0xBFu, 79u, (uint32_t)r);
            if (fmr.act == FMS_SAVE && r == 1) fmr_did(FMS_SAVE);   /* (a page's save or rock put back: LOADED) */
            else if (fmr.act == FMS_MACH || fmr.act == FMS_INST) fmr.act_ms = fm1_ms;
            if (fmr.kind) ;                      /* (a piece of a machine: nothing to say on the screen) */
            else if (r == 1) { if (fmr.msg != 2u) fmr.msg = 1; fmr.msg_ms = fm1_ms; }
            else if (r == 2) fmr.msg = 2;
#ifdef DINGHY_HOST
            printf("%6u ms  remote: a save of %u bytes from the page: %s\n", fm1_ms, fmr.rx_len, r == 1 ? "kept" : r == 2 ? "not this size" : "damaged");
#endif
        }
    }
    return 1;
}

/* one press or release: the order is right if it was pressed and let go between two looks (or the other way) */
static void fmr_edges(uint32_t cc, uint32_t n, uint32_t cur, uint32_t prev, uint32_t down, uint32_t up)
{
    uint32_t i, press = (cur & ~prev) | down, lift = (prev & ~cur) | (down & ~cur) | up;
    for (i = 0; i < n; i++) {
        uint32_t p = press >> i & 1u, l = lift >> i & 1u;
        if (p && l && (cur >> i & 1u)) { midi_send(0xBFu, cc, i); midi_send(0xBFu, cc, i | 64u); }
        else { if (p) midi_send(0xBFu, cc, i | 64u); if (l) midi_send(0xBFu, cc, i); }
    }
}
/* every pass of the main loop while it lasts: the panel out at once, and the save a little at a time */
static void fmr_poll(void)
{
    uint32_t rel = 0, down, cur, e;
    int32_t budget = 4;
    if (!fmr.on) return;
    mb_poll();                                   /* (a slot of the machine bank being emptied: a sector a pass) */
    lp_poll();                                   /* (the language place, the same) */
    down = fm1_input_edges(&rel);
    cur = fm1_in.buttons & 0x3FFFu;
    fmr_edges(71u, 14u, cur, fmr.prev_btn, down & 0x3FFFu, rel & 0x3FFFu);
    fmr.prev_btn = cur;
    down = fm1_input_note_edges() & ((1u << AC_NKEY) - 1u);
    cur = fm1_in.notes & ((1u << AC_NKEY) - 1u);
    fmr_edges(72u, AC_NKEY, cur, fmr.prev_keys, down, 0);
    fmr.prev_keys = cur;
    for (e = 0; e < 7u; e++) {
        int32_t d = fm1_enc_take(e);
        if (d) fmv_knob(e, d);
        while (d) { int32_t s = iclamp(d, -8, 7); midi_send(0xBFu, 73u, e * 16u + (uint32_t)(8 + s)); d -= s; }
    }
    if (!fmr.tx_st || fm1_ms == fmr.tx_ms) return;
    fmr.tx_ms = fm1_ms;
    {   /* Bluetooth takes a dozen or so a connection event: only what its queue has room for, sixteen places kept free
         * for the answers to hellos, the panel and a save's result (a full queue drops) */
        uint32_t room = bt_tx_room();
        if (room < 16u + 4u) budget = (int32_t)room - 16;
    }
    while (budget > 0 && fmr.tx_st) {
        if (fmr.tx_st == 1u) {
            if (fmr.tx_kind) { midi_send(0xBFu, 63u, fmr.tx_kind); budget--; }
            midi_send(0xBFu, 74u, (uint32_t)fmr.tx_len >> 7 & 127u); midi_send(0xBFu, 75u, fmr.tx_len & 127u);
            fmr.tx_st = 2; fmr.tx_n = 0; fmr.tx_k = 0; fmr.tx_sum = 0; budget -= 2;
        } else if (fmr.tx_n >= fmr.tx_len) {
            midi_send(0xBFu, 77u, (uint32_t)fmr.tx_sum >> 7 & 127u); midi_send(0xBFu, 77u, fmr.tx_sum & 127u);
            fmr.tx_st = 0; fmr.tx_kind = 0; budget -= 2;
        } else if (fmr.tx_k == 0u) {              /* the next seven bytes' top bits */
            uint32_t h = 0, i;
            for (i = 0; i < 7u && fmr.tx_n + i < fmr.tx_len; i++) h |= (uint32_t)(fmr.tx[fmr.tx_n + i] >> 7) << i;
            midi_send(0xBFu, 76u, h); fmr.tx_k = 1; budget--;
        } else {
            uint8_t b = fmr.tx[fmr.tx_n];
            midi_send(0xBFu, 76u, b & 127u); fmr.tx_sum = (uint16_t)(fmr.tx_sum + b); fmr.tx_n++; budget--;
            if (++fmr.tx_k == 8u || fmr.tx_n >= fmr.tx_len) fmr.tx_k = 0;
        }
    }
}

/* the widest word of s at scale a (a word is never broken across lines: the text is made smaller instead) */
static int32_t fmr_word_w(const char *s, int32_t a)
{
    char w[40];
    uint32_t n = 0;
    int32_t best = 0;
    for (;; s++) {
        if (*s && *s != ' ' && n < sizeof w - 1u) { w[n++] = *s; continue; }
        w[n] = 0; best = imax(best, gtextw(w, a)); n = 0;
        if (!*s) return best;
    }
}
/* the screen while a page's game is played from here: THE RING (ac_fmv.h), and at its foot, small, what only this FM-1
 * knows: a save of the page's kept, or that it cannot keep one */
static void fmr_ring(void)
{
    fmv_step(); fmv_draw();
#ifdef DINGHY_HOST
    { static uint32_t was = 99; if (was != 0u) { was = 0; printf("%6u ms  remote: the screen shows THE RING\n", fm1_ms); } }
#endif
    if (fmr.msg == 2u) gfoot(236, TR(T_RM_UPDATE), FMV_WHITE, FMV_BG, ts(1, 2));
    else if (fmr.msg == 1u && fm1_ms - fmr.msg_ms < 1800u) {
        int32_t age = (int32_t)(fm1_ms - fmr.msg_ms);
        gamul(age < 1400 ? 256 : 256 - (age - 1400) * 256 / 400);
        gfit(120, 225, 108, TR(T_RM_SAVED), HEXC(0x7FE08A), 1);
        gamul(256);
    }
}
/* what the FM-1's screen shows now: FMS_GAME (the game is on the computer), FMS_PAGE (a page with no game, nothing coming),
 * or what is loading (FMS_LANG..FMS_INST); *done: FMS_LANG or FMS_SAVE when LOADED is up for it */
static uint32_t fmr_shows(uint32_t *done)
{
    uint32_t d = fmr.done && fm1_ms - fmr.done_ms < FMR_DONE_MS ? fmr.done : 0u;
    if (done) *done = d;
    if (fmr.act && (fm1_ms - fmr.act_ms < FMR_ACT_MS || fmr.rx_on || lpw.ask)) return fmr.act;
    if (d) return d;
    return fmr.page ? FMS_PAGE : FMS_GAME;
}
/* the FM-1's own screen meanwhile: the computer up above with the game's name on it, signals rising to it from Rock.
 * For a page with no game: CONNECTED on it; while something loads, LOADING, the signals coming down to Rock, and what it
 * is at the foot (a language: how much of it is in, under the computer); then LOADED */
static void fmr_draw(void)
{
    uint32_t tm = fm1_ms - fmr.t0, i, done, s = fmr_shows(&done);
    int32_t ry = 152 + ((tsin(tm, 9, 0) * 3) >> 14), a = ts(3, 3), h;
    int load = s >= FMS_LANG && !done, still = s == FMS_PAGE || done;
    const char *title = TR(done ? T_LD_DONE : load ? T_LD_TITLE : T_PG_TITLE);
    if (s == FMS_GAME) { fmr_ring(); return; }   /* (a page with a game: THE RING) */
#ifdef DINGHY_HOST
    static uint32_t was = 99;
    if (s * 8u + done != was) { was = s * 8u + done; printf("%6u ms  remote: the screen shows %s\n", fm1_ms, title); }
#endif
    grect(0, 0, AC_W, AC_H, th->bg);
    gbox(40, 8, 160, 76, th->caps[0]); gbox(41, 9, 158, 74, th->caps[0]);   /* the computer's screen */
    grect(112, 84, 16, 8, th->caps[0]); grect(92, 92, 56, 3, th->caps[0]);   /* its stand */
    while (a > 1 && (gblock_h(146, title, a) > 62 || fmr_word_w(title, a) > 146)) a--;                    /* (the name, as large as fits, on its screen) */
    h = gblock_h(146, title, a);
    gblock(47, 46 - h / 2, 146, title, th->text, a, 1);
    for (i = 0; i < 3u && !still; i++) {         /* what the keys and knobs say, on its way up (what loads: down) */
        int32_t p = (int32_t)((tm / 3u + i * 85u) % 256u), y = load ? 98 + 24 * p / 256 : 122 - 24 * p / 256;
        galpha(256 - p); gdisc(120, y, 3, th->caps[1 + i]);
    }
    galpha(256);
    if (s == FMS_LANG && !done && lpw.off >= LP_HDR) {   /* how much of the language is in */
        uint32_t n = lp_rd32(lpw.head + 8);
        int32_t m = (int32_t)(n / 64u), w = m ? imin((int32_t)(lpw.off / 64u), m) * 150 / m : 0;   /* (32-bit: no 64-bit divide on the FM-1) */
        grect(45, 100, 150, 4, th->mute); grect(45, 100, w, 4, th->caps[2]);
    }
    rock_draw(120, ry, 600, (int32_t)((tsin(tm, 7, 0) * 3) >> 4),
              (tm % 3900u) < 160u ? iabs((int32_t)(tm % 3900u) - 80) * 256 / 80 : 256,
              th->rock, th->rock_rim, 1, th->moss, th->eye, th->pupil);
    {
        static const uint16_t FOOT[] = {T_PG_BODY, T_PG_BODY, T_LD_LANG, T_LD_SAVE, T_LD_MACH, T_LD_INST};
        if (done) gfoot(236, TR(done == FMS_LANG ? T_LD_LANG_OK : T_LD_SAVE_OK), th->caps[2], th->bg, ts(1, 2));
        else gfoot(236, TR(FOOT[s]), load ? th->caps[0] : th->mute, th->bg, ts(1, 2));
    }
}
/* in place of a frame of the game; the page gone quiet for 3 s: the game again */
static void fmr_frame(void)
{
    uint32_t lit = fmr.lg[0] | (uint32_t)fmr.lg[1] << 7 | (uint32_t)fmr.lg[2] << 14;
    if (fm1_ms - fmr.last_hello > FMR_LOST_MS) { fmr_game_leave(); return; }
    ac_leds_begin();
    led_btn_want = (lit & 0x3FFFu & ~(1u << BTN_PLAY)) | (lit >> 14 & 1u) << BTN_PLAY;
    led_play_breathe = (uint8_t)(lit >> 15 & 1u);
    led_key_want = (fmr.lg[3] | (uint32_t)fmr.lg[4] << 7 | (uint32_t)fmr.lg[5] << 14 | (uint32_t)fmr.lg[6] << 21) & ((1u << AC_NKEY) - 1u);
    led_key_dim_want = (fmr.lg[7] | (uint32_t)fmr.lg[8] << 7 | (uint32_t)fmr.lg[9] << 14 | (uint32_t)fmr.lg[10] << 21) & ((1u << AC_NKEY) - 1u);
    led_breathe_want = (fmr.lg[11] | (uint32_t)fmr.lg[12] << 7) & 0x3FFFu;
    if (fmr.rx_on && fmr_shows(0) != FMS_GAME) { ac_leds_end(); return; }   /* (a save coming in: the ring is read, not the picture drawn) */
    ac_mid = fmr_mid;                            /* (the waves go on while one comes in: the ring read between their pieces) */
    fmr_draw();
    ac_present();
    ac_mid = 0;
    ac_leds_end();
}
