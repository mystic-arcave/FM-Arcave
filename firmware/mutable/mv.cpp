/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's MUTABLE sound engine: see mv.h. Every choice of what each engine is given (the per-engine defaults, the
 * strikes, the levels) is FM-ARCAVE's (Claude, 2026-12-13); the engines are Mutable Instruments' code as Mutable Dreams
 * keeps it (third_party/, their notices kept), and Mutable Dreams' own soft voices written again here (soft_render). Compiled with the FPU (-mcpu=r3 -mfprev1) on the FM-1, as C++11 with
 * no exceptions, no RTTI and no allocation: each slot's engine is built in place in the memory mv_attach was given. */
#include "mv.h"
#include <math.h>
#include <string.h>
#include <new>
#include "plaits/dsp/engine/additive_engine.h"
#include "plaits/dsp/engine/fm_engine.h"
#include "plaits/dsp/engine/virtual_analog_engine.h"
#include "plaits/dsp/engine/modal_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"
#include "plaits/dsp/drums/analog_bass_drum.h"
#include "plaits/dsp/drums/analog_snare_drum.h"
#include "plaits/dsp/drums/hi_hat.h"
#include "plaits/dsp/engine2/virtual_analog_vcf_engine.h"
#include "plaits/dsp/oscillator/sine_oscillator.h"
#include "plaits/resources.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/buffer_allocator.h"

extern "C" void __cxa_pure_virtual(void) { for (;;) { } }   /* (never called: every engine is a whole class) */

namespace {

/* FM-ARCAVE's waves (ac_synth.h's enum, which checks these with _Static_assert) */
enum { W_SINE, W_TRI, W_SQUARE, W_SAW, W_NOISE, W_HAT, W_FM, W_PD, W_SYNC, W_RING, W_FOLD, W_SUB, W_NES, W_METAL,
       W_CRACK, W_STRING, W_PIPE, W_VOICE, W_SWARM };

const unsigned N = 32;                           /* a block, as FM-ARCAVE's */
typedef plaits::HiHat<plaits::SquareNoise, plaits::SwingVCA, false, true> Hat;

struct Swarm { plaits::SwarmEngine eng; plaits::SwarmVoice grain[plaits::kNumSwarmVoices]; };   /* (its grains in the union, not in mem) */
union Engine {
    plaits::AdditiveEngine additive; plaits::FMEngine fm; plaits::VirtualAnalogEngine va; plaits::ModalEngine modal;
    plaits::GrainEngine grain; Swarm swarm; plaits::VirtualAnalogVCFEngine vcf; plaits::AnalogBassDrum kick;
    plaits::AnalogSnareDrum snare; Hat hat;   /* (the soft voices need none: their phases are the slot's) */
    Engine() { }
    ~Engine() { }
};

const unsigned MEM_FLOATS = 72;                  /* what an engine asks its allocator for: the analog's and the modal's
                                                    block (64), the additive's 24 harmonics */
struct Slot {
    Engine e;
    float mem[MEM_FLOATS];
    float f0, timbre, morph, harm, accent, gain, damping, strike, noise_lp, dc;
    float ph0, ph1, ph2, drift, slow;            /* (the soft voices') three sines' phases, the slow drift's, a second noise filter */
    uint32_t rng, model, wave, first, held;
};

Slot *slots;                                     /* (in the memory mv_attach was given) */
volatile uint32_t nslots;
float buf_out[N], buf_aux[N], buf_a[N], buf_b[N];   /* one engine renders at a time: shared */

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float inc_to_f(uint32_t inc) { return (float)inc * (1.0f / 4294967296.0f); }   /* cycles a sample */
inline float f_to_note(float f)                  /* MIDI note of f (cycles a sample at 44.1 kHz) */
{
    return 69.0f + 12.0f * log2f(clampf(f, 1e-5f, 0.49f) * (44100.0f / 440.0f));
}
inline float u8(uint32_t v) { return (float)(v > 255u ? 255u : v) * (1.0f / 255.0f); }
inline float noise(uint32_t &r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float)(r >> 8) * (1.0f / 8388608.0f) - 1.0f; }

