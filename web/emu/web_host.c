/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE in a browser: a fake FM-1 for WebAssembly, as tests/host.c is one for a computer. The game
 * (firmware/src/arcave/arcave.c) runs unchanged on it. The page's audio worklet asks for sound (web_render);
 * every 44.1 frames of it are a millisecond of the FM-1's time, in which the game's loop runs once.
 * Built by web/emu/build.sh (emcc, no JS glue, no imports). */
#include <stdint.h>
#define EXPORT __attribute__((used, visibility("default")))
#ifndef APP_VER
#define APP_VER "dev"
#endif
enum { BTN_OCT_DOWN = 0, BTN_OCT_UP = 1, BTN_FX = 2, BTN_SEL = 3, BTN_ENV = 4, BTN_LFO = 5, BTN_EDIT = 6,
       BTN_GLO = 7, BTN_HOME = 8, BTN_SAVE = 9, BTN_ARP = 10, BTN_SEQ = 11, BTN_PLAY = 12, BTN_REC = 13 };
enum { ENC_SELECT = 0, ENC_ALGORITHM = 1, ENC_KNOB1 = 2, ENC_KNOB2 = 3, ENC_KNOB3 = 4, ENC_KNOB4 = 5, ENC_PRESETS = 6 };
#define KEY_LED(k) (14u + (k))

static volatile uint32_t fm1_ms;
static int32_t batt_raw = -1;                    /* (no battery in a browser: the game shows none) */
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t w_edges, w_rel, w_note_edges;
static int32_t w_enc[8];
/* what the page holds (the panel, the computer's keys, a linked FM-1) and what fingers on the screen hold (touch.h):
 * the FM-1 is told both together */
static uint32_t w_page_btn, w_page_keys, tc_btn, tc_keys;
static void w_apply(void)
{
    uint32_t b = w_page_btn | tc_btn, k = w_page_keys | tc_keys;
    w_edges |= b & ~fm1_in.buttons; w_rel |= fm1_in.buttons & ~b; fm1_in.buttons = b;
    w_note_edges |= k & ~fm1_in.notes; fm1_in.notes = k;
}
static uint32_t w_led, w_led_keys, w_dim_keys;
static uint32_t fm1_input_edges(uint32_t *released) { uint32_t b = w_edges; *released = w_rel; w_edges = 0; w_rel = 0; return b; }
static uint32_t fm1_input_note_edges(void) { uint32_t b = w_note_edges; w_note_edges = 0; return b; }
static int32_t fm1_enc_take(uint32_t e) { int32_t v = w_enc[e & 7u]; w_enc[e & 7u] = 0; return v; }
static void fm1_led_key(uint32_t id, int on)
{
    if (id < 14u) { if (on) w_led |= 1u << id; else w_led &= ~(1u << id); }
    else if (id < 41u) { if (on) w_led_keys |= 1u << (id - 14u); else w_led_keys &= ~(1u << (id - 14u)); }
}
static uint32_t w_play_led;                     /* PLAY's green LED: 0 dark, 1 lit, 2 breathing */
static void fm1_play_led(uint32_t mode) { w_play_led = mode; }
static uint32_t w_breathe;                      /* breathing buttons, bit = BTN_... */
static void fm1_led_key_breathe(uint32_t id, int on) { if (on) w_breathe |= 1u << id; else w_breathe &= ~(1u << id); }
static uint32_t w_br_t0;                        /* a breath is 2.25 s, as panel.js draws it (from when a light starts) */
static void fm1_breath_sync(void) { w_br_t0 = fm1_ms; }
static uint32_t fm1_breaths(void) { return (fm1_ms - w_br_t0) / 2250u; }
static void fm1_led_key_glow(uint32_t id, int on)
{
    if (id >= 14u && id < 41u) { if (on) w_dim_keys |= 1u << (id - 14u); else w_dim_keys &= ~(1u << (id - 14u)); }
}

/* the screen: RGB565 as the page reads it. The browser build draws the wide picture (docs/WIDE.md, -DAC_MX=160 in
 * build.sh): rows W_FBW long, the FM-1's 240 columns from W_MX; the page is handed the middle 240 + 2 * ac_mx of them */
#ifdef AC_MX
#define W_MX ((uint32_t)AC_MX)
#else
#define W_MX 0u
#endif
#define W_FBW (240u + 2u * W_MX)
static uint16_t w_fb[W_FBW * 240], w_view[W_FBW * 240];
static uint32_t w_draws;
static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < W_FBW && y + j < 240u) { uint16_t c = px[j * w + i]; w_fb[(y + j) * W_FBW + x + i] = (uint16_t)(c >> 8 | c << 8); }
    w_draws++;
}

/* MIDI: in from the page (Web MIDI), out to it */
static uint8_t w_mi[256][3], w_mo[256][3];
static uint32_t w_mi_w, w_mi_r, w_mo_w, w_mo_r;
/* Bluetooth: none in a browser (the page itself speaks to FM-1s: web/link/ble.js) */
enum { BT_OFF, BT_STARTING, BT_ADV, BT_CONN, BT_FAILED, BT_NONE };
static int bt_state(void) { return BT_NONE; }
static void bt_set(int on) { (void)on; }
static const char *bt_name(void) { return ""; }
static uint32_t w_bt_room = 64u;                /* (tests/remote_ble_test.mjs plays a Bluetooth link: its room, set by web_bt_room) */
static uint32_t bt_tx_room(void) { return w_bt_room; }
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (w_mi_r == w_mi_w) return 0;
    *st = w_mi[w_mi_r & 255u][0]; *d1 = w_mi[w_mi_r & 255u][1]; *d2 = w_mi[w_mi_r & 255u][2]; w_mi_r++;
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    w_mo[w_mo_w & 255u][0] = (uint8_t)st; w_mo[w_mo_w & 255u][1] = (uint8_t)d1; w_mo[w_mo_w & 255u][2] = (uint8_t)d2; w_mo_w++;
}

/* the settings: a block the page keeps in the browser's storage; as large as the FM-1's (one 4 KiB sector less its header) */
static uint8_t w_store[4096];
static uint32_t w_store_n, w_store_gen;
static uint8_t w_store_hit;                     /* a save was read: the SAVES page asks (web_about) */
static int settings_load(void *p, uint32_t n)
{
    uint32_t i;
    if (!w_store_n || w_store_n != n) return -1;
    for (i = 0; i < n; i++) ((uint8_t *)p)[i] = w_store[i];
    w_store_hit = 1;
    return 0;
}
/* the FM-1's spare copy of its save (arcave.c, blob 6): here so that the tests see it made and used. The page does not
 * keep it from one visit to the next: a browser's save is not cut short by the power going */
static uint8_t w_spare[4096];
static uint32_t w_spare_n;
static int blob_load(uint32_t b, void *p, uint32_t n)
{
    uint32_t i;
    if (b != 6u || !w_spare_n || w_spare_n != n) return -1;
    for (i = 0; i < n; i++) ((uint8_t *)p)[i] = w_spare[i];
    return 0;
}
static int blob_save(uint32_t b, const void *p, uint32_t n)
{
    uint32_t i;
    if (b != 6u || n > sizeof w_spare) return -1;
    for (i = 0; i < n; i++) w_spare[i] = ((const uint8_t *)p)[i];
    w_spare_n = n;
    return 0;
}
static int settings_save(const void *p, uint32_t n)
{
    uint32_t i;
    if (n > sizeof w_store) return -1;
    for (i = 0; i < n; i++) w_store[i] = ((const uint8_t *)p)[i];
    w_store_n = n; w_store_gen++;
    return 0;
}

/* the machine bank (ac_slots.h; platform.c bank_*): bytes the page keeps with the browser's save and hands over before
 * the game starts (web_bank). Nothing runs from it here: every loadable machine is built in, the bank says which */
