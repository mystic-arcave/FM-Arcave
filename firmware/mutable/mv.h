/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's MUTABLE sound engine (2026-12-13, Ben: "implements the sound engine of mutable instruments ... next to
 * it if there's space so I can hear them one after another").
 *
 * Mutable Instruments' own DSP (Emilie Gillet, MIT): Plaits' additive, analog, FM, modal, formant and swarm engines
 * and its three drums, Rings' modal resonator and Elements' exciter and resonator, in the versions Kid Bunka's Mutable
 * Dreams (github.com/kidbee85-beep/mutable-dreams, MIT / GPL-3.0) made run on the FM-1: single-precision maths with no
 * libm (fastmath.h), 64-sample tiles, the Elements sample players taken out.
 *
 * The C side (ac_synth.h) keeps every voice as it was: its envelope, filter, pan, echo, reverb, EFFECT, movement and
 * held notes. Only where the voice's wave would be made, a Mutable engine makes it instead (mv_block). This face is
 * whole numbers only: the game is compiled without the FPU, the engines with it. */
#ifndef MV_H
#define MV_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* the engines. HARMONIC to SWARM sound a note; KICK, SNARE and HAT are Plaits' drums */
enum { MVM_NONE, MVM_HARMONIC, MVM_ANALOG, MVM_FM, MVM_MODAL, MVM_RINGS, MVM_ELEMENTS, MVM_FORMANT, MVM_SWARM,
       MVM_KICK, MVM_SNARE, MVM_HAT, MVM_N };
#define MV_SLOTS_MAX 12
#define MVM_HELD 0x40u                           /* (with a model, to mv_begin) a held note: the engines that are struck are
                                                    bowed or blown instead, as long as it is held, never struck (Plaits' modal
                                                    resonator unpatched, Rings breathed with noise, Elements' FLOW) */

/* lay the engines' slots out in mem (bytes long, 8-aligned; the main loop, while the audio uses none of them).
   Returns how many slots fit (0: none; then nothing is ever made). mv_attach(0, 0) gives the memory back. */
uint32_t mv_attach(void *mem, uint32_t bytes);
uint32_t mv_slot_bytes(void);                    /* one slot's size, for the record */

/* (the audio interrupt) slot s begins a note: its engine, the note's phase step (2^32 a cycle at 44.1 kHz), how hard
   (0..255), the FM-ARCAVE wave it stands in for, the wave's TONE ratio (16ths, 0: 16), how long the note was asked
   to last (ms), and its TONE (0..255) */
void mv_begin(uint32_t s, uint32_t model, uint32_t inc, uint32_t vel, uint32_t wave, uint32_t ratio, uint32_t dur_ms,
              uint32_t tone);
/* (the audio interrupt) 32 samples of slot s, about as loud as FM-ARCAVE's sine (+-32767 at its peak), into out;
   inc and tone as the voice has them now (glide, vibrato and TONE moves come in here) */
void mv_block(uint32_t s, uint32_t inc, uint32_t tone, int32_t *out);

const char *mv_name(uint32_t model);             /* "HARMONIC" ... */

#ifdef __cplusplus
}
#endif
#endif
