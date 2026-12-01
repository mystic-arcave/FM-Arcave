/* SPDX-License-Identifier: GPL-3.0-only */
/* The ADVANCED recording at the jukebox (docs/ADVANCED.md), stage 1: the choice of NORMAL or ADVANCED when a song is
 * recorded anew, and the advanced dish with THE STEPS drawn, notes made by playing. Four tracks, each a SOUND, and the
 * KIT (the CAVE KIT) as five rings on the dish; REC with a bar of count-in and a click, snapped to sixteenths; 1 to 16
 * bars (OCT- OCT+), each bar its own pattern; SEL held with one of the five lowest white keys mutes or plays a track;
 * REC held clears the bar in hand, or undoes; KEEP into YOUR SONG in event layout 1, read back, played by the jukebox;
 * START: FROM YOUR SONG turns the normal take into tracks; a track sounds at most four notes at once (20 in all); the
 * crystal shows the sound's load (the FM-1's own measure).
 *
 * The song lives in av (RAM) while the dish is open and while the jukebox plays an advanced YOUR SONG: one model, one
 * player (av_tick, in the interrupt), one reader and one writer of the format. Notes are kept sorted by track, then
 * pattern, then tick, which is the format's own order. */

#define AV_NT 5                                  /* the KIT (0) and tracks 1-4 */
#define AV_MAX 400                               /* notes in a song (the slot holds about 260 to 400) */
#define AV_NV 4                                  /* a track's notes sounding at once (5 x 4 = the song's 20 voices) */
#define AV_UNDO 64                               /* notes a clear can give back */
#define AV_VOICES 14                             /* the voices that sound at most while an advanced song plays (Ben, 2026-11-30) */
#define AV_KEY(tr, at) ((uint32_t)(tr) << 13 | ((at) & 0x1FFFu))   /* (the order: track, pattern, tick) */
static const uint8_t AV_SND0[AV_NT] = {12, 5, 3, 10, 0};   /* a new song: the KIT, HOLLOW, PLUCK, CHOIR, GLASS */
/* the CAVE KIT, as the format keeps a hit (ADVANCED.md, "The KIT's 64 bytes more"): MADE OF, TUNE's note, its cents,
   FALL (how far | how fast << 4), LENGTH (4 ms a step), TONE | BREATH << 4, LEVEL | PAN << 4, STOPS | STAYS DRY << 4.
   THUD, CRACK, CLAP, TICK, HISS, DRUM, KNOCK, BELL (the sounds and their numbers are mine) */
static const uint8_t AV_CAVE_KIT[64] = {
    0, 36, 0, 8 | 3 << 4, 70, 4, 8 | 8 << 4, 1 << 4,      4, 62, 0, 0, 40, 9 | 2 << 4, 7 | 8 << 4, 0,
    4, 74, 0, 0, 55, 6 | 5 << 4, 6 | 6 << 4, 0,           5, 96, 0, 0, 10, 12, 5 | 10 << 4, 0,
    5, 96, 0, 0, 70, 9, 4 | 6 << 4, 0,                    0, 48, 0, 4 | 4 << 4, 60, 5, 7 | 9 << 4, 0,
    1, 67, 0, 1 | 6 << 4, 25, 8, 6 | 7 << 4, 0,           2, 84, 0, 0, 120, 6, 5 | 11 << 4, 1 << 4,
};
/* (stage 3) the five other ready kits, as the CAVE KIT is kept; their hits and sounds are the builder's (ADVANCED.md) */
#define AV_KITS 6
static const uint8_t AV_KIT_MORE[AV_KITS - 1][64] = {
    {0, 40, 0, 6 | 3 << 4, 60, 3 | 1 << 4, 8 | 8 << 4, 1 << 4,   0, 47, 0, 5 | 3 << 4, 45, 3, 7 | 6 << 4, 0,         /* SKIN AND CLAY */
     0, 54, 0, 5 | 4 << 4, 35, 3, 7 | 10 << 4, 0,               4, 70, 0, 0, 20, 7 | 2 << 4, 6 | 9 << 4, 0,
     3, 62, 0, 1 | 5 << 4, 40, 6, 6 | 5 << 4, 0,                3, 69, 0, 1 | 5 << 4, 30, 6, 6 | 11 << 4, 0,
     5, 96, 0, 0, 25, 8, 4 | 7 << 4, 0,                         1, 72, 0, 0, 8, 10, 5 | 8 << 4, 0},
    {0, 36, 0, 8 | 4 << 4, 55, 2, 8 | 8 << 4, 1 << 4,            1, 52, 0, 0, 30, 5, 7 | 6 << 4, 0,                   /* WOOD AND SKIN */
     1, 64, 0, 0, 18, 8, 6 | 10 << 4, 0,                        1, 76, 0, 0, 12, 12, 6 | 8 << 4, 0,
     0, 45, 0, 4 | 3 << 4, 45, 3, 7 | 5 << 4, 0,                1, 84, 0, 0, 6, 14, 5 | 11 << 4, 0,
     4, 90, 0, 0, 35, 3 | 3 << 4, 4 | 7 << 4, 0,                0, 57, 0, 3 | 4 << 4, 30, 4, 6 | 9 << 4, 0},
    {2, 43, 0, 1 | 1 << 4, 200, 5 | 1 << 4, 7 | 8 << 4, 0,       2, 67, 0, 0, 140, 6, 6 | 6 << 4, 0,                  /* BELLS AND SEEDS */
     2, 79, 0, 0, 110, 8, 5 | 10 << 4, 0,                       2, 91, 0, 0, 60, 10, 4 | 9 << 4, 0,
     5, 100, 0, 0, 20, 9, 4 | 5 << 4, 0,                        5, 96, 0, 0, 45, 6 | 2 << 4, 4 | 11 << 4, 0,
     3, 84, 0, 0, 50, 7, 5 | 7 << 4, 0,                         0, 72, 0, 7 | 9 << 4, 20, 5, 6 | 8 << 4, 0},
    {0, 33, 0, 9 | 5 << 4, 80, 2, 8 | 8 << 4, 1 << 4,            4, 60, 0, 0, 35, 8 | 3 << 4, 7 | 8 << 4, 0,         /* MACHINE */
     4, 74, 0, 0, 30, 6 | 4 << 4, 6 | 7 << 4, 0,                5, 100, 0, 0, 8, 12, 5 | 9 << 4, 5,
     5, 100, 0, 0, 70, 10, 5 | 9 << 4, 0,                       6, 84, 0, 9 | 8 << 4, 25, 0, 5 | 6 << 4, 0,
     6, 79, 0, 0, 10, 0, 5 | 10 << 4, 0,                        6, 60, 0, 0, 40, 4, 4 | 8 << 4, 0},
    {1, 60, 0, 0, 14, 6, 7 | 8 << 4, 0,                          1, 67, 0, 0, 10, 9, 6 | 6 << 4, 0,                   /* SMALL STONES */
     7, 72, 0, 0, 25, 8, 5 | 10 << 4, 0,                        1, 88, 0, 0, 4, 13, 5 | 8 << 4, 0,
     7, 84, 0, 0, 50, 10, 4 | 7 << 4, 0,                        5, 98, 0, 0, 30, 7, 3 | 9 << 4, 0,
     2, 96, 0, 0, 20, 12, 4 | 11 << 4, 0,                       0, 50, 0, 2 | 6 << 4, 20, 4, 6 | 8 << 4, 1 << 4},
};
static const char *const AV_KIT_NAME[AV_KITS] = {"CAVE KIT", "SKIN AND CLAY", "WOOD AND SKIN", "BELLS AND SEEDS", "MACHINE", "SMALL STONES"};
static const char *const AV_KIT_HITS[AV_KITS][8] = {
    {"THUD", "CRACK", "CLAP", "TICK", "HISS", "DRUM", "KNOCK", "BELL"}, {"LOW SKIN", "SKIN", "HIGH SKIN", "SLAP", "POT", "SMALL POT", "SHAKER", "RIM"},
    {"KICK", "LOG", "BLOCK", "CLAVE", "TOM", "STICK", "BRUSH", "SKIN"}, {"GONG", "BELL", "CHIME", "TING", "SEEDS", "RATTLE", "PING", "DROP"},
    {"BOOM", "SNARE", "CLAP", "CLOSED", "OPEN", "ZAP", "BLIP", "NOISE"}, {"STONE", "PEBBLE", "GRIT", "CLICK", "CRACKLE", "SAND", "SPARK", "STEP"},
};
static const char *const AV_MAT_NAME[8] = {"SKIN", "WOOD", "METAL", "CLAY", "SNAP", "HISS", "BITS", "CRACKLE"};
static const uint8_t *av_kit_ready(uint32_t k) { k %= AV_KITS; return k ? AV_KIT_MORE[k - 1u] : AV_CAVE_KIT; }
#define AV_HIT_NAME (AV_KIT_HITS[av.set[0][15] % AV_KITS])
/* a hit's material: its wave, and how loud it is at LEVEL 8 */
static const uint8_t AV_MAT_WAVE[8] = {W_SINE, W_FM, W_METAL, W_RING, W_NOISE, W_HAT, W_NES, W_CRACK};
static const uint16_t AV_MAT_VOL[8] = {9000, 4200, 2600, 4000, 2600, 1100, 2000, 2600};

static struct {
    uint8_t head[16];                            /* the song head's bytes 24-39 (layout revision, bars, swing, ...) as kept */
    uint8_t set[AV_NT][32];                      /* each part's 32 settings: [0-2] ECHO, REVERB, DRIVE, [4] SOUND (12 the KIT),
                                                    [5] chamber 1's EFFECT, [6] TO THE CHAMBERS, [14] which track, [16+b] the
                                                    pattern bar b names (255 a rest) */
    uint8_t kit[64];                             /* the KIT's eight hits */
    uint8_t lvl[AV_NT], pan[AV_NT], role[AV_NT], eb[AV_NT];   /* a part's head: level 0-15, pan 0-15 (8 the middle), role, bytes an event as read */
    uint8_t key, scale, nb, mute, kitset, solo;  /* (solo: 1 + the track playing ALONE, 0 none; not kept) */        /* the keys' root and scale; bars 1-16; bit t: muted; the KIT written though empty */
    uint16_t bpm10, n;                           /* tempo x 10; notes */
    uint16_t at[AV_MAX];                         /* an event's first two bytes: tick in the bar | pattern << 9 | chance << 13 */
    uint8_t tr[AV_MAX], nt[AV_MAX], vl[AV_MAX], ln[AV_MAX], ex[AV_MAX];   /* track, note (the KIT: the hit), velocity,
                                                    length in 6 ticks (0 rings out), byte 5 (TONE | repeats << 4) */
} av;
static uint32_t av_stept(void) { return av.head[14] == 1u ? 32u : av.head[14] == 2u ? 48u : TICKS_STEP; }   /* a step's ticks */
/* (stage 5) the song's bar: steps x a step's ticks, at most 480 (the format's rule: a tick in the bar is 9 bits) */
static uint32_t av_nsteps(void) { return (uint32_t)iclamp(av.head[13] ? av.head[13] : 16, 1, (int32_t)imin(16, 480 / (int32_t)av_stept())); }
static uint32_t av_bt(void) { return av_nsteps() * av_stept(); }
static volatile uint8_t av_busy;                 /* the notes being changed: the interrupt leaves them be this tick */

static uint32_t av_find(uint32_t k)              /* the first note whose key is k or more */
{
    uint32_t lo = 0, hi = av.n;
    while (lo < hi) { uint32_t m = (lo + hi) / 2u; if (AV_KEY(av.tr[m], av.at[m]) < k) lo = m + 1u; else hi = m; }
    return lo;
}
static uint32_t av_size(void)                    /* the bytes the song takes in the format */
{
    uint32_t s = 40, t, i, c[AV_NT] = {0}, need[AV_NT] = {0};
    for (i = 0; i < av.n; i++) {
        uint32_t e = av.ex[i] != 0x0Fu ? 6u : av.ln[i] ? 5u : 4u;
        c[av.tr[i]]++; if (e > need[av.tr[i]]) need[av.tr[i]] = e;
    }
    for (t = 0; t < AV_NT; t++) {
        uint32_t eb = (uint32_t)imax((int32_t)need[t], imax(4, av.eb[t]));
        if (c[t] || (!t && av.kitset)) s += (t ? 44u : 108u) + c[t] * eb;
    }
    return s;
}
static int av_insert(uint32_t tr, uint32_t at, uint32_t note, uint32_t vel, uint32_t len, uint32_t ex)   /* -1: full */
{
    uint32_t i, j;
    if (av.n >= AV_MAX || av_size() + 6u > MP_SONG_MAX) return -1;
    av_busy = 1;
    i = av_find(AV_KEY(tr, at) + 1u);            /* (after any already at that place: played in the order made) */
    for (j = av.n; j > i; j--) { av.at[j] = av.at[j - 1]; av.tr[j] = av.tr[j - 1]; av.nt[j] = av.nt[j - 1]; av.vl[j] = av.vl[j - 1]; av.ln[j] = av.ln[j - 1]; av.ex[j] = av.ex[j - 1]; }
    av.at[i] = (uint16_t)at; av.tr[i] = (uint8_t)tr; av.nt[i] = (uint8_t)note; av.vl[i] = (uint8_t)vel; av.ln[i] = (uint8_t)len; av.ex[i] = (uint8_t)ex;
    av.n++;
    av_busy = 0;
    return (int)i;
}
static void av_remove(uint32_t i)
{
    uint32_t j;
    av_busy = 1;
    for (j = i; j + 1u < av.n; j++) { av.at[j] = av.at[j + 1]; av.tr[j] = av.tr[j + 1]; av.nt[j] = av.nt[j + 1]; av.vl[j] = av.vl[j + 1]; av.ln[j] = av.ln[j + 1]; av.ex[j] = av.ex[j + 1]; }
    av.n--;
    av_busy = 0;
}
static void av_track_defaults(uint32_t t)
{
    uint32_t b;
    for (b = 0; b < 32u; b++) av.set[t][b] = 0;
    av.set[t][0] = t ? 2 : 1; av.set[t][1] = 2;  /* ECHO, REVERB sends (the KIT a little drier) */
    av.set[t][4] = AV_SND0[t]; av.set[t][6] = 8; /* SOUND; all of it to the chambers */
    av.set[t][7] = (uint8_t)((TK_SND[AV_SND0[t] % TAKE_SND_N].t1 + 8u) / 17u); av.set[t][8] = 2;   /* TONE (the SOUND's own), OCTAVE + 2 */
    av.set[t][11] = 1; av.set[t][12] = 4;        /* ATTACK, RELEASE */
    av.set[t][14] = (uint8_t)t;
    for (b = 0; b < 16u; b++) av.set[t][16 + b] = (uint8_t)b;   /* each bar its own pattern */
    av.lvl[t] = 12; av.pan[t] = 8; av.role[t] = t ? 0 : MPR_HITS; av.eb[t] = 0;
}
static void av_new(uint32_t bpm)                 /* an empty song: two bars, the CAVE KIT and the four SOUNDs */
{
    uint32_t t;
    av_busy = 1;
    for (t = 0; t < 16u; t++) av.head[t] = 0;
    av.head[0] = 1; av.head[1] = 2; av.head[3] = 1;   /* layout revision 1, 2 bars, the sound engine's revision 1 */
    av.head[8] = 3; av.head[9] = 4; av.head[10] = 1; av.head[13] = 16;   /* the echo 3 sixteenths, 4 back; reverb size 1; a bar of 16 sixteenths */
    for (t = 0; t < AV_NT; t++) av_track_defaults(t);
    for (t = 0; t < 64u; t++) av.kit[t] = AV_CAVE_KIT[t];
    av.key = 0; av.scale = 0; av.nb = 2; av.mute = 0; av.kitset = 0; av.solo = 0; av.n = 0;   /* (the keys: C MAJOR PENTA, as the normal dish) */
    av.bpm10 = (uint16_t)(bpm * 10u);
    av_busy = 0;
}

/* ---- the format (ADVANCED.md, "The format"; docs/PROFILE.md section 8): head 40 bytes, a part per track that has notes
 * (the KIT also once it was changed), event layout 1 */
static int32_t av_write(uint8_t *g, uint32_t max)
{
    uint32_t at = 40, t, i, parts = 0;
    if (av_size() > max) return 0;
    for (t = 0; t < AV_NT; t++) { for (i = 0; i < av.n && av.tr[i] != t; i++) { } if (i < av.n || (!t && av.kitset)) parts++; }
    pr_put_head(g, parts, 0, (uint32_t)av.nb * av_bt(), av.key, av.scale, MPM_JUKEBOX_ADV);
    mp_w16(g + 14, av.bpm10);
    g[0] = 40;
    for (i = 0; i < 16u; i++) g[24 + i] = av.head[i];
    g[25] = av.nb;
    for (t = 0; t < AV_NT; t++) {
        uint32_t i0 = av_find(AV_KEY(t, 0)), i1 = av_find(AV_KEY(t + 1u, 0)), eb = (uint32_t)imax(4, av.eb[t]), nset = t ? 32u : 96u;
        if (i1 == i0 && !(!t && av.kitset)) continue;
        for (i = i0; i < i1; i++) eb = (uint32_t)imax((int32_t)eb, av.ex[i] != 0x0Fu ? 6 : av.ln[i] ? 5 : 4);
        pr_put_part(g, at, t ? (av.set[t][8] < 2u ? MPR_BASS : av.role[t] == MPR_BASS ? MPR_MELODY : av.role[t]) : MPR_HITS,
                    MPI_JUKEBOX, i1 - i0, eb, MPX_NONE, av.lvl[t], av.pan[t], nset);
        g[at + 11] = MPL_BARS;
        for (i = 0; i < 32u; i++) g[at + 12 + i] = av.set[t][i];
        g[at + 12 + 3] = 0; g[at + 12 + 14] = (uint8_t)t; g[at + 12 + 13] = (uint8_t)((av.set[t][13] & ~1u) | (av.mute >> t & 1u));
        if (!t) for (i = 0; i < 64u; i++) g[at + 44 + i] = av.kit[i];
        at += 12u + nset;
        for (i = i0; i < i1; i++) {
            mp_w16(g + at, av.at[i]); g[at + 2] = (uint8_t)(av.vl[i] & 127u); g[at + 3] = av.nt[i];
            if (eb >= 5u) g[at + 4] = av.ln[i];
            if (eb >= 6u) g[at + 5] = av.ex[i];
            at += eb;
        }
    }
    return (int32_t)at;
}
static int av_is(const uint8_t *g)               /* an ADVANCED song: made in 3, every part in layout 1 */
{
    uint32_t at = g[0], k;
    if (g[21] != MPM_JUKEBOX_ADV || g[0] < 40u || !g[1]) return 0;
    for (k = 0; k < g[1]; k++) { if (g[at + 11] != MPL_BARS) return 0; at += g[at] + mp_le16(g + at + 4) * g[at + 6]; }
    return 1;
}
static int av_read(const uint8_t *g, uint32_t n)   /* song g into av: 1 done (0: not one; av as it was) */
{
    uint32_t at = g[0], k, e, i;
    if (!n || !av_is(g)) return 0;
    av_new(mp_le16(g + 14) / 10u);
    av_busy = 1;
    for (i = 0; i < 16u; i++) av.head[i] = g[24 + i];
    av.nb = (uint8_t)iclamp(g[25], 1, 16); av.bpm10 = (uint16_t)mp_le16(g + 14); av.key = g[19]; av.scale = g[20];
    for (k = 0; k < g[1]; k++) {
        uint32_t hl = g[at], ne = mp_le16(g + at + 4), eb = g[at + 6], ns = g[at + 10], t = ns > 14u ? g[at + 12 + 14] : AV_NT;
        const uint8_t *ev = g + at + hl;
        if (t < AV_NT && eb >= 4u) {
            for (i = 0; i < 32u && i < ns; i++) av.set[t][i] = g[at + 12 + i];
            if (av.set[t][13] & 1u) av.mute |= (uint8_t)(1u << t);
            if (!t) { if (ns >= 96u) for (i = 0; i < 64u; i++) av.kit[i] = g[at + 44 + i]; av.kitset = 1; }
            av.lvl[t] = g[at + 8]; av.pan[t] = g[at + 9]; av.role[t] = g[at + 1]; av.eb[t] = (uint8_t)imin((int32_t)eb, 6);
            for (e = 0; e < ne; e++, ev += eb) {
                if (av.n >= AV_MAX) break;
                i = av.n;                        /* (in the format's order already: at the end) */
                av.at[i] = (uint16_t)mp_le16(ev); av.tr[i] = (uint8_t)t; av.vl[i] = (uint8_t)(ev[2] & 127u); av.nt[i] = ev[3];
                av.ln[i] = eb >= 5u ? ev[4] : 0u; av.ex[i] = eb >= 6u ? ev[5] : 0x0Fu;
                av.n++;
            }
        }
        at += hl + ne * eb;
    }
    for (i = 1; i < av.n; i++)                   /* (parts out of track order: put right) */
        if (AV_KEY(av.tr[i], av.at[i]) < AV_KEY(av.tr[i - 1u], av.at[i - 1u])) {
            uint32_t j = i;
            while (j > 0u && AV_KEY(av.tr[j], av.at[j]) < AV_KEY(av.tr[j - 1u], av.at[j - 1u])) {
                uint16_t a = av.at[j]; uint8_t b = av.tr[j], c = av.nt[j], d = av.vl[j], f = av.ln[j], x = av.ex[j];
                av.at[j] = av.at[j - 1]; av.tr[j] = av.tr[j - 1]; av.nt[j] = av.nt[j - 1]; av.vl[j] = av.vl[j - 1]; av.ln[j] = av.ln[j - 1]; av.ex[j] = av.ex[j - 1];
                av.at[j - 1] = a; av.tr[j - 1] = b; av.nt[j - 1] = c; av.vl[j - 1] = d; av.ln[j - 1] = f; av.ex[j - 1] = x;
                j--;
            }
        }
    av_busy = 0;
    return 1;
}
/* START: FROM YOUR SONG: the normal take as tracks. Its two bars are bars 1 and 2; one track for each SOUND its notes are in
   (in the order they first come; a fifth SOUND and more join track 4); its tempo; its ECHO, REVERB and DISTORTION as
   every track's sends and drive; its EFFECT in chamber 1 at its level; the keys C MAJOR PENTA. Nothing is lost */
static void av_from_take(void)
{
    uint32_t k, t, nt = 0;
    uint8_t snd[4];
    av_new(take_bpm);
    av_busy = 1;
    for (k = 0; k < take_n; k++) {
        uint32_t s = tk_es_snd(take_es[k]);
        for (t = 0; t < nt && snd[t] != s; t++) { }
        if (t == nt && nt < 4u) snd[nt++] = (uint8_t)s;
    }
    for (t = 0; t < nt; t++) { av.set[t + 1u][4] = snd[t]; av.set[t + 1u][7] = (uint8_t)((TK_SND[snd[t]].t1 + 8u) / 17u); }
    for (t = 1; t < AV_NT; t++) {
        av.set[t][0] = (uint8_t)imin(take_fx[0], 8); av.set[t][1] = (uint8_t)imin(take_fx[1], 8); av.set[t][2] = (uint8_t)imin(take_fx[2], 8);
        av.set[t][5] = take_efx;
    }
    av.set[0][5] = take_efx;
    av.head[4] = take_efx; av.head[5] = take_efx ? take_fx[TAKE_EL] : 0;   /* chamber 1 */
    av_busy = 0;
    for (k = 0; k < take_n; k++) {
        uint32_t s = tk_es_snd(take_es[k]), st = tk_step(take_ev[k]), tick = st * TICKS_STEP, len = tk_len(take_ev[k]);
        for (t = 0; t < nt && snd[t] != s; t++) { }
        if (t >= nt) t = nt - 1u;
        av_insert(t + 1u, (tick % TICKS_BAR) | (tick / TICKS_BAR) << 9,
                  (uint32_t)iclamp(key_note((int32_t)tk_key(take_ev[k])) + 12 + 12 * tk_oct(take_ev[k]), 0, 127), TK_VEL[tk_es_vol(take_es[k])],   /* (its VOLUME as its velocity) */
                 
                  (uint32_t)imin((int32_t)(len * TICKS_STEP / 6u), 255), 0x0Fu);
    }
#ifdef DINGHY_HOST
    printf("%6u ms  adv: from YOUR SONG: %u notes on %u tracks, %u BPM\n", fm1_ms, (unsigned)av.n, (unsigned)nt, (unsigned)(av.bpm10 / 10u));
#endif
}

/* ---- the sound: a note of a track, a hit of the KIT. irq: from the player (the interrupt), else from the main loop (the
 * keys played). held: a note held until let go (else it rings out over its SOUND's length). tn: the note's own TONE
 * 0-14 (where the SOUND's TONE sweep ends; the KIT: the hit's TONE), 15 the track's. Returns its handle */