static uint8_t w_bank[7u * 0xA000u];
static uint32_t w_bank_gen;
static const uint8_t *bank_at(uint32_t off) { return off < sizeof w_bank ? w_bank + off : 0; }
static int bank_erase(uint32_t off)
{
    uint32_t i;
    if (off >= sizeof w_bank || (off & 0xFFFu)) return -1;
    for (i = 0; i < 0x1000u; i++) w_bank[off + i] = 0xFF;
    w_bank_gen++;
    return 0;
}
static int bank_write(uint32_t off, const void *p, uint32_t n)
{
    uint32_t i;
    if (off > sizeof w_bank || n > sizeof w_bank - off) return -1;
    for (i = 0; i < n; i++) w_bank[off + i] &= ((const uint8_t *)p)[i];
    w_bank_gen++;
    return 0;
}
static int bank_runs(void) { return 1; }
static void bank_mark(int in) { (void)in; }
/* the language place (platform.c lang_*; arcave/ac_lang.h): the browser game has every pack built in, so nothing is
 * sent here by a page; it is here so that the tests can send one, with the built-in ones left out (web_lang_builtin) */
static uint8_t w_lang[6u * 0x1000u];
static uint8_t w_lang_up;
static const uint8_t *lang_at(uint32_t off)
{
    uint32_t i;
    if (!w_lang_up) { for (i = 0; i < sizeof w_lang; i++) w_lang[i] = 0xFF; w_lang_up = 1; }
    return off < sizeof w_lang ? w_lang + off : 0;
}
static int lang_erase(uint32_t off)
{
    uint32_t i;
    if (!lang_at(0) || off >= sizeof w_lang || (off & 0xFFFu)) return -1;
    for (i = 0; i < 0x1000u; i++) w_lang[off + i] = 0xFF;
    return 0;
}
/* the Mystic Arcave profile's place (platform.c prof_*; mystic_profile.h): bytes the page keeps with the browser's save
 * (web_prof, handed over before the game starts), as flash: erased to 0xFF, a write only clears bits. With PLAY WITH
 * MY FM-1 the page puts the FM-1's records here instead, and the browser's own are left where the page keeps them.
 * (tests) web_prof_cut(n): the power goes after n more bytes are written: every write after it fails, as if the FM-1
 * had been switched off in the middle (the tests then start the build again from what was left) */
static uint8_t w_prof[3u * 0x1000u];
static uint32_t w_prof_gen, w_prof_up;
static int32_t w_prof_cut = -1;
static const uint8_t *prof_at(uint32_t off)
{
    uint32_t i;
    if (!w_prof_up) { for (i = 0; i < sizeof w_prof; i++) w_prof[i] = 0xFF; w_prof_up = 1; }
    return off < sizeof w_prof ? w_prof + off : 0;
}
static int prof_erase(uint32_t off)
{
    uint32_t i;
    if (!prof_at(0) || off >= sizeof w_prof || (off & 0xFFFu) || w_prof_cut == 0) return -1;
    for (i = 0; i < 0x1000u; i++) w_prof[off + i] = 0xFF;
    w_prof_gen++;
    return 0;
}
static int prof_write(uint32_t off, const void *p, uint32_t n)
{
    uint32_t i;
    if (!prof_at(0) || off > sizeof w_prof || n > sizeof w_prof - off) return -1;
    for (i = 0; i < n; i++) {
        if (w_prof_cut == 0) { w_prof_gen++; return -1; }
        if (w_prof_cut > 0) w_prof_cut--;
        w_prof[off + i] &= ((const uint8_t *)p)[i];
    }
    w_prof_gen++;
    return 0;
}
static int lang_write(uint32_t off, const void *p, uint32_t n)
{
    uint32_t i;
    if (!lang_at(0) || off > sizeof w_lang || n > sizeof w_lang - off) return -1;
    for (i = 0; i < n; i++) w_lang[off + i] &= ((const uint8_t *)p)[i];
    return 0;
}

/* touch on the drawn screen: the places each screen names as it draws (TP_AT, touch_places.h) before the game, what a
 * finger does on them (touch.h) after it. Neither is in the FM-1's own build: there TP_AT is nothing */
#include "touch_places.h"
static int tch_held(void);                       /* (HATS ON, ac_idle.h: a finger on the drawn screen is input too) */
#define IDL_TOUCH tch_held()
#include "../../firmware/src/arcave/arcave.c"
#include "touch.h"
static int tch_held(void) { int i; for (i = 0; i < TCH_NF; i++) if (tch_f[i].on) return 1; return 0; }

static int32_t w_blk[2 * 256];
static float w_l[1024], w_r[1024];
static uint32_t w_have, w_pos, w_owed;

EXPORT void web_boot(void) { fm1_ms = 1; arcave_frame(); }
/* (tests) copies of the build run in lockstep from one seed draw the same numbers where people never would: each is
   stirred apart first */
EXPORT void web_seed(uint32_t s) { ac_rng_s = ac_rng_s * 2654435761u + s * 40503u + 1u; if (!ac_rng_s) ac_rng_s = 1u; }
#ifdef AC_TEST_DUO
EXPORT const char *web_duo_hint(void) { return du_hint(); }   /* (the local test build: what the CPU friend says) */
#endif
EXPORT float *web_out_l(void) { return w_l; }
EXPORT float *web_out_r(void) { return w_r; }
/* n frames (at most 1024) of sound, and the FM-1's time that goes with them */
EXPORT void web_render(uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n && i < 1024u; i++) {
        if (w_pos >= w_have) {
            uint32_t k;
            for (k = 0; k < 512u; k++) w_blk[k] = 0;
            arcave_audio(w_blk, 256);
            w_have = 256; w_pos = 0;
        }
        w_l[i] = (float)(w_blk[2u * w_pos] > 32767 ? 32767 : w_blk[2u * w_pos] < -32767 ? -32767 : w_blk[2u * w_pos]) / 32768.0f;
        w_r[i] = (float)(w_blk[2u * w_pos + 1u] > 32767 ? 32767 : w_blk[2u * w_pos + 1u] < -32767 ? -32767 : w_blk[2u * w_pos + 1u]) / 32768.0f;
        w_pos++;
        w_owed += 10u;
        if (w_owed >= 441u) {
            uint32_t was = ac_last_ms;
            w_owed -= 441u; fm1_ms++; arcave_poll();
            if (!ac_started || fm1_ms - ac_last_ms >= 40u) tc_preframe();   /* (a frame is due: what fingers turned, in it) */
            arcave_frame();
            if (ac_last_ms != was) tch_swap();    /* (a picture was drawn: its places are the ones a finger finds) */
        }
    }
}
/* the picture as the page shows it: web_screen_w() columns (240 + 2 * the margin) by 240, a copy made by web_screen */
EXPORT uint32_t web_screen_w(void) { return 240u + 2u * (uint32_t)ac_mx; }
EXPORT uint16_t *web_screen(void)
{
    uint32_t w = web_screen_w(), x0 = W_MX - (uint32_t)ac_mx, y, x;
    if (w == W_FBW) return w_fb;
    for (y = 0; y < 240u; y++) for (x = 0; x < w; x++) w_view[y * w + x] = w_fb[y * W_FBW + x0 + x];
    return w_view;
}
/* the wide picture: a margin of m columns at each side (0..160; BIG SCREEN works it out from the room it has, 0
 * elsewhere). Only what is drawn changes (docs/WIDE.md, rule 2); the next picture is drawn whole */