/* FM's ratio (16ths) as Plaits' HARMONICS: where its frequency quantizer reads that many semitones */
float fm_harmonics(uint32_t ratio16)
{
    const float want = 12.0f * log2f((ratio16 ? (float)ratio16 : 16.0f) / 16.0f);
    float best = 1e9f; int at = 64;
    for (int i = 0; i <= 128; i++) {
        const float d = fabsf(plaits::lut_fm_frequency_quantizer[i] - want);
        if (d < best) { best = d; at = i; }
    }
    return (float)at / 128.0f;
}

/* Plaits' additive organ shaped as a wave is: its strongest sine the note's own, the others falling away above it by
   how bright (m, Plaits' MORPH: 0.30 a saw's falling, 0.46 a triangle's, 0.8 the note alone). TIMBRE puts the middle
   of the hump on the first sine whatever the width (Plaits: centre = timbre (n + margin) - margin / 2, n = 23,
   margin = 1 / slope - 1, slope = 0.01 + 1.99 m^3 when HARMONICS is 0: one hump, no ripples) */
inline void organ_shape(float &timbre, float &morph, float m)
{
    const float slope = 0.01f + 1.99f * m * m * m, margin = 1.0f / slope - 1.0f;
    morph = m;
    timbre = margin > 0.0f ? 0.5f * margin / (23.0f + margin) : 0.0f;
}
/* TONE as FM-ARCAVE's W_FM has it: the second sine sways the phase by 0.00499 TONE cycles (tk2 = TONE x 654 of a
   Q15 sine on a 32-bit phase); Plaits' FM sways it by 2 TIMBRE^2 cycles, so TIMBRE = sqrt(TONE / 400). Any other wave
   with a TONE: its TONE sways a little over a third as far (the second sine at twice the note: further, and the note's
   own sine gives way to its third) */
inline float fm_timbre(uint32_t wave, float t)
{
    return sqrtf(t * (255.0f / 400.0f)) * (wave == W_FM || wave == W_RING ? 1.0f : 0.6f);
}

/* how long the note was asked to ring, 0..1 (40 ms .. 6 s), for the engines that ring by themselves */
inline float ring_of(uint32_t dur_ms) { return clampf(log2f((float)(dur_ms < 40u ? 40u : dur_ms) / 40.0f) / 7.2f, 0.0f, 1.0f); }

/* each engine's level in the place of each of FM-ARCAVE's waves, in quarters of a dB: the engine's held A3 as loud as
   that wave's (mv_level.h, written by tests/mutable_waves.py --write from every engine on every wave) */
#include "mv_level.h"
static_assert(MV_LEVEL_MODELS == MVM_KICK - 1, "mv_level.h: its rows are HARMONIC .. VOWEL");
/* the drums, which stand in for no wave: their level beside FM-ARCAVE's noises, measured on the room's own voices
   (tests/mutable_level.py) */
const float DRUM[3] = { 1.0f, 3.0f, 2.2f };      /* KICK, SNARE, HAT */
inline float level_of(uint32_t model, uint32_t wave, float note, uint32_t held)
{
    const uint32_t w = wave < MV_LEVEL_WAVES ? wave : 0u, e = model - 1u;   /* (the tables' rows: HARMONIC first) */
    if (model >= MVM_KICK) return DRUM[model - MVM_KICK];   /* (a drum: its own level, beside FM-ARCAVE's noises) */
    const int8_t (*lv)[MV_LEVEL_WAVES] = held ? MV_LEVEL : MV_LEVEL_T;
    const int8_t (*tl)[2] = held ? MV_TILT : MV_TILT_T;
    const float oct = clampf((note - 57.0f) * (1.0f / 12.0f), -4.0f, 4.0f);
    const uint32_t up = oct > 0.0f;
    float q = (float)lv[e][w] + oct * (float)(tl[e][up] + tl[MV_LEVEL_MODELS + w][up]);
    if (model == MVM_FORMANT && note > 81.0f) q += 2.0f * (note - 81.0f);   /* (its formants stay where a voice's are:
                                                    past A5 the note leaves them and it loses 6 dB an octave; THE GEODE's
                                                    sparkle, D7 to D8) */
    return stmlib::SemitonesToRatio(clampf(q, -160.0f, 160.0f) * (0.25f * 12.0f / 6.0206f));   /* (40 dB at most) */
}