static const uint16_t AV_ATT[9] = {1, 5, 10, 20, 40, 80, 160, 320, 640}, AV_REL[9] = {20, 60, 120, 200, 300, 450, 700, 1000, 1500};   /* ms */
/* (the sound load, 2026-11-30: weighed by the tests' LOADTEST) a KIT hit's BREATH layer left out. As it is, it changes nothing */
static uint8_t av_nobreath;
static int av_cham_on(void) { return (av.head[4] && av.head[4] < EF_N && av.head[5]) || (av.head[6] && av.head[6] < EF_N && av.head[7]); }   /* (a chamber has an EFFECT) */
static uint32_t av_voice(uint32_t t, int32_t note, uint32_t vel, int irq, int held, uint32_t tn)
{
    uint32_t vol, h, plvl = (uint32_t)imin(av.lvl[t], 15), pan = av.pan[t];
    int32_t pn;
    if (av.solo && av.solo != t + 1u) plvl = 0;  /* (another track ALONE) */
    if (t) {
        uint32_t sn = av.set[t][4] % TAKE_SND_N, e = imin(av.set[t][0], 8), r = imin(av.set[t][1], 8), d = imin(av.set[t][2], 8), w = TK_SND[sn].wave;
        uint32_t mv = av.set[t][9], ma = imin(av.set[t][10], 8), att = AV_ATT[imin(av.set[t][11], 8)];
        vol = (uint32_t)TV_DVOL[d] * TK_SND[sn].pct / 100u;
        if (r) vol = vol * (24u - r) / 24u;
        vol = vol * plvl / 12u * vel / 100u;
        pn = ((int32_t)pan - 8) * 10;
        note += 12 * ((int32_t)iclamp(av.set[t][8], 0, 4) - 2);   /* (OCTAVE: the track sounds that much higher or lower) */
        if (tn == 15u && av.set[t][7] == (TK_SND[sn].t1 + 8u) / 17u) take_tone(irq, sn);   /* (the SOUND's own TONE, exactly) */
        else if (w >= W_FM) {                    /* a TONE of the track's or the note's own: the SOUND's sweep ends there */
            int32_t v = tn < 15u ? (int32_t)(tn * 255u / 14u) : (int32_t)imin(av.set[t][7], 15) * 17;
            if (irq) sy_tone(TK_SND[sn].tms ? TK_SND[sn].t0 : v, v, TK_SND[sn].tms, TK_SND[sn].ratio);
            else sfx_tone(TK_SND[sn].tms ? TK_SND[sn].t0 : v, v, TK_SND[sn].tms, TK_SND[sn].ratio);
        }
        if (mv && ma) {                          /* MOVE: VIBRATO, TREMOLO, FILTER, PULSE, how much */
            int32_t vb = mv == 1u ? (int32_t)ma * 6 : 0, tr = mv == 2u ? (int32_t)ma * 28 : 0, fl = mv == 3u ? (int32_t)ma * 5 : 0, pw = mv == 4u ? (int32_t)ma * 28 : 0;
            if (irq) sy_move(mv == 3u ? 30 : 55, 0, vb, tr, fl, pw); else sfx_move(mv == 3u ? 30 : 55, 0, vb, tr, fl, pw);
        }
        if (av.set[t][6] && av_cham_on()) { if (irq) sy_bus_n(av.set[t][6]); else sfx_bus_n(av.set[t][6]); }   /* (TO THE CHAMBERS: that many eighths) */
        if (irq) h = sy_now_hold(note, w, vol, att, held ? 700 : TK_SND[sn].dur, held ? 140 : 0, held ? AV_REL[imin(av.set[t][12], 8)] : 120, TV_SEND[e], 0, pn, TV_RSND[r], TV_DRV[d]);
        else h = (sy_cls = MXC_JUKE, sfx_hold(note, w, vol, att, held ? 700 : TK_SND[sn].dur, held ? 140 : 0, held ? AV_REL[imin(av.set[t][12], 8)] : 120, TV_SEND[e], 0, pn, TV_RSND[r], TV_DRV[d]));
        return h;
    } else {                                     /* a hit: its material, tuned, falling, its length, its tone, its breath */
        const uint8_t *k = av.kit + 8u * ((uint32_t)note & 7u);
        uint32_t mat = k[0] & 7u, len = 4u * k[4] + 20u, tone = tn < 15u ? tn : k[5] & 15u, br = k[5] >> 4, hl = k[6] & 15u, dry = k[7] >> 4 & 1u;
        uint32_t e = dry ? 0u : imin(av.set[0][0], 8), r = dry ? 0u : imin(av.set[0][1], 8), far = k[3] & 15u, fast = k[3] >> 4;
        uint32_t sweep = far ? 65536u - far * (fast + 1u) * 16u : 0u;
        int32_t p = k[1];
        uint32_t dk = imin(av.set[0][2], 8);     /* (the whole KIT's DRIVE) */
        vol = (uint32_t)AV_MAT_VOL[mat] * imin(hl, 8) / 8u * plvl / 12u * vel / 100u * TV_DVOL[dk] / 3000u;
        pn = ((int32_t)(k[6] >> 4) - 8) * 10 + ((int32_t)pan - 8) * 6;
        if (AV_MAT_WAVE[mat] >= W_FM) { if (irq) sy_tone(tone * 17, tone * 17, 0, mat == 1u ? 37 : 23); else sfx_tone(tone * 17, tone * 17, 0, mat == 1u ? 37 : 23); }
        if (av.set[0][6] && av_cham_on()) { if (irq) sy_bus_n(av.set[0][6]); else sfx_bus_n(av.set[0][6]); }
        if (irq) { sy_sweep_irq = (uint16_t)sweep; h = sy_now_hold(p, AV_MAT_WAVE[mat], vol, 1, len, 0, 40, TV_SEND[e], (int32_t)(int8_t)k[2], pn, TV_RSND[r], TV_DRV[dk]); }
        else h = sfx_hold_fx(p, 0, AV_MAT_WAVE[mat], vol, 1, len, 0, 40, TV_SEND[e], (int32_t)(int8_t)k[2], pn, sweep, TV_RSND[r], TV_DRV[dk]);
        if (br && !av_nobreath) {                /* (breath: a layer of noise under it) */
            if (irq) sy_now(p, len, W_NOISE, vol * br / 24u, 1, TV_SEND[e], 0, pn, 0);
            else sfx_ex(p, 0, len, W_NOISE, vol * br / 24u, 1, TV_SEND[e], 0, pn, 0);
        }
        return h;
    }
}

/* ---- the player (the interrupt, MUS_SONG with av_on): the song's bars round and round from av_t0; before av_from, a bar
 * of count-in clicks. Each track keeps four voices: a fifth note lets that track's oldest go */
static volatile uint8_t av_click;                /* av_on (ac_music.h): playing; the click on every beat (recording); av_dead: the jukebox's copy, not the dish's */
static volatile uint32_t av_t0, av_from;         /* the tick bar 1 starts at; notes from this tick (before it: the count-in) */
static uint16_t av_vh[AV_NT][AV_NV];             /* each track's voices: handle, and the tick it is let go at */
static uint32_t av_voff[AV_NT][AV_NV];
static uint8_t av_vnext[AV_NT];
static uint8_t av_vhit[AV_NV];                   /* (the KIT's voices: which hit each is, for STOPS) */
static struct { uint8_t tr; uint16_t key; uint32_t tick; } av_sup[8];   /* notes just recorded ahead of the beat: not played twice */
static uint8_t av_supi;
static uint32_t av_heard;                        /* (tests) notes the player has started */
static struct { uint32_t tick; uint8_t tr, nt, vl, ex; } av_rq[16];   /* REPEATS still to come in their step (tick 0: none) */
static volatile struct { uint8_t trk, n, rt, v[2], nt[2]; uint16_t m[2], a[2]; uint32_t t0, len; } rhp;   /* (stage 5) a rhythm heard on its page */
static uint32_t av_rng = 0x2545F491u;            /* (CHANCE: the player's own dice, so the game's are not touched) */
static uint32_t av_ticks(uint32_t ms) { return ms * (tr_bpm_q8 >> 8) * TICKS_BEAT / 60000u; }
static void av_halt(void)                        /* (the main loop) stop playing: every voice of it let go */
{
    uint32_t t, v;
    av_on = 0; av_click = 0; av_prev = 0;
    for (t = 0; t < 16u; t++) av_rq[t].tick = 0;
    for (t = 0; t < AV_NT; t++) for (v = 0; v < AV_NV; v++) if (av_vh[t][v]) { sfx_release(av_vh[t][v]); av_vh[t][v] = 0; }
}
#ifdef DINGHY_HOST
static uint8_t av_vheld[AV_NT][AV_NV];           /* (tests) a voice started held */
#endif
static void av_start(uint32_t t, uint32_t note, uint32_t vel, uint32_t len6, uint32_t ex, uint32_t tick)   /* (the interrupt) */
{
    uint32_t v = av_vnext[t], h, sp;
    av_vnext[t] = (uint8_t)((v + 1u) % AV_NV);
    if (!t && (sp = av.kit[8u * (note & 7u) + 7u] & 15u) != 0u) {   /* STOPS: the hit it cuts off */
        uint32_t u;
        for (u = 0; u < AV_NV; u++) if (av_vh[0][u] && av_vhit[u] == sp - 1u) {
            sy_let_go(av_vh[0][u]); av_vh[0][u] = 0;
#ifdef DINGHY_HOST
            printf("%6u ms  adv: hit %u stops hit %u\n", fm1_ms, (unsigned)(note & 7u), (unsigned)(sp - 1u));
#endif
        }
    }
    if (!t) av_vhit[v] = (uint8_t)(note & 7u);
    if (av_vh[t][v]) sy_let_go(av_vh[t][v]);     /* (a fifth note: the track's oldest goes) */
    h = av_voice(t, (int32_t)note, vel ? vel : 100u, 1, len6 != 0u, ex & 15u);
    av_vh[t][v] = (uint16_t)h;
#ifdef DINGHY_HOST
    av_vheld[t][v] = (uint8_t)(len6 != 0u);
#endif
    av_voff[t][v] = tick + (len6 ? len6 * 6u : t ? av_ticks(TK_SND[av.set[t][4] % TAKE_SND_N].dur) + 1u : av_ticks(4u * av.kit[8u * (note & 7u) + 4u] + 20u) + 1u);
    av_heard++;
}
static void av_tick(uint32_t tick)
{
    uint32_t t, v, len, pos, bar, tk, pass, sw = av_stept() == TICKS_STEP ? imin(av.head[2], 25) * 48u / 100u : 0u;
    int32_t d;
    for (t = 0; t < AV_NT; t++) for (v = 0; v < AV_NV; v++)
        if (av_vh[t][v] && (int32_t)(tick - av_voff[t][v]) >= 0) {
            sy_let_go(av_vh[t][v]); av_vh[t][v] = 0;
#ifdef DINGHY_HOST
            if (av_vheld[t][v]) printf("%6u ms  adv: track %u lets a held note go, tick %u of the song\n", fm1_ms, (unsigned)t, (unsigned)((tick - av_t0) % ((uint32_t)av.nb * av_bt())));
#endif
        }
    for (v = 0; v < 16u; v++)                    /* REPEATS due now */
        if (av_rq[v].tick == tick && av_on) {
            av_rq[v].tick = 0;
            av_start(av_rq[v].tr, av_rq[v].nt, av_rq[v].vl, 0, av_rq[v].ex, tick);
#ifdef DINGHY_HOST
            printf("%6u ms  adv: plays track %u note %u again\n", fm1_ms, (unsigned)av_rq[v].tr, (unsigned)av_rq[v].nt);
#endif
        }
    if (av_prev && (int32_t)(tick - rhp.t0) >= 0) {   /* (stage 5) a rhythm heard on its page, alone */
        uint32_t q = tick - rhp.t0, li;
        if (q >= rhp.len) av_prev = 0;
        else if (!(q % rhp.rt)) for (li = 0; li < 2u; li++) {
            uint32_t s = q / rhp.rt % rhp.n;
            if (rhp.m[li] >> s & 1u) {
                av_start(rhp.trk, rhp.nt[li], rhp.a[li] >> s & 1u ? 124u : rhp.v[li], 0, 0x0Fu, tick);
#ifdef DINGHY_HOST
                printf("%6u ms  adv: hears track %u note %u, step %u\n", fm1_ms, (unsigned)rhp.trk, (unsigned)rhp.nt[li], (unsigned)s);
#endif
            }
        }
    }
    if (!av_on || !av.nb) return;
    d = (int32_t)(tick - av_from);
    if (av_click) {                              /* the click: each beat (a bar of eighths: each step), the bar's first louder */
        uint32_t bt = av_bt(), q = (tick - av_t0) % bt, u = bt % TICKS_BEAT ? av_stept() : TICKS_BEAT;
        if (!(q % u)) sy_now(q ? 79 : 84, 60, W_SQUARE, d < 0 ? 1500 : 900, 1, 0, 0, 0, 0);
    }
    if (d < 0 || av_busy) return;
    len = (uint32_t)av.nb * av_bt(); pos = (tick - av_t0) % len; bar = pos / av_bt(); tk = pos % av_bt();
    for (t = 0; t < AV_NT; t++) {
        uint32_t p = av.set[t][16 + bar], i, key;
        if (p > 15u || (av.mute >> t & 1u) || (av.solo && av.solo != t + 1u)) continue;
        if (t == 4u && sy_load_recent() >= 850u && sy_load >= 850u) continue;   /* (the crystal red: the last track's notes wait) */
        for (pass = 0; pass < 2u; pass++) {      /* (stage 8) SWING: in a bar of sixteenths each second sixteenth of an eighth comes later, by up to 12 ticks at 75 % */
        uint32_t at = pass ? tk - sw : tk;
        if (pass ? !sw || tk < sw || at % 48u != 24u : sw && at % 48u == 24u) continue;
        key = AV_KEY(t, at | p << 9);
        for (i = av_find(key); i < av.n && AV_KEY(av.tr[i], av.at[i]) == key; i++) {
            uint32_t s, len6 = av.ln[i], ch = av.at[i] >> 13 & 3u, rp = av.ex[i] >> 4 & 3u;
            for (s = 0; s < 8u; s++) if (av_sup[s].tr == t && av_sup[s].key == (key & 0x1FFFu) && av_sup[s].tick == tick) break;
            if (s < 8u) { av_sup[s].tick = 0; continue; }
            if (ch) {                            /* CHANCE: 75, 50 or 25 % */
                av_rng ^= av_rng << 13; av_rng ^= av_rng >> 17; av_rng ^= av_rng << 5;
                if ((av_rng >> 7 & 3u) < ch) {
#ifdef DINGHY_HOST
                    printf("%6u ms  adv: track %u note %u left out (chance)\n", fm1_ms, (unsigned)t, (unsigned)av.nt[i]);
#endif
                    continue;
                }
            }
            av_start(t, av.nt[i], av.vl[i], rp ? 0u : len6, av.ex[i], tick);
            for (s = 1; s <= rp; s++) {          /* REPEATS: 2, 3 or 4 in its step, evenly */
                uint32_t q, at = tick + s * av_stept() / (rp + 1u);
                for (q = 0; q < 16u && av_rq[q].tick; q++) { }
                if (q < 16u) { av_rq[q].tick = at ? at : 1u; av_rq[q].tr = (uint8_t)t; av_rq[q].nt = av.nt[i]; av_rq[q].vl = av.vl[i]; av_rq[q].ex = av.ex[i]; }
            }
#ifdef DINGHY_HOST
            printf("%6u ms  adv: plays track %u note %u%s", fm1_ms, (unsigned)t, (unsigned)av.nt[i], len6 && !rp ? " held" : "");
            if (len6 && !rp) printf(" (%u ticks)", (unsigned)len6 * 6u);
            if (av.vl[i] != 100u || (av.ex[i] & 15u) != 15u || rp) printf(" (level %u, tone %u, %u times)", (unsigned)av.vl[i], (unsigned)(av.ex[i] & 15u), (unsigned)rp + 1u);
            if (pass) printf(" swung %u ticks", (unsigned)sw);
            printf("\n");
#endif
        }
        }
    }
}
/* the song's echo, reverb and chamber 1 while it plays (as take_bus does for the normal song) */
static uint8_t av_bus_on;
__attribute__((noinline)) static void av_bus(int on)
{
    static const uint8_t FB[9] = {115, 120, 130, 145, 160, 175, 190, 205, 220};
    if (on) {
        uint32_t s16 = 22050u * 15u / (uint32_t)imax(av.bpm10 / 10, 40), n = s16 * (uint32_t)iclamp(av.head[8] ? av.head[8] : 3, 1, 8), r = imin(av.head[10], 3);
        while (n > SY_DLN) n /= 2u;
        sy_echo_len = n; sy_echo_fb = FB[imin(av.head[9], 8)];
        sy_rv_fb = 214 + (int32_t)r * 10; sy_rv_hold = 4200 + (int32_t)r * 3000;
        sy_efx_lvl = (uint8_t)(av.head[5] ? imin(av.head[5], 8) : 8); sy_efx = (uint8_t)(av.head[4] < EF_N && av.head[5] ? av.head[4] : EF_NONE);
        sy_efx2_lvl = (uint8_t)(av.head[7] ? imin(av.head[7], 8) : 8);   /* (stage 7) chamber 2, after chamber 1; the song's drive */
        sy_efx2 = (uint8_t)(av.head[6] < EF_N && av.head[7] && !(sy_efx_room(av.head[6]) & sy_efx_room(sy_efx)) ? av.head[6] : EF_NONE);
        sy_mix_drive = (uint8_t)imin(av.head[11], 8);
        sy_nv_lim = AV_VOICES;                   /* (Ben, 2026-11-30: at most 14 voices sound for an advanced song: ADVANCED.md section 5) */
        av_bus_on = 1;
    } else if (av_bus_on) {
        sy_echo_len = SY_DLN; sy_echo_fb = 115; sy_rv_fb = 214; sy_rv_hold = 4200; sy_efx = EF_NONE; sy_efx_lvl = 8;
        sy_efx2 = EF_NONE; sy_efx2_lvl = 8; sy_mix_drive = 0; sy_nv_lim = SY_NV;
        av_bus_on = 0;
    }
}
/* the jukebox: YOUR SONG, an ADVANCED one, played (ps_start). Not while the dish has the song open */
static void av_go(uint32_t from)                 /* (the main loop) play from bar 1 at tick from */
{
    av_halt();
    tr_bpm_q8 = (uint32_t)iclamp(av.bpm10, 400, 2400) * 256u / 10u;
    av_t0 = from; av_from = from;
    sy_load_reset();                             /* (the crystal starts the song blue-green) */
    av_on = 1;
}
static int av_play_song(const uint8_t *g, uint32_t n)
{
    if (!av_read(g, n)) return 0;
    av_dead = 1;
    av_go(tr_tick + 1u);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the jukebox plays YOUR SONG (%u notes, %u bars, %u BPM)\n", fm1_ms, (unsigned)av.n, (unsigned)av.nb, (unsigned)(av.bpm10 / 10u));
#endif
    return 1;
}
#ifdef DINGHY_HOST
static void av_round_test(void)                  /* (tests) YOUR SONG read into av and written again: the same bytes? */
{
    uint32_t n = 0, i;
    const uint8_t *g = pr_song_get(0, &n);
    int32_t m;
    if (!g || !av_read(g, n)) { printf("%6u ms  adv: round trip: no ADVANCED YOUR SONG\n", fm1_ms); return; }
    printf("adv: YOUR SONG's bytes: ");
    for (i = 0; i < n; i++) printf("%02x", g[i]);
    printf("\n");
    m = av_write(pr_song, MP_SONG_MAX);
    for (i = 0; i < n && (int32_t)i < m && pr_song[i] == g[i]; i++) { }
    if ((int32_t)n == m && i == n) printf("%6u ms  adv: round trip: %u B read and written again, the same\n", fm1_ms, (unsigned)n);
    else printf("%6u ms  adv: round trip: %u B read, %d written, first differs at %u\n", fm1_ms, (unsigned)n, (int)m, (unsigned)i);
}
#endif
__attribute__((noinline)) static int av_your_song(void)                    /* YOUR SONG is an ADVANCED one */
{
    uint32_t n = 0;
    const uint8_t *g = pr_song_get(0, &n);
    return g && av_is(g);
}

/* ---------------------------------------------------------------- the cards: NORMAL or ADVANCED */
static struct { uint8_t on, adv, from, can_from; int32_t t; } ac;
#define PF_ONCE_ADV 0x80u                        /* (pf.once) the ADVANCED card's first line has been shown */
__attribute__((noinline)) static void cards_open(void)
{
    uint32_t n = 0;
    const uint8_t *g = pr_song_get(0, &n);
    ac.on = 1; ac.t = 0;
    ac.adv = (uint8_t)(g && av_is(g));           /* NORMAL in hand, until an advanced song is the one kept */
    ac.can_from = (uint8_t)(g ? 1u : take_n >= 1u);
    ac.from = ac.adv;                            /* (an advanced song kept: it is opened again) */
}
/* 0: still there; 1 NORMAL; 2 ADVANCED; -1 HOME. A key: NORMAL, and the key goes on to the dish (the stirring) */
__attribute__((noinline)) static int cards_tick(int32_t dt)
{
    int32_t d = in.enc[ENC_SELECT] + in.enc[ENC_KNOB1];
    ac.t += dt;
    if (BDOWN(BTN_HOME)) { ac.on = 0; return -1; }
    if (d) { uint8_t was = ac.adv; ac.adv = (uint8_t)(d > 0); if (ac.adv != was) snd_ui(ac.adv ? 84 : 79); ac.t = 0; }
    if (in.enc[ENC_PRESETS] && ac.adv) {
        if (ac.can_from) { ac.from ^= 1u; snd_ui(ac.from ? 84 : 76); }
        else snd_ui(60);
    }
    if ((in.kdown && !ac.adv) || BDOWN(BTN_PLAY)) {
        int r = ac.adv && !in.kdown ? 2 : !ac.adv ? 1 : 0;
        if (!r) return 0;
        ac.on = 0; snd_ui(88);
        if (r == 2 && !(pf.once & PF_ONCE_ADV)) { pf.once |= PF_ONCE_ADV; pf_dirty = 1; }
#ifdef DINGHY_HOST
        printf("%6u ms  adv: the cards: %s%s\n", fm1_ms, r == 2 ? "ADVANCED, " : "NORMAL", r == 2 ? (ac.from ? "FROM YOUR SONG" : "EMPTY") : "");
#endif
        return r;
    }
    led_play_breathe = 1;
    return 0;
}
static void avc_card(int32_t x, int32_t y, int32_t w, int32_t h, int on, int rings, int title, int lines, uint32_t tm)
{
    int32_t cx = x + w / 2, cy = y + 50, i, a = ts(1, 2);
    galpha(on ? 256 : 150); grect(x, y, w, h, th->panel); galpha(256);
    gbox(x, y, w, h, on ? th->text : th->mute);
    if (on) gbox(x - 1, y - 1, w + 2, h + 2, th->text);
    for (i = 0; i < rings; i++) {
        int32_t rx = 40 - i * 7;
        garc(cx, cy, rx, rx * 55 / 100, 0, 65536, th->caps[i % 5], 0);
        gdisc(cx + ((rx * icos((int32_t)(tm * 20u) + i * 13000)) >> 14), cy + ((rx * 55 / 100 * isin((int32_t)(tm * 20u) + i * 13000)) >> 14), 2, th->caps[i % 5]);
    }
    if (rings == 1) for (i = 0; i < 6; i++) gdisc(cx + ((40 * icos(i * 10923)) >> 14), cy + ((22 * isin(i * 10923)) >> 14), 2, th->caps[i % 5]);
    gfit(cx, y + 92, w - 8, TR(title), on ? th->text : th->mute, ts(2, 3));
    gblock(x + 4, y + 104 + 2 * ts(2, 3), w - 8, TR(lines), th->mute, a, 1);
}
__attribute__((noinline)) static void cards_draw(void)
{
    uint32_t tm = (uint32_t)ac.t;
    int32_t st = ts(2, 4), a = ts(1, 3), fy;
    AC_SIDES();
    gclear(th->bg);
    gfit(120, 6 + 2 * st, 232, TR(T_AV_TITLE), th->text, st);
    gfit(120, 14 + 5 * st + 2 * a, 232, TR(T_AV_HOW), th->mute, a);
    avc_card(10, 40 + 5 * st, 106, 150, !ac.adv, 1, T_AV_NORMAL, T_AV_NORMAL2, tm);
    avc_card(124, 40 + 5 * st, 106, 150, ac.adv, 5, T_AV_ADV, T_AV_ADV2, tm);
    TCH_AT(10, 40 + 5 * st, 106, 150, TCH_LINE, TCHL(0, !ac.adv, ENC_SELECT, TCH_NOENC, BTN_PLAY, 0));   /* (touch, stage 8: a card tapped: picked, and on) */
    TCH_AT(124, 40 + 5 * st, 106, 150, TCH_LINE, TCHL(1, ac.adv, ENC_SELECT, TCH_NOENC, BTN_PLAY, 0));
    fy = gfoot(238, TR(T_AV_CARDS_FOOT), th->pad, th->bg, imax(1, ts(1, 2) - 1));
    if (ac.adv) {
        fy = gfoot(fy - 2, TR(ac.from ? T_AV_FROM : T_AV_EMPTY), ac.can_from ? th->caps[2] : th->mute, th->bg, a);
        gfoot(fy - 2, TR(pf.once & PF_ONCE_ADV ? T_AV_STAYS : T_AV_FIRST), th->mute, th->bg, imax(1, ts(1, 2) - 1));
    }
}

/* ---------------------------------------------------------------- the advanced dish: THE STEPS */
static struct {
    int32_t t, msg_t, rec_hold, count, chord_t, say_t;
    uint8_t step, hit, cbar, cstep, edit_used;
    uint8_t tab, row, krow, kask, kq, srow, crow, cout, help, kput, kstretch;   /* (stage 9) a key's note just put, still held; it was stretched */                /* (stage 3) 0 THE STEPS, 1 VOICE (the KIT: THE KIT), 2 MIX; the row in hand on VOICE, on THE
                                                    KIT; asking before another ready kit is loaded (1 + which), and why (1: a rhythm suits it); (stage 5) 5 RHYTHMS, 6 SONG and its row; (stage 6) 7 THE BARS; (stage 7) 8 CHAMBERS, its row, the EFFECT a message names */   /* (stage 2) the step in hand; the KIT's hit in hand; a chord's step; EDIT held turned something */
    char say[40];                                /* what a knob just set, over the strip */
    uint16_t msg;                                /* (a text's number: they are past 255) */
    uint8_t trk, bar, rec, ask, opened, sel_used, dirty, play_up;   /* (play_up: the PLAY that opened it, let go here: not a start) */   /* the track in hand; the bar in hand; recording; the message;
                                                    asking on the way out; opened from YOUR SONG (it is what KEEP replaces) */
} adv;
static uint32_t av_hk_h[AC_NKEY], av_hk_t[AC_NKEY];   /* a key held: its sounding note's handle; when it was pressed (ticks) */
static uint16_t av_hk_key[AC_NKEY];              /* ... the note it made while recording (pattern | tick) + 1, 0 none */
static uint8_t av_hk_tr[AC_NKEY];
static struct { uint16_t at[AV_UNDO]; uint8_t tr[AV_UNDO], nt[AV_UNDO], vl[AV_UNDO], ln[AV_UNDO], ex[AV_UNDO], n, ok; } av_undo;
static void adv_msg(int id)
{
    adv.msg = (uint16_t)id; adv.msg_t = 1800; adv.say_t = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: says %s\n", fm1_ms, TR(id));
#endif
}
static struct { uint8_t nt, vl, ln, ex, ch; } av_last[AV_NT];   /* each track's last note put or changed: what a key or PRESETS puts */
static int32_t av_key_note(uint32_t t, uint32_t k)   /* a key -> the note it makes on track t (the KIT: the hit, -1 none) */
{
    static const uint8_t WHITE[8] = {0, 2, 4, 6, 7, 9, 11, 12};
    uint32_t h;
    if (!t) { for (h = 0; h < 8u && WHITE[h] != k; h++) { } return h < 8u ? (int32_t)h : -1; }
    if (av.scale == 255u) return 53 + (int32_t)k;   /* (stage 8) KEYS PLAY ALL KEYS: the 27 as a piano from F3 */
    {   /* KEYS PLAY a scale of the music room's from its root: three octaves over the 27 keys, from C4 (C MAJOR PENTA: as the normal dish) */
        const uint8_t *sc = RSC[av.scale % RSC_N];
        int32_t n = sc[0], d = (int32_t)k * 3 * n / 26;
        return 60 + (int32_t)(av.key % 12u) + sc[1 + d % n] + 12 * (d / n);
    }
}
/* ---- (stage 2) step editing on THE STEPS. A note belongs to the step nearest it, so a note recorded off the grid or moved
 * a few ticks is still the step's. With the KIT in hand the note in hand is one hit (the hit in hand if the step has it,
 * else its first); on a track it is every note on the step, so a chord changes as one */