EXPORT void web_wide(int32_t m)
{
#if AC_MX
    ac_wide(m);
#else
    (void)m;
#endif
}
EXPORT uint32_t web_screen_draws(void) { return w_draws; }
EXPORT void web_buttons(uint32_t mask) { w_page_btn = mask; w_apply(); }
EXPORT void web_keys(uint32_t mask) { w_page_keys = mask; w_apply(); }
EXPORT void web_enc(uint32_t e, int32_t n) { w_enc[e & 7u] += n; }
/* BIG SCREEN on or off: the text one size smaller while it is on (ac_base.h, tsize_down) */
EXPORT void web_big(uint32_t on) { tsize_down = on ? 1u : 0u; fb_all = 1; }
EXPORT void web_bt_room(uint32_t n) { w_bt_room = n; }
EXPORT void web_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    w_mi[w_mi_w & 255u][0] = (uint8_t)st; w_mi[w_mi_w & 255u][1] = (uint8_t)d1; w_mi[w_mi_w & 255u][2] = (uint8_t)d2; w_mi_w++;
}
EXPORT int32_t web_midi_out(void)               /* the next message out: st | d1 << 8 | d2 << 16, or -1 */
{
    int32_t v;
    if (w_mo_r == w_mo_w) return -1;
    v = w_mo[w_mo_r & 255u][0] | w_mo[w_mo_r & 255u][1] << 8 | w_mo[w_mo_r & 255u][2] << 16; w_mo_r++;
    return v;
}
EXPORT uint32_t web_lit_buttons(void) { return w_led | (w_play_led == 1u ? 1u << 14 : 0u) | (w_play_led == 2u ? 1u << 15 : 0u); }   /* bit 14: PLAY green; 15: it breathes */
EXPORT uint32_t web_lit_keys(void) { return w_led_keys; }
EXPORT uint32_t web_breath_buttons(void) { return w_breathe; }
EXPORT uint32_t web_dim_keys(void) { return w_dim_keys; }
EXPORT uint8_t *web_store(void) { return w_store; }
EXPORT uint32_t web_store_len(void) { return w_store_n; }
EXPORT void web_store_set(uint32_t n) { w_store_n = n <= sizeof w_store ? n : 0; }
EXPORT uint32_t web_store_gen(void) { return w_store_gen; }
EXPORT uint32_t web_clock_q8(void) { return tr_now_q8(); }
EXPORT uint32_t web_bpm_q8(void) { return tr_bpm_q8; }
/* UNDERSONG (ac_duo.h), for the tests and the page: its state, seat << 4, a friend there << 5, the game << 8, chapters
 * cleared << 12, result written << 16, stars << 17; and the score as this FM-1 has it */
EXPORT uint32_t web_duo(void) { return du.state | (uint32_t)(du.seat & 3u) << 4 | (uint32_t)(du_peer() ? 1 : 0) << 6 | (uint32_t)du.mission << 8 | (uint32_t)duo_prog << 12 | (uint32_t)du.latched << 16 | (uint32_t)du.stars << 17 | (uint32_t)du.np << 20; }
EXPORT int32_t web_duo_score(int who) { du_score(); return who < 0 ? du.score : du.sc[who & 3]; }
EXPORT uint32_t web_tick(void) { return tr_tick; }
/* the music room with friends (ac_roomnet.h), for the tests: seat, how many << 3, tuning << 6, the station sat on << 8,
 * what is open << 12 (255: Rock loose), a friend's room << 20, the room's number << 21; a sum of everything that is the
 * same on every FM-1 (the shared bytes, and the loop whatever its order); one of those bytes */
EXPORT uint32_t web_room(void) { return rn.seat | (uint32_t)rn.np << 3 | (uint32_t)rn.tuning << 6 | (uint32_t)rn.st << 8 | (uint32_t)rm.focus << 12 | (uint32_t)rn.guest << 20 | (uint32_t)rn.tag << 21 | (uint32_t)rn.vw << 28; }
static uint8_t web_hat;                          /* (tests: 1, the Hat comes by himself on web_to_room as for a player new to the room) */
EXPORT void web_room_hat(uint32_t on) { web_hat = (uint8_t)on; }
EXPORT void web_to_room(void) { if (scene != SC_ROOM) { to_cave(0); story = 4; scene = SC_ROOM; room_enter(); if (!web_hat) room_seen |= RSEEN_HAT; } }   /* (tests: straight into the music room;
                                                    the Hat already met unless web_room_hat(1), as the host's tests without ROOMHAT) */
EXPORT void web_room_rev(uint32_t r) { rn_rev = (uint8_t)r; }
EXPORT void web_launcher_off(void) { lch.off = 1; }   /* (tests: THE LAUNCHER off; the room as when playing together) */
EXPORT uint32_t web_room_sum(void)
{
    uint32_t h = 2166136261u, l = 0;
    int i;
    for (i = 0; i < RN_N; i++) h = (h ^ *rn_byte(i)) * 16777619u;
    (void)l;                                     /* (THE LAUNCHER's slots are each FM-1's own: not in the sum) */
    return h;
}
EXPORT uint32_t web_room_byte(uint32_t i) { return i < (uint32_t)RN_N ? *rn_byte((int)i) : i == 9000u ? (uint32_t)lx_used() : i == 9001u ? (uint32_t)RI_REP : i == 9002u ? (uint32_t)RN_N : 0u; }
/* the remote (ac_remote.h): the size of this build's save, which the page compares with an FM-1's; and whether this
 * build is itself playing an FM-1's part (the tests) */
_Static_assert(sizeof svr <= sizeof w_store, "the game's save outgrew the page's store: raise w_store");
EXPORT uint32_t web_save_size(void) { return sizeof svr; }
EXPORT uint32_t web_save_part(uint32_t i)   /* (tests: where the ledges' slots, the room's places', the room, the profile's mirror are in the
                                                 save; the room's loop_n, loop, inst; a room instrument's size) */
{
    return i == 0u ? (uint32_t)__builtin_offsetof(__typeof__(svr), mach) : i == 1u ? (uint32_t)__builtin_offsetof(__typeof__(svr), ins)
         : i == 2u ? (uint32_t)__builtin_offsetof(__typeof__(svr), room) : i == 3u ? (uint32_t)__builtin_offsetof(__typeof__(svr), prof)
         : i == 4u ? (uint32_t)__builtin_offsetof(room_save_t, loop_n) : i == 5u ? (uint32_t)__builtin_offsetof(room_save_t, loop)
         : i == 6u ? (uint32_t)__builtin_offsetof(room_save_t, inst) : i == 7u ? (uint32_t)sizeof(rinst_t)
         : i == 8u ? (uint32_t)__builtin_offsetof(room_save_t, strip) : i == 9u ? (uint32_t)__builtin_offsetof(rinst_t, oct)
         : i == 10u ? (uint32_t)__builtin_offsetof(room_save_t, mixer) : i == 11u ? (uint32_t)__builtin_offsetof(__typeof__(svr), tq)
         : i == 12u ? (uint32_t)__builtin_offsetof(__typeof__(svr), mo) : i == 13u ? (uint32_t)__builtin_offsetof(save_t, gh_flags) : 0u;   /* (10, 11: 2026-12-01) */
                                                 /* (12: the machines' modes, mode_save_t; 13: gh_flags, bit 0 ROCK and CRYSTAL open) */
}
/* the game saved now, not in a second and a half (or, for the time played, a quarter of an hour): the page asks before
 * letting an FM-1 go, so what was just played is in the save the FM-1 keeps */
EXPORT void web_save_now(void) { save_dirty = 0; save_now(); }
/* what the save this build started from holds, for the SAVES page (web/emu/saves.js): 0 one was read at all, 1 the
 * seconds played, 2 the tickets, 3 CRYSTAL ROAD's crystals, 4 UNDERSONG's chapters, 5 it was the spare that was read,
 * 16.. the rock's name */
EXPORT uint32_t web_about(uint32_t i)
{
    uint32_t k, n = 0;
    if (i == 0u) return w_store_hit | save_spared;
    if (i == 1u) return play_s;
    if (i == 2u) return pf.tickets;
    if (i == 3u) { for (k = 0; k < JUKE_N; k++) n += (gh_gem[k] & 3u) + (gh_gem[k] >> 2 & 3u) + (gh_gem[k] >> 4 & 3u); return n; }
    if (i == 4u) return duo_prog;
    if (i == 5u) return save_spared;
    if (i >= 16u && i < 16u + PF_NAME_MAX) return (pf.flags & PF_NAMED) ? (uint8_t)pf.name[i - 16u] : 0u;
    return 0;
}
/* the machine bank: its bytes, their length, how often it was written (the page keeps it when that changes); a
 * ledge's slot (ms.slot | the bank slot's state << 8 | the machine's number << 16); the machines' frame (which
 * machine | its state << 4 | in a machine << 8 | the slot being played << 12); a command for the bank as the page's
 * link would give it, done at once (the MYSTIC MACHINES page, for the browser's own game: it empties a slot with
 * 16 + slot, writes the machine into web_bank() itself, then 32 + slot has it checked); straight up to a ledge */
/* the rock of the save and the place this build started from, as the game draws it (the SAVES page's picture: the page
 * keeps no drawing of its own): drawn into the game's picture, which is returned (240 x 240, RGB565, on magenta 0xF81F:
 * the background, which the page leaves see-through); what it wears on each of its own four shelves (0 stone, 1 hat, 2 face, 3 trail), by name in English;
 */
