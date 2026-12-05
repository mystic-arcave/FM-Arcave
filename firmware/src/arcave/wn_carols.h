/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin's tunes (docs/WINTER.md). Included by ac_music.h, only when AC_WINTER is 1.
 *
 * The jukebox's five tunes are five carols, each in the place of the tune with its tempo, so a game of CRYSTAL ROAD is
 * as long as it was (four bars under 90 BPM, eight from there) and every FM-1 on the one clock still turns its bars
 * over together:
 *   1  JOY TO THE WORLD      84, C major    (SPORE DRIFT's place)
 *   2  DECK THE HALLS       108, C major    (CRYSTAL STEPS', which was A minor: the same white notes)
 *   3  GOD REST YE           96, D minor    (MYCELIUM NIGHTS')
 *   4  ANGELS ON HIGH        72, F major    (OPAL TIDE's; ANGELS WE HAVE HEARD ON HIGH, short enough for its card)
 *   5  JINGLE BELLS         126, G major    (ROLL ON's)
 * All five are old enough to be anybody's. Tune 0, the player's own song, is the game's own, untouched.
 *
 * What a carol needs that the game's tunes did not: all seven notes of its scale (theirs have five), chords that move
 * on the beat through a form of ten to twenty-one bars (theirs: four chords, a bar each), and a melody that is the
 * tune itself (theirs: a line thrown by a rule in the jukebox, and a written one only on CRYSTAL ROAD). So:
 *   the scale   seven notes, major or natural minor; an octave is seven steps. The keyboard's ladder (key_play,
 *               mus_ladder: sixteen steps) is those seven, so it reaches two octaves and a note, the tonic at 0, 7, 14
 *   the chords  CAROLS[].chord: a figure for each beat, '1' to '7': the triad on that step of the scale
 *   the melody  CAROLS[].mel: a bar is sixteen sixteenths, each a step of the ladder ('0'..'f', '.' a rest; 'A'..'F':
 *               steps 10 to 15 a semitone sharp). In the jukebox the tune plays it as its lead, round the whole form;
 *               on CRYSTAL ROAD its first four or eight bars are the chart, as MELODY's were
 * The carols are the tunes while wn_songs is set: a winter look is chosen, and it is not UNDERSONG (which plays between
 * FM-1s: there, and with BLACK OPAL or SLOW GLASS chosen, the tunes are the game's own). */

static volatile uint8_t wn_songs;                /* (arcave.c wn_scope, each frame; ac_menu.h set_look) */

/* (the hat's line: 'x' the hat as ever, 'j' a sleigh bell) */
static const song_t SONGS_W[JUKE_N] = {
    {"", 90, 48, 0, 26, 0, W_TRI, W_SINE, {{0, 2, 4}, {0, 2, 4}, {-2, 0, 2}, {1, 3, 5}},   /* (0: the player's own, as SONGS_C[0]) */
     "o..o..o.o..o..q.", "................", "x.......x.......", "................", "x.x.x.x.x.x.x.x."},
    {"JOY TO THE WORLD", 84, 48, 0, 30, 1, W_TRI, W_TRI, {{0}},
     "o.......o.....q.", "0...1...2...1...", "................", "................", "j...j...j...j..."},
    {"DECK THE HALLS", 108, 48, 0, 20, 1, W_TRI, W_TRI, {{0}},
     "o..o..o.o..o..q.", "0.2.1.3.0.2.1.3.", "x...x...x...x...", "....x.......x...", "x.j.x.j.x.j.x.j."},
    {"GOD REST YE", 96, 45, 1, 30, 1, W_TRI, W_SAW, {{0}},
     "o.....o...o..q..", "0..1..2.0..1..3.", "x.....x...x.....", "....x.......x..x", "..j...x...j...x."},
    {"ANGELS ON HIGH", 72, 48, 0, 44, 1, W_SINE, W_TRI, {{0}},
     "o...............", "0...2...1...3...", "x...............", "........x.......", "....j.......j..."},
    {"JINGLE BELLS", 126, 48, 0, 16, 1, W_SQUARE, W_SQUARE, {{0}},
     "o.o.o.q.o.o.o.q.", "0.2.1.2.0.2.1.2.", "x...x...x...x.x.", "....x.......x...", "j.x.j.x.j.xxj.x."},
};
static const uint8_t SONG_KEY_W[JUKE_N] = {48, 48, 48, 50, 53, 55};
#define SONGS (wn_songs ? SONGS_W : SONGS_C)

static int song_carol(const song_t *s) { return s > SONGS_W && s < SONGS_W + JUKE_N; }
static int32_t song_root(const song_t *s)
{
    if (s >= SONGS_W && s < SONGS_W + JUKE_N) return mus_shared ? s->root : SONG_KEY_W[s - SONGS_W];
    return mus_shared ? s->root : SONG_KEY[s - SONGS_C];
}
static const uint8_t SC_MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, SC_MIN[7] = {0, 2, 3, 5, 7, 8, 10};
static const uint8_t *car_sc(const song_t *s) { return s->minor ? SC_MIN : SC_MAJ; }
static int32_t car_deg(const song_t *s, int32_t d)   /* a step of a carol's scale (0: its root) -> its note */
{
    int32_t o = d >= 0 ? d / 7 : -((6 - d) / 7);
    return song_root(s) + car_sc(s)[d - o * 7] + 12 * o;
}

typedef struct { uint8_t bars; const char *const *mel; const char *chord; } carol_t;

/* JOY TO THE WORLD (Antioch): two of its 2/4 bars to one of ours */
static const char *const CAR_JOY[10] = {
    "e...d..cb.....a.", "9...8...7.....b.", "c.....c.d.....d.", "e.....e.e.d.c.b.",   /* joy to the world ... let earth receive her king */
    "b..a9.e.e.d.c.b.", "b..a9.9.9.9.9.9a", "b.....a98.8.8.89", "a.....987.e...c.",   /* let every heart ... and heaven and nature sing */
    "b..a9.a.9...8...", "7...............",
};
/* DECK THE HALLS (Nos Galan) */
static const char *const CAR_DECK[16] = {
    "b.....a.9...8...", "7...8...9...7...", "8.9.a.8.9.....8.", "7...6...7.......",
    "b.....a.9...8...", "7...8...9...7...", "8.9.a.8.9.....8.", "7...6...7.......",
    "8.....9.a...8...", "9.....a.b...8...", "9.A.b...c.d.e...", "d...c...b.......",
    "b.....a.9...8...", "7...8...9...7...", "c.c.c.c.b.....a.", "9...8...7.......",
};
/* GOD REST YE MERRY, GENTLEMEN: its upbeat is the last beat of the form's last bar, so it leads in each time round */
static const char *const CAR_GOD[20] = {
    "7...b...b...a...", "9...8...7...6...", "7...8...9...a...", "b...........7...",
    "7...b...b...a...", "9...8...7...6...", "7...8...9...a...", "b...........b...",
    "c...a...b...c...", "d...e...b...a...", "9...7...8...9...", "a.......9...a...",
    "b.......c...b...", "b...a...9...8...", "7.......9...8...", "7.......a...9...",
    "a...b...c...d...", "e.......b...a...", "9...8...7.......", "............7...",
};
/* ANGELS WE HAVE HEARD ON HIGH (Gloria) */
static const char *const CAR_ANGELS[21] = {
    "9...9...9...b...", "b.....a.9.......", "9...8...9...b...", "9.....8.7.......",
    "9...9...9...b...", "b.....a.9.......", "9...8...9...b...", "9.....8.7.......",
    "b.......c.b.a.9.", "a.......b.a.9.8.", "9.......a.9.8.7.", "8.....4.4.......", "7...8...9...a...", "9.......8.......",
    "b.......c.b.a.9.", "a.......b.a.9.8.", "9.......a.9.8.7.", "8.....4.4.......", "7...8...9...a...", "9.......8.......",
    "7...............",
};
/* JINGLE BELLS: the chorus (the chart), then the verse */
static const char *const CAR_JINGLE[16] = {
    "9.9.9...9.9.9...", "9.b.7..89.......", "a.a.a..aa.9.9.99", "9.8.8.9.8...b...",
    "9.9.9...9.9.9...", "9.b.7..89.......", "a.a.a..aa.9.9.99", "b.b.a.8.7.......",
    "4.9.8.7.4.....44", "4.9.8.7.5.......", "5.a.9.8.6.......", "b.b.a.8.9.......",
    "4.9.8.7.4.......", "4.9.8.7.5.....5.", "5.a.9.8.b.b.b.b.", "c.b.a.8.7...b...",
};
static const carol_t CAROLS[JUKE_N] = {
    {0, 0, 0},
    {10, CAR_JOY, "1111" "1511" "4455" "1111" "5111" "5111" "1155" "5514" "1115" "1111"},
    {16, CAR_DECK, "1111" "1111" "5515" "1511" "1111" "1111" "5515" "1511" "5555" "1115" "1141" "5555" "1111" "1111" "4411" "1511"},
    {20, CAR_GOD, "1111" "1517" "1514" "5551" "1111" "1517" "1514" "5555" "6436" "7134" "3153" "4434" "1161" "1435" "1135" "1143"
                  "4367" "1154" "3511" "1111"},
    {21, CAR_ANGELS, "1111" "5511" "1111" "1511" "1111" "5511" "1111" "1511" "1166" "2255" "1144" "5555" "1514" "1155"
                     "1166" "2255" "1144" "5555" "1514" "1155" "1111"},
    {16, CAR_JINGLE, "1111" "1111" "4411" "2255" "1111" "1111" "4411" "5511" "1111" "1144" "2255" "5511" "1111" "1144" "2211" "5511"},
};
/* a carol's melody at step fs of its form: its step on the ladder, or MUS_NONE; sharp: 1 if a semitone over it */
static int32_t car_mel(const carol_t *cr, uint32_t fs, int32_t *sharp)
{
    char c = cr->mel[fs / 16u][fs % 16u];
    *sharp = 0;
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') { *sharp = 1; return c - 'A' + 10; }
    return -99;                                  /* (MUS_NONE) */
}
/* the chord at step fs: the three steps of the scale it is made of, set close under and about the root */
static void car_chord(const carol_t *cr, uint32_t fs, int32_t *ch)
{
    int32_t r = cr->chord[fs / 4u] - '1';
    if (r >= 4) r -= 7;                          /* (V, vi, vii: under the root, not a sixth over it) */
    ch[0] = r; ch[1] = r + 2; ch[2] = r + 4;
}

/* the title's tune (and the race's): SILENT NIGHT as a music box. Three beats to its bar and four sixteenths to a beat,
 * so its bar is twelve of the clock's sixteenths, whatever the clock's own bars are (nothing reads this tune's bars);
 * twenty-four bars round and round, its three chords swelling under it as the title's own four did. A bar here is six
 * eighths: C D E F G A B from C5, c d e f from C6 */
static const char CAR_SN[] =
    "G..AG." "E....." "G..AG." "E....." "d...d." "B....." "c...c." "G....."
    "A...A." "c..BA." "G..AG." "E....." "A...A." "c..BA." "G..AG." "E....."
    "d...d." "f..dB." "c....." "e....." "c.G.E." "G..FD." "C....." "......";
static const char CAR_SN_CH[] = "CCCCGGCCFFCCFFCCGGCCCGCC";
static void car_intro(uint32_t step)
{
    static const uint8_t CH[3][4] = {{48, 55, 64, 67}, {43, 50, 59, 65}, {41, 48, 57, 65}};   /* C, G seventh, F */
    static const char L[] = "CDEFGABcdef";
    static const uint8_t N[] = {72, 74, 76, 77, 79, 81, 83, 84, 86, 88, 89};
    uint32_t pos = step % 288u, bar = pos / 12u, s = pos % 12u, k;
    char cc = CAR_SN_CH[bar];
    const uint8_t *ch = CH[cc == 'G' ? 1 : cc == 'F' ? 2 : 0];
    if (s == 0u) {
        if (!(bar & 1u) || cc != CAR_SN_CH[bar - 1u]) {   /* the chord: over two bars where it stays, one where it moves */
            uint32_t two = !(bar & 1u) && CAR_SN_CH[bar + 1u] == cc;
            for (k = 0; k < 4u; k++) {
                sy_now(ch[k], two ? 4100u : 2600u, W_SINE, 1640, two ? 1200u : 600u, 0, -5, (int32_t)k * 20 - 30, 0);
                sy_now(ch[k], two ? 4100u : 2600u, W_TRI, 720, two ? 1500u : 800u, 0, 6, 30 - (int32_t)k * 20, 0);
            }
            sy_now(ch[0] - 12, 1600, W_SINE, 5200, 20, 0, 0, 0, 0);
        } else sy_now(ch[0] - 12, 900, W_SINE, 3200, 20, 0, 0, 0, 0);
    }
    if (s == 8u && (bar & 1u)) sy_now(ch[0], 700, W_SINE, 2300, 20, 0, 0, 0, 0);
    if (!(s & 1u)) {
        char c = CAR_SN[bar * 6u + s / 2u];
        for (k = 0; L[k]; k++)
            if (L[k] == c) {
                sy_now(N[k], 1300, W_SINE, 2460, 8, 150, 0, 0, 0);
                sy_now(N[k] + 12, 500, W_SINE, 600, 4, 190, 0, 24, 0);   /* (the box's glint, an octave over it) */
            }
    }
}