#define AV_KEYX(tr, p, tk) ((uint32_t)(tr) << 13 | (uint32_t)(p) << 9) + (uint32_t)(tk)   /* (no mask: tk may be 512, the next pattern's start) */
static uint32_t adv_range(uint32_t bar, uint32_t step, uint32_t *i1)   /* the step's notes on the track in hand: [i0, *i1) */
{
    uint32_t p = av.set[adv.trk][16 + bar], st = av_stept(), lo = step ? step * st - st / 2u : 0u, hi = step + 1u >= av_nsteps() ? av_bt() : step * st + st / 2u;
    if (p > 15u) { *i1 = 0; return 0; }
    *i1 = av_find(AV_KEYX(adv.trk, p, hi));
    return av_find(AV_KEYX(adv.trk, p, lo));
}
static int adv_sel(uint32_t *a, uint32_t *b)     /* the note in hand: [*a, *b); 0: no note on the step in hand */
{
    uint32_t i0 = adv_range(adv.bar, adv.step, b), i;
    if (i0 >= *b) return 0;
    *a = i0;
    if (!adv.trk) { for (i = i0; i < *b && av.nt[i] != adv.hit; i++) { } *a = i < *b ? i : i0; *b = *a + 1u; }
    return 1;
}
static void adv_remember(uint32_t i)
{
    uint32_t t = av.tr[i];
    av_last[t].nt = av.nt[i]; av_last[t].vl = av.vl[i]; av_last[t].ln = av.ln[i]; av_last[t].ex = av.ex[i]; av_last[t].ch = (uint8_t)(av.at[i] >> 13 & 3u);
    if (!t) adv.hit = (uint8_t)(av.nt[i] & 7u);
}
static void adv_hear(uint32_t i)                 /* a note in hand changed: heard as it is now */
{
    uint32_t t = av.tr[i];
    sfx_release_in(av_voice(t, av.nt[i], av.vl[i], 0, 0, av.ex[i] & 15u), t ? (uint32_t)imin(TK_SND[av.set[t][4] % TAKE_SND_N].dur, 900) : 4u * av.kit[8u * (av.nt[i] & 7u) + 4u] + 30u);
}
static void adv_go_step(int32_t d)               /* SELECT: the step in hand, round the ring and on into the next bar */
{
    int32_t ns = (int32_t)av_nsteps(), all = (int32_t)av.nb * ns, s = ((int32_t)adv.bar * ns + adv.step + d) % all;
    if (s < 0) s += all;
    adv.bar = (uint8_t)(s / ns); adv.step = (uint8_t)(s % ns);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the step in hand: bar %u step %u\n", fm1_ms, (unsigned)adv.bar + 1u, (unsigned)adv.step);
#endif
}
static int32_t av_in_scale(int32_t m)
{
    const uint8_t *sc = RSC[av.scale % RSC_N];
    int32_t pc = ((m - (int32_t)av.key) % 12 + 12) % 12, i;
    if (av.scale >= RSC_N) return 1;             /* (ALL KEYS) */
    for (i = 1; i <= sc[0]; i++) if (sc[i] == pc) return 1;
    return 0;
}
static int32_t av_scale_step(int32_t n, int32_t d)   /* n moved d notes of the song's scale */
{
    int32_t m = n, s = d > 0 ? 1 : -1;
    while (d) { m += s; if (m < 0 || m > 127) break; if (av_in_scale(m)) { n = m; d -= s; } }
    return n;
}
static void adv_say_s(char **w, const char *x) { while (*x && *w < adv.say + sizeof adv.say - 1) *(*w)++ = *x++; **w = 0; }
static void adv_say_n(char **w, int32_t v, int sign)
{
    char b[8]; int n = 0;
    if (v < 0) { b[n++] = '-'; v = -v; } else if (sign) b[n++] = '+';
    if (v >= 100) b[n++] = (char)('0' + v / 100 % 10);
    if (v >= 10) b[n++] = (char)('0' + v / 10 % 10);
    b[n++] = (char)('0' + v % 10); b[n] = 0;
    adv_say_s(w, b);
}
static const uint8_t AV_LENS[17] = {0, 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 255};   /* LENGTH, in 64ths of a bar */
static void adv_say(int what, uint32_t i)        /* what a knob set, over the strip: its name and the note in hand's value */
{
    char *w = adv.say;
    adv.say[0] = 0;
    adv_say_s(&w, TR(what)); adv_say_s(&w, "  ");
    if (what == T_AV_LENGTH) {
        uint32_t u = av.ln[i], g = 64;
        if (!u) adv_say_s(&w, TR(T_AV_RINGS));
        else if (u == 255u) adv_say_n(&w, 4, 0);
        else { while (u % g || 64u % g) g /= 2u; adv_say_n(&w, (int32_t)(u / g), 0); if (64u / g > 1u) { adv_say_s(&w, "/"); adv_say_n(&w, (int32_t)(64u / g), 0); } }
    } else if (what == T_AV_LEVEL) adv_say_n(&w, av.vl[i], 0);
    else if (what == T_AV_TONE) { if ((av.ex[i] & 15u) == 15u) adv_say_s(&w, TR(T_AV_TRKTONE)); else adv_say_n(&w, av.ex[i] & 15u, 0); }
    else if (what == T_AV_CHANCE) { uint32_t c = av.at[i] >> 13 & 3u; if (!c) adv_say_s(&w, TR(T_AV_ALWAYS)); else { adv_say_n(&w, (int32_t)(100u - 25u * c), 0); adv_say_s(&w, " %"); } }
    else if (what == T_AV_REPEATS) { uint32_t r = av.ex[i] >> 4 & 3u; if (!r) adv_say_s(&w, TR(T_AV_ONCE)); else adv_say_n(&w, (int32_t)r + 1, 0); }
    else if (what == T_AV_TIMING) adv_say_n(&w, (int32_t)(av.at[i] & 0x1FFu) - (int32_t)(adv.step * av_stept()), 1);
    else if (what == T_AV_SNAP) adv_say_s(&w, TR(T_AV_SNAP0 + (av.head[12] & 3u)));
    adv.say_t = 1800; adv.msg_t = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u bar %u step %u: %s\n", fm1_ms, (unsigned)adv.trk, (unsigned)adv.bar + 1u, (unsigned)adv.step, adv.say);
#endif
}
static void adv_put_at(uint32_t bar, uint32_t step, uint32_t note, int toggle)   /* a note on a step (toggle: the same note there is taken off) */
{
    uint32_t p = av.set[adv.trk][16 + bar], i0, i1, i, ob = adv.bar, os = adv.step;
    int r;
    if (p > 15u) { p = bar; av.set[adv.trk][16 + bar] = (uint8_t)bar; }
    adv.bar = (uint8_t)bar; adv.step = (uint8_t)step;
    i0 = adv_range(bar, step, &i1);
    adv.bar = (uint8_t)ob; adv.step = (uint8_t)os;
    for (i = i0; i < i1 && av.nt[i] != note; i++) { }
    if (i < i1 && toggle) {                      /* (the same key again: off, and undo gives it back) */
        av_undo.ok = 1; av_undo.n = 1; av_undo.at[0] = av.at[i]; av_undo.tr[0] = av.tr[i]; av_undo.nt[0] = av.nt[i]; av_undo.vl[0] = av.vl[i]; av_undo.ln[0] = av.ln[i]; av_undo.ex[0] = av.ex[i];
        av_remove(i); adv.dirty = 1;
#ifdef DINGHY_HOST
        printf("%6u ms  adv: track %u bar %u step %u: note %u taken off\n", fm1_ms, (unsigned)adv.trk, (unsigned)bar + 1u, (unsigned)step, (unsigned)note);
#endif
        return;
    }
    if (i < i1) return;
    {
        const uint32_t t = adv.trk;
        uint32_t vl = av_last[t].vl ? av_last[t].vl : 100u;
        r = av_insert(t, (step * av_stept()) | p << 9 | (uint32_t)av_last[t].ch << 13, note, vl, t ? av_last[t].ln : 0u, av_last[t].vl ? av_last[t].ex : 0x0Fu);
    }
    if (r < 0) { adv_msg(T_TAKE_FULL); return; }
    adv.dirty = 1;
    av_last[adv.trk].nt = (uint8_t)note;
    if (!adv.trk) adv.hit = (uint8_t)(note & 7u);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: put on track %u, bar %u, step %u: %s %u\n", fm1_ms, (unsigned)adv.trk, (unsigned)bar + 1u, (unsigned)step, adv.trk ? "note" : AV_HIT_NAME[note & 7u], (unsigned)note);
#endif
}
static void adv_key_put(uint32_t k)              /* stopped, or playing without REC: a key puts its note on the step in hand and moves on a step;
                                                    keys pressed together (within 120 ms) make a chord on the same step */
{
    int32_t note = av_key_note(adv.trk, k);
    if (note < 0) return;
    if (adv.chord_t <= 0) { adv.cbar = adv.bar; adv.cstep = adv.step; adv_go_step(1); adv.kstretch = 0; }
    adv.chord_t = 120;
    adv_put_at(adv.cbar, adv.cstep, (uint32_t)note, 1);
    adv.kput = 1;
}
/* (stage 9, Ben 2026-11-30: held notes by steps) while the key that put a note is still held, SELECT makes it (the chord) longer or
   shorter by a step; letting go of the keys moves the step in hand on past its end. The FM-1's SELECT has no push switch to hold */
static void adv_key_stretch(int32_t d)
{
    uint32_t i0, i1, i, ob = adv.bar, os = adv.step, st6 = av_stept() / 6u, n = 0;
    if (!adv.trk) { adv_msg(T_AV_HITLEN); return; }
    adv.bar = adv.cbar; adv.step = adv.cstep;
    i0 = adv_range(adv.cbar, adv.cstep, &i1);
    adv.bar = (uint8_t)ob; adv.step = (uint8_t)os;
    for (i = i0; i < i1; i++) {
        int32_t steps = av.ln[i] ? ((int32_t)av.ln[i] + (int32_t)st6 - 1) / (int32_t)st6 : 0;
        steps = iclamp(steps + (d > 0 ? 1 : -1), 0, (int32_t)(255u / st6));
        av.ln[i] = (uint8_t)((uint32_t)steps * st6); n++;
    }
    if (!n) return;
    av_last[adv.trk].ln = av.ln[i0];
    adv.kstretch = 1; adv.dirty = 1;
    adv_say(T_AV_LENGTH, i0); snd_ui(72 + (int32_t)(av.ln[i0] / st6) % 24);
    adv_hear(i0);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u bar %u step %u: held for %u steps\n", fm1_ms, (unsigned)adv.trk, (unsigned)adv.cbar + 1u, (unsigned)adv.cstep, (unsigned)(av.ln[i0] / st6));
#endif
}
static void adv_key_done(void)                   /* the keys let go after a note was put: on past a stretched note's end */
{
    uint32_t i0, i1, ob = adv.bar, os = adv.step, st6 = av_stept() / 6u, steps;
    adv.kput = 0;
    if (!adv.kstretch) return;
    adv.kstretch = 0;
    adv.bar = adv.cbar; adv.step = adv.cstep;
    i0 = adv_range(adv.cbar, adv.cstep, &i1);
    if (i0 >= i1) { adv.bar = (uint8_t)ob; adv.step = (uint8_t)os; return; }
    steps = (av.ln[i0] + st6 - 1u) / st6;
    adv_go_step((int32_t)imax(1, (int32_t)steps));
}
static void adv_presets(int32_t d)               /* PRESETS: the note in hand's pitch (the KIT: its hit); on an empty step, the last note put */
{
    uint32_t a, b, i;
    if (!adv_sel(&a, &b)) {
        uint32_t n = av_last[adv.trk].vl ? av_last[adv.trk].nt : adv.trk ? (uint32_t)av_key_note(adv.trk, 0) : adv.hit;
        adv_put_at(adv.bar, adv.step, n, 0);
        if (adv_sel(&a, &b)) adv_hear(a);
        return;
    }
    for (i = a; i < b; i++) {
        uint32_t n = adv.trk ? (uint32_t)av_scale_step(av.nt[i], d) : (uint32_t)iclamp((int32_t)av.nt[i] + d, 0, 7);
        av.nt[i] = (uint8_t)n;
    }
    adv.dirty = 1; adv_remember(a); adv_hear(a);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u bar %u step %u: %s %u\n", fm1_ms, (unsigned)adv.trk, (unsigned)adv.bar + 1u, (unsigned)adv.step, adv.trk ? "pitch" : "hit", (unsigned)av.nt[a]);
#endif
}
static void adv_knob(uint32_t kn, int32_t d)     /* KNOB 1-4 on the note in hand: LENGTH, LEVEL, TONE, CHANCE; SEL held with KNOB 4: REPEATS */
{
    uint32_t a, b, i, what = kn == 0u ? T_AV_LENGTH : kn == 1u ? T_AV_LEVEL : kn == 2u ? T_AV_TONE : BHELD(BTN_SEL) ? T_AV_REPEATS : T_AV_CHANCE;
    if (!adv_sel(&a, &b)) { adv_msg(T_AV_NONOTE); return; }
    if (kn == 0u && !adv.trk) { adv_msg(T_AV_HITLEN); return; }
    if (what == T_AV_REPEATS) adv.sel_used = 1;
    for (i = a; i < b; i++) {
        if (what == T_AV_LENGTH) {
            int32_t j = 16;
            while (j > 0 && AV_LENS[j] > av.ln[i]) j--;
            av.ln[i] = AV_LENS[iclamp(j + d, 0, 16)];
        } else if (what == T_AV_LEVEL) av.vl[i] = (uint8_t)iclamp((int32_t)av.vl[i] + 8 * d, 1, 127);
        else if (what == T_AV_TONE) {
            int32_t v = (av.ex[i] & 15u) == 15u ? -1 : (int32_t)(av.ex[i] & 15u);
            v = iclamp(v + d, -1, 14);
            av.ex[i] = (uint8_t)((av.ex[i] & 0xF0u) | (v < 0 ? 15u : (uint32_t)v));
        } else if (what == T_AV_CHANCE) av.at[i] = (uint16_t)((av.at[i] & ~0x6000u) | (uint32_t)iclamp((int32_t)(av.at[i] >> 13 & 3u) - d, 0, 3) << 13);
        else av.ex[i] = (uint8_t)((av.ex[i] & 0xCFu) | (uint32_t)iclamp((int32_t)(av.ex[i] >> 4 & 3u) + d, 0, 3) << 4);
    }
    adv.dirty = 1; adv_remember(a);
    if (what == T_AV_LEVEL || what == T_AV_TONE) adv_hear(a);
    adv_say((int)what, a);
}
static void adv_micro(int32_t d)                 /* EDIT held with SELECT: the note in hand moved by ticks off its step */
{
    uint32_t a, b, i, n = 0, st = av_stept(), base = adv.step * st;
    int32_t off, lo, hi, dd;
    uint16_t at[8]; uint8_t nt[8], vl[8], ln[8], ex[8];
    adv.edit_used = 1;
    if (!adv_sel(&a, &b)) { adv_msg(T_AV_NONOTE); return; }
    off = (int32_t)(av.at[a] & 0x1FFu) - (int32_t)base;
    lo = -(int32_t)imin((int32_t)(st / 2u), (int32_t)base); hi = (int32_t)st / 2 - 1;
    if (adv.step + 1u >= av_nsteps()) hi = imin(hi, (int32_t)(av_nsteps() * st) - 1 - (int32_t)base);
    dd = iclamp(off + d, lo, hi) - off;
    if (!dd) { adv_say(T_AV_TIMING, a); return; }
    for (i = a; i < b && n < 8u; i++, n++) { at[n] = av.at[i]; nt[n] = av.nt[i]; vl[n] = av.vl[i]; ln[n] = av.ln[i]; ex[n] = av.ex[i]; }
    for (i = n; i > 0u; i--) av_remove(a + i - 1u);
    for (i = 0; i < n; i++) {
        uint32_t tk = (uint32_t)iclamp((int32_t)(at[i] & 0x1FFu) + dd, 0, 511);
        av_insert(adv.trk, (at[i] & ~0x1FFu) | tk, nt[i], vl[i], ln[i], ex[i]);
    }
    adv.dirty = 1;
    if (adv_sel(&a, &b)) adv_say(T_AV_TIMING, a);
}
/* (stage 4) EUCLID's state and its even spreading, here for adv_open */
typedef struct { uint8_t on, hits, steps, turn, loose; } av_eu_t;
static struct {
    av_eu_t l[9];                                /* the KIT's eight hits' lanes, then a track's */
    uint8_t more[4], mode, var, all, full, trk, bar, nbars, active, msg;
    uint32_t seed;
} eu;
/* (stage 5) RHYTHMS' state: the tradition and the rhythm in hand in each; asking for the bar; a lay waiting on the kit's
   question; undo gives back the bar a rhythm was laid into; the rhythms whose kit was offered already */
static struct { uint8_t from, which[6], ask, pend, undo; uint32_t offered; } avr;
static uint8_t av_help_seen;
static void save_soon(void);
static void adv_bars(int32_t d);                     /* (stage 8) the advanced dish's four cards seen (the save's jk.rsv[1] bit 0) */
static void eu_clear_bars(int32_t hit);
static void av_set_bar(int32_t steps, int32_t unit);
#ifdef DINGHY_HOST
static void rh_test(void);
static void av_pairs_test(void);
static void av_load_test(void);
static void av_crystal_test(void);
#endif
static uint32_t eu_rnd(void) { eu.seed ^= eu.seed << 13; eu.seed ^= eu.seed >> 17; eu.seed ^= eu.seed << 5; return eu.seed; }
/* the even spreading: k hits in n steps, turned; LOOSE moves some a step off their places, never more or fewer */
__attribute__((noinline)) static uint32_t eu_lane(uint32_t n, uint32_t k, uint32_t turn, uint32_t loose)   /* bit i: step i is a hit */
{
    uint32_t m = 0, i, moved = 0, want;
    n = (uint32_t)iclamp((int32_t)n, 1, 32); k = imin(k, n);
    for (i = 0; i < n; i++) if ((i * k) % n < k) m |= 1u << ((i + turn) % n);
    want = (loose * k + 8u) / 16u;               /* (LOOSE 8: half of them) */
    for (i = 0; i < 4u * n && moved < want; i++) {
        uint32_t a = eu_rnd() % n, b = (a + (eu_rnd() & 1u ? 1u : n - 1u)) % n;
        if ((m >> a & 1u) && !(m >> b & 1u)) { m &= ~(1u << a); m |= 1u << b; moved++; }
    }
    return m;
}
/* ---- (stage 3) the tabs: VOICE (a track's sound), MIX (the KIT and four tracks at once), THE KIT (EDIT with the KIT in hand) */
#define AV_VROWS 9
#define AV_KROWS 14
static const uint16_t AV_VROW[AV_VROWS] = {T_AV_SOUND, T_AV_TONE, T_AV_OCTAVE, T_AV_MOVE, T_AV_HOWMUCH, T_AV_ATTACK, T_AV_RELEASE, T_AV_DRIVE, T_AV_CHAMB};
static const uint8_t AV_VSET[AV_VROWS] = {4, 7, 8, 9, 10, 11, 12, 2, 6};                  /* (the settings byte each row is) */
static const uint8_t AV_VMAX[AV_VROWS] = {11, 15, 4, 4, 8, 8, 8, 8, 8};
static const uint16_t AV_KROW[AV_KROWS] = {T_AV_KITROW, T_AV_MADEOF, T_AV_TUNE, T_AV_FALL, T_AV_FALLSP, T_AV_LENGTH, T_AV_TONE, T_AV_BREATH,
                                          T_AV_LEVEL, T_AV_PAN, T_AV_STOPS, T_AV_DRY, T_AV_KDRIVE, T_AV_KCHAMB};
static int av_kit_changed(void)
{
    const uint8_t *r = av_kit_ready(av.set[0][15]);
    uint32_t i;
    for (i = 0; i < 64u; i++) if (av.kit[i] != r[i]) return 1;
    return 0;
}
static void av_num(char *b, int32_t v, int sign)  /* a number into b (8 bytes) */
{
    char *w = b; int32_t n = 0;
    if (v < 0) { *w++ = '-'; v = -v; } else if (sign && v) *w++ = '+';
    if (v >= 100) w[n++] = (char)('0' + v / 100 % 10);
    if (v >= 10) w[n++] = (char)('0' + v / 10 % 10);
    w[n++] = (char)('0' + v % 10); w[n] = 0;
}
static const char *av_pan_s(char *b, uint32_t p) /* LEFT n, MIDDLE, RIGHT n */
{
    char n[8]; const char *x = TR(p < 8u ? T_AV_LEFT : T_AV_RIGHT); int32_t i = 0;
    if (p == 8u) return TR(T_AV_MIDDLE);
    while (*x && i < 20) b[i++] = *x++;
    b[i++] = ' '; av_num(n, p < 8u ? 8 - (int32_t)p : (int32_t)p - 8, 0);
    for (x = n; *x; ) b[i++] = *x++;
    b[i] = 0;
    return b;
}
static const char *av_vval(uint32_t t, uint32_t r, char *b)   /* a VOICE row's value, as words */
{
    uint32_t v = av.set[t][AV_VSET[r]];
    if (r == 0u) return TK_SND_NAME[v % TAKE_SND_N];
    if (r == 2u) { av_num(b, (int32_t)v - 2, 1); return b; }
    if (r == 3u) return TR(T_AV_MV0 + imin(v, 4));
    av_num(b, (int32_t)v, 0);
    return b;
}
static const char *av_kval(uint32_t h, uint32_t r, char *b)   /* THE KIT's row r for hit h, as words */
{
    const uint8_t *k = av.kit + 8u * (h & 7u);
    char n[8]; int32_t i = 0;
    const char *x;
    switch (r) {
    case 0: return AV_KIT_NAME[av.set[0][15] % AV_KITS];
    case 1: return AV_MAT_NAME[k[0] & 7u];
    case 2: rm_note_name(b, k[1]); i = 0; while (b[i]) i++; if ((int8_t)k[2]) { b[i++] = ' '; av_num(n, (int8_t)k[2], 1); for (x = n; *x; ) b[i++] = *x++; b[i] = 0; } return b;
    case 3: av_num(b, k[3] & 15u, 0); return b;
    case 4: av_num(b, k[3] >> 4, 0); return b;
    case 5: av_num(b, k[4], 0); return b;
    case 6: av_num(b, k[5] & 15u, 0); return b;
    case 7: av_num(b, k[5] >> 4, 0); return b;
    case 8: av_num(b, k[6] & 15u, 0); return b;
    case 9: return av_pan_s(b, k[6] >> 4);
    case 10: return (k[7] & 15u) ? AV_HIT_NAME[((k[7] & 15u) - 1u) & 7u] : TR(T_AV_SNAP3);
    case 11: return TR(k[7] >> 4 & 1u ? T_AV_YES : T_AV_NO);
    case 12: av_num(b, av.set[0][2], 0); return b;
    default: av_num(b, av.set[0][6], 0); return b;
    }
}
static void adv_hit_hear(uint32_t h) { sfx_release_in(av_voice(0, (int32_t)(h & 7u), 100, 0, 0, 15), 4u * av.kit[8u * (h & 7u) + 4u] + 30u); }
static void adv_kit_load(uint32_t which)
{
    const uint8_t *r = av_kit_ready(which);
    uint32_t i;
    av_busy = 1;
    for (i = 0; i < 64u; i++) av.kit[i] = r[i];
    av.set[0][15] = (uint8_t)(which % AV_KITS); av.kitset = 1; adv.dirty = 1;
    av_busy = 0;
    snd_ui(84);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the KIT is now %s\n", fm1_ms, AV_KIT_NAME[which % AV_KITS]);
#endif
}
static void adv_kit_set(uint32_t r, int32_t d)   /* THE KIT: row r of the hit in hand moved d */
{
    uint8_t *k = av.kit + 8u * adv.hit;
    char b[24];
    if (r == 0u) {
        uint32_t w = (uint32_t)(((int32_t)(av.set[0][15] % AV_KITS) + d % AV_KITS + AV_KITS) % AV_KITS);
        if (av_kit_changed()) { adv.kask = (uint8_t)(w + 1u); snd_ui(79); }
        else adv_kit_load(w);
        return;
    }
    switch (r) {
    case 1: k[0] = (uint8_t)iclamp((int32_t)(k[0] & 7u) + d, 0, 7); break;
    case 2: k[1] = (uint8_t)iclamp((int32_t)k[1] + d, 12, 115); break;
    case 3: k[3] = (uint8_t)((k[3] & 0xF0u) | (uint32_t)iclamp((int32_t)(k[3] & 15u) + d, 0, 15)); break;
    case 4: k[3] = (uint8_t)((k[3] & 0x0Fu) | (uint32_t)iclamp((int32_t)(k[3] >> 4) + d, 0, 15) << 4); break;
    case 5: k[4] = (uint8_t)iclamp((int32_t)k[4] + 4 * d, 0, 255); break;
    case 6: k[5] = (uint8_t)((k[5] & 0xF0u) | (uint32_t)iclamp((int32_t)(k[5] & 15u) + d, 0, 15)); break;
    case 7: k[5] = (uint8_t)((k[5] & 0x0Fu) | (uint32_t)iclamp((int32_t)(k[5] >> 4) + d, 0, 8) << 4); break;
    case 8: k[6] = (uint8_t)((k[6] & 0xF0u) | (uint32_t)iclamp((int32_t)(k[6] & 15u) + d, 0, 8)); break;
    case 9: k[6] = (uint8_t)((k[6] & 0x0Fu) | (uint32_t)iclamp((int32_t)(k[6] >> 4) + d, 0, 15) << 4); break;
    case 10: k[7] = (uint8_t)((k[7] & 0xF0u) | (uint32_t)iclamp((int32_t)(k[7] & 15u) + d, 0, 8)); break;
    case 11: k[7] ^= 1u << 4; break;
    case 12: av.set[0][2] = (uint8_t)iclamp((int32_t)av.set[0][2] + d, 0, 8); break;
    default: av.set[0][6] = (uint8_t)iclamp((int32_t)av.set[0][6] + d, 0, 8); break;
    }
    av.kitset = 1; adv.dirty = 1;
    adv_hit_hear(adv.hit);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the KIT: %s %s %s\n", fm1_ms, AV_HIT_NAME[adv.hit], TR(AV_KROW[r]), av_kval(adv.hit, r, b));
#endif
    (void)b;
}
static void adv_tune_cents(int32_t d)            /* KNOB 1 on THE KIT: TUNE in 5 cents, on into the next note */
{
    uint8_t *k = av.kit + 8u * adv.hit;
    int32_t c = (int8_t)k[2] + 5 * d, n = k[1];
    char b[24];
    while (c > 50) { c -= 100; n++; }
    while (c < -50) { c += 100; n--; }
    if (n < 12 || n > 115) return;
    k[1] = (uint8_t)n; k[2] = (uint8_t)(int8_t)c; av.kitset = 1; adv.dirty = 1;
    adv_hit_hear(adv.hit);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the KIT: %s TUNE %s\n", fm1_ms, AV_HIT_NAME[adv.hit], av_kval(adv.hit, 2, b));
#endif
    (void)b;
}
static void adv_voice_set(uint32_t r, int32_t d) /* VOICE: the track in hand's row r moved d */
{
    uint32_t t = adv.trk, i = AV_VSET[r];
    char b[12];
    if (r == 0u) { av.set[t][4] = (uint8_t)(((int32_t)av.set[t][4] % TAKE_SND_N + d % TAKE_SND_N + TAKE_SND_N) % TAKE_SND_N); av.set[t][7] = (uint8_t)((TK_SND[av.set[t][4]].t1 + 8u) / 17u); }
    else av.set[t][i] = (uint8_t)iclamp((int32_t)av.set[t][i] + d, 0, AV_VMAX[r]);
    adv.dirty = 1;
    sfx_release_in(av_voice(t, key_note(13) + 12, 100, 0, 0, 15), (uint32_t)imin(TK_SND[av.set[t][4] % TAKE_SND_N].dur, 900));
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u %s %s\n", fm1_ms, (unsigned)t, TR(AV_VROW[r]), av_vval(t, r, b));
#endif
    (void)b;
}
static void adv_mix_state(uint32_t t, int32_t d) /* MIX, PRESETS: PLAYS, MUTED, ALONE */
{
    int32_t st = av.solo == t + 1u ? 2 : (av.mute >> t & 1u) ? 1 : 0;
    st = ((st + d) % 3 + 3) % 3;
    av.mute &= (uint8_t)~(1u << t); if (av.solo == t + 1u) av.solo = 0;
    if (st == 1) av.mute |= (uint8_t)(1u << t);
    if (st == 2) av.solo = (uint8_t)(t + 1u);
    adv.dirty = 1; snd_ui(72 + st * 4);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u %s\n", fm1_ms, (unsigned)t, st == 2 ? "alone" : st ? "muted" : "plays");
#endif
}
static void adv_mix_knob(uint32_t kn, int32_t d) /* MIX, KNOB 1-4: the track in hand's LEVEL, PAN, ECHO, REVERB */
{
    uint32_t t = adv.trk;
    if (kn == 0u) { int32_t l = ((int32_t)av.lvl[t] * 2 + 2) / 3; l = iclamp(l + d, 0, 8); av.lvl[t] = (uint8_t)(l * 3 / 2); }
    else if (kn == 1u) av.pan[t] = (uint8_t)iclamp((int32_t)av.pan[t] + d, 0, 15);
    else av.set[t][kn - 2u] = (uint8_t)iclamp((int32_t)av.set[t][kn - 2u] + d, 0, 8);
    adv.dirty = 1;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u level %d pan %u echo %u reverb %u\n", fm1_ms, (unsigned)t, (int)(((int32_t)av.lvl[t] * 2 + 2) / 3), (unsigned)av.pan[t], (unsigned)av.set[t][0], (unsigned)av.set[t][1]);
#endif
}
/* ---- (stage 7) CHAMBERS: after the mix. The track in hand's send to them; two chambers in a row, each an EFFECT and its
 * level; the echo's time and how much comes back; the reverb's size; the whole song's drive. An EFFECT the other chamber
 * rules out (the same memory) is stepped over, and the line says why */