EXPORT const col_t *web_rock_picture(void)
{
    gclip_y0 = 0; gclip_y1 = AC_H; galpha(256);
    gclear(0xF81Fu);                             /* (a key colour the game never draws with: the page makes it see-through) */
    deco_rock(120, 140, 1500, 0, 256, pf.eq, 1000u);
#if AC_MX
    {   /* (the wide build: the stage's 240 columns, as the page wants them) */
        static col_t rp[240 * 240];
        uint32_t y, x;
        for (y = 0; y < 240u; y++) for (x = 0; x < 240u; x++) rp[y * 240u + x] = *FBP((int32_t)x, (int32_t)y);
        fb_all = 1;                              /* (and the game's own picture is sent whole again next time) */
        return rp;
    }
#else
    return fb_px;
#endif
}
EXPORT const char *web_rock_worn(uint32_t i) { return i < PC_ROCK_N ? pf_item((int)i, pf.eq[i])->name : ""; }
EXPORT uint8_t *web_bank(void) { return w_bank; }
EXPORT uint32_t web_bank_len(void) { return sizeof w_bank; }
EXPORT uint32_t web_bank_gen(void) { return w_bank_gen; }
EXPORT uint8_t *web_bank_info(void) { mb_info(); return mb_infob; }   /* (the bank's state, as the link tells it: 16 + 32 a slot) */
/* a place of the music room: is_.slot | its bank slot's state << 8 | its instrument's number << 16 | the loaded one stands there << 31 */
EXPORT uint32_t web_place(uint32_t j) { return j < MI_NSLOT ? is_.slot[j] | (uint32_t)mb.st[MM_NSLOT + j] << 8 | (uint32_t)mb.id[MM_NSLOT + j] << 16 | (uint32_t)mi_on((int)j) << 31 : 0u; }
/* (tests) the room: instrument j opened as its button does; a part's kind | size << 8 | note << 16 | quality << 24; its loop's hits */
EXPORT void web_room_open(uint32_t j) { if (scene == SC_ROOM && j <= RI_MIX) { rm.focus = (uint8_t)j; fw.on = 0; rh.zoom = 0; rh.closing = 0; if (j < RI_N) room_seen |= (uint8_t)(1u << j); } }   /* (RI_MIX: the pool) */
EXPORT uint32_t web_room_part(uint32_t j, uint32_t s) { const rpart_t *q = &ri[j & 3u].p[s & 15u]; return q->what | (uint32_t)q->size << 8 | (uint32_t)q->note << 16 | (uint32_t)q->qual << 24; }
EXPORT uint32_t web_room_loop(uint32_t j) { uint32_t n = 0, i; for (i = 0; i < 4u; i++) if (lx_type((int)((j & 3u) * 4u + i)) == LT_SLAB) n += (uint32_t)lx_n((int)((j & 3u) * 4u + i)); return n; }   /* (THE LAUNCHER: its slabs' hits) */
EXPORT uint32_t web_room_k(uint32_t j, uint32_t i) { return ri[j & 3u].k[i & 3u] | (uint32_t)ri[j & 3u].algo << 8 | (uint32_t)RD[j & 3u]->nkind << 16 | (uint32_t)rm.pulse[j & 3u] << 24; }
EXPORT uint32_t web_ledge(uint32_t i) { return i < MM_NSLOT ? ms.slot[i] | (uint32_t)mb.st[i] << 8 | (uint32_t)mb.id[i] << 16 : 0u; }
static uint32_t web_mach_no(void)     /* the machine's number, a twin (NIGHT BLOOM, JUICE WORKS, CRYSTAL ROAD since M2, M3, M4) by its own */
{
    return mc.which == MACH_MM && mm_cur() == &mm_machine_bloom ? 2u : mc.which == MACH_MM && mm_cur() == &mm_machine_juice ? 1u
         : mc.which == MACH_MM && mm_cur() == &mm_machine_road ? 0u : mc.which;
}
EXPORT uint32_t web_mach(void) { return web_mach_no() | (uint32_t)mc.state << 4 | (uint32_t)(scene == SC_MACH) << 8 | (uint32_t)mb.cur << 12 | (uint32_t)mb.help << 16; }
EXPORT int32_t web_mach_score(void) { return mc.score; }
/* (tests/modes_test.mjs) the modes: the one on the screen, how many are open, the two kept for JUICE WORKS and NIGHT
   BLOOM, the three kept for the ledges' loaded machines; the best of the machine on the screen in mode m */
EXPORT uint32_t web_modes(void) { return mc.mode | (uint32_t)gh_open() << 4 | (uint32_t)mo.mode[0] << 8 | (uint32_t)mo.mode[1] << 12 | (uint32_t)mo.mmode[0] << 16 | (uint32_t)mo.mmode[1] << 20 | (uint32_t)mo.mmode[2] << 24 | (uint32_t)mach_modes() << 28; }
EXPORT uint32_t web_mode_best(uint32_t m) { return m < 3u ? mach_best((int)m) : 0u; }
EXPORT int32_t web_bank_cmd(uint32_t v)
{
    int r = mb_cmd(v);
    while (r < 0 && mbw.ask) { mb_poll(); if (!mbw.ask) r = 0; }
    return r;
}
EXPORT void web_to_cave(void) { if (scene != SC_CAVE) { if (scene == SC_ROOM) room_leave(); to_cave(0); story = 4; } }   /* (tests: into the cave, the jukebox mended) */
EXPORT void web_dj_due(void) { dj.flags = DJF_UNLOCKED; dj.have = 0; dj_cut_reset(); }   /* (tests: DOUBLE JUMP unlocked, its cutscene due) */
EXPORT void web_to_ledge(uint32_t i) { if (i < MM_NSLOT) { to_cave(0); story = 4; scene = SC_MACH; ledge_go((int)i); } }
/* the languages (ac_lang.h): the place's bytes; before web_boot, 0 leaves the built-in packs out (the tests: an FM-1
 * with only English and what is sent to it); the language shown | the one wanted << 8 | the languages here << 16; a
 * numbered text as it is shown now; a language chosen as the settings' line does it (+1 / -1: the place in the list,
 * or -1: the languages card); the card up */
EXPORT uint8_t *web_lang(void) { return w_lang; }
EXPORT uint32_t web_lang_len(void) { return sizeof w_lang; }
EXPORT void web_lang_builtin(uint32_t on) { lp_nobuiltin = !on; }
EXPORT uint32_t web_lang_now(void) { uint8_t l[16]; return lang | (uint32_t)lang_want << 8 | lp_list(l) << 16; }
EXPORT const char *web_tr(uint32_t id) { return id < T_N ? TR(id) : ""; }
EXPORT int32_t web_lang_step(int32_t d) { int k = lang_step(d); if (k >= 0) save_soon(); return k; }
EXPORT uint32_t web_lang_card(void) { return lp_card_on | (uint32_t)lp_card_want << 8; }
/* (tests) the FM-1's screen while a page has it (ac_remote.h fmr_shows): FMS_* | LOADED's FMS_* << 8 | linked << 16 */
EXPORT uint32_t web_fmr_shows(void) { uint32_t d; uint32_t s = fmr_shows(&d); return s | d << 8 | (uint32_t)fmr.on << 16; }
EXPORT uint8_t *web_spare(void) { return w_spare; }
EXPORT uint32_t web_spare_len(void) { return w_spare_n; }
EXPORT void web_spare_set(uint32_t n) { w_spare_n = n <= sizeof w_spare ? n : 0; }
/* the Mystic Arcave profile's place (ac_profrec.h): its bytes as the page keeps them (handed over before web_boot, and
 * kept again whenever web_prof_gen changes); a piece put into it as the FM-1 takes one from the link (web_piece: where
 * the page writes it; kind 65 the profile's body, 66 / 67 song 1 / 2; the answer as CC 79's: 1 kept, 2 too long, 3
 * damaged, 4 not this game's to write); its records, as the link sends them (what: 0 the profile's, 1 the songs', 2-4
 * a sector as it is); (tests) its state: 0 a guest (a newer format there), 1 not this game's to write (a section it
 * must understand), 2 things from other games, 3 the live profile's generation, 4 the song playing + 1, 5 the songs
 * still to move, 6 the live songs' generation (0: none), 7 what it said at the start (a text + 1; 0 nothing); the MUSIC
 * ROOM SONG through the room's instruments: 8 its hits given out, 9 its parts whose loaded instrument is missing, 10 on */
