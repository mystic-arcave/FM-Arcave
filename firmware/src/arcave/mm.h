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
#ifndef MM_API
#define MM_API 2u
#endif
/* This file's own revision, raised when it gains something a machine may use, within the same MM_API because older
 * firmware already gives the right answer for it (so a machine using it still runs on every FM-1 out there). It is never
 * in a machine's file and nothing checks it at run time; a machine's source may test it (#if MM_REV >= 2).
 *   1  2026-11-25  the first
 *   2  2026-11-27  the wide picture (docs/WIDE.md): c->mx, the byte that was spare after tsize, says how far the
 *                  picture reaches past the 240 columns at each side (MM_VX0, MM_VX1); a machine that draws its sides
 *                  sets MMF_SIDES in its header's flags (the byte that was spare after per_ticket). A machine without
 *                  it (every one built before) is told 0 and kept to the 240 columns, its sides plain (MMC_BG). */
#define MM_REV 2
#define MMF_SIDES 1u                             /* its header's flags: it draws its own sides, MM_VX0(c) .. MM_VX1(c) - 1 */
#define MMF_MODES 2u                             /* (MM_API 2) it has three difficulties, PEBBLE, ROCK and CRYSTAL: its start card
                                                    shows them (KNOB 1 chooses, as on CRYSTAL ROAD), c->mode says which, and the
                                                    firmware keeps a best score for each. Without it: no such line, c->mode 0 */
#define MM_VX0(c) (-(int32_t)(c)->mx)            /* the left edge of the picture (0 with no sides) */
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
enum { MM_TITLE, MM_PLAY, MM_OVER };             /* c->state: its start card is up, a game, the card after one */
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
} mm_api_t;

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
} mm_head_t;

/* the machine's one object: MM_MACHINE(glowcaps) = { MM_MAGIC, MM_API, sizeof(my_state_t), ... }; */
#ifdef MM_MODULE
#define MM_MACHINE(name) __attribute__((section(".mm_head"), used)) const mm_head_t mm_machine_##name
#else
#define MM_MACHINE(name) static const mm_head_t mm_machine_##name
#endif
#endif