#define AV_CROWS 9
#define AV_SROWS 10
static const uint8_t AV_ECHO_T[6] = {1, 2, 3, 4, 6, 8};
static void adv_cham_pick(uint32_t ch, int32_t d)   /* chamber ch (0, 1): the next EFFECT the other one leaves room for */
{
    uint32_t other = av.head[ch ? 4 : 6] < EF_N && av.head[ch ? 5 : 7] ? av.head[ch ? 4 : 6] : EF_NONE, oroom = sy_efx_room(other);
    int32_t k = av.head[ch ? 6 : 4], out = -1;
    do {
        k += d > 0 ? 1 : -1;
        if (k < 0 || k >= EF_N) return;
        if (sy_efx_room((uint32_t)k) & oroom) out = k; else break;
    } while (1);
    av.head[ch ? 6 : 4] = (uint8_t)k;
    if (k && !av.head[ch ? 7 : 5]) av.head[ch ? 7 : 5] = 8;   /* (picked: at its full level, as an EFFECT always was) */
    adv.dirty = 1;
    if (out >= 0) { uint32_t r = sy_efx_room((uint32_t)out) & oroom; adv.cout = (uint8_t)out; adv_msg(r & 1u ? T_AV_OUT0 : r & 2u ? T_AV_OUT1 : T_AV_OUT2); }
    else if (k == EF_PINGPONG || k == EF_REPEAT) {   /* (they work through the echo: a track must send to it) */
        uint32_t t, e = 0;
        for (t = 0; t < AV_NT; t++) e |= av.set[t][0] && av.set[t][6];
        if (!e) { adv.cout = (uint8_t)k; adv_msg(T_AV_NEEDECHO); }
    }
#ifdef DINGHY_HOST
    printf("%6u ms  adv: chamber %u: %s%s\n", fm1_ms, (unsigned)ch + 1u, TK_EFX_NAME[k], out >= 0 ? " (stepped over one the other chamber rules out)" : "");
#endif
}
static void adv_cham_set(uint32_t r, int32_t d)  /* CHAMBERS: row r moved d */
{
    uint8_t *h = av.head;
    d = d > 0 ? 1 : d < 0 ? -1 : 0;
    if (!d) return;
    if (r == 0u) av.set[adv.trk][6] = (uint8_t)iclamp(av.set[adv.trk][6] + d, 0, 8);
    else if (r == 1u || r == 3u) { adv_cham_pick(r == 3u, d); return; }
    else if (r == 2u || r == 4u) h[r == 2u ? 5 : 7] = (uint8_t)iclamp(h[r == 2u ? 5 : 7] + d, 0, 8);
    else if (r == 5u) { int32_t i = 0; while (i < 5 && AV_ECHO_T[i] < (h[8] ? h[8] : 3)) i++; h[8] = AV_ECHO_T[iclamp(i + d, 0, 5)]; }
    else if (r == 6u) h[9] = (uint8_t)iclamp(h[9] + d, 0, 8);
    else if (r == 7u) h[10] = (uint8_t)iclamp(h[10] + d, 0, 3);
    else h[11] = (uint8_t)iclamp(h[11] + d, 0, 8);
    adv.dirty = 1; snd_ui(72 + (int32_t)r * 2 + (d > 0 ? 3 : 0));
#ifdef DINGHY_HOST
    printf("%6u ms  adv: chambers: send %u (track %u), 1 %s %u, 2 %s %u, echo %u/16 back %u, reverb %u, drive %u\n", fm1_ms, av.set[adv.trk][6], (unsigned)adv.trk,
           TK_EFX_NAME[h[4] % EF_N], h[5], TK_EFX_NAME[h[6] % EF_N], h[7], h[8], h[9], h[10], h[11]);
#endif
}
static void av_cval(uint32_t r, char *v)         /* a CHAMBERS row's value as words */
{
    const uint8_t *h = av.head;
    if (r == 1u || r == 3u) { const char *n = TK_EFX_NAME[h[r == 1u ? 4 : 6] % EF_N]; while ((*v++ = *n++) != 0) { } return; }
    av_num(v, r == 0u ? av.set[adv.trk][6] : r == 2u ? h[5] : r == 4u ? h[7] : r == 5u ? (h[8] ? h[8] : 3) : r == 6u ? h[9] : r == 7u ? h[10] + 1u : h[11], 0);
    if (r == 5u) { while (*v) v++; v[0] = '/'; v[1] = '1'; v[2] = '6'; v[3] = 0; }
}
__attribute__((noinline)) static void adv_tab_tick(void)   /* the encoders and keys on a tab (PLAY, REC, HOME are the dish's) */
{
    uint32_t k;
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP) && adv.tab == 1u && adv.trk) {   /* OCT on VOICE: the track */
        adv.trk = (uint8_t)iclamp(adv.trk + (BDOWN(BTN_OCT_UP) ? 1 : -1), 1, AV_NT - 1); snd_ui(72 + adv.trk * 2);
    }
    if (in.enc[ENC_SELECT]) {                    /* the tabs: VOICE, MIX, CHAMBERS, SONG */
        static const uint8_t TO[4] = {1, 2, 8, 6};
        int32_t ix = adv.tab == 1u ? 0 : adv.tab == 2u ? 1 : adv.tab == 8u ? 2 : 3;
        ix = iclamp(ix + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, 3); adv.tab = TO[ix]; snd_ui(76 + ix * 3);
    }
    if (adv.tab == 8u) {                         /* (stage 7) CHAMBERS: ALGORITHM rows, PRESETS the value, KNOB 1 the level of the chamber in hand, OCT the track */
        if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP)) { adv.trk = (uint8_t)iclamp(adv.trk + (BDOWN(BTN_OCT_UP) ? 1 : -1), 0, AV_NT - 1); snd_ui(72 + adv.trk * 2); }
        if (in.enc[ENC_ALGORITHM]) adv.crow = (uint8_t)iclamp(adv.crow + in.enc[ENC_ALGORITHM], 0, AV_CROWS - 1);
        if (in.enc[ENC_PRESETS]) adv_cham_set(adv.crow, in.enc[ENC_PRESETS]);
        if (in.enc[ENC_KNOB1]) adv_cham_set(adv.crow == 1u || adv.crow == 2u ? 2u : adv.crow == 3u || adv.crow == 4u ? 4u : adv.crow, in.enc[ENC_KNOB1]);
    } else if (adv.tab == 6u) {                  /* SONG (stage 5, the rest stage 8): TEMPO, SWING, KEYS PLAY, the bar, LENGTH, the snap,
                                                    how full, where to share it, the four cards again */
        int32_t d = in.enc[ENC_PRESETS] > 0 ? 1 : in.enc[ENC_PRESETS] < 0 ? -1 : 0, k1 = in.enc[ENC_KNOB1] > 0 ? 1 : in.enc[ENC_KNOB1] < 0 ? -1 : 0, r = adv.srow;
        if (in.enc[ENC_ALGORITHM]) adv.srow = (uint8_t)iclamp(adv.srow + in.enc[ENC_ALGORITHM], 0, AV_SROWS - 1);
        if ((d || k1) && r == 0) {               /* TEMPO 40-240: PRESETS a beat a minute, KNOB 1 ten */
            av.bpm10 = (uint16_t)iclamp(av.bpm10 + d * 10 + k1 * 100, 400, 2400);
            if (av_on) tr_bpm_q8 = (uint32_t)av.bpm10 * 256u / 10u;
            adv.dirty = 1;
        } else if (d && r == 1) { av.head[2] = (uint8_t)iclamp(av.head[2] + d, 0, 25); adv.dirty = 1; }   /* SWING 50-75 % */
        else if ((d || k1) && r == 2) {          /* KEYS PLAY: PRESETS the scale (or ALL KEYS), KNOB 1 the root */
            int32_t ix = av.scale == 255u ? 0 : (int32_t)(av.scale % RSC_N) + 1;
            if (d) { ix = iclamp(ix + d, 0, RSC_N); av.scale = (uint8_t)(ix ? ix - 1 : 255); av.key = (uint8_t)(ix ? av.key % 12u : 255u); }
            if (k1 && av.scale != 255u) av.key = (uint8_t)((av.key % 12u + 12u + (uint32_t)(k1 > 0 ? 1 : 11)) % 12u);
            adv.dirty = 1;
        }
        else if (d && r == 3) av_set_bar((int32_t)av_nsteps() + d, av.head[14]);
        else if (d && r == 4) av_set_bar((int32_t)av_nsteps(), (int32_t)av.head[14] + d);
        else if (d && r == 5) adv_bars(d);
        else if (d && r == 6) { av.head[12] = (uint8_t)iclamp((int32_t)(av.head[12] & 3u) + d, 0, 3); adv.dirty = 1; }
        else if (d && r == 9) adv.help = 1;
        if (d || k1) snd_ui(72 + r * 2 + (d + k1 > 0 ? 4 : 0));
#ifdef DINGHY_HOST
        if ((d || k1) && r <= 2) printf("%6u ms  adv: song: tempo %u, swing %u %%, keys %s %s\n", fm1_ms, (unsigned)(av.bpm10 / 10u), 50u + av.head[2] * 1u,
                                         av.scale == 255u ? "" : NOTE_NAME[av.key % 12u], av.scale == 255u ? "ALL KEYS" : RSC_NAME[av.scale % RSC_N]);
#endif
    } else if (adv.tab == 2u) {                  /* MIX */
        if (in.enc[ENC_ALGORITHM]) { adv.trk = (uint8_t)iclamp(adv.trk + in.enc[ENC_ALGORITHM], 0, AV_NT - 1); snd_ui(72 + adv.trk * 2); }
        if (in.enc[ENC_PRESETS]) adv_mix_state(adv.trk, in.enc[ENC_PRESETS] > 0 ? 1 : -1);
        for (k = 0; k < 4u; k++) if (in.enc[ENC_KNOB1 + k]) adv_mix_knob(k, in.enc[ENC_KNOB1 + k]);
    } else if (adv.trk) {                        /* VOICE */
        if (in.enc[ENC_ALGORITHM]) adv.row = (uint8_t)iclamp(adv.row + in.enc[ENC_ALGORITHM], 0, AV_VROWS - 1);
        if (in.enc[ENC_PRESETS]) adv_voice_set(adv.row, in.enc[ENC_PRESETS]);
    } else {                                     /* THE KIT */
        static const uint8_t WHITE[8] = {0, 2, 4, 6, 7, 9, 11, 12};
        if (in.enc[ENC_ALGORITHM]) adv.krow = (uint8_t)iclamp(adv.krow + in.enc[ENC_ALGORITHM], 0, AV_KROWS - 1);
        if (in.enc[ENC_PRESETS]) adv_kit_set(adv.krow, in.enc[ENC_PRESETS]);
        if (in.enc[ENC_KNOB1]) adv_tune_cents(in.enc[ENC_KNOB1]);
        if (in.enc[ENC_KNOB2]) adv_kit_set(3, in.enc[ENC_KNOB2]);
        if (in.enc[ENC_KNOB3]) adv_kit_set(5, in.enc[ENC_KNOB3]);
        if (in.enc[ENC_KNOB4]) adv_kit_set(6, in.enc[ENC_KNOB4]);
        for (k = 0; k < 8u; k++) if (in.kdown >> WHITE[k] & 1u) adv.hit = (uint8_t)k;   /* (a key picks the hit; it sounds as it always does) */
    }
}
__attribute__((noinline)) static void adv_open(int from)
{
    uint32_t n = 0, i;
    const uint8_t *g = pr_song_get(0, &n);
    ps_stop(); av_halt(); mus_set(MUS_OFF, 0);
    for (i = 0; i < sizeof adv; i++) ((uint8_t *)&adv)[i] = 0;
    for (i = 0; i < sizeof av_last; i++) ((uint8_t *)av_last)[i] = 0;
    for (i = 0; i < sizeof eu; i++) ((uint8_t *)&eu)[i] = 0;
    for (i = 0; i < sizeof avr; i++) ((uint8_t *)&avr)[i] = 0;
    av_prev = 0;
    adv.trk = 1; av_undo.ok = 0; adv.play_up = (uint8_t)(BHELD(BTN_PLAY) || BDOWN(BTN_PLAY));
    if (from && g && av_is(g)) { av_read(g, n); adv.opened = 1; }
    else if (from && take_n) { av_from_take(); adv.opened = (uint8_t)(g && !av_is(g)); }
    else av_new(take_bpm);
    av_dead = 0;
    for (i = 0; i < AC_NKEY; i++) { av_hk_h[i] = 0; av_hk_key[i] = 0; }
#ifdef DINGHY_HOST
    if (!getenv("ADVHELP")) av_help_seen = 1;    /* (the tests' scripts start on the dish; ADVHELP=1: as the first time) */
#endif
    if (!av_help_seen) adv.help = 1;             /* (stage 8) the first time: the four cards */
    sy_drone_want = 0;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the advanced dish, %s: %u notes, %u bars\n", fm1_ms, from && g && av_is(g) ? "YOUR SONG opened" : from ? "from the take" : "empty",
           (unsigned)av.n, (unsigned)av.nb);
    for (i = 1; i < AV_NT; i++)
        printf("%6u ms  adv: track %u: %s, tone %u, octave %d, move %u/%u, attack %u, release %u, drive %u, chambers %u, level %u, pan %u, echo %u, reverb %u%s\n", fm1_ms,
               (unsigned)i, TK_SND_NAME[av.set[i][4] % TAKE_SND_N], av.set[i][7], (int)av.set[i][8] - 2, av.set[i][9], av.set[i][10], av.set[i][11], av.set[i][12],
               av.set[i][2], av.set[i][6], av.lvl[i], av.pan[i], av.set[i][0], av.set[i][1], av.mute >> i & 1u ? ", muted" : "");
    printf("%6u ms  adv: the KIT: %s%s\n", fm1_ms, AV_KIT_NAME[av.set[0][15] % AV_KITS], av_kit_changed() ? ", changed" : "");
    if (getenv("RHYTEST")) rh_test();
    if (getenv("EFXPAIRS")) av_pairs_test();
    if (getenv("LOADTEST")) av_load_test();
    if (getenv("CRYSTALTEST")) av_crystal_test();
    if (getenv("EUTEST")) {                      /* (tests/adv_euclid.py) every HITS in STEPS 2 to 32, and LOOSE's count */
        uint32_t n, k, l, b;
        for (n = 2; n <= 32u; n++) for (k = 0; k <= n; k++) {
            uint32_t m = eu_lane(n, k, 0, 0);
            printf("eu %u %u ", (unsigned)n, (unsigned)k);
            for (b = 0; b < n; b++) putchar(m >> b & 1u ? 'x' : '.');
            for (l = 1; l <= 8u; l++) { uint32_t c = 0, mm; eu.seed = 0x1234567u + l * 77u + n * k; mm = eu_lane(n, k, 3, l); for (b = 0; b < n; b++) c += mm >> b & 1u; printf(" %u", (unsigned)c); }
            putchar('\n');
        }
    }
#endif
}
static int adv_keep(void)                        /* KEEP: YOUR SONG is this song now. 0 done */
{
    int32_t n = av_write(pr_song, MP_SONG_MAX);
    int r = n > 0 ? pr_song_put(0, pr_song, (uint32_t)n) : -2;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: KEEP: %s (%d B, %u notes, %u bars)\n", fm1_ms, r == 0 ? "kept as YOUR SONG" : "NOT kept", (int)n, (unsigned)av.n, (unsigned)av.nb);
#endif
    return r;
}
static void adv_rec_note(uint32_t k, uint32_t now)   /* key k pressed while recording: its note into the bar that plays */
{
    static const uint8_t SNAP[4] = {TICKS_STEP, TICKS_STEP / 2, 32, 1};   /* sixteenths, thirty-seconds, (eighth) triplets, the tick */
    uint32_t bt = av_bt(), len = (uint32_t)av.nb * bt, pos, s, tick, bar, p, i, g = SNAP[av.head[12] & 3u];
    int32_t note = av_key_note(adv.trk, k), off;
    if (note < 0 || (int32_t)(now - av_from) < -(int32_t)(g / 2u)) return;
    pos = (now - av_t0) % len;
    s = (pos + g / 2u) / g;
    tick = (s * g) % len; off = (int32_t)(s * g) - (int32_t)pos;
    bar = tick / bt;
    p = av.set[adv.trk][16 + bar];
    if (p > 15u) { p = bar; av.set[adv.trk][16 + bar] = (uint8_t)bar; }
    i = (uint32_t)av_insert(adv.trk, (tick % bt) | p << 9, (uint32_t)note, 100, 0, 0x0Fu);
    if ((int32_t)i < 0) { adv_msg(T_TAKE_FULL); return; }
    adv.dirty = 1;
    av_hk_key[k] = (uint16_t)(((tick % bt) | p << 9) + 1u); av_hk_tr[k] = adv.trk; av_hk_t[k] = now;
    if (off > 0) { av_sup[av_supi].tr = adv.trk; av_sup[av_supi].key = (uint16_t)((tick % bt) | p << 9); av_sup[av_supi].tick = now + (uint32_t)off; av_supi = (uint8_t)((av_supi + 1u) % 8u); }
#ifdef DINGHY_HOST
    printf("%6u ms  adv: recorded on track %u, bar %u, step %u: %s %d (tick %u)\n", fm1_ms, (unsigned)adv.trk, (unsigned)bar + 1u, (unsigned)((tick % bt) / av_stept()),
           adv.trk ? "note" : AV_HIT_NAME[note & 7], (int)note, (unsigned)(tick % bt));
#endif
}
static void adv_rec_let_go(uint32_t k, uint32_t now)   /* ... let go: how long it was held (a sixteenth or less: it rings out) */
{
    uint32_t held = now - av_hk_t[k], i, key;
    if (!av_hk_key[k]) return;
    key = AV_KEY(av_hk_tr[k], av_hk_key[k] - 1u);
    if (held >= TICKS_STEP && av_hk_tr[k])
        for (i = av_find(key); i < av.n && AV_KEY(av.tr[i], av.at[i]) == key; i++)
            if (!av.ln[i] && av.nt[i] == (uint8_t)av_key_note(av_hk_tr[k], k)) { av.ln[i] = (uint8_t)imin((int32_t)(held / 6u), 255); break; }
    av_hk_key[k] = 0;
}
static void adv_clear(void)                      /* REC held: the bar in hand of the track in hand emptied (undo keeps it) */
{
    uint32_t p = av.set[adv.trk][16 + adv.bar], k0, i, n = 0;
    if (p > 15u) return;
    k0 = AV_KEY(adv.trk, p << 9);
    for (i = av_find(k0); i < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(adv.trk, (p + 1u) << 9); i++) n++;
    av_undo.ok = (uint8_t)(n <= AV_UNDO); av_undo.n = 0; avr.undo = 0;
    while ((i = av_find(k0)) < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(adv.trk, (p + 1u) << 9)) {
        if (av_undo.ok) { uint32_t j = av_undo.n++; av_undo.at[j] = av.at[i]; av_undo.tr[j] = av.tr[i]; av_undo.nt[j] = av.nt[i]; av_undo.vl[j] = av.vl[i]; av_undo.ln[j] = av.ln[i]; av_undo.ex[j] = av.ex[i]; }
        av_remove(i);
    }
    adv.dirty = 1;
    adv_msg(T_AV_CLEARED);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u bar %u cleared (%u notes)\n", fm1_ms, (unsigned)adv.trk, (unsigned)adv.bar + 1u, (unsigned)n);
#endif
}
static void adv_undo(void)
{
    uint32_t j;
    if (!av_undo.ok || !av_undo.n) { adv_msg(T_AV_NOUNDO); return; }
    if (avr.undo) { eu_clear_bars(-1); avr.undo = 0; eu.active = 0; }   /* (a rhythm laid: the bar as it was before it) */
    for (j = 0; j < av_undo.n; j++) av_insert(av_undo.tr[j], av_undo.at[j], av_undo.nt[j], av_undo.vl[j], av_undo.ln[j], av_undo.ex[j]);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: undone (%u notes back)\n", fm1_ms, (unsigned)av_undo.n);
#endif
    av_undo.ok = 0; adv.dirty = 1;
    adv_msg(T_AV_UNDONE);
}
/* ---- (stage 4) EUCLID and MORE (ADVANCED.md, "Euclidean rhythms"): four knobs write the bar in hand live, the bars as they
 * were set aside when a knob first turns and given back by HITS 0 with MORE all 0. The KIT has a lane for each hit (PRESETS
 * picks it; past the eighth, ALL HITS: KNOB 1 is HOW FULL); a track has one. What is written is ordinary notes: none of this
 * is kept in the song */
static const uint8_t EU_DEN[8][8] = {            /* ALL HITS, HOW FULL 1-8: each hit's HITS in 16 steps (the builder's) */
    {2, 3, 4, 4, 5, 5, 6, 7}, {0, 2, 2, 2, 2, 3, 3, 4}, {0, 0, 0, 1, 2, 2, 3, 3}, {0, 4, 8, 8, 8, 12, 12, 16},
    {0, 0, 2, 2, 3, 4, 5, 6}, {0, 0, 0, 2, 3, 3, 5, 5}, {0, 0, 1, 3, 3, 5, 6, 7}, {0, 0, 0, 0, 1, 2, 2, 3}};