EXPORT uint8_t *web_prof(void) { (void)prof_at(0); return w_prof; }
EXPORT uint32_t web_prof_len(void) { return sizeof w_prof; }
EXPORT uint32_t web_prof_gen(void) { return w_prof_gen; }
EXPORT void web_prof_cut(int32_t n) { w_prof_cut = n; }
EXPORT uint8_t *web_piece(void) { return fmr_rxb; }
EXPORT int32_t web_prof_piece(uint32_t kind, uint32_t n) { return n <= FMR_BUF ? pr_piece(kind, fmr_rxb, n) : 2; }
/* (F8 stage 8) a shared song heard on its own page (web/site/song/): YOUR SONG, put in with web_prof_piece(66, n), played
 * alone, without the game around it: web_song_play starts it (and says how long one time round is, in ms; 0: no song it
 * plays), web_song_render(n) makes n frames of its sound into web_out_l / web_out_r, the song's ticks going on in them */
EXPORT uint32_t web_song_play(void)
{
    uint32_t ticks;
    if (!ps_start(0)) return 0;
    mus_set(MUS_SONG, 0);
    if (ps_adv) { take_bus(0); av_bus(1); ticks = (uint32_t)av.nb * av_bt(); }
    else { av_bus(0); take_bus(1); ticks = ps_len; }
    return ticks * 60000u / (uint32_t)imax(1, (int32_t)((tr_bpm_q8 * TICKS_BEAT) >> 8));
}
EXPORT void web_song_render(uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n && i < 1024u; i++) {
        if (w_pos >= w_have) {
            uint32_t k;
            for (k = 0; k < 512u; k++) w_blk[k] = 0;
            arcave_audio(w_blk, 256);
            w_have = 256; w_pos = 0;
        }
        w_l[i] = (float)(w_blk[2u * w_pos] > 32767 ? 32767 : w_blk[2u * w_pos] < -32767 ? -32767 : w_blk[2u * w_pos]) / 32768.0f;
        w_r[i] = (float)(w_blk[2u * w_pos + 1u] > 32767 ? 32767 : w_blk[2u * w_pos + 1u] < -32767 ? -32767 : w_blk[2u * w_pos + 1u]) / 32768.0f;
        w_pos++;
        w_owed += 10u;
        if (w_owed >= 441u) { w_owed -= 441u; fm1_ms++; }
    }
}
EXPORT uint32_t web_prof_rec_len(uint32_t what) { const uint8_t *p; return pr_rec(what, &p); }
EXPORT const uint8_t *web_prof_rec_at(uint32_t what) { const uint8_t *p; (void)pr_rec(what, &p); return p; }
EXPORT uint32_t web_prof_about(uint32_t i)
{
    mp_scan();
    return i == 0u ? pr.guest : i == 1u ? mp.hold : i == 2u ? pr.other : i == 3u ? pr_live_gen() : i == 4u ? ps_which
         : i == 5u ? pr.move : i == 6u ? (mp.songs >= 0 ? mp.s[mp.songs].gen : 0u) : i == 7u ? (uint32_t)(pr_said + 1)
         : i == 8u ? pz_hits : i == 9u ? pz_stand : i == 10u ? pz_on : i == 11u ? (uint32_t)pr_claimed() : i == 12u ? take_n : i == 13u ? take_bpm : i == 14u ? (uint32_t)mus_mode | (uint32_t)juke_track << 8
         : i == 15u ? (uint32_t)(banner.on && banner.c[0]) : i == 16u ? av_heard : i == 17u ? (uint32_t)ps_adv | (uint32_t)av_on << 1 : 0u;   /* (15, F8 stage 0: NOW PLAYING says MADE WITH A NEWER FM-ARCAVE) */
}
/* THE RING (ac_fmv.h): the game here tells the FM-1 it is played with what to show. web_fmv(1): one that reads it is
 * linked (0: no longer); web_fmv_out: the next message for it, CC << 8 | value, or -1; web_fmv_shows (tests, the FM-1's
 * part): marks alive | its words' length << 8 | their kind << 16 | the place << 20 | the clock heard << 24;
 * web_fmv_words: the words up; web_fmv_mark(i): mark i, kind | v << 4 | loud << 12 | held << 14 | its angle << 16 */
EXPORT void web_fmv(uint32_t on) { fmv_tell(on); }
EXPORT int32_t web_fmv_out(void) { return fmv_out(); }
EXPORT uint32_t web_fmv_shows(void)
{
    uint32_t i, n = 0;
#ifdef FMV_WAVES
    for (i = 0; i < FMW_NL; i++) n += fv.ln[i].n;  /* (THE WAVES: the lifts of every line) */
#else
    for (i = 0; i < FMV_NMARK; i++) n += fv.m[i].kind != FMK_NONE;
#endif
    if (n > 255u) n = 255u;
    return n | (uint32_t)fv.wn << 8 | (uint32_t)fv.w_kind << 16 | (uint32_t)(fv.place & 15u) << 20 | (uint32_t)fv.clock << 24;
}
EXPORT const char *web_fmv_words(void) { return fv.w; }
#ifdef FMV_WAVES
/* THE WAVES (FMV_WAVES): web_fmv_look 1; web_fmv_line(a, k): the line a eighths old (0: the newest), its lift k:
 * x / 4 | h << 8 | white << 16, or 0; k 255: how many lifts | drum << 8 | beat << 16; 0xFFFFFFFF: no such line */
EXPORT uint32_t web_fmv_look(void) { return 1; }
EXPORT uint32_t web_fmv_line(uint32_t a, uint32_t k)
{
    const fmw_line_t *l = &fv.ln[(uint16_t)(fv.e8 - a) % FMW_NL];
    if (a >= FMW_NL || l->e != (uint16_t)(fv.e8 - a)) return 0xFFFFFFFFu;
    if (k == 255u) return l->n | (uint32_t)l->drum << 8 | (uint32_t)l->beat << 16;
    return k < l->n ? l->b[k].x | (uint32_t)l->b[k].h << 8 | (uint32_t)l->b[k].white << 16 : 0u;
}
#else
EXPORT uint32_t web_fmv_look(void) { return 0; }
EXPORT uint32_t web_fmv_mark(uint32_t i) { const fmv_mark_t *m = &fv.m[i % FMV_NMARK]; return m->kind | (uint32_t)m->v << 4 | (uint32_t)m->loud << 12 | (uint32_t)m->held << 14 | (uint32_t)m->ang << 16; }
#endif
EXPORT uint32_t web_fmv_clock(void) { return fv.ph >> 8 | (uint32_t)fv.bpm << 16; }
/* (tests) a save coming in: how many of its CC 76 are read | 1 << 16 while it comes | 1 << 17 a message held by fmr_mid;
 * web_fmr_mid: fmr_mid now, as between the pieces of a picture on the FM-1 (where messages arrive while it is drawn) */
EXPORT uint32_t web_fmr_rx(void) { return fmr.rx_m | (uint32_t)fmr.rx_on << 16 | (uint32_t)fmr_hold[0] << 17; }
EXPORT void web_fmr_mid(void) { fmr_mid(); }
EXPORT uint32_t web_remote(void) { return fmr.on | (uint32_t)fmr.msg << 1 | (uint32_t)fmr.tx_st << 4; }
EXPORT uint32_t web_scene(void) { return scene | (uint32_t)story << 8 | (uint32_t)lang << 16 | (uint32_t)lk.state << 24; }

/* ---- the touch HUD's view of the game (web/emu/hud_ctx.js reads it; docs: touch-hud-prompts.md, "The game's context").
 * A block of HUD_N bytes, made fresh from the game's own state; web_hud_gen() changes only when one of them changed, so
 * the worklet sends it only then. The layout is HUD_* below, and the same numbers are in hud_ctx.js (keep them so).
 * Nothing in it is a timer: what is in it changes when what a player can do changes. Read only: nothing here moves
 * the game. */