/* Mutable Dreams' own soft voices (app/dsp/dreams.cpp, its MD_FELT .. MD_VOWEL, Kid Bunka, MIT / GPL-3.0), written
   again as it renders them, at FM-ARCAVE's block: tone, harm and shape as it names them (the slot's timbre, harm and
   morph), i its voice's number (here the slot's, for the slow drifts' rates). Left out: what reads Mutable Dreams' own
   amplitude envelope and its BREATHE (VELVET KEYS' index follows the strike alone, VOWEL's vowel does not move as the
   note fades). Each one's tone, harm and shape when it stands in for a wave with no TONE, the softest it has (FM-ARCAVE's
   choice): */
const float SOFT[MVM_VOWEL - MVM_FELT + 1][3] = {
    {0.35f, 0.30f, 0.45f},                       /* FELT: a dull bar, its strike short */
    {0.30f, 0.45f, 0.60f},                       /* SILK: the two either side half as far as they go, drifting */
    {0.30f, 0.00f, 0.30f},                       /* VELVET KEYS: the second operator at the note (ratio 1), a little body */
    {0.45f, 0.35f, 0.50f},                       /* REED: between pipe and reed */
    {0.35f, 0.30f, 0.50f},                       /* AERO: half the breath it can take */
    {0.30f, 0.25f, 0.60f},                       /* MELLOW: mostly the two sines, drifting */
    {0.35f, 0.30f, 0.40f},                       /* BREATH: the reed, a third of the way to the sea */
    {0.35f, 0.40f, 0.30f},                       /* VOWEL: between the first two vowels */
};
inline float soft_tone(float t) { return 0.15f + 0.6f * t; }   /* (a wave's TONE: never all the way dark or bright) */
inline float pgain(float f) { return clampf((0.45f - f) * 10.0f, 0.0f, 1.0f); }   /* (Mutable Dreams' partial_gain: a
                                                    partial fades out before it reaches Nyquist) */