static const uint8_t EU_TURN[8] = {0, 4, 4, 2, 2, 3, 1, 6};
static void eu_set_aside(int32_t most)          /* the bars Euclid may write (up to most), as they are: into undo's place */
{
    uint32_t b, i, k0, k1;
    av_undo.n = 0; av_undo.ok = 1; avr.undo = 0;
    eu.nbars = (uint8_t)imin(most, (int32_t)av.nb - (int32_t)adv.bar);
    for (b = 0; b < eu.nbars; b++) {
        uint32_t p = av.set[adv.trk][16 + adv.bar + b];
        if (p > 15u) { p = adv.bar + b; av.set[adv.trk][16 + adv.bar + b] = (uint8_t)p; }
        k0 = AV_KEYX(adv.trk, p, 0); k1 = AV_KEYX(adv.trk, p, 512);
        for (i = av_find(k0); i < av.n && AV_KEY(av.tr[i], av.at[i]) < k1; i++) {
            uint32_t j;
            if (av_undo.n >= AV_UNDO) { av_undo.ok = 0; return; }
            j = av_undo.n++; av_undo.at[j] = av.at[i]; av_undo.tr[j] = av.tr[i]; av_undo.nt[j] = av.nt[i]; av_undo.vl[j] = av.vl[i]; av_undo.ln[j] = av.ln[i]; av_undo.ex[j] = av.ex[i];
        }
    }
    eu.active = 1; eu.trk = adv.trk; eu.bar = adv.bar;
}
static void eu_clear_bars(int32_t hit)           /* the bars set aside emptied (hit >= 0: only that hit's notes) */
{
    uint32_t b, i;
    for (b = 0; b < eu.nbars; b++) {
        uint32_t p = av.set[eu.trk][16 + eu.bar + b], k0 = AV_KEYX(eu.trk, p, 0), k1 = AV_KEYX(eu.trk, p, 512);
        i = av_find(k0);
        while (i < av.n && AV_KEY(av.tr[i], av.at[i]) < k1) { if (hit < 0 || av.nt[i] == (uint32_t)hit) av_remove(i); else i++; }
    }
}
static void eu_put_back(void)                    /* the bars as they were */
{
    uint32_t j;
    eu_clear_bars(-1);
    for (j = 0; j < av_undo.n; j++) av_insert(av_undo.tr[j], av_undo.at[j], av_undo.nt[j], av_undo.vl[j], av_undo.ln[j], av_undo.ex[j]);
}
/* one lane written: where its hits land in the bar (or bars), with MORE's amounts */
__attribute__((noinline)) static uint32_t eu_write_lane(uint32_t li, int32_t note0, const uint8_t *pitches, const uint8_t *lens, uint32_t npitch)
{
    av_eu_t *l = &eu.l[li];
    uint32_t n = imax(1, l->steps), m, ns = av_nsteps(), st = av_stept(), bt = ns * st, s, S, j = 0, nh, put = 0, t = eu.trk;
    int32_t pn = note0;
    eu.seed = 0x9E3779B9u ^ (eu.var * 2654435761u) ^ (li * 40503u) ^ 7u;
    m = eu_lane(n, l->hits, l->turn, l->loose);
    for (s = 0, nh = 0; s < n; s++) nh += m >> s & 1u;
    if (eu.mode == 0u) S = n;                    /* STRETCH IT TO THE BAR: the bar cut into STEPS equal parts */
    else if (eu.mode == 1u) S = ns;              /* START AGAIN EACH BAR */
    else { S = n; while (S % ns && S < 4u * ns) S += n; S = imin(S, eu.nbars * ns); }   /* LET IT RUN ON: until it comes round, up to 4 bars */
    for (s = 0; s < S; s++) {
        uint32_t hit = m >> (s % n) & 1u, bar = eu.mode == 2u ? s / ns : 0u, tick = eu.mode == 0u ? s * bt / n : (s % ns) * st, p, vel = 100, ex = 0x0Fu, ln = 0, ch = 0;
        int32_t nt = note0;
        if (bar >= eu.nbars) break;
        p = av.set[t][16 + eu.bar + bar];
        if (!hit) {
            if (!t && eu.more[1] && eu_rnd() % 16u < eu.more[1]) av_insert(t, tick | p << 9, (uint32_t)note0, 34, 0, 0x0Fu);   /* GHOST: soft hits between */
            continue;
        }
        if (!t) {                                /* the KIT: ACCENT (a second Euclid among the hits, louder), REPEATS, CHANCE */
            uint32_t k2 = (eu.more[0] * nh + 4u) / 8u;
            if (eu.more[0]) vel = nh && (j * k2) % nh < k2 ? 124u : 78u;
            if (eu.more[2] && eu_rnd() % 8u < eu.more[2]) ex = 0x0Fu | (1u + eu_rnd() % 2u) << 4;
            if (eu.more[3] && eu_rnd() % 8u < eu.more[3]) ch = 1u + eu_rnd() % 2u;
        } else {                                 /* a track: YOUR NOTES in their order, or MOTION through the scale; CHORDS, OCTAVE, LENGTH */
            if (npitch) nt = pitches[j % npitch];
            else if (j && eu.more[0]) { int32_t r = (int32_t)(eu_rnd() % (2u * eu.more[0] + 1u)) - (int32_t)eu.more[0]; pn = av_scale_step(pn, r); if (pn < 36 || pn > 96) pn = note0; nt = pn; }
            if (eu.more[2] && eu_rnd() % 8u < eu.more[2]) nt += (j & 1u) ? -12 : 12;
            if (eu.more[3]) ln = eu.more[3] * st / 12u;
            else if (npitch && lens) ln = lens[j % npitch];   /* (stage 9) YOUR NOTES held as long as they were */
            nt = iclamp(nt, 0, 127);
            if (eu.more[1] && !(tick % TICKS_BEAT) && eu_rnd() % 8u < eu.more[1]) {
                av_insert(t, tick | p << 9, (uint32_t)av_scale_step(nt, 2), vel, ln, ex);
                av_insert(t, tick | p << 9, (uint32_t)av_scale_step(nt, 4), vel, ln, ex);
            }
        }
        if (av_insert(t, tick | p << 9 | ch << 13, (uint32_t)nt, vel, ln, ex) >= 0) put++;
        j++;
    }
    return put;
}
__attribute__((noinline)) static void eu_write(void)   /* every lane that is on, written again from the bars set aside */
{
    uint32_t h, put = 0, more = eu.more[0] | eu.more[1] | eu.more[2] | eu.more[3];
    uint8_t pit[32], pln[32]; uint32_t np = 0, j;
    if (!eu.active) { eu_set_aside(4); if (!av_undo.ok) { eu.active = 0; adv_msg(T_AV_EUFULL); return; } }
    eu_put_back();
    if (eu.trk ? !eu.l[8].hits && !more : !more && !eu.l[0].on && !eu.l[1].on && !eu.l[2].on && !eu.l[3].on && !eu.l[4].on && !eu.l[5].on && !eu.l[6].on && !eu.l[7].on) {
        eu.active = 0; adv.dirty = 1; adv_msg(T_AV_BACK);   /* (HITS 0 with MORE all 0: the pattern given back) */
#ifdef DINGHY_HOST
        printf("%6u ms  adv: euclid: your pattern is back (%u notes)\n", fm1_ms, (unsigned)av_undo.n);
#endif
        return;
    }
    if (eu.trk) {                                /* YOUR NOTES: the bar's own pitches in their order */
        for (j = 0; j < av_undo.n && np < 32u; j++) if ((av_undo.at[j] >> 9 & 15u) == av.set[eu.trk][16 + eu.bar]) { pln[np] = av_undo.ln[j]; pit[np++] = av_undo.nt[j]; }
        eu_clear_bars(-1);
        put = eu_write_lane(8, av_key_note(eu.trk, 0), pit, pln, np);
    } else for (h = 0; h < 8u; h++) if (eu.l[h].on) { eu_clear_bars((int32_t)h); put += eu_write_lane(h, (int32_t)h, 0, 0, 0); }
    adv.dirty = 1;
#ifdef DINGHY_HOST
    {
        const av_eu_t *l = &eu.l[eu.trk ? 8u : adv.hit];
        printf("%6u ms  adv: euclid: track %u%s%s, hits %u steps %u turn %u loose %u, more %u %u %u %u, %s, variation %u: %u notes\n", fm1_ms, (unsigned)eu.trk,
               eu.trk ? "" : " ", eu.trk ? (np ? " (your notes)" : "") : (eu.all ? "ALL HITS" : AV_HIT_NAME[adv.hit]), l->hits, l->steps, l->turn, l->loose,
               eu.more[0], eu.more[1], eu.more[2], eu.more[3], eu.mode == 0u ? "stretched" : eu.mode == 1u ? "again each bar" : "run on", eu.var, (unsigned)put);
    }
#endif
}
static void eu_full(int32_t d)                   /* ALL HITS: HOW FULL, 1-8 (0: none), each hit from EU_DEN on the lane's STEPS */
{
    uint32_t h, n = eu.l[0].steps ? eu.l[0].steps : 16u;
    eu.full = (uint8_t)iclamp(eu.full + d, 0, 8);
    for (h = 0; h < 8u; h++) {
        uint32_t k = eu.full ? EU_DEN[h][eu.full - 1u] * n / 16u : 0u;
        eu.l[h].on = (uint8_t)(k > 0u); eu.l[h].hits = (uint8_t)k; eu.l[h].steps = (uint8_t)n; eu.l[h].turn = (uint8_t)(EU_TURN[h] * n / 16u % n);
    }
}
__attribute__((noinline)) static void eu_tick(void)    /* EUCLID (adv.tab 3) and MORE (4) */
{
    uint32_t k, li = adv.trk ? 8u : adv.hit;
    int32_t kn[4];
    for (k = 0; k < 4u; k++) kn[k] = in.enc[ENC_KNOB1 + k];
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP) && !adv.rec) {   /* OCT+: another variation with the same settings, OCT-: the one before */
        eu.var = (uint8_t)iclamp(eu.var + (BDOWN(BTN_OCT_UP) ? 1 : -1), 0, 99); snd_ui(76 + eu.var % 8u);
        if (eu.active) eu_write();
    }
    if (in.enc[ENC_ALGORITHM]) {                 /* another track: what was written stays */
        adv.trk = (uint8_t)iclamp(adv.trk + in.enc[ENC_ALGORITHM], 0, AV_NT - 1); eu.active = 0; snd_ui(72 + adv.trk * 2);
    }
    if (adv.rec && (kn[0] | kn[1] | kn[2] | kn[3] | in.enc[ENC_PRESETS])) { adv_msg(T_AV_STOPREC); return; }
    if (eu.active && (eu.trk != adv.trk || eu.bar != adv.bar)) eu.active = 0;
    if (adv.tab == 3u) {
        if (in.enc[ENC_PRESETS] && !adv.trk) {   /* the hit in hand, then ALL HITS */
            int32_t h = iclamp((eu.all ? 8 : (int32_t)adv.hit) + in.enc[ENC_PRESETS], 0, 8);
            eu.all = (uint8_t)(h == 8); if (h < 8) adv.hit = (uint8_t)h;
            adv_hit_hear(adv.hit);
        }
        li = adv.trk ? 8u : adv.hit;
        if (!(kn[0] | kn[1] | kn[2] | kn[3])) return;
        if (!eu.l[li].steps) eu.l[li].steps = 16;
        if (kn[0] && !adv.trk && eu.all) eu_full(kn[0]);
        else if (kn[0]) { eu.l[li].hits = (uint8_t)iclamp(eu.l[li].hits + kn[0], 0, eu.l[li].steps); eu.l[li].on = (uint8_t)(eu.l[li].hits > 0u); }
        if (kn[1]) {
            uint32_t h0 = eu.all && !adv.trk ? 0u : li, h1 = eu.all && !adv.trk ? 8u : li + 1u, h;
            for (h = h0; h < h1; h++) { eu.l[h].steps = (uint8_t)iclamp((eu.l[h].steps ? eu.l[h].steps : 16) + kn[1], 2, 32); eu.l[h].hits = (uint8_t)imin(eu.l[h].hits, eu.l[h].steps); eu.l[h].turn %= eu.l[h].steps; }
        }
        if (kn[2]) eu.l[li].turn = (uint8_t)(((int32_t)eu.l[li].turn + kn[2] % (int32_t)eu.l[li].steps + (int32_t)eu.l[li].steps) % (int32_t)eu.l[li].steps);
        if (kn[3]) eu.l[li].loose = (uint8_t)iclamp(eu.l[li].loose + kn[3], 0, 8);
        if (eu.all && !adv.trk && (kn[2] || kn[3])) { uint32_t h; for (h = 0; h < 8u; h++) { eu.l[h].loose = eu.l[li].loose; if (h != li) eu.l[h].turn = (uint8_t)((EU_TURN[h] * eu.l[h].steps / 16u + eu.l[li].turn) % eu.l[h].steps); } }
    } else {                                     /* MORE: four amounts; PRESETS: when the cycle is not a bar */
        if (in.enc[ENC_PRESETS]) { eu.mode = (uint8_t)iclamp(eu.mode + in.enc[ENC_PRESETS], 0, 2); snd_ui(76 + eu.mode * 4); }
        for (k = 0; k < 4u; k++) if (kn[k]) eu.more[k] = (uint8_t)iclamp(eu.more[k] + kn[k], 0, 8);
        if (!(kn[0] | kn[1] | kn[2] | kn[3] | in.enc[ENC_PRESETS])) return;
        if (!eu.active && !eu.l[li].hits && !eu.all) return;   /* (nothing Euclid made yet: MORE waits for it) */
    }
    eu_write();
}
/* ---- (stage 5) RHYTHMS (ADVANCED.md, "Rhythms from music traditions"): the 26 its table confirms by two sources, each a
 * cycle of steps of a sixteenth, a triplet eighth or an eighth, with one or two lanes: a mask of its steps, a mask of its
 * accents, and the kind of hit it is for. Laid on the KIT each lane goes to the kit's hit of that kind; laid on a track
 * its lanes together are the rhythm of that bar with your notes. Its names stay untranslated, its one line is translated.
 * A rhythm in 11 or 12 is in triplet eighths: eleven or twelve eighths are past the bar's 480 ticks (the builder's) */
enum { RK_LOW, RK_HIGH, RK_BELL, RK_WOOD, RK_CLAP, RK_SOFT, RK_NONE = 15 };
typedef struct { const char *name; uint8_t from, n, unit, kit, kind; uint16_t m0, a0, m1, a1; } av_rh_t;   /* kind: lane 0 | lane 1 << 4 */
#define RB(x) (1u << (x))
#define RH1(nm, f, n, u, k, k0, m0, a0) {nm, f, n, u, k, (k0) | RK_NONE << 4, m0, a0, 0, 0}
#define RH2(nm, f, n, u, k, k0, m0, a0, k1, m1, a1) {nm, f, n, u, k, (k0) | (k1) << 4, m0, a0, m1, a1}
#define RH_BELL12 (RB(0) | RB(2) | RB(4) | RB(5) | RB(7) | RB(9) | RB(11))
#define RH_SON32 (RB(0) | RB(3) | RB(6) | RB(10) | RB(12))
static const av_rh_t AV_RH[] = {
    RH1("STANDARD BELL", 0, 12, 1, 3, RK_BELL, RH_BELL12, 0),
    RH1("KPANLOGO BELL", 0, 16, 0, 3, RK_BELL, RH_SON32, 0),
    RH1("SON CLAVE 3-2", 1, 16, 0, 2, RK_WOOD, RH_SON32, 0),
    RH1("SON CLAVE 2-3", 1, 16, 0, 2, RK_WOOD, RB(2) | RB(4) | RB(8) | RB(11) | RB(14), 0),
    RH1("RUMBA CLAVE", 1, 16, 0, 2, RK_WOOD, RB(0) | RB(3) | RB(7) | RB(10) | RB(12), 0),
    RH1("TRESILLO", 1, 8, 0, 2, RK_LOW, RB(0) | RB(3) | RB(6), 0),
    RH1("CINQUILLO", 1, 8, 0, 2, RK_WOOD, RB(0) | RB(2) | RB(3) | RB(5) | RB(6), 0),
    RH1("BEMBE BELL", 1, 12, 1, 3, RK_BELL, RH_BELL12, 0),
    RH1("BOSSA NOVA", 2, 16, 0, 2, RK_WOOD, RB(0) | RB(3) | RB(6) | RB(10) | RB(13), 0),
    RH1("PAIDUSHKO", 3, 5, 2, 1, RK_LOW, RB(0) | RB(2), RB(0)),
    RH1("RUCHENITSA", 3, 7, 2, 1, RK_LOW, RB(0) | RB(2) | RB(4), RB(0)),
    RH1("LESNOTO", 3, 7, 2, 1, RK_LOW, RB(0) | RB(3) | RB(5), RB(0)),
    RH1("DAICHOVO", 3, 9, 2, 1, RK_LOW, RB(0) | RB(2) | RB(4) | RB(6), RB(0)),
    RH1("KOPANITSA", 3, 11, 1, 1, RK_LOW, RB(0) | RB(2) | RB(4) | RB(7) | RB(9), RB(0)),
    RH1("AKSAK IN 9", 3, 9, 2, 1, RK_LOW, RB(0) | RB(2) | RB(4) | RB(6), 0),
    RH2("MAQSUM", 4, 8, 2, 1, RK_LOW, RB(0) | RB(4), 0, RK_HIGH, RB(1) | RB(3) | RB(6), 0),
    RH2("BALADI", 4, 8, 2, 1, RK_LOW, RB(0) | RB(1) | RB(4), 0, RK_HIGH, RB(3) | RB(6), 0),
    RH2("SAIDI", 4, 8, 2, 1, RK_LOW, RB(0) | RB(3) | RB(4), 0, RK_HIGH, RB(1) | RB(6), 0),
    RH2("MALFUF", 4, 8, 2, 1, RK_LOW, RB(0), 0, RK_HIGH, RB(3) | RB(6), 0),
    RH2("SAMAI", 4, 10, 2, 1, RK_LOW, RB(0) | RB(5) | RB(6), 0, RK_HIGH, RB(3) | RB(7), 0),
    RH2("TINTAL", 5, 16, 0, 1, RK_CLAP, RB(0) | RB(4) | RB(12), RB(0), RK_SOFT, RB(8), 0),
    RH2("KEHERWA", 5, 8, 2, 1, RK_CLAP, RB(0), RB(0), RK_SOFT, RB(4), 0),
    RH2("DADRA", 5, 6, 2, 1, RK_CLAP, RB(0), RB(0), RK_SOFT, RB(3), 0),
    RH2("RUPAK", 5, 7, 2, 1, RK_CLAP, RB(3) | RB(5), 0, RK_SOFT, RB(0), 0),
    RH2("JHAPTAL", 5, 10, 2, 1, RK_CLAP, RB(0) | RB(2) | RB(7), RB(0), RK_SOFT, RB(5), 0),
    RH2("EKTAL", 5, 12, 1, 1, RK_CLAP, RB(0) | RB(4) | RB(8) | RB(10), RB(0), RK_SOFT, RB(2) | RB(6), 0),
};
#define AV_NRH 26
static const uint8_t AV_RH_FIRST[7] = {0, 2, 8, 9, 15, 20, AV_NRH};   /* where each tradition's rhythms begin */
static uint32_t av_unit_ticks(uint32_t u) { return u == 1u ? 32u : u == 2u ? 48u : TICKS_STEP; }
static uint32_t rh_bits(uint32_t m) { uint32_t c = 0; while (m) { c += m & 1u; m >>= 1; } return c; }
/* the kit's hit of a kind: the low one (the lowest SKIN or CLAY), the high one (the highest other SKIN or CLAY), the bell
   (the METAL nearest 72), the wood (the WOOD nearest 76), the clap (the SNAP nearest 74), the soft one (the first HISS);
   a kind the kit has none of: the high one */
static uint32_t av_hit_for(uint32_t kind)
{
    int32_t h, low = -1, lv = 999, best = -1, bv = -1;
    for (h = 0; h < 8; h++) { uint32_t m = av.kit[8 * h] & 7u; int32_t tn = av.kit[8 * h + 1]; if ((m == 0u || m == 3u) && tn < lv) { lv = tn; low = h; } }
    if (low < 0) for (h = 0; h < 8; h++) if (av.kit[8 * h + 1] < lv) { lv = av.kit[8 * h + 1]; low = h; }
    if (kind == RK_LOW) return (uint32_t)low;
    for (h = 0; h < 8; h++) {
        uint32_t m = av.kit[8 * h] & 7u;
        int32_t tn = av.kit[8 * h + 1], v = -1;
        if (h == low) continue;
        if (kind == RK_HIGH) v = (m == 0u || m == 3u) ? 300 + tn : m == 4u ? 100 + tn : -1;
        else if (kind == RK_BELL) v = m == 2u ? 300 - iabs(tn - 72) : -1;
        else if (kind == RK_WOOD) v = m == 1u ? 300 - iabs(tn - 76) : -1;
        else if (kind == RK_CLAP) v = m == 4u ? 300 - iabs(tn - 74) : -1;
        else v = m == 5u ? 300 - h : -1;
        if (v > bv) { bv = v; best = h; }
    }
    return best >= 0 ? (uint32_t)best : kind == RK_HIGH ? (uint32_t)(low + 1) % 8u : av_hit_for(RK_HIGH);
}
static uint32_t rh_vel(uint32_t kind, uint32_t acc, uint32_t s) { return acc >> s & 1u ? 124u : kind == RK_SOFT ? 60u : 100u; }
/* the rhythm fits the bar as it is: whole cycles in it, on its steps */
static int rh_fits(const av_rh_t *r) { uint32_t rt = av_unit_ticks(r->unit); return !(av_bt() % (r->n * rt)) && !(rt % av_stept()); }
static void rh_euclid(uint32_t li, uint32_t m, uint32_t n)   /* a lane laid: if it is an even spreading, EUCLID shows its HITS, STEPS, TURN */
{
    uint32_t k = rh_bits(m), turn;
    av_eu_t *l = &eu.l[li];
    l->on = 0; l->hits = 0; l->steps = (uint8_t)n; l->turn = 0; l->loose = 0;
    for (turn = 0; turn < n; turn++) if (eu_lane(n, k, turn, 0) == m) { l->on = 1; l->hits = (uint8_t)k; l->turn = (uint8_t)turn; return; }
}
__attribute__((noinline)) static void av_set_bar(int32_t steps, int32_t unit)   /* the song's bar: its notes stay where they are in time */
{
    unit = iclamp(unit, 0, 2);
    steps = iclamp(steps, 5, imin(16, 480 / (int32_t)av_unit_ticks((uint32_t)unit)));
    if (steps == (int32_t)av_nsteps() && unit == (int32_t)av.head[14]) return;
    av_busy = 1; av.head[13] = (uint8_t)steps; av.head[14] = (uint8_t)unit; av_busy = 0;
    if (adv.step >= av_nsteps()) adv.step = (uint8_t)(av_nsteps() - 1u);
    adv.dirty = 1; eu.active = 0;
#ifdef DINGHY_HOST
    {
        uint32_t i, sum = 0;
        for (i = 0; i < av.n; i++) sum = sum * 31u + av.at[i] * 7u + av.tr[i] * 131u + av.nt[i] + av.vl[i] * 3u + av.ln[i] * 5u + av.ex[i];
        printf("%6u ms  adv: the bar: %d %s (%u notes, sum %08x)\n", fm1_ms, (int)steps, TX_EN[T_AV_UNIT0 + unit], (unsigned)av.n, (unsigned)sum);
    }
#endif
}
/* laid into the bar in hand of the track in hand: whole cycles in time where they fit the bar, else one cycle stretched to it */
__attribute__((noinline)) static uint32_t rh_lay(uint32_t g)
{
    const av_rh_t *r = &AV_RH[g % AV_NRH];
    uint32_t rt = av_unit_ticks(r->unit), n = r->n, C = n * rt, bt = av_bt(), t = adv.trk, p, li, i, rep, reps, put = 0, np = 0, j;
    uint32_t onstep = !(rt % av_stept()), tile = !(bt % C), L = C / av_stept();
    uint8_t pit[32], pln[32];
    eu.active = 0;
    eu_set_aside(1);
    if (!av_undo.ok) { adv_msg(T_AV_EUFULL); return 0; }
    eu.trk = (uint8_t)t; eu.bar = adv.bar; eu.nbars = 1;
    p = av.set[t][16 + adv.bar];
    reps = tile ? bt / C : 1u;
    eu.mode = (uint8_t)(tile && onstep && C != bt ? 1u : 0u);   /* (EUCLID's own way of meeting the bar, for what it shows) */
    if (t) {                                     /* a track: the lanes together, YOUR NOTES in their order */
        uint32_t m = r->m0 | r->m1, acc = r->a0 | r->a1;
        int32_t nt0 = av_key_note(t, 0);
        for (j = 0; j < av_undo.n && np < 32u; j++) { pln[np] = av_undo.ln[j]; pit[np++] = av_undo.nt[j]; }
        eu_clear_bars(-1);
        for (rep = 0, j = 0; rep < reps; rep++)
            for (i = 0; i < n; i++) if (m >> i & 1u) {
                uint32_t tick = tile ? rep * C + i * rt : i * bt / n;
                if (av_insert(t, tick | p << 9, np ? pit[j % np] : (uint32_t)iclamp(nt0, 0, 127), rh_vel(RK_LOW, acc, i), np ? pln[j % np] : 0u, 0x0Fu) >= 0) put++;
                j++;
            }
        if (tile && onstep) { uint32_t mm = 0; for (i = 0; i < n; i++) if (m >> i & 1u) mm |= 1u << (i * rt / av_stept()); rh_euclid(8, mm, L); }
        else if (!tile || C == bt) rh_euclid(8, m, n);
        else rh_euclid(8, 0, n);
    } else {                                     /* the KIT: each lane to its hit (first all those hits' notes in the bar emptied) */
        for (li = 0; li < 8u; li++) eu.l[li].on = 0, eu.l[li].hits = 0;
        for (li = 0; li < 2u; li++) if ((r->kind >> (4u * li) & 15u) != RK_NONE) eu_clear_bars((int32_t)av_hit_for(r->kind >> (4u * li) & 15u));
        for (li = 0; li < 2u; li++) {
            uint32_t kind = r->kind >> (4u * li) & 15u, m = li ? r->m1 : r->m0, acc = li ? r->a1 : r->a0, h;
            if (kind == RK_NONE) continue;
            h = av_hit_for(kind);
            for (rep = 0; rep < reps; rep++)
                for (i = 0; i < n; i++) if (m >> i & 1u) {
                    uint32_t tick = tile ? rep * C + i * rt : i * bt / n;
                    if (av_insert(0, tick | p << 9, h, rh_vel(kind, acc, i), 0, 0x0Fu) >= 0) put++;
                }
            if (tile && onstep) { uint32_t mm = 0; for (i = 0; i < n; i++) if (m >> i & 1u) mm |= 1u << (i * rt / av_stept()); rh_euclid(h, mm, L); }
            else if (!tile || C == bt) rh_euclid(h, m, n);
        }
    }
    avr.undo = 1; adv.dirty = 1;
    adv_msg(T_AV_LAID);
#ifdef DINGHY_HOST
    {
        const av_eu_t *l = &eu.l[t ? 8u : av_hit_for(r->kind & 15u)];
        printf("%6u ms  adv: rhythm %s laid on track %u, bar %u: %u notes, %s; euclid hits %u steps %u turn %u\n", fm1_ms, r->name, (unsigned)t,
               (unsigned)adv.bar + 1u, (unsigned)put, tile ? "in time" : "stretched", l->hits, l->steps, l->turn);
    }
#endif
    return put;
}
static uint32_t rh_g(void) { return (uint32_t)AV_RH_FIRST[avr.from % 6u] + avr.which[avr.from % 6u]; }
static void rh_cont(void)                        /* (after the kit's question) the bar's question, or laid */
{
    avr.pend = 0;
    if (!rh_fits(&AV_RH[rh_g()])) {
        avr.ask = 1; snd_ui(79);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: asks: this rhythm is in %u, set the song's bar to %u %s?\n", fm1_ms, AV_RH[rh_g()].n, AV_RH[rh_g()].n, TX_EN[T_AV_UNIT0 + AV_RH[rh_g()].unit]);
#endif
        return;
    }
    rh_lay(rh_g());
}
static void rh_start(void)                       /* REC on RHYTHMS: lay the rhythm in hand (the KIT: offering its kit once, first) */
{
    const av_rh_t *r = &AV_RH[rh_g()];
    avr.pend = 1;
    if (!adv.trk && av.set[0][15] % AV_KITS != r->kit && !(avr.offered >> rh_g() & 1u)) {
        avr.offered |= 1u << rh_g(); adv.kask = (uint8_t)(1u + r->kit); adv.kq = 1; snd_ui(79);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: asks: this rhythm suits the %s, load it?\n", fm1_ms, AV_KIT_NAME[r->kit]);
#endif
        return;
    }
    rh_cont();
}
static void rh_hear(void)                        /* PLAY on RHYTHMS: the rhythm heard alone, a few times round, on the KIT or the track */
{
    const av_rh_t *r = &AV_RH[rh_g()];
    uint32_t li, C = r->n * av_unit_ticks(r->unit);
    if (av_prev) { av_prev = 0; return; }
    av_halt();
    tr_bpm_q8 = (uint32_t)iclamp(av.bpm10, 400, 2400) * 256u / 10u;
    rhp.trk = adv.trk; rhp.n = r->n; rhp.rt = (uint8_t)av_unit_ticks(r->unit);
    for (li = 0; li < 2u; li++) {
        uint32_t kind = r->kind >> (4u * li) & 15u;
        rhp.m[li] = kind == RK_NONE ? 0u : li ? r->m1 : r->m0; rhp.a[li] = li ? r->a1 : r->a0;
        rhp.v[li] = (uint8_t)(kind == RK_SOFT ? 60u : 100u);
        rhp.nt[li] = (uint8_t)(adv.trk ? (uint32_t)iclamp(av_key_note(adv.trk, 0), 0, 127) : kind == RK_NONE ? 0u : av_hit_for(kind));
    }
    rhp.len = C * (uint32_t)imax(2, (int32_t)((2u * TICKS_BAR + C - 1u) / C));
    rhp.t0 = tr_tick + 1u; av_prev = 1;
    mus_set(MUS_SONG, 0);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: hears %s\n", fm1_ms, r->name);
#endif
}
static void rh_tick(void)                        /* RHYTHMS (adv.tab 5): ALGORITHM where from, PRESETS which */
{
    int32_t d;
    if ((d = in.enc[ENC_ALGORITHM]) != 0) { avr.from = (uint8_t)iclamp(avr.from + (d > 0 ? 1 : -1), 0, 5); snd_ui(72 + avr.from * 2); if (av_prev) { av_prev = 0; rh_hear(); } }
    if ((d = in.enc[ENC_PRESETS]) != 0) {
        uint32_t f = avr.from % 6u, nn = (uint32_t)(AV_RH_FIRST[f + 1u] - AV_RH_FIRST[f]);
        avr.which[f] = (uint8_t)iclamp(avr.which[f] + (d > 0 ? 1 : -1), 0, (int32_t)nn - 1); snd_ui(76 + avr.which[f] * 2);
        if (av_prev) { av_prev = 0; rh_hear(); }
    }
}
#ifdef DINGHY_HOST
/* (tests: EFXPAIRS, built with SAN=1) every pair of EFFECTs the two chambers allow, in either order and at two levels each,
   sounding with notes sent whole and in part, one after another (so every change from one to the next is made too): the
   host's address check stops the run at any write outside sy_ed, sy_dl, sy_rv or anything else */