enum {
    HUD_VER, HUD_SCENE, HUD_STORY, HUD_PHASE,      /* layout version (1); scene SC_*; story; the course's G.phase */
    HUD_OVER,                                      /* over the game: 1 settings, 2 languages card, 4 teleport, 8 GLO's count, 16 the
                                                      Hat's words, 32 KEEP YOUR SONG asked, 64 the tickets, 128 a page plays an FM-1 */
    HUD_MNSEL, HUD_MNFL,                           /* the settings' line; 1 ABOUT, 2 START UNDERSONG OVER's question, 4 SOUND MIXER */
    HUD_PU, HUD_SH,                                /* the profile's screen PU_*; the sheet SH_* */
    HUD_NEAR, HUD_CAVE,                            /* cv.near; the well's state (0-3) | 8 going into the room | 16 DOUBLE JUMP's
                                                      cutscene, its cue and charge (ac_dj.h) | 32 its burst */
    HUD_INTRO,                                     /* 1 PLAY goes into the cave, 4 PLAY wakes Rock, 8 the language tip (2 was the race
                                                      back, gone 2026-12-14) */
    HUD_LAMP,                                      /* 1 the hint page, 2 done, 4 skipping, 8 HOME offers the hint, 16 HOME held skips */
    HUD_DISH, HUD_DSOCT, HUD_SND,                  /* stage | 8 welcome | 16 KNOB 1-4 on SONG FX | 32 EDIT adds a part; its octave;
                                                      the SOUND (take_snd) */
    HUD_CARDS, HUD_ADVTAB, HUD_ADV,                /* 1 ADVANCED chosen, 2 FROM YOUR SONG offered; adv.tab; 1 recording, 2 KEEP asked,
                                                      4 its cards, 8 playing, 16 KIT asked, 32 RHYTHM asked */
    HUD_MACH, HUD_MST,                             /* mc.which; state | 4 REC's box | 8 a loaded one's HOME page | 16 the HOME box
                                                      | 32 it has modes */
    HUD_DUST, HUD_DUMIS, HUD_DU,                   /* du.state; du.mission; page | seat << 2 | 16 friends there | 32 REC's box |
                                                      64 this one ready */
    HUD_FOCUS, HUD_RM, HUD_RM2, HUD_FWSEL, HUD_RNEAR, HUD_RIOCT,   /* rm.focus; 1 EDIT, 2 scatter menu, 4 room settings, 8 quick mix,
                                                      16 a lesson, 32 its list of topics, 64 the pool's menu, 128 THE STEPPING
                                                      STONES; 1 ALL FOUR, 2 THE LAUNCHER, 4 a slab opened, 8 watching, 16 a stone
                                                      lifted, 32 KEEP armed (REC); fw.sel; rh.near; the instrument's octave */
    HUD_KBOCT, HUD_FX,                             /* the keys' octave (kb_oct); 1 the keys' octave is live, 2 FX is the effects', 4
                                                      FX held, 8 latched, 16 a knob turned while held */
    HUD_FXK, HUD_FXDIV, HUD_FXGL, HUD_FXVOL, HUD_FXQ3, HUD_FXQ2, HUD_FXSTR,
    HUD_BTN_LO, HUD_BTN_HI,                        /* buttons the last picture has a place for (a bit each) */
    HUD_DRAWN,                                     /* 1 keys, 2 the road, 4 the ground and air, 8 the geode, 16 stones, 32 a ring,
                                                      64 lines of a list */
    HUD_HELD_LO, HUD_HELD_HI,                      /* buttons held now (the page's and fingers') */
    HUD_INST,                                      /* the instrument whose knobs these are (0-3; 255 none) */
    HUD_TIPB_LO, HUD_TIPB_HI, HUD_TIPK,            /* the tips on the picture now (hud_tips below): the buttons they name (a bit
                                                      each; HI's bit 7: the keys), the knobs (a bit each) */
    HUD_TXT = 48,                                /* texts of 16 bytes: 0-3 the four instruments' names, 4-7 KNOB 1-4's names
                                                      in the instrument, 8-11 their names with SEQ held, 12 SELECT's, 13 SEQ's */
    HUD_N = 48 + 14 * 16
};
static uint8_t hud_b[HUD_N], hud_w[HUD_N];
/* ---- the tips: which controls the picture names now, read from the very state and the very condition the draw code
 * uses for each (the function and the words are named beside each; a tip that fades or blinks counts from its first
 * drawn frame to its last). Ben (2026-12-02): the HUD's controls are timed with the game's own tips. Nothing here is
 * the FM-1's: the game is only read. *b: buttons (a bit each), *k: knobs (a bit each), *keys: the keys asked for */
