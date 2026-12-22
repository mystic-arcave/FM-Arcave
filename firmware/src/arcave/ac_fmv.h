/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE: THE RING, the FM-1's own screen while a page plays the game with it (ac_remote.h, PLAY WITH MY FM-1).
 * The game and its sound are on the computer; the FM-1 in the hands shows the music and the hands, and nothing else:
 *   - a hairline ring is one bar of the game's clock, a light going round it once a bar, four pips its beats;
 *   - every note the game sounds is a dot INSIDE the ring, where in the bar it fell (low notes near the middle, high
 *     ones near the ring, loud ones larger), fading over two bars: a tune that repeats draws the same figure again and
 *     again, and it stands still; a drum is a tick across the ring itself;
 *   - what the hands do is OUTSIDE it, in white: a key is an arc for as long as it is held, the low keys close to the
 *     ring; a button is a ripple from the middle; a knob turned shows its dial for a moment, at the foot on its own
 *     side of the screen (SELECT, PRESETS, ALGORITHM left, KNOB 1-4 right, as on the panel);
 *   - the middle swells with how much is sounding; the colour is the place the game is in;
 *   - words come only when the game has news (its banners, the music room's notes, tickets, a place with a name): the
 *     figure dims and the words stand in the middle for a moment.
 * The page tells it all with control changes on channel 16 (protocol 7; the rest of the table is ac_remote.h's):
 *   to the FM-1   CC 40..43 n  a note sounded: its pitch (a MIDI note); the CC is how loud, 40 soft .. 43 loud
 *                 CC 44 n      a drum (a noise without a pitch): how loud, 0..3
 *                 CC 45 p      the clock: where in the bar it is as this is sent, in 96ths (about once a beat)
 *                 CC 46 b      the tempo, beats a minute / 2 (before the first CC 45, and when it changes)
 *                 CC 47 s      the place the game is in (arcave.c's SC_...): the colour
 *                 CC 48 k      words follow: 0 news, 1 a short note, 2 a place's name, 3 good news
 *                 CC 49 c      a byte of them under 128; CC 50 c: one of 128 and up, less 128 (UTF-8; a line feed
 *                              parts the small line from the large one)
 *                 CC 51 n      their end: how many bytes there were (mod 128). They show only if that is right
 * Nothing is answered. A note may be dropped on the way when the link is busy (remote.js); words never are.
 * The telling side (FMV_TELLS) is the page's game only: none of it is in an FM-1's image.
 *
 * FMV_WAVES, the look the FM-1 has (Ben, 2026-12-11; ac_synth.h; THE RING above is built only with -DFMV_RING=1, by
 * DINGHY_DEFS / EMU_DEFS, both sides alike), is THE WAVES:
 *   - hairlines rise from the foot of the screen to its top, a new one every eighth of the game's bar, over three bars;
 *     the one born on a beat brighter, on the bar brightest: the music's grid, flowing upward;
 *   - every note the game sounds lifts the newest line where its pitch lies (low left, high right), loud ones higher; a
 *     drum makes it shiver; the line keeps it as it rises, so a tune draws a landscape that rolls up the screen, and the
 *     nearer lines hide what is behind them;
 *   - a key lifts it too, in white, for as long as it is held (a held key is a white ridge rising); a button sends a
 *     swell up through every line; a knob shows its dial at the foot, as in THE RING;
 *   - the words are the same, without the songs' names (NOW PLAYING is not told). */

#define FMV_CX 120
#define FMV_CY 110
#define FMV_R 78                                  /* the ring */
#define FMV_IN0 24                                /* the notes: from here (low) .. */
#define FMV_IN1 70                                /* .. to here (high) */
#define FMV_OUT0 86                               /* the keys: the lowest here .. */
#define FMV_OUT1 102                              /* .. the highest here */
#define FMV_NMARK 64u
#define FMV_WORDS 72u
enum { FMK_NONE, FMK_NOTE, FMK_DRUM, FMK_KEY };
enum { FMW_NEWS, FMW_NOTE, FMW_PLACE, FMW_GOOD };

#ifdef FMV_WAVES
#define FMW_NL 26u                                /* lines up at once: one an eighth, three bars and a little */
#define FMW_NB 8u                                 /* lifts a line keeps */
#define FMW_Y0 214                                /* where a line is born .. */
#define FMW_SP 8                                  /* .. and how far it rises in an eighth */
#define FMW_XL 14                                 /* the lines' left end; a point every 4 px to the right one */
#define FMW_NS 54
typedef struct { uint8_t x, h, w, white; } fmw_lift_t;   /* x: px / 4 .. (the middle), h: px, w: half its width, px */
typedef struct { uint16_t e; uint8_t n, drum, en, beat; fmw_lift_t b[FMW_NB]; } fmw_line_t;
#else
typedef struct { uint32_t t; uint16_t ang, len; uint8_t kind, v, loud, held; } fmv_mark_t;
#endif
static struct {
#ifdef FMV_WAVES
    fmw_line_t ln[FMW_NL];
    uint16_t e8;                                  /* eighths gone by: ln[e8 % FMW_NL] is the newest line */
    uint8_t e8_at;                                /* (the eighth of the bar it was born on) */
#else
    fmv_mark_t m[FMV_NMARK];
#endif
    uint32_t ms, ph;                              /* ph: where in the bar, a turn = 1 << 24 */
    uint32_t prev_keys, prev_btn, btn_ms, kn_ms[7], w_ms;
    int32_t energy, kn[7];
    uint16_t bpm;
    uint8_t next, clock, place, btn_on, kn_on, wn, w_kind, rxn, rx_kind, rx_on;
    char w[FMV_WORDS], rx[FMV_WORDS];
} fv;

static const col_t FMV_HUE[9] = {                 /* the place's colour: the roll and the title, the cave, the lamp, the
                                                    jukebox, a machine, UNDERSONG, the music room, the cards, ADVANCED */
    HEXC(0xFFB454), HEXC(0x4FE0C0), HEXC(0xFFD98A), HEXC(0xFF6FB5), HEXC(0xB6F35A), HEXC(0x6FB8FF), HEXC(0xB79CFF),
    HEXC(0xFF6FB5), HEXC(0xFF6FB5),
};
#define FMV_BG HEXC(0x05070B)
#define FMV_HAIR HEXC(0x46546A)
#define FMV_WHITE HEXC(0xF6F2E6)

static int32_t fmr_word_w(const char *s, int32_t a);   /* (ac_remote.h) */
static uint32_t fmv_bar_ms(void) { return 240000u / (uint32_t)imax(fv.bpm, 30); }
static uint32_t fmv_ang(void) { return fv.ph >> 8; }   /* a turn = 65536; 0 at the top, clockwise */

static void fmv_words(uint32_t kind, const char *s)
{
    uint32_t n = 0;
    while (s[n] && n < FMV_WORDS - 1u) { fv.w[n] = s[n]; n++; }
    /* (words taking the place of words still up come at once: a knob's reading that changes as it turns does not flicker) */
    fv.w_ms = fv.wn && fm1_ms - fv.w_ms < (fv.w_kind == FMW_NOTE ? 1300u : 2400u) ? fm1_ms - 150u : fm1_ms;
    fv.w[n] = 0; fv.wn = (uint8_t)n; fv.w_kind = (uint8_t)kind;
#ifdef DINGHY_HOST
    printf("%6u ms  ring: words (%u) \"%s\"\n", fm1_ms, kind, fv.w);
#endif
}
static void fmv_reset(void)
{
    uint32_t i;
    for (i = 0; i < sizeof fv; i++) ((uint8_t *)&fv)[i] = 0;
    fv.bpm = 120; fv.ms = fm1_ms;
    fv.prev_keys = fm1_in.notes & ((1u << AC_NKEY) - 1u); fv.prev_btn = fm1_in.buttons & 0x3FFFu;
}
#ifdef FMV_WAVES
/* the newest line lifted at x (px) h high, w wide; white: the hands' */
static void fmw_lift(uint32_t x, int32_t h, int32_t w, uint32_t white)
{
    fmw_line_t *l = &fv.ln[fv.e8 % FMW_NL];
    uint32_t i, lo = 0, xs = (uint32_t)iclamp((int32_t)x - FMW_XL, 0, 4 * (FMW_NS - 1)) / 4u;
    for (i = 0; i < l->n; i++)                   /* (the same place again: the higher of the two) */
        if (iabs((int32_t)l->b[i].x - (int32_t)xs) <= 1 && l->b[i].white == white) {
            if (h > l->b[i].h) { l->b[i].h = (uint8_t)h; l->b[i].w = (uint8_t)w; }
            return;
        }
    if (l->n < FMW_NB) i = l->n++;
    else {                                       /* (full: the lowest gives way to a higher one) */
        for (i = 1; i < FMW_NB; i++) if (l->b[i].h < l->b[lo].h) lo = i;
        if (l->b[lo].h >= h) return;
        i = lo;
    }
    l->b[i].x = (uint8_t)xs; l->b[i].h = (uint8_t)h; l->b[i].w = (uint8_t)w; l->b[i].white = (uint8_t)white;
}
static uint32_t fmw_key_x(uint32_t k) { return 26u + k * 188u / (AC_NKEY - 1u); }
/* a line born: the newest from now. The keys held are in it already */
static void fmw_born(uint32_t eighth, uint32_t keys)
{
    fmw_line_t *l;
    uint32_t i;
    fv.e8++;
    l = &fv.ln[fv.e8 % FMW_NL];
    l->e = fv.e8; l->n = 0; l->drum = 0; l->en = (uint8_t)(fv.energy >> 2); l->beat = (uint8_t)(eighth == 0u ? 2u : !(eighth & 1u));
    for (i = 0; i < AC_NKEY; i++) if (keys >> i & 1u) fmw_lift(fmw_key_x(i), 11, 11, 1);
}
static void fmv_hit(uint32_t kind, uint32_t v, uint32_t loud)
{
    if (kind == FMK_DRUM) { fmw_line_t *l = &fv.ln[fv.e8 % FMW_NL]; if (l->drum < loud + 1u) l->drum = (uint8_t)(loud + 1u); }
    else fmw_lift(36u + (uint32_t)(iclamp((int32_t)v, 36, 90) - 36) * 168u / 54u, 5 + 4 * (int32_t)loud, 12 + 2 * (int32_t)loud, 0);
}
#else
static fmv_mark_t *fmv_mark(uint32_t kind, uint32_t v, uint32_t loud)
{
    fmv_mark_t *m = &fv.m[fv.next];
    fv.next = (uint8_t)((fv.next + 1u) % FMV_NMARK);
    m->t = fm1_ms; m->ang = (uint16_t)fmv_ang(); m->len = 0; m->kind = (uint8_t)kind; m->v = (uint8_t)v; m->loud = (uint8_t)loud; m->held = 0;
    return m;
}
static void fmv_hit(uint32_t kind, uint32_t v, uint32_t loud) { (void)fmv_mark(kind, v, loud); }
#endif
/* (fmr_poll) knob e turned d detents */
static void fmv_knob(uint32_t e, int32_t d) { if (e < 7u) { fv.kn[e] += d; fv.kn_ms[e] = fm1_ms; fv.kn_on |= (uint8_t)(1u << e); } }

/* (fmr_rx) one of the page's messages for the screen: CC 40..51 */
static void fmv_rx(uint32_t d1, uint32_t d2)
{
    if (d1 <= 44u) {
        uint32_t loud = d1 == 44u ? d2 & 3u : d1 - 40u;
        fmv_hit(d1 == 44u ? FMK_DRUM : FMK_NOTE, d2, loud);
        fv.energy = imin(fv.energy + 70 + 60 * (int32_t)loud, 1024);
    } else if (d1 == 45u) {
        uint32_t want = (d2 % 96u) * ((1u << 24) / 96u);
        int32_t d = (int32_t)((want - fv.ph) & 0xFFFFFFu);
        if (d >= 1 << 23) d -= 1 << 24;
        if (!fv.clock || iabs(d) > (1 << 24) / 24) fv.ph = want;   /* (the first, or far off: there at once) */
        else fv.ph = (fv.ph + (uint32_t)(d / 4)) & 0xFFFFFFu;      /* (a link's unevenness is not followed step for step) */
        fv.clock = 1;
    } else if (d1 == 46u) { if (d2 >= 15u) fv.bpm = (uint16_t)(d2 * 2u); }
    else if (d1 == 47u) fv.place = (uint8_t)d2;
    else if (d1 == 48u) { fv.rxn = 0; fv.rx_kind = (uint8_t)d2; fv.rx_on = 1; }
    else if (d1 == 49u || d1 == 50u) {
        if (fv.rx_on && fv.rxn < 127u) { if (fv.rxn < FMV_WORDS - 1u) fv.rx[fv.rxn] = (char)(d1 == 50u ? d2 | 128u : d2); fv.rxn++; }
    } else if (d1 == 51u) {
        if (fv.rx_on && fv.rxn == d2 && fv.rxn && fv.rxn < FMV_WORDS) { fv.rx[fv.rxn] = 0; fmv_words(fv.rx_kind, fv.rx); }
        fv.rx_on = 0;
    }
}

/* the clock on, the hands read, what has faded let go: once a picture */
static void fmv_step(void)
{
    uint32_t now = fm1_ms, dt = now - fv.ms, i, keys = fm1_in.notes & ((1u << AC_NKEY) - 1u), btn = fm1_in.buttons & 0x3FFFu;
#ifndef FMV_WAVES
    uint32_t life = fmv_bar_ms() * 2u;
#endif
    if (dt > 250u) dt = 250u;
    fv.ms = now;
    fv.ph = (fv.ph + dt * fv.bpm * 6990u / 100u) & 0xFFFFFFu;   /* (a turn a bar: (1 << 24) / 240000 a millisecond and beat a minute) */
    fv.energy -= (fv.energy * (int32_t)dt) >> 8;
    if (fv.energy < 0) fv.energy = 0;
    if (btn & ~fv.prev_btn) { fv.btn_ms = now; fv.btn_on = 1; }
#ifdef FMV_WAVES
    {                                            /* an eighth begun: a line (the clock set back a little: none) */
        uint32_t at = fv.ph >> 21, d = (at - fv.e8_at) & 7u;
        if (d && d <= 4u) for (i = 0; i < d; i++) fmw_born((fv.e8_at + i + 1u) & 7u, keys);
        fv.e8_at = (uint8_t)at;
    }
    for (i = 0; i < AC_NKEY; i++) if ((keys & ~fv.prev_keys) >> i & 1u) fmw_lift(fmw_key_x(i), 13, 11, 1);
    fv.prev_keys = keys; fv.prev_btn = btn;
}
#else
    for (i = 0; i < AC_NKEY; i++) if ((keys & ~fv.prev_keys) >> i & 1u) fmv_mark(FMK_KEY, i, 2)->held = 1;
    fv.prev_keys = keys; fv.prev_btn = btn;
    for (i = 0; i < FMV_NMARK; i++) {
        fmv_mark_t *m = &fv.m[i];
        if (!m->kind) continue;
        if (m->held) {
            uint32_t len = (fmv_ang() - m->ang) & 0xFFFFu;
            if (!(keys >> m->v & 1u) || len < m->len || len > 61000u) { m->held = 0; m->t = now; }   /* (let go, or all the way round) */
            else m->len = (uint16_t)len;
        } else if (now - m->t >= (m->kind == FMK_DRUM ? life / 2u : life)) m->kind = FMK_NONE;
    }
}
#endif

/* the words in the middle, as large as they fit: the small line over the large one. vis: how much of them shows, 0..256 */
static void fmv_words_draw(int32_t vis, col_t hue)
{
    char small[FMV_WORDS];
    const char *big = fv.w;
    uint32_t n = 0, i;
    int32_t a = ts(3, 3), as = ts(1, 2), hs = 0, hb, y;
    col_t c = fv.w_kind == FMW_GOOD ? HEXC(0x7FE08A) : fv.w_kind == FMW_PLACE ? hue : FMV_WHITE;
    for (i = 0; fv.w[i]; i++) if (fv.w[i] == '\n') { big = fv.w + i + 1u; n = i; break; }
    for (i = 0; i < n; i++) small[i] = fv.w[i];
    small[n] = 0;
    while (a > 1 && (gblock_h(200, big, a) > 84 || fmr_word_w(big, a) > 200)) a--;
    if (as > a) as = a;
    hb = gblock_h(200, big, a);
    if (n) hs = gblock_h(200, small, as) + 6;
    y = FMV_CY - (hs + hb) / 2;
    gamul(vis);
    if (n) gblock(20, y, 200, small, fv.w_kind == FMW_PLACE ? FMV_WHITE : hue, as, 1);
    gblock(20, y + hs, 200, big, c, a, 1);
    gamul(256);
}

/* the knobs: a speck each, its dial while it is turned */
static void fmv_knobs(uint32_t now, col_t hue)
{
    static const uint8_t ENC_AT[7][2] = {{ENC_SELECT, 12}, {ENC_PRESETS, 30}, {ENC_ALGORITHM, 48},
                                         {ENC_KNOB1, 174}, {ENC_KNOB2, 192}, {ENC_KNOB3, 210}, {ENC_KNOB4, 228}};
    uint32_t i;
    int32_t x, y;
    for (i = 0; i < 7u; i++) {
        uint32_t e = ENC_AT[i][0];
        int32_t cx = ENC_AT[i][1], cy = 229, age = (int32_t)(now - fv.kn_ms[e]);
        col_t c = i < 3u ? FMV_WHITE : hue;
        if (!(fv.kn_on >> e & 1u) || age >= 1800) { fv.kn_on &= (uint8_t)~(1u << e); galpha(90); gdisc(cx, cy, 1, FMV_HAIR); continue; }
        galpha(age < 1200 ? 256 : 256 - (age - 1200) * 256 / 600);
#ifdef FMV_WAVES
        grect(cx - 8, cy - 8, 17, 17, FMV_BG);   /* (the lines pass behind it) */
#endif
        gcirc(cx, cy, 7, c);
        x = cx + ((7 * icos(fv.kn[e] * 2731 - 16384) + 8192) >> 14); y = cy + ((7 * isin(fv.kn[e] * 2731 - 16384) + 8192) >> 14);   /* (24 detents a turn) */
        gdisc(x, y, 2, FMV_WHITE);
    }
}

#ifdef FMV_WAVES
/* THE WAVES: from the line at the top (the oldest) down to the newest, each hiding what is behind its lifts */
static void fmv_figure(uint32_t now, col_t hue)
{
    int32_t frac = (int32_t)(fv.ph & 0x1FFFFFu) >> 13, a, j, fy = -1000, bage = 0;   /* frac: how far into this eighth, 0..255 */
    int16_t ys[FMW_NS];
    uint8_t wh[FMW_NS];
    if (fv.btn_on) {                             /* a button: a swell going up through the lines */
        bage = (int32_t)(now - fv.btn_ms);
        if (bage >= 760) fv.btn_on = 0;
        else fy = FMW_Y0 + 20 - bage * 250 / 760;
    }
    for (a = (int32_t)FMW_NL - 1; a >= 0; a--) {
        const fmw_line_t *l = &fv.ln[(uint16_t)(fv.e8 - (uint32_t)a) % FMW_NL];
        int32_t base = FMW_Y0 - (a * 256 + frac) * FMW_SP / 256, al, fade = 256, sw = 0, amp, k;
        col_t c0;
        if (ac_mid) ac_mid();                    /* (a save coming in is read on between the lines) */
        if (l->e != (uint16_t)(fv.e8 - (uint32_t)a) || (!l->e && !fv.e8)) continue;
        if (base < 12) continue;
        al = l->beat == 2u ? 256 : l->beat ? 196 : 128;          /* the bar, a beat, an eighth */
        if (base < 74) fade = (base - 12) * 256 / 62;            /* (gone at the top) */
        if (!a) fade = 64 + frac * 3 / 4;                        /* (and coming in at the foot) */
        if (fy > -1000) { int32_t d = iabs(base - fy); if (d < 30) sw = (30 - d) * 256 / 30 * (760 - bage) / 760; }
        amp = 256 + l->en * 3;                                   /* (q8 px: the louder it was, the more it sways) */
        for (j = 0; j < FMW_NS; j++) {
            int32_t x = FMW_XL + 4 * j, edge = isin(j * 32768 / (FMW_NS - 1)), lift, w = sw, hills = 0;   /* edge: 0 at the ends .. 16384 */
            int32_t soft = imin(imin(j, FMW_NS - 1 - j) * 2048, 16384);   /* (the hills settle within 8 points of an end) */
            lift = (amp * isin(x * 290 + l->e * 9100 + (int32_t)now * 11) >> 14) * edge >> 14;
            if (l->drum) lift += ((int32_t)l->drum * 160 * isin(x * 2730 + l->e * 21000) >> 14) * edge >> 14;   /* (a drum: a shiver, 24 px a wave) */
            lift += (sw * 7 * edge) >> 14;
            for (k = 0; k < l->n; k++) {
                int32_t d = iabs(j - l->b[k].x) * 4, s;
                if (d >= l->b[k].w) continue;
                s = (16384 + icos(d * 32768 / l->b[k].w)) >> 1;  /* 0 .. 16384: a soft hill */
                hills += (l->b[k].h * 256 * s) >> 14;
                if (l->b[k].white) w += (s >> 6) * soft >> 14;
            }
            lift += hills * soft >> 14;
            lift = iclamp(lift, -3 * 256, 44 * 256);
            ys[j] = (int16_t)(base - ((lift + 128) >> 8)); wh[j] = (uint8_t)imin(w, 255);
        }
        galpha(256);                             /* what it hides: from its lifts down to where it lies */
        for (j = 0; j + 1 < FMW_NS; j++) {
            int32_t t = imin(ys[j], ys[j + 1]);
            if (t < base) grect(FMW_XL + 4 * j, t + 1, 5, base - t, FMV_BG);
        }
        c0 = mix565(FMV_HAIR, hue, (uint32_t)(l->beat == 2u ? 32 : l->beat ? 26 : 20));
        for (j = 0; j + 1 < FMW_NS; j++) {
            int32_t w = (wh[j] + wh[j + 1]) >> 1, up = imax(base - ys[j], base - ys[j + 1]);
            col_t c = w ? mix565(c0, FMV_WHITE, (uint32_t)imin(w, 256) >> 3) : up > 3 ? mix565(c0, hue, 32) : c0;
            galpha(imin(256, al + w + up * 6) * fade >> 8);
            if (l->beat == 2u || w > 96) gline2(FMW_XL + 4 * j, ys[j], FMW_XL + 4 * j + 4, ys[j + 1], c);
            else gline(FMW_XL + 4 * j, ys[j], FMW_XL + 4 * j + 4, ys[j + 1], c);
        }
    }
}
#else
static void fmv_pt(int32_t a, int32_t r, int32_t *x, int32_t *y)
{
    *x = FMV_CX + ((r * icos(a - 16384) + 8192) >> 14); *y = FMV_CY + ((r * isin(a - 16384) + 8192) >> 14);
}
/* THE RING */
static void fmv_figure(uint32_t now, col_t hue)
{
    uint32_t i, life = fmv_bar_ms() * 2u;
    int32_t ang = (int32_t)fmv_ang(), x, y, k;
    {                                            /* the ring, its four beats, the middle */
        int32_t e = fv.energy, r = 3 + e * 15 / 1024;
        galpha(200); gcirc(FMV_CX, FMV_CY, FMV_R, FMV_HAIR);
        for (k = 0; k < 4; k++) {
            int32_t d = (ang - k * 16384) & 0xFFFF, lit = d < 6000 ? 256 - d * 256 / 6000 : 0;   /* (just passed: it glows) */
            fmv_pt(k * 16384, FMV_R, &x, &y);
            galpha(110 + lit * 146 / 256); gdisc(x, y, lit > 128 ? 2 : 1, lit ? mix565(FMV_HAIR, FMV_WHITE, (uint32_t)lit >> 3) : FMV_HAIR);
        }
        galpha(40 + e * 60 / 1024); gdisc(FMV_CX, FMV_CY, r + 4, hue);
        galpha(120 + e * 136 / 1024); gdisc(FMV_CX, FMV_CY, r, mix565(hue, FMV_WHITE, (uint32_t)e >> 6));
    }
    for (i = 0; i < FMV_NMARK; i++) {            /* what the game sounded, what the hands played */
        const fmv_mark_t *m = &fv.m[i];
        int32_t age = (int32_t)(now - m->t), a, r;
        if (!m->kind) continue;
        if (m->kind == FMK_DRUM) {
            int32_t x1, y1, h = 3 + m->loud;
            a = 256 - age * 256 / (int32_t)(life / 2u);
            fmv_pt(m->ang, FMV_R - h, &x, &y); fmv_pt(m->ang, FMV_R + h, &x1, &y1);
            galpha(a); gline2(x, y, x1, y1, age < 120 ? FMV_WHITE : hue);
        } else if (m->kind == FMK_NOTE) {
            int32_t fresh = age < 180 ? 180 - age : 0;
            a = 256 - age * 256 / (int32_t)life;
            r = FMV_IN0 + (iclamp(m->v, 36, 90) - 36) * (FMV_IN1 - FMV_IN0) / 54;
            fmv_pt(m->ang, r, &x, &y);
            galpha(a / 5); gdisc(x, y, 5 + m->loud + fresh / 45, hue);
            galpha(a); gdisc(x, y, 2 + m->loud / 2 + fresh / 90, mix565(hue, FMV_WHITE, (uint32_t)(fresh * 32 / 180)));
        } else {
            a = m->held ? 256 : 256 - age * 256 / (int32_t)life;
            r = FMV_OUT0 + m->v * (FMV_OUT1 - FMV_OUT0) / (int32_t)(AC_NKEY - 1u);
            galpha(a);
            if (m->len > 500u) garc(FMV_CX, FMV_CY, r, r, m->ang - 16384, m->ang + m->len - 16384, FMV_WHITE, 1);
            fmv_pt(m->ang + m->len, r, &x, &y);
            gdisc(x, y, m->held ? 3 : 2, FMV_WHITE);
        }
    }
    for (k = 5; k >= 0; k--) {                   /* the light going round, and what trails it */
        fmv_pt(ang - k * 620, FMV_R, &x, &y);
        galpha(k ? 150 - k * 26 : 256); gdisc(x, y, k ? 2 : 3, k ? hue : FMV_WHITE);
    }
    if (fv.btn_on) {                             /* a button: a ripple from the middle */
        int32_t age = (int32_t)(now - fv.btn_ms);
        if (age >= 480) fv.btn_on = 0;
        else { galpha(170 - age * 170 / 480); gcirc(FMV_CX, FMV_CY, 10 + (FMV_R - 14) * age / 480, FMV_WHITE); }
    }
}
#endif

static void fmv_draw(void)
{
    uint32_t now = fm1_ms;
    col_t hue = FMV_HUE[fv.place < 9u ? fv.place : 1u];
    int32_t vis = 0;
    if (fv.wn) {                                 /* the words: in, a while, out */
        int32_t age = (int32_t)(now - fv.w_ms), stay = fv.w_kind == FMW_NOTE ? 1300 : 2400;
        if (age >= stay + 350) fv.wn = 0;
        else vis = age < 150 ? age * 256 / 150 : age < stay ? 256 : 256 - (age - stay) * 256 / 350;
    }
    grect(0, 0, AC_W, AC_H, FMV_BG);
    gamul(256 - vis * 184 / 256);                /* (the figure makes room for them) */
    fmv_figure(now, hue);
    fmv_knobs(now, hue);
    gamul(256);
    if (vis) fmv_words_draw(vis, hue);
}

/* ---------------------------------------------------------------- the telling side: the page's game (not an FM-1's) */
#ifdef FMV_TELLS
static struct {
    uint16_t q[256];                             /* what is to go: CC << 8 | value */
    uint8_t r, w, on, scene, said_n, bpm2;
    uint32_t note_ms, beat, say_ms;
    uint8_t burst, last_note, kind;
    char said[FMV_WORDS];
} ft;
static uint32_t fmt_room(void) { return 255u - (uint8_t)(ft.w - ft.r); }
static void fmt_put(uint32_t cc, uint32_t v) { if (fmt_room()) ft.q[ft.w++] = (uint16_t)(cc << 8 | (v & 127u)); }
/* the next message for the FM-1's screen, CC << 8 | value; -1: none */
static int32_t fmv_out(void) { return ft.r == ft.w ? -1 : (int32_t)ft.q[ft.r++]; }
/* (the page: an FM-1 that reads them is linked, or no longer) */
static void fmv_tell(uint32_t on)
{
    ft.r = ft.w = 0; ft.on = (uint8_t)(on != 0u); ft.scene = 255; ft.bpm2 = 0; ft.beat = 0xFFFFFFFFu; ft.said_n = 0; ft.burst = 0;
}
/* (sy_start) a note sounds */
static void fmv_note(int32_t note, uint32_t vol, uint32_t wave)
{
    uint32_t loud = vol < 700u ? 0u : vol < 1500u ? 1u : vol < 3000u ? 2u : 3u;
    int drum = wave == W_NOISE || wave == W_HAT || wave == W_CRACK || wave == W_METAL;
    if (!ft.on) return;
    if (fm1_ms - ft.note_ms >= 30u) { ft.note_ms = fm1_ms; ft.burst = 0; ft.last_note = 255; }
    if (ft.burst >= 6u || fmt_room() < 96u) return;   /* (six in 30 ms at most; the words' room is kept) */
    if (!drum && (uint32_t)note == ft.last_note) return;   /* (one note layered: one dot) */
    ft.burst++;
    if (drum) fmt_put(44u, loud);
    else { ft.last_note = (uint8_t)note; fmt_put(40u + loud, (uint32_t)iclamp(note, 0, 127)); }
}
/* the game has news: a small line and a large one (either may be "" or 0). The last said waits for its turn */
static void fmv_say(uint32_t kind, const char *a, const char *b)
{
    uint32_t n = 0;
    if (!ft.on) return;
    while (a && *a && n < FMV_WORDS - 3u) ft.said[n++] = *a++;
    if (n && b && *b) ft.said[n++] = '\n';
    else if (!n && (!b || !*b)) return;
    while (b && *b && n < FMV_WORDS - 1u) ft.said[n++] = *b++;
    ft.said_n = (uint8_t)n; ft.kind = (uint8_t)kind;
}
/* (arcave.c) the place's name for the FM-1's screen, when the game comes to one that has a name */
static void fmv_tell_place(void);
/* once a frame of the game: the clock, the place, the words */
static void fmv_tick(uint32_t scene)
{
    uint32_t t = tr_now_q8() >> 8, b2 = ((tr_bpm_q8 >> 8) + 1u) / 2u, i;
    if (!ft.on) return;
    if (t / TICKS_BEAT != ft.beat) {
        ft.beat = t / TICKS_BEAT;
        if (b2 != ft.bpm2 || !(ft.beat & 15u)) { ft.bpm2 = (uint8_t)b2; fmt_put(46u, imin((int32_t)b2, 127)); }
        fmt_put(45u, (t % TICKS_BAR) / 4u);
    }
    if (scene != ft.scene) { ft.scene = (uint8_t)scene; fmt_put(47u, scene); fmv_tell_place(); }
    if (ft.said_n && fm1_ms - ft.say_ms >= 220u && fmt_room() >= (uint32_t)ft.said_n + 2u) {
        fmt_put(48u, ft.kind);
        for (i = 0; i < ft.said_n; i++) fmt_put((uint8_t)ft.said[i] & 128u ? 50u : 49u, (uint8_t)ft.said[i] & 127u);
        fmt_put(51u, ft.said_n & 127u);
        ft.said_n = 0; ft.say_ms = fm1_ms;
    }
}
#endif