static void av_pairs_test(void)
{
    static int32_t buf[2 * 256];
    uint32_t a, b, n = 0, ruled = 0, k, j;
    int32_t pk = 0;
    sy_echo_len = SY_DLN / 2u; sy_echo_fb = 160; sy_mix_drive = 4;
    for (a = 0; a < EF_N; a++) for (b = 0; b < EF_N; b++) {
        if (sy_efx_room(a) & sy_efx_room(b)) { ruled++; continue; }
        for (k = 0; k < 2u; k++) {
            sy_efx = (uint8_t)a; sy_efx_lvl = (uint8_t)(k ? 5 : 8); sy_efx2 = (uint8_t)b; sy_efx2_lvl = (uint8_t)(k ? 3 : 8);
            sfx_bus_n(8); sfx(48 + (int32_t)(n % 24u), 0, 200, W_SAW, 6000, 2, 120);
            sfx_bus_n(3); sfx(60 + (int32_t)(n % 12u), 0, 150, W_SQUARE, 4000, 2, 0);
            for (j = 0; j < 12u; j++) {
                uint32_t i;
                for (i = 0; i < 2u * 256u; i++) buf[i] = 0;
                arcave_audio(buf, 256);
                for (i = 0; i < 2u * 256u; i++) if (iabs(buf[i]) > pk) pk = iabs(buf[i]);
            }
        }
        n++;
    }
    sy_efx = EF_NONE; sy_efx2 = EF_NONE; sy_efx_lvl = sy_efx2_lvl = 8; sy_mix_drive = 0;
    printf("efx pairs: %u pairs sounded in order (%u ruled out), peak %d\n", (unsigned)n, (unsigned)ruled, (int)pk);
}
#include <time.h>
/* (tests: LOADTEST, the sound load, 2026-11-30) Ben's FM-1 read the stress build's ADVANCED WORST CASE at 82-88 % average
   (the dearest, RESONATE > GRAINS, 87 %), over the 70 / 80 % budget. Here the same song (made as ac_stress.h's
   sz_adv_apply makes it: 240 BPM, a chord on every step of the KIT and four tracks of the dearest SOUNDs until the slot is
   full, half the notes REPEATS 4 times and half held a bar, every send and drive at the top, both chambers at 8) is played
   by the jukebox's own player under each limit being weighed, and the sound engine's time for 20 s of it measured on this
   computer, with the voices sounding on average. What the FM-1 would read is that time scaled by its 87 % for the first
   line (an estimate: the FM-1's own numbers decide) */
static void av_load_song(uint32_t pair, uint32_t bpm)
{
    static const uint8_t SND[4] = {10, 1, 11, 9};   /* CHOIR, BELL, SWARM, PIPE */
    static const uint8_t MAT[8] = {2, 7, 1, 3, 2, 7, 6, 1};
    static const uint8_t PAIR[2][2] = {{EF_RESON, EF_GRAINS}, {EF_SHIMMER, EF_PHASER}};
    uint32_t t, b, r, st, full = 0;
    av_halt(); mus_set(MUS_OFF, 0);
    av_new(bpm);
    av_busy = 1;
    av.nb = 16; av.head[1] = 16;
    av.head[4] = PAIR[pair][0]; av.head[5] = 8; av.head[6] = PAIR[pair][1]; av.head[7] = 8;
    av.head[8] = 8; av.head[9] = 8; av.head[10] = 3; av.head[11] = 8; av.head[13] = 16; av.head[14] = 0;
    for (t = 0; t < AV_NT; t++) {
        av.set[t][0] = 8; av.set[t][1] = 8; av.set[t][2] = 8; av.set[t][6] = 8;
        for (b = 0; b < 16u; b++) av.set[t][16 + b] = 0;
        av.lvl[t] = 12;
        if (!t) continue;
        av.set[t][4] = SND[t - 1u]; av.set[t][7] = 15; av.set[t][9] = 3; av.set[t][10] = 8; av.set[t][11] = 0; av.set[t][12] = 8;
    }
    for (b = 0; b < 8u; b++) {
        uint8_t *h = av.kit + 8u * b;
        h[0] = MAT[b]; h[1] = (uint8_t)(48 + b * 5u); h[2] = 0; h[3] = 4 | 4 << 4; h[4] = 255; h[5] = 12 | 8 << 4; h[6] = 8 | 8 << 4; h[7] = 0;
    }
    av.kitset = 1;
    av_busy = 0;
    for (r = 0; !full && r < 8u; r++)
        for (st = 0; !full && st < 16u; st++)
            for (t = 0; t < AV_NT; t++) {
                uint32_t held = (st + r) & 1u, note = t ? 48u + (st * 5u + r * 7u + t * 3u) % 36u : (st + r * 3u) % 8u;
                if (av_insert(t, st * TICKS_STEP, note, 127, held ? 64u : 0u, held ? 0x0Fu : 15u | 3u << 4) < 0) { full = 1; break; }
            }
}
static void av_load_test(void)
{
    static const struct { const char *name; uint8_t lim, pair, nobr; uint16_t bpm; } C[] = {
        {"as now: 22 voices, RESONATE>GRAINS, 240 BPM", 22, 0, 0, 240},
        {"the pair SHIMMER>PHASER instead (Ben's FM-1: 82 %)", 22, 1, 0, 240},
        {"no BREATH layer", 22, 0, 1, 240},
        {"tempo at most 180", 22, 0, 0, 180},
        {"at most 18 voices", 18, 0, 0, 240},
        {"at most 16 voices", 16, 0, 0, 240},
        {"at most 14 voices", 14, 0, 0, 240},
        {"at most 12 voices", 12, 0, 0, 240},
        {"at most 10 voices", 10, 0, 0, 240},
    };
    enum { NC = sizeof C / sizeof C[0], ROUNDS = 3 };
    static int32_t buf[2 * 256];
    static double best[NC], vox[NC];
    uint32_t c, k, i, rd;
    for (c = 0; c < NC; c++) best[c] = 1e9;
    for (rd = 0; rd < ROUNDS; rd++)              /* (each three times, in turn: the fastest of the three, the host's noise left out) */
        for (c = 0; c < NC; c++) {
            double secs = 0, vsum = 0;
            uint32_t nblk = 0;
            av_nobreath = C[c].nobr;
            av_load_song(C[c].pair, C[c].bpm);
            av_bus(1); sy_nv_lim = C[c].lim; mus_set(MUS_SONG, 0); av_go(tr_tick + 1u);   /* (after av_bus: it sets its own) */
            for (k = 0; k < 2u * 44100u / 256u; k++) { for (i = 0; i < 512u; i++) buf[i] = 0; arcave_audio(buf, 256); }   /* (2 s in: the echo and reverb filling) */
            for (k = 0; k < 20u * 44100u / 256u; k++) {
                clock_t a;
                uint32_t on = 0;
                for (i = 0; i < 512u; i++) buf[i] = 0;
                a = clock(); arcave_audio(buf, 256); secs += (double)(clock() - a) / CLOCKS_PER_SEC;
                for (i = 0; i < SY_NV; i++) on += sy_v[i].on ? 1u : 0u;
                vsum += on; nblk++;
            }
            if (secs < best[c]) best[c] = secs;
            vox[c] = vsum / nblk;
            av_halt(); mus_set(MUS_OFF, 0); av_bus(0);
        }
    for (c = 0; c < NC; c++)
        printf("load %u: %-52s %6.1f ms for 20 s, %4.1f voices sounding: about %3.0f %% on the FM-1\n", (unsigned)c, C[c].name, best[c] * 1000.0, vox[c], 87.0 * best[c] / best[0]);
    sy_nv_lim = SY_NV; av_nobreath = 0;
    av_new(take_bpm);
}
/* (tests: ROOMLOAD, O28 stage 2, 2026-11-30) the music room's sound load under each water, every stone under it, weighed as
   av_load_test weighs the jukebox: the sound engine's time for 20 s here, the fastest of three, scaled by the FM-1's 87 %
   for that test's first line (measured beside it in the same run). Two rooms: as new (110 BPM, the four as they start),
   and a dense one (200 BPM, the loop full: 256 hits over 4 bars on top of the four) */
static void rm_load_test(void)
{
    enum { NW = EF_N, ROUNDS = 3, SECS = 20 };
    static int32_t buf[2 * 256];
    static double best[2][NW], vox[2][NW], ref[2] = {1e9, 1e9};
    uint32_t keep_ms = fm1_ms, w, d, rd, k, i;
    for (d = 0; d < 2u; d++) for (w = 0; w < NW; w++) best[d][w] = 1e9;
    for (rd = 0; rd < ROUNDS; rd++) {
        for (d = 0; d < 2u; d++) for (w = 0; w < NW; w++) {
            double secs = 0, vsum = 0;
            uint32_t nblk = 0, acc = 0;
            room_defaults(); room_kit();
            for (i = 0; i < RI_N; i++) { ri_defaults((int)i); RD[i]->play(1); }
            rmx[RI_ROOTS].lvl = 11; rmx[RI_GEODE].lvl = 13; rmx[RI_RACK].lvl = 12; rmx[RI_SEAM].lvl = 9;
            if (d) {
                rm.bpm = 200;
                for (i = 0; i < RL_N; i++) {
                    rev_t *e = &rm.loop[i];
                    uint32_t in = i % RI_N;
                    e->t = (uint16_t)(i * 4u * TICKS_BAR / RL_N); e->ik = (uint8_t)(in << 4 | (1u + (i * 7u) % 13u));
                    e->deg = (uint8_t)((i * 5u) % 14u); e->vel = (uint8_t)(120 + (i * 37u) % 120u); e->sq = (uint8_t)(3u << 4 | 3u);
                }
                rm.loop_n = RL_N;
            }
            tr_bpm_q8 = (uint32_t)rm.bpm << 8;
            rm.water = (uint8_t)w; rm.wet = 15; room_echo_set();
            for (k = 0; k < (SECS + 2u) * 44100u / 256u; k++) {
                clock_t a;
                uint32_t on = 0;
                for (i = 0; i < 512u; i++) buf[i] = 0;
                a = clock(); arcave_audio(buf, 256); if (k >= 2u * 44100u / 256u) secs += (double)(clock() - a) / CLOCKS_PER_SEC;
                for (i = 0; i < SY_NV; i++) on += sy_v[i].on ? 1u : 0u;
                if (k >= 2u * 44100u / 256u) { vsum += on; nblk++; }
                for (acc += 256u * 1000u; acc >= 441000u; acc -= 441000u) { fm1_ms += 10u; rm_frame(10); }
            }
            if (secs < best[d][w]) best[d][w] = secs;
            vox[d][w] = vsum / nblk;
            for (i = 0; i < SY_NV; i++) sy_v[i].on = 0;
        }
        {   /* the jukebox's worst case, as av_load_test's first line (the FM-1: 87 %), and at 14 voices (the FM-1: 64 %) */
            for (d = 0; d < 2u; d++) {
                double secs = 0;
                av_load_song(0, 240);
                av_bus(1); sy_nv_lim = d ? 14 : 22; mus_set(MUS_SONG, 0); av_go(tr_tick + 1u);
                for (k = 0; k < (SECS + 2u) * 44100u / 256u; k++) {
                    clock_t a;
                    for (i = 0; i < 512u; i++) buf[i] = 0;
                    a = clock(); arcave_audio(buf, 256); if (k >= 2u * 44100u / 256u) secs += (double)(clock() - a) / CLOCKS_PER_SEC;
                }
                if (secs < ref[d]) ref[d] = secs;
                av_halt(); mus_set(MUS_OFF, 0); av_bus(0); sy_nv_lim = SY_NV;
            }
        }
    }
    printf("roomload ref: the jukebox's worst case %.1f ms for 20 s (the FM-1: 87 %%); at 14 voices %.1f ms: about %.0f %% (the FM-1 read 64 %%)\n",
           ref[0] * 1000.0, ref[1] * 1000.0, 87.0 * ref[1] / ref[0]);
    for (d = 0; d < 2u; d++) for (w = 0; w < NW; w++)
        printf("roomload %s %-9s %6.1f ms for 20 s, %4.1f voices sounding: about %3.0f %% on the FM-1\n", d ? "dense " : "as-new", WATER_NAME[w],
               best[d][w] * 1000.0, vox[d][w], 87.0 * best[d][w] / ref[0]);
    fm1_ms = keep_ms; rm.water = 0; rm.wet = 0; room_echo_set();
    av_new(take_bpm);
}
static void rh_test(void)                        /* (tests/adv_rhythms.py) every rhythm laid in its own bar, on the KIT and on track 1 */
{
    uint32_t g, i, t;
    for (g = 0; g < AV_NRH; g++) {
        const av_rh_t *r = &AV_RH[g];
        av_new(take_bpm); adv.bar = 0;
        av_set_bar(r->n, r->unit);
        for (t = 0; t < 2u; t++) {
            uint32_t p;
            adv.trk = (uint8_t)t; rh_lay(g);
            p = av.set[t][16];
            printf("rh %s|%s|%u|%u:", r->name, t ? "track" : "kit", (unsigned)r->n, (unsigned)av_bt());
            for (i = av_find(AV_KEY(t, p << 9)); i < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(t, (p + 1u) << 9); i++)
                printf(" %u@%u/%u/%u", t ? 0u : (unsigned)av.nt[i], (unsigned)(av.at[i] & 0x1FFu), (unsigned)av_unit_ticks(r->unit), (unsigned)av.vl[i]);
            printf("\n");
        }
    }
    av_new(take_bpm); adv.trk = 1; adv.bar = 0;
}
#endif
static void rh_group_tick(void)                  /* the rhythm pages: SELECT turns RHYTHMS, EUCLID, MORE */
{
    if (in.enc[ENC_SELECT]) {
        static const uint8_t PG[3] = {5, 3, 4};
        int32_t ix = adv.tab == 5u ? 0 : adv.tab == 3u ? 1 : 2;
        ix = iclamp(ix + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, 2); adv.tab = PG[ix]; snd_ui(76 + ix * 4);
    }
    if (adv.tab == 5u) rh_tick(); else eu_tick();
}
static void adv_bars(int32_t d)                  /* OCT- OCT+: the song's length, 1 to 16 bars */
{
    int32_t nb = iclamp(av.nb + d, 1, 16);
    if (nb == av.nb) { sfx(43, 0, 120, W_SQUARE, 900, 1, 90); return; }
    av_busy = 1; av.nb = (uint8_t)nb; av_busy = 0;
    if (adv.bar >= av.nb) adv.bar = (uint8_t)(av.nb - 1u);
    adv.dirty = 1; snd_ui(d > 0 ? 84 : 76);
#ifdef DINGHY_HOST
    printf("%6u ms  adv: the song is %d bars\n", fm1_ms, (int)nb);
#endif
}
/* 0: still at it; -1: left (kept or not: the cave); 1: kept */
static void bars_tick(int32_t dt);
__attribute__((noinline)) static int adv_tick(int32_t dt)
{
    uint32_t now = tr_now_q8() >> 8, k;
    int32_t d;
    adv.t += dt;
    if (adv.msg_t > 0) adv.msg_t -= dt;
    if (adv.say_t > 0) adv.say_t -= dt;
    if (adv.chord_t > 0) adv.chord_t -= dt;
    if (adv.ask) {                               /* on the way out: KEEP YOUR SONG?  PLAY: KEEP  REC: LEAVE IT  HOME: stay */
        if (BDOWN(BTN_PLAY)) {
            av_halt(); mus_set(MUS_OFF, 0);
            if (adv_keep() == 0) { snd_chime(1); return 1; }
            adv.ask = 0; adv_msg(T_KS_FAIL); return 0;
        }
        if (BDOWN(BTN_REC)) { av_halt(); mus_set(MUS_OFF, 0); return -1; }
        if (BDOWN(BTN_HOME)) { adv.ask = 0; snd_ui(76); }
        led_play_breathe = 1;
        return 0;
    }
    if (adv.kask) {                              /* THE KIT WAS CHANGED (or: THIS RHYTHM SUITS ANOTHER KIT). LOAD IT?  PLAY: LOAD IT  HOME: KEEP THIS ONE */
        int done = 0;
        if (in.bup >> BTN_PLAY & 1u) { adv_kit_load(adv.kask - 1u); adv.kask = 0; done = 1; }
        else if (BDOWN(BTN_HOME)) { adv.kask = 0; snd_ui(76); done = 1; }
        if (done) { adv.kq = 0; if (avr.pend) rh_cont(); }
        led_play_breathe = 1;
        return 0;
    }
    if (adv.help) {                              /* (stage 8) the four cards: PLAY the next, HOME (or past the fourth) closes */
        if ((in.bup >> BTN_PLAY & 1u) && adv.play_up) adv.play_up = 0;
        else if (in.bup >> BTN_PLAY & 1u) { adv.help++; snd_ui(79 + adv.help * 2); }
        if (BDOWN(BTN_HOME) || adv.help > 4u) {
            adv.help = 0; snd_ui(76);
            if (!av_help_seen) { av_help_seen = 1; save_soon(); }
        }
#ifdef DINGHY_HOST
        if (adv.help && ((in.bup >> BTN_PLAY & 1u))) printf("%6u ms  adv: card %u\n", fm1_ms, (unsigned)adv.help);
        if (!adv.help) printf("%6u ms  adv: the cards closed\n", fm1_ms);
#endif
        led_play_breathe = 1;
        return 0;
    }
    if (avr.ask) {                                /* (stage 5) THIS RHYTHM IS IN 7. SET THE SONG'S BAR TO 7 EIGHTHS?  PLAY: SET IT  REC: STRETCH IT  HOME: LEAVE IT */
        const av_rh_t *r = &AV_RH[rh_g()];
        if (in.bup >> BTN_PLAY & 1u) { avr.ask = 0; av_set_bar(r->n, r->unit); rh_lay(rh_g()); }
        else if (in.bup >> BTN_REC & 1u) { avr.ask = 0; rh_lay(rh_g()); }
        else if (BDOWN(BTN_HOME)) { avr.ask = 0; snd_ui(76); }
        led_play_breathe = 1;
        return 0;
    }
    if (BDOWN(BTN_HOME) && adv.tab) { adv.tab = 0; snd_ui(76); return 0; }   /* (from a tab: back to the dish) */
    if (BDOWN(BTN_EDIT)) adv.edit_used = 0;
    if ((in.bup >> BTN_EDIT & 1u) && !adv.edit_used && adv.tab != 7u) {   /* EDIT: the tabs, at VOICE (the KIT in hand: THE KIT); again, back */
        adv.tab = (uint8_t)(adv.tab ? 0u : 1u); snd_ui(adv.tab ? 84 : 76);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: %s\n", fm1_ms, adv.tab ? (adv.trk ? "VOICE" : "THE KIT") : "THE STEPS");
#endif
    }
    if (BDOWN(BTN_HOME)) {
        if (adv.dirty || (av.n && !adv.opened)) { adv.ask = 1; snd_ui(79); return 0; }
        av_halt(); mus_set(MUS_OFF, 0); return -1;
    }
    /* SEL held with one of the five lowest white keys: the KIT or that track muted or playing */
    if (BHELD(BTN_SEL)) {
        static const uint8_t W5[AV_NT] = {0, 2, 4, 6, 7};
        for (k = 0; k < AV_NT; k++) if (in.kdown >> W5[k] & 1u) {
            av.mute ^= (uint8_t)(1u << k); adv.sel_used = 1;
            adv_msg(av.mute >> k & 1u ? T_AV_MUTED : T_AV_PLAYS); adv.count = (int32_t)k;
#ifdef DINGHY_HOST
            printf("%6u ms  adv: track %u %s\n", fm1_ms, (unsigned)k, av.mute >> k & 1u ? "muted" : "plays");
#endif
        }
        in.kdown = 0;                            /* (the keys are SEL's while it is held) */
    }
    if (BDOWN(BTN_SEQ) && !adv.rec) {            /* SEQ: THE STEPS, THE BARS, the rhythm pages (RHYTHMS, then SELECT: EUCLID, MORE), in turn */
        adv.tab = (uint8_t)(adv.tab >= 3u && adv.tab <= 5u ? 0u : adv.tab == 7u ? 5u : 7u); snd_ui(adv.tab ? 84 : 76);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: %s\n", fm1_ms, adv.tab == 7u ? "THE BARS" : adv.tab ? "RHYTHMS" : "THE STEPS");
#endif
    }
    if (BDOWN(BTN_FX) && !adv.rec) {             /* (stage 7) FX: the tabs, at CHAMBERS (again: back to the dish) */
        adv.tab = (uint8_t)(adv.tab == 8u ? 0u : 8u); snd_ui(adv.tab ? 84 : 76);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: %s\n", fm1_ms, adv.tab ? "CHAMBERS" : "THE STEPS");
#endif
    }
    if (BDOWN(BTN_SEL)) adv.sel_used = 0;
    if ((in.bup >> BTN_SEL & 1u) && !adv.sel_used && !adv.rec) {   /* SEL on letting go: the SONG tab (again: back to the dish) */
        adv.tab = (uint8_t)(adv.tab == 6u ? 0u : 6u); snd_ui(adv.tab ? 84 : 76);
#ifdef DINGHY_HOST
        printf("%6u ms  adv: %s\n", fm1_ms, adv.tab ? "SONG" : "THE STEPS");
#endif
    }
    if (adv.tab >= 3u && adv.tab <= 5u) rh_group_tick();
    else if (adv.tab == 7u) bars_tick(dt);
    else if (adv.tab) adv_tab_tick();
    else {
    if (in.enc[ENC_ALGORITHM]) {                 /* the track in hand, ring to ring */
        adv.trk = (uint8_t)iclamp(adv.trk + in.enc[ENC_ALGORITHM], 0, AV_NT - 1);
        snd_ui(72 + adv.trk * 2);
    }
    if (in.enc[ENC_PRESETS] && !BHELD(BTN_EDIT)) adv_presets(in.enc[ENC_PRESETS]);   /* the note in hand's pitch */
    if (in.enc[ENC_SELECT] && BHELD(BTN_SEL)) {  /* SEL held with SELECT: what recording snaps to */
        av.head[12] = (uint8_t)iclamp((int32_t)(av.head[12] & 3u) + in.enc[ENC_SELECT], 0, 3);
        adv.sel_used = 1; adv.dirty = 1; snd_ui(72 + av.head[12] * 3);
        adv_say(T_AV_SNAP, 0);
    } else if (in.enc[ENC_SELECT] && BHELD(BTN_EDIT)) adv_micro(in.enc[ENC_SELECT]);   /* EDIT held with SELECT: micro timing */
    else if (in.enc[ENC_SELECT] && adv.kput && in.keys) adv_key_stretch(in.enc[ENC_SELECT]);   /* (stage 9) the key still held: the note longer */
    else if (in.enc[ENC_SELECT]) adv_go_step(in.enc[ENC_SELECT]);   /* the step in hand */
    for (k = 0; k < 4u; k++) if (in.enc[ENC_KNOB1 + k]) adv_knob(k, in.enc[ENC_KNOB1 + k]);
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP)) adv_bars(BDOWN(BTN_OCT_UP) ? 1 : -1);
    }
    if (adv.t > 600) adv.play_up = 0;
    if ((in.bup >> BTN_PLAY & 1u) && adv.play_up) adv.play_up = 0;
    else if ((in.bup >> BTN_PLAY & 1u) && adv.tab == 5u && !av_on) rh_hear();   /* (on RHYTHMS: the rhythm heard) */
    else if (in.bup >> BTN_PLAY & 1u) {          /* PLAY: start and stop (on letting go) */
        if (av_on) { av_halt(); mus_set(MUS_OFF, 0); adv.rec = 0; }
        else { av_go(tr_tick + 1u - (uint32_t)adv.bar * av_bt()); av_from = tr_tick + 1u; mus_set(MUS_SONG, 0); }
#ifdef DINGHY_HOST
        printf("%6u ms  adv: %s\n", fm1_ms, av_on ? "plays" : "stopped");
#endif
    }
    if (BHELD(BTN_REC)) {                        /* REC held: a second, the bar cleared; let go before it, undo */
        adv.rec_hold += dt;
        if (adv.rec_hold >= 1000 && adv.rec_hold - dt < 1000) adv_clear();
    }
    if (in.bup >> BTN_REC & 1u) {
        int32_t h = adv.rec_hold;
        adv.rec_hold = 0;
        if (h >= 350 && h < 1000) adv_undo();
        else if (h < 350 && adv.tab == 5u && !adv.rec) rh_start();   /* (on RHYTHMS: REC lays it into the bar in hand) */
        else if (h < 350) {                      /* a tap: recording on (from a stop: a bar counted in) or off */
            if (adv.rec) { adv.rec = 0; av_click = 0; }
            else {
                adv.rec = 1; av_click = 1;
                if (!av_on) {
                    uint32_t at = tr_tick + 1u + av_bt();
                    av_go(at - (uint32_t)adv.bar * av_bt()); av_from = at; av_click = 1; mus_set(MUS_SONG, 0);
                }
            }
#ifdef DINGHY_HOST
            printf("%6u ms  adv: recording %s on track %u\n", fm1_ms, adv.rec ? "on" : "off", (unsigned)adv.trk);
#endif
        }
    }
    for (k = 0; k < AC_NKEY; k++) {              /* the keys: the track in hand, always; recording, into it */
        if ((in.kup >> k & 1u) && av_hk_h[k]) { sfx_release(av_hk_h[k]); av_hk_h[k] = 0; }
        if ((in.kup >> k & 1u) && av_hk_key[k]) adv_rec_let_go(k, now);
        if (in.kdown >> k & 1u) {
            int32_t note = av_key_note(adv.trk, k);
            if (note < 0) continue;
            if (adv.trk) av_hk_h[k] = av_voice(adv.trk, note, 100, 0, 1, 15);
            else sfx_release_in(av_voice(0, note, 100, 0, 0, 15), 4u * av.kit[8u * ((uint32_t)note & 7u) + 4u] + 30u);   /* (a hit rings its length) */
            if (adv.rec && av_on) adv_rec_note(k, now);
            else if (!adv.tab) adv_key_put(k);                 /* (stage 2) stopped, or playing without REC: onto the step in hand */
        }
    }
    if (av_on && adv.rec) {                      /* recording: the bar in hand follows the bar that plays */
        d = (int32_t)(now - av_from);
        if (d >= 0) adv.bar = (uint8_t)(((now - av_t0) % ((uint32_t)av.nb * av_bt())) / av_bt());
    }
    if (adv.rec) led_btn_want |= 1u << BTN_REC;
    if (av_on) led_btn_want |= 1u << BTN_PLAY; else led_play_breathe = 1;
    led_key_want |= in.keys;
    if (adv.kput && !in.keys) adv_key_done();    /* (stage 9) the keys let go: on past the held note */
    (void)d;
    return 0;
}

/* the dish: five rings (the KIT outermost, then tracks 1 to 4), one turn a bar; each note a bead at its step, a held
   note an arc; the needle going round, red while recording; Rock at the hub; the strip under it, the track in hand's
   bar; top left the track and its SOUND, top right the bar and the crystal */