inline float adv(float &p, float f) { p += f; if (p >= 1.0f) p -= 1.0f; return p; }
inline void drift_on(float &d, float secs) { d += (float)N / (44100.0f * secs); if (d >= 1.0f) d -= 1.0f; }
using plaits::Sine;
void soft_render(Slot &v, unsigned i, float f, float *o)
{
    const float tone = v.timbre, harm = v.harm, shape = v.morph;
    unsigned k;
    switch (v.model) {
    case MVM_FELT: {                             /* a tuned bar: a soft body, its first overtone, an inharmonic strike damped
                                                    apart */
        const float sf = f * (2.25f + harm * 0.82f), over = (0.04f + 0.17f * tone) * pgain(f * 2.0f);
        const float sg = (0.08f + 0.27f * shape) * (0.45f + 0.55f * v.accent) * pgain(sf);
        v.strike *= 1.0f / (1.0f + (float)N / (44100.0f * (0.035f + 0.19f * shape)));
        const float strike = sg * v.strike;
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            adv(v.ph1, sf);
            v.noise_lp += (strike - v.noise_lp) * 0.004f;
            o[k] = 0.58f * Sine(p) + over * Sine(p * 2.0f) + v.noise_lp * Sine(v.ph1);
        }
        break;
    }
    case MVM_SILK: {                             /* a steady middle and a sine drifting either side of it */
        drift_on(v.drift, 5.0f + 0.91f * (float)i);
        const float d = Sine(v.drift) * shape, spread = 0.004f + 0.014f * harm;
        const float l = f * (1.0f - spread + 0.003f * d), r = f * (1.0f + spread + 0.004f * d);
        const float third = 0.14f * tone * pgain(3.0f * f), ens = 0.15f + 0.06f * shape;
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.49f * Sine(p) - third * Sine(3.0f * p) + ens * (Sine(adv(v.ph1, l)) + Sine(adv(v.ph2, r)));
        }
        break;
    }
    case MVM_VELVET: {                           /* two operators, no feedback: a felt tine first, then a round body */
        static const float RATIO[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        const float ratio = RATIO[(unsigned)clampf(harm * 4.0f, 0.0f, 3.0f)];
        const float index = (0.06f + tone * (0.28f + 0.95f * v.strike)) * fminf(1.0f, 0.08f / f);
        const float body = 0.14f * shape * pgain(f * 2.0f);
        v.strike *= 1.0f / (1.0f + (float)N / (44100.0f * 0.24f));
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.66f * Sine(1.0f + p + index * 0.15915494f * Sine(adv(v.ph1, f * ratio))) + body * Sine(p * 2.0f);
        }
        break;
    }
    case MVM_REED: {                             /* breathing drawbars: two sines a little apart, four partials over them */
        drift_on(v.drift, 7.0f + (float)i);
        const float det = stmlib::SemitonesToRatio(0.12f * shape * Sine(v.drift));
        const float a2 = 0.24f * tone * (1.0f - 0.65f * harm) * pgain(f * 2.0f), a3 = 0.24f * tone * harm * pgain(f * 3.0f);
        const float a4 = 0.11f * tone * (1.0f - harm) * pgain(f * 4.0f), a5 = 0.10f * tone * harm * pgain(f * 5.0f);
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.36f * (Sine(p) + Sine(adv(v.ph1, f * det))) + a2 * Sine(p * 2.0f) + a3 * Sine(p * 3.0f)
                 + a4 * Sine(p * 4.0f) + a5 * Sine(p * 5.0f);
        }
        break;
    }
    case MVM_AERO: {                             /* a blown tube: tapered partials and a two-pole breath */
        drift_on(v.drift, 8.0f + (float)i);
        const float df = f * stmlib::SemitonesToRatio(0.06f * shape * Sine(v.drift));
        const float h2 = (0.03f + 0.19f * tone) * pgain(df * 2.0f), h3 = 0.08f * harm * tone * pgain(df * 3.0f);
        const float pole = 0.012f + 0.055f * tone, air = 0.08f + 0.16f * shape;
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, df);
            v.noise_lp += (noise(v.rng) - v.noise_lp) * pole; v.slow += (v.noise_lp - v.slow) * (0.35f * pole);
            o[k] = 0.62f * Sine(p) + h2 * Sine(p * 2.0f) + h3 * Sine(p * 3.0f) + air * (v.noise_lp - v.slow);
        }
        break;
    }
    case MVM_MELLOW: {                           /* a triangle of three odd partials beside a second sine, drifting slowly */
        drift_on(v.drift, 8.0f + (float)i);
        const float det = stmlib::SemitonesToRatio(0.10f * shape * Sine(v.drift));
        const float h5 = 0.04f * pgain(f * 5.0f), h3 = pgain(f * 3.0f) / 9.0f, h2 = 0.20f * harm * pgain(f * 2.0f);
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.34f * (Sine(p) + Sine(adv(v.ph1, f * det))) + tone * 0.8f * (Sine(p * 5.0f) * h5 - Sine(p * 3.0f) * h3)
                 + h2 * Sine(p * 2.0f);
        }
        break;
    }
    case MVM_BREATH: {                           /* soft breath, like the sea, over a reed */
        const float c = 0.008f + 0.11f * tone * tone, rc = 0.20f * shape * pgain(f * 3.0f);
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            v.noise_lp += (noise(v.rng) - v.noise_lp) * c; v.slow += (v.noise_lp - v.slow) * 0.0008f;
            const float air = (v.noise_lp - v.slow) * 2.3f, reed = 0.56f * Sine(p) + rc * Sine(p * 3.0f);
            o[k] = reed + (air - reed) * harm;
        }
        break;
    }
    default: {                                   /* MVM_VOWEL: three vowels' partials, blended, round a steady note */
        static const uint8_t F[3][4] = {{18, 7, 2, 1}, {6, 15, 9, 2}, {1, 4, 8, 13}};
        const float vw = 2.0f * clampf(tone, 0.0f, 1.0f), focus = 0.004f + 0.012f * harm;
        const unsigned pr = vw >= 1.0f;
        const float bl = vw - (float)pr;
        float g[4];
        for (unsigned j = 0; j < 4; j++)
            g[j] = ((float)F[pr][j] + ((float)F[pr + 1][j] - (float)F[pr][j]) * bl) * focus * pgain((float)(j + 2) * f);
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.47f * Sine(p) + g[0] * Sine(2.0f * p) + g[1] * Sine(3.0f * p) + g[2] * Sine(4.0f * p) + g[3] * Sine(5.0f * p);
        }
        break;
    }
    }
}

}  // namespace

