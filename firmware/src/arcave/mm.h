/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's mystic machines: what a machine that is LOADED (not built into the firmware) is, and what it may use.
 *
 * The Arcave has three ledges. On each stands one of the three machines the firmware carries, or a machine loaded
 * from the site's MYSTIC MACHINES page into that ledge's slot of the machine bank: 40 KiB of the FM-1's data flash,
 * where it runs in place. A loaded machine is one C file compiled on its own (tools/mm_build.py): it calls nothing
 * of the firmware's by name and keeps no variables of its own. Everything comes through the three things each of its
 * functions is handed:
 *     st   its own RAM, as many bytes as its header asks for, all zero when a game starts
 *     c    this frame: the clocks, the keys, knobs and buttons, the game's score and lives, the lights it wants
 *     a    the firmware's functions (drawing, sound, numbers), by pointer
 * The firmware shows the cards before and after a game, the score and the hearts, the tickets, HOME (the machine's
 * own words on how it is played) and REC's way out, as for its own machines; the machine draws its picture and plays
 * its game. In the browser and in the tests the same file is compiled into the game (firmware/machines/, MM_TWINS in
 * ac_slots.h), so a machine is played and tested before it is ever loaded.
 *
 * The API only grows: a machine built for MM_API n runs on every firmware whose MM_API is n or more; new functions
 * go at the END of mm_api_t, new facts at the end of mm_ctx_t, and nothing is taken out or moved. docs/MACHINES.md
 * tells how to write one.
 * Versions (Ben, 2026-11-27: "Machines and instruments going forward should have version numbers"): the header's ver
 * is the machine's own version, a whole number that only goes up. 1 is its first. A new number for any change a player
 * could see, hear or keep (its game, its picture, its sound, its texts, what it keeps in the save); the same number
 * for the same bytes, always (the site tells a slot's file from the catalogue's by number and version). 0 is a file
 * from before the rule: it loads and runs as ever and shows NO VERSION. A game shows the version where the machine is
 * chosen; the site's MACHINES page offers a newer version of what a slot holds as an update. The version never
 * decides whether a file runs: only MM_API does. What a newer version keeps in the save must read what an older one
 * kept (the save keeps it by number, not by version). */
#ifndef MM_H
#define MM_H
#include <stdint.h>

/* MM_API 2 (2026-12-01, docs/MACHINE-MUSIC.md): held notes (a->hold, a->let, a->let_in, a->holding, with a->tone and
 * a->move and the waves MM_FM on), the tune watched (a->tune_env, a->tune_note, a->tune_height, a->tune_stamp,
 * a->tune_pos, a->beat) and touched (a->nudge, a->nudge_level), and three difficulties (MMF_MODES in the header's
 * flags, c->mode). A machine that uses any of these says 2 in its header and runs only on firmware whose MM_API is 2
 * or more; a firmware with MM_API 1 answers "not a machine for this firmware" (ac_slots.h mb_cmd: 4) and the MACHINES
 * page says before sending that it "needs a newer FM-ARCAVE". A machine that says 1 runs as it always did.
 * (A machine's source writes MM_API in its header and so says the newest; one that needs less is built with the
 * number its line of the catalogue gives, tools/mm_build.py: -DMM_API=1u, which is how GLOW CAPS version 2 stays the
 * very bytes it was.) */
/* MM_API 3 (2026-12-03, docs/MACHINES.md "MM_API 3"): what CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM need to leave the
 * firmware's image for the ledges' slots, their deep lessons with them. A machine's HOME can be its own lesson
 * (MMF_TUTOR and h->tutor: the firmware's lesson engine runs it, the same WATCH / YOUR TURN / DONE, the drawn FM-1 with
 * the hands, the FM-1's own small screen, the step's words), more of the firmware's drawing and sound (a->px ...
 * a->touch), and the rest of the firmware by number (a->fw: MMW_...). The three keep their numbers, 0 1 2, and with
 * them everything the save keeps for them (their bests, modes, first-visit marks): by number, built in or loaded. */
#ifndef MM_API
#define MM_API 3u
#endif
/* This file's own revision, raised when it gains something a machine may use, within the same MM_API because older
 * firmware already gives the right answer for it (so a machine using it still runs on every FM-1 out there). It is never
 * in a machine's file and nothing checks it at run time; a machine's source may test it (#if MM_REV >= 2).
 *   1  2026-11-25  the first
 *   2  2026-11-27  the wide picture (docs/WIDE.md): c->mx, the byte that was spare after tsize, says how far the
 *                  picture reaches past the 240 columns at each side (MM_VX0, MM_VX1); a machine that draws its sides
 *                  sets MMF_SIDES in its header's flags (the byte that was spare after per_ticket). A machine without
 *                  it (every one built before) is told 0 and kept to the 240 columns, its sides plain (MMC_BG).
 *   3  2026-12-03  (F1) a machine may claim EDIT (MMF_EDIT) and OCT- / OCT+ (MMF_OCT) in its header's flags. Firmware
 *                  before this reads neither bit: there EDIT still opens UPGRADES and OCT is the machine's alone, as
 *                  always, so a machine that sets them runs everywhere
 *   4  2026-12-04  a machine may say it is a song machine, as CRYSTAL ROAD is (MMF_SONG): the song knobs are then
 *                  handled for it as for CRYSTAL ROAD. Firmware before this does not read the bit: there ALGORITHM
 *                  alone turns the jukebox, in the jukebox's order and with its banner, and during a game too, so a
 *                  machine that uses the knob in its game puts its song back itself (SERPENTINE does) and runs
 *                  everywhere. A machine may draw its own cabinet in the cave (MMF_CAB, MM_CAB, mm_cab_t): without
 *                  the bit, and on a firmware from before this, it stands in the plain cabinet with its sign. And
 *                  it may set the tempo while its game is on (MMW_TEMPO: a number an older firmware answers 0 to,
 *                  and the tempo stays the song's) */