#define AV_CX 120
#define AV_CY 110
static int32_t av_ring_rx(uint32_t t) { return 92 - (int32_t)t * 14; }
static uint32_t av_crystal_lvl(void)            /* 0 blue-green, 1 amber, 2 red: the most of the last seconds (sy_load_recent) */
{
    uint32_t pk = sy_load_recent();
    return pk >= 850u ? 2u : pk >= 700u ? 1u : 0u;
}
static void av_crystal(int32_t x, int32_t y)
{
    uint32_t lv = av_crystal_lvl();
    col_t c = lv == 2u ? HEXC(0xff453a) : lv ? HEXC(0xffb020) : HEXC(0x2ad4c4);
    gline(x, y - 7, x + 5, y, c); gline(x + 5, y, x, y + 7, c); gline(x, y + 7, x - 5, y, c); gline(x - 5, y, x, y - 7, c);
    galpha(140); gline(x, y - 7, x, y + 7, c); galpha(256);
}
#ifdef DINGHY_HOST
/* (tests: CRYSTALTEST, 2026-11-30, Ben: "Yes, reset it") the crystal's colour after a spike: the FM-1's measure fed made-up
   blocks (one each 6 ms, as 256 frames last): calm at 40 %, one block at 95 %, calm again; and a spike, then a song started */