#define TB(id) (*b |= 1u << (id))
#define TK(id) (*k |= 1u << (id))
static void hud_tips(uint32_t *b, uint32_t *k, int *keys)
{
    *b = 0; *k = 0; *keys = 0;
    if (fmr.on || tele_t || lp_card_on) return;    /* (a page plays an FM-1; the beam; the languages card: no tips) */
    if (gt_t >= GT_WAIT) TB(BTN_GLO);              /* gt_draw: KEEP HOLDING GLO: TO THE MUSIC ROOM, over everything */
    if (mn.on) {                                   /* menu_draw (ac_menu.h) */
        if (mn.about) TB(BTN_PLAY);                /* ABOUT: "PLAY ->" at its foot */
        else if (mn.mix) { TB(BTN_GLO); TB(BTN_REC); }   /* the SOUND MIXER: GLO: CLOSE, HOLD REC (EAR PROTECT) */
        else {
            TB(BTN_GLO);                           /* GLO: CLOSE at the foot (the radio's name never takes its place here) */
            if (mn.sure) { TB(BTN_OCT_DOWN); TB(BTN_OCT_UP); }   /* START UNDERSONG OVER: OCT- / OCT+, each drawn as a key */
            else if (mn.sel == MI_WIPE) TB(BTN_PLAY);   /* HOLD PLAY FOR 3 SECONDS TO WIPE THE WHOLE SAVE */
        }
        return;
    }
    if (pu.on) return;                             /* (the profile's pages and the upgrades: their own lines; not yet read) */
    if (sh.on) {
        if (sh.on == SH_INTRO) {                   /* the controls lesson (ac_tutor.h tutor_draw, tp_foot) */
            if (tp.phase == TP_END) { TB(BTN_HOME); return; }   /* ALL DONE: PRESS HOME TO RETURN, stacked */
            TB(BTN_HOME); TB(BTN_PLAY);            /* the foot: PRESS HOME TO RETURN and PLAY: SKIP THIS STEP, in turn every 3 s */
            switch (TU_STEP[tp.step].act) {
            case TA_ROLL: TK(ENC_PRESETS); break; /* ROLL / TURN KNOB TO ROLL: the drawn left hand turns PRESETS */
            case TA_HOP: *keys = 1; break;        /* HOP = BOTTOM KEYS, BIG HOP = TOP KEYS */
            case TA_JUMP: TK(ENC_PRESETS); *keys = 1; break;   /* HOP WHEN ROLLING OVER WHITE KEYS: roll, then a top key */
            default: break;                        /* OR SWAP HANDS: only shown */
            }
        } else if (sh.on == SH_MACH) {             /* a machine's lesson (ac_mtutor.h): the foot HOME / PLAY / REC in turn */
            TB(BTN_HOME);
            if (tp.phase != TP_END) { TB(BTN_PLAY); TB(BTN_REC); }
        } else if (sh.on == SH_FX) { TB(BTN_HOME); TB(BTN_REC); }   /* sheet_page: PRESS HOME TO RETURN, REC: BACK */
        return;
    }
    if (ks.on) { TB(BTN_PLAY); TB(BTN_HOME); return; }   /* ks_draw: PLAY: YES   HOME: NO */
    switch (scene) {
    case SC_INTRO:
        if (G.phase == IP_TITLE) {                 /* arcave.c: lang_tip_draw(smooth8(LANG_TIP_AT, ...)): CHANGE LANGUAGE, <- OCT- OCT+ -> */
            if (smooth8(LANG_TIP_AT, LANG_TIP_AT + 700, G.t) > 0) { TB(BTN_OCT_DOWN); TB(BTN_OCT_UP); }
            break;
        }
        if (lang_tip_up() && 256 - iclamp((G.t - 1000) * 256 / 800, 0, 256) > 0) { TB(BTN_OCT_DOWN); TB(BTN_OCT_UP); }   /* (and its fade) */
        if (G.phase == IP_WIDE && G.t > 1000) TB(BTN_PLAY);   /* intro_draw: PRESS [PLAY] TO / WAKE UP ROCK */
        if (G.phase == IP_WIDE && story >= 1u && !replay) break;   /* (further on in the story: straight in, nothing asked) */
        if ((G.phase == IP_PLAY || G.phase == IP_OUT) && G.camz == 256 && !G.tutored) {
            /* intro_draw: FOR CONTROLS PRESS THE [HOME] BUTTON, the box by the start, while any of it is on the picture */
            int32_t z = G.camz, tlx = G.camx >> 8, x0 = tlx - 30, x1 = tlx + (240 << 8) / z + 30;
            x0 -= (ac_mx << 8) / z; x1 += (ac_mx << 8) / z;
            if (x0 < CTRL_X + 118 && x1 > CTRL_X - 118) TB(BTN_HOME);
        }
        if (G.phase == IP_PLAY && G.cave_a > 0 && G.cave_t > 600) TB(BTN_PLAY);   /* ENTER ARCAVE / PRESS PLAY */
        break;
    case SC_CAVE:
        if (dlg.on) { if (dlg.shown >= dlg.total) TB(BTN_PLAY); break; }   /* dlg_draw: the page all there, "PLAY ->" */
        if (dj_cue_a() > 0) TK(ENC_PRESETS);       /* dj_cut_over: DOUBLE JUMP's TURN A KNOB / TO POWER UP, while it is drawn */
        if (cv.wl == CVW_LOWER && !cv.wturned && cv.wt * 256 / 300 > 0) TK(ENC_PRESETS);   /* cave_well_help: TURN A KNOB TO GO DOWN
                                                    (it fades out after a turn: the knob's tip ends at the turn) */
        if (cv.near && !(!(story >= 4u) && ((cv.near >= 3 && cv.near <= 5) || cv.near == 8 || cv.near == 10))) TB(BTN_PLAY);
                                                   /* cave_draw: PLAY: TALK, REPAIR, START, GO IN ... (not NO POWER) */
        break;
    case SC_LAMP:                                  /* lamp_draw, lamp_hint_draw (ac_juke.h) */
        if (lp.hint) { TB(BTN_HOME); TB(BTN_REC); break; }   /* HOME: BACK TO THE RINGS, REC: BACK TO THE ARCAVE */
        if (lp.done) break;
        if (!lp.skip) { TK(ENC_KNOB1); TK(ENC_KNOB2); TK(ENC_KNOB3); TK(ENC_KNOB4); }   /* the foot: KNOB 1 2 3 4; the little FM-1,
                                                    TURN 4 KNOBS ON RIGHT */
        {
            int skip = lp_stuck >= LP_SKIP_MS, holding = skip && lp.home_on && lp.home_t > 250;
            if (lp_stuck >= LP_HINT_MS && !lp.skip && (lp_read < (skip ? 2 : 1) || holding)) TB(BTN_HOME);   /* PRESS HOME FOR A HINT, HOLD HOME ... */
        }
        break;
    case SC_DISH:                                  /* dish_draw, jk_help (ac_juke.h) */
        if (ds.intro) break;
        if (ds.stage == DS_STIR) { if (ds.bpm <= 20 && ds.demo_t > 0) *keys = 1; break; }   /* BRUSH YOUR HAND ALONG THE KEYS */
        if (ds.stage == DS_WAIT || ds.stage == DS_REVIEW) {
            int32_t pair = ds.stage_t / JK_PAIR_MS % 3;   /* the helper lines, a pair at a time, every 7 s */
            if (ds.stage == DS_WAIT) {
                if (ds.few) *keys = 1; else TB(BTN_REC);   /* PRESS REC, THEN PLAY THE KEYS (PLAY AT LEAST 3 NOTES) */
                if (dish_can_dub()) TB(BTN_EDIT);   /* EDIT: ADD A PART */
            } else { TB(BTN_PLAY); TB(BTN_REC); }   /* PLAY: KEEP    REC: AGAIN */
            if (pair == 0) { TK(ENC_PRESETS); TK(ENC_ALGORITHM); }   /* PRESETS KNOB: SOUND VOLUME / ALGORITHM KNOB: CHOOSE SOUND */
            else if (pair == 1) { TK(ENC_SELECT); TK(ENC_KNOB1); TK(ENC_KNOB2); TK(ENC_KNOB3); TK(ENC_KNOB4); }   /* SELECT KNOB / KNOBS 1-4 */
            else { TB(BTN_OCT_DOWN); TB(BTN_OCT_UP); }   /* TAP OCT - / OCT + ..., LONGPRESS OCT - / OCT + ... */
        }
        break;
    case SC_MACH:                                  /* mach_draw (ac_mach.h) */
        if (mc.state == MS_PLAY) { if (mc.ask) { TB(BTN_REC); TB(BTN_PLAY); } break; }   /* rec_box_draw(1): REC AGAIN ..., PLAY: KEEP PLAYING */
        if (mc.which == MACH_MM && mb.help) break;
        if (tix.on) break;                         /* (the tickets coming out, over the card) */
        TB(BTN_PLAY); TB(BTN_REC);                 /* PLAY: START (AGAIN); REC: BACK TO THE ARCAVE */
        if (mach_no() == 0 && mc.state == MS_TITLE && mus_track % JUKE_N == 0u && !take_n) *b &= ~(1u << BTN_PLAY);   /* (RECORD A SONG FIRST) */
        if (!mc.hb || (mc.hb_al > 0 && mc.state == MS_TITLE)) TB(BTN_HOME);   /* HOME: FOR CONTROLS, or the HOME box on a first visit */
        if (mach_no() == 0 && mc.state == MS_TITLE) { TK(ENC_ALGORITHM); TK(ENC_KNOB1); }   /* gh_card: ALGO KNOB: CHOOSE SONG, KNOB 1: DIFFICULTY */
        else if (mach_no() != 0 && mc.state == MS_TITLE && mach_modes() && !mc.hb) TK(ENC_KNOB1);   /* mach_modes_draw(big): KNOB 1: DIFFICULTY */
        break;
    case SC_ROOM:                                  /* room_draw (ac_hall.h) */
        if (rhat.on) { TB(BTN_PLAY); TB(BTN_REC); break; }   /* the Hat: PLAY on, yes; REC no, enough (ac_rhat.h) */
        if (rhome.down && rhome.t > 150) TB(BTN_HOME);   /* HOME: HOW TO PLAY (the Hat), a bar filling */
        if (rm.focus == RI_WALK && !fw.on && !rsm.on && rh.near && !rh.zoom) {   /* the floor's box by a station: PLAY: PLAY IT,
                                                    HOLD HOME: HOW TO PLAY; by the door, PLAY: BACK TO THE CAVE */
            TB(BTN_PLAY);
            if (rh.near != 6 && RH_WHO[rh.near - 1] != RI_MIX) TB(BTN_HOME);
        }
        break;
    }
}
#undef TB
#undef TK
static uint32_t hud_g;
static void hud_txt(int i, const char *s)
{
    int k;
    if (s && s[0] == 'S' && s[1] == 'E' && s[2] == 'Q' && s[3] == ':' && s[4] == ' ') s += 5;   /* ("SEQ: THE DRIP": the SEQ button's name is its own) */
    for (k = 0; k < 15 && s && s[k]; k++) hud_w[HUD_TXT + i * 16 + k] = (uint8_t)s[k];
}
static void hud_fill(void)
{
    uint8_t *b = hud_w;
    uint32_t i, bt = 0, dr = 0;
    int inst = -1;
    for (i = 0; i < HUD_N; i++) b[i] = 0;
    b[HUD_VER] = 1; b[HUD_SCENE] = scene; b[HUD_STORY] = story; b[HUD_PHASE] = G.phase;
    b[HUD_OVER] = (uint8_t)((mn.on ? 1 : 0) | (lp_card_on ? 2 : 0) | (tele_t ? 4 : 0) | (gt_t >= GT_WAIT ? 8 : 0) | (dlg.on ? 16 : 0)
                  | (ks.on ? 32 : 0) | (tix.on ? 64 : 0) | (fmr.on ? 128 : 0));
    b[HUD_MNSEL] = mn.sel; b[HUD_MNFL] = (uint8_t)((mn.about ? 1 : 0) | (mn.sure ? 2 : 0) | (mn.mix ? 4 : 0));
    b[HUD_PU] = pu.on; b[HUD_SH] = sh.on;
    b[HUD_NEAR] = cv.near; b[HUD_CAVE] = (uint8_t)((cv.wl & 7u) | (cv.enter ? 8 : 0) | (dj.t && !dj.b ? 16 : 0) | (dj.t && dj.b ? 32 : 0));
    b[HUD_INTRO] = (uint8_t)((G.phase == IP_PLAY && G.cave_a > 128 ? 1 : 0) | (G.phase == IP_WIDE ? 4 : 0) | (lang_tip_up() ? 8 : 0));
    b[HUD_LAMP] = (uint8_t)((lp.hint ? 1 : 0) | (lp.done ? 2 : 0) | (lp.skip ? 4 : 0) | (lp_stuck >= LP_HINT_MS ? 8 : 0) | (lp_stuck >= LP_SKIP_MS ? 16 : 0));
    b[HUD_DISH] = (uint8_t)((ds.stage & 7u) | (ds.intro ? 8 : 0) | (jk_page ? 16 : 0)
                  | (ds.stage == DS_REVIEW || (ds.stage == DS_WAIT && dish_can_dub()) ? 32 : 0));
    b[HUD_DSOCT] = (uint8_t)(int8_t)ds.oct; b[HUD_SND] = take_snd;
    b[HUD_CARDS] = (uint8_t)((ac.adv ? 1 : 0) | (ac.can_from ? 2 : 0));
    b[HUD_ADVTAB] = adv.tab;
    b[HUD_ADV] = (uint8_t)((adv.rec ? 1 : 0) | (adv.ask ? 2 : 0) | (adv.help ? 4 : 0) | (av_on ? 8 : 0) | (adv.kask ? 16 : 0) | (avr.ask ? 32 : 0));
    b[HUD_MACH] = web_mach_no();
    b[HUD_MST] = (uint8_t)((mc.state & 3u) | (mc.ask ? 4 : 0) | (mb.help ? 8 : 0) | (mc.hb && mc.hb_al > 0 ? 16 : 0) | (scene == SC_MACH && mach_modes() ? 32 : 0));
    b[HUD_DUST] = du.state; b[HUD_DUMIS] = du.mission;
    b[HUD_DU] = (uint8_t)((du.page & 3u) | (du.seat & 3u) << 2 | (du.on && du_peer() ? 16 : 0) | (du_ask > 0 ? 32 : 0) | (du.ready[du.seat & 3u] ? 64 : 0));
    b[HUD_FOCUS] = rm.focus;
    b[HUD_RM] = (uint8_t)((rm.edit ? 1 : 0) | (rm.menu ? 2 : 0) | (rsm.on ? 4 : 0) | (rq.on ? 8 : 0) | (rhat.on ? 16 : 0) | (rhat.on && rhat.st == RHS_LIST ? 32 : 0)
                | (mx.menu ? 64 : 0) | (mx.arr ? 128 : 0));
    b[HUD_RM2] = (uint8_t)((fw.on ? 1 : 0) | (lch_on() ? 2 : 0) | (lch.ed.on ? 4 : 0) | (rn.vw ? 8 : 0) | (ar.lift ? 16 : 0) | (lch.keep ? 32 : 0));
    b[HUD_FWSEL] = fw.sel; b[HUD_RNEAR] = rh.near;
    if (scene == SC_ROOM) inst = rm.focus < RI_N ? rm.focus : (rm.focus == RI_WALK && fw.on && RH_WHO[fw.sel % 5u] < RI_N) ? RH_WHO[fw.sel % 5u] : -1;
    b[HUD_INST] = (uint8_t)(inst < 0 ? 255 : inst);
    b[HUD_RIOCT] = (uint8_t)(int8_t)(inst >= 0 ? ri[inst].oct : 0);
    b[HUD_KBOCT] = (uint8_t)(int8_t)kb_oct;
    b[HUD_FX] = (uint8_t)((kb_live ? 1 : 0)
                | (!mn.on && !pu.on && !sh.on && !tele_t && !lp_card_on && !fmr.on && scene != SC_ROOM && scene != SC_ADV && scene != SC_CARDS ? 2 : 0)
                | (fxh.down ? 4 : 0) | (fxh.latch ? 8 : 0) | (fxh.down && fxh.turned ? 16 : 0));
    if (FXK_FLAGS & 0x80) {                         /* (not yet set: what fx_init will make them, without touching them here) */
        b[HUD_FXK] = FXK_KIND; b[HUD_FXDIV] = (uint8_t)fx_div(); b[HUD_FXGL] = FXK_GLITCH; b[HUD_FXVOL] = FXK_VOL;
        b[HUD_FXQ3] = FXK_Q3; b[HUD_FXQ2] = FXK_Q2; b[HUD_FXSTR] = FXK_STR;
    } else { b[HUD_FXK] = FX_KIND0; b[HUD_FXDIV] = 3; b[HUD_FXVOL] = 100; b[HUD_FXQ3] = 50; b[HUD_FXQ2] = 50; b[HUD_FXSTR] = 100; }
    for (i = 0; i < (uint32_t)tch_ln; i++) {        /* what the last picture has a place for */
        const tch_place_t *p = &tch_l[i];
        uint32_t a = p->arg;
        switch (p->kind) {
        case TCH_BTN: bt |= 1u << (a & 15u); break;
        case TCH_ENC: if ((a >> 12) & TCHE_TAPB) bt |= 1u << ((a >> 20) & 15u); break;
        case TCH_SWIPE: if (a & 31u) bt |= 1u << ((a & 31u) - 1u); break;
        case TCH_LINE: dr |= 64; if (((a >> 15) & 15u) != TCH_NOBTN) bt |= 1u << ((a >> 15) & 15u); break;
        case TCH_KEY: case TCH_KEYS: dr |= 1; break;
        case TCH_ROAD: dr |= 2; break;
        case TCH_ROLL: dr |= 4; break;
        case TCH_GEODE: dr |= 8; break;
        case TCH_STONE: dr |= 16; break;
        case TCH_RING: dr |= 32; break;
        }
    }
    bt &= 0x3FFFu;
    b[HUD_BTN_LO] = (uint8_t)bt; b[HUD_BTN_HI] = (uint8_t)(bt >> 8); b[HUD_DRAWN] = (uint8_t)dr;
    b[HUD_HELD_LO] = (uint8_t)fm1_in.buttons; b[HUD_HELD_HI] = (uint8_t)(fm1_in.buttons >> 8 & 0x3Fu);
    {
        uint32_t tb, tk;
        int tkeys;
        hud_tips(&tb, &tk, &tkeys);
        b[HUD_TIPB_LO] = (uint8_t)tb; b[HUD_TIPB_HI] = (uint8_t)((tb >> 8 & 0x3Fu) | (tkeys ? 0x80u : 0u)); b[HUD_TIPK] = (uint8_t)(tk & 0x7Fu);
    }
    for (i = 0; i < RI_N; i++) hud_txt((int)i, RD[i] ? RD[i]->name : "");
    if (inst >= 0 && RD[inst]) {
        for (i = 0; i < 4u; i++) { hud_txt(4 + (int)i, RD[inst]->kn[i]); hud_txt(8 + (int)i, RD[inst]->sqn[i]); }
        hud_txt(12, RD[inst]->seln); hud_txt(13, RD[inst]->seqn);
    }
}
/* the block's generation: a new one whenever a byte of it changed (made fresh at each call) */
EXPORT uint32_t web_hud_gen(void)
{
    uint32_t i, d = 0;
    if (!ac_started) return hud_g;
    hud_fill();
    for (i = 0; i < HUD_N; i++) if (hud_w[i] != hud_b[i]) { d = 1; hud_b[i] = hud_w[i]; }
    if (d) hud_g++;
    return hud_g;
}
EXPORT uint8_t *web_hud(void) { return hud_b; }
EXPORT uint32_t web_hud_len(void) { return HUD_N; }
