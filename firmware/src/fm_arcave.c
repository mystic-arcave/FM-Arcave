/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE on the FM-1: Dinghy's platform under the game (firmware/src/arcave/). */
#define APP_NAME "FM-ARCAVE"
#define STORE_MAGIC 0x56414341u                 /* "ACAV": our own, so another Dinghy firmware's data is never taken for ours */
#define CV_MAX (240u * 16u)                     /* the platform's own text boxes only: the game has its own picture */
#define LCD_BAUD 2u                             /* the screen at 20 MHz: a whole picture in under 50 ms */
#define BANK_LEN (7u * 0xA000u)                  /* the bank (platform.c bank_at): a slot for each ledge's machine and each place of the music room */
#define LANG_LEN (6u * 0x1000u)                  /* the language place (platform.c lang_at): the blobs 0-5, a language pack (arcave/ac_lang.h) */
#define PROF_LEN (3u * 0x1000u)                  /* the Mystic Arcave profile's place (platform.c prof_at: 0xDD000, right after the bank) */
#ifndef DINGHY_HOST                              /* on the FM-1 what is loaded runs from the bank (arcave/ac_slots.h): seven slots of */
#define MM_XIP 1                                 /* 40 KiB from flash 0x97000; instructions may be fetched up to the bank's end, flash */
#if !BOARD_SMK37                                 /* 0xDD000 (hal/fm1_guard.h) */
#define FM1_CODE_BANK_END 0xDD000u
#endif
#endif
static void app_idle(void);
#define LCD_IDLE app_idle                       /* while a band of the picture goes out: the link's messages */
#include "platform.c"
#include "arcave/arcave.c"
#if defined MM_XIP && !BOARD_SMK37
_Static_assert(MM_BASE == FL_XIP(SLOTS_AT) && MB_NSLOT * MM_SLOT == BANK_LEN && FM1_CODE_BANK_END == SLOTS_AT + BANK_LEN,
               "the machine bank: mm.h, platform.c and the PC limit disagree about where it is");
_Static_assert(FM1_CODE_BANK_END <= PROF_AT, "the machine bank runs into the profile's place");
#endif

#if FM1_CPU1
/* (platform.c fm1_cstart, at power-on: interrupts off, before the audio and the timers) the second core started, and
   checked against the first (ac_synth.h sy_c1_check); if anything is wrong, one core (sy_c1_why says why: the ABOUT
   page's last page, C OFF n: 1 it misread, 2 late, 3 held after a failure since power-on, 4 a fault, 5 it did not
   answer, 6 its notes not the same as the first core's, 7 the last start did not end well) */
static void app_cpu1_boot(int may)
{
    static const char V[] = APP_VER;
    uint32_t h = 0x811C9DC5u, i;
    for (i = 0; V[i]; i++) h = (h ^ (uint8_t)V[i]) * 16777619u;
    fm1_cpu1_bar_build(h);                       /* (a bar another version set is lifted) */
    if (!may) { sy_c1_why = 7; return; }
    if (fm1_cpu1_start() < 0) { sy_c1_why = fm1_cpu1_gave_up ? fm1_cpu1_gave_up : FM1_CPU1_SILENT; return; }
    if (!sy_c1_check()) { if (fm1_cpu1_on) fm1_cpu1_retire(FM1_CPU1_MISREAD); sy_c1_why = 6; return; }
    sy_c1_why = 0;
}
#endif

#ifndef DINGHY_HOST
/* the sound's share of the time: how long arcave_audio took, against the time the block lasts (n frames at 44.1 kHz,
   FM1_TICKS_PER_US ticks a microsecond), in tenths of a percent: the last few blocks' average, and the most since
   power-on (the ABOUT page's last page shows both), and the most of the last seconds (the crystal) */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t t0 = fm1_ticks(), d, pm;
    arcave_audio(out, n);
    d = fm1_ticks() - t0;
    pm = (uint32_t)(((uint64_t)d * 44100u) / ((uint64_t)n * 1000u * FM1_TICKS_PER_US));
    sy_load_note(pm, fm1_ms);                     /* (ac_synth.h: the average, the most since power-on, the recent most) */
}
#else
static void app_audio(int32_t *out, uint32_t n) { arcave_audio(out, n); }
#endif
static uint8_t idle_ok;
static void app_idle(void) { if (idle_ok) arcave_poll(); }
#ifdef DINGHY_HOST
/* (tests/roomclock_test.sh) the host draws a picture in no time; the FM-1 does not. FRAMEMS=a,b: every picture takes
   a ms of the FM-1's time (b with the music room's ALL FOUR up), its sound running on meanwhile, as on the FM-1 */
static void host_frame_cost(void)
{
    static int32_t a = -1, b;
    int32_t k, n;
    if (a < 0) { const char *e = getenv("FRAMEMS"), *c = e ? strchr(e, ',') : 0; a = e ? atoi(e) : 0; b = c ? atoi(c + 1) : a; }
    n = (scene == SC_ROOM && fw.on ? b : a) - 1;
    for (k = 0; k < n; k++) { platform_poll(); arcave_poll(); }
}
#endif
static void app_main(void)
{
    for (;;) {
#ifdef DINGHY_HOST
        uint32_t was = ac_last_ms;
#endif
        platform_poll();
        arcave_poll();
        idle_ok = 1;
        arcave_frame();
        idle_ok = 0;
#ifdef DINGHY_HOST
        if (ac_last_ms != was) host_frame_cost();
#endif
    }
}