static void av_crystal_test(void)
{
    static const char *NM[3] = {"blue-green", "amber", "red"};
    uint32_t ms = 10000u, t, lv, back = 0;
    sy_load = 0; sy_load_pk = 0; sy_load_reset(); sy_rc_ms = 0;
    for (t = 0; t < 3000u; t += 6u, ms += 6u) sy_load_note(400u, ms);
    printf("crystal: calm 3 s: %s\n", NM[av_crystal_lvl()]);
    sy_load_note(950u, ms); ms += 6u;
    printf("crystal: a spike of 95 %%: %s\n", NM[av_crystal_lvl()]);
    for (t = 0; t < 4000u; t += 6u, ms += 6u) {
        sy_load_note(400u, ms);
        lv = av_crystal_lvl();
        if (lv == 2u) back = t + 6u;
    }
    printf("crystal: calm again: red for %u ms after the spike, then %s; average %u.%u %%, the most since power-on %u %%\n",
           (unsigned)back, NM[av_crystal_lvl()], (unsigned)(sy_load / 10u), (unsigned)(sy_load % 10u), (unsigned)(sy_load_pk / 10u));
    sy_load_note(950u, ms); ms += 6u;
    lv = av_crystal_lvl();
    mus_set(MUS_JUKE, 1);
    printf("crystal: a spike (%s), then the jukebox starts a song: %s\n", NM[lv], NM[av_crystal_lvl()]);
    sy_load_note(950u, ms); ms += 6u;
    lv = av_crystal_lvl();
    av_go(tr_tick + 1u);
    printf("crystal: a spike (%s), then the dish's PLAY: %s\n", NM[lv], NM[av_crystal_lvl()]);
    av_halt(); mus_set(MUS_OFF, 0);
    sy_load = 0; sy_load_pk = 0; sy_load_reset(); sy_rc_ms = 0;
}
#endif
static void avt_bar(int32_t x, int32_t y, int32_t w, uint32_t v, uint32_t mx, col_t c)   /* a value as a filled bar */
{
    gbox(x, y, w, 7, th->rim);
    if (v) grect(x + 1, y + 1, (int32_t)((uint32_t)(w - 2) * imin(v, mx) / mx), 5, c);
}
/* a question in a box over the page: three lines (the middle one in colour) */
static void adv_box3(const char *q, const char *m, const char *yn)
{
    int32_t w = 220, sc = ts(1, 2), bh = gblock_h(w - 16, q, sc) + (m ? gblock_h(w - 16, m, sc) + 6 : 0) + gblock_h(w - 16, yn, sc) + 18, y = 120 - bh / 2;
    TCH_COVER();                                 /* (touch, stage 8: a tap is PLAY, a swipe left REC, right HOME) */
    TCH_AT(120 - w / 2, y, w, bh, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_REC), TCHB1(BTN_HOME)));
    grect(120 - w / 2, y, w, bh, th->panel); gbox(120 - w / 2, y, w, bh, th->caps[0]);
    y += 6; gblock(120 - w / 2 + 8, y, w - 16, q, th->text, sc, 1); y += gblock_h(w - 16, q, sc) + 6;
    if (m) { gblock(120 - w / 2 + 8, y, w - 16, m, th->caps[0], sc, 1); y += gblock_h(w - 16, m, sc) + 6; }
    gblock(120 - w / 2 + 8, y, w - 16, yn, th->pad, sc, 1);
}
/* a text with '#' and '@' in it: the number n and the word in their places (the word order is the language's) */
static void av_fill(char *o, uint32_t sz, const char *t, int32_t n, const char *word)
{
    uint32_t k = 0;
    char nb[8];
    while (*t && k + 1u < sz) {
        const char *x = *t == '#' ? (av_num(nb, n, 0), nb) : *t == '@' ? word : 0;
        if (x) { while (*x && k + 1u < sz) o[k++] = *x++; } else o[k++] = *t;
        t++;
    }
    o[k] = 0;
}
static void adv_ask_draw(void)                   /* the questions: another ready kit (or the one a rhythm suits); the bar a rhythm is in */
{
    if (adv.kask) adv_box3(TR(adv.kq ? T_AV_SUITQ : T_AV_LOADQ), AV_KIT_NAME[(adv.kask - 1u) % AV_KITS], TR(T_AV_LOADYN));
    else if (avr.ask) {
        const av_rh_t *r = &AV_RH[rh_g()];
        char q[96];
        av_fill(q, sizeof q, TR(T_AV_BARQ), r->n, TR(T_AV_UNIT0 + r->unit));
        adv_box3(q, 0, TR(T_AV_BARYN));
    }
}
__attribute__((noinline)) static void adv_tab_draw(void)
{
    int32_t a = imax(1, ts(1, 2) - 1), i, x = 4, y, fy;
    uint32_t t = adv.trk;
    col_t c = th->caps[t % 5u];
    char b[24];
    AC_SIDES();
    gclear(th->bg);
    {   /* the tabs along the top */
        static const uint16_t TB[4] = {T_AV_VOICE, T_AV_MIX, T_AV_CHAMBERS, T_AV_SONG};
        static const uint8_t TN[4] = {1, 2, 8, 6};
        for (i = 0; i < 4; i++) {
            const char *n = TR(i == 0 && !t ? T_AV_THEKIT : TB[i]);
            int32_t w = 8 + gtextw(n, 1), on = adv.tab == TN[i];
            TCH_AT(x, 3, w, 13, TCH_LINE, TCHL(i, on, ENC_SELECT, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: a tab tapped: SELECT to it) */
            if (on) grect(x, 3, w, 13, th->panel);
            gbox(x, 3, w, 13, on ? th->text : th->rim);
            gtext(x + 4, 6, n, on ? th->text : th->mute, 1);
            x += w + 4;
        }
    }
    if (adv.tab == 8u) {                         /* (stage 7) CHAMBERS: its rows, the chambers drawn in a row */
        gtextr(236, 6, t ? TK_SND_NAME[av.set[t][4] % TAKE_SND_N] : "KIT", c, 1);
        static const uint16_t CR[AV_CROWS] = {T_AV_TOCH, T_AV_CH1, T_AV_CHLV, T_AV_CH2, T_AV_CHLV, T_AV_ECHOT, T_AV_ECHOB, T_AV_RVSIZE, T_AV_SDRIVE};
        for (i = 0; i < AV_CROWS; i++) {
            uint32_t r = (uint32_t)i, on = r == adv.crow;
            char v[24];
            y = 22 + i * 15 + (i >= 1 ? 4 : 0) + (i >= 5 ? 4 : 0);
            TCH_AT(4, y - 3, 232, 14, TCH_LINE, TCHL(r, on, ENC_ALGORITHM, ENC_PRESETS, TCH_NOBTN, 0));   /* (touch: a row tapped, dragged up or down: its value) */
            if (on) { grect(4, y - 3, 232, 14, th->panel); gbox(4, y - 3, 232, 14, th->rim); }
            gtext(r == 2u || r == 4u ? 22 : 10, y, TR(CR[r]), on ? th->text : th->mute, 1);
            av_cval(r, v);
            gtextr(r == 1u || r == 3u ? 230 : 150, y, v, on ? c : th->text, 1);
            if (r == 0u) avt_bar(158, y, 72, av.set[t][6], 8, c);
            else if (r == 2u || r == 4u || r == 6u || r == 8u) avt_bar(158, y, 72, av.head[r == 2u ? 5 : r == 4u ? 7 : r == 6u ? 9 : 11], 8, c);
            else if (r == 7u) avt_bar(158, y, 72, av.head[10] + 1u, 4, c);
        }
        if (adv.msg_t > 0) { char m[64]; av_fill(m, sizeof m, TR(adv.msg), 0, TK_EFX_NAME[adv.cout % EF_N]); gfoot(186, m, th->caps[0], th->bg, 1); }
        fy = gfoot(238, TR(T_AV_CFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_CFOOT), th->pad, th->bg, a);
    } else if (adv.tab == 6u) {                  /* SONG: its rows (a bar made shorter keeps the notes past its end, silent) */
        static const uint16_t SR[AV_SROWS] = {T_AV_TEMPO, T_AV_SWING, T_AV_KEYSPLAY, T_AV_BARSTEPS, T_AV_STEPIS, T_AV_LENGTHB, T_AV_SNAP, T_AV_SONGIS, T_AV_SHAREIT, T_AV_HELPROW};
        uint32_t full = (uint32_t)imin(100, (int32_t)(av_size() * 100u / MP_SONG_MAX));
        char v[40];
        for (i = 0; i < AV_SROWS; i++) {
            uint32_t r = (uint32_t)i, on = r == adv.srow, bar = 0, bmax = 0, q = 0;
            const char *x = 0;
            y = 24 + i * 15;
            TCH_AT(4, y - 3, 232, 14, TCH_LINE, TCHL(r, on, ENC_ALGORITHM, ENC_PRESETS, TCH_NOBTN, 0));
            if (on) { grect(4, y - 3, 232, 14, th->panel); gbox(4, y - 3, 232, 14, th->rim); }
            gtext(10, y, TR(SR[r]), on ? th->text : th->mute, 1);
            v[0] = 0;
            if (r == 0u) av_num(v, av.bpm10 / 10, 0);
            else if (r == 1u) { av_num(v, 50 + av.head[2], 0); bar = av.head[2]; bmax = 25; while (v[q]) q++; v[q++] = ' '; v[q++] = '%'; v[q] = 0; }
            else if (r == 2u) { if (av.scale != 255u) { const char *nn = NOTE_NAME[av.key % 12u]; while (*nn) v[q++] = *nn++; v[q++] = ' '; } x = av.scale == 255u ? TR(T_AV_ALLKEYS) : RSC_NAME[av.scale % RSC_N]; }
            else if (r == 3u) av_num(v, (int32_t)av_nsteps(), 0);
            else if (r == 4u) x = TR(T_AV_UNIT0 + imin(av.head[14], 2));
            else if (r == 5u) { av_fill(v, sizeof v, TR(T_AV_BARSN), av.nb, 0); bar = av.nb; bmax = 16; }
            else if (r == 6u) x = TR(T_AV_SNAP0 + (av.head[12] & 3u));
            else if (r == 7u) { av_fill(v, sizeof v, TR(T_AV_FULLP), (int32_t)full, 0); bar = full; bmax = 100; }
            else x = TR(r == 8u ? T_AV_ONSAVES : T_AV_AGAIN);
            if (x) { while (*x && q < 38u) v[q++] = *x++; v[q] = 0; }
            gtextr(bmax ? 150 : 230, y, v, on ? c : th->text, 1);
            if (bmax) avt_bar(158, y, 72, bar, bmax, c);
        }
        fy = gfoot(238, TR(T_AV_SFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_VFOOT), th->pad, th->bg, a);
    } else if (adv.tab == 2u) {                  /* MIX: the KIT and four tracks, LEVEL PAN ECHO REVERB, PLAYS MUTED ALONE */
        static const uint16_t HD[4] = {T_AV_LEVEL, T_AV_PAN, T_AV_ECHO, T_AV_REVERB};
        for (i = 0; i < 4; i++) gfit(70 + i * 46, 24, 44, TR(HD[i]), th->mute, 1);
        for (i = 0; i < AV_NT; i++) {
            uint32_t u = (uint32_t)i, m = av.mute >> u & 1u, al = av.solo == u + 1u;
            col_t cc = th->caps[u % 5u];
            y = 40 + i * 30;
            TCH_AT(2, y - 4, 236, 24, TCH_LINE, TCHL(u, u == t, ENC_ALGORITHM, ENC_PRESETS, TCH_NOBTN, 0));
            if (u == t) { grect(2, y - 4, 236, 24, th->panel); gbox(2, y - 4, 236, 24, th->rim); }
            gtext(6, y, u ? TK_SND_NAME[av.set[u][4] % TAKE_SND_N] : "KIT", cc, 1);
            if (m || al) gtext(6, y + 9, TR(al ? T_AV_ALONE : T_AV_MUTED), al ? th->text : HEXC(0xff453a), 1);
            avt_bar(50, y + 2, 40, (uint32_t)(((int32_t)av.lvl[u] * 2 + 2) / 3), 8, cc);
            gline(96, y + 5, 136, y + 5, th->rim); grect(96 + (int32_t)av.pan[u] * 40 / 15 - 1, y + 1, 3, 9, cc);
            avt_bar(142, y + 2, 40, av.set[u][0], 8, cc);
            avt_bar(188, y + 2, 40, av.set[u][1], 8, cc);
        }
        fy = gfoot(238, TR(T_AV_MFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_MFOOT), th->pad, th->bg, a);
    } else if (t) {                              /* VOICE: the track in hand's rows */
        b[0] = '0' + (char)t; b[1] = ' '; b[2] = 0;
        gtextr(236, 6, TK_SND_NAME[av.set[t][4] % TAKE_SND_N], c, 1); gtextr(236 - gtextw(TK_SND_NAME[av.set[t][4] % TAKE_SND_N], 1), 6, b, c, 1);
        for (i = 0; i < AV_VROWS; i++) {
            uint32_t r = (uint32_t)i, on = r == adv.row;
            char v[12];
            y = 26 + i * 15;
            TCH_AT(4, y - 3, 232, 14, TCH_LINE, TCHL(r, on, ENC_ALGORITHM, ENC_PRESETS, TCH_NOBTN, 0));
            if (on) { grect(4, y - 3, 232, 14, th->panel); gbox(4, y - 3, 232, 14, th->rim); }
            gtext(10, y, TR(AV_VROW[r]), on ? th->text : th->mute, 1);
            gtextr(r == 0u || r == 2u || r == 3u ? 230 : 150, y, av_vval(t, r, v), on ? c : th->text, 1);
            if (r != 0u && r != 2u && r != 3u) avt_bar(158, y, 72, av.set[t][AV_VSET[r]], AV_VMAX[r], c);
        }
        gfoot(186, TR(T_AV_TN0 + av.set[t][4] % TAKE_SND_N), th->mute, th->bg, 1);
        fy = gfoot(238, TR(T_AV_VFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_VFOOT), th->pad, th->bg, a);
    } else {                                     /* THE KIT: the eight hits down the left, the hit in hand's rows at the right */
        const char *kn = AV_KIT_NAME[av.set[0][15] % AV_KITS];
        int32_t n = 0;
        while (*kn && n < 16) b[n++] = *kn++;
        if (av_kit_changed()) { const char *q = TR(T_AV_CHANGED); b[n++] = ','; b[n++] = ' '; while (*q && n < 23) b[n++] = *q++; }
        b[n] = 0;
        gfit(180, 20, 120, b, th->text, 1);
        for (i = 0; i < 8; i++) {
            int32_t on = (uint32_t)i == adv.hit;
            y = 22 + i * 19;
            TCH_AT(2, y, 62, 16, TCH_KEY, (uint32_t)(i < 4 ? i * 2 : i == 4 ? 7 : i == 5 ? 9 : i == 6 ? 11 : 12) | TCHK_ONLY);   /* (touch: a hit picked, as its key) */
            if (on) grect(2, y, 62, 16, th->panel);
            gbox(2, y, 62, 16, on ? th->caps[(uint32_t)i % 5u] : th->rim);
            gdisc(9, y + 8, 3, th->caps[(uint32_t)i % 5u]);
            gfit(38, y + 5, 46, AV_HIT_NAME[i], on ? th->text : th->mute, 1);
        }
        for (i = 0; i < AV_KROWS; i++) {
            uint32_t r = (uint32_t)i, on = r == adv.krow;
            char v[24];
            y = 32 + i * 12;
            TCH_AT(68, y - 2, 170, 11, TCH_LINE, TCHL(r, on, ENC_ALGORITHM, ENC_PRESETS, TCH_NOBTN, 0));
            if (on) { grect(68, y - 2, 170, 11, th->panel); gbox(68, y - 2, 170, 11, th->rim); }
            gfit(118, y, 96, TR(AV_KROW[r]), on ? th->text : th->mute, 1);
            gtextr(236, y, av_kval(adv.hit, r, v), on ? th->caps[adv.hit % 5u] : th->text, 1);
        }
        fy = gfoot(238, TR(T_AV_KFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_KFOOT), th->pad, th->bg, a);
    }
    av_crystal(232, 226 - 8 * a);
    adv_ask_draw();
}
static void rh_tabs(int32_t x)                   /* the rhythm pages' tabs: RHYTHMS, EUCLID, MORE */
{
    static const uint16_t TB[3] = {T_AV_RHYTHMS, T_AV_EUCLID, T_AV_MORE};
    static const uint8_t PG[3] = {5, 3, 4};
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        const char *n = TR(TB[i]);
        int32_t w = 8 + gtextw(n, 1), on = adv.tab == PG[i];
        TCH_AT(x, 3, w, 13, TCH_LINE, TCHL(i, on, ENC_SELECT, TCH_NOENC, TCH_NOBTN, 0));
        if (on) grect(x, 3, w, 13, th->panel);
        gbox(x, 3, w, 13, on ? th->text : th->rim); gtext(x + 4, 6, n, on ? th->text : th->mute, 1); x += w + 4;
    }
}
__attribute__((noinline)) static void rh_draw(void)   /* RHYTHMS: where from, which, its lanes as beads, its line, the kit it suits */
{
    const av_rh_t *r = &AV_RH[rh_g()];
    uint32_t li, i, rows = 0, now = tr_now_q8() >> 8;
    int32_t a = imax(1, ts(1, 2) - 1), fy, lw = adv.trk ? 0 : 52, cw = imin(13, (216 - lw) / (int32_t)r->n), x0 = 12 + lw + (216 - lw - cw * (int32_t)r->n) / 2;
    col_t c = th->caps[adv.trk % 5u];
    char b[48];
    AC_SIDES();
    gclear(th->bg);
    rh_tabs(4);
    gtextr(236, 6, adv.trk ? TK_SND_NAME[av.set[adv.trk][4] % TAKE_SND_N] : AV_KIT_NAME[av.set[0][15] % AV_KITS], c, 1);
    gtextc(120, 24, TR(T_AV_FROM0 + avr.from % 6u), th->mute, 1);
    gfit(120, 38, 228, r->name, th->text, 2);
    TCH_AT(4, 20, 232, 14, TCH_ENC, TCHE(ENC_ALGORITHM, 40, TCHE_ONE));   /* (touch: where from, a swipe; which, a swipe on the name; the beads tapped: heard; under them: laid) */
    TCH_AT(4, 34, 232, 22, TCH_ENC, TCHE(ENC_PRESETS, 30, TCHE_ONE));
    TCH_AT(4, 70, 232, 56, TCH_BTN, BTN_PLAY);
    TCH_AT(4, 128, 232, 50, TCH_BTN, BTN_REC);
    av_fill(b, sizeof b, TR(T_AV_RIN), r->n, TR(T_AV_UNIT0 + r->unit));
    gtextc(120, 60, b, th->mute, 1);
    for (li = 0; li < 2u; li++) {                /* the lanes (on a track: together, as they are laid) */
        uint32_t kind = r->kind >> (4u * li) & 15u, m = adv.trk ? r->m0 | r->m1 : li ? r->m1 : r->m0, acc = adv.trk ? r->a0 | r->a1 : li ? r->a1 : r->a0;
        int32_t y = 80 + (int32_t)rows * 22;
        if (kind == RK_NONE || (adv.trk && li)) continue;
        if (!adv.trk) gfit(4 + lw / 2, y - 3, lw - 6, AV_HIT_NAME[av_hit_for(kind)], th->caps[av_hit_for(kind) % 5u], 1);
        for (i = 0; i < r->n; i++) {
            int32_t px = x0 + (int32_t)i * cw + cw / 2;
            col_t cc = adv.trk ? c : th->caps[av_hit_for(kind) % 5u];
            if (acc >> i & 1u) gdisc(px, y, 5, cc);
            else if (m >> i & 1u) gdisc(px, y, 3, cc);
            else gp(px, y, th->mute);
        }
        rows++;
    }
    if (av_prev && (int32_t)(now - rhp.t0) >= 0) {   /* where the rhythm heard is */
        int32_t px = x0 + (int32_t)(((now - rhp.t0) / rhp.rt) % r->n) * cw + cw / 2;
        gbox(px - cw / 2, 72, cw, 16 + (int32_t)rows * 22, th->text);
    }
    gblock(14, 132, 212, TR(T_AV_RD0 + rh_g()), th->text, 1, 1);
    av_fill(b, sizeof b, TR(T_AV_SUITS), 0, AV_KIT_NAME[r->kit]);
    gtextc(120, 166, b, th->mute, 1);
    if (adv.msg_t > 0) gfoot(196, TR(adv.msg), th->caps[0], th->bg, 1);
    fy = gfoot(238, TR(T_AV_RFOOT2), th->mute, th->bg, a);
    gfoot(fy - 2, TR(T_AV_RFOOT), th->pad, th->bg, a);
    av_crystal(232, 20);
    adv_ask_draw();
}
__attribute__((noinline)) static void eu_draw(void)   /* EUCLID: a ring for each lane, the hits as beads, the needle; MORE: the four amounts */
{
    uint32_t tm = (uint32_t)adv.t, now = tr_now_q8() >> 8, li = adv.trk ? 8u : adv.hit, h, i;
    int32_t a = imax(1, ts(1, 2) - 1), fy, x = 4;
    col_t c = th->caps[adv.trk % 5u];
    char b[12];
    AC_SIDES();
    gclear(th->bg);
    rh_tabs(x);
    gtextr(236, 6, adv.trk ? TK_SND_NAME[av.set[adv.trk][4] % TAKE_SND_N] : eu.all ? TR(T_AV_ALLHITS) : AV_HIT_NAME[adv.hit], c, 1);
    if (adv.tab == 3u) {
        static const uint16_t KN[4] = {T_AV_HITS, T_AV_STEPS, T_AV_TURN, T_AV_LOOSE};
        for (h = 0; h < 9u; h++) {               /* the lanes: the track's one; the KIT: all eight hits at once, each its own ring (Ben,
                                                    2026-11-30), the first outermost, every ring starting at the top and drawn
                                                    against the bar's time, so the patterns line up as they will be heard */
            const av_eu_t *l = &eu.l[h];
            uint32_t n = l->steps ? l->steps : 16u, m, on = h == li || (eu.all && !adv.trk), np = eu.mode == 0u ? n : av_nsteps();
            int32_t r = adv.trk ? 88 : 88 - (int32_t)h * 9;
            col_t cc = adv.trk ? c : th->caps[h % 5u];
            if (adv.trk ? h != 8u : h == 8u) continue;
            eu.seed = 0x9E3779B9u ^ (eu.var * 2654435761u) ^ (h * 40503u) ^ 7u;
            m = eu_lane(n, l->hits, l->turn, l->loose);
            if (h == li) { galpha(70); garc(120, 104, r, r * 7 / 10, 0, 65536, th->text, 0); }
            galpha(on ? 256 : l->hits ? 190 : 80);
            for (i = 0; i < np; i++) {               /* (STRETCH: its own steps round the bar; else the bar's steps, the cycle going round in them) */
                int32_t an = (int32_t)(i * 65536u / np) - 16384, px = 120 + ((r * icos(an)) >> 14), py = 104 + ((r * 7 / 10 * isin(an)) >> 14);
                if (l->hits && (m >> (i % n) & 1u)) gdisc(px, py, on ? 3 : 2, cc); else gp(px, py, on ? th->text : th->mute);
            }
            galpha(256);
        }
        if (!adv.trk) for (h = 0; h < 8u; h++) {     /* which ring is which: the eight hits' names, outermost first */
            int32_t x = 30 + (int32_t)(h % 4u) * 52, y = 20 + (int32_t)(h / 4u) * 10;
            TCH_AT(x - 26, y - 2, 52, 10, TCH_LINE, TCHL(h, h == adv.hit && !eu.all, ENC_PRESETS, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: a hit's name: it is in hand) */
            if (h == adv.hit && !eu.all) gbox(x - 26, y - 2, 52, 10, th->text);
            gfit(x, y, 48, AV_HIT_NAME[h], th->caps[h % 5u], 1);
        }
        if (av_on) {                             /* the needle */
            int32_t an = (int32_t)(((now - av_t0) % av_bt()) * 65536u / av_bt()) - 16384;
            gline(120, 104, 120 + ((92 * icos(an)) >> 14), 104 + ((64 * isin(an)) >> 14), th->caps[2]);
        }
        for (i = 0; i < 4u; i++) {               /* the four knobs' values */
            const av_eu_t *l = &eu.l[li];
            uint32_t v = i == 0u ? (eu.all && !adv.trk ? eu.full : l->hits) : i == 1u ? (l->steps ? l->steps : 16u) : i == 2u ? l->turn : l->loose;
            gfit(30 + (int32_t)i * 60, 176, 56, TR(i == 0u && eu.all && !adv.trk ? T_AV_FULL : KN[i]), th->mute, 1);
            TCH_AT(2 + (int32_t)i * 60, 170, 56, 34, TCH_ENC, TCHE(ENC_KNOB1 + i, 10, TCHE_V));   /* (touch: a value dragged up or down: its knob) */
            av_num(b, (int32_t)v, 0); gtextc(30 + (int32_t)i * 60, 186, b, th->text, 2);
        }
        fy = gfoot(238, TR(T_AV_EFOOT2), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_EFOOT), th->pad, th->bg, a);
    } else {
        static const uint16_t KM[2][4] = {{T_AV_ACCENT, T_AV_GHOST, T_AV_REPEATS, T_AV_CHANCE}, {T_AV_MOTION, T_AV_CHORDS, T_AV_OCTAVE, T_AV_LENGTH}};
        for (i = 0; i < 4u; i++) {
            int32_t y = 30 + (int32_t)i * 26;
            TCH_AT(4, y - 4, 232, 20, TCH_ENC, TCHE(ENC_KNOB1 + i, 12, 0));   /* (touch: an amount dragged along: its knob) */
            gtext(10, y, TR(KM[adv.trk ? 1 : 0][i]), th->text, 1);
            av_num(b, eu.more[i], 0); gtextr(150, y, b, c, 1);
            avt_bar(158, y, 72, eu.more[i], 8, c);
        }
        gtext(10, 140, TR(T_AV_CYCLE), th->mute, 1);
        grect(6, 152, 228, 14, th->panel); gbox(6, 152, 228, 14, th->rim);
        TCH_AT(6, 150, 228, 18, TCH_ENC, TCHE(ENC_PRESETS, 40, TCHE_ONE));
        gtextc(120, 155, TR(T_AV_CY0 + eu.mode), th->text, 1);
        fy = gfoot(238, TR(T_AV_MFOOT4), th->mute, th->bg, a);
        gfoot(fy - 2, TR(T_AV_MFOOT3), th->pad, th->bg, a);
    }
    if (adv.msg_t > 0) gfoot(adv.tab == 4u ? 190 : 170, TR(adv.msg), th->caps[0], th->bg, 1);
    av_crystal(232, 20);
    (void)tm;
}
/* ---- (stage 6) THE BARS (ADVANCED.md, "Bars, patterns, the song" and the panel's THE BARS): five rows, a cell a bar, the
 * letter the pattern it names. SELECT along the bars, ALGORITHM the tracks, PRESETS which pattern the bar names (or a
 * rest), EDIT a copy of its own, EDIT held half a second: copied onto the next bar (the builder's: the spec gives EDIT
 * both), OCT- OCT+ the song's length, PLAY from the bar in hand. A pattern changed is heard in every bar that names it */
static uint32_t av_pat_notes(uint32_t t, uint32_t p, uint32_t *i0)   /* pattern p's notes on track t: how many, from *i0 */
{
    uint32_t i = av_find(AV_KEY(t, p << 9)), n = 0;
    if (i0) *i0 = i;
    while (i + n < av.n && AV_KEY(av.tr[i + n], av.at[i + n]) < AV_KEY(t, (p + 1u) << 9)) n++;
    return n;
}
static int32_t av_pat_free(uint32_t t)           /* a pattern of track t no bar names and with no notes (-1: none) */
{
    uint32_t p, b;
    for (p = 0; p < 16u; p++) {
        for (b = 0; b < av.nb; b++) if (av.set[t][16 + b] == p) break;   /* (bars past the song's end name nothing: stage 9 found it) */
        if (b == av.nb && !av_pat_notes(t, p, 0)) return (int32_t)p;
    }
    return -1;
}
__attribute__((noinline)) static int bars_copy(uint32_t t, uint32_t from, uint32_t to)   /* bar to: a pattern of its own with bar from's notes */
{
    int32_t q = av_pat_free(t);
    uint32_t p = av.set[t][16 + from], n = 0, j, i0;
    if (q < 0) { adv_msg(T_AV_NOPAT); return 0; }
    if (p <= 15u) n = av_pat_notes(t, p, &i0);
    for (j = 0; j < n; j++) {                    /* (each read again: an insert before them moves them on) */
        uint32_t i;
        av_pat_notes(t, p, &i0); i = i0 + j;
        if (av_insert(t, (av.at[i] & ~0x1E00u) | (uint32_t)q << 9, av.nt[i], av.vl[i], av.ln[i], av.ex[i]) < 0) break;
    }
    av.set[t][16 + to] = (uint8_t)q; adv.dirty = 1;
#ifdef DINGHY_HOST
    printf("%6u ms  adv: track %u bar %u %s bar %u: pattern %c (%u notes)\n", fm1_ms, (unsigned)t, (unsigned)from + 1u, from == to ? "a copy of its own," : "copied onto",
           (unsigned)to + 1u, 'A' + (char)q, (unsigned)j);
#endif
    return 1;
}
static void bars_name(int32_t d)                 /* PRESETS: the pattern the bar in hand names, A to P, or a rest */
{
    uint32_t t = adv.trk, p = av.set[t][16 + adv.bar];
    int32_t v = iclamp((p > 15u ? -1 : (int32_t)p) + (d > 0 ? 1 : -1), -1, 15);
    av_busy = 1; av.set[t][16 + adv.bar] = (uint8_t)(v < 0 ? 255 : v); av_busy = 0;
    adv.dirty = 1; eu.active = 0; snd_ui(v < 0 ? 60 : 72 + v);
#ifdef DINGHY_HOST
    if (v < 0) printf("%6u ms  adv: track %u bar %u is a rest\n", fm1_ms, (unsigned)t, (unsigned)adv.bar + 1u);
    else printf("%6u ms  adv: track %u bar %u names pattern %c\n", fm1_ms, (unsigned)t, (unsigned)adv.bar + 1u, 'A' + (char)v);
#endif
}
static int32_t bars_edit_t;
static void bars_tick(int32_t dt)                /* THE BARS (adv.tab 7) */
{
    if (in.enc[ENC_SELECT]) { adv.bar = (uint8_t)iclamp(adv.bar + (in.enc[ENC_SELECT] > 0 ? 1 : -1), 0, av.nb - 1); snd_ui(72 + adv.bar); }
    if (in.enc[ENC_ALGORITHM]) { adv.trk = (uint8_t)iclamp(adv.trk + in.enc[ENC_ALGORITHM], 0, AV_NT - 1); snd_ui(72 + adv.trk * 2); }
    if (in.enc[ENC_PRESETS]) bars_name(in.enc[ENC_PRESETS]);
    if (BDOWN(BTN_OCT_DOWN) != BDOWN(BTN_OCT_UP)) adv_bars(BDOWN(BTN_OCT_UP) ? 1 : -1);
    if (BDOWN(BTN_EDIT)) bars_edit_t = 0;
    if (BHELD(BTN_EDIT) && !adv.edit_used) {     /* EDIT held: the bar in hand copied onto the next (the song a bar longer if it must be) */
        bars_edit_t += dt;
        if (bars_edit_t >= 500) {
            adv.edit_used = 1;
            if (adv.bar + 1u >= av.nb && av.nb < 16u) adv_bars(1);
            if (adv.bar + 1u < av.nb && bars_copy(adv.trk, adv.bar, adv.bar + 1u)) { adv.bar++; adv_msg(T_AV_COPIED); snd_ui(84); }
        }
    }
    if ((in.bup >> BTN_EDIT & 1u) && !adv.edit_used && bars_copy(adv.trk, adv.bar, adv.bar)) { adv_msg(T_AV_OWNCOPY); snd_ui(79); }   /* EDIT: a copy of its own */
}
__attribute__((noinline)) static void bars_draw(void)
{
    uint32_t tm = (uint32_t)adv.t, now = tr_now_q8() >> 8, t, c, v0 = (uint32_t)iclamp((int32_t)adv.bar - 3, 0, imax(0, (int32_t)av.nb - 8)), pb = 99;
    int32_t a = imax(1, ts(1, 2) - 1), fy, i;
    char b[64], w[24];
    AC_SIDES();
    gclear(th->bg);
    gtext(4, 4, TR(T_AV_BARS), th->text, 1);
    av_fill(b, sizeof b, TR(T_AV_OFBARS), av.nb, 0); gtextr(236, 4, b, th->text, 1);
    gtext(4, 14, TR(T_AV_WHICHPAT), th->mute, 1);
    if (av_on && (int32_t)(now - av_from) >= 0) pb = ((now - av_t0) % ((uint32_t)av.nb * av_bt())) / av_bt();
    for (c = 0; c < 8u && v0 + c < av.nb; c++) {
        int32_t x = 54 + (int32_t)c * 23;
        TCH_AT(x, 24, 23, 156, TCH_LINE, TCHL(v0 + c, v0 + c == adv.bar, ENC_SELECT, ENC_PRESETS, TCH_NOBTN, 0));   /* (touch: a bar tapped: in hand; dragged up or down: its pattern) */
        av_num(w, (int32_t)(v0 + c + 1u), 0);
        gtextc(x + 10, 30, w, v0 + c == adv.bar ? th->text : th->mute, 1);
        if (v0 + c == pb) {                      /* Rock hopping over the bar that plays */
            uint32_t ph = ((now - av_t0) % av_bt()) * 4u % av_bt();
            prock_draw(x + 10, 24 - ((isin((int32_t)(ph * 32768u / av_bt())) * 6) >> 14), 40, (int32_t)tm, 256);
        }
    }
    for (t = 0; t < AV_NT; t++) {
        int32_t y = 44 + (int32_t)t * 26;
        col_t cc = th->caps[t % 5u];
        gfit(26, y + 7, 46, t ? TK_SND_NAME[av.set[t][4] % TAKE_SND_N] : "KIT", t == adv.trk ? th->text : cc, 1);
        TCH_AT(2, y, 48, 24, TCH_LINE, TCHL(t, t == adv.trk, ENC_ALGORITHM, TCH_NOENC, TCH_NOBTN, 0));   /* (touch: a track's name: in hand) */
        for (c = 0; c < 8u && v0 + c < av.nb; c++) {
            uint32_t p = av.set[t][16 + v0 + c], n, k, on = t == adv.trk && v0 + c == adv.bar;
            int32_t x = 54 + (int32_t)c * 23;
            if (p > 15u) gline(x + 4, y + 11, x + 16, y + 11, th->mute);
            else {
                char l[2] = {(char)('A' + p), 0};
                galpha(v0 + c == pb ? 220 : 120); grect(x, y, 21, 24, cc); galpha(256);
                gbox(x, y, 21, 24, cc);
                gtextc(x + 11, y + 5, l, th->text, 1);
                n = imin(av_pat_notes(t, p, 0), 6);
                for (k = 0; k < n; k++) gp(x + 4 + (int32_t)k * 3, y + 18, th->text);
            }
            if (on) gbox(x - 2, y - 2, 25, 28, (tm / 400u) & 1u ? th->text : th->pad);
        }
    }
    {   /* the bar in hand: its track, its pattern and the other bars naming it */
        uint32_t p = av.set[adv.trk][16 + adv.bar], k = 0, n = 0, bb;
        if (adv.trk) av_fill(b, sizeof b, TR(T_AV_BTRACK), adv.trk, 0); else { b[0] = 'K'; b[1] = 'I'; b[2] = 'T'; b[3] = 0; }
        while (b[k]) k++;
        av_fill(w, sizeof w, TR(T_AV_BBAR), adv.bar + 1, 0); b[k++] = ' '; b[k++] = ' '; for (i = 0; w[i] && k < 60u; i++) b[k++] = w[i];
        b[k++] = ' '; b[k++] = ' ';
        if (p > 15u) { const char *r = TR(T_AV_BREST); while (*r && k < 62u) b[k++] = *r++; }
        else {
            char l[2] = {(char)('A' + p), 0};
            av_fill(w, sizeof w, TR(T_AV_BPAT), 0, l); for (i = 0; w[i] && k < 62u; i++) b[k++] = w[i];
            for (bb = 0; bb < av.nb; bb++) if (bb != adv.bar && av.set[adv.trk][16 + bb] == p && k < 58u) {
                if (!n++) { const char *r = TR(T_AV_BAS); b[k++] = ','; b[k++] = ' '; while (*r && k < 58u) b[k++] = *r++; b[k++] = ' '; } else { b[k++] = ','; b[k++] = ' '; }
                av_num(w, (int32_t)bb + 1, 0); for (i = 0; w[i] && k < 62u; i++) b[k++] = w[i];
            }
        }
        b[k] = 0;
        gfoot(196, b, th->text, th->bg, 1);
    }
    if (adv.msg_t > 0) gfoot(184, TR(adv.msg), th->caps[0], th->bg, 1);
    fy = gfoot(238, TR(T_AV_BFOOT2), th->mute, th->bg, a);
    gfoot(fy - 2, TR(T_AV_BFOOT), th->pad, th->bg, a);
    av_crystal(232, 220 - 8 * a);
}
__attribute__((noinline)) static void adv_help_draw(void)   /* (stage 8) a card: what the rings, the strip, the pages, the tabs are */
{
    int32_t a = imax(1, ts(1, 2) - 1), sc = ts(1, 2), fy, k = (int32_t)adv.help - 1;
    char b[16];
    AC_SIDES();
    gclear(th->bg);
    grect(10, 14, 220, 176, th->panel); gbox(10, 14, 220, 176, th->caps[k % 5]);
    gfit(120, 26, 200, TR(T_AV_HC1T + 2 * k), th->caps[k % 5], 2);
    gblock(22, 52, 196, TR(T_AV_HC1 + 2 * k), th->text, sc, 1);
    av_num(b, k + 1, 0); { int32_t q = 0; while (b[q]) q++; b[q++] = '/'; b[q++] = '4'; b[q] = 0; }
    gtextc(120, 176, b, th->mute, 1);
    fy = gfoot(238, TR(T_AV_HCFOOT), th->pad, th->bg, a);
    TCH_AT(0, 0, AC_W, AC_H, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_PLAY), TCHB1(BTN_HOME)));   /* (touch: a tap or a swipe left the next, right closes) */
    (void)fy;
}
__attribute__((noinline)) static void adv_draw(void)
{
    uint32_t tm = (uint32_t)adv.t, now = tr_now_q8() >> 8, t, i, BT = av_bt(), NS = av_nsteps(), len = (uint32_t)av.nb * BT, pos = 0, bar = adv.bar;
    int32_t st = ts(1, 3), a = imax(1, ts(1, 2) - 1), fy, playing = av_on && (int32_t)(now - av_from) >= 0;
    char b[24];
    if (adv.help) { adv_help_draw(); return; }
    if (adv.tab == 5u) { rh_draw(); return; }
    if (adv.tab == 7u) { bars_draw(); return; }
    if (adv.tab == 3u || adv.tab == 4u) { eu_draw(); return; }
    if (adv.tab) { adv_tab_draw(); return; }
    AC_SIDES();
    gclear(th->bg);
    if (playing) { pos = (now - av_t0) % len; if (adv.rec) bar = pos / BT; }
    if (playing && pos / BT != bar) playing = 0;   /* (another bar plays than the one shown: the needle only) */
    for (i = 0; i < 5u; i++) { galpha(28 + (int32_t)i * 10); gellf(AV_CX, AV_CY, 34 + (int32_t)i * 13, (34 + (int32_t)i * 13) * 55 / 100, th->bands[(i + tm / 900u) % 5u], 0); }
    galpha(256);
    for (i = 0; i < NS; i++) {                   /* the bar's steps round the rim, a bright one every beat (a bar of eighths: every step) */
        int32_t an = (int32_t)(i * 65536u / NS) - 16384, x = AV_CX + ((100 * icos(an)) >> 14), y = AV_CY + ((56 * isin(an)) >> 14);
        if ((i * av_stept()) % (BT % TICKS_BEAT ? av_stept() : TICKS_BEAT)) gp(x, y, th->mute); else grect(x - 1, y - 1, 3, 3, th->text);
    }
    for (t = 0; t < AV_NT; t++) {                /* the rings */
        int32_t rx = av_ring_rx(t), ry = rx * 55 / 100, on = t == adv.trk, m = av.mute >> t & 1u;
        uint32_t p = av.set[t][16 + bar], k0, k1;
        galpha(m ? 60 : on ? 256 : 120);
        garc(AV_CX, AV_CY, rx, ry, 0, 65536, on ? th->text : th->caps[t % 5u], on);
        galpha(256);
        if (p > 15u) continue;
        k0 = AV_KEY(t, p << 9); k1 = AV_KEY(t, (p + 1u) << 9);
        for (i = av_find(k0); i < av.n && AV_KEY(av.tr[i], av.at[i]) < k1; i++) {   /* its notes in the bar shown */
            uint32_t tk = av.at[i] & 0x1FFu;
            int32_t an = (int32_t)(tk * 65536u / BT) - 16384, x = AV_CX + ((rx * icos(an)) >> 14), y = AV_CY + ((ry * isin(an)) >> 14);
            int hit = playing && (pos % BT) >= tk && (pos % BT) < tk + (av.ln[i] ? av.ln[i] * 6u : av_stept());
            if (tk >= BT) continue;              /* (past a shorter bar's end: kept, silent, not shown) */
            if (av.ln[i]) { galpha(m ? 50 : 150); garc(AV_CX, AV_CY, rx, ry, an + 16384, imin(65536, an + 16384 + (int32_t)((uint32_t)av.ln[i] * 6u * 65536u / BT)), th->caps[t % 5u], 1); }
            galpha(m ? 60 : 256);
            gdisc(x, y, hit ? 4 : 2, hit ? th->text : th->caps[t % 5u]);
            galpha(256);
        }
        {   /* (stage 9) held notes of the bar before that run on over the bar line: their arc goes on from the top */
            uint32_t pp = av.set[t][16 + (bar + av.nb - 1u) % av.nb];
            if (pp <= 15u)
                for (i = av_find(AV_KEY(t, pp << 9)); i < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(t, (pp + 1u) << 9); i++) {
                    uint32_t tk = av.at[i] & 0x1FFu, end = tk + av.ln[i] * 6u;
                    if (tk >= BT || end <= BT) continue;
                    galpha(m ? 50 : 150); garc(AV_CX, AV_CY, rx, ry, 0, imin(65536, (int32_t)((end - BT) * 65536u / BT)), th->caps[t % 5u], 1); galpha(256);
                }
        }
    }
    if (!adv.rec) {                              /* (stage 2) the step in hand, on the ring in hand */
        int32_t rx = av_ring_rx(adv.trk), ry = rx * 55 / 100, an = (int32_t)(adv.step * 65536u / av_nsteps()) - 16384;
        int32_t x = AV_CX + ((rx * icos(an)) >> 14), y = AV_CY + ((ry * isin(an)) >> 14);
        gbox(x - 4, y - 4, 9, 9, (tm / 400u) & 1u ? th->text : th->pad);
    }
    gellf(AV_CX, AV_CY, 16, 9, th->bg, 0);       /* Rock at the hub */
    prock_draw(AV_CX, AV_CY + 2, 100, (int32_t)(playing ? pos * 170u : 0u), (tm % 3100u) < 150u ? 30 : 256);
    if (av_on) {                                 /* the needle */
        uint32_t pp = av_on && (int32_t)(now - av_from) >= 0 ? pos % BT : 0u;
        int32_t an = (int32_t)(pp * 65536u / BT) - 16384;
        col_t c = adv.rec ? HEXC(0xff453a) : th->caps[2];
        gline(AV_CX + ((18 * icos(an)) >> 14), AV_CY + ((10 * isin(an)) >> 14), AV_CX + ((98 * icos(an)) >> 14), AV_CY + ((54 * isin(an)) >> 14), c);
        if ((int32_t)(now - av_from) < 0 && av_click) {              /* the count-in: the beats left */
            char num[2] = {(char)('0' + imin(4, (int32_t)((av_from - now + TICKS_BEAT - 1u) / TICKS_BEAT))), 0};
            gtextc(AV_CX, AV_CY - 12, num, th->pad, 4);
        }
    }
    {   /* top left: the track in hand and its SOUND; top right: the bar, the song's bars and the crystal */
        const char *nm = adv.trk ? TK_SND_NAME[av.set[adv.trk][4] % TAKE_SND_N] : "CAVE KIT";
        int32_t n = 0;
        if (adv.trk) { b[n++] = (char)('0' + adv.trk); b[n++] = ' '; }
        while (*nm && n < 20) b[n++] = *nm++;
        b[n] = 0;
        gtext(4, 4, b, th->caps[adv.trk % 5u], st);
        n = 0;
        if (bar + 1u >= 10u) b[n++] = (char)('0' + (bar + 1u) / 10u);
        b[n++] = (char)('0' + (bar + 1u) % 10u); b[n++] = '/';
        if (av.nb >= 10u) b[n++] = (char)('0' + av.nb / 10u);
        b[n++] = (char)('0' + av.nb % 10u); b[n] = 0;
        gtextr(222, 4, b, th->text, st);
        av_crystal(232, 10);
        if (adv.rec) { gdisc(8, 12 + 5 * st, 3, HEXC(0xff453a)); gtext(14, 9 + 5 * st, TR(T_AV_REC), HEXC(0xff453a), 1); }
    }
    {   /* the strip: the track in hand's bar shown, its steps across, pitch (the KIT: the hit) up the side */
        int32_t x0 = 22, w = 196, y0 = 176, h = 30;
        uint32_t p = av.set[adv.trk][16 + bar];
        galpha(200); grect(x0 - 6, y0 - 4, w + 12, h + 8, th->bg); galpha(256);
        for (i = 0; i <= BT; i += BT % TICKS_BEAT ? av_stept() : TICKS_BEAT) { galpha(i % BT ? 90 : 200); gline(x0 + (int32_t)(i * (uint32_t)w / BT), y0, x0 + (int32_t)(i * (uint32_t)w / BT), y0 + h, th->mute); }
        galpha(256);
        gline(x0, y0 + h, x0 + w, y0 + h, th->rim);
        if (p <= 15u)
            for (i = av_find(AV_KEY(adv.trk, p << 9)); i < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(adv.trk, (p + 1u) << 9); i++) {
                uint32_t tk = av.at[i] & 0x1FFu;
                int32_t x = x0 + (int32_t)(tk * (uint32_t)w / BT), y = adv.trk ? y0 + h - 3 - ((int32_t)av.nt[i] - 36) * (h - 6) / 60 : y0 + h - 3 - (int32_t)(av.nt[i] & 7u) * (h - 6) / 7;
                int32_t ww = imax(2, (int32_t)((av.ln[i] ? av.ln[i] * 6u : av_stept()) * (uint32_t)w / BT) - 1);
                if (tk >= BT) continue;
                ww = imin(ww, x0 + w - x);                /* (stage 9: a held note past the bar line goes on in the next bar's strip) */
                galpha(96 + (int32_t)av.vl[i] * 160 / 127);   /* (brighter: louder) */
                grect(x, iclamp(y, y0 + 1, y0 + h - 3), ww, 3, th->caps[adv.trk % 5u]);
                galpha(256);
                if ((av.ex[i] & 15u) != 15u) gp(x + 1, iclamp(y, y0 + 1, y0 + h - 3) - 2, th->text);   /* (a spark: a TONE of its own) */
                if (av.at[i] >> 13 & 3u) gp(x + ww / 2, iclamp(y, y0 + 1, y0 + h - 3) + 4, th->mute);   /* (a dot under it: CHANCE) */
                if (av.ex[i] >> 4 & 3u) { uint32_t r; for (r = 1; r <= (av.ex[i] >> 4 & 3u); r++) gp(x + (int32_t)r * 2, iclamp(y, y0 + 1, y0 + h - 3) - 2, th->caps[adv.trk % 5u]); }
            }
        {   /* (stage 9) a held note of the bar before, run on over the bar line: its tail from the strip's start */
            uint32_t pp = av.set[adv.trk][16 + (bar + av.nb - 1u) % av.nb];
            if (pp <= 15u)
                for (i = av_find(AV_KEY(adv.trk, pp << 9)); i < av.n && AV_KEY(av.tr[i], av.at[i]) < AV_KEY(adv.trk, (pp + 1u) << 9); i++) {
                    uint32_t tk = av.at[i] & 0x1FFu, end = tk + av.ln[i] * 6u;
                    int32_t y = adv.trk ? y0 + h - 3 - ((int32_t)av.nt[i] - 36) * (h - 6) / 60 : y0 + h - 3 - (int32_t)(av.nt[i] & 7u) * (h - 6) / 7;
                    if (tk >= BT || end <= BT) continue;
                    galpha(70 + (int32_t)av.vl[i] * 100 / 127);
                    grect(x0, iclamp(y, y0 + 1, y0 + h - 3), imax(2, imin(w, (int32_t)((end - BT) * (uint32_t)w / BT))), 3, th->caps[adv.trk % 5u]);
                    galpha(256);
                }
        }
        if (!adv.trk) { int32_t yh = y0 + h - 3 - (int32_t)adv.hit * (h - 6) / 7; galpha(70); gline(x0, yh + 1, x0 + w, yh + 1, th->mute); galpha(256); }   /* the hit in hand's row */
        if (!adv.rec) {                          /* the step in hand */
            int32_t sx = x0 + (int32_t)(adv.step * av_stept() * (uint32_t)w / BT);
            gbox(sx - 1, y0 - 2, imax(3, (int32_t)(av_stept() * (uint32_t)w / BT)) + 1, h + 4, th->text);
        }
        if (playing) { int32_t px = x0 + (int32_t)((pos % BT) * (uint32_t)w / BT); gline(px, y0 - 2, px, y0 + h + 1, adv.rec ? HEXC(0xff453a) : th->text); }
    }
    fy = gfoot(238, TR(adv.rec ? T_AV_FOOT_REC : T_AV_FOOT), adv.rec ? HEXC(0xff453a) : th->pad, th->bg, a);
    fy = gfoot(fy - 2, TR(T_AV_FOOT2), th->mute, th->bg, a);
    TCH_AT(0, 20, AC_W, 146, TCH_ENC, TCHE(ENC_ALGORITHM, 18, TCHE_V | TCHE_ONE));   /* (touch, stage 8: the dish dragged up or down: the track; the strip along: the step;
                                                    the foot: a tap PLAY, a swipe left SEQ (the pages), right EDIT (the tabs)) */
    TCH_AT(14, 170, 212, 40, TCH_ENC, TCHE(ENC_SELECT, 212 / av_nsteps(), 0));
    TCH_AT(0, fy, AC_W, AC_H - fy, TCH_SWIPE, TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_SEQ), TCHB1(BTN_EDIT)));
    if (adv.msg_t > 0) gfoot(170, TR(adv.msg), th->caps[0], th->bg, ts(1, 3));
    else if (adv.say_t > 0) gfoot(170, adv.say, th->text, th->bg, ts(1, 2));
    else if (!adv.rec) {                         /* (stage 2) the note in hand, or NO NOTE HERE */
        uint32_t na, nb2, i2;
        char nl[40]; int32_t n = 0;
        if (!adv_sel(&na, &nb2)) gfoot(170, TR(T_AV_NONOTE), th->mute, th->bg, ts(1, 2));
        else {
            for (i2 = na; i2 < nb2 && n < 30; i2++) {
                char nm[8]; const char *q = nm;
                if (adv.trk) rm_note_name(nm, av.nt[i2]); else q = AV_HIT_NAME[av.nt[i2] & 7u];
                if (n) nl[n++] = ' ';
                while (*q && n < 36) nl[n++] = *q++;
            }
            nl[n] = 0;
            gfoot(170, nl, th->caps[adv.trk % 5u], th->bg, ts(1, 2));
        }
    }
    if (adv.ask) {                               /* on the way out */
        int32_t w = 220, sc = ts(1, 2), q = adv.opened || !pr_song_get(0, 0) ? T_AV_KEEPQ : T_KS_REPLACE, bh = gblock_h(w - 16, TR(q), sc) + gblock_h(w - 16, TR(T_AV_KEEPYN), sc) + 20;
        int32_t y = 120 - bh / 2;
        grect(120 - w / 2, y, w, bh, th->panel); gbox(120 - w / 2, y, w, bh, th->caps[0]);
        gblock(120 - w / 2 + 8, y + 6, w - 16, TR(q), th->text, sc, 1);
        gblock(120 - w / 2 + 8, y + 12 + gblock_h(w - 16, TR(q), sc), w - 16, TR(T_AV_KEEPYN), th->pad, sc, 1);
    }
    TCH_COVER_IF(adv.ask);                       /* (touch, stage 8: the question: a tap keeps, a swipe left leaves it, right stays) */
    TCH_AT(10, 60, 220, 120, TCH_IF(adv.ask, TCH_SWIPE), TCHS(TCHB1(BTN_PLAY), TCHB1(BTN_REC), TCHB1(BTN_HOME)));
}