#define MM_REV 4
#define MMF_SIDES 1u                             /* its header's flags: it draws its own sides, MM_VX0(c) .. MM_VX1(c) - 1 */
#define MMF_MODES 2u                             /* (MM_API 2) it has three difficulties, PEBBLE, ROCK and CRYSTAL: its start card
                                                    shows them (KNOB 1 chooses, as on CRYSTAL ROAD), c->mode says which, and the
                                                    firmware keeps a best score for each. Without it: no such line, c->mode 0 */
#define MMF_TUTOR 4u                             /* (MM_API 3) HOME is its own lesson, h->tutor (mm_tutor_t below), in place of
                                                    the help text (which it must still have: the browser's and a page's own) */
#define MMF_CARD 8u                              /* (MM_API 3) it draws and ticks its own start card, card after a game and
                                                    HUD (c->state still says which is up); the firmware does not clear
                                                    its RAM when a game starts (start runs on it as it is), lets PLAY
                                                    start a game only when the last frame said MMW_CARD_OK 1, and the
                                                    machine ends its own game with MMW_OVER_OWN (CRYSTAL ROAD: its song
                                                    picker, bests per song, the demo) */
#define MMF_EDIT 16u                             /* (MM_REV 3) EDIT is the machine's: the firmware does not open UPGRADES on it
                                                    while the machine is up (in the cave and every other machine it still does) */
#define MMF_OCT 32u                              /* (MM_REV 3) OCT- and OCT+ are the machine's own. Without it they are also the
                                                    keys' octave there, as in the cave: what a key sounds through MMW_KEYSOUND
                                                    (and MMW_KBSH) moves with them. The bits reach c->btn either way */
#define MMF_SONG 64u                             /* (MM_REV 4) a song machine, as CRYSTAL ROAD is: it comes up with the jukebox
                                                    on, at its slowest song; on its cards SELECT, PRESETS and ALGORITHM
                                                    all turn the song, slowest first, and the card names it (no NOW
                                                    PLAYING banner); while a game is on the three knobs are the
                                                    machine's own (the jukebox waits) */