extern "C" uint32_t mv_slot_bytes(void) { return (uint32_t)sizeof(Slot); }

extern "C" uint32_t mv_attach(void *mem, uint32_t bytes)
{
    uint32_t n;
    nslots = 0;                                  /* (the audio sees none from here: the main loop lays them out) */
    if (!mem) { slots = 0; return 0; }
    n = bytes / (uint32_t)sizeof(Slot);
    if (n > MV_SLOTS_MAX) n = MV_SLOTS_MAX;
    slots = static_cast<Slot *>(mem);
    for (uint32_t i = 0; i < n; i++) { memset(static_cast<void *>(&slots[i]), 0, sizeof(Slot)); slots[i].rng = 0x9E3779B9u * (i + 1u); }
    __asm__ volatile("" ::: "memory");
    nslots = n;
    return n;
}

extern "C" const char *mv_name(uint32_t model)
{
    static const char *const NAME[MVM_N] = {"ARCAVE", "HARMONIC", "ANALOG", "FM", "MODAL", "FORMANT", "SWARM", "ANALOG VCF",
                                            "FELT", "SILK", "VELVET KEYS", "REED", "AERO", "MELLOW", "BREATH", "VOWEL",
                                            "KICK", "SNARE", "HAT"};
    return model < MVM_N ? NAME[model] : "?";
}

extern "C" void mv_begin(uint32_t s, uint32_t model, uint32_t inc, uint32_t vel, uint32_t wave, uint32_t ratio,
                         uint32_t dur_ms, uint32_t tone)
{
    const uint32_t held = (model & MVM_HELD) != 0;
    model &= ~MVM_HELD;
    if (s >= nslots || model == MVM_NONE || model >= MVM_N) return;
    Slot &v = slots[s];
    stmlib::BufferAllocator a(v.mem, sizeof v.mem);
    const float t = wave >= W_FM ? u8(tone) : -1.0f;   /* (-1: a wave with no TONE: the engine's own colour) */
    const float ring = ring_of(dur_ms);
    v.model = model; v.wave = wave; v.first = 1;
    v.f0 = inc_to_f(inc); v.accent = 0.35f + 0.65f * u8(vel); v.held = held;
    v.gain = level_of(model, wave, f_to_note(v.f0), held);
    v.noise_lp = 0.0f; v.strike = held ? 0.0f : 1.0f; v.dc = 0.0f;
    memset(static_cast<void *>(&v.e), 0, sizeof v.e);
    switch (model) {
    case MVM_HARMONIC:                           /* an organ of 24 sines: the note's own the strongest, the rest falling away */
        new (&v.e.additive) plaits::AdditiveEngine(); v.e.additive.Init(&a); v.e.additive.Reset();
        v.harm = 0.0f;
        organ_shape(v.timbre, v.morph, t >= 0.0f ? 0.46f - 0.16f * t : wave == W_SINE ? 0.8f : wave == W_TRI ? 0.46f : 0.32f);
        break;
    case MVM_ANALOG: {                           /* two oscillators a few cents apart: a triangle-to-saw and a square */
        new (&v.e.va) plaits::VirtualAnalogEngine(); v.e.va.Init(&a);
        v.harm = 0.515f;
        switch (wave) {
        case W_SAW: case W_SUB: case W_SWARM: v.morph = 0.42f; v.timbre = 0.0f; break;
        case W_SQUARE: v.morph = 1.0f; v.timbre = 0.38f; break;
        case W_SYNC: v.morph = 0.42f; v.timbre = 0.5f + 0.45f * (t >= 0.0f ? t : 0.4f); break;
        case W_PD: case W_FOLD: v.morph = 0.12f + 0.3f * (t >= 0.0f ? t : 0.5f); v.timbre = 0.0f; break;
        default: v.morph = 0.0f; v.timbre = 0.0f; break;   /* (sine, triangle: the triangle, the softest it has) */
        }
        break;
    }
    case MVM_FM:                                 /* two operators: the ratio from the wave's, TONE the index */
        new (&v.e.fm) plaits::FMEngine(); v.e.fm.Init(&a);
        v.harm = fm_harmonics(wave == W_FM || wave == W_RING ? ratio : 32u);
        v.timbre = t >= 0.0f ? fm_timbre(wave, t) : 0.28f; v.morph = 0.5f;
        break;
    case MVM_MODAL:                              /* a struck bar or bell: Plaits' own modal resonator */
        new (&v.e.modal) plaits::ModalEngine(); v.e.modal.Init(&a);
        v.harm = wave == W_RING || wave == W_METAL || wave == W_FM ? 0.55f : 0.28f;
        v.timbre = t >= 0.0f ? 0.25f + 0.5f * t : 0.42f; v.morph = 0.25f + 0.65f * ring;
        break;
    case MVM_FORMANT:                            /* two grainlets: a voice's formants, TONE the vowel */
        new (&v.e.grain) plaits::GrainEngine(); v.e.grain.Init(&a);
        v.timbre = t >= 0.0f ? 0.32f + 0.3f * t : 0.4f; v.harm = 0.62f; v.morph = 0.35f;
        break;
    case MVM_SWARM:                              /* eight drifting sawtooth grains */
        { stmlib::BufferAllocator g(v.e.swarm.grain, sizeof v.e.swarm.grain);
          new (&v.e.swarm.eng) plaits::SwarmEngine(); v.e.swarm.eng.Init(&g); v.e.swarm.eng.Reset(); }
        v.timbre = 0.55f; v.harm = t >= 0.0f ? 0.18f + 0.5f * t : 0.3f; v.morph = 0.85f;
        break;
    case MVM_KICK:
        new (&v.e.kick) plaits::AnalogBassDrum(); v.e.kick.Init();
        v.f0 = clampf(v.f0 * 0.5f, 38.0f / 44100.0f, 95.0f / 44100.0f);
        v.timbre = 0.45f; v.damping = 0.35f + 0.5f * ring;
        break;
    case MVM_SNARE:
        new (&v.e.snare) plaits::AnalogSnareDrum(); v.e.snare.Init();
        v.f0 = clampf(v.f0, 140.0f / 44100.0f, 320.0f / 44100.0f);
        v.timbre = 0.5f; v.damping = 0.45f + 0.4f * ring;   /* (its own decay longer than a short note: the note's envelope shapes it) */
        break;
    case MVM_VCF:                                /* Plaits' filtered analog: a saw and a little of its octave below
                                                    through a four-pole low-pass an octave over the note, no resonance;
                                                    TONE opens it */
        new (&v.e.vcf) plaits::VirtualAnalogVCFEngine(); v.e.vcf.Init(&a);
        v.morph = 0.2f; v.harm = 0.4f; v.timbre = t >= 0.0f ? 0.26f + 0.3f * t : 0.3f;
        break;
    case MVM_FELT: case MVM_SILK: case MVM_VELVET: case MVM_REED: case MVM_AERO: case MVM_MELLOW: case MVM_BREATH:
    case MVM_VOWEL: {                            /* Mutable Dreams' soft voices: TONE their tone, the rest each one's softest */
        const float *d = SOFT[model - MVM_FELT];
        v.timbre = t >= 0.0f ? soft_tone(t) : d[0]; v.harm = d[1]; v.morph = d[2];
        v.ph0 = v.ph1 = v.ph2 = v.slow = 0.0f; v.drift = 0.17f * (float)(s % 6u);
        v.strike = 1.0f;                         /* (FELT and VELVET KEYS strike as they begin, held or not) */
        break;
    }
    default:                                     /* MVM_HAT */
        new (&v.e.hat) Hat(); v.e.hat.Init();
        v.f0 = clampf(v.f0, 320.0f / 44100.0f, 1200.0f / 44100.0f);
        v.timbre = 0.6f; v.damping = 0.45f + 0.4f * ring;
        break;
    }
}