#define MMF_CAB 128u                             /* (MM_REV 4) it draws its own cabinet in the cave: its draw is called with
                                                    c->state MM_CAB and, in place of its RAM, an mm_cab_t (where it stands,
                                                    how lit). Only c->ms (the cave's clock), c->col, c->lang and c->tsize
                                                    mean anything then; it may draw and ask a->sin, a->hash, MMW_THEME:
                                                    nothing that sounds, keeps or changes the game. It draws about 22 dots
                                                    either side of x and 64 up from y, and leaves the alpha as it likes */
#define MM_VX0(c) (-(int32_t)(c)->mx)           /* the left edge of the picture (0 with no sides) */
#define MM_VX1(c) (240 + (int32_t)(c)->mx)       /* one past its right edge (240 with no sides) */
#define MM_MAGIC 0x48434D4Du                     /* "MMCH", the first word of a machine */
#define MM_NSLOT 3u                              /* a slot a ledge */
#define MM_SLOT 0xA000u                          /* 40 KiB: ten sectors of the FM-1's data flash */
#define MM_BASE 0x02093000u                      /* where slot 0 is run from on the FM-1 (flash 0x97000); slot i: + i * MM_SLOT */
#define MM_STATE_MAX 4096u                       /* the most RAM a machine may ask for */
#define MM_HEAD 20u                              /* a machine's first bytes are the same on every build: magic, api, state,
                                                    id, ver, size, crc (the CRC-32 of all of it but these last four bytes) */

typedef uint16_t mm_col_t;                       /* a colour of the screen (5-6-5) */
#define MM_RGB(r, g, b) ((mm_col_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
/* c->col[]: the colours of the look the player chose. The five caps are the game's five colours; the four zones are
 * the keyboard's (yellow, white, green, blue: c->zone[key] says which a key wears) */
enum { MMC_BG, MMC_TEXT, MMC_MUTE, MMC_PAD, MMC_PANEL, MMC_RIM, MMC_CAP0, MMC_CAP1, MMC_CAP2, MMC_CAP3, MMC_CAP4,
       MMC_ZONE0, MMC_ZONE1, MMC_ZONE2, MMC_ZONE3, MMC_N };
enum { MM_TITLE, MM_PLAY, MM_OVER, MM_CAB = 8 };  /* c->state: its start card is up, a game, the card after one; (MMF_CAB)
                                                    not a game at all: its cabinet in the cave is wanted */
typedef struct mm_cab {                          /* (MMF_CAB) what draw gets in place of the machine's RAM */
    int32_t x, y;                                /* the floor under its middle, on the screen */
    int32_t lit;                                 /* the cave's light on it, 0..256: the alpha for what is not its own glow */
    int32_t on;                                  /* 1: the cave has its power (it moves and glows); 0: dark, its outline */
} mm_cab_t;
enum { MM_SINE, MM_TRI, MM_SQUARE, MM_SAW };     /* a->sfx's waves */
/* (MM_API 2) more waves, for a->hold only, each with a TONE (a->tone before the hold; mi.h tells each one's): FM, a
 * bent sine, sync, ring, fold, a saw over its sub-octave, console noise, metal, crackle, a plucked string, a reed
 * pipe, a voice (TONE the vowel), five saws */
enum { MM_FM = 6, MM_PD, MM_SYNC, MM_RING, MM_FOLD, MM_SUB, MM_NES, MM_METAL, MM_CRACK, MM_STRING, MM_PIPE, MM_VOICE, MM_SWARM };
/* (MM_API 2) the parts of the jukebox's tune (a->tune_env ...), and the nudges (a->nudge): docs/MACHINE-MUSIC.md */
enum { MMT_KICK, MMT_SNARE, MMT_HAT, MMT_BASS, MMT_ARP, MMT_LEAD, MMT_PAD, MMT_N };
enum { MMN_BASS, MMN_ARP, MMN_DRUMS, MMN_LEAD, MMN_OPEN, MMN_HUSH, MMN_SPARK, MMN_N };
/* a->tune_pos()'s word (0: no jukebox tune is playing) */
#define MMT_STEP(p) ((p) & 15u)                  /* the sixteenth of the bar */
#define MMT_BAR(p) ((p) >> 4 & 15u)              /* the bar of the tune's phrase of sixteen */
#define MMT_CHORD(p) ((p) >> 4 & 3u)             /* which of its four chords */
#define MMT_REST(p) ((p) >> 8 & 1u)              /* its drums are resting */
#define MMT_TRACK(p) ((p) >> 9 & 7u)             /* which tune, 0 YOUR SONG .. 5 */
#define MMT_LIVE(p) ((p) >> 15 & 1u)             /* it is playing */
#define MMT_ROOT(p) ((p) >> 16 & 127u)           /* the chord's root, a MIDI note */
enum { MM_PEBBLE, MM_ROCK, MM_CRYSTAL };         /* c->mode */
enum { MMB_OCT_DN, MMB_OCT_UP, MMB_FX, MMB_SCL, MMB_ENV, MMB_LFO, MMB_EDIT, MMB_GLO, MMB_HOME, MMB_SAVE, MMB_ARP,
       MMB_SEQ, MMB_PLAY, MMB_REC };             /* the buttons' bits (HOME, PLAY, REC and GLO are the firmware's) */
enum { MME_SELECT, MME_ALGORITHM, MME_KNOB1, MME_KNOB2, MME_KNOB3, MME_KNOB4, MME_PRESETS };   /* c->enc[] */
#define MM_NKEY 27                               /* the keys: bit 0 the lowest */

typedef struct mm_ctx {
    uint32_t ms;                                 /* the FM-1's clock, milliseconds */
    int32_t dt;                                  /* milliseconds since the last frame (draw: 0) */
    uint32_t beat_q8;                            /* the jukebox's clock, 256 a beat. It stands still while the game is held
                                                    (HOME's words, REC's question) and goes on from there, still on the beat */
    uint32_t bpm_q8;                             /* its tempo */
    uint32_t keys, kdown, kup;                   /* the keys held, pressed this frame, let go */
    uint32_t btn, bdown;                         /* the buttons */
    int32_t enc[8];                              /* each knob's clicks this frame */
    uint8_t lang, state, tsize, mx;              /* the language (0 English, 1 Deutsch, 2 Dansk, 3 Français, 4 Español,
                                                    5 Türkçe, 6 Nederlands); MM_TITLE..; the text size 0..2;
                                                    mx (read only, MM_REV 2): how far the picture reaches past the 240
                                                    columns at each side, 0..160. Only the browser's BIG SCREEN has sides,
                                                    and only for a machine whose header says MMF_SIDES; an FM-1, and every
                                                    firmware before MM_REV 2 (where this byte was spare and always 0),
                                                    says 0. Draw from MM_VX0(c) to MM_VX1(c) - 1 */
    int32_t score, lives;                        /* the game's: the machine changes them, the firmware shows them */
    uint32_t led_keys, led_glow;                 /* the keys it wants lit and glowing this frame (set in tick) */
    const mm_col_t *col;                         /* MMC_... */
    const uint8_t *zone;                         /* [MM_NKEY] the colour group 0..3 of each key */
    uint8_t *keep;                               /* eight bytes kept with the player's save for this machine */
    /* (MM_API 2: a machine whose header says 1 must not read past here) */
    uint8_t mode, rsv2[3];                       /* MM_PEBBLE, MM_ROCK or MM_CRYSTAL, as chosen on the start card (always
                                                    MM_PEBBLE without MMF_MODES): what each changes is the machine's own */
    /* (MM_API 3: a machine whose header says 2 or less must not read past here) */
    struct mm_lesson *les;                       /* HOME's lesson as the firmware runs it (mm_lesson_t below): read it, and
                                                    while a step is the player's write its prog, goal, idle_max and v[] */
} mm_ctx_t;

typedef struct mm_api {
    uint32_t api;                                /* the firmware's MM_API */
    /* the picture: 240 x 240, x to the right, y down (with MMF_SIDES, x reaches MM_VX0(c) .. MM_VX1(c) - 1: the middle
       240 must be the same whatever c->mx is). alpha: 256 solid, less lets what is under show, for all that follows */
    void (*alpha)(int32_t a256);
    void (*rect)(int32_t x, int32_t y, int32_t w, int32_t h, mm_col_t c);
    void (*box)(int32_t x, int32_t y, int32_t w, int32_t h, mm_col_t c);
    void (*line)(int32_t x0, int32_t y0, int32_t x1, int32_t y1, mm_col_t c);
    void (*disc)(int32_t cx, int32_t cy, int32_t r, mm_col_t c);
    void (*arc)(int32_t cx, int32_t cy, int32_t rx, int32_t ry, int32_t a0, int32_t a1, mm_col_t c, int thick);   /* 65536 a turn */
    void (*poly)(const int32_t *xy, int32_t n, mm_col_t c);
    void (*veil)(mm_col_t c, uint32_t a32);      /* the whole screen toward c, 0..32 */
    int32_t (*text)(int32_t x, int32_t y, const char *s, mm_col_t c, int32_t scale);
    int32_t (*textw)(const char *s, int32_t scale);
    int32_t (*fit)(int32_t cx, int32_t y, int32_t w, const char *s, mm_col_t c, int32_t scale);   /* centred, made smaller to fit w */
    int32_t (*block)(int32_t x, int32_t y, int32_t w, const char *s, mm_col_t c, int32_t scale, int centred);   /* wrapped; its height */
    int32_t (*ts)(int32_t kind, int32_t cap);    /* a scale for the player's text size: kind 1 small print, 2 text, 3 titles */
    void (*rock)(int32_t x, int32_t y, int32_t size, int32_t turn, int32_t eyes);   /* Rock as the player dressed him; size 600 as in the cave, eyes 0..256 */
    /* sound */
    void (*sfx)(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t attack_ms, uint32_t echo);
    int32_t (*key_note)(int32_t key);            /* the note key 0..26 plays in the tune that is on: no key is wrong */
    void (*key_voice)(int32_t key, int32_t note);   /* that note in the voice the key's colour wears */
    void (*ui)(int32_t note);                    /* a small click of a note */
    /* numbers */
    int32_t (*sin)(int32_t a);                   /* 65536 a turn -> -16384..16384 */
    uint32_t (*rnd)(void);
    uint32_t (*hash)(uint32_t x);                /* 0..65535, the same every time for the same x */
    /* the game */
    void (*over)(void);                          /* the game is over: the card, the best score, the tickets */
    void (*say)(const char *s);                  /* a word over the game for a moment */
    void (*keep_changed)(void);                  /* c->keep was written: it goes into the save */
    /* ---- (MM_API 2: a machine whose header says 1 must not call past here) ----
       held notes. hold: a note that rises over attack_ms, falls over decay_ms to sustain (0..255 of vol) and stays
       until it is let go, then fades over release_ms; wave MM_SINE..MM_SAW or MM_FM..MM_SWARM; vol up to 6000. It
       returns a handle, or 0 when nothing sounds (twelve are held at most). let(handle) lets it go now, let_in after
       delay_ms; holding(handle) is 1 while the note is still held. The firmware itself lets go everything a machine
       holds when its game ends, when the game is held (REC's question, HOME's words, the settings) and when the
       machine is left: after any of those every handle is dead (holding 0, let does nothing), so a machine that wants
       a key that is still down to sound again asks holding() and holds anew */
    uint32_t (*hold)(int32_t note, uint32_t wave, uint32_t vol, uint32_t attack_ms, uint32_t decay_ms, uint32_t sustain,
                     uint32_t release_ms, uint32_t echo);
    void (*let)(uint32_t handle);
    void (*let_in)(uint32_t handle, uint32_t delay_ms);
    int32_t (*holding)(uint32_t handle);
    void (*tone)(int32_t t0, int32_t t1, int32_t ms, int32_t ratio16);   /* the next hold's TONE (the waves MM_FM on), 0..255:
                                                    t0 at its start, settling on t1 over ms; ratio16: MM_FM's and MM_RING's
                                                    second pitch in sixteenths of the note's (0: the same) */
    void (*move)(int32_t rate, int32_t del_ms, int32_t vib, int32_t trem, int32_t filt, int32_t pwm);   /* the next hold
                                                    sways: at rate tenths of a hertz, coming in after del_ms, its pitch vib
                                                    cents, its level trem 0..255 (filt: nothing here), a square's width pwm */
    /* the jukebox's tune, watched (read only). part: MMT_... */
    int32_t (*tune_env)(int32_t part, int32_t ticks);   /* 256 the moment the part sounds, falling to 0 over ticks (96 a beat) */
    int32_t (*tune_note)(int32_t part);          /* its note as it last sounded, a MIDI note (the drums: 0) */
    int32_t (*tune_height)(int32_t part);        /* that note's height in the part's own range, 0..256 */
    uint32_t (*tune_stamp)(int32_t part);        /* another number each time the part sounds */
    uint32_t (*tune_pos)(void);                  /* MMT_STEP(p) ...; 0 with no jukebox tune playing */
    int32_t (*beat)(int32_t ticks);              /* the clock's own beat as such an envelope (there whatever plays) */
    /* ... and touched: lean on MMN_... by amount (64 lasts half a bar, 128 a bar, 255 two bars); it fades by itself */
    void (*nudge)(int32_t which, int32_t amount);
    int32_t (*nudge_level)(int32_t which);       /* 0..255 now */
    /* ---- (MM_API 3: a machine whose header says 2 or less must not call past here) the firmware's own drawing, as
       its three machines drew with it */
    void (*px)(int32_t x, int32_t y, mm_col_t c);
    void (*hline)(int32_t x0, int32_t x1, int32_t y, mm_col_t c);   /* x0 .. x1 - 1 */
    void (*circ)(int32_t cx, int32_t cy, int32_t r, mm_col_t c);   /* an outline */
    void (*line2)(int32_t x0, int32_t y0, int32_t x1, int32_t y1, mm_col_t c);   /* two pixels wide */
    void (*ell)(int32_t cx, int32_t cy, int32_t rx, int32_t ry, mm_col_t c, int part);   /* filled (part 1: the top half, 2 the bottom) */
    void (*polyline)(const int32_t *xy, int32_t n, int closed, mm_col_t c);
    void (*textc)(int32_t cx, int32_t y, const char *s, mm_col_t c, int32_t scale);
    void (*textr)(int32_t xr, int32_t y, const char *s, mm_col_t c, int32_t scale);
    void (*clip)(int32_t x0, int32_t y0, int32_t x1, int32_t y1);   /* draw only inside (all of it: MM_VX0(c), 0, MM_VX1(c), 240) */
    void (*rock_as)(int32_t x, int32_t y, int32_t size, int32_t turn, int32_t eyes, mm_col_t body, mm_col_t rim, int has_rim,
                    mm_col_t moss, mm_col_t eye, mm_col_t pupil);   /* a rock dressed otherwise (a customer, a friend) */
    void (*mush)(int32_t x, int32_t y, int32_t s, mm_col_t cap, mm_col_t stem, int32_t glow);   /* a mushroom of the cave */
    void (*say_box)(const char *s, int32_t ym, int32_t a256, uint32_t ms);   /* words from someone off the screen on the left */
    /* sound */
    void (*snd)(int32_t note, uint32_t delay_ms, uint32_t dur_ms, uint32_t wave, uint32_t vol, uint32_t attack_ms, uint32_t echo);
                                                 /* sfx, with every wave of the firmware's (4 noise, 5 a hat ...) */
    void (*chime)(int32_t big);                  /* the chime of a thing done (big: the end of something) */
    /* touch (the browser's): a place of the picture is a key, a button, a knob ... (ac_base.h TCH_AT; on an FM-1 nothing;
       kinds and their arguments: web/emu/touch_places.h, a knob in them as MME_...) */
    void (*touch)(int32_t x, int32_t y, int32_t w, int32_t h, int32_t kind, int32_t arg);
    /* the lesson (scene()): drawn key a (as mm_hand_t's) goes down at ms at of the step's demo, now at u */
    void (*press)(int32_t key, int32_t u, int32_t at);
    /* the rest of the firmware, by number (MMW_...): 0 for a number it does not know */
    intptr_t (*fw)(int32_t what, intptr_t x, intptr_t y);
} mm_api_t;

/* ---- (MM_API 3) a machine's own lesson: HOME in it, as CRYSTAL ROAD's, JUICE WORKS' and NIGHT BLOOM's always were.
 * Steps, each WATCH (its scene plays once, the hands on the drawn FM-1 doing what it says), YOUR TURN (the hands go, the
 * scene answers the real knobs and keys: the machine's live() says how far the step is done, les->prog of les->goal)
 * and DONE (a tick, a chime); a step that only tells (info) is its WATCH alone. PLAY skips a step, HOME returns, REC
 * leaves for the Arcave; at the end a card, ALL DONE. The firmware draws the page: the scene's band at the top (the
 * machine's scene(), clipped to MM_LES_H rows), the FM-1's own small screen inside the drawn FM-1 (the scene again, a
 * third of its size), YOUR TURN and the tick over the scene, a mark a step under it, the step's words under them, the
 * drawn FM-1 with the hands the scene asked for, the foot (HOME / PLAY / REC), and the FM-1's own lights. */
#define MM_LES_H 79                              /* the scene's rows */
#define MM_LES_MAX 8                             /* steps at most */
enum { MML_WATCH, MML_TRY, MML_DONE, MML_END };  /* les->phase */
typedef struct mm_lesson {                       /* (ac_tutor.h's own state: every lesson of the game runs on it) */
    int32_t step, phase, pt, prev, idle, idle_max, seen, started;   /* pt: ms into the phase (prev: the frame before);
                                                    idle_max: left alone so long at YOUR TURN, the step is shown again */
    int32_t prog, goal, meter;                   /* how much of the step is done, of how much (the firmware's meter: 0..256) */
    int32_t ev, evk, kev;                        /* ms since a press the step answered (the machine sets ev 0 and evk, its
                                                    key: the drawn key goes down), ms since a knob turned */
    int32_t v[8];                                /* the step's own numbers */
    uint32_t done;                               /* the steps ticked off, a bit each */
} mm_lesson_t;
#define MM_AT(l, ms) ((l)->prev < (ms) && (l)->pt >= (ms))   /* the demo has just passed ms (a sound, a light) */
enum { MMH_PINCH, MMH_THUMB, MMH_FINGER };       /* a hand on the drawn FM-1 */
typedef struct {
    uint8_t kind, a;                             /* a pinch on knob a (MMK_...), a thumb on key a (0..15 the bottom row's
                                                    white keys, 16..26 the top row's), a finger on button a (the grid's
                                                    0..11: FX .. GLO, HOME .. REC) */
    int8_t side;                                 /* 1: the hand comes from the right, -1 the left (a pinch: from its knob) */
    int32_t f, sl;                               /* how far down 0..256 (a pinch: turning, 0 or 1); how far out to the side */
} mm_hand_t;
enum { MMK_MASTER, MMK_SELECT, MMK_PRESETS, MMK_ALGO, MMK_K1, MMK_K2, MMK_K3, MMK_K4 };   /* the drawn knobs */
typedef struct {                                 /* what scene() says, besides its picture (the firmware clears it first) */
    int32_t u;                                   /* in: ms into the step's demo (at YOUR TURN as it stood), out: the same,
                                                    or changed (the demo's fade-in reads it) */
    int32_t alt;                                 /* in: 1 every other 3.5 s; out: 1 shows the step's second line */
    uint32_t lit;                                /* drawn keys lit, a bit each as mm_hand_t's a */
    int32_t blit, bdown;                         /* a drawn button lit, one going down (-1: none) */
    uint32_t glow;                               /* drawn knobs glowing at YOUR TURN, a bit each (MMK_...) */
    int32_t n;                                   /* hands, up to four */
    mm_hand_t hand[4];
} mm_scene_t;
typedef struct mm_tutor {
    uint8_t n, info, rsv[2];                     /* steps (1..MM_LES_MAX); a bit for each that only tells */
    uint16_t state, rsv2;                        /* the lesson's own RAM, as many bytes after the game's (st + the header's
                                                    state, rounded up to 4): all zero when HOME opens it */
    uint16_t ms[MM_LES_MAX];                     /* each step's demo, ms (0: as long as watch() says) */
    const char *const *words[2 * MM_LES_MAX];    /* step k's line, [2k], and a second taking turns with it, [2k + 1] (0:
                                                    none); each seven texts as help is (0: the English one) */
    /* each is handed ls, the lesson's RAM; any may be 0 but scene */
    void (*open)(void *ls, mm_ctx_t *c, const struct mm_api *a);    /* HOME opened it */
    int (*opening)(void *ls, mm_ctx_t *c, const struct mm_api *a, int32_t dt);   /* a frame, before the steps run (the
                                                    place to set les->idle_max). Not 0: an opening of its own is on, and
                                                    the steps wait (PLAY is the opening's, to skip it) */
    void (*tick)(void *ls, mm_ctx_t *c, const struct mm_api *a, int32_t dt);   /* a frame, after the steps ran: the
                                                    demo's sounds (MM_AT(c->les, ms)) */
    int32_t (*watch)(void *ls, mm_ctx_t *c, const struct mm_api *a);   /* this step's demo, ms, when ms[] says 0 */
    void (*start)(void *ls, mm_ctx_t *c, const struct mm_api *a);   /* a step's YOUR TURN, the first time it comes */
    void (*live)(void *ls, mm_ctx_t *c, const struct mm_api *a, int32_t dt);   /* YOUR TURN (and DONE): the knobs and keys */
    int (*scene)(void *ls, mm_ctx_t *c, const struct mm_api *a, mm_scene_t *s);   /* its picture now; not 0: it drew the whole
                                                    page itself (an opening), the firmware adds only the foot */
    void (*over)(void *ls, mm_ctx_t *c, const struct mm_api *a);    /* drawn last, over the page (a voice off the screen) */
} mm_tutor_t;

/* ---- (MM_API 3) the rest of the firmware, by number: a->fw(what, x, y). A number this firmware does not know
 * answers 0. The numbers are given out in blocks (the frame's 0.., NIGHT BLOOM's 16.., JUICE WORKS' 32.., CRYSTAL ROAD's
 * 64..: docs/MACHINES.md), and a number once given never changes its meaning */
enum {
    MMW_THEME,                                   /* x: a colour of the look the player chose, by its place in ac_art.h's
                                                    look_t (MMC_TH_ below); y 1: the look's fill and dark flags (bit 0, bit 1) */
    MMW_CLOCK,                                   /* the jukebox's own clock, 96 ticks a beat, << 8 (c->beat_q8 is the game's) */
    MMW_NUM,                                     /* the number y as the firmware writes scores, into x (char[12]) */
    MMW_TICKETS,                                 /* x tickets paid out now, in colour y (the card's run of them) */
    MMW_MSG,                                     /* the firmware's own word over the game for a moment: x, a text number
                                                    (MMS_...) */
    MMW_SIDE,                                    /* (the wide picture) where the x-th of the things placed over the widest
                                                    side stands, salt y (MM_VX0 .. 0 or 240 .. MM_VX1) */
    MMW_CLIPSIDE,                                /* draw only into the side that x lies in (x: a column; 120: no clip) */
    MMW_KEYSOUND,                                /* every key just pressed (x: their bits) plays its note (y: an octave up) */
    MMW_WHOOSH,                                  /* a whoosh */
    MMW_TEXT,                                    /* the firmware's text number x in the player's language (MMS_...) */
    MMW_N0
};
/* NIGHT BLOOM's block (stage M2, 2026-12-03): what it took from the firmware itself when it was built in. Any machine
 * may use them */
enum {
    MMW_LEDS = 16,                               /* this frame, the buttons x lit and y breathing (bits as c->btn's, MMB_):
                                                    PLAY, SEQ, LFO and the free ones (HOME, REC, GLO stay the firmware's) */
    MMW_SKY,                                     /* the cave's night sky over the whole picture, in the look's colours */
    MMW_TUNE_AGE,                                /* ticks (96 a beat) since part x of the jukebox's tune last sounded
                                                    (MMT_...; a long time with no tune playing) */
    MMW_SFX_EX,                                  /* a note with more to it: x points to ten int32_t, note, delay_ms, dur_ms,
                                                    wave (every wave of a->snd), vol, attack_ms, echo, detune, pan
                                                    (-100 left .. 100 right), sweep (65536: none; less falls, more rises) */
    MMW_FLASH,                                   /* x 0 or more: the screen flashes for x ms (with a word of MMW_MSG). Any x:
                                                    answers the ms left of a MISS flash (0: none, or another word up) */
    MMW_GAME_MS,                                 /* ms since the start card came up or the game began (the frame's clock,
                                                    which also goes on while the game is held) */
    MMW_HELD,                                    /* ticks (96 a beat) of the jukebox's clock this game was held (HOME's lesson,
                                                    REC's question, the settings): MMW_CLOCK >> 8 less this is the game's
                                                    own clock, tick for tick (c->beat_q8 is rounded to whole beats) */
    MMW_PAGE_MS,                                 /* ms since HOME's page (the lesson) opened: its animations' clock */
    MMW_N16
};
/* JUICE WORKS' block (stage M3, 2026-12-03): what it took from the firmware itself when it was built in. Any machine
 * may use them */
enum {
    MMW_J_FLASH = 32,                            /* ms left of the screen's flash (MMW_FLASH set it), whatever word is up
                                                    since: 0 none */
    MMW_BLOCK_H,                                 /* the height a->block would draw text x at: y = its width | its scale << 16 */
    MMW_N32
};
/* CRYSTAL ROAD's block (stage M4, 2026-12-03): the songs, its bests and its own cards. The songs stay the firmware's: the
 * machine reads the chart the firmware builds of the song it plays, never a copy of it. Any machine may use them */
enum {
    MMW_CARD_OK = 64,                            /* (MMF_CARD) x 1: PLAY may start a game from the card up now; 0: not */
    MMW_OVER_OWN,                                /* (MMF_CARD) the game is over now: x tickets paid out (and the round counted) */
    MMW_GAME_MS_SET,                             /* MMW_GAME_MS becomes x */
    MMW_STATE_SET,                               /* c->state becomes x (MM_TITLE ...), as the firmware keeps it */
    MMW_FLASH_LEFT,                              /* the ms left of the screen's flash (MMW_FLASH) */
    MMW_MODE,                                    /* x 0 or more: the difficulty the player last chose becomes x (kept in
                                                    the save with the next write). Any x: answers it */
    MMW_MODES_OPEN,                              /* x 1: ROCK and CRYSTAL are open from now on. Answers how many are open
                                                    (1 or 3) */
    MMW_ROAD_SAVE,                               /* x 0: the bests in the save (uint16_t, three a song); 1: the crystals won
                                                    (uint8_t, one a song); write them, then a->keep_changed() */
    MMW_SONG_NAME,                               /* the name of the jukebox's song x (0..5) */
    MMW_SONG_BPM,                                /* its tempo */
    MMW_SONG_NEXT,                               /* the song y steps on from song x, past those with nothing in them */
    MMW_TUNE,                                    /* the song the jukebox plays (low byte), and 256 when it plays one */
    MMW_TUNE_SET,                                /* the jukebox plays song x */
    MMW_TAKE_N,                                  /* the notes of the player's own recorded song (song 0) */
    MMW_CHART,                                   /* the firmware builds the chart of song x, its notes in groups of y
                                                    steps: answers how many crystals */
    MMW_CHART_PTR,                               /* the chart: a byte a step (16th) of the song, 0 or a crystal's place
                                                    across the road + 1 (1..16, low notes left); 512 at most */
    MMW_CHART_N,                                 /* its length; y 1: it becomes x */
    MMW_SOLO,                                    /* x 1: the jukebox leaves the melody to the machine; 0: plays it */
    MMW_DEMO,                                    /* x 0 or more: the jukebox plays the melody softly (the card's demo) or not.
                                                    Any x: answers it */
    MMW_STEP0,                                   /* x 0 or more: the song's first step is at the beat x / 4. Any x: answers it */
    MMW_NOTE_AT,                                 /* song x's melody at step y: 0, or its note | part << 8 | 1 << 16 */
    MMW_MEL,                                     /* x points to three int32_t, note, vol (256: full), delay_ms: the
                                                    melody's voice plays it */
    MMW_TAKE_VOICE,                              /* the player's recorded voice plays note x after y ms */
    MMW_KBSH,                                    /* the keys' octave, in semitones */
    MMW_FAR,                                     /* x points to seven int32_t: the far hills of the cave, drawn as the
                                                    firmware's own scenes draw them */
    MMW_CARD_FOOT,                               /* the card's foot, x its size: HOME and REC as every card has them;
                                                    answers the row above them */
    MMW_TCH_COVER,                               /* (touch) what is under the card is not touched */
    MMW_LOCK,                                    /* a padlock at x, y */
    MMW_ROAD_TEXT,                               /* the firmware's text x in the player's language (machines/road.c RT_) */
    MMW_ALPHA,                                   /* the alpha set now, 0..256 */
    MMW_LES_SONG,                                /* x 1: the lesson's own song (FIRST LIGHT) plays; 0: what played before.
                                                    Answers the tempo now, as c->bpm_q8 (Q8 beats a minute) */
    MMW_LES_PLAY,                                /* the lesson's song: x its melody's bits (1 << 8 the first part, 1 << 16
                                                    the second), y 1: the firmware plays the melody itself */
    MMW_LES_STEP0,                               /* as MMW_STEP0, for the lesson's song */
    MMW_LES_PITCH,                               /* the lesson's note x steps up its scale */
    MMW_TEMPO,                                   /* (MM_REV 4) x 400..2400: the tempo becomes x tenths of a beat a minute,
                                                    for as long as this machine is up and the song stays (another song, and
                                                    leaving, put the song's own back); not while another clock leads (LINK).
                                                    Any x: answers the tempo now, in tenths. A firmware from before this: 0 */
    MMW_N64
};
enum { MMC_TH_BG, MMC_TH_GROUND, MMC_TH_RIM, MMC_TH_BANDS, MMC_TH_FAR1 = MMC_TH_BANDS + 5, MMC_TH_FAR2, MMC_TH_FAR_STEM, MMC_TH_ROCK, MMC_TH_ROCK_RIM,
       MMC_TH_EYE, MMC_TH_PUPIL, MMC_TH_MOSS, MMC_TH_TEXT, MMC_TH_CAPS, MMC_TH_STEM = MMC_TH_CAPS + 5, MMC_TH_MOUNT, MMC_TH_MRIM, MMC_TH_PAD, MMC_TH_MUTE,
       MMC_TH_HAT, MMC_TH_HAT_EYE, MMC_TH_HAT_PUPIL, MMC_TH_HAT_RIM, MMC_TH_PANEL, MMC_TH_N };
enum { MMS_MISS, MMS_GAMEOVER, MMS_DELIVER, MMS_PERFECT, MMS_GOOD, MMS_N };   /* MMW_MSG, MMW_TEXT: MISS!, GAME OVER,
                                                    DELIVER THIS ORDER!, PERFECT!, GOOD! */

typedef struct mm_head {
    uint32_t magic;                              /* MM_MAGIC */
    uint16_t api, state;                         /* the MM_API it was built for; the bytes of RAM it wants */
    uint16_t id, ver;                            /* its own number (docs/MACHINES.md keeps the list), its version (1 up; 0: none) */
    uint32_t size, crc;                          /* (tools/mm_build.py and the page fill these in) */
    uint8_t cap, lives, per_ticket, flags;       /* its colour, 0..4 of the five; hearts at the start of a game (0: none
                                                    shown); a ticket for every so many points (and one for playing);
                                                    MMF_... (0 in every machine from before MM_REV 2) */
    const char *name;                            /* in capitals, as over its cabinet (twenty letters at most) */
    const char *const *help;                     /* seven texts, a language each (0: the English one): how it is played */
    const uint8_t *sign;                         /* sixteen rows of sixteen dots, two bytes a row, the left dot the high
                                                    bit: its sign on the cabinet in the cave */
    void (*start)(void *st, mm_ctx_t *c, const mm_api_t *a);   /* a game begins */
    void (*tick)(void *st, mm_ctx_t *c, const mm_api_t *a);    /* a frame of the game */
    void (*draw)(void *st, mm_ctx_t *c, const mm_api_t *a);    /* its picture, under the cards too (c->state) */
#if MM_API >= 3
    const mm_tutor_t *tutor;                     /* (MM_API 3, read only when its header says 3 or more and MMF_TUTOR) its
                                                    lesson, HOME. A machine built for less has no such field: its file is
                                                    the very bytes it was */
#endif
} mm_head_t;

/* the machine's one object: MM_MACHINE(glowcaps) = { MM_MAGIC, MM_API, sizeof(my_state_t), ... }; */
#ifdef MM_MODULE
#define MM_MACHINE(name) __attribute__((section(".mm_head"), used)) const mm_head_t mm_machine_##name
#else
#define MM_MACHINE(name) static const mm_head_t mm_machine_##name
#endif
#endif