extern "C" void mv_block(uint32_t s, uint32_t inc, uint32_t tone, int32_t *out)
{
    unsigned i;
    if (s >= nslots) { for (i = 0; i < N; i++) out[i] = 0; return; }
    Slot &v = slots[s];
    const bool trig = v.first != 0;
    const float f = inc_to_f(inc);
    float *o = buf_out, *x = buf_aux;
    bool env = false;
    v.first = 0;
    if (v.wave >= W_FM) {                        /* TONE as it moves now, for the engines that read it per block */
        const float t = u8(tone);
        switch (v.model) {
        case MVM_HARMONIC: organ_shape(v.timbre, v.morph, 0.46f - 0.16f * t); break;
        case MVM_FM: v.timbre = fm_timbre(v.wave, t); break;
        case MVM_FORMANT: v.timbre = 0.32f + 0.3f * t; break;
        case MVM_SWARM: v.harm = 0.18f + 0.5f * t; break;
        case MVM_VCF: v.timbre = 0.26f + 0.3f * t; break;
        default: if (v.model >= MVM_FELT && v.model <= MVM_VOWEL) v.timbre = soft_tone(t); break;
        }
    }
    plaits::EngineParameters p;
    p.trigger = trig ? plaits::TRIGGER_RISING_EDGE : plaits::TRIGGER_LOW;
    p.note = f_to_note(f); p.timbre = v.timbre; p.morph = v.morph; p.harmonics = v.harm; p.accent = v.accent;
    switch (v.model) {
    case MVM_HARMONIC: v.e.additive.plaits::AdditiveEngine::Render(p, o, 0, N, &env); break;
    case MVM_ANALOG: v.e.va.plaits::VirtualAnalogEngine::Render(p, o, 0, N, &env); break;
    case MVM_FM: v.e.fm.plaits::FMEngine::Render(p, o, 0, N, &env); break;
    case MVM_MODAL:
        if (v.held) p.trigger = plaits::TRIGGER_UNPATCHED;   /* (held: never struck, its own exciter goes on as with no trigger patched) */
        v.e.modal.plaits::ModalEngine::Render(p, o, x, N, &env); break;
    case MVM_FORMANT: v.e.grain.plaits::GrainEngine::Render(p, o, x, N, &env); break;
    case MVM_SWARM:
        p.trigger = plaits::TRIGGER_UNPATCHED;   /* (a cloud that goes on, not a burst) */
        v.e.swarm.eng.plaits::SwarmEngine::Render(p, o, x, N, &env); break;
    case MVM_KICK: v.e.kick.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.55f, 0.12f, o, N); break;
    case MVM_SNARE: v.e.snare.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.55f, o, N); break;
    case MVM_HAT: v.e.hat.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.6f, buf_a, buf_b, o, N); break;
    case MVM_VCF: v.e.vcf.plaits::VirtualAnalogVCFEngine::Render(p, o, x, N, &env); break;   /* (its octave below rendered
                                                    into aux) */
    default: soft_render(v, s % 6u, f, o); break;   /* (FELT .. VOWEL) */
    }
    {
        const float g = v.gain * 32767.0f;
        for (i = 0; i < N; i++) {
            float y = o[i] * g;
            v.dc += (y - v.dc) * 0.0014f;        /* (no offset from zero into the voice's envelope: under ~10 Hz out) */
            y -= v.dc;
            if (!(y == y)) y = 0.0f;             /* (never a NaN into the mix) */
            if (y > 36000.0f || y < -36000.0f) { /* (a soft knee, not a hard edge: a peak past 36000 rounds off toward 60000) */
                const float a = y > 0.0f ? y : -y, t = clampf((a - 36000.0f) * (1.0f / 24000.0f), 0.0f, 3.0f);
                const float k = 36000.0f + 24000.0f * (t * (27.0f + t * t) / (27.0f + 9.0f * t * t));   /* (tanh, near enough) */
                y = y > 0.0f ? k : -k;
            }
            out[i] = (int32_t)clampf(y, -60000.0f, 60000.0f);
        }
    }
}
